#include "selector.h"
#include "drawing.h"

#include "vstgui/lib/events.h"

#include <algorithm>
#include <cmath>

using namespace VSTGUI;

namespace UptempoKick {

namespace C = Theme::Color;
namespace S = Theme::Size;

SelectorView::SelectorView (const CRect& size, IControlListener* listener, int32_t tag, std::string label_,
                            std::vector<std::string> options_, Theme::Accent accent_)
: CControl (size, listener, tag), label (std::move (label_)), options (std::move (options_)), accent (accent_)
{
	labelFont = Theme::Font::make (Theme::Font::Role::SelectorLabel);
	valueFont = Theme::Font::make (label.empty () ? Theme::Font::Role::Pill : Theme::Font::Role::SelectorValue);
	setWantsFocus (false);
}

void SelectorView::setEdited (bool e)
{
	if (e == edited)
		return;
	edited = e;
	invalid ();
}

int SelectorView::index () const
{
	const int n = static_cast<int> (options.size ());
	if (n <= 1)
		return 0;
	return std::clamp (static_cast<int> (std::floor (getValueNormalized () * (n - 1) + 0.5)), 0, n - 1);
}

static void chevron (CDrawContext* ctx, CPoint c, bool right, const CColor& color)
{
	auto p = Draw::path (ctx);
	const CCoord w = 3, h = 4;
	if (right)
	{
		p->beginSubpath (CPoint (c.x - w / 2, c.y - h));
		p->addLine (CPoint (c.x + w / 2, c.y));
		p->addLine (CPoint (c.x - w / 2, c.y + h));
	}
	else
	{
		p->beginSubpath (CPoint (c.x + w / 2, c.y - h));
		p->addLine (CPoint (c.x - w / 2, c.y));
		p->addLine (CPoint (c.x + w / 2, c.y + h));
	}
	ctx->setLineStyle (CLineStyle (CLineStyle::kLineCapRound, CLineStyle::kLineJoinRound));
	ctx->setLineWidth (1.5);
	ctx->setFrameColor (color);
	ctx->drawGraphicsPath (p, CDrawContext::kPathStroked);
}

void SelectorView::draw (CDrawContext* ctx)
{
	ctx->setDrawMode (kAntiAliasing | kNonIntegralMode);
	const CRect& r = getViewSize ();
	const bool active = getMouseEnabled ();

	CRect pill = r; // compact: the pill is the whole view
	if (!label.empty ())
	{
		CRect lr (r.left, r.top, r.right, r.top + S::selectorLabel - 2);
		Draw::text (ctx, label, lr, labelFont, C::inkSoft);
		pill = CRect (r.left, r.top + S::selectorLabel, r.right, r.top + S::selectorLabel + S::selectorHeight);
	}
	// Raised paper slip: small drop shadow, paperHi, ink edge (accent line on hover).
	Draw::dropShadow (ctx, pill, Theme::Shadow::smallDx, Theme::Shadow::smallDy);
	Draw::raised (ctx, pill);
	Draw::strokeRect (ctx, pill, hovered && active ? accent.line : C::edge);

	// Diamond accent marker on the left = "this is a switch of the <accent> family".
	Draw::diamond (ctx, CPoint (pill.left + 14, pill.getCenter ().y), S::marker, active ? accent.line : C::inkMuted);

	std::string value = options.empty () ? std::string () : options[index ()];
	if (edited)
		value += "  \xE2\x80\xA2"; // "  •"
	CRect vr = pill;
	vr.left += 18;
	vr.right -= 14;
	Draw::text (ctx, value, vr, valueFont, active ? C::ink : C::inkMuted);

	if (active && (options.size () > 1 || edited)) // 1 option: chevron only when a click reloads it
		chevron (ctx, CPoint (pill.right - 14, pill.getCenter ().y), true, hovered ? C::ink : C::inkMuted);
	setDirty (false);
}

void SelectorView::step (int delta)
{
	const int n = static_cast<int> (options.size ());
	if (n <= 1)
		return;
	const int i = ((index () + delta) % n + n) % n; // wrap around
	beginEdit ();
	setValueNormalized (static_cast<float> (i) / static_cast<float> (n - 1));
	valueChanged ();
	endEdit ();
	invalid ();
}

void SelectorView::onMouseDownEvent (MouseDownEvent& event)
{
	if (!event.buttonState.isLeft ())
		return;
	const CRect& r = getViewSize ();
	if (options.size () == 1) // single preset: a click reloads it (listener sees valueChanged)
	{
		beginEdit ();
		setValueNormalized (0.f);
		valueChanged ();
		endEdit ();
		invalid ();
	}
	else
		step (event.mousePosition.x < r.left + r.getWidth () * 0.3 ? -1 : 1);
	event.consumed = true;
	event.ignoreFollowUpMoveAndUpEvents (true);
}

void SelectorView::onMouseWheelEvent (MouseWheelEvent& event)
{
	if (event.deltaY == 0)
		return;
	step (event.deltaY > 0 ? -1 : 1);
	event.consumed = true;
}

void SelectorView::onMouseEnterEvent (MouseEnterEvent& event)
{
	hovered = true;
	invalid ();
	event.consumed = true;
}

void SelectorView::onMouseExitEvent (MouseExitEvent& event)
{
	hovered = false;
	invalid ();
	event.consumed = true;
}

// ---------------------------------------------------------------------------------------------
TabBar::TabBar (const CRect& size, IControlListener* listener, int32_t tag, std::vector<std::string> tabs_,
                std::vector<CCoord> widths_, Theme::Accent accent_)
: CControl (size, listener, tag), tabs (std::move (tabs_)), widths (std::move (widths_)), accent (accent_)
{
	font = Theme::Font::make (Theme::Font::Role::Tab);
	setWantsFocus (false);
}

int TabBar::index () const
{
	const int n = static_cast<int> (tabs.size ());
	return n <= 1 ? 0 : std::clamp (static_cast<int> (std::floor (getValueNormalized () * (n - 1) + 0.5)), 0, n - 1);
}

void TabBar::setLit (bool l)
{
	if (l != lit)
	{
		lit = l;
		invalid ();
	}
}

CRect TabBar::segment (int i) const
{
	const CRect& r = getViewSize ();
	const int n = static_cast<int> (tabs.size ());
	if (static_cast<int> (widths.size ()) != n)
	{
		const CCoord w = r.getWidth () / n;
		return CRect (r.left + w * i, r.top, r.left + w * (i + 1), r.bottom);
	}
	CCoord x = r.left;
	for (int k = 0; k < i; ++k)
		x += widths[k];
	return CRect (x, r.top, x + widths[i], r.bottom);
}

void TabBar::draw (CDrawContext* ctx)
{
	ctx->setDrawMode (kAntiAliasing | kNonIntegralMode);
	const CRect& r = getViewSize ();
	Draw::well (ctx, r); // dark slot, on the header bg and on paper alike

	const int n = static_cast<int> (tabs.size ());
	for (int i = 0; i < n; ++i)
	{
		CRect seg = segment (i);
		seg.inset (3, 3);
		const bool on = lit && i == index ();
		if (on)
		{
			Draw::raised (ctx, seg); // active = a raised slip in the slot
			const CCoord cx = seg.getCenter ().x;
			Draw::fillRect (ctx, CRect (cx - 10, seg.bottom - 3, cx + 10, seg.bottom - 1), accent.line);
		}
		Draw::text (ctx, tabs[i], seg, font, on ? C::ink : C::textOnBgMuted);
	}
	setDirty (false);
}

void TabBar::onMouseDownEvent (MouseDownEvent& event)
{
	if (!event.buttonState.isLeft ())
		return;
	const int n = static_cast<int> (tabs.size ());
	int i = n - 1;
	for (int k = 0; k < n; ++k)
		if (event.mousePosition.x < segment (k).right)
		{
			i = k;
			break;
		}
	if (i != index () || !lit)
	{
		lit = true;
		beginEdit (); // = a full edit when the tag is a parameter (OTT stage, Shape)
		setValueNormalized (n <= 1 ? 0.f : static_cast<float> (i) / static_cast<float> (n - 1));
		valueChanged ();
		endEdit ();
		invalid ();
	}
	event.consumed = true;
	event.ignoreFollowUpMoveAndUpEvents (true);
}

// ---------------------------------------------------------------------------------------------
ResetButton::ResetButton (const CRect& size, IControlListener* listener, int32_t tag)
: CControl (size, listener, tag)
{
	font = Theme::Font::make (Theme::Font::Role::Pill);
	setWantsFocus (false);
}

void ResetButton::draw (CDrawContext* ctx)
{
	ctx->setDrawMode (kAntiAliasing | kNonIntegralMode);
	const CRect& r = getViewSize ();
	const auto& warn = Theme::Accents::rose;

	// Paper slip on the dark header. Armed = rose fill + rose line edge.
	Draw::dropShadow (ctx, r, Theme::Shadow::smallDx, Theme::Shadow::smallDy);
	Draw::raised (ctx, r, armed ? warn.fill : C::paperHi);
	Draw::strokeRect (ctx, r, armed ? warn.line : hovered ? C::ink : C::edge);

	// Circular-arrow icon
	const CColor ic = armed ? C::inkOnFill : hovered ? C::ink : C::inkSoft;
	const CPoint c (r.left + 14, r.getCenter ().y);
	const CCoord ir = 4.5;
	{
		auto p = Draw::path (ctx);
		p->addArc (CRect (c.x - ir, c.y - ir, c.x + ir, c.y + ir), 300, 600, true);
		ctx->setLineStyle (CLineStyle (CLineStyle::kLineCapRound, CLineStyle::kLineJoinRound));
		ctx->setLineWidth (1.5);
		ctx->setFrameColor (ic);
		ctx->drawGraphicsPath (p, CDrawContext::kPathStroked);
		const CPoint tip = Draw::polar (c, ir, 300);
		auto ph = Draw::path (ctx);
		ph->beginSubpath (CPoint (tip.x + 3.0, tip.y - 1.5));
		ph->addLine (tip);
		ph->addLine (CPoint (tip.x + 0.5, tip.y + 3.2));
		ctx->drawGraphicsPath (ph, CDrawContext::kPathStroked);
	}
	CRect tr = r;
	tr.left += 22;
	tr.right -= 6;
	Draw::text (ctx, armed ? "CONFIRM?" : "RESET", tr, font, armed ? C::inkOnFill : hovered ? C::ink : C::inkSoft);
	setDirty (false);
}

void ResetButton::onMouseDownEvent (MouseDownEvent& event)
{
	if (!event.buttonState.isLeft ())
		return;
	event.consumed = true;
	event.ignoreFollowUpMoveAndUpEvents (true);
	if (!armed)
	{
		armed = true;
		timer = makeOwned<CVSTGUITimer> ([this] (CVSTGUITimer*) { disarm (); }, 3000, true);
		invalid ();
		return;
	}
	disarm ();
	setValueNormalized (1.f);
	valueChanged (); // editor -> reset everything
	setValueNormalized (0.f);
}

void ResetButton::disarm ()
{
	armed = false;
	if (timer)
	{
		timer->stop ();
		timer = nullptr;
	}
	invalid ();
}

bool ResetButton::removed (CView* parent)
{
	if (timer)
	{
		timer->stop ();
		timer = nullptr;
	}
	return CControl::removed (parent);
}

void ResetButton::onMouseEnterEvent (MouseEnterEvent& event)
{
	hovered = true;
	invalid ();
	event.consumed = true;
}

void ResetButton::onMouseExitEvent (MouseExitEvent& event)
{
	hovered = false;
	invalid ();
	event.consumed = true;
}

// ---------------------------------------------------------------------------------------------
// The view is bigger than the button by kPad on each side, so the glow / shadow is not clipped.
static constexpr CCoord kPad = 8;
static CRect padded (CRect r) { return r.extend (kPad, kPad); }

SquareToggle::SquareToggle (const CRect& size, IControlListener* listener, int32_t tag, std::string label_,
                            Theme::Accent accent_, bool warningIcon)
: CControl (padded (size), listener, tag), label (std::move (label_)), accent (accent_), icon (warningIcon)
{
	labelFont = Theme::Font::make (Theme::Font::Role::Button);
	stateFont = Theme::Font::make (Theme::Font::Role::Pill);
	setWantsFocus (false);
}

void SquareToggle::draw (CDrawContext* ctx)
{
	ctx->setDrawMode (kAntiAliasing | kNonIntegralMode);
	CRect r = getViewSize ();
	r.inset (kPad, kPad); // the visible button
	const bool on = getValueNormalized () > 0.5f;

	// Glow when on (the only "electric" button state): wider, transparent rings of the accent fill.
	if (on)
		for (int i = 3; i >= 1; --i)
		{
			CRect g = r;
			g.extend (i * 2.0, i * 2.0);
			Draw::strokeRect (ctx, g, Theme::withAlpha (accent.neon, 0.15 * (4 - i)), 2);
		}
	Draw::dropShadow (ctx, r);
	Draw::surface (ctx, r, on ? accent.fill : C::paper, Theme::Grad::raised);
	{
		namespace T = Theme::Texture;
		if (!halftoneTried)
		{
			halftoneTried = true;
			halftoneOff = Halftone::bake (T::tileFile, C::paper, C::halftoneTint, Halftone::Blend::Multiply);
			halftoneOn = Halftone::bake (T::tileFile, accent.fill, accent.line, Halftone::Blend::ColorBurn);
		}
		// Phase from the position: two buttons never show the same part of the pattern.
		const CPoint phase (std::fmod (r.left * 0.7, 120.0), std::fmod (r.left * 0.3, 120.0));
		Halftone::drawTiled (ctx, on ? halftoneOn : halftoneOff, r, T::tileScale, phase,
		                    on ? T::toggleOnOpacity : T::toggleOffOpacity);
	}
	if (on || hovered) // v0.16: no resting border (cards / panels have none)
		Draw::strokeRect (ctx, r, on ? accent.line : C::inkSoft, on ? 1.5 : 1);

	const CCoord labelH = 16, stateH = 14;
	const CColor labelColor = on ? C::inkOnFill : hovered ? C::ink : C::inkSoft;
	const CColor stateColor = on ? C::inkOnFill : C::inkMuted;
	const CColor iconColor = on ? C::inkOnFill : accent.line;
	const CColor iconHole = on ? accent.fill : C::paper;

	// Wide button: [icon] [label / ON-OFF] side by side, centered as one block.
	if (r.getWidth () > r.getHeight () * 1.5)
	{
		const CCoord gap = 12;
		const CCoord textW = 84;
		const CCoord iconW = icon ? S::squareIcon + gap : 0;
		CCoord x = r.getCenter ().x - (iconW + textW) / 2;
		const CCoord cy = r.getCenter ().y;
		if (icon)
		{
			Draw::warningIcon (ctx, CRect (x, cy - S::squareIcon / 2, x + S::squareIcon, cy + S::squareIcon / 2),
			                   iconColor, iconHole);
			x += iconW;
		}
		const CCoord ty = cy - (labelH + stateH) / 2;
		Draw::text (ctx, label, CRect (x, ty, x + textW, ty + labelH), labelFont, labelColor, kLeftText);
		Draw::text (ctx, on ? "ON" : "OFF", CRect (x, ty + labelH, x + textW, ty + labelH + stateH), stateFont,
		            stateColor, kLeftText);
		setDirty (false);
		return;
	}

	// Square button: [icon] + label + ON/OFF stacked, centered as one block.
	const CCoord iconH = icon ? S::squareIcon + 4 : 0;
	CCoord y = r.getCenter ().y - (iconH + labelH + stateH) / 2;
	if (icon)
	{
		const CCoord cx = r.getCenter ().x;
		const CRect ir (cx - S::squareIcon / 2, y, cx + S::squareIcon / 2, y + S::squareIcon);
		Draw::warningIcon (ctx, ir, iconColor, iconHole);
		y += iconH;
	}
	// Long label (OVERCHARGE): shrink the font once so it fits the square.
	if (!fitFont)
	{
		fitFont = labelFont;
		ctx->setFont (labelFont);
		const CCoord w = ctx->getStringWidth (label.c_str ());
		const CCoord avail = r.getWidth () - 2 * S::squareLabelPad;
		if (w > avail)
			fitFont = makeOwned<CFontDesc> (labelFont->getName (), std::floor (labelFont->getSize () * avail / w),
			                                labelFont->getStyle ());
	}
	Draw::text (ctx, label, CRect (r.left, y, r.right, y + labelH), fitFont, labelColor);
	y += labelH;
	Draw::text (ctx, on ? "ON" : "OFF", CRect (r.left, y, r.right, y + stateH), stateFont, stateColor);
	setDirty (false);
}

void SquareToggle::onMouseDownEvent (MouseDownEvent& event)
{
	CRect r = getViewSize ();
	r.inset (kPad, kPad);
	if (!event.buttonState.isLeft () || !r.pointInside (event.mousePosition))
		return;
	beginEdit ();
	setValueNormalized (getValueNormalized () > 0.5f ? 0.f : 1.f);
	valueChanged ();
	endEdit ();
	invalid ();
	event.consumed = true;
	event.ignoreFollowUpMoveAndUpEvents (true);
}

void SquareToggle::onMouseEnterEvent (MouseEnterEvent& event)
{
	hovered = true;
	invalid ();
	event.consumed = true;
}

void SquareToggle::onMouseExitEvent (MouseExitEvent& event)
{
	hovered = false;
	invalid ();
	event.consumed = true;
}

} // namespace UptempoKick
