"""CAPACITOR macros test (docs/CAPACITOR_SPEC.md Part 4, §4.1 - §4.4).

1. Python math (kicklab/macros.py): anchor lerp end points, anchor point, log (Q) + step index (LFO Rate),
   a = 0 / 1 edges, re-anchor, presets = identity. (C++ macros.h = macros.py: test_plugin_vs_proto macro cases.)
2. Real editor, real drags / clicks (PostMessage):
   a. CAPACITOR AGGRO drag -> only the macro param moves in the host (children + anchors untouched
      = FL records only the macro).
   b. INNER WORKINGS > KICK DRIVE drag (AGGRO moved) -> knob starts at the EFFECTIVE value:
      host Drive = effective before + drag, anchor Drive = AGGRO now, AGGRO stays.
   c. MOD tab LFO1 DEPTH drag + LFO1 RATE click (WOBBLE moved) -> same re-anchor for a knob and a list.
   d. Host sets LFO1 Target Off -> WOBBLE label changes ("WOBBLE · OFF", muted; screenshot).
   e. Header preset click / RESET -> macros + anchors all back to 50 %.
3. Saved state: an old project (state without the macro params) loads with macros + anchors at 50 % and
   sounds the same as before; a new state round-trips v_a + anchors exactly (save does not "bake" macros).

Run (Windows Python):
  uv run --no-project --python 3.12 --with pedalboard --with pillow --with numba --with numpy python lab/test_macros.py
"""
import math
import struct
import sys
import threading
import time
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).parent))
import screenshot_editor as se  # noqa: E402  (window + click helpers)
from kicklab import macros, presets, sanatorium, spec, synth  # noqa: E402

I = spec.INDEX
TOL = 0.012   # drag steps are whole pixels; JUCE passes float32
EPS = 1e-5
fails = []


def check(ok, msg):
    print(("  PASS  " if ok else "  FAIL  ") + msg)
    if not ok:
        fails.append(msg)


def plain(key, params):
    return spec.to_plain(I[key], float(params[I[key]]))


def eff_plain(key, params):
    return spec.to_plain(I[key], macros.effective(params)[I[key]])


# ---- 1. Python math ----------------------------------------------------------------------------
print("1. Anchor lerp math (kicklab/macros.py)")
d = spec.defaults_norm()
check(np.array_equal(macros.effective(d), d), "defaults: effective = params (bit for bit)")
for name in spec.PRESETS:
    p = presets.apply_preset(name)
    check(np.array_equal(macros.effective(p), p), f"preset {name}: effective = params (macros + anchors 50 %)")

lo_ok = hi_ok = True
for child, macro, lo, hi in macros.CHILDREN:
    for m, want in ((0, lo), (100, hi)):
        got = eff_plain(child, spec.make_params(**{macro: m}))
        ok = abs(got - want) < 1e-6 * max(1.0, abs(want))
        lo_ok &= ok or m == 100
        hi_ok &= ok or m == 0
check(lo_ok, "macro 0 % -> every child at its range low end")
check(hi_ok, "macro 100 % -> every child at its range high end")

p = spec.make_params(aggro=30, anc_drive=0.3, drive=50)
check(abs(eff_plain("drive", p) - 50) < 1e-9, "m = a (30 %) -> child = v_a exactly")
p = spec.make_params(aggro=15, anc_drive=0.3, drive=50)
check(abs(eff_plain("drive", p) - 25) < 1e-9, "m = a / 2 -> halfway between low end (0) and v_a (50)")
p = spec.make_params(body=25)
check(abs(eff_plain("reso", p) - math.sqrt(2 * 3)) < 1e-9, "Reso (log): BODY 25 % = geometric mean of Q 2 and Q 3")
p = spec.make_params(wobble=60)
r = eff_plain("lfo1_rate", p)
check(r == round(r) and r == 4, f"LFO Rate: step index lerp, rounded (WOBBLE 60 % -> {spec.LFO_RATES[int(r)]})")
p = spec.make_params(aggro=40, anc_drive=0.0, drive=80)
check(abs(eff_plain("drive", p) - (80 + 20 * 0.4)) < 1e-9, "anchor a = 0: line v_a -> high end (no divide by 0)")
p = spec.make_params(aggro=40, anc_drive=1.0, drive=80)
check(abs(eff_plain("drive", p) - 80 * 0.4) < 1e-9, "anchor a = 1: line low end -> v_a (no divide by 0)")
p = spec.make_params(aggro=100, punch=20)
check(abs(eff_plain("punch", p) - 12) < 1e-9, "child outside the macro range (Punch 20 dB): line still ends at 12 dB")
p = spec.make_params(aggro=70)
e_before = macros.effective(p)
q = macros.reanchor(p, I["drive"], 0.3)
check(abs(macros.effective(q)[I["drive"]] - 0.3) < 1e-12 and q[I["anc_drive"]] == p[I["aggro"]],
      "re-anchor: effective = the new value, anchor = macro now")
check(np.array_equal(macros.effective(q)[[I["punch"], I["crunch"]]], e_before[[I["punch"], I["crunch"]]]),
      "re-anchor Drive does not move Punch / Crunch")

# ---- 2. Real editor ----------------------------------------------------------------------------
print("2. Real editor: macro drags, INNER WORKINGS re-anchor, presets / RESET")
AGGRO_XY = (104, 231)          # CAPACITOR left card, row 0
WOBBLE_LABEL = (834, 485, 974, 503)  # CAPACITOR WOBBLE label box
KICK_DRIVE_XY = (104, 464)     # INNER WORKINGS > KICK, SOUND row 1 col 0
LFO1_DEPTH_XY = (264, 602)     # INNER WORKINGS > MOD, LFO 1 card, Depth knob
LFO1_RATE_NEXT_XY = (176, 618)  # LFO 1 RATE selector pill, right part = next
PRESET_NEXT_XY = (840, 28)
RESET_XY = (932, 28)

plugin = se.pedalboard.load_plugin(str(se.DLL))
params = list(plugin.parameters.values())
check(len(params) == spec.NUM, f"param count {len(params)} == spec {spec.NUM}")
snaps = {}
close = threading.Event()


def values():
    return np.array([p.raw_value for p in params], dtype=np.float64)


def drag(hwnd, x, y, dy):
    lp = lambda x_, y_: (int(y_) << 16) | int(x_)  # noqa: E731
    se.user32.PostMessageW(hwnd, 0x0201, 1, lp(x, y))
    time.sleep(0.05)
    step = -2 if dy < 0 else 2
    for k in range(step, dy + step, step):
        se.user32.PostMessageW(hwnd, 0x0200, 1, lp(x, y + k))
        time.sleep(0.01)
    se.user32.PostMessageW(hwnd, 0x0202, 0, lp(x, y + dy))
    time.sleep(0.4)


def steps():
    time.sleep(2.5)
    win = se.find_window()
    child = se.find_plugin_child(win)
    se.goto(child)  # CAPACITOR
    snaps["start"] = values()
    drag(child, *AGGRO_XY, -40)
    snaps["aggro"] = values()

    se.goto(child, se.KICK_TAB_XY)
    drag(child, *KICK_DRIVE_XY, -20)
    snaps["drive"] = values()

    params[I["wobble"]].raw_value = 0.8
    time.sleep(0.4)
    se.goto(child, se.MOD_TAB_XY)
    snaps["wob"] = values()
    drag(child, *LFO1_DEPTH_XY, -20)
    snaps["depth"] = values()
    se.click(child, *LFO1_RATE_NEXT_XY)
    time.sleep(0.5)
    snaps["rate"] = values()
    se.capture(win).save(se.ROOT / "lab/out/editor_macros_mod.png")

    se.goto(child)
    time.sleep(0.4)
    img = se.capture(win)
    img.save(se.ROOT / "lab/out/editor_macros.png")
    lab_before = np.asarray(img.crop(WOBBLE_LABEL), dtype=np.int32)
    # Off -> "WOBBLE · OFF", muted. Not 0.0: pedalboard does not pass an exact 0.0 on to the controller.
    params[I["lfo1_target"]].raw_value = 0.01
    time.sleep(0.3)
    # Host value set from this (non-UI) thread: the view is updated, the window repaints on the next UI event.
    se.goto(child, se.KICK_TAB_XY)
    se.goto(child)
    time.sleep(0.4)
    img = se.capture(win)
    img.save(se.ROOT / "lab/out/editor_macros_wobble_off.png")
    snaps["label_diff"] = float(np.abs(np.asarray(img.crop(WOBBLE_LABEL), dtype=np.int32) - lab_before).mean())

    se.click(child, *PRESET_NEXT_XY)  # Type Alpha
    time.sleep(0.6)
    snaps["preset"] = values()
    params[I["body"]].raw_value = 0.9  # move a macro + an anchor again, then RESET
    params[I["anc_sub"]].raw_value = 0.2
    time.sleep(0.3)
    se.click(child, *RESET_XY)
    time.sleep(0.4)
    se.click(child, *RESET_XY)
    time.sleep(0.6)
    snaps["reset"] = values()
    close.set()


threading.Thread(target=steps, daemon=True).start()
plugin.show_editor(close)

need = ["start", "aggro", "drive", "wob", "depth", "rate", "preset", "reset", "label_diff"]
if any(k not in snaps for k in need):
    check(False, f"steps incomplete ({sorted(snaps)}): editor / click failed")
else:
    s0, sa = snaps["start"], snaps["aggro"]
    check(abs(sa[I["aggro"]] - s0[I["aggro"]] - 0.2) < TOL, f"AGGRO drag: {s0[I['aggro']]:.3f} -> {sa[I['aggro']]:.3f}")
    others = [k for k in range(spec.NUM) if k != I["aggro"] and abs(sa[k] - s0[k]) > EPS]
    check(not others, "AGGRO drag changes ONLY the macro param in the host"
          + (f" (also: {[spec.PARAMS[k][0] for k in others]})" if others else ""))

    sd = snaps["drive"]
    want = macros.effective(sa)[I["drive"]] + 0.1
    check(abs(sd[I["drive"]] - want) < TOL,
          f"KICK DRIVE drag starts at the effective value: {sd[I['drive']]:.3f} (want {want:.3f})")
    check(abs(sd[I["anc_drive"]] - sa[I["aggro"]]) < EPS, "anchor Drive = AGGRO now")
    check(abs(sd[I["aggro"]] - sa[I["aggro"]]) < EPS, "AGGRO stays put")
    check(abs(macros.effective(sd)[I["drive"]] - sd[I["drive"]]) < EPS, "effective Drive = the knob value")
    moved = [k for k in range(spec.NUM) if k not in (I["drive"], I["anc_drive"]) and abs(sd[k] - sa[k]) > EPS]
    check(not moved, "nothing else moved" + (f" ({[spec.PARAMS[k][0] for k in moved]})" if moved else ""))

    sw, sdp, sr = snaps["wob"], snaps["depth"], snaps["rate"]
    want = macros.effective(sw)[I["lfo1_depth"]] + 0.1
    check(abs(sdp[I["lfo1_depth"]] - want) < TOL,
          f"MOD LFO1 DEPTH drag from the effective value: {sdp[I['lfo1_depth']]:.3f} (want {want:.3f})")
    check(abs(sdp[I["anc_lfo1_depth"]] - 0.8) < EPS, "anchor LFO1 Depth = WOBBLE (80 %)")
    r_eff = int(eff_plain("lfo1_rate", sdp))
    r_new = int(plain("lfo1_rate", sr))
    check(r_new == min(r_eff + 1, 6), f"LFO1 RATE click: effective {spec.LFO_RATES[r_eff]} -> next = "
          f"{spec.LFO_RATES[r_new]}")
    check(abs(sr[I["anc_lfo1_rate"]] - 0.8) < EPS, "anchor LFO1 Rate = WOBBLE (80 %)")
    check(snaps["label_diff"] > 1.0, f"LFO1 Target Off -> WOBBLE label redrawn (pixel diff {snaps['label_diff']:.1f})")

    for label, name in (("preset", "Type Alpha"), ("reset", "Default")):
        got = snaps[label]
        bad = [spec.PARAMS[k][0] for k in spec.PRESET_PARAMS if abs(got[k] - presets.preset_norm(name, k)) > EPS]
        check(not bad, f"{label} -> {name}: sound + macros + anchors = preset (all macros / anchors 50 %)"
              + (f" (differ: {bad})" if bad else ""))

# ---- 3. Saved state ----------------------------------------------------------------------------
print("3. Saved state: old project load + round trip")
B64 = ".ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+"  # JUCE MemoryBlock base64


def juce_b64(data):
    n = int.from_bytes(data, "little")
    chars = (len(data) * 8 + 5) // 6
    return f"{len(data)}." + "".join(B64[(n >> (6 * i)) & 63] for i in range(chars))


def juce_unb64(text):
    size, enc = text.split(".", 1)
    n = sum(B64.index(c) << (6 * i) for i, c in enumerate(enc))
    return n.to_bytes(int(size), "little")


def wrap_state(component):
    """JUCE VST3 host state: binary XML (magic 'VC2!' + size + XML + 0) with the IComponent chunk."""
    xml = (f'<?xml version="1.0" encoding="UTF-8"?> <VST3PluginState><IComponent>{juce_b64(component)}'
           f"</IComponent></VST3PluginState>").encode()
    return b"VC2!" + struct.pack("<I", len(xml) + 1) + xml + b"\x00"


def component_of(raw):
    xml = raw[8:].rstrip(b"\x00").decode()
    return juce_unb64(xml.split("<IComponent>")[1].split("</IComponent>")[0])


FS = 44100.0
x = synth.kick_loop(FS, 120.0, hits=4).astype(np.float32).astype(np.float64)

# Old project: v0.12 state = 81 values (no macros / anchors yet), some sound params moved.
old = spec.make_params(sssmash="Off", drive=88, punch=10.5, sub=4, lfo1_rate=5, lfo1_depth=40)
comp = struct.pack("<ii", 2, spec.MACRO_FIRST) + struct.pack(f"<{spec.MACRO_FIRST}d", *old[:spec.MACRO_FIRST])
fresh = se.pedalboard.load_plugin(str(se.DLL))
fresh.raw_state = wrap_state(comp)
fp = list(fresh.parameters.values())
got = np.array([p.raw_value for p in fp], dtype=np.float64)
check(np.all(np.abs(got[:spec.MACRO_FIRST] - old[:spec.MACRO_FIRST]) < EPS), "old project: saved values loaded")
check(np.all(np.abs(got[spec.MACRO_FIRST:] - 0.5) < EPS), "old project: macros + anchors = 50 %")
fresh.reset()
y = fresh.process(np.stack([x, x]).astype(np.float32), FS, reset=True).astype(np.float64)
l, r = sanatorium.render(x, old, FS, 120.0)
lat = sanatorium.latency(FS)
ref = np.concatenate([np.stack([l, r])[:, lat:], np.zeros((2, lat))], axis=1)
err = float(np.max(np.abs(y[:, 200:-400] - ref[:, 200:-400])))
check(err < 1e-3, f"old project sounds like the saved values (max |plugin - proto| = {err:.2e})")

# Round trip: macros moved + a hand edit -> save -> load into a new instance = the same host values.
for k, v in dict(aggro=0.8, body=0.25, wobble=0.6, anc_drive=0.3, drive=0.4).items():
    fp[I[k]].raw_value = v
fresh.process(np.zeros((2, 512), np.float32), FS, reset=False)  # host changes reach the processor here
saved = np.array([p.raw_value for p in fp], dtype=np.float64)
comp2 = component_of(fresh.raw_state)
vals = np.array(struct.unpack(f"<{spec.NUM}d", comp2[8:]))
check(struct.unpack("<ii", comp2[:8]) == (2, spec.NUM), f"state header = version 2, {spec.NUM} values")
check(np.all(np.abs(vals - saved) < EPS), "saved state = host values (v_a, not the effective values)")
again = se.pedalboard.load_plugin(str(se.DLL))
again.raw_state = fresh.raw_state
got2 = np.array([p.raw_value for p in again.parameters.values()], dtype=np.float64)
check(np.all(np.abs(got2 - saved) < EPS), "round trip: new instance has the same values (macros, anchors, v_a)")

print("Screenshots: lab/out/editor_macros.png, editor_macros_mod.png, editor_macros_wobble_off.png")
print("RESULT:", "PASS" if not fails else f"FAIL ({len(fails)})")
sys.exit(0 if not fails else 1)
