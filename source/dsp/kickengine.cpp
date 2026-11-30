#include "kickengine.h"
#include "envelopes.h"

#include <algorithm>
#include <cmath>

namespace UptempoKick {

using Dsp::kTwoPi;

namespace {

constexpr double kStageDrive[3] = {1.0, 0.6, 0.35};
constexpr double kStageTok[3] = {1.0, 1.0, 0.6};
constexpr double kPostTokAmt = 0.5;     // post-EQ Tok bell = 1/2 of the Tok knob
constexpr double kPostSubAmt = 1.0;     // post-EQ resonant sub = full sub envelope
constexpr double kPostPunchAmt = 1.5;   // post-EQ punch bell = 1.5 x punch envelope (the attack is short)
constexpr double kHeadroomDb = 9.0;  // trim before the post-EQ (room for its boosts)
constexpr double kMakeupDb = 5.5;    // given back before the safety clip
constexpr double kOttUp[3] = {1.0, 0.8, 0.5};
constexpr double kOttDownThr = -20.0; // dB, downward compression above this level
constexpr double kOttDownAmt = 0.75;  // strength of the downward part (1 = full ratio 4)
constexpr double kPunchQ = 0.7;       // post-EQ punch bell Q (broad)
constexpr int kTapLen[3] = {Halfband::kTaps1, Halfband::kTaps2, Halfband::kTaps3};
const double* const kHB[3] = {Halfband::kH1, Halfband::kH2, Halfband::kH3};

const double kTrim = std::pow (10.0, -kHeadroomDb / 20.0);

inline double softclip (double x, double knee, double ceil)
{
	const double s = x / ceil;
	const double a = std::abs (s);
	if (a <= knee)
		return x;
	const double y = knee + (1.0 - knee) * std::tanh ((a - knee) / (1.0 - knee));
	return (s > 0 ? y : -y) * ceil;
}

inline double shaper (int kind, double x)
{
	switch (kind)
	{
		case 0: // Hard B
		case 1: // Hard A (lowpass added after)
			return std::min (std::max (x, -1.0), 1.0);
		case 2: return std::tanh (x);                                  // Soft
		case 3: return std::tanh (x + 0.35) - std::tanh (0.35);        // Asym
		case 4: return std::sin (0.5 * Env::kPi * 4.0 * std::tanh (x / 4.0)); // Fold
		default:
		{
			const double c = std::min (std::max (x, -1.0), 1.0); // Crush
			return std::floor (c * 16.0 + 0.5) / 16.0;
		}
	}
}

inline double regionTime (int64_t n, int64_t last, int64_t prev, int off, double fs)
{
	if (last >= 0 && n - last >= off)
		return double (n - last - off) / fs;
	if (prev >= 0 && n - prev >= off)
		return double (n - prev - off) / fs;
	return -1.0;
}

} // namespace

KickEngine::KickEngine ()
{
	for (uint32_t i = 0; i < kNumParams; ++i)
		params[i] = defaultNorm (i);
	prepare (44100.0);
}

void KickEngine::prepare (double sampleRate)
{
	fs = sampleRate > 0 ? sampleRate : 44100.0;
	padBase.assign (Halfband::kTotalLatency, 0.0);
	widthDelay = static_cast<int> (std::floor (0.0006 * fs + 0.5));
	widthBuf.assign (std::max (widthDelay, 1), 0.0);

	cfa = std::exp (-1.0 / (0.0003 * fs));
	cfr = std::exp (-1.0 / (0.020 * fs));
	csa = std::exp (-1.0 / (0.015 * fs));
	csr = std::exp (-1.0 / (0.150 * fs));
	cla = std::exp (-1.0 / (0.001 * fs));
	clr = std::exp (-1.0 / (0.100 * fs));
	confLen = static_cast<int> (std::floor (0.001 * fs + 0.5)); // 1 ms
	oAtt = std::exp (-1.0 / (0.001 * fs));
	oRel = std::exp (-1.0 / (0.060 * fs));

	// Static base-rate filters
	bq[kTrigHp].highpass (fs, 150.0, 0.7071);
	bq[kTrigMidA].highpass (fs, 600.0, 0.7071);
	bq[kTrigMidB].highpass (fs, 600.0, 0.7071);
	bq[kTrigHighA].highpass (fs, 2500.0, 0.7071);
	bq[kTrigHighB].highpass (fs, 2500.0, 0.7071);
	bq[kOttLp1a].lowpass (fs, 88.0, 0.7071);
	bq[kOttLp1b].lowpass (fs, 88.0, 0.7071);
	bq[kOttHp1a].highpass (fs, 88.0, 0.7071);
	bq[kOttHp1b].highpass (fs, 88.0, 0.7071);
	bq[kOttLp2a].lowpass (fs, 2500.0, 0.7071);
	bq[kOttLp2b].lowpass (fs, 2500.0, 0.7071);
	bq[kOttHp2a].highpass (fs, 2500.0, 0.7071);
	bq[kOttHp2b].highpass (fs, 2500.0, 0.7071);
	bq[kOttAp].allpass (fs, 2500.0, 0.7071);
	for (int j = 0; j < 4; ++j)
		bq[kWidthHp0 + j].highpass (fs, 200.0, 0.7071);

	reset ();
}

void KickEngine::reset ()
{
	for (auto& b : bq)
		b.clear ();
	std::fill (padBase.begin (), padBase.end (), 0.0);
	std::fill (widthBuf.begin (), widthBuf.end (), 0.0);
	padBasePos = widthPos = 0;
	for (int b = 0; b < 3; ++b)
		fast[b] = slow[b] = 0;
	lvl = 0;
	lvlMin = 0;
	cand = -1;
	candMax = 0;
	lastHit = prevHit = -1;
	sampleIndex = 0;
	extHead = extCount = numNew = 0;
	for (double& e : ottEnv)
		e = 0;
	K = -1; // forces setQuality() on the next control update
}

void KickEngine::queueHit (int64_t at)
{
	if (extCount == kMaxHits) // full: drop the oldest (never happens at sane tempos)
	{
		extHead = (extHead + 1) % kMaxHits;
		--extCount;
	}
	extQ[(extHead + extCount) % kMaxHits] = at;
	++extCount;
}

void KickEngine::setQuality (int k)
{
	K = k;
	fso = fs * double (1 << K);
	aLp = 1.0 - std::exp (-kTwoPi * 5000.0 / fso);
	dcR = std::exp (-kTwoPi * 10.0 / fso);
	// Clear everything that lives at the oversampled rate.
	for (auto& row : upH)
		std::fill (std::begin (row), std::end (row), 0.0);
	for (auto& row : dnH)
		std::fill (std::begin (row), std::end (row), 0.0);
	std::fill (std::begin (padTop), std::end (padTop), 0.0);
	std::fill (padBase.begin (), padBase.end (), 0.0);
	padTopPos = padBasePos = 0;
	for (int i = 0; i < 3; ++i)
		lpA[i] = dcX[i] = dcY[i] = 0;
	for (int i = kPreHp; i <= kAir; ++i)
		bq[i].clear ();
}

void KickEngine::controlUpdate ()
{
	const int q = static_cast<int> (plain (kQuality));
	if (q != K)
		setQuality (q);
	dist = static_cast<int> (plain (kDistType));
	numStages = static_cast<int> (plain (kStages)) + 1;
	const double f0 = rootHz (static_cast<int> (plain (kRoot)));

	const double beat = 60.0 / tempo;
	const double klen = plain (kLength) / 100.0 * beat;
	guard = 0.5 * beat * fs;
	settle = 0.25 * beat * fs;
	ratio = std::pow (10.0, (12.0 - 9.0 * plain (kTrigSens) / 100.0) / 20.0);

	const double tS = regionTime (sampleIndex, lastHit, prevHit, Halfband::kStageOffset[K], fs);
	const double tP = regionTime (sampleIndex, lastHit, prevHit, Halfband::kTotalLatency, fs);
	const double uS = tS >= 0.0 ? tS / klen : -1.0;
	const double uP = tP >= 0.0 ? tP / klen : -1.0;

	// LFOs -> modulation per target, for the oversampled region (S) and the post region (P)
	double modS[kNumTargets] {}, modP[kNumTargets] {};
	for (uint32_t base : {uint32_t (kLfo1Target), uint32_t (kLfo2Target)})
	{
		const int target = static_cast<int> (plain (base));
		if (target == kTgtOff)
			continue;
		const int rate = static_cast<int> (plain (base + 1));
		const int shape = static_cast<int> (plain (base + 2));
		const double depth = plain (base + 3) / 100.0;
		const double fade = plain (base + 4) / 100.0;
		modS[target] += Env::lfo (shape, Options::lfoRateBeats[rate], depth, fade, tS, uS, beat);
		modP[target] += Env::lfo (shape, Options::lfoRateBeats[rate], depth, fade, tP, uP, beat);
	}

	const double ePunch = Env::punch (uS, plain (kPunchTime) / 100.0);
	const double eSub = Env::sub (uS, plain (kSubDecay) / 100.0, plain (kSubHold) / 100.0,
	                              plain (kSubSlide) / 100.0);
	const double eDens = Env::density (uP, plain (kDensStart) / 100.0, plain (kDensEnd) / 100.0,
	                                   plain (kDensRiseFrom) / 100.0, plain (kDensRiseTo) / 100.0);
	const double eAmp = Env::amp (uP, plain (kTailFade) / 100.0);

	// Stage settings
	const double driveDb = 0.36 * plain (kDrive) + 12.0 * modS[kTgtDrive];
	for (int j = 0; j < 3; ++j)
		driveGain[j] = std::pow (10.0, driveDb * kStageDrive[j] / 20.0);
	const double tokDb = plain (kTok) + 6.0 * modS[kTgtTok];
	const double harm = std::max (1.0, std::floor (plain (kTone) / f0 + 0.5)); // snap to a harmonic
	const double tokF = harm * f0 * std::pow (2.0, modS[kTgtTone]);
	const double q2 = plain (kReso);
	const double comp = std::min (std::max (1.15 - 0.05 * q2, 0.55), 1.0); // auto bass compensation
	const double sub = plain (kSub);
	const double subDyn = sub * eSub * comp + 6.0 * modS[kTgtSub];
	const double pF = plain (kPunchTo) * std::pow (plain (kPunchFrom) / plain (kPunchTo), ePunch);

	bq[kPreHp].highpass (fso, 0.7 * f0, 0.7071);
	bq[kPunchBell].peak (fso, pF, 1.4, plain (kPunch) * ePunch);
	for (int j = 0; j < 3; ++j)
		bq[kTok0 + j].peak (fso, tokF, 0.9, tokDb * kStageTok[j]);
	bq[kSub0].peak (fso, f0, 1.0, 0.5 * sub);
	bq[kSub1].peak (fso, f0, q2, subDyn);
	bq[kSub2].peak (fso, f0, q2, 0.5 * subDyn);
	bq[kPostHp].highpass (fso, 0.55 * f0, 0.7071);
	bq[kPostSub].peak (fso, f0, q2, kPostSubAmt * subDyn);
	bq[kPostTok].peak (fso, tokF, 1.4, kPostTokAmt * tokDb);
	bq[kPostPunch].peak (fso, pF, kPunchQ, kPostPunchAmt * plain (kPunch) * ePunch);
	bq[kMudBell].peak (fso, 300.0, 1.0, -plain (kMud));
	bq[kCrunchBell].peak (fso, 4000.0, 0.8, plain (kCrunch) + 6.0 * modS[kTgtCrunch]);
	bq[kAir].lowpass (fso, 16000.0, 0.7071);

	mix = std::min (std::max (plain (kDensity) / 100.0 * eDens + 0.5 * modP[kTgtDensity], 0.0), 1.0);
	width = std::min (std::max (plain (kWidth) / 100.0 + 0.5 * modP[kTgtWidth], 0.0), 1.0);
	gain = eAmp * std::pow (10.0, (plain (kOutput) + kMakeupDb) / 20.0);
}

double KickEngine::processOversampled (double v)
{
	v = bq[kPreHp].process (v);
	v = bq[kPunchBell].process (v);
	for (int st = 0; st < numStages; ++st)
	{
		v = bq[kTok0 + st].process (v);
		v = bq[kSub0 + st].process (v);
		v = shaper (dist, v * driveGain[st]);
		if (dist == 1)
		{
			lpA[st] += aLp * (v - lpA[st]);
			v = lpA[st];
		}
		const double y = v - dcX[st] + dcR * dcY[st]; // DC blocker
		dcX[st] = v;
		dcY[st] = y;
		v = y;
	}
	// Headroom: every stage ends near 0 dBFS (square-ish). Without this trim the soft clip + safety clip
	// flatten every post-EQ boost again (Tok / Punch / Crunch / Sub knobs did almost nothing).
	v = bq[kPostHp].process (v * kTrim);
	v = bq[kPostSub].process (v);
	v = bq[kPostTok].process (v);
	v = bq[kPostPunch].process (v);
	v = bq[kMudBell].process (v);
	v = bq[kCrunchBell].process (v);
	v = bq[kAir].process (v);
	v = softclip (v, 0.8, 1.0);
	const int pt = Halfband::kPadTop[K];
	if (pt > 0)
	{
		const double w = padTop[padTopPos];
		padTop[padTopPos] = v;
		padTopPos = (padTopPos + 1) % pt;
		v = w;
	}
	return v;
}

void KickEngine::process (const double* in, double* outL, double* outR, int numSamples)
{
	const double thr = std::pow (10.0, -40.0 / 20.0);
	const double confThr = std::pow (10.0, -30.0 / 20.0);
	double buf[8], tmp[8];
	const int64_t start = sampleIndex;
	numNew = 0;

	for (int i = 0; i < numSamples; ++i)
	{
		if (sampleIndex % kCtrl == 0)
			controlUpdate ();

		// ---- trigger (raw input). Mirror of engine.py.
		const double xin = in[i];
		if (extTrigger)
		{
			// External hits (engine B): onsets in this engine's own frame, confirmed after 1 ms like a
			// detected hit -> B reacts exactly like A would.
			while (extCount > 0 && sampleIndex - extQ[extHead] >= confLen)
			{
				prevHit = lastHit;
				lastHit = extQ[extHead];
				if (numNew < kMaxHits)
					newHits[numNew++] = lastHit - start;
				extHead = (extHead + 1) % kMaxHits;
				--extCount;
			}
		}
		else
		{
			const double aIn = std::abs (xin);
			lvl = aIn + (aIn > lvl ? cla : clr) * (lvl - aIn);
			if (lastHit < 0 || double (sampleIndex - lastHit) > settle) // ignore the attack itself
				lvlMin = std::min (lvlMin, lvl);
			double det[3];
			det[0] = bq[kTrigHp].process (xin);
			det[1] = bq[kTrigMidB].process (bq[kTrigMidA].process (xin));
			det[2] = bq[kTrigHighB].process (bq[kTrigHighA].process (xin));
			bool onset = false;
			for (int b = 0; b < 3; ++b)
			{
				const double d = std::abs (det[b]);
				fast[b] = d + (d > fast[b] ? cfa : cfr) * (fast[b] - d);
				slow[b] = d + (d > slow[b] ? csa : csr) * (slow[b] - d);
				if (fast[b] > thr && fast[b] > slow[b] * ratio)
					onset = true;
			}
			// Backup: full-band level jumps +6 dB above its lowest point since the last hit.
			// A ringing / fading tail never does this, a new note does.
			if (lvl > confThr && lvl > 2.0 * lvlMin)
				onset = true;
			if (cand >= 0)
			{
				// Confirm: real hits have sound right after them; a cut-off click does not.
				candMax = std::max (candMax, aIn);
				if (sampleIndex - cand >= confLen)
				{
					if (candMax > confThr)
					{
						prevHit = lastHit;
						lastHit = cand;
						lvlMin = 1e9;
						if (numNew < kMaxHits)
							newHits[numNew++] = cand - start;
					}
					cand = -1;
				}
			}
			else if (onset && (lastHit < 0 || double (sampleIndex - lastHit) > guard))
			{
				cand = sampleIndex;
				candMax = aIn;
			}
		}

		// ---- pad delay (constant total latency for every quality)
		double xb = xin;
		const int pb = Halfband::kPadBase[K];
		if (pb > 0)
		{
			xb = padBase[padBasePos];
			padBase[padBasePos] = xin;
			padBasePos = (padBasePos + 1) % pb;
		}

		// ---- upsample
		buf[0] = xb;
		int cnt = 1;
		for (int k = 0; k < K; ++k)
		{
			const int nt = kTapLen[k];
			const int nh = (nt + 1) / 2;
			const double* h = kHB[k];
			double* hist = upH[k];
			int m = 0;
			for (int c = 0; c < cnt; ++c)
			{
				for (int j = nh - 1; j > 0; --j)
					hist[j] = hist[j - 1];
				hist[0] = buf[c];
				double y0 = 0.0;
				for (int j = 0; j < nh; ++j)
					y0 += h[2 * j] * hist[j];
				double y1 = 0.0;
				for (int j = 0; j < nt / 2; ++j)
					y1 += h[2 * j + 1] * hist[j];
				tmp[m] = 2.0 * y0;
				tmp[m + 1] = 2.0 * y1;
				m += 2;
			}
			cnt = m;
			std::copy (tmp, tmp + cnt, buf);
		}

		// ---- oversampled chain
		for (int c = 0; c < cnt; ++c)
			buf[c] = processOversampled (buf[c]);

		// ---- downsample
		for (int k = K - 1; k >= 0; --k)
		{
			const int nt = kTapLen[k];
			const double* h = kHB[k];
			double* hist = dnH[k];
			int m = 0;
			for (int c = 0; c < cnt; c += 2)
			{
				for (int j = nt - 1; j > 0; --j)
					hist[j] = hist[j - 1];
				hist[0] = buf[c];
				double y = 0.0;
				for (int j = 0; j < nt; ++j)
					y += h[j] * hist[j];
				for (int j = nt - 1; j > 0; --j)
					hist[j] = hist[j - 1];
				hist[0] = buf[c + 1];
				tmp[m++] = y;
			}
			cnt = m;
			std::copy (tmp, tmp + cnt, buf);
		}
		double y = buf[0];

		// ---- OTT-style 3-band upward/downward compression
		double lo = bq[kOttLp1a].process (y);
		lo = bq[kOttLp1b].process (lo);
		lo = bq[kOttAp].process (lo);
		double mh = bq[kOttHp1a].process (y);
		mh = bq[kOttHp1b].process (mh);
		double mi = bq[kOttLp2a].process (mh);
		mi = bq[kOttLp2b].process (mi);
		double hi = bq[kOttHp2a].process (mh);
		hi = bq[kOttHp2b].process (hi);
		const double bands[3] = {lo, mi, hi};
		const double dry = lo + mi + hi;
		double wet = 0.0;
		for (int b = 0; b < 3; ++b)
		{
			const double a = std::abs (bands[b]);
			ottEnv[b] = a + (a > ottEnv[b] ? oAtt : oRel) * (ottEnv[b] - a);
			const double lev = 20.0 * std::log10 (ottEnv[b] + 1e-12);
			double g = 0.0;
			if (lev < -30.0)
			{
				const double up = std::min ((-30.0 - lev) * 0.75, 18.0);
				g += up * std::min (std::max ((lev + 70.0) / 12.0, 0.0), 1.0) * kOttUp[b];
			}
			if (lev > kOttDownThr)
				g -= (lev - kOttDownThr) * 0.75 * kOttDownAmt;
			wet += bands[b] * std::pow (10.0, g / 20.0);
		}
		y = dry + mix * (wet - dry);

		// ---- width: side from the >200 Hz band only (mono-safe: L+R = 2*mid)
		double dly = y;
		if (widthDelay > 0)
		{
			dly = widthBuf[widthPos];
			widthBuf[widthPos] = y;
			widthPos = (widthPos + 1) % widthDelay;
		}
		double sd = dly;
		for (int j = 0; j < 4; ++j)
			sd = bq[kWidthHp0 + j].process (sd);
		const double side = width * sd;

		outL[i] = softclip ((y + side) * gain, 0.9, 0.966);
		outR[i] = softclip ((y - side) * gain, 0.9, 0.966);
		++sampleIndex;
	}
}

} // namespace UptempoKick
