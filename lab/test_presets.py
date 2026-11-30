"""Kick presets test (docs/SANATORIUM_SPEC.md Part 2).

1. Python mirror (kicklab/presets.py) = the exact values recorded in the spec (§3.3, §3.4).
2. Real plugin: click the header preset selector in the editor -> the host sees exactly those values.
   Also: SSSMASH! is not touched, RESET = Default, and a host/project value change of "Preset"
   does NOT re-apply the preset (saved knobs win).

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
from kicklab.presets import PRESETS, apply_preset, preset_matches  # noqa: E402

TOL = 1e-5  # JUCE passes values as float32

# Exact normalized values from the spec (decoded from the user's FL project). Not listed = default.
EXPECTED = {
    "Default": {},
    "Type Alpha": dict(stages=1.0, quality=1.0, drive=0.867857, crunch=0.435, punch=0.393333, output=0.475,
                       trig_sens=0.505),
    "Type Beta": dict(stages=1.0, style=0.5, quality=1.0, drive=0.492857, tone=0.251256, crunch=0.395, mud=1.0,
                      punch=0.235, reso=1.0, punch_time=0.541025, sub_decay=0.155172, sub_hold=0.275, sub_slide=0.3,
                      dens_start=0.2, dens_end=0.542857, dens_rise_from=0.2, dens_rise_to=0.355, tail_fade=0.47,
                      trig_sens=0.53, lfo1_target=0.714286, lfo1_rate=1.0, lfo1_depth=1.0, lfo1_fade=0.365,
                      lfo2_target=0.285714, lfo2_rate=1.0, lfo2_depth=1.0, lfo2_fade=1.0),
}

PRESET_RIGHT_XY = (840, 28)  # header preset selector, right part = next
PRESET_LEFT_XY = (712, 28)   # left 30 % = previous
DIST_XY = (300, 116)         # "DIST TYPE" selector (KICK tab) -> makes the preset "edited"
RESET_XY = (932, 28)
SMASH_XY = (112, 720)

fails = []


def check(cond, msg):
    print(("  ok    " if cond else "  FAIL  ") + msg)
    if not cond:
        fails.append(msg)


def diff_kick(got, want):
    """Names of sound params where got != want (beyond TOL)."""
    return [spec.PARAMS[i][0] for i in range(spec.NUM_KICK) if abs(got[i] - want[i]) > TOL]


# ---- 1. Python mirror vs spec ---------------------------------------------------------------
print("1. Python mirror (kicklab/presets.py) vs spec 3.3 + 3.4")
defaults = spec.defaults_norm()
for name, exp in EXPECTED.items():
    want = defaults.copy()
    for k, v in exp.items():
        want[spec.INDEX[k]] = v
    got = apply_preset(name)
    bad = diff_kick(got, want)
    check(not bad, f"{name}: all {spec.NUM_KICK} sound params match" + (f" (differ: {bad})" if bad else ""))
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
    se.click(child, *SMASH_XY)                 # SSSMASH! on: presets must not touch it
    time.sleep(0.4)
    for label, xy in [("next1", PRESET_RIGHT_XY), ("next2", PRESET_RIGHT_XY), ("prev", PRESET_LEFT_XY)]:
        se.click(child, *xy)
        time.sleep(0.6)
        snaps[label] = values()
    se.capture(win).save(se.ROOT / "lab/out/editor_preset.png")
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

print("RESULT:", "PASS" if not fails else f"FAIL ({len(fails)})")
sys.exit(0 if not fails else 1)
