#pragma once
// R1 "Staged Distortion" engine. Mono in -> stereo out, double precision.
// Port of lab/kicklab/engine.py (the reference). Same blocks, same order, same math.
//
// Real-time rules: prepare() may allocate; process() never allocates, locks or does I/O.

#include "../params.h"
#include "biquad.h"
#include "halfband_coefs.h"

#include <array>
#include <cstdint>
#include <vector>

namespace UptempoKick {

class KickEngine
{
public:
	static constexpr int kCtrl = 16; // control rate (samples)
	static constexpr int kLatency = Halfband::kTotalLatency;

	KickEngine ();

	void prepare (double sampleRate); // allocates
	void reset ();                    // clears all state (no allocation)

	void setParam (uint32_t id, double norm) { params[id] = norm; }
	double getParam (uint32_t id) const { return params[id]; }
	void setTempo (double bpm) { tempo = bpm > 20.0 ? bpm : 200.0; }

	void process (const double* in, double* outL, double* outR, int numSamples);

	// For the UI (hit LED etc.): samples since the last detected hit (-1 = none yet).
	int64_t samplesSinceHit () const { return lastHit < 0 ? -1 : sampleIndex - lastHit; }

	// Hits confirmed during the last process() call (engine A -> HYSTERIA engine B). Value = onset offset
	// from that call's first sample (negative = onset in the previous call, confirmed 1 ms later in this one).
	int numNewHits () const { return numNew; }
	int64_t newHit (int i) const { return newHits[i]; }

	// HYSTERIA engine B (SANATORIUM_SPEC §4.3): no own hit detection, the hits come from engine A.
	void setExternalTrigger (bool on) { extTrigger = on; }
	// External onset at sample `at` of this engine's own frame (0 = first sample after reset()).
	// Call in time order. Counts after the same 1 ms confirmation as a detected hit. No allocation.
	void queueHit (int64_t at);

private:
	enum Bq
	{
		kPreHp, kPunchBell, kTok0, kTok1, kTok2, kSub0, kSub1, kSub2,
		kPostHp, kPostSub, kPostTok, kPostPunch, kMudBell, kCrunchBell, kAir,
		kTrigHp,
		kOttLp1a, kOttLp1b, kOttHp1a, kOttHp1b, kOttLp2a, kOttLp2b, kOttHp2a, kOttHp2b, kOttAp,
		kWidthHp0, kWidthHp1, kWidthHp2, kWidthHp3,
		kTrigMidA, kTrigMidB, kTrigHighA, kTrigHighB, // extra detector bands (600 Hz, 2.5 kHz)
		kNumBq
	};

	double plain (uint32_t id) const { return toPlain (id, params[id]); }
	void controlUpdate ();
	void setQuality (int k);
	double processOversampled (double v);

	std::array<double, kNumParams> params {};
	double fs = 44100.0;
	double tempo = 200.0;

	Dsp::Biquad bq[kNumBq];

	// Oversampling
	int K = -1; // 0..3 (Off, 2x, 4x, 8x)
	double fso = 44100.0;
	double upH[3][Halfband::kTaps1] {};
	double dnH[3][Halfband::kTaps1] {};
	std::vector<double> padBase; // size kTotalLatency
	int padBasePos = 0;
	double padTop[8] {};
	int padTopPos = 0;

	// Stages
	int dist = 0;
	int numStages = 2;
	double driveGain[3] {1, 1, 1};
	double lpA[3] {}, dcX[3] {}, dcY[3] {};
	double aLp = 0, dcR = 0;

	// Trigger: 3 detector bands, each with a fast + slow envelope
	double fast[3] {}, slow[3] {};
	double cfa = 0, cfr = 0, csa = 0, csr = 0;
	double lvl = 0, cla = 0, clr = 0; // full-band input level
	double lvlMin = 0;                 // lowest level since 1/4 beat after the last hit
	int64_t cand = -1;                 // candidate hit waiting for confirmation
	double candMax = 0;
	int confLen = 0;
	int64_t lastHit = -1, prevHit = -1;
	int64_t sampleIndex = 0;
	double guard = 0, ratio = 1, settle = 0;

	// External hits (engine B) + hit log (engine A). Fixed size: at most 1 hit per half beat.
	static constexpr int kMaxHits = 16;
	bool extTrigger = false;
	int64_t extQ[kMaxHits] {};
	int extHead = 0, extCount = 0;
	int64_t newHits[kMaxHits] {};
	int numNew = 0;

	// OTT
	double ottEnv[3] {};
	double oAtt = 0, oRel = 0;

	// Width
	std::vector<double> widthBuf;
	int widthDelay = 0, widthPos = 0;

	// Control values
	double mix = 0, width = 0, gain = 1;
};

} // namespace UptempoKick
