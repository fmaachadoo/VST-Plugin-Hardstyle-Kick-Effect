"""CAPACITOR macros: AGGRO, BODY, WOBBLE move several "child" params at once. MUST mirror source/macros.h.

Spec: docs/CAPACITOR_SPEC.md §4.1 - §4.3.

Each child has its own bent line through 3 points (the "anchor lerp"):
  (macro 0 %, range lo)  ->  anchor (a, v_a)  ->  (macro 100 %, range hi)

  m <= a:  lo  + (v_a - lo) * m / a
  m >  a:  v_a + (hi - v_a) * (m - a) / (1 - a)

  m   = the macro param (aggro / body / wobble), 0..1
  v_a = the child param itself (Drive, Punch, ...) = what presets / RESET / INNER WORKINGS set
  a   = the child's hidden anchor param (anc_drive, ...), 0..1
Math in the child's plain space. Log params (Q) lerp in log space. LFO Rate lerps the step index, then rounds.
m == a -> exactly v_a (presets: all macros + anchors at 50 % = the preset's sound, bit for bit).

The processor (not the UI) does this, once per block: FL automation and renders hear the macro.
"""
import math

import numpy as np

from . import spec

# (child, macro, lo, hi) in plain values. Order = spec.ANCHORS = anchor params.
CHILDREN = [
    ("drive", "aggro", 0.0, 100.0),       # full range
    ("punch", "aggro", 6.0, 12.0),        # expert
    ("crunch", "aggro", 0.0, 6.0),        # expert
    ("sub", "body", 3.0, 9.0),            # expert
    ("reso", "body", 2.0, 6.0),           # expert, log
    ("mud", "body", 3.0, 9.0),            # expert (more BODY = more cut)
    ("density", "body", 40.0, 80.0),      # expert
    ("width", "body", 0.0, 40.0),         # expert
    ("lfo1_rate", "wobble", 0.0, 6.0),    # full: 1/4 ... 1/64 (step index)
    ("lfo1_depth", "wobble", 0.0, 100.0),  # full
]
assert [c[0] for c in CHILDREN] == [k for k, _ in spec.ANCHORS], "CHILDREN order != spec.ANCHORS"

I = spec.INDEX
# Per child: (child index, macro index, anchor index, lo, hi)
TABLE = [(I[c], I[m], I["anc_" + c], lo, hi) for c, m, lo, hi in CHILDREN]
CHILD_OF = {t[0]: t for t in TABLE}
MACROS = ["aggro", "body", "wobble"]


def lerp_plain(kind, lo, hi, va, m, a):
    """Anchor lerp in plain space. kind: 0 lin, 1 log, 2 list (index, rounded)."""
    base = math.log if kind == 1 else float
    ulo, uhi, u = base(lo), base(hi), base(va)
    if m <= a:
        u = ulo + (u - ulo) * m / a
    else:
        u = u + (uhi - u) * (m - a) / (1.0 - a)
    if kind == 1:
        return math.exp(u)
    if kind == 2:
        return float(math.floor(u + 0.5))
    return u


def effective_norm(child, params):
    """Effective normalized value of child param index `child` (what you hear)."""
    ci, mi, ai, lo, hi = CHILD_OF[child]
    va_n, m, a = float(params[ci]), float(params[mi]), float(params[ai])
    if m == a:
        return va_n
    va = spec.to_plain(ci, va_n)
    p = lerp_plain(int(spec.P_KIND[ci]), lo, hi, va, m, a)
    return min(max(spec.to_norm(ci, p), 0.0), 1.0)


def effective(params):
    """Normalized param array with every child replaced by its effective value (the plugin's processor)."""
    out = np.array(params, dtype=np.float64)
    for t in TABLE:
        out[t[0]] = effective_norm(t[0], params)
    return out


def reanchor(params, child, norm):
    """INNER WORKINGS hand edit of a child: v_a = norm, a = the macro now. Effective = norm, macro stays."""
    ci, mi, ai, _, _ = CHILD_OF[child]
    out = np.array(params, dtype=np.float64)
    out[ci] = norm
    out[ai] = out[mi]
    return out
