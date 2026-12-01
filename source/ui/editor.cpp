#include "editor.h"
#include "../controller.h"
#include "../ottformat.h"
#include "background.h"
#include "credits.h"
#include "kickpreview.h"
#include "knob.h"
#include "selector.h"
#include "theme.h"

#include "vstgui/lib/cframe.h"
#include "vstgui/lib/cviewcontainer.h"
#if defined(_WIN32)
#include "vstgui/lib/platform/platformfactory.h"
#include "vstgui/lib/platform/win32/win32factory.h"
#endif

#include <cctype>
#include <cstdio>
#include <string>

using namespace Steinberg;
using namespace Steinberg::Vst;
using namespace VSTGUI;

namespace UptempoKick {

namespace L = Theme::Layout;
namespace S = Theme::Size;

static constexpr int32_t kTabTag = 10000; // UI-only control, not a parameter
static constexpr int32_t kBpmTag = 10001; // UI-only: preview BPM toggle
static constexpr int32_t kResetTag = 10002; // UI-only: reset everything to the recipe defaults
static constexpr int32_t kHelpTag = 10003;  // UI-only: "?" button -> credits dialog
static int lastTab = 0;                   // remembered while FL is open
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

void Editor::addKnob (CViewContainer* tab, ParamIds id, const CRect& cell, int accent, bool small)
{
	const ParamSpec& s = spec (id);
	KnobView::Zone zone;
	if (hasZone (id))
	{
		const Warp w = warpOf (id);
		zone = {static_cast<float> (w.a), static_cast<float> (w.b)};
	}
	auto* k = new KnobView (cell, this, static_cast<int32_t> (id), s.label, s.tech, accentOf (accent),
	                        small ? Theme::kKnobSmall : Theme::kKnobMedium,
	                        [id] (float v) { return formatValue (id, v); }, zone);
	k->setDefaultValue (static_cast<float> (defaultNorm (id)));
	k->setValueNormalized (static_cast<float> (param (id)));
	tab->addView (k);
	controls[id] = k;
}

void Editor::addSelector (CViewContainer* tab, ParamIds id, const CRect& cell, int accent)
{
	const ParamSpec& s = spec (id);
	std::vector<std::string> opts (s.options, s.options + s.numOptions);
	auto* sel = new SelectorView (cell, this, static_cast<int32_t> (id), s.label, std::move (opts), accentOf (accent));
	sel->setDefaultValue (static_cast<float> (defaultNorm (id)));
	sel->setValueNormalized (static_cast<float> (param (id)));
	tab->addView (sel);
	controls[id] = sel;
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
	preview = new KickPreview (pv, [this] (uint32_t id) { return param (id); });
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
	graph = new EnvelopeGraph (gv, [this] (uint32_t id) { return param (id); });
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
	                              {L::sanHysteria, "HYSTERIA  \xC2\xB7  2ND KICK ENGINE"}},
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

	for (int i = 0; i < kNumTabs; ++i)
	{
		tabs[i] = new CViewContainer (size);
		tabs[i]->setTransparency (true);
		frame->addView (tabs[i]);
	}
	buildKickTab (tabs[0]);
	buildModTab (tabs[1]);
	buildSanatoriumTab (tabs[2]);

	tabBar = new TabBar (L::tabs, this, kTabTag, {"KICK", "MOD", "SANATORIUM SETTINGS"},
	                     {S::tabWidth, S::tabWidth, S::tabWidthWide});
	frame->addView (tabBar);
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

	// Credits dialog: added last = drawn on top of everything, gets the clicks while open.
	credits = new CreditsView (size);
	frame->addView (credits);
	tabBar->setValueNormalized (static_cast<float> (lastTab) / (kNumTabs - 1));
	showTab (lastTab);
	bpmToggle->setValueNormalized (static_cast<float> (lastBpm));
	setPreviewBpm (lastBpm);

	// One shared timer drives the expert-zone pulse; only visible, in-zone knobs redraw.
	pulseTimer = makeOwned<CVSTGUITimer> (
	    [this] (CVSTGUITimer*) {
		    for (auto* c : controls)
			    if (auto* k = dynamic_cast<KnobView*> (c); k && k->getParentView () && k->getParentView ()->isVisible ())
				    k->pulseTick ();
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
	controls.fill (nullptr);
	for (auto& t : tabs)
		t = nullptr;
	tabBar = nullptr;
	bpmToggle = nullptr;
	presetView = nullptr;
	ottPresetView = nullptr;
	preview = nullptr;
	graph = nullptr;
	credits = nullptr;
	if (frame)
	{
		frame->close ();
		frame = nullptr;
	}
}

void Editor::showTab (int index)
{
	lastTab = index;
	for (int i = 0; i < kNumTabs; ++i)
		if (tabs[i])
			tabs[i]->setVisible (i == index);
	if (frame)
		frame->invalid ();
}

void Editor::setPreviewBpm (int index)
{
	lastBpm = index;
	const double bpm = kPreviewBpms[index];
	if (preview)
		preview->setBpm (bpm);
	// The MOD graph does not need it: LFO rates and kick length are both in beats.
}

void Editor::beginEdit (VSTGUI_INT32 index)
{
	if (index >= 0 && index < static_cast<VSTGUI_INT32> (kNumParams))
		VSTGUIEditor::beginEdit (index);
}

void Editor::endEdit (VSTGUI_INT32 index)
{
	if (index >= 0 && index < static_cast<VSTGUI_INT32> (kNumParams))
		VSTGUIEditor::endEdit (index);
}

void Editor::valueChanged (CControl* control)
{
	if (!control)
		return;
	const int32_t tag = control->getTag ();
	if (tag == kTabTag)
	{
		showTab (tabBar ? tabBar->index () : 0);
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
	const ParamValue v = control->getValueNormalized ();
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
	if (auto* c = controls[id])
	{
		if (c->getValueNormalized () != static_cast<float> (value))
		{
			c->setValueNormalized (static_cast<float> (value));
			c->invalid ();
		}
	}
	if (preview)
		preview->markDirty ();
	if (graph)
		graph->invalid ();
	if (presetView && (id < kNumKickParams || id == kPreset))
		presetView->setEdited (ctrl->presetEdited ());
	if (ottPresetView && (isOttParam (id) || id == kOttPreset))
		ottPresetView->setEdited (ctrl->ottPresetEdited ());
	if (id == kOttStage)
		showOttStage (static_cast<int> (toPlain (kOttStage, value)));
}

} // namespace UptempoKick
