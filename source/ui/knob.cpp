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
	const bool ghost = !getMouseEnabled (); // placeholder: track + body only, muted text

	CRect arcRect (c.x - style.arcRadius, c.y - style.arcRadius, c.x + style.arcRadius, c.y + style.arcRadius);

	// --- Label -----------------------------------------------------------------------------
	CRect labelRect (r.left, r.top, r.right, r.top + style.labelHeight);
	if (style.labelHeight > 0) // dial style (CAPACITOR OUTPUT): ring only
		Draw::text (ctx, label, labelRect, labelFont,
		            ghost || muted ? C::inkMuted : Theme::lerp (C::inkSoft, C::ink, hover));

	auto arc = [&] (const CRect& rect, double from, double to, const CColor& color, CCoord width) {
		auto p = Draw::path (ctx);
		p->addArc (rect, from, to, true);
		ctx->setFrameColor (color);
		ctx->setLineWidth (width);
		ctx->drawGraphicsPath (p, CDrawContext::kPathStroked);
	};

	// --- Track (empty arc) + expert-zone part of it. Butt caps = straight ends (Capacitor theme). ---------
	ctx->setLineStyle (CLineStyle (CLineStyle::kLineCapButt, CLineStyle::kLineJoinMiter));
	arc (arcRect, a0, a0 + K::sweepAngle, C::paperShade, style.arcWidth);
	const double zA = K::startAngle + K::sweepAngle * zone.lo;
	const double zB = K::startAngle + K::sweepAngle * zone.hi;
	if (zone.valid ())
		arc (arcRect, zA, zB, C::zoneTrack, style.arcWidth);

	// --- Regulator ticks just outside the ring (OUTPUT dial) -------------------------------------
	for (size_t i = 0; i < ticks.size (); ++i)
	{
		namespace R = Theme::Regulator;
		const bool major = static_cast<int> (i) == majorTick;
		const double ang = K::startAngle + K::sweepAngle * ticks[i];
		const CCoord r0 = style.arcRadius + style.arcWidth / 2 + R::tickGap;
		auto p = Draw::path (ctx);
		p->beginSubpath (Draw::polar (c, r0, ang));
		p->addLine (Draw::polar (c, r0 + (major ? R::tickLenMajor : R::tickLen), ang));
		ctx->setFrameColor (major ? C::ink : C::inkMuted);
		ctx->setLineWidth (major ? 2 : 1.25);
		ctx->drawGraphicsPath (p, CDrawContext::kPathStroked);
	}

	// --- Value: pastel halo (the "electric" glow) + solid line arc -------------------------------
	if (v > 0.001f && !ghost && muted) // muted: plain line, no glow
		arc (arcRect, a0, aV, C::inkMuted, style.arcWidth);
	else if (v > 0.001f && !ghost)
	{
		// Neon tube (v0.16): saturated halo -> tube -> hot pale core = bright in the middle.
		auto p = Draw::path (ctx);
		p->addArc (arcRect, a0, aV, true);
		Draw::neonStroke (ctx, p, accent, style.arcWidth, style.glow1, std::min (1.0, K::glowAlpha * glowBoost));
	}

	// --- Expert zone: thin arc just outside the ring ------------------------------------------------
	// Outside the zone: muted. Inside: mint line, with a soft mint glow that pulses (all knobs in sync).
	if (zone.valid ())
	{
		const CCoord rz = style.arcRadius + style.arcWidth / 2 + style.zoneGap + style.zoneWidth / 2;
		CRect zr (c.x - rz, c.y - rz, c.x + rz, c.y + rz);
		if (inZone ())
		{
			using namespace std::chrono;
			const double t = duration<double> (steady_clock::now ().time_since_epoch ()).count ();
			const double pulse = 0.5 + 0.5 * std::sin (2.0 * 3.14159265358979 * t / K::zonePulsePeriodS); // 0..1
			auto mix = [pulse] (double lo, double hi) { return lo + (hi - lo) * pulse; };
			arc (zr, zA, zB, Theme::withAlpha (C::zoneGlow, mix (K::zoneGlowAlphaMin, K::zoneGlowAlphaMax)),
			     style.zoneWidth * K::zoneGlowWidthFactor);
			arc (zr, zA, zB, Theme::withAlpha (C::zoneActive, mix (K::zoneCoreAlphaMin, K::zoneCoreAlphaMax)),
			     style.zoneWidth);
		}
		else
			arc (zr, zA, zB, C::zoneMark, style.zoneWidth);
	}

	// --- Body: raised disc (radial top-left light) with a drop shadow, thin rim -------------------------------------------
	const CCoord bodyR = style.diameter * K::bodyRatio / 2;
	CRect bodyRect (c.x - bodyR, c.y - bodyR, c.x + bodyR, c.y + bodyR);
	{
		Draw::dropShadow (ctx, bodyRect, Theme::Shadow::smallDx, Theme::Shadow::smallDy, true);
		Draw::knobBody (ctx, bodyRect, C::paperHi);

		CRect b = bodyRect;
		b.inset (0.5, 0.5);
		auto pb = Draw::path (ctx);
		pb->addEllipse (b);
		ctx->setFrameColor (Theme::lerp (C::edge, C::ink, hover));
		ctx->setLineWidth (1);
		ctx->drawGraphicsPath (pb, CDrawContext::kPathStroked);
	}

	// --- Pointer: ink line from the inside to near the rim ----------------------------------------
	if (!ghost)
	{
		auto p = Draw::path (ctx);
		p->beginSubpath (Draw::polar (c, bodyR * K::pointerFrom, aV));
		p->addLine (Draw::polar (c, bodyR * K::pointerTo, aV));
		ctx->setLineStyle (CLineStyle (CLineStyle::kLineCapButt, CLineStyle::kLineJoinMiter));
		ctx->setLineWidth (K::pointerWidth);
		ctx->setFrameColor (C::ink);
		ctx->drawGraphicsPath (p, CDrawContext::kPathStroked);
	}

	// --- Value + tech name ---------------------------------------------------------------------
	const CCoord valueTop = r.top + style.labelHeight + style.gap + style.diameter + style.gap;
	if (style.valueHeight <= 0) // dial style: the value lives in a visor next to it
	{
		setDirty (false);
		return;
	}
	CRect valueRect (r.left, valueTop, r.right, valueTop + style.valueHeight);
	const bool outside = zone.valid () && (forcedOutside || !zone.contains (v)); // beyond the expert range
	Draw::text (ctx, formatter ? formatter (v) : std::string (), valueRect, valueFont,
	            ghost || muted ? C::inkMuted : outside ? C::zoneOutside : C::ink);
	CRect techRect (r.left, valueRect.bottom, r.right, valueRect.bottom + style.techHeight);
	Draw::text (ctx, techName, techRect, techFont, C::inkMuted);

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
