#pragma once
#include "pluginterfaces/base/funknown.h"

namespace UptempoKick {

// Unique IDs. Never change them after release, or FL Studio will not find saved instances.
static const Steinberg::FUID kProcessorUID (0x889E5094, 0x51FD4396, 0x962663D8, 0xAA1F78C7);
static const Steinberg::FUID kControllerUID (0xC9DB7C25, 0xC1674F63, 0xB127EA88, 0x801D498D);

} // namespace UptempoKick
