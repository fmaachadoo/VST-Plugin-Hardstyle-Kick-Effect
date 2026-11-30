#pragma once
// "Forge" dark theme — code mirror of docs/UI_STYLE.md.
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
	inline const CColor bgTop = rgb (0x14, 0x16, 0x1C);
	inline const CColor bgBottom = rgb (0x0A, 0x0B, 0x0F);
	inline const CColor surface = rgb (0x16, 0x19, 0x20);
	inline const CColor surfaceHi = rgb (0x1D, 0x21, 0x2A);
	inline const CColor border = rgb (0x27, 0x2C, 0x37);
	inline const CColor borderHi = rgb (0xFF, 0xFF, 0xFF, 15); // 6 %
	inline const CColor track = rgb (0x25, 0x2A, 0x35);
	inline const CColor grid = rgb (0x1F, 0x23, 0x2C);
	inline const CColor shadow = rgb (0x00, 0x00, 0x00);

	inline const CColor textPrimary = rgb (0xEC, 0xEE, 0xF3);
	inline const CColor textSecondary = rgb (0x9A, 0xA3, 0xB5);
	inline const CColor textMuted = rgb (0x5D, 0x66, 0x78);

	// Expert zone on the knob ring (UI_STYLE.md §6.3)
	inline const CColor zoneTrack = rgb (0x34, 0x3A, 0x48);  // track part inside the zone
	inline const CColor zoneMark = rgb (0x9A, 0xA3, 0xB5, 150); // thin outer arc (textSecondary @ 60 %)
	inline const CColor zoneOutside = rgb (0xFF, 0xB0, 0x20);   // value text outside the zone (= warn)
	inline const CColor zoneActive = rgb (0x3D, 0xDC, 0x97);    // zone arc while the value is inside (= ok), pulses

	inline const CColor ok = rgb (0x3D, 0xDC, 0x97);
	inline const CColor warn = rgb (0xFF, 0xB0, 0x20);
	inline const CColor clip = rgb (0xFF, 0x4D, 0x4D);

	inline const CColor smash = rgb (0xFF, 0xD6, 0x0A); // SSSMASH! button: warning icon + "on" state

	inline const CColor scrim = rgb (0x0A, 0x0B, 0x0F, 214); // dims the window behind the credits dialog (bgBottom @ 84 %)
} // namespace Color

struct Accent
{
	CColor start;
	CColor end;
	CColor at (double t) const { return lerp (start, end, t); }
};

namespace Accents {
	inline const Accent hot {rgb (0xFF, 0x6A, 0x2B), rgb (0xFF, 0x2E, 0x7E)};  // dirty / energy
	inline const Accent cool {rgb (0x2E, 0xE6, 0xFF), rgb (0x7B, 0x61, 0xFF)}; // clean / body / utility
	inline const Accent amber {rgb (0xFF, 0xB0, 0x20), rgb (0xFF, 0x6A, 0x2B)}; // LFO 2 only
	inline const Accent smash {Color::smash, rgb (0xFF, 0xB0, 0x20)};             // SSSMASH! button only
} // namespace Accents

// Curve colors in the MOD graph (UI_STYLE.md §6.7)
namespace Curve {
	inline const CColor punch = Accents::hot.start;
	inline const CColor sub = Accents::cool.start;
	inline const CColor density = Accents::cool.end;
	inline const CColor tail = Color::textSecondary;
	inline const CColor lfo1 = Accents::hot.end;
	inline const CColor lfo2 = Color::warn;
} // namespace Curve

// ---- Typography (UI_STYLE.md §3) ----------------------------------------------------------
namespace Font {
	inline constexpr const char* family = "Segoe UI";

	enum class Role
	{
		Title, Subtitle, Section, Pill, Tab,
		KnobLabelM, KnobValueM, KnobLabelS, KnobValueS, Tech,
		SelectorLabel, SelectorValue, Caption, Button, Quote
	};

	inline VSTGUI::SharedPointer<VSTGUI::CFontDesc> make (Role role)
	{
		auto f = [] (double size, int style) { return VSTGUI::makeOwned<VSTGUI::CFontDesc> (family, size, style); };
		using VSTGUI::kBoldFace;
		using VSTGUI::kNormalFace;
		switch (role)
		{
			case Role::Title: return f (18, kBoldFace);
			case Role::Subtitle: return f (11, kNormalFace);
			case Role::Section: return f (11, kBoldFace);
			case Role::Pill: return f (11, kBoldFace);
			case Role::Tab: return f (12, kBoldFace);
			case Role::KnobLabelM: return f (12, kBoldFace);
			case Role::KnobValueM: return f (15, kBoldFace);
			case Role::KnobLabelS: return f (11, kBoldFace);
			case Role::KnobValueS: return f (13, kBoldFace);
			case Role::Tech: return f (10, kNormalFace);
			case Role::SelectorLabel: return f (10, kBoldFace);
			case Role::SelectorValue: return f (12, kBoldFace);
			case Role::Caption: return f (11, kNormalFace);
			case Role::Button: return f (12, kBoldFace);
			case Role::Quote: return f (13, VSTGUI::kItalicFace);
		}
		return f (12, kNormalFace);
	}
} // namespace Font

// ---- Spacing & shape (UI_STYLE.md §4) ---------------------------------------------------
namespace Size {
	inline constexpr CCoord grid = 8;
	inline constexpr CCoord margin = 24;
	inline constexpr CCoord cardRadius = 12;
	inline constexpr CCoord cardPadding = 16;
	inline constexpr CCoord cardLabelStrip = 28; // space for the section label at the card top
	inline constexpr CCoord cardGap = 12;        // gap between cards in the same row
	inline constexpr CCoord displayRadius = 8;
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
	inline constexpr double glowAlpha1 = 0.10;
	inline constexpr double glowAlpha2 = 0.05;
	inline constexpr double hoverGlowBoost = 1.8;
	inline constexpr double bodyRatio = 0.62;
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
	inline constexpr double zoneGlowAlphaMin = 0.10, zoneGlowAlphaMax = 0.35;
	inline constexpr double zoneGlowWidthFactor = 3.0; // glow stroke = zoneWidth x this
} // namespace Knob

// ---- Window layout (UI_STYLE.md §5) --------------------------------------------------------
namespace Layout {
	// 1008 wide: content 960 = 6 x 160 (KICK) = 10 x 96 (MOD) -> columns stay on whole pixels.
	inline constexpr CCoord width = 1008;
	inline constexpr CCoord height = 784;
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
	inline constexpr CCoord stripTop = 680, stripBottom = stripTop + Size::squareButton; // 760
	inline const CRect smashButton {left, stripTop, left + Size::smashWidth, stripBottom};
	inline const CRect hysteriaButton {smashButton.right + Size::squareGap, stripTop,
	                                   smashButton.right + Size::squareGap + Size::squareButton, stripBottom};
	inline const CRect versionPill {right - Size::versionPillWidth, (stripTop + stripBottom - Size::pillHeight) / 2,
	                                right, (stripTop + stripBottom + Size::pillHeight) / 2};

	// "?" button: left of the version pill, same center line (opens the credits dialog).
	inline const CRect helpButton {versionPill.left - Size::headerGap - Size::helpButton,
	                               versionPill.getCenter ().y - Size::helpButton / 2, versionPill.left - Size::headerGap,
	                               versionPill.getCenter ().y + Size::helpButton / 2};
	// Credits dialog: centered over the whole window (216, 184 ... 792, 600).
	inline const CRect creditsCard {(width - Size::creditsWidth) / 2, (height - Size::creditsHeight) / 2,
	                                (width + Size::creditsWidth) / 2, (height + Size::creditsHeight) / 2};

	// KICK tab
	inline const CRect kickSwitches {left, 72, right, 144};
	inline const CRect kickPreview {left, 160, right, 312};
	inline const CRect kickSound {left, 328, right, 656};
	inline constexpr int kickColumns = 6;

	// MOD tab
	inline const CRect modGraph {left, 72, right, 256};
	inline constexpr CCoord modRow1Top = 272, modRow1Bottom = 440;
	inline constexpr CCoord modRow2Top = 456, modRow2Bottom = 656;
	inline constexpr int modColumns = 10;

	// SANATORIUM SETTINGS tab. SSSMASH! card: controls row (OTT preset, OTT stage, chain hint) + 2 x 6 knobs.
	inline const CRect sanSmash {left, 72, right, 472};
	inline constexpr int sanColumns = 6;                             // same grid as the KICK SOUND card
	inline constexpr CCoord sanCtrlTop = 72 + Size::cardLabelStrip + Size::grid; // 108: selector label top
	inline constexpr CCoord sanPillTop = sanCtrlTop + Size::selectorLabel;       // 124: pill / switch top
	inline constexpr CCoord sanKnobTop = 170;                        // knob row 1 (row 2 = + cell + 14 = 322)
	inline const CRect sanHysteria {left, 488, left + contentWidth / 2 - Size::cardGap / 2, 656};
	// HYSTERIA card: Hysteria Preset selector on column 0 + chain hint (columns 1-2), same rows as the OTT card.
	inline constexpr CCoord sanHystCtrlTop = 488 + Size::cardLabelStrip + Size::grid; // 524: selector label top
	inline constexpr CCoord sanHystPillTop = sanHystCtrlTop + Size::selectorLabel;    // 540: pill top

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
