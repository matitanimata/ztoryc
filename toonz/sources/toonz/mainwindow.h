#pragma once

#ifndef TESTCUSTOMTAB_H
#define TESTCUSTOMTAB_H

#include "tfilepath.h"
#include "toonzqt/menubarcommand.h"

#include <QtWidgets/QMainWindow>
#include <map>
#include <QAction>
#include <QString>

#include "../toonzqt/tdockwindows.h"

class QStackedWidget;
class QSlider;
class TPanel;
class UpdateChecker;
class TopBar;
class MainToolbar;
class StatusBar;
class AboutPopup;
//-----------------------------------------------------------------------------

class Room final : public TMainWindow {
  Q_OBJECT

  TFilePath m_path;
  QString m_name;
  QString m_trName;

public:
  Room(QWidget *parent = 0, Qt::WindowFlags flags = Qt::WindowFlags())
      : TMainWindow(parent, flags) {}

  ~Room() {}

  TFilePath getPath() const { return m_path; }
  void setPath(TFilePath path) { m_path = path; }

  QString getName() const { return m_name; }
  void setName(QString name);

  QString getTrName() const { return m_trName; }

  void save();
  std::pair<DockLayout *, DockLayout::State> load(const TFilePath &fp);
  void reload();
};

//-----------------------------------------------------------------------------

class MainWindow final : public QMainWindow {
  Q_OBJECT

  bool m_saveSettingsOnQuit;
  // Ztoryc: «render the queue, then quit» was chosen — the app closes by
  // itself once the queue and its Kitsu uploads are done.
  bool m_quitAfterQueue = false;
  bool askAboutRenderQueue();  // false = do not quit now
  bool m_shownOnce = false;
  int m_oldRoomIndex;
  bool m_isSwitchingRooms;
  bool m_isHandlingWorkflow = false;  // re-entrancy guard for workflow handlers
  QString m_currentRoomsChoice;
  UpdateChecker *m_updateChecker;

  TopBar *m_topBar;
  MainToolbar *m_mainToolbar;
  StatusBar *m_statusBar;
  AboutPopup *m_aboutPopup;
  QDialog *m_transparencyTogglerWindow;
  QSlider *m_transparencySlider;
  QActionGroup *m_toolsActionGroup;

  QStackedWidget *m_stackedWidget;

  /*-- show layout name in the title bar --*/
  QString m_layoutName;
  std::vector<std::pair<DockLayout *, DockLayout::State>> m_panelStates;

public:
  MainWindow(const QString &argumentLayoutFileName, QWidget *parent = 0,
             Qt::WindowFlags flags = Qt::WindowFlags());
  ~MainWindow();

  void startupFloatingPanels();

  void onQuit();
  void onUndo();
  void onRedo();
  void onNewScene();
  void onLoadScene();
  void onNewZtorycInstance();
  void onSaveSceneVersion();
  void onLoadSubScene();
  void onImportAssets();
  void resetRoomsLayout();
  void maximizePanel();
  void fullScreenWindow();
  void autofillToggle();
  void onUpgradeTabPro();
  void onAbout();
  void onOpenOnlineManual();
  // void onSupportTahoma2D();
  void onOpenWhatsNew();
  void onOpenCommunityForum();
  void onOpenReportABug();
  void onOpenCrashReportFolder();
  void checkForUpdates();
  int getRoomCount() const;
  Room *getRoom(int index) const;
  Room *getRoomByName(QString &roomName);
  void switchToRoom(const QString &name);
  // Toggle main-window chrome (TopBar menubar + room tabs, native menu entries,
  // main toolbar) for the current room: hidden in the standalone Production
  // room, restored elsewhere. Idempotent; called on room change AND at startup
  // (which restores the last room directly, bypassing switchRoomChoice).
  void applyRoomChrome();
  // Enter the standalone "Production" room set (just the Production Tracker, no
  // other rooms — it's not a scene). Loading/creating a scene leaves it by
  // re-applying a normal workflow's rooms.
  void enterProductionTrackerRoom() { switchRoomChoice("Production"); }

  Room *getCurrentRoom() const;
  void refreshWriteSettings();

  // Ztoryc toolbar dedup: in rooms holding both a Storyboard (Board) and an
  // Animatic panel, hide the Board's duplicate shot-op buttons (the Animatic
  // owns shot ops). Idempotent; safe to call on every room change / startup.
  void updateZtoryToolbarDedup();

  void onNewVectorLevelButtonPressed();
  void onNewAssistantsLevelButtonPressed();
  void onNewToonzRasterLevelButtonPressed();
  void onNewRasterLevelButtonPressed();
  void clearCacheFolder();

  QString getLayoutName() { return m_layoutName; }

  void setSaveSettingsOnQuit(bool allowSave) {
    m_saveSettingsOnQuit = allowSave;
  }

protected:
  void showEvent(QShowEvent *) override;
  void closeEvent(QCloseEvent *) override;
  void readSettings(const QString &layoutFileName);
  void writeSettings();

private:
  /*!Must be call before readSettings().*/
  void defineActions();

  Room *create2DRoom();
  Room *createStopMotionRoom();
  Room *createTimingRoom();
  Room *createFXRoom();
  Room *createBrowserRoom();

  QAction *createAction(const char *id, const char *name,
                        const QString &defaultShortcut, QString newStatusTip,
                        CommandType type        = MenuFileCommandType,
                        const char *iconSVGName = "");
  QAction *createRightClickMenuAction(const char *id, const char *name,
                                      const QString &defaultShortcut,
                                      const char *iconSVGName = "",
                                      QString newStatusTip    = "");
  QAction *createMenuFileAction(const char *id, const char *name,
                                const QString &defaultShortcut,
                                const char *iconSVGName = "",
                                QString newStatusTip    = "");
  QAction *createMenuEditAction(const char *id, const char *name,
                                const QString &defaultShortcut,
                                const char *iconSVGName = "",
                                QString newStatusTip    = "");
  QAction *createMenuScanCleanupAction(const char *id, const char *name,
                                       const QString &defaultShortcut,
                                       const char *iconSVGName = "",
                                       QString newStatusTip    = "");
  QAction *createMenuLevelAction(const char *id, const char *name,
                                 const QString &defaultShortcut,
                                 const char *iconSVGName = "",
                                 QString newStatusTip    = "");
  QAction *createMenuXsheetAction(const char *id, const char *name,
                                  const QString &defaultShortcut,
                                  const char *iconSVGName = "",
                                  QString newStatusTip    = "");
  QAction *createMenuCellsAction(const char *id, const char *name,
                                 const QString &defaultShortcut,
                                 const char *iconSVGName = "",
                                 QString newStatusTip    = "");
  QAction *createMenuViewAction(const char *id, const char *name,
                                const QString &defaultShortcut,
                                const char *iconSVGName = "",
                                QString newStatusTip    = "");
  QAction *createMenuWindowsAction(const char *id, const char *name,
                                   const QString &defaultShortcut,
                                   const char *iconSVGName = "",
                                   QString newStatusTip    = "");

  QAction *createMenuPlayAction(const char *id, const char *name,
                                const QString &defaultShortcut,
                                const char *iconSVGName = "",
                                QString newStatusTip    = "");
  QAction *createMenuRenderAction(const char *id, const char *name,
                                  const QString &defaultShortcut,
                                  const char *iconSVGName = "",
                                  QString newStatusTip    = "");
  QAction *createMenuHelpAction(const char *id, const char *name,
                                const QString &defaultShortcut,
                                const char *iconSVGName = "",
                                QString newStatusTip    = "");
  QAction *createRGBAAction(const char *id, const char *name,
                            const QString &defaultShortcut,
                            const char *iconSVGName = "",
                            QString newStatusTip    = "");
  QAction *createFillAction(const char *id, const char *name,
                            const QString &defaultShortcut,
                            const char *iconSVGName = "",
                            QString newStatusTip    = "");
  QAction *createMenuAction(const char *id, const char *name,
                            QList<QString> list, QString newStatusTip = "",
                            bool isForRecentFiles = true);
  QAction *createToggle(const char *id, const char *name,
                        const QString &defaultShortcut, bool startStatus,
                        CommandType type, const char *iconSVGName = "",
                        QString newStatusTip = "");
  QAction *createToolAction(const char *id, const char *iconName,
                            const char *name, const QString &defaultShortcut,
                            QString newStatusTip = "");
  QAction *createViewerAction(const char *id, const char *name,
                              const QString &defaultShortcut,
                              const char *iconSVGName = "",
                              QString newStatusTip    = "");
  // For command bar, no shortcut keys
  QAction *createVisualizationButtonAction(const char *id, const char *name,
                                           const char *iconSVGName = "",
                                           QString newStatusTip    = "");

  QAction *createMiscAction(const char *id, const char *name,
                            const char *defaultShortcut,
                            QString newStatusTip = "");
  QAction *createToolOptionsAction(const char *id, const char *name,
                                   const QString &defaultShortcut,
                                   const char *iconSVGName = "",
                                   QString newStatusTip = "");
  QAction *createStopMotionAction(const char *id, const char *name,
                                  const QString &defaultShortcut,
                                  const char *iconSVGName = "",
                                  QString newStatusTip    = "");

  QAction *createSpecialModifierAction(const char *id, const char *name,
                                       const QString &defaultShortcut,
                                       QString newStatusTip = "");

protected slots:
  void onCurrentRoomChanged(int newRoomIndex);
  void onIndexSwapped(int firstIndex, int secondIndex);
  void insertNewRoom();
  void deleteRoom(int index);
  void renameRoom(int index, const QString name);
  void onMenuCheckboxChanged();
  void onWorkflowStoryboard();
  void onWorkflow2D();
  void onWorkflowCutout();
  void onWorkflowStopMotion();
  void onWorkflowCharacter();
  void switchRoomChoice(const QString &choice);
  void updateWorkflowMenuChecks();
  void clearRooms();

  // make InkCheck and Ink#1Check exclusive.
  void onInkCheckTriggered(bool on);
  void onInk1CheckTriggered(bool on);

  void onUpdateCheckerDone(bool);
  void onActiveViewerChanged();

  void toggleMainToolbar(bool);
  void toggleStatusBar(bool);
  void toggleTransparency(bool);
  void makeTransparencyDialog();

  void onHistoryChanged();

public slots:
  /*--- タイトルにシーン名を入れる ---*/
  void changeWindowTitle();
  /*--- FlipモジュールでタイトルバーにロードしたLevel名を表示 ---*/
  /*--- Cleanupモジュールでタイトルバーに進捗を表示 ---*/
  void changeWindowTitle(QString &);

signals:
  void exit(bool &);
};

class RecentFiles {
  friend class StartupPopup;
  friend class DvDirModelRootNode;
  friend class ProjectPopup;
  friend class ProjectSettingsPopup;
  QList<QString> m_recentScenes;
  QList<QString> m_recentSceneProjects;
  QList<QString> m_recentLevels;
  QList<QString> m_recentFlipbookImages;
  QList<QString> m_recentProjects;

  RecentFiles();

public:
  enum FileType { Scene, Level, Flip, Project, None };

  static RecentFiles *instance();
  ~RecentFiles();

  void addFilePath(QString path, FileType fileType, QString projectName = 0);
  void moveFilePath(int fromIndex, int toIndex, FileType fileType);
  void removeFilePath(int fromIndex, FileType fileType);
  QString getFilePath(int index, FileType fileType) const;
  QString getFileProject(QString fileName) const;
  QString getFileProject(int index) const;
  void clearRecentFilesList(FileType fileType);
  void clearAllRecentFilesList(bool saveNow = true);
  void loadRecentFiles();
  void saveRecentFiles();

  void updateStuffPath(QString oldPath, QString newPath);
  QList<QString> getFilesNameList(FileType fileType);

protected:
  void refreshRecentFilesMenu(FileType fileType);
};

#endif  // TESTCUSTOMTAB_H
