# CAPACITOR Spec — Macro page · Capacitor image · new theme

> Spec only. **No code here.** Status: ✅ **spec agreed** (2026-12-01). ✅ Part 1 done (v0.10.0). ✅ Part 2 done (v0.11.0). ✅ Part 3 done (v0.12.0). ✅ Part 4 done (v0.13.0). ✅ Part 5 done (v0.14.0). ✅ Part 6 done (v0.15.0). ⏭️ **Part 7 skipped** (theme already reviewed + updated in v0.16; only the Valve credits were done). **Spec complete.**
> Work in **parts** (§10). One part per request → user checks → next part. Never one-shot.
> Related: [`PLUGIN_DESIGN.md`](PLUGIN_DESIGN.md) (today's controls) · [`UI_STYLE.md`](UI_STYLE.md) ("Capacitor" theme since Part 2 / v0.11.0) · [`SANATORIUM_SPEC.md`](SANATORIUM_SPEC.md) (presets, SSSMASH!, HYSTERIA).

## 1. What changes (summary)

| # | Change | Where |
|---|---|---|
| 1 | New main tab **CAPACITOR**: 6 selectors + **7 macro knobs** + 1 switch + image + 2 VU meters + output dial | §3, §4, §5 |
| 2 | Old tabs move into **INNER WORKINGS** (sub-tabs KICK · MOD · SANATORIUM SETTINGS) | §3 |
| 3 | Macros **AGGRO, BODY, WOBBLE** move many inner knobs at once ("anchor" lerp). Only the macros get automated in FL. | §4 |
| 4 | **Capacitor image**: 3 PNG layers (electricity rays, body, skeleton). The macros change scale, hue, contrast, opacity and position. Baked round fade mask. | §5 |
| 5 | **VU meters** (old style) left + right of the image = final output loudness | §6 |
| 6 | New theme **"Capacitor"**: Halloween pastels, Deadlock-inspired, paper cards, **straight corners**, drop shadows | §7 |
| 7 | **SSSMASH! on by default**. RESET never touches SSSMASH! / HYSTERIA. | §8 |
| 8 | Type Alpha preset: LFO 1 → **Crunch**, Fade In **100 %** | §8 |
| 9 | Credits: thanks to **Valve** (Deadlock, Capacitor item) | §9 |

Design rule (unchanged): the plugin is a **layer of abstraction**. CAPACITOR = "what you feel", INNER WORKINGS = "what really happens".

## 2. Big picture

```
 CAPACITOR tab (macros)                INNER WORKINGS tab (real params)
 ──────────────────────                ─────────────────────────────────
 AGGRO  ───────────────────────────►   Drive · Punch · Crunch
 TOK    ═══════ same param ════════►   Tok
 TONE   ═══════ same param ════════►   Tone            (CAPACITOR knob = expert range only)
 BODY   ───────────────────────────►   Sub · Reso · Mud Cut · Density · Width
 LENGTH ═══════ same param ════════►   Length
 WOBBLE ───────────────────────────►   LFO1 Rate · LFO1 Depth
 Shape  ═══════ same param ════════►   LFO1 Shape      (switch shows Sine | Saw Up only)
 OUTPUT ═══════ same param ════════►   Output

 ─── = macro (anchor lerp, §4)        ═══ = 1:1 (the same parameter, two views)
```

## 3. Tabs + window layout

### 3.1 Tabs

| Header tab | Contains |
|---|---|
| **CAPACITOR** (default tab) | The new macro page (§3.3) |
| **INNER WORKINGS** | Sub-tab bar **KICK · MOD · SANATORIUM SETTINGS** = today's 3 tabs, unchanged inside |

- Header right side stays: kick preset selector + RESET.
- Bottom strip stays on **all** tabs: SSSMASH! · HYSTERIA · "?" · version.
- Tab names "KICK" etc. may be renamed later (user wish).

### 3.2 Window size: **1008 × 864** (was 784)

Why: the image is shown at **480 × 480**. The art is 600 × 600 → at 125 % Windows scaling, 480 px = exactly 600 real pixels (sharp).
The +80 px also gives the INNER WORKINGS sub-tab bar its room (old content moves down 48 px).

### 3.3 CAPACITOR layout

```
   0 ┌─ ● HEAVY HARDSTYLE KICK     [ CAPACITOR | INNER WORKINGS ]   [● DEFAULT ›] [↺ RESET] ─┐
  56 ├──────────────────────────────────────────────────────────────────────────────────────┤
  72 │ ┌ switches card: [Recipe] [Dist type] [Stages] [Root] [Env style] [Quality] (as is) ┐ │
 144 │ └──────────────────────────────────────────────────────────────────────────────────┘ │
 160 │ ┌ paper ┐  ┌VU┐   ┌──────────────── IMAGE 480 × 480 ────────────────┐  ┌VU┐  ┌ paper ┐ │
     │ │ AGGRO │  │  │   │                                                │  │  │  │ BODY  │ │
     │ │       │  │L │   │        rays · body · skeleton · fade mask      │  │R │  │       │ │
     │ │ TOK   │  │  │   │                                                │  │  │  │LENGTH │ │
     │ │       │  │  │   │                                                │  │  │  │       │ │
     │ │ TONE  │  │  │   │                                                │  │  │  │WOBBLE │ │
     │ │       │  │  │   │                                                │  │  │  │[S|S↑] │ │
 640 │ └───────┘  └──┘   └────────────────────────────────────────────────┘  └──┘  └───────┘ │
 656 │                        ┌ OUTPUT:  (dial)   ▐ +0.0 dB ▌ visor ┐                        │
 744 │                        └──────────────────────────────────────┘                        │
 760 │ [⚠ SSSMASH!  ON] [HYSTERIA]                                          (?) [● V1.0.0] │
 840 └──────────────────────────────────────────────────────────────────────────────────────┘ 864
```

| Zone | x | y | Size |
|---|---|---|---|
| Left knob card | 24 … 184 | 160 … 640 | 160 × 480 |
| VU meter L | 200 … 248 | 160 … 640 | 48 × 480 |
| Image | 264 … 744 | 160 … 640 | 480 × 480 |
| VU meter R | 760 … 808 | 160 … 640 | 48 × 480 |
| Right knob card | 824 … 984 | 160 … 640 | 160 × 480 |
| Output card | centered under the image | 656 … 744 | ~ 320 × 88 |
| Bottom strip | as today | 760 … 840 | — |

- Gaps: 16 px everywhere (8 px grid). Columns: 160 + 16 + 48 + 16 + 480 + 16 + 48 + 16 + 160 = 960 ✅.
- Knob rows: 3 equal rows of 160 px per side (medium knob cell 140 × 138, centered).
- **Left = character** (AGGRO, TOK, TONE). **Right = body + time** (BODY, LENGTH, WOBBLE).
- WOBBLE cell: the **Sine | Saw Up** segmented switch (140 × 22) replaces the tech-name line under the value.
- The image sits **directly on the window background** (no card). This is needed for the baked mask (§5.4).

### 3.4 INNER WORKINGS layout

```
  72 [ KICK | MOD | SANATORIUM SETTINGS ]   ← sub-tab bar, centered, 32 high
 120   today's tab content, moved down 48 px (old y 72 → 120)
```

## 4. Macro knobs

### 4.1 The 7 controls

| Control | Moves | Range used by the macro | Kind | Automatable |
|---|---|---|---|---|
| **AGGRO** | Drive | **full** 0 … 100 % | macro | ✅ (new param) |
| | Punch | expert 6 … 12 dB | | |
| | Crunch | expert 0 … 6 dB | | |
| **TOK** | Tok | **full** 0 … +24 dB | 1:1 | ✅ (= Tok) |
| **TONE** | Tone | **expert** 500 … 1000 Hz (still snaps to Root) | 1:1 | ✅ (= Tone) |
| **BODY** | Sub | expert 3 … 9 dB | macro | ✅ (new param) |
| | Reso | expert Q 2 … 6 | | |
| | Mud Cut | expert 3 … 9 dB (more BODY = **more** cut) | | |
| | Density | expert 40 … 80 % | | |
| | Width | expert 0 … 40 % | | |
| **LENGTH** | Length | **full** 25 … 100 % | 1:1 | ✅ (= Length) |
| **WOBBLE** | LFO1 Rate | full 1/4 … 1/64 (7 steps, rounded) | macro | ✅ (new param) |
| | LFO1 Depth | full 0 … 100 % | | |
| **Shape** (switch) | LFO1 Shape | Sine · Saw Up | 1:1 | ✅ (= LFO1 Shape) |
| **OUTPUT** | Output | full −24 … +6 dB | 1:1 | ✅ (= Output) |

What you hear:

| Control | Low ← → High |
|---|---|
| AGGRO | clean, soft hit ← → crushed, square, bright, hard click |
| TOK | no "tok" ← → loud mid "tok" |
| TONE | dark, low "tok" ← → high "tick" |
| BODY | thin, dry, mono tail ← → big singing bass, squashed, wide, clean low-mids |
| LENGTH | short "pok" ← → tail fills the beat |
| WOBBLE | calm (slow, shallow) ← → nervous (fast, deep) |
| OUTPUT | quieter ← → louder (safety clip still protects) |

- WOBBLE label shows the LFO 1 target: `WOBBLE · CRUNCH`. Target **Off** → knob greyed out (still turnable).
- Shape switch: if INNER WORKINGS set Triangle or Saw Down → **no option lit**. A click picks Sine or Saw Up.
- TONE: if INNER WORKINGS set a value outside 500 … 1000 Hz → the knob sits at its end, value text amber (like "outside zone" today).
- Macro knobs have **no expert-zone ring**. 1:1 knobs keep their ring (same as INNER WORKINGS).

### 4.2 The anchor lerp (how a macro moves its children)

Each child has its **own bent line** through 3 points: (macro 0 % → range min), **anchor**, (macro 100 % → range max).

```
 child value
  max ┤                         ● macro 100 %
      │                      ╱
 v_a  ┤ ─ ─ ─ ─ ─ ─ ─ ─ ●            ← ANCHOR (a, v_a)
      │             ╱
  min ┤ ●────────╱                    macro 0 %
      └────────────┬─────────────────► macro position m
                   a
```

| m | child value |
|---|---|
| m ≤ a | min + (v_a − min) · m / a |
| m > a | v_a + (max − v_a) · (m − a) / (1 − a) |

- Math runs in the child's **plain** space. Log params (Hz, Q) lerp in log space. LFO Rate lerps the **step index**, then rounds.
- A child that is outside the macro range (e.g. Punch = 20 dB set by hand) still works: the line just starts or ends there.

### 4.3 Where the values live (the key design)

The **processor** does the math. Reason: FL automation and **export renders** must hear the macro exactly, even with the UI closed.

| Thing | Stored as | Who writes it |
|---|---|---|
| Macro position `m` (AGGRO, BODY, WOBBLE) | **new param**, automatable | user turns the macro |
| Anchor value `v_a` | **the existing child param** (Drive, Punch, …) | presets, RESET, hand edit on INNER WORKINGS |
| Anchor position `a` (1 per child, 10 total) | **new hidden param**, not automatable | presets, RESET, hand edit |
| Effective value (what you hear) | computed every block: processor (sound) + controller (display) | nobody (derived) |

| Event | What happens |
|---|---|
| Turn a macro | Only the **macro param** changes → only the macro is recorded in FL ✅. Children are not touched in the host. |
| INNER WORKINGS knob of a child | It shows the **effective** value. Dragging it sets `v_a` = new value **and** `a` = macro now. Macro stays put. |
| Load a preset | Children = preset values · all `a` = 50 % · macros = 50 % → you hear the preset exactly |
| RESET | Same as loading Default (§8.2) |
| Old FL project (no macro params yet) | Macros + `a` load their defaults (50 %) → effective = saved values ✅ |

- Edge case: hand edit while the macro is at 0 % or 100 % → that end of the line is stuck until RESET or a preset load. Accepted.
- FL's generic param list shows Drive = `v_a`, not the effective value. Accepted (the plugin UI is the truth).
- Preset "edited" dot: also lights when a macro or an `a` is not 50 %.
- LFO modulation (WOBBLE target etc.) is added **on top of** the effective value, like today.

### 4.4 New parameters (appended → old projects still load)

| Param | Kind | Default | Flags |
|---|---|---|---|
| `aggro` · `body` · `wobble` | 0 … 100 % | 50 % | automatable |
| `anc_drive` · `anc_punch` · `anc_crunch` | 0 … 1 | 0.5 | hidden |
| `anc_sub` · `anc_reso` · `anc_mud` · `anc_density` · `anc_width` | 0 … 1 | 0.5 | hidden |
| `anc_lfo1_rate` · `anc_lfo1_depth` | 0 … 1 | 0.5 | hidden |

Mirror rule (as today): `lab/kicklab/spec.py` ↔ `source/params.h`, new `lab/kicklab/macros.py` ↔ `source/macros.h`.

## 5. The Capacitor image

### 5.1 Layers (bottom → top)

| # | Layer | File (from the user) | Driven by |
|---|---|---|---|
| 1 | **Body** | `capacitor_body.png` | BODY (contrast + saturation), TONE (hue), LENGTH (move) |
| 2 | **Skeleton** | `capacitor_skeleton.png` | AGGRO (opacity), TONE (hue), LENGTH (move) |
| 3 | Electricity **rays** (on top of body + skeleton), **mirror-tiled = endless** | `capacitor_rays.png` | TOK (scale), LENGTH (move), WOBBLE (flicker). **No hue** (keeps its color) |
| 4 | Fade **mask** (baked by us, §5.4) | `capacitor_mask.png` | nothing (static) |
| 5 | **Glow** (baked by us, radial light, 1200 × 1000 ellipse on the image center, over the **whole window + every tab**, `GlowView`) | `capacitor_glow.png` | **Real-time output level** (max of L / R, same ballistics): off up to −1 VU, smoothstep to 60 % at +4 VU (v0.16). Hue = TONE, like the body |

Art rules (for the user):

| Rule | Why |
|---|---|
| 600 × 600, PNG, RGBA, transparent background | Spec |
| All 3 layers on the **same canvas, aligned** (body and skeleton match exactly) | They are stacked 1:1 |
| Rays centered on the canvas center | BODY scales them around the center |
| Body drawn at its **"tall" position** (= Length 100 %). Leave ~30 % free space at the bottom. | LENGTH only moves it **down** |
| Use colored mid-tones, not only pure black / white | Hue, saturation and contrast do nothing to grey, black or white |
| Edges may go near the border | The mask fades the outer ring anyway |

### 5.2 Knob → image mapping

Principle: **default sound = image exactly as drawn.**

| Knob | Effect | At min | At default | At max |
|---|---|---|---|---|
| **TOK** 0 … 24 dB | Rays **scale** around the center, **more Tok = smaller rays** (mirror-tiled, so small rays fill the frame) | 1.5 × | 1.0 × (8.4 dB) | 0.6 × |
| **TONE** 500 … 1000 Hz | **Hue** shift, body + skeleton (log scale, follows the snapped value; 0° = snapped 700 Hz) | −150° | 0° (700 Hz) | +150° |
| **BODY** | **Saturation + contrast** of the body | sat 0.2 · con 0.6 | 1.0 · 1.0 (50 %) | sat 1.8 · con 1.5 |
| **AGGRO** | **Opacity** of the skeleton | 0 % | 50 % | 100 % |
| **LENGTH** 25 … 100 % | **Moves** all 3 layers **down** (no scaling). Low = "short person". | +30 % of the size down | ≈ +2 % (95 %) | 0 (as drawn) |
| **OUTPUT** | **nothing** on the image (it has its own dial, §6.2). The glow follows the real output level, see layer 5 | — | — | — |
| **WOBBLE** | Rays **flicker** (opacity dips to 1 − 0.9 × depth, LFO 1 shape). Rate = LFO 1 rate at a "visual" 72 BPM, max 10 Hz (the UI draws ~30 fps). LFO 1 target Off → steady | steady | default rate / depth | fast, deep flicker |

- All mapping numbers live in `theme.h` (`Theme::Capacitor`) and are tuned with the Python preview (§5.5). `lab/kicklab/capimage.py` **reads** them from `theme.h`.
- Rays mirror tiling: tile *i* is flipped left-right when *i* is odd, same for rows → no seams, no gaps when TOK shrinks them or LENGTH moves them down (user decision, 2026-12-01).
- Values follow **effective** params, so FL automation also animates the image.

### 5.3 Drawing cost (CPU)

| Effect | How | Cost |
|---|---|---|
| Scale, move | Drawing transform (Direct2D) | ~0 |
| Skeleton opacity | Bitmap alpha when drawing | ~0 |
| Hue + saturation + contrast | One **color matrix** per pixel, on the UI thread, **only when TONE or TOK changes**, max 30 × / s. Pixels are cached at display size × screen scale. | ~1–3 ms per change |
| Mask | Baked PNG, just drawn (§5.4) | ~0 |

Never on the audio thread.

### 5.4 Baked fade mask

The user's wish: round mask, 100 % opaque in the center, 0 % at the border, curve not linear, **baked** (no per-pixel CPU work).

How: VSTGUI cannot apply an alpha mask cheaply. Instead, we bake an **overlay**: a 600 × 600 PNG in the **background color**,
alpha **0 in the center → 100 % at the border**, drawn **on top** of the 3 layers. On the background it looks exactly like a transparency mask.

> **v0.14 change:** the window background is no longer flat: a **radial gradient centered on the image center**
> (`bgCenter` → `bg` → `bgEdge`, UI_STYLE §6.1). The mask is radial around the same center → bake each overlay pixel
> in **the bg gradient color at that pixel** (the script must copy the gradient stops + radius from `theme.h`).

| Item | Value (tunable) |
|---|---|
| Fully clear | radius 0 … 55 % of the half-size |
| Fade | smoothstep from 55 % to 100 % (S-curve, not linear) |
| Outside the circle (corners) | 100 % background color |
| Generator | `lab/gen_capacitor_mask.py` (Python, reads the bg color) → `capacitor_mask.png` |
| Gotcha | If the background colors / gradient change, **re-run the script**. The image must sit directly on the window background (no card, no texture behind it). |

### 5.5 Python preview first (CLAUDE.md rule)

`lab/capacitor_preview.py` (numpy + pillow): composites the 3 PNGs + mask for given knob values → contact sheet PNG
(e.g. each knob at min / default / max). Used to tune §5.2 with the real art **before** the C++ code.

## 6. Meters + output

### 6.1 VU meters (left = L channel, right = R channel)

Style: **old edgewise VU meter** (a vertical analog meter from vintage gear): paper face, ink scale, a moving pointer bar.

```
 ┌──┐
 │+3│▓ ← rose "red zone" above 0 VU
 │ 0│─
 │-3│     ◄ pointer (ink bar, slight shadow)
 │-7│
 │-20│
 │ L│  + small peak lamp on top (lights on safety-clip hits)
 └──┘ 48 × 480
```

| Item | Value |
|---|---|
| Signal | **Final** plugin output (after SSSMASH! / HYSTERIA / safety clip) |
| Ballistics | Classic VU: RMS, ~300 ms rise / fall |
| Calibration | 0 VU = **−10 dBFS** RMS (Part 5: −8 made the default kick read only −3.5 VU). `meter.h` ↔ `meter.py` |
| Scale | −20 … +6 VU (v0.16, was +3) |
| Peak lamp | On when output peak ≥ −0.5 dBFS, holds **100 ms** (Part 5: 300 ms kept it lit; see handoff) |
| Data path | Processor → controller via the VST3 SDK **Data Exchange** API (`public.sdk/source/vst/utility/dataexchange.h`), real-time safe, ~30 Hz. No locks / allocations in `process`. |

### 6.2 OUTPUT: dial + visor ("voltage being applied")

```
 ┌ OUTPUT ─────────────────────────┐
 │   ╭───╮      ┌──────────────┐   │
 │  ( ◉  )      │  +0.0 dB     │   │  ← visor: retro readout window
 │   ╰───╯      └──────────────┘   │
 │  regulator    VOLTAGE APPLIED    │
 └──────────────────────────────────┘
```

- Dial = the Output knob, drawn like an old **voltage regulator** (ticks −24 … +6 around it).
- Visor = recessed dark window, value in a retro readout style, pastel glow.
- Same interaction as every knob (drag, Shift = fine, double-click = default).

## 7. New theme: "Capacitor"

Replaces the "Forge" theme in `UI_STYLE.md` + `theme.h` (Part 2). Mood: **Halloween pastels, Deadlock-inspired**, 1920s occult-paper feel.

### 7.1 Shape rules

| Rule | Old (Forge) | New (Capacitor) |
|---|---|---|
| Corners | 12 px round | **0 px, straight** (cards, pills, buttons, selectors, tabs) |
| Cards | dark glass + soft glow | **paper sheet** + **drop shadow behind** (offset ~4 / 6 px, darker, little blur) |
| Glows | many | only for "electric" things (value arcs, visor, ON states) |
| Gradients | everywhere | few; paper is flat |

### 7.2 Color tokens (start values, tune in Part 2)

User-given: background `#1F0E07`, primary `#1F0E07`, font `#1F0E07`.
**Reading:** dark brown window, **light pastel paper cards**, and dark-brown **ink** (`#1F0E07`) for text and lines on the paper.

| Token | Hex | Use |
|---|---|---|
| `bg` | `#1F0E07` | Window background (flat) — **user** |
| `bgDeep` | `#150904` | Wells: visor, meter windows, display backgrounds |
| `paper` | `#EFE2C8` | Card fill (bone parchment) |
| `paperHi` | `#F8F0DF` | Raised parts on paper (knob body, active tab) |
| `paperShade` | `#D8C4A2` | Knob track, dividers on paper |
| `ink` | `#1F0E07` | Text + primary lines on paper — **user** |
| `inkSoft` | `#5B3E2C` | Knob labels |
| `inkMuted` | `#8E7459` | Tech names, hints |
| `textOnBg` | `#EFE2C8` | Text directly on `bg` (header title, tab bar) |
| `shadow` | `#000000` @ 45 % | Card drop shadow |

> Part 2 tuning: `inkMuted` → `#7A6048` and the accent **line** colors were darkened for ≥ 3.5 : 1 on paper.
> Final values: [`UI_STYLE.md`](UI_STYLE.md) §2 (= `theme.h`).

Accents (pastel fill + deeper "line" version, because pastel lines vanish on paper):

| Accent | Fill | Line | Meaning |
|---|---|---|---|
| `pumpkin` | `#F4A872` | `#D9733A` | dirt / AGGRO (was `hot`) |
| `spark` | `#9FD8E6` | `#3E9DB5` | electricity, BODY, utility (was `cool`) |
| `lilac` | `#C2AEEA` | `#7E62C4` | WOBBLE / LFOs |
| `rose` | `#EE9A9A` | `#C5504F` | clip, red zone, warn |
| `mint` | `#A9DDB9` | `#3F9A63` | ok, expert zone active |
| `candle` | `#F6DC8C` | `#C9A12E` | SSSMASH! |

### 7.3 Fonts (§11 #8)

| Role | Suggestion | Why |
|---|---|---|
| Title, tab names, knob labels | An art-deco display font with an open license (e.g. **Federo** or **Limelight**, SIL OFL) | Deadlock / 1920s mood |
| Values, small text | Keep **Segoe UI** (built in) | Easy to read |

- Do **not** copy Deadlock's own fonts or art (copyright). Inspired-by only.
- A custom font ships inside the bundle (`Resources/Fonts`) + its license file.

## 8. Defaults, RESET, presets

### 8.1 SSSMASH! on by default

- `sssmash` default **On** (`spec.py` ↔ `params.h`). New instances start with it on.
- Old FL projects keep their saved value.
- Tests that assume "off by default" must set it explicitly.

### 8.2 RESET

| Resets | Keeps |
|---|---|
| All KICK + MOD values (= preset Default) | **SSSMASH!** on/off |
| Macros AGGRO / BODY / WOBBLE → 50 % | **HYSTERIA** on/off |
| All anchor positions → 50 % | Hysteria Preset |
| 36 OTT knobs → OTT preset Default | Current tab |

Still two clicks (arm → confirm).

### 8.3 Type Alpha preset: LFO 1

| LFO 1 | Now | New |
|---|---|---|
| Target | Tone | **Crunch** |
| Fade In | 30 % | **100 %** |
| Shape | Triangle | **Saw Up** *(§11 #2)* |
| Rate · Depth | 1/16 · 15 % | **1/16 · 50 %** *(§11 #2)* |

Update `lab/kicklab/presets.py` ↔ `source/presets.h` and the table in `SANATORIUM_SPEC.md` §3.3.

### 8.4 Default LFO 1 shape: **Sine** (§11 #11)

- Was Triangle → the CAPACITOR Shape switch showed nothing lit on a new instance (looked broken).
- Param default `lfo1_shape` = Sine (`spec.py` ↔ `params.h`) = preset Default.
- **Type Beta keeps Triangle** (now listed in the preset) → HYSTERIA engine B sounds the same.
- Old projects keep their saved shape.

## 9. Credits

Add to the credits dialog (and README):

> Visual theme inspired by the **Capacitor** item from **Deadlock**, made with love for the game.
> Deadlock and Valve are trademarks of Valve Corporation. This plugin is a fan tribute and is **not affiliated with or endorsed by Valve**.

- Art = the **original Capacitor image, edited** by the user (corrected 2026-12-01: not an own drawing). Credited as Valve's art in the
  credits dialog + README. ⚠️ The repo + releases are public and ship this edited Valve asset → fan use, Valve could ask for removal.

## 10. Work plan — one part at a time

Each part ends with: build ✅ · validator ✅ · all existing tests ✅ · docs updated · screenshot · user check in FL.

| Part | Goal | Needs the art? | Done when | Version |
|---|---|---|---|---|
| **1. Defaults** | SSSMASH! on by default · RESET scope §8.2 · Type Alpha LFO 1 §8.3 | no | `test_presets`, `ui_reset_check`, `test_plugin_vs_proto` PASS (updated) | 0.10.0 |
| **2. Capacitor theme** | New tokens §7, straight corners, paper cards + drop shadow, fonts. **All existing tabs** restyled. Window 1008 × 864. | no | Screenshots of all tabs look right, `UI_STYLE.md` rewritten = `theme.h` | 0.11.0 |
| **3. Tabs + CAPACITOR skeleton** | Header tabs CAPACITOR · INNER WORKINGS, sub-tab bar, CAPACITOR layout §3.3 with the 1:1 knobs (TOK, TONE, LENGTH, OUTPUT, Shape) working, empty slots for the rest | no | Screenshot, 1:1 knobs move the same params on both tabs | 0.12.0 |
| **4. Macros** | AGGRO, BODY, WOBBLE + 10 anchors (§4). **Python mirror first** (`macros.py`), then C++. Effective values in processor + display. | no | New test `lab/test_macros.py` (lerp math, re-anchor, presets, RESET, old-project load) + plugin-vs-proto with macros ≠ 50 % PASS. FL: only the macro is recorded. | 0.13.0 |
| **5. Meters + Output dial** | VU L/R (§6.1) via Data Exchange, Output dial + visor (§6.2) | no | Meters move with the sound in FL, CPU check OK | 0.14.0 |
| **6. Capacitor image** | Python preview → mask bake → C++ layers + mapping §5 | **yes** (placeholders until then) | Preview sheet approved by the user, then the plugin image = preview | 0.15.0 |
| ~~**7. Credits + release**~~ | ⏭️ **Skipped** (user, 2026-12-01). Only the Valve credits §9 were done (credits dialog + README) | — | — | — |

- Parts 1–5 do not need the art → the user can draw in parallel.
- Part 4 is the riskiest (VST3 macro handling). Test it in FL early: record automation of AGGRO, check that Drive / Punch / Crunch are **not** recorded.
- `lab/screenshot_editor.py` + `lab/ui_reset_check.py` + `lab/test_presets.py` have hard-coded click coordinates → update them in Parts 2 and 3.

New / changed tests:

| Test | Part |
|---|---|
| `test_presets.py`: Type Alpha LFO values, RESET keeps SSSMASH! / HYSTERIA, resets OTT knobs | 1 |
| `ui_reset_check.py`: SSSMASH! starts on, RESET keeps it | 1 |
| `test_macros.py` (new): anchor math, hand edit re-anchors, presets / RESET put everything at 50 %, old projects load the same | 4 |
| `test_plugin_vs_proto.py`: cases with macros at 0 % / 100 % and moved anchors | 4 |
| `bench_cpu.py`: CPU with meters on | 5 |
| `capacitor_preview.py` (new): contact sheet for the user | 6 |

## 11. Decisions (answered 2026-12-01)

| # | Question | Decided |
|---|---|---|
| 1 | Colors: bg, primary and font are all `#1F0E07`. Is my reading right: **light pastel paper cards** with dark-brown ink on a dark-brown window? ("now a dark mode" → "**not** a dark mode"?) | Yes, §7.2 |
| 2 | Type Alpha LFO 1 shape · rate · depth? | Saw Up · 1/16 · 50 % |
| 3 | Default preset LFO 1 still targets **Tone**? (WOBBLE label shows the target) | Yes, keep |
| 4 | RESET: also reset the **36 OTT knobs** and the **Kick switches** (Dist type, Stages, Root, Env style, Quality)? Hysteria Preset stays? | OTT knobs: yes · switches: yes (like today) · Hysteria Preset: stays |
| 5 | Layer order? Hue on all 3? LENGTH moves all 3? | **Rays on top** of body + skeleton · yes · yes |
| 6 | WOBBLE on the image? Idea: rays **flicker** (opacity) at the LFO rate × depth. | Flicker |
| 7 | Window grows to **1008 × 864**? | Yes |
| 8 | Art-deco display font for titles / labels (Federo / Limelight), or keep Segoe UI everywhere? | Display font for titles + labels only |
| 9 | VU: 0 VU = −8 dBFS RMS, L / R channels (not "in vs out")? | Yes |
| 10 | Default tab when the plugin opens = CAPACITOR? | Yes |
| 11 | Default LFO 1 shape Triangle → Shape switch shows nothing lit. Change it? | **Sine** (§8.4) |

## 12. Progress log + handoff

| Date | Part | Result |
|---|---|---|
| 2026-12-01 | **1. Defaults** (v0.10.0) | ✅ Build + validator (47/47) · `test_plugin_vs_proto` PASS (worst 4.7e-06) · `test_trigger` PASS · `test_stop` PASS · `test_presets` PASS · `ui_reset_check` PASS · screenshots OK |

Part 1 changes:

| What | Where |
|---|---|
| `sssmash` default **On** | `spec.py` ↔ `params.h` |
| RESET also loads OTT preset Default (36 knobs + OTT Preset param). Keeps SSSMASH! / HYSTERIA / Hysteria Preset / OTT stage. | `Controller::resetAll` |
| Type Alpha LFO 1 = Crunch · Saw Up · 1/16 · 50 % · Fade 100 % | `presets.py` ↔ `presets.h`, `SANATORIUM_SPEC.md` §3.3 |
| Engine-only test cases now set `sssmash="Off"` | `test_plugin_vs_proto.py` (`P()`), `test_trigger.py` CHAINS, `knob_range_check.py` |
| Tests for the new rules | `test_presets.py` (start on, RESET → OTT Default), `ui_reset_check.py` (start on → click off → RESET keeps off) |

Handoff notes:

- Art files arrived (`docs/assets/images/eletrocuted_man/`): `base_body.png`, `skeleton.png`, `electric_rays.png` (600 × 600 RGBA). Names differ from §5.1 (`capacitor_*.png`) → map them in Part 6.
- Old projects saved before the `sssmash` param existed now load with SSSMASH! **on** (missing param = default). Newer projects keep their saved value.

| Date | Part | Result |
|---|---|---|
| 2026-12-01 | **2. Capacitor theme** (v0.11.0) | ✅ Build + validator (47/47) · `test_presets` PASS · `ui_reset_check` PASS · `test_plugin_vs_proto` PASS (no DSP change) · screenshots of KICK / MOD / SANATORIUM / credits OK |

Part 2 changes:

| What | Where |
|---|---|
| New tokens (paper / ink / wells, accents = fill + line), straight corners, hard drop shadows, flat bg | `theme.h`, `drawing.h`, all views. `UI_STYLE.md` rewritten |
| Fonts **Limelight** (title) + **Federo** (labels, tabs, buttons), SIL OFL, shipped in `Resources/Fonts` (licenses in `Resources/Licenses`) | `resource/fonts/`, `CMakeLists.txt` |
| VSTGUI 4.15 font-path bug worked around | `loadBundleFonts()` in `editor.cpp` |
| Window **1008 × 864**. Tab content from y **120** (`Layout::top`, room for the Part 3 sub-tab bar). Bottom strip y 760 … 840 | `theme.h` Layout |
| Click coordinates (+48 content, +80 strip) | `screenshot_editor.py`, `test_presets.py`, `ui_reset_check.py` |
| Credits footer: font credit line | `credits.cpp` |
| **Halftone textures** (user's art): big blob per paper card (Multiply 14 %), tile on bottom toggles (off Multiply 10 %, on **Color Burn** 40 %). Blends baked into the pixels at editor open (VSTGUI has no blend modes) | `texture.*`, `resource/textures/`, `UI_STYLE.md` §6.13 |

Handoff notes (Part 3):

- y 56 … 120 is empty on purpose: the INNER WORKINGS sub-tab bar goes at y 72 (§3.4).
- LFO 1 controls use `lilac` (= WOBBLE color later), LFO 2 `rose`. Expert-zone "outside" text = rose line (spec said amber).

| Date | Part | Result |
|---|---|---|
| 2026-12-01 | **3. Tabs + CAPACITOR skeleton** (v0.12.0) | ✅ Build + validator (47/47) · new `test_capacitor_tab` PASS · `test_presets` PASS · `ui_reset_check` PASS · `test_plugin_vs_proto` / `test_trigger` / `test_stop` PASS (no DSP change) · screenshots OK |

Part 3 changes:

| What | Where |
|---|---|
| Header tabs **CAPACITOR · INNER WORKINGS** (CAPACITOR = default). Sub-tab bar KICK · MOD · SANATORIUM SETTINGS at y 72 (only on INNER WORKINGS). Both tab choices are remembered while FL is open. | `editor.cpp` `showTab (main, sub)`, `theme.h` `Layout::tabs`, `subTabs` |
| CAPACITOR page §3.3: switches card (same 6), 2 knob cards, VU + image slots, OUTPUT card | `Editor::buildCapacitorTab`, `theme.h` `Layout::cap*` |
| **Mirrors**: one param, two views. CAPACITOR views live in `Editor::mirrors` (own mapping per view), INNER WORKINGS in `controls`. Every host change updates both. | `editor.h` `Mirror` |
| 1:1 working: 5 switches, TOK, LENGTH (with expert ring), TONE (500 … 1000 Hz only, "outside" look), Shape (Sine \| Saw Up, nothing lit for Triangle / Saw Down), OUTPUT dial + visor | `knob.*` `setOutside`, `selector.*` `TabBar::setLit`, `background.*` `VisorView` |
| Placeholders: AGGRO · BODY · WOBBLE = ghost knobs (tech line = what they will move), VU = empty wells, image = thin outline | `KnobView` mouse disabled = ghost, `SlotView` |
| Click coordinates: new tab helpers `se.goto(child, sub_xy)`, DIST TYPE click now on CAPACITOR (y 116) | `screenshot_editor.py` (+ `editor_kick.png`), `test_presets.py`, `ui_reset_check.py` |
| New test: drags / clicks on both tabs → same params | `lab/test_capacitor_tab.py` |

Handoff notes (Part 4):

- Replace the 3 ghost knobs (`ghost (...)` in `buildCapacitorTab`) with real macro knobs. The WOBBLE label `WOBBLE · <target>` is not done yet (needs a label setter on `KnobView`).
- INNER WORKINGS knobs of macro children must show the **effective** value → a `Mirror`-like `show` on the `controls` side, or a controller-side effective value.
- Default LFO 1 shape = Triangle → the CAPACITOR Shape switch shows **nothing lit** on a fresh instance (spec §4.1 behavior). Maybe change the Default preset to Sine or Saw Up? → ask the user.

| Date | Part | Result |
|---|---|---|
| 2026-12-01 | **4. Macros** (v0.13.0) | ✅ Build + validator (47/47) · new `test_macros` PASS · `test_plugin_vs_proto` PASS (5 new macro cases, worst 1.6e-05) · `test_presets` · `ui_reset_check` · `test_capacitor_tab` · `test_trigger` · `test_stop` PASS · screenshots OK |

Part 4 changes:

| What | Where |
|---|---|
| 13 new params (appended): `aggro` · `body` · `wobble` (automatable) + 10 anchors `anc_*` (hidden, not automatable) | `spec.py` ↔ `params.h` |
| Anchor lerp math (§4.2). `m == a` → exactly `v_a` (50 % / 50 % = preset sound, bit for bit) | new `lab/kicklab/macros.py` ↔ `source/macros.h` |
| Processor keeps the **host values** (saved state = `v_a`), engine A gets the **effective** values (once per block) | `Processor::values`, `pushMacros` · proto: `sanatorium.render` |
| INNER WORKINGS knobs / LFO Rate selector + PREVIEW + ENVELOPES graph show the effective value. A hand edit writes the child (`v_a`) **and** its anchor (= macro now) | `Editor::shown`, `valueChanged`, `beginEdit` / `endEdit` |
| Presets + RESET also set the macro block (all 50 %). "Edited" dot includes it | `isPresetParam` (`params.h`), `presets.py` ↔ `presets.h`, `Controller::applyPreset` |
| CAPACITOR: AGGRO / BODY / WOBBLE are real knobs. WOBBLE label = `WOBBLE · <LFO 1 target>`, target Off → muted look (still turnable) | `buildCapacitorTab`, `updateWobble`, `KnobView::setLabel` / `setMuted` |
| Default LFO 1 shape = Sine (§8.4). Type Beta lists Triangle | `spec.py` ↔ `params.h`, `presets.*`, `test_presets.py` |
| New test: math, real drags (macro moves ONLY the macro param; INNER WORKINGS drag starts at the effective value + re-anchors), presets / RESET = 50 %, old project load, state round trip | `lab/test_macros.py` |

Handoff notes (Part 5):

- **FL check (user):** record automation of AGGRO → only "Aggro" gets an automation clip, Drive / Punch / Crunch do not. Export a render with AGGRO automated → you hear it.
- FL's generic param list shows Drive = `v_a`, not the effective value (accepted, §4.3). The anchors are hidden there.
- pedalboard quirks found: host param changes reach the processor only on the next `process()`; a host set of exactly `0.0` does not reach the controller (tests use 0.01).
- Host value changes from a non-UI thread update the views but repaint on the next UI event (tests switch tabs before a screenshot). In FL this is the UI thread → no issue.

| Date | Part | Result |
|---|---|---|
| 2026-12-01 | **5. Meters + Output dial** (v0.14.0) + theme v2 | ✅ Build + validator (47/47) · new `test_meter` (Python) PASS · new `test_meters_live` (real editor + audio) PASS · `test_plugin_vs_proto` · `test_trigger` · `test_stop` · `test_presets` · `ui_reset_check` · `test_capacitor_tab` · `test_macros` PASS · CPU unchanged (4×: 34× real time) · screenshots OK |

Part 5 changes:

| What | Where |
|---|---|
| **Theme v2** (user wish): darker window with a **radial vignette** centered on the image, cards **dark burnt orange** (`#542710`), cream text on cards, brighter accent lines, `inkOnFill` for text on pastel fills. **Slight gradients** on cards, pills, buttons, wells, knob bodies (`Theme::Grad`) | `theme.h`, `drawing.h` (`surface`, `raised`, `knobBody`, `fillVertical`), all views. `UI_STYLE.md` §2, §6.14 |
| VU meter DSP: one-pole RMS (τ 76.5 ms = 99 % in 300 ms), peak per report, ~30 reports / s. **0 VU = −10 dBFS RMS** | new `lab/kicklab/meter.py` ↔ `source/dsp/meter.h` |
| Processor → controller: SDK **Data Exchange** (`DataExchangeHandler`, 16 blocks × 16 bytes). Host without the API → SDK IMessage fallback (lock-free + main-thread timer) | `Processor::connect` / `disconnect` / `setActive` / `sendMeter`, `Controller` = `IDataExchangeReceiver` + `notify` + `takeMeter` |
| VU view: edgewise meter, backlit amber face, red zone, peak lamp, needle rest under −20. Editor timer 33 ms, needle falls when no data comes (transport off) | new `source/ui/vumeter.*`, `Editor::updateMeters`, `Theme::Vu`, `UI_STYLE.md` §6.15 |
| OUTPUT: regulator ticks (−24 … +6, 0 dB major), visor glow + scanlines + glass, caption "VOLTAGE APPLIED" | `KnobView::setTicks`, `VisorView`, `Theme::Regulator`, `UI_STYLE.md` §6.16 |
| Tests | new `lab/test_meter.py` (calibration, ballistics, scale, lamp, rate), new `lab/test_meters_live.py` (needle rest → up while playing → back to rest, lamp) |

Handoff notes (Part 6):

- **Peak lamp is lit most of the time** (~70–85 % of reports): the safety clip / limiter keeps every kick at −0.3 dBFS. Spec rule (≥ −0.5 dBFS) works, but says little. Idea for the user: light it only when the limiter / safety clip **reduces gain by more than ~3 dB** (needs gain-reduction in the report). Ask.
- At 120 BPM (pedalboard) the default kick pins the VU at +3 (long tail); at 150–200 BPM it swings −9 … 0 VU.
- **pedalboard quirk:** it calls `setActive` from the thread that first calls `process()`. The SDK Data Exchange fallback starts its timer on that thread → no meter data if that thread has no message loop. Tests activate on the UI thread first (one `process()` before `show_editor`). FL calls `setActive` on its UI thread (VST3 rule) → fine.
- Mask bake (§5.4) must follow the **radial** background now (see the note there).
- **FL check (user):** meters move with the sound, fall back when the transport stops; CPU meter in FL unchanged.

| Date | Part | Result |
|---|---|---|
| 2026-12-01 | **6. Capacitor image** (v0.15.0) | ✅ Build + validator (47/47) · new `test_capacitor_image` PASS (plugin vs Python, mean diff < 1 / 255, flicker on / off) · see the test list below |

User decisions (after the first preview sheet): **TOK ↔ BODY swapped** (TOK = rays scale, BODY = body saturation + contrast), **rays mirror-tiled** (endless), **rays keep their color** (no TONE hue).

Part 6 changes:

| What | Where |
|---|---|
| Mapping math (Python reads the numbers from `theme.h`) | new `lab/kicklab/capimage.py` ↔ `source/ui/capimage.h`, `Theme::Capacitor` |
| Art copy + mask bake (radial bg gradient colors) | new `lab/gen_capacitor_mask.py` → `resource/capacitor/` → bundle `Resources/Capacitor` |
| Contact sheet | new `lab/capacitor_preview.py` → `lab/out/capacitor_preview.png` |
| View: layers, recolor (color matrix, only on TONE / BODY change), endless rays, flicker on the meter timer | new `source/ui/capview.*` (`CapacitorView`), `Editor::buildCapacitorTab` / `updateMeters` / `onParameterChanged` |
| `bgMidStop` token (was a literal in `background.cpp`) | `theme.h` `Grad` |
| Test: 5 knob sets, plugin screenshot vs Python render + flicker on / off | new `lab/test_capacitor_image.py` |

Handoff notes (Part 7):

- **VSTGUI D2D bug:** `drawBitmap` with a **negative** scale (mirror) draws nothing (the clip rect becomes inverted). The rays avoid it (pre-mirrored 2 × 2 mosaic bitmap). `Halftone::drawBlob` uses `flipX` for odd card variants → **those card blobs are invisible today** (e.g. CAPACITOR left card + OUTPUT card). Fix later the same way (pre-flipped bitmap), or accept.
- MSVC float flags: `NaN != x` was not reliable → use explicit flags, not NaN markers.
- Art: body reaches the bottom edge (spec asked for 30 % free space) → fine, the mask fades it. A few stray dots in body / skeleton art show faintly near the edges.
- **FL check (user):** knobs + automation move the image; WOBBLE flickers the rays; CPU meter in FL unchanged.

Follow-up (same day, user): **TOK inverted** (more Tok = smaller rays). **Glow** layer added: opacity = OUTPUT knob (−24 dB → 0 %, +6 dB → 30 %), colors `Color::glowCore` / `glowEdge`, shape `Theme::Capacitor::glow*`, baked by `gen_capacitor_mask.py`. Quick check only (build + validator + screenshot), full tests not re-run.
Second follow-up: glow moved to its own full-window view on top of everything (all tabs, under the credits dialog, clicks pass through), driven by the **real-time output level** (VU position × `glowMaxOpacity` 0.60), stretched to a 1200 × 1000 ellipse, fuller falloff (`glowCurve` 1.2). `test_meters_live` PASS. CPU note: while sound plays the glow repaints the window ~30 × / s.

| Date | Part | Result |
|---|---|---|
| 2026-12-01 | **v0.16 look + Part 7 skipped** | ⏭️ Part 7 skipped by the user: the theme was reviewed + updated instead (gunmetal cards, no borders, neon accents, Nixie VU + visor → `UI_STYLE.md` v0.16). ✅ **Valve credits** (§9) in the credits dialog (4 footer lines, dialog 576 × 448) + README "Credits". ✅ Output glow blend = **ADD** (Linear Dodge via the Direct2D primitive blend), saturated orange glow colors, re-baked. Tests: build + validator 47/47 · `test_meters_live` · `test_capacitor_tab` · `test_capacitor_image` · `test_macros` · `test_presets` · `ui_reset_check` PASS |
| 2026-12-01 | **v0.16 follow-up** | ✅ Credits: art = **original Capacitor image, edited** (not an own drawing) in dialog + README + §9. ✅ Glow: off up to −1 VU, full at +4 VU (`glowStartVu` / `glowFullVu`), **hue = TONE** (GlowView recolors the baked glow with the body's color matrix; shared `CapLayer`). ✅ VU scale −20 … **+6 VU** (`meter.h` ↔ `meter.py`). Note: the meter still reads the **final output** (after the safety clip); +6 VU = −4 dBFS RMS is reachable there (test loop at 120 BPM reads ~+4 VU). Tests: `test_meter` · `test_meters_live` · `test_capacitor_image` · `test_capacitor_tab` PASS, build + validator 47/47 |
