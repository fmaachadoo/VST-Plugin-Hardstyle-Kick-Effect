# OTT study (SANATORIUM_SPEC Part 3)

How the real Xfer **OTT.vst3** works, measured with pedalboard. Result: our Python model
`lab/kicklab/ott.py` matches it within **0.001 dB** on sines and **≤ 0.06 dB** on kicks.
Check: `lab/test_ott_vs_real.py` (needs OTT.vst3 installed; OTT is not shipped or committed).

## 1. Signal flow

```
in ─► × In Gain × pre gain (+3.64 dB) ─► LR4 crossover tree: 88.3 Hz, 2500 Hz
        │
        ├─ per band (L / M / H), stereo linked:
        │    detector power  p = L² + R²
        │    ─► RMS one-pole, 10 ms (up and down)
        │    ─► peak hold: jumps up at once, then FREE decay (Release × Time)
        │    ─► level dB ─► static curve:  below T_up: boost (upward)
        │                                  above T_dn: cut (downward)
        │    gain = curve × Depth, × band output gain × Gain L/M/H
        │    applied to the band delayed by 2 samples (= look-ahead)
        │
        └─ sum of bands ─► × Out Gain ─► out
```

The numbers are Ableton's **"OTT" Multiband Dynamics preset** + a hidden **+3.64 dB pre gain**.

## 2. Constants

| | Low | Mid | High |
|---|---|---|---|
| Crossover | LR4 88.3 Hz | | LR4 2500 Hz |
| T_up (upward threshold, dB) | −40.8 | −41.8 | −40.8 |
| T_dn (downward threshold, dB) | −33.8 | −30.2 | −35.5 |
| Upward slope @ 100 % | 0.75 (4:1) | 0.75 | 0.75 |
| Downward slope @ 100 % | 0.999 (1000:1) | 0.99 (100:1) | 0.99 |
| Band output gain | +10.3 dB | +5.7 dB | +10.3 dB |
| Release @ Time 100 % | 35.25 ms | 35.25 ms | 16.5 ms |
| Max boost / max cut | 36 / 40 dB | 36 / 40 dB | 36 / 40 dB |

- Detector level = 10·log10(L² + R²) → a mono sine reads at its **peak** level (2 channels = +3 dB).
- Release = Ableton release ÷ 8 (282 / 282 / 132 ms). Ableton's per-band **attack is ignored**: one 10 ms RMS.

## 3. Controls (OTT's normalized value n → effect)

| Control | Display | Effect |
|---|---|---|
| Depth | 0–100 % | Curve × d (dB). Pre gain + band gains: amplitude **1 + d·(g − 1)**. Max boost/cut stay 36/40 dB. |
| Time | n ≤ 0.5: 200n % · above: 100 + 1800(n − 0.5) % | Release × Time % (RMS 10 ms stays) |
| In / Out Gain | −inf … +19.1 dB | amplitude: n ≤ 0.5: 2n · above: 1 + 16(n − 0.5) |
| Thresh L/M/H | 0–200 | both thresholds + **48·(n − 0.5) dB** (−24 … +24) |
| Gain L/M/H | −inf … +6 dB | amplitude 2n |
| Upward | 0–200 % | slope 0.75 · 2n · d |
| Downward | 0–200 % | slope S_dn · **min(2n · d, 1)** (above 100 % only matters when Depth < 100 %) |
| Band bypasses, Clean xover | — | not modelled (always off) |

## 4. Quirks (copied on purpose)

| Quirk | Effect |
|---|---|
| **Look-ahead 2 samples** | Gain sees the band 2 samples early (any sample rate). OTT reports 2 samples latency. |
| **Release is per sample** (tuned at 44.1 kHz) | At 48 kHz release is 1.09× faster, at 96 kHz 2.18×. Model: `REL_FS = 44100`. |

Not modelled (host-reset details): right after a reset OTT primes its detector from the first audio
block, and its detector is not fully cleared by a reset. Inside our plugin the OTTs run continuously.

## 5. How it was found (short)

| Step | Method | Finding |
|---|---|---|
| Crossover | Upward = Downward = 0 → OTT is linear. Impulse response per band (other bands Gain = −inf) | Exact LR4 tree, fixed band gains (error 0.000 dB) |
| Static curves | Steady sines per band, −100 … +24 dBFS, every control moved | Thresholds, slopes, limits, value curves |
| Detector | Level steps (sine + band noise), gain(t) = out ÷ band-filtered in, model fits | Noise gets 5–6 dB more cut than a sine of equal RMS → peak hold; straight-line release → free decay; 10 ms RMS attack + 10 ms release floor at Time 0 |
| Stereo | Loud left / quiet right; equal channels | Linked, power sum |
| Depth | Flat gain + thresholds + slopes at Depth 0…100 % | Linear amplitude blend of the gains |
| Sample rate | Same tests at 48 / 96 kHz | Only the release does not scale |
