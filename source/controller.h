#pragma once
#include "dsp/meter.h"
#include "pluginterfaces/vst/ivstdataexchange.h"
#include "public.sdk/source/vst/utility/dataexchange.h"
#include "public.sdk/source/vst/vsteditcontroller.h"

#include <atomic>

namespace UptempoKick {

class Editor;

// Latest VU meter state (CAPACITOR_SPEC §6.1), read by the editor's meter timer.
struct MeterState
{
	float msL = 0.f, msR = 0.f;     // mean square of the newest report
	float peakL = 0.f, peakR = 0.f; // max peak since the last takeMeter()
	uint32_t reports = 0;           // counts up with every report (the editor sees "no new data")
};

// Parameters + UI. Runs on the UI thread (not real-time).
// Also receives the VU meter reports from the processor (Data Exchange API, CAPACITOR_SPEC §6.1).
class Controller : public Steinberg::Vst::EditController, public Steinberg::Vst::IDataExchangeReceiver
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

	// Processor messages: the Data Exchange fallback (hosts without IDataExchangeHandler) arrives here.
	Steinberg::tresult PLUGIN_API notify (Steinberg::Vst::IMessage* message) override;

	// IDataExchangeReceiver: VU meter reports (one Dsp::MeterReport per block).
	void PLUGIN_API queueOpened (Steinberg::Vst::DataExchangeUserContextID userContextID, Steinberg::uint32 blockSize,
	                             Steinberg::TBool& dispatchOnBackgroundThread) override;
	void PLUGIN_API queueClosed (Steinberg::Vst::DataExchangeUserContextID userContextID) override;
	void PLUGIN_API onDataExchangeBlocksReceived (Steinberg::Vst::DataExchangeUserContextID userContextID,
	                                              Steinberg::uint32 numBlocks, Steinberg::Vst::DataExchangeBlock* blocks,
	                                              Steinberg::TBool onBackgroundThread) override;
	// Editor meter timer: newest levels + peaks since the last call (peaks are reset).
	MeterState takeMeter ();

	void editorAttached (Steinberg::Vst::EditorView* view) override;
	void editorRemoved (Steinberg::Vst::EditorView* view) override;

	// UI action: "Env Style" switch loads its envelope preset into the MOD-tab params.
	void applyStyle (int styleIndex);
	// UI action: "Reset" button -> KICK + MOD = preset "Default", 36 OTT knobs = OTT preset "Default".
	// SSSMASH! / HYSTERIA / Hysteria Preset stay (CAPACITOR_SPEC §8.2).
	void resetAll ();
	// UI action: kick preset selector -> loads all KICK + MOD params + macros / anchors at 50 % (presets.h).
	// Not on project load.
	// Sets the sound params only; the caller sets kPreset itself.
	void applyPreset (int presetIndex);
	// True when any sound param differs from the selected kick preset (header "edited" dot).
	bool presetEdited ();
	// UI action: OTT preset selector (SANATORIUM tab) -> loads all 36 OTT params. Caller sets kOttPreset.
	void applyOttPreset (int presetIndex);
	// True when any OTT param differs from the selected OTT preset ("edited" dot).
	bool ottPresetEdited ();
	// Value you hear: a CAPACITOR macro child (Drive, Punch, ...) = its effective value (macros.h), else the param.
	double effectiveNorm (Steinberg::Vst::ParamID id);
	// UI action: set one param as a full user edit (begin/perform/end).
	void editParam (Steinberg::Vst::ParamID id, Steinberg::Vst::ParamValue norm);

	DEFINE_INTERFACES
		DEF_INTERFACE (Steinberg::Vst::IDataExchangeReceiver)
	END_DEFINE_INTERFACES (EditController)
	DELEGATE_REFCOUNT (EditController)

private:
	Editor* openEditor = nullptr;
	Steinberg::Vst::DataExchangeReceiverHandler dataExchange {this};
	// Written by the receiver (UI thread, or a host background thread), read by the editor timer.
	std::atomic<float> msL {0.f}, msR {0.f}, peakL {0.f}, peakR {0.f};
	std::atomic<uint32_t> reports {0};
};

} // namespace UptempoKick
