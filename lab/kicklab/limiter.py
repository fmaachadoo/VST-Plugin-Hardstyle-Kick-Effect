"""Look-ahead brickwall limiter (SSSMASH! end stage). Python prototype.

Spec: docs/SANATORIUM_SPEC.md §4.2. The C++ port (source/dsp/limiter.h) mirrors this file line by line.

How it works (stereo linked, per sample):
  need   = ceiling / max(|L|, |R|)   (1 when below the ceiling)
  hold   = smallest `need` of the last W = D + 1 samples   (sliding minimum)
  rel    = hold, but rises back slowly (one-pole, RELEASE_MS); falls at once
  gain   = average of `rel` over the last W samples        (box filter = smooth attack, D samples long)
  out    = input delayed by D samples x gain, then a hard clip at the ceiling (safety for rounding)

Why it never overshoots: every value in the box average is <= the `need` of the sample that comes
out now (that sample was inside each of their hold windows), so the average is too.
Look-ahead D = LOOKAHEAD_MS in samples (= latency).
"""
import math

import numpy as np
from numba import njit

CEIL_DB = -0.3
LOOKAHEAD_MS = 1.5
RELEASE_MS = 60.0
CEIL = 10.0 ** (CEIL_DB / 20.0)


def lookahead(fs):
    """Look-ahead / latency in samples (66 @ 44.1 kHz)."""
    return max(int(math.floor(LOOKAHEAD_MS * 1e-3 * fs + 0.5)), 1)


@njit(cache=True)
def _process(l, r, d, c_rel, ceil):
    n = len(l)
    w = d + 1
    outl = np.zeros(n)
    outr = np.zeros(n)
    dly_l = np.zeros(d)            # audio delay line (D samples)
    dly_r = np.zeros(d)
    dq_v = np.zeros(w)             # sliding-minimum queue (values rise front -> back)
    dq_i = np.zeros(w, np.int64)   # sample index of each queue entry
    head = 0
    size = 0
    box = np.ones(w)               # last W `rel` values
    box_sum = float(w)
    rel = 1.0
    pos_d = 0
    pos_b = 0
    for i in range(n):
        xl = l[i]
        xr = r[i]
        pk = max(abs(xl), abs(xr))
        need = ceil / pk if pk > ceil else 1.0
        # sliding minimum over the last W samples
        if size > 0 and dq_i[head] <= i - w:
            head = (head + 1) % w
            size -= 1
        while size > 0 and dq_v[(head + size - 1) % w] >= need:
            size -= 1
        t = (head + size) % w
        dq_v[t] = need
        dq_i[t] = i
        size += 1
        hold = dq_v[head]
        # release (instant down, slow up)
        rel = hold if hold < rel else hold + c_rel * (rel - hold)
        # box average
        box_sum += rel - box[pos_b]
        box[pos_b] = rel
        pos_b = (pos_b + 1) % w
        g = box_sum / w
        # delayed audio x gain
        yl = dly_l[pos_d]
        yr = dly_r[pos_d]
        dly_l[pos_d] = xl
        dly_r[pos_d] = xr
        pos_d = (pos_d + 1) % d
        outl[i] = min(max(yl * g, -ceil), ceil)
        outr[i] = min(max(yr * g, -ceil), ceil)
    return outl, outr


def process(l, r, fs=44100.0):
    """Stereo limiter. Output is delayed by lookahead(fs) samples (not compensated)."""
    c_rel = math.exp(-1.0 / (RELEASE_MS * 1e-3 * fs))
    return _process(np.asarray(l, np.float64), np.asarray(r, np.float64), lookahead(fs), c_rel, CEIL)
