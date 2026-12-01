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
	ctx->setDrawMode (kAntiAliasing | kNonIntegralMode);
	const CRect& r = getViewSize ();
	const CRect face = faceRect ();
	const CCoord y0 = face.bottom - V::scalePad, y1 = face.top + V::scalePad; // -20 VU ... +3 VU
	auto yOf = [&] (double vu) { return y0 + (y1 - y0) * Meter::scalePos (vu); };

	// Bezel = a card (§6.2), no halftone (small part).
	Draw::dropShadow (ctx, r);
	Draw::surface (ctx, r, C::paper, Theme::Grad::card);
	Draw::strokeRect (ctx, r, C::paperEdge);

	// Peak lamp (top): dark glass bead, lit = rose glow.
	{
		const CPoint c (r.getCenter ().x, r.top + V::lampArea / 2);
		const CCoord h = V::lampSize / 2;
		const CRect bead (c.x - h, c.y - h, c.x + h, c.y + h);
		if (lamp)
		{
			CRect g = bead;
			g.extend (8, 8);
			auto pg = Draw::path (ctx);
			pg->addEllipse (g);
			auto gg = Draw::gradient2 (Theme::withAlpha (V::lampOn, 0.55), Theme::withAlpha (V::lampOn, 0.0));
			ctx->fillRadialGradient (pg, *gg, c, g.getWidth () / 2);
		}
		Draw::knobBody (ctx, bead, lamp ? V::lampOn : V::lampOff);
		auto pr = Draw::path (ctx);
		CRect rim = bead;
		rim.inset (0.5, 0.5);
		pr->addEllipse (rim);
		ctx->setFrameColor (C::edge);
		ctx->setLineWidth (1);
		ctx->drawGraphicsPath (pr, CDrawContext::kPathStroked);
	}

	// Face: backlit amber, bright in the middle (3-stop vertical gradient) + a thin dark frame.
	{
		auto p = Draw::path (ctx);
		p->addRect (face);
		auto g = owned (CGradient::create ({{0.0, V::faceEnd}, {0.5, V::faceMid}, {1.0, V::faceEnd}}));
		ctx->fillLinearGradient (p, *g, CPoint (face.left, face.top), CPoint (face.left, face.bottom));
	}

	// Red zone: band on the right edge from 0 VU to the top.
	const CCoord tickX = face.right - 3; // ticks grow left from here
	Draw::fillRect (ctx, CRect (tickX - V::redWidth, yOf (Meter::kVuMax), tickX, yOf (0.0)), V::redZone);

	// Ticks + numbers.
	ctx->setLineStyle (CLineStyle (CLineStyle::kLineCapButt, CLineStyle::kLineJoinMiter));
	auto isLabeled = [] (double v) {
		for (double l : V::labeled)
			if (l == v)
				return true;
		return false;
	};
	for (double v : V::marks)
	{
		const bool major = isLabeled (v);
		const CCoord y = yOf (v);
		const CColor col = v > 0 ? V::redZone : V::faceInk;
		ctx->setFrameColor (col);
		ctx->setLineWidth (major ? 1.5 : 1.0);
		ctx->drawLine (CPoint (tickX - (major ? V::tickMajor : V::tickMinor), y), CPoint (tickX, y));
		if (major)
		{
			char buf[8];
			std::snprintf (buf, sizeof (buf), v > 0 ? "+%d" : "%d", static_cast<int> (std::abs (v)));
			Draw::text (ctx, buf, CRect (face.left + 1, y - 6, tickX - V::tickMajor - 2, y + 6), scaleFont, col,
			            kRightText);
		}
	}
	{
		// "VU" in the big gap between -20 and -10 (the scale is linear in amplitude).
		const CCoord y = (yOf (-20.0) + yOf (-10.0)) / 2;
		Draw::text (ctx, "VU", CRect (face.left, y - 7, face.right, y + 7), labelFont, Theme::withAlpha (V::faceInk, 0.55));
	}

	// Pointer: an ink bar across the face (edgewise meter), with a soft shadow under it.
	{
		// pos 0 = at or below -20 VU -> the needle rests a little under the -20 tick (keeps the "20" readable).
		const CCoord y = pos <= 0.0 ? y0 + V::restDrop : y0 + (y1 - y0) * std::min (pos, 1.0);
		Draw::fillRect (ctx, CRect (face.left + 2, y + 1, face.right - 2, y + 1 + V::pointerWidth),
		                Theme::withAlpha (C::shadow, V::pointerShadowAlpha));
		Draw::fillRect (ctx, CRect (face.left + 2, y - V::pointerWidth / 2, face.right - 2, y + V::pointerWidth / 2),
		                V::faceInk);
	}

	// Glass: a faint reflection over the top third, then the frame.
	Draw::fillVertical (ctx, CRect (face.left, face.top, face.right, face.top + face.getHeight () / 3),
	                    Theme::withAlpha (CColor (255, 255, 255), V::glossAlpha), Theme::withAlpha (CColor (255, 255, 255), 0.0));
	Draw::strokeRect (ctx, face, Theme::withAlpha (C::shadow, 0.6));

	// Channel label under the face.
	Draw::text (ctx, label, CRect (r.left, face.bottom + 4, r.right, r.bottom - 4), labelFont, C::inkSoft);
	setDirty (false);
}

} // namespace UptempoKick
