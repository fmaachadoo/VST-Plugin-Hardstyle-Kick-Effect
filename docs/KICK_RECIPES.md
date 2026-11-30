# Kick Recipes

- One section per recipe. **No code here** — only concepts we will code later.
- A recipe is coded **only after the user approves it**.

| # | Name | Status |
|---|---|---|
| R1 | Staged Distortion (reviewed classic FL chain: EQ → Dist → OTT) | ✅ Approved + implemented (v0.2, 2026-11-30) |

---

## 0. Basics (shared by all recipes)

### 0.1 Anatomy of an uptempo kick

```
 level
  │█
  │██▄                          PUNCH / CLICK  0–30 ms   → attack, "hit"
  │████▄▄                       TOK / BODY     ~30–80 ms → distorted mids
  │███████▀▀▀▀▀▀▀▀▀▀▀▀▀▄▄        TAIL           rest      → tuned bass note
  │████████████████████████▄▄▄_
  └─────────────────────────────── time  (≈ 1 beat)
```

| Part | Freq zone | Job |
|---|---|---|
| Sub (tail fundamental) | **40–60 Hz** | Felt, not heard. Must be **mono**. |
| Body | 80–150 Hz | Weight |
| Tok | **200–800 Hz** | The "uptempo" character |
| Tone / resonance | **500–1000 Hz** | Boost before distortion = "tone" |
| Crunch | **2–8 kHz** | Grit. Too much = painful |

> In uptempo the **tail IS the bass**. "Room for the bass" mostly means: a clean, controlled tail.

### 0.2 Magic numbers

| Thing | Value | Note |
|---|---|---|
| Uptempo BPM | **190–210+** | Tutorials use 200 BPM |
| Kick length | **≈ 1 beat** = 60 000 / BPM ms | 200 BPM → 300 ms. Must end **before** the next kick. |
| Tail note | E…B, or D#…A# | Most used: **F1 (43.7 Hz)**, F#1, G1 |
| Key rule | Tail = **track root** or a **perfect fifth** | 1 semitone off = sounds like a mix problem |
| Mono crossover | **~200 Hz** | Side channel low-cut, very steep (48 dB/oct) |
| Mud cut | **~300 Hz, about −6 dB** | After the distortion stages |
| Low cut | **20–35 Hz** | Removes rumble and DC |
| Punch layer | **10–30 ms** | Short click on top |
| Clip ceiling | **0 dBFS** in the kick, **−0.3 to −1 dBFS** for safety | |

### 0.3 Note → frequency (tail fundamentals)

| Note | Hz | Note | Hz |
|---|---|---|---|
| D#1 | 38.9 | A1 | 55.0 |
| E1 | 41.2 | A#1 | 58.3 |
| **F1** | **43.7** | B1 | 61.7 |
| F#1 | 46.2 | C2 | 65.4 |
| G1 | 49.0 | D2 | 73.4 |
| G#1 | 51.9 | | |

- Harmonics of the note = **×2, ×3, ×4…** (F1 → 87, 131, 175, 218 Hz…).
- Boosting **on a harmonic** of the note sounds musical. Boosting **between** harmonics sounds dirty.

---

## R1 — Staged Distortion (reviewed classic FL chain: EQ → Dist → OTT)

### R1.1 Review: user method vs. common practice

| User step | Verdict | Why / fix |
|---|---|---|
| 808 as input | ✅ OK | Make it **mono**, tuned to the key, and the **same every hit** (no random phase) |
| EQ before distortion | ✅ Correct | The pre-EQ decides **what** gets distorted. This is the core idea in every tutorial. |
| Fast Dist type **B**, max | ✅ Matches tutorials | Type A "lacks some treble". At max, input level = drive amount (see gotchas). |
| OTT after every distortion | ⚠️ Change | OTT squashes the punch and lifts noise. Use it **once**, late, and **automate its mix**. |
| Repeat "a few times" | ⚠️ Limit it | **2–3 stages** is the norm. Aggressive early, gentler later. More stages = more noise, less punch. |
| No EQ after the last distortion | ❌ Missing | Need a **post-EQ**: find and boost the bass note that the distortion made, cut ~300 Hz mud. |
| No mono sub | ❌ Missing | Distortion and OTT add stereo noise in the lows → mono **below ~200 Hz**. |
| No automation | ❌ Missing | This is the user's pain point → the plugin's **main feature** (R1.4). |
| Limiter at the end | ⚠️ Change | A limiter **eats the attack**. Use a **soft clipper** for the kick. Keep a limiter only as a safety net. |

### R1.2 Corrected chain

```
Input (808, mono, in key)
 │
 ├─ STAGE 1 ── Pre-EQ ──► Distortion ──► (soft clip)        aggressive
 ├─ STAGE 2 ── Pre-EQ ──► Distortion ──► (soft clip)        medium
 ├─ STAGE 3 ── Pre-EQ ──► Distortion (optional)             gentle
 │
 ├─ Post-EQ  (find the bass note, cut mud, add sub + treble)
 ├─ Soft Clipper
 ├─ OTT (once, mix automated)
 ├─ Mono Maker (< ~200 Hz)
 └─ Final Soft Clipper  →  Safety Limiter (optional)  →  Out
```

### R1.3 Blocks and starting values

| Block | Purpose | Starting values (tune by ear) |
|---|---|---|
| **Input check** | Clean source | Mono. Low cut 20–35 Hz. Tail in key. |
| **Pre-EQ 1** | Choose what distorts | Low cut just below the sub note. Sub +3–5 dB. Broad mid boost **500–1000 Hz** (e.g. +8–9 dB at ~700 Hz). Boost a mid point **on the note or its fifth**. |
| **Dist 1** | Main crunch | Fast-Dist-style hard clip, type B, drive max |
| **Pre-EQ 2** | Shape stage 2 | Boost the **most resonant sub** + low mids again. This band is **automated** (R1.4). |
| **Dist 2** | More harmonics | Same as Dist 1 |
| **Post-EQ** | Clean + tone | Find the **main bass freq made by the distortion** and boost it (narrow). Cut **~300 Hz −6 dB**. Small sub + treble lift. Careful with highs. |
| **Soft Clipper** | Glue, keep attack | Threshold at max / clip at 0 dB |
| **OTT** | Density on the tail | Mostly **upward** on the lows, low downward. Mix automated: low on the punch, higher on the tail. |
| **Mono Maker** | Solid sub | Side low-cut ~200 Hz, 48 dB/oct |
| **Final clip** | Level control | 0 dBFS |
| **Safety limiter** | Protect ears | Ceiling −1 dBFS. Should almost never act. |

### R1.4 Automation (what the plugin must do for the user)

All curves start on **each kick hit** (trigger) and run for **one kick length**.

```
 Resonant sub band (Pre-EQ 2) gain
 100%│█▄
     │  ▀▄
  50%│    ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▄▄▄      ← stays ~50% in the 2nd half,
     │                       ▀▀▄   small slide down at the end
   0%└──────────────────────────── time

 Punch band (freq + gain)
     │▀▀▄
     │   ▀▄                     ← big boost at the start, then stops
     │     ▀▄▄▄_______________
     └──────────────────────────── time

 OTT mix
     │                ▄▄▄▀▀▀▀▀▀▀
     │         ▄▄▀▀▀▀            ← low on the punch (keeps attack),
     │▄▄▄▄▀▀▀▀                     higher on the tail (density)
     └──────────────────────────── time
```

| Curve | Target | Shape |
|---|---|---|
| Sub envelope | Pre-EQ 2 resonant band gain | Fast peak → hold ~50% → slight slide down |
| Punch envelope | One EQ band: **gain and frequency** | High gain at start, sweeps/decays fast (tens of ms) |
| OTT envelope | OTT mix | Rises from low to high over the kick |
| Inverse link | Other params | Some params follow **1 − sub envelope** (one tutorial links the peak this way) |
| Tail fade | Output level near the end | Fade so the tail **ends before the next kick** |

### R1.5 Gotchas

| ⚠️ Gotcha | What happens | Concept for our plugin |
|---|---|---|
| **Drive depends on input level** | With dist at max, a louder EQ boost = more distortion. EQ and drive are linked. | Gain staging between stages; show input/output meters |
| **Aliasing** | Hard clipping makes harmonics above Nyquist that fold back as dirty, unmusical noise | **Oversampling** switch (e.g. 2×/4×/8×). Some aliasing is part of the uptempo sound → keep it optional |
| **DC offset** | Uneven (asymmetric) distortion shifts the wave off zero → less headroom, clicks | **DC blocker** (very low high-pass) after each distortion |
| **Limiter kills punch** | Limiter reacts to the click and pulls the whole kick down | Clipper for the kick, limiter only as safety |
| **OTT kills punch** | It compresses the transient and lifts the noise floor | Automated OTT mix, low at the start |
| **Too many stages** | Noise and mud stack up, punch fades | Default 2–3 stages |
| **Stereo in the sub** | Phase problems, weak sub on mono club systems | Mono maker ~200 Hz, always on by default |
| **Kick longer than 1 beat** | Overlaps next kick → phase clash, mud | Tail length/fade tied to **host BPM** |
| **Out of key** | Tail fights the melody | **Key-aware** settings (pick root note) |
| **High-frequency boosts** | "Really painful" on ears | Gentle limits on the high bands |
| **Random phase / random osc** | Each hit sounds different | Source must be consistent (note for the user) |
| **Over-resonant boost** | Squashes the kick, "loses the beauty", too much bass | Limit max gain/Q; auto bass compensation |

### R1.6 Ideas for plugin features (from this recipe)

| Idea | What it does |
|---|---|
| **Key / Root note selector** | User picks the note (e.g. F). EQ boosts snap to the note's harmonics and fifth. |
| **Resonance finder** | Analyzes the sound after distortion and finds the main bass peak automatically. |
| **Hit trigger** | Detects each kick (transient) to restart all envelopes. MIDI trigger as an option. |
| **Envelope engine** | The curves in R1.4, with simple controls (amount, time, shape). |
| **BPM-sync tail** | Uses host BPM to keep the kick inside one beat. |
| **Stages knob** | 1–3 distortion stages. |
| **Safety output** | Final clipper + limiter, always on. Protects the ears. |

### R1.7 Decisions (user, 2026-11-30)

| Question | Decision |
|---|---|
| Distortion types | **Flexible**: Fast-Dist-B style is the default, plus other types (switch) |
| Controls | **Simple**: switches pick the parts (recipe, distortion type…), knobs set the amount of each part. A layer of abstraction for uptempo kicks. No strict knob limit. |
| Envelope | **Built-in default** shape based on how uptempo kicks work, with knobs to customize it |

→ Details in [`PLUGIN_DESIGN.md`](PLUGIN_DESIGN.md).

### R1.8 Implementation status (v0.2)

- User asked to implement R1 with expert defaults (2026-11-30) → counts as approval.
- Exact chain, fixed values, ranges and defaults: [`PLUGIN_DESIGN.md`](PLUGIN_DESIGN.md) §3–§5.
- Everything in R1.4 is automatic: punch env (gain + freq sweep), sub env, OTT-mix env, tail fade. Plus 2 tempo-synced LFOs.
- Not built yet: resonance finder (R1.6), MIDI trigger, input/output meters.
- v0.4: gain staging from R1.5 built (−9 dB headroom before the post-EQ, post Tok + Punch bells). Before it, every stage
  clipped to a square wave and pre-EQ knobs (Tok, Tone, Punch) changed almost nothing. Wider knob ranges with the
  expert range shown on the knob (PLUGIN_DESIGN §3.3).

---

## Sources

- [Uptempo Kicks in FL Studio Only — On Point Samples](https://onpointsamples.com/blogs/tutorials/uptempo-kicks-fl-studio)
- [Zaag Kicks for Rawstyle and Uptempo — On Point Samples](https://onpointsamples.com/blogs/tutorials/zaag-kicks)
- [Tutorial for Uptempo and Frenchcore Kicks — IDM Forums](https://idmforums.com/t/tutorial-for-creating-uptempo-and-frenchcore-type-kicks/7795)
- [The Ultimate Uptempo Hardcore Kick Tutorial — fivesscary](https://fivesscary.monster/blog/kicktutorial)
- [How to Make Hardstyle — Music Production Wiki](https://musicproductionwiki.com/articles/how-to-make-hardstyle.html)
- [How to Mix Hardstyle — TrackSensei](https://tracksensei.com/blog/how-to-mix-hardstyle)
- [Hardstyle Kick Design Evolution — HARD CULTR](https://www.hardcultr.com/guides/hardstyle-kick-design-evolution/)
- [How to Make Hardstyle — EDMProd](https://www.edmprod.com/how-to-make-hardstyle/)
- [Harder Styles: Kicks and DJ Sets — The Ghost Production](https://theghostproduction.com/how-use-harder-styles-muddy-kicks-sets/)
- [Hardcore Kick layering — ReasonTalk](https://forum.reasontalk.com/viewtopic.php?t=7507679)

> Numbers differ between sources. Treat them as **starting points**, then tune by ear.
