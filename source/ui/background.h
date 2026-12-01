#pragma once
// Static drawing: window background + header (BackgroundView), and cards of one tab (PanelView).
// Spec: docs/UI_STYLE.md §6.1, §6.2, §6.5

#include "vstgui/lib/cbitmap.h"
#include "vstgui/lib/cview.h"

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

} // namespace UptempoKick
