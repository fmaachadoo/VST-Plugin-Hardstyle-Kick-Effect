#pragma once
// Credits: round "?" button (bottom strip) + the dialog it opens (author, links, a note on AI, licenses).
// Spec: docs/UI_STYLE.md §6.12. Text + links live at the top of credits.cpp.

#include "vstgui/lib/cbitmap.h"
#include "vstgui/lib/controls/ccontrol.h"
#include "vstgui/lib/cview.h"

#include <string>

namespace UptempoKick {

// Round "?" button. Click = valueChanged () (the editor opens the credits dialog).
class HelpButton : public VSTGUI::CControl
{
public:
	HelpButton (const VSTGUI::CRect& size, VSTGUI::IControlListener* listener, int32_t tag);

	void draw (VSTGUI::CDrawContext* context) override;
	void onMouseDownEvent (VSTGUI::MouseDownEvent& event) override;
	void onMouseEnterEvent (VSTGUI::MouseEnterEvent& event) override;
	void onMouseExitEvent (VSTGUI::MouseExitEvent& event) override;

	CLASS_METHODS (HelpButton, CControl)

private:
	bool hovered = false;
	VSTGUI::SharedPointer<VSTGUI::CFontDesc> font;
};

// Full-window overlay: dims the plugin, shows the credits card in the middle.
// Click a link row = open it in the browser. Click × or outside the card = close.
class CreditsView : public VSTGUI::CView
{
public:
	explicit CreditsView (const VSTGUI::CRect& size);

	void open ();
	void close ();

	void draw (VSTGUI::CDrawContext* context) override;
	void onMouseDownEvent (VSTGUI::MouseDownEvent& event) override;
	void onMouseMoveEvent (VSTGUI::MouseMoveEvent& event) override;
	void onMouseExitEvent (VSTGUI::MouseExitEvent& event) override;

private:
	enum Hit { kNone = -1, kLink0 = 0, kLink1 = 1, kLink2 = 2, kClose = 100, kOutside = 101, kCard = 102 };
	Hit hitTest (const VSTGUI::CPoint& p) const;
	VSTGUI::CRect linkRow (int i) const;
	VSTGUI::CRect closeRect () const;
	void setHover (Hit h);

	Hit hover = kNone;
	VSTGUI::SharedPointer<VSTGUI::CFontDesc> sectionFont, titleFont, subtitleFont, nameFont, urlFont, quoteFont,
	    footFont;
	VSTGUI::SharedPointer<VSTGUI::CBitmap> halftone; // card texture (UI_STYLE §6.13), baked on first draw
	bool halftoneTried = false;
};

} // namespace UptempoKick
