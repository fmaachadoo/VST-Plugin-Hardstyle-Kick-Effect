#pragma once
// Small drawing helpers shared by all views (cards, shadows, wells, text). Straight corners only.

#include "icons_data.h"
#include "texture.h"
#include "theme.h"
#include "vstgui/lib/cdrawcontext.h"
#include "vstgui/lib/cgradient.h"
#include "vstgui/lib/cgraphicspath.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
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

inline void fillRect (CDrawContext* ctx, const CRect& r, const CColor& c)
{
	auto p = path (ctx);
	p->addRect (r);
	ctx->setFillColor (c);
	ctx->drawGraphicsPath (p, CDrawContext::kPathFilled);
}

// Vertical gradient fill: `top` color at r.top, `bottom` at r.bottom.
inline void fillVertical (CDrawContext* ctx, const CRect& r, const CColor& top, const CColor& bottom)
{
	auto p = path (ctx);
	p->addRect (r);
	auto g = gradient2 (top, bottom);
	ctx->fillLinearGradient (p, *g, CPoint (r.left, r.top), CPoint (r.left, r.bottom));
}

// A lit surface (UI_STYLE.md §6.14): `base` with a slight top-light gradient (strength = Theme::Grad::*).
inline void surface (CDrawContext* ctx, const CRect& r, const CColor& base, double strength)
{
	fillVertical (ctx, r, Theme::lighten (base, strength), Theme::darken (base, strength));
}

// A raised slip on a card (pills, selectors, buttons, active tab).
inline void raised (CDrawContext* ctx, const CRect& r, const CColor& base = Theme::Color::paperHi)
{
	surface (ctx, r, base, Theme::Grad::raised);
}

// Round knob body: radial highlight from the top-left to a darker rim.
inline void knobBody (CDrawContext* ctx, const CRect& r, const CColor& base)
{
	auto p = path (ctx);
	p->addEllipse (r);
	auto g = owned (CGradient::create (0.0, 1.0, Theme::lighten (base, Theme::Grad::knobHi),
	                                   Theme::darken (base, Theme::Grad::knobLo)));
	const CPoint c = r.getCenter ();
	const CCoord rad = r.getWidth () / 2;
	ctx->fillRadialGradient (p, *g, c, rad * 1.35, CPoint (-rad * 0.35, -rad * 0.45));
}

// Crisp 1 px (or `width`) border just inside r. Straight corners everywhere (Capacitor theme).
inline void strokeRect (CDrawContext* ctx, const CRect& r, const CColor& c, CCoord width = 1)
{
	CRect b = r;
	b.inset (width / 2, width / 2);
	auto p = path (ctx);
	p->addRect (b);
	ctx->setFrameColor (c);
	ctx->setLineWidth (width);
	ctx->setLineStyle (CLineStyle (CLineStyle::kLineCapButt, CLineStyle::kLineJoinMiter));
	ctx->drawGraphicsPath (p, CDrawContext::kPathStroked);
}

// Drop shadow BEHIND a shape (UI_STYLE.md §6.2): hard copy offset down-right + a 1 px soft ring.
inline void dropShadow (CDrawContext* ctx, const CRect& r, CCoord dx = Theme::Shadow::dx,
                        CCoord dy = Theme::Shadow::dy, bool ellipse = false)
{
	using namespace Theme;
	CRect s = r;
	s.offset (dx, dy);
	CRect blur = s;
	blur.extend (1, 1);
	for (auto [rect, alpha] : {std::pair {blur, Shadow::blurAlpha}, std::pair {s, Shadow::alpha}})
	{
		auto p = path (ctx);
		ellipse ? p->addEllipse (rect) : p->addRect (rect);
		ctx->setFillColor (withAlpha (Color::shadow, alpha));
		ctx->drawGraphicsPath (p, CDrawContext::kPathFilled);
	}
}

// A card / panel = gunmetal sheet (slight top-light gradient) with a drop shadow, NO border (UI_STYLE.md §6.2). `halftone` = the big texture baked for paper
// (optional, §6.13): one blob in a corner chosen by `variant`.
inline void card (CDrawContext* ctx, const CRect& r, const std::string& label, CFontDesc* labelFont,
                  CBitmap* halftone = nullptr, int variant = 0)
{
	using namespace Theme;
	dropShadow (ctx, r);
	surface (ctx, r, Color::paper, Grad::card);
	if (halftone)
		Halftone::drawCardBlob (ctx, halftone, r, variant);
	if (!label.empty ())
	{
		CRect lr (r.left + Size::cardPadding, r.top + Size::cardPadding - 5,
		          r.right - Size::cardPadding, r.top + Size::cardPadding + 13);
		text (ctx, label, lr, labelFont, Color::ink, kLeftText);
	}
}

// A dark recessed window (displays, tab bars, version pill): bgDeep, no border (UI_STYLE.md §6.4).
// Recessed = the top is a little darker than the bottom (the reverse of a raised surface).
inline void well (CDrawContext* ctx, const CRect& r)
{
	using namespace Theme;
	fillVertical (ctx, r, darken (Color::bgDeep, Grad::well), lighten (Color::bgDeep, Grad::well * 0.5));
}

// Neon text (UI_STYLE.md §6.18): soft halo (8 offset copies in `glow`) under the text in `body`.
inline void neonText (CDrawContext* ctx, const std::string& s, const CRect& r, CFontDesc* font,
                      const CColor& body, const CColor& glow, double glowAlpha, CHoriTxtAlign align = kCenterText)
{
	if (glowAlpha > 0.0)
	{
		const CColor g = Theme::withAlpha (glow, glowAlpha);
		for (CCoord d : {1.5, 0.75})
			for (auto [dx, dy] : {std::pair {-d, 0.0}, {d, 0.0}, {0.0, -d}, {0.0, d}})
			{
				CRect o = r;
				o.offset (dx, dy);
				text (ctx, s, o, font, g, align);
			}
	}
	text (ctx, s, r, font, body, align);
}

// A lit neon stroke along path p: wide saturated halo -> tube body -> thin hot core (bright middle).
inline void neonStroke (CDrawContext* ctx, CGraphicsPath* p, const Theme::Accent& a, CCoord width,
                        CCoord haloWidth, double haloAlpha)
{
	ctx->setFrameColor (Theme::withAlpha (a.neon, haloAlpha * 0.5));
	ctx->setLineWidth (haloWidth * 1.6);
	ctx->drawGraphicsPath (p, CDrawContext::kPathStroked);
	ctx->setFrameColor (Theme::withAlpha (a.neon, haloAlpha));
	ctx->setLineWidth (haloWidth);
	ctx->drawGraphicsPath (p, CDrawContext::kPathStroked);
	ctx->setFrameColor (a.neon);
	ctx->setLineWidth (width);
	ctx->drawGraphicsPath (p, CDrawContext::kPathStroked);
	ctx->setFrameColor (a.line);
	ctx->setLineWidth (width * 0.6);
	ctx->drawGraphicsPath (p, CDrawContext::kPathStroked);
	ctx->setFrameColor (a.core);
	ctx->setLineWidth (std::max<CCoord> (1.0, width * 0.28));
	ctx->drawGraphicsPath (p, CDrawContext::kPathStroked);
}

// Diamond marker (art-deco accent dot), centered on c, w = full width.
inline void diamond (CDrawContext* ctx, const CPoint& c, CCoord w, const CColor& color)
{
	auto p = path (ctx);
	p->beginSubpath (CPoint (c.x, c.y - w / 2));
	p->addLine (CPoint (c.x + w / 2, c.y));
	p->addLine (CPoint (c.x, c.y + w / 2));
	p->addLine (CPoint (c.x - w / 2, c.y));
	p->closeSubpath ();
	ctx->setFillColor (color);
	ctx->drawGraphicsPath (p, CDrawContext::kPathFilled);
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

// Logo mark (header + credits): pumpkin disc with a soft glow, a deeper ring and a dark core. r = the disc.
inline void logoMark (CDrawContext* ctx, const CRect& disc)
{
	const auto& a = Theme::Accents::pumpkin;
	CRect glow = disc;
	glow.extend (6, 6);
	auto pg = path (ctx);
	pg->addEllipse (glow);
	auto gg = gradient2 (Theme::withAlpha (a.fill, 0.35), Theme::withAlpha (a.fill, 0.0));
	ctx->fillRadialGradient (pg, *gg, disc.getCenter (), glow.getWidth () / 2);

	auto p = path (ctx);
	p->addEllipse (disc);
	ctx->setFillColor (a.fill);
	ctx->drawGraphicsPath (p, CDrawContext::kPathFilled);
	CRect ring = disc;
	ring.inset (0.75, 0.75);
	auto pr = path (ctx);
	pr->addEllipse (ring);
	ctx->setFrameColor (a.line);
	ctx->setLineWidth (1.5);
	ctx->drawGraphicsPath (pr, CDrawContext::kPathStroked);

	CRect core = disc;
	core.inset (disc.getWidth () * (6.5 / 22.0), disc.getHeight () * (6.5 / 22.0)); // header: 22 px disc, 6.5 px ring
	auto pc = path (ctx);
	pc->addEllipse (core);
	ctx->setFillColor (Theme::Color::bg);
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
