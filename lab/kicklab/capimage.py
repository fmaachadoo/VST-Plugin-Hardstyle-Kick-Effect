"""Capacitor image (CAPACITOR page): knob values -> layer transforms + colors. MUST mirror source/ui/capimage.h.

Spec: docs/CAPACITOR_SPEC.md §5. All tunable numbers live in source/ui/theme.h (Theme::Capacitor, colors,
Grad); this module READS them from there, so Python and C++ cannot drift apart.

Layers (bottom -> top): body, skeleton, rays, then the baked mask overlay (gen_capacitor_mask.py).

| Knob   | Effect                                          |
|--------|-------------------------------------------------|
| TOK    | rays scale around the canvas center, more Tok = smaller (mirror-tiled = endless) |
| TONE   | hue rotation, body + skeleton (snapped Tone, log). Rays keep their color. |
| BODY   | body saturation + contrast                       |
| AGGRO  | skeleton opacity                                 |
| LENGTH | all 3 layers move down                           |
| WOBBLE | rays opacity flicker (LFO 1 rate / depth / shape) |

Colors use one 3x3 matrix + offset per layer (SVG / CSS hueRotate, saturate, contrast).
Pixels are straight (not premultiplied) RGB in 0..1.
"""
import math
import pathlib
import re

import numpy as np

ROOT = pathlib.Path(__file__).resolve().parents[2]
THEME_H = ROOT / "source" / "ui" / "theme.h"
ART_DIR = ROOT / "resource" / "capacitor"
LAYERS = ["body", "skeleton", "rays"]  # bottom -> top (mask goes on top of all)

# Window + image rect (theme.h Layout: width, height, capImage). Display px.
WINDOW_W, WINDOW_H = 1008, 864
IMAGE_RECT = (264, 160, 744, 640)  # left, top, right, bottom (480 x 480)
IMAGE_SIZE = IMAGE_RECT[2] - IMAGE_RECT[0]
ART_SIZE = 600
MIRROR_TILES = 5  # Python mosaic size: covers TOK min (0.6 x) + LENGTH min (30 % down) with room to spare


# ---- theme.h reader ---------------------------------------------------------------------------------
def _theme_text():
    return THEME_H.read_text(encoding="utf-8")


def _namespace(text, name):
    m = re.search(r"namespace " + name + r" \{(.*?)\} // namespace " + name, text, re.S)
    if not m:
        raise RuntimeError(f"theme.h: namespace {name} not found")
    return m.group(1)


def theme_doubles(ns):
    """{name: value} for every `inline constexpr double name = value;` in theme.h namespace `ns`."""
    body = _namespace(_theme_text(), ns)
    return {k: float(v) for k, v in re.findall(r"inline constexpr double (\w+) = ([-+0-9.eE]+);", body)}


def theme_color(name):
    """(r, g, b) 0..255 of `inline const CColor name = rgb (0x.., 0x.., 0x..)` in Theme::Color."""
    body = _namespace(_theme_text(), "Color")
    m = re.search(r"inline const CColor " + name + r" = rgb \((0x[0-9A-Fa-f]+), (0x[0-9A-Fa-f]+), (0x[0-9A-Fa-f]+)\)",
                  body)
    if not m:
        raise RuntimeError(f"theme.h: Color::{name} not found")
    return tuple(int(x, 16) for x in m.groups())


CAP = theme_doubles("Capacitor")
GRAD = theme_doubles("Grad")


# ---- window background (BackgroundView::draw) ----------------------------------------------------------
def bg_gradient(dist):
    """Window radial gradient color (float 0..255, shape (..., 3)) at `dist` display px from the image center."""
    cx, cy = (IMAGE_RECT[0] + IMAGE_RECT[2]) / 2, (IMAGE_RECT[1] + IMAGE_RECT[3]) / 2
    dx, dy = max(cx, WINDOW_W - cx), max(cy, WINDOW_H - cy)
    radius = math.hypot(dx, dy) * GRAD["bgRadius"]
    stops = [(0.0, theme_color("bgCenter")), (GRAD["bgMidStop"], theme_color("bg")), (1.0, theme_color("bgEdge"))]
    t = np.clip(np.asarray(dist, float) / radius, 0.0, 1.0)
    out = np.zeros(t.shape + (3,))
    for (t0, c0), (t1, c1) in zip(stops, stops[1:]):
        sel = (t >= t0) & (t <= t1)
        u = ((t - t0) / (t1 - t0))[..., None]
        out[sel] = (np.array(c0) + (np.array(c1) - np.array(c0)) * u)[sel]
    return out


def image_bg(size=IMAGE_SIZE):
    """Window background under the image rect, (size, size, 3) float 0..255. Pixel centers."""
    s = IMAGE_SIZE / size
    g = (np.arange(size) + 0.5) * s - IMAGE_SIZE / 2
    return bg_gradient(np.hypot(g[None, :], g[:, None]))


def smoothstep(e0, e1, x):
    t = np.clip((np.asarray(x, float) - e0) / (e1 - e0), 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


def glow_rgba(size=ART_SIZE):
    """Baked radial light: glowCore -> glowEdge color, alpha (1 - r / glowRadius) ** glowCurve, 0 outside.
    Drawn by GlowView over the whole window (glowWidth x glowHeight ellipse) with an ADD blend (Direct2D),
    opacity = glow_opacity(real-time VU), hue = TONE hue (recolor(glow, hue_deg(...)), same as the body)."""
    g = (np.arange(size) + 0.5) / size * 2.0 - 1.0
    r = np.hypot(g[None, :], g[:, None]) / CAP["glowRadius"]
    alpha = np.clip(1.0 - r, 0.0, 1.0) ** CAP["glowCurve"]
    t = np.clip(r, 0.0, 1.0)[..., None]
    rgb = np.array(theme_color("glowCore")) * (1 - t) + np.array(theme_color("glowEdge")) * t
    return np.dstack([rgb, alpha * 255.0])


def glow_opacity(vu_db):
    """Real-time output level (VU dB) -> glow opacity: 0 up to glowStartVu, smoothstep to glowMaxOpacity at
    glowFullVu. = CapImage::glowOpacity."""
    return CAP["glowMaxOpacity"] * float(smoothstep(CAP["glowStartVu"], CAP["glowFullVu"], vu_db))


def mask_rgba(size=ART_SIZE):
    """Baked fade overlay: bg color at that pixel, alpha 0 in the middle -> 1 at the border (+ corners)."""
    s = IMAGE_SIZE / size
    g = (np.arange(size) + 0.5) * s - IMAGE_SIZE / 2
    dist = np.hypot(g[None, :], g[:, None])  # display px
    alpha = smoothstep(CAP["maskClear"], 1.0, dist / (IMAGE_SIZE / 2))
    rgb = bg_gradient(dist)
    return np.dstack([rgb, alpha * 255.0])


# ---- knob -> image mapping (§5.2) ----------------------------------------------------------------------
def piecewise(x, x0, x1, x2, y0, y1, y2):
    """Two straight lines through (x0, y0), (x1, y1), (x2, y2), clamped at the ends."""
    x = min(max(x, x0), x2)
    if x <= x1:
        return y0 + (y1 - y0) * (x - x0) / (x1 - x0)
    return y1 + (y2 - y1) * (x - x1) / (x2 - x1)


def root_hz(idx):
    """Root note frequency (= engine.root_hz)."""
    midi = 36 + idx if idx <= 2 else 24 + idx
    return 440.0 * 2.0 ** ((midi - 69) / 12.0)


def snapped_tone(tone_hz, root_idx):
    """Tone snapped to a harmonic of the Root, like the DSP (kickengine.cpp)."""
    f0 = root_hz(root_idx)
    return max(1.0, math.floor(tone_hz / f0 + 0.5)) * f0


def hue_deg(tone_hz, root_idx):
    """0 deg at the SNAPPED Tone default (so the default kick = image as drawn, for every Root)."""
    f = min(max(snapped_tone(tone_hz, root_idx), CAP["toneHzMin"]), CAP["toneHzMax"])
    mid = snapped_tone(CAP["toneHzMid"], root_idx)
    if f >= mid:
        return CAP["hueRangeDeg"] * math.log(f / mid) / math.log(CAP["toneHzMax"] / mid)
    return -CAP["hueRangeDeg"] * math.log(f / mid) / math.log(CAP["toneHzMin"] / mid)


def rays_scale(tok_db):
    """TOK 0 ... 24 dB -> rays scale. More Tok = SMALLER rays (1.0 at the Tok default)."""
    return piecewise(tok_db, 0.0, CAP["tokDbMid"], 24.0, CAP["raysScaleMax"], 1.0, CAP["raysScaleMin"])



def body_sat_con(body):
    """BODY macro 0..1 -> body saturation + contrast (1.0 at 50 %)."""
    sat = piecewise(body, 0.0, 0.5, 1.0, CAP["satMin"], 1.0, CAP["satMax"])
    con = piecewise(body, 0.0, 0.5, 1.0, CAP["conMin"], 1.0, CAP["conMax"])
    return sat, con


def drop(length_pct):
    """LENGTH 25 ... 100 % -> layers move down by this fraction of the image size."""
    return CAP["lengthDropMax"] * (100.0 - min(max(length_pct, 25.0), 100.0)) / 75.0


LFO_RATE_BEATS = [1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125, 0.0625]  # = spec.LFO_RATE_BEATS


def flicker_hz(rate_idx):
    return min(CAP["flickerBpm"] / 60.0 / LFO_RATE_BEATS[int(rate_idx)], CAP["flickerMaxHz"])


def lfo_wave(shape, phase):
    """LFO shape (spec.LFO_SHAPES index) at phase 0..1 -> 0..1 (1 = deepest dip)."""
    p = phase % 1.0
    if shape == 0:  # Sine
        return 0.5 - 0.5 * math.cos(2.0 * math.pi * p)
    if shape == 1:  # Triangle
        return 1.0 - abs(2.0 * p - 1.0)
    if shape == 2:  # Saw Up
        return p
    return 1.0 - p  # Saw Down


def rays_opacity(depth_pct, target_off, shape, phase):
    """WOBBLE flicker: 1 = steady. depth = effective LFO 1 depth %. LFO 1 target Off -> steady."""
    if target_off:
        return 1.0
    return 1.0 - CAP["flickerDip"] * depth_pct / 100.0 * lfo_wave(shape, phase)


# ---- color matrix (§5.3) ---------------------------------------------------------------------------------
LUM = (0.213, 0.715, 0.072)  # SVG feColorMatrix luminance weights


def hue_matrix(deg):
    a, b = math.cos(math.radians(deg)), math.sin(math.radians(deg))
    lr, lg, lb = LUM
    return np.array([
        [lr + a * (1 - lr) - b * lr, lg - a * lg - b * lg, lb - a * lb + b * (1 - lb)],
        [lr - a * lr + b * 0.143, lg + a * (1 - lg) + b * 0.140, lb - a * lb - b * 0.283],
        [lr - a * lr - b * (1 - lr), lg - a * lg + b * lg, lb + a * (1 - lb) + b * lb],
    ])


def sat_matrix(s):
    lr, lg, lb = LUM
    return np.array([
        [lr + (1 - lr) * s, lg - lg * s, lb - lb * s],
        [lr - lr * s, lg + (1 - lg) * s, lb - lb * s],
        [lr - lr * s, lg - lg * s, lb + (1 - lb) * s],
    ])


def color_matrix(hue=0.0, sat=1.0, con=1.0):
    """out = M @ rgb + off (rgb 0..1). Order: hue -> saturation -> contrast (around 0.5)."""
    return con * sat_matrix(sat) @ hue_matrix(hue), 0.5 * (1.0 - con)


def is_identity(hue, sat, con):
    """Skip the pixel pass (image exactly as drawn). Same rule in C++."""
    return abs(hue) < 0.5 and abs(sat - 1.0) < 1e-3 and abs(con - 1.0) < 1e-3


def recolor(rgba_u8, hue=0.0, sat=1.0, con=1.0):
    """Straight RGBA uint8 -> recolored straight RGBA uint8 (alpha kept). Rounds like C++ (+0.5, clamp)."""
    if is_identity(hue, sat, con):
        return rgba_u8.copy()
    m, off = color_matrix(hue, sat, con)
    rgb = rgba_u8[..., :3].astype(np.float64) / 255.0
    out = rgb @ m.T + off
    res = rgba_u8.copy()
    res[..., :3] = np.floor(np.clip(out, 0.0, 1.0) * 255.0 + 0.5).astype(np.uint8)
    return res


# ---- one frame ---------------------------------------------------------------------------------------------
DEFAULT_KNOBS = dict(body=0.5, tone_hz=700.0, root=5, tok_db=8.4, aggro=0.5, length=95.0,
                     lfo1_depth=15.0, lfo1_rate=3, lfo1_shape=0, lfo1_target_off=False, phase=0.0)


def layer_params(knobs):
    """knobs (DEFAULT_KNOBS keys, effective values) -> per-layer dict(hue, sat, con, scale, dy, opacity)."""
    k = {**DEFAULT_KNOBS, **knobs}
    hue = hue_deg(k["tone_hz"], k["root"])
    sat, con = body_sat_con(k["body"])
    dy = drop(k["length"])
    return {
        "body": dict(hue=hue, sat=sat, con=con, scale=1.0, dy=dy, opacity=1.0),
        "skeleton": dict(hue=hue, sat=1.0, con=1.0, scale=1.0, dy=dy, opacity=min(max(k["aggro"], 0.0), 1.0)),
        # Rays keep their own color (user decision: no TONE hue on the rays).
        "rays": dict(hue=0.0, sat=1.0, con=1.0, scale=rays_scale(k["tok_db"]), dy=dy,
                     opacity=rays_opacity(k["lfo1_depth"], k["lfo1_target_off"], k["lfo1_shape"], k["phase"])),
    }


def load_layers():
    """{layer: straight RGBA uint8 (600, 600, 4)} + mask, from resource/capacitor/ (gen_capacitor_mask.py)."""
    from PIL import Image
    out = {n: np.asarray(Image.open(ART_DIR / f"capacitor_{n}.png").convert("RGBA")) for n in LAYERS}
    out["mask"] = np.asarray(Image.open(ART_DIR / "capacitor_mask.png").convert("RGBA"))
    return out


def mirror_tiles(rgba_u8, n=MIRROR_TILES):
    """n x n mosaic (n odd), the middle tile = the art, neighbours mirrored (tile (i, j): flip x if i is odd,
    flip y if j is odd, counted from the middle). Same as the C++ tile loop (capview.cpp)."""
    h = n // 2
    rows = []
    for j in range(-h, h + 1):
        row = []
        for i in range(-h, h + 1):
            t = rgba_u8[:, ::-1] if i % 2 else rgba_u8
            row.append(t[::-1] if j % 2 else t)
        rows.append(np.concatenate(row, axis=1))
    return np.concatenate(rows, axis=0)


def _place(rgba_u8, scale, dy, size, tiled=False):
    """Art (600 px) -> display square of `size` px: scaled `scale` x around the canvas center, moved down by
    dy x size. tiled: endless mirror tiling (rays). Premultiplied while resampling. Returns float 0..1 RGBa."""
    from PIL import Image
    k = size / ART_SIZE * scale  # art px -> display px
    if tiled:
        rgba_u8 = mirror_tiles(rgba_u8)
    c = rgba_u8.shape[0] / 2
    # PIL AFFINE maps OUTPUT -> INPUT: x_in = (x_out - size/2) / k + c, y_in = (y_out - size/2 - dy*size) / k + c
    coeffs = (1 / k, 0, c - size / 2 / k, 0, 1 / k, c - (size / 2 + dy * size) / k)
    im = Image.fromarray(rgba_u8, "RGBA").convert("RGBa")
    im = im.transform((size, size), Image.AFFINE, coeffs, resample=Image.BICUBIC)
    a = np.asarray(im).astype(np.float64) / 255.0
    return a  # RGBa: rgb premultiplied


def render(knobs, size=IMAGE_SIZE, layers=None, bg=True):
    """One frame of the image (what the plugin draws in its 480 x 480 rect), (size, size, 3) uint8."""
    layers = layers or load_layers()
    lp = layer_params(knobs)
    dst = image_bg(size) / 255.0 if bg else np.zeros((size, size, 3))
    for n in LAYERS:
        p = lp[n]
        src = recolor(layers[n], p["hue"], p["sat"], p["con"])
        pm = _place(src, p["scale"], p["dy"], size, tiled=(n == "rays"))
        a = pm[..., 3:4] * p["opacity"]
        dst = pm[..., :3] * p["opacity"] + dst * (1.0 - a)
    mk = _place(layers["mask"], 1.0, 0.0, size)
    dst = mk[..., :3] + dst * (1.0 - mk[..., 3:4])
    return np.floor(np.clip(dst, 0, 1) * 255.0 + 0.5).astype(np.uint8)
