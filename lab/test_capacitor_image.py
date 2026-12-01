"""Capacitor image test (CAPACITOR_SPEC Part 6): the plugin draws what the Python preview draws.

Real editor (pedalboard), knobs set by the host, screenshot of the image rect vs kicklab.capimage.render()
(same art, same baked mask, same theme.h numbers). LFO 1 target Off -> rays steady (no flicker) for the compare.

1. 5 knob sets: default, TOK min + LENGTH min (endless mirror-tiled rays), TOK max + BODY max, BODY min + TONE min
   + AGGRO min, TONE max + AGGRO max + other Root. Mean pixel difference must be small.
2. WOBBLE flicker: LFO 1 target Tone + WOBBLE 100 % -> the rays change between two frames.
   Target Off -> two frames are the same.

Run (Windows Python):
  uv run --no-project --python 3.12 --with pedalboard --with pillow --with numpy python lab/test_capacitor_image.py
"""
import sys
import threading
import time
from pathlib import Path

import numpy as np
from PIL import Image

sys.path.insert(0, str(Path(__file__).parent))
import screenshot_editor as se  # noqa: E402  (window + click helpers)
from kicklab import capimage as ci  # noqa: E402
from kicklab import spec  # noqa: E402

MAX_MEAN_DIFF = 3.0  # 0..255, whole 480 x 480 rect (resampling differs a little: D2D vs PIL bicubic)
OUT = se.ROOT / "lab" / "out"
L, T, R, B = ci.IMAGE_RECT

# (name, host plain values). Python knobs = the plain values the host REALLY sent (see host_set).
CASES = [
    ("default", {}),
    ("tok min + length min (tiled)", dict(tok=0.0, length=25.0)),
    ("tok max + body max", dict(tok=24.0, body=100.0)),
    ("body min + tone min + aggro min", dict(body=0.0, tone=500.0, aggro=0.0)),
    ("tone max + aggro max + root D#", dict(tone=1000.0, aggro=100.0, root=3)),
]
sent = {}  # case name -> {key: plain value sent}

plugin = se.pedalboard.load_plugin(str(se.DLL))
params = list(plugin.parameters.values())
I = spec.INDEX
DEFAULTS = {k: spec.PARAMS[I[k]][5] for k in ("output", "tok", "length", "body", "tone", "aggro", "root", "wobble")}
shots, flick = {}, {}
fails = []
close = threading.Event()


def check(ok, msg):
    print(("  PASS  " if ok else "  FAIL  ") + msg)
    if not ok:
        fails.append(msg)


def host_set(key, plain):
    """Returns the plain value really sent (pedalboard: exactly 0.0 does not arrive -> 0.01)."""
    n = float(spec.to_norm(I[key], plain))
    n = 0.01 if n == 0.0 else n
    params[I[key]].raw_value = n
    return float(spec.to_plain(I[key], n))


def knobs_of(v):
    """Host plain values -> capimage knobs (effective = host: the test leaves the anchors at 50 %)."""
    return dict(tok_db=v["tok"], length=v["length"], body=v["body"] / 100.0, tone_hz=v["tone"],
                aggro=v["aggro"] / 100.0, root=int(v["root"]), lfo1_target_off=True)


def refresh(child):
    """Host changes come from a non-UI thread: views repaint on the next UI event -> switch tabs."""
    time.sleep(0.4)
    se.goto(child, se.KICK_TAB_XY)
    se.goto(child)
    time.sleep(0.5)


def rect(win):
    return np.asarray(se.capture(win).crop((L, T, R, B)).convert("RGB"), dtype=np.int32)


def steps():
    time.sleep(2.5)
    win = se.find_window()
    child = se.find_plugin_child(win)
    host_set("lfo1_target", 0)  # Off -> no flicker
    for name, host in CASES:
        sent[name] = {k: host_set(k, host.get(k, v)) for k, v in DEFAULTS.items()}
        refresh(child)
        shots[name] = rect(win)
    # Flicker: steady when Off ...
    for k, v in DEFAULTS.items():
        host_set(k, v)
    host_set("wobble", 100.0)
    refresh(child)
    a = rect(win)
    time.sleep(0.23)
    flick["off"] = float(np.abs(rect(win) - a).mean())
    # ... alive when LFO 1 targets Tone (WOBBLE 100 % -> depth 100 %). Several frames: take the biggest change.
    host_set("lfo1_target", spec.LFO_TARGETS.index("Tone"))
    refresh(child)
    a = rect(win)
    diffs = []
    for _ in range(6):
        time.sleep(0.11)
        diffs.append(float(np.abs(rect(win) - a).mean()))
    flick["on"] = max(diffs)
    close.set()


print("Capacitor image: plugin vs Python preview")
threading.Thread(target=steps, daemon=True).start()
plugin.show_editor(close)

layers = ci.load_layers()
for idx, (name, _) in enumerate(CASES):
    if name not in shots:
        check(False, f"{name}: no screenshot (editor failed)")
        continue
    py = ci.render(knobs_of(sent[name]), ci.IMAGE_SIZE, layers).astype(np.int32)
    d = np.abs(shots[name] - py)
    slug = f"{idx}_{name.split(' ')[0]}"
    Image.fromarray(np.concatenate([shots[name], py], axis=1).astype(np.uint8)).save(OUT / f"capimg_{slug}.png")
    check(d.mean() < MAX_MEAN_DIFF, f"{name:34s} mean diff {d.mean():5.2f}  (99 % {np.percentile(d, 99):5.1f})")
if flick:
    check(flick["off"] < 0.2, f"LFO 1 target Off: rays steady (frame diff {flick['off']:.2f})")
    check(flick["on"] > 0.5, f"LFO 1 -> Tone, WOBBLE 100 %: rays flicker (frame diff {flick['on']:.2f})")
else:
    check(False, "flicker steps did not run")
print("Side by side (plugin | Python): lab/out/capimg_*.png")
print("RESULT:", "PASS" if not fails else f"FAIL ({len(fails)})")
sys.exit(0 if not fails else 1)
