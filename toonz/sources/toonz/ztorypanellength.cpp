#include "ztorypanellength.h"
#include "ztoryshotops.h"

#include "ext/plasticskeletondeformation.h"
#include "tfx.h"
#include "tparamcontainer.h"
#include "tparamset.h"
#include "toonz/fxdag.h"
#include "toonz/preferences.h"
#include "toonz/tcolumnfx.h"
#include "toonz/tcolumnfxset.h"
#include "toonz/tstageobject.h"
#include "toonz/tstageobjecttree.h"
#include "toonz/txshchildlevel.h"
#include "toonz/txsheet.h"
#include "toonz/txshzeraryfxcolumn.h"
#include "ttonecurveparam.h"

#include <algorithm>
#include <set>

namespace {

// Every animated curve of a sub-scene, once each.
class Curves {
  std::set<TDoubleParam *> m_seen;
  std::vector<TDoubleParamP> m_params;

  void add(const TParamP &param) {
    if (TDoubleParamP d = param) {
      if (d->getKeyframeCount() > 0 && m_seen.insert(d.getPointer()).second)
        m_params.push_back(d);
    } else if (TToneCurveParamP curve = param) {
      add(TParamP(curve->getCurrentParamSet().getPointer()));
    } else if (TParamSetP set = param) {
      for (int i = 0; i < set->getParamCount(); i++) add(set->getParam(i));
    }
  }

  void add(TFx *fx) {
    if (!fx) return;
    for (int i = 0; i < fx->getParams()->getParamCount(); i++)
      add(TParamP(fx->getParams()->getParam(i)));
  }

public:
  explicit Curves(TXsheet *sub) {
    TStageObjectTree *tree = sub->getStageObjectTree();
    for (int i = 0; i < tree->getStageObjectCount(); i++) {
      TStageObject *obj = tree->getStageObject(i);
      for (int c = 0; c < TStageObject::T_ChannelCount; c++)
        add(TParamP(obj->getParam((TStageObject::Channel)c)));
      const PlasticSkeletonDeformationP rig =
          obj->getPlasticSkeletonDeformation();
      if (!rig) continue;
      add(TParamP(rig->skeletonIdsParam().getPointer()));
      PlasticSkeletonDeformation::vd_iterator v, vEnd;
      for (rig->vertexDeformations(v, vEnd); v != vEnd; ++v)
        for (const TDoubleParamP &p : (*v).second->m_params)
          add(TParamP(p.getPointer()));
    }
    for (int c = 0; c < sub->getColumnCount(); c++) {
      TXshColumn *column = sub->getColumn(c);
      if (!column) continue;
      add(TParamP(column->getOpacityCurve()));
      if (TXshZeraryFxColumn *z = column->getZeraryFxColumn())
        if (z->getZeraryColumnFx()) add(z->getZeraryColumnFx()->getZeraryFx());
    }
    TFxSet *fxs = sub->getFxDag()->getInternalFxs();
    for (int i = 0; i < fxs->getFxCount(); i++) add(fxs->getFx(i));
  }
  const std::vector<TDoubleParamP> &params() const { return m_params; }
};

std::vector<TDoubleKeyframe> keysOf(const TDoubleParamP &param) {
  std::vector<TDoubleKeyframe> keys;
  for (int i = 0; i < param->getKeyframeCount(); i++)
    keys.push_back(param->getKeyframe(i));
  return keys;
}

void writeKeys(TDoubleParamP param, const std::vector<TDoubleKeyframe> &keys) {
  param->clearKeyframes();
  for (const TDoubleKeyframe &k : keys) param->setKeyframe(k);
  // Again by index: while they are added one by one the last one is always
  // made linear, and its neighbour takes the type of a key that may be gone.
  for (int i = 0; i < (int)keys.size(); i++) param->setKeyframe(i, keys[i]);
}

std::vector<TDoubleKeyframe> movedKeys(const std::vector<TDoubleKeyframe> &keys,
                                       int startRow, int endRow, int delta) {
  const int newLast = endRow + delta - 1;  // the panel's last row, after
  std::vector<TDoubleKeyframe> panel, next;
  TDoubleKeyframe closing;  // the last key of the rows that move or go
  bool hasClosing = false;
  // First row whose keys do not stay: the last one, or the ones taken away.
  const int from = std::max(startRow + 1, delta > 0 ? endRow - 1 : newLast + 1);
  for (TDoubleKeyframe k : keys) {
    if (k.m_frame >= endRow) {
      k.m_frame += delta;
      next.push_back(k);
    } else if (k.m_frame >= from) {
      closing    = k;
      hasClosing = true;
    } else
      panel.push_back(k);
  }
  if (hasClosing) {
    const bool taken = !panel.empty() && panel.back().m_frame >= newLast;
    // A panel cut down to one frame keeps the pose it starts with.
    if (!taken || newLast > startRow) {
      if (taken) panel.pop_back();
      closing.m_frame = newLast;
      panel.push_back(closing);
    }
  }
  panel.insert(panel.end(), next.begin(), next.end());
  return panel;
}

// The keys around a cut that moves by delta.  The key that opens the panel
// after the cut goes with the cut, unless that panel already has a key there;
// the key on the last frame before the cut, the one that closes a move, stays
// on the last frame.  The keys of the frames the cut passes over are dropped:
// those frames now belong to the other panel.
std::vector<TDoubleKeyframe> rolledKeys(const std::vector<TDoubleKeyframe> &keys,
                                        int startRow, int cut, int delta) {
  std::vector<TDoubleKeyframe> out, moved;
  bool keyAtNewCut = false;
  for (TDoubleKeyframe k : keys) {
    const int f = (int)k.m_frame;
    if (f == cut + delta) keyAtNewCut = true;
    const bool swept = delta > 0 ? (f > cut && f < cut + delta)
                                 : (f >= cut + delta && f < cut - 1);
    if (f == cut) {
      k.m_frame = cut + delta;
      moved.push_back(k);
    } else if (f == cut - 1 && f > startRow) {
      k.m_frame = cut + delta - 1;
      moved.push_back(k);
    } else if (!swept)
      out.push_back(k);
  }
  for (const TDoubleKeyframe &k : moved) {
    // A key the panel after the cut already had where it now starts wins.
    if (delta > 0 && k.m_frame == cut + delta && keyAtNewCut) continue;
    auto same = std::find_if(out.begin(), out.end(), [&](const TDoubleKeyframe &o) {
      return o.m_frame == k.m_frame;
    });
    if (same != out.end())
      *same = k;
    else
      out.push_back(k);
  }
  std::sort(out.begin(), out.end(),
            [](const TDoubleKeyframe &a, const TDoubleKeyframe &b) {
              return a.m_frame < b.m_frame;
            });
  return out;
}

bool sameFrames(const std::vector<TDoubleKeyframe> &a,
                const std::vector<TDoubleKeyframe> &b) {
  return a.size() == b.size() &&
         std::equal(a.begin(), a.end(), b.begin(),
                    [](const TDoubleKeyframe &x, const TDoubleKeyframe &y) {
                      return x.m_frame == y.m_frame;
                    });
}

}  // namespace

ZtoryPanelLengthEdit::ZtoryPanelLengthEdit(TXshChildLevel *shot, int startRow,
                                           int endRow, int delta)
    : m_level(shot) {
  TXsheet *sub = shot->getXsheet();
  m_fromRow    = std::min(endRow, endRow + delta);
  const int end = std::max(sub->getFrameCount(), endRow);

  for (int c = 0; c < sub->getColumnCount(); c++) {
    TXshColumn *column = sub->getColumn(c);
    if (!column || !column->getCellColumn() || column->getSoundColumn() ||
        column->isEmpty() || ZtoryShotOps::isDissolveNote(sub, c))
      continue;
    // The cells as they are written: an implicit hold stays implicit.
    auto cell = [&](int r) { return sub->getCell(r, c, false); };
    Cells cells;
    cells.column = column;
    for (int r = m_fromRow; r < end; r++) cells.before.push_back(cell(r));
    if (delta > 0 && !cell(endRow - 1).getFrameId().isStopFrame())
      cells.after.assign(delta, cell(endRow - 1));
    else if (delta > 0)
      cells.after.assign(delta, TXshCell());
    for (int r = endRow; r < end; r++) cells.after.push_back(cell(r));
    // The next panel may be holding a drawing written in the rows taken away,
    // or be empty because of a stop frame there: write it on its first row.
    if (delta < 0 && cell(endRow).isEmpty() &&
        Preferences::instance()->isImplicitHoldEnabled()) {
      const TXshCell seen = sub->getCell(endRow, c);
      const TXshCell held = sub->getCell(m_fromRow - 1, c);
      if (!(seen == held)) {
        if (cells.after.empty()) cells.after.push_back(TXshCell());
        cells.after[0] =
            !seen.isEmpty()
                ? seen
                : TXshCell(held.m_level, TFrameId(TFrameId::STOP_FRAME));
      }
    }
    m_cells.push_back(std::move(cells));
  }

  const Curves curves(sub);
  for (const TDoubleParamP &param : curves.params()) {
    Keys keys{param, keysOf(param), {}};
    keys.after = movedKeys(keys.before, startRow, endRow, delta);
    if (!sameFrames(keys.before, keys.after)) m_keys.push_back(std::move(keys));
  }
}

ZtoryPanelLengthEdit::ZtoryPanelLengthEdit(Roll, TXshChildLevel *shot,
                                           int startRow, int cut, int delta)
    : m_level(shot) {
  TXsheet *sub   = shot->getXsheet();
  const int lo   = std::min(cut, cut + delta);
  const int hi   = std::max(cut, cut + delta);  // first row that keeps its own
  m_fromRow      = lo;
  const bool implicitHold = Preferences::instance()->isImplicitHoldEnabled();
  for (int c = 0; c < sub->getColumnCount(); c++) {
    TXshColumn *column = sub->getColumn(c);
    if (!column || !column->getCellColumn() || column->getSoundColumn() ||
        column->isEmpty() || ZtoryShotOps::isDissolveNote(sub, c))
      continue;
    auto raw  = [&](int r) { return sub->getCell(r, c, false); };
    auto seen = [&](int r) { return sub->getCell(r, c); };
    Cells cells;
    cells.column = column;
    for (int r = lo; r <= hi; r++) cells.before.push_back(raw(r));
    cells.after = cells.before;
    // The swept rows show the panel that takes them: the last frame of the one
    // before the cut, or the first frame of the one after it.
    TXshCell fill = delta > 0 ? seen(cut - 1) : seen(cut);
    if (fill.getFrameId().isStopFrame()) fill = TXshCell();
    const TXshCell anyLevel =
        !fill.isEmpty() ? fill : !seen(cut - 1).isEmpty() ? seen(cut - 1) : seen(cut);
    for (int r = lo; r < hi; r++) cells.after[r - lo] = fill;
    if (fill.isEmpty() && implicitHold && anyLevel.m_level)
      cells.after[0] = TXshCell(anyLevel.m_level, TFrameId(TFrameId::STOP_FRAME));
    // The first row that keeps its own picture: written out, its drawing may
    // have been an implicit hold from a row now overwritten.
    if (raw(hi).isEmpty()) {
      const TXshCell own = seen(hi);
      if (!own.isEmpty())
        cells.after[hi - lo] = own;
      else if (implicitHold && !fill.isEmpty() && fill.m_level)
        cells.after[hi - lo] = TXshCell(fill.m_level, TFrameId(TFrameId::STOP_FRAME));
    }
    m_cells.push_back(std::move(cells));
  }
  const Curves curves(sub);
  for (const TDoubleParamP &param : curves.params()) {
    Keys keys{param, keysOf(param), {}};
    keys.after = rolledKeys(keys.before, startRow, cut, delta);
    if (!sameFrames(keys.before, keys.after)) m_keys.push_back(std::move(keys));
  }
}

void ZtoryPanelLengthEdit::apply(bool after) const {
  TXshChildLevel *shot = m_level ? m_level->getChildLevel() : nullptr;
  TXsheet *sub         = shot ? shot->getXsheet() : nullptr;
  if (!sub) return;
  {
    ZtoryShotOps::ColumnsUnlocked unlock(sub);
    for (int c = 0; c < sub->getColumnCount(); c++)
      for (const Cells &cells : m_cells) {
        if (cells.column.getPointer() != sub->getColumn(c)) continue;
        const std::vector<TXshCell> &now = after ? cells.after : cells.before;
        sub->clearCells(m_fromRow, c,
                        (int)std::max(cells.before.size(), cells.after.size()));
        for (int i = 0; i < (int)now.size(); i++)
          if (!now[i].isEmpty()) sub->setCell(m_fromRow + i, c, now[i]);
      }
  }
  for (const Keys &keys : m_keys)
    writeKeys(keys.param, after ? keys.after : keys.before);
  sub->updateFrameCount();
}

int ZtoryPanelLengthEdit::size() const {
  size_t size = sizeof(*this);
  for (const Cells &c : m_cells)
    size += (c.before.size() + c.after.size()) * sizeof(TXshCell);
  for (const Keys &k : m_keys)
    size += (k.before.size() + k.after.size()) * sizeof(TDoubleKeyframe);
  return (int)size;
}
