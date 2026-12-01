#pragma once
#include "public.sdk/source/vst/vsteditcontroller.h"

namespace UptempoKick {

class Editor;

// Parameters + UI. Runs on the UI thread (not real-time).
class Controller : public Steinberg::Vst::EditController
{
public:
	static Steinberg::FUnknown* createInstance (void*)
	{
		return static_cast<Steinberg::Vst::IEditController*> (new Controller);
	}

	Steinberg::tresult PLUGIN_API initialize (Steinberg::FUnknown* context) override;
	Steinberg::tresult PLUGIN_API setComponentState (Steinberg::IBStream* state) override;
	Steinberg::IPlugView* PLUGIN_API createView (Steinberg::FIDString name) override;

	// Host -> UI: called when FL changes a value (automation, preset load...).
	Steinberg::tresult PLUGIN_API setParamNormalized (Steinberg::Vst::ParamID tag,
	                                                  Steinberg::Vst::ParamValue value) override;

	void editorAttached (Steinberg::Vst::EditorView* view) override;
	void editorRemoved (Steinberg::Vst::EditorView* view) override;

	// UI action: "Env Style" switch loads its envelope preset into the MOD-tab params.
	void applyStyle (int styleIndex);
	// UI action: "Reset" button -> KICK + MOD = preset "Default", 36 OTT knobs = OTT preset "Default".
	// SSSMASH! / HYSTERIA / Hysteria Preset stay (CAPACITOR_SPEC §8.2).
	void resetAll ();
	// UI action: kick preset selector -> loads all KICK + MOD params (presets.h). Not on project load.
	// Sets the sound params only; the caller sets kPreset itself.
	void applyPreset (int presetIndex);
	// True when any sound param differs from the selected kick preset (header "edited" dot).
	bool presetEdited ();
	// UI action: OTT preset selector (SANATORIUM tab) -> loads all 36 OTT params. Caller sets kOttPreset.
	void applyOttPreset (int presetIndex);
	// True when any OTT param differs from the selected OTT preset ("edited" dot).
	bool ottPresetEdited ();
	// UI action: set one param as a full user edit (begin/perform/end).
	void editParam (Steinberg::Vst::ParamID id, Steinberg::Vst::ParamValue norm);

private:
	Editor* openEditor = nullptr;
};

} // namespace UptempoKick
