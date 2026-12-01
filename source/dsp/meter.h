#pragma once
// VU meter (CAPACITOR_SPEC §6.1). Line-by-line mirror of lab/kicklab/meter.py.
//
// Signal = the FINAL plugin output (after SSSMASH! / HYSTERIA / safety clip), per channel (L, R).
// Processor side (audio thread): one-pole RMS ("VU ballistics") per sample + max |x| since the last report.
// Every ~1/30 s it hands one MeterReport to `send` (processor -> Data Exchange -> controller).
// UI side: vuDb -> needle position (scalePos), peak lamp (>= -0.5 dBFS, held 100 ms = blinks per kick).
// Real-time safe: no allocation, no locks.

#include <algorithm>
#include <cmath>

namespace UptempoKick::Dsp {

// One report = one Data Exchange block (plain floats, same layout on both sides).
struct MeterReport
{
	float msL, msR;     // mean square (VU ballistics), linear
	float peakL, peakR; // max |x| since the last report, linear
};

class Meter
{
public:
	static constexpr double kTauS = 0.0765;       // one-pole on x^2: needle at 99 % of its final reading after ~300 ms
	static constexpr double kCalibDbfs = -10.0;   // 0 VU = -10 dBFS RMS (spec start -8: default kick read -3.5 VU)
	static constexpr double kReportHz = 30.0;     // reports per second to the UI
	static constexpr double kVuMin = -20.0, kVuMax = 6.0; // scale range (v0.16: up to +6 VU)
	static constexpr double kPeakLampDbfs = -0.5; // peak lamp on at / above this
	static constexpr double kPeakHoldS = 0.1;     // lamp hold time (UI)
	static constexpr double kFloor = 1e-12;       // mean square floor (= -120 dB)

	void prepare (double fs)
	{
		coef = 1.0 - std::exp (-1.0 / (kTauS * fs));
		period = std::max (1, static_cast<int> (std::lround (fs / kReportHz)));
		reset ();
	}

	void reset ()
	{
		ms[0] = ms[1] = 0.0;
		peak[0] = peak[1] = 0.0;
		count = 0;
	}

	// l, r: n samples. `send (const MeterReport&)` is called for every report due in this block.
	template <typename Send>
	void process (const double* l, const double* r, int n, Send&& send)
	{
		for (int i = 0; i < n; ++i)
		{
			const double x[2] = {l[i], r[i]};
			for (int ch = 0; ch < 2; ++ch)
			{
				ms[ch] += coef * (x[ch] * x[ch] - ms[ch]);
				peak[ch] = std::max (peak[ch], std::abs (x[ch]));
			}
			if (++count >= period)
			{
				send (MeterReport {static_cast<float> (ms[0]), static_cast<float> (ms[1]), static_cast<float> (peak[0]),
				                   static_cast<float> (peak[1])});
				peak[0] = peak[1] = 0.0;
				count = 0;
			}
		}
	}

	// Mean square -> VU reading in dB (0 VU = kCalibDbfs RMS).
	static double vuDb (double meanSquare) { return 10.0 * std::log10 (std::max (meanSquare, kFloor)) - kCalibDbfs; }

	// VU dB -> needle position 0 (bottom, -20) ... 1 (top, +6). Linear in AMPLITUDE like a real VU scale.
	static double scalePos (double vu)
	{
		const double v = std::clamp (vu, kVuMin, kVuMax);
		const double lo = std::pow (10.0, kVuMin / 20.0), hi = std::pow (10.0, kVuMax / 20.0);
		return (std::pow (10.0, v / 20.0) - lo) / (hi - lo);
	}

	static bool peakLamp (double pk) { return pk > 0.0 && 20.0 * std::log10 (pk) >= kPeakLampDbfs; }

private:
	double coef = 0.0;
	int period = 1470;
	double ms[2] {};
	double peak[2] {};
	int count = 0;
};

} // namespace UptempoKick::Dsp
