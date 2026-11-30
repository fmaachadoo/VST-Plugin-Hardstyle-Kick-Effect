#pragma once
// Value text of the 36 SSSMASH! OTT knobs, like the real OTT shows them (and typed values -> back).
// Used by FL Studio (controller) and the knob value text (editor). Curves: Dsp::Ott (= lab/ott/README.md §3).

#include "dsp/ott.h"
#include "params.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace UptempoKick::OttFormat {

using Dsp::Ott;

inline std::string dB (double amp)
{
	if (amp <= 0.0)
		return "-inf dB";
	char buf[32];
	std::snprintf (buf, sizeof (buf), "%+.1f dB", 20.0 * std::log10 (amp));
	return buf;
}

// OTT key (Ott::Key) + its normalized value -> e.g. "100 %", "+10.4 dB", "179".
inline std::string text (int key, double n)
{
	char buf[32];
	switch (key)
	{
		case Ott::kDepth: std::snprintf (buf, sizeof (buf), "%.0f %%", 100.0 * n); return buf;
		case Ott::kTime: std::snprintf (buf, sizeof (buf), "%.0f %%", Ott::timePct (n)); return buf;
		case Ott::kInGain:
		case Ott::kOutGain: return dB (Ott::gainAmp (n));
		case Ott::kThreshL:
		case Ott::kThreshM:
		case Ott::kThreshH: std::snprintf (buf, sizeof (buf), "%.0f", 200.0 * n); return buf; // OTT: 0..200
		case Ott::kGainL:
		case Ott::kGainM:
		case Ott::kGainH: return dB (Ott::bandAmp (n));
		default: std::snprintf (buf, sizeof (buf), "%.0f %%", 200.0 * n); return buf; // Upward / Downward
	}
}

// Typed text (number, unit optional, "-inf") -> normalized value. False = not a number.
inline bool parse (int key, const char* s, double& n)
{
	while (*s == ' ')
		++s;
	double v = 0.0;
	if (std::strncmp (s, "-inf", 4) == 0)
		v = -HUGE_VAL;
	else
	{
		char* end = nullptr;
		v = std::strtod (s, &end);
		if (end == s)
			return false;
	}
	auto amp = [v] { return std::isinf (v) ? 0.0 : std::pow (10.0, v / 20.0); };
	switch (key)
	{
		case Ott::kDepth: n = v / 100.0; break;
		case Ott::kTime: n = v <= 100.0 ? v / 200.0 : 0.5 + (v - 100.0) / 1800.0; break;
		case Ott::kInGain:
		case Ott::kOutGain:
		{
			const double a = amp ();
			n = a <= 1.0 ? a / 2.0 : 0.5 + (a - 1.0) / 16.0;
			break;
		}
		case Ott::kGainL:
		case Ott::kGainM:
		case Ott::kGainH: n = amp () / 2.0; break;
		default: n = v / 200.0; break; // Thresh L/M/H, Upward, Downward
	}
	if (std::isnan (n))
		return false;
	n = std::clamp (n, 0.0, 1.0);
	return true;
}

} // namespace UptempoKick::OttFormat
