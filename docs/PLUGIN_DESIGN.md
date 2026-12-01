# Plugin Design — Controls, Envelopes, LFOs

> ⚠️ **Coming:** CAPACITOR macro tab + INNER WORKINGS tab: see [`CAPACITOR_SPEC.md`](CAPACITOR_SPEC.md). v0.10.0: SSSMASH! on by default, RESET also resets the OTT knobs.
> Concepts + numbers only. **No code.** Status: ✅ **v0.4 implemented** (recipe R1 + expert zones, 2026-11-30).
> Recipes and the sound theory behind them: [`KICK_RECIPES.md`](KICK_RECIPES.md).
> Visual style: [`UI_STYLE.md`](UI_STYLE.md).
> Source of truth for values: `source/params.h` (C++) = `lab/kicklab/spec.py` (Python). Keep this doc in sync.

## 1. Core idea: a layer of abstraction

The user thinks in **kick words**, not in EQ bands.

```
 USER SEES                         PLUGIN DOES (hidden)
 ─────────                         ────────────────────
 Switches  → pick "what"           recipe, distortion type, stages…
 Knobs     → pick "how much"       one knob moves many inner params
 Envelopes → already automated     curves restart on every kick hit
 LFOs      → movement in the tail  synced to the host BPM
```

- **Defaults already sound like an uptempo kick.** Knobs are for taste.
- **No automation clips needed**: every "move" a producer would automate is an envelope or LFO inside.

## 2. Three tabs (Serum-style) + bottom strip

| Tab | For | Contains |
|---|---|---|
| **KICK** | Playing / sound design | Switches, live preview (200 or 240 BPM, view-only toggle), 12 sound knobs |
| Header | Always visible | Tabs, **kick preset selector** (Default · Type Alpha · Type Beta: loads all KICK + MOD params, dot = edited, not automatable), **RESET** (= preset Default + OTT preset Default, click twice to confirm; SSSMASH! / OVERCHARGE / Overcharge Preset stay) |
| **MOD** | Technical, "set and forget" | Envelope graph, envelope knobs, 2 LFOs, tail + trigger |
| **SANATORIUM SETTINGS** | SSSMASH! / OVERCHARGE setup | **SSSMASH! card** (v0.8.0): OTT preset (Default, dot = edited, click = reload), OTT 1 / 2 / 3 stage switch, the 12 OTT knobs of that stage (values shown like the real OTT). **OVERCHARGE card** (v0.9.0): Overcharge Preset (Default · Type Alpha · Type Beta = engine B sound, not automatable). Spec: [`SANATORIUM_SPEC.md`](SANATORIUM_SPEC.md) |
| Bottom strip | Always visible | **SSSMASH!** (OTT ×3 → limiter, works since v0.7.0, **on by default** since v0.10.0) and **OVERCHARGE** (2nd kick engine after SSSMASH!, works since v0.9.0) toggles, version |

## 3. KICK tab

### 3.1 Switches

| Switch | Options | Default | What it does |
|---|---|---|---|
| **Recipe** | R1 Staged | R1 | Fixed for now (display only) |
| **Dist type** | Hard B · Hard A · Soft · Asym · Fold · Crush | Hard B | Shaper used by every stage (§5.2) |
| **Stages** | 1 · 2 · 3 | 2 | Number of EQ → Distortion stages |
| **Root** | C … B | F | Tail note. Sub bands sit on it, Tok snaps to its harmonics |
| **Env style** | Bounce · Punchy · Long | Bounce | **Loads** a preset into the MOD-tab envelope knobs (§4.4). Not automatable. |
| **Quality** | Off · 2× · 4× · 8× | 4× | Oversampling of the distortion section (less aliasing) |

Root note → tail frequency (always in the 38–74 Hz zone):

| C | C# | D | D# | E | **F** | F# | G | G# | A | A# | B |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 65.4 | 69.3 | 73.4 | 38.9 | 41.2 | **43.7** | 46.2 | 49.0 | 51.9 | 55.0 | 58.3 | 61.7 |

### 3.2 Sound knobs

Row 1 = character (hot accent). Row 2 = body + tail (cool accent).

| Knob | Tech name | Range | Expert zone | Default | Why this default |
|---|---|---|---|---|---|
| **Drive** | Pre-gain | 0–100 % (= 0 → +36 dB) | 60–90 % | **75 %** (+27 dB) | Stage 1 near "Fast Dist at max" without full fizz |
| **Tok** | Mid bell gain | 0 → +24 dB | +6…+12 dB | **+8.4 dB** | Tutorials: +8–9 dB around 700 Hz |
| **Tone** | Mid bell freq | 200–2500 Hz (log) | 500–1000 Hz | **700 Hz** | Center of the 500–1000 Hz "tone" zone. **Snaps to a harmonic of Root** |
| **Punch** | Attack boost | 0 → +24 dB | +6…+12 dB | **+8.4 dB** | Strong hit, the punch env shapes it |
| **Crunch** | Presence bell 4 kHz | 0 → +18 dB | 0…+6 dB | **+2.7 dB** | Gentle: highs get painful fast |
| **Mud cut** | Bell @ 300 Hz | 0 → −18 dB | −3…−9 dB | **−6 dB** | Recipe value |
| **Sub** | Low res gain | 0 → +18 dB | +3…+9 dB | **+6 dB** | Peak of the sub envelope |
| **Reso** | Low res Q | Q 0.7–24 (log) | Q 2–6 | **Q 3** | Singing tail, not whistling. Auto bass compensation lowers gain at high Q |
| **Density** | OTT mix | 0–100 % | 40–80 % | **60 %** | × density env → ~12 % on hit, ~48 % on tail |
| **Width** | Side > 200 Hz | 0–100 % | 0–40 % | **20 %** | Little air, sub stays mono |
| **Length** | Kick length | 25–100 % of a beat | 85–100 % | **95 %** | Ends before the next kick |
| **Output** | Gain before safety clip | −24 → +6 dB | — | **0 dB** | Utility, no zone |

### 3.3 Expert zone + knob curve (v0.4)

Idea: **freedom + guidance.** Ranges are wide, the expert range is shown on the knob.

```
        ╭── thin arc = expert zone
     ╱ ▓▓▓▓▓▓▓▓ ╲         lighter track inside the zone
    │    (●)     │        inside: arc glows green + pulses · outside: muted arc, amber value text
```

| Rule | Value |
|---|---|
| Zone share of the knob turn | **at least 60 %** (`kZoneShare`). Below / above the zone share the other 40 %, in proportion to their real size. |
| Inside each part | linear (or log for Hz / Q) |
| Zone already ≥ 60 % of the range | no bending |
| Knobs without zone | Output, LFO depth / fade (depend on the target) |
| Source of truth | `source/params.h` (`zoneLo/zoneHi`, `warpOf`) = `lab/kicklab/spec.py` (`_warp`) |

Measure how much a knob really changes the sound: `lab/knob_range_check.py` (min vs max for every knob).

## 4. MOD tab

All curves use **u = time since hit ÷ kick length** (0 → 100 %), so they follow the BPM.
Kick length = Length × one beat (host BPM; 200 BPM if the host sends none).

### 4.1 Envelopes

| Envelope | Moves | Shape | Knobs (default) |
|---|---|---|---|
| **Punch** | Punch bell gain **and** frequency (sweeps high → low) | 1 on hit → 0 at *Time*, curved | Time 1–50 % (**10 %** ≈ 28 ms @ 200 BPM) · From 300–8000 Hz (**1.6 kHz**) · To 50–1500 Hz (**280 Hz**) |
| **Sub** | Resonant sub bands (stage 2, 3, post-EQ) | 1 on hit → *Hold* by *Decay* → hold → slides down by *Slide* from 70 % | Decay 2–90 % (**25 %**) · Hold 0–100 % (**50 %**) · Slide 0–100 % (**30 %**) |
| **Density** | OTT mix (× Density knob) | *Start* → smooth rise between *Rise at* and *Rise to* → *End* | Start (**20 %**) · End (**80 %**) · Rise at (**25 %**) · Rise to (**60 %**) |
| **Tail** | Output level (gate) | 1 → cosine fade over the last *Fade* → 0 after the kick, until the next hit | Fade 0–50 % (**10 %**) |

```
 1.0 ┤P S                                   T T T T T T T T T T T T T╲
     │ ╲ ╲                                                            ╲
     │  ╲  ╲__                      D D D D D D D D D D D D D D D D D  ╲
 0.5 ┤   ╲    ‾‾S S S S S S S S S S S S S S S S S S S S S S             ╲
     │    ╲                    D                         ‾‾S S S         ╲
 0.2 ┤D D D╲D D D D D D D D D                                            ╲
 0.0 ┤      P P P P P P P P P P P P P P P P P P P P P P P P P P P P P P P P
     0%   10%       25%                 60%       70%            90%   100%
     P = punch   S = sub   D = density   T = tail gate
```

Expert zones (MOD tab):

| Knob | Zone | Knob | Zone |
|---|---|---|---|
| Punch Time | 5–15 % | Dens Start | 10–30 % |
| Punch From | 1–3 kHz | Dens End | 60–90 % |
| Punch To | 180–450 Hz | Rise at | 15–45 % |
| Sub Decay | 10–40 % | Rise to | 45–85 % |
| Sub Hold | 30–70 % | Tail Fade | 5–15 % |
| Sub Slide | 0–40 % | Trig Sens | 30–70 % |

Note: Decay / Slide / Punch Time / density timing knobs are **subtle by nature**: they only move *when* a small swing
happens. Make them stronger with a bigger swing: more Sub, lower Hold, more Punch, more Density.

### 4.2 LFOs (2×)

- **Tempo-synced**, **restart on every hit**, fade in over the kick.
- Output: −1…+1 × Depth × fade-in.

| Control | Options / range | LFO 1 default | LFO 2 default |
|---|---|---|---|
| Target | Off · Drive · Tok · Tone · Sub · Crunch · Density · Width | **Tone** | **Width** |
| Rate | 1/4 · 1/8 · 1/8T · 1/16 · 1/16T · 1/32 · 1/64 | **1/16** | **1/8** |
| Shape | Sine · Triangle · Saw Up · Saw Down | **Sine** (was Triangle until v0.13.0) | **Sine** |
| Depth | 0–100 % | **15 %** | **30 %** |
| Fade in | 0–100 % of kick | **30 %** | **40 %** |

What 100 % depth means per target:

| Target | ±100 % = |
|---|---|
| Drive | ±12 dB on all stages |
| Tok / Sub / Crunch | ±6 dB |
| Tone | ±1 octave (Tok frequency) |
| Density / Width | ±50 % |

Defaults = subtle "life" in the tail: LFO 1 moves the Tok formant (zaag-like), LFO 2 makes the tail breathe in stereo (sub stays mono).

### 4.3 Trigger

| Item | Value |
|---|---|
| Source | **Audio** (the kick coming in) |
| Detector | **3 bands**: >150 Hz (12 dB/oct), >600 Hz and >2.5 kHz (24 dB/oct). Each: fast vs. slow envelope |
| Candidate hit | Any band: fast > −40 dBFS **and** fast > slow × ratio · **or** backup: full-band level jumps **+6 dB** above its lowest point since the last hit (lowest point measured from ¼ beat after the hit) |
| Confirm | Input must reach > −30 dBFS within **1 ms** after the candidate (a note being cut off makes a click, not a hit) |
| Sens knob | 0–100 % → ratio +12 dB … +3 dB (**50 %** = +7.5 dB) |
| Guard | No new hit within **½ beat** |
| After the kick | Gate stays **closed until a new hit**, even if the input keeps ringing (that is what Length is for) |
| Before the first hit | Gate open, envelopes at tail values |

Why 3 bands (bug fix v0.2.1): with higher notes or sustained 808s the tail itself is above 150 Hz, so a new hit was not
"louder" there → no trigger → the tail gate stayed closed (silence). The attack / pitch sweep of a new hit is always
high in frequency, so the 600 Hz and 2.5 kHz bands still see it. Tested: `lab/test_trigger.py` (87 cases).

Bug fix v0.3.0: v0.2.1 had a "safety net" that reopened the gate when no hit came for 1¼ beats while input was
still sounding. A ringing last note then came back as a loud, distorted "resonance" after the player stopped.
Removed; replaced by the +6 dB level-jump backup. Tested: `lab/test_stop.py` (96 cases).

### 4.4 Env style presets (loaded by the switch)

| Style | Punch time | Sub decay | Sub hold | Slide | Dens start → end | Rise at → to | Fade |
|---|---|---|---|---|---|---|---|
| **Bounce** | 10 % | 25 % | 50 % | 30 % | 20 → 80 % | 25 → 60 % | 10 % |
| **Punchy** | 7 % | 15 % | 35 % | 20 % | 15 → 70 % | 20 → 50 % | 12 % |
| **Long** | 12 % | 35 % | 65 % | 10 % | 25 → 85 % | 40 → 80 % | 8 % |

## 5. Signal chain (R1, as built)

```
 in (L+R)/2 ─► trigger detector
     │
     └► [pad delay] ► UPSAMPLE ×1/2/4/8
          Stage 1: Low cut (0.7×root) ► Punch bell (env) ► Tok bell ► Sub bell (+½ Sub) ► Drive ► Shaper ► DC block
          Stage 2: Tok bell (×1) ► Res sub bell (env) ► Drive ×0.6 ► Shaper ► DC block
          Stage 3: Tok bell (×0.6) ► Res sub bell (env ×0.5) ► Drive ×0.35 ► Shaper ► DC block
          Headroom trim −9 dB
          Post-EQ: Low cut (0.55×root) ► Res sub (env) ► Tok bell (×0.5) ► Punch bell (env ×1.5) ► Mud cut 300 Hz
                   ► Crunch 4 kHz ► Air LP 16 kHz ► Soft clip
       ► DOWNSAMPLE
     ► OTT-style 3-band (88 Hz / 2.5 kHz), mix = Density × density env
     ► Width: side = delayed (0.6 ms) mid, high-passed 200 Hz (48 dB/oct) × Width
     ► × tail gate env × Output × makeup +5.5 dB ► safety soft clip (ceiling −0.3 dBFS) ► out L/R
```

### 5.1 Fixed inner values (tune by ear later)

| Block | Value |
|---|---|
| Control rate | Envelopes + filters update every 16 samples |
| Punch bell | Q 1.4 |
| Tok bell | Q 0.9 (broad) |
| Stage-1 sub bell | Q 1.0, gain = ½ Sub (static) |
| Auto bass compensation | gain × clamp(1.15 − 0.05·Q, 0.55, 1) |
| Headroom (v0.4) | −9 dB before the post-EQ, +5.5 dB makeup before the safety clip |
| Post Tok bell (v0.4) | Q 1.4, gain = ½ Tok |
| Post Punch bell (v0.4) | Q 0.7, gain = 1.5 × Punch × punch env, same frequency sweep |
| Post soft clip | Knee 80 %, ceiling 0 dBFS |
| OTT | Up: below −30 dB, ratio 4, max +18 dB, gated below −70 dB, amount low/mid/high = 1 / 0.8 / 0.5 · Down: above **−20 dB**, ratio 4, **¾ strength** (v0.4, was −12 dB / ½) · Attack 1 ms, release 60 ms |
| Safety clip | Knee 90 %, ceiling **−0.3 dBFS** (always on, replaces the limiter: it never eats the attack) |

### 5.2 Distortion types

| Type | Math (idea) | Sound |
|---|---|---|
| **Hard B** | Hard clip at ±1 | Brightest, Fast-Dist-B style |
| **Hard A** | Hard clip + 5 kHz low-pass | Same, darker |
| **Soft** | tanh | Round, keeps punch |
| **Asym** | tanh(x + 0.35) − tanh(0.35) | Even harmonics, "tube" (DC blocker cleans it) |
| **Fold** | sin(2π·tanh(x/4)) | Metallic |
| **Crush** | Hard clip + 16 steps per side | Lo-fi, gritty |

### 5.3 Decisions vs. the first draft

| Draft idea | Built | Why |
|---|---|---|
| "Mono sub" switch | **Always mono core** | A kick's core must be mono. Width adds side **only above 200 Hz**, so mono is always safe. |
| Clip + limiter | **Soft clip only** (−0.3 dBFS) | Limiter eats the attack. The clipper already guarantees the ceiling. Exception: **SSSMASH!** (user choice) ends with a look-ahead limiter. |
| Envelope knobs on the main page | Moved to **MOD tab** | User wants KICK tab = sound, MOD tab = technical |
| — | **2 LFOs** added | User request: movement without automation clips |
| EQ only before the distortion (v0.2/0.3) | **Headroom + post-EQ bells** (v0.4) | Measured: every stage clips to a square wave, so Tok / Tone / Punch / Crunch changed the sound by < 0.5 dB from min to max. Gain staging (KICK_RECIPES R1.5) fixed it. |
| Narrow "safe" ranges | **Wide ranges + expert zone** (v0.4) | User idea: freedom, but the expert range stays visible (§3.3) |

## 6. Latency

- Oversampling filters add delay → the engine has a **constant 82 samples** in every Quality mode.
- v0.7.0+: the plugin reports **236 samples @ 44.1 kHz** (≈ 5.4 ms) = engine 82 + SSSMASH! (OTT ×3 = 6, limiter 1.5 ms = 66) + OVERCHARGE slot 82. Constant, whatever is switched on ([`SANATORIUM_SPEC.md`](SANATORIUM_SPEC.md) §4.4). 48 kHz: 242 · 96 kHz: 314.
- FL Studio compensates it automatically (PDC). Changing Quality or toggling SSSMASH! / OVERCHARGE never shifts the timing.

## 7. UI layout

1008 × 784 (v0.5+). Details in [`UI_STYLE.md`](UI_STYLE.md) §5.

```
 ┌─ ● HEAVY HARDSTYLE KICK  [ KICK | MOD | SANATORIUM ]  [● DEFAULT ›] [↺ RESET] ─┐
 │ KICK tab                                                                   │
 │  [Recipe] [Dist type] [Stages] [Root] [Env style] [Quality]                │
 │  PREVIEW  real engine on a test 808 in key        [200 BPM | 240 BPM]      │
 │  SOUND    DRIVE  TOK  TONE  PUNCH  CRUNCH  MUD CUT                          │
 │           SUB    RESO DENSITY WIDTH LENGTH OUTPUT                           │
 │ MOD tab                                                                    │
 │  ENVELOPES graph (all curves + LFOs)                                        │
 │  PUNCH ENV (3)   │ SUB ENV (3)   │ DENSITY ENV (4)                          │
 │  LFO 1 (3 sw + 2)│ LFO 2 (3 sw + 2)│ TAIL · TRIGGER (2)                     │
 │ SANATORIUM tab                                                             │
 │  SSSMASH!  [OTT preset] [OTT 1 | OTT 2 | OTT 3]   IN → OTT 1 → 2 → 3 → LIMITER│
 │            DEPTH  TIME  IN GAIN  OUT GAIN  UPWARD  DOWNWARD                 │
 │            THRESH L/M/H  GAIN L/M/H                                         │
 │  OVERCHARGE  [Overcharge preset]   SSSMASH! → ENGINE B → OUT          │
 │ [⚠ SSSMASH!] [OVERCHARGE]                                       [● V0.9.0] │
 └────────────────────────────────────────────────────────────────────────────┘
```

## 8. Defaults — how we find them

Plan (user accepted, 2026-11-30): start from the numbers above, then tune by ear in the **Python Kick Lab**.

```
 Python prototype ──► render test kicks (WAV) ──► user listens in FL / headphones
        ▲                                                   │
        └──────────── adjust defaults ◄─────── feedback ────┘
```

- Kick Lab = `lab/kicklab/` (engine prototype) + `lab/render_demo.py` (WAV + plot renders).
- The user only listens and says "more / less". No Python work needed from the user (unless they want to).
- Final defaults are changed in **both** `source/params.h` and `lab/kicklab/spec.py`, then `lab/test_plugin_vs_proto.py` must pass.
