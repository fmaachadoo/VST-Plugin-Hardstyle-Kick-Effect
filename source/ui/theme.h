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

namespace Color {
	// Base: dark-brown window, light paper cards, dark-brown ink on the paper.
	inline const CColor bg = rgb (0x1F, 0x0E, 0x07);         // window background (flat) — user color
	inline const CColor bgDeep = rgb (0x15, 0x09, 0x04);     // wells: displays, tab bars, version pill
	inline const CColor paper = rgb (0xEF, 0xE2, 0xC8);      // card fill (bone parchment)
	inline const CColor paperHi = rgb (0xF8, 0xF0, 0xDF);    // raised parts on paper: knob body, pills, active tab
	inline const CColor paperShade = rgb (0xD8, 0xC4, 0xA2); // knob track, dividers on paper
	inline const CColor ink = rgb (0x1F, 0x0E, 0x07);        // text + lines on paper — user color
	inline const CColor inkSoft = rgb (0x5B, 0x3E, 0x2C);    // knob + selector labels
	inline const CColor inkMuted = rgb (0x7A, 0x60, 0x48);   // tech names, hints (4.5:1 on paper)
	inline const CColor textOnBg = rgb (0xEF, 0xE2, 0xC8);   // text directly on bg / in wells
	inline const CColor textOnBgMuted = rgb (0xA0, 0x8A, 0x70); // muted text on bg / in wells (5.7:1)
	inline const CColor shadow = rgb (0x00, 0x00, 0x00);     // drop shadows (alpha: Shadow::alpha)

	inline const CColor edge = rgb (0x1F, 0x0E, 0x07, 89);      // 1 px border of pills / buttons on paper (ink @ 35 %)
	inline const CColor paperEdge = rgb (0x1F, 0x0E, 0x07, 56); // 1 px card border (ink @ 22 %)
	inline const CColor wellEdge = rgb (0xEF, 0xE2, 0xC8, 46);  // 1 px border of wells (paper @ 18 %)
	inline const CColor grid = rgb (0xEF, 0xE2, 0xC8, 20);      // display grid lines (paper @ 8 %)

	// Expert zone on the knob ring (UI_STYLE.md §6.3)
	inline const CColor zoneTrack = rgb (0xC7, 0xAF, 0x88);   // track part inside the zone (darker than paperShade)
	inline const CColor zoneMark = rgb (0x7A, 0x60, 0x48);    // thin outer arc, value outside (= inkMuted)
	inline const CColor zoneOutside = rgb (0xC5, 0x50, 0x4F); // value text outside the zone (= rose line)
	inline const CColor zoneActive = rgb (0x2E, 0x7F, 0x4E);  // zone arc while the value is inside (= mint line), pulses
	inline const CColor zoneGlow = rgb (0xA9, 0xDD, 0xB9);    // its pulsing glow (= mint fill)

	inline const CColor ok = rgb (0xA9, 0xDD, 0xB9);   // mint fill: version dot
	inline const CColor warn = rgb (0xC5, 0x50, 0x4F); // rose line
	inline const CColor clip = rgb (0xC5, 0x50, 0x4F); // rose line

	inline const CColor scrim = rgb (0x1F, 0x0E, 0x07, 214); // dims the window behind the credits dialog (bg @ 84 %)
} // namespace Color

// Accent = pastel fill + deeper line (pastel lines vanish on paper). UI_STYLE.md §2.
struct Accent
{
	CColor fill; // pastel: glows, ON fills, curves in dark wells
	CColor line; // deeper: arcs, markers, borders + text on paper (>= 3.5:1 on paper)
};

namespace Accents {
	inline const Accent pumpkin {rgb (0xF4, 0xA8, 0x72), rgb (0xB4, 0x56, 0x1F)}; // dirt / energy (was hot)
	inline const Accent spark {rgb (0x9F, 0xD8, 0xE6), rgb (0x25, 0x7F, 0x96)};   // electricity, body, utility (was cool)
	inline const Accent lilac {rgb (0xC2, 0xAE, 0xEA), rgb (0x7E, 0x62, 0xC4)};   // LFO 1 (WOBBLE later)
	inline const Accent rose {rgb (0xEE, 0x9A, 0x9A), rgb (0xC5, 0x50, 0x4F)};    // LFO 2, clip, warn, RESET armed
	inline const Accent mint {rgb (0xA9, 0xDD, 0xB9), rgb (0x2E, 0x7F, 0x4E)};    // ok, expert zone active
	inline const Accent candle {rgb (0xF6, 0xDC, 0x8C), rgb (0x9A, 0x77, 0x13)};  // SSSMASH! only
} // namespace Accents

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

// Halftone textures (UI_STYLE.md §6.13). Source PNGs = black dots + alpha (resource/textures/).
// VSTGUI has no Multiply / Color Burn: the blend over a KNOWN flat color is baked into the pixels at
// editor open (texture.cpp), then drawn normally at `opacity` = same result as a real blend layer.
namespace Texture {
	inline constexpr const char* bigFile = "Textures/halftone_big.png";   // 600 x 600, one blob: cards
	inline constexpr const char* tileFile = "Textures/halftone_tile.png"; // 300 x 300, tileable: buttons

	// Cards (paper): one big blob per card in a corner, Multiply with inkSoft.
	inline constexpr double cardOpacity = 0.14;
	inline constexpr double cardBlobScale = 1.25;           // blob size = this x the card's short side ...
	inline constexpr CCoord cardBlobMin = 260, cardBlobMax = 560; // ... clamped
	inline constexpr double cardBlobInset = 0.18;           // blob center = corner moved in by this x size

	// Bottom toggles: the tile, scaled down. Off = Multiply inkSoft on paper, On = Color Burn accent line on accent fill.
	inline constexpr double tileScale = 0.4;
	inline constexpr double toggleOffOpacity = 0.10;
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
		SelectorLabel, SelectorValue, Caption, Button, Quote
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
	inline constexpr CCoord tabWidth = 80;      // KICK, MOD
	inline constexpr CCoord tabWidthWide = 176; // SANATORIUM SETTINGS
	inline constexpr CCoord tabHeight = 32;
	inline constexpr CCoord squareButton = 80;  // HYSTERIA toggle (square) + strip height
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
	inline constexpr CCoord creditsWidth = 576, creditsHeight = 416; // credits dialog card
	inline constexpr CCoord dialogPadding = 24; // inner padding of the credits dialog
	inline constexpr CCoord linkRowHeight = 40; // GitHub / LinkedIn rows in the credits dialog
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

namespace Knob {
	inline constexpr double glowAlpha = 0.55;      // pastel halo under the value arc (accent fill)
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
	inline constexpr CCoord tabsWidth = 2 * Size::tabWidth + Size::tabWidthWide;
	inline const CRect tabs {width / 2 - tabsWidth / 2, (headerHeight - Size::tabHeight) / 2,
	                         width / 2 + tabsWidth / 2, (headerHeight + Size::tabHeight) / 2};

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
	// Credits dialog: centered over the whole window (216, 224 ... 792, 640).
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
