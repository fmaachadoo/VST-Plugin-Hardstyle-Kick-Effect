"""Render a test 808 loop through the built VST3 and through the Python prototype; compare.

Run (Windows Python):
  uv run --no-project --python 3.12 --with pedalboard --with numba --with numpy python lab/test_plugin_vs_proto.py
"""
import sys
from pathlib import Path

import numpy as np
import pedalboard

sys.path.insert(0, str(Path(__file__).parent))
from kicklab import engine, spec, synth  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
# pedalboard cannot scan the bundle folder, so point at the DLL inside it.
PLUGIN = ROOT / "build/VST3/Release/UptempoKick.vst3/Contents/x86_64-win/UptempoKick.vst3"
FS = 44100.0

plugin = pedalboard.load_plugin(str(PLUGIN))
params = list(plugin.parameters.values())
assert len(params) == spec.NUM, f"param count {len(params)} != spec {spec.NUM}"
print("Loaded:", plugin.name, "| latency:", plugin.reported_latency_samples, "samples")

CASES = {
    "defaults": {},
    "punchy": spec.STYLE_PRESETS["Punchy"],
    "hardA_3st_8x": dict(dist_type="Hard A", stages="3", quality="8x"),
    "soft_2x_rootA": dict(dist_type="Soft", quality="2x", root="A"),
    "asym_os_off": dict(dist_type="Asym", quality="Off", width=60),
    "fold_1st": dict(dist_type="Fold", stages="1", lfo1_target="Drive", lfo1_shape="Saw Down"),
    "lfo_density": dict(lfo2_target="Density", lfo2_rate="1/32", lfo2_depth=80, density=30),
}


def plugin_render(x, pn, bpm_guess):
    for p, n in zip(params, pn):
        p.raw_value = float(n)
    plugin.reset()
    y = plugin.process(np.stack([x, x]).astype(np.float32), FS, reset=True)
    return y.astype(np.float64)


def compare(y, ref):
    """Best alignment within +-200 samples (host may compensate latency)."""
    best = (1e9, 0)
    n = ref.shape[1] - 400
    for lag in range(-200, 201):
        a = y[:, 200 + lag: 200 + lag + n]
        b = ref[:, 200: 200 + n]
        err = np.max(np.abs(a - b))
        best = min(best, (err, lag))
    return best


# pedalboard (JUCE) reports 120 BPM to the plugin -> loop at 120 so the tail gate is exercised too.
x = synth.kick_loop(FS, 120.0, hits=4).astype(np.float32).astype(np.float64)
worst = 0.0
bpm_used = None
for name, over in CASES.items():
    pn = spec.make_params(**over)
    y = plugin_render(x, pn, 200)
    results = []
    for bpm in ([bpm_used] if bpm_used else [120.0, 200.0]):
        l, r = engine.render(x, pn, FS, bpm)
        err, lag = compare(y, np.stack([l, r]))
        results.append((err, lag, bpm))
    err, lag, bpm = min(results)
    bpm_used = bpm_used or bpm
    rms = float(np.sqrt(np.mean(y ** 2)))
    print(f"{name:15s} max|plugin-proto|={err:.2e}  lag={lag:+d}  host_bpm={bpm:.0f}  rms={rms:.3f}")
    worst = max(worst, err)

# Extra input signals: the cases that used to go silent (higher / sustained 808s, notes cut early).
def loop(note, sustain, note_len=1.0, bpm=120.0, hits=6):
    beat = int(round(FS * 60.0 / bpm))
    k = synth.kick_808_pitched(FS, note, sustain)[:int(beat * note_len)]
    pre = int(0.05 * FS)
    out = np.zeros(pre + beat * hits + int(0.2 * FS))
    for i in range(hits):
        out[pre + i * beat: pre + i * beat + len(k)] = k
    return out.astype(np.float32).astype(np.float64)


def stop_ring(note="C3", bpm=120.0, hits=4):
    """hits, then the last note keeps ringing for 3 s (the 'sound after I stop' bug)."""
    x = loop(note, True, 1.0, bpm, hits - 1)
    ratio = synth.note_hz(note) / synth.note_hz("F1")
    tail = synth.kick_808(FS, f_tail=43.65 * ratio, f_start=220.0 * ratio, amp_tau=2.0, length=3.0)
    start = int(0.05 * FS) + (hits - 1) * int(round(FS * 60.0 / bpm))
    out = np.zeros(start + len(tail))
    out[: len(x)] = x[: len(out)]
    out[start:] = tail
    return out.astype(np.float32).astype(np.float64)


for name, sig in {"sig_sustain_C3": loop("C3", True), "sig_decay_F3": loop("F3", False),
                  "sig_cut60_C4": loop("C4", True, 0.6), "sig_stop_ring": stop_ring()}.items():
    pn = spec.make_params()
    y = plugin_render(sig, pn, 120)
    l, r, hits = engine.render(sig, pn, FS, bpm_used, return_hits=True)
    err, lag = compare(y, np.stack([l, r]))
    tail_peak = float(np.max(np.abs(y[:, -int(1.5 * FS):])))
    print(f"{name:15s} max|plugin-proto|={err:.2e}  lag={lag:+d}  proto_hits={len(hits)}  "
          f"plugin_peak_last_1.5s={tail_peak:.4f}")
    worst = max(worst, err)

ok = worst < 1e-3
print("RESULT:", "PASS" if ok else "FAIL", f"(worst error {worst:.2e})")
sys.exit(0 if ok else 1)
