#pragma once
// Switch control: small label + pill showing the current option with < > arrows.
// Click right half = next, left part = previous, wheel = step. Spec: UI_STYLE.md §6.6
// Empty label = compact variant: the pill fills the whole view (header preset selector).
// One option only (OTT preset list for now): a click re-sends it (= reload the preset).

#include "theme.h"
#include "vstgui/lib/cbitmap.h"
#include "vstgui/lib/controls/ccontrol.h"
#include "vstgui/lib/cvstguitimer.h"

#include <string>
#include <vector>

namespace UptempoKick {

class SelectorView : public VSTGUI::CControl
{
public:
	SelectorView (const VSTGUI::CRect& size, VSTGUI::IControlListener* listener, int32_t tag,
	              std::string label, std::vector<std::string> options, Theme::Accent accent);

	void draw (VSTGUI::CDrawContext* context) override;
	void onMouseDownEvent (VSTGUI::MouseDownEvent& event) override;
	void onMouseWheelEvent (VSTGUI::MouseWheelEvent& event) override;
	void onMouseEnterEvent (VSTGUI::MouseEnterEvent& event) override;
	void onMouseExitEvent (VSTGUI::MouseExitEvent& event) override;

	int index () const;
	// "Edited" mark: a dot after the value (preset changed since it was loaded).
	void setEdited (bool e);

	CLASS_METHODS (SelectorView, CControl)

private:
	void step (int delta);

	std::string label;
	bool edited = false;
	std::vector<std::string> options;
	Theme::Accent accent;
	bool hovered = false;
	VSTGUI::SharedPointer<VSTGUI::CFontDesc> labelFont, valueFont;
};

// Segmented switch: header tabs, INNER WORKINGS sub-tabs, preview BPM, OTT stage + CAPACITOR Shape (parameters).
// `widths` (optional) = width of each tab; empty = equal widths. `accent` = active-tab underline.
class TabBar : public VSTGUI::CControl
{
public:
	TabBar (const VSTGUI::CRect& size, VSTGUI::IControlListener* listener, int32_t tag,
	        std::vector<std::string> tabs, std::vector<VSTGUI::CCoord> widths = {},
	        Theme::Accent accent = Theme::Accents::pumpkin);

	void draw (VSTGUI::CDrawContext* context) override;
	void onMouseDownEvent (VSTGUI::MouseDownEvent& event) override;
	int index () const;
	// false = no segment is lit (the value is none of the tabs, e.g. CAPACITOR Shape switch while the
	// LFO 1 shape is Triangle). A click on any segment then picks it.
	void setLit (bool l);

	CLASS_METHODS (TabBar, CControl)

private:
	VSTGUI::CRect segment (int i) const; // full-height rect of tab i

	std::vector<std::string> tabs;
	std::vector<VSTGUI::CCoord> widths;
	Theme::Accent accent;
	bool lit = true;
	VSTGUI::SharedPointer<VSTGUI::CFontDesc> font;
};

// "Reset to recipe" button. Click once = arm ("CONFIRM?" for 3 s), click again = reset.
// Fires valueChanged() with value 1 on confirm.
class ResetButton : public VSTGUI::CControl
{
public:
	ResetButton (const VSTGUI::CRect& size, VSTGUI::IControlListener* listener, int32_t tag);

	void draw (VSTGUI::CDrawContext* context) override;
	void onMouseDownEvent (VSTGUI::MouseDownEvent& event) override;
	void onMouseEnterEvent (VSTGUI::MouseEnterEvent& event) override;
	void onMouseExitEvent (VSTGUI::MouseExitEvent& event) override;
	bool removed (VSTGUI::CView* parent) override;

	CLASS_METHODS (ResetButton, CControl)

private:
	void disarm ();

	bool armed = false;
	bool hovered = false;
	VSTGUI::SharedPointer<VSTGUI::CVSTGUITimer> timer;
	VSTGUI::SharedPointer<VSTGUI::CFontDesc> font;
};

// On/off button (bottom strip): optional warning icon, label, ON/OFF text.
// Square = stacked content; wide (w > 1.5 h) = icon left, text right.
// Spec: UI_STYLE.md §6.11. Value 0 = off, 1 = on. Click = toggle.
class SquareToggle : public VSTGUI::CControl
{
public:
	SquareToggle (const VSTGUI::CRect& size, VSTGUI::IControlListener* listener, int32_t tag, std::string label,
	              Theme::Accent accent, bool warningIcon);

	void draw (VSTGUI::CDrawContext* context) override;
	void onMouseDownEvent (VSTGUI::MouseDownEvent& event) override;
	void onMouseEnterEvent (VSTGUI::MouseEnterEvent& event) override;
	void onMouseExitEvent (VSTGUI::MouseExitEvent& event) override;

	CLASS_METHODS (SquareToggle, CControl)

private:
	std::string label;
	Theme::Accent accent;
	bool icon;
	bool hovered = false;
	VSTGUI::SharedPointer<VSTGUI::CFontDesc> labelFont, stateFont;
	VSTGUI::SharedPointer<VSTGUI::CFontDesc> fitFont; // square button: smaller label font if the label is too wide
	// Tile texture (UI_STYLE §6.13), baked on first draw: off = Multiply on paper, on = Color Burn on the accent fill.
	VSTGUI::SharedPointer<VSTGUI::CBitmap> halftoneOff, halftoneOn;
	bool halftoneTried = false;
};

} // namespace UptempoKick
