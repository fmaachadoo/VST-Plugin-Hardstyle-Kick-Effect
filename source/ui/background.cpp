#include "background.h"
#include "../version.h"
#include "drawing.h"

using namespace VSTGUI;

namespace UptempoKick {

namespace C = Theme::Color;
namespace L = Theme::Layout;
using Theme::Font::Role;

BackgroundView::BackgroundView (const CRect& size) : CView (size)
{
	titleFont = Theme::Font::make (Role::Title);
	subtitleFont = Theme::Font::make (Role::Subtitle);
	pillFont = Theme::Font::make (Role::Pill);
	setMouseEnabled (false);
}

void BackgroundView::drawHeader (CDrawContext* ctx)
{
	const CRect& h = L::header;
	const CCoord cy = h.getCenter ().y;
	const auto& hot = Theme::Accents::hot;

	// Logo mark: gradient disc with a dark core.
	const CCoord x0 = Theme::Size::margin;
	{
		CRect disc (x0, cy - 11, x0 + 22, cy + 11);
		CRect glow = disc;
		glow.extend (6, 6);
		auto pg = Draw::path (ctx);
		pg->addEllipse (glow);
		auto gg = Draw::gradient2 (Theme::withAlpha (hot.start, 0.35), Theme::withAlpha (hot.end, 0.0));
		ctx->fillRadialGradient (pg, *gg, disc.getCenter (), glow.getWidth () / 2);

		auto p = Draw::path (ctx);
		p->addEllipse (disc);
		auto g = Draw::gradient2 (hot.start, hot.end);
		ctx->fillLinearGradient (p, *g, disc.getTopLeft (), disc.getBottomRight ());

		CRect core = disc;
		core.inset (6.5, 6.5);
		auto pc = Draw::path (ctx);
		pc->addEllipse (core);
		ctx->setFillColor (C::bgBottom);
		ctx->drawGraphicsPath (pc, CDrawContext::kPathFilled);
	}

	// Title + subtitle on two lines.
	const CCoord tx = x0 + 22 + 14;
	Draw::text (ctx, "PESADO'S HARDSTYLE KICK", CRect (tx, cy - 18, L::tabs.left - 8, cy + 3), titleFont,
	            C::textPrimary, kLeftText);
	Draw::text (ctx, "R1  ·  staged distortion", CRect (tx, cy + 3, L::tabs.left - 8, cy + 17), subtitleFont,
	            C::textMuted, kLeftText);

	// Version pill (bottom strip, right).
	const std::string pill = "V" VERSION_STR;
	const CRect pr = L::versionPill;
	const CCoord ph = pr.getHeight ();
	Draw::fillRoundRect (ctx, pr, ph / 2, C::surfaceHi);
	CRect pb = pr;
	pb.inset (0.5, 0.5);
	Draw::strokeRoundRect (ctx, pb, ph / 2, C::border);
	{
		const CPoint dc (pr.left + 12, pr.getCenter ().y);
		auto p = Draw::path (ctx);
		p->addEllipse (CRect (dc.x - 3, dc.y - 3, dc.x + 3, dc.y + 3));
		ctx->setFillColor (C::ok);
		ctx->drawGraphicsPath (p, CDrawContext::kPathFilled);
	}
	CRect ptxt = pr;
	ptxt.left += 12;
	Draw::text (ctx, pill, ptxt, pillFont, C::textSecondary);

	ctx->setFrameColor (C::border);
	ctx->setLineWidth (1);
	ctx->drawLine (CPoint (0, h.bottom - 0.5), CPoint (h.right, h.bottom - 0.5));
}

void BackgroundView::draw (CDrawContext* ctx)
{
	ctx->setDrawMode (kAntiAliasing | kNonIntegralMode);
	const CRect r = getViewSize ();
	{
		auto p = Draw::path (ctx);
		p->addRect (r);
		auto g = Draw::gradient2 (C::bgTop, C::bgBottom);
		ctx->fillLinearGradient (p, *g, CPoint (0, r.top), CPoint (0, r.bottom));
	}
	{
		auto p = Draw::path (ctx);
		p->addRect (CRect (0, 0, r.right, 360));
		const auto& hot = Theme::Accents::hot;
		auto g = Draw::gradient2 (Theme::withAlpha (hot.start, 0.07), Theme::withAlpha (hot.start, 0.0));
		ctx->fillRadialGradient (p, *g, CPoint (r.getCenter ().x, 0), 440);
	}
	drawHeader (ctx);
	setDirty (false);
}

// ---------------------------------------------------------------------------------------------
PanelView::PanelView (const CRect& size, std::vector<Card> cards_, std::vector<Caption> captions_)
: CView (size), cards (std::move (cards_)), captions (std::move (captions_))
{
	sectionFont = Theme::Font::make (Role::Section);
	hintFont = Theme::Font::make (Role::Caption);
	captionFont = Theme::Font::make (Role::SelectorLabel);
	setMouseEnabled (false);
}

void PanelView::draw (CDrawContext* ctx)
{
	ctx->setDrawMode (kAntiAliasing | kNonIntegralMode);
	for (const auto& c : cards)
	{
		Draw::card (ctx, c.rect, c.label, sectionFont);
		if (!c.hint.empty ())
			Draw::text (ctx, c.hint, c.rect, hintFont, C::textMuted);
	}
	for (const auto& c : captions)
		Draw::text (ctx, c.text, c.rect, captionFont, C::textMuted);
	setDirty (false);
}

} // namespace UptempoKick
