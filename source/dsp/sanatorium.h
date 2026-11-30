#pragma once
// Everything after engine A: SSSMASH! (OTT x3 -> limiter) + the HYSTERIA slot.
// Port of lab/kicklab/sanatorium.py. Spec: docs/SANATORIUM_SPEC.md §2, §4.2, §4.4.
//
//   engine A out -+- delay (3 x OTT look-ahead + limiter look-ahead) ---- dry -+
//                 +- OTT 1 > OTT 2 > OTT 3 > LIMITER --------------------- wet -+ crossfade 10 ms (SSSMASH)
//                    HYSTERIA slot: plain delay of engine B's latency (Part 6: engine B) -> out
//
// Constant latency: always A + OTT x3 + limiter + B.
// The OTT chain ALWAYS runs (a fresh chain needs ~100 ms to settle -> on-demand start = level jumps).
// Real-time rules: prepare() allocates; process() never allocates.

#include "halfband_coefs.h"
#include "limiter.h"
#include "ott.h"

#include <algorithm>
#include <vector>

namespace UptempoKick::Dsp {

class Sanatorium
{
public:
	static constexpr double kFadeMs = 10.0;
	static constexpr int kBLatency = Halfband::kTotalLatency; // Part 6: engine B (same latency as A)

	// OTT k (0..2) <- its 12 values (OTT's own normalized values, Ott::Key order). Recomputes the
	// coefficients -> call when a value changes (once per block at most), not per sample. No allocation.
	void setOtt (int k, const double* raw)
	{
		std::copy (raw, raw + Ott::kNumKeys, ottRaw[k]);
		ott[k].setParams (ottRaw[k], fs);
	}

	void prepare (double sampleRate) // allocates
	{
		fs = sampleRate;
		for (int k = 0; k < 3; ++k)
			ott[k].setParams (ottRaw[k], fs);
		lim.prepare (fs);
		dryLen = 3 * Ott::kLookahead + lim.latency ();
		dryL.assign (dryLen, 0.0);
		dryR.assign (dryLen, 0.0);
		bL.assign (kBLatency, 0.0);
		bR.assign (kBLatency, 0.0);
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
		snap = true; // no fade after a reset: the mix starts at the first target
	}

	// Latency added after engine A (SSSMASH block + HYSTERIA slot). 72 + 82 @ 44.1 kHz.
	int latency () const { return dryLen + kBLatency; }

	void process (double* outL, double* outR, int n, bool smashOn)
	{
		const double t = smashOn ? 1.0 : 0.0;
		if (snap)
		{
			mix = t;
			snap = false;
		}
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
			const double yl = dl + mix * (wl - dl);
			const double yr = dr + mix * (wr - dr);
			// HYSTERIA slot (Part 6): plain delay for now
			outL[i] = bL[bPos];
			outR[i] = bR[bPos];
			bL[bPos] = yl;
			bR[bPos] = yr;
			bPos = (bPos + 1) % kBLatency;
		}
	}

private:
	Ott ott[3];
	double ottRaw[3][Ott::kNumKeys] {}; // set by the processor (setOtt) from the OTT params
	double fs = 44100.0;
	Limiter lim;
	std::vector<double> dryL, dryR, bL, bR;
	int dryLen = 1, dryPos = 0, bPos = 0;
	double mix = 0, step = 0;
	bool snap = true;
};

} // namespace UptempoKick::Dsp
