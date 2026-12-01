#pragma once
// The plugin window: header (tabs CAPACITOR | INNER WORKINGS, preset, RESET) + bottom strip (square toggles).
// CAPACITOR = macro page (CAPACITOR_SPEC §3.3). INNER WORKINGS = sub-tabs KICK (sound knobs),
// MOD (envelopes / LFOs), SANATORIUM SETTINGS (SSSMASH! / HYSTERIA settings).
// Builds the views and links controls <-> parameters. One parameter can have two views (INNER WORKINGS
// = `controls`, CAPACITOR = `mirrors`, optionally with a different knob mapping).

#include "../params.h"
#include "theme.h"
#include "public.sdk/source/vst/vstguieditor.h"
#include "pluginterfaces/vst/vsttypes.h"
#include "vstgui/lib/controls/icontrollistener.h"
#include "vstgui/lib/cvstguitimer.h"

#include <array>
#include <chrono>
#include <functional>
#include <vector>

namespace VSTGUI { class CViewContainer; }

namespace UptempoKick {

class Controller;
class KickPreview;
class EnvelopeGraph;
class TabBar;
class SelectorView;
class CreditsView;
class KnobView;
class VisorView;
class VuMeterView;
class CapacitorView;
class GlowView;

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
	// A second view of a parameter (CAPACITOR page). `show` puts the param value (normalized) on the view,
	// `toParam` turns the view value back into the param value. Empty = the same value (1:1).
	struct Mirror
	{
		Steinberg::Vst::ParamID id;
		VSTGUI::CControl* view;
		std::function<void (VSTGUI::CControl*, double)> show;
		std::function<double (float)> toParam;
	};

	void buildCapacitorTab (VSTGUI::CViewContainer* tab);
	void buildKickTab (VSTGUI::CViewContainer* tab);
	void buildModTab (VSTGUI::CViewContainer* tab);
	void buildSanatoriumTab (VSTGUI::CViewContainer* tab);
	KnobView* makeKnob (ParamIds id, const VSTGUI::CRect& cell, int accent, const Theme::KnobStyle& style);
	void addKnob (VSTGUI::CViewContainer* tab, ParamIds id, const VSTGUI::CRect& cell, int accent, bool small);
	void addSelector (VSTGUI::CViewContainer* tab, ParamIds id, const VSTGUI::CRect& cell, int accent,
	                  bool mirror = false);
	void addMirror (VSTGUI::CViewContainer* tab, Mirror m);
	void showTab (int main, int sub);
	void showOttStage (int stage); // SANATORIUM tab: show the 12 knobs of OTT 1, 2 or 3
	void setPreviewBpm (int index);
	void updateMeters (); // meter timer: controller's newest VU report -> the 2 VU views
	void updateWobble (); // WOBBLE label = "WOBBLE · <LFO 1 target>", muted when the target is Off
	double param (uint32_t id) const; // host value (for a macro child: v_a)
	double shown (uint32_t id) const; // value you hear (for a macro child: effective, macros.h)

	Controller* ctrl;
	std::array<VSTGUI::CControl*, kNumParams> controls {};
	std::vector<Mirror> mirrors;
	static constexpr int kNumTabs = 3; // INNER WORKINGS sub-tabs
	VSTGUI::CViewContainer* capTab = nullptr;
	VSTGUI::CViewContainer* tabs[kNumTabs] {};
	TabBar* tabBar = nullptr;    // header: CAPACITOR | INNER WORKINGS
	TabBar* subTabBar = nullptr; // INNER WORKINGS: KICK | MOD | SANATORIUM SETTINGS
	VisorView* outputVisor = nullptr;
	KnobView* wobbleKnob = nullptr; // CAPACITOR WOBBLE (label follows the LFO 1 target)
	TabBar* bpmToggle = nullptr;
	SelectorView* presetView = nullptr; // header kick preset selector (shows the "edited" dot)
	SelectorView* ottPresetView = nullptr; // SANATORIUM tab OTT preset selector (same dot)
	KickPreview* preview = nullptr;
	EnvelopeGraph* graph = nullptr;
	CreditsView* credits = nullptr; // "?" dialog (top-most view, hidden until opened)
	VSTGUI::SharedPointer<VSTGUI::CVSTGUITimer> pulseTimer; // expert-zone pulse (UI only)
	VSTGUI::SharedPointer<VSTGUI::CVSTGUITimer> meterTimer; // VU meters (~30 fps)
	VuMeterView* vuL = nullptr;
	VuMeterView* vuR = nullptr;
	CapacitorView* capView = nullptr; // CAPACITOR page image (Part 6)
	GlowView* glowView = nullptr;     // output glow over the whole window
	uint32_t meterReports = 0;            // controller report counter seen last
	double meterMs[2] {};                 // mean square shown (L, R)
	std::chrono::steady_clock::time_point lastReport {}, lampUntil[2] {};
};

} // namespace UptempoKick
