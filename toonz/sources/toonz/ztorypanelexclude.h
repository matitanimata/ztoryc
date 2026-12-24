#pragma once

// «Exclude from Panels»: a mark on a column of a shot — a reference, a
// screenshot, a guide — whose drawings and keys open no storyboard panel
// (Franco, 2026-12-18). It is apart from visibility: the eye can go on and off
// and the panels stay. On a folder it holds for all its columns. The mark is
// saved in the column's status word (TXshColumn::isExcludedFromPanels), so it
// follows a copy, a clone, a razor cut.
//
// The menu item, the symbol on the header and the Board's command appear in the
// storyboard workflow only; the panel count (storyboardpanel.cpp) always obeys
// the mark.

class QColor;
class QIcon;
class QMenu;
class QPainter;
class QRect;
class QWidget;
class TXsheet;
class TXshColumn;

namespace ZtoryPanelExclude {

// Adds the checkable «Exclude from Panels» to a column's menu, inside a shot.
// It acts on the selected columns when the clicked one is among them.
void addColumnActions(QMenu *menu, TXsheet *xsh, int col);

// The Board's command: marks the columns hidden now in all the shots, after
// listing them with the panels each shot would have.
void excludeHiddenColumns(QWidget *parent);

// How many panels the shot in this main column should have, by its drawings,
// keys and marks (storyboardpanel.cpp). 0 = it cannot be read.
int countPanels(int mainCol);

// The shortest a panel can get and still be one: 1, or 2 for a panel that only
// a key opens (3 with more keys inside), because a key right before another
// change closes what comes before it and opens nothing. startRow: the sub-scene
// row it starts on. ripple: the shot gets shorter with the panel.
int minPanelFrames(int mainCol, int startRow, bool ripple);

// True when the header must show the symbol.
bool showsSymbol(const TXshColumn *column);
void drawSymbol(QPainter &p, const QRect &rect, const QColor &color);
QIcon symbolIcon(const QColor &color);

// Test mode (ZTORYC_SCENETEST «excludehidden»): the Board's command with no
// dialog. Returns how many columns were marked.
int excludeHiddenForTest();

}  // namespace ZtoryPanelExclude
