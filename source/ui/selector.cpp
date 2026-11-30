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
		Draw::text (ctx, label, lr, labelFont, C::textMuted);
		pill = CRect (r.left, r.top + S::selectorLabel, r.right, r.top + S::selectorLabel + S::selectorHeight);
	}
	const CCoord rad = pill.getHeight () / 2;
	{
		auto p = Draw::path (ctx);
		p->addRoundRect (pill, rad);
		auto g = Draw::gradient2 (C::surfaceHi, C::surface);
		ctx->fillLinearGradient (p, *g, CPoint (0, pill.top), CPoint (0, pill.bottom));
	}
	CRect b = pill;
	b.inset (0.5, 0.5);
	Draw::strokeRoundRect (ctx, b, rad, hovered ? Theme::withAlpha (accent.start, 0.8) : C::border);

	// Small accent dot on the left = "this is a switch of the <accent> family".
	{
		const CPoint dc (pill.left + 14, pill.getCenter ().y);
		auto p = Draw::path (ctx);
		p->addEllipse (CRect (dc.x - 3, dc.y - 3, dc.x + 3, dc.y + 3));
		ctx->setFillColor (active ? accent.start : C::textMuted);
		ctx->drawGraphicsPath (p, CDrawContext::kPathFilled);
	}

	std::string value = options.empty () ? std::string () : options[index ()];
	if (edited)
		value += "  \xE2\x80\xA2"; // "  •"
	CRect vr = pill;
	vr.left += 18;
	vr.right -= 14;
	Draw::text (ctx, value, vr, valueFont, active ? C::textPrimary : C::textSecondary);

	if (active && (options.size () > 1 || edited)) // 1 option: chevron only when a click reloads it
	{
		const CColor cc = hovered ? C::textSecondary : C::textMuted;
		chevron (ctx, CPoint (pill.right - 14, pill.getCenter ().y), true, cc);
	}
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
	const CCoord rad = r.getHeight () / 2;
	Draw::fillRoundRect (ctx, r, rad, Theme::withAlpha (C::bgBottom, 0.7));
	CRect b = r;
	b.inset (0.5, 0.5);
	Draw::strokeRoundRect (ctx, b, rad, C::border);

	const int n = static_cast<int> (tabs.size ());
	for (int i = 0; i < n; ++i)
	{
		CRect seg = segment (i);
		seg.inset (3, 3);
		const bool on = i == index ();
		if (on)
		{
			auto p = Draw::path (ctx);
			p->addRoundRect (seg, seg.getHeight () / 2);
			auto g = Draw::gradient2 (Theme::lerp (C::surfaceHi, C::textMuted, 0.25), C::surfaceHi);
			ctx->fillLinearGradient (p, *g, CPoint (0, seg.top), CPoint (0, seg.bottom));
			// accent underline
			const auto& a = accent;
			auto pl = Draw::path (ctx);
			const CCoord cx = seg.getCenter ().x;
			pl->addRoundRect (CRect (cx - 10, seg.bottom - 3, cx + 10, seg.bottom - 1), 1);
			auto gl = Draw::gradient2 (a.start, a.end);
			ctx->fillLinearGradient (pl, *gl, CPoint (cx - 10, 0), CPoint (cx + 10, 0));
		}
		Draw::text (ctx, tabs[i], seg, font, on ? C::textPrimary : C::textMuted);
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
	if (i != index ())
	{
		beginEdit (); // = a full edit when the tag is a parameter (OTT stage)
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
	const CCoord rad = r.getHeight () / 2;
	const auto& hot = Theme::Accents::hot;

	Draw::fillRoundRect (ctx, r, rad, armed ? Theme::withAlpha (hot.start, 0.18) : C::surfaceHi);
	CRect b = r;
	b.inset (0.5, 0.5);
	Draw::strokeRoundRect (ctx, b, rad, armed ? hot.start : hovered ? C::textMuted : C::border);

	// Circular-arrow icon
	const CColor ic = armed ? hot.start : hovered ? C::textPrimary : C::textSecondary;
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
	Draw::text (ctx, armed ? "CONFIRM?" : "RESET", tr, font, armed ? hot.start : hovered ? C::textPrimary : C::textSecondary);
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
	const CCoord rad = S::cardRadius;

	// Glow when on: a few wider, very transparent strokes around the button.
	if (on)
		for (int i = 3; i >= 1; --i)
		{
			CRect g = r;
			g.extend (i * 2.0, i * 2.0);
			Draw::strokeRoundRect (ctx, g, rad + i * 2.0, Theme::withAlpha (accent.start, 0.06 * (4 - i)), 2);
		}
	else
		Draw::softShadow (ctx, r, rad);

	{
		auto p = Draw::path (ctx);
		p->addRoundRect (r, rad);
		if (on)
		{
			ctx->setFillColor (C::surface);
			ctx->drawGraphicsPath (p, CDrawContext::kPathFilled);
			ctx->setFillColor (Theme::withAlpha (accent.start, 0.18));
			ctx->drawGraphicsPath (p, CDrawContext::kPathFilled);
		}
		else
		{
			auto g = Draw::gradient2 (C::surfaceHi, C::surface);
			ctx->fillLinearGradient (p, *g, CPoint (0, r.top), CPoint (0, r.bottom));
		}
	}
	CRect b = r;
	b.inset (0.5, 0.5);
	Draw::strokeRoundRect (ctx, b, rad, on ? accent.start : hovered ? C::textMuted : C::border, on ? 1.5 : 1);

	const CCoord labelH = 16, stateH = 14;
	const CColor labelColor = on || hovered ? C::textPrimary : C::textSecondary;
	const CColor stateColor = on ? accent.start : C::textMuted;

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
			                   Theme::Color::smash, C::surface);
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
		Draw::warningIcon (ctx, ir, Theme::Color::smash, C::surface);
		y += iconH;
	}
	Draw::text (ctx, label, CRect (r.left, y, r.right, y + labelH), labelFont, labelColor);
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
