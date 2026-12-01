# SANATORIUM Spec — Presets · SSSMASH! · HYSTERIA

> Spec only. **No code here.** Status: ✅ **Part 1 (v0.5.0)** · ✅ **Part 2 (v0.6.0)** · ✅ **Part 3 (OTT study)** · ✅ **Part 4 (v0.7.0)** · ✅ **Part 5 (v0.8.0)** · ✅ **Part 6 (v0.9.0)** — all parts built, waiting for the user check in FL (2026-11-30).
> Work in **parts**. One part per request → user verifies → next part. Never one-shot.
> Related: [`PLUGIN_DESIGN.md`](PLUGIN_DESIGN.md) (current plugin), [`UI_STYLE.md`](UI_STYLE.md) (look).

## 1. What we add (summary)

| Feature | Where | What it does |
|---|---|---|
| **Preset selector** | Header (top bar) | Loads all KICK + MOD knob values. Presets: **Default**, **Type Alpha**, **Type Beta**. Only we add presets (in code). |
| **SSSMASH!** | Bottom-left square toggle | Sends the plugin output through **3 OTTs → safe limiter**. **On** by default since v0.10.0 (was off). |
| **HYSTERIA** | Square toggle next to SSSMASH! | Runs a **second Heavy engine** after everything (own preset, no SSSMASH). Off by default. |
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

- This rebuilds the user's old FL chain: `Heavy → OTT A → OTT B → OTT C → Heavy #2 → …`.
- Engine B = a full copy of the current engine (own envelopes, safety clip). Hits: **engine A's** (§4.3, Part 6 result).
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
| LFO 1 Target | **Crunch** | Tone |
| LFO 1 Shape | **Saw Up** | Sine (Triangle until v0.13.0) |
| LFO 1 Rate | 1/16 | 1/16 |
| LFO 1 Depth | **50 %** | 15 % |
| LFO 1 Fade In | **100 %** | 30 % |

LFO 1 rows: changed in v0.10.0 ([`CAPACITOR_SPEC.md`](CAPACITOR_SPEC.md) §8.3), not from the FL save.

Exact normalized values: stages 1.0 · quality 1.0 · drive 0.867857 · crunch 0.435000 · punch 0.393333 · output 0.475000 · trig_sens 0.505000 ·
lfo1_target 0.714286 · lfo1_shape 0.666667 · lfo1_depth 0.5 · lfo1_fade 1.0.

### 3.4 Kick preset "Type Beta" (old slot 5 = the 2nd Heavy, from an FL backup of the same project)

This was the Heavy wired **after** the OTTs = exactly what HYSTERIA rebuilds. Only values that differ from Default:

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
| | Shape | **Triangle** (= the old default; listed since v0.13.0, when Default became Sine) |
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
| RESET button | Stays. Same as choosing "Default" **+ 36 OTT knobs → OTT preset Default** (v0.10.0, [`CAPACITOR_SPEC.md`](CAPACITOR_SPEC.md) §8.2). Keeps SSSMASH! / HYSTERIA / Hysteria Preset. |

### 4.2 SSSMASH! (OTT ×3 + limiter)

| Item | Spec |
|---|---|
| Param | **SSSMASH** on/off, automatable, default **off** |
| OTT | **Our own OTT-style 3-band compressor** (we cannot ship Xfer's OTT). Same 12 controls as OTT, same value curves. ✅ Model: `lab/kicklab/ott.py`, findings `lab/ott/README.md` (matches the real `OTT.vst3` within 0.001 dB on sines, ≤ 0.06 dB on kicks). |
| OTT controls per stage | Depth, Time, In Gain, Out Gain, Thresh L/M/H, Gain L/M/H, Upward, Downward (band bypasses + clean xover: fixed off, not shown) |
| Limiter | Look-ahead brickwall. Ceiling **−0.3 dBFS**, look-ahead **1.5 ms**, release **60 ms** (fixed, tune by ear later) |
| Toggle | 10 ms crossfade → no click when switching during playback. The OTT chain + limiter **always run** (also when off): a fresh chain needs ~100 ms to settle → starting it on demand gave 10–14 dB level jumps. Cost ≈ 1 % of one CPU core. |
| Note | `PLUGIN_DESIGN.md` §5.3 said "no limiter, it eats the attack". SSSMASH! is the user's explicit choice → limiter **only here**. |

### 4.3 HYSTERIA (2nd engine)

| Item | Spec |
|---|---|
| Param | **HYSTERIA** on/off, automatable, default **off** |
| Engine B | Same engine code, params = the chosen kick preset (read-only for now). Mono in (L+R)/2, like a 2nd plugin. |
| Preset param | **Hysteria Preset**: Default · Type Alpha · Type Beta, default **Type Beta**. **Not automatable** (one click swaps the whole B sound). |
| Trigger | ✅ **Fallback used: B uses A's hits** (moved by A + SSSMASH! latency = 154 samples @ 44.1 kHz, same 1 ms confirm). Own detection failed in Part 6: A>B 3/87 (A's density rise mid-kick = extra hit on low notes), A>SMASH>B 3/87 (limited signal has no onsets → late / missing hits). |
| CPU | B runs only while HYSTERIA is on (or fading out). Reset + 10 ms crossfade when turned on. |
| Quality | B uses the preset's Quality (Type Beta = 8x). CPU worst case (A 8x + SSSMASH! + B 8x) = **6.6 %** of one core. |

### 4.4 Latency (decision)

| Option | Result |
|---|---|
| ✅ **Constant** (chosen) | Always report A + OTT×3 + Limiter + B = 82 + 6 + 66 + 82 = **236 samples @ 44.1 kHz** (~5.4 ms). Unused parts = plain delay. Toggling never shifts timing. |
| ❌ Changing | Report only what is on. FL must re-sync on every toggle → clicks / timing jumps. |

Limiter look-ahead in samples depends on the sample rate (1.5 ms). Each OTT has a **2-sample look-ahead** (fixed, any sample rate, like the real OTT) → OTT×3 = 6 samples.

### 4.5 New parameters (appended → old FL projects still load)

| ID block | Params | Count | Status |
|---|---|---|---|
| 39, 40 | `kSssmash`, `kHysteria` (`sssmash`, `hysteria`) | 2 | ✅ Part 1 |
| 41 | `kPreset` (`preset`): Default · Type Alpha · Type Beta, not automatable | 1 | ✅ Part 2 |
| 42, 43, 44 | `kHysteriaPreset` (`hysteria_preset`, default Type Beta, DSP + UI ✅ Part 6) · `kOttPreset` (`ott_preset`) · `kOttStage` (`ott_stage`). All 3 not automatable. | 3 | ✅ Part 5 |
| 45 … 80 | OTT 1, 2, 3: 12 each, `ottParam(stage, key)` = `kOttFirst + 12·stage + key` (`ott1_depth` … `ott3_downward`). Value = OTT's own normalized value. Automatable. | 36 | ✅ Part 5 |

- `kNumKickParams` (= `kSssmash` = 39) in `params.h` marks the end of the KICK + MOD sound params. Kick
  presets only touch IDs `0 .. kNumKickParams-1`. RESET also resets the 36 OTT params (v0.10.0).

- New params go at the **end** of `params.h` / `spec.py` (same order = same IDs).
- State format: count grows, old states load fine (missing params keep defaults).
- "OTT Stage" = which OTT the Sanatorium tab shows. Not automatable.

## 5. UI

### 5.1 Window + layout

Window grows from **960 × 680** to **1008 × 784** (built in Part 1). 1008 keeps the 6- and 10-column grids on whole pixels.
The version pill moved to the bottom strip (right) to free header room for the preset selector.

```
 0 ┌─ ● HEAVY HARDSTYLE KICK   [ KICK | MOD | SANATORIUM SETTINGS ]   [● TYPE ALPHA ›] [↺ RESET] ─┐
   │                                      x 336 … 672 (centered)          ▲ Part 2 slot   x 880…984 │
56 ├──────────────────────────────────────────────────────────────────────────────────────────────────┤
   │   tab content 72 … 656 (KICK / MOD / SANATORIUM)                                                │
680│ ┌──────────────────┐ ┌────────┐                                                   ┌──────────┐ │
   │ │ ⚠  SSSMASH!  OFF │ │HYSTERIA│   bottom strip: visible on ALL tabs               │ ● V0.5.0 │ │
760│ └──────────────────┘ └────────┘                                                   └──────────┘ │
784└──────────────────────────────────────────────────────────────────────────────────────────────────┘
```

Preset selector slot (Part 2): between the tab bar (ends x 672) and RESET (starts x 880) → about **176 wide**,
e.g. x 696 … 872, same height as RESET.

### 5.2 Toggle buttons (✅ built in Part 1)

| Part | SSSMASH! | HYSTERIA |
|---|---|---|
| Size | **176 × 80** (wide, icon left), radius 12 | 80 × 80 square |
| Icon | **Warning triangle**, bright yellow, 28 px | none for now (label only) |
| Label | `SSSMASH!` 12 Bold | `HYSTERIA` 12 Bold |
| Off | card gradient, `border`, label `textSecondary`, state "OFF", icon still bright | same, no icon |
| On | fill `smash` @ 18 %, border + glow `smash`, label `textPrimary`, state "ON" | fill `hot` @ 18 %, hot border + glow |
| Click | toggles the param | same |

Theme token: **`smash` = `#FFD60A`** (bright yellow), `Accents::smash`. In `theme.h` + `UI_STYLE.md` §2, §6.11.

### 5.3 Icon

| Item | Value |
|---|---|
| Icon | Tabler Icons `alert-triangle` (filled) |
| License | **MIT** (free, also commercial). Keep the license file. |
| Saved at | `docs/assets/icons/warning-triangle.svg` + `docs/assets/icons/LICENSE-tabler-icons.txt` |
| Source | https://tabler.io/icons · npm `@tabler/icons@3.24.0` |
| How to draw | VSTGUI 4.15 **cannot draw SVG** → ✅ redrawn as a vector path: `Draw::warningIcon` in `source/ui/drawing.h` (rounded triangle + cut-out "!"). |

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
| ✅ **2. Kick presets** | Header selector, Default / Type Alpha / Type Beta, edited dot, Python mirror | Choosing Type Alpha = same knobs as §3.3 (auto check) | Switch presets in FL, sound changes |
| ✅ **3. OTT study (Python only)** | Measure real `OTT.vst3` (value curves, static curves per band, attack/release) → Python OTT prototype → compare test | Prototype vs real OTT on test kicks: level envelope within ~1 dB, band spectrum within ~1.5 dB | Listen: real OTT×3 vs our OTT×3 WAVs |
| ✅ **4. SSSMASH! DSP** | C++ port of OTT + limiter, fixed §3.1 values, toggle works, constant latency (§4.4), crossfade | Plugin vs prototype test PASS, peak ≤ −0.3 dBFS, no click on toggle | Compare in FL vs old project chain |
| ✅ **5. SANATORIUM: OTT settings** | 36 OTT params, OTT preset selector, OTT stage switch, knobs | Knobs move the sound, defaults = §3.1 | Tweak OTT knobs in FL |
| ✅ **6. HYSTERIA** | Engine B, Hysteria Preset selector (Sanatorium), trigger check on crushed signal, CPU check | Trigger / stop tests PASS on the chained signal, CPU OK at 8x | Full chain sounds like the old FL chain |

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
| 1 | HYSTERIA default preset | **Type Beta** (your old 2nd Heavy) |
| 2 | Bottom strip on all tabs or KICK only? | **All tabs** |
| 3 | HYSTERIA icon? | None (label only) |
| 4 | Old chain had OTT D after Heavy #2 (you removed it) | Not included |
| 5 | Limiter numbers (ceiling / look-ahead / release) | −0.3 dBFS / 1.5 ms / 60 ms |

## 8. Progress log + handoff

### ✅ Part 1 — UI skeleton (v0.5.0, commits `a94227e` code + `6f9a708` docs, pushed to `main`)

| Done | Where |
|---|---|
| Window **1008 × 784** (content 960 = 6 × 160 = 10 × 96) | `theme.h` `Layout` |
| 3 tabs, tab bar with per-tab widths (80 · 80 · 176) | `selector.*` `TabBar(widths)`, `editor.cpp` |
| SANATORIUM tab: 2 placeholder cards with "coming soon" hint (`Layout::sanSmash`, `sanHysteria`) | `editor.cpp` `buildSanatoriumTab`, `Card::hint` |
| Bottom strip (all tabs): SSSMASH! **176 × 80**, HYSTERIA 80 × 80, version pill bottom-right | `theme.h`, `editor.cpp` |
| `SquareToggle` control (wide = icon left / square = stacked, ON/OFF text, glow; view has 8 px invisible margin so the glow is not clipped) | `selector.*` |
| Warning icon as vector path | `drawing.h` `Draw::warningIcon` |
| Params `kSssmash` (39), `kHysteria` (40): Off/On, default Off, automatable. **No DSP yet.** | `params.h` ↔ `spec.py` |
| `kNumKickParams`; RESET resets only IDs below it | `params.h`, `controller.cpp` |
| UI check scripts follow the new layout; reset check also verifies RESET keeps SSSMASH! on | `lab/screenshot_editor.py`, `lab/ui_reset_check.py` |
| Docs synced | `UI_STYLE.md` §2, §5, §6.7, §6.11 · `PLUGIN_DESIGN.md` §2, §7 |

Checks at the end of Part 1: validator 47/47 · plugin vs proto PASS · trigger 87/87 · stop 96/96 · reset UI check PASS.
Installed + checked by the user in FL.

Changes vs the plan: window 1008 (not ~1040) · SSSMASH! wide (user request) · version pill moved to the bottom strip.

### ✅ Part 2 — kick presets (v0.6.0)

| Done | Where |
|---|---|
| Param `kPreset` = ID **41** (`preset`), list Default · Type Alpha · Type Beta, flags 0 (not automatable) | `params.h` ↔ `spec.py` |
| Preset table: only values ≠ default, plain values (§3.3, §3.4 → round-trip within 1e-6 of the exact normalized values) | `source/presets.h` ↔ `lab/kicklab/presets.py` |
| `Controller::applyPreset` sets IDs `0 .. kNumKickParams-1` via `editParam` → **no** `applyStyle`. Called only from the editor click (never on project load). | `controller.cpp`, `editor.cpp` `valueChanged` |
| RESET = `applyPreset(0)` + Preset param → Default | `Controller::resetAll` |
| Header selector: `SelectorView` compact variant (empty label → pill = whole view, Pill font), 176 × 24 at x 696 … 872, `cool`, names UPPERCASE | `selector.*`, `theme.h` `Layout::presetSelector` |
| Edited dot: `TYPE ALPHA  •` when any sound param differs > 1e-5 (normalized) from the selected preset | `Controller::presetEdited`, `presetMatches` (`presets.h`), `SelectorView::setEdited` |
| New test `lab/test_presets.py`: Python mirror = spec values; real editor clicks (next, next, prev, edit, RESET×2) → host values; host-set Preset does not re-apply | `lab/` |
| Docs synced | `UI_STYLE.md` §5, §6.6, §6.9, §6.10, §8 · `PLUGIN_DESIGN.md` §2, §7 · `CLAUDE.md` test table |

Checks at the end of Part 2: validator 47/47 · plugin vs proto PASS · trigger 87/87 · stop 96/96 · reset UI check PASS ·
**preset test PASS**. Screenshots: `lab/out/editor_preset.png`, `editor_preset_edited.png`.

Notes:
- Clicking the selector always **steps** (next / previous). To reload the same preset after edits: step away and back.
- Edited dot only checks sound params (IDs 0 … 38), not SSSMASH! / HYSTERIA.

### ✅ Part 3 — OTT study (Python only)

| Done | Where |
|---|---|
| Real OTT measured: crossover, static curves of every control, detector, stereo link, Depth, sample rates | `lab/ott/README.md` (findings + method) |
| Python OTT model (numba), 12 controls as OTT's own normalized values, §3.1 preset as `SSSMASH_DEFAULT` | `lab/kicklab/ott.py` |
| Test vs real OTT: crossover (sample-exact), stereo link, 63 static settings × 9 levels, 16 kick cases (4 OTT settings × 4 inputs), 48/96 kHz | `lab/test_ott_vs_real.py` |
| Listening WAVs (real vs ours, same gain, peak −1 dBFS, float) | `lab/out/ott/*_real.wav`, `*_ours.wav` |

Result: sines ≤ 0.001 dB · kicks: level p95 ≤ 0.03 dB, spectrum ≤ 0.36 dB · 48/96 kHz ≤ 0.003 dB. Target was 1 / 1.5 dB.

Key findings (details in `lab/ott/README.md`):
- OTT = Ableton's "OTT" Multiband Dynamics preset + a +3.64 dB pre gain. LR4 crossover 88.3 / 2500 Hz.
- Detector: power (L² + R², linked) → 10 ms RMS → peak hold with free decay (release 35.25 / 35.25 / 16.5 ms × Time).
- Depth is **not** a dry/wet mix: curve × d, fixed gains blended linearly in amplitude.
- Quirks copied: **2-sample look-ahead** (→ latency, §4.4) and release counted per sample at 44.1 kHz.

### ✅ Part 4 — SSSMASH! DSP (v0.7.0)

| Done | Where |
|---|---|
| Limiter Python prototype: stereo-linked, sliding minimum (W = D + 1) → release one-pole (60 ms) → box average (W) → hard clip at −0.3 dBFS. Look-ahead D = round(1.5 ms × fs) = 66 @ 44.1 kHz. Never overshoots (box values are all ≤ the current sample's need). | `lab/kicklab/limiter.py` |
| Chain prototype: OTT ×3 (§3.1) → limiter = wet · dry delayed 72 · 10 ms linear crossfade (SSSMASH param, no fade after reset) · HYSTERIA slot = plain 82-sample delay (Part 6 puts engine B there) | `lab/kicklab/sanatorium.py` |
| C++ mirrors (header-only) | `source/dsp/ott.h`, `limiter.h`, `sanatorium.h` |
| Processor: engine → sanatorium, latency = 82 + sanatorium (constant, §4.4), FTZ/DAZ on in `process` (denormals in silence) | `processor.*` |
| OTT gain: `pow(10, dB/20)` → `exp(dB · ln10/20)` (same value, faster) in both mirrors; real-OTT test still PASS | `ott.py`, `ott.h` |
| Test: 3 SSSMASH cases, peak ≤ −0.3 dBFS, toggle during playback (chunked) + click check, latency = `sanatorium.latency()` | `lab/test_plugin_vs_proto.py` |
| CPU bench: SSSMASH off / on | `lab/bench_cpu.py` |
| Listening renders: off / ours / real OTT.vst3 ×3 → limiter | `lab/render_sssmash.py` → `lab/out/sssmash/` |

Checks at the end of Part 4: validator 47/47 · plugin vs proto PASS (worst 6e-7) · trigger 87/87 · stop 96/96 ·
presets PASS · reset UI check PASS · OTT vs real PASS. Ours vs real OTT chain (Default, Type Alpha): level diff p95 **0.00 dB**, same peak/RMS.

CPU (3 stages): Quality Off 1.8 % · 8x 3.8 % of one core (v0.6.0: 0.8 % · 2.9 %). SSSMASH on/off = same cost.

Notes:
- Limiter output with SSSMASH on is quieter in RMS than off (default kick: −9.3 vs −5.7 dBFS RMS): OTT×3 peaks at +24 dBFS,
  the limiter takes it all (user decision: no trim).
- pedalboard chunked processing: `reset=False` for **every** chunk (also the 1st, after `plugin.reset()`), else it flushes extra zeros.

### ✅ Part 5 — SANATORIUM: OTT settings (v0.8.0)

| Done | Where |
|---|---|
| Params 42 … 80 (81 total): Hysteria Preset (ID reserved), OTT Preset, OTT Stage, 36 OTT knobs. OTT knobs = Lin 0..1, no zone → plain = OTT's normalized value. Defaults = §3.1. `static_assert`s: table order = IDs, OTT defaults = OTT preset Default. | `params.h` ↔ `spec.py` (`OTT_FIRST`, `ott_param`, `ott_raws`) |
| 1-option list (OTT Preset): `toNorm` returns 0 (was 0 / 0) | `params.h`, `spec.py` |
| OTT presets: full 3 × 12 tables, list = Default (§3.1) | `presets.h` `kOttPresets` ↔ `presets.py` `OTT_PRESETS` |
| DSP: `Sanatorium::setOtt(k, raw)` (fixed `kSmashDefault` removed). Processor marks a stage dirty when one of its params changes → new coefficients **once per block**, only for that stage. `setState` marks all dirty. | `sanatorium.h`, `processor.*` |
| Python: `sanatorium.render` reads the OTT params (`spec.ott_raws`) | `sanatorium.py` |
| FL shows / types OTT values like the real OTT (`+10.4 dB`, `-inf dB`, `179`, `66 %`) | `ottformat.h`, `controller.cpp` `OttParameter` |
| Controller: `applyOttPreset` (36 × `editParam`), `ottPresetEdited` | `controller.*` |
| UI: SSSMASH! card = OTT PRESET selector (dot = edited, 1 option → click reloads) + OTT STAGE switch (`TabBar`, cool, now full edit) + chain hint + 2 × 6 medium knobs per stage (only the chosen stage visible) | `editor.cpp`, `selector.*`, `background.*` (`Caption`), `theme.h` |
| Tests: plugin vs proto + 2 OTT cases · preset test part 4 (stage click, RESET keeps OTT, OTT preset reload) · knob strength `ott` mode | `lab/test_plugin_vs_proto.py`, `lab/test_presets.py`, `lab/knob_range_check.py` |

Checks at the end of Part 5: validator 47/47 · plugin vs proto PASS (worst 6e-7, custom OTT 1.4e-7) · trigger 87/87 ·
stop 96/96 · OTT vs real PASS · presets PASS · reset UI check PASS. CPU unchanged (8x: 3.9 %).
Screenshots: `lab/out/editor_sanatorium.png`, `editor_ott_edited.png`, `editor_ott.png`.

Knob strength (`knob_range_check.py ott`, SSSMASH! on, default kick):

| Knob | Result |
|---|---|
| Time, Thresh L/M/H, Gain L/M/H, Downward | Clear (spectrum peak 5 … 56 dB, tf 7 … 63 dB) |
| Depth | Clear on OTT 1 / 3, small on OTT 2 (its Downward is only 30 %) |
| In / Out Gain | 0 = **silence** (−inf dB, like the real OTT). Above: the limiter takes most of the level. |
| **Upward** | **No change** on the kick: it only lifts parts below ≈ −41 dB, and the engine output is loud or true silence. Works on quiet input (sine −60 dBFS: +22 dB). Same as the real OTT. |

Notes:
- OTT knob moves are applied per audio block (no smoothing). Fast big moves of In / Out Gain may "zipper". Check by ear in FL.
- RESET / kick presets do **not** touch the OTT values (sound params 0 … 38 only). OTT preset = its own selector.
- Hysteria Preset param exists (ID 42, Type Beta) but does nothing and has no UI yet.

### ✅ Part 6 — HYSTERIA (v0.9.0)

| Done | Where |
|---|---|
| Engine B after SSSMASH!: mono (L+R)/2 → engine B → 10 ms crossfade with y delayed 82 (old plain delay slot). Latency unchanged (236). | `sanatorium.py` ↔ `sanatorium.h` |
| B runs only while HYSTERIA is on or fading out. Run rule (both mirrors): start + reset at the first "on" sample when not running; stop when target off and mix = 0. | `sanatorium.py` `b_runs`, `sanatorium.h` |
| B's sound = `presetNorm(Hysteria Preset)`, pushed once per block when the param changes (+ setState / setup) | `processor.cpp` `pushHysteriaPreset`, `Sanatorium::setHysteriaPreset` |
| **Trigger: B uses A's hits** (§4.3 fallback). Engine A logs confirmed hits per block (`numNewHits` / `newHit`); B has an external-hit mode (`setExternalTrigger`, `queueHit` ↔ Python `engine.render(ext_hits=…)`). Hits from before B's start are ignored. | `kickengine.*`, `engine.py` |
| Host tempo → B too | `processor.cpp` |
| UI: HYSTERIA card = Hysteria Preset selector (`hot`, column 0) + chain hint. Not automatable. | `editor.cpp`, `theme.h` (`sanHystCtrlTop`, `sanHystPillTop`) |
| Tests: plugin vs proto + 5 HYSTERIA cases, 4 signals with SSSMASH! + HYSTERIA, HYSTERIA toggle (on mid-kick, off, on again = B restart) + click check · trigger + stop tests run on 3 chains (A, A>B, A>SMASH>B) · preset test part 5 (Hysteria Preset clicks, RESET keeps it) · CPU bench HYSTERIA mode | `lab/` |

Checks at the end of Part 6: validator 47/47 · plugin vs proto PASS (worst 4.7e-6: Type Beta's Reso Q 24 at 8x amplifies float rounding; non-B cases ≤ 1.4e-7) ·
trigger 87/87 × 3 chains · stop 96/96 × 3 chains · presets PASS · reset UI check PASS. OTT vs real: not re-run (`ott.py` unchanged).
Screenshots: `lab/out/editor_sanatorium.png`, `editor_hysteria_preset.png`.

CPU (3 stages, % of one core):

| Quality (A) | plain | + SSSMASH! | + SSSMASH! + HYSTERIA (B = Type Beta, 8x) |
|---|---|---|---|
| Off | 1.8 | 1.8 | 4.6 |
| 8x | 3.8 | 3.8 | **6.6** |

Notes:
- Own trigger in B was tried first (as planned). Results: A>B 3/87, A>SMASH>B 3/87 (details in §4.3). With A's hits: 87/87.
- Turning HYSTERIA on mid-kick: B starts fresh and waits for the next hit (silent B part until then, faded in over 10 ms).
- Changing Hysteria Preset while B plays = new values at once (like loading a kick preset on A). Not automatable for that reason.

### ➡️ Next: user check in FL (Part 6)

- Install v0.9.0 (`scripts\install.ps1`, FL closed). Check: full chain sounds like the old FL chain
  (`Heavy → OTT A → OTT B → OTT C → Heavy #2`): SSSMASH! + HYSTERIA on, Hysteria Preset = Type Beta.
- Ideas after that (not planned yet): HYSTERIA icon (§7 #3), editable engine B knobs, more presets, visualizations.

<details><summary>Old Part 6 handoff notes (kept for history)</summary>

- Engine B in the HYSTERIA slot (`Sanatorium` now has a plain 82-sample delay there). Params = kick preset chosen by
  `kHysteriaPreset` (read-only, via `presetNorm`). Own trigger on its input (fallback: A's hits, §4.3).
- UI: Hysteria Preset selector in the HYSTERIA card (`Layout::sanHysteria`, `hot` accent). Decide if it is automatable.
- Runs only while HYSTERIA is on: reset + 10 ms crossfade when turned on (§4.3). CPU check at 8x (`bench_cpu.py`).
- Tests: plugin vs proto with HYSTERIA on, trigger + stop tests on the chained signal (§6).

</details>

<details><summary>Old Part 5 handoff notes (kept for history)</summary>


- 36 OTT params + OTT Preset + OTT Stage (§4.5, append after `kPreset`). Feed them to `Dsp::Ott::setParams` (now fixed `kSmashDefault` in `sanatorium.h`).
  Call `setParams` only when an OTT param changes (it computes `exp`/`log10`/biquad coefs), not per sample.
- Python: `sanatorium.process(..., ott_raws=...)` already takes the 3 × 12 values.

</details>

<details><summary>Old Part 4 handoff notes (kept for history)</summary>


- Port `lab/kicklab/ott.py` to C++ (e.g. `source/dsp/ott.h/.cpp`), **line-by-line mirror** (same as engine.py ↔ kickengine.cpp).
  Real-time rules: precompute `coefs()` when params change, not per sample; no allocation in `process`.
- Limiter (§4.2): needs a **Python prototype first** (CLAUDE.md rule), then C++, then the plugin-vs-proto test.
- ⚠️ Gain staging: the engine output (≈ 0 dBFS) after OTT×3 peaks at **+21 … +23 dBFS** (also in the real chain).
  ✅ **Decided (user): keep as is** (like the FL chain) → the limiter takes the full ~23 dB. No trim.
- Constant latency: 82 + 6 + 66 + 82 = 236 samples @ 44.1 kHz (§4.4). The limiter look-ahead depends on the sample rate.
- 10 ms crossfade on toggle; `lab/test_plugin_vs_proto.py` + `lab/bench_cpu.py` get SSSMASH cases (§6).

</details>

<details><summary>Old Part 2 handoff notes (kept for history)</summary>


- Spec: §3.2–3.4 (values, already decoded, exact normalized values listed) + §4.1 (behavior).
- New param **Preset** = ID **41** (append after `kHysteria`, in both `params.h` and `spec.py`). List param, **not automatable**
  (same as `kStyle`: see `controller.cpp`, flags = 0 for it).
- Apply a preset in the **controller** (like `Controller::applyStyle`): set IDs `0 .. kNumKickParams-1` with `editParam`.
  Params not listed in the preset → their default.
- ⚠️ The preset sets `kStyle` too. `Editor::valueChanged` calls `applyStyle` when `kStyle` changes from the UI. A preset
  must set `kStyle` **without** calling `applyStyle`, or the MOD values get overwritten.
- ⚠️ Loading a project restores the saved Preset value. It must **not** re-apply the preset (the saved knobs win).
- Header slot: §5.1 (x ≈ 696 … 872, RESET height). Reuse `SelectorView` or a pill variant. Check with
  `lab/screenshot_editor.py`. Click coords in the lab scripts are hard-coded: update them if the layout moves.
- "Edited dot": compare current knob values to the loaded preset (UI only).
- Add `lab/test_presets.py` (§6) and the Python mirror `lab/kicklab/presets.py`.
- Test commands + build/install: see `CLAUDE.md` (build runs the validator; install needs FL closed).
- Repo is **public**: no personal paths or user names in committed files. Separate commits for code and docs.

</details>

