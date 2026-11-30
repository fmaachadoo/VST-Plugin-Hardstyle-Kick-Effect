#pragma once
// ONE table of all parameters: IDs, names, ranges, defaults, options.
// Used by the controller (FL Studio params), the DSP engine and the UI.
// MUST mirror lab/kicklab/spec.py (same order = same IDs).

#include <cmath>
#include <cstdint>

namespace UptempoKick {

enum ParamIds : uint32_t
{
	// KICK tab - switches
	kDistType, kStages, kRoot, kStyle, kQuality,
	// KICK tab - knobs
	kDrive, kTok, kTone, kCrunch, kMud, kPunch, kSub, kReso, kDensity, kWidth, kLength, kOutput,
	// MOD tab - envelopes
	kPunchTime, kPunchFrom, kPunchTo,
	kSubDecay, kSubHold, kSubSlide,
	kDensStart, kDensEnd, kDensRiseFrom, kDensRiseTo,
	kTailFade, kTrigSens,
	// MOD tab - LFOs (order inside a block: target, rate, shape, depth, fade)
	kLfo1Target, kLfo1Rate, kLfo1Shape, kLfo1Depth, kLfo1Fade,
	kLfo2Target, kLfo2Rate, kLfo2Shape, kLfo2Depth, kLfo2Fade,

	kNumParams
};

enum class Scale { Lin, Log, List };

struct ParamSpec
{
	ParamIds id;
	const char* name;      // full name (FL Studio)
	const char* label;     // big UI label ("sound name")
	const char* tech;      // small UI label ("tech name")
	const char* unit;
	double min, max, def;  // plain values (for List: 0..N-1)
	Scale scale;
	int precision;
	const char* const* options; // List only
	int numOptions;
};

namespace Options {
	inline constexpr const char* dist[] = {"Hard B", "Hard A", "Soft", "Asym", "Fold", "Crush"};
	inline constexpr const char* stages[] = {"1", "2", "3"};
	inline constexpr const char* roots[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
	inline constexpr const char* styles[] = {"Bounce", "Punchy", "Long"};
	inline constexpr const char* quality[] = {"Off", "2x", "4x", "8x"};
	inline constexpr const char* lfoTargets[] = {"Off", "Drive", "Tok", "Tone", "Sub", "Crunch", "Density", "Width"};
	inline constexpr const char* lfoRates[] = {"1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/64"};
	inline constexpr double lfoRateBeats[] = {1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125, 0.0625};
	inline constexpr const char* lfoShapes[] = {"Sine", "Triangle", "Saw Up", "Saw Down"};
} // namespace Options

enum LfoTarget { kTgtOff, kTgtDrive, kTgtTok, kTgtTone, kTgtSub, kTgtCrunch, kTgtDensity, kTgtWidth, kNumTargets };

#define UK_LIST(arr) Scale::List, 0, arr, int (sizeof (arr) / sizeof (arr[0]))
#define UK_LISTRANGE(arr) 0, double (sizeof (arr) / sizeof (arr[0]) - 1)

// clang-format off
inline constexpr ParamSpec kSpecs[kNumParams] = {
	{kDistType, "Dist Type",    "DIST TYPE", "Shaper",            "", UK_LISTRANGE (Options::dist), 0, UK_LIST (Options::dist)},
	{kStages,   "Stages",       "STAGES",    "EQ > Dist x N",     "", UK_LISTRANGE (Options::stages), 1, UK_LIST (Options::stages)},
	{kRoot,     "Root",         "ROOT",      "Tail note",         "", UK_LISTRANGE (Options::roots), 5, UK_LIST (Options::roots)},
	{kStyle,    "Env Style",    "ENV STYLE", "Loads MOD shapes",  "", UK_LISTRANGE (Options::styles), 0, UK_LIST (Options::styles)},
	{kQuality,  "Oversampling", "QUALITY",   "Oversampling",      "", UK_LISTRANGE (Options::quality), 2, UK_LIST (Options::quality)},

	{kDrive,   "Drive",     "DRIVE",   "Pre-Gain 0-36 dB",  "%",  0, 100, 75,   Scale::Lin, 0, nullptr, 0},
	{kTok,     "Tok",       "TOK",     "Mid Bell Gain",     "dB", 0, 12, 8.4,   Scale::Lin, 1, nullptr, 0},
	{kTone,    "Tone",      "TONE",    "Mid Bell Freq",     "Hz", 300, 1500, 700, Scale::Log, 0, nullptr, 0},
	{kCrunch,  "Crunch",    "CRUNCH",  "Presence 4k",       "dB", 0, 9, 2.7,    Scale::Lin, 1, nullptr, 0},
	{kMud,     "Mud Cut",   "MUD CUT", "Bell -dB @ 300",    "dB", 0, 12, 6,     Scale::Lin, 1, nullptr, 0},
	{kPunch,   "Punch",     "PUNCH",   "Attack Boost",      "dB", 0, 12, 8.4,   Scale::Lin, 1, nullptr, 0},
	{kSub,     "Sub",       "SUB",     "Low Res Gain",      "dB", 0, 12, 6,     Scale::Lin, 1, nullptr, 0},
	{kReso,    "Resonance", "RESO",    "Low Res Q",         "Q",  1, 12, 3,     Scale::Log, 1, nullptr, 0},
	{kDensity, "Density",   "DENSITY", "OTT Mix",           "%",  0, 100, 60,   Scale::Lin, 0, nullptr, 0},
	{kWidth,   "Width",     "WIDTH",   "Side > 200 Hz",     "%",  0, 100, 20,   Scale::Lin, 0, nullptr, 0},
	{kLength,  "Length",    "LENGTH",  "% of a beat",       "%",  50, 100, 95,  Scale::Lin, 0, nullptr, 0},
	{kOutput,  "Output",    "OUTPUT",  "Before safety clip","dB", -24, 6, 0,    Scale::Lin, 1, nullptr, 0},

	{kPunchTime,    "Punch Time", "TIME",   "% of kick",      "%",  2, 30, 10,      Scale::Lin, 0, nullptr, 0},
	{kPunchFrom,    "Punch From", "FROM",   "Sweep start",    "Hz", 500, 5000, 1600, Scale::Log, 0, nullptr, 0},
	{kPunchTo,      "Punch To",   "TO",     "Sweep end",      "Hz", 100, 1000, 280, Scale::Log, 0, nullptr, 0},
	{kSubDecay,     "Sub Decay",  "DECAY",  "Peak > Hold",    "%",  5, 60, 25,      Scale::Lin, 0, nullptr, 0},
	{kSubHold,      "Sub Hold",   "HOLD",   "Tail level",     "%",  0, 100, 50,     Scale::Lin, 0, nullptr, 0},
	{kSubSlide,     "Sub Slide",  "SLIDE",  "Drop at end",    "%",  0, 100, 30,     Scale::Lin, 0, nullptr, 0},
	{kDensStart,    "Dens Start", "START",  "Mix on hit",     "%",  0, 100, 20,     Scale::Lin, 0, nullptr, 0},
	{kDensEnd,      "Dens End",   "END",    "Mix on tail",    "%",  0, 100, 80,     Scale::Lin, 0, nullptr, 0},
	{kDensRiseFrom, "Rise From",  "RISE AT","% of kick",      "%",  0, 90, 25,      Scale::Lin, 0, nullptr, 0},
	{kDensRiseTo,   "Rise To",    "RISE TO","% of kick",      "%",  10, 100, 60,    Scale::Lin, 0, nullptr, 0},
	{kTailFade,     "Tail Fade",  "FADE",   "% of kick",      "%",  0, 30, 10,      Scale::Lin, 0, nullptr, 0},
	{kTrigSens,     "Trig Sens",  "SENS",   "Hit detect",     "%",  0, 100, 50,     Scale::Lin, 0, nullptr, 0},

	{kLfo1Target, "LFO1 Target", "TARGET", "", "", UK_LISTRANGE (Options::lfoTargets), 3, UK_LIST (Options::lfoTargets)},
	{kLfo1Rate,   "LFO1 Rate",   "RATE",   "", "", UK_LISTRANGE (Options::lfoRates), 3,   UK_LIST (Options::lfoRates)},
	{kLfo1Shape,  "LFO1 Shape",  "SHAPE",  "", "", UK_LISTRANGE (Options::lfoShapes), 1,  UK_LIST (Options::lfoShapes)},
	{kLfo1Depth,  "LFO1 Depth",  "DEPTH",  "Amount",        "%", 0, 100, 15, Scale::Lin, 0, nullptr, 0},
	{kLfo1Fade,   "LFO1 Fade",   "FADE IN","% of kick",     "%", 0, 100, 30, Scale::Lin, 0, nullptr, 0},
	{kLfo2Target, "LFO2 Target", "TARGET", "", "", UK_LISTRANGE (Options::lfoTargets), 7, UK_LIST (Options::lfoTargets)},
	{kLfo2Rate,   "LFO2 Rate",   "RATE",   "", "", UK_LISTRANGE (Options::lfoRates), 1,   UK_LIST (Options::lfoRates)},
	{kLfo2Shape,  "LFO2 Shape",  "SHAPE",  "", "", UK_LISTRANGE (Options::lfoShapes), 0,  UK_LIST (Options::lfoShapes)},
	{kLfo2Depth,  "LFO2 Depth",  "DEPTH",  "Amount",        "%", 0, 100, 30, Scale::Lin, 0, nullptr, 0},
	{kLfo2Fade,   "LFO2 Fade",   "FADE IN","% of kick",     "%", 0, 100, 40, Scale::Lin, 0, nullptr, 0},
};
// clang-format on
#undef UK_LIST
#undef UK_LISTRANGE

inline const ParamSpec& spec (uint32_t id) { return kSpecs[id]; }

// Normalized (0..1) -> plain value. Same math as lab/kicklab/engine.py plain().
inline double toPlain (uint32_t id, double n)
{
	const ParamSpec& s = kSpecs[id];
	switch (s.scale)
	{
		case Scale::Log: return s.min * std::pow (s.max / s.min, n);
		case Scale::List: return std::floor (n * s.max + 0.5);
		default: return s.min + n * (s.max - s.min);
	}
}

inline double toNorm (uint32_t id, double plain)
{
	const ParamSpec& s = kSpecs[id];
	if (s.scale == Scale::Log)
		return std::log (plain / s.min) / std::log (s.max / s.min);
	return (plain - s.min) / (s.max - s.min);
}

inline double defaultNorm (uint32_t id) { return toNorm (id, kSpecs[id].def); }

// Root note (switch index C..B) -> tail frequency in the 38-74 Hz zone (C2..D2, D#1..B1).
inline double rootHz (int idx)
{
	const int midi = idx <= 2 ? 36 + idx : 24 + idx;
	return 440.0 * std::pow (2.0, (midi - 69) / 12.0);
}

// "Env Style" presets: MOD-tab values loaded by the style switch (plain values).
struct StylePreset
{
	double punchTime, subDecay, subHold, subSlide, densStart, densEnd, riseFrom, riseTo, tailFade;
};
inline constexpr StylePreset kStylePresets[3] = {
	{10, 25, 50, 30, 20, 80, 25, 60, 10}, // Bounce
	{7, 15, 35, 20, 15, 70, 20, 50, 12},  // Punchy
	{12, 35, 65, 10, 25, 85, 40, 80, 8},  // Long
};

} // namespace UptempoKick
