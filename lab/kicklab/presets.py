"""Kick presets (header selector, param "preset"). MUST mirror source/presets.h.

Spec: docs/SANATORIUM_SPEC.md §3.2-3.4, §4.1.
A preset sets ALL sound params (0 .. NUM_KICK-1) + the CAPACITOR macro block (macros + anchors = 50 %,
CAPACITOR_SPEC §4.3) = spec.PRESET_PARAMS. Stored: only values that differ from the default (spec.py),
as plain values. Not listed = default.
"""
import numpy as np

from . import spec

PRESETS = {
    "Default": {},
    # Mixer Track 1, slot 1 of the user's FL test project.
    # LFO 1: CAPACITOR_SPEC §8.3 (Crunch, Saw Up, 1/16 = default rate, 50 %, Fade In 100 %).
    "Type Alpha": dict(stages=2, quality=3, drive=86.25, crunch=4.35, punch=8.6, output=-9.75,
                       trig_sens=50.333333,
                       lfo1_target=5, lfo1_shape=2, lfo1_depth=50, lfo1_fade=100),  # Crunch, Saw Up
    # The 2nd Heavy (after the OTTs) of the same project = what HYSTERIA rebuilds.
    "Type Beta": dict(stages=2, style=1, quality=3, drive=67.5, tone=530.5, crunch=3.95, mud=18,
                      punch=7.016667, reso=24, punch_time=13.333333, sub_decay=15, sub_hold=35,
                      sub_slide=20, dens_start=15, dens_end=70, dens_rise_from=20, dens_rise_to=50,
                      tail_fade=12, trig_sens=52,
                      lfo1_target=5, lfo1_rate=6, lfo1_shape=1, lfo1_depth=100, lfo1_fade=36.5,  # Crunch, 1/64, Tri
                      lfo2_target=2, lfo2_rate=6, lfo2_depth=100, lfo2_fade=100),  # Tok, 1/64
}
assert list(PRESETS) == spec.PRESETS, "presets.py and spec.PRESETS differ"

TOLERANCE = 1e-5  # max normalized difference that still counts as "same as the preset"


def preset_norm(name, i):
    """Normalized value of param i (one of spec.PRESET_PARAMS) in preset `name` (default when not listed)."""
    key = spec.PARAMS[i][0]
    values = PRESETS[name]
    if key in values:
        return min(max(spec.to_norm(i, values[key]), 0.0), 1.0)
    return spec.to_norm(i, spec.PARAMS[i][5])


def apply_preset(name, params=None):
    """Normalized param array with preset `name` loaded (like the plugin's preset selector).
    spec.PRESET_PARAMS = preset (macros + anchors at 50 %), others (SSSMASH, HYSTERIA…) kept from `params`."""
    out = spec.defaults_norm() if params is None else np.array(params, dtype=np.float64)
    for i in spec.PRESET_PARAMS:
        out[i] = preset_norm(name, i)
    out[spec.INDEX["preset"]] = spec.to_norm(spec.INDEX["preset"], spec.PRESETS.index(name))
    return out


def preset_matches(name, params):
    """True when every preset param (sound + macros + anchors) equals preset `name` (the 'edited dot' is off)."""
    return all(abs(params[i] - preset_norm(name, i)) <= TOLERANCE for i in spec.PRESET_PARAMS)


# ---- SSSMASH! OTT presets (SANATORIUM tab, param "ott_preset"). MUST mirror presets.h kOttPresets. ----
# Full 3 x 12 tables, OTT's own normalized values (spec.OTT_KEYS order). Spec: SANATORIUM_SPEC §3.1, §5.4.
OTT_PRESETS = {
    # Default = OTT A, B, C of the user's FL chain (§3.1)
    "Default": np.array([
        #  depth time  in     out  th_l  th_m      th_h  g_l    g_m  g_h  up   down
        [1.0, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.33],
        [1.0, 0.5, 0.5, 0.5, 0.5, 0.5, 0.0, 0.51, 0.5, 0.5, 0.5, 0.15],
        [1.0, 0.5, 0.645, 0.5, 0.5, 0.896739, 1.0, 0.515, 0.5, 0.5, 0.5, 0.155],
    ]),
}
assert list(OTT_PRESETS) == spec.OTT_PRESETS, "presets.py and spec.OTT_PRESETS differ"
assert np.array_equal(OTT_PRESETS["Default"], spec.OTT_DEFAULT), "OTT preset Default != param defaults"


def apply_ott_preset(name, params=None):
    """Normalized param array with OTT preset `name` loaded into the 36 OTT params (+ the OTT Preset param)."""
    out = spec.defaults_norm() if params is None else np.array(params, dtype=np.float64)
    out[spec.OTT_FIRST:spec.OTT_FIRST + 36] = OTT_PRESETS[name].ravel()
    out[spec.INDEX["ott_preset"]] = spec.to_norm(spec.INDEX["ott_preset"], spec.OTT_PRESETS.index(name))
    return out


def ott_preset_matches(name, params):
    """True when all 36 OTT params equal OTT preset `name` (the 'edited dot' is off)."""
    return bool(np.all(np.abs(spec.ott_raws(params) - OTT_PRESETS[name]) <= TOLERANCE))
