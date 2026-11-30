#pragma once
// RBJ-cookbook biquads (TDF-II). Mirror of lab/kicklab/engine.py bq_* (same op order).

#include <algorithm>
#include <cmath>

namespace UptempoKick::Dsp {

inline constexpr double kTwoPi = 6.283185307179586476925286766559;

struct Biquad
{
	double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
	double z1 = 0, z2 = 0;

	inline double process (double x)
	{
		const double y = b0 * x + z1;
		z1 = b1 * x - a1 * y + z2;
		z2 = b2 * x - a2 * y;
		return y;
	}
	void clear () { z1 = z2 = 0; }

	static double clampF (double f, double fs) { return std::min (std::max (f, 10.0), 0.45 * fs); }

	void peak (double fs, double f, double q, double gdb)
	{
		f = clampF (f, fs);
		const double A = std::pow (10.0, gdb / 40.0);
		const double w0 = kTwoPi * f / fs;
		const double cw = std::cos (w0);
		const double al = std::sin (w0) / (2.0 * q);
		const double a0 = 1.0 + al / A;
		b0 = (1.0 + al * A) / a0;
		b1 = (-2.0 * cw) / a0;
		b2 = (1.0 - al * A) / a0;
		a1 = (-2.0 * cw) / a0;
		a2 = (1.0 - al / A) / a0;
	}
	void highpass (double fs, double f, double q)
	{
		f = clampF (f, fs);
		const double w0 = kTwoPi * f / fs;
		const double cw = std::cos (w0);
		const double al = std::sin (w0) / (2.0 * q);
		const double a0 = 1.0 + al;
		b0 = ((1.0 + cw) / 2.0) / a0;
		b1 = (-(1.0 + cw)) / a0;
		b2 = ((1.0 + cw) / 2.0) / a0;
		a1 = (-2.0 * cw) / a0;
		a2 = (1.0 - al) / a0;
	}
	void lowpass (double fs, double f, double q)
	{
		f = clampF (f, fs);
		const double w0 = kTwoPi * f / fs;
		const double cw = std::cos (w0);
		const double al = std::sin (w0) / (2.0 * q);
		const double a0 = 1.0 + al;
		b0 = ((1.0 - cw) / 2.0) / a0;
		b1 = (1.0 - cw) / a0;
		b2 = ((1.0 - cw) / 2.0) / a0;
		a1 = (-2.0 * cw) / a0;
		a2 = (1.0 - al) / a0;
	}
	void allpass (double fs, double f, double q)
	{
		f = clampF (f, fs);
		const double w0 = kTwoPi * f / fs;
		const double cw = std::cos (w0);
		const double al = std::sin (w0) / (2.0 * q);
		const double a0 = 1.0 + al;
		b0 = (1.0 - al) / a0;
		b1 = (-2.0 * cw) / a0;
		b2 = (1.0 + al) / a0;
		a1 = (-2.0 * cw) / a0;
		a2 = (1.0 - al) / a0;
	}
};

} // namespace UptempoKick::Dsp
