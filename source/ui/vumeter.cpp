#include "vumeter.h"
#include "../dsp/meter.h"
#include "drawing.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace VSTGUI;

namespace UptempoKick {

namespace V = Theme::Vu;
namespace C = Theme::Color;
using Dsp::Meter;

VuMeterView::VuMeterView (const CRect& size, std::string label_) : CView (size), label (std::move (label_))
{
	scaleFont = Theme::Font::make (Theme::Font::Role::VuScale);
	labelFont = Theme::Font::make (Theme::Font::Role::KnobLabelS);
	setMouseEnabled (false);
}

void VuMeterView::setLevel (double p, bool l)
{
	if (std::abs (p - pos) < 0.0005 && l == lamp)
		return;
	pos = p;
	lamp = l;
	invalid ();
}

CRect VuMeterView::faceRect () const
{
	const CRect& r = getViewSize ();
	return CRect (r.left + V::faceInset, r.top + V::lampArea, r.right - V::faceInset, r.bottom - V::labelArea);
}

void VuMeterView::draw (CDrawContext* ctx)
{
	// v0.16: Nixie BARGRAPH tube (UI_STYLE.md §6.15 + §6.18). Gunmetal bezel (no border), dark glass face,
	// a glass tube with an orange neon column rising from the bottom. Scale digits light up like nixie digits.
	namespace N = Theme::Nixie;
	ctx->setDrawMode (kAntiAliasing | kNonIntegralMode);
	const CRect& r = getViewSize ();
	const CRect face = faceRect ();
	const CCoord y0 = face.bottom - V::scalePad, y1 = face.top + V::scalePad; // -20 VU ... +3 VU
	auto yOf = [&] (double vu) { return y0 + (y1 - y0) * Meter::scalePos (vu); };
	const CCoord yZero = yOf (0.0);
	// pos 0 = at or below -20 VU -> the column is out (only the ghost wire shows).
	const double p = std::clamp (pos, 0.0, 1.0);
	const CCoord yLevel = y0 + (y1 - y0) * p;

	// Bezel = a card (§6.2), no halftone (small part), no border.
	Draw::dropShadow (ctx, r);
	Draw::surface (ctx, r, C::paper, Theme::Grad::card);

	// Peak lamp (top): a neon indicator bulb. Off = dark glass bead, on = red-orange glow.
	{
		const CPoint c (r.getCenter ().x, r.top + V::lampArea / 2);
		const CRect bulb (c.x - V::lampW / 2, c.y - V::lampH / 2, c.x + V::lampW / 2, c.y + V::lampH / 2);
		if (lamp)
		{
			CRect g = bulb;
			g.extend (10, 10);
			auto pg = Draw::path (ctx);
			pg->addEllipse (g);
			auto gg = Draw::gradient2 (Theme::withAlpha (N::hot, 0.6), Theme::withAlpha (N::hot, 0.0));
			ctx->fillRadialGradient (pg, *gg, c, g.getWidth () / 2);
		}
		auto pb = Draw::path (ctx);
		pb->addEllipse (bulb);
		if (lamp)
		{
			auto gb = Draw::gradient2 (N::core, N::hot);
			ctx->fillRadialGradient (pb, *gb, c, V::lampH / 2);
		}
		else // dark glass with a faint ghost of the unlit gas
		{
			auto gb = Draw::gradient2 (Theme::lerp (N::glass, N::ghost, 0.6), N::glass);
			ctx->fillRadialGradient (pb, *gb, c, V::lampH / 2);
		}
		// glass rim + highlight
		ctx->setFrameColor (Theme::withAlpha (CColor (255, 255, 255), 0.18));
		ctx->setLineWidth (1);
		ctx->drawGraphicsPath (pb, CDrawContext::kPathStroked);
	}

	// Face: dark glass panel (recessed), no border.
	Draw::fillVertical (ctx, face, N::glass, Theme::lighten (N::glass, 0.03));

	// Tube: glass cylinder (darker edges, slightly lighter middle).
	const CRect tube (face.left + V::tubeX, y1 - 6, face.left + V::tubeX + V::tubeWidth, y0 + 6);
	const CCoord cx = tube.getCenter ().x;
	{
		auto pt = Draw::path (ctx);
		pt->addRect (tube);
		auto gt = owned (CGradient::create ({{0.0, Theme::darken (N::glass, 0.5)},
		                                     {0.5, Theme::lighten (N::glass, 0.06)},
		                                     {1.0, Theme::darken (N::glass, 0.5)}}));
		ctx->fillLinearGradient (pt, *gt, CPoint (tube.left, tube.top), CPoint (tube.right, tube.top));
	}
	// Ghost cathode wire: the whole scale, unlit.
	Draw::fillRect (ctx, CRect (cx - V::wireWidth / 2, y1, cx + V::wireWidth / 2, y0), N::ghost);

	// Lit neon column, clipped to [level, bottom]. Above 0 VU it turns red-orange ("hot").
	if (p > 0.0)
	{
		auto column = [&] (CCoord top, CCoord bottom, const CColor& body) {
			if (bottom <= top)
				return;
			// halo (wide, soft) -> body -> hot core = bright in the middle, saturated at the edges
			Draw::fillRect (ctx, CRect (cx - V::glowWidth / 2, top - 2, cx + V::glowWidth / 2, bottom + 2),
			                Theme::withAlpha (N::glow, N::glowAlpha * 0.6));
			Draw::fillRect (ctx, CRect (cx - V::columnWidth, top - 1, cx + V::columnWidth, bottom + 1),
			                Theme::withAlpha (N::glow, N::glowAlpha));
			Draw::fillRect (ctx, CRect (cx - V::columnWidth / 2, top, cx + V::columnWidth / 2, bottom), body);
			Draw::fillRect (ctx, CRect (cx - V::columnWidth / 4, top, cx + V::columnWidth / 4, bottom),
			                Theme::lerp (body, N::core, 0.5));
			Draw::fillRect (ctx, CRect (cx - V::coreWidth / 2, top, cx + V::coreWidth / 2, bottom), N::core);
		};
		column (std::max (yLevel, yZero), y0, N::tube);
		if (yLevel < yZero)
			column (yLevel, yZero, N::hot);
		// Bright tip: the glow is strongest where the discharge ends.
		CRect tip (cx - V::glowWidth / 2, yLevel - 6, cx + V::glowWidth / 2, yLevel + 6);
		auto ptip = Draw::path (ctx);
		ptip->addEllipse (tip);
		auto gtip = Draw::gradient2 (Theme::withAlpha (N::core, 0.55), Theme::withAlpha (N::glow, 0.0));
		ctx->fillRadialGradient (ptip, *gtip, CPoint (cx, yLevel), V::glowWidth / 2);
		// Anode mesh: fine dark lines across the lit part.
		ctx->setLineWidth (1);
		ctx->setFrameColor (Theme::withAlpha (N::glass, N::meshAlpha));
		for (CCoord y = y0 - 1.5; y > yLevel; y -= N::meshStep)
			ctx->drawLine (CPoint (cx - V::columnWidth / 2, y), CPoint (cx + V::columnWidth / 2, y));
	}

	// Glass reflection: a thin vertical highlight on the left of the tube.
	Draw::fillRect (ctx, CRect (tube.left + 2, tube.top + 2, tube.left + 3.5, tube.bottom - 2),
	                Theme::withAlpha (CColor (255, 255, 255), N::glassAlpha));

	// Scale: ticks + nixie digits. A mark lights up once the column reaches it; above = dim ghost.
	ctx->setLineStyle (CLineStyle (CLineStyle::kLineCapButt, CLineStyle::kLineJoinMiter));
	auto isLabeled = [] (double v) {
		for (double l : V::labeled)
			if (l == v)
				return true;
		return false;
	};
	const CCoord tickX = tube.right + V::tickGap; // ticks grow right from here
	for (double v : V::marks)
	{
		const bool major = isLabeled (v);
		const CCoord y = yOf (v);
		const bool lit = p > 0.0 && yLevel <= y + 0.5;
		const CColor on = v > 0 ? N::hot : N::tube;
		const CColor col = lit ? on : Theme::withAlpha (v > 0 ? Theme::darken (N::hot, 0.45) : N::ghost, 1.0);
		ctx->setFrameColor (col);
		ctx->setLineWidth (major ? 1.5 : 1.0);
		ctx->drawLine (CPoint (tickX, y), CPoint (tickX + (major ? V::tickMajor : V::tickMinor), y));
		if (major)
		{
			char buf[8];
			std::snprintf (buf, sizeof (buf), v > 0 ? "+%d" : "%d", static_cast<int> (std::abs (v)));
			const CRect tr (tickX + V::tickMajor + 1, y - 6, r.right - 2, y + 6);
			if (lit)
				Draw::neonText (ctx, buf, tr, scaleFont, Theme::lerp (on, N::core, 0.45), N::glow, N::glowAlpha, kLeftText);
			else
				Draw::text (ctx, buf, tr, scaleFont, Theme::withAlpha (col, N::ghostTextAlpha + 0.3), kLeftText);
		}
	}

	// Channel label under the face: a lit nixie letter.
	Draw::neonText (ctx, label, CRect (r.left, face.bottom + 4, r.right, r.bottom - 4), labelFont,
	                Theme::lerp (N::tube, N::core, 0.35), N::glow, N::glowAlpha);
	setDirty (false);
}

} // namespace UptempoKick
