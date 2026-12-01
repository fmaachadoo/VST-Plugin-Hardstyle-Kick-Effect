#include "controller.h"
#include "macros.h"
#include "ottformat.h"
#include "params.h"
#include "presets.h"
#include "state.h"
#include "ui/editor.h"

#include "pluginterfaces/base/ustring.h"
#include "public.sdk/source/vst/vstparameters.h"

#include <algorithm>
#include <cstring>

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace UptempoKick {

namespace {

// Range parameter that uses our knob curve (params.h toPlain / toNorm): log scale and the
// expert-zone "warp". FL Studio shows and types values through these two functions.
class SpecParameter : public RangeParameter
{
public:
	using RangeParameter::RangeParameter;
	ParamValue toPlain (ParamValue n) const override { return UptempoKick::toPlain (getInfo ().id, n); }
	ParamValue toNormalized (ParamValue p) const override
	{
		return std::clamp (UptempoKick::toNorm (getInfo ().id, p), 0.0, 1.0);
	}
};

// SSSMASH! OTT knob: normalized value = OTT's own value. FL shows / types it like the real OTT
// ("+10.4 dB", "179", "66 %"), see ottformat.h.
class OttParameter : public Parameter
{
public:
	OttParameter (const TChar* title, ParamID id, ParamValue def)
	: Parameter (title, id, nullptr, def, 0, ParameterInfo::kCanAutomate)
	{
	}
	void toString (ParamValue n, String128 out) const override
	{
		UString (out, 128).fromAscii (OttFormat::text (ottKeyOf (getInfo ().id), n).c_str ());
	}
	bool fromString (const TChar* in, ParamValue& n) const override
	{
		char buf[128] {};
		UString (const_cast<TChar*> (in), 128).toAscii (buf, 128);
		return OttFormat::parse (ottKeyOf (getInfo ().id), buf, n);
	}
};

void toTChar (const char* s, String128 out)
{
	UString (out, 128).fromAscii (s);
}

} // namespace

tresult PLUGIN_API Controller::initialize (FUnknown* context)
{
	tresult result = EditController::initialize (context);
	if (result != kResultOk)
		return result;

	for (uint32_t i = 0; i < kNumParams; ++i)
	{
		const ParamSpec& s = spec (i);
		String128 title, units;
		toTChar (s.name, title);
		toTChar (s.unit, units);
		// Loaders (style, presets) + view settings (OTT stage): not something to automate.
		// Hysteria Preset: not automatable (Part 6: switching it mid-song changes the whole engine B sound at once).
		const bool loader = i == kStyle || i == kPreset || i == kHysteriaPreset || i == kOttPreset || i == kOttStage;
		// Macro anchors (CAPACITOR_SPEC §4.3): set by presets / RESET / INNER WORKINGS edits, never automated.
		const int32 flags = isAnchor (i) ? ParameterInfo::kIsHidden : loader ? 0 : ParameterInfo::kCanAutomate;

		Parameter* p = nullptr;
		if (isOttParam (i))
			p = new OttParameter (title, i, defaultNorm (i));
		else if (s.scale == Scale::List)
		{
			auto* list = new StringListParameter (title, i, nullptr, flags | ParameterInfo::kIsList);
			for (int k = 0; k < s.numOptions; ++k)
			{
				String128 opt;
				toTChar (s.options[k], opt);
				list->appendString (opt);
			}
			p = list;
		}
		else
			p = new SpecParameter (title, i, units, s.min, s.max, s.def, 0, flags);
		p->setPrecision (s.precision);
		p->setNormalized (defaultNorm (i));
		p->getInfo ().defaultNormalizedValue = defaultNorm (i);
		parameters.addParameter (p);
	}
	return kResultOk;
}

tresult PLUGIN_API Controller::setComponentState (IBStream* state)
{
	double values[kNumParams];
	for (uint32_t i = 0; i < kNumParams; ++i)
		values[i] = getParamNormalized (i);
	if (!State::read (state, values))
		return kResultFalse;
	for (uint32_t i = 0; i < kNumParams; ++i)
		setParamNormalized (i, values[i]);
	return kResultOk;
}

IPlugView* PLUGIN_API Controller::createView (FIDString name)
{
	if (FIDStringsEqual (name, ViewType::kEditor))
		return new Editor (this);
	return nullptr;
}

tresult PLUGIN_API Controller::setParamNormalized (ParamID tag, ParamValue value)
{
	tresult result = EditController::setParamNormalized (tag, value);
	if (openEditor)
		openEditor->onParameterChanged (tag, getParamNormalized (tag));
	return result;
}

void Controller::editParam (ParamID id, ParamValue norm)
{
	beginEdit (id);
	setParamNormalized (id, norm);
	performEdit (id, norm);
	endEdit (id);
}

double Controller::effectiveNorm (ParamID id)
{
	return Macros::effective (id, [this] (uint32_t i) { return getParamNormalized (i); });
}

void Controller::resetAll () // CAPACITOR_SPEC §8.2
{
	// Resets: KICK + MOD (= kick preset Default) + macros / anchors (50 %) + the 36 OTT knobs (= OTT preset Default).
	// Keeps: SSSMASH! + HYSTERIA on/off, Hysteria Preset, OTT stage, current tab.
	applyPreset (0);
	editParam (kPreset, toNorm (kPreset, 0));
	applyOttPreset (0);
	editParam (kOttPreset, toNorm (kOttPreset, 0));
}

void Controller::applyPreset (int presetIndex)
{
	// Sound params + macro block only: SSSMASH! / HYSTERIA stay as they are. Sets kStyle directly through
	// editParam -> does NOT run applyStyle (that would overwrite the preset's MOD values).
	for (uint32_t id = 0; id < kNumParams; ++id)
		if (isPresetParam (id))
			editParam (id, presetNorm (presetIndex, id));
}

void Controller::applyOttPreset (int presetIndex)
{
	for (uint32_t id = kOttFirst; id < kOttEnd; ++id)
		editParam (id, ottPresetNorm (presetIndex, id));
}

bool Controller::ottPresetEdited ()
{
	const int p = static_cast<int> (toPlain (kOttPreset, getParamNormalized (kOttPreset)));
	return !ottPresetMatches (p, [this] (uint32_t id) { return getParamNormalized (id); });
}

bool Controller::presetEdited ()
{
	const int p = static_cast<int> (toPlain (kPreset, getParamNormalized (kPreset)));
	return !presetMatches (p, [this] (uint32_t id) { return getParamNormalized (id); });
}

void Controller::applyStyle (int styleIndex)
{
	const StylePreset& s = kStylePresets[std::clamp (styleIndex, 0, 2)];
	const std::pair<ParamIds, double> values[] = {
	    {kPunchTime, s.punchTime}, {kSubDecay, s.subDecay}, {kSubHold, s.subHold},
	    {kSubSlide, s.subSlide},   {kDensStart, s.densStart}, {kDensEnd, s.densEnd},
	    {kDensRiseFrom, s.riseFrom}, {kDensRiseTo, s.riseTo}, {kTailFade, s.tailFade},
	};
	for (const auto& [id, plain] : values)
		editParam (id, std::clamp (toNorm (id, plain), 0.0, 1.0));
}

// ---- VU meters (CAPACITOR_SPEC §6.1) -------------------------------------------------------------------
tresult PLUGIN_API Controller::notify (IMessage* message)
{
	if (dataExchange.onMessage (message))
		return kResultTrue;
	return EditController::notify (message);
}

void PLUGIN_API Controller::queueOpened (DataExchangeUserContextID, uint32, TBool& dispatchOnBackgroundThread)
{
	dispatchOnBackgroundThread = false; // UI thread is fine: ~30 tiny blocks per second
}

void PLUGIN_API Controller::queueClosed (DataExchangeUserContextID) {}

void PLUGIN_API Controller::onDataExchangeBlocksReceived (DataExchangeUserContextID, uint32 numBlocks,
                                                          DataExchangeBlock* blocks, TBool)
{
	auto maxInto = [] (std::atomic<float>& a, float v) {
		float cur = a.load ();
		while (v > cur && !a.compare_exchange_weak (cur, v)) {}
	};
	for (uint32 i = 0; i < numBlocks; ++i)
	{
		if (blocks[i].data == nullptr || blocks[i].size < sizeof (Dsp::MeterReport))
			continue;
		Dsp::MeterReport r;
		std::memcpy (&r, blocks[i].data, sizeof (r));
		msL = r.msL; // newest wins (already smoothed by the VU ballistics)
		msR = r.msR;
		maxInto (peakL, r.peakL); // peaks add up until the editor takes them
		maxInto (peakR, r.peakR);
		++reports;
	}
}

MeterState Controller::takeMeter ()
{
	MeterState s;
	s.msL = msL.load ();
	s.msR = msR.load ();
	s.peakL = peakL.exchange (0.f);
	s.peakR = peakR.exchange (0.f);
	s.reports = reports.load ();
	return s;
}

void Controller::editorAttached (EditorView* view) { openEditor = dynamic_cast<Editor*> (view); }

void Controller::editorRemoved (EditorView* view)
{
	if (openEditor == view)
		openEditor = nullptr;
}

} // namespace UptempoKick
