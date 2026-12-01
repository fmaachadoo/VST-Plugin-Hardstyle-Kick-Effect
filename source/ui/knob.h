#pragma once
// Modern knob: 270° arc with sweep gradient + glow, round body, pointer dot,
// optional expert zone (thin outer arc + lighter track). Spec: docs/UI_STYLE.md §6.3
// Mouse disabled = placeholder ("ghost") look: track only, muted text.
// setMuted = "does nothing right now" look (CAPACITOR WOBBLE when LFO 1 target = Off): muted colors, still turnable.

#include "theme.h"
#include "vstgui/lib/controls/ccontrol.h"

#include <functional>
#include <string>
#include <vector>

namespace UptempoKick {

class KnobView : public VSTGUI::CControl
{
public:
	using Formatter = std::function<std::string (float normValue)>;

	// Expert zone as knob positions (0..1). Empty (lo >= hi) = no zone.
	struct Zone
	{
		float lo = 0.f, hi = 0.f;
		bool valid () const { return hi > lo; }
		bool contains (float v) const { return v >= lo - 1e-4f && v <= hi + 1e-4f; }
	};

	KnobView (const VSTGUI::CRect& cell, VSTGUI::IControlListener* listener, int32_t tag,
	          std::string label, std::string techName, Theme::Accent accent,
	          const Theme::KnobStyle& style, Formatter formatter, Zone zone = {});

	void draw (VSTGUI::CDrawContext* context) override;

	void onMouseDownEvent (VSTGUI::MouseDownEvent& event) override;
	void onMouseMoveEvent (VSTGUI::MouseMoveEvent& event) override;
	void onMouseUpEvent (VSTGUI::MouseUpEvent& event) override;
	void onMouseCancelEvent (VSTGUI::MouseCancelEvent& event) override;
	void onMouseEnterEvent (VSTGUI::MouseEnterEvent& event) override;
	void onMouseExitEvent (VSTGUI::MouseExitEvent& event) override;
	void onMouseWheelEvent (VSTGUI::MouseWheelEvent& event) override;
	bool removed (VSTGUI::CView* parent) override;

	// Expert zone pulse: true when the value is inside the zone (the arc glows green and pulses).
	bool inZone () const { return zone.valid () && !forcedOutside && zone.contains (getValueNormalized ()); }
	// The real value is beyond what this knob can show (CAPACITOR TONE: knob = expert range only).
	// The knob then sits at its end, the zone arc is muted and the value text turns "outside" (rose).
	void setOutside (bool o)
	{
		if (o != forcedOutside)
		{
			forcedOutside = o;
			invalid ();
		}
	}
	// Big label above the knob (CAPACITOR WOBBLE shows its LFO 1 target: "WOBBLE · CRUNCH").
	void setLabel (std::string l)
	{
		if (l != label)
		{
			label = std::move (l);
			invalid ();
		}
	}
	void setMuted (bool m)
	{
		if (m != muted)
		{
			muted = m;
			invalid ();
		}
	}
	// Regulator ticks around the ring (CAPACITOR OUTPUT dial): normalized positions; `major` = the one drawn
	// longer in ink (e.g. 0 dB). Empty = no ticks.
	void setTicks (std::vector<float> t, int major = -1)
	{
		ticks = std::move (t);
		majorTick = major;
		invalid ();
	}
	// Called by the editor's pulse timer: redraws only knobs that are pulsing.
	void pulseTick () { if (inZone ()) invalid (); }

	CLASS_METHODS (KnobView, CControl)

private:
	void setValueFromUser (float v);
	void animateHover (float target);
	VSTGUI::CPoint knobCenter () const;

	std::string label;
	std::string techName;
	Theme::Accent accent;
	const Theme::KnobStyle& style;
	Formatter formatter;
	Zone zone;
	bool forcedOutside = false;
	bool muted = false;
	std::vector<float> ticks;
	int majorTick = -1;

	VSTGUI::SharedPointer<VSTGUI::CFontDesc> labelFont;
	VSTGUI::SharedPointer<VSTGUI::CFontDesc> valueFont;
	VSTGUI::SharedPointer<VSTGUI::CFontDesc> techFont;

	float hover = 0.f; // 0..1, animated
	bool dragging = false;
	bool mouseInside = false;
	VSTGUI::CCoord lastY = 0;
};

} // namespace UptempoKick
