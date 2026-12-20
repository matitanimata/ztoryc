#pragma once

#include "tdoubleparam.h"
#include "tdoublekeyframe.h"
#include "toonz/txshcell.h"
#include "toonz/txshcolumn.h"
#include "toonz/txshlevel.h"

#include <utility>
#include <vector>

class TXshChildLevel;

// Makes one panel of a shot longer or shorter, inside the shot's sub-scene
// (the Board's D: field — Franco, 2026-12-05).  The frames are added or taken
// away at the END of the panel, on every column; what comes after slides, with
// its keys: columns, pegbars, cameras, rigs, opacity, effects.
//
// A key on the panel's last frame stays on its last frame, so a move that ends
// with the panel still does: left where it was it would fall in the middle and
// open one more panel.  When the panel gets shorter, so does the last key of
// the frames taken away: the pose the move was going to is not lost.
//
// The shot's column, the dissolve notes and the model are the caller's job.
class ZtoryPanelLengthEdit {
  struct Cells {
    TXshColumnP column;  // not the index: the dissolve notes come and go
    std::vector<TXshCell> before, after;  // from m_fromRow on
  };
  struct Keys {
    TDoubleParamP param;
    std::vector<TDoubleKeyframe> before, after;
  };
  TXshLevelP m_level;  // keeps the sub-scene alive as long as the undo
  int m_fromRow = 0;
  std::vector<Cells> m_cells;
  std::vector<Keys> m_keys;

public:
  // The panel covers the sub-scene rows [startRow, endRow); delta is how many
  // frames it gains.  Nothing changes until apply().
  ZtoryPanelLengthEdit(TXshChildLevel *shot, int startRow, int endRow,
                       int delta);
  // Roll: the cut between two panels moves by delta, the shot keeps its
  // length.  The panel before it holds its last frame longer (or loses its last
  // frames), the panel after it starts later (or holds its first frame from
  // earlier).  startRow is where the panel BEFORE the cut starts.
  struct Roll {};
  ZtoryPanelLengthEdit(Roll, TXshChildLevel *shot, int startRow, int cutRow,
                       int delta);

  // Writes the new state (after = true) or the old one.  No notification.
  void apply(bool after) const;
  int size() const;
};
