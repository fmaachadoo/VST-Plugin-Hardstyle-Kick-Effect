"""Turn SVG icons into C++ vector paths (VSTGUI cannot draw SVG).

Input:  docs/assets/icons/<name>.svg   (24 x 24 grid, filled icons, e.g. Tabler Icons, MIT)
Output: source/ui/icons_data.h         (absolute M / L / C / Z commands, arcs -> cubic curves)

Run:  uv run --no-project --python 3.12 python lab/gen_icons.py
"""
import math
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ICONS = {  # C++ name -> SVG file
    "github": "brand-github.svg",
    "linkedin": "brand-linkedin.svg",
    "x": "brand-x.svg",  # Simple Icons (CC0)
}
OUT = ROOT / "source/ui/icons_data.h"

TOKEN = re.compile(r"[MmLlHhVvCcSsQqTtAaZz]|-?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?")
ARGS = {"M": 2, "L": 2, "H": 1, "V": 1, "C": 6, "S": 4, "Q": 4, "T": 2, "A": 7, "Z": 0}


def icon_path(svg: str) -> str:
    """The drawn path data (skip Tabler's invisible 'M0 0h24v24H0z' frame)."""
    paths = re.findall(r'<path([^>]*)/>', svg)
    ds = [re.search(r'\bd="([^"]+)"', p).group(1) for p in paths if 'stroke="none"' not in p or 'fill="none"' not in p]
    return " ".join(ds)


def arc_to_cubics(x1, y1, rx, ry, phi_deg, large, sweep, x2, y2):
    """SVG endpoint arc -> list of cubic segments (c1x, c1y, c2x, c2y, x, y). SVG spec F.6."""
    if rx == 0 or ry == 0 or (x1, y1) == (x2, y2):
        return [(x1, y1, x2, y2, x2, y2)]
    phi = math.radians(phi_deg)
    cp, sp = math.cos(phi), math.sin(phi)
    dx, dy = (x1 - x2) / 2, (y1 - y2) / 2
    x1p, y1p = cp * dx + sp * dy, -sp * dx + cp * dy
    rx, ry = abs(rx), abs(ry)
    lam = x1p**2 / rx**2 + y1p**2 / ry**2
    if lam > 1:
        rx, ry = rx * math.sqrt(lam), ry * math.sqrt(lam)
    num = rx**2 * ry**2 - rx**2 * y1p**2 - ry**2 * x1p**2
    den = rx**2 * y1p**2 + ry**2 * x1p**2
    co = math.sqrt(max(0.0, num / den)) * (-1 if large == sweep else 1)
    cxp, cyp = co * rx * y1p / ry, -co * ry * x1p / rx
    cx = cp * cxp - sp * cyp + (x1 + x2) / 2
    cy = sp * cxp + cp * cyp + (y1 + y2) / 2

    def ang(ux, uy, vx, vy):
        a = math.atan2(ux * vy - uy * vx, ux * vx + uy * vy)
        return a

    t1 = ang(1, 0, (x1p - cxp) / rx, (y1p - cyp) / ry)
    dt = ang((x1p - cxp) / rx, (y1p - cyp) / ry, (-x1p - cxp) / rx, (-y1p - cyp) / ry)
    if not sweep and dt > 0:
        dt -= 2 * math.pi
    elif sweep and dt < 0:
        dt += 2 * math.pi

    n = max(1, math.ceil(abs(dt) / (math.pi / 2)))
    step = dt / n
    k = 4 / 3 * math.tan(step / 4)
    out = []

    def pt(t):
        return (cx + rx * math.cos(t) * cp - ry * math.sin(t) * sp, cy + rx * math.cos(t) * sp + ry * math.sin(t) * cp)

    def deriv(t):
        return (-rx * math.sin(t) * cp - ry * math.cos(t) * sp, -rx * math.sin(t) * sp + ry * math.cos(t) * cp)

    for i in range(n):
        a, b = t1 + i * step, t1 + (i + 1) * step
        p0, p3 = pt(a), pt(b)
        d0, d3 = deriv(a), deriv(b)
        out.append((p0[0] + k * d0[0], p0[1] + k * d0[1], p3[0] - k * d3[0], p3[1] - k * d3[1], *p3))
    return out


def to_absolute(d: str):
    """SVG path data -> [(op, args)] with op in M, L, C, Z (absolute coords)."""
    toks = TOKEN.findall(d)
    cmds, i, cmd = [], 0, None
    x = y = sx = sy = 0.0
    last_c2 = None  # last cubic control point (for S)
    last_q = None   # last quadratic control point (for T)
    while i < len(toks):
        if toks[i].isalpha():
            cmd = toks[i]
            i += 1
            if cmd in "Zz":
                cmds.append(("Z", ()))
                x, y = sx, sy
                last_c2 = last_q = None
                continue
        n = ARGS[cmd.upper()]
        a = [float(t) for t in toks[i:i + n]]
        i += n
        rel = cmd.islower()
        up = cmd.upper()
        ox, oy = (x, y) if rel else (0.0, 0.0)
        c2 = q = None
        if up == "M":
            x, y = a[0] + ox, a[1] + oy
            sx, sy = x, y
            cmds.append(("M", (x, y)))
            cmd = "l" if rel else "L"  # extra pairs after M = line-to
        elif up == "L":
            x, y = a[0] + ox, a[1] + oy
            cmds.append(("L", (x, y)))
        elif up == "H":
            x = a[0] + ox
            cmds.append(("L", (x, y)))
        elif up == "V":
            y = a[0] + (oy if rel else 0.0)
            cmds.append(("L", (x, y)))
        elif up in "CS":
            if up == "C":
                c1 = (a[0] + ox, a[1] + oy)
                rest = a[2:]
            else:
                c1 = (2 * x - last_c2[0], 2 * y - last_c2[1]) if last_c2 else (x, y)
                rest = a
            c2 = (rest[0] + ox, rest[1] + oy)
            x, y = rest[2] + ox, rest[3] + oy
            cmds.append(("C", (*c1, *c2, x, y)))
        elif up in "QT":
            if up == "Q":
                q = (a[0] + ox, a[1] + oy)
                end = (a[2] + ox, a[3] + oy)
            else:
                q = (2 * x - last_q[0], 2 * y - last_q[1]) if last_q else (x, y)
                end = (a[0] + ox, a[1] + oy)
            c1 = (x + 2 / 3 * (q[0] - x), y + 2 / 3 * (q[1] - y))
            c2b = (end[0] + 2 / 3 * (q[0] - end[0]), end[1] + 2 / 3 * (q[1] - end[1]))
            x, y = end
            cmds.append(("C", (*c1, *c2b, x, y)))
        elif up == "A":
            ex, ey = a[5] + ox, a[6] + oy
            for seg in arc_to_cubics(x, y, a[0], a[1], a[2], int(a[3]), int(a[4]), ex, ey):
                cmds.append(("C", seg))
            x, y = ex, ey
        last_c2, last_q = c2, q
    return cmds


def main():
    lines = [
        "#pragma once",
        "// GENERATED by lab/gen_icons.py from docs/assets/icons/*.svg -- do not edit by hand.",
        "// Icons: Tabler Icons (MIT, docs/assets/icons/LICENSE-tabler-icons.txt) + X logo from Simple Icons (CC0). 24 x 24 grid.",
        "// Commands: 'M' x y, 'L' x y, 'C' c1x c1y c2x c2y x y, 'Z'. Fill with the even-odd rule.",
        "",
        "namespace UptempoKick::Icons {",
        "",
        "struct Cmd",
        "{",
        "\tchar op;",
        "\tfloat v[6];",
        "};",
        "",
    ]
    for name, file in ICONS.items():
        cmds = to_absolute(icon_path((ROOT / "docs/assets/icons" / file).read_text()))
        lines.append(f"// {file}")
        lines.append(f"inline constexpr Cmd {name}[] = {{")
        for op, args in cmds:
            vals = ", ".join(f"{v:.3f}f" for v in args)
            lines.append(f"\t{{'{op}', {{{vals}}}}},")
        lines.append("};")
        lines.append("")
    lines.append("} // namespace UptempoKick::Icons")
    OUT.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")
    print("wrote", OUT, {n: len(to_absolute(icon_path((ROOT / 'docs/assets/icons' / f).read_text()))) for n, f in ICONS.items()})


if __name__ == "__main__":
    main()
