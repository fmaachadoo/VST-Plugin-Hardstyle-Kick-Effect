#pragma once
// Kick presets (header selector, param kPreset). Spec: docs/SANATORIUM_SPEC.md §3.2-3.4, §4.1.
// MUST mirror lab/kicklab/presets.py.
// A preset sets ALL sound params (IDs 0 .. kNumKickParams-1) + the CAPACITOR macro block (macros + anchors
// = 50 %, CAPACITOR_SPEC §4.3) = isPresetParam(). Stored: only the values that differ from the default
// (params.h), as plain values. Not listed = default.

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
	// LFO 1: CAPACITOR_SPEC §8.3 (Crunch, Saw Up, 1/16 = default rate, 50 %, Fade In 100 %).
	inline constexpr PresetValue typeAlpha[] = {
	    {kStages, 2},      {kQuality, 3},    {kDrive, 86.25},          {kCrunch, 4.35},
	    {kPunch, 8.6},     {kOutput, -9.75}, {kTrigSens, 50.333333},
	    {kLfo1Target, kTgtCrunch}, {kLfo1Shape, 2}, {kLfo1Depth, 50},  {kLfo1Fade, 100}, // Saw Up
	};
	// Type Beta: the 2nd Heavy (after the OTTs) of the same project = what HYSTERIA rebuilds.
	inline constexpr PresetValue typeBeta[] = {
	    {kStages, 2},          {kStyle, 1},         {kQuality, 3},         {kDrive, 67.5},
	    {kTone, 530.5},        {kCrunch, 3.95},     {kMud, 18},            {kPunch, 7.016667},
	    {kReso, 24},           {kPunchTime, 13.333333}, {kSubDecay, 15},   {kSubHold, 35},
	    {kSubSlide, 20},       {kDensStart, 15},    {kDensEnd, 70},        {kDensRiseFrom, 20},
	    {kDensRiseTo, 50},     {kTailFade, 12},     {kTrigSens, 52},
	    {kLfo1Target, kTgtCrunch}, {kLfo1Rate, 6}, {kLfo1Shape, 1},        {kLfo1Depth, 100}, // Triangle
	    {kLfo1Fade, 36.5},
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

// Normalized value of preset param `id` (isPresetParam) in preset `p` (default when the preset does not list it).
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

// True when every preset param (sound + macros + anchors) equals preset `p`. get(id) -> current normalized value.
template <typename Get>
bool presetMatches (int p, Get&& get)
{
	for (uint32_t id = 0; id < kNumParams; ++id)
		if (isPresetParam (id) && std::abs (get (id) - presetNorm (p, id)) > kPresetTolerance)
			return false;
	return true;
}

// ---- SSSMASH! OTT presets (SANATORIUM tab, param kOttPreset). Spec: SANATORIUM_SPEC §3.1, §5.4. ----
// Full tables (all 3 x 12 values), as OTT's own normalized values. Same order as Options::ottPresets.
// Mirror: lab/kicklab/presets.py OTT_PRESETS.
using OttPreset = double[kOttStages][kOttKeys];
inline constexpr OttPreset kOttPresets[] = {
    // Default = OTT A, B, C of the user's FL chain (§3.1)
    //  depth time  in     out  th_l  th_m      th_h  g_l    g_m  g_h  up   down
    {{1.0, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.33},
     {1.0, 0.5, 0.5, 0.5, 0.5, 0.5, 0.0, 0.51, 0.5, 0.5, 0.5, 0.15},
     {1.0, 0.5, 0.645, 0.5, 0.5, 0.896739, 1.0, 0.515, 0.5, 0.5, 0.5, 0.155}},
};
inline constexpr int kNumOttPresets = int (std::size (kOttPresets));
static_assert (kNumOttPresets == int (std::size (Options::ottPresets)), "kOttPresets and Options::ottPresets differ");
static_assert ([] {
	for (int s = 0; s < kOttStages; ++s)
		for (int k = 0; k < kOttKeys; ++k)
			if (kSpecs[ottParam (s, k)].def != kOttPresets[0][s][k])
				return false;
	return true;
}(), "OTT param defaults (params.h) != OTT preset Default");

inline double ottPresetNorm (int p, uint32_t id)
{
	return kOttPresets[std::clamp (p, 0, kNumOttPresets - 1)][ottStageOf (id)][ottKeyOf (id)];
}

// True when all 36 OTT params equal OTT preset `p`. get(id) -> current normalized value.
template <typename Get>
bool ottPresetMatches (int p, Get&& get)
{
	for (uint32_t id = kOttFirst; id < kOttEnd; ++id)
		if (std::abs (get (id) - ottPresetNorm (p, id)) > kPresetTolerance)
			return false;
	return true;
}

} // namespace UptempoKick
