#include "editor.h"
#include "../controller.h"
#include "../macros.h"
#include "../ottformat.h"
#include "background.h"
#include "capview.h"
#include "credits.h"
#include "kickpreview.h"
#include "knob.h"
#include "selector.h"
#include "vumeter.h"
#include "../dsp/meter.h"
#include "theme.h"

#include "vstgui/lib/cframe.h"
#include "vstgui/lib/cviewcontainer.h"
#if defined(_WIN32)
#include "vstgui/lib/platform/platformfactory.h"
#include "vstgui/lib/platform/win32/win32factory.h"
#endif

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>

using namespace Steinberg;
using namespace Steinberg::Vst;
using namespace VSTGUI;

namespace UptempoKick {

namespace L = Theme::Layout;
namespace S = Theme::Size;

static constexpr int32_t kTabTag = 10000; // UI-only control, not a parameter (header tabs)
static constexpr int32_t kBpmTag = 10001; // UI-only: preview BPM toggle
static constexpr int32_t kResetTag = 10002; // UI-only: reset everything to the recipe defaults
static constexpr int32_t kHelpTag = 10003;  // UI-only: "?" button -> credits dialog
static constexpr int32_t kSubTabTag = 10004; // UI-only: INNER WORKINGS sub-tabs
static int lastTab = 0;                   // header tab: 0 = CAPACITOR (default, §11 #10), 1 = INNER WORKINGS
static int lastSubTab = 0;                // INNER WORKINGS sub-tab: KICK, MOD, SANATORIUM SETTINGS
static int lastBpm = 0;                   // index into kPreviewBpms
static constexpr double kPreviewBpms[] = {200.0, 240.0};

// Accent per control (UI_STYLE.md §6.10): pumpkin = dirt / energy, spark = body / utility, lilac = LFO 1, rose = LFO 2.
enum AccentId { kPumpkin, kSpark, kLilac, kRose };
static const Theme::Accent& accentOf (int a)
{
	using namespace Theme::Accents;
	return a == kPumpkin ? pumpkin : a == kSpark ? spark : a == kLilac ? lilac : rose;
}

// Value text under a knob, e.g. "+8.4 dB", "700 Hz", "Q 3.0", "75 %".
static std::string formatValue (uint32_t id, float norm)
{
	const ParamSpec& s = spec (id);
	const double v = toPlain (id, norm);
	char buf[48];
	const std::string unit = s.unit;
	if (isOttParam (id)) // SSSMASH! OTT knobs: like the real OTT shows them
		return OttFormat::text (ottKeyOf (id), norm);
	if (s.scale == Scale::List)
		return s.options[static_cast<int> (v)];
	if (unit == "Hz")
		v >= 1000.0 ? std::snprintf (buf, sizeof (buf), "%.2f kHz", v / 1000.0)
		            : std::snprintf (buf, sizeof (buf), "%.0f Hz", v);
	else if (unit == "Q")
		std::snprintf (buf, sizeof (buf), "Q %.1f", v);
	else if (unit == "dB" && id == kMud)
		std::snprintf (buf, sizeof (buf), "-%.1f dB", v);
	else if (unit == "dB")
		std::snprintf (buf, sizeof (buf), "%+.1f dB", v);
	else
		std::snprintf (buf, sizeof (buf), "%.0f %%", v);
	return buf;
}

// Load the bundled fonts (Resources/Fonts). Works around a VSTGUI 4.15 bug: Win32Factory::setResourceBasePath
// hands the path WITHOUT its trailing '\' to the font loader, which then looks in "...\ResourcesFonts\".
// Setting the stored path (which has the '\') once more re-runs the loader with the right folder.
static void loadBundleFonts ()
{
#if defined(_WIN32)
	static bool done = false;
	if (done)
		return;
	done = true;
	if (auto* f = getPlatformFactory ().asWin32Factory ())
		if (auto path = f->getResourceBasePath ())
			f->setResourceBasePath (*path);
#endif
}

static ViewRect makeViewRect ()
{
	return ViewRect (0, 0, static_cast<int32> (L::width), static_cast<int32> (L::height));
}

Editor::Editor (Controller* controller) : VSTGUIEditor (controller), ctrl (controller)
{
	ViewRect r = makeViewRect ();
	setRect (r);
}

double Editor::param (uint32_t id) const { return ctrl->getParamNormalized (id); }
double Editor::shown (uint32_t id) const { return ctrl->effectiveNorm (id); }

// A knob for param `id`, 1:1 (knob value = normalized param value), expert zone from the param spec.
KnobView* Editor::makeKnob (ParamIds id, const CRect& cell, int accent, const Theme::KnobStyle& style)
{
	const ParamSpec& s = spec (id);
	KnobView::Zone zone;
	if (hasZone (id))
	{
		const Warp w = warpOf (id);
		zone = {static_cast<float> (w.a), static_cast<float> (w.b)};
	}
	auto* k = new KnobView (cell, this, static_cast<int32_t> (id), s.label, s.tech, accentOf (accent), style,
	                        [id] (float v) { return formatValue (id, v); }, zone);
	k->setDefaultValue (static_cast<float> (defaultNorm (id)));
	k->setValueNormalized (static_cast<float> (shown (id))); // macro child: the effective value
	return k;
}

void Editor::addKnob (CViewContainer* tab, ParamIds id, const CRect& cell, int accent, bool small)
{
	auto* k = makeKnob (id, cell, accent, small ? Theme::kKnobSmall : Theme::kKnobMedium);
	tab->addView (k);
	controls[id] = k;
}

void Editor::addSelector (CViewContainer* tab, ParamIds id, const CRect& cell, int accent, bool mirror)
{
	const ParamSpec& s = spec (id);
	std::vector<std::string> opts (s.options, s.options + s.numOptions);
	auto* sel = new SelectorView (cell, this, static_cast<int32_t> (id), s.label, std::move (opts), accentOf (accent));
	sel->setDefaultValue (static_cast<float> (defaultNorm (id)));
	if (mirror)
		return addMirror (tab, {id, sel, {}, {}});
	sel->setValueNormalized (static_cast<float> (shown (id)));
	tab->addView (sel);
	controls[id] = sel;
}

void Editor::addMirror (CViewContainer* tab, Mirror m)
{
	if (m.show)
		m.show (m.view, param (m.id));
	else
		m.view->setValueNormalized (static_cast<float> (param (m.id)));
	tab->addView (m.view);
	mirrors.push_back (std::move (m));
}

// ---- CAPACITOR tab: switches + 7 controls + image / meters / output (CAPACITOR_SPEC §3.3) ----------
// 1:1 controls (switches, TOK, TONE, LENGTH, Shape, OUTPUT) = mirrors of the INNER WORKINGS params.
// Macros AGGRO, BODY, WOBBLE (Part 4): own params, only on this page (macros.h moves their children).
// VU meters (Part 5) and the image (Part 6) are placeholders.
void Editor::buildCapacitorTab (CViewContainer* tab)
{
	// OUTPUT card (§6.2): "OUTPUT" over the visor, "VOLTAGE APPLIED" under it, regulator dial on the left.
	const CRect& oc = L::capOutput;
	const CCoord visorX = oc.right - S::cardPadding - 8 - L::capVisorWidth;
	const CCoord visorY = oc.getCenter ().y - L::capVisorHeight / 2;
	const CRect visor (visorX, visorY, visorX + L::capVisorWidth, visorY + L::capVisorHeight);
	tab->addView (new PanelView (CRect (0, 0, L::width, L::height),
	                             {{L::capSwitches, ""}, {L::capLeftCard, ""}, {L::capRightCard, ""}, {oc, ""}},
	                             {{CRect (visor.left, visor.top - 18, visor.right, visor.top - 2), "OUTPUT"},
	                              {CRect (visor.left, visor.bottom + 2, visor.right, visor.bottom + 16), "VOLTAGE APPLIED"}}));

	// Switches row: the same 6 as on the KICK tab (same params, two views).
	const CCoord selTop = L::capSwitches.top + (L::capSwitches.getHeight () - S::selectorLabel - S::selectorHeight) / 2;
	auto* recipe = new SelectorView (L::selectorCell (L::colCenter (0, 6), selTop), nullptr, -1, "RECIPE",
	                                 {"R1 Staged"}, Theme::Accents::pumpkin);
	recipe->setMouseEnabled (false);
	tab->addView (recipe);
	const std::pair<ParamIds, int> sw[] = {{kDistType, kPumpkin}, {kStages, kPumpkin}, {kRoot, kSpark}, {kStyle, kSpark},
	                                       {kQuality, kSpark}};
	for (int i = 0; i < 5; ++i)
		addSelector (tab, sw[i].first, L::selectorCell (L::colCenter (i + 1, 6), selTop), sw[i].second, true);

	const auto& ks = Theme::kKnobMedium;
	// 1:1 knob: same param, same knob curve + expert ring as on the KICK tab.
	auto same = [&] (ParamIds id, const CRect& cell, int accent) {
		addMirror (tab, {id, makeKnob (id, cell, accent, ks), {}, {}});
	};

	// Left = character: AGGRO, TOK, TONE.
	addKnob (tab, kAggro, L::capKnobCell (L::capLeftCard, 0, ks), kPumpkin, false); // macro: tech line = children
	same (kTok, L::capKnobCell (L::capLeftCard, 1, ks), kPumpkin);
	{
		// TONE: the knob covers the expert range only (500 ... 1000 Hz, log) = the zone part of the param's
		// knob curve. Value outside it (set on INNER WORKINGS) -> knob at its end + "outside" text.
		const Warp w = warpOf (kTone);
		const double a = w.a, b = w.b;
		auto toView = [a, b] (double n) { return static_cast<float> (std::clamp ((n - a) / (b - a), 0.0, 1.0)); };
		auto* k = new KnobView (L::capKnobCell (L::capLeftCard, 2, ks), this, static_cast<int32_t> (kTone),
		                        spec (kTone).label, "Mid Bell 500 Hz - 1 kHz", accentOf (kPumpkin), ks,
		                        [this] (float) { return formatValue (kTone, param (kTone)); }, {0.f, 1.f});
		k->setDefaultValue (toView (defaultNorm (kTone)));
		addMirror (tab, {kTone, k,
		                 [toView, a, b] (CControl* c, double n) {
			                 c->setValueNormalized (toView (n));
			                 static_cast<KnobView*> (c)->setOutside (n < a - 1e-6 || n > b + 1e-6);
		                 },
		                 [a, b] (float v) { return a + (b - a) * v; }});
	}

	// Right = body + time: BODY, LENGTH, WOBBLE (+ Shape switch under it).
	addKnob (tab, kBody, L::capKnobCell (L::capRightCard, 0, ks), kSpark, false);
	same (kLength, L::capKnobCell (L::capRightCard, 1, ks), kSpark);
	{
		const CCoord sh = S::shapeSwitchHeight;
		const CRect cell = L::capKnobCell (L::capRightCard, 2, ks, sh - ks.techHeight);
		// WOBBLE: no tech line (the switch is there), the label shows the LFO 1 target (updateWobble).
		wobbleKnob = new KnobView (cell, this, static_cast<int32_t> (kWobble), spec (kWobble).label, "",
		                           accentOf (kLilac), ks, [] (float v) { return formatValue (kWobble, v); });
		wobbleKnob->setDefaultValue (static_cast<float> (defaultNorm (kWobble)));
		wobbleKnob->setValueNormalized (static_cast<float> (param (kWobble)));
		tab->addView (wobbleKnob);
		controls[kWobble] = wobbleKnob;
		updateWobble ();
		const CCoord y = cell.bottom - ks.techHeight; // the switch replaces the tech line
		const CCoord cx = cell.getCenter ().x;
		const CRect r (cx - S::shapeSwitchWidth / 2, y, cx + S::shapeSwitchWidth / 2, y + sh);
		// Shape switch shows Sine | Saw Up only. Triangle / Saw Down (set on the MOD tab) = nothing lit.
		auto* shape = new TabBar (r, this, static_cast<int32_t> (kLfo1Shape), {"SINE", "SAW UP"}, {},
		                          Theme::Accents::lilac);
		addMirror (tab, {kLfo1Shape, shape,
		                 [] (CControl* c, double n) {
			                 const int i = static_cast<int> (toPlain (kLfo1Shape, n)); // 0 Sine, 2 Saw Up
			                 auto* t = static_cast<TabBar*> (c);
			                 t->setValueNormalized (i == 2 ? 1.f : 0.f);
			                 t->setLit (i == 0 || i == 2);
		                 },
		                 [] (float v) { return toNorm (kLfo1Shape, v > 0.5f ? 2 : 0); }});
	}

	// VU meters L / R (fed by updateMeters) + the Capacitor image (§5, flicker driven by the same timer).
	vuL = new VuMeterView (L::capVuL, "L");
	vuR = new VuMeterView (L::capVuR, "R");
	tab->addView (vuL);
	tab->addView (vuR);
	capView = new CapacitorView (L::capImage, [this] (uint32_t id) { return shown (id); });
	tab->addView (capView);

	// OUTPUT: regulator dial (= the Output param, 1:1) + visor with the value.
	const auto& kd = Theme::kKnobDial;
	const CCoord dx = oc.left + S::cardPadding + 8, dy = oc.getCenter ().y - kd.diameter / 2;
	auto* dial = makeKnob (kOutput, CRect (dx, dy, dx + kd.cellWidth, dy + kd.cellHeight ()), kSpark, kd);
	{
		std::vector<float> ticks;
		int major = -1;
		for (double db : Theme::Regulator::ticksDb)
		{
			if (db == 0.0)
				major = static_cast<int> (ticks.size ());
			ticks.push_back (static_cast<float> (toNorm (kOutput, db)));
		}
		dial->setTicks (std::move (ticks), major);
	}
	addMirror (tab, {kOutput, dial, {}, {}});
	outputVisor = new VisorView (visor, [this] { return formatValue (kOutput, param (kOutput)); },
	                             Theme::Nixie::tube); // v0.16: nixie digits
	tab->addView (outputVisor);
}

// ---- VU meters (CAPACITOR_SPEC §6.1) ----------------------------------------------------------------
// The processor already applies the VU ballistics; this only shows the newest value. No report for a while
// (transport stopped, FL smart-disable) -> the needle falls with the same ballistics instead of freezing.
void Editor::updateMeters ()
{
	using Dsp::Meter;
	using clock = std::chrono::steady_clock;
	const MeterState m = ctrl->takeMeter ();
	const auto now = clock::now ();
	if (m.reports != meterReports)
	{
		meterReports = m.reports;
		lastReport = now;
		meterMs[0] = m.msL;
		meterMs[1] = m.msR;
	}
	else if (now - lastReport > std::chrono::milliseconds (Theme::Vu::staleMs))
	{
		const double fall = std::exp (-(Theme::Vu::frameMs / 1000.0) / Meter::kTauS);
		meterMs[0] *= fall;
		meterMs[1] *= fall;
	}
	const auto hold = std::chrono::duration_cast<clock::duration> (std::chrono::duration<double> (Meter::kPeakHoldS));
	if (Meter::peakLamp (m.peakL))
		lampUntil[0] = now + hold;
	if (Meter::peakLamp (m.peakR))
		lampUntil[1] = now + hold;
	if (glowView) // every tab: real-time output level, same ballistics as the needles
		glowView->setLevel (Meter::vuDb (std::max (meterMs[0], meterMs[1])));
	if (!capTab || !capTab->isVisible () || !vuL || !vuR)
		return;
	if (capView)
		capView->tick (Theme::Vu::frameMs / 1000.0);
	vuL->setLevel (Meter::scalePos (Meter::vuDb (meterMs[0])), now < lampUntil[0]);
	vuR->setLevel (Meter::scalePos (Meter::vuDb (meterMs[1])), now < lampUntil[1]);
}

// ---- KICK tab: the sound knobs ---------------------------------------------------------------
void Editor::buildKickTab (CViewContainer* tab)
{
	tab->addView (new PanelView (CRect (0, 0, L::width, L::height),
	                             {{L::kickSwitches, ""}, {L::kickPreview, "PREVIEW"}, {L::kickSound, "SOUND"}}));

	// Switches row: Recipe (fixed for now) + 5 switches, on 6 equal columns.
	const CCoord selTop = L::kickSwitches.top + (L::kickSwitches.getHeight () - S::selectorLabel - S::selectorHeight) / 2;
	auto* recipe = new SelectorView (L::selectorCell (L::colCenter (0, 6), selTop), nullptr, -1, "RECIPE",
	                                 {"R1 Staged"}, Theme::Accents::pumpkin);
	recipe->setMouseEnabled (false);
	tab->addView (recipe);
	const std::pair<ParamIds, int> sw[] = {{kDistType, kPumpkin}, {kStages, kPumpkin}, {kRoot, kSpark}, {kStyle, kSpark},
	                                       {kQuality, kSpark}};
	for (int i = 0; i < 5; ++i)
		addSelector (tab, sw[i].first, L::selectorCell (L::colCenter (i + 1, 6), selTop), sw[i].second);

	// Preview
	CRect pv = L::kickPreview;
	pv.left += S::cardPadding;
	pv.right -= S::cardPadding;
	pv.top += S::cardLabelStrip;
	pv.bottom -= S::cardPadding;
	preview = new KickPreview (pv, [this] (uint32_t id) { return shown (id); }); // hears the macros
	tab->addView (preview);

	// Preview BPM toggle, right side of the card's label strip (view setting, not a plugin param).
	const CRect tg (L::kickPreview.right - S::cardPadding - 160, L::kickPreview.top + 4,
	                L::kickPreview.right - S::cardPadding, L::kickPreview.top + 4 + 22);
	bpmToggle = new TabBar (tg, this, kBpmTag, {"200 BPM", "240 BPM"});
	tab->addView (bpmToggle);

	// Sound knobs: 2 rows x 6 equal columns. Row 1 = character (pumpkin), row 2 = body & tail (spark).
	const auto& ks = Theme::kKnobMedium;
	const CCoord row1 = L::kickSound.top + S::cardLabelStrip;
	const CCoord row2 = row1 + ks.cellHeight () + 14;
	const std::pair<ParamIds, int> r1[] = {{kDrive, kPumpkin}, {kTok, kPumpkin}, {kTone, kPumpkin},
	                                       {kPunch, kPumpkin}, {kCrunch, kPumpkin}, {kMud, kSpark}};
	const std::pair<ParamIds, int> r2[] = {{kSub, kSpark}, {kReso, kSpark}, {kDensity, kSpark},
	                                       {kWidth, kSpark}, {kLength, kSpark}, {kOutput, kSpark}};
	for (int i = 0; i < 6; ++i)
	{
		addKnob (tab, r1[i].first, L::knobCell (i, L::kickColumns, row1, ks), r1[i].second, false);
		addKnob (tab, r2[i].first, L::knobCell (i, L::kickColumns, row2, ks), r2[i].second, false);
	}
}

// ---- MOD tab: envelopes, LFOs, trigger ------------------------------------------------------------
void Editor::buildModTab (CViewContainer* tab)
{
	const int N = L::modColumns;
	const CRect punchCard = L::cardSpan (0, 3, N, L::modRow1Top, L::modRow1Bottom);
	const CRect subCard = L::cardSpan (3, 6, N, L::modRow1Top, L::modRow1Bottom);
	const CRect densCard = L::cardSpan (6, 10, N, L::modRow1Top, L::modRow1Bottom);
	const CRect lfo1Card = L::cardSpan (0, 4, N, L::modRow2Top, L::modRow2Bottom);
	const CRect lfo2Card = L::cardSpan (4, 8, N, L::modRow2Top, L::modRow2Bottom);
	const CRect tailCard = L::cardSpan (8, 10, N, L::modRow2Top, L::modRow2Bottom);

	tab->addView (new PanelView (CRect (0, 0, L::width, L::height),
	                             {{L::modGraph, "ENVELOPES"}, {punchCard, "PUNCH ENVELOPE"},
	                              {subCard, "SUB ENVELOPE"}, {densCard, "DENSITY ENVELOPE"},
	                              {lfo1Card, "LFO 1"}, {lfo2Card, "LFO 2"}, {tailCard, "TAIL · TRIGGER"}}));

	CRect gv = L::modGraph;
	gv.left += S::cardPadding;
	gv.right -= S::cardPadding;
	gv.top += S::cardLabelStrip;
	gv.bottom -= S::cardPadding;
	graph = new EnvelopeGraph (gv, [this] (uint32_t id) { return shown (id); });
	tab->addView (graph);

	const auto& ks = Theme::kKnobSmall;
	const CCoord row1 = L::modRow1Top + S::cardLabelStrip;
	const ParamIds envKnobs[10] = {kPunchTime, kPunchFrom, kPunchTo, kSubDecay, kSubHold, kSubSlide,
	                               kDensStart, kDensEnd, kDensRiseFrom, kDensRiseTo};
	for (int i = 0; i < 10; ++i)
		addKnob (tab, envKnobs[i], L::knobCell (i, N, row1, ks), i < 3 ? kPumpkin : kSpark, true);

	// LFO cards: 3 stacked switches over 2 columns + Depth/Fade knobs.
	const CCoord row2Inner = L::modRow2Bottom - L::modRow2Top - S::cardLabelStrip - S::cardPadding;
	const CCoord knobTop = L::modRow2Top + S::cardLabelStrip + (row2Inner - ks.cellHeight ()) / 2;
	const CCoord selH = S::selectorLabel + S::selectorHeight;
	const CCoord selGap = (row2Inner - 3 * selH) / 2;
	for (int l = 0; l < 2; ++l)
	{
		const uint32_t base = l == 0 ? kLfo1Target : kLfo2Target;
		const int accent = l == 0 ? kLilac : kRose;
		const int c0 = l * 4;
		const CCoord cx = 0.5 * (L::colCenter (c0, N) + L::colCenter (c0 + 1, N));
		for (int k = 0; k < 3; ++k)
		{
			const CCoord top = L::modRow2Top + S::cardLabelStrip + k * (selH + selGap);
			addSelector (tab, static_cast<ParamIds> (base + k), L::selectorCell (cx, top, 152), accent);
		}
		addKnob (tab, static_cast<ParamIds> (base + 3), L::knobCell (c0 + 2, N, knobTop, ks), accent, true);
		addKnob (tab, static_cast<ParamIds> (base + 4), L::knobCell (c0 + 3, N, knobTop, ks), accent, true);
	}
	addKnob (tab, kTailFade, L::knobCell (8, N, knobTop, ks), kSpark, true);
	addKnob (tab, kTrigSens, L::knobCell (9, N, knobTop, ks), kSpark, true);
}

// ---- SANATORIUM SETTINGS tab: SSSMASH! OTT settings (Part 5) + HYSTERIA placeholder (Part 6) -------
void Editor::buildSanatoriumTab (CViewContainer* tab)
{
	const int N = L::sanColumns;
	// Controls row: OTT PRESET (column 0) · OTT STAGE switch (centered between columns 1 and 2) · chain hint.
	const CCoord stageCx = L::left + L::colWidth (N) * 2;
	const CRect stage (stageCx - S::ottStageWidth / 2, L::sanPillTop, stageCx + S::ottStageWidth / 2,
	                   L::sanPillTop + S::selectorHeight);
	const CRect stageLabel (stage.left, L::sanCtrlTop, stage.right, L::sanPillTop - 2);
	const CRect chain (L::left + L::colWidth (N) * 3, stage.top, L::sanSmash.right - S::cardPadding, stage.bottom);
	// HYSTERIA card: preset selector (column 0) + chain hint (columns 1-2, pill row).
	const CRect hystChain (L::left + L::colWidth (N), L::sanHystPillTop, L::sanHysteria.right - S::cardPadding,
	                       L::sanHystPillTop + S::selectorHeight);
	tab->addView (new PanelView (CRect (0, 0, L::width, L::height),
	                             {{L::sanSmash, "SSSMASH!  \xC2\xB7  OTT x3 + LIMITER"},
	                              {L::sanHysteria, "OVERCHARGE  \xC2\xB7  2ND KICK ENGINE"}},
	                             {{stageLabel, "OTT STAGE"},
	                              {chain, "IN  \xE2\x86\x92  OTT 1  \xE2\x86\x92  OTT 2  \xE2\x86\x92  OTT 3  "
	                                      "\xE2\x86\x92  LIMITER"},
	                              {hystChain, "SSSMASH!  \xE2\x86\x92  ENGINE B  \xE2\x86\x92  OUT"}}));

	addSelector (tab, kOttPreset, L::selectorCell (L::colCenter (0, N), L::sanCtrlTop), kSpark);
	ottPresetView = static_cast<SelectorView*> (controls[kOttPreset]);
	ottPresetView->setEdited (ctrl->ottPresetEdited ());

	// Engine B's sound = a kick preset (read-only). Not automatable (same as the header preset).
	addSelector (tab, kHysteriaPreset, L::selectorCell (L::colCenter (0, N), L::sanHystCtrlTop), kPumpkin);

	auto* stageBar = new TabBar (stage, this, static_cast<int32_t> (kOttStage), {"OTT 1", "OTT 2", "OTT 3"}, {},
	                             Theme::Accents::spark);
	stageBar->setValueNormalized (static_cast<float> (param (kOttStage)));
	tab->addView (stageBar);
	controls[kOttStage] = stageBar;

	// 12 knobs per OTT stage, same 2 x 6 grid as the KICK SOUND card. Only the chosen stage is visible.
	const auto& ks = Theme::kKnobMedium;
	const CCoord row1 = L::sanKnobTop;
	const CCoord row2 = row1 + ks.cellHeight () + 14;
	const int r1[] = {Dsp::Ott::kDepth, Dsp::Ott::kTime, Dsp::Ott::kInGain,
	                  Dsp::Ott::kOutGain, Dsp::Ott::kUpward, Dsp::Ott::kDownward};
	const int r2[] = {Dsp::Ott::kThreshL, Dsp::Ott::kThreshM, Dsp::Ott::kThreshH,
	                  Dsp::Ott::kGainL, Dsp::Ott::kGainM, Dsp::Ott::kGainH};
	for (int k = 0; k < kOttStages; ++k)
		for (int i = 0; i < 6; ++i)
		{
			const auto a = static_cast<ParamIds> (ottParam (k, r1[i]));
			const auto b = static_cast<ParamIds> (ottParam (k, r2[i]));
			addKnob (tab, a, L::knobCell (i, N, row1, ks), kSpark, false);
			addKnob (tab, b, L::knobCell (i, N, row2, ks), kSpark, false);
		}
	showOttStage (static_cast<int> (toPlain (kOttStage, param (kOttStage))));
}

void Editor::showOttStage (int stage)
{
	for (uint32_t id = kOttFirst; id < kOttEnd; ++id)
		if (controls[id])
			controls[id]->setVisible (ottStageOf (id) == stage);
	if (tabs[2])
		tabs[2]->invalid ();
}

bool PLUGIN_API Editor::open (void* parent, const PlatformType& platformType)
{
	if (frame)
		return false;
	loadBundleFonts (); // before any view creates a font

	const CRect size (0, 0, L::width, L::height);
	frame = new CFrame (size, this);
	frame->setBackgroundColor (Theme::Color::bg);
	frame->addView (new BackgroundView (size));

	// All pages are siblings on the frame (no nesting): showTab() sets which one is visible.
	auto page = [&] {
		auto* c = new CViewContainer (size);
		c->setTransparency (true);
		frame->addView (c);
		return c;
	};
	capTab = page ();
	for (auto& t : tabs)
		t = page ();
	buildKickTab (tabs[0]);
	buildModTab (tabs[1]);
	buildSanatoriumTab (tabs[2]);
	buildCapacitorTab (capTab); // after INNER WORKINGS: its views are the mirrors

	tabBar = new TabBar (L::tabs, this, kTabTag, {"CAPACITOR", "INNER WORKINGS"},
	                     {S::mainTabWidth, S::mainTabWidthWide});
	frame->addView (tabBar);
	subTabBar = new TabBar (L::subTabs, this, kSubTabTag, {"KICK", "MOD", "SANATORIUM SETTINGS"},
	                        {S::tabWidth, S::tabWidth, S::tabWidthWide});
	frame->addView (subTabBar);
	frame->addView (new ResetButton (L::resetButton, this, kResetTag));

	// Header: kick preset selector (compact selector = no label), left of RESET.
	{
		std::vector<std::string> names;
		for (std::string n : Options::presets)
		{
			for (auto& ch : n)
				ch = static_cast<char> (std::toupper (static_cast<unsigned char> (ch)));
			names.push_back (std::move (n));
		}
		presetView = new SelectorView (L::presetSelector, this, static_cast<int32_t> (kPreset), "", std::move (names),
		                               Theme::Accents::spark);
		presetView->setDefaultValue (0.f);
		presetView->setValueNormalized (static_cast<float> (param (kPreset)));
		presetView->setEdited (ctrl->presetEdited ());
		frame->addView (presetView);
		controls[kPreset] = presetView;
	}

	// Bottom strip (visible on every tab): square toggles.
	auto addToggle = [this] (ParamIds id, const CRect& r, const Theme::Accent& a, bool icon) {
		auto* t = new SquareToggle (r, this, static_cast<int32_t> (id), spec (id).label, a, icon);
		t->setValueNormalized (static_cast<float> (param (id)));
		frame->addView (t);
		controls[id] = t;
	};
	addToggle (kSssmash, L::smashButton, Theme::Accents::candle, true);
	addToggle (kHysteria, L::hysteriaButton, Theme::Accents::pumpkin, false);
	frame->addView (new HelpButton (L::helpButton, this, kHelpTag));

	// Output glow: over everything (all tabs), under the credits dialog. Mouse disabled = clicks pass through.
	glowView = new GlowView (size, L::capImage.getCenter ());
	if (capView)
		glowView->setHue (capView->hueDeg ());
	frame->addView (glowView);

	// Credits dialog: added last = drawn on top of everything, gets the clicks while open.
	credits = new CreditsView (size);
	frame->addView (credits);
	tabBar->setValueNormalized (static_cast<float> (lastTab));
	subTabBar->setValueNormalized (static_cast<float> (lastSubTab) / (kNumTabs - 1));
	showTab (lastTab, lastSubTab);
	bpmToggle->setValueNormalized (static_cast<float> (lastBpm));
	setPreviewBpm (lastBpm);

	// VU meters: poll the controller's newest report ~30 x / s (CAPACITOR page only).
	meterTimer = makeOwned<CVSTGUITimer> ([this] (CVSTGUITimer*) { updateMeters (); }, Theme::Vu::frameMs);

	// One shared timer drives the expert-zone pulse; only visible, in-zone knobs redraw.
	pulseTimer = makeOwned<CVSTGUITimer> (
	    [this] (CVSTGUITimer*) {
		    auto tick = [] (CControl* c) {
			    if (auto* k = dynamic_cast<KnobView*> (c); k && k->isVisible () && k->getParentView () &&
			                                               k->getParentView ()->isVisible ())
				    k->pulseTick ();
		    };
		    for (auto* c : controls)
			    tick (c);
		    for (auto& m : mirrors)
			    tick (m.view);
	    },
	    Theme::Knob::zonePulseFrameMs);

	frame->open (parent, platformType);
	return true;
}

void PLUGIN_API Editor::close ()
{
	if (pulseTimer)
	{
		pulseTimer->stop ();
		pulseTimer = nullptr;
	}
	if (meterTimer)
	{
		meterTimer->stop ();
		meterTimer = nullptr;
	}
	vuL = vuR = nullptr;
	capView = nullptr;
	glowView = nullptr;
	controls.fill (nullptr);
	mirrors.clear ();
	capTab = nullptr;
	for (auto& t : tabs)
		t = nullptr;
	tabBar = nullptr;
	subTabBar = nullptr;
	outputVisor = nullptr;
	bpmToggle = nullptr;
	presetView = nullptr;
	ottPresetView = nullptr;
	wobbleKnob = nullptr;
	preview = nullptr;
	graph = nullptr;
	credits = nullptr;
	if (frame)
	{
		frame->close ();
		frame = nullptr;
	}
}

void Editor::showTab (int main, int sub)
{
	lastTab = main;
	lastSubTab = sub;
	const bool inner = main == 1;
	if (capTab)
		capTab->setVisible (!inner);
	if (subTabBar)
		subTabBar->setVisible (inner);
	for (int i = 0; i < kNumTabs; ++i)
		if (tabs[i])
			tabs[i]->setVisible (inner && i == sub);
	if (frame)
		frame->invalid ();
}

// WOBBLE label shows the LFO 1 target ("WOBBLE · CRUNCH"). Target Off -> muted look, still turnable (§4.1).
void Editor::updateWobble ()
{
	if (!wobbleKnob)
		return;
	const int t = static_cast<int> (toPlain (kLfo1Target, param (kLfo1Target)));
	std::string name = Options::lfoTargets[t];
	for (auto& ch : name)
		ch = static_cast<char> (std::toupper (static_cast<unsigned char> (ch)));
	wobbleKnob->setLabel (std::string (spec (kWobble).label) + " \xC2\xB7 " + name);
	wobbleKnob->setMuted (t == kTgtOff);
}

void Editor::setPreviewBpm (int index)
{
	lastBpm = index;
	const double bpm = kPreviewBpms[index];
	if (preview)
		preview->setBpm (bpm);
	// The MOD graph does not need it: LFO rates and kick length are both in beats.
}

// A macro child (Drive, Punch, ...) edited on INNER WORKINGS also writes its hidden anchor param (valueChanged).
void Editor::beginEdit (VSTGUI_INT32 index)
{
	if (index < 0 || index >= static_cast<VSTGUI_INT32> (kNumParams))
		return;
	VSTGUIEditor::beginEdit (index);
	if (const auto* c = Macros::childOf (static_cast<uint32_t> (index)))
		VSTGUIEditor::beginEdit (c->anchor);
}

void Editor::endEdit (VSTGUI_INT32 index)
{
	if (index < 0 || index >= static_cast<VSTGUI_INT32> (kNumParams))
		return;
	if (const auto* c = Macros::childOf (static_cast<uint32_t> (index)))
		VSTGUIEditor::endEdit (c->anchor);
	VSTGUIEditor::endEdit (index);
}

void Editor::valueChanged (CControl* control)
{
	if (!control)
		return;
	const int32_t tag = control->getTag ();
	if (tag == kTabTag || tag == kSubTabTag)
	{
		showTab (tabBar ? tabBar->index () : 0, subTabBar ? subTabBar->index () : 0);
		return;
	}
	if (tag == kResetTag)
	{
		ctrl->resetAll (); // also updates every control via onParameterChanged
		return;
	}
	if (tag == kHelpTag)
	{
		if (credits)
			credits->open ();
		return;
	}
	if (tag == kBpmTag)
	{
		setPreviewBpm (bpmToggle ? bpmToggle->index () : 0);
		return;
	}
	if (tag < 0 || tag >= static_cast<int32_t> (kNumParams))
		return;
	const ParamID id = static_cast<ParamID> (tag);
	ParamValue v = control->getValueNormalized ();
	for (const auto& m : mirrors) // a CAPACITOR view: its own knob mapping (TONE, Shape)
		if (m.view == control && m.toParam)
			v = m.toParam (static_cast<float> (v));
	if (const auto* c = Macros::childOf (id))
	{
		// Hand edit of a macro child (CAPACITOR_SPEC §4.3): v_a = the new value, anchor = the macro now
		// -> effective = exactly what the knob shows, the macro stays put. Anchor first (then the
		// child's own update already shows the final value).
		const ParamValue m = param (c->macro);
		ctrl->setParamNormalized (c->anchor, m);
		ctrl->performEdit (c->anchor, m);
	}
	ctrl->setParamNormalized (id, v); // keeps controller + views in sync
	ctrl->performEdit (id, v);        // -> FL Studio -> processor
	if (id == kStyle)
		ctrl->applyStyle (static_cast<int> (toPlain (kStyle, v)));
	if (id == kPreset) // load it (only here = a user click; never on project load)
		ctrl->applyPreset (static_cast<int> (toPlain (kPreset, v)));
	if (id == kOttPreset) // same for the OTT preset (SANATORIUM tab)
		ctrl->applyOttPreset (static_cast<int> (toPlain (kOttPreset, v)));
}

void Editor::onParameterChanged (ParamID id, ParamValue value)
{
	if (id >= kNumParams)
		return;
	auto put = [] (CControl* c, double v) {
		if (c && c->getValueNormalized () != static_cast<float> (v))
		{
			c->setValueNormalized (static_cast<float> (v));
			c->invalid ();
		}
	};
	if (Macros::touches (id)) // macro, anchor or child: every child shows its effective value
		for (const auto& ch : Macros::kChildren)
			put (controls[ch.id], shown (ch.id));
	if (!Macros::childOf (id))
		put (controls[id], value);
	if (id == kLfo1Target)
		updateWobble ();
	for (auto& m : mirrors)
		if (m.id == id)
		{
			if (m.show)
				m.show (m.view, value);
			else
				m.view->setValueNormalized (static_cast<float> (value));
			m.view->invalid ();
		}
	if (id == kOutput && outputVisor)
		outputVisor->invalid ();
	if (preview)
		preview->markDirty ();
	if (capView)
		capView->paramsChanged ();
	if (capView && glowView)
		glowView->setHue (capView->hueDeg ());
	if (graph)
		graph->invalid ();
	if (presetView && (isPresetParam (id) || id == kPreset))
		presetView->setEdited (ctrl->presetEdited ());
	if (ottPresetView && (isOttParam (id) || id == kOttPreset))
		ottPresetView->setEdited (ctrl->ottPresetEdited ());
	if (id == kOttStage)
		showOttStage (static_cast<int> (toPlain (kOttStage, value)));
}

} // namespace UptempoKick
