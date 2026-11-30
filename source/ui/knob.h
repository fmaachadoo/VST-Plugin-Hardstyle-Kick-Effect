#pragma once
// Modern knob: 270° arc with sweep gradient + glow, round body, pointer dot,
// optional expert zone (thin outer arc + lighter track). Spec: docs/UI_STYLE.md §6.3

#include "theme.h"
#include "vstgui/lib/controls/ccontrol.h"

#include <functional>
#include <string>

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
	bool inZone () const { return zone.valid () && zone.contains (getValueNormalized ()); }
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

	VSTGUI::SharedPointer<VSTGUI::CFontDesc> labelFont;
	VSTGUI::SharedPointer<VSTGUI::CFontDesc> valueFont;
	VSTGUI::SharedPointer<VSTGUI::CFontDesc> techFont;

	float hover = 0.f; // 0..1, animated
	bool dragging = false;
	bool mouseInside = false;
	VSTGUI::CCoord lastY = 0;
};

} // namespace UptempoKick
