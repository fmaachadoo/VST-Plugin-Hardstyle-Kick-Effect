#pragma once
// Envelope + LFO shapes. Pure functions of u = time since hit / kick length (0..1).
// Used by the audio engine AND by the MOD-tab graph, so what you see = what you hear.
// Mirror of lab/kicklab/engine.py (env_* functions).

#include <algorithm>
#include <cmath>

namespace UptempoKick::Env {

inline constexpr double kPi = 3.14159265358979323846;
inline constexpr double kSubSlideStart = 0.7; // slide begins at 70 % of the kick

// Punch: 1 on the hit, falls to 0 at `pt` (quadratic).
inline double punch (double u, double pt)
{
	if (u < 0.0 || u >= pt)
		return 0.0;
	const double v = 1.0 - u / pt;
	return v * v;
}

// Sub: 1 on the hit -> decays to `hold` by `decay` -> holds -> slides down by `slide` at the end.
inline double sub (double u, double decay, double hold, double slide)
{
	const double end = hold * (1.0 - slide);
	if (u < 0.0 || u >= 1.0)
		return end;
	if (u < decay)
	{
		const double s = 1.0 - u / decay;
		return hold + (1.0 - hold) * s * s;
	}
	if (u < kSubSlideStart)
		return hold;
	return hold * (1.0 - slide * (u - kSubSlideStart) / 0.3); // 0.3 = 1 - slide start
}

// Density (OTT mix): `a` on the hit, smooth rise to `b` between rf and rt.
inline double density (double u, double a, double b, double rf, double rt)
{
	rt = std::max (rt, rf + 0.01);
	if (u < 0.0 || u >= rt)
		return b;
	if (u <= rf)
		return a;
	const double s = (u - rf) / (rt - rf);
	return a + (b - a) * s * s * (3.0 - 2.0 * s);
}

// Tail gate: 1, then cosine fade over the last `fade` part, 0 after the kick. u < 0 = idle = open.
inline double amp (double u, double fade)
{
	if (u < 0.0)
		return 1.0;
	if (u >= 1.0)
		return 0.0;
	const double start = 1.0 - fade;
	if (fade <= 0.0 || u <= start)
		return 1.0;
	const double c = (u - start) / fade;
	return 0.5 * (1.0 + std::cos (kPi * c));
}

// LFO shape, phase p in [0,1) -> -1..1
inline double lfoShape (int shape, double p)
{
	switch (shape)
	{
		case 0: return std::sin (2.0 * kPi * p);
		case 1: return (2.0 / kPi) * std::asin (std::sin (2.0 * kPi * p));
		case 2: return 2.0 * p - 1.0;
		default: return 1.0 - 2.0 * p;
	}
}

// LFO value incl. depth and fade-in. t = seconds since hit (<0 = idle -> 0).
inline double lfo (int shape, double rateBeats, double depth, double fade, double t, double u, double beatSec)
{
	if (t < 0.0)
		return 0.0;
	double ph = t / (beatSec * rateBeats);
	ph = ph - std::floor (ph);
	const double v = lfoShape (shape, ph);
	const double f = fade > 0.0 ? std::min (1.0, u / fade) : 1.0;
	return depth * v * f;
}

} // namespace UptempoKick::Env
