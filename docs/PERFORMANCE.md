# Performance + real-time safety

Review from v1.0.0 (2026-12-01). Findings only, **no code changed**.

## TL;DR

| Question | Answer |
|---|---|
| Is the UI heavy on CPU? | **No.** It only redraws small parts, about 30 times per second. |
| Does the UI get in the way of the audio? | **No.** The UI and the audio run on different threads. The only link is a lock-free queue (VU meter). |
| Move drawing to OpenGL / Direct3D / Vulkan? | **No.** On Windows, VSTGUI already draws with **Direct2D** (GPU, built on Direct3D). |
| Is the audio thread real-time safe? | **Yes.** Two small notes below. |
| Add `log10` / `pow` lookup tables? | **Not now.** About half a day of work to save ~0.5–1.5 % of one CPU core. |

## CPU use (`lab/bench_cpu.py`, 44.1 kHz, 3 stages)

| Quality | SSSMASH! off | SSSMASH! on | SSSMASH! + HYSTERIA |
|---|---|---|---|
| Off | 1.83 % | 1.84 % | 4.62 % |
| 2x | 2.33 % | 2.35 % | 5.12 % |
| 4x | 2.85 % | 2.92 % | 5.68 % |
| 8x | 3.82 % | 3.86 % | 6.60 % |

% = share of one CPU core.

- SSSMASH! looks free because its OTT chain **always runs** (a level jump on start-up would be worse). Its cost is already in every number.
- HYSTERIA (engine B) roughly doubles the cost. It only runs while it is on or fading out.

## UI (graphics)

All of these run on the **UI thread**.

| Part | Cost | When |
|---|---|---|
| VU meters + glow | tiny | 30 fps timer (`Theme::Vu::frameMs`) |
| Knob zone pulse | tiny | 25 fps, only visible knobs inside the expert zone |
| Capacitor image recolor (~360 k pixels, CPU) | medium | only when TONE / BODY change |
| Kick preview render | medium | at most every 40 ms, only while a knob moves |
| Rays flicker (WOBBLE) | small | redraw only when the opacity changes by more than 0.002 |

Why we don't use raw OpenGL / Vulkan:

- We would have to redo text, fonts, knobs and bitmaps by hand. That means weeks of work for almost no gain.
- If we ever need more speed, move only the **recolor** to a GPU shader. It's a small, local change.

## Real-time safety (audio thread)

| Rule | Status |
|---|---|
| No memory allocation in `process()` | ✅ Buffers are made in `setupProcessing` / `prepare` |
| No locks | ✅ Atomic dirty flags. The VU meter uses the SDK Data Exchange (lock-free one-reader-one-writer ring buffer). |
| No file I/O / system calls | ✅ None |
| Coefficients only when needed | ✅ Engine filters every 16 samples (`kCtrl`, needed because the envelopes move). OTT only when an OTT knob changes. |
| Denormals | ✅ FTZ + DAZ set in `process()` |
| UI busy / closed | ✅ The meter report is dropped. Audio never waits. |

### Open notes (not urgent)

| # | What | Risk |
|---|---|---|
| 1 | `Processor::setState` writes param values while audio may be running (data race) | Very low. At worst one block mixes old and new values. |
| 2 | `log10` + `pow` / `exp` run per sample in the OTT parts (engine inner OTT at the oversampled rate, SSSMASH! OTT ×3) | CPU only, not a safety issue. See below. |

## `log10` / `pow` lookup tables: decision

| Item | Estimate |
|---|---|
| Effort | ~½ day: C++ `fastmath.h` + Python mirror (`engine.py`, `ott.py`) + re-run all tests |
| Gain | `log10` / `pow` = maybe ⅓–½ of the time (**not profiled**). Off: ~1.8 → ~1.2 %. 8x: ~3.9 → ~2.5 %. |
| Risk | Tiny sound changes (~0.001 dB). Test tolerances may need a small change. |

Cheaper options, if CPU ever becomes a problem:

1. **Profile first** (~30 min) to see where the time really goes.
2. **Skip `exp` / `pow` when the gain is 0 dB** (level between the two thresholds). Free, same sound.
3. **Fast `log2`** (bit tricks + a small polynomial, no table): same speed as a table, error ~1e-5 dB.

**Decision (2026-12-01):** keep the code as it is.
