"""Kick presets + OTT presets test (docs/SANATORIUM_SPEC.md Parts 2 + 5).

1. Python mirror (kicklab/presets.py) = the exact values recorded in the spec (§3.3, §3.4).
2. Real plugin: click the header preset selector in the editor -> the host sees exactly those values.
   Also: SSSMASH! starts on and is not touched, RESET = Default, and a host/project value change of "Preset"
   does NOT re-apply the preset (saved knobs win).
4. OTT (Part 5): Python OTT preset = spec §3.1 = param defaults. Real editor: SANATORIUM tab, OTT stage switch,
   RESET puts host-changed OTT knobs back to OTT preset Default (CAPACITOR_SPEC §8.2),
   OTT preset click restores all 36 OTT values.
5. HYSTERIA (Part 6): Hysteria Preset selector (SANATORIUM tab) steps Type Beta -> Default (wrap) -> Type Beta,
   never touches the kick sound / HYSTERIA toggle, and RESET keeps it.

Run (Windows Python):
  uv run --no-project --python 3.12 --with pedalboard --with pillow --with numba --with numpy python lab/test_presets.py
"""
import sys
import threading
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import screenshot_editor as se  # noqa: E402  (window + click helpers)
from kicklab import spec  # noqa: E402
from kicklab.presets import (OTT_PRESETS, PRESETS, apply_ott_preset, apply_preset, ott_preset_matches,  # noqa: E402
                             preset_matches)

TOL = 1e-5  # JUCE passes values as float32

# Exact normalized values from the spec (decoded from the user's FL project). Not listed = default.
EXPECTED = {
    "Default": {},
    "Type Alpha": dict(stages=1.0, quality=1.0, drive=0.867857, crunch=0.435, punch=0.393333, output=0.475,
                       trig_sens=0.505,  # LFO 1 below: CAPACITOR_SPEC 8.3 (Crunch, Saw Up, 50 %, Fade 100 %)
                       lfo1_target=0.714286, lfo1_shape=0.666667, lfo1_depth=0.5, lfo1_fade=1.0),
    "Type Beta": dict(stages=1.0, style=0.5, quality=1.0, drive=0.492857, tone=0.251256, crunch=0.395, mud=1.0,
                      punch=0.235, reso=1.0, punch_time=0.541025, sub_decay=0.155172, sub_hold=0.275, sub_slide=0.3,
                      dens_start=0.2, dens_end=0.542857, dens_rise_from=0.2, dens_rise_to=0.355, tail_fade=0.47,
                      trig_sens=0.53, lfo1_target=0.714286, lfo1_rate=1.0, lfo1_depth=1.0, lfo1_fade=0.365,
                      lfo1_shape=0.333333,  # Triangle (Default = Sine since v0.13.0)
                      lfo2_target=0.285714, lfo2_rate=1.0, lfo2_depth=1.0, lfo2_fade=1.0),
}

PRESET_RIGHT_XY = (840, 28)  # header preset selector, right part = next
PRESET_LEFT_XY = (712, 28)   # left 30 % = previous
DIST_XY = (300, 116)         # "DIST TYPE" selector (CAPACITOR tab) -> makes the preset "edited"
RESET_XY = (932, 28)

fails = []


def check(cond, msg):
    print(("  ok    " if cond else "  FAIL  ") + msg)
    if not cond:
        fails.append(msg)


def diff_kick(got, want):
    """Names of preset params (sound + CAPACITOR macros / anchors) where got != want (beyond TOL)."""
    return [spec.PARAMS[i][0] for i in spec.PRESET_PARAMS if abs(got[i] - want[i]) > TOL]


# ---- 1. Python mirror vs spec ---------------------------------------------------------------
print("1. Python mirror (kicklab/presets.py) vs spec 3.3 + 3.4")
defaults = spec.defaults_norm()
for name, exp in EXPECTED.items():
    want = defaults.copy()
    for k, v in exp.items():
        want[spec.INDEX[k]] = v
    got = apply_preset(name)
    bad = diff_kick(got, want)
    check(not bad, f"{name}: all {len(spec.PRESET_PARAMS)} preset params match" + (f" (differ: {bad})" if bad else ""))
    check(preset_matches(name, got), f"{name}: preset_matches() = True right after loading")
    edited = got.copy()
    edited[spec.INDEX["drive"]] += 0.01
    check(not preset_matches(name, edited), f"{name}: preset_matches() = False after a knob change")
check(list(PRESETS) == spec.PRESETS, "preset names = spec.PRESETS")

# ---- 2. Real plugin, real editor clicks -------------------------------------------------------
print("2. Plugin editor: click the preset selector")
plugin = se.pedalboard.load_plugin(str(se.DLL))
params = list(plugin.parameters.values())
check(len(params) == spec.NUM, f"param count {len(params)} == spec {spec.NUM}")
I_PRESET, I_SMASH = spec.INDEX["preset"], spec.INDEX["sssmash"]
close = threading.Event()
snaps = {}


def values():
    return [p.raw_value for p in params]


def steps():
    time.sleep(2.5)
    win = se.find_window()
    child = se.find_plugin_child(win)
    snaps["start"] = values()                  # SSSMASH! on by default: presets must not touch it
    for label, xy in [("next1", PRESET_RIGHT_XY), ("next2", PRESET_RIGHT_XY), ("prev", PRESET_LEFT_XY)]:
        se.click(child, *xy)
        time.sleep(0.6)
        snaps[label] = values()
    se.capture(win).save(se.ROOT / "lab/out/editor_preset.png")
    se.goto(child)                             # CAPACITOR tab
    se.click(child, *DIST_XY)                  # edit a switch -> "edited" dot
    time.sleep(0.6)
    snaps["edited"] = values()
    se.capture(win).save(se.ROOT / "lab/out/editor_preset_edited.png")
    se.click(child, *RESET_XY)
    time.sleep(0.4)
    se.click(child, *RESET_XY)
    time.sleep(0.6)
    snaps["reset"] = values()
    close.set()


threading.Thread(target=steps, daemon=True).start()
plugin.show_editor(close)

if "start" in snaps:
    check(snaps["start"][I_SMASH] == 1.0, "start: SSSMASH! on by default (CAPACITOR_SPEC 8.1)")
for label, name in [("next1", "Type Alpha"), ("next2", "Type Beta"), ("prev", "Type Alpha"), ("reset", "Default")]:
    got = snaps.get(label)
    if got is None:
        check(False, f"{label}: no values captured (editor/click failed)")
        continue
    bad = diff_kick(got, apply_preset(name))
    check(not bad, f"{label} -> {name}: all sound params match" + (f" (differ: {bad})" if bad else ""))
    check(abs(got[I_PRESET] - spec.to_norm(I_PRESET, spec.PRESETS.index(name))) < TOL, f"{label}: Preset param = {name}")
    check(got[I_SMASH] == 1.0, f"{label}: SSSMASH! still on")
if "edited" in snaps:
    check(snaps["edited"][spec.INDEX["dist_type"]] != snaps["prev"][spec.INDEX["dist_type"]],
          "DIST TYPE click changed the sound (header shows the edited dot: see lab/out/editor_preset_edited.png)")
    check(not preset_matches("Type Alpha", snaps["edited"]), "edited state != Type Alpha")

# ---- 3. Host / project load sets "Preset" -> must NOT re-apply ---------------------------------
print("3. Host sets the Preset param (like a project load)")
before = values()
params[I_PRESET].raw_value = 1.0  # "Type Beta"
time.sleep(0.2)
after = values()
check(abs(after[I_PRESET] - 1.0) < TOL, "Preset param = Type Beta")
check(not diff_kick(after, before), "sound params unchanged (preset not re-applied)")

# ---- 4. OTT presets + SANATORIUM tab (Part 5) ------------------------------------------------
print("4. OTT presets (SANATORIUM tab)")
SPEC_OTT = [  # SANATORIUM_SPEC §3.1, exact normalized values
    [1.0, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.33],
    [1.0, 0.5, 0.5, 0.5, 0.5, 0.5, 0.0, 0.51, 0.5, 0.5, 0.5, 0.15],
    [1.0, 0.5, 0.645, 0.5, 0.5, 0.896739, 1.0, 0.515, 0.5, 0.5, 0.5, 0.155],
]
check(list(OTT_PRESETS) == spec.OTT_PRESETS, "OTT preset names = spec.OTT_PRESETS")
check(bool((OTT_PRESETS["Default"] == SPEC_OTT).all()), "OTT preset Default = spec 3.1")
check(bool((spec.ott_raws(spec.defaults_norm()) == SPEC_OTT).all()), "OTT param defaults = spec 3.1")
check(ott_preset_matches("Default", apply_ott_preset("Default")), "ott_preset_matches() after loading")
I_OTT_STAGE, I_OTT_PRESET = spec.INDEX["ott_stage"], spec.INDEX["ott_preset"]
I_D2, I_D3 = spec.ott_param(1, "depth"), spec.ott_param(2, "in_gain")

OTT_STAGE2_XY = (344, 187)  # OTT STAGE switch, middle segment
OTT_PRESET_XY = (140, 187)  # OTT PRESET selector pill (1 option: a click reloads it)
close2 = threading.Event()
snaps2 = {}


def ott_steps():
    time.sleep(2.5)
    win = se.find_window()
    child = se.find_plugin_child(win)
    se.goto(child, se.SAN_TAB_XY)
    se.click(child, *OTT_STAGE2_XY)
    time.sleep(0.6)
    snaps2["stage2"] = values()
    params[I_D2].raw_value = 0.5   # host / automation moves two OTT knobs -> "edited" dot
    params[I_D3].raw_value = 0.9
    time.sleep(0.6)
    se.capture(win).save(se.ROOT / "lab/out/editor_ott_edited.png")
    snaps2["edited"] = values()
    se.click(child, *RESET_XY)     # RESET = kick sound + OTT knobs (CAPACITOR_SPEC 8.2)
    time.sleep(0.4)
    se.click(child, *RESET_XY)
    time.sleep(0.6)
    snaps2["reset"] = values()
    params[I_D2].raw_value = 0.5   # edit again -> OTT PRESET click must reload
    time.sleep(0.4)
    snaps2["edited2"] = values()
    se.click(child, *OTT_PRESET_XY)
    time.sleep(0.6)
    snaps2["reload"] = values()
    se.capture(win).save(se.ROOT / "lab/out/editor_ott.png")
    close2.set()


threading.Thread(target=ott_steps, daemon=True).start()
plugin.show_editor(close2)
s2, ed, rs, ed2, rl = (snaps2.get(k) for k in ("stage2", "edited", "reset", "edited2", "reload"))
if None in (s2, ed, rs, ed2, rl):
    check(False, "OTT steps: no values captured (editor/click failed)")
else:
    check(abs(s2[I_OTT_STAGE] - 0.5) < TOL, "OTT STAGE click -> OTT 2 (see lab/out/editor_ott_edited.png)")
    check(not ott_preset_matches("Default", ed), "edited OTT state != OTT preset Default")
    check(ott_preset_matches("Default", rs), "RESET -> all 36 OTT values = Default (CAPACITOR_SPEC 8.2)")
    check(abs(rs[I_OTT_STAGE] - 0.5) < TOL, "RESET keeps the OTT stage")
    check(rs[I_SMASH] == ed[I_SMASH] and rs[spec.INDEX["hysteria"]] == ed[spec.INDEX["hysteria"]],
          "RESET keeps SSSMASH! + HYSTERIA")
    check(not ott_preset_matches("Default", ed2), "edited again != OTT preset Default")
    check(ott_preset_matches("Default", rl), "OTT PRESET click -> all 36 OTT values = Default")
    check(abs(rl[I_OTT_PRESET]) < TOL and abs(rl[I_OTT_STAGE] - 0.5) < TOL, "OTT Preset = Default, stage kept")
    check(not diff_kick(rl, rs), "OTT preset does not touch the kick sound params")

# ---- 5. Hysteria Preset selector (Part 6) ------------------------------------------------------
print("5. Hysteria Preset (SANATORIUM tab, HYSTERIA card)")
I_HP, I_HYST = spec.INDEX["hysteria_preset"], spec.INDEX["hysteria"]
HYST_PRESET_RIGHT_XY = (140, 603)  # pill right part = next
HYST_PRESET_LEFT_XY = (52, 603)    # left 30 % = previous
params[I_HP].raw_value = float(spec.defaults_norm()[I_HP])
close3 = threading.Event()
snaps3 = {}


def hyst_steps():
    time.sleep(2.5)
    win = se.find_window()
    child = se.find_plugin_child(win)
    se.goto(child, se.SAN_TAB_XY)
    snaps3["start"] = values()
    se.click(child, *HYST_PRESET_RIGHT_XY)
    time.sleep(0.6)
    snaps3["next"] = values()
    se.capture(win).save(se.ROOT / "lab/out/editor_hysteria_preset.png")
    se.click(child, *HYST_PRESET_LEFT_XY)
    time.sleep(0.6)
    snaps3["prev"] = values()
    se.click(child, *HYST_PRESET_RIGHT_XY)  # -> Default again, then RESET must keep it
    time.sleep(0.4)
    se.click(child, *RESET_XY)
    time.sleep(0.4)
    se.click(child, *RESET_XY)
    time.sleep(0.6)
    snaps3["reset"] = values()
    close3.set()


threading.Thread(target=hyst_steps, daemon=True).start()
plugin.show_editor(close3)
hp = lambda name: spec.to_norm(I_HP, spec.PRESETS.index(name))  # noqa: E731
st, nx, pv, rs3 = (snaps3.get(k) for k in ("start", "next", "prev", "reset"))
if None in (st, nx, pv, rs3):
    check(False, "Hysteria steps: no values captured (editor/click failed)")
else:
    check(abs(st[I_HP] - hp("Type Beta")) < TOL, "start: Hysteria Preset = Type Beta (default)")
    check(abs(nx[I_HP] - hp("Default")) < TOL, "click next -> Default (wraps; see lab/out/editor_hysteria_preset.png)")
    check(abs(pv[I_HP] - hp("Type Beta")) < TOL, "click prev -> Type Beta")
    check(not diff_kick(nx, st) and not diff_kick(pv, st), "Hysteria Preset does not touch the kick sound params")
    check(nx[I_HYST] == st[I_HYST] and nx[I_PRESET] == st[I_PRESET], "HYSTERIA toggle + kick Preset unchanged")
    check(abs(rs3[I_HP] - hp("Default")) < TOL, "RESET keeps the Hysteria Preset")

print("RESULT:", "PASS" if not fails else f"FAIL ({len(fails)})")
sys.exit(0 if not fails else 1)
