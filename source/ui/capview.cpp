#include "capview.h"
#include "../params.h"
#include "capimage.h"
#include "theme.h"

#include "vstgui/lib/cdrawcontext.h"
#include "vstgui/lib/cgraphicstransform.h"
#include "vstgui/lib/platform/iplatformbitmap.h"

#include <algorithm>
#include <cmath>

#if WINDOWS
#include "vstgui/lib/platform/win32/direct2d/d2dgraphicscontext.h"
#include <d2d1_1.h>
#endif

using namespace VSTGUI;

namespace UptempoKick {

namespace C = Theme::Capacitor;

namespace {

uint8_t byte (double v) { return static_cast<uint8_t> (std::clamp (v, 0.0, 1.0) * 255.0 + 0.5); }

// Byte offsets of R, G, B, A in one pixel of the platform format.
struct Order
{
	int r, g, b, a;
};
Order orderOf (IPlatformBitmapPixelAccess::PixelFormat f)
{
	switch (f)
	{
		case IPlatformBitmapPixelAccess::kARGB: return {1, 2, 3, 0};
		case IPlatformBitmapPixelAccess::kRGBA: return {0, 1, 2, 3};
		case IPlatformBitmapPixelAccess::kABGR: return {3, 2, 1, 0};
		default: return {2, 1, 0, 3}; // kBGRA (Windows)
	}
}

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

CapacitorView::CapacitorView (const CRect& size, std::function<double (uint32_t)> shown_)
: CView (size), shown (std::move (shown_))
{
	setMouseEnabled (false);
	paramsChanged ();
}

// Load the art as straight RGBA (recolor always starts from it). Needs the platform factory (editor open).
bool CapLayer::load (const char* file)
{
	bmp = makeOwned<CBitmap> (CResourceDescription (file));
	if (bmp->getWidth () <= 0 || bmp->getHeight () <= 0)
		return false;
	auto access = owned (CBitmapPixelAccess::create (bmp, false));
	if (!access)
		return false;
	auto* pa = access->getPlatformBitmapPixelAccess ();
	const Order o = orderOf (pa->getPixelFormat ());
	w = access->getBitmapWidth ();
	h = access->getBitmapHeight ();
	src.resize (size_t (w) * h * 4);
	const uint8_t* base = pa->getAddress ();
	const uint32_t bpr = pa->getBytesPerRow ();
	for (uint32_t y = 0; y < h; ++y)
		for (uint32_t x = 0; x < w; ++x)
		{
			const uint8_t* p = base + size_t (y) * bpr + x * 4;
			uint8_t* d = src.data () + (size_t (y) * w + x) * 4;
			d[0] = p[o.r], d[1] = p[o.g], d[2] = p[o.b], d[3] = p[o.a];
		}
	hue = 0.0, sat = 1.0, con = 1.0; // bitmap = the art as drawn
	return true;
}

// Needs the platform factory (editor open) -> called on the first draw.
bool CapacitorView::load ()
{
	const char* files[kNumLayers] = {C::bodyFile, C::skeletonFile, C::raysFile};
	for (int i = 0; i < kNumLayers; ++i)
		if (!layers[i].load (files[i]))
			return false;
	// Rays: a 2 x 2 mirrored mosaic bitmap, filled by the first recolor.
	Layer& rays = layers[kLayerRays];
	rays.mosaic = true;
	rays.bmp = makeOwned<CBitmap> (CPoint (2.0 * rays.w, 2.0 * rays.h));
	rays.filled = false;
	mask = makeOwned<CBitmap> (CResourceDescription (C::maskFile));
	return mask->getWidth () > 0;
}

// Color matrix over every pixel, written premultiplied (the platform format, no conversion pass).
// ~360 k pixels per layer; runs only when TONE / BODY change, on the next draw (<= frame rate). Rays: once.
void CapLayer::recolor (double hh, double s, double c)
{
	auto access = owned (CBitmapPixelAccess::create (bmp, true));
	if (!access)
		return;
	auto* pa = access->getPlatformBitmapPixelAccess ();
	const Order o = orderOf (pa->getPixelFormat ());
	uint8_t* base = pa->getAddress ();
	const uint32_t bpr = pa->getBytesPerRow ();
	const bool same = CapImage::isIdentity (hh, s, c);
	const CapImage::Matrix m = CapImage::colorMatrix (hh, s, c);
	const uint32_t bw = access->getBitmapWidth (), bh = access->getBitmapHeight ();
	if (bw != (mosaic ? 2 * w : w) || bh != (mosaic ? 2 * h : h))
		return;
	auto put = [&] (uint32_t x, uint32_t y, const uint8_t* rgb, uint32_t a) {
		uint8_t* p = base + size_t (y) * bpr + x * 4;
		p[o.r] = static_cast<uint8_t> ((rgb[0] * a + 127) / 255);
		p[o.g] = static_cast<uint8_t> ((rgb[1] * a + 127) / 255);
		p[o.b] = static_cast<uint8_t> ((rgb[2] * a + 127) / 255);
		p[o.a] = static_cast<uint8_t> (a);
	};
	for (uint32_t y = 0; y < h; ++y)
		for (uint32_t x = 0; x < w; ++x)
		{
			const uint8_t* sp = src.data () + (size_t (y) * w + x) * 4;
			const uint32_t a = sp[3];
			uint8_t rgb[3] = {sp[0], sp[1], sp[2]};
			if (a == 0)
				rgb[0] = rgb[1] = rgb[2] = 0;
			else if (!same)
			{
				const double r = sp[0] / 255.0, g = sp[1] / 255.0, b = sp[2] / 255.0;
				for (int i = 0; i < 3; ++i)
					rgb[i] = byte (m.m[i][0] * r + m.m[i][1] * g + m.m[i][2] * b + m.off);
			}
			put (x, y, rgb, a);
			if (mosaic) // mirror copies: right = flip-x, bottom = flip-y, bottom-right = both
			{
				put (2 * w - 1 - x, y, rgb, a);
				put (x, 2 * h - 1 - y, rgb, a);
				put (2 * w - 1 - x, 2 * h - 1 - y, rgb, a);
			}
		}
	hue = hh, sat = s, con = c;
	filled = true;
}

void CapacitorView::paramsChanged ()
{
	auto plain = [this] (uint32_t id) { return toPlain (id, shown (id)); };
	const double nHue = CapImage::hueDeg (plain (kTone), static_cast<int> (plain (kRoot)));
	const double body = plain (kBody) / 100.0;
	const double nSat = CapImage::bodySat (body), nCon = CapImage::bodyCon (body);
	const double nScale = CapImage::raysScale (plain (kTok));
	const double nDy = CapImage::drop (plain (kLength));
	const double nSkel = std::clamp (plain (kAggro) / 100.0, 0.0, 1.0);
	const bool changed = nHue != hue || nSat != sat || nCon != con || nScale != raysScale || nDy != dy ||
	                     nSkel != skelAlpha;
	hue = nHue, sat = nSat, con = nCon, raysScale = nScale, dy = nDy, skelAlpha = nSkel;

	// WOBBLE flicker = LFO 1 (effective rate + depth), shape, target.
	depthPct = plain (kLfo1Depth);
	flickerHz = CapImage::flickerHz (static_cast<int> (plain (kLfo1Rate)));
	shape = static_cast<int> (plain (kLfo1Shape));
	targetOff = plain (kLfo1Target) == 0.0;
	if (changed)
		invalid ();
}

void CapacitorView::tick (double dtS)
{
	double a = 1.0;
	if (!targetOff && depthPct > 0.0)
	{
		phase += dtS * flickerHz;
		phase -= std::floor (phase);
		a = CapImage::raysOpacity (depthPct, targetOff, shape, phase);
	}
	if (std::abs (a - raysAlpha) > 0.002)
	{
		raysAlpha = a;
		invalid ();
	}
}

void CapacitorView::drawLayer (CDrawContext* ctx, const Layer& l, double scale, double down, double alpha, bool tiled)
{
	const CRect& r = getViewSize ();
	const double w = l.w, h = l.h;
	const double k = r.getWidth () / w * scale; // art px -> display px
	const double cx = r.getCenter ().x, cy = r.getCenter ().y + down * r.getHeight ();
	const double x0 = cx - w * k / 2, y0 = cy - h * k / 2; // top-left of the art (middle tile)
	if (!tiled)
	{
		const CGraphicsTransform t (k, 0, 0, k, x0, y0);
		CDrawContext::Transform tr (*ctx, t);
		ctx->drawBitmap (l.bmp, CRect (0, 0, w, h), CPoint (0, 0), static_cast<float> (alpha));
		return;
	}
	// Mirror tiling (art tile i: flipped left-right if i is odd, same for rows) = the 2 x 2 mosaic repeated
	// with period 2 tiles. Mosaic (I, J) starts at (x0 + 2 I tw, y0 + 2 J th); draw the ones touching the rect.
	const double mw = 2.0 * w * k, mh = 2.0 * h * k;
	const int i0 = static_cast<int> (std::floor ((r.left - x0) / mw)), i1 = static_cast<int> (std::floor ((r.right - x0) / mw));
	const int j0 = static_cast<int> (std::floor ((r.top - y0) / mh)), j1 = static_cast<int> (std::floor ((r.bottom - y0) / mh));
	for (int j = j0; j <= j1; ++j)
		for (int i = i0; i <= i1; ++i)
		{
			const CGraphicsTransform t (k, 0, 0, k, x0 + i * mw, y0 + j * mh);
			CDrawContext::Transform tr (*ctx, t);
			ctx->drawBitmap (l.bmp, CRect (0, 0, 2 * w, 2 * h), CPoint (0, 0), static_cast<float> (alpha));
		}
}

void CapacitorView::draw (CDrawContext* ctx)
{
	if (!loadTried)
	{
		loadTried = true;
		loaded = load ();
	}
	setDirty (false);
	if (!loaded)
		return;
	Layer& body = layers[kLayerBody];
	Layer& skel = layers[kLayerSkeleton];
	Layer& rays = layers[kLayerRays];
	if (body.hue != hue || body.sat != sat || body.con != con)
		body.recolor (hue, sat, con);
	if (skel.hue != hue)
		skel.recolor (hue, 1.0, 1.0);
	if (!rays.filled) // rays keep their own color (no TONE hue): fill the mosaic once
		rays.recolor (0.0, 1.0, 1.0);

	ctx->setDrawMode (kAntiAliasing | kNonIntegralMode);
	ClipScope cs (ctx, getViewSize ());
	ctx->setBitmapInterpolationQuality (BitmapInterpolationQuality::kHigh);
	drawLayer (ctx, body, 1.0, dy, 1.0, false);
	if (skelAlpha > 0.0)
		drawLayer (ctx, skel, 1.0, dy, skelAlpha, false);
	drawLayer (ctx, rays, raysScale, dy, raysAlpha, true);
	// Baked fade mask (window bg color, alpha 0 in the middle -> 1 at the border), static.
	const CRect& r = getViewSize ();
	const double mk = r.getWidth () / mask->getWidth ();
	const CGraphicsTransform t (mk, 0, 0, mk, r.left, r.top);
	CDrawContext::Transform tr (*ctx, t);
	ctx->drawBitmap (mask, CRect (0, 0, mask->getWidth (), mask->getHeight ()), CPoint (0, 0), 1.f);
}

// ---------------------------------------------------------------------------------------------
GlowView::GlowView (const CRect& size, const CPoint& center) : CView (size), center (center)
{
	setMouseEnabled (false); // clicks go to the views below
}

void GlowView::setLevel (double vuDb)
{
	const double a = CapImage::glowOpacity (vuDb);
	if (std::abs (a - alpha) < 0.004 && !(a == 0.0 && alpha > 0.0))
		return;
	alpha = a;
	invalid ();
}

void GlowView::setHue (double h)
{
	if (h == hue)
		return;
	hue = h;
	if (alpha > 0.0)
		invalid ();
}

void GlowView::draw (CDrawContext* ctx)
{
	setDirty (false);
	if (!loadTried)
	{
		loadTried = true;
		loaded = glow.load (C::glowFile);
	}
	if (!loaded || alpha <= 0.0)
		return;
	if (glow.hue != hue) // same TONE hue as the body (only while visible)
		glow.recolor (hue, 1.0, 1.0);
	auto& bmp = glow.bmp;
	ClipScope cs (ctx, getViewSize ());
	ctx->setBitmapInterpolationQuality (BitmapInterpolationQuality::kHigh);
	const double sx = C::glowWidth / bmp->getWidth (), sy = C::glowHeight / bmp->getHeight ();
	const CGraphicsTransform t (sx, 0, 0, sy, center.x - C::glowWidth / 2, center.y - C::glowHeight / 2);
	CDrawContext::Transform tr (*ctx, t);
	// ADD blend (Linear Dodge): VSTGUI has no blend modes, so set it on the Direct2D context for this one draw.
	// Works because VSTGUI clips with PushAxisAlignedClip (no layers). Other platforms: normal alpha blend.
#if WINDOWS
	ID2D1DeviceContext* d2d = nullptr;
	if (auto* dc = dynamic_cast<D2DGraphicsDeviceContext*> (ctx->getPlatformDeviceContext ().get ()))
		d2d = dc->getID2D1DeviceContext ();
	if (d2d)
		d2d->SetPrimitiveBlend (D2D1_PRIMITIVE_BLEND_ADD);
#endif
	ctx->drawBitmap (bmp, CRect (0, 0, bmp->getWidth (), bmp->getHeight ()), CPoint (0, 0), static_cast<float> (alpha));
#if WINDOWS
	if (d2d)
		d2d->SetPrimitiveBlend (D2D1_PRIMITIVE_BLEND_SOURCE_OVER);
#endif
}

} // namespace UptempoKick
