"""'Sound after I stop playing' test.

4 hits, then the player stops. The last note ends in different ways:
  ring    = sample keeps ringing (no note-off, long tail)
  rel10   = note-off at 1.5 beats with a 10 ms release fade
  rel60   = note-off at 1.5 beats with a 60 ms release fade
  cut     = note-off at 1.5 beats, hard cut
After the last kick has ended (Length), the output must stay silent, and no extra hit may fire.
Runs on 3 chains (SANATORIUM_SPEC §6, Part 6): A, A>B (HYSTERIA), A>SMASH>B (SSSMASH! + HYSTERIA).

Run: uv run --no-project --python 3.12 --with numba --with numpy python lab/test_stop.py
"""
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).parent))
from kicklab import engine, spec, synth  # noqa: E402
from test_trigger import CHAINS, render_hits  # noqa: E402

FS = 44100.0
HITS = 4


def run(params=None, chains=tuple(CHAINS)):
    params = spec.make_params() if params is None else params
    ok_all = True
    for chain in chains:
        ok_all &= run_chain(params, chain)
    print(f"RESULT: {'PASS' if ok_all else 'FAIL'}")
    return ok_all


def run_chain(params, chain):
    fails = total = 0
    for bpm in (150.0, 200.0, 240.0):
        beat = int(round(FS * 60.0 / bpm))
        for sustain in (False, True):
            for note in ("F1", "F2", "C3", "C4"):
                k = synth.kick_808_pitched(FS, note, sustain)
                k = np.concatenate([k, synth.kick_808(FS, length=4.0)[:0]])
                long_k = synth.kick_808_pitched(FS, note, sustain)
                # make the last note long (3 s of tail)
                ratio = synth.note_hz(note) / synth.note_hz("F1")
                long_k = synth.kick_808(FS, f_tail=43.65 * ratio, f_start=220.0 * ratio,
                                        amp_tau=2.0 if sustain else 0.22, length=3.0)
                for ending in ("ring", "rel10", "rel60", "cut"):
                    pre = int(0.05 * FS)
                    x = np.zeros(pre + beat * (HITS + 8))
                    for i in range(HITS - 1):
                        seg = k[:beat]
                        x[pre + i * beat: pre + i * beat + len(seg)] = seg
                    last = long_k.copy()
                    off = int(1.5 * beat)
                    if ending != "ring":
                        rel = {"rel10": 0.010, "rel60": 0.060, "cut": 0.0}[ending]
                        n_rel = int(rel * FS)
                        if n_rel > 0:
                            last[off: off + n_rel] *= np.linspace(1, 0, n_rel)
                        last[off + n_rel:] = 0.0
                    start = pre + (HITS - 1) * beat
                    seg = last[: len(x) - start]
                    x[start: start + len(seg)] = seg
                    hits, l, lat = render_hits(x, params, bpm, chain)
                    kick_end = start + lat + int(0.95 * beat) + 64
                    after = np.max(np.abs(l[kick_end:]))
                    extra = int(np.sum(hits > start + int(0.1 * beat)))
                    ok = after < 1e-3 and extra == 0 and len(hits) == HITS
                    total += 1
                    if not ok:
                        fails += 1
                        print(f"FAIL {chain} bpm={bpm:.0f} {'sustained' if sustain else 'decaying '} {note} {ending:5s}: "
                              f"peak after stop={after:.3f} extra_hits={extra} hits={len(hits)}")
    print(f"{chain:10s} {total - fails}/{total} cases OK")
    return fails == 0


if __name__ == "__main__":
    sys.exit(0 if run() else 1)
