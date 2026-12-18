#include "ztoryundo.h"

#include <algorithm>

namespace {

const QString &text(const PanelData *panel, QString PanelData::*field) {
  static const QString none;
  return panel ? panel->*field : none;
}

bool sameLight(const PanelData &a, const PanelData &b) {
  if (a.hasLight != b.hasLight) return false;
  return !a.hasLight ||
         (a.lightTailX == b.lightTailX && a.lightTailY == b.lightTailY &&
          a.lightTipX == b.lightTipX && a.lightTipY == b.lightTipY &&
          a.lightDepth == b.lightDepth && a.lightSpread == b.lightSpread &&
          a.lightColor == b.lightColor);
}

void copyLight(const PanelData &from, PanelData &to) {
  to.hasLight    = from.hasLight;
  to.lightTailX  = from.lightTailX;
  to.lightTailY  = from.lightTailY;
  to.lightTipX   = from.lightTipX;
  to.lightTipY   = from.lightTipY;
  to.lightDepth  = from.lightDepth;
  to.lightSpread = from.lightSpread;
  to.lightColor  = from.lightColor;
}

const PanelData *panelStartingAt(const std::vector<PanelData> &panels, int row) {
  for (const PanelData &panel : panels)
    if (panel.startFrame == row) return &panel;
  return nullptr;
}

// The shot of |snap| that is |shot|, or -1.
int indexOf(const ZtoryBoardSnap &snap, const ShotData &shot) {
  for (int i = 0; i < (int)snap.size(); i++)
    if (!shot.uuid.isEmpty() && snap[i].data.uuid == shot.uuid) return i;
  // A shot born with the command has no uuid yet, in the snapshot at least.
  for (int i = 0; i < (int)snap.size(); i++)
    if (snap[i].data.uuid.isEmpty() &&
        snap[i].data.xsheetColumn == shot.xsheetColumn)
      return i;
  return -1;
}

}  // namespace

//-----------------------------------------------------------------------------

void ztoryKeepLaterPanelData(const std::vector<PanelData> &left,
                             const std::vector<PanelData> &now,
                             std::vector<PanelData> &target,
                             const std::function<int(int)> &rowInTarget) {
  for (const PanelData &panel : now) {
    const int row = rowInTarget ? rowInTarget(panel.startFrame) : panel.startFrame;
    if (row < 0) continue;  // these rows are in another shot
    const PanelData *old = panelStartingAt(left, panel.startFrame);
    PanelData *to        = nullptr;
    for (PanelData &p : target)
      if (p.startFrame <= row && (!to || p.startFrame >= to->startFrame)) to = &p;
    if (!to) continue;
    const bool samePanel = to->startFrame == row;
    for (QString PanelData::*field :
         {&PanelData::dialog, &PanelData::action, &PanelData::notes}) {
      const QString written = panel.*field;
      if (written == text(old, field)) continue;
      if (samePanel)
        to->*field = written;
      else if (!written.isEmpty() && !(to->*field).contains(written))
        to->*field += (to->*field).isEmpty() ? written : "\n" + written;
    }
    if (samePanel && old && !sameLight(panel, *old)) copyLight(panel, *to);
  }
}

//-----------------------------------------------------------------------------

void ztoryKeepLaterEdits(const ZtoryBoardSnap &left, ZtoryBoardSnap &target,
                         const std::vector<ZtoryRowsMove> &moves, bool undoing) {
  ZtoryModel *m = ZtoryModel::instance();
  for (int i = 0; i < m->shotCount(); i++) {
    const ShotData &now = m->shot(i);
    const int from      = indexOf(left, now);
    if (from < 0) continue;
    const std::vector<PanelData> &was = left[from].data.panels;
    bool moved                        = false;
    for (const ZtoryRowsMove &move : moves) {
      const int shot   = undoing ? move.afterShot : move.beforeShot;
      const int row    = undoing ? move.afterRow : move.beforeRow;
      const int toShot = undoing ? move.beforeShot : move.afterShot;
      const int toRow  = undoing ? move.beforeRow : move.afterRow;
      if (shot != from) continue;
      moved = true;
      if (toShot < 0 || toShot >= (int)target.size()) continue;
      ztoryKeepLaterPanelData(
          was, now.panels, target.shots[toShot].data.panels,
          [=](int r) { return r >= row && r < row + move.rows ? r - row + toRow : -1; });
    }
    if (moved) continue;
    // The shots before and after a merge or a cut keep their rows.
    for (ZtoryShotSnap &shot : target.shots)
      if (!now.uuid.isEmpty() && shot.data.uuid == now.uuid)
        ztoryKeepLaterPanelData(was, now.panels, shot.data.panels);
  }
}
