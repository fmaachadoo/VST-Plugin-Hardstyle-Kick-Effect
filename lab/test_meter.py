"""VU meter prototype test (CAPACITOR_SPEC §6.1, lab/kicklab/meter.py <-> source/dsp/meter.h).

Checks: calibration (sine at CALIB_DBFS RMS = 0 VU), ballistics (99 % of the needle after ~300 ms, same fall),
scale (amplitude-linear, -20 bottom, +6 top), peak lamp, report rate. Prints what a default kick reads.
"""
import math
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).parent))
from kicklab import meter, sanatorium, spec, synth  # noqa: E402

FS = 44100.0
fails = []


def check(name, ok, info=""):
    print(f"{'PASS' if ok else 'FAIL'}  {name}  {info}")
    if not ok:
        fails.append(name)


def sine(dbfs_rms, secs, f=100.0):
    t = np.arange(int(secs * FS)) / FS
    return math.sqrt(2.0) * 10 ** (dbfs_rms / 20) * np.sin(2 * np.pi * f * t)


# 1. Calibration: steady sine at CALIB dBFS RMS -> 0 VU; 10 dB less -> -10 VU; 3 dB more -> +3 VU.
C = meter.CALIB_DBFS
for rms, want in ((C, 0.0), (C - 10, -10.0), (C + 3, 3.0)):
    x = sine(rms, 2.0)
    _, vl, vr, _, _ = meter.meter_signal(x, x, FS)
    got = float(np.mean(vl[-10:]))
    check(f"calibration {rms:+.0f} dBFS RMS", abs(got - want) < 0.15 and np.allclose(vl, vr), f"{got:+.2f} VU (want {want:+.1f})")

# 2. Ballistics: step to a 0 VU sine. Needle position (amplitude scale) reaches 99 % of its rise in ~300 ms.
x = np.concatenate([np.zeros(int(0.2 * FS)), sine(C, 1.5, f=1000.0), np.zeros(int(1.5 * FS))])
m = meter.Meter(FS)
ms = []
for i in range(0, len(x), 64):
    blk = x[i:i + 64]
    m.process(blk, blk)
    ms.append(m.ms[0])
ms = np.array(ms)
t = (np.arange(len(ms)) + 1) * 64 / FS
amp = np.sqrt(ms) / (10 ** (meter.CALIB_DBFS / 20))  # 1.0 = 0 VU
on, off = 0.2, 1.7
rise = t[np.argmax((t > on) & (amp >= 0.99))] - on
fall_amp = amp[t > off]
fall = t[t > off][np.argmax(fall_amp <= 0.01 * amp[np.argmin(np.abs(t - off))])] - off
check("rise 99 % in ~300 ms", 0.27 <= rise <= 0.33, f"{rise * 1000:.0f} ms")
check("fall to 1 % in ~ 2 x rise", 0.5 <= fall <= 0.8, f"{fall * 1000:.0f} ms (one-pole on x^2)")

# 3. Scale: amplitude-linear, ends + monotonic.
pos = [meter.scale_pos(v) for v in np.linspace(-25, 9, 200)]
check("scale ends", meter.scale_pos(-20) == 0.0 and abs(meter.scale_pos(6) - 1.0) < 1e-12 and meter.scale_pos(9) == 1.0 and meter.scale_pos(-40) == 0.0)
check("scale monotonic", all(b >= a for a, b in zip(pos, pos[1:])))
check("0 VU at ~47 %", 0.44 < meter.scale_pos(0.0) < 0.50, f"{meter.scale_pos(0.0):.3f}")

# 4. Peak lamp + report rate.
check("peak lamp", meter.peak_lamp(0.95) and not meter.peak_lamp(0.9) and not meter.peak_lamp(0.0))
m = meter.Meter(FS)
reps = m.process(np.zeros(int(FS)), np.zeros(int(FS)))
check("~30 reports / s", 29 <= len(reps) <= 31, f"{len(reps)}")

# 5. Info: what does the default plugin sound read? (calibration guide, no pass / fail)
for bpm in (150.0, 200.0):
    x = np.tile(synth.kick_loop(FS, bpm, hits=4), 3)
    l, r = sanatorium.render(x, spec.make_params(), FS, bpm)
    _, vl, vr, pl, pr = meter.meter_signal(l, r, FS)
    tail = slice(len(vl) // 3, None)
    print(f"info  default kick @ {bpm:.0f} BPM: VU L max {vl[tail].max():+.1f} / mean {vl[tail].mean():+.1f}, "
          f"peak {20 * np.log10(pl.max()):+.2f} dBFS, lamp on {np.mean([meter.peak_lamp(p) for p in pl[tail]]) * 100:.0f} % of reports")

print("\nALL PASS" if not fails else f"\nFAILED: {fails}")
sys.exit(1 if fails else 0)
