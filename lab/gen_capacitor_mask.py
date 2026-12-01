"""Capacitor image assets -> resource/capacitor/ (bundle: Resources/Capacitor). CAPACITOR_SPEC §5.1, §5.4.

1. Copies the user's art (docs/assets/images/eletrocuted_man/) under the spec names capacitor_*.png.
2. Bakes capacitor_mask.png: a 600 x 600 overlay in the WINDOW BACKGROUND color at each pixel (radial gradient,
   read from source/ui/theme.h), alpha 0 in the middle -> 100 % at the border (smoothstep), corners 100 %.
   Drawn on top of the 3 layers it looks like a round transparency fade.

Run again after changing the art, the bg colors / gradient (theme.h Color, Grad) or Theme::Capacitor::maskClear.

    uv.exe run --no-project --python 3.12 --with numpy --with pillow python lab\\gen_capacitor_mask.py
"""
import pathlib
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from kicklab import capimage as ci  # noqa: E402

SRC = ci.ROOT / "docs" / "assets" / "images" / "eletrocuted_man"
ART = {"body": "base_body.png", "skeleton": "skeleton.png", "rays": "electric_rays.png"}


def main():
    ci.ART_DIR.mkdir(parents=True, exist_ok=True)
    for layer, name in ART.items():
        im = Image.open(SRC / name).convert("RGBA")
        if im.size != (ci.ART_SIZE, ci.ART_SIZE):
            raise SystemExit(f"{name}: {im.size}, expected {ci.ART_SIZE} x {ci.ART_SIZE}")
        im.save(ci.ART_DIR / f"capacitor_{layer}.png", optimize=True)
        print(f"copied   {name} -> capacitor_{layer}.png")

    mask = np.floor(np.clip(ci.mask_rgba(), 0, 255) + 0.5).astype(np.uint8)
    Image.fromarray(mask, "RGBA").save(ci.ART_DIR / "capacitor_mask.png", optimize=True)
    glow = np.floor(np.clip(ci.glow_rgba(), 0, 255) + 0.5).astype(np.uint8)
    Image.fromarray(glow, "RGBA").save(ci.ART_DIR / "capacitor_glow.png", optimize=True)
    print("baked    capacitor_glow.png")
    a = mask[..., 3]
    print(f"baked    capacitor_mask.png  center alpha {a[300, 300]}  edge-mid alpha {a[300, 0]}  "
          f"corner {tuple(mask[0, 0])}")


if __name__ == "__main__":
    main()
