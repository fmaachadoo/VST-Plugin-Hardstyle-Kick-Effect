"""Listening renders for SSSMASH! (SANATORIUM_SPEC Part 4).

Per kick preset (Default, Type Alpha), 3 WAVs in lab/out/sssmash/ (float, same gain):
  *_1_off.wav       our plugin, SSSMASH! off
  *_2_ours.wav      our plugin, SSSMASH! on (our OTT x3 -> limiter)
  *_3_real_ott.wav  our plugin (off) -> the REAL OTT.vst3 x3 (§3.1 values) -> our limiter (Python)
2 vs 3 = how close our OTT is to the old FL chain. Needs OTT.vst3 installed.

Run (Windows Python):
  uv run --no-project --python 3.12 --with pedalboard --with numba --with numpy --with soundfile python lab/render_sssmash.py
"""
import sys
from pathlib import Path

import numpy as np
import pedalboard
import soundfile as sf

sys.path.insert(0, str(Path(__file__).parent))
from kicklab import limiter, ott, spec, synth  # noqa: E402
from kicklab.presets import apply_preset  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
PLUGIN = ROOT / "build/VST3/Release/UptempoKick.vst3/Contents/x86_64-win/UptempoKick.vst3"
OTT_PATH = r"C:\Program Files\Common Files\VST3\OTT.vst3"
OUT = ROOT / "lab/out/sssmash"
FS = 44100.0
REAL_KEYS = ["depth", "time", "in_gain_db", "out_gain_db", "thresh_l", "thresh_m", "thresh_h",
             "gain_l_db", "gain_m_db", "gain_h_db", "upwd_strgth", "dnwd_strgth"]
REAL_FLAGS = ["clean_xov", "byp_upwd_l", "byp_upwd_m", "byp_upwd_h", "byp_dnwd_l", "byp_dnwd_m", "byp_dnwd_h"]

plugin = pedalboard.load_plugin(str(PLUGIN))
params = list(plugin.parameters.values())
real = pedalboard.load_plugin(OTT_PATH)


def run_plugin(x, pn):
    for p, n in zip(params, pn):
        p.raw_value = float(n)
    plugin.reset()
    return plugin.process(np.stack([x, x]).astype(np.float32), FS, reset=True).astype(np.float64)


def real_chain(y):
    y = y.astype(np.float32)
    for raw in ott.SSSMASH_DEFAULT:
        for k, v in zip(REAL_KEYS, raw):
            real.parameters[k].raw_value = float(v)
        for k in REAL_FLAGS:
            real.parameters[k].raw_value = 0.0
        y = real.process(y, FS, reset=True)  # host compensates OTT's 2-sample latency
    l, r = limiter.process(y[0].astype(np.float64), y[1].astype(np.float64), FS)
    d = limiter.lookahead(FS)
    return np.stack([np.concatenate([l[d:], np.zeros(d)]), np.concatenate([r[d:], np.zeros(d)])])


def env_db(x, win=int(0.005 * FS)):
    p = np.convolve(np.mean(x ** 2, axis=0), np.ones(win) / win, mode="same")
    return 10 * np.log10(p + 1e-12)


OUT.mkdir(parents=True, exist_ok=True)
x = synth.kick_loop(FS, 120.0, hits=8)  # pedalboard sends 120 BPM to the plugin
print(f"{'preset':12s} {'peak ours':>10s} {'peak real':>10s} {'RMS ours':>9s} {'RMS real':>9s} {'env diff p95':>13s}")
for name in ("Default", "Type Alpha"):
    base = apply_preset(name)
    off = base.copy()
    off[spec.INDEX["sssmash"]] = 0.0
    on = base.copy()
    on[spec.INDEX["sssmash"]] = 1.0
    y_off = run_plugin(x, off)
    y_ours = run_plugin(x, on)
    y_real = real_chain(y_off)
    loud = env_db(y_real) > -40
    diff = np.percentile(np.abs(env_db(y_ours) - env_db(y_real))[loud], 95)
    db = lambda v: 20 * np.log10(v)
    print(f"{name:12s} {db(np.max(np.abs(y_ours))):+9.2f}  {db(np.max(np.abs(y_real))):+9.2f}  "
          f"{db(np.sqrt(np.mean(y_ours ** 2))):+8.1f}  {db(np.sqrt(np.mean(y_real ** 2))):+8.1f}  {diff:10.2f} dB")
    tag = name.lower().replace(" ", "_")
    for i, (sfx, y) in enumerate((("off", y_off), ("ours", y_ours), ("real_ott", y_real)), 1):
        sf.write(OUT / f"{tag}_{i}_{sfx}.wav", y.T.astype(np.float32), int(FS), subtype="FLOAT")
print("WAVs:", OUT)
