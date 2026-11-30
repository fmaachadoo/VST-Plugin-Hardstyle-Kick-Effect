#include "credits.h"
#include "../version.h"
#include "drawing.h"
#include "openurl.h"

#include "vstgui/lib/cframe.h"
#include "vstgui/lib/events.h"

using namespace VSTGUI;

namespace UptempoKick {

namespace C = Theme::Color;
namespace S = Theme::Size;
using Theme::Font::Role;

// ---- Credits text (change it here) -----------------------------------------------------------
static constexpr const char* kAuthor = "Made by HeavyOneDev";
static constexpr const char* kGithubUrl = "https://github.com/fmaachadoo/VST-Plugin-Hardstyle-Kick-Effect";
static constexpr const char* kLinkedinUrl = "https://www.linkedin.com/in/filipe-machado-dev/";
static constexpr const char* kQuote =
    "\xE2\x80\x9C" "Yes, I did use AI to develop this. It helped me turn my production knowledge into a working "
    "plugin in less than a day. And I'd rather use AI to build something free and open-source for everyone than "
    "pay hundreds of dollars for a license to use a plugin." "\xE2\x80\x9D";
static constexpr const char* kSignature = "\xE2\x80\x94  HeavyOneDev";
static constexpr const char* kFoot1 =
    "Built with the Steinberg VST3 SDK (MIT) and VSTGUI (BSD)  \xC2\xB7  Icons: Tabler Icons (MIT)";
static constexpr const char* kFoot2 = "VST is a trademark of Steinberg Media Technologies GmbH";

static constexpr int kNumLinks = 2;
static const char* const kLinkName[kNumLinks] = {"GITHUB", "LINKEDIN"};
static const char* const kLinkShown[kNumLinks] = {"github.com/fmaachadoo/VST-Plugin-Hardstyle-Kick-Effect",
                                                  "linkedin.com/in/filipe-machado-dev"};
static const char* const kLinkUrl[kNumLinks] = {kGithubUrl, kLinkedinUrl};

static void drawLinkIcon (CDrawContext* ctx, int i, const CRect& r, const CColor& c)
{
	if (i == 0)
		Draw::icon (ctx, Icons::github, r, c);
	else
		Draw::icon (ctx, Icons::linkedin, r, c);
}

// ---- "?" button -------------------------------------------------------------------------------
HelpButton::HelpButton (const CRect& size, IControlListener* listener, int32_t tag) : CControl (size, listener, tag)
{
	font = Theme::Font::make (Role::Button);
	setWantsFocus (false);
}

void HelpButton::draw (CDrawContext* ctx)
{
	ctx->setDrawMode (kAntiAliasing | kNonIntegralMode);
	const CRect& r = getViewSize ();
	auto p = Draw::path (ctx);
	p->addEllipse (r);
	ctx->setFillColor (C::surfaceHi);
	ctx->drawGraphicsPath (p, CDrawContext::kPathFilled);
	CRect b = r;
	b.inset (0.5, 0.5);
	auto pb = Draw::path (ctx);
	pb->addEllipse (b);
	ctx->setFrameColor (hovered ? C::textMuted : C::border);
	ctx->setLineWidth (1);
	ctx->drawGraphicsPath (pb, CDrawContext::kPathStroked);
	Draw::text (ctx, "?", r, font, hovered ? C::textPrimary : C::textSecondary);
	setDirty (false);
}

void HelpButton::onMouseDownEvent (MouseDownEvent& event)
{
	if (!event.buttonState.isLeft ())
		return;
	event.consumed = true;
	event.ignoreFollowUpMoveAndUpEvents (true);
	setValueNormalized (1.f);
	valueChanged (); // editor -> open the credits dialog
	setValueNormalized (0.f);
}

void HelpButton::onMouseEnterEvent (MouseEnterEvent& event)
{
	hovered = true;
	invalid ();
	event.consumed = true;
}

void HelpButton::onMouseExitEvent (MouseExitEvent& event)
{
	hovered = false;
	invalid ();
	event.consumed = true;
}

// ---- Credits dialog -----------------------------------------------------------------------------
// Rows inside the card (offsets from the card top, UI_STYLE.md §6.12).
static constexpr CCoord kTitleTop = 48;  // logo 32 px + title / subtitle
static constexpr CCoord kLinksTop = 104; // link rows, 40 high, 8 apart
static constexpr CCoord kNoteTop = 216;  // "A NOTE ON AI" label
static constexpr CCoord kQuoteTop = 240; // quote text
static constexpr CCoord kFootHeight = 32; // two footer lines at the bottom

CreditsView::CreditsView (const CRect& size) : CView (size)
{
	sectionFont = Theme::Font::make (Role::Section);
	titleFont = Theme::Font::make (Role::Title);
	subtitleFont = Theme::Font::make (Role::Subtitle);
	nameFont = Theme::Font::make (Role::Button);
	urlFont = Theme::Font::make (Role::Caption);
	quoteFont = Theme::Font::make (Role::Quote);
	footFont = Theme::Font::make (Role::Tech);
	setVisible (false);
}

CRect CreditsView::linkRow (int i) const
{
	const CRect& c = Theme::Layout::creditsCard;
	const CCoord top = c.top + kLinksTop + i * (S::linkRowHeight + S::grid);
	return CRect (c.left + S::dialogPadding, top, c.right - S::dialogPadding, top + S::linkRowHeight);
}

CRect CreditsView::closeRect () const
{
	const CRect& c = Theme::Layout::creditsCard;
	return CRect (c.right - S::cardPadding - S::pillHeight, c.top + S::grid, c.right - S::cardPadding,
	              c.top + S::grid + S::pillHeight);
}

CreditsView::Hit CreditsView::hitTest (const CPoint& p) const
{
	if (closeRect ().pointInside (p))
		return kClose;
	for (int i = 0; i < kNumLinks; ++i)
		if (linkRow (i).pointInside (p))
			return static_cast<Hit> (kLink0 + i);
	return Theme::Layout::creditsCard.pointInside (p) ? kCard : kOutside;
}

void CreditsView::setHover (Hit h)
{
	if (h != kClose && h != kLink0 && h != kLink1)
		h = kNone;
	if (h == hover)
		return;
	hover = h;
	if (auto* f = getFrame ())
		f->setCursor (hover == kNone ? kCursorDefault : kCursorHand);
	invalid ();
}

void CreditsView::open ()
{
	hover = kNone;
	setVisible (true);
	invalid ();
}

void CreditsView::close ()
{
	setHover (kNone);
	setVisible (false);
	if (auto* f = getFrame ())
		f->invalid ();
}

void CreditsView::onMouseDownEvent (MouseDownEvent& event)
{
	event.consumed = true; // modal: nothing below gets the click
	event.ignoreFollowUpMoveAndUpEvents (true);
	if (!event.buttonState.isLeft ())
		return;
	switch (const Hit h = hitTest (event.mousePosition))
	{
		case kClose:
		case kOutside: close (); break;
		case kLink0:
		case kLink1: openUrl (kLinkUrl[h - kLink0]); break;
		default: break;
	}
}

void CreditsView::onMouseMoveEvent (MouseMoveEvent& event)
{
	setHover (hitTest (event.mousePosition));
	event.consumed = true;
}

void CreditsView::onMouseExitEvent (MouseExitEvent& event)
{
	setHover (kNone);
	event.consumed = true;
}

void CreditsView::draw (CDrawContext* ctx)
{
	ctx->setDrawMode (kAntiAliasing | kNonIntegralMode);
	ctx->setFillColor (C::scrim);
	ctx->drawRect (getViewSize (), kDrawFilled);

	const CRect& c = Theme::Layout::creditsCard;
	Draw::card (ctx, c, "CREDITS", sectionFont);
	const CCoord x0 = c.left + S::dialogPadding;
	const CCoord x1 = c.right - S::dialogPadding;

	// Close (×)
	{
		const CRect r = closeRect ();
		if (hover == kClose)
			Draw::fillRoundRect (ctx, r, r.getHeight () / 2, C::surfaceHi);
		const CPoint m = r.getCenter ();
		auto p = Draw::path (ctx);
		p->beginSubpath (CPoint (m.x - 4.5, m.y - 4.5));
		p->addLine (CPoint (m.x + 4.5, m.y + 4.5));
		p->beginSubpath (CPoint (m.x + 4.5, m.y - 4.5));
		p->addLine (CPoint (m.x - 4.5, m.y + 4.5));
		ctx->setLineStyle (CLineStyle (CLineStyle::kLineCapRound, CLineStyle::kLineJoinRound));
		ctx->setLineWidth (1.5);
		ctx->setFrameColor (hover == kClose ? C::textPrimary : C::textSecondary);
		ctx->drawGraphicsPath (p, CDrawContext::kPathStroked);
	}

	// Logo + title + subtitle
	{
		const CCoord y = c.top + kTitleTop;
		Draw::logoMark (ctx, CRect (x0, y, x0 + 32, y + 32));
		const CCoord tx = x0 + 32 + S::cardPadding;
		Draw::text (ctx, "HEAVY HARDSTYLE KICK", CRect (tx, y - 3, x1, y + 18), titleFont, C::textPrimary,
		            kLeftText);
		Draw::text (ctx, std::string (kAuthor) + "  \xC2\xB7  V" VERSION_STR "  \xC2\xB7  free & open-source (BSD-2)",
		            CRect (tx, y + 18, x1, y + 34), subtitleFont, C::textMuted, kLeftText);
	}

	// Link rows: [icon] NAME   url ... ↗
	const auto& cool = Theme::Accents::cool;
	for (int i = 0; i < kNumLinks; ++i)
	{
		const CRect r = linkRow (i);
		const bool on = hover == kLink0 + i;
		const CCoord rad = r.getHeight () / 2;
		auto pf = Draw::path (ctx);
		pf->addRoundRect (r, rad);
		auto g = Draw::gradient2 (C::surfaceHi, C::surface);
		ctx->fillLinearGradient (pf, *g, CPoint (r.left, r.top), CPoint (r.left, r.bottom));
		CRect b = r;
		b.inset (0.5, 0.5);
		Draw::strokeRoundRect (ctx, b, rad, on ? cool.start : C::border);

		const CCoord cy = r.getCenter ().y;
		const CCoord ix = r.left + S::cardPadding;
		drawLinkIcon (ctx, i, CRect (ix, cy - S::linkIcon / 2, ix + S::linkIcon, cy + S::linkIcon / 2),
		              on ? C::textPrimary : C::textSecondary);
		Draw::text (ctx, kLinkName[i], CRect (ix + S::linkIcon + 12, r.top, ix + 112, r.bottom), nameFont,
		            C::textPrimary, kLeftText);
		Draw::text (ctx, kLinkShown[i], CRect (ix + 112, r.top, r.right - 40, r.bottom), urlFont,
		            on ? C::textPrimary : C::textSecondary, kLeftText);

		// "Open in browser" arrow (↗)
		const CPoint a (r.right - S::cardPadding - 10, cy + 5);
		auto pa = Draw::path (ctx);
		pa->beginSubpath (a);
		pa->addLine (CPoint (a.x + 9, a.y - 9));
		pa->beginSubpath (CPoint (a.x + 3, a.y - 9));
		pa->addLine (CPoint (a.x + 9, a.y - 9));
		pa->addLine (CPoint (a.x + 9, a.y - 3));
		ctx->setLineStyle (CLineStyle (CLineStyle::kLineCapRound, CLineStyle::kLineJoinRound));
		ctx->setLineWidth (1.5);
		ctx->setFrameColor (on ? cool.start : C::textMuted);
		ctx->drawGraphicsPath (pa, CDrawContext::kPathStroked);
	}

	// A note on AI: hot accent bar + wrapped quote + signature
	{
		Draw::text (ctx, "A NOTE ON AI", CRect (x0, c.top + kNoteTop, x1, c.top + kNoteTop + 16), sectionFont,
		            C::textMuted, kLeftText);
		const CCoord tx = x0 + S::cardPadding;
		const auto lines = Draw::wrap (ctx, kQuote, quoteFont, x1 - tx);
		CCoord y = c.top + kQuoteTop;
		for (const auto& l : lines)
		{
			Draw::text (ctx, l, CRect (tx, y, x1, y + S::quoteLine), quoteFont, C::textPrimary, kLeftText);
			y += S::quoteLine;
		}
		Draw::text (ctx, kSignature, CRect (tx, y + 4, x1, y + 4 + 16), urlFont, C::textSecondary, kLeftText);
		y += 4 + 16;

		const auto& hot = Theme::Accents::hot;
		const CRect bar (x0, c.top + kQuoteTop + 2, x0 + 3, y);
		auto pb = Draw::path (ctx);
		pb->addRoundRect (bar, 1.5);
		auto g = Draw::gradient2 (hot.start, hot.end);
		ctx->fillLinearGradient (pb, *g, CPoint (bar.left, bar.top), CPoint (bar.left, bar.bottom));
	}

	// Footer: divider + licenses
	{
		const CCoord fy = c.bottom - S::dialogPadding - kFootHeight;
		ctx->setFrameColor (C::border);
		ctx->setLineWidth (1);
		ctx->drawLine (CPoint (x0, fy - 11.5), CPoint (x1, fy - 11.5));
		Draw::text (ctx, kFoot1, CRect (x0, fy, x1, fy + 16), footFont, C::textMuted, kLeftText);
		Draw::text (ctx, kFoot2, CRect (x0, fy + 16, x1, fy + 32), footFont, C::textMuted, kLeftText);
	}
	setDirty (false);
}

} // namespace UptempoKick
