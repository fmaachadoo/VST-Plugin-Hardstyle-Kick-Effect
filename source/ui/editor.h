#pragma once
// The plugin window: header + 3 tabs (KICK = sound knobs, MOD = envelopes/LFOs,
// SANATORIUM SETTINGS = SSSMASH! / HYSTERIA settings) + bottom strip (square toggles).
// Builds the views and links controls <-> parameters.

#include "../params.h"
#include "public.sdk/source/vst/vstguieditor.h"
#include "pluginterfaces/vst/vsttypes.h"
#include "vstgui/lib/controls/icontrollistener.h"
#include "vstgui/lib/cvstguitimer.h"

#include <array>

namespace VSTGUI { class CViewContainer; }

namespace UptempoKick {

class Controller;
class KickPreview;
class EnvelopeGraph;
class TabBar;
class SelectorView;
class CreditsView;

class Editor : public Steinberg::Vst::VSTGUIEditor, public VSTGUI::IControlListener
{
public:
	explicit Editor (Controller* controller);

	bool PLUGIN_API open (void* parent, const VSTGUI::PlatformType& platformType) override;
	void PLUGIN_API close () override;

	// UI -> host
	void valueChanged (VSTGUI::CControl* control) override;
	void beginEdit (VSTGUI_INT32 index) override;
	void endEdit (VSTGUI_INT32 index) override;

	// Host -> UI
	void onParameterChanged (Steinberg::Vst::ParamID id, Steinberg::Vst::ParamValue value);

private:
	void buildKickTab (VSTGUI::CViewContainer* tab);
	void buildModTab (VSTGUI::CViewContainer* tab);
	void buildSanatoriumTab (VSTGUI::CViewContainer* tab);
	void addKnob (VSTGUI::CViewContainer* tab, ParamIds id, const VSTGUI::CRect& cell, int accent, bool small);
	void addSelector (VSTGUI::CViewContainer* tab, ParamIds id, const VSTGUI::CRect& cell, int accent);
	void showTab (int index);
	void showOttStage (int stage); // SANATORIUM tab: show the 12 knobs of OTT 1, 2 or 3
	void setPreviewBpm (int index);
	double param (uint32_t id) const;

	Controller* ctrl;
	std::array<VSTGUI::CControl*, kNumParams> controls {};
	static constexpr int kNumTabs = 3;
	VSTGUI::CViewContainer* tabs[kNumTabs] {};
	TabBar* tabBar = nullptr;
	TabBar* bpmToggle = nullptr;
	SelectorView* presetView = nullptr; // header kick preset selector (shows the "edited" dot)
	SelectorView* ottPresetView = nullptr; // SANATORIUM tab OTT preset selector (same dot)
	KickPreview* preview = nullptr;
	EnvelopeGraph* graph = nullptr;
	CreditsView* credits = nullptr; // "?" dialog (top-most view, hidden until opened)
	VSTGUI::SharedPointer<VSTGUI::CVSTGUITimer> pulseTimer; // expert-zone pulse (UI only)
};

} // namespace UptempoKick
