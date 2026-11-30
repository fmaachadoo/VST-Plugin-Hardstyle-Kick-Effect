#pragma once
// Everything after engine A: SSSMASH! (OTT x3 -> limiter) + HYSTERIA (engine B).
// Port of lab/kicklab/sanatorium.py. Spec: docs/SANATORIUM_SPEC.md §2, §4.2, §4.3, §4.4.
//
//   engine A out -+- delay (3 x OTT look-ahead + limiter look-ahead) ---- dry -+
//                 +- OTT 1 > OTT 2 > OTT 3 > LIMITER --------------------- wet -+ crossfade 10 ms (SSSMASH) = y
//   y -+- delay (engine B latency) ------------------------------------- dry -+
//      +- mono > ENGINE B (Hysteria Preset, engine A's hits) ----------- wet -+ crossfade 10 ms (HYSTERIA) -> out
//
// Constant latency: always A + OTT x3 + limiter + B.
// The OTT chain ALWAYS runs (a fresh chain needs ~100 ms to settle -> on-demand start = level jumps).
// Engine B runs only while HYSTERIA is on or fading out (CPU). Each run starts with a reset.
// B gets engine A's hits (addHit), moved by bDelay() = A + SSSMASH! latency. Its own detector failed on
// the crushed signal (Part 6), so B never detects hits itself.
// Real-time rules: prepare() allocates; process() never allocates.

#include "../presets.h"
#include "halfband_coefs.h"
#include "kickengine.h"
#include "limiter.h"
#include "ott.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace UptempoKick::Dsp {

class Sanatorium
{
public:
	static constexpr double kFadeMs = 10.0;
	static constexpr int kBLatency = KickEngine::kLatency; // engine B = same code as A

	Sanatorium () { b.setExternalTrigger (true); }

	// OTT k (0..2) <- its 12 values (OTT's own normalized values, Ott::Key order). Recomputes the
	// coefficients -> call when a value changes (once per block at most), not per sample. No allocation.
	void setOtt (int k, const double* raw)
	{
		std::copy (raw, raw + Ott::kNumKeys, ottRaw[k]);
		ott[k].setParams (ottRaw[k], fs);
	}

	// Engine B's sound = kick preset p (Hysteria Preset, read-only). Sound params only. No allocation.
	void setHysteriaPreset (int p)
	{
		for (uint32_t id = 0; id < kNumKickParams; ++id)
			b.setParam (id, presetNorm (p, id));
	}

	void setTempo (double bpm) { b.setTempo (bpm); }

	void prepare (double sampleRate, int maxBlock) // allocates
	{
		fs = sampleRate;
		for (int k = 0; k < 3; ++k)
			ott[k].setParams (ottRaw[k], fs);
		lim.prepare (fs);
		b.prepare (fs);
		dryLen = 3 * Ott::kLookahead + lim.latency ();
		dryL.assign (dryLen, 0.0);
		dryR.assign (dryLen, 0.0);
		bL.assign (kBLatency, 0.0);
		bR.assign (kBLatency, 0.0);
		const size_t m = static_cast<size_t> (std::max (maxBlock, 1));
		yL.assign (m, 0.0);
		yR.assign (m, 0.0);
		mono.assign (m, 0.0);
		wetL.assign (m, 0.0);
		wetR.assign (m, 0.0);
		step = 1.0 / (kFadeMs * 1e-3 * fs);
		reset ();
	}

	void reset ()
	{
		for (Ott& o : ott)
			o.reset ();
		lim.reset ();
		std::fill (dryL.begin (), dryL.end (), 0.0);
		std::fill (dryR.begin (), dryR.end (), 0.0);
		std::fill (bL.begin (), bL.end (), 0.0);
		std::fill (bR.begin (), bR.end (), 0.0);
		dryPos = bPos = 0;
		snap = true; // no fade after a reset: each mix starts at its first target
		bRunning = false;
		clock = 0;
		numPend = 0;
	}

	// Latency added after engine A (SSSMASH block + HYSTERIA slot). 72 + 82 @ 44.1 kHz.
	int latency () const { return dryLen + kBLatency; }
	// Samples from engine A's input to engine B's input (154 @ 44.1 kHz).
	int bDelay () const { return KickEngine::kLatency + dryLen; }

	// Engine A hit, as KickEngine::newHit (onset offset from the first sample of the coming process()
	// call). Call after engine A's process() and before this process(), in time order.
	void addHit (int64_t offset)
	{
		const int64_t pos = clock + offset + bDelay (); // in this object's clock (= B's input)
		if (numPend == kMaxPend) // full: drop the oldest (never happens at sane tempos)
		{
			std::copy (pend + 1, pend + kMaxPend, pend);
			--numPend;
		}
		pend[numPend++] = pos;
		if (bRunning)
			b.queueHit (pos - bStart);
	}

	// outL / outR: engine A output in, plugin output out (n <= maxBlock).
	void process (double* outL, double* outR, int n, bool smashOn, bool hystOn)
	{
		const double t = smashOn ? 1.0 : 0.0;
		const double th = hystOn ? 1.0 : 0.0;
		if (snap)
		{
			mix = t;
			hmix = th;
			snap = false;
		}
		// ---- SSSMASH! -> y
		for (int i = 0; i < n; ++i)
		{
			double wl = outL[i];
			double wr = outR[i];
			for (Ott& o : ott)
				o.process (wl, wr);
			lim.process (wl, wr);
			const double dl = dryL[dryPos];
			const double dr = dryR[dryPos];
			dryL[dryPos] = outL[i];
			dryR[dryPos] = outR[i];
			dryPos = (dryPos + 1) % dryLen;
			mix = mix < t ? std::min (mix + step, t) : std::max (mix - step, t);
			yL[i] = dl + mix * (wl - dl);
			yR[i] = dr + mix * (wr - dr);
		}
		// ---- HYSTERIA: engine B on y (runs only while on / fading out; fresh start = reset)
		if (th > 0.0 && !bRunning)
		{
			b.reset ();
			bRunning = true;
			bStart = clock;
			for (int k = 0; k < numPend; ++k)
				if (pend[k] >= bStart) // hits from before B's start do not exist for it
					b.queueHit (pend[k] - bStart);
		}
		if (bRunning)
		{
			for (int i = 0; i < n; ++i)
				mono[i] = 0.5 * (yL[i] + yR[i]);
			b.process (mono.data (), wetL.data (), wetR.data (), n);
		}
		for (int i = 0; i < n; ++i)
		{
			const double dl = bL[bPos];
			const double dr = bR[bPos];
			bL[bPos] = yL[i];
			bR[bPos] = yR[i];
			bPos = (bPos + 1) % kBLatency;
			hmix = hmix < th ? std::min (hmix + step, th) : std::max (hmix - step, th);
			const double wl = bRunning ? wetL[i] : 0.0;
			const double wr = bRunning ? wetR[i] : 0.0;
			outL[i] = dl + hmix * (wl - dl);
			outR[i] = dr + hmix * (wr - dr);
		}
		if (th == 0.0 && hmix == 0.0)
			bRunning = false;
		// Drop hits that are before any possible next B start (= the next block).
		clock += n;
		int keep = 0;
		for (int k = 0; k < numPend; ++k)
			if (pend[k] >= clock)
				pend[keep++] = pend[k];
		numPend = keep;
	}

private:
	static constexpr int kMaxPend = 16;

	Ott ott[3];
	double ottRaw[3][Ott::kNumKeys] {}; // set by the processor (setOtt) from the OTT params
	double fs = 44100.0;
	Limiter lim;
	KickEngine b; // HYSTERIA engine B
	std::vector<double> dryL, dryR, bL, bR, yL, yR, mono, wetL, wetR;
	int dryLen = 1, dryPos = 0, bPos = 0;
	double mix = 0, hmix = 0, step = 0;
	bool snap = true;
	bool bRunning = false;
	int64_t clock = 0, bStart = 0; // samples since reset(); clock at B's last start
	int64_t pend[kMaxPend] {};      // engine A hits (clock frame), until they are in the past
	int numPend = 0;
};

} // namespace UptempoKick::Dsp
