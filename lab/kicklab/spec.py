"""Parameter spec. MUST mirror source/params.h (same order = same IDs).

Each param: (key, name, unit, min, max, default, scale, options)
  scale: "lin" | "log" | "list"
  Normalized value n in 0..1 -> plain value via to_plain().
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


def L(key, name, unit, lo, hi, default):
    return (key, name, unit, lo, hi, default, "lin", None)


def G(key, name, unit, lo, hi, default):
    return (key, name, unit, lo, hi, default, "log", None)


def S(key, name, options, default_index):
    return (key, name, "", 0, len(options) - 1, default_index, "list", options)


PARAMS = [
    # --- KICK tab: switches
    S("dist_type", "Dist Type", DIST_TYPES, 0),
    S("stages", "Stages", STAGES, 1),
    S("root", "Root", ROOTS, 5),
    S("style", "Env Style", STYLES, 0),
    S("quality", "Oversampling", QUALITY, 2),
    # --- KICK tab: knobs
    L("drive", "Drive", "%", 0, 100, 75),
    L("tok", "Tok", "dB", 0, 12, 8.4),
    G("tone", "Tone", "Hz", 300, 1500, 700),
    L("crunch", "Crunch", "dB", 0, 9, 2.7),
    L("mud", "Mud Cut", "dB", 0, 12, 6),
    L("punch", "Punch", "dB", 0, 12, 8.4),
    L("sub", "Sub", "dB", 0, 12, 6),
    G("reso", "Resonance", "Q", 1, 12, 3),
    L("density", "Density", "%", 0, 100, 60),
    L("width", "Width", "%", 0, 100, 20),
    L("length", "Length", "%", 50, 100, 95),
    L("output", "Output", "dB", -24, 6, 0),
    # --- MOD tab: envelopes
    L("punch_time", "Punch Time", "%", 2, 30, 10),
    G("punch_from", "Punch From", "Hz", 500, 5000, 1600),
    G("punch_to", "Punch To", "Hz", 100, 1000, 280),
    L("sub_decay", "Sub Decay", "%", 5, 60, 25),
    L("sub_hold", "Sub Hold", "%", 0, 100, 50),
    L("sub_slide", "Sub Slide", "%", 0, 100, 30),
    L("dens_start", "Dens Start", "%", 0, 100, 20),
    L("dens_end", "Dens End", "%", 0, 100, 80),
    L("dens_rise_from", "Rise From", "%", 0, 90, 25),
    L("dens_rise_to", "Rise To", "%", 10, 100, 60),
    L("tail_fade", "Tail Fade", "%", 0, 30, 10),
    L("trig_sens", "Trig Sens", "%", 0, 100, 50),
    # --- MOD tab: LFOs
    S("lfo1_target", "LFO1 Target", LFO_TARGETS, 3),
    S("lfo1_rate", "LFO1 Rate", LFO_RATES, 3),
    S("lfo1_shape", "LFO1 Shape", LFO_SHAPES, 1),
    L("lfo1_depth", "LFO1 Depth", "%", 0, 100, 15),
    L("lfo1_fade", "LFO1 Fade", "%", 0, 100, 30),
    S("lfo2_target", "LFO2 Target", LFO_TARGETS, 7),
    S("lfo2_rate", "LFO2 Rate", LFO_RATES, 1),
    S("lfo2_shape", "LFO2 Shape", LFO_SHAPES, 0),
    L("lfo2_depth", "LFO2 Depth", "%", 0, 100, 30),
    L("lfo2_fade", "LFO2 Fade", "%", 0, 100, 40),
]

INDEX = {p[0]: i for i, p in enumerate(PARAMS)}
NUM = len(PARAMS)

# Arrays for the numba engine.
P_MIN = np.array([p[3] for p in PARAMS], dtype=np.float64)
P_MAX = np.array([p[4] for p in PARAMS], dtype=np.float64)
P_KIND = np.array([{"lin": 0, "log": 1, "list": 2}[p[6]] for p in PARAMS], dtype=np.int64)


def to_plain(i, n):
    lo, hi, kind = P_MIN[i], P_MAX[i], P_KIND[i]
    if kind == 1:
        return lo * (hi / lo) ** n
    if kind == 2:
        return float(math.floor(n * hi + 0.5))
    return lo + n * (hi - lo)


def to_norm(i, plain):
    lo, hi, kind = P_MIN[i], P_MAX[i], P_KIND[i]
    if kind == 1:
        return math.log(plain / lo) / math.log(hi / lo)
    return (plain - lo) / (hi - lo)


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
