#include "knob.h"
#include "drawing.h"

#include "vstgui/lib/animation/animations.h"
#include "vstgui/lib/animation/timingfunctions.h"
#include "vstgui/lib/cframe.h"
#include "vstgui/lib/events.h"

#include <algorithm>
#include <chrono>
#include <cmath>

using namespace VSTGUI;

namespace UptempoKick {

namespace K = Theme::Knob;
namespace C = Theme::Color;

KnobView::KnobView (const CRect& cell, IControlListener* listener, int32_t tag, std::string label_,
                    std::string techName_, Theme::Accent accent_, const Theme::KnobStyle& style_,
                    Formatter formatter_, Zone zone_)
: CControl (cell, listener, tag)
, label (std::move (label_))
, techName (std::move (techName_))
, accent (accent_)
, style (style_)
, formatter (std::move (formatter_))
, zone (zone_)
{
	labelFont = Theme::Font::make (style.labelFont);
	valueFont = Theme::Font::make (style.valueFont);
	techFont = Theme::Font::make (style.techFont);
	setWantsFocus (false);
}

CPoint KnobView::knobCenter () const
{
	const CRect& r = getViewSize ();
	return CPoint (r.getCenter ().x, r.top + style.labelHeight + style.gap + style.diameter / 2);
}

void KnobView::draw (CDrawContext* ctx)
{
	ctx->setDrawMode (kAntiAliasing | kNonIntegralMode);

	const CRect& r = getViewSize ();
	const CPoint c = knobCenter ();
	const float v = std::clamp (getValueNormalized (), 0.f, 1.f);
	const double a0 = K::startAngle;
	const double aV = K::startAngle + K::sweepAngle * v;
	const double glowBoost = 1.0 + (K::hoverGlowBoost - 1.0) * hover;

	CRect arcRect (c.x - style.arcRadius, c.y - style.arcRadius, c.x + style.arcRadius, c.y + style.arcRadius);

	// --- Label -----------------------------------------------------------------------------
	CRect labelRect (r.left, r.top, r.right, r.top + style.labelHeight);
	Draw::text (ctx, label, labelRect, labelFont, Theme::lerp (C::textSecondary, C::textPrimary, hover));

	// --- Track (empty arc) ---------------------------------------------------------------------
	ctx->setLineStyle (CLineStyle (CLineStyle::kLineCapRound, CLineStyle::kLineJoinRound));
	{
		auto p = Draw::path (ctx);
		p->addArc (arcRect, a0, a0 + K::sweepAngle, true);
		ctx->setFrameColor (C::track);
		ctx->setLineWidth (style.arcWidth);
		ctx->drawGraphicsPath (p, CDrawContext::kPathStroked);
	}

	// --- Expert zone: lighter track part (under the value arc) -----------------------------------
	const double zA = K::startAngle + K::sweepAngle * zone.lo;
	const double zB = K::startAngle + K::sweepAngle * zone.hi;
	if (zone.valid ())
	{
		auto p = Draw::path (ctx);
		p->addArc (arcRect, zA, zB, true);
		ctx->setFrameColor (C::zoneTrack);
		ctx->setLineWidth (style.arcWidth);
		ctx->drawGraphicsPath (p, CDrawContext::kPathStroked);
	}

	if (v > 0.001f)
	{
		// --- Glow: wide, transparent copies of the value arc ---------------------------------
		const CColor glowColor = accent.at (0.5 * v);
		const CCoord widths[2] = {style.glow2, style.glow1};
		const double alphas[2] = {K::glowAlpha2, K::glowAlpha1};
		for (int i = 0; i < 2; ++i)
		{
			auto p = Draw::path (ctx);
			p->addArc (arcRect, a0, aV, true);
			ctx->setFrameColor (Theme::withAlpha (glowColor, alphas[i] * glowBoost));
			ctx->setLineWidth (widths[i]);
			ctx->drawGraphicsPath (p, CDrawContext::kPathStroked);
		}

		// --- Value arc with sweep gradient (small segments, color follows the angle) ---------
		ctx->setLineStyle (CLineStyle (CLineStyle::kLineCapButt, CLineStyle::kLineJoinRound));
		ctx->setLineWidth (style.arcWidth);
		const double stepDeg = 3.0;
		for (double s = a0; s < aV; s += stepDeg)
		{
			const double e = std::min (s + stepDeg + 0.6, aV); // tiny overlap hides seams
			const double t = (s - a0) / K::sweepAngle;
			auto p = Draw::path (ctx);
			p->addArc (arcRect, s, e, true);
			ctx->setFrameColor (accent.at (t));
			ctx->drawGraphicsPath (p, CDrawContext::kPathStroked);
		}
		// Round end caps.
		const CCoord capR = style.arcWidth / 2;
		for (auto [angle, t] : {std::pair {a0, 0.0}, std::pair {aV, double (v)}})
		{
			const CPoint pt = Draw::polar (c, style.arcRadius, angle);
			auto p = Draw::path (ctx);
			p->addEllipse (CRect (pt.x - capR, pt.y - capR, pt.x + capR, pt.y + capR));
			ctx->setFillColor (accent.at (t));
			ctx->drawGraphicsPath (p, CDrawContext::kPathFilled);
		}
	}

	// --- Expert zone: thin arc just outside the ring (on top of the glow) --------------------------
	// Outside the zone: muted. Inside: green, with a soft glow that pulses (all knobs in sync).
	if (zone.valid ())
	{
		const CCoord rz = style.arcRadius + style.arcWidth / 2 + style.zoneGap + style.zoneWidth / 2;
		CRect zr (c.x - rz, c.y - rz, c.x + rz, c.y + rz);
		ctx->setLineStyle (CLineStyle (CLineStyle::kLineCapRound, CLineStyle::kLineJoinRound));
		auto stroke = [&] (const CColor& color, CCoord width) {
			auto p = Draw::path (ctx);
			p->addArc (zr, zA, zB, true);
			ctx->setFrameColor (color);
			ctx->setLineWidth (width);
			ctx->drawGraphicsPath (p, CDrawContext::kPathStroked);
		};
		if (inZone ())
		{
			using namespace std::chrono;
			const double t = duration<double> (steady_clock::now ().time_since_epoch ()).count ();
			const double pulse = 0.5 + 0.5 * std::sin (2.0 * 3.14159265358979 * t / K::zonePulsePeriodS); // 0..1
			auto mix = [pulse] (double lo, double hi) { return lo + (hi - lo) * pulse; };
			stroke (Theme::withAlpha (C::zoneActive, mix (K::zoneGlowAlphaMin, K::zoneGlowAlphaMax)),
			        style.zoneWidth * K::zoneGlowWidthFactor);
			stroke (Theme::withAlpha (C::zoneActive, mix (K::zoneCoreAlphaMin, K::zoneCoreAlphaMax)), style.zoneWidth);
		}
		else
			stroke (C::zoneMark, style.zoneWidth);
	}

	// --- Body ----------------------------------------------------------------------------------
	const CCoord bodyR = style.diameter * K::bodyRatio / 2;
	CRect bodyRect (c.x - bodyR, c.y - bodyR, c.x + bodyR, c.y + bodyR);
	{
		// Shadow under the body.
		for (int i = 1; i <= 3; ++i)
		{
			CRect s = bodyRect;
			s.offset (0, 1.5 * i);
			s.extend (i, i);
			auto p = Draw::path (ctx);
			p->addEllipse (s);
			ctx->setFillColor (Theme::withAlpha (C::shadow, 0.14));
			ctx->drawGraphicsPath (p, CDrawContext::kPathFilled);
		}
		// Body fill: light from top-left.
		auto p = Draw::path (ctx);
		p->addEllipse (bodyRect);
		auto g = Draw::gradient2 (Theme::lerp (C::surfaceHi, C::textMuted, 0.18), C::surface);
		ctx->fillRadialGradient (p, *g, CPoint (c.x - bodyR * 0.35, c.y - bodyR * 0.45), bodyR * 1.6);

		CRect b = bodyRect;
		b.inset (0.5, 0.5);
		auto pb = Draw::path (ctx);
		pb->addEllipse (b);
		ctx->setFrameColor (C::border);
		ctx->setLineWidth (1);
		ctx->drawGraphicsPath (pb, CDrawContext::kPathStroked);

		// Thin light rim on the top half.
		auto ph = Draw::path (ctx);
		CRect hr = bodyRect;
		hr.inset (1.5, 1.5);
		ph->addArc (hr, 200, 340, true);
		ctx->setFrameColor (Theme::withAlpha (C::textPrimary, 0.10));
		ctx->drawGraphicsPath (ph, CDrawContext::kPathStroked);
	}

	// --- Pointer dot -------------------------------------------------------------------------
	{
		const CPoint pt = Draw::polar (c, bodyR * 0.70, aV);
		const CCoord glowR = style.pointerDot * (1.4 + 0.4 * hover);
		auto pg = Draw::path (ctx);
		pg->addEllipse (CRect (pt.x - glowR, pt.y - glowR, pt.x + glowR, pt.y + glowR));
		ctx->setFillColor (Theme::withAlpha (accent.at (v), 0.30 * glowBoost));
		ctx->drawGraphicsPath (pg, CDrawContext::kPathFilled);

		const CCoord dotR = style.pointerDot / 2;
		auto pd = Draw::path (ctx);
		pd->addEllipse (CRect (pt.x - dotR, pt.y - dotR, pt.x + dotR, pt.y + dotR));
		ctx->setFillColor (C::textPrimary);
		ctx->drawGraphicsPath (pd, CDrawContext::kPathFilled);
	}

	// --- Value + tech name ---------------------------------------------------------------------
	const CCoord valueTop = r.top + style.labelHeight + style.gap + style.diameter + style.gap;
	CRect valueRect (r.left, valueTop, r.right, valueTop + style.valueHeight);
	const bool outside = zone.valid () && !zone.contains (v); // beyond the expert range
	Draw::text (ctx, formatter ? formatter (v) : std::string (), valueRect, valueFont,
	            outside ? C::zoneOutside : C::textPrimary);
	CRect techRect (r.left, valueRect.bottom, r.right, valueRect.bottom + style.techHeight);
	Draw::text (ctx, techName, techRect, techFont, C::textMuted);

	setDirty (false);
}

// --- Interaction (UI_STYLE.md §6.3) ---------------------------------------------------------

void KnobView::setValueFromUser (float v)
{
	v = std::clamp (v, 0.f, 1.f);
	if (v == getValueNormalized ())
		return;
	setValueNormalized (v);
	valueChanged (); // -> editor -> controller -> host
	invalid ();
}

void KnobView::onMouseDownEvent (MouseDownEvent& event)
{
	if (!event.buttonState.isLeft ())
		return;

	const bool reset = event.clickCount >= 2 || event.modifiers.has (ModifierKey::Control);
	if (reset)
	{
		beginEdit ();
		setValueFromUser (getDefaultValue ());
		endEdit ();
		event.consumed = true;
		event.ignoreFollowUpMoveAndUpEvents (true);
		return;
	}

	dragging = true;
	lastY = event.mousePosition.y;
	beginEdit ();
	animateHover (1.f);
	event.consumed = true;
}

void KnobView::onMouseMoveEvent (MouseMoveEvent& event)
{
	if (!dragging)
		return;
	const CCoord dy = lastY - event.mousePosition.y; // up = more
	lastY = event.mousePosition.y;
	double sens = 1.0 / K::dragPixelsFullRange;
	if (event.modifiers.has (ModifierKey::Shift))
		sens *= K::fineFactor;
	setValueFromUser (static_cast<float> (getValueNormalized () + dy * sens));
	event.consumed = true;
}

void KnobView::onMouseUpEvent (MouseUpEvent& event)
{
	if (!dragging)
		return;
	dragging = false;
	endEdit ();
	if (!mouseInside)
		animateHover (0.f);
	event.consumed = true;
}

void KnobView::onMouseCancelEvent (MouseCancelEvent& event)
{
	if (dragging)
	{
		dragging = false;
		endEdit ();
	}
	animateHover (0.f);
	event.consumed = true;
}

void KnobView::onMouseEnterEvent (MouseEnterEvent& event)
{
	mouseInside = true;
	animateHover (1.f);
	event.consumed = true;
}

void KnobView::onMouseExitEvent (MouseExitEvent& event)
{
	mouseInside = false;
	if (!dragging)
		animateHover (0.f);
	event.consumed = true;
}

void KnobView::onMouseWheelEvent (MouseWheelEvent& event)
{
	if (event.deltaY == 0)
		return;
	double step = K::wheelStep * (event.deltaY > 0 ? 1 : -1);
	if (event.modifiers.has (ModifierKey::Shift))
		step *= K::fineFactor;
	beginEdit ();
	setValueFromUser (static_cast<float> (getValueNormalized () + step));
	endEdit ();
	event.consumed = true;
}

void KnobView::animateHover (float target)
{
	if (!isAttached ())
	{
		hover = target;
		return;
	}
	const float from = hover;
	addAnimation ("hover",
	              new Animation::FuncAnimation (
	                  [] (CView*, IdStringPtr) {},
	                  [this, from, target] (CView*, IdStringPtr, float pos) {
		                  hover = from + (target - from) * pos;
		                  invalid ();
	                  },
	                  [this, target] (CView*, IdStringPtr, bool canceled) {
		                  if (canceled)
			                  return;
		                  hover = target;
		                  invalid ();
	                  }),
	              new Animation::LinearTimingFunction (K::hoverFadeMs));
}

bool KnobView::removed (CView* parent)
{
	removeAllAnimations ();
	return CControl::removed (parent);
}

} // namespace UptempoKick
