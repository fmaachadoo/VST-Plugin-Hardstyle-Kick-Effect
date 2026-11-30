#include "processor.h"
#include "plugids.h"
#include "state.h"

#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"

#include <algorithm>

#if defined(_M_X64) || defined(__x86_64__)
#include <xmmintrin.h>
#define UK_HAS_SSE 1
#endif

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace UptempoKick {

Processor::Processor () { setControllerClass (kControllerUID); }

tresult PLUGIN_API Processor::initialize (FUnknown* context)
{
	tresult result = AudioEffect::initialize (context);
	if (result != kResultOk)
		return result;
	// Effect plugin on an FL mixer track: stereo in -> stereo out.
	addAudioInput (STR16 ("Stereo In"), SpeakerArr::kStereo);
	addAudioOutput (STR16 ("Stereo Out"), SpeakerArr::kStereo);
	return kResultOk;
}

tresult PLUGIN_API Processor::setBusArrangements (SpeakerArrangement* inputs, int32 numIns,
                                                  SpeakerArrangement* outputs, int32 numOuts)
{
	if (numIns == 1 && numOuts == 1 && inputs[0] == outputs[0] &&
	    (inputs[0] == SpeakerArr::kMono || inputs[0] == SpeakerArr::kStereo))
		return AudioEffect::setBusArrangements (inputs, numIns, outputs, numOuts);
	return kResultFalse;
}

tresult PLUGIN_API Processor::canProcessSampleSize (int32 symbolicSampleSize)
{
	return (symbolicSampleSize == kSample32 || symbolicSampleSize == kSample64) ? kResultTrue
	                                                                            : kResultFalse;
}

tresult PLUGIN_API Processor::setupProcessing (ProcessSetup& setup)
{
	const size_t n = static_cast<size_t> (std::max<int32> (setup.maxSamplesPerBlock, 1));
	monoIn.assign (n, 0.0);
	outL.assign (n, 0.0);
	outR.assign (n, 0.0);
	engine.prepare (setup.sampleRate);
	for (auto& d : ottDirty)
		d = true;
	pushOtt (); // values first: prepare() computes the OTT coefficients for the new sample rate
	sanatorium.prepare (setup.sampleRate, static_cast<int> (n));
	hystPresetDirty = true;
	pushHysteriaPreset ();
	return AudioEffect::setupProcessing (setup);
}

tresult PLUGIN_API Processor::setActive (TBool state)
{
	if (state)
	{
		engine.reset ();
		sanatorium.reset ();
	}
	return AudioEffect::setActive (state);
}

void Processor::pushOtt ()
{
	static_assert (Dsp::Ott::kNumKeys == kOttKeys, "params.h OTT keys != Dsp::Ott");
	for (int k = 0; k < kOttStages; ++k)
	{
		if (!ottDirty[k].exchange (false))
			continue;
		double raw[kOttKeys];
		for (int j = 0; j < kOttKeys; ++j)
			raw[j] = engine.getParam (ottParam (k, j));
		sanatorium.setOtt (k, raw);
	}
}

void Processor::pushHysteriaPreset ()
{
	if (hystPresetDirty.exchange (false))
		sanatorium.setHysteriaPreset (static_cast<int> (toPlain (kHysteriaPreset, engine.getParam (kHysteriaPreset))));
}

template <typename SampleType>
void Processor::processAudio (AudioBusBuffers& in, AudioBusBuffers& out, SampleType** inCh,
                              SampleType** outCh, int32 numSamples)
{
	const int32 nIn = in.numChannels;
	const int32 nOut = out.numChannels;
	const int32 block = static_cast<int32> (monoIn.size ());

	for (int32 start = 0; start < numSamples; start += block)
	{
		const int32 n = std::min (block, numSamples - start);
		// The kick is processed in mono (a kick's core must be mono). Width is added at the end.
		for (int32 i = 0; i < n; ++i)
		{
			double m = 0.0;
			for (int32 ch = 0; ch < nIn; ++ch)
				m += static_cast<double> (inCh[ch][start + i]);
			monoIn[i] = nIn > 0 ? m / nIn : 0.0;
		}
		engine.process (monoIn.data (), outL.data (), outR.data (), n);
		for (int h = 0; h < engine.numNewHits (); ++h)
			sanatorium.addHit (engine.newHit (h)); // HYSTERIA engine B uses A's hits
		sanatorium.process (outL.data (), outR.data (), n, engine.getParam (kSssmash) >= 0.5,
		                    engine.getParam (kHysteria) >= 0.5);
		for (int32 i = 0; i < n; ++i)
		{
			if (nOut >= 2)
			{
				outCh[0][start + i] = static_cast<SampleType> (outL[i]);
				outCh[1][start + i] = static_cast<SampleType> (outR[i]);
			}
			else if (nOut == 1)
				outCh[0][start + i] = static_cast<SampleType> (0.5 * (outL[i] + outR[i]));
		}
	}
	out.silenceFlags = 0;
}

tresult PLUGIN_API Processor::process (ProcessData& data)
{
	// Parameter changes (last value per block; envelopes do the fast movement).
	if (auto* changes = data.inputParameterChanges)
	{
		const int32 count = changes->getParameterCount ();
		for (int32 i = 0; i < count; ++i)
		{
			IParamValueQueue* queue = changes->getParameterData (i);
			if (!queue)
				continue;
			ParamValue value;
			int32 offset;
			const int32 points = queue->getPointCount ();
			const ParamID id = queue->getParameterId ();
			if (points > 0 && queue->getPoint (points - 1, offset, value) == kResultTrue && id < kNumParams)
			{
				engine.setParam (id, value);
				if (isOttParam (id))
					ottDirty[ottStageOf (id)] = true;
				else if (id == kHysteriaPreset)
					hystPresetDirty = true;
			}
		}
	}
	pushOtt (); // OTT knobs: new coefficients once per block (only the stages that changed)
	pushHysteriaPreset ();

	// Host tempo -> kick length + LFO sync. Falls back to 200 BPM.
	if (data.processContext && (data.processContext->state & ProcessContext::kTempoValid))
	{
		engine.setTempo (data.processContext->tempo);
		sanatorium.setTempo (data.processContext->tempo);
	}

	if (data.numSamples <= 0 || data.numInputs == 0 || data.numOutputs == 0)
		return kResultOk;

#ifdef UK_HAS_SSE
	// Flush denormals to zero (decaying filters / detectors in silence would get very slow).
	const unsigned int csr = _mm_getcsr ();
	_mm_setcsr (csr | 0x8040); // FTZ + DAZ
#endif
	AudioBusBuffers& in = data.inputs[0];
	AudioBusBuffers& out = data.outputs[0];
	if (data.symbolicSampleSize == kSample32)
		processAudio<Sample32> (in, out, in.channelBuffers32, out.channelBuffers32, data.numSamples);
	else
		processAudio<Sample64> (in, out, in.channelBuffers64, out.channelBuffers64, data.numSamples);
#ifdef UK_HAS_SSE
	_mm_setcsr (csr);
#endif
	return kResultOk;
}

tresult PLUGIN_API Processor::setState (IBStream* state)
{
	double values[kNumParams];
	for (uint32_t i = 0; i < kNumParams; ++i)
		values[i] = engine.getParam (i);
	if (!State::read (state, values))
		return kResultFalse;
	for (uint32_t i = 0; i < kNumParams; ++i)
		engine.setParam (i, values[i]);
	for (auto& d : ottDirty)
		d = true; // applied at the start of the next process()
	hystPresetDirty = true;
	return kResultOk;
}

tresult PLUGIN_API Processor::getState (IBStream* state)
{
	double values[kNumParams];
	for (uint32_t i = 0; i < kNumParams; ++i)
		values[i] = engine.getParam (i);
	return State::write (state, values) ? kResultOk : kResultFalse;
}

} // namespace UptempoKick
