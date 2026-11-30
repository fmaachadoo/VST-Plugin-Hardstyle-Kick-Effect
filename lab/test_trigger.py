"""Hit-detection matrix: does every kick trigger, for many 808 types and notes?

Every case = 8 kicks, one per beat, each new note cuts the previous one (like FL's sampler).
PASS = all 8 hits detected (no missed, no extra) AND no silent beat in the output.

Run: uv run --no-project --python 3.12 --with numba --with numpy python lab/test_trigger.py
"""
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).parent))
from kicklab import engine, spec, synth  # noqa: E402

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


def check(x, pre, beat, params, bpm, expected_hits=HITS):
    l, r, hits = engine.render(x, params, FS, bpm, return_hits=True)
    lat = engine.TOTAL_LATENCY
    end = pre + beat * HITS
    in_song = hits[hits < end]
    onsets = pre + beat * np.arange(HITS)
    on_time = sum(np.any((in_song >= o) & (in_song < o + int(0.015 * FS))) for o in onsets)
    rms = [np.sqrt(np.mean(l[pre + lat + i * beat: pre + lat + (i + 1) * beat] ** 2)) for i in range(HITS)]
    silent = sum(v < 0.01 for v in rms)
    return len(in_song), on_time, silent


def run(params=None, verbose=True):
    params = spec.make_params() if params is None else params
    fails = 0
    total = 0
    for bpm in (150.0, 200.0, 240.0):
        for sustain in (False, True):
            for note in ("D#1", "F1", "C2", "F2", "C3", "F3", "C4"):
                for note_len in (1.0, 0.6):
                    x, pre, beat = loop(note, sustain, bpm, note_len)
                    n_hits, on_time, silent = check(x, pre, beat, params, bpm)
                    ok = n_hits == HITS and on_time == HITS and silent == 0
                    fails += not ok
                    total += 1
                    if verbose and not ok:
                        print(f"FAIL bpm={bpm:.0f} {'sustained' if sustain else 'decaying '} {note:>3} "
                              f"len={note_len}: hits={n_hits} on_time={on_time}/{HITS} silent_beats={silent}")
        # Legato / glide: ONE onset, then one long sustained note. Exactly 1 hit, no false hits.
        beat = int(round(FS * 60.0 / bpm))
        pre = int(0.05 * FS)
        x = np.zeros(pre + beat * HITS + int(0.2 * FS))
        k = synth.kick_808(FS, f_tail=130.8, f_start=654.0, amp_tau=20.0, length=beat * HITS / FS)
        x[pre: pre + len(k)] = k
        _, _, hits = engine.render(x, params, FS, bpm, return_hits=True)
        total += 1
        if len(hits) != 1:
            fails += 1
            print(f"FAIL bpm={bpm:.0f} legato C3: hits={len(hits)} (expected 1)")
    print(f"RESULT: {total - fails}/{total} cases OK -> {'PASS' if fails == 0 else 'FAIL'}")
    return fails == 0


if __name__ == "__main__":
    sys.exit(0 if run() else 1)
