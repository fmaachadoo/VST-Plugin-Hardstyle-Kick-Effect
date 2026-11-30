#pragma once
// Look-ahead brickwall limiter (SSSMASH! end stage). Line-by-line port of lab/kicklab/limiter.py.
// Spec: docs/SANATORIUM_SPEC.md §4.2. Ceiling -0.3 dBFS, look-ahead 1.5 ms, release 60 ms.
//
//   need = ceiling / max(|L|,|R|) -> sliding minimum (W = D + 1) -> release (instant down, slow up)
//   -> box average (W) = gain;  out = input delayed D samples x gain, hard clip at the ceiling.
//
// Real-time rules: prepare() allocates; process() never allocates.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace UptempoKick::Dsp {

class Limiter
{
public:
	static constexpr double kCeilDb = -0.3;
	static constexpr double kLookaheadMs = 1.5;
	static constexpr double kReleaseMs = 60.0;

	static int lookahead (double fs)
	{
		return std::max (static_cast<int> (std::floor (kLookaheadMs * 1e-3 * fs + 0.5)), 1);
	}

	void prepare (double fs) // allocates
	{
		d = lookahead (fs);
		w = d + 1;
		cRel = std::exp (-1.0 / (kReleaseMs * 1e-3 * fs));
		ceil = std::pow (10.0, kCeilDb / 20.0);
		dlyL.assign (d, 0.0);
		dlyR.assign (d, 0.0);
		dqV.assign (w, 0.0);
		dqI.assign (w, 0);
		box.assign (w, 1.0);
		reset ();
	}

	void reset ()
	{
		std::fill (dlyL.begin (), dlyL.end (), 0.0);
		std::fill (dlyR.begin (), dlyR.end (), 0.0);
		std::fill (box.begin (), box.end (), 1.0);
		boxSum = double (w);
		rel = 1.0;
		head = size = posD = posB = 0;
		i = 0;
	}

	int latency () const { return d; }

	// One stereo sample, in place.
	inline void process (double& l, double& r)
	{
		const double xl = l;
		const double xr = r;
		const double pk = std::max (std::abs (xl), std::abs (xr));
		const double need = pk > ceil ? ceil / pk : 1.0;
		// sliding minimum over the last W samples
		if (size > 0 && dqI[head] <= i - w)
		{
			head = (head + 1) % w;
			--size;
		}
		while (size > 0 && dqV[(head + size - 1) % w] >= need)
			--size;
		const int t = (head + size) % w;
		dqV[t] = need;
		dqI[t] = i;
		++size;
		const double hold = dqV[head];
		// release (instant down, slow up)
		rel = hold < rel ? hold : hold + cRel * (rel - hold);
		// box average
		boxSum += rel - box[posB];
		box[posB] = rel;
		posB = (posB + 1) % w;
		const double g = boxSum / w;
		// delayed audio x gain
		const double yl = dlyL[posD];
		const double yr = dlyR[posD];
		dlyL[posD] = xl;
		dlyR[posD] = xr;
		posD = (posD + 1) % d;
		l = std::min (std::max (yl * g, -ceil), ceil);
		r = std::min (std::max (yr * g, -ceil), ceil);
		++i;
	}

private:
	int d = 1, w = 2;
	double cRel = 0, ceil = 1;
	std::vector<double> dlyL, dlyR, dqV, box;
	std::vector<int64_t> dqI;
	int head = 0, size = 0, posD = 0, posB = 0;
	double boxSum = 2, rel = 1;
	int64_t i = 0;
};

} // namespace UptempoKick::Dsp
