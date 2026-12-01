#pragma once
// "Capacitor" theme — code mirror of docs/UI_STYLE.md.
// Change the look HERE. Views must not hard-code colors, fonts or sizes.

#include "vstgui/lib/ccolor.h"
#include "vstgui/lib/cfont.h"
#include "vstgui/lib/crect.h"

#include <algorithm>

namespace UptempoKick::Theme {

using VSTGUI::CColor;
using VSTGUI::CCoord;
using VSTGUI::CRect;

// ---- Colors (UI_STYLE.md §2) ------------------------------------------------------------
inline CColor rgb (uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) { return CColor (r, g, b, a); }

inline CColor withAlpha (CColor c, double alpha)
{
	c.alpha = static_cast<uint8_t> (std::clamp (alpha, 0.0, 1.0) * 255.0 + 0.5);
	return c;
}

inline CColor lerp (const CColor& a, const CColor& b, double t)
{
	auto mix = [t] (uint8_t x, uint8_t y) { return static_cast<uint8_t> (x + (y - x) * t + 0.5); };
	return CColor (mix (a.red, b.red), mix (a.green, b.green), mix (a.blue, b.blue), mix (a.alpha, b.alpha));
}

inline CColor lighten (const CColor& c, double t) { return lerp (c, CColor (255, 255, 255, c.alpha), t); }
inline CColor darken (const CColor& c, double t) { return lerp (c, CColor (0, 0, 0, c.alpha), t); }

namespace Color {
	// v0.14: dark window (radial vignette), light cream "ink" on the cards.
	// v0.16: cards = warm GUNMETAL (the old burnt orange at 15 % saturation), no borders on cards / panels.
	// Token names keep their role: paper = card surface, ink = text / lines on a card.
	inline const CColor bg = rgb (0x16, 0x0A, 0x05);         // window background (mid tone of the radial gradient)
	inline const CColor bgCenter = rgb (0x22, 0x10, 0x08);   // radial gradient: center (= Capacitor image center)
	inline const CColor bgEdge = rgb (0x0A, 0x04, 0x02);     // radial gradient: window corners
	inline const CColor bgDeep = rgb (0x0C, 0x05, 0x02);     // wells: displays, tab bars, version pill
	inline const CColor paper = rgb (0x37, 0x30, 0x2D);      // card fill (warm gunmetal)
	inline const CColor paperHi = rgb (0x47, 0x3F, 0x3B);    // raised parts on a card: knob body, pills, active tab
	inline const CColor paperShade = rgb (0x1F, 0x1B, 0x19); // knob track, dividers on a card (darker than the card)
	inline const CColor ink = rgb (0xF6, 0xE7, 0xCC);        // text + lines on a card (cream, 11:1)
	inline const CColor inkSoft = rgb (0xE2, 0xC6, 0xA0);    // knob + selector labels (8:1)
	inline const CColor inkMuted = rgb (0xB8, 0x97, 0x7A);   // tech names, hints (5:1)
	inline const CColor inkOnFill = rgb (0x1F, 0x0E, 0x07);  // text on pastel accent fills (SSSMASH! on, RESET armed)
	inline const CColor textOnBg = rgb (0xEF, 0xE2, 0xC8);   // text directly on bg / in wells
	inline const CColor textOnBgMuted = rgb (0xA0, 0x8A, 0x70); // muted text on bg / in wells
	inline const CColor shadow = rgb (0x00, 0x00, 0x00);     // drop shadows (alpha: Shadow::alpha)
	inline const CColor halftoneTint = rgb (0x0C, 0x05, 0x02); // halftone dots on cards (Multiply = darker dots)

	inline const CColor edge = rgb (0xF6, 0xE7, 0xCC, 64);      // 1 px border of pills / buttons on a card (ink @ 25 %)
	inline const CColor wellEdge = rgb (0xEF, 0xE2, 0xC8, 38);  // header bottom divider (cream @ 15 %). v0.16: no border on wells / cards
	inline const CColor grid = rgb (0xEF, 0xE2, 0xC8, 20);      // display grid lines (cream @ 8 %)

	// Expert zone on the knob ring (UI_STYLE.md §6.3)
	inline const CColor zoneTrack = rgb (0x57, 0x4F, 0x4B);   // track part inside the zone (lighter than paperShade)
	inline const CColor zoneMark = rgb (0xB8, 0x97, 0x7A);    // thin outer arc, value outside (= inkMuted)
	inline const CColor zoneOutside = rgb (0xF0, 0x7A, 0x78); // value text outside the zone (= rose line)
	inline const CColor zoneActive = rgb (0x3E, 0xE0, 0x8A);  // zone arc while the value is inside (= mint line), pulses
	inline const CColor zoneGlow = rgb (0x00, 0xD4, 0x6A);    // its pulsing glow (= mint neon)

	inline const CColor ok = rgb (0x8C, 0xF0, 0xB4);   // mint fill: version dot
	inline const CColor warn = rgb (0xFF, 0x5C, 0x70); // rose line
	inline const CColor clip = rgb (0xFF, 0x5C, 0x70); // rose line

	inline const CColor scrim = rgb (0x0A, 0x04, 0x02, 214); // dims the window behind the credits dialog (@ 84 %)
	inline const CColor glowCore = rgb (0xFF, 0xB0, 0x5A);   // output glow: center (baked, gen_capacitor_mask.py). v0.16: saturated (ADD blend)
	inline const CColor glowEdge = rgb (0xFF, 0x50, 0x0A);   // output glow: outer ring (deep orange)
} // namespace Color

// Accent (UI_STYLE.md §2). v0.16: NEON. A lit tube = hot pale `core` in the middle -> saturated `neon` at the edges.
struct Accent
{
	CColor fill; // light tint: ON fills, curves in dark wells
	CColor line; // strong mid tone: arcs, markers, borders + text on the cards
	CColor neon; // fully saturated: the outer glow / halo of a lit tube
	CColor core; // hot, almost white: the thin bright center line of a lit tube
};

namespace Accents {
	//                       fill                        line                        neon                        core
	inline const Accent pumpkin {rgb (0xFF, 0xAA, 0x66), rgb (0xFF, 0x8A, 0x3D), rgb (0xFF, 0x62, 0x0A), rgb (0xFF, 0xE8, 0xCC)}; // dirt / energy, AGGRO
	inline const Accent spark {rgb (0x8F, 0xE4, 0xFF), rgb (0x3C, 0xCB, 0xFF), rgb (0x00, 0xA8, 0xFF), rgb (0xDD, 0xF7, 0xFF)};   // electricity, BODY, utility
	inline const Accent lilac {rgb (0xC9, 0xA8, 0xFF), rgb (0xA9, 0x7C, 0xFF), rgb (0x86, 0x45, 0xFF), rgb (0xEE, 0xE2, 0xFF)};   // LFO 1, WOBBLE
	inline const Accent rose {rgb (0xFF, 0x9A, 0xA6), rgb (0xFF, 0x5C, 0x70), rgb (0xFF, 0x24, 0x48), rgb (0xFF, 0xE0, 0xE4)};    // LFO 2, clip, warn, RESET armed
	inline const Accent mint {rgb (0x8C, 0xF0, 0xB4), rgb (0x3E, 0xE0, 0x8A), rgb (0x00, 0xD4, 0x6A), rgb (0xDB, 0xFF, 0xEA)};    // ok, expert zone active
	inline const Accent candle {rgb (0xFF, 0xE2, 0x7A), rgb (0xFF, 0xCF, 0x33), rgb (0xFF, 0xB0, 0x00), rgb (0xFF, 0xF6, 0xD6)};  // SSSMASH! only
} // namespace Accents

// Nixie tube look (UI_STYLE.md §6.18, v0.16): orange neon glow behind dark glass. VU meters, OUTPUT visor.
namespace Nixie {
	inline const CColor glow = rgb (0xFF, 0x55, 0x00);   // saturated outer glow
	inline const CColor tube = rgb (0xFF, 0x7A, 0x1A);   // lit column / digit body
	inline const CColor core = rgb (0xFF, 0xD8, 0xA0);   // hot center line / digit core
	inline const CColor hot = rgb (0xFF, 0x30, 0x14);    // above 0 VU + peak lamp (red-orange)
	inline const CColor ghost = rgb (0x5A, 0x24, 0x0C);  // unlit cathode wire / dim digits ("off but visible")
	inline const CColor glass = rgb (0x0B, 0x07, 0x05);  // dark tube glass behind the glow
	inline constexpr double glowAlpha = 0.32;            // wide halo around a lit column / digit
	inline constexpr double meshAlpha = 0.35;            // dark anode mesh lines over the lit column
	inline constexpr CCoord meshStep = 3;
	inline constexpr double glassAlpha = 0.10;           // vertical glass reflection on the tube
	inline constexpr double ghostTextAlpha = 0.55;       // unlit scale numbers
} // namespace Nixie

// Curve colors in the dark display wells (UI_STYLE.md §6.8): pastel fills glow on bgDeep.
namespace Curve {
	inline const CColor punch = Accents::pumpkin.fill;
	inline const CColor sub = Accents::spark.fill;
	inline const CColor density = Accents::mint.fill;
	inline const CColor tail = Color::paperShade;
	inline const CColor lfo1 = Accents::lilac.fill;
	inline const CColor lfo2 = Accents::rose.fill;
} // namespace Curve

// Drop shadow behind cards and buttons (UI_STYLE.md §6.2): hard offset, a little blur.
namespace Shadow {
	inline constexpr CCoord dx = 4, dy = 6;       // cards, toggles
	inline constexpr CCoord smallDx = 2, smallDy = 3; // pills, knob bodies
	inline constexpr double alpha = 0.45;         // core
	inline constexpr double blurAlpha = 0.15;     // 1 px soft ring around the core
} // namespace Shadow

// VU meters on the CAPACITOR page (UI_STYLE.md §6.15, CAPACITOR_SPEC §6.1). Ballistics + calibration live in
// source/dsp/meter.h (mirror of lab/kicklab/meter.py); this is only the look.
namespace Vu {
	// v0.16: Nixie BARGRAPH tube (like an IN-13): a dark glass tube, an orange neon column rises from the
	// bottom. Colors = Theme::Nixie. Scale numbers light up (nixie digits) once the column reaches them.
	inline constexpr CCoord lampArea = 28;   // top part of the meter: peak lamp (neon bulb)
	inline constexpr CCoord lampW = 10, lampH = 10; // neon indicator bulb (round glass bead)
	inline constexpr CCoord labelArea = 28;  // bottom part: "L" / "R"
	inline constexpr CCoord faceInset = 5;   // dark glass face inside the bezel (left / right)
	inline constexpr CCoord scalePad = 16;   // scale ends inside the face (top / bottom)
	inline constexpr CCoord tubeX = 3, tubeWidth = 12;   // tube inside the face (from the face left)
	inline constexpr CCoord columnWidth = 6, coreWidth = 2, glowWidth = 20; // lit column: body / hot core / halo
	inline constexpr CCoord wireWidth = 1.5; // unlit cathode wire (ghost) along the whole tube
	inline constexpr CCoord tickGap = 3, tickMajor = 6, tickMinor = 3;
	inline constexpr uint32_t frameMs = 33;  // UI refresh (~30 fps, = report rate)
	inline constexpr uint32_t staleMs = 250; // no report for this long (transport off, FL smart-disable) -> column falls
	// Scale marks (VU dB). Labeled ones get a number.
	inline constexpr double marks[] = {-20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3, 4, 5, 6};
	inline constexpr double labeled[] = {-20, -10, -7, -5, -3, 0, 3, 6};
} // namespace Vu

// OUTPUT "voltage regulator" dial ticks + visor (UI_STYLE.md §6.16, CAPACITOR_SPEC §6.2).
namespace Regulator {
	inline constexpr double ticksDb[] = {-24, -18, -12, -6, 0, 6}; // 0 dB = major tick
	inline constexpr CCoord tickGap = 3, tickLen = 4, tickLenMajor = 7;
	inline constexpr double visorGlowAlpha = 0.22; // nixie glow behind the value
	inline constexpr double scanlineAlpha = 0.18;  // dark scanlines every `scanlineStep` px
	inline constexpr CCoord scanlineStep = 3;
	inline constexpr double glassAlpha = 0.06;     // top-half reflection
} // namespace Regulator

// Slight, almost invisible gradients (UI_STYLE.md §6.14): surfaces are lit from the top.
// Each value = how far the top goes toward white and the bottom toward black (0 = flat).
namespace Grad {
	inline constexpr double card = 0.08;    // cards (v0.16: a bit more sheen = metal)
	inline constexpr double raised = 0.07;  // pills, selectors, buttons, active tab, toggles
	inline constexpr double well = 0.06;    // wells: top darker, bottom lighter (recessed)
	inline constexpr double knobHi = 0.16;  // knob body: radial highlight (top-left) ...
	inline constexpr double knobLo = 0.22;  // ... to a darker rim
	inline constexpr double bgRadius = 1.0; // window radial: radius = this x distance from the center to a corner
	inline constexpr double bgMidStop = 0.45; // window radial: where `bg` sits (bgCenter at 0, bgEdge at 1)
} // namespace Grad

// Capacitor image on the CAPACITOR page (CAPACITOR_SPEC §5, UI_STYLE §6.17). Mapping math: capimage.h
// (mirror of lab/kicklab/capimage.py, which READS these numbers from this file -> keep one value per line).
// Default sound = image exactly as drawn. After changing a color / gradient above: run lab/gen_capacitor_mask.py.
namespace Capacitor {
	inline constexpr const char* bodyFile = "Capacitor/capacitor_body.png";         // 600 x 600 RGBA, same canvas
	inline constexpr const char* skeletonFile = "Capacitor/capacitor_skeleton.png";
	inline constexpr const char* raysFile = "Capacitor/capacitor_rays.png";
	inline constexpr const char* maskFile = "Capacitor/capacitor_mask.png";         // baked bg-colored fade overlay
	inline constexpr const char* glowFile = "Capacitor/capacitor_glow.png";         // baked radial light (GlowView)
	inline constexpr double raysScaleMin = 0.6;   // TOK 24 dB (more Tok = smaller rays; 8.4 dB = 1.0, as drawn)
	inline constexpr double raysScaleMax = 1.5;   // TOK 0 dB
	inline constexpr double toneHzMin = 500.0;    // TONE (snapped to Root, like the DSP) -> hue: log scale
	inline constexpr double toneHzMid = 700.0;    // = 0 deg (Tone default)
	inline constexpr double toneHzMax = 1000.0;
	inline constexpr double hueRangeDeg = 150.0;  // hue at toneHzMin = -this, at toneHzMax = +this
	inline constexpr double tokDbMid = 8.4;       // TOK 0 ... 24 dB -> body saturation + contrast, 1.0 at Tok default
	inline constexpr double satMin = 0.2;
	inline constexpr double satMax = 1.8;
	inline constexpr double conMin = 0.6;
	inline constexpr double conMax = 1.5;
	inline constexpr double lengthDropMax = 0.30; // LENGTH 25 % -> all layers this x size down (100 % -> 0)
	inline constexpr double maskClear = 0.55;     // mask: fully clear up to this x half-size, smoothstep to 1.0
	// Glow (GlowView): over the WHOLE window, on top of every tab. Opacity = real-time output level in VU
	// (same ballistics as the meters): off up to glowStartVu, smoothstep to glowMaxOpacity at glowFullVu.
	// Color = baked glow, hue-shifted by TONE (same hue as the body).
	// v0.16: blend = ADD (Linear Dodge, Direct2D primitive blend): the light is ADDED to the pixels below
	// -> dark parts get lit orange, colors shift warm. Not a see-through layer on top.
	inline constexpr double glowRadius = 1.0;      // baked glow: alpha 1 in the center -> 0 at the ellipse edge
	inline constexpr double glowCurve = 1.2;       // falloff power (lower = fuller, wider light)
	inline constexpr double glowStartVu = -1.0;    // glow starts just under 0 VU ...
	inline constexpr double glowFullVu = 4.0;      // ... full at +4 VU
	inline constexpr double glowMaxOpacity = 0.60; // full glow opacity
	inline constexpr double glowWidth = 1200.0;    // glow ellipse, centered on the image center (stretched out)
	inline constexpr double glowHeight = 1000.0;
	inline constexpr double flickerDip = 0.9;     // WOBBLE: ray opacity dips to 1 - this x LFO 1 depth
	inline constexpr double flickerBpm = 72.0;    // LFO 1 rate (beats) -> flicker Hz at this "visual" tempo ...
	inline constexpr double flickerMaxHz = 10.0;  // ... capped (the UI draws ~30 fps)
} // namespace Capacitor

// Halftone textures (UI_STYLE.md §6.13). Source PNGs = black dots + alpha (resource/textures/).
// VSTGUI has no Multiply / Color Burn: the blend over a KNOWN flat color is baked into the pixels at
// editor open (texture.cpp), then drawn normally at `opacity` = same result as a real blend layer.
namespace Texture {
	inline constexpr const char* bigFile = "Textures/halftone_big.png";   // 600 x 600, one blob: cards
	inline constexpr const char* tileFile = "Textures/halftone_tile.png"; // 300 x 300, tileable: buttons

	// Cards: one big blob per card in a corner, Multiply with halftoneTint (darker dots).
	inline constexpr double cardOpacity = 0.30;      // v0.14: dark dots on dark cards need more
	inline constexpr double cardBlobScale = 1.25;           // blob size = this x the card's short side ...
	inline constexpr CCoord cardBlobMin = 260, cardBlobMax = 560; // ... clamped
	inline constexpr double cardBlobInset = 0.18;           // blob center = corner moved in by this x size

	// Bottom toggles: the tile, scaled down. Off = Multiply halftoneTint on paper, On = Color Burn accent line on accent fill.
	inline constexpr double tileScale = 0.4;
	inline constexpr double toggleOffOpacity = 0.22;
	inline constexpr double toggleOnOpacity = 0.40;
} // namespace Texture

// ---- Typography (UI_STYLE.md §3) ----------------------------------------------------------
// Display fonts ship inside the bundle (Resources/Fonts, SIL OFL). VSTGUI loads them on Windows 10+.
namespace Font {
	inline constexpr const char* body = "Segoe UI";     // values, small text (built into Windows)
	inline constexpr const char* display = "Federo";    // labels, tabs, card titles, buttons (art deco)
	inline constexpr const char* title = "Limelight";   // plugin name only (heavy art deco)

	enum class Role
	{
		Title, Subtitle, Section, Pill, Tab,
		KnobLabelM, KnobValueM, KnobLabelS, KnobValueS, Tech,
		SelectorLabel, SelectorValue, Caption, Button, Quote, VuScale
	};

	inline VSTGUI::SharedPointer<VSTGUI::CFontDesc> make (Role role)
	{
		auto f = [] (const char* family, double size, int style) {
			return VSTGUI::makeOwned<VSTGUI::CFontDesc> (family, size, style);
		};
		using VSTGUI::kBoldFace;
		using VSTGUI::kNormalFace;
		switch (role)
		{
			case Role::Title: return f (title, 20, kNormalFace);
			case Role::Subtitle: return f (body, 11, kNormalFace);
			case Role::Section: return f (display, 13, kNormalFace);
			case Role::Pill: return f (body, 11, kBoldFace);
			case Role::Tab: return f (display, 13, kNormalFace);
			case Role::KnobLabelM: return f (display, 14, kNormalFace);
			case Role::KnobValueM: return f (body, 15, kBoldFace);
			case Role::KnobLabelS: return f (display, 12, kNormalFace);
			case Role::KnobValueS: return f (body, 13, kBoldFace);
			case Role::Tech: return f (body, 10, kNormalFace);
			case Role::SelectorLabel: return f (display, 11, kNormalFace);
			case Role::SelectorValue: return f (body, 12, kBoldFace);
			case Role::Caption: return f (body, 11, kNormalFace);
			case Role::Button: return f (display, 13, kNormalFace);
			case Role::Quote: return f (body, 13, VSTGUI::kItalicFace);
			case Role::VuScale: return f (body, 9, kBoldFace);
		}
		return f (body, 12, kNormalFace);
	}
} // namespace Font

// ---- Spacing & shape (UI_STYLE.md §4) ---------------------------------------------------
namespace Size {
	inline constexpr CCoord grid = 8;
	inline constexpr CCoord margin = 24;
	inline constexpr CCoord cardPadding = 16;
	inline constexpr CCoord cardLabelStrip = 28; // space for the section label at the card top
	inline constexpr CCoord cardGap = 12;        // gap between cards in the same row
	inline constexpr CCoord pillHeight = 24;
	inline constexpr CCoord selectorHeight = 30;
	inline constexpr CCoord selectorLabel = 16;
	inline constexpr CCoord selectorWidth = 128;
	inline constexpr CCoord tabWidth = 80;      // sub-tabs KICK, MOD
	inline constexpr CCoord tabWidthWide = 176; // sub-tab SANATORIUM SETTINGS
	inline constexpr CCoord mainTabWidth = 128;     // header tab CAPACITOR
	inline constexpr CCoord mainTabWidthWide = 176; // header tab INNER WORKINGS
	inline constexpr CCoord tabHeight = 32;
	inline constexpr CCoord shapeSwitchWidth = 140, shapeSwitchHeight = 22; // CAPACITOR: Sine | Saw Up (WOBBLE cell)
	inline constexpr CCoord squareButton = 80;  // OVERCHARGE toggle (square) + strip height
	inline constexpr CCoord squareLabelPad = 6; // square toggle: min space left/right of the label (shrinks to fit)
	inline constexpr CCoord squareGap = 16;
	inline constexpr CCoord smashWidth = 2 * squareButton + squareGap; // SSSMASH! = wide (176)
	inline constexpr CCoord squareIcon = 28;
	inline constexpr CCoord marker = 7;         // diamond accent marker in selectors (width = height)
	inline constexpr CCoord versionPillWidth = 80;
	inline constexpr CCoord resetWidth = 104;
	inline constexpr CCoord presetWidth = 176;  // header kick preset selector (compact selector)
	inline constexpr CCoord ottStageWidth = 240; // OTT 1 | OTT 2 | OTT 3 switch (3 x 80)
	inline constexpr CCoord headerGap = 8;      // gap between header pills
	inline constexpr CCoord helpButton = 24;    // round "?" button (bottom strip, left of the version pill)
	inline constexpr CCoord creditsWidth = 576, creditsHeight = 496; // credits dialog card
	inline constexpr CCoord dialogPadding = 24; // inner padding of the credits dialog
	inline constexpr CCoord linkRowHeight = 40; // GitHub / LinkedIn / X rows in the credits dialog
	inline constexpr CCoord linkIcon = 20;
	inline constexpr CCoord quoteLine = 20;     // line height of the quote text
} // namespace Size

// ---- Knobs (UI_STYLE.md §6.3) ---------------------------------------------------------------
struct KnobStyle
{
	CCoord diameter;  // ring area
	CCoord arcRadius; // center line of the arc
	CCoord arcWidth;
	CCoord glow1, glow2;
	CCoord pointerDot;
	CCoord cellWidth;
	CCoord labelHeight, gap, valueHeight, techHeight;
	Font::Role labelFont, valueFont, techFont;
	CCoord zoneWidth; // thin expert-zone arc outside the ring
	CCoord zoneGap;   // gap between the ring's outer edge and the zone arc

	CCoord cellHeight () const { return labelHeight + gap + diameter + gap + valueHeight + techHeight; }
};

inline const KnobStyle kKnobMedium {80, 34, 5, 11, 17, 5, 140, 16, 4, 20, 14,
                                    Font::Role::KnobLabelM, Font::Role::KnobValueM, Font::Role::Tech, 3, 2.5};
inline const KnobStyle kKnobSmall {64, 27, 4, 9, 14, 4, 88, 14, 4, 18, 12,
                                   Font::Role::KnobLabelS, Font::Role::KnobValueS, Font::Role::Tech, 2.5, 2};
// CAPACITOR OUTPUT dial: ring + regulator ticks around it (no label / value lines, the visor shows the value).
inline const KnobStyle kKnobDial {72, 24, 4, 8, 12, 4, 72, 0, 0, 0, 0,
                                  Font::Role::KnobLabelS, Font::Role::KnobValueS, Font::Role::Tech, 2.5, 2};

namespace Knob {
	inline constexpr double glowAlpha = 0.40;      // v0.16 neon halo under the value arc (accent neon; outer ring = half)
	inline constexpr double hoverGlowBoost = 1.6;
	inline constexpr double bodyRatio = 0.62;
	inline constexpr double pointerFrom = 0.30, pointerTo = 0.80; // ink pointer line, part of the body radius
	inline constexpr CCoord pointerWidth = 2.5;
	inline constexpr double startAngle = 135.0; // degrees, 0 = right, clockwise
	inline constexpr double sweepAngle = 270.0;
	inline constexpr uint32_t hoverFadeMs = 150;
	inline constexpr double dragPixelsFullRange = 200.0;
	inline constexpr double fineFactor = 0.1;
	inline constexpr double wheelStep = 0.02;
	// Expert zone pulse (value inside the zone): green arc + soft glow, slow "breathing".
	inline constexpr double zonePulsePeriodS = 1.6;   // one full pulse
	inline constexpr uint32_t zonePulseFrameMs = 40;  // redraw rate while pulsing (25 fps)
	inline constexpr double zoneCoreAlphaMin = 0.70, zoneCoreAlphaMax = 1.0;
	inline constexpr double zoneGlowAlphaMin = 0.35, zoneGlowAlphaMax = 0.85;
	inline constexpr double zoneGlowWidthFactor = 3.0; // glow stroke = zoneWidth x this
} // namespace Knob

// ---- Window layout (UI_STYLE.md §5) --------------------------------------------------------
namespace Layout {
	// 1008 wide: content 960 = 6 x 160 (KICK) = 10 x 96 (MOD) -> columns stay on whole pixels.
	inline constexpr CCoord width = 1008;
	inline constexpr CCoord height = 864; // CAPACITOR_SPEC §3.2 (image 480 x 480 in Part 3+)
	inline constexpr CCoord headerHeight = 56;
	inline constexpr CCoord left = Size::margin;
	inline constexpr CCoord right = width - Size::margin;
	inline constexpr CCoord contentWidth = right - left; // 960

	inline const CRect header {0, 0, width, headerHeight};
	// Header tabs CAPACITOR | INNER WORKINGS (CAPACITOR_SPEC §3.1), centered: x 352 ... 656.
	inline constexpr CCoord tabsWidth = Size::mainTabWidth + Size::mainTabWidthWide;
	inline const CRect tabs {width / 2 - tabsWidth / 2, (headerHeight - Size::tabHeight) / 2,
	                         width / 2 + tabsWidth / 2, (headerHeight + Size::tabHeight) / 2};
	// INNER WORKINGS sub-tab bar KICK | MOD | SANATORIUM SETTINGS (§3.4), centered: x 336 ... 672, y 72 ... 104.
	inline constexpr CCoord subTabsTop = 72;
	inline constexpr CCoord subTabsWidth = 2 * Size::tabWidth + Size::tabWidthWide;
	inline const CRect subTabs {width / 2 - subTabsWidth / 2, subTabsTop, width / 2 + subTabsWidth / 2,
	                            subTabsTop + Size::tabHeight};

	inline const CRect resetButton {right - Size::resetWidth, (headerHeight - Size::pillHeight) / 2, right,
	                                (headerHeight + Size::pillHeight) / 2};
	// Kick preset selector: left of RESET, same height (x 696 ... 872).
	inline const CRect presetSelector {resetButton.left - Size::headerGap - Size::presetWidth, resetButton.top,
	                                   resetButton.left - Size::headerGap, resetButton.bottom};

	// Bottom strip (all tabs): square toggles on the left, version pill on the right.
	inline constexpr CCoord stripTop = 760, stripBottom = stripTop + Size::squareButton; // 840
	inline const CRect smashButton {left, stripTop, left + Size::smashWidth, stripBottom};
	inline const CRect hysteriaButton {smashButton.right + Size::squareGap, stripTop,
	                                   smashButton.right + Size::squareGap + Size::squareButton, stripBottom};
	inline const CRect versionPill {right - Size::versionPillWidth, (stripTop + stripBottom - Size::pillHeight) / 2,
	                                right, (stripTop + stripBottom + Size::pillHeight) / 2};

	// "?" button: left of the version pill, same center line (opens the credits dialog).
	inline const CRect helpButton {versionPill.left - Size::headerGap - Size::helpButton,
	                               versionPill.getCenter ().y - Size::helpButton / 2, versionPill.left - Size::headerGap,
	                               versionPill.getCenter ().y + Size::helpButton / 2};
	// Credits dialog: centered over the whole window (216, 208 ... 792, 656).
	inline const CRect creditsCard {(width - Size::creditsWidth) / 2, (height - Size::creditsHeight) / 2,
	                                (width + Size::creditsWidth) / 2, (height + Size::creditsHeight) / 2};

	// Tab content starts at `top` (v0.11: 120 = 72 + 48, room for the INNER WORKINGS sub-tab bar of Part 3).
	// Every tab rect below is relative to it (offsets = the old v0.10 layout, which started at 72).
	inline constexpr CCoord top = 120;

	// KICK tab
	inline const CRect kickSwitches {left, top, right, top + 72};
	inline const CRect kickPreview {left, top + 88, right, top + 240};
	inline const CRect kickSound {left, top + 256, right, top + 584};
	inline constexpr int kickColumns = 6;

	// MOD tab
	inline const CRect modGraph {left, top, right, top + 184};
	inline constexpr CCoord modRow1Top = top + 200, modRow1Bottom = top + 368;
	inline constexpr CCoord modRow2Top = top + 384, modRow2Bottom = top + 584;
	inline constexpr int modColumns = 10;

	// SANATORIUM SETTINGS tab. SSSMASH! card: controls row (OTT preset, OTT stage, chain hint) + 2 x 6 knobs.
	inline const CRect sanSmash {left, top, right, top + 400};
	inline constexpr int sanColumns = 6;                             // same grid as the KICK SOUND card
	inline constexpr CCoord sanCtrlTop = top + Size::cardLabelStrip + Size::grid; // 156: selector label top
	inline constexpr CCoord sanPillTop = sanCtrlTop + Size::selectorLabel;        // 172: pill / switch top
	inline constexpr CCoord sanKnobTop = top + 98;                   // 218: knob row 1 (row 2 = + cell + 14 = 370)
	inline const CRect sanHysteria {left, top + 416, left + contentWidth / 2 - Size::cardGap / 2, top + 584};
	// HYSTERIA card: Hysteria Preset selector on column 0 + chain hint (columns 1-2), same rows as the OTT card.
	inline constexpr CCoord sanHystCtrlTop = top + 416 + Size::cardLabelStrip + Size::grid; // 572: selector label top
	inline constexpr CCoord sanHystPillTop = sanHystCtrlTop + Size::selectorLabel;          // 588: pill top

	// CAPACITOR page (CAPACITOR_SPEC §3.3). Columns: 160 + 16 + 48 + 16 + 480 + 16 + 48 + 16 + 160 = 960.
	inline const CRect capSwitches {left, 72, right, 144};       // same 6 switches as the KICK tab
	inline constexpr CCoord capTop = 160, capBottom = 640;       // knob cards, VU meters, image
	inline constexpr CCoord capGap = 16;
	inline constexpr CCoord capCardWidth = 160, capVuWidth = 48, capImageSize = 480;
	inline constexpr int capRows = 3;                            // knob rows per card
	inline constexpr CCoord capRowHeight = (capBottom - capTop) / capRows; // 160
	inline const CRect capLeftCard {left, capTop, left + capCardWidth, capBottom};                 // 24 ... 184
	inline const CRect capVuL {capLeftCard.right + capGap, capTop, capLeftCard.right + capGap + capVuWidth, capBottom};
	inline const CRect capImage {capVuL.right + capGap, capTop, capVuL.right + capGap + capImageSize, capBottom};
	inline const CRect capVuR {capImage.right + capGap, capTop, capImage.right + capGap + capVuWidth, capBottom};
	inline const CRect capRightCard {capVuR.right + capGap, capTop, right, capBottom};             // 824 ... 984
	// OUTPUT card under the image: dial left, caption + visor right.
	inline constexpr CCoord capOutputWidth = 320;
	inline const CRect capOutput {capImage.getCenter ().x - capOutputWidth / 2, 656,
	                              capImage.getCenter ().x + capOutputWidth / 2, 744};
	inline constexpr CCoord capVisorWidth = 184, capVisorHeight = 32;

	// Knob cell centered in row `row` of a CAPACITOR knob card. `extra` = space below the cell (Shape switch).
	inline CRect capKnobCell (const CRect& card, int row, const KnobStyle& s, CCoord extra = 0)
	{
		const CCoord cx = card.getCenter ().x;
		const CCoord top = card.top + capRowHeight * row + (capRowHeight - s.cellHeight () - extra) / 2;
		return CRect (cx - s.cellWidth / 2, top, cx + s.cellWidth / 2, top + s.cellHeight ());
	}

	// Column grid helpers: equal columns across the content width.
	inline CCoord colWidth (int columns) { return contentWidth / columns; }
	inline CCoord colCenter (int col, int columns) { return left + colWidth (columns) * (col + 0.5); }

	// A card spanning columns [c0, c1) of a grid, between y0 and y1.
	inline CRect cardSpan (int c0, int c1, int columns, CCoord y0, CCoord y1)
	{
		const CCoord half = Size::cardGap / 2;
		const CCoord x0 = left + colWidth (columns) * c0 + (c0 == 0 ? 0 : half);
		const CCoord x1 = left + colWidth (columns) * c1 - (c1 == columns ? 0 : half);
		return CRect (x0, y0, x1, y1);
	}

	// Knob cell centered on a column, top at y.
	inline CRect knobCell (int col, int columns, CCoord top, const KnobStyle& s)
	{
		const CCoord cx = colCenter (col, columns);
		return CRect (cx - s.cellWidth / 2, top, cx + s.cellWidth / 2, top + s.cellHeight ());
	}

	// Selector (label + pill) centered on x, top at y.
	inline CRect selectorCell (CCoord cx, CCoord top, CCoord w = Size::selectorWidth)
	{
		return CRect (cx - w / 2, top, cx + w / 2, top + Size::selectorLabel + Size::selectorHeight);
	}
} // namespace Layout

} // namespace UptempoKick::Theme
