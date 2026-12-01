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

	// Logo mark: gradient disc with a dark core.
	const CCoord x0 = Theme::Size::margin;
	Draw::logoMark (ctx, CRect (x0, cy - 11, x0 + 22, cy + 11));

	// Title + subtitle on two lines.
	const CCoord tx = x0 + 22 + 14;
	Draw::text (ctx, "HEAVY HARDSTYLE KICK", CRect (tx, cy - 19, L::tabs.left - 8, cy + 4), titleFont,
	            C::textOnBg, kLeftText);
	Draw::text (ctx, "R1  ·  staged distortion", CRect (tx, cy + 4, L::tabs.left - 8, cy + 18), subtitleFont,
	            C::textOnBgMuted, kLeftText);

	// Version pill (bottom strip, right).
	const std::string pill = "V" VERSION_STR;
	const CRect pr = L::versionPill;
	Draw::well (ctx, pr);
	{
		const CPoint dc (pr.left + 12, pr.getCenter ().y);
		auto p = Draw::path (ctx);
		p->addEllipse (CRect (dc.x - 3, dc.y - 3, dc.x + 3, dc.y + 3));
		ctx->setFillColor (C::ok);
		ctx->drawGraphicsPath (p, CDrawContext::kPathFilled);
	}
	CRect ptxt = pr;
	ptxt.left += 12;
	Draw::text (ctx, pill, ptxt, pillFont, C::textOnBg);

	ctx->setFrameColor (C::wellEdge);
	ctx->setLineWidth (1);
	ctx->drawLine (CPoint (0, h.bottom - 0.5), CPoint (h.right, h.bottom - 0.5));
}

void BackgroundView::draw (CDrawContext* ctx)
{
	ctx->setDrawMode (kAntiAliasing | kNonIntegralMode);
	const CRect r = getViewSize ();
	Draw::fillRect (ctx, r, C::bg); // flat: the Capacitor image fade mask (Part 6) needs a flat background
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
	if (!halftoneTried) // bake once, on the first draw (needs the platform factory = editor open)
	{
		halftoneTried = true;
		halftone = Halftone::bake (Theme::Texture::bigFile, C::paper, C::inkSoft, Halftone::Blend::Multiply);
	}
	int variant = 0;
	for (const auto& c : cards)
	{
		Draw::card (ctx, c.rect, c.label, sectionFont, halftone, variant++);
		if (!c.hint.empty ())
			Draw::text (ctx, c.hint, c.rect, hintFont, C::inkMuted);
	}
	for (const auto& c : captions)
		Draw::text (ctx, c.text, c.rect, captionFont, C::inkSoft);
	setDirty (false);
}

} // namespace UptempoKick
