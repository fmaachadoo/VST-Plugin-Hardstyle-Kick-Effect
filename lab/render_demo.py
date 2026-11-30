"""Render the R1 recipe on a test 808 loop -> WAVs + plot in lab/out/.

Run: uv run --no-project --python 3.12 --with numba --with numpy --with soundfile --with matplotlib python lab/render_demo.py
"""
import sys
import time
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
import numpy as np  # noqa: E402
import soundfile as sf  # noqa: E402

sys.path.insert(0, str(Path(__file__).parent))
from kicklab import engine, spec, synth  # noqa: E402

OUT = Path(__file__).parent / "out"
OUT.mkdir(exist_ok=True)
FS, BPM = 44100.0, 200.0

dry = synth.kick_loop(FS, BPM, hits=4)
sf.write(OUT / "r1_dry.wav", dry, int(FS))

variants = {
    "default": spec.make_params(),
    "punchy": spec.make_params(**spec.STYLE_PRESETS["Punchy"]),
    "soft_3stages": spec.make_params(dist_type="Soft", stages="3"),
    "no_os": spec.make_params(quality="Off"),
}
for name, p in variants.items():
    t0 = time.time()
    l, r = engine.render(dry, p, FS, BPM)
    dt = time.time() - t0
    sf.write(OUT / f"r1_{name}.wav", np.stack([l, r], 1), int(FS))
    mono = 0.5 * (l + r)
    side = 0.5 * (l - r)
    print(f"{name:13s} peak={np.max(np.abs(l)):.3f} rms={np.sqrt(np.mean(mono**2)):.3f} "
          f"side_rms={np.sqrt(np.mean(side**2)):.4f} nan={np.isnan(l).any()} time={dt:.2f}s")

# Plot: one hit, default
l, r = engine.render(dry, variants["default"], FS, BPM)
t = np.arange(len(dry)) / FS
fig, ax = plt.subplots(2, 1, figsize=(12, 6), sharex=True)
ax[0].plot(t, dry, lw=0.6, color="gray")
ax[0].set_title("dry 808 loop (200 BPM)")
ax[1].plot(t, l, lw=0.6, color="tab:red")
ax[1].set_title("R1 default (L)")
for a in ax:
    a.set_ylim(-1.05, 1.05)
    a.grid(alpha=0.3)
fig.tight_layout()
fig.savefig(OUT / "r1_default.png", dpi=90)
print("saved", OUT)
