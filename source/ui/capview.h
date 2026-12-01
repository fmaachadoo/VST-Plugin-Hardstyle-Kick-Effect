#pragma once
// Capacitor image on the CAPACITOR page (CAPACITOR_SPEC §5, UI_STYLE §6.17).
// Layers bottom -> top: body, skeleton, rays (mirror-tiled = endless), baked fade mask.
// Mapping math: capimage.h (mirror of lab/kicklab/capimage.py). UI thread only, never the audio thread.

#include "vstgui/lib/cbitmap.h"
#include "vstgui/lib/cview.h"

#include <cstdint>
#include <functional>
#include <vector>

namespace UptempoKick {

// One recolorable art bitmap (Capacitor layers + the output glow).
struct CapLayer
{
	VSTGUI::SharedPointer<VSTGUI::CBitmap> bmp; // drawn (recolored in place)
	std::vector<uint8_t> src;                   // the art: straight R, G, B, A per pixel
	uint32_t w = 0, h = 0;                      // art size
	bool mosaic = false; // bmp = 2w x 2h: art | flip-x / flip-y | flip-both (mirror tiling = translation only;
	                     // VSTGUI's D2D drawBitmap clips a bitmap drawn with a negative scale away)
	double hue = 0.0, sat = 1.0, con = 1.0;     // what bmp holds now
	bool filled = true;                         // false = bmp is empty (rays mosaic before the first recolor)

	bool load (const char* file);               // needs the platform factory (editor open)
	void recolor (double hue, double sat, double con); // color matrix (capimage.h) over src -> bmp
};

class CapacitorView : public VSTGUI::CView
{
public:
	// shown(id) = normalized value you hear (macro children: effective), like Editor::shown.
	CapacitorView (const VSTGUI::CRect& size, std::function<double (uint32_t)> shown);

	void paramsChanged ();   // any param changed: re-read the knobs, redraw if the image changes
	void tick (double dtS);  // UI timer (~30 fps): WOBBLE flicker
	void draw (VSTGUI::CDrawContext* context) override;
	double hueDeg () const { return hue; } // TONE hue (also tints the output glow)

private:
	using Layer = CapLayer;
	enum { kLayerBody, kLayerSkeleton, kLayerRays, kNumLayers }; // not kBody: that is the BODY param id

	bool load ();
	void drawLayer (VSTGUI::CDrawContext* ctx, const Layer& l, double scale, double dy, double alpha, bool tiled);

	std::function<double (uint32_t)> shown;
	Layer layers[kNumLayers];
	VSTGUI::SharedPointer<VSTGUI::CBitmap> mask; // static overlay (same size as the art)
	bool loadTried = false, loaded = false;

	// Knob-derived state (paramsChanged)
	double hue = 0.0, sat = 1.0, con = 1.0, raysScale = 1.0, dy = 0.0, skelAlpha = 0.5;
	double depthPct = 0.0, flickerHz = 0.0;
	int shape = 0;
	bool targetOff = false;
	double phase = 0.0, raysAlpha = 1.0;
};

// Output glow (CAPACITOR_SPEC §5.6): baked radial light over the WHOLE window, on top of every tab
// (under the credits dialog). ADD blend. Opacity = real-time output level in VU (CapImage::glowOpacity:
// off below glowStartVu, full at glowFullVu). Color = baked glow, hue-shifted by TONE like the body.
class GlowView : public VSTGUI::CView
{
public:
	GlowView (const VSTGUI::CRect& size, const VSTGUI::CPoint& center);
	void setLevel (double vuDb);  // meter timer; redraws only on a visible change
	void setHue (double hueDeg);  // TONE hue (CapacitorView::hueDeg); recolors on the next visible draw
	void draw (VSTGUI::CDrawContext* context) override;

private:
	VSTGUI::CPoint center;
	CapLayer glow;
	bool loadTried = false, loaded = false;
	double alpha = 0.0, hue = 0.0;
};

} // namespace UptempoKick
