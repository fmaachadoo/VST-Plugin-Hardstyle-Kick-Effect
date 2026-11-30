#pragma once
// KICK tab preview: runs the REAL engine (same C++ code as the audio) on a test 808
// in the selected root note @ the preview BPM (200 or 240), and draws the result. Updates when params change.

#include "../dsp/kickengine.h"
#include "theme.h"
#include "vstgui/lib/cview.h"
#include "vstgui/lib/cvstguitimer.h"

#include <functional>
#include <vector>

namespace UptempoKick {

class KickPreview : public VSTGUI::CView
{
public:
	using ParamGetter = std::function<double (uint32_t)>;

	KickPreview (const VSTGUI::CRect& size, ParamGetter getter);

	void markDirty () { dirty = true; }
	void setBpm (double b) { if (b != bpm) { bpm = b; dirty = true; } }
	void draw (VSTGUI::CDrawContext* context) override;
	bool attached (VSTGUI::CView* parent) override;
	bool removed (VSTGUI::CView* parent) override;

private:
	void render ();

	ParamGetter getParam;
	KickEngine engine;
	std::vector<double> in, outL, outR;
	bool dirty = true;
	double bpm = 200.0;
	int renderedKick = 0; // kick length (samples) of the last render
	VSTGUI::SharedPointer<VSTGUI::CVSTGUITimer> timer;
	VSTGUI::SharedPointer<VSTGUI::CFontDesc> captionFont;

	static constexpr double kFs = 44100.0;
	static constexpr double kPreroll = 0.02;
};

// MOD tab graph: all envelopes + LFOs over one kick, from the current params.
class EnvelopeGraph : public VSTGUI::CView
{
public:
	using ParamGetter = std::function<double (uint32_t)>;

	EnvelopeGraph (const VSTGUI::CRect& size, ParamGetter getter);
	void draw (VSTGUI::CDrawContext* context) override;

private:
	ParamGetter getParam;
	VSTGUI::SharedPointer<VSTGUI::CFontDesc> captionFont, legendFont;
};

} // namespace UptempoKick
