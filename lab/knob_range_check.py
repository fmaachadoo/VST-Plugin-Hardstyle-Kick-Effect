"""How much does each knob really change the sound? Renders every knob at min / default / max.

For each knob it prints (min vs max, both rendered with all other knobs at default):
  level  = change of the overall RMS level (dB)
  shape  = average change of the spectrum shape over 1/3-octave bands, level removed (dB)
  peak   = biggest single-band change (dB), level removed
  hit    = change of the loudness-over-time curve (95th percentile, 5 ms frames, level removed)
  tf     = timbre over time: 1/3-octave bands in 12 ms frames, 95th percentile of the change (dB).
           Catches short or moving changes (Punch envelope, LFOs) that the averages hide.
  side   = change of the side (stereo) level (dB) - only Width-type knobs move it

Rule of thumb: a knob feels "weak" when peak, hit and tf all stay below ~3 dB (and side too).

SANATORIUM OTT knobs (ott1_depth ...): rendered with SSSMASH! on (else they do nothing). Note: the limiter
after OTT x3 hides most level changes -> look at shape / peak / tf.

Run: uv run --no-project --python 3.12 --with numba --with numpy python lab/knob_range_check.py [knob ...]
     "ott" = all 36 OTT knobs, "kick" = all KICK + MOD knobs (default: both).
"""
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).parent))
from kicklab import sanatorium, spec, synth  # noqa: E402

FS, BPM = 44100.0, 200.0
X = synth.kick_loop(FS, BPM, hits=4)

# 1/3-octave band edges, 30 Hz .. 16 kHz
CENTERS = 1000.0 * 2.0 ** (np.arange(-15, 13) / 3.0)
CENTERS = CENTERS[(CENTERS > 30) & (CENTERS < 16000)]


def render(pn):
    l, r = sanatorium.render(X, pn, FS, BPM)  # whole plugin (SSSMASH! only when its param is on)
    return 0.5 * (l + r), 0.5 * (l - r)


BAND_MASKS = None


def tf_db(y):
    """1/3-octave band levels per 12 ms frame -> (frames, bands) in dB."""
    global BAND_MASKS
    n, hop = 1024, 512
    f = np.fft.rfftfreq(n, 1.0 / FS)
    if BAND_MASKS is None:
        BAND_MASKS = np.array([(f >= c / 2 ** (1 / 6)) & (f < c * 2 ** (1 / 6)) for c in CENTERS[CENTERS > 90]], float)
    win = np.hanning(n)
    idx = np.arange(0, len(y) - n, hop)
    spec_ = np.abs(np.fft.rfft(np.stack([y[i:i + n] * win for i in idx]), axis=1)) ** 2
    return 10 * np.log10(spec_ @ BAND_MASKS.T + 1e-20)


def bands_db(y):
    n = 4096
    win = np.hanning(n)
    frames = [y[i:i + n] * win for i in range(0, len(y) - n, n // 2)]
    p = np.mean([np.abs(np.fft.rfft(f)) ** 2 for f in frames], axis=0)
    f = np.fft.rfftfreq(n, 1.0 / FS)
    out = []
    for c in CENTERS:
        m = (f >= c / 2 ** (1 / 6)) & (f < c * 2 ** (1 / 6))
        out.append(10 * np.log10(np.sum(p[m]) + 1e-20))
    return np.array(out)


def env_db(y):
    h = int(0.005 * FS)
    fr = y[: len(y) // h * h].reshape(-1, h)
    return 20 * np.log10(np.sqrt(np.mean(fr ** 2, axis=1)) + 1e-6)


def rms_db(y):
    return 20 * np.log10(np.sqrt(np.mean(y ** 2)) + 1e-12)


def compare(a, b):
    """a, b = (mid, side) renders. Returns level, shape, peak, hit, tf, side."""
    (a, sa), (b, sb) = a, b
    level = rms_db(b) - rms_db(a)
    d = bands_db(b) - bands_db(a) - level
    e = env_db(b) - env_db(a) - level
    loud = env_db(a) > env_db(a).max() - 40  # ignore silence
    ta, tb = tf_db(a), tf_db(b)
    cells = (ta > ta.max() - 50) | (tb > tb.max() - 50)
    t = np.abs(tb - ta - level)[cells]
    return (level, float(np.mean(np.abs(d))), float(np.max(np.abs(d))), float(np.percentile(np.abs(e[loud]), 95)),
            float(np.percentile(t, 95)), rms_db(sb) - rms_db(sa))


def main(keys):
    knobs = [p for p in spec.PARAMS if p[6] != "list"]
    if keys == ["ott"]:
        knobs = [p for p in knobs if p[0].startswith("ott")]
    elif keys == ["kick"]:
        knobs = [p for p in knobs if spec.INDEX[p[0]] < spec.NUM_KICK]
    elif keys:
        knobs = [p for p in knobs if p[0] in keys]
    base = spec.make_params(sssmash="Off")  # kick knobs: engine only (SSSMASH! is on by default, §8.1)
    smash = spec.make_params(sssmash="On")
    print(f"{'knob':15s} {'range':>18s} | {'level':>6s} {'shape':>6s} {'peak':>6s} {'hit':>6s} {'tf':>6s} {'side':>6s}   (min -> max, dB)")
    for p in knobs:
        key, unit, lo, hi = p[0], p[2], p[3], p[4]
        i = spec.INDEX[key]
        p0, p1 = (smash if key.startswith("ott") else base).copy(), (smash if key.startswith("ott") else base).copy()
        p0[i], p1[i] = 0.0, 1.0
        level, shape, peak, hit, tf, side = compare(render(p0), render(p1))
        weak = "  <- weak" if abs(level) < 1.5 and max(peak, hit, tf, abs(side)) < 3.0 else ""
        rng = f"{lo:g}..{hi:g} {unit}"
        print(f"{key:15s} {rng:>18s} | {level:+6.1f} {shape:6.1f} {peak:6.1f} {hit:6.1f} {tf:6.1f} {side:+6.1f}{weak}")


if __name__ == "__main__":
    main(sys.argv[1:])
