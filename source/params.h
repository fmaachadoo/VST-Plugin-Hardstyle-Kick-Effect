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
	// Bottom strip toggles (docs/SANATORIUM_SPEC.md). Appended -> old projects still load.
	kSssmash, kHysteria,
	// Header: kick preset selector (docs/SANATORIUM_SPEC.md Part 2). Loader, not automatable.
	kPreset,
	// SANATORIUM tab (SANATORIUM_SPEC §4.5). Hysteria Preset: ID reserved here, DSP + UI in Part 6.
	kHysteriaPreset, kOttPreset, kOttStage,
	// SSSMASH! OTT 1, 2, 3: 12 knobs each (order inside a stage = Dsp::Ott::Key). See ottParam().
	kOttFirst,
	kOttEnd = kOttFirst + 36,
	// CAPACITOR macros (CAPACITOR_SPEC §4.4). Appended -> old projects still load (= defaults 50 %).
	// Macro position m: automatable. Anchor position a (one per child, macros.h): hidden, not automatable.
	kAggro = kOttEnd, kBody, kWobble,
	kAncDrive, kAncPunch, kAncCrunch, kAncSub, kAncReso, kAncMud, kAncDensity, kAncWidth, kAncLfo1Rate, kAncLfo1Depth,

	kNumParams
};

// Params 0 .. kNumKickParams-1 = the KICK + MOD sound (what RESET and kick presets set).
inline constexpr uint32_t kNumKickParams = kSssmash;
// CAPACITOR macros + anchors. Presets / RESET also set these (all 50 %, CAPACITOR_SPEC §4.3).
inline constexpr uint32_t kMacroFirst = kAggro;
inline constexpr bool isMacroBlock (uint32_t id) { return id >= kMacroFirst && id < kNumParams; }
inline constexpr bool isAnchor (uint32_t id) { return id >= kAncDrive && id < kNumParams; }
// Everything a kick preset sets: the KICK + MOD sound + the macro block.
inline constexpr bool isPresetParam (uint32_t id) { return id < kNumKickParams || isMacroBlock (id); }

// SSSMASH! OTT params: value = OTT's own normalized value (0..1), same curves as the real OTT.
inline constexpr int kOttStages = 3;
inline constexpr int kOttKeys = 12; // = Dsp::Ott::kNumKeys
inline constexpr uint32_t ottParam (int stage, int key) { return kOttFirst + stage * kOttKeys + key; }
inline constexpr bool isOttParam (uint32_t id) { return id >= kOttFirst && id < kOttEnd; }
inline constexpr int ottStageOf (uint32_t id) { return static_cast<int> (id - kOttFirst) / kOttKeys; }
inline constexpr int ottKeyOf (uint32_t id) { return static_cast<int> (id - kOttFirst) % kOttKeys; }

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
	double zoneLo = 0, zoneHi = 0; // expert zone (plain). zoneHi <= zoneLo = no zone
};

// Part of the knob travel given to the expert zone (knob curve "warp", see warpOf()).
inline constexpr double kZoneShare = 0.6;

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
	inline constexpr const char* onOff[] = {"Off", "On"};
	inline constexpr const char* presets[] = {"Default", "Type Alpha", "Type Beta"}; // values: presets.h
	inline constexpr const char* ottPresets[] = {"Default"};                          // values: presets.h
	inline constexpr const char* ottStages[] = {"OTT 1", "OTT 2", "OTT 3"};
} // namespace Options

enum LfoTarget { kTgtOff, kTgtDrive, kTgtTok, kTgtTone, kTgtSub, kTgtCrunch, kTgtDensity, kTgtWidth, kNumTargets };

#define UK_LIST(arr) Scale::List, 0, arr, int (sizeof (arr) / sizeof (arr[0]))
#define UK_LISTRANGE(arr) 0, double (sizeof (arr) / sizeof (arr[0]) - 1)
// One OTT knob: Lin 0..1 without zone = plain value is the normalized OTT value (display: ottformat.h).
#define UK_OTT_KNOB(S, K, NAME, LABEL, TECH, DEF) \
	{static_cast<ParamIds> (kOttFirst + ((S) - 1) * kOttKeys + (K)), "OTT" #S " " NAME, LABEL, TECH, "", 0, 1, DEF, \
	 Scale::Lin, 3, nullptr, 0}
// One OTT stage (S = 1..3): 12 defaults in Dsp::Ott::Key order.
#define UK_OTT(S, dep, tim, ing, outg, thl, thm, thh, gl, gm, gh, up, dn) \
	UK_OTT_KNOB (S, 0, "Depth", "DEPTH", "Amount", dep), \
	UK_OTT_KNOB (S, 1, "Time", "TIME", "Release", tim), \
	UK_OTT_KNOB (S, 2, "In Gain", "IN GAIN", "Before bands", ing), \
	UK_OTT_KNOB (S, 3, "Out Gain", "OUT GAIN", "After bands", outg), \
	UK_OTT_KNOB (S, 4, "Thresh L", "THRESH L", "< 88 Hz", thl), \
	UK_OTT_KNOB (S, 5, "Thresh M", "THRESH M", "88 Hz - 2.5 kHz", thm), \
	UK_OTT_KNOB (S, 6, "Thresh H", "THRESH H", "> 2.5 kHz", thh), \
	UK_OTT_KNOB (S, 7, "Gain L", "GAIN L", "< 88 Hz", gl), \
	UK_OTT_KNOB (S, 8, "Gain M", "GAIN M", "88 Hz - 2.5 kHz", gm), \
	UK_OTT_KNOB (S, 9, "Gain H", "GAIN H", "> 2.5 kHz", gh), \
	UK_OTT_KNOB (S, 10, "Upward", "UPWARD", "Lifts quiet parts", up), \
	UK_OTT_KNOB (S, 11, "Downward", "DOWNWARD", "Squashes loud parts", dn)

// clang-format off
inline constexpr ParamSpec kSpecs[kNumParams] = {
	{kDistType, "Dist Type",    "DIST TYPE", "Shaper",            "", UK_LISTRANGE (Options::dist), 0, UK_LIST (Options::dist)},
	{kStages,   "Stages",       "STAGES",    "EQ > Dist x N",     "", UK_LISTRANGE (Options::stages), 1, UK_LIST (Options::stages)},
	{kRoot,     "Root",         "ROOT",      "Tail note",         "", UK_LISTRANGE (Options::roots), 5, UK_LIST (Options::roots)},
	{kStyle,    "Env Style",    "ENV STYLE", "Loads MOD shapes",  "", UK_LISTRANGE (Options::styles), 0, UK_LIST (Options::styles)},
	{kQuality,  "Oversampling", "QUALITY",   "Oversampling",      "", UK_LISTRANGE (Options::quality), 2, UK_LIST (Options::quality)},

	//                                                               range         default             expert zone
	{kDrive,   "Drive",     "DRIVE",   "Pre-Gain 0-36 dB",  "%",  0, 100, 75,    Scale::Lin, 0, nullptr, 0, 60, 90},
	{kTok,     "Tok",       "TOK",     "Mid Bell Gain",     "dB", 0, 24, 8.4,    Scale::Lin, 1, nullptr, 0, 6, 12},
	{kTone,    "Tone",      "TONE",    "Mid Bell Freq",     "Hz", 200, 2500, 700, Scale::Log, 0, nullptr, 0, 500, 1000},
	{kCrunch,  "Crunch",    "CRUNCH",  "Presence 4k",       "dB", 0, 18, 2.7,    Scale::Lin, 1, nullptr, 0, 0, 6},
	{kMud,     "Mud Cut",   "MUD CUT", "Bell -dB @ 300",    "dB", 0, 18, 6,      Scale::Lin, 1, nullptr, 0, 3, 9},
	{kPunch,   "Punch",     "PUNCH",   "Attack Boost",      "dB", 0, 24, 8.4,    Scale::Lin, 1, nullptr, 0, 6, 12},
	{kSub,     "Sub",       "SUB",     "Low Res Gain",      "dB", 0, 18, 6,      Scale::Lin, 1, nullptr, 0, 3, 9},
	{kReso,    "Resonance", "RESO",    "Low Res Q",         "Q",  0.7, 24, 3,    Scale::Log, 1, nullptr, 0, 2, 6},
	{kDensity, "Density",   "DENSITY", "OTT Mix",           "%",  0, 100, 60,    Scale::Lin, 0, nullptr, 0, 40, 80},
	{kWidth,   "Width",     "WIDTH",   "Side > 200 Hz",     "%",  0, 100, 20,    Scale::Lin, 0, nullptr, 0, 0, 40},
	{kLength,  "Length",    "LENGTH",  "% of a beat",       "%",  25, 100, 95,   Scale::Lin, 0, nullptr, 0, 85, 100},
	{kOutput,  "Output",    "OUTPUT",  "Before safety clip","dB", -24, 6, 0,     Scale::Lin, 1, nullptr, 0},

	{kPunchTime,    "Punch Time", "TIME",   "% of kick",      "%",  1, 50, 10,       Scale::Lin, 0, nullptr, 0, 5, 15},
	{kPunchFrom,    "Punch From", "FROM",   "Sweep start",    "Hz", 300, 8000, 1600, Scale::Log, 0, nullptr, 0, 1000, 3000},
	{kPunchTo,      "Punch To",   "TO",     "Sweep end",      "Hz", 50, 1500, 280,   Scale::Log, 0, nullptr, 0, 180, 450},
	{kSubDecay,     "Sub Decay",  "DECAY",  "Peak > Hold",    "%",  2, 90, 25,       Scale::Lin, 0, nullptr, 0, 10, 40},
	{kSubHold,      "Sub Hold",   "HOLD",   "Tail level",     "%",  0, 100, 50,      Scale::Lin, 0, nullptr, 0, 30, 70},
	{kSubSlide,     "Sub Slide",  "SLIDE",  "Drop at end",    "%",  0, 100, 30,      Scale::Lin, 0, nullptr, 0, 0, 40},
	{kDensStart,    "Dens Start", "START",  "Mix on hit",     "%",  0, 100, 20,      Scale::Lin, 0, nullptr, 0, 10, 30},
	{kDensEnd,      "Dens End",   "END",    "Mix on tail",    "%",  0, 100, 80,      Scale::Lin, 0, nullptr, 0, 60, 90},
	{kDensRiseFrom, "Rise From",  "RISE AT","% of kick",      "%",  0, 90, 25,       Scale::Lin, 0, nullptr, 0, 15, 45},
	{kDensRiseTo,   "Rise To",    "RISE TO","% of kick",      "%",  10, 100, 60,     Scale::Lin, 0, nullptr, 0, 45, 85},
	{kTailFade,     "Tail Fade",  "FADE",   "% of kick",      "%",  0, 50, 10,       Scale::Lin, 0, nullptr, 0, 5, 15},
	{kTrigSens,     "Trig Sens",  "SENS",   "Hit detect",     "%",  0, 100, 50,      Scale::Lin, 0, nullptr, 0, 30, 70},

	{kLfo1Target, "LFO1 Target", "TARGET", "", "", UK_LISTRANGE (Options::lfoTargets), 3, UK_LIST (Options::lfoTargets)},
	{kLfo1Rate,   "LFO1 Rate",   "RATE",   "", "", UK_LISTRANGE (Options::lfoRates), 3,   UK_LIST (Options::lfoRates)},
	{kLfo1Shape,  "LFO1 Shape",  "SHAPE",  "", "", UK_LISTRANGE (Options::lfoShapes), 0,  UK_LIST (Options::lfoShapes)}, // Sine (Triangle until v0.13.0)
	{kLfo1Depth,  "LFO1 Depth",  "DEPTH",  "Amount",        "%", 0, 100, 15, Scale::Lin, 0, nullptr, 0},
	{kLfo1Fade,   "LFO1 Fade",   "FADE IN","% of kick",     "%", 0, 100, 30, Scale::Lin, 0, nullptr, 0},
	{kLfo2Target, "LFO2 Target", "TARGET", "", "", UK_LISTRANGE (Options::lfoTargets), 7, UK_LIST (Options::lfoTargets)},
	{kLfo2Rate,   "LFO2 Rate",   "RATE",   "", "", UK_LISTRANGE (Options::lfoRates), 1,   UK_LIST (Options::lfoRates)},
	{kLfo2Shape,  "LFO2 Shape",  "SHAPE",  "", "", UK_LISTRANGE (Options::lfoShapes), 0,  UK_LIST (Options::lfoShapes)},
	{kLfo2Depth,  "LFO2 Depth",  "DEPTH",  "Amount",        "%", 0, 100, 30, Scale::Lin, 0, nullptr, 0},
	{kLfo2Fade,   "LFO2 Fade",   "FADE IN","% of kick",     "%", 0, 100, 40, Scale::Lin, 0, nullptr, 0},

	{kSssmash,    "SSSMASH!",    "SSSMASH!", "OTT x3 + limiter", "", UK_LISTRANGE (Options::onOff), 1, UK_LIST (Options::onOff)},
	{kHysteria,   "OVERCHARGE",  "OVERCHARGE", "2nd engine",     "", UK_LISTRANGE (Options::onOff), 0, UK_LIST (Options::onOff)},
	{kPreset,     "Preset",      "PRESET",   "Loads KICK + MOD", "", UK_LISTRANGE (Options::presets), 0, UK_LIST (Options::presets)},

	{kHysteriaPreset, "Overcharge Preset", "PRESET", "Engine B sound", "", UK_LISTRANGE (Options::presets), 2, UK_LIST (Options::presets)},
	{kOttPreset,  "OTT Preset",  "OTT PRESET", "Loads OTT 1-3",  "", UK_LISTRANGE (Options::ottPresets), 0, UK_LIST (Options::ottPresets)},
	{kOttStage,   "OTT Stage",   "OTT STAGE",  "Knobs show",     "", UK_LISTRANGE (Options::ottStages), 0, UK_LIST (Options::ottStages)},

	// SSSMASH! "Default" OTT preset = SANATORIUM_SPEC §3.1 (exact normalized values). Same as presets.h kOttPresets[0].
	//      depth time  in     out  th_l  th_m      th_h  g_l    g_m  g_h  up   down
	UK_OTT (1, 1.0, 0.5, 0.5,   0.5, 0.5, 0.5,      0.5, 0.5,   0.5, 0.5, 0.5, 0.33),
	UK_OTT (2, 1.0, 0.5, 0.5,   0.5, 0.5, 0.5,      0.0, 0.51,  0.5, 0.5, 0.5, 0.15),
	UK_OTT (3, 1.0, 0.5, 0.645, 0.5, 0.5, 0.896739, 1.0, 0.515, 0.5, 0.5, 0.5, 0.155),

	// CAPACITOR macros (CAPACITOR_SPEC §4.1). No expert zone (§4.1: macros have no ring).
	{kAggro,  "Aggro",  "AGGRO",  "Drive \xC2\xB7 Punch \xC2\xB7 Crunch",         "%", 0, 100, 50, Scale::Lin, 0, nullptr, 0},
	{kBody,   "Body",   "BODY",   "Sub \xC2\xB7 Reso \xC2\xB7 Mud \xC2\xB7 Dens \xC2\xB7 Width", "%", 0, 100, 50, Scale::Lin, 0, nullptr, 0},
	{kWobble, "Wobble", "WOBBLE", "LFO 1 Rate \xC2\xB7 Depth",                      "%", 0, 100, 50, Scale::Lin, 0, nullptr, 0},
	// Anchor positions (hidden): normalized = plain = a.
	{kAncDrive,     "Anchor Drive",      "", "", "", 0, 1, 0.5, Scale::Lin, 3, nullptr, 0},
	{kAncPunch,     "Anchor Punch",      "", "", "", 0, 1, 0.5, Scale::Lin, 3, nullptr, 0},
	{kAncCrunch,    "Anchor Crunch",     "", "", "", 0, 1, 0.5, Scale::Lin, 3, nullptr, 0},
	{kAncSub,       "Anchor Sub",        "", "", "", 0, 1, 0.5, Scale::Lin, 3, nullptr, 0},
	{kAncReso,      "Anchor Reso",       "", "", "", 0, 1, 0.5, Scale::Lin, 3, nullptr, 0},
	{kAncMud,       "Anchor Mud Cut",    "", "", "", 0, 1, 0.5, Scale::Lin, 3, nullptr, 0},
	{kAncDensity,   "Anchor Density",    "", "", "", 0, 1, 0.5, Scale::Lin, 3, nullptr, 0},
	{kAncWidth,     "Anchor Width",      "", "", "", 0, 1, 0.5, Scale::Lin, 3, nullptr, 0},
	{kAncLfo1Rate,  "Anchor LFO1 Rate",  "", "", "", 0, 1, 0.5, Scale::Lin, 3, nullptr, 0},
	{kAncLfo1Depth, "Anchor LFO1 Depth", "", "", "", 0, 1, 0.5, Scale::Lin, 3, nullptr, 0},
};
// clang-format on
#undef UK_LIST
#undef UK_LISTRANGE
#undef UK_OTT_KNOB
#undef UK_OTT

static_assert ([] {
	for (uint32_t i = 0; i < kNumParams; ++i)
		if (kSpecs[i].id != i)
			return false;
	return true;
}(), "kSpecs order != ParamIds");

inline const ParamSpec& spec (uint32_t id) { return kSpecs[id]; }

// ---- Knob curve ("warp") -------------------------------------------------------------------
// The expert zone gets at least kZoneShare of the knob travel. The parts below / above it share
// the rest, in proportion to their natural size. Inside each part: linear (Lin) or log (Log).
// u = "base" value (plain, or log(plain) for Log). Same math as lab/kicklab/spec.py _warp().
struct Warp
{
	double u0, u1, u2, u3; // base values at: min, zone low, zone high, max
	double a, b;           // knob positions (0..1) of the zone edges
};

inline bool hasZone (uint32_t id)
{
	const ParamSpec& s = kSpecs[id];
	return s.scale != Scale::List && s.zoneHi > s.zoneLo;
}

inline Warp warpOf (uint32_t id)
{
	const ParamSpec& s = kSpecs[id];
	auto base = [&s] (double v) { return s.scale == Scale::Log ? std::log (v) : v; };
	const double u0 = base (s.min), u3 = base (s.max);
	if (!hasZone (id))
		return {u0, u0, u3, u3, 0.0, 1.0};
	const double u1 = base (s.zoneLo), u2 = base (s.zoneHi);
	const double na = (u1 - u0) / (u3 - u0), nb = (u2 - u0) / (u3 - u0);
	if (nb - na >= kZoneShare)
		return {u0, u1, u2, u3, na, nb};
	const double outside = na + (1.0 - nb);
	const double a = (1.0 - kZoneShare) * na / outside;
	return {u0, u1, u2, u3, a, a + kZoneShare};
}

// Normalized (0..1) -> plain value. Same math as lab/kicklab/engine.py plain().
inline double toPlain (uint32_t id, double n)
{
	const ParamSpec& s = kSpecs[id];
	if (s.scale == Scale::List)
		return std::floor (n * s.max + 0.5);
	const Warp w = warpOf (id);
	double u;
	if (n < w.a)
		u = w.u0 + (w.u1 - w.u0) * n / w.a;
	else if (n <= w.b || w.b >= 1.0)
		u = w.u1 + (w.u2 - w.u1) * (n - w.a) / (w.b - w.a);
	else
		u = w.u2 + (w.u3 - w.u2) * (n - w.b) / (1.0 - w.b);
	return s.scale == Scale::Log ? std::exp (u) : u;
}

inline double toNorm (uint32_t id, double plain)
{
	const ParamSpec& s = kSpecs[id];
	if (s.scale == Scale::List) // 1-option list (OTT Preset for now): always 0
		return s.max > s.min ? (plain - s.min) / (s.max - s.min) : 0.0;
	const Warp w = warpOf (id);
	const double u = s.scale == Scale::Log ? std::log (plain) : plain;
	if (u < w.u1 && w.u1 > w.u0)
		return w.a * (u - w.u0) / (w.u1 - w.u0);
	if (u <= w.u2 || w.u3 <= w.u2)
		return w.a + (w.b - w.a) * (u - w.u1) / (w.u2 - w.u1);
	return w.b + (1.0 - w.b) * (u - w.u2) / (w.u3 - w.u2);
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
