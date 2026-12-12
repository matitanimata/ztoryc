

#include "levelcommand.h"
#include "toonzqt/menubarcommand.h"
#include "menubarcommandids.h"
#include "tapp.h"
#include "toonz/tscenehandle.h"
#include "toonz/txshlevelhandle.h"
#include "toonz/tframehandle.h"
#include "toonz/txsheethandle.h"
#include "filmstripselection.h"
#include "castselection.h"
#include "cellselection.h"
#include "timagecache.h"

#include "toonz/txshsimplelevel.h"
#include "toonz/toonzscene.h"
#include "toonz/txsheet.h"
#include "toonz/txshleveltypes.h"
#include "toonz/levelset.h"
#include "toonz/txshcell.h"
#include "toonz/childstack.h"
#include "toonz/txshchildlevel.h"

#include "toonzqt/dvdialog.h"
#include "toonzqt/icongenerator.h"

#include "tundo.h"
#include "tconvert.h"
#include "tlevel_io.h"
#include "ttoonzimage.h"
#include "tvectorimage.h"
#include "tstroke.h"
#include <QFile>
#include <QTextStream>
#include "tsystem.h"

#include "toonzqt/gutil.h"
#include "toonz/namebuilder.h"

#include <QProgressDialog>
#include <QMainWindow>
#include <QApplication>
#include <QDirIterator>
#include <QMessageBox>
#include <QStandardPaths>
#include <QDateTime>
#include <QSet>
#include <QRegularExpression>

#include "iocommand.h"
#include "toonz/tproject.h"
#include "toonz/txshsoundlevel.h"
#include "toonz/txshpalettelevel.h"

namespace {

class DeleteLevelUndo final : public TUndo {
  TXshLevelP m_xl;

public:
  DeleteLevelUndo(TXshLevel *xl) : m_xl(xl) {}

  void undo() const override {
    ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
    scene->getLevelSet()->insertLevel(m_xl.getPointer());
    TApp::instance()->getCurrentScene()->notifyCastChange();
  }
  void redo() const override {
    ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
    scene->getLevelSet()->removeLevel(m_xl.getPointer());
    TApp::instance()->getCurrentScene()->notifyCastChange();
  }

  int getSize() const override { return sizeof *this + 100; }

  QString getHistoryString() override {
    return QObject::tr("Delete Level  : %1")
        .arg(QString::fromStdWString(m_xl->getName()));
  }
};

}  // namespace

//-----------------------------------------------------------------------------

bool LevelCmd::removeUnusedLevelsFromCast(bool showMessage) {
  TApp *app         = TApp::instance();
  ToonzScene *scene = app->getCurrentScene()->getScene();

  TLevelSet *levelSet = scene->getLevelSet();

  std::set<TXshLevel *> usedLevels;
  scene->getTopXsheet()->getUsedLevels(usedLevels);

  std::vector<TXshLevel *> unused;

  for (int i = 0; i < levelSet->getLevelCount(); i++) {
    TXshLevel *xl = levelSet->getLevel(i);
    if (usedLevels.count(xl) == 0) unused.push_back(xl);
  }
  if (unused.empty()) {
    if (showMessage) DVGui::error(QObject::tr("No unused levels"));
    return false;
  } else {
    TUndoManager *um = TUndoManager::manager();
    um->beginBlock();
    for (int i = 0; i < (int)unused.size(); i++) {
      TXshLevel *xl = unused[i];
      um->add(new DeleteLevelUndo(xl));
      scene->getLevelSet()->removeLevel(xl);
    }
    TApp::instance()->getCurrentXsheet()->notifyXsheetChanged();
    TApp::instance()->getCurrentScene()->notifyCastChange();

    um->endBlock();
  }
  return true;
}

bool LevelCmd::removeLevelFromCast(TXshLevel *level, ToonzScene *scene,
                                   bool showMessage) {
  if (!scene) scene = TApp::instance()->getCurrentScene()->getScene();
  if (scene->getChildStack()->getTopXsheet()->isLevelUsed(level)) {
    if (showMessage) {
      DVGui::error(
          QObject::tr("It is not possible to delete the used level %1.")
              .arg(QString::fromStdWString(
                  level->getName())));  //"E_CantDeleteUsedLevel_%1"
    }
    return false;
  } else {
    TUndoManager *um = TUndoManager::manager();
    um->add(new DeleteLevelUndo(level));
    scene->getLevelSet()->removeLevel(level);
  }
  return true;
}

void LevelCmd::loadAllUsedRasterLevelsAndPutInCache(bool cacheImagesAsWell) {
  TApp *app         = TApp::instance();
  ToonzScene *scene = app->getCurrentScene()->getScene();

  TLevelSet *levelSet = scene->getLevelSet();

  std::set<TXshLevel *> usedLevels;
  scene->getTopXsheet()->getUsedLevels(usedLevels);

  std::map<TXshSimpleLevel *, int>
      targetLevels;  // level pointer and its frame amount
  int totalFrames = 0;
  // estimate the amount
  for (auto xl : usedLevels) {
    TXshSimpleLevel *simpleLevel = xl->getSimpleLevel();
    if (simpleLevel && (simpleLevel->getType() == TZP_XSHLEVEL ||
                        simpleLevel->getType() == OVL_XSHLEVEL)) {
      targetLevels[simpleLevel] = simpleLevel->getFrameCount();
      totalFrames += simpleLevel->getFrameCount();
    }
  }

  // if the amount of frames is more than 10, open a progress dialog and
  // shows WaitCursor
  QProgressDialog *pd = nullptr;
  if (totalFrames > 10) {
    pd = new QProgressDialog(QObject::tr("Loading Raster Images To Cache..."),
                             QObject::tr("Cancel"), 0, totalFrames,
                             app->getMainWindow());
    pd->setAttribute(Qt::WA_DeleteOnClose, true);
    pd->setWindowModality(Qt::WindowModal);
    QApplication::setOverrideCursor(Qt::WaitCursor);
    pd->show();
  }
  std::map<TXshSimpleLevel *, int>::iterator i = targetLevels.begin();
  while (i != targetLevels.end()) {
    if (pd && pd->wasCanceled()) break;
    i->first->loadAllIconsAndPutInCache(cacheImagesAsWell);
    if (pd) {
      pd->setValue(pd->value() + i->second);
      QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
    }
    ++i;
  }

  if (pd) {
    QApplication::restoreOverrideCursor();
    pd->close();
  }
  return;
}

//=============================================================================
// RemoveUnusedLevelCommand
//-----------------------------------------------------------------------------

class RemoveUnusedLevelsCommand final : public MenuItemHandler {
public:
  RemoveUnusedLevelsCommand() : MenuItemHandler(MI_RemoveUnused) {}

  void execute() override { LevelCmd::removeUnusedLevelsFromCast(); }
} removeUnusedLevelsCommand;

//=============================================================================
// RemoveUnusedLevelsAndFilesCommand — Ztoryc
//-----------------------------------------------------------------------------
// «Remove All Unused Levels», and the files the scene had imported for them
// go to the Trash too (Franco, 2026-12-11): an imported scene carries copies
// of everything it ever held, and the copies stayed on disk when the level
// left the cast — they filled the Drive of three Cartoon School projects.
//
// Fails closed. A file is a candidate only if it is in the scene's OWN
// import folder (a «use scene path» project folder, minus the storyboard
// panels); and it goes only if no scene of the project uses it — one scene
// often draws on another's folder (sh310 on sh280's), so the open scene
// alone cannot tell. A scene that does not load stops everything; so does a
// mention in a .ztoryc file. The cast is emptied and the scene saved FIRST,
// so the saved scene never points at a file in the Trash.

namespace {

// The file on disk of a level: the PSD without its layer part.
TFilePath levelFileOnDisk(const ToonzScene &scene, const TFilePath &coded) {
  TFilePath fp = scene.decodeFilePath(coded);
  if (fp.getType() == "psd") {
    const std::wstring name = fp.getWideName();
    const size_t i          = name.find(L'#');
    if (i != std::wstring::npos) fp = fp.withName(name.substr(0, i));
  }
  return fp;
}

TFilePath levelPathOf(TXshLevel *xl) {
  if (TXshSimpleLevel *sl = xl->getSimpleLevel()) return sl->getPath();
  if (TXshSoundLevel *sl = xl->getSoundLevel()) return sl->getPath();
  if (TXshPaletteLevel *pl = xl->getPaletteLevel()) return pl->getPath();
  return TFilePath();
}

QString keyOf(const TFilePath &fp) { return fp.getQString().toLower(); }

// The files of a level on disk: itself, or the frames of a sequence. Only
// «name.0001.png» / «name_0001a.png»: a wildcard «name.*.png» would also
// take «name.alt.0001.png», another level (review 2026-12-11 C1).
QStringList filesOnDisk(const TFilePath &fp) {
  if (!fp.isLevelName()) return QStringList(fp.getQString());
  const QDir dir(fp.getParentDir().getQString());
  const QRegularExpression frame(
      "^" + QRegularExpression::escape(QString::fromStdWString(fp.getWideName())) +
          "[._]\\d+[a-zA-Z]?\\." +
          QRegularExpression::escape(QString::fromStdString(fp.getType())) + "$",
      QRegularExpression::CaseInsensitiveOption);
  QStringList files;
  for (const QString &n : dir.entryList(QDir::Files))
    if (frame.match(n).hasMatch()) files << dir.filePath(n);
  return files;
}

qint64 sizeOnDisk(const TFilePath &fp) {
  qint64 total = 0;
  for (const QString &f : filesOnDisk(fp)) total += QFileInfo(f).size();
  return total;
}

// Every level file the project's scenes use, the open one excluded (its
// cast is in memory). False, with the scene in `failed`, if one does not load.
bool collectProjectUsedFiles(const ToonzScene *current, QSet<QString> &used,
                             QString &failed) {
  const TFilePath scenesDir =
      current->decodeFilePath(TFilePath("+scenes"));
  const QString currentKey = keyOf(current->getScenePath());
  QDirIterator it(scenesDir.getQString(), QStringList("*.tnz"), QDir::Files,
                  QDirIterator::Subdirectories);
  while (it.hasNext()) {
    const QString path = it.next();
    if (path.contains("/backups/")) continue;
    const TFilePath fp(path);
    if (keyOf(fp) == currentKey) continue;
    try {
      if (!TProjectManager::instance()->loadSceneProject(fp)) throw 0;
      ToonzScene other;
      other.loadNoResources(fp);
      TLevelSet *ls = other.getLevelSet();
      for (int i = 0; i < ls->getLevelCount(); i++) {
        const TFilePath p = levelPathOf(ls->getLevel(i));
        if (!p.isEmpty()) used.insert(keyOf(levelFileOnDisk(other, p)));
      }
    } catch (...) {
      failed = path;
      return false;
    }
  }
  return true;
}

// The names of the files the .ztoryc sidecars mention, as plain text: a
// mention keeps the file, whatever it is for.
QString ztorycSidecarsText(const ToonzScene *current) {
  QString all;
  const TFilePath scenesDir = current->decodeFilePath(TFilePath("+scenes"));
  QDirIterator it(scenesDir.getQString(), QStringList("*.ztoryc"), QDir::Files,
                  QDirIterator::Subdirectories);
  while (it.hasNext()) {
    QFile f(it.next());
    if (f.open(QIODevice::ReadOnly)) all += QString::fromUtf8(f.readAll());
  }
  return all;
}

// The project folder («extras», «drawings»...) whose scene-own subfolder
// holds the file, or empty. The Shot Board's panels are not levels: empty.
std::string ownFolderOf(const ToonzScene *scene, const TFilePath &file) {
  auto project = scene->getProject();
  for (int i = 0; i < project->getFolderCount(); i++) {
    const std::string name = project->getFolderName(i);
    if (name == "scenes" || !project->getUseScenePath(name)) continue;
    const TFilePath own = scene->decodeFilePath(TFilePath("+" + name) +
                                                scene->getSavePath());
    if (!own.isAncestorOf(file)) continue;
    if ((own + TFilePath("storyboard")).isAncestorOf(file)) return "";
    return name;
  }
  return "";
}

bool inOwnImportFolder(const ToonzScene *scene, const TFilePath &file) {
  return !ownFolderOf(scene, file).empty();
}

void removeUnusedLevelsAndFiles() {
  TApp *app         = TApp::instance();
  ToonzScene *scene = app->getCurrentScene()->getScene();
  if (scene->isUntitled()) {
    DVGui::warning(QObject::tr("Save the scene first."));
    return;
  }
  // Which files are used is read from the scenes under +scenes: a scene
  // outside it could use files that no scan sees (review 2026-12-11 B1).
  if (!scene->decodeFilePath(TFilePath("+scenes"))
           .isAncestorOf(scene->getScenePath())) {
    DVGui::warning(QObject::tr("This scene is not in the project's scenes "
                               "folder: it is not possible to know which "
                               "files the other scenes use.\nNothing has "
                               "been removed."));
    return;
  }
  std::set<TXshLevel *> usedLevels;
  scene->getTopXsheet()->getUsedLevels(usedLevels);
  TLevelSet *levelSet = scene->getLevelSet();
  std::vector<TXshLevel *> unused;
  QSet<QString> used;  // files still needed, by any scene
  for (int i = 0; i < levelSet->getLevelCount(); i++) {
    TXshLevel *xl = levelSet->getLevel(i);
    if (usedLevels.count(xl) == 0)
      unused.push_back(xl);
    else if (!levelPathOf(xl).isEmpty())
      used.insert(keyOf(levelFileOnDisk(*scene, levelPathOf(xl))));
  }
  if (unused.empty()) {
    DVGui::error(QObject::tr("No unused levels"));
    return;
  }

  QApplication::setOverrideCursor(Qt::WaitCursor);
  QString failed;
  const bool ok = collectProjectUsedFiles(scene, used, failed);
  const QString sidecars = ok ? ztorycSidecarsText(scene) : QString();
  QApplication::restoreOverrideCursor();
  if (!ok) {
    DVGui::warning(QObject::tr("The scene %1 could not be read, so it is not "
                               "possible to know which files it uses.\n"
                               "Nothing has been removed.")
                       .arg(failed));
    return;
  }

  // The files to trash: each unused level's file and the files that travel
  // with it (mouth map, hooks, palette), if no scene needs them.
  std::vector<TFilePath> toTrash;
  QSet<QString> seen;
  qint64 bytes = 0;
  QStringList listed;
  // Whole levels drawn in the project, not imported: they go too, but the
  // dialog names them (Franco, 2026-12-12: «se è un livello intero
  // inutilizzato sì, magari avvisando»).
  QStringList drawnLevels;
  for (TXshLevel *xl : unused) {
    const TFilePath coded = levelPathOf(xl);
    if (coded.isEmpty()) continue;
    const TFilePath file = levelFileOnDisk(*scene, coded);
    if (used.contains(keyOf(file)) || !inOwnImportFolder(scene, file) ||
        !TSystem::doesExistFileOrLevel(file))
      continue;
    const QString name = QString::fromStdWString(file.withoutParentDir()
                                                     .getWideString());
    if (sidecars.contains(name, Qt::CaseInsensitive)) continue;
    if (ownFolderOf(scene, file) != "extras") drawnLevels << name;
    TFilePathSet files;
    files.push_back(file);
    if (xl->getSimpleLevel())
      TXshSimpleLevel::getFiles(scene->decodeFilePath(coded), files);
    for (const TFilePath &f : files) {
      if (seen.contains(keyOf(f)) || used.contains(keyOf(f)) ||
          !inOwnImportFolder(scene, f))
        continue;
      seen.insert(keyOf(f));
      toTrash.push_back(f);
      bytes += sizeOnDisk(f);
      listed << f.getQString();
    }
  }

  // Singular and plural spelled out: tr()'s %n needs a loaded translation,
  // and in English there is none, so "%1 levels" read "1 levels".
  const int nUnused = int(unused.size());
  const QString unusedText =
      nUnused == 1 ? QObject::tr("1 unused level")
                   : QObject::tr("%1 unused levels").arg(nUnused);

  QMessageBox box(app->getMainWindow());
  box.setIcon(QMessageBox::Warning);
  box.setWindowTitle(QObject::tr("Remove Unused Levels and Files"));
  if (toTrash.empty())
    box.setText(QObject::tr("%1 will be removed from the "
                            "cast.\nNo file can go to the Trash: they are "
                            "outside this scene's folder, or another scene "
                            "uses them.")
                    .arg(unusedText));
  else {
    const int nFiles = int(toTrash.size());
    const QString filesText =
        nFiles == 1 ? QObject::tr("1 file (%1 MB)")
                          .arg(bytes / (1024 * 1024))
                    : QObject::tr("%1 files (%2 MB)")
                          .arg(nFiles)
                          .arg(bytes / (1024 * 1024));
    box.setText(QObject::tr("%1 will be removed from the cast, "
                            "the scene will be saved, and %2 "
                            "that no scene of the project's scenes folder uses "
                            "will go to the Trash.\nThey can be put back from "
                            "the Trash. This cannot be undone with Undo.")
                    .arg(unusedText)
                    .arg(filesText));
    if (!drawnLevels.isEmpty())
      box.setInformativeText(
          (drawnLevels.size() == 1
               ? QObject::tr("Among them, 1 level was not imported but made "
                             "in this project, and no scene uses it:\n%1")
               : QObject::tr("Among them, %1 levels were not imported but "
                             "made in this project, and no scene uses them:"
                             "\n%2")
                     .arg(drawnLevels.size()))
              .arg(drawnLevels.join("\n")));
    box.setDetailedText(listed.join("\n"));
  }
  box.setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
  box.setDefaultButton(QMessageBox::Cancel);
  if (box.exec() != QMessageBox::Ok) return;

  TUndoManager *um = TUndoManager::manager();
  um->beginBlock();
  for (TXshLevel *xl : unused) {
    um->add(new DeleteLevelUndo(xl));
    levelSet->removeLevel(xl);
  }
  um->endBlock();
  app->getCurrentXsheet()->notifyXsheetChanged();
  app->getCurrentScene()->notifyCastChange();
  if (toTrash.empty()) return;

  if (!IoCmd::saveScene()) {
    DVGui::warning(QObject::tr("The scene was not saved: no file has gone "
                               "to the Trash."));
    return;
  }
  // QFile::moveToTrash, not TSystem::moveFileOrLevelToRecycleBin: on macOS
  // that one renames into the START-UP disk's Trash by bare name — a file on
  // another disk is copied across, «Put Back» does not know where it came
  // from, and two «sub.0001.mesh» from different folders overwrite each
  // other (seen on 2026-12-11, sh350). The system's own Trash keeps each
  // file on its disk and renames a clash. And a log of where each one went,
  // so any can be put back by hand.
  QStringList kept, log;
  for (const TFilePath &f : toTrash) {
    for (const QString &file : filesOnDisk(f)) {
      QString inTrash;
      if (QFile::moveToTrash(file, &inTrash))
        log << file + "\t" + inTrash;
      else
        kept << file;
    }
  }
  // Undo would bring back levels whose files are now in the Trash, and the
  // next save would write them broken (review 2026-12-11 C2).
  if (!log.isEmpty()) TUndoManager::manager()->reset();
  if (!log.isEmpty()) {
    const QString logPath =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) +
        "/trashed_files.txt";
    QDir().mkpath(QFileInfo(logPath).path());
    QFile out(logPath);
    if (!out.open(QIODevice::Append | QIODevice::Text))
      DVGui::warning(QObject::tr("The list of trashed files could not be "
                                 "written to %1. They went to the Trash "
                                 "as:\n%2")
                         .arg(logPath)
                         .arg(log.join("\n")));
    else {
      out.write(QString("# %1 — %2\n")
                    .arg(QDateTime::currentDateTime().toString(Qt::ISODate))
                    .arg(scene->getScenePath().getQString())
                    .toUtf8());
      out.write((log.join("\n") + "\n").toUtf8());
    }
  }
  if (!kept.isEmpty())
    DVGui::warning(QObject::tr("These files could not go to the Trash and "
                               "are still in place:\n%1")
                       .arg(kept.join("\n")));
}

}  // namespace

class RemoveUnusedLevelsAndFilesCommand final : public MenuItemHandler {
public:
  RemoveUnusedLevelsAndFilesCommand()
      : MenuItemHandler(MI_RemoveUnusedAndFiles) {}
  void execute() override { removeUnusedLevelsAndFiles(); }
} removeUnusedLevelsAndFilesCommand;

//=============================================================================
// RemoveLevelCommand
//-----------------------------------------------------------------------------

class RemoveLevelCommand final : public MenuItemHandler {
public:
  RemoveLevelCommand() : MenuItemHandler(MI_RemoveLevel) {}

  void execute() override {
    TXsheet *xsheet = TApp::instance()->getCurrentXsheet()->getXsheet();
    CastSelection *castSelection =
        dynamic_cast<CastSelection *>(TSelection::getCurrent());
    if (!castSelection) return;

    std::vector<TXshLevel *> levels;
    castSelection->getSelectedLevels(levels);
    if (levels.empty()) {
      DVGui::error("No level selected");  // E_NoSelectedLevel
      return;
    }
    int count = 0;
    for (int i = 0; i < (int)levels.size(); i++)
      if (LevelCmd::removeLevelFromCast(levels[i])) count++;
    if (count == 0) return;
    TApp::instance()->getCurrentXsheet()->notifyXsheetChanged();
    TApp::instance()->getCurrentScene()->notifyCastChange();
  }

} removeLevelCommand;

//=============================================================================
namespace {
//-----------------------------------------------------------------------------

TFilePath getUnpaintedLevelPath(TXshSimpleLevel *simpleLevel) {
  ToonzScene *scene   = simpleLevel->getScene();
  TFilePath levelPath = scene->decodeFilePath(simpleLevel->getPath());
  if (levelPath.isEmpty()) return TFilePath();
  std::string name = levelPath.getName() + "_np." + levelPath.getType();
  return levelPath.getParentDir() + "nopaint\\" + TFilePath(name);
}

//-----------------------------------------------------------------------------

void getLevelSelectedFids(std::set<TFrameId> &fids, TXshSimpleLevel *level,
                          int r0, int c0, int r1, int c1) {
  TXsheet *xsheet = TApp::instance()->getCurrentXsheet()->getXsheet();
  int c, r;
  for (c = c0; c <= c1; c++)
    for (r = r0; r <= r1; r++) {
      TXshCell cell             = xsheet->getCell(r, c);
      TXshSimpleLevel *curLevel = (!cell.isEmpty()) ? cell.getSimpleLevel() : 0;
      if (curLevel != level) continue;
      fids.insert(cell.getFrameId());
    }
}

//-----------------------------------------------------------------------------

bool loadFids(const TFilePath &path, TXshSimpleLevel *sl,
              const std::set<TFrameId> &selectedFids) {
  assert(sl && !selectedFids.empty());

  TLevelReaderP levelReader = TLevelReaderP(path);
  if (!levelReader.getPointer()) return false;

  // Carico il livello e sostituisco i frames.
  TLevelP level = levelReader->loadInfo();
  if (!level || level->getFrameCount() == 0) return false;
  TLevel::Iterator levelIt         = level->begin();
  bool almostOneUnpaintedFidLoaded = false;
  for (; levelIt != level->end(); ++levelIt) {
    TFrameId fid                          = levelIt->first;
    std::set<TFrameId>::const_iterator it = selectedFids.find(fid);
    if (it == selectedFids.end()) continue;
    TImageP img = levelReader->getFrameReader(fid)->load();
    if (!img.getPointer()) continue;
    almostOneUnpaintedFidLoaded = true;
    sl->setFrame(fid, img);
  }
  if (almostOneUnpaintedFidLoaded) {
    invalidateIcons(sl, selectedFids);
    return true;
  }
  return false;
}

//-----------------------------------------------------------------------------

bool loadUnpaintedFids(TXshSimpleLevel *sl,
                       const std::set<TFrameId> &selectedFids) {
  TFilePath path = getUnpaintedLevelPath(sl);

  if (!TSystem::doesExistFileOrLevel(path)) {
    DVGui::error(QObject::tr(
        "No cleaned up drawings available for the current selection."));
    return false;
  }

  return loadFids(path, sl, selectedFids);
}

//-----------------------------------------------------------------------------

bool loadLastSaveFids(TXshSimpleLevel *sl,
                      const std::set<TFrameId> &selectedFids) {
  TFilePath path = sl->getPath();
  path           = sl->getScene()->decodeFilePath(path);

  if (!TSystem::doesExistFileOrLevel(path)) {
    DVGui::error(
        QObject::tr("No saved drawings available for the current selection."));
    return false;
  }

  return loadFids(path, sl, selectedFids);
}

//=============================================================================
// Undo RevertToCommandUndo
//-----------------------------------------------------------------------------

class RevertToCommandUndo final : public TUndo {
  TXshSimpleLevel *m_sl;
  std::vector<QString> m_replacedImgsId;
  std::set<TFrameId> m_selectedFids;
  bool m_isCleanedUp;

public:
  RevertToCommandUndo(TXshSimpleLevel *sl, std::set<TFrameId> &selectedFids,
                      bool isCleanedUp)
      : m_sl(sl), m_selectedFids(selectedFids), m_isCleanedUp(isCleanedUp) {
    static int revertToCommandCount = 0;
    for (auto const &fid : m_selectedFids) {
      if (!sl->isFid(fid)) continue;
      TImageP image = sl->getFrame(fid, false);
      assert(image);
      QString newImageId = "RevertToUndo" +
                           QString::number(revertToCommandCount) + "-" +
                           QString::number(fid.getNumber());
      TImageCache::instance()->add(newImageId, image->cloneImage());
      m_replacedImgsId.push_back(newImageId);
    }
    revertToCommandCount++;
  }

  ~RevertToCommandUndo() {
    int i;
    for (i = 0; i < (int)m_replacedImgsId.size(); i++)
      TImageCache::instance()->remove(m_replacedImgsId[i]);
  }

  void undo() const override {
    assert((int)m_replacedImgsId.size() == (int)m_selectedFids.size());
    int i = 0;
    for (auto const &fid : m_selectedFids) {
      QString imageId = m_replacedImgsId[i];
      TImageP img = TImageCache::instance()->get(imageId, false)->cloneImage();
      if (!img.getPointer()) continue;
      m_sl->setFrame(fid, img);
    }
    TApp::instance()->getCurrentXsheet()->notifyXsheetChanged();
    invalidateIcons(m_sl, m_selectedFids);
  }

  void redo() const override {
    if (m_isCleanedUp)
      loadUnpaintedFids(m_sl, m_selectedFids);
    else
      loadLastSaveFids(m_sl, m_selectedFids);
    TApp::instance()->getCurrentXsheet()->notifyXsheetChanged();
  }

  int getSize() const override {
    return sizeof(*this) + m_selectedFids.size() * sizeof(TFrameId);
  }

  QString getHistoryString() override {
    return QObject::tr("Revert To %1  : Level %2")
        .arg((m_isCleanedUp) ? QString("Cleaned Up") : QString("Last Saved"))
        .arg(QString::fromStdWString(m_sl->getName()));
  }
};

//-----------------------------------------------------------------------------
/*--isCleanedUpが	Trueのとき： "revert to cleaned up" コマンド
                                        Falseのとき："revert to last saved"
コマンド
--*/
void revertTo(bool isCleanedUp) {
  TApp *app = TApp::instance();

  TFilmstripSelection *filmstripSelection =
      dynamic_cast<TFilmstripSelection *>(TSelection::getCurrent());
  TCellSelection *cellSelection =
      dynamic_cast<TCellSelection *>(TSelection::getCurrent());

  /*-- FilmStrip選択の場合 --*/
  if (filmstripSelection) {
    std::set<TFrameId> selectedFids = filmstripSelection->getSelectedFids();
    TXshSimpleLevel *sl             = app->getCurrentLevel()->getSimpleLevel();
    if (!sl || selectedFids.empty()) {
      DVGui::error(QObject::tr("The current selection is invalid."));
      return;
    }
    RevertToCommandUndo *undo =
        new RevertToCommandUndo(sl, selectedFids, isCleanedUp);
    bool commandExecuted = false;
    if (isCleanedUp)
      commandExecuted = loadUnpaintedFids(sl, selectedFids);
    else
      commandExecuted = loadLastSaveFids(sl, selectedFids);
    if (!commandExecuted)
      delete undo;
    else {
      TUndoManager::manager()->add(undo);
      if (isCleanedUp) sl->setDirtyFlag(true);
    }
    app->getCurrentLevel()->notifyLevelChange();
  }
  /*-- セル選択の場合 --*/
  else if (cellSelection) {
    std::set<TXshSimpleLevel *> levels;
    int r0, r1, c0, c1;
    cellSelection->getSelectedCells(r0, c0, r1, c1);
    TXsheet *xsheet = app->getCurrentXsheet()->getXsheet();
    // Cerco tutti i livelli, con estensensione "tlv", contenuti nella selezione
    bool selectionContainLevel = false;
    /*-- セル選択範囲の各セルについて --*/
    int c, r;
    for (c = c0; c <= c1; c++)
      for (r = r0; r <= r1; r++) {
        TXshCell cell          = xsheet->getCell(r, c);
        TXshSimpleLevel *level = (!cell.isEmpty()) ? cell.getSimpleLevel() : 0;
        if (!level) continue;
        std::string ext = level->getPath().getType();
        int type        = level->getType();
        /*-- Revert可能なLevelタイプの条件 --*/
        if ((isCleanedUp && type == TZP_XSHLEVEL) ||
            (!isCleanedUp && (type == TZP_XSHLEVEL || type == PLI_XSHLEVEL ||
                              type == OVL_XSHLEVEL))) {
          levels.insert(level);
          selectionContainLevel = true;
        }
      }
    if (levels.empty() || !selectionContainLevel) {
      DVGui::error(
          QObject::tr("The Reload command is not supported for "
                      "the current selection."));
      return;
    }
    // Per ogni livello trovo i TFrameId contenuti nella selezione e richiamo
    // loadLastSaveFids.
    TUndoManager::manager()->beginBlock();
    std::set<TXshSimpleLevel *>::iterator it = levels.begin();
    /*-- Revert対象の各レベルについて --*/
    for (auto const sl : levels) {
      std::set<TFrameId> selectedFids;
      /*- 選択範囲のFrameIdを取得する -*/
      getLevelSelectedFids(selectedFids, *it, r0, c0, r1, c1);
      RevertToCommandUndo *undo =
          new RevertToCommandUndo(sl, selectedFids, isCleanedUp);
      bool commandExecuted = false;
      /*- "Revert to Cleaned up" の場合 -*/
      if (isCleanedUp) commandExecuted = loadUnpaintedFids(sl, selectedFids);
      /*- "Revert to Last Saved" の場合 -*/
      else
        commandExecuted = loadLastSaveFids(sl, selectedFids);
      if (!commandExecuted)
        delete undo;
      else {
        TUndoManager::manager()->add(undo);
        if (isCleanedUp) sl->setDirtyFlag(true);
      }
    }
    TUndoManager::manager()->endBlock();
    app->getCurrentXsheet()->notifyXsheetChanged();
  } else
    DVGui::error(QObject::tr("The current selection is invalid."));
}

//-----------------------------------------------------------------------------
}  // namespace
//=============================================================================

//=============================================================================
// RevertToCleanedUpCommand
//-----------------------------------------------------------------------------

class RevertToCleanedUpCommand final : public MenuItemHandler {
public:
  RevertToCleanedUpCommand() : MenuItemHandler(MI_RevertToCleanedUp) {}

  void execute() override { revertTo(true); }

} revertToCleanedUpCommand;

//=============================================================================
// RevertToLastSaveCommand
//-----------------------------------------------------------------------------

class RevertToLastSaveCommand final : public MenuItemHandler {
public:
  RevertToLastSaveCommand() : MenuItemHandler(MI_RevertToLastSaved) {}

  void execute() override { revertTo(false); }

} revertToLastSaveCommand;

//-----------------------------------------------------------------------------
namespace {
class addLevelToCastUndo final : public TUndo {
  TXshLevelP m_xl;
  std::wstring m_newName, m_oldName;

public:
  addLevelToCastUndo(TXshLevel *xl, const std::wstring newName = L"",
                     const std::wstring oldName = L"")
      : m_xl(xl), m_newName(newName), m_oldName(oldName) {}

  void undo() const override {
    TLevelSet *levelSet =
        TApp::instance()->getCurrentScene()->getScene()->getLevelSet();
    levelSet->removeLevel(m_xl.getPointer());
    if (m_oldName != L"") m_xl->setName(m_oldName);
    if (m_isLastInBlock)
      TApp::instance()->getCurrentScene()->notifyCastChange();
  }
  void redo() const override {
    TLevelSet *levelSet =
        TApp::instance()->getCurrentScene()->getScene()->getLevelSet();
    if (m_newName != L"") m_xl->setName(m_newName);
    levelSet->insertLevel(m_xl.getPointer());
    if (m_isLastInRedoBlock)
      TApp::instance()->getCurrentScene()->notifyCastChange();
  }

  int getSize() const override { return sizeof *this + 100; }

  QString getHistoryString() override {
    return QObject::tr("Add Level to Scene Cast : %1")
        .arg(QString::fromStdWString(m_xl->getName()));
  }
};

};  // namespace

void LevelCmd::addMissingLevelsToCast(const QList<TXshColumnP> &columns) {
  // make sure that the levels contained in the pasted columns are registered in
  // the scene cast it may rename the level if there is another level with the
  // same name
  std::set<TXshLevel *> levels;
  // obtain level set contained in the specified columns
  // it is used for checking and updating the scene cast when pasting
  // based on TXsheet::getUsedLevels
  for (auto column : columns) {
    if (!column) continue;

    TXshCellColumn *cellColumn = column->getCellColumn();
    if (!cellColumn) continue;

    int r0, r1;
    if (!cellColumn->getRange(r0, r1)) continue;

    TXshLevel *level = 0;
    for (int r = r0; r <= r1; r++) {
      TXshCell cell = cellColumn->getCell(r);
      if (cell.isEmpty() || !cell.m_level) continue;

      if (level != cell.m_level.getPointer()) {
        level = cell.m_level.getPointer();
        levels.insert(level);
        if (level->getChildLevel()) {
          TXsheet *childXsh = level->getChildLevel()->getXsheet();
          childXsh->getUsedLevels(levels);
        }
      }
    }
  }
  LevelCmd::addMissingLevelsToCast(levels);
}

void LevelCmd::addMissingLevelsToCast(std::set<TXshLevel *> &levels) {
  // remove zerary fx levels which are not registered in the cast
  for (auto it = levels.begin(); it != levels.end();) {
    if ((*it)->getZeraryFxLevel())
      it = levels.erase(it);
    else
      ++it;
  }

  if (levels.empty()) return;
  TUndoManager::manager()->beginBlock();
  TLevelSet *levelSet =
      TApp::instance()->getCurrentScene()->getScene()->getLevelSet();
  bool castChanged = false;
  // for each level
  for (auto level : levels) {
    std::wstring levelName = level->getName();

    // search by level name
    if (TXshLevel *levelInCast = levelSet->getLevel(levelName)) {
      // continue if it is the same level. This should be in most cases
      if (level == levelInCast) continue;

      // if the the name is occupied by another level, then rename and register
      // it
      std::wstring oldName = levelName;
      NameModifier nm(levelName);
      levelName = nm.getNext();
      while (1) {
        TXshLevel *existingLevel = levelSet->getLevel(levelName);
        // if the level name is not used in the cast, nothing to do
        if (!existingLevel) break;
        // try if the existing level is unused in the xsheet and remove from the
        // cast
        else if (Preferences::instance()->isAutoRemoveUnusedLevelsEnabled() &&
                 LevelCmd::removeLevelFromCast(
                     existingLevel,
                     TApp::instance()->getCurrentScene()->getScene(), false)) {
          DVGui::info(
              QObject::tr("Removed unused level %1 from the scene cast. (This "
                          "behavior can be disabled in Preferences.)")
                  .arg(QString::fromStdWString(levelName)));
          break;
        }
        levelName = nm.getNext();
      }
      addLevelToCastUndo *undo =
          new addLevelToCastUndo(level, levelName, oldName);
      undo->m_isLastInRedoBlock = false;  // prevent to emit signal
      undo->redo();
      TUndoManager::manager()->add(undo);
      castChanged = true;
    }
    // if not found
    else {
      // register the level
      addLevelToCastUndo *undo = new addLevelToCastUndo(level);
      undo->redo();
      TUndoManager::manager()->add(undo);
      castChanged = true;
    }
  }

  TUndoManager::manager()->endBlock();

  if (castChanged) TApp::instance()->getCurrentScene()->notifyCastChange();
}

//=============================================================================
//
// ZtoryDumpVectorLevelCommand — STRUMENTO DI LAVORO, non una feature
//
// Scrive i tratti del livello vettoriale corrente in un JSON accanto al file
// del livello. Serve all'esperimento del proxy 3D: per agganciare un disegno
// vero a un ovale servono i punti di controllo nelle coordinate ESATTE di
// Toonz, e ricostruirle da fuori vorrebbe dire scrivere un lettore PLI e
// inventarsi il formato.
//
// Butta fuori TUTTI i frame del livello in un colpo: un turnaround sta su piu'
// frame dello stesso livello, e chiederli uno per uno sarebbe una tortura.
//
// Un punto di controllo ogni 4 e' un punto di controllo UTENTE (uno stroke
// Toonz e' una catena di quadratiche, vedi ControlPointEditorStroke), quindi il
// JSON riporta sia i punti grezzi sia quali indici sono quelli maneggiabili.
//
//-----------------------------------------------------------------------------

class ZtoryDumpVectorLevelCommand final : public MenuItemHandler {
public:
  ZtoryDumpVectorLevelCommand() : MenuItemHandler(MI_ZtoryDumpVectorLevel) {}

  void execute() override {
    TApp *app           = TApp::instance();
    TXshLevel *xl       = app->getCurrentLevel()->getLevel();
    TXshSimpleLevel *sl = xl ? xl->getSimpleLevel() : 0;
    if (!sl || sl->getType() != PLI_XSHLEVEL) {
      DVGui::warning(tr("Select a vector level first."));
      return;
    }

    std::vector<TFrameId> fids;
    sl->getFids(fids);
    if (fids.empty()) {
      DVGui::warning(tr("The level has no drawings."));
      return;
    }

    TFilePath lp = sl->getScene()->decodeFilePath(sl->getPath());
    TFilePath out =
        lp.getParentDir() + TFilePath(lp.getWideName() + L".strokes.json");

    QFile f(QString::fromStdWString(out.getWideString()));
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      DVGui::warning(tr("Cannot write %1")
                         .arg(QString::fromStdWString(out.getWideString())));
      return;
    }
    QTextStream o(&f);

    o << "{\n  \"level\": \""
      << QString::fromStdWString(sl->getName()).replace("\"", "'") << "\",\n";
    o << "  \"note\": \"coordinate Toonz, unita' di stage. Un punto di "
         "controllo ogni 4 e' un punto UTENTE.\",\n";
    o << "  \"frames\": [\n";

    int nStrokes = 0;
    for (int i = 0; i < (int)fids.size(); i++) {
      TVectorImageP vi = sl->getFrame(fids[i], false);
      o << "    { \"fid\": " << fids[i].getNumber() << ", \"strokes\": [\n";
      const int sc = vi ? (int)vi->getStrokeCount() : 0;
      for (int s = 0; s < sc; s++) {
        const TStroke *st = vi->getStroke(s);
        const int n       = st->getControlPointCount();
        nStrokes++;
        o << "      { \"index\": " << s << ", \"selfLoop\": "
          << (st->isSelfLoop() ? "true" : "false")
          << ", \"style\": " << st->getStyle()
          << ", \"userPointIndexes\": [";
        for (int k = 0; k < n; k += 4) o << (k ? ", " : "") << k;
        o << "],\n        \"cp\": [";
        for (int k = 0; k < n; k++) {
          TThickPoint p = st->getControlPoint(k);
          o << (k ? ", " : "") << "[" << p.x << ", " << p.y << ", " << p.thick
            << "]";
        }
        o << "] }" << (s + 1 < sc ? "," : "") << "\n";
      }
      o << "    ] }" << (i + 1 < (int)fids.size() ? "," : "") << "\n";
    }
    o << "  ]\n}\n";
    f.close();

    DVGui::info(tr("%1 drawing(s), %2 stroke(s) written to\n%3")
                    .arg(fids.size())
                    .arg(nStrokes)
                    .arg(QString::fromStdWString(out.getWideString())));
  }

} ztoryDumpVectorLevelCommand;
