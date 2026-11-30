"""Our OTT prototype (kicklab/ott.py) vs the real Xfer OTT.vst3. SANATORIUM_SPEC Part 3.

1. Sine checks: crossover (compression off, sample-exact), stereo link, static curves of every
   control per band (tolerance 0.05 dB).
2. Kicks (spec §6): level envelope within ~1 dB, band spectrum within ~1.5 dB.
3. Other sample rates (48 / 96 kHz): kick level envelope within 0.1 dB.
  - envelope: 5 ms RMS windows, only where the real output is within 40 dB of its peak -> p95 |diff| <= 1 dB
  - spectrum: 1/3-octave band energy (30 Hz .. 16 kHz), bands within 40 dB of the loudest -> max |diff| <= 1.5 dB

Warm-up: the first 2 beats are not compared. Right after a reset the real OTT primes its detector
from the first audio block (a host-reset detail; inside our plugin the OTTs run continuously).

Needs OTT.vst3 installed (not shipped, not in the repo). Writes WAVs to lab/out/ott/ for listening.

Run (Windows Python):
  uv run --no-project --python 3.12 --with pedalboard --with numba --with numpy --with soundfile python lab/test_ott_vs_real.py
"""
import sys
from pathlib import Path

import numpy as np
import pedalboard

sys.path.insert(0, str(Path(__file__).parent))
from kicklab import engine, ott, synth  # noqa: E402
from kicklab.presets import apply_preset  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "lab/out/ott"
OTT_PATH = r"C:\Program Files\Common Files\VST3\OTT.vst3"
FS = 44100.0
BPM = 200.0
WARMUP = int(0.05 * FS) + 2 * int(round(FS * 60 / BPM))  # pre-roll + 2 beats
ENV_P95_DB, SPEC_MAX_DB = 1.0, 1.5

# Our KEYS order -> pedalboard parameter names of the real OTT.
REAL_KEYS = ["depth", "time", "in_gain_db", "out_gain_db", "thresh_l", "thresh_m", "thresh_h",
             "gain_l_db", "gain_m_db", "gain_h_db", "upwd_strgth", "dnwd_strgth"]
REAL_FLAGS = ["clean_xov", "byp_upwd_l", "byp_upwd_m", "byp_upwd_h", "byp_dnwd_l", "byp_dnwd_m", "byp_dnwd_h"]

real = pedalboard.load_plugin(OTT_PATH)


def real_chain(l, r, raws, fs=FS):
    y = np.stack([l, r]).astype(np.float32)
    for raw in raws:
        for k, v in zip(REAL_KEYS, raw):
            real.parameters[k].raw_value = float(v)
        for k in REAL_FLAGS:
            real.parameters[k].raw_value = 0.0
        y = real.process(y, fs, reset=True)
    return y.astype(np.float64)


def env_db(x, win=int(0.005 * FS)):
    n = len(x) // win
    e = np.sqrt(np.mean(x[: n * win].reshape(n, win) ** 2, axis=1))
    return 20 * np.log10(np.maximum(e, 1e-9))


def third_octave_db(x):
    spec = np.abs(np.fft.rfft(x * np.hanning(len(x)))) ** 2
    f = np.fft.rfftfreq(len(x), 1 / FS)
    centers = 1000 * 2.0 ** (np.arange(-15, 13) / 3)  # ~31 Hz .. 16 kHz
    out = []
    for fc in centers:
        m = (f >= fc * 2 ** (-1 / 6)) & (f < fc * 2 ** (1 / 6))
        out.append(10 * np.log10(spec[m].sum() + 1e-30))
    return centers, np.array(out)


def align(a, b, maxlag=8):
    """Lag of b vs a (samples) with the smallest error."""
    n = len(a) - 2 * maxlag
    errs = [np.sum((a[maxlag: maxlag + n] - b[maxlag + k: maxlag + k + n]) ** 2) for k in range(-maxlag, maxlag + 1)]
    return int(np.argmin(errs)) - maxlag


def compare(name, yr, yo):
    lag = align(yr[0], yo[0])
    if lag:
        yo = np.roll(yo, -lag, axis=1)
    m = (yr[0, WARMUP:] + yr[1, WARMUP:]) / 2
    o = (yo[0, WARMUP:] + yo[1, WARMUP:]) / 2
    er, eo = env_db(m), env_db(o)
    keep = er > er.max() - 40
    d = np.abs(er[keep] - eo[keep])
    c, sr = third_octave_db(m)
    _, so = third_octave_db(o)
    kb = sr > sr.max() - 40
    ds = np.abs(sr[kb] - so[kb])
    ok = np.percentile(d, 95) <= ENV_P95_DB and ds.max() <= SPEC_MAX_DB
    worst_band = c[kb][np.argmax(ds)]
    print(f"  {name:28s} env p95 {np.percentile(d, 95):5.2f} max {d.max():5.2f} dB | spec max {ds.max():5.2f} dB"
          f" @ {worst_band:6.0f} Hz | peak real {20*np.log10(np.abs(m).max()):+5.1f} ours {20*np.log10(np.abs(o).max()):+5.1f}"
          f" dBFS | lag {lag:+d}  {'ok' if ok else 'FAIL'}")
    return ok, yo


CURVE_TOL_DB = 0.05
SOLO = {"L": (8, 9), "M": (7, 9), "H": (7, 8)}   # mute the other bands (Gain = -inf)
TONE = {"L": 45.0, "M": 470.0, "H": 8000.0}
I = {k: i for i, k in enumerate(ott.KEYS)}


def sine_checks():
    """Returns the number of failed checks."""
    fails = 0
    # 1a. Crossover + fixed gains: compression off -> both are linear filters. Must be sample-exact.
    imp = np.zeros(8192)
    imp[200] = 0.01
    raw = ott.DEFAULT.copy()
    raw[[I["upward"], I["downward"]]] = 0.0
    yr = real_chain(imp, imp, [raw])[0]
    yo = ott.process(imp, imp, raw, FS)[0]
    e = np.abs(yr - yo).max() / np.abs(yr).max()
    ok = e < 1e-4
    fails += not ok
    print(f"  crossover (compression off): max rel. error {e:.1e}  {'ok' if ok else 'FAIL'}")
    # 1b. Stereo link: loud left, quiet right -> both channels get the same gain.
    t = np.arange(int(1.2 * FS)) / FS
    l, r = 0.3 * np.sin(2 * np.pi * 470 * t), 0.002 * np.sin(2 * np.pi * 470 * t + 1.0)
    raw = ott.DEFAULT.copy()
    raw[list(SOLO["M"])] = 0.0
    yr = real_chain(l, r, [raw])
    yo = np.stack(ott.process(l, r, raw, FS))
    k = slice(-int(0.3 * FS), None)
    d = max(abs(_db_rms(yo[c, k]) - _db_rms(yr[c, k])) for c in range(2))
    ok = d < CURVE_TOL_DB
    fails += not ok
    print(f"  stereo link (L loud, R quiet): max diff {d:.3f} dB  {'ok' if ok else 'FAIL'}")
    # 1c. Static curves: steady sines at many levels, one band solo, controls moved one at a time.
    cases = [("default", {})] + [
        (f"{k}={v}", {k: v}) for k, vals in [
            ("depth", [0.0, 0.3, 0.7]), ("in_gain", [0.3, 0.7]), ("out_gain", [0.3, 0.7]),
            ("upward", [0.0, 0.2, 0.9]), ("downward", [0.0, 0.2, 0.9])] for v in vals
    ] + [("depth=0.6 downward=0.9", {"depth": 0.6, "downward": 0.9})]
    levels = [-90, -70, -50, -40, -30, -20, -10, 0, 12]
    for b in "LMH":
        bcases = cases + [(f"thresh_{b.lower()}={v}", {f"thresh_{b.lower()}": v}) for v in (0.0, 0.2, 0.8, 1.0)] \
                       + [(f"gain_{b.lower()}={v}", {f"gain_{b.lower()}": v}) for v in (0.3, 0.8)]
        worst = (0.0, "")
        for name, over in bcases:
            raw = ott.DEFAULT.copy()
            raw[list(SOLO[b])] = 0.0
            for kk, v in over.items():
                raw[I[kk]] = v
            for lv in levels:
                # 2 s: the real OTT keeps its detector across resets; a loud previous case needs ~1 s to decay
                x = 10 ** (lv / 20) * np.sin(2 * np.pi * TONE[b] * np.arange(int(2.0 * FS)) / FS)
                yr = real_chain(x, x, [raw])[0]
                yo = ott.process(x, x, raw, FS)[0]
                d = abs(_db_rms(yo[k]) - _db_rms(yr[k]))
                worst = max(worst, (d, f"{name} @ {lv:+d} dBFS"))
        ok = worst[0] < CURVE_TOL_DB
        fails += not ok
        print(f"  static curves band {b}: {len(bcases)} settings x {len(levels)} levels, worst {worst[0]:.3f} dB"
              f" ({worst[1]})  {'ok' if ok else 'FAIL'}")
    return fails


def rate_checks():
    """Kicks at 48 / 96 kHz (the real OTT's release is per sample - see ott.REL_FS)."""
    fails = 0
    for fs in (48000.0, 96000.0):
        x = synth.kick_loop(fs, BPM, hits=6)
        l, r = engine.render(x, apply_preset("Default"), fs, BPM)
        warm = int(0.05 * fs) + 2 * int(round(fs * 60 / BPM))
        for name, raws in [("OTT default x1", [ott.DEFAULT]), ("SSSMASH OTT x3", list(ott.SSSMASH_DEFAULT))]:
            m = real_chain(l, r, raws, fs).mean(0)[warm:]
            o = np.stack(ott.chain(l, r, raws, fs)).mean(0)[warm:]
            win = int(0.005 * fs)
            er, eo = env_db(m, win), env_db(o, win)
            k = er > er.max() - 40
            d = np.abs(er[k] - eo[k]).max()
            ok = d <= 0.1
            fails += not ok
            print(f"  {fs / 1000:.0f} kHz {name:16s} env max diff {d:.3f} dB  {'ok' if ok else 'FAIL'}")
    return fails


def _db_rms(x):
    return 10 * np.log10(np.mean(x ** 2) + 1e-30)


def write_pair(sf, tag, yr, yo):
    """Listening WAVs: both scaled by the same factor (real peak -> -1 dBFS), 32-bit float."""
    g = 10 ** (-1 / 20) / max(np.abs(yr).max(), 1e-9)
    sf.write(OUT / f"{tag}_real.wav", (yr * g).T.astype(np.float32), int(FS), subtype="FLOAT")
    sf.write(OUT / f"{tag}_ours.wav", (yo * g).T.astype(np.float32), int(FS), subtype="FLOAT")


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    print("1. Sine checks")
    fails = sine_checks()
    print("2. Kicks")
    try:
        import soundfile as sf
    except ImportError:
        sf = None
    x = synth.kick_loop(FS, BPM, hits=6)
    inputs = {
        "808 dry": (x, x),
        "engine Default": engine.render(x, apply_preset("Default"), FS, BPM),
        "engine Type Alpha": engine.render(x, apply_preset("Type Alpha"), FS, BPM),
        "engine Type Beta": engine.render(x, apply_preset("Type Beta"), FS, BPM),
    }
    # Every control moved (KEYS order: depth time in out thr_l thr_m thr_h g_l g_m g_h up down)
    tweak_a = np.array([0.6, 0.75, 0.4, 0.55, 0.3, 0.7, 0.6, 0.45, 0.55, 0.6, 0.8, 0.25])
    tweak_b = np.array([0.85, 0.1, 0.6, 0.45, 0.65, 0.2, 0.9, 0.7, 0.35, 0.5, 0.2, 0.9])
    configs = {"OTT default x1": [ott.DEFAULT], "SSSMASH OTT x3": list(ott.SSSMASH_DEFAULT),
               "OTT all knobs moved A": [tweak_a], "OTT all knobs moved B": [tweak_b]}
    for cname, raws in configs.items():
        print(cname)
        for iname, (l, r) in inputs.items():
            yr = real_chain(l, r, raws)
            yo = np.stack(ott.chain(l, r, raws, FS))
            ok, yo = compare(iname, yr, yo)
            fails += not ok
            if sf is not None and cname in ("OTT default x1", "SSSMASH OTT x3"):
                write_pair(sf, f"{cname}_{iname}".replace(" ", "_").lower(), yr, yo)
    print("3. Other sample rates")
    fails += rate_checks()
    print("RESULT:", "PASS" if not fails else f"FAIL ({fails})")
    return 0 if not fails else 1


if __name__ == "__main__":
    sys.exit(main())
