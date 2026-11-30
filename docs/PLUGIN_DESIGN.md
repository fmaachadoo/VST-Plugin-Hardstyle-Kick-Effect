# Plugin Design — Controls, Envelopes, LFOs

> Concepts + numbers only. **No code.** Status: ✅ **v0.2 implemented** (recipe R1, 2026-11-30).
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

## 2. Two tabs (Serum-style)

| Tab | For | Contains |
|---|---|---|
| **KICK** | Playing / sound design | Switches, live preview (200 or 240 BPM, view-only toggle), 12 sound knobs |
| Header | Always visible | Tabs, **RESET** (everything back to the R1 recipe defaults, click twice to confirm), version |
| **MOD** | Technical, "set and forget" | Envelope graph, envelope knobs, 2 LFOs, tail + trigger |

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

| Knob | Tech name | Range | Default | Why this default |
|---|---|---|---|---|
| **Drive** | Pre-gain | 0–100 % (= 0 → +36 dB) | **75 %** (+27 dB) | Stage 1 near "Fast Dist at max" without full fizz |
| **Tok** | Mid bell gain | 0 → +12 dB | **+8.4 dB** | Tutorials: +8–9 dB around 700 Hz |
| **Tone** | Mid bell freq | 300–1500 Hz (log) | **700 Hz** | Center of the 500–1000 Hz "tone" zone. **Snaps to a harmonic of Root** |
| **Punch** | Attack boost | 0 → +12 dB | **+8.4 dB** | Strong hit, the punch env shapes it |
| **Crunch** | Presence bell 4 kHz | 0 → +9 dB | **+2.7 dB** | Gentle: highs get painful fast |
| **Mud cut** | Bell @ 300 Hz | 0 → −12 dB | **−6 dB** | Recipe value |
| **Sub** | Low res gain | 0 → +12 dB | **+6 dB** | Peak of the sub envelope |
| **Reso** | Low res Q | Q 1–12 (log) | **Q 3** | Singing tail, not whistling. Auto bass compensation lowers gain at high Q |
| **Density** | OTT mix | 0–100 % | **60 %** | × density env → ~12 % on hit, ~48 % on tail |
| **Width** | Side > 200 Hz | 0–100 % | **20 %** | Little air, sub stays mono |
| **Length** | Kick length | 50–100 % of a beat | **95 %** | Ends before the next kick |
| **Output** | Gain before safety clip | −24 → +6 dB | **0 dB** | |

## 4. MOD tab

All curves use **u = time since hit ÷ kick length** (0 → 100 %), so they follow the BPM.
Kick length = Length × one beat (host BPM; 200 BPM if the host sends none).

### 4.1 Envelopes

| Envelope | Moves | Shape | Knobs (default) |
|---|---|---|---|
| **Punch** | Punch bell gain **and** frequency (sweeps high → low) | 1 on hit → 0 at *Time*, curved | Time 2–30 % (**10 %** ≈ 28 ms @ 200 BPM) · From 500–5000 Hz (**1.6 kHz**) · To 100–1000 Hz (**280 Hz**) |
| **Sub** | Resonant sub bands (stage 2, 3, post-EQ) | 1 on hit → *Hold* by *Decay* → hold → slides down by *Slide* from 70 % | Decay 5–60 % (**25 %**) · Hold 0–100 % (**50 %**) · Slide 0–100 % (**30 %**) |
| **Density** | OTT mix (× Density knob) | *Start* → smooth rise between *Rise at* and *Rise to* → *End* | Start (**20 %**) · End (**80 %**) · Rise at (**25 %**) · Rise to (**60 %**) |
| **Tail** | Output level (gate) | 1 → cosine fade over the last *Fade* → 0 after the kick, until the next hit | Fade 0–30 % (**10 %**) |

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

### 4.2 LFOs (2×)

- **Tempo-synced**, **restart on every hit**, fade in over the kick.
- Output: −1…+1 × Depth × fade-in.

| Control | Options / range | LFO 1 default | LFO 2 default |
|---|---|---|---|
| Target | Off · Drive · Tok · Tone · Sub · Crunch · Density · Width | **Tone** | **Width** |
| Rate | 1/4 · 1/8 · 1/8T · 1/16 · 1/16T · 1/32 · 1/64 | **1/16** | **1/8** |
| Shape | Sine · Triangle · Saw Up · Saw Down | **Triangle** | **Sine** |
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
          Stage 2: Tok bell (×0.5) ► Res sub bell (env) ► Drive ×0.6 ► Shaper ► DC block
          Stage 3: Tok bell (×0.3) ► Res sub bell (env ×0.5) ► Drive ×0.35 ► Shaper ► DC block
          Post-EQ: Low cut (0.55×root) ► Res sub (env ×0.5) ► Mud cut 300 Hz ► Crunch 4 kHz ► Air LP 16 kHz ► Soft clip
       ► DOWNSAMPLE
     ► OTT-style 3-band (88 Hz / 2.5 kHz), mix = Density × density env
     ► Width: side = delayed (0.6 ms) mid, high-passed 200 Hz (48 dB/oct) × Width
     ► × tail gate env × Output ► safety soft clip (ceiling −0.3 dBFS) ► out L/R
```

### 5.1 Fixed inner values (tune by ear later)

| Block | Value |
|---|---|
| Control rate | Envelopes + filters update every 16 samples |
| Punch bell | Q 1.4 |
| Tok bell | Q 0.9 (broad) |
| Stage-1 sub bell | Q 1.0, gain = ½ Sub (static) |
| Auto bass compensation | gain × clamp(1.15 − 0.05·Q, 0.55, 1) |
| Post soft clip | Knee 80 %, ceiling 0 dBFS |
| OTT | Up: below −30 dB, ratio 4, max +18 dB, gated below −70 dB, amount low/mid/high = 1 / 0.8 / 0.5 · Down: above −12 dB, ratio 4, half strength · Attack 1 ms, release 60 ms |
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
| Clip + limiter | **Soft clip only** (−0.3 dBFS) | Limiter eats the attack. The clipper already guarantees the ceiling. |
| Envelope knobs on the main page | Moved to **MOD tab** | User wants KICK tab = sound, MOD tab = technical |
| — | **2 LFOs** added | User request: movement without automation clips |

## 6. Latency

- Oversampling filters add delay → the plugin reports a **constant 82 samples** (≈ 1.9 ms @ 44.1 kHz) in every Quality mode.
- FL Studio compensates it automatically (PDC). Changing Quality never shifts the timing.

## 7. UI layout

960 × 680. Details in [`UI_STYLE.md`](UI_STYLE.md) §5.

```
 ┌─ ● PESADO'S HARDSTYLE KICK   [ KICK | MOD ]          [↺ RESET] [V0.3.0] ─┐
 │ KICK tab                                                                   │
 │  [Recipe] [Dist type] [Stages] [Root] [Env style] [Quality]                │
 │  PREVIEW  real engine on a test 808 in key        [200 BPM | 240 BPM]      │
 │  SOUND    DRIVE  TOK  TONE  PUNCH  CRUNCH  MUD CUT                          │
 │           SUB    RESO DENSITY WIDTH LENGTH OUTPUT                           │
 │ MOD tab                                                                    │
 │  ENVELOPES graph (all curves + LFOs)                                        │
 │  PUNCH ENV (3)   │ SUB ENV (3)   │ DENSITY ENV (4)                          │
 │  LFO 1 (3 sw + 2)│ LFO 2 (3 sw + 2)│ TAIL · TRIGGER (2)                     │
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
