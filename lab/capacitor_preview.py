"""Capacitor image preview (CAPACITOR_SPEC §5.5): contact sheet with each knob at min / default / max.

Uses the real art + baked mask (run lab/gen_capacitor_mask.py first) and the mapping in kicklab/capimage.py
(numbers from source/ui/theme.h Theme::Capacitor). Tune theme.h -> run again -> look.

    uv.exe run --no-project --python 3.12 --with numpy --with pillow python lab\\capacitor_preview.py

Output: lab/out/capacitor_preview.png (sheet) + lab/out/capacitor_default.png (default, real size 480 px).
"""
import pathlib
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from kicklab import capimage as ci  # noqa: E402

OUT = ci.ROOT / "lab" / "out"
TILE = 320
PAD, LABEL_W, HEAD_H, CAP_H = 16, 150, 40, 26

# (row label, what it moves, [(caption, knobs) x 3])  knobs = effective values (capimage.DEFAULT_KNOBS keys)
ROWS = [
    ("TOK", "rays scale (endless)", [("0 dB", dict(tok_db=0.0)), ("8.4 dB", {}), ("24 dB", dict(tok_db=24.0))]),
    ("TONE", "hue (all)", [("500 Hz", dict(tone_hz=500.0)), ("700 Hz", {}), ("1000 Hz", dict(tone_hz=1000.0))]),
    ("BODY", "body sat + contrast", [("0 %", dict(body=0.0)), ("50 %", {}), ("100 %", dict(body=1.0))]),
    ("AGGRO", "skeleton opacity", [("0 %", dict(aggro=0.0)), ("50 %", {}), ("100 %", dict(aggro=1.0))]),
    ("LENGTH", "moves down", [("25 %", dict(length=25.0)), ("95 %", {}), ("100 %", dict(length=100.0))]),
    # WOBBLE: effective LFO 1 depth (wobble 0 % -> 0, 50 % -> preset 15 %, 100 % -> 100 %), deepest dip shown
    ("WOBBLE", "ray flicker, dip", [("0 %  steady", dict(lfo1_depth=0.0, phase=0.5)),
                                     ("50 %  (15 %)", dict(lfo1_depth=15.0, phase=0.5)),
                                     ("100 %", dict(lfo1_depth=100.0, phase=0.5))]),
]


def font(size):
    for f in [ci.ROOT / "resource" / "fonts" / "Federo-Regular.ttf"]:
        try:
            return ImageFont.truetype(str(f), size)
        except OSError:
            pass
    return ImageFont.load_default()


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    layers = ci.load_layers()
    ink, muted = (0xEF, 0xE2, 0xC8), (0xA0, 0x8A, 0x70)
    w = LABEL_W + 3 * (TILE + PAD) + PAD
    h = HEAD_H + len(ROWS) * (TILE + CAP_H + PAD) + PAD
    sheet = Image.new("RGB", (w, h), ci.theme_color("bgEdge"))
    d = ImageDraw.Draw(sheet)
    f_big, f_small = font(22), font(15)
    for c, name in enumerate(["min", "default", "max"]):
        d.text((LABEL_W + c * (TILE + PAD) + TILE // 2, HEAD_H // 2 + 4), name, fill=ink, font=f_big, anchor="mm")
    for r, (label, what, cells) in enumerate(ROWS):
        y = HEAD_H + r * (TILE + CAP_H + PAD)
        d.text((PAD, y + TILE // 2 - 12), label, fill=ink, font=f_big)
        d.text((PAD, y + TILE // 2 + 16), what, fill=muted, font=f_small)
        for c, (cap, knobs) in enumerate(cells):
            x = LABEL_W + c * (TILE + PAD)
            img = ci.render(knobs, ci.IMAGE_SIZE, layers)
            sheet.paste(Image.fromarray(img).resize((TILE, TILE), Image.LANCZOS), (x, y))
            d.text((x + TILE // 2, y + TILE + CAP_H // 2), cap, fill=muted, font=f_small, anchor="mm")
    sheet.save(OUT / "capacitor_preview.png")
    Image.fromarray(ci.render({}, ci.IMAGE_SIZE, layers)).save(OUT / "capacitor_default.png")

    # Numbers per row (min / default / max) for the log.
    for label, _, cells in ROWS:
        ps = [ci.layer_params(k) for _, k in cells]
        print(f"{label:7s}", " | ".join(
            f"hue {p['body']['hue']:+6.1f} sat {p['body']['sat']:.2f} con {p['body']['con']:.2f} "
            f"rays x{p['rays']['scale']:.2f} op {p['rays']['opacity']:.2f} skel {p['skeleton']['opacity']:.2f} "
            f"dy {p['body']['dy']:.3f}" for p in ps))
    print("->", OUT / "capacitor_preview.png")


if __name__ == "__main__":
    main()
