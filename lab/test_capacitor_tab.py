"""CAPACITOR tab test (docs/CAPACITOR_SPEC.md Part 3): the 1:1 controls move the SAME params as INNER WORKINGS.

Real editor, real mouse drags / clicks (PostMessage):
1. CAPACITOR: drag TOK, LENGTH, OUTPUT dial -> host value moves by the drag (200 px = full knob travel).
2. CAPACITOR TONE = expert range only (500 ... 1000 Hz, log): a drag moves the param by drag x zone width,
   the value stays inside 500 ... 1000 Hz.
3. Shape switch: SAW UP / SINE click -> LFO1 Shape = Saw Up / Sine. Triangle (host) -> nothing lit (screenshot).
4. TONE set to 300 Hz by the host -> knob at its end, value text "outside" (screenshot). A drag from there
   starts at 500 Hz.
5. INNER WORKINGS > KICK: drag TOK -> host value moves, and the CAPACITOR TOK knob shows it (pixels change).
6. Switches row: DIST TYPE click on CAPACITOR = the same param as on the KICK tab.

Run (Windows Python):
  uv run --no-project --python 3.12 --with pedalboard --with pillow --with numpy python lab/test_capacitor_tab.py
"""
import sys
import threading
import time
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).parent))
import screenshot_editor as se  # noqa: E402  (window + click helpers)
from kicklab import spec  # noqa: E402

user32 = se.user32
DRAG_FULL = 200.0  # px for the full knob travel (Theme::Knob::dragPixelsFullRange)
TOL = 0.012        # drag steps are whole pixels; JUCE passes float32

# CAPACITOR coords (Theme::Layout capKnobCell: knob center = cell top + 16 + 4 + 40)
TOK_XY = (104, 391)
TONE_XY = (104, 551)
LENGTH_XY = (904, 391)
OUTPUT_XY = (396, 700)
SINE_XY = (869, 622)
SAWUP_XY = (939, 622)
DIST_XY = (300, 116)
TOK_VALUE_BOX = (40, 435, 170, 455)  # CAPACITOR TOK value text
KICK_TOK_XY = (264, 464)             # INNER WORKINGS > KICK, SOUND card row 1 col 1

fails = []


def check(ok, msg):
    print(("  PASS  " if ok else "  FAIL  ") + msg)
    if not ok:
        fails.append(msg)


def drag(hwnd, x, y, dy):
    """Press at (x, y), move by dy px (negative = up = more) in 2 px steps, release."""
    lp = lambda x_, y_: (int(y_) << 16) | int(x_)  # noqa: E731
    user32.PostMessageW(hwnd, 0x0201, 1, lp(x, y))  # WM_LBUTTONDOWN
    time.sleep(0.05)
    step = -2 if dy < 0 else 2
    for k in range(step, dy + step, step):
        user32.PostMessageW(hwnd, 0x0200, 1, lp(x, y + k))  # WM_MOUSEMOVE, MK_LBUTTON
        time.sleep(0.01)
    user32.PostMessageW(hwnd, 0x0202, 0, lp(x, y + dy))  # WM_LBUTTONUP
    time.sleep(0.4)


plugin = se.pedalboard.load_plugin(str(se.DLL))
params = list(plugin.parameters.values())
I = spec.INDEX
w_tone = spec.P_WARP[I["tone"]]
A, B = float(w_tone[4]), float(w_tone[5])  # TONE zone = the CAPACITOR knob range (knob positions)
snaps = {}
close = threading.Event()


def v(key):
    return params[I[key]].raw_value


def steps():
    time.sleep(2.5)
    win = se.find_window()
    child = se.find_plugin_child(win)
    se.goto(child)  # CAPACITOR
    for key, xy, dy in [("tok", TOK_XY, -40), ("length", LENGTH_XY, 20), ("output", OUTPUT_XY, -20),
                        ("tone", TONE_XY, -40)]:
        before = v(key)
        drag(child, *xy, dy)
        snaps[key] = (before, v(key), -dy / DRAG_FULL)

    se.click(child, *SAWUP_XY)
    time.sleep(0.5)
    snaps["sawup"] = v("lfo1_shape")
    se.click(child, *SINE_XY)
    time.sleep(0.5)
    snaps["sine"] = v("lfo1_shape")

    params[I["lfo1_shape"]].raw_value = float(spec.to_norm(I["lfo1_shape"], 1))  # Triangle -> nothing lit
    params[I["tone"]].raw_value = float(spec.to_norm(I["tone"], 300.0))           # outside 500 ... 1000 Hz
    time.sleep(0.6)
    se.capture(win).save(se.ROOT / "lab/out/editor_capacitor_outside.png")
    drag(child, *TONE_XY, -20)
    snaps["tone_from_outside"] = v("tone")

    before = v("dist_type")
    se.click(child, *DIST_XY)
    time.sleep(0.5)
    snaps["dist"] = (before, v("dist_type"))

    box_before = np.asarray(se.capture(win).crop(TOK_VALUE_BOX), dtype=np.int32)
    se.goto(child, se.KICK_TAB_XY)
    before = v("tok")
    drag(child, *KICK_TOK_XY, -20)
    snaps["kick_tok"] = (before, v("tok"), 0.1)
    se.capture(win).save(se.ROOT / "lab/out/editor_capacitor_kick.png")
    se.goto(child)
    time.sleep(0.4)
    img = se.capture(win)
    img.save(se.ROOT / "lab/out/editor_capacitor_after.png")
    snaps["tok_box_diff"] = float(np.abs(np.asarray(img.crop(TOK_VALUE_BOX), dtype=np.int32) - box_before).mean())
    close.set()


print("CAPACITOR tab: 1:1 controls")
threading.Thread(target=steps, daemon=True).start()
plugin.show_editor(close)

if len(snaps) < 9:
    check(False, f"steps incomplete ({sorted(snaps)}): editor / click failed")
for key in ("tok", "length", "output"):
    if key in snaps:
        b, a, want = snaps[key]
        check(abs((a - b) - want) < TOL, f"CAPACITOR {key.upper()} drag: {b:.3f} -> {a:.3f} (want {want:+.3f})")
if "tone" in snaps:
    b, a, want = snaps["tone"]
    hz = spec.to_plain(I["tone"], a)
    check(abs((a - b) - want * (B - A)) < TOL,
          f"CAPACITOR TONE drag: param moves {a - b:+.4f} = drag x zone width {want * (B - A):+.4f}")
    check(500.0 - 1 <= hz <= 1000.0 + 1, f"TONE after drag = {hz:.0f} Hz, inside 500 ... 1000")
if "sawup" in snaps:
    check(abs(snaps["sawup"] - spec.to_norm(I["lfo1_shape"], 2)) < 1e-5, "SAW UP click -> LFO1 Shape = Saw Up")
    check(abs(snaps["sine"]) < 1e-5, "SINE click -> LFO1 Shape = Sine")
if "tone_from_outside" in snaps:
    hz = spec.to_plain(I["tone"], snaps["tone_from_outside"])
    want = 500.0 * 2 ** 0.1  # knob at 0 (= 500 Hz) + 20 px = 10 % of the log range
    check(abs(hz - want) < 8, f"TONE 300 Hz (outside) + drag -> {hz:.0f} Hz (want ~{want:.0f}, from the 500 Hz end)")
if "dist" in snaps:
    b, a = snaps["dist"]
    check(abs((a - b) - spec.to_norm(I["dist_type"], 1)) < 1e-5, "CAPACITOR DIST TYPE click -> next type")
if "kick_tok" in snaps:
    b, a, want = snaps["kick_tok"]
    check(abs((a - b) - want) < TOL, f"KICK tab TOK drag: {b:.3f} -> {a:.3f} (want {want:+.3f})")
    check(snaps["tok_box_diff"] > 1.0,
          f"CAPACITOR TOK value redrawn after the KICK edit (pixel diff {snaps['tok_box_diff']:.1f})")
print("Screenshots: lab/out/editor_capacitor_outside.png, editor_capacitor_after.png")
print("RESULT:", "PASS" if not fails else f"FAIL ({len(fails)})")
sys.exit(0 if not fails else 1)
