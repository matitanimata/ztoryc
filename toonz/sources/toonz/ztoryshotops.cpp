#include "ztoryshotops.h"
#include "ztorystoryboardlock.h"
#include "columncommand.h"
#include "subscenecommand.h"  // ztorySetShotRange
#include "toonzqt/menubarcommand.h"

#include "tapp.h"
#include "tstroke.h"
#include "toonz/tstageobjectspline.h"
#include "toonz/toonzscene.h"
#include "toonz/childstack.h"
#include "toonz/txsheet.h"
#include "toonz/txsheethandle.h"
#include "toonz/tscenehandle.h"
#include "toonz/tcolumnhandle.h"
#include "toonz/tframehandle.h"
#include "toonz/txshlevelcolumn.h"
#include "toonz/txshleveltypes.h"
#include "toonz/txshchildlevel.h"
#include "toonz/levelset.h"

#include <functional>
#include "toonz/sceneproperties.h"
#include "toonz/tstageobject.h"
#include "toonz/tstageobjecttree.h"
#include "toonz/tstageobjectid.h"
#include "toonz/tcamera.h"
#include "toonzqt/stageobjectsdata.h"
#include "toonz/fxdag.h"
#include "toonz/tcolumnfxset.h"
#include "toonz/tcolumnfx.h"
#include "toonz/txshcell.h"
#include "toonz/txshcolumn.h"
#include "toonz/txshsoundtextcolumn.h"
#include "toonz/txshsoundtextlevel.h"

#include "tfx.h"
#include "tfxattributes.h"
#include "tparamcontainer.h"
#include "tdoubleparam.h"
#include "tdoublekeyframe.h"

#include <QApplication>
#include <QMessageBox>
#include <QTimer>

#include <algorithm>
#include <set>
#include <string>

namespace ZtoryShotOps {

void syncChildCameraToMain(TXsheet *parentXsh, TXshChildLevel *cl) {
  if (!parentXsh || !cl) return;
  TXsheet *childXsh = cl->getXsheet();
  if (!childXsh) return;
  TStageObjectTree *parentTree = parentXsh->getStageObjectTree();
  TStageObjectTree *childTree  = childXsh->getStageObjectTree();
  int tmpCamId = 0;
  for (int cam = 0; cam < parentTree->getCameraCount();) {
    TStageObject *parentCamera =
        parentTree->getStageObject(TStageObjectId::CameraId(tmpCamId), false);
    if (!parentCamera) { tmpCamId++; continue; }
    if (parentCamera->getCamera()) {
      TStageObject *childObj =
          childTree->getStageObject(TStageObjectId::CameraId(tmpCamId));
      TCamera *childCamera = childObj ? childObj->getCamera() : nullptr;
      if (childCamera) {
        childCamera->setRes(parentCamera->getCamera()->getRes());
        childCamera->setSize(parentCamera->getCamera()->getSize());
      }
    }
    tmpCamId++; cam++;
  }
  childTree->setCurrentCameraId(parentTree->getCurrentCameraId());
}

// Copy res+size of every camera from srcTree to dstTree (matched by camera id).
static bool copyCameraResSize(TStageObjectTree *srcTree,
                              TStageObjectTree *dstTree) {
  bool changed = false;
  int tmpCamId = 0;
  for (int cam = 0; cam < srcTree->getCameraCount();) {
    TStageObject *srcCamObj =
        srcTree->getStageObject(TStageObjectId::CameraId(tmpCamId), false);
    if (!srcCamObj) { tmpCamId++; continue; }
    TCamera *srcCam = srcCamObj->getCamera();
    if (srcCam) {
      TStageObject *dstObj =
          dstTree->getStageObject(TStageObjectId::CameraId(tmpCamId));
      TCamera *dstCam = dstObj ? dstObj->getCamera() : nullptr;
      if (dstCam && (dstCam->getRes() != srcCam->getRes() ||
                     dstCam->getSize() != srcCam->getSize())) {
        dstCam->setRes(srcCam->getRes());
        dstCam->setSize(srcCam->getSize());
        changed = true;
      }
    }
    tmpCamId++; cam++;
  }
  return changed;
}

bool syncAllCamerasFrom(ToonzScene *scene, TXsheet *srcXsh) {
  if (!scene || !srcXsh) return false;
  TStageObjectTree *srcTree = srcXsh->getStageObjectTree();
  TXsheet *mainXsh          = scene->getTopXsheet();

  bool changed = false;

  // 1) Propagate to the main xsheet (unless the edit happened there).
  if (mainXsh && mainXsh != srcXsh)
    changed |= copyCameraResSize(srcTree, mainXsh->getStageObjectTree());

  // 2) Propagate to every sub-scene (skip the source xsheet itself).
  std::vector<TXshLevel *> levels;
  scene->getLevelSet()->listLevels(levels);
  for (TXshLevel *lvl : levels) {
    if (!lvl) continue;
    TXshChildLevel *cl = lvl->getChildLevel();
    if (!cl) continue;
    TXsheet *childXsh = cl->getXsheet();
    if (!childXsh || childXsh == srcXsh) continue;
    changed |= copyCameraResSize(srcTree, childXsh->getStageObjectTree());
  }
  return changed;
}

TDimension xsheetCameraRes(TXsheet *xsh) {
  const TDimension kDefault(1920, 1080);
  if (!xsh) return kDefault;
  TStageObjectTree *tree = xsh->getStageObjectTree();
  TStageObject *camObj =
      tree->getStageObject(tree->getCurrentCameraId(), false);
  TCamera *cam = camObj ? camObj->getCamera() : nullptr;
  if (!cam) return kDefault;
  TDimension res = cam->getRes();
  if (res.lx <= 0 || res.ly <= 0) return kDefault;
  return res;
}

double xsheetCameraAspect(TXsheet *xsh) {
  TDimension res = xsheetCameraRes(xsh);
  return (double)res.lx / (double)res.ly;
}

TDimension cameraRes(ToonzScene *scene) {
  const TDimension kDefault(1920, 1080);
  if (!scene) return kDefault;
  return xsheetCameraRes(scene->getTopXsheet());
}

double cameraAspect(ToonzScene *scene) {
  TDimension res = cameraRes(scene);
  return (double)res.lx / (double)res.ly;
}

QString shotThumbKey(const TXshLevel *level) {
  if (!level) return QString();
  return QString::fromStdWString(level->getName()) + "@" +
         QString::number((quintptr)level, 16);
}

QString shotThumbKeyForXsheet(TXsheet *mainXsh, TXsheet *sub) {
  if (!mainXsh || !sub) return QString();
  for (int col = 0; col < mainXsh->getColumnCount(); col++)
    if (columnSubXsheet(mainXsh, col) == sub) {
      int r0 = 0, r1 = 0;
      mainXsh->getColumn(col)->getRange(r0, r1);
      for (int r = r0; r <= r1; r++) {
        TXshCell cell = mainXsh->getCell(r, col);
        if (!cell.isEmpty() && cell.m_level && cell.m_level->getChildLevel())
          return shotThumbKey(cell.m_level.getPointer());
      }
    }
  return QString();
}

void positionCursorInsideShot(int outFrame) {
  TApp *app         = TApp::instance();
  ToonzScene *scene = app->getCurrentScene()->getScene();
  // Only meaningful inside a sub-scene: at top level the column index IS the
  // shot's identity and moving the cursor would fight the user.
  if (!scene || scene->getChildStack()->getAncestorCount() == 0) return;
  TXsheet *xsh = app->getCurrentXsheet()->getXsheet();
  if (!xsh) return;
  int target = outFrame;
  if (target < 0) target = 0;
  app->getCurrentColumn()->setColumnIndex(0);
  app->getCurrentFrame()->setFrameIndex(target);
}

void cloneChildToPosition(int srcCol, int dstCol) {
  TApp *app          = TApp::instance();
  ToonzScene *scene  = app->getCurrentScene()->getScene();
  TXsheet *xsh       = app->getCurrentXsheet()->getXsheet();
  TXshColumn *column = xsh->getColumn(srcCol);
  if (!column) return;
  TXshLevelColumn *lcolumn = column->getLevelColumn();
  if (!lcolumn) return;
  int r0 = 0, r1 = -1;
  lcolumn->getRange(r0, r1);
  if (r0 > r1) return;
  TXshCell cell = lcolumn->getCell(r0);
  if (cell.isEmpty()) return;
  TXshChildLevel *childLevel = cell.m_level->getChildLevel();
  if (!childLevel) return;
  TXsheet *childXsh = childLevel->getXsheet();

  // Inserisci colonna vuota alla posizione target
  xsh->insertColumn(dstCol);
  TXshChildLevel *newChildLevel = cloneChildLevel(scene, childLevel);

  // Copia le celle originali sul clone
  for (int r = r0; r <= r1; r++) {
    TXshCell c = lcolumn->getCell(r);
    if (c.isEmpty()) continue;
    c.m_level = newChildLevel;
    xsh->setCell(r, dstCol, c);
  }

  xsh->updateFrameCount();
  app->getCurrentScene()->setDirtyFlag(true);
  app->getCurrentXsheet()->notifyXsheetChanged();
}

TXshChildLevel *cloneChildLevel(ToonzScene *scene, TXshChildLevel *childLevel) {
  TXsheet *childXsh = childLevel->getXsheet();
  // Crea nuovo child level clone (come ChildStack::createChild, senza cella)
  TXshChildLevel *newChildLevel =
      scene->createNewLevel(CHILD_XSHLEVEL)->getChildLevel();
  TXsheet *newChildXsh = newChildLevel->getXsheet();

  // Copia contenuto colonne.  NON instradiamo la camera tramite
  // StageObjectsData: ogni child xsheet creato da createChild() ha già una
  // Camera 0 di default, quindi restoreCamera() la trova "occupata" e crea una
  // Camera 1 FANTASMA con i keyframe, lasciando la Camera 0 (quella usata per il
  // rendering) senza animazione — ecco perché lo shot clonato perdeva le chiavi
  // di camera.  La camera la copiamo a mano sotto, direttamente Camera 0→Camera 0.
  std::set<int> indices;
  for (int i = 0; i < childXsh->getColumnCount(); i++) indices.insert(i);
  std::vector<TStageObjectId> ids;
  for (int i : indices) ids.push_back(TStageObjectId::ColumnId(i));
  StageObjectsData *data = new StageObjectsData();
  data->storeObjects(ids, childXsh, 0);
  data->storeColumnFxs(indices, childXsh, 0);
  std::list<int> restoredSplineIds;
  QMap<TStageObjectId, TStageObjectId> idTable;
  QMap<TFx *, TFx *> fxTable;
  data->restoreObjects(indices, restoredSplineIds, newChildXsh,
                       StageObjectsData::eDoClone, idTable, fxTable);
  delete data;

  // Stage objects non-colonna (camera, pegbar): copia params (keyframe/
  // animazione) sull'oggetto con lo STESSO id già esistente nel clone.  Le
  // colonne sono già state ricreate da restoreObjects(); qui copiamo camera e
  // pegbar — che altrimenti andrebbero persi (la camera finirebbe su una Camera
  // fantasma via restoreCamera; i pegbar non verrebbero animati).  Mirror della
  // logica stock cloneXsheetTStageObjectTree() (in namespace anonimo, non
  // richiamabile da qui).
  {
    TStageObjectTree *srcTree = childXsh->getStageObjectTree();
    for (int i = 0; i < srcTree->getStageObjectCount(); i++) {
      TStageObject *srcObj = srcTree->getStageObject(i);
      TStageObjectId id    = srcObj->getId();
      if (id.isColumn()) continue;  // colonne già gestite da restoreObjects
      TStageObject *dstObj = newChildXsh->getStageObject(id);
      if (!dstObj) continue;
      if (id.isCamera()) *(dstObj->getCamera()) = *(srcObj->getCamera());
      TStageObjectParams *p = srcObj->getParams();
      dstObj->assignParams(p, /*doParametersClone=*/true);
      delete p;
      dstObj->setParent(childXsh->getStageObjectParent(id));
      // A motion path of its own: assignParams() shares the source's, and
      // moving a point in the clone moved it in the first shot too.
      if (TStageObjectSpline *path = srcObj->getSpline()) {
        TStageObjectSpline *copy =
            newChildXsh->getStageObjectTree()->createSpline();
        copy->addRef();
        copy->setStroke(new TStroke(*path->getStroke()));
        dstObj->setSpline(copy);
      }
    }
    // restoreObjects() was given the columns alone: one hanging from a pegbar
    // came out hanging from the table, and the clone lost its movement.
    for (int c = 0; c < childXsh->getColumnCount(); c++) {
      const TStageObjectId id = TStageObjectId::ColumnId(c);
      TStageObject *srcObj    = srcTree->getStageObject(id, false);
      TStageObject *dstObj =
          newChildXsh->getStageObjectTree()->getStageObject(id, false);
      if (!srcObj || !dstObj) continue;
      dstObj->setParent(srcObj->getParent());
      dstObj->setParentHandle(srcObj->getParentHandle());
      dstObj->setHandle(srcObj->getHandle());
    }
  }

  newChildXsh->getFxDag()->getXsheetFx()->getAttributes()->setDagNodePos(
      childXsh->getFxDag()->getXsheetFx()->getAttributes()->getDagNodePos());
  newChildXsh->updateFrameCount();
  return newChildLevel;
}

// The child level a shot column exposes, or nullptr.
static TXshChildLevel *shotChildLevel(TXsheet *mainXsh, int col) {
  TXshColumn *column = mainXsh ? mainXsh->getColumn(col) : nullptr;
  if (!column || !column->getLevelColumn()) return nullptr;
  int r0 = 0, r1 = -1;
  column->getRange(r0, r1);
  for (int r = r0; r <= r1; r++) {
    TXshCell cell = mainXsh->getCell(r, col);
    if (!cell.isEmpty() && cell.m_level && cell.m_level->getChildLevel())
      return cell.m_level->getChildLevel();
  }
  return nullptr;
}

std::vector<int> sharedCopiesOf(TXsheet *mainXsh, int col) {
  std::vector<int> copies;
  TXshChildLevel *cl = shotChildLevel(mainXsh, col);
  if (!cl) return copies;
  for (int c = 0; c < mainXsh->getColumnCount(); c++)
    if (c != col && shotChildLevel(mainXsh, c) == cl) copies.push_back(c);
  return copies;
}

bool makeShotIndependent(TXsheet *mainXsh, int col) {
  TXshChildLevel *cl = shotChildLevel(mainXsh, col);
  ToonzScene *scene  = TApp::instance()->getCurrentScene()->getScene();
  if (!cl || !scene) return false;
  TXshChildLevel *clone = cloneChildLevel(scene, cl);
  int r0 = 0, r1 = -1;
  mainXsh->getColumn(col)->getRange(r0, r1);
  for (int r = r0; r <= r1; r++) {
    TXshCell c = mainXsh->getCell(r, col);
    if (c.isEmpty() || c.m_level.getPointer() != cl) continue;
    c.m_level = clone;
    mainXsh->setCell(r, col, c);
  }
  // Same shot, another sub-scene: without this the Board took it for a new
  // shot, and its texts, tasks and uuid (the Kitsu link) were lost.
  ZtoryModel::instance()->shotSubSceneReplaced(col);
  TApp::instance()->getCurrentScene()->setDirtyFlag(true);
  return true;
}

void returnUsedLevelsToCast(ToonzScene *scene) {
  TXsheet *top  = scene ? scene->getChildStack()->getTopXsheet() : nullptr;
  TLevelSet *ls = scene ? scene->getLevelSet() : nullptr;
  if (!top || !ls) return;
  std::set<TXshLevel *> levels;
  top->getUsedLevels(levels);  // recursive: sub-scenes and what they use
  bool changed = false;
  for (TXshLevel *level : levels) {
    // Only the kinds that live in the cast.  getUsedLevels also returns the
    // levels OWNED by their column — zerary fx (color cards...) and the
    // sound-text notes (the XD-in/XD-out columns): unnamed, never in the
    // level set, and saved with the column.  Putting them in the cast would
    // write spurious levels into the .tnz.
    if (!level->getSimpleLevel() && !level->getChildLevel() &&
        !level->getPaletteLevel() && !level->getSoundLevel())
      continue;
    TXshLevel *sameName = ls->getLevel(level->getName());
    if (sameName == level) continue;
    if (sameName) {
      const std::wstring base = level->getName();
      std::wstring name;
      int n = 1;
      do name = base + L"_" + std::to_wstring(n++);
      while (ls->hasLevel(name));
      level->setName(name);
    }
    ls->insertLevel(level);
    changed = true;
  }
  if (changed) {
    TSceneHandle *sh = TApp::instance()->getCurrentScene();
    sh->setDirtyFlag(true);
    sh->notifyCastChange();
  }
}

static void stripCloneDissolves(TXsheet *mainXsh, int col, int net);

void pasteSharedClip(const std::vector<ZtoryClipEntry> &clip, int insertCol,
                     TXsheet *xsh, ToonzScene *scene) {
  bool cutReinserted = false;
  int copiesCloned   = 0;
  // Clone srcCol into pos, without the source's cross-dissolve.
  auto cloneClean = [&](int srcCol, int pos) {
    // The source's NET length, measured before the clone shifts the columns.
    int ts = 0, net = 0;
    const bool hasNet = shotTrueSpan(xsh, srcCol, ts, net) && net > 0;
    cloneChildToPosition(srcCol, pos);
    if (hasNet) stripCloneDissolves(xsh, pos, net);
  };
  for (int ci = 0; ci < (int)clip.size(); ci++) {
    int pos = insertCol + ci;
    const ZtoryClipEntry &ce = clip[ci];
    if (ce.isCut && ce.srcCol == -1) {
      // Immediate cut: original already gone, re-insert via saved cutLevel.
      xsh->insertColumn(pos);
      if (ce.cutLevel) {
        for (int r = 0; r < ce.duration; r++)
          xsh->setCell(r, pos, TXshCell(ce.cutLevel, TFrameId(r + 1)));
        cutReinserted = true;
      } else if (scene) {
        TXshLevel *xl = scene->createNewLevel(CHILD_XSHLEVEL);
        if (xl && xl->getChildLevel()) {
          TXshChildLevel *cl = xl->getChildLevel();
          syncChildCameraToMain(xsh, cl);  // new empty sub → match main camera
          for (int r = 0; r < ce.duration; r++)
            xsh->setCell(r, pos, TXshCell(cl, TFrameId(r + 1)));
        }
      }
    } else if (ce.isClone || ce.isCut) {
      // Clone or deferred cut: clone from source column.
      int srcCol = ce.srcCol;
      for (int cj = 0; cj < ci; cj++) if (insertCol + cj <= srcCol) srcCol++;
      cloneClean(srcCol, pos);
    } else {
      // Copy: share the same TXshChildLevel (shared sub-scene).
      int srcCol = ce.srcCol;
      for (int cj = 0; cj < ci; cj++) if (insertCol + cj <= srcCol) srcCol++;
      // ...unless the source has a cross-dissolve.  The dissolve lives IN the
      // sub-scene (XD columns, extra frames), so a shared copy would inherit
      // it, and stripping it would strip the original too.  Pasted as an
      // independent clone instead (Franco, 2026-12-03).
      TXsheet *srcSub = columnSubXsheet(xsh, srcCol);
      if (srcSub && (xdInHeadOffset(srcSub) > 0 || xdOutTailCount(srcSub) > 0)) {
        cloneClean(srcCol, pos);
        copiesCloned++;
        continue;
      }
      TXshColumn *srcColumn = xsh->getColumn(srcCol);
      if (srcColumn) {
        int r0 = 0, r1 = 0;
        srcColumn->getRange(r0, r1);
        xsh->insertColumn(pos);
        for (int r = r0; r <= r1; r++) {
          TXshCell cell = xsh->getCell(r, srcCol >= pos ? srcCol + 1 : srcCol);
          if (!cell.isEmpty()) xsh->setCell(r, pos, cell);
        }
      }
    }
  }
  if (cutReinserted) returnUsedLevelsToCast(scene);
  // Shown once the paste is over: a dialog runs the event loop, and here the
  // columns are not resequenced yet, so the Boards counted every later shot's
  // panels on its neighbour and moved the texts to the first panel.
  if (copiesCloned > 0)
    QTimer::singleShot(0, qApp, [copiesCloned]() {
      QMessageBox::information(
          QApplication::activeWindow(), QObject::tr("Paste Shot"),
          QObject::tr("%n shot(s) with a cross-dissolve pasted as an "
                      "independent clone.\n\nA shared copy would carry the "
                      "dissolve of the original along with it.",
                      "", copiesCloned));
    });
}

int colDuration(TXsheet *xsh, int col) {
  TXshColumn *c = xsh ? xsh->getColumn(col) : nullptr;
  if (!c) return 24;
  int r0 = 0, r1 = 0;
  c->getRange(r0, r1);
  return (r1 >= r0) ? r1 - r0 + 1 : 24;
}

// Row count (= T/2) of the SoundText note column named `name` inside a
// sub-scene.  Same probe as ztoryanimatic.cpp's xdNoteHalfCount(): the XD-in /
// XD-out columns are the persisted source of truth for a shot's cross-dissolve
// halves (they survive save/reload/undo, unlike the transient main frameIds).
static int xdNoteRows(TXsheet *subXsh, const char *name) {
  if (!subXsh) return 0;
  for (int c = 0; c < subXsh->getColumnCount(); c++) {
    TXshColumn *col = subXsh->getColumn(c);
    if (!col || !col->getSoundTextColumn()) continue;
    std::string colName =
        subXsh->getStageObject(subXsh->getColumnObjectId(c))->getName();
    if (colName == name) {
      int r0 = 0, r1 = 0;
      col->getRange(r0, r1);
      return (r1 >= r0) ? (r1 - r0 + 1) : 0;
    }
  }
  return 0;
}

int xdInHeadOffset(TXsheet *subXsh) { return xdNoteRows(subXsh, "XD-in"); }

int xdOutTailCount(TXsheet *subXsh) { return xdNoteRows(subXsh, "XD-out"); }

bool isDissolveNote(TXsheet *subXsh, int col) {
  TXshColumn *column = subXsh ? subXsh->getColumn(col) : nullptr;
  if (!column || !column->getSoundTextColumn()) return false;
  const std::string name =
      subXsh->getStageObject(subXsh->getColumnObjectId(col))->getName();
  return name == "XD-in" || name == "XD-out";
}

//-----------------------------------------------------------------------------

ColumnsUnlocked::ColumnsUnlocked(TXsheet *subXsh) {
  for (int c = 0; subXsh && c < subXsh->getColumnCount(); c++) {
    TXshColumn *column = subXsh->getColumn(c);
    if (!column || !column->isLocked(false)) continue;
    column->lock(false);
    m_relock.push_back(column);
  }
}

ColumnsUnlocked::ColumnsUnlocked(TXsheet *subXsh, const std::vector<int> &cols) {
  for (int c : cols) {
    TXshColumn *column = subXsh->getColumn(c);
    if (!column || !column->isLocked(false)) continue;
    column->lock(false);
    m_relock.push_back(column);
  }
}

ColumnsUnlocked::~ColumnsUnlocked() {
  for (const TXshColumnP &column : m_relock) column->lock(true);
}

//-----------------------------------------------------------------------------

SubSceneKeys::SubSceneKeys(TXsheet *subXsh) : m_xsh(subXsh) {
  TStageObjectTree *tree = subXsh ? subXsh->getStageObjectTree() : nullptr;
  for (int i = 0; tree && i < tree->getStageObjectCount(); i++) {
    TStageObject *obj = tree->getStageObject(i);
    TStageObject::KeyframeMap keys;
    if (obj) obj->getKeyframes(keys);
    if (obj) m_keys.push_back({obj, keys});
  }
}

void SubSceneKeys::shiftBy(int delta) {
  for (auto &entry : m_keys) {
    TStageObject::KeyframeMap now;
    entry.first->getKeyframes(now);
    for (const auto &key : now) entry.first->removeKeyframeWithoutUndo(key.first);
    for (const auto &key : entry.second)
      if (key.first + delta >= 0)
        entry.first->setKeyframeWithoutUndo(key.first + delta, key.second);
  }
  if (delta == 0) return;
  for (int c = 0; c < m_xsh->getColumnCount(); c++) {
    TXshColumn *column = m_xsh->getColumn(c);
    TDoubleParam *curve = column ? column->getOpacityCurve() : nullptr;
    if (!curve || curve->getKeyframeCount() == 0) continue;
    // All of them, also before row 0: they shape the curve after it.
    std::vector<TDoubleKeyframe> keys;
    for (int k = 0; k < curve->getKeyframeCount(); k++) {
      keys.push_back(curve->getKeyframe(k));
      keys.back().m_frame += delta;
    }
    curve->clearKeyframes();
    for (const TDoubleKeyframe &key : keys) curve->setKeyframe(key);
  }
}

//-----------------------------------------------------------------------------

const char *const kKeysMovedNote = "keys";

bool headMovedKeys(TXsheet *subXsh) {
  for (int c = 0; subXsh && c < subXsh->getColumnCount(); c++) {
    if (!isDissolveNote(subXsh, c) ||
        subXsh->getStageObject(subXsh->getColumnObjectId(c))->getName() !=
            "XD-in")
      continue;
    int r0 = 0, r1 = -1;
    if (!subXsh->getColumn(c)->getRange(r0, r1)) continue;
    const TXshCell cell = subXsh->getCell(r0, c);
    TXshSoundTextLevel *note =
        cell.m_level ? cell.m_level->getSoundTextLevel() : nullptr;
    return note && note->getFrameText(cell.getFrameId().getNumber() - 1)
                       .contains(kKeysMovedNote);
  }
  return true;
}

void shiftSubSceneHead(TXsheet *subXsh, int rows, bool moveKeys) {
  if (!subXsh || rows == 0) return;
  ColumnsUnlocked unlocked(subXsh);
  SubSceneKeys keys(subXsh);
  for (int c = 0; c < subXsh->getColumnCount(); c++) {
    TXshColumn *column = subXsh->getColumn(c);
    if (!column || column->isEmpty() || column->getSoundColumn() ||
        column->getSoundTextColumn())
      continue;
    if (rows < 0) {
      // From row 0, where they were inserted: from the column's first CELL a
      // drawing that appears later in the shot lost its first real frames
      // (2026-12-03).
      subXsh->removeCells(0, c, -rows);
      continue;
    }
    subXsh->insertCells(0, c, rows);
    const TXshCell first = subXsh->getCell(rows, c);
    if (first.isEmpty()) continue;
    for (int r = 0; r < rows; r++) subXsh->setCell(r, c, first);
  }
  if (moveKeys) keys.shiftBy(rows);
}

//-----------------------------------------------------------------------------
// Real cross-dissolve rendering — CELL side (see header).  We only EXPOSE the
// overlap material on the two shot columns so each has content to render during
// the window; the actual blend is injected at RENDER time in scenefx.cpp
// (FxBuilder::makePF(TXsheetFx)), NOT as a persisted fx node.  Keeping no fx in
// the dag is what makes this safe across undo / save / room-switch / chaining.
// All three functions key off the persisted XD-in / XD-out note columns, so the
// overlap is self-healing across resequence / reload / undo.
//-----------------------------------------------------------------------------

TXsheet *columnSubXsheet(TXsheet *mainXsh, int col) {
  TXshColumn *column = mainXsh->getColumn(col);
  if (!column || column->isEmpty()) return nullptr;
  int r0 = 0, r1 = 0;
  column->getRange(r0, r1);
  for (int r = r0; r <= r1; r++) {
    TXshCell cell = mainXsh->getCell(r, col);
    if (!cell.isEmpty() && cell.m_level && cell.m_level->getChildLevel())
      return cell.m_level->getChildLevel()->getXsheet();
  }
  return nullptr;
}

// A clone is a NEW shot, with no neighbours of its own: the cross-dissolve of
// its source does not belong to it (Franco, 2026-12-03 — the XD note columns
// showed up inside the cloned shot).  Takes away what onTransitionChanged adds:
// the XD-out tail frames, the XD-in head holds, the two note columns, and the
// overlap exposed on the main column, whose frame ids start after the head.
static void stripCloneDissolves(TXsheet *mainXsh, int col, int net) {
  TXsheet *sub = columnSubXsheet(mainXsh, col);
  if (!sub) return;
  const int head = xdInHeadOffset(sub);
  const int tail = xdOutTailCount(sub);
  if (head == 0 && tail == 0) return;

  std::vector<int> cols;
  int last = -1;
  for (int c = 0; c < sub->getColumnCount(); c++) {
    TXshColumn *sc = sub->getColumn(c);
    if (!sc || sc->isEmpty() || sc->getSoundColumn() ||
        sc->getSoundTextColumn())
      continue;
    cols.push_back(c);
    int sr0 = 0, sr1 = -1;
    sc->getRange(sr0, sr1);
    last = std::max(last, sr1);
  }
  // Tail first: its rows are counted before the head is taken away.
  if (tail > 0 && last >= tail) {
    ColumnsUnlocked unlocked(sub);
    for (int c : cols) sub->clearCells(last - tail + 1, c, tail);
  }
  // Head: the hold copies inserted at row 0.
  if (head > 0) shiftSubSceneHead(sub, -head, headMovedKeys(sub));
  for (int c = sub->getColumnCount() - 1; c >= 0; c--) {
    TXshColumn *sc = sub->getColumn(c);
    if (!sc || !sc->getSoundTextColumn()) continue;
    const std::string name =
        sub->getStageObject(sub->getColumnObjectId(c))->getName();
    if (name == "XD-in" || name == "XD-out") sub->removeColumn(c);
  }
  sub->updateFrameCount();

  // Main column: exactly the net length, frames 1..net of the clean clone.
  TXshColumn *mc = mainXsh->getColumn(col);
  int r0 = 0, r1 = -1;
  if (!mc || !mc->getRange(r0, r1)) return;
  TXshCell first = mainXsh->getCell(r0, col);
  if (first.isEmpty() || !first.m_level) return;
  TXshLevelP level = first.m_level;
  mainXsh->clearCells(r0, col, r1 - r0 + 1);
  for (int i = 0; i < net; i++)
    mainXsh->setCell(r0 + i, col, TXshCell(level, TFrameId(i + 1)));
  mainXsh->updateFrameCount();
  ztorySetShotRange(col, 0, net - 1);
}

static std::vector<int> shotColumns(TXsheet *mainXsh);

// Is the dissolve tail of shot column `col` exposed right now? The tail-extra
// is indistinguishable from real frames by looking at colA alone, but
// applyCrossDissolves() and teardownCrossDissolves() always lay/strip it
// TOGETHER with the next shot's head-extra — so ask colB: its range must start
// `half` rows before the cut and open with a head-hold copy (frameId <= half).
static bool tailExtraExposed(TXsheet *mainXsh, int col, int r1, int half) {
  const std::vector<int> cols = shotColumns(mainXsh);
  auto it = std::find(cols.begin(), cols.end(), col);
  if (it == cols.end() || it + 1 == cols.end()) return false;  // last shot
  const int colB = *(it + 1);
  int r0B = 0, r1B = 0;
  mainXsh->getColumn(colB)->getRange(r0B, r1B);
  const int cut = r1 - half;  // exposed layout: [real][half tail-extra][stop]
  if (r0B != cut - half) return false;
  TXshCell b0 = mainXsh->getCell(r0B, colB);
  return !b0.isEmpty() && !b0.getFrameId().isStopFrame() &&
         b0.getFrameId().getNumber() <= half;
}

bool shotTrueSpan(TXsheet *mainXsh, int col, int &startOut, int &durationOut) {
  if (!mainXsh) return false;
  TXshColumn *column = mainXsh->getColumn(col);
  if (!column || column->isEmpty()) return false;
  int r0 = 0, r1 = 0;
  column->getRange(r0, r1);  // includes trailing stop + any overlap cells
  if (r1 < r0) return false;

  TXsheet *sub = columnSubXsheet(mainXsh, col);
  int headHalf = xdInHeadOffset(sub);
  int tailHalf = xdOutTailCount(sub);

  // Head-extra: the first headHalf rows are dissolve head-hold copies (frameIds
  // 1..headHalf); real content starts at frameId 1+headHalf.  Only skip them
  // when they are actually exposed (the leading cell is a head-hold copy) — if
  // the shot has an XD-in column but no exposed head-extra yet, r0 is already
  // the real start.
  int trueStart = r0;
  if (headHalf > 0) {
    TXshCell c0 = mainXsh->getCell(r0, col);
    if (!c0.isEmpty() && !c0.getFrameId().isStopFrame() &&
        c0.getFrameId().getNumber() <= headHalf)
      trueStart = r0 + headHalf;
  }

  // Tail dissolve layout is [real][tailHalf tail-extra][stop]; a plain shot is
  // [real][stop].  Exclude the tail-extra (+ its stop) or the plain stop.
  // Only when the tail is actually EXPOSED, like the head above: the XD-out
  // note alone is not enough. With the dissolve not laid (A is the last shot,
  // B's XD-in doesn't match, or a teardown awaiting its resequence) the old
  // test still cut `half` frames off A — the track drew A short and a gap
  // opened before B (Franco's screenshot, 2026-09-23: road map A1).
  TXshCell last     = mainXsh->getCell(r1, col);
  bool lastIsStop   = !last.isEmpty() && last.getFrameId().isStopFrame();
  int trueEndInclusive;
  if (tailHalf > 0 && lastIsStop && (r1 - 1 - tailHalf) >= trueStart &&
      tailExtraExposed(mainXsh, col, r1, tailHalf))
    trueEndInclusive = r1 - 1 - tailHalf;
  else
    trueEndInclusive = lastIsStop ? r1 - 1 : r1;

  startOut    = trueStart;
  durationOut = trueEndInclusive - trueStart + 1;
  return durationOut > 0;
}

int shotMarkOut(TXsheet *mainXsh, int col) {
  if (!mainXsh) return -1;
  TXshColumn *column = mainXsh->getColumn(col);
  if (!column || column->isEmpty()) return -1;
  int r0 = 0, r1 = 0;
  // ignoreLastStop: the trailing stop resequenceXsheet() puts after every shot
  // is not a frame of the shot.
  column->getRange(r0, r1, /*ignoreLastStop=*/true);
  const int rawDur = r1 - r0 + 1;
  int ts = r0, td = rawDur;
  // shotTrueSpan writes its outputs even when it fails (length 0 or less):
  // fall back to the raw length instead of trusting them.
  if (!shotTrueSpan(mainXsh, col, ts, td)) td = rawDur;
  if (td <= 0) return -1;
  TXsheet *sub = columnSubXsheet(mainXsh, col);
  return td - 1 + xdInHeadOffset(sub) + xdOutTailCount(sub);
}

// List the main-xsheet columns that carry a shot (child-level), in order.
static std::vector<int> shotColumns(TXsheet *mainXsh) {
  std::vector<int> cols;
  int n = mainXsh->getColumnCount();
  for (int c = 0; c < n; c++)
    if (columnSubXsheet(mainXsh, c)) cols.push_back(c);
  return cols;
}

void teardownCrossDissolves(TXsheet *mainXsh) {
  if (!mainXsh) return;
  // For each consecutive shot pair with a cross-dissolve, strip the overlap
  // cells so getRange() reports true durations again.  Detection is purely
  // geometric (no fx): X (colB's real start) is the first colB row whose frameId
  // exceeds the head-hold count, so head-extra = rows [r0B, X) and colA's
  // tail-extra + its stop = rows [X, X+half].  If the overlap is not currently
  // exposed the pair is left alone — so this is safe to call unconditionally,
  // and twice in a row (a trim/roll tears down before measuring, then
  // resequence tears down again).
  std::vector<int> cols = shotColumns(mainXsh);
  for (size_t k = 0; k + 1 < cols.size(); k++) {
    int colA = cols[k], colB = cols[k + 1];
    int half = xdOutTailCount(columnSubXsheet(mainXsh, colA));
    if (half <= 0 || half != xdInHeadOffset(columnSubXsheet(mainXsh, colB)))
      continue;

    int r0B = 0, r1B = 0;
    mainXsh->getColumn(colB)->getRange(r0B, r1B);
    int X = r0B;
    for (int r = r0B; r <= r1B; r++) {
      TXshCell cell = mainXsh->getCell(r, colB);
      if (!cell.isEmpty() && !cell.getFrameId().isStopFrame() &&
          cell.getFrameId().getNumber() > half) {
        X = r;
        break;
      }
    }
    // Overlap NOT exposed (B has no head-extra): there is nothing to strip,
    // and the rows of A past the seam may be REAL frames — a trim or roll that
    // already tore the overlap down and then grew A across the seam. Clearing
    // [X, X+half] there ate the newly added frames: grown by up to half+1
    // frames, A came back shorter and the seam jumped back towards the
    // dissolve (reported by Franco, 2026-09-23). A's boundary stop, the only
    // other thing that can sit at X, is stripped by resequence anyway.
    if (X == r0B) continue;
    mainXsh->clearCells(r0B, colB, X - r0B);  // colB head-extra
    mainXsh->clearCells(X, colA, half + 1);   // colA tail-extra + its stop
  }
}

void applyCrossDissolves(TXsheet *mainXsh, const std::vector<ShotLayout> &shots) {
  if (!mainXsh) return;

  // Expose the overlap material for every consecutive shot pair that carries a
  // cross-dissolve (half = XD-out(A) == XD-in(B) > 0), WITHOUT shifting any shot
  // and WITHOUT touching the fx dag.  The blend itself is injected at render
  // time (scenefx.cpp) from these cells.
  for (size_t i = 0; i + 1 < shots.size(); i++) {
    const ShotLayout &A = shots[i];
    const ShotLayout &B = shots[i + 1];
    int half = xdOutTailCount(A.subXsh);
    if (half <= 0 || half != xdInHeadOffset(B.subXsh)) continue;

    int X = B.startFrame;                         // cut row (B start = A end)
    if (A.startFrame + A.duration != X) continue;  // not adjacent — skip

    TXshChildLevel *clA = nullptr, *clB = nullptr;
    {
      TXshCell a = mainXsh->getCell(A.startFrame, A.col);
      TXshCell b = mainXsh->getCell(B.startFrame, B.col);
      if (!a.isEmpty() && a.m_level) clA = a.m_level->getChildLevel();
      if (!b.isEmpty() && b.m_level) clB = b.m_level->getChildLevel();
    }
    if (!clA || !clB) continue;

    // colA tail-extra: A CONTINUES its own frames across the second half of the
    // window at rows [X .. X+half-1] (overwriting the boundary stop resequence
    // put at X — no 1-frame gap), then a fresh stop at X+half.  onTransitionChanged
    // appended `half` hold copies to sub-scene A, so those frameIds render.
    TXshCell aLast = mainXsh->getCell(X - 1, A.col);
    int aLastId    = aLast.isEmpty() ? 1 : aLast.getFrameId().getNumber();
    for (int j = 0; j < half; j++)
      mainXsh->setCell(X + j, A.col, TXshCell(clA, TFrameId(aLastId + 1 + j)));
    mainXsh->setCell(X + half, A.col,
                     TXshCell(clA, TFrameId(TFrameId::STOP_FRAME)));

    // colB head-extra: sub-scene head-hold copies are frames 1..half; lay them
    // BEFORE B's start, in rows [X-half .. X-1].
    for (int j = 0; j < half; j++)
      mainXsh->setCell(X - half + j, B.col, TXshCell(clB, TFrameId(1 + j)));
  }
}

void closeSubScenes() {
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  if (!scene) return;
  while (scene->getChildStack()->getAncestorCount() > 0)
    CommandManager::instance()->execute("MI_CloseChild");
}

std::vector<TXshLevelP> deleteShotColumns(std::vector<int> xshCols) {
  std::vector<TXshLevelP> removed;
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  TXsheet *top      = scene ? scene->getChildStack()->getTopXsheet() : nullptr;
  if (!top) return removed;
  // From the top down: the lower columns still to delete do not move.
  std::sort(xshCols.rbegin(), xshCols.rend());
  xshCols.erase(std::unique(xshCols.begin(), xshCols.end()), xshCols.end());
  // The levels the shots expose, collected before their columns go.
  std::set<TXshLevel *> shotLevels;
  const int frameCount = top->getFrameCount();
  for (int col : xshCols)
    for (int r = 0; r <= frameCount; r++) {
      TXshCell cell = top->getCell(r, col);
      if (cell.isEmpty() || !cell.m_level) continue;
      shotLevels.insert(cell.m_level.getPointer());
      if (TXshChildLevel *cl = cell.m_level->getChildLevel())
        cl->getXsheet()->getUsedLevels(shotLevels);
      break;  // one cell is enough: the column exposes a single sub-scene
    }
  for (int col : xshCols) {
    std::set<int> colSet;
    colSet.insert(col);
    ColumnCmd::deleteColumns(colSet, false, true);  // withoutUndo: the caller's
  }
  top->updateFrameCount();
  // Drop the orphans; the returned handles keep them alive for the undo.
  // isLevelUsed() walks the whole xsheet tree on every call: one walk here,
  // same answer — taking a level out of the cast does not change the xsheet
  // (review 0.17, M9).
  std::set<TXshLevel *> stillUsed;
  top->getUsedLevels(stillUsed);
  TLevelSet *ls = scene->getLevelSet();
  for (TXshLevel *lvl : shotLevels) {
    if (!lvl || stillUsed.count(lvl)) continue;
    removed.push_back(TXshLevelP(lvl));
    ls->removeLevel(lvl, false);
  }
  return removed;
}

int columnAfterLastShot(TXsheet *mainXsh) {
  if (!mainXsh) return 0;
  for (int c = mainXsh->getColumnCount() - 1; c >= 0; c--)
    if (!ZtoryModel::shotLevelNameAt(mainXsh, c).isEmpty()) return c + 1;
  return 0;
}

int removeEmptyCastFolders(ToonzScene *scene) {
  TLevelSet *ls = scene ? scene->getLevelSet() : nullptr;
  if (!ls) return 0;
  int removed = 0;
  // Bottom-up: a folder whose only content is empty folders is empty too.
  std::function<bool(const TFilePath &)> prune = [&](const TFilePath &f) {
    std::vector<TFilePath> sub;
    ls->listFolders(sub, f);
    bool keep = false;
    for (const TFilePath &s : sub)
      if (prune(s)) keep = true;
    std::vector<TXshLevel *> lv;
    ls->listLevels(lv, f);
    if (!lv.empty()) keep = true;
    if (!keep && f != ls->getDefaultFolder()) {
      ls->removeFolder(f);
      removed++;
    }
    return keep;
  };
  // Only inside the Cast (default) folder: the root level holds Tahoma's own
  // folders (Audio), which stay even when empty.
  std::vector<TFilePath> inCast;
  ls->listFolders(inCast, ls->getDefaultFolder());
  for (const TFilePath &f : inCast) prune(f);
  return removed;
}

TXshChildLevel *insertNewShot(int insertCol, int duration) {
  TApp *app         = TApp::instance();
  ToonzScene *scene = app->getCurrentScene()->getScene();
  TXsheet *xsh      = scene ? scene->getChildStack()->getTopXsheet() : nullptr;
  if (!xsh) return nullptr;
  ZtoryModel *model = ZtoryModel::instance();
  if (ZtoryStoryboardLock::isLocked()) model->setAutoRenumber(false);
  TXshLevel *xl = scene->createNewLevel(CHILD_XSHLEVEL);
  if (!xl || !xl->getChildLevel()) return nullptr;
  TXshChildLevel *cl = xl->getChildLevel();
  insertCol = std::max(0, std::min(insertCol, xsh->getColumnCount()));
  xsh->insertColumn(insertCol);
  for (int r = 0; r < duration; r++)
    xsh->setCell(r, insertCol, TXshCell(cl, TFrameId(r + 1)));
  xsh->updateFrameCount();
  syncChildCameraToMain(xsh, cl);  // the sub-scene gets the main camera
  app->getCurrentXsheet()->notifyXsheetChanged();
  return cl;
}

std::vector<ZtoryClipEntry> makeShotClip(TXsheet *mainXsh, std::vector<int> cols,
                                         ClipKind kind) {
  std::vector<ZtoryClipEntry> clip;
  if (!mainXsh) return clip;
  std::sort(cols.begin(), cols.end());
  for (int col : cols) {
    ZtoryClipEntry ce;
    ce.isCut   = kind == ClipKind::Cut;
    ce.isClone = kind == ClipKind::Clone;
    ce.srcCol  = ce.isCut ? -1 : col;  // a cut column is deleted right after
    int start = 0, dur = 0;
    ce.duration = shotTrueSpan(mainXsh, col, start, dur) && dur > 0
                      ? dur
                      : colDuration(mainXsh, col);
    if (ce.isCut) {
      if (ZtoryShotList::Ptr sd = ZtoryModel::instance()->shotPtrForColumn(col)) {
        ce.hasShot = true;
        ce.shot    = *sd;
      }
      TXshColumn *xshCol      = mainXsh->getColumn(col);
      TXshLevelColumn *lc     = xshCol ? xshCol->getLevelColumn() : nullptr;
      if (lc) {
        int r0 = 0, r1 = 0;
        lc->getRange(r0, r1);
        TXshCell cell = lc->getCell(r0);
        if (!cell.isEmpty()) ce.cutLevel = cell.m_level;
      }
    }
    clip.push_back(ce);
  }
  return clip;
}

void dropOneShotClipEntries() {
  auto clip = ZtoryModel::instance()->sharedClip();
  clip.erase(std::remove_if(clip.begin(), clip.end(),
                            [](const ZtoryClipEntry &e) {
                              return e.isCut || e.isClone;
                            }),
             clip.end());
  ZtoryModel::instance()->setSharedClip(std::move(clip));
}

int nextShotColumn(TXsheet *mainXsh, int col) {
  if (!mainXsh) return -1;
  for (int c = col + 1; c < mainXsh->getColumnCount(); c++)
    if (!ZtoryModel::shotLevelNameAt(mainXsh, c).isEmpty()) return c;
  return -1;
}

}  // namespace ZtoryShotOps
