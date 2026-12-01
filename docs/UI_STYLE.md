# UI Style Guide — "Capacitor" theme

> The single source of truth for how the plugin looks. Since **v0.11.0** (replaces the old "Forge" dark theme).
> Read this **before any UI work**. Do not search the web for styling — decide here.
> Code mirror: `source/ui/theme.h` (all colors, sizes, fonts). **Doc and theme.h must match.**
> Background + plan: [`CAPACITOR_SPEC.md`](CAPACITOR_SPEC.md) §7.

## 1. Mood

**Halloween pastels, Deadlock-inspired**, 1920s occult-paper feel. Inspired by — never copied from — the game.

| Idea | How |
|---|---|
| Dark-brown window | Flat `bg`. No gradient, no texture (the Capacitor image mask in Part 6 needs a flat background) |
| **Paper** cards | Light parchment sheets with **ink** (dark-brown) text and a **hard drop shadow** behind |
| **Straight corners** | 0 px radius for cards, pills, buttons, selectors, tabs. Only knobs, dots and the logo are round |
| Electric = glow | Only "electric" things glow: knob value arcs (pastel halo), ON toggles, curves in the dark displays |
| Art deco | Display fonts (Limelight, Federo), diamond markers |
| Printed paper | Low-opacity **halftone** dots on cards and bottom toggles (§6.13) |

Rule: **color means something.** One accent per control (§6.10). Everything else is paper + ink.

## 2. Color tokens

### Base

| Token | Hex | Use |
|---|---|---|
| `bg` | `#1F0E07` | Window background (flat) — **user color** |
| `bgDeep` | `#150904` | **Wells**: displays, tab bars, version pill |
| `paper` | `#EFE2C8` | Card fill (bone parchment), toggle OFF fill |
| `paperHi` | `#F8F0DF` | Raised parts: knob body, selector / RESET / "?" pills, active tab, link rows |
| `paperShade` | `#D8C4A2` | Knob track, dividers on paper, Tail curve |
| `ink` | `#1F0E07` | Text + primary lines on paper — **user color** |
| `inkSoft` | `#5B3E2C` | Knob + selector labels, captions on paper |
| `inkMuted` | `#7A6048` | Tech names, hints (spec start `#8E7459` → darkened to 4.5 : 1 on paper) |
| `textOnBg` | `#EFE2C8` | Text on `bg` / in wells (title, version, PEAK) |
| `textOnBgMuted` | `#A08A70` | Muted text on `bg` / in wells (subtitle, inactive tabs, display captions) |
| `shadow` | `#000000` | Drop shadows (alpha in §4) |
| `edge` | ink @ 35 % | 1 px border of pills / buttons |
| `paperEdge` | ink @ 22 % | 1 px card border |
| `wellEdge` | paper @ 18 % | 1 px well border, header bottom line |
| `grid` | paper @ 8 % | Display grid lines |
| `scrim` | `bg` @ 84 % | Dims the window behind the credits dialog |

### Accents (pastel **fill** + deeper **line**)

Pastel lines vanish on paper → every accent has two colors. Line values are darker than the spec start values
(CAPACITOR_SPEC §7.2) so they reach **≥ 3.5 : 1** on paper.

| Accent | Fill | Line | Meaning |
|---|---|---|---|
| `pumpkin` | `#F4A872` | `#B4561F` | dirt / energy (was `hot`) |
| `spark` | `#9FD8E6` | `#257F96` | electricity, body, utility (was `cool`) |
| `lilac` | `#C2AEEA` | `#7E62C4` | LFO 1 (WOBBLE later) |
| `rose` | `#EE9A9A` | `#C5504F` | LFO 2, clip / warn, RESET armed |
| `mint` | `#A9DDB9` | `#2E7F4E` | ok, expert zone active |
| `candle` | `#F6DC8C` | `#9A7713` | SSSMASH! only |

- **Fill** = halos, ON fills, curves inside dark wells. **Line** = arcs, markers, borders and text on paper.

### Expert zone (knob ring)

| Token | Value | Use |
|---|---|---|
| `zoneTrack` | `#C7AF88` | Track part inside the expert zone (darker than `paperShade`) |
| `zoneMark` | `#7A6048` (= `inkMuted`) | Thin arc outside the ring, value **outside** the zone |
| `zoneActive` | `#2E7F4E` (= mint line) | Same arc while the value is **inside** the zone, pulsing |
| `zoneGlow` | `#A9DDB9` (= mint fill) | Its pulsing glow |
| `zoneOutside` | `#C5504F` (= rose line) | Value text when the value is outside the zone |

### Status

| Token | Value |
|---|---|
| `ok` | `#A9DDB9` (mint fill: version dot) |
| `warn`, `clip` | `#C5504F` (rose line) |

## 3. Typography

| Font | Use | License / where |
|---|---|---|
| **Limelight** (heavy art deco) | Plugin name only | SIL OFL · `resource/fonts/` |
| **Federo** (light art deco) | Card titles, tabs, knob + selector labels, buttons | SIL OFL · `resource/fonts/` |
| **Segoe UI** (built into Windows) | Values, pills, captions, tech names, quote | — |

| Role | Font | Size | Weight | Color | Case |
|---|---|---|---|---|---|
| Title (logo) | Limelight | 20 | Regular | `textOnBg` | UPPERCASE |
| Subtitle | Segoe | 11 | Regular | `textOnBgMuted` | Normal |
| Section (card title) | Federo | 13 | Regular | `ink` | UPPERCASE |
| Tab | Federo | 13 | Regular | `ink` active · `textOnBgMuted` inactive | UPPERCASE |
| Knob label M / S | Federo | 14 / 12 | Regular | `inkSoft` (hover `ink`) | UPPERCASE |
| Knob value M / S | Segoe | 15 / 13 | Bold | `ink` (outside zone: `zoneOutside`) | `+18.0 dB` |
| Tech name | Segoe | 10 | Regular | `inkMuted` | Normal |
| Selector label | Federo | 11 | Regular | `inkSoft` | UPPERCASE |
| Selector value | Segoe | 12 | Bold | `ink` | as option |
| Pill (compact selector, ON/OFF, version) | Segoe | 11 | Bold | `ink` / `textOnBg` | UPPERCASE |
| Button (toggles, RESET, "?") | Federo | 13 | Regular | `ink` / `inkSoft` | UPPERCASE |
| Caption | Segoe | 11 | Regular | `inkSoft` (paper) · `textOnBgMuted` (wells) | Normal |
| Quote (credits) | Segoe | 13 | Italic | `ink` | Normal, line height 20 |

- Fonts ship in the bundle: `Contents/Resources/Fonts/*.ttf` (CMake `smtg_target_add_plugin_resources`). Licenses:
  `Contents/Resources/Licenses/` (**not** in `Fonts/`: VSTGUI tries to load every file there as a font).
- ⚠️ **VSTGUI 4.15 bug**: the font loader gets the resource path without its trailing `\` → looks in `...\ResourcesFonts\`.
  Fix: `loadBundleFonts()` in `editor.cpp` sets the path once more before any view is built. Missing font → Segoe UI.
- Federo / Limelight have only a Regular weight: never ask for Bold (Windows would fake it).
- Units always with a space: `18.0 dB`, `100 %`.

## 4. Spacing & shape

| Token | Value |
|---|---|
| Grid unit | **8 px** (small details may use 4) |
| Window margin | 24 px |
| Gap between cards | 16 px (rows), 12 px (cards in one row) |
| Card padding | 16 px (section label at top-left, 16 px in) |
| Corner radius | **0** everywhere (no radius tokens exist) |
| Border width | 1 px (ON toggle: 1.5 px) |
| Halftone | See §6.13 (cards 14 %, toggles 10 % / 40 %) |
| Drop shadow, cards + toggles | offset **4 / 6 px**, `shadow` @ **45 %** + 1 px ring @ 15 % (`Theme::Shadow`) |
| Drop shadow, pills + knob bodies | offset **2 / 3 px**, same alpha |
| Diamond marker | 7 × 7 (`Size::marker`) |

## 5. Window layout (1008 × 864) — v0.11

```
  0 ┌────────────────────────────────────────────────────────────────────────────────┐
    │ ● HEAVY HARDSTYLE KICK  [ KICK | MOD | SANATORIUM SETTINGS ] [◆ PRESET ›] [↺ RESET] │ header 56
 56 ├────────────────────────────────────────────────────────────────────────────────┤
    │ (72 … 104: room for the INNER WORKINGS sub-tab bar, Part 3)                    │
120 │ tab content (Layout::top = 120), 584 high                                       │
    │ KICK tab                       │ MOD tab                   │ SANATORIUM tab     │
120 │ switches card (6 selectors) 72 │ ENVELOPES graph card 184  │ SSSMASH! card 400  │
208 │ PREVIEW card             152   │                           │                    │
320 │                                │ PUNCH│ SUB│ DENSITY   168 │                    │
376 │ SOUND card: 2 × 6 knobs  328   │                           │                    │
504 │                                │ LFO 1│ LFO 2│ TAIL·TRIG 200│                   │
536 │                                │                           │ HYSTERIA card 168  │
704 │                                                                                │
760 │ [SSSMASH!] [HYSTERIA]   bottom strip, ALL tabs                 (?) [● V0.11.0] │ 80
840 └────────────────────────────────────────────────────────────────────────────────┘ 864
```

- Window **1008 × 864** (CAPACITOR_SPEC §3.2). Content width **960** = 6 × 160 (KICK) = 10 × 96 (MOD).
- All tab rects are relative to `Layout::top` (120). The old v0.10 layout started at 72 → everything moved down 48.
- Header right: kick preset selector (compact, 176 × 24, x 696 … 872) + RESET (104 × 24), 8 px apart.
- Bottom strip: y 760 … 840. SSSMASH! **176 × 80**, HYSTERIA 80 × 80, 16 px apart. Right: "?" 24 × 24, 8 px left of the version pill.
- **Equal-column grids**: every knob / selector is centered on a column. Cards in one row span whole columns, 12 px gap (`Layout::cardSpan`).
- Card label strip = 28 px. Displays: caption strip 22 px on top, plot area below (8 px side / bottom padding).

### SANATORIUM tab

```
120 ┌ SSSMASH!  ·  OTT x3 + LIMITER ───────────────────────────────────────────────┐
156 │  OTT PRESET        OTT STAGE                                                  │ labels
172 │ [◆ Default ›]  [ OTT 1 | OTT 2 | OTT 3 ]      IN → OTT 1 → OTT 2 → OTT 3 → LIMITER │ pills 30
218 │  DEPTH   TIME   IN GAIN   OUT GAIN   UPWARD   DOWNWARD      (medium knobs)    │
370 │  THRESH L  THRESH M  THRESH H  GAIN L  GAIN M  GAIN H                         │
520 └───────────────────────────────────────────────────────────────────────────────┘
536 ┌ HYSTERIA  ·  2ND KICK ENGINE ──────┐
572 │  PRESET                              │ label
588 │ [◆ Type Beta ›]   SSSMASH! → ENGINE B → OUT │ pill 30
704 └──────────────────────────────────────┘
```

- Same 6-column grid as the KICK SOUND card. OTT controls = `spark`. Hysteria Preset = `pumpkin`.
- OTT STAGE = segmented switch 240 × 30, centered between columns 1 and 2. Only the chosen stage's 12 knobs are visible.
- Value text like the real OTT (`source/ottformat.h`). Layout tokens: `sanCtrlTop` 156, `sanPillTop` 172, `sanKnobTop` 218,
  `sanHystCtrlTop` 572, `sanHystPillTop` 588.

## 6. Components

### 6.1 Background + header

- Flat `bg` over the whole window. Header bottom: 1 px `wellEdge` line.
- Logo mark: `pumpkin` fill disc (22 px), 1.5 px pumpkin line ring, `bg` core, soft pumpkin halo.
- Title (Limelight) + subtitle on two lines, left. Version pill = a **well** (§6.4) with a mint dot + `textOnBg`.

### 6.2 Card (paper sheet)

1. Drop shadow behind (§4: 4 / 6 px, 45 % + 1 px ring 15 %).
2. Fill `paper`, 1 px `paperEdge`. Straight corners.
3. Section label top-left (Federo 13, `ink`).

### 6.3 Knob (main control)

```
          DRIVE            ← label (Federo, inkSoft)
        ╭───────╮          ← thin zone arc outside (mint when inside, pulsing)
      ╱  ╭───╮   ╲         ← ring: paperShade track + accent-line value arc + pastel halo
     │   │ ╲ │    │        ← body: paperHi disc, ink rim, ink pointer line, small drop shadow
      ╲  ╰───╯   ╱
        +18.0 dB           ← value (Segoe Bold, ink)
        Pre-Gain           ← tech name (Segoe 10, inkMuted)
```

| Part | Spec |
|---|---|
| Size | **Medium**: ring 80, arc radius 34, stroke 5, cell 140 × 138 · **Small**: ring 64, arc radius 27, stroke 4, cell 88 × 116 |
| Arc range | 270°, from 135° to 405° (screen angles, 0° = right). **Butt caps** (straight ends) |
| Track | `paperShade`; zone part `zoneTrack` |
| Value | Halo: accent **fill** @ 55 % (× 1.6 on hover), width = `glow1` (11 / 9). Arc: accent **line**, solid |
| Body | 62 % of ring. `paperHi`, 1 px rim `edge` (→ `ink` on hover), small drop shadow (2 / 3 px) |
| Pointer | `ink` line, 2.5 px, from 30 % to 80 % of the body radius |
| Expert zone | Thin arc outside the ring (M: 3 px, gap 2.5 · S: 2.5 px, gap 2). **Inside:** `zoneActive` (alpha 70 → 100 %) + `zoneGlow` 3× wider (alpha 35 → 85 %), pulse 1.6 s, all knobs in sync (one 25 fps timer). **Outside:** `zoneMark`, value text `zoneOutside`. No zone → no arc |
| Hover | label + rim → `ink`, halo × 1.6, fades in 150 ms |

Interaction (every knob): drag up / down (200 px = full range) · Shift = fine (10×) · double-click / Ctrl+click = default · wheel = small step.

### 6.4 Display (well)

- A **well** = `bgDeep` fill + 1 px `wellEdge`, straight corners (`Draw::well`). Sits inside a paper card.
- Grid: `grid` 1 px lines. Captions `textOnBgMuted`, PEAK `textOnBg`.
- Curves = accent **fills** (they glow on the dark): 2 px + glow (width + 6 @ 22 %). LFOs dashed 1.5 px.
- KICK preview: dry band `textOnBgMuted` @ 30 %, processed band pumpkin fill (95 % edges → 45 % center) + thin line.
  Dashed `textOnBgMuted` line = kick end.

### 6.5 Pill

- Straight rect, `paperHi`, 1 px `edge`, small drop shadow. Used for selectors, RESET, "?" and link rows.

### 6.6 Selector (switch)

- Label on top (Federo 11, `inkSoft`, UPPERCASE), pill below: height 30.
- Pill = §6.5. Hover: border = accent **line**.
- Left: **diamond** marker 7 px in accent line (`inkMuted` when disabled). Center: value (Segoe 12 Bold, `ink`). Right: `›` chevron (`inkMuted`, hover `ink`).
- Click right 70 % = next, left 30 % = previous (wraps). Wheel = step.
- **Compact variant** (no label, header preset selector): pill = whole view (176 × 24), value in Pill font, `spark`, names UPPERCASE.
- **Edited mark**: `TYPE ALPHA  •`. **One option only** (OTT preset): click = reload, chevron only while edited.

### 6.7 Tab bar / segmented switch

- A **well** (§6.4). Active segment (inset 3) = `paperHi` slip + accent-line underline 20 × 2. Text: active `ink`, inactive `textOnBgMuted`.
- Header tabs: 336 × 32 (80 · 80 · 176), `pumpkin` underline. Preview BPM toggle: 160 × 22, `pumpkin`. OTT STAGE: 240 × 30, `spark` (a parameter → full begin / perform / end edit).

### 6.8 Graph curve colors (`Theme::Curve`, all on the dark well)

| Curve | Color |
|---|---|
| Punch | `pumpkin` fill |
| Sub | `spark` fill |
| Density | `mint` fill |
| Tail | `paperShade` |
| LFO 1 | `lilac` fill (dashed) |
| LFO 2 | `rose` fill (dashed) |

Legend top-right: diamond marker + name (Federo 11, `textOnBgMuted`).

### 6.9 Reset button (header)

- Pill §6.5, 104 × 24. Circular-arrow icon + "RESET" (`inkSoft`, hover `ink` + `ink` border).
- Click 1 = **armed**: fill `rose` fill, border `rose` line, text "CONFIRM?" in `ink`. Disarms after 3 s.
- Click 2 = reset (CAPACITOR_SPEC §8.2): KICK + MOD = Default, 36 OTT knobs = OTT Default. SSSMASH! / HYSTERIA / Hysteria Preset stay.

### 6.13 Halftone texture

Two source PNGs from the user (black dots + alpha), shipped in the bundle (`Resources/Textures`, from `resource/textures/`):

| File | Size | Use |
|---|---|---|
| `halftone_big.png` | 600 × 600, one blob | Paper cards (tabs + credits) |
| `halftone_tile.png` | 300 × 300, tileable | Bottom toggles (SSSMASH!, HYSTERIA) |

| Where | How | Blend | Opacity |
|---|---|---|---|
| Paper card | One blob per card, size = 1.25 × short side (260 … 560), center = a corner moved in by 18 % of the size, clipped to the card. Corner by card order: bottom-right → top-right (mirrored) → bottom-left. **Never top-left** (card title) | Multiply, tint `inkSoft` | 14 % |
| Toggle OFF | Tile at 0.4 scale, pattern shifted by the button position (no two buttons alike) | Multiply, tint `inkSoft` on `paper` | 10 % |
| Toggle ON | Same tile | **Color Burn**, tint = accent **line** on accent **fill** ("burnt ink") | 40 % |

**Not** on: window bg + header (Multiply / Burn do nothing on near-black; the bg must stay flat for the Part 6
image mask), wells / displays, knobs, selectors, tabs, text (small or data parts → looks like dirt).

How (VSTGUI has no blend modes): the base under the texture is a known flat color, so `Halftone::bake` (`texture.cpp`)
writes the blend result into every pixel once (keeps the pixel's alpha): Multiply = `base × tint`, Color Burn =
`1 − (1 − base) / tint`. Drawn normally at opacity *o* = exactly a blend layer at opacity *o* on that base.
Colors come from `theme.h` at editor open → nothing to regenerate when a color changes. Tokens: `Theme::Texture`.

### 6.10 Accent per control

| Accent | Controls |
|---|---|
| `pumpkin` | Recipe, Dist type, Stages, Drive, Tok, Tone, Punch, Crunch, Punch env, Hysteria Preset, HYSTERIA toggle, header tabs, BPM toggle |
| `spark` | Root, Env style, Quality, Mud cut, Sub, Reso, Density, Width, Length, Output, Sub / Density env, Tail, Trigger, kick preset selector, SANATORIUM OTT controls |
| `lilac` | LFO 1 (target, rate, shape, depth, fade) |
| `rose` | LFO 2 · RESET armed · zone-outside text |
| `mint` | Expert zone active · version dot |
| `candle` | SSSMASH! toggle only |

### 6.11 Toggle buttons (bottom strip: SSSMASH!, HYSTERIA)

```
 ┌──────────────────┐ ┌────────┐
 │  ⚠   SSSMASH!    │ │HYSTERIA│   label: Federo 13
 │      OFF         │ │  OFF   │   state: Segoe 11 Bold
 └──────────────────┘ └────────┘▓  ← drop shadow 4 / 6
   176 × 80 (wide)      80 × 80, straight corners
```

| State | Look |
|---|---|
| Off | Paper card (§6.2). Border `paperEdge` (hover `inkSoft`). Label `inkSoft` (hover `ink`), state `inkMuted`. Icon: accent **line**, "!" hole `paper` |
| On | Fill = accent **fill**, 1.5 px accent **line** border, 3 glow rings (accent fill @ 15 / 30 / 45 %). Label + state `ink`. Icon `ink`, hole = accent fill |
| Accent | SSSMASH! = `candle` · HYSTERIA = `pumpkin` |

- Wide (w > 1.5 × h): icon left, text right. Square: stacked. Icon 28 px (SSSMASH! only): Tabler `alert-triangle` (MIT), redrawn as a path (`Draw::warningIcon`).
- The view has an 8 px invisible margin so glow + shadow are not cut.

### 6.12 Credits ("?" button + dialog)

```
 216,224 ┌ CREDITS ─────────────────────────────────────── × ┐
         │ (logo 32)  HEAVY HARDSTYLE KICK                    │ Limelight 20, ink
         │            Made by … · V0.11.0 · free & open-source │ Segoe 11, inkMuted
         │ [ [gh]  GITHUB    github.com/…                 ↗ ] │ link rows 40 high, pill §6.5
         │ [ [in]  LINKEDIN  linkedin.com/in/…            ↗ ] │ 8 px apart
         │ A NOTE ON AI                                       │ Federo 13, ink
         │ ▌ "Yes, I did use AI …"  (Quote, word-wrapped)     │ 3 px pumpkin line bar
         │ ▌ — HeavyOneDev                                    │
         │ ───────────────────────────────────────────────── │ paperShade
         │ Built with … · Fonts: Federo, Limelight (SIL OFL) … │ Segoe 10, inkMuted
         └────────────────────────────────────────────────────┘ 576 × 416
```

- **"?" button**: 24 × 24 square, `paperHi`, 1 px `edge` (hover `ink`), "?" `inkSoft` (hover `ink`).
- **Dialog** (`CreditsView`, top-most): `scrim` over the window + a paper card (§6.2), centered (`Layout::creditsCard`), padding 24.
- Link row hover: border + ↗ = `spark` line, icon / URL `ink`, hand cursor. Click = open in the browser (`openUrl`).
- Close: **×** (24 × 24, hover = `paperHi` square) or a click outside the card.
- Text + links live at the top of `source/ui/credits.cpp`. Icons: Tabler (MIT) → `lab/gen_icons.py` → `icons_data.h`.

## 7. Do / Don't

| ✅ Do | ❌ Don't |
|---|---|
| Use tokens from `theme.h` | Hard-code colors in a view |
| Straight corners (`Draw::fillRect`, `strokeRect`) | Round rects on cards, pills, buttons, tabs |
| Accent **line** for anything on paper, **fill** for glows and dark wells | Pastel lines / text on paper |
| Glow only on electric things (value arcs, ON toggles, display curves) | Glow on text, borders, static parts |
| Keep the window background flat | Gradients / textures behind the (future) Capacitor image |
| Halftone only on big paper areas + bottom toggles, low opacity | Halftone on knobs, text, displays, small pills |
| Keep every position on the 8 px grid | Random offsets |

## 8. Code map

| File | What |
|---|---|
| `source/ui/theme.h` | All tokens above (colors, accents, shadow, fonts, sizes, knob styles, layout grid) |
| `source/ui/drawing.h` | Shared helpers: `fillRect`, `strokeRect`, `dropShadow`, `card`, `well`, `diamond`, `logoMark`, icons, text |
| `source/ui/background.*` | Window background + header (`BackgroundView`), cards + small captions of a tab (`PanelView`) |
| `source/ui/knob.*` | Knob control (medium / small via `KnobStyle`) |
| `source/ui/selector.*` | Selector (+ compact header variant), tab bar / segmented switch, reset button, toggle |
| `source/ui/kickpreview.*` | KICK preview (runs the real engine) + MOD envelope graph |
| `source/ui/credits.*` | "?" button (`HelpButton`) + credits dialog (`CreditsView`) |
| `source/ui/openurl.*` | Open a link in the browser (Windows only) |
| `source/ui/texture.*` | Halftone textures: bake Multiply / Color Burn into the pixels, draw blob / tiled (§6.13) |
| `source/ui/icons_data.h` | **Generated** by `lab/gen_icons.py` from `docs/assets/icons/*.svg` |
| `source/ui/editor.*` | Builds the tabs, places views, links controls ↔ parameters, `loadBundleFonts()` |
| `resource/fonts/` | Federo + Limelight `.ttf` + their OFL licenses (copied into the bundle by CMake) |
| `resource/textures/` | Halftone PNGs (copies of `docs/assets/images/eletrocuted_man/halftone_texture_1.png` + `repeatable_halftone_texture.png`) |
