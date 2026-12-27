// Ztoryc's test modes, armed only by environment variables (none of them is
// set in a user's session): ZTORYC_ROUNDTRIP (the safety net of the shot
// document rework, with its dialog watchdog and ZTORYC_DIALOG_HOLD_MS) and
// ZTORYC_SCENETEST (shot, character and plain scenes; docs/SHOT_DOCUMENT_PLAN.md).
// They used to live in ztorymodel.cpp, which included the mouth and IoCmd
// headers only for them (review 0.17, M10).  Registered with
// Q_COREAPP_STARTUP_FUNCTION, so nothing calls into this file.

#include "startuppopup.h"
#include "kitsuclient.h"
#include "ztorykitsusync.h"
#include "ztorymodel.h"
#include "ztorytaskflow.h"
#include "toonz/preferences.h"
#include "ztorycharacter.h"
#include "ztoryshotops.h"
#include "ztorysceneclass.h"
#include "ztorymouthapply.h"
#include "ztorymouthlibrary.h"
#include "ztoryautomatte.h"
#include "ztorypanelexclude.h"
#include "ztoryundo.h"
#include "subscenecommand.h"
#include "toonz/txshfoldercolumn.h"
#include "toonz/tcolumnhandle.h"
#include "toonz/tframehandle.h"
#include <algorithm>
#include <QMenu>
#include <QMouseEvent>
#include <QSettings>
#include <QPainter>
#include <QToolButton>
#include <QTabWidget>
#include "tvectorimage.h"
#include "tstroke.h"
#include "toonz/palettecontroller.h"
#include "toonz/txshleveltypes.h"
#include <cmath>
#include "ttoonzimage.h"
#include "tundo.h"
#include "toonz/tstageobject.h"
#include <QImage>
#include "ztorymouthmap.h"
#include "toonzqt/paletteviewergui.h"
#include "toonz/palettecontroller.h"
#include "toonz/txshleveltypes.h"
#include "tpalette.h"
#include "iocommand.h"
#include "menubarcommandids.h"
#include "toonzqt/menubarcommand.h"
#include "tapp.h"
#include "toonz/toonzscene.h"
#include "toonz/sceneproperties.h"
#include "toutputproperties.h"
#include "toonz/txsheet.h"
#include "toonz/txshcolumn.h"
#include "toonz/txshcell.h"
#include "toonz/txshchildlevel.h"
#include "toonz/txshsimplelevel.h"
#include "toonz/childstack.h"
#include "toonz/tscenehandle.h"
#include "toonz/txsheethandle.h"
#include "toonz/tstageobject.h"
#include "toonz/tproject.h"
#include "toonz/levelset.h"

#include "storyboardpanel.h"
#include "ztoryanimatic.h"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QTextEdit>
#include <QAbstractButton>
#include <climits>
#include "toonz/txshsoundcolumn.h"
#include "toonz/tstageobjecttree.h"
#include "tdoubleparam.h"
#include <QCoreApplication>
#include <QDialog>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QMessageBox>
#include <QPointer>
#include <QTextStream>
#include <QCryptographicHash>
#include <QTimer>
#include <QToolTip>
#include <QWidget>

#include <cstdio>  // fprintf
#ifdef _WIN32
#include <process.h>  // _exit
#else
#include <unistd.h>  // _exit
#endif

// Test mode (ZTORYC_ROUNDTRIP, see StoryboardPanel::refreshFromScene): armed as
// soon as the application exists — not by a Board or the model, which a
// workflow with no Board (Cutout, Character) creates late or never, after the
// first modal box has already stopped the load.
static void ztoryArmRoundtripWatchdog() {
  // Copies of real storyboards miss their panel drawings, and Tahoma stops the load with a
  // modal «file missing» box.  Nobody is there to press OK, so close it: only
  // the .ztoryc matters to the round trip.
  if (qEnvironmentVariableIsSet("ZTORYC_ROUNDTRIP") ||
      qEnvironmentVariableIsSet("ZTORYC_TEST_CLOSE_DIALOGS")) {
    QTimer *dismiss = new QTimer(qApp);
    dismiss->setInterval(50);
    // ZTORYC_DIALOG_HOLD_MS: leave each box up that long before closing it,
    // as a person reading it would — the windows behind it repaint meanwhile
    // (the palette crash of 2026-10-11 needed exactly that).
    static const int holdMs = qEnvironmentVariableIntValue("ZTORYC_DIALOG_HOLD_MS");
    QObject::connect(dismiss, &QTimer::timeout, qApp, []() {
      static QPointer<QWidget> seen;
      static QElapsedTimer since;
      if (qApp->property("ztoryKeepDialogs").toBool()) return;  // a test's own
      QWidget *active = QApplication::activeModalWidget();
      if (active && active != seen) { seen = active; since.start(); }
      if (active && holdMs > 0 && since.elapsed() < holdMs) return;
      if (QWidget *w = active) {
        QString text;
        for (QLabel *l : w->findChildren<QLabel *>())
          if (!l->text().isEmpty()) text += l->text().left(160) + " | ";
        fprintf(stderr, "[ZTORY] roundtrip: closing dialog '%s': %s\n",
                qPrintable(w->windowTitle()), qPrintable(text));
        if (QDialog *d = qobject_cast<QDialog *>(w)) d->reject();
        else w->close();
      }
    });
    dismiss->start();
  }
}
Q_COREAPP_STARTUP_FUNCTION(ztoryArmRoundtripWatchdog)

// ── «dissolveops» ────────────────────────────────────────────────────────────
// The drawings and the camera the film shows at every frame, read through the
// shots' true spans: it does not depend on how the film is cut into shots.
static QStringList filmFrames() {
  QStringList film;
  TXsheet *top   = TApp::instance()->getCurrentXsheet()->getXsheet();
  ZtoryModel *m  = ZtoryModel::instance();
  for (int i = 0; i < m->shotCount(); i++) {
    const int col = m->shot(i).xsheetColumn;
    int start = 0, length = 0;
    if (!ZtoryShotOps::shotTrueSpan(top, col, start, length)) continue;
    for (int r = start; r < start + length; r++) {
      const TXshCell cell = top->getCell(r, col);
      if (cell.isEmpty() || !cell.m_level->getChildLevel()) {
        film << "(empty)";
        continue;
      }
      TXsheet *sub  = cell.m_level->getChildLevel()->getXsheet();
      const int row = cell.getFrameId().getNumber() - 1;
      QStringList shown;
      for (int c = 0; c < sub->getColumnCount(); c++) {
        TXshColumn *column = sub->getColumn(c);
        if (!column || column->getSoundColumn() || column->getSoundTextColumn())
          continue;
        const TXshCell drawing = sub->getCell(row, c);
        if (drawing.isEmpty() || drawing.getFrameId().isStopFrame()) continue;
        TStageObject *obj = sub->getStageObject(TStageObjectId::ColumnId(c));
        TStageObject *parent = sub->getStageObject(obj->getParent());
        shown << QString("%1#%2@%3 o%4 p%5")
                     .arg(QString::fromStdWString(drawing.m_level->getName()))
                     .arg(drawing.getFrameId().getNumber())
                     .arg(obj->getParam(TStageObject::T_X, row), 0, 'f', 3)
                     .arg(column->getOpacityAt(row))
                     .arg(parent ? parent->getParam(TStageObject::T_Y, row) : 0, 0,
                          'f', 3);
      }
      TStageObject *cam = sub->getStageObject(TStageObjectId::CameraId(0));
      shown << QString("cam@%1").arg(cam->getParam(TStageObject::T_X, row), 0, 'f', 3);
      film << shown.join(' ');
    }
  }
  return film;
}

static void printDissolveState(const char *when, const QStringList &reference) {
  TXsheet *top  = TApp::instance()->getCurrentXsheet()->getXsheet();
  ZtoryModel *m = ZtoryModel::instance();
  const QStringList film = filmFrames();
  int different = 0, first = -1;
  for (int i = 0; i < std::max(film.size(), reference.size()); i++)
    if (film.value(i) != reference.value(i)) {
      if (first < 0) first = i;
      different++;
    }
  fprintf(stderr, "[ZTORY] dissolve: == %s: %d frames (%d), %d different\n", when,
          (int)film.size(), (int)reference.size(), different);
  if (first >= 0)
    fprintf(stderr, "[ZTORY] dissolve:    at %d: '%s' was '%s'\n", first,
            qPrintable(film.value(first)), qPrintable(reference.value(first)));
  for (int i = 0; i < m->shotCount(); i++) {
    const ShotData &sd = m->shot(i);
    int start = -1, length = -1, r0 = 0, r1 = -1;
    ZtoryShotOps::shotTrueSpan(top, sd.xsheetColumn, start, length);
    top->getColumn(sd.xsheetColumn)->getRange(r0, r1);
    TXsheet *sub = nullptr;
    for (int r = r0; r <= r1 && !sub; r++) {
      const TXshCell cell = top->getCell(r, sd.xsheetColumn);
      if (!cell.isEmpty() && cell.m_level->getChildLevel())
        sub = cell.m_level->getChildLevel()->getXsheet();
    }
    QStringList panels;
    for (const PanelData &pd : sd.panels)
      panels << QString("%1+%2 '%3'").arg(pd.startFrame).arg(pd.duration)
                    .arg(pd.dialog.simplified().left(24));
    fprintf(stderr,
            "[ZTORY] dissolve:    %s start=%d length=%d in=%d out=%d trans=%d | %s\n",
            qPrintable(sd.label()), start, length,
            sub ? ZtoryShotOps::xdInHeadOffset(sub) : -1,
            sub ? ZtoryShotOps::xdOutTailCount(sub) : -1, sd.transitionFrames,
            qPrintable(panels.join(" ; ")));
  }
}

static void runDissolveOpsTest(ZtoryModel *m) {
  QWidget *animatic = nullptr;
  for (QWidget *w : QApplication::allWidgets())
    if (w->inherits("ZtoryAnimaticPanel")) animatic = w;
  if (!animatic || m->shotCount() < 3) {
    fprintf(stderr, "[ZTORY] dissolve: no Animatic, or fewer than 3 shots\n");
    return;
  }
  auto settle = [m]() {  // the deferred refreshes, then the panels counted again
    QVector<int> cols;
    for (int i = 0; i < m->shotCount(); i++) cols << m->shot(i).xsheetColumn;
    emit m->panelRulesChanged(cols);
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < 400) qApp->processEvents(QEventLoop::AllEvents, 50);
  };
  auto unlock = [m]() { m->shotDocumentState().animaticVideoLocked = false; };
  auto span = [m](int shot, int &start, int &length) {
    ZtoryShotOps::shotTrueSpan(TApp::instance()->getCurrentXsheet()->getXsheet(),
                               m->shot(shot).xsheetColumn, start, length);
  };
  auto setDissolve = [&](int shot, int frames) {
    unlock();
    QMetaObject::invokeMethod(animatic, "onTransitionChanged",
                              Q_ARG(int, m->shot(shot).xsheetColumn),
                              Q_ARG(int, m->shot(shot + 1).xsheetColumn),
                              Q_ARG(int, frames));
    settle();
  };
  // Operation, a text typed afterwards as the shot's dialogue fields do (no
  // undo step), undo, redo, undo.
  auto roundTrip = [&](const QString &name, int typedShot, const QStringList &film) {
    settle();
    printDissolveState(qPrintable(name), film);
    ShotData &sd = m->shot(std::min(typedShot, m->shotCount() - 1));
    if (!sd.panels.empty()) {
      sd.panels.back().notes = "LATER NOTE";
      m->notifyShotEdited(&sd);
    }
    auto later = [m](const char *when) {
      QStringList where;
      for (int i = 0; i < m->shotCount(); i++)
        for (const PanelData &pd : m->shot(i).panels)
          if (pd.notes.contains("LATER NOTE"))
            where << QString("%1@%2").arg(m->shot(i).label()).arg(pd.startFrame);
      fprintf(stderr, "[ZTORY] dissolve:    later note %s: %s\n", when,
              where.isEmpty() ? "LOST" : qPrintable(where.join(' ')));
    };
    later("typed");
    TUndoManager::manager()->undo();
    settle();
    printDissolveState(qPrintable(name + ", undo"), film);
    later("undo");
    TUndoManager::manager()->redo();
    settle();
    printDissolveState(qPrintable(name + ", redo"), film);
    later("redo");
    TUndoManager::manager()->undo();
    settle();
    printDissolveState(qPrintable(name + ", undo again"), film);
    for (int i = 0; i < m->shotCount(); i++)
      for (PanelData &pd : m->shot(i).panels) pd.notes.remove("LATER NOTE");
  };
  auto razor = [&](int shot, int at, const QStringList &film) {
    unlock();
    int start = 0, length = 0;
    span(shot, start, length);
    QMetaObject::invokeMethod(animatic, "onRazorRequested",
                              Q_ARG(int, m->shot(shot).xsheetColumn),
                              Q_ARG(int, start + at));
    roundTrip(QString("razor shot %1 at %2").arg(shot).arg(at), shot + 1, film);
  };
  auto mergeNext = [&](int shot, const QStringList &film) {
    unlock();
    QMetaObject::invokeMethod(animatic, "onMergeWithNext",
                              Q_ARG(int, m->shot(shot).xsheetColumn));
    roundTrip(QString("merge shot %1 with next").arg(shot), shot, film);
  };

  // What the scene does not have: in the second and third shot a camera move, a
  // pegbar move and an opacity going past the cuts, and a locked column.
  for (int shot : {1, 2}) {
    TXsheet *top = TApp::instance()->getCurrentXsheet()->getXsheet();
    int r0 = 0, r1 = 0;
    top->getColumn(m->shot(shot).xsheetColumn)->getRange(r0, r1);
    TXsheet *sub = nullptr;
    for (int r = r0; r <= r1 && !sub; r++) {
      const TXshCell cell = top->getCell(r, m->shot(shot).xsheetColumn);
      if (!cell.isEmpty()) sub = cell.m_level->getChildLevel()->getXsheet();
    }
    int c = 0;
    while (c < sub->getColumnCount() &&
           (!sub->getColumn(c) || sub->getColumn(c)->isEmpty()))
      c++;
    TStageObject *cam = sub->getStageObject(TStageObjectId::CameraId(0));
    TStageObject *peg = sub->getStageObject(TStageObjectId::PegbarId(0));
    sub->getStageObject(TStageObjectId::ColumnId(c))
        ->setParent(TStageObjectId::PegbarId(0));
    cam->getParam(TStageObject::T_X)->setValue(0, 0);
    cam->getParam(TStageObject::T_X)->setValue(130, 3);
    peg->getParam(TStageObject::T_Y)->setValue(10, 0);
    peg->getParam(TStageObject::T_Y)->setValue(400, 5);
    sub->getColumn(c)->getOpacityCurve()->setValue(0, 1.0);
    sub->getColumn(c)->getOpacityCurve()->setValue(140, 0.2);
    sub->getColumn(c)->lock(true);
  }
  settle();
  printDissolveState("start", filmFrames());
  const QStringList plain = filmFrames();
  if (qEnvironmentVariableIsSet("ZTORYC_TEST_PLAIN")) {
    razor(1, 73, plain);
    razor(1, 90, plain);
    mergeNext(1, plain);
    return;
  }
  // The question about the copies, answered as a person would.
  QString answer;
  QTimer clicker;
  QObject::connect(&clicker, &QTimer::timeout, qApp, [&]() {
    auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
    if (!box) return;
    fprintf(stderr, "[ZTORY] dissolve:    asked '%s' -> %s\n",
            qPrintable(box->text()), qPrintable(answer));
    for (QAbstractButton *b : box->buttons())
      if (b->text().remove('&') == answer ||
          (answer == "Cancel" && b == box->button(QMessageBox::Cancel))) {
        b->click();
        return;
      }
  });
  // ZTORYC_TEST_ROLLCOPY: a roll that shortens a dissolve of the first shot,
  // while the second one is a shared copy. Cancel must change nothing.
  if (qEnvironmentVariableIsSet("ZTORYC_TEST_ROLLCOPY")) {
    TXsheet *top      = TApp::instance()->getCurrentXsheet()->getXsheet();
    ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
    setDissolve(0, 40);
    ZtoryShotOps::pasteSharedClip(
        ZtoryShotOps::makeShotClip(top, {m->shot(2).xsheetColumn},
                                   ZtoryShotOps::ClipKind::Copy),
        m->shot(2).xsheetColumn, top, scene);
    m->resequenceXsheet();
    settle();
    const QStringList film = filmFrames();
    auto state = [&](const char *when) {
      printDissolveState(when, film);
      fprintf(stderr, "[ZTORY] dissolve: == %s: shot 2 shares with %d\n", when,
              (int)ZtoryShotOps::sharedCopiesOf(
                  TApp::instance()->getCurrentXsheet()->getXsheet(),
                  m->shot(2).xsheetColumn).size());
    };
    auto roll = [&]() {  // the first shot down to 10 frames, dissolve in 20
      unlock();
      int start = 0, a = 0, b = 0;
      span(1, start, a);
      span(2, start, b);
      QMetaObject::invokeMethod(animatic, "onRollEdit",
                                Q_ARG(int, m->shot(1).xsheetColumn), Q_ARG(int, 10),
                                Q_ARG(int, m->shot(2).xsheetColumn),
                                Q_ARG(int, b + a - 10));
      settle();
    };
    state("before the roll");
    qApp->setProperty("ztoryKeepDialogs", true);
    clicker.start(100);
    answer = "Cancel";
    roll();
    state("roll cancelled");
    answer = "Clone and Fit";
    roll();
    state("roll, cloned");
    TUndoManager::manager()->undo();
    settle();
    state("roll undone");
    return;
  }
  // ZTORYC_TEST_COPYDISSOLVE: a shared copy of shot 0, pasted before shot 2,
  // then a dissolve on the copy only. Does the original change with it?
  if (qEnvironmentVariableIsSet("ZTORYC_TEST_COPYDISSOLVE")) {
    TXsheet *top      = TApp::instance()->getCurrentXsheet()->getXsheet();
    ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
    ZtoryShotOps::pasteSharedClip(
        ZtoryShotOps::makeShotClip(top, {m->shot(0).xsheetColumn},
                                   ZtoryShotOps::ClipKind::Copy),
        m->shot(2).xsheetColumn, top, scene);
    m->resequenceXsheet();
    settle();
    const QStringList copied = filmFrames();
    printDissolveState("shared copy of shot 0 as shot 2", copied);
    auto shared = [&](const char *when) {
      fprintf(stderr, "[ZTORY] dissolve:    %s: shot 0 shares its sub-scene with %d\n",
              when, (int)ZtoryShotOps::sharedCopiesOf(
                         TApp::instance()->getCurrentXsheet()->getXsheet(),
                         m->shot(0).xsheetColumn).size());
    };
    shared("before");
    qApp->setProperty("ztoryKeepDialogs", true);
    clicker.start(100);
    answer = "Cancel";
    setDissolve(1, 12);  // into the copy: cancelled
    printDissolveState("dissolve into the copy, cancelled", copied);
    shared("cancelled");
    answer = "Clone and Change Dissolve";
    setDissolve(1, 12);  // into the copy, which becomes a clone
    printDissolveState("dissolve into the copy, cloned", copied);
    shared("cloned");
    setDissolve(2, 8);   // out of the clone: no question any more
    printDissolveState("dissolve out of the clone", copied);
    TUndoManager::manager()->undo();
    TUndoManager::manager()->undo();
    settle();
    printDissolveState("both undone", copied);
    shared("undone");
    TUndoManager::manager()->redo();
    settle();
    printDissolveState("redo", copied);
    shared("redo");
    clicker.stop();
    qApp->setProperty("ztoryKeepDialogs", false);
    return;
  }
  setDissolve(0, 12);
  setDissolve(1, 8);
  printDissolveState("two dissolves", plain);
  const QStringList film = filmFrames();
  // ZTORYC_TEST_NEARCUT: cuts closer to a dissolve than half its length — the
  // new shot is shorter than the half the dissolve takes from it.
  if (qEnvironmentVariableIsSet("ZTORYC_TEST_NEARCUT")) {
    int start = 0, length = 0;
    span(1, start, length);
    razor(1, 1, film);           // 1 frame after the incoming 12 (half = 6)
    razor(1, 3, film);           // 3 frames
    razor(1, length - 1, film);  // 1 frame before the outgoing 8 (half = 4)
    razor(1, length - 2, film);  // 2 frames: exactly half
    return;
  }
  razor(1, 73, film);   // on a panel change
  razor(1, 90, film);   // inside a panel
  razor(1, 3, film);    // right after the incoming dissolve
  razor(0, 40, film);   // only a dissolve going out
  razor(2, 45, film);   // only one coming in
  mergeNext(0, film);
  mergeNext(1, film);
  mergeNext(2, film);
  {  // three at once: the middle one has a locked column
    ZtoryBoardSnap before = ztoryCaptureShotSnapshot();
    std::vector<TXshLevelP> removed = ZtoryShotOps::mergeShotColumns(
        {m->shot(0).xsheetColumn, m->shot(1).xsheetColumn,
         m->shot(2).xsheetColumn}, &before);
    m->resequenceXsheet();
    TUndoManager::manager()->add(new UndoBoardState(
        nullptr, "Merge", before, ztoryCaptureShotSnapshot(), removed));
    roundTrip("merge three shots", 0, film);
  }
  {  // a clone of the shot with both dissolves, at the end: the same frames
    TXsheet *top      = TApp::instance()->getCurrentXsheet()->getXsheet();
    ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
    int start = 0, length = 0;
    span(1, start, length);
    ZtoryBoardSnap before = ztoryCaptureShotSnapshot();
    ZtoryShotOps::pasteSharedClip(
        ZtoryShotOps::makeShotClip(top, {m->shot(1).xsheetColumn},
                                   ZtoryShotOps::ClipKind::Clone),
        m->shot(m->shotCount() - 1).xsheetColumn + 1, top, scene);
    m->resequenceXsheet();
    settle();
    printDissolveState("clone of shot 1 at the end", film + film.mid(start, length));
    UndoBoardState(nullptr, "Clone", before, ztoryCaptureShotSnapshot(), {}).undo();
    settle();
    printDissolveState("clone undone", film);
  }
  setDissolve(0, 4);  // shorter, then gone: the film is the first one again
  printDissolveState("first dissolve shorter", plain);
  setDissolve(0, 0);
  setDissolve(1, 0);
  printDissolveState("no dissolves", plain);
}

// «matchcontent»: two shots get a longer content with one more drawing, then
// «Match Shot to Its Content» on both, undo, redo, a trim, and the same from
// inside a shot. After each step the panels of every shot must add up to its
// length on the timeline (what the tracker and Kitsu read). Saves the scene.
static void runMatchContentTest(ZtoryModel *m) {
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  QWidget *animatic = nullptr;
  for (QWidget *w : QApplication::allWidgets())
    if (w->inherits("ZtoryAnimaticPanel")) animatic = w;
  auto settle = []() {
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < 600) QApplication::processEvents(QEventLoop::AllEvents, 50);
  };
  auto state = [&](const char *when, int expected = -1) {
    settle();
    TXsheet *top = scene->getChildStack()->getTopXsheet();
    int panels = 0;
    QStringList wrong;
    for (int i = 0; i < m->shotCount(); i++) {
      const ShotData &sd = m->shot(i);
      int start = 0, length = 0;
      ZtoryShotOps::shotTrueSpan(top, sd.xsheetColumn, start, length);
      panels += (int)sd.panels.size();
      if (sd.totalDuration() != length)
        wrong << QString("%1: timeline %2, panels %3")
                     .arg(sd.label()).arg(length).arg(sd.totalDuration());
    }
    QStringList boards;
    for (QWidget *w : QApplication::allWidgets()) {
      if (!w->inherits("StoryboardPanel")) continue;
      int shown = 0;
      for (QWidget *c : w->findChildren<QWidget *>())
        if (c->inherits("PanelWidget") && c->isVisibleTo(w)) shown++;
      boards << QString::number(shown);
    }
    fprintf(stderr, "[ZTORY] match: %-22s %s panels=%d boards=%s %s\n", when,
            wrong.isEmpty() && (expected < 0 || panels == expected) ? "OK   "
                                                                    : "WRONG",
            panels,
            qPrintable(boards.join(',')), qPrintable(wrong.join("; ")));
  };
  auto subOf = [&](int shot) {
    TXsheet *top = scene->getChildStack()->getTopXsheet();
    int r0 = 0, r1 = 0;
    top->getColumn(m->shot(shot).xsheetColumn)->getRange(r0, r1);
    return top->getCell(r0, m->shot(shot).xsheetColumn)
        .m_level->getChildLevel()->getXsheet();
  };
  // Expose a drawing of another shot on [from, from + rows): a new picture
  // whatever the shot holds, so it must open one more panel.
  auto expose = [&](int shot, int from, int rows) {
    TXsheet *sub = subOf(shot), *other = subOf((shot + 1) % m->shotCount());
    TXshCell drawing;
    for (int c = 0; c < other->getColumnCount() && drawing.isEmpty(); c++)
      if (other->getCell(0, c).getSimpleLevel()) drawing = other->getCell(0, c);
    for (int c = 0; c < sub->getColumnCount(); c++) {
      if (!sub->getColumn(c) || sub->getColumn(c)->isExcludedFromPanels()) continue;
      const TXshCell last = sub->getCell(m->shot(shot).totalDuration() - 1, c);
      if (!last.getSimpleLevel() || drawing.isEmpty() || last == drawing)
        continue;
      for (int r = from; r < from + rows; r++) sub->setCell(r, c, drawing);
      return true;
    }
    return false;
  };
  auto lengthen = [&](int shot, int rows) {
    return expose(shot, m->shot(shot).totalDuration(), rows);
  };
  auto match = [&](int shot) {
    QMetaObject::invokeMethod(animatic, "onMatchSubsceneDuration",
                              Q_ARG(int, m->shot(shot).xsheetColumn));
  };
  if (!animatic) {
    fprintf(stderr, "[ZTORY] match: no animatic panel in this workflow\n");
    return;
  }
  state("opened");
  std::vector<int> done;
  for (int i = 0; i < m->shotCount() && done.size() < 3; i++)
    if (lengthen(i, 27)) done.push_back(i);
  if (done.size() < 3) {
    fprintf(stderr, "[ZTORY] match: not enough shots with a drawing\n");
    return;
  }
  for (int i : done)
    fprintf(stderr, "[ZTORY] match: lengthened %s (panels %d)\n",
            qPrintable(m->shot(i).label()), (int)m->shot(i).panels.size());
  int count = 0;  // panels of the whole scene: each match adds one
  for (int i = 0; i < m->shotCount(); i++) count += (int)m->shot(i).panels.size();
  match(done[0]);
  state("match first", count + 1);
  match(done[1]);
  state("match second", count + 2);
  TUndoManager::manager()->undo();
  state("undo second", count + 1);
  TUndoManager::manager()->undo();
  state("undo first", count);
  TUndoManager::manager()->redo();
  state("redo first", count + 1);
  TUndoManager::manager()->redo();
  state("redo second", count + 2);
  QMetaObject::invokeMethod(animatic, "onShotDurationChanged",
                            Q_ARG(int, m->shot(done[0]).xsheetColumn),
                            Q_ARG(int, m->shot(done[0]).totalDuration() + 9));
  state("trim +10");
  TUndoManager::manager()->undo();
  state("undo trim");
  const int col = m->shot(done[2]).xsheetColumn;
  int start = 0, length = 0;
  ZtoryShotOps::shotTrueSpan(scene->getChildStack()->getTopXsheet(), col, start,
                             length);
  TApp::instance()->getCurrentColumn()->setColumnIndex(col);
  TApp::instance()->getCurrentFrame()->setFrame(start);
  ztoryOpenSubXsheet();
  settle();
  fprintf(stderr, "[ZTORY] match: inside a shot, depth %d\n",
          scene->getChildStack()->getAncestorCount());
  match(done[2]);
  state("match from inside", count + 3);
  ztoryCloseSubXsheet(1);
  state("back out", count + 3);
  // Same length, other drawings: a gap in the middle of the added drawing, so
  // the match changes no duration and still two more panels are due.
  {
    const int end = m->shot(done[1]).totalDuration();
    TXsheet *sub  = subOf(done[1]);
    for (int c = 0; c < sub->getColumnCount(); c++)
      if (sub->getCell(end - 1, c).getSimpleLevel() &&
          !sub->getColumn(c)->isExcludedFromPanels())
        for (int r = end - 16; r < end - 12; r++)
          sub->setCell(r, c, TXshCell());
    match(done[1]);
    state("match, same length", count + 5);
  }
  // A shot with nothing drawn yet: its only panel follows a trim.
  {
    const int last = m->shotCount() - 1;
    TXsheet *sub   = subOf(last);
    for (int c = 0; c < sub->getColumnCount(); c++)
      if (sub->getColumn(c)) sub->clearCells(0, c, sub->getFrameCount() + 1);
    const int was = (int)m->shot(last).panels.size();
    QMetaObject::invokeMethod(animatic, "onShotDurationChanged",
                              Q_ARG(int, m->shot(last).xsheetColumn),
                              Q_ARG(int, m->shot(last).totalDuration() + 9));
    state("empty shot, trim +10", count + 5 - was + 1);
    QMetaObject::invokeMethod(animatic, "onShotDurationChanged",
                              Q_ARG(int, m->shot(last).xsheetColumn),
                              Q_ARG(int, m->shot(last).totalDuration() + 9));
    state("empty shot, again", count + 5 - was + 1);
  }
  fprintf(stderr, "[ZTORY] match: %s\n", IoCmd::saveAll() ? "saved" : "NOT SAVED");
}

// «exportselected:<folder>»: «One clip per shot» with «Only the selected
// shots» on the first and the third shot, through the real dialog. The clips
// in the folder are the script's to check.
// With onlySelected false: the second and the third shot by the from/to range.
static void runExportSelectedTest(ZtoryModel *m, const QString &folder,
                                  bool onlySelected) {
  StoryboardPanel *board = nullptr;
  for (QWidget *w : QApplication::allWidgets())
    if (auto *b = qobject_cast<StoryboardPanel *>(w))
      if (!board || b->isVisible()) board = b;
  if (!board || m->shotCount() < 3) {
    fprintf(stderr, "[ZTORY] exportselected: no Board or too few shots\n");
    return;
  }
  m->setSharedSelection({});
  QTimer::singleShot(1500, qApp, [m, folder, onlySelected]() {
    for (QWidget *found : QApplication::allWidgets()) {
      auto *check = qobject_cast<QCheckBox *>(found);
      if (!check || check->objectName() != "exportSelectedShots") continue;
      QWidget *w   = check->window();  // the export dialog
      auto *dialog = qobject_cast<QDialog *>(w);
      if (!dialog) continue;
      auto *each   = w->findChild<QRadioButton *>("exportOneClipPerShot");
      auto *edit   = w->findChild<QLineEdit *>("exportFolder");
      auto *ok     = w->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok);
      auto say = [&](const char *when) {
        QStringList on;
        for (QCheckBox *c : w->findChildren<QCheckBox *>())
          if (c->isEnabled() && c->isVisible()) on << c->text().left(28);
        fprintf(stderr, "[ZTORY] exportselected: %s: «%s» enabled=%d export=%d | %s\n",
                when, qPrintable(check->text()), check->isEnabled(),
                ok->isEnabled(), qPrintable(on.join(" / ")));
      };
      say("opened");
      each->setChecked(true);
      say("one clip per shot");
      check->setChecked(true);
      say("nothing selected");
      m->setSharedSelection({m->shot(0).xsheetColumn, m->shot(2).xsheetColumn});
      QElapsedTimer t;
      t.start();
      while (t.elapsed() < 800) QApplication::processEvents(QEventLoop::AllEvents, 50);
      say("two selected");
      if (!onlySelected) {
        check->setChecked(false);
        const QList<QComboBox *> range = w->findChildren<QComboBox *>();
        if (range.size() >= 2) {
          range[0]->setCurrentIndex(1);
          range[1]->setCurrentIndex(2);
        }
        say("range instead");
      }
      edit->setText(folder);
      QMetaObject::invokeMethod(edit, "editingFinished");
      dialog->accept();
      return;
    }
    fprintf(stderr, "[ZTORY] exportselected: dialog not found\n");
  });
  // ZTORYC_TEST_EXT: the output format, e.g. mp4 (the dialog reads it there).
  const QString ext = qEnvironmentVariable("ZTORYC_TEST_EXT");
  if (!ext.isEmpty()) {
    TOutputProperties *prop = TApp::instance()->getCurrentScene()->getScene()
                                  ->getProperties()->getOutputProperties();
    prop->setPath(prop->getPath().withType(ext.toStdString()));
  }
  board->exportAnimaticCmd();
  fprintf(stderr, "[ZTORY] exportselected: done, frames %d and %d\n",
          m->shot(0).totalDuration(), m->shot(2).totalDuration());
}

// «layoutmatte:<folder>»: an auto-matte on the first vector or Toonz Raster column of
// the storyboard (a raster one can have opaque paper, which hides the matte), then Export Layout through its dialog, merged and separate. The script
// compares the pictures: the two separate ones, composed, are the merged one.
static void runLayoutMatteTest(ZtoryModel *m, const QString &folder) {
  StoryboardPanel *board = nullptr;
  for (QWidget *w : QApplication::allWidgets())
    if (auto *b = qobject_cast<StoryboardPanel *>(w))
      if (!board || b->isVisible()) board = b;
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  if (!board) return;
  QString matte;
  int shot = -1;
  for (int si = 0; matte.isEmpty() && si < m->shotCount(); si++) {
    TXsheet *sub = ZtoryShotOps::columnSubXsheet(
        scene->getChildStack()->getTopXsheet(), m->shot(si).xsheetColumn);
    for (int c = 0; sub && matte.isEmpty() && c < sub->getColumnCount(); c++) {
      TXshColumn *column = sub->getColumn(c);
      int r0 = 0, r1 = -1;
      if (!column || !column->isPreviewVisible() || !sub->getCellRange(c, r0, r1))
        continue;
      TXshSimpleLevel *sl = sub->getCell(r0, c).getSimpleLevel();
      if (!sl || (sl->getType() != PLI_XSHLEVEL && sl->getType() != TZP_XSHLEVEL))
        continue;
      matte = ZtoryAutoMatte::generateForTest(sub, c, 10);
      shot  = si;
    }
  }
  fprintf(stderr, "[ZTORY] layoutmatte: matte '%s' in shot %d\n",
          qPrintable(matte), shot);
  if (matte.isEmpty()) return;
  // The dialog remembers its settings: they are the user's, put back below.
  QSettings st;
  QMap<QString, QVariant> kept;
  for (const char *k : {"Dir", "Layers", "Psd", "Clip", "Models", "MergeMattes"}) {
    const QString key = QString("Ztoryc/LayoutExport%1").arg(k);
    kept[key]         = st.contains(key) ? st.value(key) : QVariant();
  }
  qApp->setProperty("ztoryKeepDialogs", true);
  for (bool merge : {true, false}) {
    const QString out = folder + (merge ? "/merged" : "/separate");
    QTimer drive;
    QObject::connect(&drive, &QTimer::timeout, qApp, [out, merge, shot]() {
      QWidget *w = QApplication::activeModalWidget();
      if (auto *box = qobject_cast<QMessageBox *>(w)) {
        fprintf(stderr, "[ZTORY] layoutmatte: %s\n", qPrintable(box->text()));
        box->accept();
        return;
      }
      auto *check = w ? w->findChild<QCheckBox *>("layoutMergeMattes") : nullptr;
      if (!check) return;
      for (QCheckBox *c : w->findChildren<QCheckBox *>()) c->setChecked(false);
      w->findChildren<QCheckBox *>().first()->setChecked(true);  // sequences
      check->setChecked(merge);
      w->findChildren<QLineEdit *>().first()->setText(out);
      const QList<QComboBox *> combos = w->findChildren<QComboBox *>();
      combos[0]->setCurrentIndex(shot);
      combos[1]->setCurrentIndex(shot);
      combos[2]->setCurrentIndex(2);  // PSD: columns as layers
      static_cast<QDialog *>(w)->accept();
    });
    drive.start(200);
    board->onExportLayout();
  }
  qApp->setProperty("ztoryKeepDialogs", false);
  for (auto it = kept.begin(); it != kept.end(); ++it)
    if (it.value().isValid()) st.setValue(it.key(), it.value());
    else st.remove(it.key());
  st.sync();
}

// «paneltrim»: every panel edge squeezed with the mouse until one frame is
// left, in both modes (ripple, roll), then caught again and pulled back, at
// several zooms.  ZTORYC_TEST_OUT: folder for the pictures of the timeline.
// ZTORYC_TEST_PPS: «max panels per second» while the test runs.
static void runPanelTrimTest(ZtoryModel *m) {
  ZtoryAnimaticTrack *track = nullptr;
  for (QWidget *w : QApplication::allWidgets())
    if (!track && w->isVisible()) track = qobject_cast<ZtoryAnimaticTrack *>(w);
  if (!track) {
    fprintf(stderr, "[ZTORY] paneltrim: WRONG no timeline\n");
    return;
  }
  auto settle = [](int ms) {
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < ms) QApplication::processEvents(QEventLoop::AllEvents, 50);
  };
  const QVariant ppsWas = QSettings().value("Ztoryc/MaxPanelsPerSecond");
  const QString out     = qEnvironmentVariable("ZTORYC_TEST_OUT");
  if (qEnvironmentVariableIsSet("ZTORYC_TEST_PPS")) {
    QSettings().setValue("Ztoryc/MaxPanelsPerSecond",
                         qEnvironmentVariableIntValue("ZTORYC_TEST_PPS"));
    QVector<int> cols;
    for (int i = 0; i < m->shotCount(); i++) cols << m->shot(i).xsheetColumn;
    emit m->panelRulesChanged(cols);
    settle(1500);
  }
  // Durations and texts of a shot, as the Board has them.
  auto state = [&](int s) {
    QStringList l;
    for (const PanelData &p : m->shot(s).panels)
      l << QString("%1|%2|%3|%4").arg(p.duration).arg(p.dialog, p.action, p.notes);
    return l;
  };
  auto durs = [&](int s) {
    QStringList l;
    for (const PanelData &p : m->shot(s).panels) l << QString::number(p.duration);
    return l.join('+');
  };
  auto blockOf = [&](int s) {
    for (const auto &b : track->blocks())
      if (b.col == m->shot(s).xsheetColumn) return b;
    return ZtoryAnimaticTrack::ShotBlock();
  };
  auto mouse = [&](QEvent::Type type, int x) {
    const QPoint at(x, track->height() / 2);
    QMouseEvent e(type, at, track->mapToGlobal(at),
                  type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton,
                  type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton,
                  Qt::NoModifier);
    QApplication::sendEvent(track, &e);
  };
  // The mouse x (label column included) of an edge.
  const int label = ZtoryAnimaticTrack::labelWidth();
  auto drag = [&](int s, int span, double ppf, int nudge, int frames) {
    track->setPixelsPerFrame(ppf);
    const auto b     = blockOf(s);
    const auto spans = track->panelSpans(b);
    if (span >= (int)spans.size()) return;
    const int x =
        label + (int)((b.startFrameInMain + spans[span].start) * ppf) + nudge;
    mouse(QEvent::MouseButtonPress, x);
    const int dx = (int)std::lround(frames * ppf);
    mouse(QEvent::MouseMove, x + dx / 2);
    mouse(QEvent::MouseMove, x + dx);
    mouse(QEvent::MouseButtonRelease, x + dx);
    settle(60);
  };
  auto picture = [&](int s, double ppf, const QString &name) {
    if (out.isEmpty()) return;
    track->setPixelsPerFrame(ppf);
    const auto b = blockOf(s);
    const QRect r(label + (int)(b.startFrameInMain * ppf) - 10, 0,
                  (int)((b.f1 - b.f0 + 1) * ppf) + 20, track->height());
    QImage img(r.size(), QImage::Format_ARGB32);
    img.fill(Qt::black);
    track->render(&img, QPoint(), QRegion(r));
    img.save(QString("%1/%2_%3.png").arg(out, name).arg(ppf));
  };
  track->setSnapEnabled(false);
  int cases = 0, wrong = 0;
  // ZTORYC_TEST_SHORT=<shot>:<frames>: that shot trimmed as a whole, below half
  // of its dissolve, then undone: the panels and texts must all come back.
  const QString shorter = qEnvironmentVariable("ZTORYC_TEST_SHORT");
  for (int s = 0; s < m->shotCount() && !shorter.isEmpty(); s++) {
    if (m->shot(s).label() != shorter.section(':', 0, 0)) continue;
    const QStringList was = state(s);
    const int undoWas     = TUndoManager::manager()->getCurrentHistoryIndex();
    emit track->shotDurationChanged(m->shot(s).xsheetColumn,
                                    shorter.section(':', 1, 1).toInt() - 1);
    settle(500);
    const QStringList cut = state(s);
    while (TUndoManager::manager()->getCurrentHistoryIndex() > undoWas &&
           TUndoManager::manager()->undo())
      settle(300);
    // Redo and undo once more: the same result.
    while (TUndoManager::manager()->redo()) settle(300);
    const bool again = state(s) == cut;
    while (TUndoManager::manager()->getCurrentHistoryIndex() > undoWas &&
           TUndoManager::manager()->undo())
      settle(300);
    if (!again) fprintf(stderr, "[ZTORY] paneltrim: WRONG redo\n");
    fprintf(stderr, "[ZTORY] paneltrim: %s shot %s: %s -> %s -> undo %s\n",
            state(s) == was ? "ok   " : "WRONG", qPrintable(shorter),
            qPrintable(was.join(" / ")), qPrintable(cut.join(" / ")),
            qPrintable(state(s).join(" / ")));
    fflush(stderr);
  }
  // ZTORYC_TEST_SHOTS: only these labels, separated by commas.
  const QStringList only = qEnvironmentVariable("ZTORYC_TEST_SHOTS")
                               .split(',', Qt::SkipEmptyParts);
  for (int s = 0; s < m->shotCount(); s++) {
    const int count = (int)m->shot(s).panels.size();
    if (count < 2) continue;
    if (!only.isEmpty() && !only.contains(m->shot(s).label())) continue;
    if (!ZtoryShotOps::sharedCopiesOf(
             TApp::instance()->getCurrentXsheet()->getXsheet(),
             m->shot(s).xsheetColumn).empty())
      continue;
    for (int p = 0; p + 1 < std::min(count, 6); p++)
      for (int roll = 0; roll < 2; roll++)
        for (double ppf : {1.0, 3.0}) {
          const QStringList was = state(s);
          const QString dursWas = durs(s);
          const int dur         = m->shot(s).panels[p].duration;
          const int least = ZtoryPanelExclude::minPanelFrames(
              m->shot(s).xsheetColumn, m->shot(s).panels[p].startFrame, !roll);
          if (dur <= least) continue;
          // The next edge is just as near to the mouse: nothing to judge.
          if (m->shot(s).panels[p + 1].duration * ppf < 4) continue;
          cases++;
          QStringList bad;
          track->setTool(roll ? ZtoryAnimaticTrack::TrimTool
                              : ZtoryAnimaticTrack::SelectTool);
          const int undoWas = TUndoManager::manager()->getCurrentHistoryIndex();
          drag(s, p + 1, 8.0, 0, -dur - 20);
          const QStringList thin = state(s);
          const QString dursThin = durs(s);
          if (thin.size() != was.size())
            bad << "PANELS " + QString::number(thin.size());
          else if (m->shot(s).panels[p].duration != least)
            bad << QString("not %1 frames").arg(least);
          for (int i = 0; i < std::min(thin.size(), was.size()); i++)
            if (thin[i].section('|', 1) != was[i].section('|', 1)) {
              bad << "TEXTS";
              break;
            }
          if (ppf == 1.0)
            for (double z : {0.5, 1.0, 2.0, 3.0, 8.0})
              picture(s, z, QString("%1_p%2_%3").arg(m->shot(s).label()).arg(p + 1)
                                .arg(roll ? "roll" : "ripple"));
          // Caught again from the right of its end, as one does by eye.
          drag(s, p + 1, ppf, 2, dur - least);
          if (state(s) != was) bad << "not pulled back: " + durs(s);
          while (TUndoManager::manager()->getCurrentHistoryIndex() > undoWas &&
                 TUndoManager::manager()->undo())
            settle(60);
          if (state(s) != was) bad << "undo: " + durs(s);
          if (!bad.isEmpty()) wrong++;
          fprintf(stderr, "[ZTORY] paneltrim: %s %s p%d %s zoom %g: %s -> %s %s\n",
                  bad.isEmpty() ? "ok   " : "WRONG", qPrintable(m->shot(s).label()),
                  p + 1, roll ? "roll" : "ripple", ppf,
                  qPrintable(dursWas.left(60)), qPrintable(dursThin.left(60)),
                  qPrintable(bad.join(", ")));
          fflush(stderr);
        }
  }
  if (ppsWas.isValid())
    QSettings().setValue("Ztoryc/MaxPanelsPerSecond", ppsWas);
  else
    QSettings().remove("Ztoryc/MaxPanelsPerSecond");
  QSettings().sync();
  fprintf(stderr, "[ZTORY] paneltrim: %d cases, %d wrong\n", cases, wrong);
}

// «panelduration»: the Board's D: field, through the field itself. A panel in
// the middle, the first and the last one, longer and shorter, undo and redo;
// then a shot with a dissolve and one with Copies. After each change only that
// panel and its shot have another length, the rows after it are the same ones
// moved by as much, texts stay with their panel, audio follows.
static void runPanelDurationTest(ZtoryModel *m) {
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  ZtoryAnimaticPanel *animatic = nullptr;
  StoryboardPanel *board       = nullptr;
  for (QWidget *w : QApplication::allWidgets()) {
    if (!animatic) animatic = qobject_cast<ZtoryAnimaticPanel *>(w);
    if (!board) board = qobject_cast<StoryboardPanel *>(w);
  }
  if (!animatic || !board) {
    fprintf(stderr, "[ZTORY] paneldur: WRONG no board or animatic\n");
    return;
  }
  auto settle = [](int ms) {
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < ms) QApplication::processEvents(QEventLoop::AllEvents, 50);
  };
  auto top   = [&]() { return scene->getChildStack()->getTopXsheet(); };
  auto subOf = [&](int shot) {
    return ZtoryShotOps::columnSubXsheet(top(), m->shot(shot).xsheetColumn);
  };
  // What is seen on one row, and every key of the sub-scene.
  auto row = [&](TXsheet *x, int r) {
    QStringList out;
    for (int c = 0; c < x->getColumnCount(); c++) {
      if (!x->getColumn(c) || ZtoryShotOps::isDissolveNote(x, c)) continue;
      const TXshCell cell = x->getCell(r, c);
      out << (cell.isEmpty() || cell.getFrameId().isStopFrame()
                  ? QString("-")
                  : QString("%1:%2")
                        .arg((quintptr)cell.m_level.getPointer(), 0, 16)
                        .arg(QString::fromStdString(
                            cell.getFrameId().expand())));
    }
    return out.join(' ');
  };
  auto keys = [&](TXsheet *x) {
    QStringList out;
    TStageObjectTree *tree = x->getStageObjectTree();
    for (int i = 0; i < tree->getStageObjectCount(); i++)
      for (int c = 0; c < TStageObject::T_ChannelCount; c++) {
        TDoubleParam *p = tree->getStageObject(i)->getParam((TStageObject::Channel)c);
        for (int k = 0; p && k < p->getKeyframeCount(); k++)
          out << QString("%1/%2@%3=%4t%5")
                     .arg(QString::fromStdString(
                         tree->getStageObject(i)->getId().toString()))
                     .arg(c)
                     .arg(p->getKeyframe(k).m_frame)
                     .arg(p->getKeyframe(k).m_value)
                     .arg((int)p->getKeyframe(k).m_type);
      }
    out.sort();
    return out;
  };
  auto keyList = [&](TXsheet *x) {
    std::vector<std::pair<int, QString>> out;
    for (const QString &k : keys(x)) {
      const int at = k.indexOf('@'), eq = k.indexOf('=');
      out.push_back({(int)k.mid(at + 1, eq - at - 1).toDouble(),
                     k.left(at) + k.mid(eq)});
    }
    return out;
  };
  auto audioStarts = [&]() {
    std::vector<int> out;
    for (int c = 0; c < top()->getColumnCount(); c++)
      if (TXshColumn *col = top()->getColumn(c))
        if (TXshSoundColumn *sc = col->getSoundColumn())
          for (int i = 0; i < sc->getColumnLevelCount(); i++)
            out.push_back(sc->getColumnLevel(i)->getVisibleStartFrame());
    return out;
  };
  auto texts = [&](int shot) {
    QStringList t;
    for (const PanelData &p : m->shot(shot).panels) t << p.action;
    return t;
  };
  auto durs = [&](int shot) {
    std::vector<int> d;
    for (const PanelData &p : m->shot(shot).panels) d.push_back(p.duration);
    return d;
  };
  auto str = [](const std::vector<int> &v) {
    QStringList l;
    for (int x : v) l << QString::number(x);
    return l.join('+');
  };
  // Everything an undo must put back.
  auto print = [&]() {
    QStringList out;
    for (int i = 0; i < m->shotCount(); i++) {
      int start = 0, net = 0;
      ZtoryShotOps::shotTrueSpan(top(), m->shot(i).xsheetColumn, start, net);
      out << QString("%1 %2 %3 %4").arg(i).arg(start).arg(net).arg(str(durs(i)))
          << texts(i);
      TXsheet *x = subOf(i);
      for (int r = 0; r < x->getFrameCount(); r++) out << row(x, r);
      out << keys(x);
    }
    for (int c = 0; c < top()->getColumnCount(); c++)
      if (TXshColumn *col = top()->getColumn(c))
        if (TXshSoundColumn *sc = col->getSoundColumn())
          for (int i = 0; i < sc->getColumnLevelCount(); i++)
            out << QString("audio %1").arg(sc->getColumnLevel(i)->getVisibleStartFrame());
    return out;
  };
  // The newest one: the cards a rebuild retired wait for the event loop.
  auto card = [&](int shot, int panel) {
    PanelWidget *found = nullptr;
    for (PanelWidget *pw : board->findChildren<PanelWidget *>())
      if (pw->shotIndex() == shot && pw->panelIndex() == panel) found = pw;
    return found;
  };
  auto type = [&](int shot, int panel, int frames) {
    if (PanelWidget *pw = card(shot, panel)) {
      pw->findChild<QSpinBox *>("panelDuration")->setValue(frames);
      QElapsedTimer t;  // the field waits a moment for more clicks
      t.start();
      while (durs(shot)[panel] != frames && t.elapsed() < 5000) settle(50);
      settle(150);
      return;
    }
    fprintf(stderr, "[ZTORY] paneldur: no card for shot %d panel %d\n", shot, panel);
  };
  auto change = [&](const char *what, int shot, int panel, int delta) {
    const QStringList before = print();
    const std::vector<int> was = durs(shot);
    const QStringList t = texts(shot);
    TXsheet *x     = subOf(shot);
    const auto keysWere  = keyList(x);
    const auto audioWas  = audioStarts();
    int shotStart = 0, shotNet = 0;
    ZtoryShotOps::shotTrueSpan(top(), m->shot(shot).xsheetColumn, shotStart, shotNet);
    const int head = ZtoryShotOps::xdInHeadOffset(x);
    int end = head;
    for (int i = 0; i <= panel; i++) end += was[i];
    QStringList rows, want;
    const int count = x->getFrameCount();
    for (int r = 0; r < count; r++) rows << row(x, r);
    for (int r = 0; r < end + std::min(delta, 0); r++) want << rows.value(r);
    for (int i = 0; i < delta; i++) want << rows.value(end - 1);
    for (int r = end; r < count; r++) want << rows[r];
    type(shot, panel, was[panel] + delta);
    x = subOf(shot);
    QStringList got, wrong;
    for (int r = 0; r < want.size(); r++) got << row(x, r);
    std::vector<int> expected = was;
    expected[panel] += delta;
    if (durs(shot) != expected) wrong << "lengths";
    if (got != want) wrong << "drawings";
    if (texts(shot) != t) wrong << "texts";
    // The keys after the panel: the same ones, moved. Before its end: untouched.
    const auto keysAre = keyList(x);
    auto part = [](const std::vector<std::pair<int, QString>> &all, int from,
                   int to, int shift) {
      QStringList l;
      for (const auto &k : all)
        if (k.first >= from && k.first < to)
          l << QString("%1 %2").arg(k.first + shift).arg(k.second);
      l.sort();
      return l;
    };
    if (part(keysWere, end, INT_MAX, delta) != part(keysAre, end + delta, INT_MAX, 0))
      wrong << "keys after";
    const int kept = end - 1 + std::min(delta, 0);
    if (part(keysWere, INT_MIN, kept, 0) != part(keysAre, INT_MIN, kept, 0))
      wrong << "keys before";
    const auto audioIs = audioStarts();
    // Not one by one: a segment across two shots is cut where they part.
    for (int a : audioWas)
      if (a >= shotStart + shotNet &&
          std::find(audioIs.begin(), audioIs.end(), a + delta) == audioIs.end() &&
          (ZtoryShotOps::sharedCopiesOf(top(), m->shot(shot).xsheetColumn).empty() ||
           std::find(audioIs.begin(), audioIs.end(), a + 2 * delta) ==
               audioIs.end()))
        wrong << QString("audio at %1").arg(a);
    int start = 0, net = 0, sum = 0;
    ZtoryShotOps::shotTrueSpan(top(), m->shot(shot).xsheetColumn, start, net);
    for (int d : expected) sum += d;
    if (net != sum) wrong << QString("shot is %1").arg(net);
    if (!wrong.isEmpty())
      for (const auto *list : {&keysWere, &keysAre}) {
        QStringList l;
        for (const auto &k : *list)
          if (k.first >= end - 8) l << QString("%1@%2").arg(k.second).arg(k.first);
        fprintf(stderr, "[ZTORY] paneldur:   end %d keys %s\n", end,
                qPrintable(l.join(' ').left(400)));
      }
    const QStringList after = print();
    TUndoManager::manager()->undo();
    settle(150);
    const QStringList undone = print();
    for (int i = 0; i < std::max(undone.size(), before.size()); i++)
      if (undone.value(i) != before.value(i)) {
        fprintf(stderr, "[ZTORY] paneldur:   undo: %s | was %s\n",
                qPrintable(undone.value(i).left(200)),
                qPrintable(before.value(i).left(200)));
        break;
      }
    if (undone != before) {
      wrong << "undo";
      for (int i = 0; i < m->shotCount(); i++)
        if (i == shot || m->shot(i).xsheetColumn == m->shot(shot).xsheetColumn + 1)
          fprintf(stderr, "[ZTORY] paneldur:   shot %d uuid %s: %s\n", i,
                  qPrintable(m->shot(i).uuid), qPrintable(texts(i).join(" | ").left(300)));
    }
    TUndoManager::manager()->redo();
    settle(150);
    if (print() != after) wrong << "redo";
    fprintf(stderr, "[ZTORY] paneldur: %s %-12s %s p%d %+d: %s -> %s  %s\n",
            wrong.isEmpty() ? "OK   " : "WRONG", what,
            qPrintable(m->shot(shot).label()), panel + 1, delta,
            qPrintable(str(was)), qPrintable(str(durs(shot))),
            qPrintable(wrong.join(", ")));
  };
  settle(1500);
  int tried = 0, multi = -1;
  // Only the shared-copies case, repeated: it fails now and then.
  const bool onlyCopies = qEnvironmentVariableIsSet("ZTORYC_PANELDUR_COPIES");
  // Shots with three panels if there are any, else with two.
  int enough = 2;
  for (int i = 0; i < m->shotCount(); i++)
    if (m->shot(i).panels.size() >= 3) enough = 3;
  for (int i = 0; i < m->shotCount(); i++) {
    const int n = (int)m->shot(i).panels.size();
    for (int p = 0; p < n; p++)
      if (m->shot(i).panels[p].action.isEmpty())
        m->shot(i).panels[p].action = QString("s%1p%2").arg(i).arg(p);
    if (n < enough || n > 8 || tried == (enough == 3 ? 1 : 3)) continue;
    if (multi < 0) multi = i;
    tried++;
    if (onlyCopies) continue;
    const std::vector<int> d = durs(i);
    fprintf(stderr, "[ZTORY] paneldur: keys %d, audio segments %d\n",
            (int)keys(subOf(i)).size(), (int)audioStarts().size());
    change("middle", i, 1, 7);
    change("middle", i, 1, -std::min(5, durs(i)[1] - 1));
    change("first", i, 0, 4);
    if (d[0] > 1) change("first", i, 0, -std::min(6, durs(i)[0] - 1));
    change("last", i, n - 1, 9);
    change("last", i, n - 1, -std::min(12, durs(i)[n - 1] - 1));
    change("to 1 frame", i, 1, 1 - durs(i)[1]);
  }
  if (multi < 0) {
    fprintf(stderr, "[ZTORY] paneldur: WRONG no shot with two panels\n");
    return;
  }
  // The panel edges in the timeline, with the mouse: the normal tool ripples
  // (like D:), the Trim tool rolls (the cut moves, the shot keeps its length).
  if (!onlyCopies) {
    ZtoryAnimaticTrack track;
    QObject::connect(&track, &ZtoryAnimaticTrack::panelDurationChanged, animatic,
                     [animatic](int col, int panel, int frames) {
                       animatic->changePanelDuration(col, panel, frames);
                     });
    QObject::connect(&track, &ZtoryAnimaticTrack::panelCutRolled, animatic,
                     [animatic](int col, int panel, int delta) {
                       animatic->rollPanelCut(col, panel, delta);
                     });
    const double ppf = 4.0;
    track.setPixelsPerFrame(ppf);
    track.resize(8000, 80);
    track.show();
    auto drag = [&](int shot, int span, int frames, bool roll) {
      track.refreshFromScene();
      track.setTool(roll ? ZtoryAnimaticTrack::TrimTool
                         : ZtoryAnimaticTrack::SelectTool);
      for (const auto &b : track.blocks()) {
        if (b.col != m->shot(shot).xsheetColumn) continue;
        const auto spans = track.panelSpans(b);
        const int x = 80 + (int)((b.startFrameInMain + spans[span].start) * ppf);
        auto send = [&](QEvent::Type t, int px, Qt::MouseButtons buttons) {
          QMouseEvent ev(t, QPointF(px, 30), Qt::LeftButton, buttons,
                         Qt::NoModifier);
          QApplication::sendEvent(&track, &ev);
        };
        send(QEvent::MouseButtonPress, x, Qt::LeftButton);
        send(QEvent::MouseMove, x + (int)(frames * ppf / 2), Qt::LeftButton);
        send(QEvent::MouseMove, x + (int)(frames * ppf), Qt::LeftButton);
        send(QEvent::MouseButtonRelease, x + (int)(frames * ppf), Qt::NoButton);
        settle(300);
        return;
      }
    };
    auto rolled = [&](const char *what, int shot, int span, int delta) {
      const QStringList before = print();
      const std::vector<int> was = durs(shot);
      // Each side keeps a frame: the app refuses more, and so would the check.
      delta = std::max(1 - was[span - 1], std::min(delta, was[span] - 1));
      if (delta == 0) return;
      const QStringList t = texts(shot);
      TXsheet *x = subOf(shot);
      const int head = ZtoryShotOps::xdInHeadOffset(x);
      int cut = head;
      for (int i = 0; i < span; i++) cut += was[i];
      QStringList rows;
      for (int r = 0; r < x->getFrameCount(); r++) rows << row(x, r);
      QStringList want = rows;
      for (int r = std::min(cut, cut + delta); r < std::max(cut, cut + delta); r++)
        want[r] = delta > 0 ? rows[cut - 1] : rows[cut];
      int start = 0, net0 = 0, net1 = 0;
      ZtoryShotOps::shotTrueSpan(top(), m->shot(shot).xsheetColumn, start, net0);
      drag(shot, span, delta, true);
      x = subOf(shot);
      QStringList got, wrong;
      for (int r = 0; r < want.size(); r++) got << row(x, r);
      std::vector<int> expected = was;
      expected[span - 1] += delta;
      expected[span] -= delta;
      ZtoryShotOps::shotTrueSpan(top(), m->shot(shot).xsheetColumn, start, net1);
      if (durs(shot) != expected) wrong << "lengths";
      if (got != want) {
        wrong << "drawings";
        for (int r = 0; r < want.size(); r++)
          if (got[r] != want[r]) {
            fprintf(stderr, "[ZTORY] paneldur:   row %d: %s | want %s\n", r,
                    qPrintable(got[r].left(120)), qPrintable(want[r].left(120)));
            break;
          }
      }
      if (texts(shot) != t) wrong << "texts";
      if (net1 != net0) wrong << "shot length";
      const QStringList after = print();
      TUndoManager::manager()->undo();
      settle(150);
      if (print() != before) wrong << "undo";
      TUndoManager::manager()->redo();
      settle(150);
      if (print() != after) wrong << "redo";
      fprintf(stderr, "[ZTORY] paneldur: %s %-12s %s cut %d %+d: %s -> %s  %s\n",
              wrong.isEmpty() ? "OK   " : "WRONG", what,
              qPrintable(m->shot(shot).label()), span, delta, qPrintable(str(was)),
              qPrintable(str(durs(shot))), qPrintable(wrong.join(", ")));
    };
    // A shot whose panels are all long enough to drag in both directions.
    int roomy = -1;
    for (int i = 0; i < m->shotCount() && roomy < 0; i++) {
      const std::vector<int> d = durs(i);
      if (d.size() >= 3 &&
          std::all_of(d.begin(), d.end(), [](int v) { return v >= 8; }))
        roomy = i;
    }
    for (int i = 0; i < m->shotCount() && roomy < 0; i++) {
      const std::vector<int> d = durs(i);
      if (d.size() >= 2 &&
          std::all_of(d.begin(), d.end(), [](int v) { return v >= 6; }))
        roomy = i;
    }
    if (roomy < 0) {
      fprintf(stderr, "[ZTORY] paneldur: no shot with long enough panels to drag\n");
    } else {
    const int multi = roomy;
    // Ripple with the mouse: as D:.
    {
      const std::vector<int> was = durs(multi);
      drag(multi, 1, 6, false);
      std::vector<int> want = was;
      want[0] += 6;
      fprintf(stderr, "[ZTORY] paneldur: %s ripple drag: %s -> %s\n",
              durs(multi) == want ? "OK   " : "WRONG", qPrintable(str(was)),
              qPrintable(str(durs(multi))));
      TUndoManager::manager()->undo();
      settle(150);
    }
    rolled("roll right", multi, 1, 5);
    rolled("roll left", multi, 1, -3);
    if (durs(multi).size() > 2) {
      rolled("roll right", multi, 2, 4);
      rolled("roll left", multi, 2, -6);
    }
    }
    track.hide();
  }
  // A text written after the change stays in its panel through ⌘Z and ⇧⌘Z.
  if (!onlyCopies) {
    const int last = (int)durs(multi).size() - 1;
    type(multi, 0, durs(multi)[0] + 5);
    card(multi, last)->textFields()[1]->setPlainText("written later");
    settle(100);
    TUndoManager::manager()->undo();
    settle(150);
    const bool undone = texts(multi).value(last) == "written later";
    TUndoManager::manager()->redo();
    settle(150);
    fprintf(stderr, "[ZTORY] paneldur: %s later text: %s\n",
            undone && texts(multi).value(last) == "written later" &&
                    texts(multi).count("written later") == 1
                ? "OK   "
                : "WRONG",
            qPrintable(texts(multi).join(" | ")));
  }
  // Dissolves on both sides of a shot.
  if (!onlyCopies && multi > 0 && multi + 1 < m->shotCount()) {
    animatic->onTransitionChanged(m->shot(multi - 1).xsheetColumn,
                                  m->shot(multi).xsheetColumn, 8);
    animatic->onTransitionChanged(m->shot(multi).xsheetColumn,
                                  m->shot(multi + 1).xsheetColumn, 8);
    settle(1200);
    change("dissolves", multi, 0, 5);
    change("dissolves", multi, 1, 6);
    change("dissolves", multi, (int)durs(multi).size() - 1, 10);
    change("dissolves", multi, (int)durs(multi).size() - 1, -5);
    // A roll between two shots with dissolves: the Out mark counts the
    // dissolve frames, as after a trim (it used to stop at newDur - 1).
    auto outOk = [&](int shot, QString *why) {
      const int col = m->shot(shot).xsheetColumn;
      TXsheet *x    = subOf(shot);
      int start = 0, net = 0, f0 = 0, f1 = 0;
      ZtoryShotOps::shotTrueSpan(top(), col, start, net);
      const bool has = ztoryGetShotRange(col, f0, f1);
      const int want = net - 1 + ZtoryShotOps::xdInHeadOffset(x) +
                       ZtoryShotOps::xdOutTailCount(x);
      *why += QString(" %1: out %2 want %3").arg(m->shot(shot).label())
                  .arg(has ? f1 : -1).arg(want);
      return has && f1 == want;
    };
    for (int delta : {6, -9}) {
      int s0 = 0, a = 0, b = 0;
      ZtoryShotOps::shotTrueSpan(top(), m->shot(multi).xsheetColumn, s0, a);
      ZtoryShotOps::shotTrueSpan(top(), m->shot(multi + 1).xsheetColumn, s0, b);
      animatic->onRollEdit(m->shot(multi).xsheetColumn, a + delta,
                           m->shot(multi + 1).xsheetColumn, b - delta);
      settle(400);
      QString why;
      const bool ok = outOk(multi, &why) & outOk(multi + 1, &why);
      fprintf(stderr, "[ZTORY] paneldur: %s roll out %+d:%s\n",
              ok ? "OK   " : "WRONG", delta, qPrintable(why));
    }
  }
  // A Copy of the last shot tried: all the copies, then only one, then Cancel.
  {
    int src = multi;
    for (int i = multi + 2; i < m->shotCount(); i++)
      if ((int)m->shot(i).panels.size() >= enough) { src = i; break; }
    emit card(src, 0)->clicked(src, 0, Qt::NoModifier);
    QMetaObject::invokeMethod(board, "onCopyShot");
    QMetaObject::invokeMethod(board, "onPasteShot");
    settle(1500);
    const std::vector<int> copies =
        ZtoryShotOps::sharedCopiesOf(top(), m->shot(src).xsheetColumn);
    if (copies.size() != 1) {
      fprintf(stderr, "[ZTORY] paneldur: WRONG %d copies\n", (int)copies.size());
    } else {
      const int twin = m->shotIndexForCol(copies[0]);
      qApp->setProperty("ztoryKeepDialogs", true);
      QString answer;
      QTimer clicker;
      QObject::connect(&clicker, &QTimer::timeout, qApp, [&]() {
        QWidget *modal = QApplication::activeModalWidget();
        auto *box      = qobject_cast<QMessageBox *>(modal);
        static QWidget *told = nullptr;
        if (modal && modal != told && (!box || answer.isEmpty())) {
          told = modal;  // a window the test does not expect: say which
          fprintf(stderr, "[ZTORY] paneldur: UNEXPECTED window '%s' %s: %s\n",
                  qPrintable(modal->windowTitle()), modal->metaObject()->className(),
                  box ? qPrintable(box->text().left(150)) : "");
        }
        if (!box) return;
        for (QAbstractButton *b : box->buttons())
          if (b->text().remove('&') == answer ||
              (answer == "Cancel" && b == box->button(QMessageBox::Cancel))) {
            b->click();
            return;
          }
      });
      clicker.start(100);
      auto twins = [&](const char *what, bool together) {
        const bool same = durs(src) == durs(twin);
        fprintf(stderr, "[ZTORY] paneldur: %s %s: %s | %s\n",
                same == together ? "OK   " : "WRONG", what,
                qPrintable(str(durs(src))), qPrintable(str(durs(twin))));
      };
      answer = "Change All Copies";
      for (int round = 0; round < (onlyCopies ? 6 : 1); round++) {
        if (onlyCopies)
          fprintf(stderr, "[ZTORY] paneldur: round %d, src %d twin %d: %s | %s\n",
                  round, src, twin, qPrintable(texts(src).join("|").left(60)),
                  qPrintable(texts(twin).join("|").left(60)));
        change("all copies", src, 0, 6);
      }
      if (onlyCopies) {
        qApp->setProperty("ztoryKeepDialogs", false);
        return;
      }
      twins("the copy too", true);
      answer = "Cancel";
      const QStringList was = print();
      card(src, 0)->findChild<QSpinBox *>("panelDuration")
          ->setValue(durs(src)[0] + 3);
      settle(1500);
      bool back = print() == was;
      back = back && card(src, 0)->duration() == durs(src)[0];
      const QStringList is = print();
      for (int i = 0; i < std::max(is.size(), was.size()); i++)
        if (is.value(i) != was.value(i))
          fprintf(stderr, "[ZTORY] paneldur:   %s | was %s\n",
                  qPrintable(is.value(i).left(150)), qPrintable(was.value(i).left(150)));
      fprintf(stderr, "[ZTORY] paneldur: %s cancel\n", back ? "OK   " : "WRONG");
      answer = "Clone and Change";
      const std::vector<int> d = durs(src);
      type(src, 1, d[1] + 4);
      twins("clone, only this one", false);
      const QStringList after = print();
      TUndoManager::manager()->undo();
      settle(150);
      const bool undone = print() == was;
      TUndoManager::manager()->redo();
      settle(150);
      const QStringList again = print();
      fprintf(stderr, "[ZTORY] paneldur: %s clone, undo and redo\n",
              undone && again == after ? "OK   " : "WRONG");
      clicker.stop();
      qApp->setProperty("ztoryKeepDialogs", false);
    }
  }
  fprintf(stderr, "[ZTORY] paneldur: %s\n", IoCmd::saveAll() ? "saved" : "NOT SAVED");
}

// «panelsections:<folder>»: the panels drawn inside the shots of the timeline.
// A track of its own, at three zooms, saved as pictures; and every panel of the
// model must have its section, adding up to the length of the shot.
static void runPanelSectionsTest(ZtoryModel *m, const QString &folder) {
  ZtoryAnimaticTrack track;
  track.setTrackHeight(80);
  track.refreshFromScene();
  track.show();
  QElapsedTimer t;
  for (double ppf : {1.0, 4.0, 12.0}) {
    track.setPixelsPerFrame(ppf);
    track.resize(1800, track.height());
    t.start();
    while (t.elapsed() < 6000)
      QApplication::processEvents(QEventLoop::AllEvents, 50);
    track.grab().save(QString("%1/track_%2.png").arg(folder).arg(ppf));
  }
  for (const auto &b : track.blocks()) {
    const int si     = m->shotIndexForCol(b.col);
    const auto spans = track.panelSpans(b);
    if (si < 0) continue;
    const auto &panels = m->shot(si).panels;
    bool ok = spans.size() == panels.size() && spans.front().start == 0 &&
              spans.back().end == b.f1 - b.f0 + 1;
    QStringList got, want;
    for (const auto &s : spans) got << QString::number(s.end - s.start);
    for (const auto &pd : panels) want << QString::number(pd.duration);
    ok = ok && got == want;
    fprintf(stderr, "[ZTORY] sections: %s %s: track %s | board %s\n",
            ok ? "OK" : "WRONG", qPrintable(m->shot(si).label()),
            qPrintable(got.join("+")), qPrintable(want.join("+")));
  }
}

// Test mode (ZTORYC_SCENETEST, docs/SHOT_DOCUMENT_PLAN.md): the shot and
// character scenes the round trip never covers — the path that emptied a real
// tracker on 2026-10-07 (a shot opened in Cutout, no Board). Once the scene
// from the command line is loaded, in whatever workflow the preferences say:
// write the project DB as an edit would, then ⌘S ("save") or Save As
// ("saveas:<abs .tnz>"), and exit. Watching the tracker is the script's job.
// «kitsuupload»: the bulk preview upload against a real Kitsu (a test
// project: ZTORYC-AI). ZTORYC_KITSU_TOKEN is a session token,
// ZTORYC_UPLOAD_FILES the clips, separated by ';'. Prints the local task
// statuses before and after; the script reads Kitsu's.
// Both Kitsu tests write on the server: they run only on the project named in
// ZTORYC_KITSU_TEST_PROJECT (its Kitsu id), never on whatever scene is open.
static bool kitsuTestProjectOk(ZtoryModel *m) {
  const QString want = qEnvironmentVariable("ZTORYC_KITSU_TEST_PROJECT");
  if (!want.isEmpty() && m->kitsuProjectId() == want) return true;
  fprintf(stderr, "[ZTORY] kitsu test: REFUSED, this scene is on project '%s'\n",
          qPrintable(m->kitsuProjectId()));
  fflush(stderr);
  _exit(5);
  return false;
}

static void runKitsuUploadTest(ZtoryModel *m) {
  if (!kitsuTestProjectOk(m)) return;
  auto dump = [m](const char *when) {
    for (const ProjectShot &ps : m->projectShots())
      fprintf(stderr, "[ZTORY] kitsuupload: %s %s Storyboard=%s\n", when,
              qPrintable(ps.label),
              qPrintable(ZtoryModel::taskStatusLabel(m->taskStatusOf(
                  0, ps.uuid, ZtoryModel::kStoryboardTask))));
  };
  KitsuClient *k = KitsuClient::instance();
  k->useAccessTokenForTest(qEnvironmentVariable("ZTORYC_KITSU_TOKEN"));
  // A proxy that answers with errors, to try a server in trouble.
  const QString url = qEnvironmentVariable("ZTORYC_KITSU_TEST_URL");
  if (!url.isEmpty()) {
    k->setBaseUrl(url);
    k->setLocalUrl(QString());
  }
  QObject::connect(k, &KitsuClient::previewsUploaded, qApp,
                   [dump](bool ok, int n, const QString &msg) {
                     fprintf(stderr, "[ZTORY] kitsuupload: finished ok=%d n=%d\n%s\n",
                             ok, n, qPrintable(msg));
                     dump("after");
                     fflush(stderr);
                     QTimer::singleShot(3000, qApp, []() { _exit(0); });
                   });
  QObject::connect(k, &KitsuClient::taskStatusesFetched, qApp, [m, k, dump]() {
    static bool started = false;
    if (started) return;
    started = true;
    int unmatched = 0, noId = 0;
    const QVector<KitsuPreviewUpload> uploads = KitsuClient::buildUploadsFromFiles(
        qEnvironmentVariable("ZTORYC_UPLOAD_FILES").split(';', Qt::SkipEmptyParts),
        unmatched, noId);
    fprintf(stderr, "[ZTORY] kitsuupload: %d uploads, %d unmatched, %d without id\n",
            (int)uploads.size(), unmatched, noId);
    dump("before");
    fflush(stderr);
    k->uploadPreviews(m->kitsuProjectId(), uploads);
    // ZTORYC_TEST_UPLOAD_TWICE: a second one in the middle, in reverse order.
    if (qEnvironmentVariableIsSet("ZTORYC_TEST_UPLOAD_TWICE"))
      QTimer::singleShot(1500, qApp, [m, k, uploads]() {
        QVector<KitsuPreviewUpload> again = uploads;
        std::reverse(again.begin(), again.end());
        fprintf(stderr, "[ZTORY] kitsuupload: again while uploading=%d\n",
                k->isUploading());
        k->uploadPreviews(m->kitsuProjectId(), again);
      });
  });
  QTimer::singleShot(600000, qApp, []() {
    fprintf(stderr, "[ZTORY] kitsuupload: TIMEOUT\n");
    fflush(stderr);
    _exit(3);
  });
  k->fetchTaskStatuses();
}

// «kitsusync»: a whole Sync against a real Kitsu (a test project), with a
// session token from ZTORYC_KITSU_TOKEN. Prints each project shot's
// description as the Sync will send it; the script reads Kitsu's.
static void runKitsuSyncTest(ZtoryModel *m) {
  if (!kitsuTestProjectOk(m)) return;
  KitsuClient *k = KitsuClient::instance();
  k->useAccessTokenForTest(qEnvironmentVariable("ZTORYC_KITSU_TOKEN"));
  QObject::connect(ZtoryKitsuSync::instance(), &ZtoryKitsuSync::finished, qApp,
                   [](bool ok, bool warn, const QString &summary) {
                     fprintf(stderr, "[ZTORY] kitsusync: finished ok=%d warn=%d\n%s\n",
                             ok, warn, qPrintable(summary));
                     fflush(stderr);
                     QTimer::singleShot(3000, qApp, []() { _exit(0); });
                   });
  QObject::connect(k, &KitsuClient::taskStatusesFetched, qApp, [m]() {
    static bool started = false;
    if (started) return;
    started = true;
    int skipped = 0;
    QVector<KitsuTaskPush> tasks;
    for (const KitsuShotPush &s : KitsuClient::buildShotPushFromProject(0, tasks, skipped))
      fprintf(stderr, "[ZTORY] kitsusync: push %s description '%s'\n",
              qPrintable(s.name), qPrintable(s.description));
    QString why;
    const bool ok = ZtoryKitsuSync::instance()->start(0, &why);
    fprintf(stderr, "[ZTORY] kitsusync: start %s %s\n", ok ? "ok" : "REFUSED",
            qPrintable(why));
    fflush(stderr);
    if (!ok) QTimer::singleShot(1000, qApp, []() { _exit(4); });
  });
  QTimer::singleShot(600000, qApp, []() {
    fprintf(stderr, "[ZTORY] kitsusync: TIMEOUT\n");
    fflush(stderr);
    _exit(3);
  });
  k->fetchTaskStatuses();
}

// «drift»: after an edit the panels of a shot must cover its column again. A
// shot that never does would have them counted again at every change of the
// scene (StoryboardPanel::recountDriftedPanels): dissolves, 1-frame panels.
static void runDriftTest(ZtoryModel *m) {
  ZtoryAnimaticPanel *animatic = nullptr;
  for (QWidget *w : QApplication::allWidgets())
    if (!animatic) animatic = qobject_cast<ZtoryAnimaticPanel *>(w);
  if (!animatic || m->shotCount() < 3) {
    fprintf(stderr, "[ZTORY] drift: WRONG no Animatic, or fewer than 3 shots\n");
    return;
  }
  auto check = [m](const char *when) {
    QStringList rounds, who;
    for (int round = 0; round < 4; round++) {
      TApp::instance()->getCurrentXsheet()->notifyXsheetChanged();
      QElapsedTimer t;
      t.start();
      while (t.elapsed() < 150) qApp->processEvents(QEventLoop::AllEvents, 50);
      TXsheet *top = TApp::instance()->getCurrentScene()->getScene()
                         ->getChildStack()->getTopXsheet();
      int off = 0;
      who.clear();
      for (int i = 0; i < m->shotCount(); i++) {
        int start = 0, length = 0;
        if (!ZtoryShotOps::shotTrueSpan(top, m->shot(i).xsheetColumn, start, length))
          continue;
        if (m->shot(i).totalDuration() == length) continue;
        off++;
        who << QString("%1 panels=%2 column=%3").arg(m->shot(i).label())
                   .arg(m->shot(i).totalDuration()).arg(length);
      }
      rounds << QString::number(off);
    }
    fprintf(stderr, "[ZTORY] drift: %s %s: off per round %s %s\n",
            who.isEmpty() ? "ok" : "WRONG", when, qPrintable(rounds.join(' ')),
            qPrintable(who.join("; ")));
  };
  auto dissolve = [&](int shot, int frames) {
    m->shotDocumentState().animaticVideoLocked = false;
    QMetaObject::invokeMethod(animatic, "onTransitionChanged",
                              Q_ARG(int, m->shot(shot).xsheetColumn),
                              Q_ARG(int, m->shot(shot + 1).xsheetColumn),
                              Q_ARG(int, frames));
  };
  check("opened");
  dissolve(0, 12);
  check("dissolve 0-1");
  dissolve(1, 9);
  check("dissolve 1-2, odd");
  printDissolveState("two dissolves", filmFrames());
  for (int p = 0; p < (int)m->shot(1).panels.size(); p++) {
    animatic->changePanelDuration(m->shot(1).xsheetColumn, p, 1);
    printDissolveState(qPrintable(QString("panel %1 to 1").arg(p)), filmFrames());
    // Whole texts: panels that are counted as one must keep all of them.
    for (const PanelData &pd : m->shot(1).panels)
      fprintf(stderr, "[ZTORY] drift:    text at %d: %s\n", pd.startFrame,
              qPrintable(pd.dialog.simplified()));
    // The shot's first frames as the film shows them: is the drawing there?
    int start = 0, length = 0;
    ZtoryShotOps::shotTrueSpan(TApp::instance()->getCurrentXsheet()->getXsheet(),
                               m->shot(1).xsheetColumn, start, length);
    const QStringList film = filmFrames();
    for (int r = 0; r < std::min(length, 4); r++)
      fprintf(stderr, "[ZTORY] drift:    frame %d: %s\n", r,
              qPrintable(film.value(start + r)));
  }
  check("shot 1 with 1-frame panels, between two dissolves");
  dissolve(0, 0);
  dissolve(1, 0);
  check("dissolves removed");
  printDissolveState("dissolves removed", filmFrames());
  for (int k = 0; k < 4; k++) TUndoManager::manager()->undo();
  check("two undo of the dissolves, two of the panels");
  printDissolveState("four undo", filmFrames());
  // The shot's edge, dragged: 2 frames, less than both halves.
  auto edge = [&](const char *when) {
    QMetaObject::invokeMethod(animatic, "onShotDurationChanged",
                              Q_ARG(int, m->shot(1).xsheetColumn), Q_ARG(int, 1));
    check(when);
    printDissolveState(when, filmFrames());
  };
  edge("edge to 2 frames");
  TUndoManager::manager()->undo();
  check("edge, undo");
  printDissolveState("edge, undo", filmFrames());
  TUndoManager::manager()->redo();
  check("edge, redo");
  printDissolveState("edge, redo", filmFrames());
  TUndoManager::manager()->undo();
  int s0 = 0, l0 = 0, l1 = 0;
  TXsheet *top = TApp::instance()->getCurrentXsheet()->getXsheet();
  ZtoryShotOps::shotTrueSpan(top, m->shot(0).xsheetColumn, s0, l0);
  ZtoryShotOps::shotTrueSpan(top, m->shot(1).xsheetColumn, s0, l1);
  QMetaObject::invokeMethod(animatic, "onRollEdit",
                            Q_ARG(int, m->shot(0).xsheetColumn), Q_ARG(int, 3),
                            Q_ARG(int, m->shot(1).xsheetColumn),
                            Q_ARG(int, l0 + l1 - 3));
  check("roll, first shot to 3 frames");
  printDissolveState("roll", filmFrames());
  TUndoManager::manager()->undo();
  check("roll, undo");
  printDissolveState("roll, undo", filmFrames());
  for (int p = 0; p < (int)m->shot(1).panels.size(); p++)
    animatic->changePanelDuration(m->shot(1).xsheetColumn, p, 1);
  check("1-frame panels, no dissolve");
  dissolve(0, 6);
  check("dissolve asked on the short shot");
  TUndoManager::manager()->undo();
  check("undo");
  fprintf(stderr, "[ZTORY] drift: finished\n");
}

// «shotprefix»: a storyboard created from the popup with ZTORYC_TEST_PREFIX,
// one shot added, saved; then the numbering dialog, where it must be locked.
static void runShotPrefixTest() {
  qApp->setProperty("ztoryKeepDialogs", true);
  ZtoryModel *m  = ZtoryModel::instance();
  auto *popup    = new StartupPopup(StartupPopup::CreateMode);
  popup->show();
  qApp->processEvents();
  auto *prefix = popup->findChild<QComboBox *>("shotPrefixCB");
  auto *name   = qobject_cast<QLineEdit *>(popup->focusWidget());
  QPushButton *create = nullptr;
  for (QPushButton *b : popup->findChildren<QPushButton *>())
    if (b->isVisible() && b->text().contains("Create")) create = b;
  if (!prefix || !name || !create) {
    fprintf(stderr, "[ZTORY] shotprefix: popup not as expected %d %d %d\n",
            !!prefix, !!name, !!create);
    _exit(1);
  }
  fprintf(stderr, "[ZTORY] shotprefix: proposed '%s'\n",
          qPrintable(prefix->currentText()));
  const QString wanted = qEnvironmentVariable("ZTORYC_TEST_PREFIX");
  if (!wanted.isEmpty()) prefix->setCurrentText(wanted);
  for (QComboBox *c : popup->findChildren<QComboBox *>())
    if (c->itemText(0).startsWith("Simple"))
      fprintf(stderr, "[ZTORY] shotprefix: examples '%s' '%s'\n",
              qPrintable(c->itemText(0)), qPrintable(c->itemText(1)));
  popup->grab().save(qEnvironmentVariable("ZTORYC_TEST_SHOT") + "_create.png");
  if (auto *help = popup->findChild<QAbstractButton *>("shotPrefixHelp")) {
    help->click();
    qApp->processEvents();
    fprintf(stderr, "[ZTORY] shotprefix: help %d '%s'\n", QToolTip::isVisible(),
            qPrintable(QToolTip::text().left(40).simplified()));
    for (QWidget *w : QApplication::topLevelWidgets())
      if (w->isVisible() && w->inherits("QTipLabel"))
        w->grab().save(qEnvironmentVariable("ZTORYC_TEST_SHOT") + "_help.png");
    QToolTip::hideText();
  }
  name->setText("prefix_test");
  // It saves too: the «Connect to the Production Tracker?» box is closed.
  qApp->setProperty("ztoryKeepDialogs", false);
  create->click();
  QTimer::singleShot(4000, qApp, [m]() {
    StoryboardPanel *board = nullptr;
    for (QWidget *w : QApplication::allWidgets())
      if (auto *b = qobject_cast<StoryboardPanel *>(w))
        if (!board || b->isVisible()) board = b;
    if (!board) { fprintf(stderr, "[ZTORY] shotprefix: no Board\n"); _exit(1); }
    QMetaObject::invokeMethod(board, "onAddShot");
    qApp->processEvents();
    const bool saved = IoCmd::saveAll();
    qApp->setProperty("ztoryKeepDialogs", true);
    for (int i = 0; i < m->shotCount(); i++)
      fprintf(stderr, "[ZTORY] shotprefix: shot %d '%s'\n", i,
              qPrintable(m->shot(i).shotLabel));
    fprintf(stderr, "[ZTORY] shotprefix: saved %d\n", saved);
    QTimer::singleShot(500, qApp, []() {
      QWidget *dlg = QApplication::activeModalWidget();
      if (!dlg) { fprintf(stderr, "[ZTORY] shotprefix: no dialog\n"); _exit(1); }
      for (QLineEdit *e : dlg->findChildren<QLineEdit *>())
        fprintf(stderr, "[ZTORY] shotprefix: field '%s' enabled %d\n",
                qPrintable(e->text()), e->isEnabled());
      dlg->grab().save(qEnvironmentVariable("ZTORYC_TEST_SHOT") + "_config.png");
      static_cast<QDialog *>(dlg)->accept();
    });
    if (auto *b = board->findChild<QAbstractButton *>("numberingConfigBtn"))
      b->click();
    else
      fprintf(stderr, "[ZTORY] shotprefix: no numbering button\n");
    fprintf(stderr, "[ZTORY] shotprefix: after OK prefix '%s' first '%s'\n",
            qPrintable(m->numberingConfig().shotPrefix),
            m->shotCount() ? qPrintable(m->shot(0).shotLabel) : "-");
    fflush(stderr);
    _exit(0);
  });
}

// ── «exportshots» ────────────────────────────────────────────────────────────
// Export Shots as TNZ: the name the window shows must be the name of the file.
static void runExportShotsTest() {
  static QString shown, folder;
  qApp->setProperty("ztoryKeepDialogs", true);  // this test answers its own
  QTimer *answer = new QTimer(qApp);
  QObject::connect(answer, &QTimer::timeout, qApp, []() {
    QDialog *dlg = qobject_cast<QDialog *>(QApplication::activeModalWidget());
    if (!dlg) return;
    if (dlg->windowTitle() == "Export Shots as TNZ" && shown.isEmpty()) {
      for (QLabel *l : dlg->findChildren<QLabel *>())
        if (l->text().contains(".tnz")) shown = l->text().section(' ', 0, 0);
      for (QLineEdit *e : dlg->findChildren<QLineEdit *>())
        if (QFileInfo(e->text()).isDir()) {
          folder = e->text() + "/exportshots_test";
          e->setText(folder);
        }
      if (folder.isEmpty() || shown.isEmpty()) dlg->reject();
      else dlg->accept();
    } else {
      dlg->accept();
    }
  });
  answer->start(300);
  CommandManager::instance()->execute(MI_ZtoryExportShots);
  answer->stop();
  const QStringList files =
      folder.isEmpty() ? QStringList()
                       : QDir(folder).entryList({"*.tnz"}, QDir::Files);
  fprintf(stderr, "[ZTORY] exportshots: %s shown '%s', files: %s\n",
          files.value(0) == shown && !shown.isEmpty() ? "ok" : "WRONG",
          qPrintable(shown), qPrintable(files.join(", ")));
  fflush(stderr);
  TApp::instance()->getCurrentScene()->setDirtyFlag(false);
  QTimer::singleShot(200, qApp, []() { _exit(0); });
}

// ── «breakdownexport:<shot>» ─────────────────────────────────────────────────
// Exports ONE shot as TNZ and says whether the assets' box was on by itself and
// what came into the scene. With ZTORYC_TEST_SHOT=<prefix> it also saves the
// pictures of the tracker's Assets and Breakdown tabs, of the shot's Breakdown
// popup and of the export window (tutorials, slides).

// QWidget::render leaves out the children that have a window of their own, and
// in the panels they all do: drawn here one by one.
static void drawWidgetTree(QPainter &p, QWidget *w, QPoint at, QRect clip) {
  clip = clip.intersected(QRect(at, w->size()));
  if (clip.isEmpty()) return;
  w->render(&p, at, QRegion(clip.translated(-at)), QWidget::DrawWindowBackground);
  for (QObject *o : w->children())
    if (QWidget *c = qobject_cast<QWidget *>(o))
      if (!c->isHidden() && !c->isWindow())  // also in a room not on screen
        drawWidgetTree(p, c, at + c->pos(), clip);
}

static void runBreakdownExportTest(const QString &shotLabel) {
  static QString folder, label;
  static bool boxOn = false, seen = false;
  label = shotLabel;
  const QString shots = qEnvironmentVariable("ZTORYC_TEST_SHOT");
  auto wait = [](int ms) {
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < ms) qApp->processEvents(QEventLoop::AllEvents, 50);
  };
  auto say = [](const QString &line) {
    fprintf(stderr, "[ZTORY] breakdownexport: %s\n", qPrintable(line));
    fflush(stderr);
  };
  auto allOf = [](auto *kind) {
    QList<decltype(kind)> out;
    for (QWidget *w : QApplication::allWidgets())
      if (auto *k = qobject_cast<decltype(kind)>(w)) out << k;
    return out;
  };
  // Twice the size, whatever the screen: these pictures go on slides.
  auto grab = [](QWidget *w, const QString &path) {
    QPixmap pm(w->size() * 2);
    pm.setDevicePixelRatio(2);
    QPainter p(&pm);
    drawWidgetTree(p, w, QPoint(), w->rect());
    p.end();
    pm.save(path);
  };
  qApp->setProperty("ztoryKeepDialogs", true);  // this test answers its own
  wait(2500);
  if (!shots.isEmpty()) {
    // The popup of the shot being exported: the first one that lists all its
    // assets (the button does not say which shot it speaks for).
    const QString source = QFileInfo(QString::fromStdWString(
                               TApp::instance()->getCurrentScene()->getScene()
                                   ->getScenePath().getWideString()))
                               .completeBaseName() + ".ztoryc";
    QStringList names;
    for (const ProjectShot &ps : ZtoryModel::instance()->projectShots())
      if (ps.source == source &&
          ps.label.compare(label, Qt::CaseInsensitive) == 0)
        for (const BreakdownEntry &e : ps.breakdown)
          if (const Asset *a = ZtoryModel::instance()->assetByUuid(e.assetUuid))
            names << a->name;
    const QString button = QString("Breakdown (%1)").arg(names.size());
    bool found = names.isEmpty();
    for (QToolButton *b : allOf(static_cast<QToolButton *>(nullptr))) {
      if (found) break;
      if (b->text() != button) continue;
      b->click();
      wait(150);
      for (QWidget *pop : QApplication::topLevelWidgets()) {
        if (!pop->isVisible() || pop->windowType() != Qt::Popup) continue;
        QString text;
        for (QLabel *l : pop->findChildren<QLabel *>()) text += l->text();
        found = std::all_of(names.begin(), names.end(),
                            [&](const QString &n) { return text.contains(n); });
        if (found) grab(pop, shots + "_popup.png");
        pop->close();
      }
      if (found && b->parentWidget()->parentWidget())
        grab(b->parentWidget()->parentWidget(), shots + "_panel.png");
    }
    CommandManager::instance()->execute(MI_OpenZtoryProduction);
    wait(1500);
    for (QTabWidget *tabs : allOf(static_cast<QTabWidget *>(nullptr))) {
      if (!tabs->isVisible() || tabs->count() < 7 ||
          tabs->tabText(6) != "Breakdown")
        continue;
      for (int i : {1, 3, 6}) {
        tabs->setCurrentIndex(i);
        wait(900);
        grab(tabs, QString("%1_%2.png").arg(shots, tabs->tabText(i).toLower()));
      }
      break;
    }
  }
  // ZTORYC_TEST_PRELOAD: the storyboard already uses the assets of the shot (a
  // background it loaded itself). The export must give the cast and the history
  // back as they were (review of 2026-12-24).
  struct NoUndo final : public TUndo {
    void undo() const override {}
    void redo() const override {}
    int getSize() const override { return 1; }
  };
  ToonzScene *board  = TApp::instance()->getCurrentScene()->getScene();
  const bool preload = qEnvironmentVariableIsSet("ZTORYC_TEST_PRELOAD");
  auto castOf = [](ToonzScene *sc) {
    std::vector<TXshLevel *> levels;
    sc->getLevelSet()->listLevels(levels);
    QStringList names;
    for (TXshLevel *lv : levels)
      names << QString::fromStdWString(lv->getName()) + " <" +
                   QString::fromStdWString(lv->getPath().getWideString()) + ">";
    names.sort();
    return names;
  };
  QString used;  // the level the storyboard uses
  if (preload) {
    for (const ProjectShot &ps : ZtoryModel::instance()->projectShots()) {
      if (ps.label.compare(label, Qt::CaseInsensitive) != 0) continue;
      for (const BreakdownEntry &e : ps.breakdown) {
        const Asset *a = ZtoryModel::instance()->assetByUuid(e.assetUuid);
        const QString file =
            a ? ZtoryModel::instance()->resolveAssetFile(*a) : QString();
        if (file.isEmpty() || file.endsWith(".tnz") || !used.isEmpty()) continue;
        TXshLevel *xl = board->loadLevel(TFilePath(file.toStdWString()));
        if (!xl || !xl->getSimpleLevel()) continue;
        TXsheet *top = board->getTopXsheet();
        top->setCell(0, top->getColumnCount(),
                     TXshCell(xl, xl->getSimpleLevel()->getFirstFid()));
        used = QString::fromStdWString(xl->getName());
      }
    }
    say(QString("%1 the storyboard uses «%2»")
            .arg(used.isEmpty() ? "WRONG" : "ok", used));
    for (int i = 0; i < 110; i++) TUndoManager::manager()->add(new NoUndo);
  }
  const QStringList castBefore = castOf(board);
  const int undosBefore        = TUndoManager::manager()->getHistoryCount();

  QTimer *answer = new QTimer(qApp);
  QObject::connect(answer, &QTimer::timeout, qApp, [shots, grab]() {
    QDialog *dlg = qobject_cast<QDialog *>(QApplication::activeModalWidget());
    if (!dlg) return;
    if (dlg->windowTitle() != "Export Shots as TNZ" || seen) {
      fprintf(stderr, "[ZTORY] breakdownexport: window «%s»\n",
              qPrintable(dlg->windowTitle()));
      dlg->accept();
      return;
    }
    seen = true;
    for (QCheckBox *c : dlg->findChildren<QCheckBox *>())
      if (c->text().startsWith("Import each shot")) boxOn = c->isChecked();
    if (qEnvironmentVariableIsSet("ZTORYC_TEST_LIPSYNC"))
      for (QCheckBox *c : dlg->findChildren<QCheckBox *>())
        if (c->text().startsWith("Generate lip sync")) c->setChecked(true);
    for (QRadioButton *b : dlg->findChildren<QRadioButton *>())
      if (b->text().contains("ange")) b->setChecked(true);
    for (QComboBox *c : dlg->findChildren<QComboBox *>())
      for (int i = 0; i < c->count(); i++)
        if (c->itemText(i).contains(label, Qt::CaseInsensitive))
          c->setCurrentIndex(i);
    if (!shots.isEmpty()) grab(dlg, shots + "_export.png");
    for (QLineEdit *e : dlg->findChildren<QLineEdit *>())
      if (QFileInfo(e->text()).isDir()) {
        folder = e->text() + "/breakdownexport_test";
        e->setText(folder);
      }
    if (folder.isEmpty()) dlg->reject();
    else dlg->accept();
  });
  answer->start(300);
  CommandManager::instance()->execute(MI_ZtoryExportShots);
  answer->stop();
  say(QString("%1 the assets' box is on by itself").arg(boxOn ? "ok" : "WRONG"));
  {
    const QStringList after = castOf(board);
    QStringList lost = castBefore, extra = after;
    for (const QString &n : after) lost.removeOne(n);
    for (const QString &n : castBefore) extra.removeOne(n);
    say(QString("%1 levels lost by the storyboard: %2")
            .arg(lost.isEmpty() ? "ok" : "WRONG", lost.join(", ")));
    say(QString("%1 levels left in the storyboard: %2")
            .arg(extra.isEmpty() ? "ok" : "WRONG", extra.join(", ")));
    // Our own undos fill the history: anything else in it is the import's.
    QStringList left;
    const int n = TUndoManager::manager()->getHistoryCount();
    for (int i = preload ? 1 : undosBefore + 1; i <= n; i++)
      if (TUndo *u = TUndoManager::manager()->getUndoItem(i))
        if (!dynamic_cast<NoUndo *>(u)) left << u->getHistoryString();
    // Entering and leaving the shot: stock writes these two, the first unnamed.
    const bool onlyVisit =
        left.size() == 2 && left[1] == QObject::tr("Close Sub-Scene");
    say(QString("%1 history: %2 before, %3 after, left by the export: %4")
            .arg((preload ? n == undosBefore : n <= undosBefore + 2) && onlyVisit
                     ? "ok" : "WRONG")
            .arg(undosBefore).arg(n).arg(left.join(" | ")));
  }
  const QStringList files = folder.isEmpty()
                                ? QStringList()
                                : QDir(folder).entryList({"*.tnz"}, QDir::Files);
  say(QString("%1 one file: %2").arg(files.size() == 1 ? "ok" : "WRONG",
                                     files.join(", ")));
  if (files.size() == 1) {
    QFile tnz(folder + "/" + files[0]);
    if (tnz.open(QIODevice::ReadOnly)) {
      const QString text = QString::fromUtf8(tnz.readAll());
      if (qEnvironmentVariableIsSet("ZTORYC_TEST_LIPSYNC"))
        say(QString("%1 lip sync columns: %2")
                .arg(text.contains("</soundTextColumn>") ? "ok" : "MISSING")
                .arg(text.count("</soundTextColumn>")));
      for (const ProjectShot &ps : ZtoryModel::instance()->projectShots()) {
        if (ps.label.compare(label, Qt::CaseInsensitive) != 0 ||
            ps.source != QFileInfo(QString::fromStdWString(
                             TApp::instance()->getCurrentScene()->getScene()
                                 ->getScenePath().getWideString()))
                                 .completeBaseName() + ".ztoryc")
          continue;
        for (const BreakdownEntry &e : ps.breakdown)
          if (const Asset *a = ZtoryModel::instance()->assetByUuid(e.assetUuid)) {
            const QString file = QFileInfo(
                ZtoryModel::instance()->resolveAssetFile(*a)).completeBaseName();
            say(QString("%1 %2 (%3) from «%4»")
                    .arg(!file.isEmpty() && text.contains(file) ? "ok" : "MISSING",
                         a->name, a->type, file));
          }
      }
    }
  }
  if (preload && !used.isEmpty()) {
    const TFilePath path = board->getScenePath();
    IoCmd::saveScene(path, IoCmd::SILENTLY_OVERWRITE);
    TApp::instance()->getCurrentScene()->setDirtyFlag(false);
    IoCmd::loadScene(path, false, false);
    ToonzScene *again = TApp::instance()->getCurrentScene()->getScene();
    TXshLevel *xl     = again->getLevelSet()->getLevel(used.toStdWString());
    TXshSimpleLevel *sl = xl ? xl->getSimpleLevel() : nullptr;
    const bool image = sl && sl->getFrameCount() > 0 &&
                       sl->getFrame(sl->getFirstFid(), false).getPointer();
    say(QString("%1 after saving and reopening «%2» has its drawing")
            .arg(image ? "ok" : "WRONG", used));
  }
  TApp::instance()->getCurrentScene()->setDirtyFlag(false);
  QTimer::singleShot(200, qApp, []() { _exit(0); });
}

// ── «opendirty» ──────────────────────────────────────────────────────────────
// The scene window (Cmd+L) must ask before it leaves a modified scene: every box
// is closed by the watchdog, which means Cancel, so the scene has to stay.
static void runOpenDirtyTest() {
  auto wait = [](int ms) {
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < ms) qApp->processEvents(QEventLoop::AllEvents, 50);
  };
  TSceneHandle *handle = TApp::instance()->getCurrentScene();
  auto report = [](const char *what, bool ok) {
    fprintf(stderr, "[ZTORY] opendirty: %s %s\n", ok ? "ok" : "WRONG", what);
    fflush(stderr);
  };
  auto clickScene = [&](StartupPopup *popup) {
    for (QListWidget *list : popup->findChildren<QListWidget *>())
      for (int i = 0; i < list->count(); i++)
        if (list->item(i)->data(Qt::UserRole).toString().endsWith(".tnz")) {
          QMetaObject::invokeMethod(popup, "onExistingSceneClicked",
                                    Q_ARG(int, i));
          return true;
        }
    return false;
  };
  wait(2500);
  fprintf(stderr, "[ZTORY] opendirty: just opened, dirty %d\n",
          handle->getDirtyFlag());
  StartupPopup *popup = new StartupPopup(StartupPopup::LoadMode);
  popup->show();
  wait(500);
  handle->setDirtyFlag(true);
  ToonzScene *before = handle->getScene();
  report("a scene to click", clickScene(popup));
  wait(500);
  report("modified scene kept", handle->getScene() == before);
  report("still marked as modified", handle->getDirtyFlag());

  const TFilePath project =
      TProjectManager::instance()->getCurrentProjectPath();
  for (QComboBox *box : popup->findChildren<QComboBox *>())
    if (box->count() > 1 && box->itemText(0) == "sandbox") {
      const int index = box->currentIndex();
      box->setCurrentIndex(index == 0 ? 1 : 0);
      wait(500);
      report("project box put back", box->currentIndex() == index);
    }
  report("project not changed",
         TProjectManager::instance()->getCurrentProjectPath() == project);
  report("scene kept", handle->getScene() == before && handle->getDirtyFlag());

  handle->setDirtyFlag(false);
  report("a scene to click", clickScene(popup));
  wait(1500);
  report("unmodified scene replaced", handle->getScene() != before);
  handle->setDirtyFlag(false);
  QTimer::singleShot(200, qApp, []() { _exit(0); });
}

// «sceneswitch»: opens the scenes of ZTORYC_TEST_SCENES (';' between them, of
// other projects too), then a new scene, then closes the app as ⌘Q does. The
// model holds the shot columns: none of the previous scene may stay behind.
static void runSceneSwitchTest(ZtoryModel *m) {
  auto check = [m](const QString &when) {
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < 2500) qApp->processEvents(QEventLoop::AllEvents, 50);
    TXsheet *top = TApp::instance()->getCurrentScene()->getScene()
                       ->getChildStack()->getTopXsheet();
    int columns = 0, stale = 0;
    for (int c = 0; c < top->getColumnCount(); c++)
      if (ZtoryShotOps::columnSubXsheet(top, c)) columns++;
    for (int i = 0; i < m->shotCount(); i++)
      if (!m->shotPtrForColumn(m->shot(i).xsheetColumn)) stale++;
    fprintf(stderr, "[ZTORY] sceneswitch: %s %s: %d shots, %d shot columns, %d stale\n",
            stale || m->shotCount() > columns ? "WRONG" : "ok", qPrintable(when),
            m->shotCount(), columns, stale);
    const NumberingConfig &cfg = m->numberingConfig();
    fprintf(stderr, "[ZTORY] sceneswitch: numbering '%s' step %d locked %d first '%s'\n",
            qPrintable(cfg.shotPrefix), cfg.step, cfg.storyboardLocked,
            m->shotCount() ? qPrintable(m->shot(0).shotLabel) : "-");
    fflush(stderr);
  };
  check("first");
  const QStringList scenes =
      qEnvironmentVariable("ZTORYC_TEST_SCENES").split(';', Qt::SkipEmptyParts);
  for (const QString &path : scenes) {
    TApp::instance()->getCurrentScene()->setDirtyFlag(false);
    const bool ok = IoCmd::loadScene(TFilePath(path.toStdWString()), false, false);
    check(QFileInfo(path).fileName() + (ok ? "" : " NOT LOADED"));
    // As Scene Type… does for a scene nobody classified.
    if (ok && qEnvironmentVariableIsSet("ZTORYC_TEST_DECLARE") &&
        !QFile::exists(ZtorySceneClass::sidecarFor(path))) {
      ZtorySceneClass::declareStoryboard(path, true);
      m->shotDocumentState().trackerOff = true;
      TApp::instance()->getCurrentScene()->notifySceneSwitched();
      check(QFileInfo(path).fileName() + " as a storyboard");
    }
  }
  TApp::instance()->getCurrentScene()->setDirtyFlag(false);
  IoCmd::newScene();
  check("new scene");
  TApp::instance()->getCurrentScene()->setDirtyFlag(false);
  fprintf(stderr, "[ZTORY] sceneswitch: closing\n");
  fflush(stderr);
  QTimer::singleShot(30000, qApp, []() {
    fprintf(stderr, "[ZTORY] sceneswitch: WRONG still open\n");
    fflush(stderr);
    _exit(3);
  });
  if (QWidget *w = TApp::instance()->getMainWindow()) w->close();
}

// «kitsupush»: single status changes sent as they are made, on the test project.
// ZTORYC_TEST_CHANGES: «sh010=WIP:hand;sh020=WIP:app;sh040=DONE:undo», on the
// Storyboard task.
static void runKitsuPushTest(ZtoryModel *m) {
  if (!kitsuTestProjectOk(m)) return;
  KitsuClient *k = KitsuClient::instance();
  k->useAccessTokenForTest(qEnvironmentVariable("ZTORYC_KITSU_TOKEN"));
  k->setAutoPushForTest(true);
  m->adoptKitsuLinkFolder();  // the copy sends as the original would
  const QStringList changes =
      qEnvironmentVariable("ZTORYC_TEST_CHANGES").split(';', Qt::SkipEmptyParts);
  QObject::connect(k, &KitsuClient::transitionPushed, qApp,
                   [](int, const QString &, const QString &task, int result, int,
                      const QString &msg) {
                     fprintf(stderr, "[ZTORY] kitsupush: %s result=%d %s\n",
                             qPrintable(task), result, qPrintable(msg));
                   });
  for (const QString &change : changes)
    for (const ProjectShot &ps : m->projectShots())
      if (ps.label == change.section('=', 0, 0)) {
        if (change.endsWith(":undo")) {
          // Done by hand readies the next task; taking both back must leave a
          // time only on the one that was set by hand.
          QVector<ZtoryTaskFlow::Change> made;
          ZtoryTaskFlow::setStatus(ZtoryTaskFlow::Entity::Shot, ps.uuid,
                                   ZtoryModel::kStoryboardTask, TaskStatus::Done,
                                   ZtoryTaskFlow::Origin::User, true, &made);
          ZtoryTaskFlow::revert(made);
          for (const ZtoryTaskFlow::Change &ch : made)
            fprintf(stderr, "[ZTORY] kitsupush: undo %s %s back=%d time=%d\n",
                    qPrintable(ps.label), qPrintable(ch.taskType),
                    m->taskStatusOf(0, ps.uuid, ch.taskType) == ch.from,
                    m->taskByHandAt(0, ps.uuid, ch.taskType).isValid());
          break;
        }
        const bool byHand = change.endsWith(":hand");
        const bool ok     = ZtoryTaskFlow::setStatus(
            ZtoryTaskFlow::Entity::Shot, ps.uuid, ZtoryModel::kStoryboardTask,
            ZtoryModel::taskStatusFromLabel(
                change.section('=', 1, 1).section(':', 0, 0)),
            byHand ? ZtoryTaskFlow::Origin::User : ZtoryTaskFlow::Origin::App);
        fprintf(stderr, "[ZTORY] kitsupush: %s set=%d\n", qPrintable(change), ok);
        break;
      }
  QTimer::singleShot(8000, qApp, [m]() {
    for (const ProjectShot &ps : m->projectShots())
      fprintf(stderr, "[ZTORY] kitsupush: after %s Storyboard=%s\n",
              qPrintable(ps.label),
              qPrintable(ZtoryModel::taskStatusLabel(m->taskStatusOf(
                  0, ps.uuid, ZtoryModel::kStoryboardTask))));
    fflush(stderr);
    _exit(0);
  });
}

static void ztoryArmSceneTest() {
  QString action = qEnvironmentVariable("ZTORYC_SCENETEST");
  if (action.isEmpty()) return;
  QTimer *poll = new QTimer(qApp);
  poll->setInterval(500);
  QObject::connect(poll, &QTimer::timeout, qApp, [poll, action]() {
    TApp *app = TApp::instance();
    if (!app || !app->getCurrentScene()) return;
    ToonzScene *scene = app->getCurrentScene()->getScene();
    if (!scene || scene->isUntitled()) return;
    poll->stop();
    QTimer::singleShot(6000, qApp, [action]() {
      ZtoryModel *m = ZtoryModel::instance();
      fprintf(stderr, "[ZTORY] scenetest: role=%s shots=%d assets=%d\n",
              m->shotDocumentState().isShotScene ? "shot"
              : m->shotDocumentState().isCharacterScene ? "character"
              : m->shotDocumentState().isPlainScene     ? "plain"
              : m->shotDocumentState().unclassified     ? "unclassified"
                                                        : "storyboard",
              (int)m->projectShots().size(), (int)m->assets().size());
      // ZTORYC_SCENETEST_SUBSCENE=<.tnz>: load it as a sub-scene first, as
      // File > Load As Sub-Scene does (a character brought into a shot).
      const QString sub = qEnvironmentVariable("ZTORYC_SCENETEST_SUBSCENE");
      if (!sub.isEmpty()) {
        const bool ok = IoCmd::loadSubScene(TFilePath(sub.toStdWString()));
        fprintf(stderr, "[ZTORY] scenetest: loaded sub-scene %s: %s\n",
                qPrintable(sub), ok ? "ok" : "FAILED");
      }
      {  // the sub-scenes in the cast, by name, and the current xsheet
        ToonzScene *sc = TApp::instance()->getCurrentScene()->getScene();
        QStringList subs;
        TLevelSet *ls = sc->getLevelSet();
        for (int i = 0; i < ls->getLevelCount(); i++)
          if (ls->getLevel(i) && ls->getLevel(i)->getChildLevel())
            subs << QString::fromStdWString(ls->getLevel(i)->getName());
        TXsheet *cur = TApp::instance()->getCurrentXsheet()->getXsheet();
        std::function<void(TXsheet *, int)> tree = [&](TXsheet *x, int d) {
          if (!x || d > 6) return;
          for (int c = 0; c < x->getColumnCount(); c++) {
            int r0 = 0, r1 = -1;
            x->getCellRange(c, r0, r1);
            QSet<TXshLevel *> done;
            for (int r = r0; r <= r1; r++) {
              const TXshCell cell = x->getCell(r, c);
              if (!cell.m_level || done.contains(cell.m_level.getPointer())) continue;
              done.insert(cell.m_level.getPointer());
              if (TXshChildLevel *cl = cell.m_level->getChildLevel()) {
                fprintf(stderr, "[ZTORY] scenetest:   tree %s[col %d] %s\n",
                        qPrintable(QString(d * 2, ' ')), c,
                        qPrintable(QString::fromStdWString(cell.m_level->getName())));
                tree(cl->getXsheet(), d + 1);
              }
            }
          }
        };
        tree(cur, 0);
        if (cur)
          for (int c = 0; c < cur->getColumnCount(); c++) {
            int r0 = 0, r1 = -1;
            cur->getCellRange(c, r0, r1);
            const TXshCell cell = cur->getCell(r0, c);
            fprintf(stderr, "[ZTORY] scenetest:   column %d rows %d-%d: %s\n", c, r0, r1,
                    cell.m_level ? qPrintable(QString::fromStdWString(cell.m_level->getName()))
                                 : "(empty)");
          }
        for (const QString &n : subs) {
          MouthMap lm;
          QString who;
          const bool ok = ZtoryMouthLibrary::libraryMapForSubScene(sc, n, &lm, &who);
          fprintf(stderr, "[ZTORY] scenetest:   library of '%s': %s %s %d sets\n",
                  qPrintable(n), ok ? "yes" : "no", qPrintable(who),
                  (int)lm.sets.size());
        }
        fprintf(stderr, "[ZTORY] scenetest: sub-scenes in cast: %s | current xsheet is top: %s, %d columns\n",
                qPrintable(subs.join(",")),
                cur == sc->getChildStack()->getTopXsheet() ? "yes" : "no",
                cur ? cur->getColumnCount() : -1);
      }
      {  // the characters the mouth windows would offer
        const MouthCharacters mc = ZtoryMouthApply::characters(
            TApp::instance()->getCurrentScene()->getScene());
        for (const QString &k : mc.keys) {
          int n = 0;
          for (auto it = mc.groupOf.constBegin(); it != mc.groupOf.constEnd(); ++it)
            if (it.value() == k) n++;
          fprintf(stderr, "[ZTORY] scenetest: character '%s' (key '%s'%s): %d levels\n",
                  qPrintable(mc.labels.value(k)), qPrintable(k),
                  mc.fromLibrary(k) ? ", library" : "", n);
        }
      }
      // The mouth targets the lip sync popup would offer here.
      for (const MouthApplyTarget &t : ZtoryMouthApply::findTargets(
               TApp::instance()->getCurrentScene()->getScene())) {
        QStringList names;
        for (const MouthSet &ms : t.map.sets) names << ms.name;
        fprintf(stderr, "[ZTORY] scenetest: mouths '%s' sub='%s' from='%s' %d sets: %s\n",
                qPrintable(t.label), qPrintable(t.subScene),
                qPrintable(t.fromCharacter), (int)t.map.sets.size(),
                qPrintable(names.join(",")));
      }
      // «switchsave:<other project .xml>»: the review's I-1 (2026-10-13).
      // The project is switched as «Set as current project» does, with no
      // scene of it opened, then an edit is saved as the Production panel
      // would.  Does the memory follow the switch, or is the save refused?
      if (action.startsWith("switchsave:")) {
        fprintf(stderr, "[ZTORY] scenetest: before switch: db=%s title='%s'\n",
                qPrintable(m->projectDbPath()), qPrintable(m->title()));
        TProjectManager::instance()->setCurrentProjectPath(
            TFilePath(action.mid(11).toStdWString()));
        QTimer::singleShot(1500, qApp, [m]() {
          fprintf(stderr, "[ZTORY] scenetest: after switch: db=%s title='%s'\n",
                  qPrintable(m->projectDbPath()), qPrintable(m->title()));
          m->setTitle(m->title() + " [switchsave]");
          m->saveProjectDb();
          fprintf(stderr, "[ZTORY] scenetest: switchsave done\n");
          fflush(stderr);
          QTimer::singleShot(1000, qApp, []() { _exit(0); });
        });
        return;
      }
      // «markmouth:<sub-scene>:<character>»: what «Mark as Mouth Column…»
      // writes, on a copy — then the file is read back: the marks AND every
      // set must be there.
      if (action.startsWith("markmouth:")) {
        // markmouth:<sub>:<character>:<character scene .tnz> — the scene is
        // read from its file, not opened (opening a character scene from the
        // command line stops on the startup window).
        const QStringList parts = action.mid(10).split(':');
        ToonzScene libScene;
        libScene.loadTnzFile(TFilePath(parts.value(2).toStdWString()));
        ToonzScene *sc = &libScene;
        const TFilePath owner = TFilePath(parts.value(2).toStdWString());
        TXsheet *subXsh = nullptr;
        TLevelSet *ls = sc->getLevelSet();
        for (int i = 0; i < ls->getLevelCount() && !subXsh; i++)
          if (ls->getLevel(i) && ls->getLevel(i)->getChildLevel() &&
              QString::fromStdWString(ls->getLevel(i)->getName()) == parts.value(0))
            subXsh = ls->getLevel(i)->getChildLevel()->getXsheet();
        QSet<QString> before;
        ZtoryMouthMap::mappedSubScenes(owner, &before);
        MouthMap setsBefore;
        ZtoryMouthMap::load(owner, parts.value(0), setsBefore);
        MouthColumnTag tag;
        tag.subScene  = parts.value(0);
        tag.id        = "test";
        tag.character = parts.value(1);
        tag.files     = ZtoryMouthLibrary::drawingFingerprint(subXsh);
        QVector<MouthColumnTag> tags{tag};
        QString why;
        const bool ok = subXsh && ZtoryMouthMap::saveColumnTags(owner, tags, &why);
        QSet<QString> after;
        ZtoryMouthMap::mappedSubScenes(owner, &after);
        MouthMap setsAfter;
        ZtoryMouthMap::load(owner, parts.value(0), setsAfter);
        QVector<MouthColumnTag> back;
        ZtoryMouthMap::loadColumnTags(owner, &back);
        fprintf(stderr, "[ZTORY] scenetest: markmouth %s: %s %s | %d files | sub-scenes with sets %d -> %d | sets of it %d -> %d | marks read back %d\n",
                qPrintable(parts.value(0)), ok ? "saved" : "FAILED", qPrintable(why),
                (int)tag.files.size(), (int)before.size(), (int)after.size(),
                (int)setsBefore.sets.size(), (int)setsAfter.sets.size(), (int)back.size());
        fflush(stderr);
        QTimer::singleShot(500, qApp, []() { _exit(0); });
        return;
      }
      // «palettecycle»: the Windows crash of 2026-10-15 (0.17.1). The level
      // palette viewer shows the DEFAULT vector palette (empty column,
      // autocreate), then another one, then the default again — what entering
      // shots from the Animatic does. The default palettes are never
      // ref-counted: a viewer that holds and drops one deletes it.
      if (action == "palettecycle") {
        PaletteController *pc = TApp::instance()->getPaletteController();
        TPalette *def   = pc->getDefaultPalette(PLI_XSHLEVEL);
        TPalette *other = pc->getDefaultPalette(TZP_XSHLEVEL);
        fprintf(stderr, "[ZTORY] scenetest: palettecycle default refcount=%d\n",
                def ? def->getRefCount() : -1);
        QWidget host;  // the viewer reads its parent's width
        host.resize(400, 300);
        auto *pv = new PaletteViewerGUI::PageViewer(&host);
        pv->setPage(def ? def->getPage(0) : nullptr);
        pv->setPage(other ? other->getPage(0) : nullptr);
        delete pv;
        // Read it back: freed, MallocScribble makes this garbage or a crash.
        fprintf(stderr, "[ZTORY] scenetest: palettecycle default after: name='%s'\n",
                def ? qPrintable(QString::fromStdWString(def->getPaletteName())) : "-");
        fflush(stderr);
        QTimer::singleShot(500, qApp, []() { _exit(0); });
        return;
      }
      // «automatte:<col>:<gap>[:<png>]»: Generate Auto-Matte on a column of
      // the current xsheet, with no dialog; the first matte frame is written
      // as a PNG (matte white over the drawing's ink), then undo and redo
      // must give back the same columns.  Nothing is saved.
      if (action.startsWith("automatte:")) {
        const QStringList p = action.mid(10).split(':');
        TXsheet *xsh = TApp::instance()->getCurrentXsheet()->getXsheet();
        int col = p.value(0).toInt();
        const int gap = p.value(1, "6").toInt();
        if (p.value(0) == "synth") {
          // A vector level made here: a ring open on the right (an 8-unit
          // gap) and an open stroke inside it, on two frames.
          ToonzScene *sc = TApp::instance()->getCurrentScene()->getScene();
          TXshSimpleLevel *vl =
              sc->createNewLevel(PLI_XSHLEVEL, L"synthring")->getSimpleLevel();
          vl->setPalette(TApp::instance()->getPaletteController()
                             ->getDefaultPalette(PLI_XSHLEVEL)->clone());
          col = xsh->getFirstFreeColumnIndex();
          for (int fr = 1; fr <= 2; fr++) {
            TVectorImageP vi = new TVectorImage();
            std::vector<TThickPoint> ring, inner;
            const double R = 100 + 20 * fr;
            for (int i = 0; i <= 64; i++) {
              const double a = 0.08 + i * (2 * M_PI - 0.16) / 64;
              ring.push_back(TThickPoint(R * cos(a), R * sin(a), 2));
            }
            for (int i = 0; i <= 8; i++)
              inner.push_back(TThickPoint(-40 + 10 * i, 20 * sin(i * 0.8), 2));
            TStroke *s1 = TStroke::interpolate(ring, 0.5, false);
            TStroke *s2 = TStroke::interpolate(inner, 0.5, false);
            s1->setStyle(1), s2->setStyle(1);
            vi->addStroke(s1), vi->addStroke(s2);
            vi->setPalette(vl->getPalette());
            vl->setFrame(TFrameId(fr), vi);
            xsh->setCell(fr - 1, col, TXshCell(vl, TFrameId(fr)));
          }
        }
        const int cols0 = xsh->getColumnCount();
        const QString name = ZtoryAutoMatte::generateForTest(xsh, col, gap);
        const int cols1 = xsh->getColumnCount();
        TXshSimpleLevel *ml = nullptr, *src = nullptr;
        int r0 = 0, r1 = -1, cells = 0;
        xsh->getCellRange(col, r0, r1);
        for (int r = r0; r <= r1; r++) {
          const TXshCell a = xsh->getCell(r, col), b = xsh->getCell(r, col + 1);
          if (!a.isEmpty() && a.m_level) ml = a.m_level->getSimpleLevel(), cells++;
          if (!b.isEmpty() && b.m_level && !src) src = b.m_level->getSimpleLevel();
        }
        const TStageObjectId parent =
            xsh->getStageObjectParent(TStageObjectId::ColumnId(col));
        long long mattepx = 0;
        if (ml) {
          std::vector<TFrameId> fids;
          ml->getFids(fids);
          TToonzImageP ti;
          if (!fids.empty()) ti = ml->getFrame(fids[0], false);
          if (ti) {
            TRasterCM32P ras = ti->getCMapped();
            QImage img(ras->getLx(), ras->getLy(), QImage::Format_RGB32);
            for (int y = 0; y < ras->getLy(); y++)
              for (int x = 0; x < ras->getLx(); x++) {
                const bool on = ras->pixels(y)[x].getPaint() != 0;
                mattepx += on;
                img.setPixel(x, ras->getLy() - 1 - y, on ? 0xffffffff : 0xff202020);
              }
            if (!p.value(2).isEmpty()) img.save(p.value(2));
          }
          fprintf(stderr, "[ZTORY] scenetest: automatte '%s' frames=%d size=%dx%d first-frame matte px=%lld\n",
                  qPrintable(name), (int)fids.size(), ti ? ti->getSize().lx : 0,
                  ti ? ti->getSize().ly : 0, mattepx);
        }
        fprintf(stderr, "[ZTORY] scenetest: automatte columns %d -> %d, matte cells %d, source below=%s, parent=%s\n",
                cols0, cols1, cells,
                src ? qPrintable(QString::fromStdWString(src->getName())) : "-",
                parent.toString().c_str());
        TUndoManager::manager()->undo();
        const int cols2 = xsh->getColumnCount();
        TUndoManager::manager()->redo();
        fprintf(stderr, "[ZTORY] scenetest: automatte undo -> %d columns, redo -> %d columns\n",
                cols2, xsh->getColumnCount());
        fflush(stderr);
        QTimer::singleShot(500, qApp, []() { _exit(0); });
        return;
      }
      // «excludehidden[:save]»: the Board's «Exclude Hidden Columns» with no
      // dialog, then undo and redo; every step prints the panels and a digest
      // of their texts, so before and after the undo can be compared.
      if (action.startsWith("excludehidden")) {
        auto print = [m](const char *when) {
          int panels = 0;
          QCryptographicHash texts(QCryptographicHash::Sha1);
          QStringList counts;
          for (int i = 0; i < m->shotCount(); i++) {
            panels += (int)m->shot(i).panels.size();
            counts << QString("%1=%2").arg(m->shot(i).label())
                          .arg(m->shot(i).panels.size());
            for (const PanelData &pd : m->shot(i).panels)
              texts.addData(QString("%1|%2|%3|%4\n").arg(pd.startFrame)
                                .arg(pd.dialog, pd.action, pd.notes).toUtf8());
          }
          fprintf(stderr, "[ZTORY] scenetest: %s panels=%d texts=%s | %s\n",
                  when, panels, texts.result().toHex().left(10).constData(),
                  qPrintable(counts.join(' ')));
        };
        print("start");
        const int marked = ZtoryPanelExclude::excludeHiddenForTest();
        fprintf(stderr, "[ZTORY] scenetest: marked %d columns\n", marked);
        print("excluded");
        if (marked) {
          TUndoManager::manager()->undo();
          print("undo");
          TUndoManager::manager()->redo();
          print("redo");
        }
        // «excludehidden:inside»: the column menu's item from inside sh030,
        // the eye switched on and off, a folder, then a merge.
        if (action.endsWith(":inside")) {
          // Texts written after the command, in the first and last panel of
          // sh030: they stay after the undo and after the redo.
          auto written = [m](const char *when) {
            int found = 0;
            for (const PanelData &p : m->shot(2).panels)
              found += p.dialog.count("WRITTEN LATER") +
                       p.notes.count("LATER NOTE");
            fprintf(stderr, "[ZTORY] scenetest: later texts %s: %d of 2 (%d panels)\n",
                    when, found, (int)m->shot(2).panels.size());
          };
          ShotData &typed = m->shot(2);
          const QString oldDialog = typed.panels.front().dialog,
                        oldNotes  = typed.panels.back().notes;
          typed.panels.front().dialog = "WRITTEN LATER";
          typed.panels.back().notes   = "LATER NOTE";
          m->notifyShotEdited(&typed);
          written("typed");
          TUndoManager::manager()->undo();
          written("undo");
          TUndoManager::manager()->redo();
          written("redo");
          m->shot(2).panels.front().dialog = oldDialog;
          m->shot(2).panels.back().notes   = oldNotes;
          m->notifyShotEdited(&m->shot(2));
          TUndoManager::manager()->undo();
          TApp *app = TApp::instance();
          TXsheet *top = app->getCurrentXsheet()->getXsheet();
          const int shotCol = m->shot(2).xsheetColumn;
          int r0 = 0, r1 = 0;
          top->getColumn(shotCol)->getRange(r0, r1);
          app->getCurrentColumn()->setColumnIndex(shotCol);
          app->getCurrentFrame()->setFrame(r0);
          ztoryOpenSubXsheet();
          TXsheet *xsh = app->getCurrentXsheet()->getXsheet();
          auto toggle = [&](int c) {
            QMenu menu;
            ZtoryPanelExclude::addColumnActions(&menu, xsh, c);
            if (menu.actions().isEmpty()) return QString("no item");
            QAction *a = menu.actions().first();
            const QString text = QString("%1 checked=%2 enabled=%3").arg(a->text())
                                     .arg(a->isChecked()).arg(a->isEnabled());
            a->trigger();
            return text;
          };
          for (int c = 0; c < xsh->getColumnCount(); c++) {
            if (!xsh->getColumn(c) || xsh->getColumn(c)->isEmpty() ||
                xsh->getColumn(c)->isCamstandVisible())
              continue;
            const QString text = toggle(c);
            print(qPrintable(QString("inside=%1 col %2 [%3]")
                                 .arg(xsh != top).arg(c).arg(text)));
          }
          TUndoManager::manager()->undo();
          print("inside, undo one");
          TUndoManager::manager()->redo();
          for (int c = 0; c < xsh->getColumnCount(); c++)
            if (xsh->getColumn(c))
              xsh->getColumn(c)->setCamstandVisible(
                  !xsh->getColumn(c)->isCamstandVisible(false));
          emit m->panelRulesChanged({shotCol});
          print("every eye switched");
          while (m->shot(2).panels.size() < 21 &&
                 TUndoManager::manager()->undo()) {}
          print("inside, all undone");
          const int folderId = xsh->getNewFolderId(), last = xsh->getColumnCount();
          for (int c = 0; c < last; c++)
            if (xsh->getColumn(c) && !xsh->getColumn(c)->isEmpty())
              xsh->getColumn(c)->setFolderId(folderId);
          xsh->insertColumn(last, TXshColumn::eFolderType);
          xsh->getColumn(last)->getFolderColumn()->setFolderColumnFolderId(folderId);
          const QString folder = toggle(last), child = toggle(0);
          print(qPrintable("all in a folder [" + folder + "] child [" + child + "]"));
          fprintf(stderr, "[ZTORY] scenetest: child excluded=%d own=%d\n",
                  xsh->getColumn(0)->isExcludedFromPanels(),
                  xsh->getColumn(0)->isExcludedFromPanels(false));
          ZtoryShotOps::closeSubScenes();
          ZtoryBoardSnap before = ztoryCaptureShotSnapshot();
          ZtoryShotOps::mergeShotColumns(
              {m->shot(1).xsheetColumn, m->shot(2).xsheetColumn}, &before);
          m->resequenceXsheet();
          print("sh020 merged with sh030");
        }
        if (action.endsWith(":save")) {
          const bool ok = IoCmd::saveAll();
          fprintf(stderr, "[ZTORY] scenetest: %s\n", ok ? "saved" : "FAILED");
        }
        fflush(stderr);
        QTimer::singleShot(3000, qApp, []() { _exit(0); });
        return;
      }
      // «mergecolumns»: the state of every column of sh020 and sh030, then of
      // the shot they become, then after the undo.  Nothing is saved.
      if (action == "mergecolumns") {
        // |row|: the frame of the sub-scene to look at; its picture is kept.
        auto print = [m](const char *when, int shot, int row) {
          ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
          TXsheet *top  = TApp::instance()->getCurrentXsheet()->getXsheet();
          const int col = m->shot(shot).xsheetColumn;
          int r0 = 0, r1 = 0;
          top->getColumn(col)->getRange(r0, r1);
          TXsheet *xsh = top->getCell(r0, col).m_level->getChildLevel()->getXsheet();
          TRaster32P ras(960, 540);
          ras->fill(TPixel32::White);
          scene->renderFrame(ras, row, xsh);
          ras->lock();
          QImage((const uchar *)ras->getRawData(), 960, 540, ras->getWrap() * 4,
                 QImage::Format_ARGB32_Premultiplied)
              .mirrored()
              .save(QString("%1/%2_%3.png")
                        .arg(QString::fromLocal8Bit(qgetenv("ZTORYC_TESTDIR")))
                        .arg(when)
                        .arg(m->shot(shot).label()));
          ras->unlock();
          for (int c = 0; c < xsh->getColumnCount(); c++) {
            TXshColumn *cc = xsh->getColumn(c);
            if (!cc || cc->isEmpty()) continue;
            TStageObject *obj = xsh->getStageObject(TStageObjectId::ColumnId(c));
            fprintf(stderr,
                    "[ZTORY] scenetest: %s %s col %d '%s' eye=%d preview=%d "
                    "opacity=%d lock=%d mask=%d filter=%d parent=%s x=%.2f "
                    "scale=%.2f cx=%.2f folder=%d\n",
                    when, qPrintable(m->shot(shot).label()), c,
                    obj->getName().c_str(), cc->isCamstandVisible(),
                    cc->isPreviewVisible(), cc->getOpacityAt(row), cc->isLocked(),
                    cc->isMask(), cc->getColorFilterId(),
                    obj->getParent().toString().c_str(),
                    obj->getParam(TStageObject::T_X, row),
                    obj->getParam(TStageObject::T_Scale, row),
                    obj->getCenter(row).x, cc->folderDepth());
          }
        };
        // Every channel of the columns from |firstCol| and of the camera, frame
        // by frame: the cut keys must not change any movement.
        typedef std::vector<std::vector<double>> Curves;
        auto curves = [m](int shot, int firstCol, int colCount, int from,
                          int count) {
          TXsheet *top  = TApp::instance()->getCurrentXsheet()->getXsheet();
          const int col = m->shot(shot).xsheetColumn;
          int r0 = 0, r1 = 0;
          top->getColumn(col)->getRange(r0, r1);
          TXsheet *xsh = top->getCell(r0, col).m_level->getChildLevel()->getXsheet();
          if (colCount < 0) colCount = xsh->getColumnCount() - firstCol;
          Curves out;
          for (int c = 0; c <= colCount; c++) {
            TStageObject *obj = xsh->getStageObject(
                c == colCount ? TStageObjectId::CameraId(0)
                              : TStageObjectId::ColumnId(firstCol + c));
            for (int ch = 0; ch < TStageObject::T_ChannelCount; ch++) {
              std::vector<double> row;
              for (int f = 0; f < count; f++)
                row.push_back(obj->getParam((TStageObject::Channel)ch, from + f));
              out.push_back(row);
            }
          }
          return out;
        };
        auto compare = [](const char *what, const Curves &a, const Curves &b) {
          int changed = 0;
          double worst = 0;
          for (size_t i = 0; i < a.size() && i < b.size(); i++) {
            double d = 0;
            for (size_t f = 0; f < a[i].size(); f++)
              d = std::max(d, std::abs(a[i][f] - b[i][f]));
            if (d > 1e-6) changed++;
            worst = std::max(worst, d);
          }
          fprintf(stderr,
                  "[ZTORY] scenetest: curves %s: %d of %d changed (sizes %d %d), "
                  "worst %g\n",
                  what, changed, (int)a.size(), (int)a.size(), (int)b.size(),
                  worst);
        };
        fprintf(stderr, "[ZTORY] scenetest: curves auto bezier keys %d\n",
                Preferences::instance()->isAutoBezierKeysEnabled());
        // What the scene does not have: an unkeyed position, scale and centre,
        // an animated opacity, a locked column.
        {
          TXsheet *top = TApp::instance()->getCurrentXsheet()->getXsheet();
          int r0 = 0, r1 = 0;
          top->getColumn(m->shot(2).xsheetColumn)->getRange(r0, r1);
          TXsheet *xsh = top->getCell(r0, m->shot(2).xsheetColumn)
                             .m_level->getChildLevel()->getXsheet();
          TStageObject *obj = xsh->getStageObject(TStageObjectId::ColumnId(4));
          obj->getParam(TStageObject::T_X)->setDefaultValue(1.5);
          obj->getParam(TStageObject::T_Scale)->setDefaultValue(0.8);
          obj->setCenterAndOffset(TPointD(0.5, 0), TPointD(0.5, 0));
          xsh->getColumn(5)->getOpacityCurve()->setValue(0, 0.3);
          xsh->getColumn(5)->getOpacityCurve()->setValue(40, 1.0);
          xsh->getColumn(7)->lock(true);
          // a movement that stops dead, arriving at speed
          TDoubleParam *rot = obj->getParam(TStageObject::T_Angle);
          TDoubleKeyframe key;
          key.m_frame = 10;
          key.m_type  = TDoubleKeyframe::SpeedInOut;
          rot->setKeyframe(key);
          key.m_frame   = 30;
          key.m_value   = 45;
          key.m_speedIn = TPointD(-6, -20);
          key.m_linkedHandles = true;
          rot->setKeyframe(key);
        }
        int first0 = 0, first1 = 0;
        TApp::instance()->getCurrentXsheet()->getXsheet()
            ->getColumn(m->shot(1).xsheetColumn)->getRange(first0, first1, true);
        const int joint = first1 - first0 + 1;
        const int second = m->shot(2).panels.empty() ? 0 : [m]() {
          int a = 0, b = 0;
          TApp::instance()->getCurrentXsheet()->getXsheet()
              ->getColumn(m->shot(2).xsheetColumn)->getRange(a, b, true);
          return b - a + 1;
        }();
        const Curves a = curves(1, 0, -1, 0, joint);
        const Curves b = curves(2, 0, -1, 0, second);
        const int aCols = (int)a.size() / TStageObject::T_ChannelCount - 1;
        const int bCols = (int)b.size() / TStageObject::T_ChannelCount - 1;
        print("before", 1, 20);
        print("before", 2, 20);
        ZtoryBoardSnap before = ztoryCaptureShotSnapshot();
        std::vector<TXshLevelP> removed = ZtoryShotOps::mergeShotColumns(
            {m->shot(1).xsheetColumn, m->shot(2).xsheetColumn}, &before);
        m->resequenceXsheet();
        print("first", 1, 20);
        print("merged", 1, joint + 20);
        compare("merge, first shot", a, curves(1, 0, aCols, 0, joint));
        compare("merge, second shot", b, curves(1, aCols, bCols, joint, second));
        UndoBoardState(nullptr, "merge", before, ztoryCaptureShotSnapshot(),
                       removed).undo();
        print("undo", 1, 20);
        print("undo", 2, 20);
        compare("merge undone, first", a, curves(1, 0, -1, 0, joint));
        compare("merge undone, second", b, curves(2, 0, -1, 0, second));
        QWidget *animatic = nullptr;
        for (QWidget *w : QApplication::allWidgets())
          if (w->inherits("ZtoryAnimaticPanel")) animatic = w;
        for (int shot : {1, 2}) {
          // in memory only; the undo below brings the lock back
          m->shotDocumentState().animaticVideoLocked = false;
          const Curves whole = shot == 1 ? a : b;
          const int length = shot == 1 ? joint : second, cut = length * 2 / 5;
          const int col = m->shot(shot).xsheetColumn, count = m->shotCount();
          int r0 = 0, r1 = 0;
          TApp::instance()->getCurrentXsheet()->getXsheet()->getColumn(col)
              ->getRange(r0, r1);
          const bool ok =
              animatic && QMetaObject::invokeMethod(animatic, "onRazorRequested",
                                                    Q_ARG(int, col),
                                                    Q_ARG(int, r0 + cut));
          fprintf(stderr, "[ZTORY] scenetest: curves razor sent %d, shots %d -> %d\n",
                  ok, count, m->shotCount());
          if (m->shotCount() != count + 1) continue;
          Curves head = whole, tail = whole;
          for (auto &row : head) row.resize(cut);
          for (auto &row : tail) row.erase(row.begin(), row.begin() + cut);
          compare("razor, first half", head, curves(shot, 0, -1, 0, cut));
          compare("razor, second half", tail,
                  curves(shot + 1, 0, -1, 0, length - cut));
          TUndoManager::manager()->undo();
          compare("razor undone", whole, curves(shot, 0, -1, 0, length));
        }
        fflush(stderr);
        QTimer::singleShot(500, qApp, []() { _exit(0); });
        return;
      }
      // «dissolveops»: Razor and Merge on shots with cross-dissolves.  What the
      // film shows, frame by frame, must not change; nothing is saved.
      if (action == "dissolveops") {
        runDissolveOpsTest(m);
        fflush(stderr);
        QTimer::singleShot(500, qApp, []() { _exit(0); });
        return;
      }
      if (action.startsWith("exportselected:") ||
          action.startsWith("exportrange:")) {
        runExportSelectedTest(m, action.mid(action.indexOf(':') + 1),
                              action.startsWith("exportselected:"));
        fflush(stderr);
        QTimer::singleShot(500, qApp, []() { _exit(0); });
        return;
      }
      if (action.startsWith("layoutmatte:")) {
        runLayoutMatteTest(m, action.mid(action.indexOf(':') + 1));
        fflush(stderr);
        QTimer::singleShot(500, qApp, []() { _exit(0); });
        return;
      }
      if (action.startsWith("panelsections:")) {
        runPanelSectionsTest(m, action.mid(action.indexOf(':') + 1));
        fflush(stderr);
        QTimer::singleShot(500, qApp, []() { _exit(0); });
        return;
      }
      if (action == "kitsusync") {
        runKitsuSyncTest(m);  // exits by itself when the Sync ends
        return;
      }
      if (action == "kitsupush") {
        runKitsuPushTest(m);  // exits by itself
        return;
      }
      if (action == "kitsuupload") {
        runKitsuUploadTest(m);  // exits by itself when the upload ends
        return;
      }
      if (action == "sceneswitch") {
        runSceneSwitchTest(m);  // closes the app by itself
        return;
      }
      if (action == "drift") {
        runDriftTest(m);
        fflush(stderr);
        QTimer::singleShot(500, qApp, []() { _exit(0); });
        return;
      }
      if (action == "paneltrim") {
        runPanelTrimTest(m);
        fflush(stderr);
        QTimer::singleShot(500, qApp, []() { _exit(0); });
        return;
      }
      if (action == "panelduration") {
        runPanelDurationTest(m);
        fflush(stderr);
        QTimer::singleShot(500, qApp, []() { _exit(0); });
        return;
      }
      if (action == "matchcontent") {
        runMatchContentTest(m);
        fflush(stderr);
        QTimer::singleShot(500, qApp, []() { _exit(0); });
        return;
      }
      // «panelcount»: the panels of every shot as opened, then counted again.
      if (action == "panelcount") {
        auto print = [m](const char *when) {
          int panels = 0;
          QStringList counts;
          for (int i = 0; i < m->shotCount(); i++) {
            panels += (int)m->shot(i).panels.size();
            counts << QString("%1=%2").arg(m->shot(i).label())
                          .arg(m->shot(i).panels.size());
          }
          fprintf(stderr, "[ZTORY] scenetest: panelcount %s %d %s\n", when,
                  panels, qPrintable(counts.join(' ')));
        };
        print("opened");
        QVector<int> cols;
        for (int i = 0; i < m->shotCount(); i++) cols << m->shot(i).xsheetColumn;
        emit m->panelRulesChanged(cols);
        QTimer::singleShot(1000, qApp, [print]() {
          print("counted");
          fflush(stderr);
          _exit(0);
        });
        return;
      }
      // «opendissolve:<shot>:<frames>»: the cross-dissolve after that shot (from
      // 0), as dragging the cut does; the app stays open for a test by hand.
      if (action.startsWith("opendissolve:")) {
        const int shot = action.section(':', 1, 1).toInt();
        const int rows = action.section(':', 2, 2).toInt();
        for (QWidget *w : QApplication::allWidgets())
          if (w->inherits("ZtoryAnimaticPanel") && shot >= 0 &&
              shot + 1 < m->shotCount()) {
            QMetaObject::invokeMethod(w, "onTransitionChanged",
                                      Q_ARG(int, m->shot(shot).xsheetColumn),
                                      Q_ARG(int, m->shot(shot + 1).xsheetColumn),
                                      Q_ARG(int, rows));
            break;
          }
        printDissolveState("by hand", filmFrames());
        fflush(stderr);
        return;
      }
      if (action == "exportshots") {
        runExportShotsTest();
        return;
      }
      if (action.startsWith("breakdownexport:")) {
        runBreakdownExportTest(action.mid(16));
        return;
      }
      if (action == "opendirty") {
        runOpenDirtyTest();
        return;
      }
      if (action == "shotprefix") {
        runShotPrefixTest();
        return;
      }
      if (action == "probe") {  // look only: nothing is written
        fprintf(stderr, "[ZTORY] scenetest: probe done\n");
        fflush(stderr);
        QTimer::singleShot(500, qApp, []() { _exit(0); });
        return;
      }
      m->saveProjectDb();
      TApp::instance()->getCurrentScene()->setDirtyFlag(true);
      bool ok = action.startsWith("saveas:")
                    ? IoCmd::saveScene(TFilePath(action.mid(7).toStdWString()), 0)
                    : IoCmd::saveAll();
      fprintf(stderr, "[ZTORY] scenetest: %s %s\n", qPrintable(action),
              ok ? "saved" : "FAILED");
      fflush(stderr);
      QTimer::singleShot(3000, qApp, []() { _exit(0); });
    });
  });
  poll->start();
}
Q_COREAPP_STARTUP_FUNCTION(ztoryArmSceneTest)
