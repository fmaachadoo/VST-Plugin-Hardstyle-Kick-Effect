#pragma once
// Edgewise VU meter (CAPACITOR page, left = L, right = R). Spec: CAPACITOR_SPEC §6.1, UI_STYLE.md §6.15.
// Only draws: the editor's meter timer feeds it the needle position + peak lamp (Editor::updateMeters).

#include "vstgui/lib/cfont.h"
#include "vstgui/lib/cview.h"

#include <string>

namespace UptempoKick {

class VuMeterView : public VSTGUI::CView
{
public:
	VuMeterView (const VSTGUI::CRect& size, std::string label);
	// pos = needle 0 (bottom, -20 VU) ... 1 (top, +3 VU), see Dsp::Meter::scalePos. Redraws only on a change.
	void setLevel (double pos, bool lamp);
	void draw (VSTGUI::CDrawContext* context) override;

private:
	VSTGUI::CRect faceRect () const;
	double pos = 0.0;
	bool lamp = false;
	std::string label;
	VSTGUI::SharedPointer<VSTGUI::CFontDesc> scaleFont, labelFont;
};

} // namespace UptempoKick
