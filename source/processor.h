#pragma once
#include "dsp/kickengine.h"
#include "public.sdk/source/vst/vstaudioeffect.h"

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
	Steinberg::tresult PLUGIN_API process (Steinberg::Vst::ProcessData& data) override;
	Steinberg::tresult PLUGIN_API setState (Steinberg::IBStream* state) override;
	Steinberg::tresult PLUGIN_API getState (Steinberg::IBStream* state) override;
	Steinberg::uint32 PLUGIN_API getLatencySamples () override { return KickEngine::kLatency; }

private:
	template <typename SampleType>
	void processAudio (Steinberg::Vst::AudioBusBuffers& in, Steinberg::Vst::AudioBusBuffers& out,
	                   SampleType** inCh, SampleType** outCh, Steinberg::int32 numSamples);

	KickEngine engine;
	std::vector<double> monoIn, outL, outR; // sized in setupProcessing (not in process)
};

} // namespace UptempoKick
