#pragma once
// Static drawing: window background + header (BackgroundView), and cards of one tab (PanelView).
// Spec: docs/UI_STYLE.md §6.1, §6.2, §6.5

#include "vstgui/lib/cbitmap.h"
#include "vstgui/lib/ccolor.h"
#include "vstgui/lib/cview.h"

#include <functional>
#include <string>
#include <vector>

namespace UptempoKick {

class BackgroundView : public VSTGUI::CView
{
public:
	explicit BackgroundView (const VSTGUI::CRect& size);
	void draw (VSTGUI::CDrawContext* context) override;

private:
	void drawHeader (VSTGUI::CDrawContext* ctx);
	VSTGUI::SharedPointer<VSTGUI::CFontDesc> titleFont, subtitleFont, pillFont;
};

struct Card
{
	VSTGUI::CRect rect;
	std::string label;
	std::string hint = {}; // optional muted text in the middle (placeholder cards)
};

// Small static text inside a card, e.g. a label over a control that has none (selector-label style).
struct Caption
{
	VSTGUI::CRect rect;
	std::string text;
};

class PanelView : public VSTGUI::CView
{
public:
	PanelView (const VSTGUI::CRect& size, std::vector<Card> cards, std::vector<Caption> captions = {});
	void draw (VSTGUI::CDrawContext* context) override;

private:
	std::vector<Card> cards;
	std::vector<Caption> captions;
	VSTGUI::SharedPointer<VSTGUI::CFontDesc> sectionFont, hintFont, captionFont;
	VSTGUI::SharedPointer<VSTGUI::CBitmap> halftone; // big texture baked for paper (UI_STYLE §6.13), lazy
	bool halftoneTried = false;
};

// Empty slot directly on the window background (CAPACITOR page, until its part is built):
// Well = dark recessed window (VU meters, Part 5). Outline = thin frame only (Capacitor image, Part 6).
class SlotView : public VSTGUI::CView
{
public:
	enum class Look { Well, Outline };
	SlotView (const VSTGUI::CRect& size, Look look, std::string hint, std::string caption = {});
	void draw (VSTGUI::CDrawContext* context) override;

private:
	Look look;
	std::string hint, caption; // hint = middle (muted), caption = bottom line (e.g. "L")
	VSTGUI::SharedPointer<VSTGUI::CFontDesc> hintFont, captionFont;
};

// Retro readout window (CAPACITOR OUTPUT visor, §6.2): dark well + value text in a pastel accent.
class VisorView : public VSTGUI::CView
{
public:
	VisorView (const VSTGUI::CRect& size, std::function<std::string ()> text, VSTGUI::CColor color);
	void draw (VSTGUI::CDrawContext* context) override;

private:
	std::function<std::string ()> text;
	VSTGUI::CColor color;
	VSTGUI::SharedPointer<VSTGUI::CFontDesc> font;
};

} // namespace UptempoKick
