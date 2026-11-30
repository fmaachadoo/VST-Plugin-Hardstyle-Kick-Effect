#pragma once
// Kick presets (header selector, param kPreset). Spec: docs/SANATORIUM_SPEC.md §3.2-3.4, §4.1.
// MUST mirror lab/kicklab/presets.py.
// A preset sets ALL sound params (IDs 0 .. kNumKickParams-1). Stored: only the values that differ
// from the default (params.h), as plain values. Not listed = default.

#include "params.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace UptempoKick {

struct PresetValue
{
	ParamIds id;
	double plain;
};

namespace PresetData {
	// Type Alpha: Mixer Track 1, slot 1 of the user's FL test project.
	inline constexpr PresetValue typeAlpha[] = {
	    {kStages, 2},      {kQuality, 3},    {kDrive, 86.25},          {kCrunch, 4.35},
	    {kPunch, 8.6},     {kOutput, -9.75}, {kTrigSens, 50.333333},
	};
	// Type Beta: the 2nd Pesado (after the OTTs) of the same project = what HYSTERIA rebuilds.
	inline constexpr PresetValue typeBeta[] = {
	    {kStages, 2},          {kStyle, 1},         {kQuality, 3},         {kDrive, 67.5},
	    {kTone, 530.5},        {kCrunch, 3.95},     {kMud, 18},            {kPunch, 7.016667},
	    {kReso, 24},           {kPunchTime, 13.333333}, {kSubDecay, 15},   {kSubHold, 35},
	    {kSubSlide, 20},       {kDensStart, 15},    {kDensEnd, 70},        {kDensRiseFrom, 20},
	    {kDensRiseTo, 50},     {kTailFade, 12},     {kTrigSens, 52},
	    {kLfo1Target, kTgtCrunch}, {kLfo1Rate, 6}, {kLfo1Depth, 100},      {kLfo1Fade, 36.5},
	    {kLfo2Target, kTgtTok},    {kLfo2Rate, 6}, {kLfo2Depth, 100},      {kLfo2Fade, 100},
	};
} // namespace PresetData

struct KickPreset
{
	const PresetValue* values;
	int count;
};

// Same order as Options::presets (names live there).
inline constexpr KickPreset kKickPresets[] = {
    {nullptr, 0},
    {PresetData::typeAlpha, int (std::size (PresetData::typeAlpha))},
    {PresetData::typeBeta, int (std::size (PresetData::typeBeta))},
};
inline constexpr int kNumKickPresets = int (std::size (kKickPresets));
static_assert (kNumKickPresets == int (std::size (Options::presets)), "presets.h and Options::presets differ");

// Normalized value of sound param `id` in preset `p` (default when the preset does not list it).
inline double presetNorm (int p, uint32_t id)
{
	const KickPreset& kp = kKickPresets[std::clamp (p, 0, kNumKickPresets - 1)];
	for (int i = 0; i < kp.count; ++i)
		if (kp.values[i].id == id)
			return std::clamp (toNorm (id, kp.values[i].plain), 0.0, 1.0);
	return defaultNorm (id);
}

// Max difference (normalized) that still counts as "same as the preset" (float rounding only).
inline constexpr double kPresetTolerance = 1e-5;

// True when every sound param equals preset `p`. get(id) -> current normalized value.
template <typename Get>
bool presetMatches (int p, Get&& get)
{
	for (uint32_t id = 0; id < kNumKickParams; ++id)
		if (std::abs (get (id) - presetNorm (p, id)) > kPresetTolerance)
			return false;
	return true;
}

} // namespace UptempoKick
