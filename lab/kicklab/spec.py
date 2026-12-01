"""Parameter spec. MUST mirror source/params.h (same order = same IDs).

Each param: (key, name, unit, min, max, default, scale, options, zone_lo, zone_hi)
  scale: "lin" | "log" | "list"
  zone:  expert range (plain values). Drawn on the knob ring. None = no zone.
  Normalized value n in 0..1 -> plain value via to_plain().

Knob curve ("warp"): the expert zone gets at least ZONE_SHARE of the knob travel.
The parts below / above the zone share the rest (in proportion to their natural size).
Inside each part the mapping is linear (lin) or logarithmic (log).
"""
import math

import numpy as np

DIST_TYPES = ["Hard B", "Hard A", "Soft", "Asym", "Fold", "Crush"]
STAGES = ["1", "2", "3"]
ROOTS = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
STYLES = ["Bounce", "Punchy", "Long"]
QUALITY = ["Off", "2x", "4x", "8x"]
LFO_TARGETS = ["Off", "Drive", "Tok", "Tone", "Sub", "Crunch", "Density", "Width"]
LFO_RATES = ["1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/64"]
LFO_RATE_BEATS = [1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125, 0.0625]
LFO_SHAPES = ["Sine", "Triangle", "Saw Up", "Saw Down"]
ON_OFF = ["Off", "On"]
PRESETS = ["Default", "Type Alpha", "Type Beta"]  # values: kicklab/presets.py
OTT_PRESETS = ["Default"]  # values: kicklab/presets.py OTT_PRESETS
OTT_STAGES = ["OTT 1", "OTT 2", "OTT 3"]
# The 12 OTT knobs, same order as ott.KEYS / Dsp::Ott::Key (not imported: ott.py needs numba).
OTT_KEYS = ["depth", "time", "in_gain", "out_gain", "thresh_l", "thresh_m", "thresh_h",
            "gain_l", "gain_m", "gain_h", "upward", "downward"]
OTT_NAMES = ["Depth", "Time", "In Gain", "Out Gain", "Thresh L", "Thresh M", "Thresh H",
             "Gain L", "Gain M", "Gain H", "Upward", "Downward"]
# SSSMASH! "Default" OTT preset = param defaults (SANATORIUM_SPEC §3.1) = ott.SSSMASH_DEFAULT = params.h.
OTT_DEFAULT = [
    #  depth time  in     out  th_l  th_m      th_h  g_l    g_m  g_h  up   down
    [1.0, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.33],             # OTT 1
    [1.0, 0.5, 0.5, 0.5, 0.5, 0.5, 0.0, 0.51, 0.5, 0.5, 0.5, 0.15],            # OTT 2
    [1.0, 0.5, 0.645, 0.5, 0.5, 0.896739, 1.0, 0.515, 0.5, 0.5, 0.5, 0.155],   # OTT 3
]

# Anchor params (CAPACITOR_SPEC §4.4), same order as source/params.h kAncDrive ... kAncLfo1Depth.
ANCHORS = [("drive", "Drive"), ("punch", "Punch"), ("crunch", "Crunch"), ("sub", "Sub"), ("reso", "Reso"),
           ("mud", "Mud Cut"), ("density", "Density"), ("width", "Width"), ("lfo1_rate", "LFO1 Rate"),
           ("lfo1_depth", "LFO1 Depth")]

ZONE_SHARE = 0.6  # part of the knob travel given to the expert zone


def L(key, name, unit, lo, hi, default, zone=None):
    z = zone or (None, None)
    return (key, name, unit, lo, hi, default, "lin", None, z[0], z[1])


def G(key, name, unit, lo, hi, default, zone=None):
    z = zone or (None, None)
    return (key, name, unit, lo, hi, default, "log", None, z[0], z[1])


def S(key, name, options, default_index):
    return (key, name, "", 0, len(options) - 1, default_index, "list", options, None, None)


PARAMS = [
    # --- KICK tab: switches
    S("dist_type", "Dist Type", DIST_TYPES, 0),
    S("stages", "Stages", STAGES, 1),
    S("root", "Root", ROOTS, 5),
    S("style", "Env Style", STYLES, 0),
    S("quality", "Oversampling", QUALITY, 2),
    # --- KICK tab: knobs                       range        default  expert zone
    L("drive", "Drive", "%", 0, 100, 75, (60, 90)),
    L("tok", "Tok", "dB", 0, 24, 8.4, (6, 12)),
    G("tone", "Tone", "Hz", 200, 2500, 700, (500, 1000)),
    L("crunch", "Crunch", "dB", 0, 18, 2.7, (0, 6)),
    L("mud", "Mud Cut", "dB", 0, 18, 6, (3, 9)),
    L("punch", "Punch", "dB", 0, 24, 8.4, (6, 12)),
    L("sub", "Sub", "dB", 0, 18, 6, (3, 9)),
    G("reso", "Resonance", "Q", 0.7, 24, 3, (2, 6)),
    L("density", "Density", "%", 0, 100, 60, (40, 80)),
    L("width", "Width", "%", 0, 100, 20, (0, 40)),
    L("length", "Length", "%", 25, 100, 95, (85, 100)),
    L("output", "Output", "dB", -24, 6, 0),
    # --- MOD tab: envelopes
    L("punch_time", "Punch Time", "%", 1, 50, 10, (5, 15)),
    G("punch_from", "Punch From", "Hz", 300, 8000, 1600, (1000, 3000)),
    G("punch_to", "Punch To", "Hz", 50, 1500, 280, (180, 450)),
    L("sub_decay", "Sub Decay", "%", 2, 90, 25, (10, 40)),
    L("sub_hold", "Sub Hold", "%", 0, 100, 50, (30, 70)),
    L("sub_slide", "Sub Slide", "%", 0, 100, 30, (0, 40)),
    L("dens_start", "Dens Start", "%", 0, 100, 20, (10, 30)),
    L("dens_end", "Dens End", "%", 0, 100, 80, (60, 90)),
    L("dens_rise_from", "Rise From", "%", 0, 90, 25, (15, 45)),
    L("dens_rise_to", "Rise To", "%", 10, 100, 60, (45, 85)),
    L("tail_fade", "Tail Fade", "%", 0, 50, 10, (5, 15)),
    L("trig_sens", "Trig Sens", "%", 0, 100, 50, (30, 70)),
    # --- MOD tab: LFOs
    S("lfo1_target", "LFO1 Target", LFO_TARGETS, 3),
    S("lfo1_rate", "LFO1 Rate", LFO_RATES, 3),
    S("lfo1_shape", "LFO1 Shape", LFO_SHAPES, 0),  # Sine (was Triangle until v0.13.0)
    L("lfo1_depth", "LFO1 Depth", "%", 0, 100, 15),
    L("lfo1_fade", "LFO1 Fade", "%", 0, 100, 30),
    S("lfo2_target", "LFO2 Target", LFO_TARGETS, 7),
    S("lfo2_rate", "LFO2 Rate", LFO_RATES, 1),
    S("lfo2_shape", "LFO2 Shape", LFO_SHAPES, 0),
    L("lfo2_depth", "LFO2 Depth", "%", 0, 100, 30),
    L("lfo2_fade", "LFO2 Fade", "%", 0, 100, 40),
    # --- Bottom strip toggles (docs/SANATORIUM_SPEC.md). SSSMASH!: Part 4, HYSTERIA: Part 6.
    #     SSSMASH! on by default (CAPACITOR_SPEC §8.1).
    S("sssmash", "SSSMASH!", ON_OFF, 1),
    S("hysteria", "OVERCHARGE", ON_OFF, 0),
    # --- Header: kick preset selector (Part 2). Loader, not automatable. No DSP.
    S("preset", "Preset", PRESETS, 0),
    # --- SANATORIUM tab (SANATORIUM_SPEC §4.5). Hysteria Preset: ID reserved, DSP + UI in Part 6.
    S("hysteria_preset", "Overcharge Preset", PRESETS, 2),
    S("ott_preset", "OTT Preset", OTT_PRESETS, 0),
    S("ott_stage", "OTT Stage", OTT_STAGES, 0),
    # --- SSSMASH! OTT 1, 2, 3: 12 knobs each (OTT_KEYS order). Value = OTT's own normalized value:
    #     lin 0..1, no zone -> plain == normalized. Defaults = OTT_DEFAULT (SANATORIUM_SPEC §3.1).
    *[L(f"ott{s + 1}_{k}", f"OTT{s + 1} {OTT_NAMES[j]}", "", 0, 1, OTT_DEFAULT[s][j])
      for s in range(3) for j, k in enumerate(OTT_KEYS)],
    # --- CAPACITOR macros (CAPACITOR_SPEC §4.4). Appended -> old projects still load (= defaults).
    #     Macro position m: automatable. Anchor position a (1 per child, kicklab/macros.py): hidden.
    L("aggro", "Aggro", "%", 0, 100, 50),
    L("body", "Body", "%", 0, 100, 50),
    L("wobble", "Wobble", "%", 0, 100, 50),
    *[L(f"anc_{k}", f"Anchor {n}", "", 0, 1, 0.5) for k, n in ANCHORS],
]

INDEX = {p[0]: i for i, p in enumerate(PARAMS)}
NUM = len(PARAMS)
# Params 0 .. NUM_KICK-1 = the KICK + MOD sound (what RESET and kick presets set). = kNumKickParams
NUM_KICK = INDEX["sssmash"]
# CAPACITOR macros + anchors (MACRO_FIRST .. NUM-1). Presets / RESET put them all at 50 % (CAPACITOR_SPEC §4.3).
MACRO_FIRST = INDEX["aggro"]
# Everything a kick preset sets: the KICK + MOD sound + the macro block.
PRESET_PARAMS = list(range(NUM_KICK)) + list(range(MACRO_FIRST, NUM))
# SSSMASH! OTT params: OTT_FIRST + 12 * stage + key (= ottParam() in params.h).
OTT_FIRST = INDEX["ott1_depth"]


def ott_param(stage, key):
    """Param index of OTT knob `key` (name or 0..11) of stage 0..2."""
    j = OTT_KEYS.index(key) if isinstance(key, str) else key
    return OTT_FIRST + 12 * stage + j


def ott_raws(params):
    """3 x 12 OTT values (OTT's normalized values) from a normalized param array."""
    return np.asarray(params, np.float64)[OTT_FIRST:OTT_FIRST + 36].reshape(3, 12).copy()

# Arrays for the numba engine.
P_MIN = np.array([p[3] for p in PARAMS], dtype=np.float64)
P_MAX = np.array([p[4] for p in PARAMS], dtype=np.float64)
P_KIND = np.array([{"lin": 0, "log": 1, "list": 2}[p[6]] for p in PARAMS], dtype=np.int64)


def _warp(p):
    """Knots of the knob curve: base-space values u0..u3 (log for "log") and zone knob positions a, b.
    Same math as warpOf() in source/params.h."""
    lo, hi, kind, zlo, zhi = p[3], p[4], p[6], p[8], p[9]
    base = math.log if kind == "log" else float
    u0, u3 = base(lo), base(hi)
    if kind == "list" or zlo is None:
        return u0, u0, u3, u3, 0.0, 1.0
    u1, u2 = base(zlo), base(zhi)
    na, nb = (u1 - u0) / (u3 - u0), (u2 - u0) / (u3 - u0)
    if nb - na >= ZONE_SHARE:
        return u0, u1, u2, u3, na, nb
    outside = na + (1.0 - nb)
    a = (1.0 - ZONE_SHARE) * na / outside
    return u0, u1, u2, u3, a, a + ZONE_SHARE


# Per param: u0, u1, u2, u3, a, b
P_WARP = np.array([_warp(p) for p in PARAMS], dtype=np.float64)


def zone_norm(i):
    """Expert zone as knob positions (a, b), or None."""
    if PARAMS[i][8] is None:
        return None
    return float(P_WARP[i, 4]), float(P_WARP[i, 5])


def warp_plain(w, kind, n):
    """Knob position n (0..1) -> plain value. w = one row of P_WARP. (numba copy: engine.plain)"""
    u0, u1, u2, u3, a, b = w
    if n < a:
        u = u0 + (u1 - u0) * n / a
    elif n <= b or b >= 1.0:
        u = u1 + (u2 - u1) * (n - a) / (b - a)
    else:
        u = u2 + (u3 - u2) * (n - b) / (1.0 - b)
    return math.exp(u) if kind == 1 else u


def to_plain(i, n):
    if P_KIND[i] == 2:
        return float(math.floor(n * P_MAX[i] + 0.5))
    return warp_plain(P_WARP[i], P_KIND[i], n)


def to_norm(i, plain):
    if P_KIND[i] == 2:  # 1-option list (OTT Preset for now): always 0
        return (plain - P_MIN[i]) / (P_MAX[i] - P_MIN[i]) if P_MAX[i] > P_MIN[i] else 0.0
    u0, u1, u2, u3, a, b = P_WARP[i]
    u = math.log(plain) if P_KIND[i] == 1 else plain
    if u < u1 and u1 > u0:
        return a * (u - u0) / (u1 - u0)
    if u <= u2 or u3 <= u2:
        return a + (b - a) * (u - u1) / (u2 - u1)
    return b + (1.0 - b) * (u - u2) / (u3 - u2)


def defaults_norm():
    return np.array([to_norm(i, p[5]) for i, p in enumerate(PARAMS)], dtype=np.float64)


def make_params(**plain):
    """Normalized param array from defaults + overrides given as plain values (or option names)."""
    n = defaults_norm()
    for key, v in plain.items():
        i = INDEX[key]
        opts = PARAMS[i][7]
        if opts is not None and isinstance(v, str):
            v = opts.index(v)
        n[i] = to_norm(i, v)
    return n


# Envelope style presets (MOD tab values), applied by the "Env Style" switch.
STYLE_PRESETS = {
    "Bounce": dict(punch_time=10, sub_decay=25, sub_hold=50, sub_slide=30,
                   dens_start=20, dens_end=80, dens_rise_from=25, dens_rise_to=60, tail_fade=10),
    "Punchy": dict(punch_time=7, sub_decay=15, sub_hold=35, sub_slide=20,
                   dens_start=15, dens_end=70, dens_rise_from=20, dens_rise_to=50, tail_fade=12),
    "Long": dict(punch_time=12, sub_decay=35, sub_hold=65, sub_slide=10,
                 dens_start=25, dens_end=85, dens_rise_from=40, dens_rise_to=80, tail_fade=8),
}
