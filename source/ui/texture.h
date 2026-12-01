#pragma once
// Halftone textures with "baked" blend modes (UI_STYLE.md §6.13).
//
// VSTGUI can only draw bitmaps with normal alpha blending. But when the color UNDER the texture is a known flat
// color (paper, a button fill), the result of a Multiply / Color Burn layer is known too. So we bake it:
//   texture pixel (any color, alpha a)  ->  (blend (base, tint), a)
// Drawn normally at opacity o over `base`, this gives exactly  base * (1 - o a) + blend * o a  = a real blend
// layer at opacity o. Only valid on that flat base color (anything drawn later on top is not affected).

#include "theme.h"
#include "vstgui/lib/cbitmap.h"
#include "vstgui/lib/cdrawcontext.h"

namespace UptempoKick::Halftone {

using VSTGUI::CColor;
using VSTGUI::CCoord;
using VSTGUI::CRect;

enum class Blend
{
	Multiply,  // base * tint            (darker, keeps hue)
	ColorBurn, // 1 - (1 - base) / tint  (darker + more saturated, "burnt ink")
};

// Loads `file` from the bundle (Resources/...) and bakes the blend into it. nullptr if the file is missing.
VSTGUI::SharedPointer<VSTGUI::CBitmap> bake (const char* file, const CColor& base, const CColor& tint, Blend mode);

// One blob: the whole bitmap scaled to `size` x `size`, centered on `center`, clipped to `clip`.
void drawBlob (VSTGUI::CDrawContext* ctx, VSTGUI::CBitmap* bmp, const CRect& clip, const VSTGUI::CPoint& center,
               CCoord size, bool flipX, double opacity);

// Tiled over `r` (clipped to it), scaled by `scale`. `phase` shifts the pattern (so two buttons differ).
void drawTiled (VSTGUI::CDrawContext* ctx, VSTGUI::CBitmap* bmp, const CRect& r, double scale,
                const VSTGUI::CPoint& phase, double opacity);

// The card look: one blob in a corner chosen by `variant` (bottom-right, top-right, bottom-left; odd = mirrored).
// The top-left corner is never used (card title). Size from the card's short side (Theme::Texture).
void drawCardBlob (VSTGUI::CDrawContext* ctx, VSTGUI::CBitmap* bmp, const CRect& card, int variant);

} // namespace UptempoKick::Halftone
