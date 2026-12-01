"""VU meters end to end (CAPACITOR_SPEC §6.1): processor -> Data Exchange -> controller -> editor -> pixels.

Opens the real editor (CAPACITOR page), plays a kick loop through the plugin in ~real time from a second
thread, and reads the nixie column + peak lamp from window captures (PrintWindow). v0.16: the meter is a
nixie bargraph tube (UI_STYLE §6.15): "needle" = top of the lit orange column, rest = column out.
  1. silence before playing  -> column out (rest), lamp off
  2. while playing           -> column well above rest (both L and R), lamp lit in at least one capture
  3. after the audio stops   -> column falls back to rest (no frozen meter)
Writes lab/out/editor_meters.png (a capture while playing).

Run (Windows Python): uv run --with pedalboard --with pillow --with numba --with numpy python lab/test_meters_live.py
"""
import sys
import threading
import time
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).parent))
import screenshot_editor as se  # noqa: E402  (window helpers; does not load the plugin on import)
from kicklab import meter, synth  # noqa: E402
import pedalboard  # noqa: E402

FS = 44100.0
# Layout (theme.h): VU L = x 200..248, VU R = x 760..808, y 160..640. Face = bezel inset 5, from y 188 to 612.
VU_X = {"L": 200, "R": 760}
FACE_TOP, FACE_BOTTOM = 160 + 28, 640 - 28
SCALE_PAD = 16
TUBE_CX = 5 + 3 + 6  # Vu::faceInset + tubeX + tubeWidth / 2: the hot core line of the column

plugin = pedalboard.load_plugin(str(se.DLL))
close = threading.Event()
results = {}
fails = []


def check(name, ok, info=""):
    print(f"{'PASS' if ok else 'FAIL'}  {name}  {info}")
    if not ok:
        fails.append(name)


def needle_y(img, ch):
    """y of the top of the lit column (bright orange core on the tube center line); rest (scale bottom) if out."""
    x = VU_X[ch] + TUBE_CX
    a = np.asarray(img.convert("RGB")).astype(int)[FACE_TOP + 2:FACE_BOTTOM - 2, x - 1:x + 1]
    lit = ((a[..., 0] > 140) & (a[..., 1] > 60)).any(axis=1)
    rows = np.where(lit)[0]
    return float(FACE_BOTTOM - SCALE_PAD) if len(rows) == 0 else float(FACE_TOP + 2 + rows.min())


def lamp_on(img, ch):
    x, y = VU_X[ch] + 24, 160 + 14
    r, g, b = img.getpixel((x, y))
    return r > 180 and g > 90  # lit = Nixie core #FFD8A0 in the middle, off = Nixie glass #0B0705


def y_of_vu(vu):
    y0, y1 = FACE_BOTTOM - SCALE_PAD, FACE_TOP + SCALE_PAD
    return y0 + (y1 - y0) * meter.scale_pos(vu)


CHUNK = int(0.05 * FS)


def player(stop_evt):
    """Feed the plugin a kick loop in 50 ms chunks at about real time (like a host)."""
    x = np.tile(synth.kick_loop(FS, 120.0, hits=4), 20).astype(np.float32)  # pedalboard sends 120 BPM
    x = np.stack([x, x])
    n = CHUNK
    t0 = time.perf_counter()
    for k, i in enumerate(range(0, x.shape[1] - n, n)):
        if stop_evt.is_set():
            break
        plugin.process(x[:, i:i + n], FS, reset=False)
        ahead = (k + 1) * 0.05 - (time.perf_counter() - t0)
        if ahead > 0:
            time.sleep(ahead)


def run():
    time.sleep(2.5)
    hwnd = se.find_window()
    if not hwnd:
        print("window not found")
        fails.append("window")
        close.set()
        return
    # 1. rest
    img = se.capture(hwnd)
    rest = {ch: needle_y(img, ch) for ch in VU_X}
    want_rest = FACE_BOTTOM - SCALE_PAD
    for ch in VU_X:
        check(f"rest {ch}", rest[ch] is not None and abs(rest[ch] - want_rest) <= 3, f"y {rest[ch]} (want ~{want_rest:.0f})")
    # 2. play
    stop_evt = threading.Event()
    th = threading.Thread(target=player, args=(stop_evt,), daemon=True)
    th.start()
    time.sleep(1.5)
    ys = {"L": [], "R": []}
    lamps = 0
    for k in range(24):
        img = se.capture(hwnd)
        if k == 12:
            img.save(se.ROOT / "lab/out/editor_meters.png")
        for ch in VU_X:
            y = needle_y(img, ch)
            if y is not None:
                ys[ch].append(y)
        lamps += any(lamp_on(img, ch) for ch in VU_X)
        time.sleep(0.04)
    stop_evt.set()
    th.join()
    for ch in VU_X:
        top = min(ys[ch]) if ys[ch] else None
        check(f"playing {ch}: needle up", top is not None and top < y_of_vu(-12.0),
              f"highest y {top} (-12 VU = {y_of_vu(-12.0):.0f}, 0 VU = {y_of_vu(0.0):.0f}, rest = {want_rest})")
    check("peak lamp blinks", lamps > 0, f"lit in {lamps} / 24 captures")
    # 3. stop -> falls back
    time.sleep(1.8)
    img = se.capture(hwnd)
    for ch in VU_X:
        y = needle_y(img, ch)
        check(f"after stop {ch}: back to rest", y is not None and abs(y - want_rest) <= 3, f"y {y}")
    close.set()


# Activate on THIS (UI) thread first, like FL does (VST3: setActive is a UI-thread call). The SDK's Data
# Exchange fallback starts a Windows timer on the thread that calls setActive; pedalboard would otherwise
# activate from the player thread, which has no message loop -> no meter data. Same chunk size later
# (reset=False) = no re-activation.
plugin.process(np.zeros((2, CHUNK), np.float32), FS, reset=True)
threading.Thread(target=run, daemon=True).start()
plugin.show_editor(close)
print("\nALL PASS" if not fails else f"\nFAILED: {fails}")
sys.exit(1 if fails else 0)
