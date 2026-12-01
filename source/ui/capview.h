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

class CapacitorView : public VSTGUI::CView
{
public:
	// shown(id) = normalized value you hear (macro children: effective), like Editor::shown.
	CapacitorView (const VSTGUI::CRect& size, std::function<double (uint32_t)> shown);

	void paramsChanged ();   // any param changed: re-read the knobs, redraw if the image changes
	void tick (double dtS);  // UI timer (~30 fps): WOBBLE flicker
	void draw (VSTGUI::CDrawContext* context) override;

private:
	struct Layer
	{
		VSTGUI::SharedPointer<VSTGUI::CBitmap> bmp; // drawn (recolored in place)
		std::vector<uint8_t> src;                   // the art: straight R, G, B, A per pixel
		uint32_t w = 0, h = 0;                      // art size
		bool mosaic = false; // bmp = 2w x 2h: art | flip-x / flip-y | flip-both (mirror tiling = translation only;
		                     // VSTGUI's D2D drawBitmap clips a bitmap drawn with a negative scale away)
		double hue = 0.0, sat = 1.0, con = 1.0;     // what bmp holds now
		bool filled = true;                         // false = bmp is empty (rays mosaic before the first recolor)
	};
	enum { kLayerBody, kLayerSkeleton, kLayerRays, kNumLayers }; // not kBody: that is the BODY param id

	bool load ();
	void recolor (Layer& l, double hue, double sat, double con);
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
// (under the credits dialog). Opacity = real-time output level (VU needle position) x glowMaxOpacity.
class GlowView : public VSTGUI::CView
{
public:
	GlowView (const VSTGUI::CRect& size, const VSTGUI::CPoint& center);
	void setLevel (double vuPos); // meter timer; redraws only on a visible change
	void draw (VSTGUI::CDrawContext* context) override;

private:
	VSTGUI::CPoint center;
	VSTGUI::SharedPointer<VSTGUI::CBitmap> bmp;
	bool loadTried = false;
	double alpha = 0.0;
};

} // namespace UptempoKick
