#pragma once
// CAPACITOR macros: AGGRO, BODY, WOBBLE move several "child" params at once (CAPACITOR_SPEC §4.1 - §4.3).
// MUST mirror lab/kicklab/macros.py.
//
// Each child has its own bent line through 3 points (the "anchor lerp"):
//   (macro 0 %, range lo)  ->  anchor (a, v_a)  ->  (macro 100 %, range hi)
//   m <= a:  lo  + (v_a - lo) * m / a
//   m >  a:  v_a + (hi - v_a) * (m - a) / (1 - a)
// m = macro param, v_a = the child param itself (what presets / RESET / INNER WORKINGS set),
// a = the child's hidden anchor param. Math in plain space; Log params in log space; LFO Rate = step index,
// rounded. m == a -> exactly v_a (all at 50 % = the preset's sound, bit for bit).
//
// Used by the processor (sound, once per block: automation + renders hear the macro) and the controller /
// editor (INNER WORKINGS knobs show the effective value). No allocation: real-time safe.

#include "params.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace UptempoKick::Macros {

struct Child
{
	ParamIds id, macro, anchor;
	double lo, hi; // plain values at macro 0 % / 100 %
};

// Same order as the anchor params (kAncDrive ... kAncLfo1Depth) and macros.py CHILDREN.
inline constexpr Child kChildren[] = {
    {kDrive, kAggro, kAncDrive, 0, 100},           // full range
    {kPunch, kAggro, kAncPunch, 6, 12},            // expert
    {kCrunch, kAggro, kAncCrunch, 0, 6},           // expert
    {kSub, kBody, kAncSub, 3, 9},                  // expert
    {kReso, kBody, kAncReso, 2, 6},                // expert, log
    {kMud, kBody, kAncMud, 3, 9},                  // expert (more BODY = more cut)
    {kDensity, kBody, kAncDensity, 40, 80},        // expert
    {kWidth, kBody, kAncWidth, 0, 40},             // expert
    {kLfo1Rate, kWobble, kAncLfo1Rate, 0, 6},      // full: 1/4 ... 1/64 (step index)
    {kLfo1Depth, kWobble, kAncLfo1Depth, 0, 100},  // full
};
inline constexpr int kNumChildren = int (std::size (kChildren));
static_assert ([] {
	for (int i = 0; i < kNumChildren; ++i)
		if (kChildren[i].anchor != kAncDrive + i)
			return false;
	return kAncDrive + kNumChildren == kNumParams;
}(), "kChildren order != anchor params");

// Child entry of param `id`, or nullptr.
inline const Child* childOf (uint32_t id)
{
	for (const auto& c : kChildren)
		if (c.id == id)
			return &c;
	return nullptr;
}

// True when a change of `id` can change some effective value.
inline bool touches (uint32_t id) { return isMacroBlock (id) || childOf (id) != nullptr; }

// Anchor lerp in plain space (see the top comment).
inline double lerpPlain (Scale scale, double lo, double hi, double va, double m, double a)
{
	auto base = [scale] (double v) { return scale == Scale::Log ? std::log (v) : v; };
	const double ulo = base (lo), uhi = base (hi);
	double u = base (va);
	if (m <= a)
		u = ulo + (u - ulo) * m / a;
	else
		u = u + (uhi - u) * (m - a) / (1.0 - a);
	if (scale == Scale::Log)
		return std::exp (u);
	if (scale == Scale::List)
		return std::floor (u + 0.5);
	return u;
}

// Effective normalized value of child `c`. get(id) -> normalized param value (v_a, m, a).
template <typename Get>
double effectiveNorm (const Child& c, Get&& get)
{
	const double vaN = get (c.id), m = get (c.macro), a = get (c.anchor);
	if (m == a)
		return vaN;
	const double p = lerpPlain (spec (c.id).scale, c.lo, c.hi, toPlain (c.id, vaN), m, a);
	return std::clamp (toNorm (c.id, p), 0.0, 1.0);
}

// Effective normalized value of any param (= the param itself when it is not a macro child).
template <typename Get>
double effective (uint32_t id, Get&& get)
{
	const Child* c = childOf (id);
	return c ? effectiveNorm (*c, get) : get (id);
}

} // namespace UptempoKick::Macros
