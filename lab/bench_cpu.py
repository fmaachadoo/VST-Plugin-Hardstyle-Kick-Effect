"""CPU check: how much faster than real time is the plugin, per oversampling mode?"""
import sys
import time
from pathlib import Path

import numpy as np
import pedalboard

sys.path.insert(0, str(Path(__file__).parent))
from kicklab import spec, synth  # noqa: E402

DLL = Path(__file__).resolve().parents[1] / "build/VST3/Release/UptempoKick.vst3/Contents/x86_64-win/UptempoKick.vst3"
FS = 44100.0
p = pedalboard.load_plugin(str(DLL))
params = list(p.parameters.values())
x = np.tile(synth.kick_loop(FS, 120.0, hits=4), 5).astype(np.float32)
x = np.stack([x, x])
secs = x.shape[1] / FS
# SSSMASH! chain always runs (same cost on / off). HYSTERIA engine B runs only while on, at its preset's
# Quality (Hysteria Preset: Type Beta = 8x, whatever engine A's Quality is).
for smash, hyst in (("Off", "Off"), ("On", "Off"), ("On", "On")):
    for q in spec.QUALITY:
        for par, n in zip(params, spec.make_params(quality=q, stages="3", sssmash=smash, hysteria=hyst)):
            par.raw_value = float(n)
        t0 = time.perf_counter()
        p.process(x, FS, reset=True)
        dt = time.perf_counter() - t0
        print(f"quality {q:>3}, 3 stages, SSSMASH {smash:>3}, HYSTERIA {hyst:>3}: {secs / dt:6.0f}x real time  "
              f"(~{100 * dt / secs:.2f} % of one CPU core)")
