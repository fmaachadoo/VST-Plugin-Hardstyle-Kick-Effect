"""Test source: a clean 808-style kick (same every hit), tuned to a root note."""
import numpy as np


def kick_808(fs=44100.0, f_tail=43.65, length=0.33, f_start=220.0, pitch_tau=0.03, amp_tau=0.22):
    t = np.arange(int(fs * length)) / fs
    freq = f_tail + (f_start - f_tail) * np.exp(-t / pitch_tau)
    phase = 2 * np.pi * np.cumsum(freq) / fs
    amp = np.exp(-t / amp_tau) * np.minimum(1.0, t / 0.001)
    return 0.9 * amp * np.sin(phase)


def kick_loop(fs=44100.0, bpm=200.0, hits=4, preroll=0.05, **kw):
    """`hits` kicks on the beat, after a short silence. Each new hit cuts the previous one."""
    beat = int(round(fs * 60.0 / bpm))
    k = kick_808(fs, **kw)[:beat]
    pre = int(fs * preroll)
    out = np.zeros(pre + beat * hits + int(0.1 * fs))
    for i in range(hits):
        out[pre + i * beat: pre + i * beat + len(k)] += k
    return out


def note_hz(name):
    """'F1' -> 43.65 Hz, 'C3' -> 130.8 Hz."""
    names = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
    pitch, octave = name[:-1], int(name[-1])
    midi = 12 * (octave + 1) + names.index(pitch)
    return 440.0 * 2.0 ** ((midi - 69) / 12.0)


def kick_808_pitched(fs, note, sustain=False):
    """Like a sampler 808 played on another note: whole sample (sweep + tail) pitched by the same ratio."""
    ratio = note_hz(note) / note_hz("F1")
    return kick_808(fs, f_tail=43.65 * ratio, f_start=220.0 * ratio,
                    amp_tau=2.0 if sustain else 0.22, length=1.0)
