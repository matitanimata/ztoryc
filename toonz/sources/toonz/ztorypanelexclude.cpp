#include "ztorypanelexclude.h"
#include "ztorymodel.h"
#include "ztorystoryboardlock.h"

// Tnz6 includes
#include "tapp.h"
#include "columnselection.h"

// TnzLib includes
#include "toonz/childstack.h"
#include "toonz/toonzscene.h"
#include "toonz/tscenehandle.h"
#include "toonz/tstageobject.h"
#include "toonzqt/tselectionhandle.h"
#include "toonz/txshcell.h"
#include "toonz/txshchildlevel.h"
#include "toonz/txshcolumn.h"
#include "toonz/txsheet.h"
#include "toonz/txsheethandle.h"

// TnzCore includes
#include "tundo.h"

// Qt includes
#include <QAction>
#include <QDialog>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QIcon>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <map>
#include <set>

namespace {

// Where a column is: the column to enter at each level from the main xsheet
// down, then the column itself. Not a pointer: undoing a merge or a razor cut
// puts back a COPY of the sub-scene, and a pointer would mark a dead column.
using ColumnPath = std::vector<int>;

TXsheet *topXsheet() {
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  return scene ? scene->getChildStack()->getTopXsheet() : nullptr;
}

TXsheet *subXsheet(TXsheet *xsh, int col) {
  TXshColumn *column = xsh ? xsh->getColumn(col) : nullptr;
  int r0 = 0, r1 = -1;
  if (!column || column->isEmpty()) return nullptr;
  column->getRange(r0, r1);
  for (int r = r0; r <= r1; r++) {
    const TXshCell cell = xsh->getCell(r, col);
    if (!cell.isEmpty() && cell.m_level && cell.m_level->getChildLevel())
      return cell.m_level->getChildLevel()->getXsheet();
  }
  return nullptr;
}

TXshColumn *resolve(const ColumnPath &path) {
  TXsheet *xsh = topXsheet();
  for (size_t i = 0; xsh && i + 1 < path.size(); i++)
    xsh = subXsheet(xsh, path[i]);
  return xsh && !path.empty() ? xsh->getColumn(path.back()) : nullptr;
}

bool usesXsheet(TXsheet *xsh, const std::set<TXsheet *> &wanted, int depth) {
  if (!xsh) return false;
  if (wanted.count(xsh)) return true;
  if (depth <= 0) return false;
  for (int c = 0; c < xsh->getColumnCount(); c++)
    if (usesXsheet(subXsheet(xsh, c), wanted, depth - 1)) return true;
  return false;
}

// The shots (their main columns) that show these columns: a sub-scene can be
// in more than one shot.
QVector<int> shotsUsing(const std::vector<ColumnPath> &paths) {
  std::set<TXsheet *> wanted;
  for (const ColumnPath &path : paths)
    if (TXshColumn *column = resolve(path)) wanted.insert(column->getXsheet());
  QVector<int> cols;
  ZtoryModel *m = ZtoryModel::instance();
  for (int i = 0; i < m->shotCount(); i++) {
    const int col = m->shot(i).xsheetColumn;
    if (col >= 0 && usesXsheet(subXsheet(topXsheet(), col), wanted, 4))
      cols.push_back(col);
  }
  return cols;
}

using ShotPanels = std::map<int, std::vector<PanelData>>;  // by main column

ShotPanels panelsOf(const QVector<int> &mainCols) {
  ShotPanels panels;
  for (int col : mainCols)
    if (ZtoryShotList::Ptr shot = ZtoryModel::instance()->shotPtrForColumn(col))
      panels[col] = shot->panels;
  return panels;
}

void setMarks(const std::vector<ColumnPath> &paths, bool on) {
  for (const ColumnPath &path : paths)
    if (TXshColumn *column = resolve(path)) column->setExcludedFromPanels(on);
}

void notifyMarks(const QVector<int> &mainCols) {
  TApp *app = TApp::instance();
  emit ZtoryModel::instance()->panelRulesChanged(mainCols);
  app->getCurrentScene()->setDirtyFlag(true);
  app->getCurrentXsheet()->notifyXsheetChanged();
}

// Typing in a panel is not an undoable step: what was written after the command
// has to survive its undo.  |left| is how the command left the panels, |now|
// how they are: every text that differs goes into |target|, in the panel that
// starts there or in the one that covers that frame.
void keepLaterTexts(const std::vector<PanelData> &left,
                    const std::vector<PanelData> &now,
                    std::vector<PanelData> &target) {
  for (const PanelData &panel : now) {
    const PanelData *old = nullptr;
    for (const PanelData &p : left)
      if (p.startFrame == panel.startFrame) old = &p;
    PanelData *to = nullptr;
    for (PanelData &p : target)
      if (p.startFrame <= panel.startFrame &&
          (!to || p.startFrame >= to->startFrame))
        to = &p;
    if (!to) continue;
    for (QString PanelData::*text :
         {&PanelData::dialog, &PanelData::action, &PanelData::notes}) {
      const QString written = panel.*text;
      if (written == (old ? old->*text : QString())) continue;
      if (to->startFrame == panel.startFrame)
        to->*text = written;
      else if (!written.isEmpty())
        to->*text += (to->*text).isEmpty() ? written : "\n" + written;
    }
  }
}

// The panels are kept, not counted again: a panel that goes away gives its
// texts to the one before it, and counting could not tell them apart later.
class UndoPanelExclude final : public TUndo {
  std::vector<ColumnPath> m_paths;  // only the columns that changed
  bool m_on;
  ShotPanels m_before, m_after;

  void apply(bool on, const ShotPanels &panels, const ShotPanels &left) const {
    setMarks(m_paths, on);
    QVector<int> cols;
    for (const auto &entry : panels) {
      ZtoryShotList::Ptr shot =
          ZtoryModel::instance()->shotPtrForColumn(entry.first);
      if (!shot) continue;
      std::vector<PanelData> restored = entry.second;
      const auto was                  = left.find(entry.first);
      if (was != left.end())
        keepLaterTexts(was->second, shot->panels, restored);
      shot->panels = std::move(restored);
      ZtoryModel::instance()->notifyShotEdited(shot.get());
      cols.push_back(entry.first);
    }
    notifyMarks(cols);
  }

public:
  UndoPanelExclude(std::vector<ColumnPath> paths, bool on, ShotPanels before,
                   ShotPanels after)
      : m_paths(std::move(paths))
      , m_on(on)
      , m_before(std::move(before))
      , m_after(std::move(after)) {}

  void undo() const override { apply(!m_on, m_before, m_after); }
  void redo() const override { apply(m_on, m_after, m_before); }
  int getSize() const override { return sizeof(*this); }
  QString getHistoryString() override {
    return m_on ? QObject::tr("Exclude from Panels")
                : QObject::tr("Include in Panels");
  }
};

void mark(const std::vector<ColumnPath> &paths, bool on) {
  std::vector<ColumnPath> changed;
  for (const ColumnPath &path : paths) {
    TXshColumn *column = resolve(path);
    if (column && column->isExcludedFromPanels(false) != on)
      changed.push_back(path);
  }
  if (changed.empty()) return;
  ZtoryModel::instance()->reconcileWithXsheet();
  const QVector<int> shots = shotsUsing(changed);
  const ShotPanels before  = panelsOf(shots);
  setMarks(changed, on);
  notifyMarks(shots);  // the Boards count the panels here, before we go on
  TUndoManager::manager()->add(
      new UndoPanelExclude(changed, on, before, panelsOf(shots)));
}

bool canBeMarked(const TXshColumn *constColumn) {
  TXshColumn *column = const_cast<TXshColumn *>(constColumn);
  return column && !column->isEmpty() && !column->getSoundColumn() &&
         !column->getSoundTextColumn();
}

QString columnLabel(TXsheet *xsh, int col) {
  TStageObject *obj = xsh->getStageObject(TStageObjectId::ColumnId(col));
  TXshColumn *column = xsh->getColumn(col);
  if (obj && !obj->hasSpecifiedName() && !column->getFolderColumn()) {
    int r0 = 0, r1 = -1;
    column->getRange(r0, r1);
    for (int r = r0; r <= r1; r++) {
      const TXshCell cell = xsh->getCell(r, col);
      if (!cell.isEmpty() && cell.m_level)
        return QString::fromStdWString(cell.m_level->getName());
    }
  }
  return obj ? QString::fromStdString(obj->getName()) : QString::number(col + 1);
}

struct HiddenInShot {
  QString shot;
  QStringList columns;
  int mainCol = -1, panelsNow = 0, panelsThen = 0;
};

// The shots' own columns that are hidden in the camera stand, like in the
// panels' pictures. A column hidden only by its folder is covered by the
// folder's mark.
std::vector<ColumnPath> hiddenColumns(std::vector<HiddenInShot> &report) {
  std::vector<ColumnPath> paths;
  std::set<TXshColumn *> seen;  // the same sub-scene in two shots: once
  ZtoryModel *m = ZtoryModel::instance();
  m->reconcileWithXsheet();
  for (int i = 0; i < m->shotCount(); i++) {
    const int mainCol = m->shot(i).xsheetColumn;
    TXsheet *xsh      = subXsheet(topXsheet(), mainCol);
    if (!xsh) continue;
    HiddenInShot shot;
    shot.shot    = m->shot(i).label();
    shot.mainCol = mainCol;
    for (int c = 0; c < xsh->getColumnCount(); c++) {
      TXshColumn *column = xsh->getColumn(c);
      if (!canBeMarked(column) || column->isCamstandVisible(false) ||
          column->isExcludedFromPanels())
        continue;
      shot.columns.push_back(columnLabel(xsh, c));
      if (seen.insert(column).second) paths.push_back({mainCol, c});
    }
    if (!shot.columns.isEmpty()) report.push_back(shot);
  }
  // The same count the Board will make, with the marks on for a moment.
  for (HiddenInShot &shot : report)
    shot.panelsNow = ZtoryPanelExclude::countPanels(shot.mainCol);
  setMarks(paths, true);
  for (HiddenInShot &shot : report)
    shot.panelsThen = ZtoryPanelExclude::countPanels(shot.mainCol);
  setMarks(paths, false);
  return paths;
}

bool confirmHidden(QWidget *parent, const std::vector<HiddenInShot> &report,
                   int columnCount) {
  QDialog dialog(parent);
  dialog.setWindowTitle(QObject::tr("Exclude Hidden Columns from Panels"));
  int now = 0, then = 0;
  QTreeWidget *tree = new QTreeWidget();
  tree->setHeaderLabels({QObject::tr("Shot"), QObject::tr("Panels"),
                         QObject::tr("Hidden Columns")});
  tree->setRootIsDecorated(false);
  tree->setSelectionMode(QAbstractItemView::NoSelection);
  for (const HiddenInShot &shot : report) {
    now += shot.panelsNow;
    then += shot.panelsThen;
    const QString panels =
        shot.panelsNow == shot.panelsThen
            ? QString::number(shot.panelsNow)
            : QString("%1 → %2").arg(shot.panelsNow).arg(shot.panelsThen);
    QTreeWidgetItem *item = new QTreeWidgetItem(
        tree, {shot.shot, panels, shot.columns.join(", ")});
    item->setToolTip(2, shot.columns.join("\n"));
  }
  tree->resizeColumnToContents(0);
  tree->resizeColumnToContents(1);

  QLabel *label = new QLabel(
      QObject::tr("%1 hidden columns in %2 shots will open no panel: in these "
                  "shots the panels go from %3 to %4.\n\n"
                  "The texts of a panel that goes away pass to the one before "
                  "it. The columns stay as they are, and showing them again "
                  "does not bring the panels back.")
          .arg(columnCount)
          .arg((int)report.size())
          .arg(now)
          .arg(then));
  label->setWordWrap(true);

  QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Cancel);
  QPushButton *exclude =
      buttons->addButton(QObject::tr("Exclude"), QDialogButtonBox::AcceptRole);
  exclude->setAutoDefault(false);
  buttons->button(QDialogButtonBox::Cancel)->setDefault(true);
  QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog,
                   &QDialog::accept);
  QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog,
                   &QDialog::reject);

  QVBoxLayout *layout = new QVBoxLayout(&dialog);
  layout->addWidget(label);
  layout->addWidget(tree, 1);
  layout->addWidget(buttons);
  dialog.resize(620, 480);
  return dialog.exec() == QDialog::Accepted;
}

}  // namespace

//-----------------------------------------------------------------------------

void ZtoryPanelExclude::addColumnActions(QMenu *menu, TXsheet *xsh, int col) {
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  if (!scene || !xsh || col < 0 ||
      !ZtoryModel::instance()->isStoryboardWorkflow())
    return;
  // In the main xsheet the columns are the shots.
  ChildStack *stack = scene->getChildStack();
  if (stack->getAncestorCount() == 0) return;
  TXshColumn *column = xsh->getColumn(col);
  if (!canBeMarked(column)) return;

  ColumnPath parent;
  for (int i = 0; i < stack->getAncestorCount(); i++)
    parent.push_back(stack->getAncestorInfo(i)->m_col);

  std::set<int> cols   = {col};
  TColumnSelection *selection = dynamic_cast<TColumnSelection *>(
      TApp::instance()->getCurrentSelection()->getSelection());
  if (selection && selection->isColumnSelected(col))
    cols = selection->getIndices();
  std::vector<ColumnPath> paths;
  for (int c : cols) {
    if (c < 0 || !canBeMarked(xsh->getColumn(c))) continue;
    ColumnPath path = parent;
    path.push_back(c);
    paths.push_back(path);
  }

  const bool own      = column->isExcludedFromPanels(false);
  const bool byFolder = !own && column->isExcludedFromPanels();
  QAction *action     = menu->addAction(
      byFolder ? QObject::tr("Exclude from Panels (by its folder)")
               : QObject::tr("Exclude from Panels"));
  action->setCheckable(true);
  action->setChecked(own || byFolder);
  action->setEnabled(!byFolder);
  QObject::connect(action, &QAction::triggered, [paths, own]() {
    if (!ZtoryStoryboardLock::refuse()) mark(paths, !own);
  });
  menu->addSeparator();
}

//-----------------------------------------------------------------------------

void ZtoryPanelExclude::excludeHiddenColumns(QWidget *parent) {
  if (ZtoryStoryboardLock::refuse()) return;
  std::vector<HiddenInShot> report;
  const std::vector<ColumnPath> paths = hiddenColumns(report);
  if (paths.empty()) {
    QMessageBox::information(
        parent, QObject::tr("Exclude Hidden Columns from Panels"),
        QObject::tr("There are no hidden columns to exclude in the shots."));
    return;
  }
  if (confirmHidden(parent, report, (int)paths.size())) mark(paths, true);
}

//-----------------------------------------------------------------------------

int ZtoryPanelExclude::excludeHiddenForTest() {
  std::vector<HiddenInShot> report;
  const std::vector<ColumnPath> paths = hiddenColumns(report);
  for (const HiddenInShot &shot : report)
    fprintf(stderr, "[ZTORY] scenetest: hidden %s: %d -> %d panels | %s\n",
            qPrintable(shot.shot), shot.panelsNow, shot.panelsThen,
            qPrintable(shot.columns.join(", ")));
  mark(paths, true);
  return (int)paths.size();
}

//-----------------------------------------------------------------------------

bool ZtoryPanelExclude::showsSymbol(const TXshColumn *column) {
  return column && ZtoryModel::instance()->isStoryboardWorkflow() &&
         column->isExcludedFromPanels();
}

//-----------------------------------------------------------------------------

// A panel (a small frame) crossed out.
void ZtoryPanelExclude::drawSymbol(QPainter &p, const QRect &rect,
                                   const QColor &color) {
  p.save();
  p.setRenderHint(QPainter::Antialiasing, true);
  const qreal side = rect.width();
  p.setPen(QPen(color, std::max<qreal>(1.2, side / 11), Qt::SolidLine,
                Qt::RoundCap, Qt::RoundJoin));
  p.setBrush(Qt::NoBrush);
  const QRectF r(rect);
  p.drawRect(r.adjusted(side * 0.08, side * 0.2, -side * 0.08, -side * 0.2));
  p.drawLine(r.bottomLeft() + QPointF(side * 0.08, -side * 0.02),
             r.topRight() + QPointF(-side * 0.08, side * 0.02));
  p.restore();
}

QIcon ZtoryPanelExclude::symbolIcon(const QColor &color) {
  QPixmap pixmap(54, 54);  // three times 18: sharp on a Retina screen
  pixmap.fill(Qt::transparent);
  QPainter p(&pixmap);
  drawSymbol(p, QRect(3, 3, 48, 48), color);
  p.end();
  return QIcon(pixmap);
}
