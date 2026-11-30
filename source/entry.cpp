// Plugin factory: tells the host (FL Studio) which classes this .vst3 contains.
#include "controller.h"
#include "plugids.h"
#include "processor.h"
#include "version.h"

#include "public.sdk/source/main/pluginfactory.h"

using namespace Steinberg;
using namespace Steinberg::Vst;

BEGIN_FACTORY_DEF (stringCompanyName, stringCompanyWeb, stringCompanyEmail)

	DEF_CLASS2 (INLINE_UID_FROM_FUID (UptempoKick::kProcessorUID),
	            PClassInfo::kManyInstances,
	            kVstAudioEffectClass,
	            stringPluginName,
	            Vst::kDistributable,
	            "Fx|Distortion",
	            FULL_VERSION_STR,
	            kVstVersionString,
	            UptempoKick::Processor::createInstance)

	DEF_CLASS2 (INLINE_UID_FROM_FUID (UptempoKick::kControllerUID),
	            PClassInfo::kManyInstances,
	            kVstComponentControllerClass,
	            stringPluginName "Controller",
	            0,
	            "",
	            FULL_VERSION_STR,
	            kVstVersionString,
	            UptempoKick::Controller::createInstance)

END_FACTORY
