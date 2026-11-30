# UI Style Guide — "Forge" dark theme

> The single source of truth for how the plugin looks.
> Read this **before any UI work**. Do not search the web for styling — decide here.
> Code mirror: `source/ui/theme.h` (all colors, sizes, fonts). **Doc and theme.h must match.**

## 1. Mood

| Idea | How |
|---|---|
| Dark, calm base | Near-black graphite, low contrast surfaces |
| **Heat** = distortion | Hot accent gradient: orange → pink |
| **Cool** = clean / blend | Cool accent gradient: cyan → violet |
| Modern, "glassy" depth | Soft glows, gentle gradients, thin light borders, soft shadows |
| Calm layout | 8 px grid, big margins, few colors, lots of empty space |

Rule: **color means something.** Hot = adds dirt/energy. Cool = clean/mix/utility. Everything else is grey.

## 2. Color tokens

### Base

| Token | Hex | Use |
|---|---|---|
| `bgTop` | `#14161C` | Window gradient, top |
| `bgBottom` | `#0A0B0F` | Window gradient, bottom |
| `surface` | `#161920` | Cards / panels |
| `surfaceHi` | `#1D212A` | Raised parts (knob body top, pills) |
| `border` | `#272C37` | 1 px card border |
| `borderHi` | `#FFFFFF` @ 6 % | Top "light edge" of cards |
| `track` | `#252A35` | Empty knob arc, meter background |
| `grid` | `#1F232C` | Display grid lines |
| `shadow` | `#000000` @ 35 % | Drop shadows |

### Text

| Token | Hex | Use |
|---|---|---|
| `textPrimary` | `#ECEEF3` | Values, title |
| `textSecondary` | `#9AA3B5` | Knob labels |
| `textMuted` | `#5D6678` | Tech names, hints, footer |

### Accents (always used as gradients)

| Token | Start → End | Use |
|---|---|---|
| `hot` | `#FF6A2B` → `#FF2E7E` | Drive, distortion, anything "dirty" |
| `cool` | `#2EE6FF` → `#7B61FF` | Mix, clean, utility |

### Expert zone (knob ring)

| Token | Hex | Use |
|---|---|---|
| `zoneTrack` | `#343A48` | Track part inside the expert zone (a bit lighter than `track`) |
| `zoneMark` | `#9AA3B5` @ 60 % | Thin arc just outside the ring, over the zone (value **outside** the zone) |
| `zoneActive` | `#3DDC97` (= `ok`) | Same arc while the value is **inside** the zone: green + pulsing glow |
| `zoneOutside` | `#FFB020` (= `warn`) | Value text when the value is outside the zone |

### Status (for later: meters, clip lights)

| Token | Hex |
|---|---|
| `ok` | `#3DDC97` |
| `warn` | `#FFB020` |
| `clip` | `#FF4D4D` |

### SSSMASH!

| Token | Hex | Use |
|---|---|---|
| `smash` | `#FFD60A` | Bright yellow: warning icon + "on" state of the SSSMASH! button (`Accents::smash`) |

### Overlay

| Token | Hex | Use |
|---|---|---|
| `scrim` | `#0A0B0F` @ 84 % | Dims the whole window behind the credits dialog |

## 3. Typography

Font: **Segoe UI** (built into Windows, no install). Fallback: system default.

| Role | Size | Weight | Color | Case |
|---|---|---|---|---|
| Title (logo) | 18 | Bold | `textPrimary` | UPPERCASE, line 1 of the header |
| Subtitle | 11 | Regular | `textMuted` | Normal, line 2 under the title |
| Section label | 11 | Bold | `textMuted` | UPPERCASE |
| Knob label (sound name) | 14 | Bold | `textSecondary` | UPPERCASE |
| Knob value | 18 | Bold | `textPrimary` | e.g. `+18.0 dB` |
| Tech name | 11 | Regular | `textMuted` | Normal |
| Pill / badge | 11 | Bold | `textSecondary` | UPPERCASE |
| Quote (credits) | 13 | Italic | `textPrimary` | Normal, line height 20 |

- Max **2 sizes per element**. Never more than 4 sizes on screen at once (besides title).
- Units always with a space: `18.0 dB`, `100 %`.

## 4. Spacing & shape

| Token | Value |
|---|---|
| Grid unit | **8 px** (all positions/sizes are multiples of 8, small details may use 4) |
| Window margin | 24 px |
| Gap between cards | 24 px |
| Card padding | 16 px (section label at top-left, 16 px in) |
| Card corner radius | 12 px |
| Pill corner radius | fully round (height / 2) |
| Border width | 1 px |

## 5. Window layout (1008 × 784, three tabs + bottom strip) — v0.5

```
  0 ┌────────────────────────────────────────────────────────────────────────────────┐
    │ ● HEAVY HARDSTYLE KICK     [ KICK | MOD | SANATORIUM SETTINGS ] [● PRESET ›] [↺ RESET] │ header 56
 56 ├────────────────────────────────────────────────────────────────────────────────┤
    │ KICK tab                       │ MOD tab                   │ SANATORIUM tab     │
 72 │ switches card (6 selectors) 72 │ ENVELOPES graph card 184  │ SSSMASH! card 400  │
160 │ PREVIEW card             152   │                           │                    │
272 │                                │ PUNCH│ SUB│ DENSITY   168 │                    │
328 │ SOUND card: 2 × 6 knobs  328   │                           │                    │
456 │                                │ LFO 1│ LFO 2│ TAIL·TRIG 200│                   │
488 │                                │                           │ HYSTERIA card 168  │
656 │                                                                                │
680 │ [SSSMASH!] [HYSTERIA]   bottom strip, ALL tabs                 (?) [● V0.5.0]  │ 80
760 └────────────────────────────────────────────────────────────────────────────────┘ 784
```

- Content width **960** (1008 − 2 × 24) = 6 × 160 (KICK) = 10 × 96 (MOD) → columns on whole pixels.
- Header right: **kick preset selector** (compact selector 176 × 24, x 696 … 872) + RESET (104 × 24), 8 px apart
  (`Layout::presetSelector`, `Size::presetWidth`, `Size::headerGap`). The version pill is in the bottom strip (right).
- Bottom strip: 24 px under the tab content, 80 high. SSSMASH! **176 × 80** (wide), HYSTERIA 80 × 80, 16 px apart, from the left margin.
  Right side: round **"?"** button 24 × 24 (`Layout::helpButton`), 8 px left of the version pill → credits dialog (§6.12).
- **Equal-column grids**: KICK = 6 columns, MOD = 10 columns. Every knob/selector is centered on a column → equal spacing everywhere.
- Cards in one row span whole columns, with a 12 px gap between them (`Layout::cardSpan`).
- Card label strip = 28 px at the top of each card.
- Display panels: caption strip 22 px on top, plot area below (8 px side/bottom padding).

### SANATORIUM tab (v0.9)

```
 72 ┌ SSSMASH!  ·  OTT x3 + LIMITER ───────────────────────────────────────────────┐
108 │  OTT PRESET        OTT STAGE                                                  │ labels
124 │ [● Default ›]  [ OTT 1 | OTT 2 | OTT 3 ]      IN → OTT 1 → OTT 2 → OTT 3 → LIMITER │ pills 30
170 │  DEPTH   TIME   IN GAIN   OUT GAIN   UPWARD   DOWNWARD      (medium knobs)    │
322 │  THRESH L  THRESH M  THRESH H  GAIN L  GAIN M  GAIN H                         │
472 └───────────────────────────────────────────────────────────────────────────────┘
488 ┌ HYSTERIA  ·  2ND KICK ENGINE ──────┐
524 │  PRESET                              │ label
540 │ [● Type Beta ›]   SSSMASH! → ENGINE B → OUT │ pill 30
656 └──────────────────────────────────────┘
```

- Same **6-column grid** as the KICK SOUND card (`Layout::sanColumns`). All accents `cool`.
- OTT PRESET = normal selector on column 0. OTT STAGE = segmented switch 240 × 30 (`Size::ottStageWidth`),
  centered between columns 1 and 2, label drawn as a `Caption` (selector-label style). Chain hint = `Caption`, columns 3–5.
- Only the chosen stage's 12 knobs are visible (36 knobs exist, `Editor::showOttStage`).
- HYSTERIA card (half width): Hysteria Preset = normal selector on column 0, accent `hot`, same rows as the OTT card
  (`Layout::sanHystCtrlTop` 524, `sanHystPillTop` 540). Chain hint = `Caption`, columns 1–2.
- Value text like the real OTT: `100 %`, `+10.4 dB`, `-inf dB`, thresholds `0 … 200` (`source/ottformat.h`).
- Layout tokens: `Layout::sanCtrlTop` (108), `sanPillTop` (124), `sanKnobTop` (170).

## 6. Components

### 6.1 Background

- Vertical gradient `bgTop` → `bgBottom`.
- One soft **radial glow** behind the header center: `hot` start color at 7 % alpha, fades to 0.
- Header bottom: 1 px line `border`.

### 6.2 Card

1. Soft shadow: 3 stacked rounded rects, offset y +2/+4/+6, `shadow` alpha 12 % each.
2. Fill `surface`, 1 px `border`.
3. Top light edge: 1 px line `borderHi`, inset by the corner radius.
4. Section label top-left (11 Bold, `textMuted`).

### 6.3 Knob (main control)

```
          DRIVE            ← label (14 Bold, textSecondary)
        ╭───────╮
      ╱  ╭───╮   ╲         ← arc ring: 270°, gap at bottom
     │   │ ● │    │        ← body: round, radial gradient, pointer dot
      ╲  ╰───╯   ╱
        ╰─   ─╯
        +18.0 dB           ← value (18 Bold, textPrimary)
        Pre-Gain           ← tech name (11, textMuted)
```

| Part | Spec |
|---|---|
| Size | **Medium** (KICK tab): ring 80, arc radius 34, stroke 5, cell 140 × 138 · **Small** (MOD tab): ring 64, arc radius 27, stroke 4, cell 88 × 116 |
| Arc range | 270°, from 135° to 405° (screen angles, 0° = right) |
| Track | stroke = arc width, `track`, round caps |
| Value arc | **sweep gradient** along the arc (accent start → end), round caps |
| Glow | value arc drawn 2× under itself (wide @ 10 % and wider @ 5 % alpha) |
| Body | diameter 62 % of ring. Radial gradient `surfaceHi` (top-left) → `surface`. 1 px `border` |
| Pointer | dot (5 / 4 px), `textPrimary`, at 70 % of body radius, + small accent glow |
| Expert zone | Thin arc outside the ring (Medium: 3 px, gap 2.5 · Small: 2.5 px, gap 2), round caps. Track inside the zone = `zoneTrack`. **Value inside:** arc `zoneActive` (alpha 70→100 %) + glow 3× wider (alpha 10→35 %), pulsing every 1.6 s, all knobs in sync (one timer, 25 fps, only in-zone knobs redraw). **Value outside:** arc `zoneMark`, value text `zoneOutside`. Knobs without zone: no arc. See PLUGIN_DESIGN §3.3 |
| Hover | glow alpha × 1.8, fades in over 150 ms |
| Drag | same look as hover |

Interaction (same for every knob):

| Action | Result |
|---|---|
| Drag up/down | Change value (200 px = full range) |
| Shift + drag | Fine (10× slower) |
| Double-click / Ctrl+click | Reset to default |
| Mouse wheel | Small step (Shift = finer) |

### 6.4 Display (curve / scope)

- Inside a card. Background slightly darker than `surface` (`bgBottom` @ 60 %), radius 8.
- Grid: `grid` 1 px lines, 4 × 4 divisions. Center axes 1 px `border`.
- Reference line (e.g. clean signal): 1 px `textMuted` dashed.
- Main curve: 2.5 px stroke in accent, with glow (8 px @ 12 %).
- Fill under curve: accent gradient from 22 % alpha to 0 %.

### 6.5 Pill / badge

- Height 24, fully round, fill `surfaceHi`, 1 px `border`, text 11 Bold `textSecondary`.

### 6.6 Selector (switch)

- Small label on top (10 Bold, `textMuted`, UPPERCASE), pill below: height 30, fully round.
- Pill fill `surfaceHi` → `surface` gradient, 1 px `border` (accent on hover).
- Left: 6 px accent dot (grey when disabled). Center: value (12 Bold). Right: `›` chevron.
- Click right 70 % = next, left 30 % = previous (wraps). Wheel = step.
- **Compact variant** (no label): the pill fills the whole view, value in Pill font (11 Bold). Used for the header
  kick preset selector: 176 × 24, `cool` accent, names UPPERCASE.
- **Edited mark**: `TYPE ALPHA  •` = a sound param differs from the loaded preset (`SelectorView::setEdited`).
- **One option only** (OTT preset list for now): a click re-sends it = reload. The chevron shows only while edited.

### 6.7 Tab bar (header center)

- Pill 336 × 32 (tabs 80 · 80 · 176, wide one = SANATORIUM SETTINGS), centered. Fill `bgBottom` @ 70 %, 1 px `border`.
- Active tab: raised inner pill + **hot gradient underline** (20 × 2 px). Inactive text `textMuted`.
- Same control (`TabBar`) is reused as a segmented switch: preview BPM (160 × 22) and **OTT STAGE** (240 × 30,
  `cool` underline, it is a parameter → full begin/perform/end edit).

### 6.8 Graphs

| Graph | Look |
|---|---|
| KICK preview | Min/max waveform band per pixel. Dry = `textMuted` @ 30 %. Processed = hot gradient band + thin glow line. Dashed line = kick end. Caption left, PEAK right. **200 / 240 BPM toggle** (small tab bar, 160 × 22) on the right of the card label strip. |
| MOD envelopes | One line per curve, 2 px + glow. LFOs dashed 1.5 px, centered on 50 %. Legend top-right (dot + name). |

Curve colors (one meaning each, `Theme::Curve`):

| Curve | Color |
|---|---|
| Punch | `hot` start (orange) |
| Sub | `cool` start (cyan) |
| Density | `cool` end (violet) |
| Tail | `textSecondary` |
| LFO 1 | `hot` end (pink) |
| LFO 2 | `warn` (amber) — LFO 2 controls use the `amber` accent |

### 6.9 Reset button (header)

- Pill 104 × 24 at the right of the header, 8 px right of the preset selector. Circular-arrow icon + "RESET" (11 Bold).
- Click 1 = **armed**: fill `hot` @ 18 %, border + text `hot` start, text "CONFIRM?". Disarms after 3 s.
- Click 2 while armed = every sound parameter back to the recipe default (= preset "Default"). SSSMASH! / HYSTERIA stay.

### 6.11 Toggle buttons (bottom strip: SSSMASH!, HYSTERIA)

```
 ┌──────────────────┐ ┌────────┐
 │  ⚠   SSSMASH!    │ │HYSTERIA│   label 12 Bold
 │      OFF         │ │  OFF   │   state 11 Bold
 └──────────────────┘ └────────┘
   176 × 80 (wide)      80 × 80 (square), radius 12
```

- Wide (w > 1.5 × h): icon left, label + state right, centered as one block. Square: stacked.
- Icon 28 px (SSSMASH! only), always bright `smash`.

| State | Look |
|---|---|
| Off | Card gradient (`surfaceHi` → `surface`), 1 px `border` (hover: `textMuted`), soft shadow. Label `textSecondary`, state `textMuted`. |
| On | `surface` + accent @ 18 %, 1.5 px accent border, 3-ring glow (accent @ 6/12/18 %). Label `textPrimary`, state in accent. |
| Accent | SSSMASH! = `smash` · HYSTERIA = `hot` |
| Click | Toggle. The view has an 8 px invisible margin so the glow is not cut. |

Icon: Tabler Icons `alert-triangle` (filled), **MIT** — `docs/assets/icons/`. VSTGUI cannot draw SVG, so the shape is
redrawn as a vector path (`Draw::warningIcon`): rounded triangle + cut-out "!".

### 6.12 Credits ("?" button + dialog)

```
 216,184 ┌ CREDITS ─────────────────────────────────────── × ┐
         │ (logo 32)  HEAVY HARDSTYLE KICK                    │ title 18 Bold
         │            Made by … · V0.9.0 · free & open-source │ subtitle 11
         │ ( [gh]  GITHUB    github.com/…                 ↗ ) │ link rows 40 high,
         │ ( [in]  LINKEDIN  linkedin.com/in/…            ↗ ) │ 8 px apart, pill
         │ A NOTE ON AI                                       │ section label
         │ ▌ "Yes, I did use AI …"  (Quote, word-wrapped)     │ hot gradient bar 3 px
         │ ▌ — HeavyOneDev                                    │
         │ ───────────────────────────────────────────────── │
         │ Built with … · VST is a trademark of …             │ Tech 10, textMuted
         └────────────────────────────────────────────────────┘ 576 × 416
```

- **"?" button**: circle 24, fill `surfaceHi`, 1 px `border` (hover `textMuted`), "?" in Button font `textSecondary` (hover `textPrimary`).
- **Dialog** (`CreditsView`, top-most view): `scrim` over the whole window + a normal card (§6.2), centered (`Layout::creditsCard`).
  Inner padding 24 (`Size::dialogPadding`).
- Link row: pill, `surfaceHi` → `surface` gradient, 1 px `border`. Hover: border + ↗ arrow `cool` start, icon/URL `textPrimary`, hand cursor.
  Click = open the link in the default browser (`openUrl`, Windows `ShellExecuteW`).
- Close: click **×** (top-right, 24 × 24, hover circle `surfaceHi`) or anywhere **outside** the card. While open, the dialog eats every click.
- Text + links live at the top of `source/ui/credits.cpp`.
- Icons: Tabler Icons `brand-github` + `brand-linkedin` (filled), **MIT** — `docs/assets/icons/`. VSTGUI cannot draw SVG →
  `lab/gen_icons.py` converts the SVG paths into `source/ui/icons_data.h` (drawn by `Draw::icon`, even-odd fill).

### 6.10 Accent per control

| Accent | Controls |
|---|---|
| `hot` | Dist type, Stages, Drive, Tok, Tone, Punch, Crunch, Punch env, LFO 1, Hysteria Preset (SANATORIUM) |
| `cool` | Root, Env style, Quality, Mud cut, Sub, Reso, Density, Width, Length, Output, Sub/Density env, Tail, Trigger, kick preset selector, SANATORIUM OTT controls (preset, stage, 12 knobs) |
| `amber` | LFO 2 only |
| `smash` | SSSMASH! button only |

## 7. Do / Don't

| ✅ Do | ❌ Don't |
|---|---|
| Use tokens from `theme.h` | Hard-code colors in a view |
| Keep every position on the 8 px grid | Use random offsets |
| One accent per control | Mix hot + cool on one control |
| Glow only on active/value parts | Glow on static text or borders |
| Anti-aliased drawing everywhere | Pixel-snapped thick lines |

## 8. Code map

| File | What |
|---|---|
| `source/ui/theme.h` | All tokens above (colors, fonts, sizes, knob styles, layout grid) |
| `source/ui/drawing.h` | Shared drawing helpers (card, shadow, text, paths) |
| `source/ui/background.*` | Window background + header (`BackgroundView`), cards + small captions of a tab (`PanelView`, `Card`, `Caption`) |
| `source/ui/knob.*` | Knob control (medium / small via `KnobStyle`) |
| `source/ui/selector.*` | Selector (switch, + compact header variant with edited dot), tab bar / segmented switch, reset button, square toggle |
| `source/ui/kickpreview.*` | KICK preview (runs the real engine) + MOD envelope graph |
| `source/ui/credits.*` | "?" button (`HelpButton`) + credits dialog (`CreditsView`), text + links |
| `source/ui/openurl.*` | Open a link in the browser (Windows only, keeps `<windows.h>` out of UI code) |
| `source/ui/icons_data.h` | **Generated** by `lab/gen_icons.py` from `docs/assets/icons/*.svg` |
| `source/ui/editor.*` | Builds the 3 tabs, places views, links controls ↔ parameters |
| `source/ottformat.h` | OTT knob value text (FL + knobs), like the real OTT |
