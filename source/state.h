#pragma once
// Saved state format (inside the FL Studio project):
//   int32 version (=2), int32 count, then `count` doubles (normalized, param-ID order).
// Unknown/old data is ignored; missing params keep their current value.

#include "params.h"

#include "base/source/fstreamer.h"
#include "pluginterfaces/base/ibstream.h"

#include <algorithm>

namespace UptempoKick::State {

inline constexpr Steinberg::int32 kVersion = 2;

inline bool write (Steinberg::IBStream* stream, const double* values)
{
	if (!stream)
		return false;
	Steinberg::IBStreamer s (stream, kLittleEndian);
	s.writeInt32 (kVersion);
	s.writeInt32 (static_cast<Steinberg::int32> (kNumParams));
	for (uint32_t i = 0; i < kNumParams; ++i)
		s.writeDouble (values[i]);
	return true;
}

inline bool read (Steinberg::IBStream* stream, double* values)
{
	if (!stream)
		return false;
	Steinberg::IBStreamer s (stream, kLittleEndian);
	Steinberg::int32 version = 0, count = 0;
	if (!s.readInt32 (version) || version != kVersion || !s.readInt32 (count))
		return true; // v0.1 test-build state or unknown: keep defaults
	for (Steinberg::int32 i = 0; i < count; ++i)
	{
		double v = 0;
		if (!s.readDouble (v))
			break;
		if (i < static_cast<Steinberg::int32> (kNumParams))
			values[i] = std::clamp (v, 0.0, 1.0);
	}
	return true;
}

} // namespace UptempoKick::State
