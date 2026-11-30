# SANATORIUM Spec — Presets · SSSMASH! · HYSTERIA

> Spec only. **No code here.** Status: ✅ **Part 1 done (v0.5.0)** · Parts 2–6 open (2026-11-30).
> Work in **parts**. One part per request → user verifies → next part. Never one-shot.
> Related: [`PLUGIN_DESIGN.md`](PLUGIN_DESIGN.md) (current plugin), [`UI_STYLE.md`](UI_STYLE.md) (look).

## 1. What we add (summary)

| Feature | Where | What it does |
|---|---|---|
| **Preset selector** | Header (top bar) | Loads all KICK + MOD knob values. Presets: **Default**, **Type Alpha**, **Type Beta**. Only we add presets (in code). |
| **SSSMASH!** | Bottom-left square toggle | Sends the plugin output through **3 OTTs → safe limiter**. Off by default. |
| **HYSTERIA** | Square toggle next to SSSMASH! | Runs a **second Pesado engine** after everything (own preset, no SSSMASH). Off by default. |
| **SANATORIUM SETTINGS** | New 3rd tab | OTT settings for SSSMASH! (as an OTT preset) + which preset HYSTERIA uses |

## 2. Signal chain

```
 in ─► ENGINE A (main knobs) ─┬─ SSSMASH off ──────────────────────────────┐
                              └─ SSSMASH on ─► OTT 1 ► OTT 2 ► OTT 3 ► LIMITER ┤
                                                                                │
        ┌───────────────────────────────────────────────────────────────────────┘
        ├─ HYSTERIA off ─────────────────────────────────► out
        └─ HYSTERIA on ─► ENGINE B (Hysteria preset, no SSSMASH) ─► out
```

| SSSMASH | HYSTERIA | Output |
|---|---|---|
| off | off | A (same as today) |
| on | off | A → OTT×3 → Limiter |
| off | on | A → B |
| on | on | A → OTT×3 → Limiter → B |

- This rebuilds the user's old FL chain: `Pesado → OTT A → OTT B → OTT C → Pesado #2 → …`.
- Engine B = a full copy of the current engine (own trigger, envelopes, safety clip).
- Engine B ends with its own safety clip (−0.3 dBFS), so the final out stays safe.

## 3. Recorded values (source of truth — no need to read the project again)

Source: the user's FL test project `PLUGIN_TEST.flp` (save 09:29), Mixer Track 1.
Decoded from the `.flp` bytes; OTT values converted with the real `OTT.vst3` in pedalboard.

### 3.1 SSSMASH! OTT preset "Default" (= OTT A, B, C)

Display values (what OTT shows):

| OTT param | OTT 1 (was A) | OTT 2 (was B) | OTT 3 (was C) |
|---|---|---|---|
| Depth | 100 % | 100 % | 100 % |
| Time | 100 % | 100 % | 100 % |
| In Gain | 0.0 dB | 0.0 dB | **+10.4 dB** |
| Out Gain | 0.0 dB | 0.0 dB | 0.0 dB |
| Thresh Low | 100 | 100 | 100 |
| Thresh Mid | 100 | 100 | **179** |
| Thresh High | 100 | **0** | **200** |
| Gain Low | 0.0 dB | **+0.2 dB** | **+0.3 dB** |
| Gain Mid | 0.0 dB | 0.0 dB | 0.0 dB |
| Gain High | 0.0 dB | 0.0 dB | 0.0 dB |
| Upward | 100 % | 100 % | 100 % |
| Downward | **66 %** | **30 %** | **31 %** |
| Band bypasses (6) | none | none | none |
| Clean crossover | off | off | off |

Raw normalized values (0–1, OTT's own parameter values — **exact**, use these in code):

| OTT param | OTT 1 | OTT 2 | OTT 3 |
|---|---|---|---|
| depth | 1.000000 | 1.000000 | 1.000000 |
| time | 0.500000 | 0.500000 | 0.500000 |
| in_gain | 0.500000 | 0.500000 | **0.645000** |
| out_gain | 0.500000 | 0.500000 | 0.500000 |
| clean_xov | 0 | 0 | 0 |
| thresh_l | 0.500000 | 0.500000 | 0.500000 |
| thresh_m | 0.500000 | 0.500000 | **0.896739** |
| thresh_h | 0.500000 | **0.000000** | **1.000000** |
| gain_l | 0.500000 | **0.510000** | **0.515000** |
| gain_m | 0.500000 | 0.500000 | 0.500000 |
| gain_h | 0.500000 | 0.500000 | 0.500000 |
| byp_* (6) | 0 | 0 | 0 |
| upwd_strgth | 0.500000 | 0.500000 | 0.500000 |
| dnwd_strgth | **0.330000** | **0.150000** | **0.155000** |

### 3.2 Kick preset "Default"

= today's defaults in `source/params.h` (R1 recipe). Unchanged.

### 3.3 Kick preset "Type Alpha" (Mixer Track 1, slot 1 — current save)

Only values that differ from Default. Everything else = Default.

| Param | Type Alpha | Default |
|---|---|---|
| Stages | **3** | 2 |
| Quality | **8x** | 4x |
| Drive | **86.25 %** | 75 % |
| Crunch | **4.35 dB** | 2.7 dB |
| Punch | **8.60 dB** | 8.4 dB |
| Output | **−9.75 dB** | 0 dB |
| Trig Sens | **50.33 %** | 50 % |

Exact normalized values: stages 1.0 · quality 1.0 · drive 0.867857 · crunch 0.435000 · punch 0.393333 · output 0.475000 · trig_sens 0.505000.

### 3.4 Kick preset "Type Beta" (old slot 5 = the 2nd Pesado, from an FL backup of the same project)

This was the Pesado wired **after** the OTTs = exactly what HYSTERIA rebuilds. Only values that differ from Default:

| Group | Param | Type Beta |
|---|---|---|
| Switches | Stages / Env style / Quality | **3** / **Punchy** / **8x** |
| Sound | Drive | **67.50 %** |
| | Tone | **530.5 Hz** |
| | Crunch | **3.95 dB** |
| | Mud cut | **18.0 dB** (max) |
| | Punch | **7.02 dB** |
| | Reso | **Q 24** (max) |
| Punch env | Time | **13.33 %** |
| Sub env | Decay / Hold / Slide | **15 %** / **35 %** / **20 %** |
| Density env | Start / End / Rise at / Rise to | **15** / **70** / **20** / **50 %** |
| Tail · Trig | Fade / Sens | **12 %** / **52.0 %** |
| LFO 1 | Target / Rate / Depth / Fade | **Crunch** / **1/64** / **100 %** / **36.5 %** |
| LFO 2 | Target / Rate / Depth / Fade | **Tok** / **1/64** / **100 %** / **100 %** |

Exact normalized values: stages 1.0 · style 0.5 · quality 1.0 · drive 0.492857 · tone 0.251256 · crunch 0.395 · mud 1.0 ·
punch 0.235 · reso 1.0 · punch_time 0.541025 · sub_decay 0.155172 · sub_hold 0.275 · sub_slide 0.3 · dens_start 0.2 ·
dens_end 0.542857 · dens_rise_from 0.2 · dens_rise_to 0.355 · tail_fade 0.47 · trig_sens 0.53 · lfo1_target 0.714286 ·
lfo1_rate 1.0 · lfo1_depth 1.0 · lfo1_fade 0.365 · lfo2_target 0.285714 · lfo2_rate 1.0 · lfo2_depth 1.0 · lfo2_fade 1.0.

## 4. Feature details

### 4.1 Kick presets (header selector)

| Item | Spec |
|---|---|
| List | Default · Type Alpha · Type Beta (more = add a row in code) |
| Loads | All 39 KICK + MOD params. **Not** SSSMASH / HYSTERIA / Sanatorium values. |
| Stored as | Plain values, only the ones that differ from Default. Code: `source/presets.h` ↔ `lab/kicklab/presets.py` (mirror) |
| Param | New list param **Preset**, not automatable (same pattern as Env Style) |
| Edited mark | Name shows a dot when any knob differs from the loaded preset: `TYPE ALPHA •` |
| Gotcha | Loading a preset sets Env Style too → must **not** trigger the Env Style loader (it would overwrite MOD values) |
| Project load | Restores the saved knobs + the saved preset name. Does **not** re-apply the preset. |
| RESET button | Stays. Same as choosing "Default". |

### 4.2 SSSMASH! (OTT ×3 + limiter)

| Item | Spec |
|---|---|
| Param | **SSSMASH** on/off, automatable, default **off** |
| OTT | **Our own OTT-style 3-band compressor** (we cannot ship Xfer's OTT). Same 12 controls as OTT, same value curves. Matched to the real `OTT.vst3` by tests (Part 3). |
| OTT controls per stage | Depth, Time, In Gain, Out Gain, Thresh L/M/H, Gain L/M/H, Upward, Downward (band bypasses + clean xover: fixed off, not shown) |
| Limiter | Look-ahead brickwall. Ceiling **−0.3 dBFS**, look-ahead **1.5 ms**, release **60 ms** (fixed, tune by ear later) |
| Toggle | 10 ms crossfade → no click when switching during playback |
| Note | `PLUGIN_DESIGN.md` §5.3 said "no limiter, it eats the attack". SSSMASH! is the user's explicit choice → limiter **only here**. |

### 4.3 HYSTERIA (2nd engine)

| Item | Spec |
|---|---|
| Param | **HYSTERIA** on/off, automatable, default **off** |
| Engine B | Same engine code, params = the chosen kick preset (read-only for now) |
| Preset param | **Hysteria Preset**: Default · Type Alpha · Type Beta, default **Type Beta** |
| Trigger | Engine B detects hits on its own input (true to "wiring a 2nd plugin"). **Fallback** if Part 6 tests fail on the crushed SSSMASH signal: B uses A's hits. |
| CPU | B runs only while HYSTERIA is on. Reset + 10 ms crossfade when turned on. |
| Quality | B uses the preset's Quality (Type Beta = 8x). Check CPU in Part 6. |

### 4.4 Latency (decision)

| Option | Result |
|---|---|
| ✅ **Constant** (chosen) | Always report A + Limiter + B = 82 + 66 + 82 = **230 samples @ 44.1 kHz** (~5.2 ms). Unused parts = plain delay. Toggling never shifts timing. |
| ❌ Changing | Report only what is on. FL must re-sync on every toggle → clicks / timing jumps. |

Limiter look-ahead in samples depends on the sample rate (1.5 ms). The OTT has no latency.

### 4.5 New parameters (appended → old FL projects still load)

| ID block | Params | Count |
|---|---|---|
| after `kLfo2Fade` | Preset · SSSMASH · HYSTERIA · Hysteria Preset · OTT Preset · OTT Stage (UI page) | 6 |
| OTT 1, 2, 3 | 12 each (§4.2) | 36 |

- New params go at the **end** of `params.h` / `spec.py` (same order = same IDs).
- State format: count grows, old states load fine (missing params keep defaults).
- "OTT Stage" = which OTT the Sanatorium tab shows. Not automatable.

## 5. UI

### 5.1 Window + layout

Window grows from **960 × 680** to **1008 × 784** (built in Part 1). 1008 keeps the 6- and 10-column grids on whole pixels.
The version pill moved to the bottom strip (right) to free header room for the preset selector.

```
 ┌─ ● PESADO'S HARDSTYLE KICK  [ KICK | MOD | SANATORIUM SETTINGS ]  [● TYPE ALPHA ›] [↺ RESET] [V0.5] ─┐
 │                                                                                                    │
 │   tab content (KICK / MOD / SANATORIUM) — same as today                                            │
 │                                                                                                    │
 │   SOUND card (KICK tab)                                                                            │
 ├────────────────────────────────────────────────────────────────────────────────────────────────────┤
 │ ┌────────┐ ┌────────┐                                                                              │
 │ │   ⚠    │ │        │   bottom strip: visible on ALL tabs                                          │
 │ │SSSMASH!│ │HYSTERIA│                                                                              │
 │ └────────┘ └────────┘                                                                              │
 └────────────────────────────────────────────────────────────────────────────────────────────────────┘
```

### 5.2 Square toggle buttons

| Part | SSSMASH! | HYSTERIA |
|---|---|---|
| Size | **176 × 80** (wide, icon left), radius 12 | 80 × 80 square |
| Icon | **Warning triangle**, bright yellow, 32 px | none for now (label only) |
| Label | `SSSMASH!` 12 Bold | `HYSTERIA` 12 Bold |
| Off | `surface` fill, `border`, label `textSecondary`, icon still bright | same, no icon |
| On | fill `smash` @ 18 %, border + glow `smash`, label `textPrimary` | fill `hot` @ 18 %, hot border + glow |
| Click | toggles the param | same |

New theme token: **`smash` = `#FFD60A`** (bright yellow). Add to `theme.h` + `UI_STYLE.md`.

### 5.3 Icon

| Item | Value |
|---|---|
| Icon | Tabler Icons `alert-triangle` (filled) |
| License | **MIT** (free, also commercial). Keep the license file. |
| Saved at | `docs/assets/icons/warning-triangle.svg` + `docs/assets/icons/LICENSE-tabler-icons.txt` |
| Source | https://tabler.io/icons · npm `@tabler/icons@3.24.0` |
| How to draw | VSTGUI 4.15 **cannot draw SVG**. Port the SVG shape to a vector path in `drawing.h` (sharp at any zoom, color from `theme.h`). Fallback: render a PNG @1x/@2x with Python and load it as a bitmap. |

### 5.4 SANATORIUM SETTINGS tab

```
 ┌ SSSMASH! · OTT ─────────────────────────────────────────────────────────────┐
 │ [OTT PRESET: Default ›]   [ OTT 1 | OTT 2 | OTT 3 ]                          │
 │  DEPTH   TIME   IN GAIN  OUT GAIN  UPWARD  DOWNWARD                          │
 │  THRESH L  THRESH M  THRESH H  GAIN L  GAIN M  GAIN H                        │
 └──────────────────────────────────────────────────────────────────────────────┘
 ┌ HYSTERIA ───────────────────┐
 │ [PRESET: Type Beta ›]       │
 └─────────────────────────────┘
```

- 12 knobs in the same **2 × 6 grid** as the SOUND card (consistent). The stage switch picks OTT 1/2/3.
- OTT preset list: **Default** (§3.1). Same "edited dot" as kick presets.
- Accent: OTT knobs `cool`, HYSTERIA `hot`. Expert zones: none for now.

## 6. Work plan — one part at a time

Each part ends with: build ✅ · validator ✅ · all existing tests ✅ · docs updated · user check in FL.

| Part | Goal | Done when | User checks |
|---|---|---|---|
| ✅ **1. UI skeleton** | Bigger window, 3-tab bar, empty SANATORIUM tab, bottom strip with both square toggles + icon. New params SSSMASH, HYSTERIA exist but do nothing yet. | Screenshot OK, toggles save/load with the project | Look + feel of layout and buttons |
| **2. Kick presets** | Header selector, Default / Type Alpha / Type Beta, edited dot, Python mirror | Choosing Type Alpha = same knobs as §3.3 (auto check) | Switch presets in FL, sound changes |
| **3. OTT study (Python only)** | Measure real `OTT.vst3` (value curves, static curves per band, attack/release) → Python OTT prototype → compare test | Prototype vs real OTT on test kicks: level envelope within ~1 dB, band spectrum within ~1.5 dB | Listen: real OTT×3 vs our OTT×3 WAVs |
| **4. SSSMASH! DSP** | C++ port of OTT + limiter, fixed §3.1 values, toggle works, constant latency (§4.4), crossfade | Plugin vs prototype test PASS, peak ≤ −0.3 dBFS, no click on toggle | Compare in FL vs old project chain |
| **5. SANATORIUM: OTT settings** | 36 OTT params, OTT preset selector, OTT stage switch, knobs | Knobs move the sound, defaults = §3.1 | Tweak OTT knobs in FL |
| **6. HYSTERIA** | Engine B, Hysteria Preset selector (Sanatorium), trigger check on crushed signal, CPU check | Trigger / stop tests PASS on the chained signal, CPU OK at 8x | Full chain sounds like the old FL chain |

New tests (added in the part that needs them):

| Test | Part |
|---|---|
| `lab/test_presets.py` — loading a preset sets exactly the §3 values | 2 |
| `lab/test_ott_vs_real.py` — our OTT vs `OTT.vst3` | 3 |
| `lab/test_plugin_vs_proto.py` — new cases with SSSMASH / HYSTERIA on | 4, 6 |
| `lab/test_trigger.py` + `lab/test_stop.py` — run on engine B input too | 6 |
| `lab/bench_cpu.py` — add SSSMASH + HYSTERIA modes | 4, 6 |

## 7. Open questions (defaults chosen, change anytime)

| # | Question | Chosen for now |
|---|---|---|
| 1 | HYSTERIA default preset | **Type Beta** (your old 2nd Pesado) |
| 2 | Bottom strip on all tabs or KICK only? | **All tabs** |
| 3 | HYSTERIA icon? | None (label only) |
| 4 | Old chain had OTT D after Pesado #2 (you removed it) | Not included |
| 5 | Limiter numbers (ceiling / look-ahead / release) | −0.3 dBFS / 1.5 ms / 60 ms |
