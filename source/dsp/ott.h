#pragma once
// OTT-style 3-band upward/downward compressor ("our OTT", SSSMASH!).
// Line-by-line port of lab/kicklab/ott.py (the reference, checked against the real OTT.vst3).
// Findings + constants: lab/ott/README.md. Spec: docs/SANATORIUM_SPEC.md §4.2.
//
// Real-time rules: setParams() computes all constants (call when params change, not per sample);
// process() never allocates.

#include "biquad.h"

#include <algorithm>
#include <cmath>

namespace UptempoKick::Dsp {

class Ott
{
public:
	// The 12 OTT controls as OTT's own normalized values (0..1), same order as ott.py KEYS.
	enum Key
	{
		kDepth, kTime, kInGain, kOutGain, kThreshL, kThreshM, kThreshH,
		kGainL, kGainM, kGainH, kUpward, kDownward, kNumKeys
	};
	static constexpr int kLookahead = 2; // samples (= the latency the real OTT reports)

	void setParams (const double* raw, double fs)
	{
		const double d = raw[kDepth];
		const double tp = timePct (raw[kTime]) / 100.0;
		inGain = gainAmp (raw[kInGain]) * blend (d, kPreDb);
		outGain = gainAmp (raw[kOutGain]);
		for (int b = 0; b < 3; ++b)
		{
			Band& k = band[b];
			const double th = threshDb (raw[kThreshL + b]);
			k.tUp = kTUp[b] + th;
			k.tDn = kTDn[b] + th;
			k.sUp = d * kSUp * 2.0 * raw[kUpward];
			k.sDn = kSDn[b] * std::min (2.0 * raw[kDownward] * d, 1.0);
			k.outDb = 20.0 * std::log10 (std::max (blend (d, kOutDb[b]) * bandAmp (raw[kGainL + b]), 1e-9));
			k.aRms = std::exp (-1.0 / (kRmsMs * 1e-3 * fs));
			k.aRel = std::exp (-1.0 / (std::max (kRelMs[b] * tp, 1e-3) * 1e-3 * kRelFs));
			k.mute = raw[kGainL + b] > 0 ? 1.0 : 0.0;
		}
		const double q = 1.0 / std::sqrt (2.0);
		for (int ch = 0; ch < 2; ++ch)
		{
			for (int j = 0; j < 2; ++j)
			{
				xo[ch][0 + j].lowpass (fs, kXoLow, q);
				xo[ch][2 + j].highpass (fs, kXoLow, q);
				xo[ch][4 + j].lowpass (fs, kXoHigh, q);
				xo[ch][6 + j].highpass (fs, kXoHigh, q);
			}
		}
	}

	void reset ()
	{
		for (auto& row : xo)
			for (auto& f : row)
				f.clear ();
		for (auto& row : dl)
			for (auto& col : row)
				for (double& v : col)
					v = 0.0;
		for (Band& k : band)
			k.rms = k.env = 0.0;
		pos = 0;
	}

	// One stereo sample, in place.
	inline void process (double& l, double& r)
	{
		double bnd[2][3];
		for (int ch = 0; ch < 2; ++ch)
		{
			Biquad* f = xo[ch];
			const double x = (ch == 0 ? l : r) * inGain;
			const double lo = f[0].process (f[1].process (x));
			const double mh = f[2].process (f[3].process (x));
			const double mi = f[4].process (f[5].process (mh));
			const double hi = f[6].process (f[7].process (mh));
			bnd[ch][0] = lo;
			bnd[ch][1] = mi;
			bnd[ch][2] = hi;
		}
		double yl = 0.0;
		double yr = 0.0;
		const int w = pos;
		const int rd = (pos + 1) % (kLookahead + 1); // oldest sample = kLookahead samples ago
		for (int b = 0; b < 3; ++b)
		{
			Band& k = band[b];
			const double p = bnd[0][b] * bnd[0][b] + bnd[1][b] * bnd[1][b];
			k.rms = k.aRms * k.rms + (1.0 - k.aRms) * p;
			k.env = k.rms > k.env ? k.rms : k.aRel * k.env;
			const double lv = 10.0 * std::log10 (std::max (k.env, 1e-30));
			double gd = 0.0;
			if (lv > k.tDn)
				gd = -std::min (k.sDn * (lv - k.tDn), kCapDnDb);
			else if (lv < k.tUp)
				gd = std::min (k.sUp * (k.tUp - lv), kCapUpDb);
			const double g = std::exp ((gd + k.outDb) * kLn10_20) * k.mute; // = 10^(dB/20), exp is faster than pow
			dl[0][b][w] = bnd[0][b];
			dl[1][b][w] = bnd[1][b];
			yl += dl[0][b][rd] * g;
			yr += dl[1][b][rd] * g;
		}
		pos = rd;
		l = yl * outGain;
		r = yr * outGain;
	}

	// ---- Value curves: OTT normalized value -> plain (same as ott.py) ----
	static double gainAmp (double n) { return n <= 0.5 ? 2.0 * n : 1.0 + 16.0 * (n - 0.5); }
	static double bandAmp (double n) { return 2.0 * n; }
	static double timePct (double n) { return n <= 0.5 ? 200.0 * n : 100.0 + 1800.0 * (n - 0.5); }
	static double threshDb (double n) { return kThreshRangeDb * (n - 0.5); }
	static double blend (double d, double gainDb) { return 1.0 + d * (std::pow (10.0, gainDb / 20.0) - 1.0); }

private:
	// ---- Fixed constants (measured, see lab/ott/README.md) ----
	static constexpr double kXoLow = 88.3, kXoHigh = 2500.0;
	static constexpr double kPreDb = 3.636;
	static constexpr double kOutDb[3] = {10.3, 5.7, 10.3};
	static constexpr double kTUp[3] = {-40.8, -41.8, -40.8};
	static constexpr double kTDn[3] = {-33.8, -30.2, -35.5};
	static constexpr double kSUp = 0.75;
	static constexpr double kSDn[3] = {0.999, 0.99, 0.99};
	static constexpr double kRmsMs = 10.0;
	static constexpr double kRelMs[3] = {282.0 / 8.0, 282.0 / 8.0, 132.0 / 8.0};
	static constexpr double kRelFs = 44100.0; // OTT quirk: release per sample, tuned at 44.1 kHz
	static constexpr double kLn10_20 = 0.11512925464970228420089957273422; // ln(10) / 20
	static constexpr double kCapUpDb = 36.0, kCapDnDb = 40.0;
	static constexpr double kThreshRangeDb = 48.0;

	struct Band
	{
		double tUp = 0, tDn = 0, sUp = 0, sDn = 0, outDb = 0, aRms = 0, aRel = 0, mute = 1;
		double rms = 0, env = 0;
	};

	double inGain = 1, outGain = 1;
	Band band[3];
	Biquad xo[2][8]; // per channel: LP88 x2 | HP88 x2 | LP2500 x2 (mid) | HP2500 x2 (high)
	double dl[2][3][kLookahead + 1] {};
	int pos = 0;
};

} // namespace UptempoKick::Dsp
