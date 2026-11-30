"""OTT-style 3-band upward/downward compressor ("our OTT"). Python prototype for SSSMASH!.

Spec: docs/SANATORIUM_SPEC.md §4.2, Part 3. Modelled on measurements of the real OTT.vst3
(lab/ott/README.md, checked by lab/test_ott_vs_real.py). The C++ port (Part 4) must mirror this file line by line.

Signal flow (stereo, linked):
  in gain x pre gain -> LR4 crossover tree (88.3 Hz, 2500 Hz)
          -> per band: detector power = L^2 + R^2
                       -> RMS one-pole (10 ms, both directions)
                       -> peak hold: jumps up instantly, then FREE decay (release, scaled by Time)
                       level dB -> static curve (upward below T_up, downward above T_dn)
                       gain = depth x curve, x band output gain x Gain L/M/H  (per sample)
                       applied to the band signal delayed by LOOKAHEAD (2 samples)
          -> sum bands -> out gain
The numbers are Ableton's "OTT" Multiband Dynamics preset (thresholds, ratios 1:4 / 1:100,
output gains, release / 8) plus a +3.64 dB pre gain. Depth blends every gain linearly toward
neutral (amplitude 1 + d (g - 1)) and scales the curve in dB. The real OTT ignores per-band attack.
Band bypasses and "clean crossover" of the real OTT: not modelled (always off).

Params: the 12 OTT controls as OTT's own normalized values (0..1) - see KEYS.
"""
import math

import numpy as np
from numba import njit

KEYS = ["depth", "time", "in_gain", "out_gain", "thresh_l", "thresh_m", "thresh_h",
        "gain_l", "gain_m", "gain_h", "upward", "downward"]
NUM = len(KEYS)
DEFAULT = np.array([1.0, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5])

# SSSMASH! "Default" OTT preset (SANATORIUM_SPEC §3.1, exact normalized values).
SSSMASH_DEFAULT = np.array([
    #  depth time  in     out  th_l  th_m      th_h  g_l    g_m  g_h  up   down
    [1.0, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.33],     # OTT 1
    [1.0, 0.5, 0.5, 0.5, 0.5, 0.5, 0.0, 0.51, 0.5, 0.5, 0.5, 0.15],    # OTT 2
    [1.0, 0.5, 0.645, 0.5, 0.5, 0.896739, 1.0, 0.515, 0.5, 0.5, 0.5, 0.155],  # OTT 3
])

# ---- Fixed constants (measured, see lab/ott/README.md) -------------------------------------
XO_LOW, XO_HIGH = 88.3, 2500.0                      # Hz, Linkwitz-Riley 4th order
PRE_DB = 3.636                                       # hidden pre gain (blended by Depth)
OUT_DB = np.array([10.3, 5.7, 10.3])                 # band output gains (blended by Depth)
T_UP = np.array([-40.8, -41.8, -40.8])               # dB, upward threshold (detector level, L^2+R^2)
T_DN = np.array([-33.8, -30.2, -35.5])               # dB, downward threshold
S_UP = 0.75                                          # upward slope (dB gain per dB) at Upward 100 % (4:1)
S_DN = np.array([0.999, 0.99, 0.99])                 # downward slope at Downward 100 % (L 1000:1, M/H 100:1)
RMS_MS = 10.0                                        # detector RMS one-pole (= attack), all bands
REL_MS = np.array([282.0, 282.0, 132.0]) / 8.0       # peak-hold free decay at Time 100 % (35.25, 16.5)
REL_FS = 44100.0                                     # OTT quirk: release is per sample, tuned at 44.1 kHz
                                                     # (at 96 kHz it releases 2.18x faster). Copied on purpose.
LN10_20 = math.log(10.0) / 20.0                      # dB -> amplitude via exp
CAP_UP_DB, CAP_DN_DB = 36.0, 40.0                    # max boost / max cut (any Depth)
THRESH_RANGE_DB = 48.0                               # Thresh 0..200 % -> -24..+24 dB


# ---- Value curves: OTT normalized value -> plain -------------------------------------------
def gain_amp(n):
    """In / Out gain: 0..0.5 -> x0..x1 (linear), 0.5..1 -> x1..x9 (OTT: -inf .. +19.1 dB)."""
    return 2.0 * n if n <= 0.5 else 1.0 + 16.0 * (n - 0.5)


def band_amp(n):
    """Gain L/M/H: x0..x2 linear (-inf .. +6 dB)."""
    return 2.0 * n


def time_pct(n):
    """Time: 0..0.5 -> 0..100 %, 0.5..1 -> 100..1000 %."""
    return 200.0 * n if n <= 0.5 else 100.0 + 1800.0 * (n - 0.5)


def thresh_db(n):
    """Thresh 0..200 % -> threshold shift in dB (both thresholds)."""
    return THRESH_RANGE_DB * (n - 0.5)


def display(raw):
    """OTT-style display strings, for docs / UI."""
    d, t, ig, og = raw[0], raw[1], raw[2], raw[3]
    db = lambda a: "-inf" if a <= 0 else f"{20 * math.log10(a):+.1f} dB"
    return dict(depth=f"{100 * d:.0f} %", time=f"{time_pct(t):.0f} %", in_gain=db(gain_amp(ig)),
                out_gain=db(gain_amp(og)), thresh=[f"{200 * v:.0f}" for v in raw[4:7]],
                gain=[db(band_amp(v)) for v in raw[7:10]], upward=f"{200 * raw[10]:.0f} %",
                downward=f"{200 * raw[11]:.0f} %")


def blend(d, gain_db):
    """Depth blend of a fixed gain: amplitude 1 + d (g - 1)."""
    return 1.0 + d * (10.0 ** (gain_db / 20.0) - 1.0)


def coefs(raw, fs):
    """All per-block constants from the 12 normalized params. Returns a flat float64 array."""
    d = float(raw[0])
    tp = time_pct(raw[1]) / 100.0
    c = np.zeros(4 + 3 * 8)
    c[0] = gain_amp(raw[2]) * blend(d, PRE_DB)   # in gain x pre gain
    c[1] = gain_amp(raw[3])
    c[2] = d                                      # info only (Depth is folded into the others)
    for b in range(3):
        o = 4 + 8 * b
        th = thresh_db(raw[4 + b])
        c[o + 0] = T_UP[b] + th
        c[o + 1] = T_DN[b] + th
        c[o + 2] = d * S_UP * 2.0 * raw[10]                    # Upward 0..200 % -> slope x 0..2
        c[o + 3] = S_DN[b] * min(2.0 * raw[11] * d, 1.0)        # Downward: limit applies after Depth
        c[o + 4] = 20.0 * math.log10(max(blend(d, OUT_DB[b]) * band_amp(raw[7 + b]), 1e-9))
        c[o + 5] = math.exp(-1.0 / (RMS_MS * 1e-3 * fs))
        c[o + 6] = math.exp(-1.0 / (max(REL_MS[b] * tp, 1e-3) * 1e-3 * REL_FS))  # Time 0 % -> instant
        c[o + 7] = 1.0 if raw[7 + b] > 0 else 0.0                # band muted (gain -inf)
    return c


def bq_coefs(fs, f, kind):
    """2nd-order Butterworth (Q = 1/sqrt 2) LP / HP, RBJ cookbook, normalized (b0 b1 b2 a1 a2)."""
    w0 = 2 * math.pi * f / fs
    cw, sw = math.cos(w0), math.sin(w0)
    alpha = sw / (2 * (1 / math.sqrt(2)))
    a0 = 1 + alpha
    if kind == 0:  # LP
        b0 = b2 = (1 - cw) / 2
        b1 = 1 - cw
    else:          # HP
        b0 = b2 = (1 + cw) / 2
        b1 = -(1 + cw)
    return np.array([b0 / a0, b1 / a0, b2 / a0, -2 * cw / a0, (1 - alpha) / a0])


def xover_coefs(fs):
    """Rows: LP88, HP88, LP2500, HP2500 (each used twice = LR4)."""
    return np.stack([bq_coefs(fs, XO_LOW, 0), bq_coefs(fs, XO_LOW, 1),
                     bq_coefs(fs, XO_HIGH, 0), bq_coefs(fs, XO_HIGH, 1)])


@njit(cache=True)
def _bq(k, s, x):
    """Transposed direct form II. k = (b0 b1 b2 a1 a2), s = state[2]."""
    y = k[0] * x + s[0]
    s[0] = k[1] * x - k[3] * y + s[1]
    s[1] = k[2] * x - k[4] * y
    return y


@njit(cache=True)
def _process(l, r, xo, c, la):
    n = len(l)
    outl = np.zeros(n)
    outr = np.zeros(n)
    dl = np.zeros((2, 3, la + 1))  # band delay lines (look-ahead: detector sees `la` samples early)
    # filter states: [channel][stage][2]; stages: 0,1 LP88 | 2,3 HP88 | 4,5 LP2500(mid) | 6,7 HP2500(high)
    st = np.zeros((2, 8, 2))
    rms = np.zeros(3)
    env = np.zeros(3)
    band = np.zeros((2, 3))
    for i in range(n):
        for ch in range(2):
            x = (l[i] if ch == 0 else r[i]) * c[0]
            lo = _bq(xo[0], st[ch, 0], _bq(xo[0], st[ch, 1], x))
            mh = _bq(xo[1], st[ch, 2], _bq(xo[1], st[ch, 3], x))
            mi = _bq(xo[2], st[ch, 4], _bq(xo[2], st[ch, 5], mh))
            hi = _bq(xo[3], st[ch, 6], _bq(xo[3], st[ch, 7], mh))
            band[ch, 0] = lo
            band[ch, 1] = mi
            band[ch, 2] = hi
        yl = 0.0
        yr = 0.0
        for b in range(3):
            o = 4 + 8 * b
            p = band[0, b] * band[0, b] + band[1, b] * band[1, b]
            rms[b] = c[o + 5] * rms[b] + (1.0 - c[o + 5]) * p
            env[b] = rms[b] if rms[b] > env[b] else c[o + 6] * env[b]
            lv = 10.0 * math.log10(max(env[b], 1e-30))
            gd = 0.0
            if lv > c[o + 1]:
                gd = -min(c[o + 3] * (lv - c[o + 1]), CAP_DN_DB)
            elif lv < c[o + 0]:
                gd = min(c[o + 2] * (c[o + 0] - lv), CAP_UP_DB)
            g = math.exp((gd + c[o + 4]) * LN10_20) * c[o + 7]  # = 10^(dB/20), exp is faster than pow
            w = i % (la + 1)
            dl[0, b, w] = band[0, b]
            dl[1, b, w] = band[1, b]
            rd = (i + 1) % (la + 1)  # oldest sample = `la` samples ago
            yl += dl[0, b, rd] * g
            yr += dl[1, b, rd] * g
        outl[i] = yl * c[1]
        outr[i] = yr * c[1]
    return outl, outr


LOOKAHEAD = 2  # samples (= the latency the real OTT reports)


def process(l, r, raw, fs=44100.0, lookahead=None, compensate=True):
    """One OTT on a stereo signal. raw = 12 normalized params (KEYS order).
    compensate=True removes the look-ahead delay (like a host does), so output lines up with input."""
    la = LOOKAHEAD if lookahead is None else lookahead
    l = np.asarray(l, np.float64)
    r = np.asarray(r, np.float64)
    if compensate and la:
        l = np.concatenate([l, np.zeros(la)])
        r = np.concatenate([r, np.zeros(la)])
    yl, yr = _process(l, r, xover_coefs(fs), coefs(raw, fs), la)
    if compensate and la:
        return yl[la:], yr[la:]
    return yl, yr


def chain(l, r, raws, fs=44100.0, lookahead=None):
    """Several OTTs in series (SSSMASH!: 3)."""
    for raw in raws:
        l, r = process(l, r, raw, fs, lookahead)
    return l, r
