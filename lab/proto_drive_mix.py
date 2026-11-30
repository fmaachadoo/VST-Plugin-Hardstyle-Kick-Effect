"""Python prototype of the test DSP: Drive (tanh soft clip) + Mix.

Must match source/processor.cpp + source/params.h.
"""
import numpy as np

DRIVE_MAX_DB = 36.0


def drive_mix(x: np.ndarray, drive_db: float, mix_pct: float) -> np.ndarray:
    gain = 10.0 ** (drive_db / 20.0)
    wet = np.tanh(gain * x)
    mix = mix_pct / 100.0
    return x + mix * (wet - x)


def test_kick(sr: int = 44100, length: float = 0.35) -> np.ndarray:
    """Simple 808-like kick: fast pitch drop 200 -> 50 Hz, exponential decay."""
    t = np.arange(int(sr * length)) / sr
    freq = 50.0 + 150.0 * np.exp(-t / 0.025)
    phase = 2 * np.pi * np.cumsum(freq) / sr
    amp = 0.85 * np.exp(-t / 0.14) * np.minimum(1.0, t / 0.002)
    return (amp * np.sin(phase)).astype(np.float32)
