#include "texture.h"

#include "vstgui/lib/cgraphicstransform.h"

#include <algorithm>

using namespace VSTGUI;

namespace UptempoKick::Halftone {

namespace {

double channel (uint8_t v) { return v / 255.0; }
uint8_t byte (double v) { return static_cast<uint8_t> (std::clamp (v, 0.0, 1.0) * 255.0 + 0.5); }

double blend (double base, double tint, Blend mode)
{
	if (mode == Blend::Multiply)
		return base * tint;
	if (tint <= 0.0) // Color Burn
		return base >= 1.0 ? 1.0 : 0.0;
	return 1.0 - std::min (1.0, (1.0 - base) / tint);
}

// Saves + restores the clip rect around a scope.
struct ClipScope
{
	ClipScope (CDrawContext* c, const CRect& r) : ctx (c)
	{
		ctx->getClipRect (old);
		CRect clip = r;
		clip.bound (old);
		ctx->setClipRect (clip);
	}
	~ClipScope () { ctx->setClipRect (old); }
	CDrawContext* ctx;
	CRect old;
};

} // namespace

SharedPointer<CBitmap> bake (const char* file, const CColor& base, const CColor& tint, Blend mode)
{
	auto bmp = makeOwned<CBitmap> (CResourceDescription (file));
	if (bmp->getWidth () <= 0 || bmp->getHeight () <= 0)
		return nullptr;
	const CColor target (byte (blend (channel (base.red), channel (tint.red), mode)),
	                     byte (blend (channel (base.green), channel (tint.green), mode)),
	                     byte (blend (channel (base.blue), channel (tint.blue), mode)));
	{
		// Straight (not premultiplied) access: keep each pixel's alpha, replace its color. Written back on release.
		auto access = owned (CBitmapPixelAccess::create (bmp, false));
		if (!access)
			return nullptr;
		const auto w = access->getBitmapWidth (), h = access->getBitmapHeight ();
		for (uint32_t y = 0; y < h; ++y)
			for (uint32_t x = 0; x < w; ++x)
			{
				access->setPosition (x, y);
				CColor c;
				access->getColor (c);
				c.red = target.red;
				c.green = target.green;
				c.blue = target.blue;
				access->setColor (c);
			}
	}
	return bmp;
}

void drawBlob (CDrawContext* ctx, CBitmap* bmp, const CRect& clip, const CPoint& center, CCoord size, bool flipX,
               double opacity)
{
	if (!bmp || size <= 0)
		return;
	const CCoord w = bmp->getWidth (), h = bmp->getHeight ();
	const double s = size / w;
	ClipScope cs (ctx, clip);
	ctx->setBitmapInterpolationQuality (BitmapInterpolationQuality::kHigh);
	// Map bitmap pixels (0..w, 0..h) to the blob square; a negative x scale mirrors it.
	const CGraphicsTransform t (flipX ? -s : s, 0, 0, s, flipX ? center.x + size / 2 : center.x - size / 2,
	                            center.y - size / 2);
	CDrawContext::Transform tr (*ctx, t);
	ctx->drawBitmap (bmp, CRect (0, 0, w, h), CPoint (0, 0), static_cast<float> (opacity));
}

void drawTiled (CDrawContext* ctx, CBitmap* bmp, const CRect& r, double scale, const CPoint& phase, double opacity)
{
	if (!bmp || scale <= 0)
		return;
	const CCoord w = bmp->getWidth (), h = bmp->getHeight ();
	ClipScope cs (ctx, r);
	ctx->setBitmapInterpolationQuality (BitmapInterpolationQuality::kHigh);
	// In the scaled space, cover r (+ one tile for the phase shift) starting one tile before r.
	const CGraphicsTransform t (scale, 0, 0, scale, r.left - phase.x, r.top - phase.y);
	CDrawContext::Transform tr (*ctx, t);
	const CRect dst (0, 0, (r.getWidth () + phase.x) / scale + w, (r.getHeight () + phase.y) / scale + h);
	ctx->fillRectWithBitmap (bmp, CRect (0, 0, w, h), dst, static_cast<float> (opacity));
}

void drawCardBlob (CDrawContext* ctx, CBitmap* bmp, const CRect& card, int variant)
{
	namespace T = Theme::Texture;
	const CCoord size = std::clamp (T::cardBlobScale * std::min (card.getWidth (), card.getHeight ()), T::cardBlobMin,
	                                T::cardBlobMax);
	const CCoord in = T::cardBlobInset * size;
	CPoint c;
	switch (variant % 3)
	{
		case 0: c = CPoint (card.right - in, card.bottom - in); break; // bottom-right
		case 1: c = CPoint (card.right - in, card.top + in); break;    // top-right
		default: c = CPoint (card.left + in, card.bottom - in); break; // bottom-left
	}
	drawBlob (ctx, bmp, card, c, size, variant % 2 == 1, T::cardOpacity);
}

} // namespace UptempoKick::Halftone
