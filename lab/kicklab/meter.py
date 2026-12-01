"""VU meter (CAPACITOR_SPEC §6.1). Line-by-line mirror of source/dsp/meter.h.

Signal = the FINAL plugin output (after SSSMASH! / HYSTERIA / safety clip), per channel (L, R).
Processor side: one-pole RMS ("VU ballistics") per sample + max |x| since the last report.
Every ~1/30 s it sends one report (vu_l, vu_r, peak_l, peak_r) to the UI (Data Exchange API).
UI side: VU dB -> needle position (scale_pos), peak lamp (>= -0.5 dBFS, held 100 ms = blinks per kick).
"""
import math

import numpy as np

TAU_S = 0.0765          # one-pole on x^2: the needle reaches 99 % of its final reading after ~300 ms
CALIB_DBFS = -10.0      # 0 VU = -10 dBFS RMS (spec start -8: the default kick read only -3.5 VU)
REPORT_HZ = 30.0        # reports per second to the UI
VU_MIN, VU_MAX = -20.0, 6.0  # scale range (v0.16: up to +6 VU)
PEAK_LAMP_DBFS = -0.5   # peak lamp on at / above this
PEAK_HOLD_S = 0.1       # lamp hold time (UI). Spec start 300 ms: lamp stayed lit (safety clip = -0.3 dBFS on every kick)
FLOOR = 1e-12           # mean square floor (= -120 dB)


class Meter:
    def __init__(self, fs):
        self.coef = 1.0 - math.exp(-1.0 / (TAU_S * fs))
        self.period = max(1, int(round(fs / REPORT_HZ)))
        self.reset()

    def reset(self):
        self.ms = [0.0, 0.0]
        self.peak = [0.0, 0.0]
        self.count = 0

    def process(self, l, r):
        """l, r: blocks of samples. Returns the reports [(ms_l, ms_r, peak_l, peak_r), ...] sent in this block."""
        reports = []
        for i in range(len(l)):
            x = (float(l[i]), float(r[i]))
            for ch in range(2):
                self.ms[ch] += self.coef * (x[ch] * x[ch] - self.ms[ch])
                self.peak[ch] = max(self.peak[ch], abs(x[ch]))
            self.count += 1
            if self.count >= self.period:
                reports.append((self.ms[0], self.ms[1], self.peak[0], self.peak[1]))
                self.peak = [0.0, 0.0]
                self.count = 0
        return reports


def vu_db(ms):
    """Mean square -> VU reading in dB (0 VU = CALIB_DBFS RMS)."""
    return 10.0 * math.log10(max(ms, FLOOR)) - CALIB_DBFS


def scale_pos(vu):
    """VU dB -> needle position 0 (bottom, -20) ... 1 (top, +6). A real VU scale is linear in AMPLITUDE:
    -20 sits at the very bottom, 0 VU at ~47 % (v0.16 scale to +6; was ~70 % with +3)."""
    v = min(max(vu, VU_MIN), VU_MAX)
    lo, hi = 10.0 ** (VU_MIN / 20.0), 10.0 ** (VU_MAX / 20.0)
    return (10.0 ** (v / 20.0) - lo) / (hi - lo)


def peak_lamp(peak):
    return peak > 0.0 and 20.0 * math.log10(peak) >= PEAK_LAMP_DBFS


def meter_signal(l, r, fs):
    """Whole signal -> arrays (t, vu_l, vu_r, peak_l, peak_r), one row per report."""
    m = Meter(fs)
    reps = np.array(m.process(np.asarray(l, np.float64), np.asarray(r, np.float64)))
    t = (np.arange(len(reps)) + 1) * m.period / fs
    vu = np.vectorize(vu_db)
    return t, vu(reps[:, 0]), vu(reps[:, 1]), reps[:, 2], reps[:, 3]
