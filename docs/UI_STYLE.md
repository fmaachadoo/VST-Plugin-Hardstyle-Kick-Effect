# UI Style Guide — "Capacitor" theme

> The single source of truth for how the plugin looks. Since **v0.11.0** (replaces the old "Forge" dark theme).
> **v0.14.0:** cards are **dark burnt orange** (was light paper), text on cards is **cream**, window has a **radial vignette**,
> surfaces get slight gradients (§6.14). Token names kept their **role** (`paper` = card surface, `ink` = text on a card).
> Read this **before any UI work**. Do not search the web for styling — decide here.
> Code mirror: `source/ui/theme.h` (all colors, sizes, fonts). **Doc and theme.h must match.**
> Background + plan: [`CAPACITOR_SPEC.md`](CAPACITOR_SPEC.md) §7.

## 1. Mood

**Halloween pastels, Deadlock-inspired**, 1920s occult-paper feel. Inspired by — never copied from — the game.

| Idea | How |
|---|---|
| Dark-brown window | **Radial vignette** centered on the Capacitor image (`bgCenter` → `bg` → `bgEdge`). No texture |
| **Card** sheets | **Dark burnt orange** sheets with **cream** text and a **hard drop shadow** behind |
| Slight gradients | Almost invisible top-light gradients on cards, pills, buttons, wells and knob bodies (§6.14) |
| **Straight corners** | 0 px radius for cards, pills, buttons, selectors, tabs. Only knobs, dots and the logo are round |
| Electric = glow | Only "electric" things glow: knob value arcs (pastel halo), ON toggles, curves in the dark displays |
| Art deco | Display fonts (Limelight, Federo), diamond markers |
| Printed paper | Low-opacity **halftone** dots on cards and bottom toggles (§6.13) |

Rule: **color means something.** One accent per control (§6.10). Everything else is card + cream text.

## 2. Color tokens

### Base

| Token | Hex | Use |
|---|---|---|
| `bg` | `#160A05` | Window background, mid stop of the radial gradient (was `#1F0E07`) |
| `bgCenter` | `#221008` | Radial gradient center (= Capacitor image center) |
| `bgEdge` | `#0A0402` | Radial gradient at the window corners |
| `bgDeep` | `#0C0502` | **Wells**: displays, tab bars, version pill, OUTPUT visor |
| `paper` | `#542710` | Card fill (**dark burnt orange**), toggle OFF fill |
| `paperHi` | `#68331A` | Raised parts: knob body, selector / RESET / "?" pills, active tab, link rows |
| `paperShade` | `#2E150A` | Knob track, dividers on a card (darker than the card), Tail curve |
| `ink` | `#F6E7CC` | Text + primary lines on a card (cream, 11 : 1) |
| `inkSoft` | `#E2C6A0` | Knob + selector labels, captions on a card |
| `inkMuted` | `#B8977A` | Tech names, hints (≈ 5 : 1 on a card) |
| `inkOnFill` | `#1F0E07` | Text / icon on a **pastel accent fill** (SSSMASH! on, RESET armed) |
| `textOnBg` | `#EFE2C8` | Text on `bg` / in wells (title, version, PEAK) |
| `textOnBgMuted` | `#A08A70` | Muted text on `bg` / in wells (subtitle, inactive tabs, display captions) |
| `shadow` | `#000000` | Drop shadows (alpha in §4) |
| `halftoneTint` | `#0C0502` | Halftone dots on cards / toggles (Multiply → darker dots) |
| `edge` | ink @ 25 % | 1 px border of pills / buttons |
| `paperEdge` | pumpkin fill @ 18 % | 1 px card border (warm rim) |
| `wellEdge` | cream @ 15 % | 1 px well border, header bottom line |
| `grid` | cream @ 8 % | Display grid lines |
| `scrim` | `bgEdge` @ 84 % | Dims the window behind the credits dialog |

### Accents (pastel **fill** + brighter **line**)

Every accent has two colors. Since v0.14 (dark cards) the **line** is a bright mid tone with **≥ 4 : 1** on `paperHi`.

| Accent | Fill | Line | Meaning |
|---|---|---|---|
| `pumpkin` | `#F4A872` | `#F59A5C` | dirt / energy, AGGRO |
| `spark` | `#9FD8E6` | `#62C6DE` | electricity, body, utility |
| `lilac` | `#C2AEEA` | `#AE95EE` | LFO 1 · WOBBLE |
| `rose` | `#EE9A9A` | `#F07A78` | LFO 2, clip / warn, RESET armed |
| `mint` | `#A9DDB9` | `#6BCF91` | ok, expert zone active |
| `candle` | `#F6DC8C` | `#EBC555` | SSSMASH! only |

- **Fill** = halos, ON fills, curves inside dark wells. **Line** = arcs, markers, borders and text on a card.

### Expert zone (knob ring)

| Token | Value | Use |
|---|---|---|
| `zoneTrack` | `#7A4628` | Track part inside the expert zone (lighter than `paperShade`) |
| `zoneMark` | `#B8977A` (= `inkMuted`) | Thin arc outside the ring, value **outside** the zone |
| `zoneActive` | `#6BCF91` (= mint line) | Same arc while the value is **inside** the zone, pulsing |
| `zoneGlow` | `#A9DDB9` (= mint fill) | Its pulsing glow |
| `zoneOutside` | `#F07A78` (= rose line) | Value text when the value is outside the zone |

### Status

| Token | Value |
|---|---|
| `ok` | `#A9DDB9` (mint fill: version dot) |
| `warn`, `clip` | `#F07A78` (rose line) |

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

## 5. Window layout (1008 × 864) — v0.12

Two header tabs: **CAPACITOR** (default, macro page) and **INNER WORKINGS** (sub-tabs KICK · MOD · SANATORIUM SETTINGS).

```
  0 ┌────────────────────────────────────────────────────────────────────────────────┐
    │ ● HEAVY HARDSTYLE KICK   [ CAPACITOR | INNER WORKINGS ]  [◆ PRESET ›] [↺ RESET] │ header 56
 56 ├────────────────────────────────────────────────────────────────────────────────┤
 72 │              [ KICK | MOD | SANATORIUM SETTINGS ]  ← INNER WORKINGS only, 32   │
120 │ sub-tab content (Layout::top = 120), 584 high                                   │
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
- Header tabs **304 × 32** (128 · 176), centered (x 352 … 656). Sub-tab bar **336 × 32** (80 · 80 · 176), centered, y 72 … 104 (`Layout::subTabs`).
- All INNER WORKINGS rects are relative to `Layout::top` (120). The old v0.10 layout started at 72 → everything moved down 48.
- Header right: kick preset selector (compact, 176 × 24, x 696 … 872) + RESET (104 × 24), 8 px apart.
- Bottom strip: y 760 … 840. SSSMASH! **176 × 80**, HYSTERIA 80 × 80, 16 px apart. Right: "?" 24 × 24, 8 px left of the version pill.
- **Equal-column grids**: every knob / selector is centered on a column. Cards in one row span whole columns, 12 px gap (`Layout::cardSpan`).
- Card label strip = 28 px. Displays: caption strip 22 px on top, plot area below (8 px side / bottom padding).

### CAPACITOR tab (CAPACITOR_SPEC §3.3)

```
 72 ┌ switches card: RECIPE · DIST TYPE · STAGES · ROOT · ENV STYLE · QUALITY (same as KICK) ┐
144 └─────────────────────────────────────────────────────────────────────────────────────┘
160 ┌ card ┐ ┌VU┐ ┌──────────── image slot 480 × 480 ────────────┐ ┌VU┐ ┌ card ┐
    │AGGRO │ │  │ │  (directly on bg, no card: fade mask, Part 6) │ │  │ │ BODY │
    │TOK   │ │L │ │                                               │ │R │ │LENGTH│
    │TONE  │ │  │ │                                               │ │  │ │WOBBLE│ + [SINE|SAW UP]
640 └──────┘ └──┘ └───────────────────────────────────────────────┘ └──┘ └──────┘
656            ┌ OUTPUT card 320 × 88: (dial + ticks)  OUTPUT / [ +0.0 dB ] / VOLTAGE APPLIED ┐
744            └──────────────────────────────────────────────────────────┘
```

| Zone | x | Size | Token |
|---|---|---|---|
| Knob cards (paper, no title) | 24 · 824 | 160 × 480 | `capLeftCard`, `capRightCard` |
| VU meters | 200 · 760 | 48 × 480 | `capVuL`, `capVuR` → `VuMeterView` (§6.15) |
| Image slot | 264 | 480 × 480 | `capImage` (1 px `wellEdge` outline until Part 6) |
| OUTPUT card | 344 | 320 × 88 | `capOutput`: dial (`kKnobDial`, cell 72 with regulator ticks, no text) + "OUTPUT" / visor 184 × 32 / "VOLTAGE APPLIED" (§6.16) |

- Knob rows: 3 × 160 px per card, medium cell centered (`Layout::capKnobCell`). Left `pumpkin` (character), right `spark` + WOBBLE `lilac`.
- **Macro knobs** AGGRO / BODY / WOBBLE (Part 4): medium knob, **no expert ring**, tech line = the children ("Drive · Punch · Crunch").
- **WOBBLE label** = `WOBBLE · <LFO 1 target>`. Target Off → **muted look** (`KnobView::setMuted`): value arc = plain `inkMuted` line (no glow), label + value `inkMuted`, pointer kept, still turnable.
- **Ghost knob** (mouse disabled, `KnobView`): track + body only, no value arc / pointer, `inkMuted` text. Not used right now.
- **TONE** knob = expert range only (500 … 1000 Hz): full ring = zone. Value outside (set on INNER WORKINGS) → knob at its end, zone arc muted, text `zoneOutside` (`KnobView::setOutside`).
- **Shape switch** (WOBBLE cell): segmented switch 140 × 22, `lilac`, replaces the tech line. Triangle / Saw Down → nothing lit (`TabBar::setLit`).
- **Visor** (`VisorView`): §6.16.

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

- Radial gradient over the whole window, centered on the **Capacitor image** (`Layout::capImage` center):
  `bgCenter` (0) → `bg` (45 %) → `bgEdge` (100 % = distance to the farthest corner × `Grad::bgRadius`).
  Radial around the image center → the Part 6 fade mask (also radial) can be baked to match it.
- Header bottom: 1 px `wellEdge` line.
- Logo mark: `pumpkin` fill disc (22 px), 1.5 px pumpkin line ring, `bg` core, soft pumpkin halo.
- Title (Limelight) + subtitle on two lines, left. Version pill = a **well** (§6.4) with a mint dot + `textOnBg`.

### 6.2 Card (dark orange sheet)

1. Drop shadow behind (§4: 4 / 6 px, 45 % + 1 px ring 15 %).
2. Fill `paper` with a slight top-light gradient (`Grad::card`, §6.14), 1 px `paperEdge`. Straight corners.
3. Section label top-left (Federo 13, `ink`).

### 6.3 Knob (main control)

```
          DRIVE            ← label (Federo, inkSoft)
        ╭───────╮          ← thin zone arc outside (mint when inside, pulsing)
      ╱  ╭───╮   ╲         ← ring: paperShade track + accent-line value arc + pastel halo
     │   │ ╲ │    │        ← body: paperHi disc (radial light), edge rim, cream pointer line, small drop shadow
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
| Body | 62 % of ring. `paperHi` with a **radial** highlight from the top-left (`Grad::knobHi` / `knobLo`), 1 px rim `edge` (→ `ink` on hover), small drop shadow (2 / 3 px) |
| Pointer | `ink` line, 2.5 px, from 30 % to 80 % of the body radius |
| Expert zone | Thin arc outside the ring (M: 3 px, gap 2.5 · S: 2.5 px, gap 2). **Inside:** `zoneActive` (alpha 70 → 100 %) + `zoneGlow` 3× wider (alpha 35 → 85 %), pulse 1.6 s, all knobs in sync (one 25 fps timer). **Outside:** `zoneMark`, value text `zoneOutside`. No zone → no arc |
| Hover | label + rim → `ink`, halo × 1.6, fades in 150 ms |

Interaction (every knob): drag up / down (200 px = full range) · Shift = fine (10×) · double-click / Ctrl+click = default · wheel = small step.

### 6.4 Display (well)

- A **well** = `bgDeep` fill (recessed gradient: top darker, `Grad::well`) + 1 px `wellEdge`, straight corners (`Draw::well`). Sits inside a card.
- Grid: `grid` 1 px lines. Captions `textOnBgMuted`, PEAK `textOnBg`.
- Curves = accent **fills** (they glow on the dark): 2 px + glow (width + 6 @ 22 %). LFOs dashed 1.5 px.
- KICK preview: dry band `textOnBgMuted` @ 30 %, processed band pumpkin fill (95 % edges → 45 % center) + thin line.
  Dashed `textOnBgMuted` line = kick end.

### 6.5 Pill

- Straight rect, `paperHi` with a top-light gradient (`Draw::raised`, `Grad::raised`), 1 px `edge`, small drop shadow. Used for selectors, RESET, "?" and link rows.

### 6.6 Selector (switch)

- Label on top (Federo 11, `inkSoft`, UPPERCASE), pill below: height 30.
- Pill = §6.5. Hover: border = accent **line**.
- Left: **diamond** marker 7 px in accent line (`inkMuted` when disabled). Center: value (Segoe 12 Bold, `ink`). Right: `›` chevron (`inkMuted`, hover `ink`).
- Click right 70 % = next, left 30 % = previous (wraps). Wheel = step.
- **Compact variant** (no label, header preset selector): pill = whole view (176 × 24), value in Pill font, `spark`, names UPPERCASE.
- **Edited mark**: `TYPE ALPHA  •`. **One option only** (OTT preset): click = reload, chevron only while edited.

### 6.7 Tab bar / segmented switch

- A **well** (§6.4). Active segment (inset 3) = `paperHi` slip + accent-line underline 20 × 2. Text: active `ink`, inactive `textOnBgMuted`.
- Header tabs: 304 × 32 (128 · 176), sub-tabs 336 × 32 (80 · 80 · 176), `pumpkin` underline. Preview BPM toggle: 160 × 22, `pumpkin`. OTT STAGE: 240 × 30, `spark` (a parameter → full begin / perform / end edit). CAPACITOR Shape: 140 × 22, `lilac` (a parameter, can show **nothing lit**).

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
| Paper card | One blob per card, size = 1.25 × short side (260 … 560), center = a corner moved in by 18 % of the size, clipped to the card. Corner by card order: bottom-right → top-right (mirrored) → bottom-left. **Never top-left** (card title) | Multiply, tint `halftoneTint` | 30 % |
| Toggle OFF | Tile at 0.4 scale, pattern shifted by the button position (no two buttons alike) | Multiply, tint `halftoneTint` on `paper` | 22 % |
| Toggle ON | Same tile | **Color Burn**, tint = accent **line** on accent **fill** ("burnt ink") | 40 % |

**Not** on: window bg + header (Multiply / Burn do nothing on near-black; the image mask must match the bg), wells / displays, knobs, selectors, tabs, text (small or data parts → looks like dirt).

How (VSTGUI has no blend modes): the base under the texture is a known flat color, so `Halftone::bake` (`texture.cpp`)
writes the blend result into every pixel once (keeps the pixel's alpha): Multiply = `base × tint`, Color Burn =
`1 − (1 − base) / tint`. Drawn normally at opacity *o* = exactly a blend layer at opacity *o* on that base.
Colors come from `theme.h` at editor open → nothing to regenerate when a color changes. Tokens: `Theme::Texture`.

### 6.10 Accent per control

| Accent | Controls |
|---|---|
| `pumpkin` | Recipe, Dist type, Stages, Drive, Tok, Tone, Punch, Crunch, Punch env, Hysteria Preset, HYSTERIA toggle, header tabs, BPM toggle |
| `spark` | Root, Env style, Quality, Mud cut, Sub, Reso, Density, Width, Length, Output, Sub / Density env, Tail, Trigger, kick preset selector, SANATORIUM OTT controls |
| `lilac` | LFO 1 (target, rate, shape, depth, fade) · WOBBLE + Shape switch (CAPACITOR) |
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
| Off | Card (§6.2, `Grad::raised`). Border `paperEdge` (hover `inkSoft`). Label `inkSoft` (hover `ink`), state `inkMuted`. Icon: accent **line**, "!" hole `paper` |
| On | Fill = accent **fill**, 1.5 px accent **line** border, 3 glow rings (accent fill @ 15 / 30 / 45 %). Label + state `inkOnFill`. Icon `inkOnFill`, hole = accent fill |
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

### 6.14 Slight gradients (v0.14)

Goal: surfaces feel less flat. Must be **almost invisible**. Strengths in `Theme::Grad` (0 = flat):

| Surface | Helper | Gradient | Strength |
|---|---|---|---|
| Window | `BackgroundView::draw` | radial, `bgCenter` → `bg` → `bgEdge` (image center) | colors |
| Card, toggle OFF | `Draw::surface` | top `lighten (c, s)` → bottom `darken (c, s)` | `card` 0.05 |
| Pill, selector, RESET, "?", active tab, toggle ON | `Draw::raised` | same, base `paperHi` (or accent fill) | `raised` 0.07 |
| Well (displays, tab bars, VU) | `Draw::well` | top `darken` → bottom `lighten × 0.5` (recessed) | `well` 0.06 |
| Knob body | `Draw::knobBody` | radial, light top-left → darker rim | `knobHi` 0.16 · `knobLo` 0.22 |

### 6.15 VU meter (CAPACITOR, `VuMeterView`, v0.14)

```
 ┌──────┐  bezel = card (paper + Grad::card, drop shadow)
 │  ●   │  peak lamp (bead 10, lampOff / lampOn + rose glow), top 28 px
 │┌────┐│
 ││ +3▐││  red band (redZone) from 0 VU to +3, red numbers / ticks
 ││  0─││  ticks on the right: major 9 px (labeled), minor 6 px
 ││ ━━━━││  ← pointer: faceInk bar 2.5 px + soft shadow, across the face
 ││  3─││  numbers: VuScale (Segoe 9 Bold), no minus sign (old VU style)
 ││ 10─││
 ││ VU ││  "VU" between -20 and -10
 ││ 20─││
 │└────┘│  face: backlit amber, 3-stop gradient faceEnd → faceMid → faceEnd, glass gloss on the top third
 │  L   │  channel label (KnobLabelS, inkSoft), bottom 28 px
 └──────┘  48 × 480
```

| Item | Value |
|---|---|
| Scale | −20 … +3 VU, **linear in amplitude** (`Dsp::Meter::scalePos`): 0 VU at 69 %. Ends `scalePad` 16 px inside the face |
| Rest | Below −20 VU the needle rests `restDrop` 9 px under the −20 tick |
| Refresh | Editor timer `Vu::frameMs` 33 ms. No report for `staleMs` 250 ms → needle falls with the VU ballistics |
| Peak lamp | On when a report's peak ≥ −0.5 dBFS, held `kPeakHoldS` 100 ms |
| Tokens | `Theme::Vu` (look). Ballistics + calibration: `source/dsp/meter.h` (mirror of `lab/kicklab/meter.py`) |

### 6.16 OUTPUT regulator dial + visor (CAPACITOR, v0.14)

- **Dial** = Output knob, `kKnobDial` (ring 72, arc radius 24). `KnobView::setTicks`: ticks at −24, −18, −12, −6, 0, +6 dB
  (`Regulator::ticksDb`), `tickGap` 3 outside the arc, length 4 (`inkMuted`, 1.25 px), **0 dB = major** (7 px, `ink`, 2 px).
- **Visor** (`VisorView`) = a well (§6.4) + pastel glow (accent fill radial, `visorGlowAlpha` 20 %) + dark scanlines every 3 px
  (`scanlineAlpha` 18 %) + value (KnobValueM, `spark` fill) + glass reflection on the top half (`glassAlpha` 6 %).
- Captions (SelectorLabel, `inkSoft`): "OUTPUT" above, "VOLTAGE APPLIED" below.

### 6.17 Capacitor image (CAPACITOR, `CapacitorView`, v0.15)

Spec + mapping: `CAPACITOR_SPEC.md` §5. Numbers: `Theme::Capacitor` (read by `lab/kicklab/capimage.py` too).

| Part | Look |
|---|---|
| Layers | body → skeleton → rays (mirror-tiled, endless) → baked fade mask , 600 px art drawn at 480 × 480. **Glow** = separate `GlowView` over the whole window (all tabs): radial warm light, 1200 × 1000 ellipse on the image center, opacity = real-time output level (VU) × 60 % |
| Placement | **Directly on the window background** (no card, no texture): the mask is baked in the bg gradient colors |
| Mask | clear to 55 % of the half-size, smoothstep to 100 % at the border, corners = bg |
| Colors | body + skeleton: hue (TONE); body: saturation + contrast (BODY). Rays: always their own color |
| Motion | rays flicker (WOBBLE = LFO 1), ~30 fps, only while the CAPACITOR tab is visible |

- Changed a bg color, the gradient or `maskClear` → run `lab/gen_capacitor_mask.py` (else a visible ring).
- Tune the mapping → `lab/capacitor_preview.py` (contact sheet) → `lab/test_capacitor_image.py` (plugin = preview).

## 7. Do / Don't

| ✅ Do | ❌ Don't |
|---|---|
| Use tokens from `theme.h` | Hard-code colors in a view |
| Straight corners (`Draw::fillRect`, `strokeRect`) | Round rects on cards, pills, buttons, tabs |
| Accent **line** for anything on a card, **fill** for glows, ON fills and dark wells | `ink` (cream) on a pastel fill → use `inkOnFill` |
| Glow only on electric things (value arcs, ON toggles, display curves) | Glow on text, borders, static parts |
| Gradients only slight (§6.14), radial bg centered on the image | Strong gradients, textures behind the Capacitor image |
| Halftone only on big paper areas + bottom toggles, low opacity | Halftone on knobs, text, displays, small pills |
| Keep every position on the 8 px grid | Random offsets |

## 8. Code map

| File | What |
|---|---|
| `source/ui/theme.h` | All tokens above (colors, accents, shadow, fonts, sizes, knob styles, layout grid) |
| `source/ui/drawing.h` | Shared helpers: `fillRect`, `fillVertical`, `surface`, `raised`, `knobBody`, `strokeRect`, `dropShadow`, `card`, `well`, `diamond`, `logoMark`, icons, text |
| `source/ui/background.*` | Window background (radial) + header (`BackgroundView`), cards + small captions of a tab (`PanelView`), empty slots (`SlotView`), OUTPUT visor (`VisorView`) |
| `source/ui/capview.*`, `capimage.h` | Capacitor image (`CapacitorView`, §6.17): layers, recolor, mirror-tiled rays, flicker. `capimage.h` = math mirror of `lab/kicklab/capimage.py` |
| `source/ui/vumeter.*` | Edgewise VU meter (`VuMeterView`, §6.15); fed by `Editor::updateMeters` |
| `source/ui/knob.*` | Knob control (medium / small via `KnobStyle`) |
| `source/ui/selector.*` | Selector (+ compact header variant), tab bar / segmented switch, reset button, toggle |
| `source/ui/kickpreview.*` | KICK preview (runs the real engine) + MOD envelope graph |
| `source/ui/credits.*` | "?" button (`HelpButton`) + credits dialog (`CreditsView`) |
| `source/ui/openurl.*` | Open a link in the browser (Windows only) |
| `source/ui/texture.*` | Halftone textures: bake Multiply / Color Burn into the pixels, draw blob / tiled (§6.13) |
| `source/ui/icons_data.h` | **Generated** by `lab/gen_icons.py` from `docs/assets/icons/*.svg` |
| `source/ui/editor.*` | Builds the tabs, places views, links controls ↔ parameters (`controls` = INNER WORKINGS, `mirrors` = CAPACITOR views of the same params, with their own knob mapping), `loadBundleFonts()` |
| `resource/fonts/` | Federo + Limelight `.ttf` + their OFL licenses (copied into the bundle by CMake) |
| `resource/capacitor/` | Capacitor art (copies of `docs/assets/images/eletrocuted_man/*`, spec names) + baked `capacitor_mask.png` — all written by `lab/gen_capacitor_mask.py` |
| `resource/textures/` | Halftone PNGs (copies of `docs/assets/images/eletrocuted_man/halftone_texture_1.png` + `repeatable_halftone_texture.png`) |
