#pragma once
// Capacitor image: knob values -> layer transforms + colors. MUST mirror lab/kicklab/capimage.py.
// Spec: CAPACITOR_SPEC §5.2. Numbers: theme.h Theme::Capacitor. Pure math, no VSTGUI (UI thread only).
//
//   TOK    -> rays scale (rays are mirror-tiled = endless)     TONE  -> hue, body + skeleton (snapped, log)
//   BODY   -> body saturation + contrast                       AGGRO -> skeleton opacity
//   LENGTH -> all 3 layers move down                           WOBBLE (LFO 1) -> rays opacity flicker

#include "theme.h"

#include <algorithm>
#include <cmath>

namespace UptempoKick::CapImage {

namespace C = Theme::Capacitor;
inline constexpr double kPi = 3.14159265358979323846;

// Two straight lines through (x0, y0), (x1, y1), (x2, y2), clamped at the ends.
inline double piecewise (double x, double x0, double x1, double x2, double y0, double y1, double y2)
{
	x = std::clamp (x, x0, x2);
	if (x <= x1)
		return y0 + (y1 - y0) * (x - x0) / (x1 - x0);
	return y1 + (y2 - y1) * (x - x1) / (x2 - x1);
}

// = Dsp rootHz / engine.root_hz
inline double rootHz (int idx)
{
	const int midi = idx <= 2 ? 36 + idx : 24 + idx;
	return 440.0 * std::pow (2.0, (midi - 69) / 12.0);
}

// Tone snapped to a harmonic of the Root, like kickengine.cpp.
inline double snappedTone (double toneHz, int root)
{
	const double f0 = rootHz (root);
	return std::max (1.0, std::floor (toneHz / f0 + 0.5)) * f0;
}

// 0 deg at the SNAPPED Tone default (default kick = image as drawn, for every Root).
inline double hueDeg (double toneHz, int root)
{
	const double f = std::clamp (snappedTone (toneHz, root), C::toneHzMin, C::toneHzMax);
	const double mid = snappedTone (C::toneHzMid, root);
	if (f >= mid)
		return C::hueRangeDeg * std::log (f / mid) / std::log (C::toneHzMax / mid);
	return -C::hueRangeDeg * std::log (f / mid) / std::log (C::toneHzMin / mid);
}

// TOK 0 ... 24 dB -> rays scale. More Tok = SMALLER rays (1.0 at the Tok default).
inline double raysScale (double tokDb) { return piecewise (tokDb, 0.0, C::tokDbMid, 24.0, C::raysScaleMax, 1.0, C::raysScaleMin); }

// Real-time output level (VU dB) -> glow opacity: 0 up to glowStartVu, smoothstep to glowMaxOpacity at glowFullVu.
inline double glowOpacity (double vuDb)
{
	const double t = std::clamp ((vuDb - C::glowStartVu) / (C::glowFullVu - C::glowStartVu), 0.0, 1.0);
	return C::glowMaxOpacity * t * t * (3.0 - 2.0 * t);
}

// BODY macro 0..1 -> body saturation + contrast (1.0 at 50 %).
inline double bodySat (double body) { return piecewise (body, 0.0, 0.5, 1.0, C::satMin, 1.0, C::satMax); }
inline double bodyCon (double body) { return piecewise (body, 0.0, 0.5, 1.0, C::conMin, 1.0, C::conMax); }

// LENGTH 25 ... 100 % -> layers move down by this fraction of the image size.
inline double drop (double lengthPct) { return C::lengthDropMax * (100.0 - std::clamp (lengthPct, 25.0, 100.0)) / 75.0; }

inline constexpr double kRateBeats[] = {1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125, 0.0625}; // = spec LFO_RATE_BEATS

inline double flickerHz (int rateIdx)
{
	rateIdx = std::clamp (rateIdx, 0, 6);
	return std::min (C::flickerBpm / 60.0 / kRateBeats[rateIdx], C::flickerMaxHz);
}

// LFO shape (Sine, Triangle, Saw Up, Saw Down) at phase 0..1 -> 0..1 (1 = deepest dip).
inline double lfoWave (int shape, double phase)
{
	const double p = phase - std::floor (phase);
	switch (shape)
	{
		case 0: return 0.5 - 0.5 * std::cos (2.0 * kPi * p);
		case 1: return 1.0 - std::abs (2.0 * p - 1.0);
		case 2: return p;
		default: return 1.0 - p;
	}
}

// WOBBLE flicker: 1 = steady. depth = effective LFO 1 depth %. LFO 1 target Off -> steady.
inline double raysOpacity (double depthPct, bool targetOff, int shape, double phase)
{
	if (targetOff)
		return 1.0;
	return 1.0 - C::flickerDip * depthPct / 100.0 * lfoWave (shape, phase);
}

// ---- color matrix (§5.3): out = m * rgb + off, rgb 0..1 straight. hue -> saturation -> contrast. ----
struct Matrix
{
	double m[3][3];
	double off;
};

inline Matrix colorMatrix (double hue, double sat, double con)
{
	const double lr = 0.213, lg = 0.715, lb = 0.072; // SVG feColorMatrix luminance weights
	const double a = std::cos (hue * kPi / 180.0), b = std::sin (hue * kPi / 180.0);
	const double h[3][3] = {
	    {lr + a * (1 - lr) - b * lr, lg - a * lg - b * lg, lb - a * lb + b * (1 - lb)},
	    {lr - a * lr + b * 0.143, lg + a * (1 - lg) + b * 0.140, lb - a * lb - b * 0.283},
	    {lr - a * lr - b * (1 - lr), lg - a * lg + b * lg, lb + a * (1 - lb) + b * lb}};
	const double s[3][3] = {{lr + (1 - lr) * sat, lg - lg * sat, lb - lb * sat},
	                        {lr - lr * sat, lg + (1 - lg) * sat, lb - lb * sat},
	                        {lr - lr * sat, lg - lg * sat, lb + (1 - lb) * sat}};
	Matrix r {};
	for (int i = 0; i < 3; ++i)
		for (int j = 0; j < 3; ++j)
		{
			double v = 0.0;
			for (int k = 0; k < 3; ++k)
				v += s[i][k] * h[k][j];
			r.m[i][j] = con * v;
		}
	r.off = 0.5 * (1.0 - con);
	return r;
}

// Skip the pixel pass (image exactly as drawn). Same rule in Python.
inline bool isIdentity (double hue, double sat, double con)
{
	return std::abs (hue) < 0.5 && std::abs (sat - 1.0) < 1e-3 && std::abs (con - 1.0) < 1e-3;
}

} // namespace UptempoKick::CapImage
