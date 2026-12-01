#pragma once
#include "dsp/kickengine.h"
#include "dsp/meter.h"
#include "dsp/sanatorium.h"
#include "public.sdk/source/vst/utility/dataexchange.h"
#include "public.sdk/source/vst/vstaudioeffect.h"

#include <array>
#include <atomic>
#include <memory>
#include <vector>

namespace UptempoKick {

// The audio part. Runs on the real-time audio thread:
// no memory allocation, no locks, no file I/O in process().
class Processor : public Steinberg::Vst::AudioEffect
{
public:
	Processor ();

	static Steinberg::FUnknown* createInstance (void*)
	{
		return static_cast<Steinberg::Vst::IAudioProcessor*> (new Processor);
	}

	Steinberg::tresult PLUGIN_API initialize (Steinberg::FUnknown* context) override;
	Steinberg::tresult PLUGIN_API setBusArrangements (Steinberg::Vst::SpeakerArrangement* inputs,
	                                                  Steinberg::int32 numIns,
	                                                  Steinberg::Vst::SpeakerArrangement* outputs,
	                                                  Steinberg::int32 numOuts) override;
	Steinberg::tresult PLUGIN_API canProcessSampleSize (Steinberg::int32 symbolicSampleSize) override;
	Steinberg::tresult PLUGIN_API setupProcessing (Steinberg::Vst::ProcessSetup& setup) override;
	Steinberg::tresult PLUGIN_API setActive (Steinberg::TBool state) override;
	// Processor <-> controller link: opens the VU meter Data Exchange queue (CAPACITOR_SPEC §6.1).
	Steinberg::tresult PLUGIN_API connect (Steinberg::Vst::IConnectionPoint* other) override;
	Steinberg::tresult PLUGIN_API disconnect (Steinberg::Vst::IConnectionPoint* other) override;
	Steinberg::tresult PLUGIN_API process (Steinberg::Vst::ProcessData& data) override;
	Steinberg::tresult PLUGIN_API setState (Steinberg::IBStream* state) override;
	Steinberg::tresult PLUGIN_API getState (Steinberg::IBStream* state) override;
	// Constant (SANATORIUM_SPEC §4.4): engine A + OTT x3 + limiter + HYSTERIA slot, whatever is on.
	Steinberg::uint32 PLUGIN_API getLatencySamples () override
	{
		return static_cast<Steinberg::uint32> (KickEngine::kLatency + sanatorium.latency ());
	}

private:
	template <typename SampleType>
	void processAudio (Steinberg::Vst::AudioBusBuffers& in, Steinberg::Vst::AudioBusBuffers& out,
	                   SampleType** inCh, SampleType** outCh, Steinberg::int32 numSamples);

	void pushOtt (); // OTT params that changed -> sanatorium (coefficients). Audio thread only.
	void pushHysteriaPreset (); // Hysteria Preset changed -> engine B's params. Audio thread only.
	void pushMacros (); // CAPACITOR macros: effective child values -> engine A (macros.h). Audio thread only.
	void sendMeter (const Dsp::MeterReport& r); // one VU report -> Data Exchange (dropped when the queue is full)

	KickEngine engine;
	Dsp::Sanatorium sanatorium; // SSSMASH! + HYSTERIA (engine B), after the engine
	// Per OTT stage: params changed since the last pushOtt(). Set from setState (other thread) too.
	std::atomic<bool> ottDirty[kOttStages] {true, true, true};
	std::atomic<bool> hystPresetDirty {true};
	// Host values (what FL sees and saves). Engine A gets the same, except the macro children: their
	// effective value (v_a + macro + anchor, CAPACITOR_SPEC §4.3).
	std::array<double, kNumParams> values {};
	std::atomic<bool> macrosDirty {true};
	std::vector<double> monoIn, outL, outR; // sized in setupProcessing (not in process)
	Dsp::Meter meter; // VU meters L / R on the final output (meter.h)
	// Real-time safe processor -> controller queue. Uses the host's IDataExchangeHandler when it has one,
	// else the SDK's IMessage fallback (lock-free ring buffer + a main-thread timer).
	std::unique_ptr<Steinberg::Vst::DataExchangeHandler> dataExchange;
};

} // namespace UptempoKick
