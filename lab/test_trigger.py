"""Hit-detection matrix: does every kick trigger, for many 808 types and notes?

Every case = 8 kicks, one per beat, each new note cuts the previous one (like FL's sampler).
PASS = all 8 hits detected (no missed, no extra) AND no silent beat in the output.

Chains (SANATORIUM_SPEC §4.3, §6, Part 6): the matrix runs 3 times, hits + silence checked on the LAST engine:
  A          = engine A only (the 808 goes in)
  A>B        = HYSTERIA on (B = Hysteria Preset default, Type Beta)
  A>SMASH>B  = SSSMASH! + HYSTERIA on
Engine B uses A's hits (moved to B's input). Its own detector on the crushed signal failed (Part 6:
A>B 3/87, A>SMASH>B 3/87: extra hits mid-kick on low notes, late / missing hits after SSSMASH!).

Run: uv run --no-project --python 3.12 --with numba --with numpy python lab/test_trigger.py
"""
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).parent))
from kicklab import engine, sanatorium, spec, synth  # noqa: E402

FS = 44100.0
HITS = 8


def loop(note, sustain, bpm, note_len=1.0):
    """note_len < 1: each note is cut (abruptly, with a click) before the next beat."""
    beat = int(round(FS * 60.0 / bpm))
    k = synth.kick_808_pitched(FS, note, sustain)[:int(beat * note_len)]
    pre = int(0.05 * FS)
    x = np.zeros(pre + beat * HITS + int(0.2 * FS))
    for i in range(HITS):
        x[pre + i * beat: pre + i * beat + len(k)] = k
    return x, pre, beat


# sssmash set in every chain: it is on by default (CAPACITOR_SPEC §8.1).
CHAINS = {"A": None, "A>B": dict(hysteria="On", sssmash="Off"), "A>SMASH>B": dict(hysteria="On", sssmash="On")}


def render_hits(x, params, bpm, chain):
    """Hits of the LAST engine in the chain, as input-sample indices of the 808 + output L + output latency."""
    if CHAINS[chain] is None:
        l, r, hits = engine.render(x, params, FS, bpm, return_hits=True)
        return hits, l, engine.TOTAL_LATENCY
    pn = np.array(params, dtype=np.float64)
    for k, v in CHAINS[chain].items():
        pn[spec.INDEX[k]] = spec.make_params(**{k: v})[spec.INDEX[k]]
    l, r, hits = sanatorium.render(x, pn, FS, bpm, return_b_hits=True)
    return hits - sanatorium.b_delay(FS), l, sanatorium.latency(FS)  # B's input = 808 delayed by A + SSSMASH!


def check(x, pre, beat, params, bpm, chain="A"):
    hits, l, lat = render_hits(x, params, bpm, chain)
    end = pre + beat * HITS
    in_song = hits[hits < end]
    onsets = pre + beat * np.arange(HITS)
    on_time = sum(np.any((in_song >= o) & (in_song < o + int(0.015 * FS))) for o in onsets)
    rms = [np.sqrt(np.mean(l[pre + lat + i * beat: pre + lat + (i + 1) * beat] ** 2)) for i in range(HITS)]
    silent = sum(v < 0.01 for v in rms)
    return len(in_song), on_time, silent


def run(params=None, verbose=True, chains=tuple(CHAINS)):
    params = spec.make_params() if params is None else params
    ok_all = True
    for chain in chains:
        fails = 0
        total = 0
        for bpm in (150.0, 200.0, 240.0):
            for sustain in (False, True):
                for note in ("D#1", "F1", "C2", "F2", "C3", "F3", "C4"):
                    for note_len in (1.0, 0.6):
                        x, pre, beat = loop(note, sustain, bpm, note_len)
                        n_hits, on_time, silent = check(x, pre, beat, params, bpm, chain)
                        ok = n_hits == HITS and on_time == HITS and silent == 0
                        fails += not ok
                        total += 1
                        if verbose and not ok:
                            print(f"FAIL {chain} bpm={bpm:.0f} {'sustained' if sustain else 'decaying '} {note:>3} "
                                  f"len={note_len}: hits={n_hits} on_time={on_time}/{HITS} silent_beats={silent}")
            # Legato / glide: ONE onset, then one long sustained note. Exactly 1 hit, no false hits.
            beat = int(round(FS * 60.0 / bpm))
            pre = int(0.05 * FS)
            x = np.zeros(pre + beat * HITS + int(0.2 * FS))
            k = synth.kick_808(FS, f_tail=130.8, f_start=654.0, amp_tau=20.0, length=beat * HITS / FS)
            x[pre: pre + len(k)] = k
            hits, _, _ = render_hits(x, params, bpm, chain)
            total += 1
            if len(hits) != 1:
                fails += 1
                print(f"FAIL {chain} bpm={bpm:.0f} legato C3: hits={len(hits)} (expected 1)")
        print(f"{chain:10s} {total - fails}/{total} cases OK")
        ok_all &= fails == 0
    print(f"RESULT: {'PASS' if ok_all else 'FAIL'}")
    return ok_all


if __name__ == "__main__":
    sys.exit(0 if run() else 1)
