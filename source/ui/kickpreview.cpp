#include "kickpreview.h"
#include "../dsp/envelopes.h"
#include "../params.h"
#include "drawing.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace VSTGUI;

namespace UptempoKick {

namespace C = Theme::Color;

static constexpr CCoord kCaptionH = 22;

static CRect plotArea (const CRect& panel)
{
	return CRect (panel.left + 8, panel.top + kCaptionH, panel.right - 8, panel.bottom - 8);
}

static void panelBackground (CDrawContext* ctx, const CRect& panel, int vLines)
{
	Draw::fillRoundRect (ctx, panel, Theme::Size::displayRadius, Theme::withAlpha (C::bgBottom, 0.6));
	CRect b = panel;
	b.inset (0.5, 0.5);
	Draw::strokeRoundRect (ctx, b, Theme::Size::displayRadius, Theme::withAlpha (C::border, 0.7));

	const CRect r = plotArea (panel);
	ctx->setLineStyle (kLineSolid);
	ctx->setLineWidth (1);
	ctx->setFrameColor (C::grid);
	for (int i = 1; i < vLines; ++i)
	{
		const CCoord x = std::round (r.left + r.getWidth () * i / vLines) + 0.5;
		ctx->drawLine (CPoint (x, r.top), CPoint (x, r.bottom));
	}
}

static void strokePolyline (CDrawContext* ctx, const std::vector<CPoint>& pts, const CColor& color,
                            CCoord width, bool dashed, bool glow)
{
	if (pts.size () < 2)
		return;
	auto p = Draw::path (ctx);
	p->beginSubpath (pts[0]);
	for (size_t i = 1; i < pts.size (); ++i)
		p->addLine (pts[i]);
	if (glow)
	{
		ctx->setLineStyle (CLineStyle (CLineStyle::kLineCapRound, CLineStyle::kLineJoinRound));
		ctx->setFrameColor (Theme::withAlpha (color, 0.14));
		ctx->setLineWidth (width + 6);
		ctx->drawGraphicsPath (p, CDrawContext::kPathStroked);
	}
	if (dashed)
	{
		const CCoord dashes[] = {4, 3};
		ctx->setLineStyle (CLineStyle (CLineStyle::kLineCapButt, CLineStyle::kLineJoinRound, 0, 2, dashes));
	}
	else
		ctx->setLineStyle (CLineStyle (CLineStyle::kLineCapRound, CLineStyle::kLineJoinRound));
	ctx->setFrameColor (color);
	ctx->setLineWidth (width);
	ctx->drawGraphicsPath (p, CDrawContext::kPathStroked);
}

// =============================================================================================
KickPreview::KickPreview (const CRect& size, ParamGetter getter) : CView (size), getParam (std::move (getter))
{
	captionFont = Theme::Font::make (Theme::Font::Role::Caption);
	engine.prepare (kFs);
	setMouseEnabled (false);
}

bool KickPreview::attached (CView* parent)
{
	// Re-render at most every 40 ms while knobs move.
	timer = makeOwned<CVSTGUITimer> (
	    [this] (CVSTGUITimer*) {
		    if (dirty)
		    {
			    dirty = false;
			    render ();
			    invalid ();
		    }
	    },
	    40, true);
	return CView::attached (parent);
}

bool KickPreview::removed (CView* parent)
{
	if (timer)
	{
		timer->stop ();
		timer = nullptr;
	}
	return CView::removed (parent);
}

void KickPreview::render ()
{
	const double beat = 60.0 / bpm;
	const int pre = static_cast<int> (kPreroll * kFs);
	const int nKick = static_cast<int> (beat * kFs);
	renderedKick = nKick;
	const int total = pre + KickEngine::kLatency + nKick + 64;
	in.assign (total, 0.0);
	outL.assign (total, 0.0);
	outR.assign (total, 0.0);

	// Test 808 (same as lab/kicklab/synth.py kick_808), tuned to the root note.
	const double f0 = rootHz (static_cast<int> (toPlain (kRoot, getParam (kRoot))));
	double phase = 0.0;
	for (int i = 0; i < nKick; ++i)
	{
		const double t = i / kFs;
		const double freq = f0 + (220.0 - f0) * std::exp (-t / 0.03);
		phase += Dsp::kTwoPi * freq / kFs;
		const double amp = std::exp (-t / 0.22) * std::min (1.0, t / 0.001);
		in[pre + i] = 0.9 * amp * std::sin (phase);
	}

	for (uint32_t id = 0; id < kNumParams; ++id)
		engine.setParam (id, getParam (id));
	engine.setTempo (bpm);
	engine.reset ();
	engine.process (in.data (), outL.data (), outR.data (), total);
}

void KickPreview::draw (CDrawContext* ctx)
{
	if (in.empty ())
		render ();
	ctx->setDrawMode (kAntiAliasing | kNonIntegralMode);
	const CRect panel = getViewSize ();
	panelBackground (ctx, panel, 4);
	const CRect r = plotArea (panel);
	const CCoord midY = r.getCenter ().y;
	const CCoord halfH = r.getHeight () / 2 - 1;

	const int pre = static_cast<int> (kPreroll * kFs);
	const int nKick = renderedKick; // must match the buffers, even if the BPM just changed
	const int cols = std::max (2, static_cast<int> (r.getWidth ()));

	// Min/max per pixel column (like a DAW waveform).
	auto band = [&] (const std::vector<double>& a, const std::vector<double>* b, int offset,
	                 std::vector<CPoint>& top, std::vector<CPoint>& bottom, double& peak) {
		top.clear ();
		bottom.clear ();
		for (int c = 0; c < cols; ++c)
		{
			const int s0 = offset + static_cast<int> (static_cast<long long> (c) * nKick / cols);
			const int s1 = offset + static_cast<int> (static_cast<long long> (c + 1) * nKick / cols);
			double lo = 0, hi = 0;
			for (int s = s0; s < std::max (s1, s0 + 1); ++s)
			{
				const double v = b ? 0.5 * (a[s] + (*b)[s]) : a[s];
				lo = std::min (lo, v);
				hi = std::max (hi, v);
				peak = std::max (peak, std::abs (v));
			}
			const CCoord x = r.left + c;
			top.emplace_back (x, midY - std::clamp (hi, -1.0, 1.0) * halfH);
			bottom.emplace_back (x, midY - std::clamp (lo, -1.0, 1.0) * halfH);
		}
	};
	auto fillBand = [&] (const std::vector<CPoint>& top, const std::vector<CPoint>& bottom, const CGradient& g) {
		auto p = Draw::path (ctx);
		p->beginSubpath (top[0]);
		for (size_t i = 1; i < top.size (); ++i)
			p->addLine (top[i]);
		for (size_t i = bottom.size (); i-- > 0;)
			p->addLine (bottom[i]);
		p->closeSubpath ();
		ctx->fillLinearGradient (p, g, CPoint (0, midY - halfH), CPoint (0, midY + halfH));
	};

	std::vector<CPoint> top, bottom;
	double peakDry = 0, peakWet = 0;
	band (in, nullptr, pre, top, bottom, peakDry);
	auto gDry = Draw::gradient2 (Theme::withAlpha (C::textMuted, 0.30), Theme::withAlpha (C::textMuted, 0.30));
	fillBand (top, bottom, *gDry);

	band (outL, &outR, pre + KickEngine::kLatency, top, bottom, peakWet);
	const auto& hot = Theme::Accents::hot;
	auto gWet = owned (CGradient::create ({{0.0, Theme::withAlpha (hot.start, 0.95)},
	                                       {0.5, Theme::withAlpha (hot.end, 0.55)},
	                                       {1.0, Theme::withAlpha (hot.start, 0.95)}}));
	fillBand (top, bottom, *gWet);
	strokePolyline (ctx, top, Theme::withAlpha (hot.start, 0.9), 1, false, true);

	// Kick end marker (Length) — after this the tail gate is closed until the next hit.
	const double len = toPlain (kLength, getParam (kLength)) / 100.0;
	const CCoord xe = r.left + r.getWidth () * len;
	{
		const CCoord dashes[] = {3, 3};
		ctx->setLineStyle (CLineStyle (CLineStyle::kLineCapButt, CLineStyle::kLineJoinMiter, 0, 2, dashes));
		ctx->setLineWidth (1);
		ctx->setFrameColor (C::textMuted);
		ctx->drawLine (CPoint (xe, r.top), CPoint (xe, r.bottom));
	}

	const char* root = Options::roots[static_cast<int> (toPlain (kRoot, getParam (kRoot)))];
	char cap[128];
	std::snprintf (cap, sizeof (cap), "TEST 808 IN %s  ·  %.0f BPM  ·  real engine output", root, 60.0 * kFs / nKick);
	CRect cr (panel.left + 10, panel.top + 3, panel.right - 10, panel.top + kCaptionH - 2);
	Draw::text (ctx, cap, cr, captionFont, C::textMuted, kLeftText);
	char pk[64];
	std::snprintf (pk, sizeof (pk), "PEAK %.1f dBFS", 20.0 * std::log10 (std::max (peakWet, 1e-6)));
	Draw::text (ctx, pk, cr, captionFont, C::textSecondary, kRightText);
	setDirty (false);
}

// =============================================================================================
EnvelopeGraph::EnvelopeGraph (const CRect& size, ParamGetter getter) : CView (size), getParam (std::move (getter))
{
	captionFont = Theme::Font::make (Theme::Font::Role::Caption);
	legendFont = Theme::Font::make (Theme::Font::Role::SelectorLabel);
	setMouseEnabled (false);
}

void EnvelopeGraph::draw (CDrawContext* ctx)
{
	ctx->setDrawMode (kAntiAliasing | kNonIntegralMode);
	const CRect panel = getViewSize ();
	panelBackground (ctx, panel, 10);
	CRect r = plotArea (panel);
	r.inset (0, 4);

	auto p = [this] (uint32_t id) { return toPlain (id, getParam (id)); };
	const double beat = 60.0 / 200.0; // any BPM gives the same picture (all in beats)
	const double klen = p (kLength) / 100.0 * beat;
	const int n = std::max (2, static_cast<int> (r.getWidth () / 2));

	auto curve = [&] (auto fn) {
		std::vector<CPoint> pts;
		pts.reserve (n);
		for (int i = 0; i < n; ++i)
		{
			const double u = static_cast<double> (i) / (n - 1);
			const double v = std::clamp (fn (u), 0.0, 1.0);
			pts.emplace_back (r.left + u * r.getWidth (), r.bottom - v * r.getHeight ());
		}
		return pts;
	};

	// LFOs first (behind), centered on 50 %.
	struct LfoDef { uint32_t base; CColor color; };
	for (const LfoDef& l : {LfoDef {kLfo1Target, Theme::Curve::lfo1}, LfoDef {kLfo2Target, Theme::Curve::lfo2}})
	{
		if (static_cast<int> (p (l.base)) == kTgtOff || p (l.base + 3) <= 0.0)
			continue;
		const int shape = static_cast<int> (p (l.base + 2));
		const double rate = Options::lfoRateBeats[static_cast<int> (p (l.base + 1))];
		const double depth = p (l.base + 3) / 100.0, fade = p (l.base + 4) / 100.0;
		strokePolyline (ctx, curve ([&] (double u) {
			                return 0.5 + 0.5 * Env::lfo (shape, rate, depth, fade, u * klen, u, beat);
		                }),
		                Theme::withAlpha (l.color, 0.85), 1.5, true, false);
	}

	strokePolyline (ctx, curve ([&] (double u) { return Env::amp (u, p (kTailFade) / 100.0); }),
	                Theme::Curve::tail, 1.5, false, false);
	strokePolyline (ctx, curve ([&] (double u) {
		                return Env::density (u, p (kDensStart) / 100.0, p (kDensEnd) / 100.0,
		                                     p (kDensRiseFrom) / 100.0, p (kDensRiseTo) / 100.0);
	                }),
	                Theme::Curve::density, 2, false, true);
	strokePolyline (ctx, curve ([&] (double u) {
		                return Env::sub (u, p (kSubDecay) / 100.0, p (kSubHold) / 100.0, p (kSubSlide) / 100.0);
	                }),
	                Theme::Curve::sub, 2, false, true);
	strokePolyline (ctx, curve ([&] (double u) { return Env::punch (u, p (kPunchTime) / 100.0); }),
	                Theme::Curve::punch, 2, false, true);

	// Caption + legend
	CRect cr (panel.left + 10, panel.top + 3, panel.right - 10, panel.top + kCaptionH - 2);
	Draw::text (ctx, "ONE KICK  ·  0 → 100 %  ·  restarts on every hit", cr, captionFont, C::textMuted, kLeftText);
	struct Item { const char* name; CColor color; };
	const Item items[] = {{"PUNCH", Theme::Curve::punch}, {"SUB", Theme::Curve::sub},
	                      {"DENSITY", Theme::Curve::density}, {"TAIL", Theme::Curve::tail},
	                      {"LFO 1", Theme::Curve::lfo1}, {"LFO 2", Theme::Curve::lfo2}};
	CCoord x = cr.right;
	ctx->setFont (legendFont);
	for (int i = 5; i >= 0; --i)
	{
		const CCoord w = ctx->getStringWidth (items[i].name);
		x -= w;
		Draw::text (ctx, items[i].name, CRect (x, cr.top, x + w + 2, cr.bottom), legendFont, C::textSecondary,
		            kLeftText);
		const CPoint dc (x - 8, cr.getCenter ().y);
		auto pd = Draw::path (ctx);
		pd->addEllipse (CRect (dc.x - 3, dc.y - 3, dc.x + 3, dc.y + 3));
		ctx->setFillColor (items[i].color);
		ctx->drawGraphicsPath (pd, CDrawContext::kPathFilled);
		x -= 24;
	}
	setDirty (false);
}

} // namespace UptempoKick
