"""Everything after engine A: SSSMASH! (OTT x3 -> limiter) + the HYSTERIA slot. Python prototype.

Spec: docs/SANATORIUM_SPEC.md §2, §4.2, §4.4. The C++ port (source/dsp/sanatorium.h) mirrors this file.

  engine A out ─┬─ delay (3 x OTT look-ahead + limiter look-ahead) ── dry ─┐
                └─ OTT 1 ► OTT 2 ► OTT 3 ► LIMITER ───────────────── wet ─┤ crossfade (10 ms, SSSMASH param)
                                                                          ▼
                   HYSTERIA slot: plain delay of engine B's latency (Part 6 puts engine B here) ─► out

Constant latency (§4.4): the plugin always reports A + OTT x3 + limiter + B, whatever is switched on.
The OTT chain + limiter ALWAYS run (also when SSSMASH is off): a fresh chain needs ~100 ms to settle
(OTT detectors + 60 ms limiter release), so starting it on demand would make the first ~100 ms after
switching on 10+ dB too loud / too quiet. Always running = toggling is just a clean 10 ms crossfade.
"""
import math

import numpy as np

from . import engine, limiter, ott
from .spec import INDEX, ott_raws

FADE_MS = 10.0
B_LATENCY = engine.TOTAL_LATENCY  # Part 6: engine B (same latency as A)


def smash_latency(fs):
    """Latency of the SSSMASH! block (wet and dry are the same): 6 + 66 @ 44.1 kHz."""
    return 3 * ott.LOOKAHEAD + limiter.lookahead(fs)


def latency(fs):
    """Total plugin latency (236 @ 44.1 kHz)."""
    return engine.TOTAL_LATENCY + smash_latency(fs) + B_LATENCY


def delay(x, d):
    return np.concatenate([np.zeros(d), x])[: len(x)] if d else x.copy()


def process(l, r, smash_on, fs=44100.0, raws=None, parts=False):
    """l, r: engine A output. smash_on: bool, or per-sample array of targets (0/1).
    raws: 3 x 12 OTT values (OTT's normalized values; the plugin's OTT params). None = Default (§3.1).
    The mix starts at the first target (no fade after a reset), then moves 1 / (10 ms) per sample.
    parts=True (tests): returns (dry L, wet L, mix) instead, aligned with the output."""
    raws = ott.SSSMASH_DEFAULT if raws is None else raws
    l, r = np.asarray(l, np.float64), np.asarray(r, np.float64)
    n = len(l)
    target = np.broadcast_to(np.asarray(smash_on, np.float64), (n,))
    mix = fade(target, 1.0 / (FADE_MS * 1e-3 * fs))
    wl, wr = l, r
    for raw in raws:
        wl, wr = ott.process(wl, wr, raw, fs, compensate=False)
    wl, wr = limiter.process(wl, wr, fs)
    d = smash_latency(fs)
    dl, dr = delay(l, d), delay(r, d)
    yl = dl + mix * (wl - dl)
    yr = dr + mix * (wr - dr)
    if parts:
        return delay(dl, B_LATENCY), delay(wl, B_LATENCY), delay(mix, B_LATENCY)
    return delay(yl, B_LATENCY), delay(yr, B_LATENCY)


def fade(target, step):
    """Per-sample mix: linear ramp toward the target, `step` per sample."""
    mix = np.zeros(len(target))
    m = float(target[0]) if len(target) else 0.0
    for i in range(len(target)):
        t = target[i]
        m = min(m + step, t) if m < t else max(m - step, t)
        mix[i] = m
    return mix


def render(x, params, fs=44100.0, bpm=200.0, smash_on=None, return_hits=False):
    """Whole plugin: engine A -> sanatorium. smash_on=None -> from the SSSMASH param.
    OTT 1-3 settings come from the 36 OTT params (SANATORIUM tab)."""
    params = np.asarray(params, np.float64)
    res = engine.render(x, params, fs, bpm, return_hits=return_hits)
    l, r = res[0], res[1]
    if smash_on is None:
        smash_on = 1.0 if params[INDEX["sssmash"]] >= 0.5 else 0.0
    l, r = process(l, r, smash_on, fs, ott_raws(params))
    return (l, r, res[2]) if return_hits else (l, r)
