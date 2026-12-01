#include "background.h"
#include "../version.h"
#include "drawing.h"

#include <algorithm>
#include <cmath>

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
	// Radial vignette centered on the Capacitor image: bgCenter there -> bgEdge in the corners.
	// The image fade mask (Part 6) is radial around the same center, so it can match this gradient.
	{
		const CPoint c = L::capImage.getCenter ();
		const CCoord dx = std::max (c.x - r.left, r.right - c.x), dy = std::max (c.y - r.top, r.bottom - c.y);
		const CCoord radius = std::sqrt (dx * dx + dy * dy) * Theme::Grad::bgRadius;
		auto p = Draw::path (ctx);
		p->addRect (r);
		auto g = owned (CGradient::create ({{0.0, C::bgCenter}, {Theme::Grad::bgMidStop, C::bg}, {1.0, C::bgEdge}}));
		ctx->fillRadialGradient (p, *g, c, radius);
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
	if (!halftoneTried) // bake once, on the first draw (needs the platform factory = editor open)
	{
		halftoneTried = true;
		halftone = Halftone::bake (Theme::Texture::bigFile, C::paper, C::halftoneTint, Halftone::Blend::Multiply);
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

// ---------------------------------------------------------------------------------------------
SlotView::SlotView (const CRect& size, Look look_, std::string hint_, std::string caption_)
: CView (size), look (look_), hint (std::move (hint_)), caption (std::move (caption_))
{
	hintFont = Theme::Font::make (Role::Caption);
	captionFont = Theme::Font::make (Role::SelectorLabel);
	setMouseEnabled (false);
}

void SlotView::draw (CDrawContext* ctx)
{
	ctx->setDrawMode (kAntiAliasing | kNonIntegralMode);
	const CRect& r = getViewSize ();
	if (look == Look::Well)
		Draw::well (ctx, r);
	else
		Draw::strokeRect (ctx, r, C::wellEdge);
	if (!hint.empty ())
		Draw::text (ctx, hint, r, hintFont, C::textOnBgMuted);
	if (!caption.empty ())
		Draw::text (ctx, caption, CRect (r.left, r.bottom - 24, r.right, r.bottom - 8), captionFont, C::textOnBgMuted);
	setDirty (false);
}

// ---------------------------------------------------------------------------------------------
VisorView::VisorView (const CRect& size, std::function<std::string ()> text_, CColor color_)
: CView (size), text (std::move (text_)), color (color_)
{
	font = Theme::Font::make (Role::KnobValueM);
	setMouseEnabled (false);
}

void VisorView::draw (CDrawContext* ctx)
{
	ctx->setDrawMode (kAntiAliasing | kNonIntegralMode);
	namespace R = Theme::Regulator;
	const CRect& r = getViewSize ();
	Draw::well (ctx, r);
	{
		// Nixie glow behind the value, then dark scanlines (anode mesh), then the digits.
		auto p = Draw::path (ctx);
		p->addRect (r);
		auto g = Draw::gradient2 (Theme::withAlpha (color, R::visorGlowAlpha), Theme::withAlpha (color, 0.0));
		ctx->fillRadialGradient (p, *g, r.getCenter (), r.getWidth () * 0.38, CPoint (0, 0));
	}
	ctx->setLineWidth (1);
	ctx->setFrameColor (Theme::withAlpha (C::shadow, R::scanlineAlpha));
	for (CCoord y = r.top + 2.5; y < r.bottom - 1; y += R::scanlineStep)
		ctx->drawLine (CPoint (r.left + 1, y), CPoint (r.right - 1, y));
	if (text) // nixie digits: hot core over a saturated halo (UI_STYLE.md §6.18)
		Draw::neonText (ctx, text (), r, font, Theme::lerp (color, Theme::Nixie::core, 0.4), Theme::Nixie::glow,
		                Theme::Nixie::glowAlpha);
	// Glass reflection over the top half.
	Draw::fillVertical (ctx, CRect (r.left + 1, r.top + 1, r.right - 1, r.getCenter ().y),
	                    Theme::withAlpha (CColor (255, 255, 255), R::glassAlpha), Theme::withAlpha (CColor (255, 255, 255), 0.0));
	setDirty (false);
}

} // namespace UptempoKick
