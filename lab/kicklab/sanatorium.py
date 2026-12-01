"""Everything after engine A: SSSMASH! (OTT x3 -> limiter) + HYSTERIA (engine B). Python prototype.

Spec: docs/SANATORIUM_SPEC.md §2, §4.2, §4.3, §4.4. The C++ port (source/dsp/sanatorium.h) mirrors this file.

  engine A out ─┬─ delay (3 x OTT look-ahead + limiter look-ahead) ── dry ─┐
                └─ OTT 1 ► OTT 2 ► OTT 3 ► LIMITER ───────────────── wet ─┤ crossfade (10 ms, SSSMASH param)
                                                                          ▼ y
                ┌─ delay (engine B latency) ─────────────────────── dry ─┐
            y ──┤                                                        ├ crossfade (10 ms, HYSTERIA param) ─► out
                └─ mono ► ENGINE B (Hysteria Preset, A's hits) ───── wet ─┘

Constant latency (§4.4): the plugin always reports A + OTT x3 + limiter + B, whatever is switched on.
The OTT chain + limiter ALWAYS run (also when SSSMASH is off): a fresh chain needs ~100 ms to settle
(OTT detectors + 60 ms limiter release), so starting it on demand would make the first ~100 ms after
switching on 10+ dB too loud / too quiet. Always running = toggling is just a clean 10 ms crossfade.

Engine B is different (CPU: up to 8x oversampling): it runs only while HYSTERIA is on or still fading out.
Each new run starts from a reset (fresh engine, like inserting a 2nd plugin). Rule (mirrored in C++):
  - B starts (reset) at the first sample where the HYSTERIA target is on and B is not running.
  - B stops after the sample where the target is off and the mix has reached 0.
Trigger (§4.3 fallback, Part 6): B does NOT detect hits on its own input. Its own detector failed on A's output
(A's density rise mid-kick = false hits on low notes; after SSSMASH! the limited signal has no onsets left ->
late / missing hits). So B gets engine A's hits, moved by the delay from A's input to B's input
(A latency + SSSMASH! latency = b_delay(fs)). A hit from before B's start is ignored (B starts fresh).
"""
import math

import numpy as np

from . import engine, limiter, macros, ott, presets
from .spec import INDEX, PRESETS, ott_raws, to_plain

FADE_MS = 10.0
B_LATENCY = engine.TOTAL_LATENCY  # engine B (same code as A, same latency)


def smash_latency(fs):
    """Latency of the SSSMASH! block (wet and dry are the same): 6 + 66 @ 44.1 kHz."""
    return 3 * ott.LOOKAHEAD + limiter.lookahead(fs)


def latency(fs):
    """Total plugin latency (236 @ 44.1 kHz)."""
    return engine.TOTAL_LATENCY + smash_latency(fs) + B_LATENCY


def b_delay(fs):
    """Samples from engine A's input to engine B's input (154 @ 44.1 kHz): A's hits are moved by this."""
    return engine.TOTAL_LATENCY + smash_latency(fs)


def delay(x, d):
    return np.concatenate([np.zeros(d), x])[: len(x)] if d else x.copy()


def process(l, r, smash_on, fs=44100.0, raws=None, parts=False, hyst_on=0.0, b_params=None, bpm=200.0,
            a_hits=(), return_b_hits=False):
    """l, r: engine A output. smash_on / hyst_on: bool, or per-sample array of targets (0/1).
    raws: 3 x 12 OTT values (OTT's normalized values; the plugin's OTT params). None = Default (§3.1).
    b_params: engine B's normalized params (a kick preset). None = Hysteria Preset default (Type Beta).
    Each mix starts at the first target (no fade after a reset), then moves 1 / (10 ms) per sample.
    parts=True (tests): returns (dry L, wet L, mix) of SSSMASH! instead, aligned with the output.
    a_hits: engine A's hit positions (indices of A's input). B uses them, moved by b_delay(fs).
    return_b_hits: also return engine B's hit sample indices (input index of B = output index - B_LATENCY)."""
    yl, yr, dl, wl, mix = smash(l, r, smash_on, fs, raws)
    if parts:
        return delay(dl, B_LATENCY), delay(wl, B_LATENCY), delay(mix, B_LATENCY)
    b_hits = np.asarray(a_hits, dtype=np.int64) + b_delay(fs)
    return hysteria(yl, yr, hyst_on, b_hits, fs, b_params, bpm, return_b_hits)


def smash(l, r, smash_on, fs=44100.0, raws=None):
    """SSSMASH! block. Returns (y L, y R, dry L, wet L, mix), all delayed by smash_latency(fs)."""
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
    return yl, yr, dl, wl, mix


def b_runs(target, mix):
    """Engine B run spans [start, end) (rule in the module doc). target, mix: per-sample arrays."""
    runs = []
    start = -1
    for i in range(len(target)):
        if start < 0 and target[i] > 0.0:
            start = i
        if start >= 0 and target[i] == 0.0 and mix[i] == 0.0:
            runs.append((start, i + 1))
            start = -1
    if start >= 0:
        runs.append((start, len(target)))
    return runs


def hysteria(yl, yr, hyst_on, b_hits, fs=44100.0, b_params=None, bpm=200.0, return_b_hits=False):
    """HYSTERIA block: y -> engine B (mono in, fresh per run) crossfaded with y delayed by B_LATENCY.
    b_hits: hit positions as indices of y (= B's input)."""
    if b_params is None:
        b_params = presets.apply_preset(PRESETS[2])
    n = len(yl)
    target = np.broadcast_to(np.asarray(hyst_on, np.float64), (n,))
    mix = fade(target, 1.0 / (FADE_MS * 1e-3 * fs))
    dl, dr = delay(yl, B_LATENCY), delay(yr, B_LATENCY)
    bl, br = np.zeros(n), np.zeros(n)
    hits = []
    mono = 0.5 * (yl + yr)
    for s, e in b_runs(target, mix):
        ext = b_hits[b_hits >= s] - s  # B starts fresh: hits before its start do not exist for it
        ol, orr, h = engine.render(mono[s:e], b_params, fs, bpm, return_hits=True, ext_hits=ext)
        bl[s:e], br[s:e] = ol, orr
        hits.extend(h + s)
    outl = dl + mix * (bl - dl)
    outr = dr + mix * (br - dr)
    if return_b_hits:
        return outl, outr, np.asarray(hits, dtype=np.int64)
    return outl, outr


def fade(target, step):
    """Per-sample mix: linear ramp toward the target, `step` per sample."""
    mix = np.zeros(len(target))
    m = float(target[0]) if len(target) else 0.0
    for i in range(len(target)):
        t = target[i]
        m = min(m + step, t) if m < t else max(m - step, t)
        mix[i] = m
    return mix


def b_params_of(params):
    """Engine B's params: the kick preset chosen by Hysteria Preset (read-only, §4.3)."""
    p = int(to_plain(INDEX["hysteria_preset"], float(params[INDEX["hysteria_preset"]])))
    return presets.apply_preset(PRESETS[p])


def render(x, params, fs=44100.0, bpm=200.0, smash_on=None, hyst_on=None, return_hits=False, return_b_hits=False):
    """Whole plugin: engine A -> sanatorium. smash_on / hyst_on = None -> from the SSSMASH / HYSTERIA params.
    OTT 1-3 settings come from the 36 OTT params, engine B's sound from Hysteria Preset (SANATORIUM tab).
    Engine A hears the CAPACITOR macros (effective values, macros.py), like the plugin's processor."""
    params = macros.effective(np.asarray(params, np.float64))
    l, r, a_hits = engine.render(x, params, fs, bpm, return_hits=True)
    if smash_on is None:
        smash_on = 1.0 if params[INDEX["sssmash"]] >= 0.5 else 0.0
    if hyst_on is None:
        hyst_on = 1.0 if params[INDEX["hysteria"]] >= 0.5 else 0.0
    out = process(l, r, smash_on, fs, ott_raws(params), hyst_on=hyst_on, b_params=b_params_of(params), bpm=bpm,
                  a_hits=a_hits, return_b_hits=return_b_hits)
    l, r = out[0], out[1]
    extra = ((a_hits,) if return_hits else ()) + ((out[2],) if return_b_hits else ())
    return (l, r) + extra
