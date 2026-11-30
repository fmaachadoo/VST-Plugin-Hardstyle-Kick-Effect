#pragma once
// Small drawing helpers shared by all views (cards, glows, text).

#include "icons_data.h"
#include "theme.h"
#include "vstgui/lib/cdrawcontext.h"
#include "vstgui/lib/cgradient.h"
#include "vstgui/lib/cgraphicspath.h"

#include <cstddef>
#include <string>
#include <vector>

namespace UptempoKick::Draw {

using namespace VSTGUI;

inline SharedPointer<CGraphicsPath> path (CDrawContext* ctx) { return owned (ctx->createGraphicsPath ()); }

inline SharedPointer<CGradient> gradient2 (const CColor& a, const CColor& b)
{
	return owned (CGradient::create (0.0, 1.0, a, b));
}

inline void text (CDrawContext* ctx, const std::string& s, const CRect& r, CFontDesc* font,
                  const CColor& color, CHoriTxtAlign align = kCenterText)
{
	ctx->setFont (font);
	ctx->setFontColor (color);
	ctx->drawString (s.c_str (), r, align, true);
}

inline void fillRoundRect (CDrawContext* ctx, const CRect& r, CCoord radius, const CColor& c)
{
	auto p = path (ctx);
	p->addRoundRect (r, radius);
	ctx->setFillColor (c);
	ctx->drawGraphicsPath (p, CDrawContext::kPathFilled);
}

inline void strokeRoundRect (CDrawContext* ctx, const CRect& r, CCoord radius, const CColor& c,
                             CCoord width = 1)
{
	auto p = path (ctx);
	p->addRoundRect (r, radius);
	ctx->setFrameColor (c);
	ctx->setLineWidth (width);
	ctx->drawGraphicsPath (p, CDrawContext::kPathStroked);
}

// Soft drop shadow: a few stacked, slightly bigger, very transparent shapes.
inline void softShadow (CDrawContext* ctx, const CRect& r, CCoord radius)
{
	for (int i = 1; i <= 3; ++i)
	{
		CRect s = r;
		s.offset (0, 2.0 * i);
		s.extend (i, i);
		fillRoundRect (ctx, s, radius + i, Theme::withAlpha (Theme::Color::shadow, 0.12));
	}
}

// A card / panel (UI_STYLE.md §6.2).
inline void card (CDrawContext* ctx, const CRect& r, const std::string& label, CFontDesc* labelFont)
{
	using namespace Theme;
	softShadow (ctx, r, Size::cardRadius);

	// Fill with a very gentle vertical gradient for depth.
	auto p = path (ctx);
	p->addRoundRect (r, Size::cardRadius);
	auto g = gradient2 (lerp (Color::surface, Color::surfaceHi, 0.35), Color::surface);
	ctx->fillLinearGradient (p, *g, CPoint (r.left, r.top), CPoint (r.left, r.bottom));

	CRect b = r;
	b.inset (0.5, 0.5); // crisp 1 px border
	strokeRoundRect (ctx, b, Size::cardRadius, Color::border);

	// Top light edge.
	ctx->setFrameColor (Color::borderHi);
	ctx->setLineWidth (1);
	ctx->drawLine (CPoint (r.left + Size::cardRadius, r.top + 1.5),
	               CPoint (r.right - Size::cardRadius, r.top + 1.5));

	if (!label.empty ())
	{
		CRect lr (r.left + Size::cardPadding, r.top + Size::cardPadding - 4,
		          r.right - Size::cardPadding, r.top + Size::cardPadding + 12);
		text (ctx, label, lr, labelFont, Color::textMuted, kLeftText);
	}
}

// Point on a circle. Angle in degrees, 0 = right, clockwise (screen coords).
inline CPoint polar (const CPoint& c, double radius, double degrees)
{
	const double rad = degrees * 3.14159265358979323846 / 180.0;
	return CPoint (c.x + radius * std::cos (rad), c.y + radius * std::sin (rad));
}

// Warning icon: filled rounded triangle with a cut-out "!" (shape after Tabler Icons
// "alert-triangle" filled, MIT, docs/assets/icons/). VSTGUI cannot draw SVG, so it is redrawn here.
// r = square icon box (Tabler 24-unit grid), `hole` = color of the "!" (usually the background).
inline void warningIcon (CDrawContext* ctx, const CRect& r, const CColor& color, const CColor& hole)
{
	const double u = r.getWidth () / 24.0;
	auto at = [&] (double x, double y) { return CPoint (r.left + x * u, r.top + y * u); };
	// Triangle: corners slightly inside the box, then a thick round-join stroke = rounded corners.
	auto p = path (ctx);
	p->beginSubpath (at (12, 3.2));
	p->addLine (at (21.6, 19.6));
	p->addLine (at (2.4, 19.6));
	p->closeSubpath ();
	ctx->setFillColor (color);
	ctx->setFrameColor (color);
	ctx->setLineWidth (2.6 * u);
	ctx->setLineStyle (CLineStyle (CLineStyle::kLineCapRound, CLineStyle::kLineJoinRound));
	ctx->drawGraphicsPath (p, CDrawContext::kPathFilled);
	ctx->drawGraphicsPath (p, CDrawContext::kPathStroked);
	// "!" bar (y 8..13) + dot (y 16)
	auto bar = path (ctx);
	bar->beginSubpath (at (12, 8.6));
	bar->addLine (at (12, 12.8));
	ctx->setFrameColor (hole);
	ctx->setLineWidth (2.0 * u);
	ctx->drawGraphicsPath (bar, CDrawContext::kPathStroked);
	auto dot = path (ctx);
	const CPoint d = at (12, 16.2);
	dot->addEllipse (CRect (d.x - 1.15 * u, d.y - 1.15 * u, d.x + 1.15 * u, d.y + 1.15 * u));
	ctx->setFillColor (hole);
	ctx->drawGraphicsPath (dot, CDrawContext::kPathFilled);
}

// Logo mark (header + credits): hot gradient disc with a soft glow and a dark core. r = the disc.
inline void logoMark (CDrawContext* ctx, const CRect& disc)
{
	const auto& hot = Theme::Accents::hot;
	CRect glow = disc;
	glow.extend (6, 6);
	auto pg = path (ctx);
	pg->addEllipse (glow);
	auto gg = gradient2 (Theme::withAlpha (hot.start, 0.35), Theme::withAlpha (hot.end, 0.0));
	ctx->fillRadialGradient (pg, *gg, disc.getCenter (), glow.getWidth () / 2);

	auto p = path (ctx);
	p->addEllipse (disc);
	auto g = gradient2 (hot.start, hot.end);
	ctx->fillLinearGradient (p, *g, disc.getTopLeft (), disc.getBottomRight ());

	CRect core = disc;
	core.inset (disc.getWidth () * (6.5 / 22.0), disc.getHeight () * (6.5 / 22.0)); // header: 22 px disc, 6.5 px ring
	auto pc = path (ctx);
	pc->addEllipse (core);
	ctx->setFillColor (Theme::Color::bgBottom);
	ctx->drawGraphicsPath (pc, CDrawContext::kPathFilled);
}

// Filled icon from icons_data.h (24-unit grid, generated by lab/gen_icons.py), scaled into the square r.
template <std::size_t N>
inline void icon (CDrawContext* ctx, const Icons::Cmd (&cmds)[N], const CRect& r, const CColor& color)
{
	const double u = r.getWidth () / 24.0;
	auto at = [&] (float x, float y) { return CPoint (r.left + x * u, r.top + y * u); };
	auto p = path (ctx);
	for (const auto& c : cmds)
	{
		switch (c.op)
		{
			case 'M': p->beginSubpath (at (c.v[0], c.v[1])); break;
			case 'L': p->addLine (at (c.v[0], c.v[1])); break;
			case 'C': p->addBezierCurve (at (c.v[0], c.v[1]), at (c.v[2], c.v[3]), at (c.v[4], c.v[5])); break;
			case 'Z': p->closeSubpath (); break;
		}
	}
	ctx->setFillColor (color);
	ctx->drawGraphicsPath (p, CDrawContext::kPathFilledEvenOdd);
}

// Word wrap: split s into lines that fit `width` with this font.
inline std::vector<std::string> wrap (CDrawContext* ctx, const std::string& s, CFontDesc* font, CCoord width)
{
	ctx->setFont (font);
	std::vector<std::string> lines;
	std::string line, word;
	auto flushWord = [&] {
		if (word.empty ())
			return;
		const std::string next = line.empty () ? word : line + " " + word;
		if (!line.empty () && ctx->getStringWidth (next.c_str ()) > width)
		{
			lines.push_back (line);
			line = word;
		}
		else
			line = next;
		word.clear ();
	};
	for (char ch : s)
	{
		if (ch == ' ')
			flushWord ();
		else
			word += ch;
	}
	flushWord ();
	if (!line.empty ())
		lines.push_back (line);
	return lines;
}

} // namespace UptempoKick::Draw
