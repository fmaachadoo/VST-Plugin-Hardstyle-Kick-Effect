#pragma once
// Switch control: small label + pill showing the current option with < > arrows.
// Click right half = next, left part = previous, wheel = step. Spec: UI_STYLE.md §6.6

#include "theme.h"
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

	CLASS_METHODS (SelectorView, CControl)

private:
	void step (int delta);

	std::string label;
	std::vector<std::string> options;
	Theme::Accent accent;
	bool hovered = false;
	VSTGUI::SharedPointer<VSTGUI::CFontDesc> labelFont, valueFont;
};

// Tab bar in the header ("KICK" | "MOD"). Not a plugin parameter, just UI state.
class TabBar : public VSTGUI::CControl
{
public:
	TabBar (const VSTGUI::CRect& size, VSTGUI::IControlListener* listener, int32_t tag,
	        std::vector<std::string> tabs);

	void draw (VSTGUI::CDrawContext* context) override;
	void onMouseDownEvent (VSTGUI::MouseDownEvent& event) override;
	int index () const;

	CLASS_METHODS (TabBar, CControl)

private:
	std::vector<std::string> tabs;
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

} // namespace UptempoKick
