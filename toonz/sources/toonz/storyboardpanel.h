#pragma once
#ifndef STORYBOARDPANEL_H
#define STORYBOARDPANEL_H

#include "pane.h"
#include "toonz/toonzscene.h"
#include "toonz/txsheet.h"
#include "toonz/txshchildlevel.h"
#include "toonzqt/icongenerator.h"
#include "toonz/childstack.h"
#include "viewerpane.h"

#include <deque>
#include <utility>

#include <QWidget>
#include <QScrollArea>
#include <QGridLayout>
#include <QLabel>
#include <QTextEdit>
#include <QPushButton>
#include <QToolButton>
#include <QSpinBox>
#include <QFrame>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QResizeEvent>
#include <QPixmap>
#include <QLineEdit>
#include <QComboBox>
#include <QStackedWidget>

#include "ztorymodel.h"
#include "ztoryundo.h"
#include <set>
#include <utility>

class PanelWidget final : public QFrame {
  Q_OBJECT
  int  m_shotIndex;
  int  m_panelIndex;
  int  m_panelCount;
  int  m_fps;
  bool m_selected;
  bool m_followCurrent = false;  // «Follow»: the playhead is on this panel
  QLineEdit   *m_seqField;       // editable sequence label (shows number part only)
  QLabel      *m_seqLabel;       // "SQ:" header label — hidden in Simple mode
  QLineEdit   *m_shotLabel;      // editable shot label (shows number part only)
  QString      m_storedShotPrefix;  // e.g. "SH" — restored when shotNumber() is read
  QString      m_storedSeqPrefix;   // e.g. "SQ" — restored on seqLabelEdited
  QLabel      *m_panelLabel;
  QPushButton *m_prevPanelBtn = nullptr;  // ◀ navigate panels in collapsed view
  QPushButton *m_nextPanelBtn = nullptr;  // ▶
  QLabel      *m_durationLabel;
  QLabel      *m_totalLabel;
  QSpinBox    *m_totalSpin;
  QSpinBox    *m_durationSpin;
  QPushButton *m_matchButton;
  QLabel      *m_previewLabel;
  QPixmap      m_previewPixmap;
  QTextEdit   *m_dialogField;
  // «Chi parla», ricavato dal testo: la convenzione di sceneggiatura deve
  // vedersi anche nel Board, che e' dove lo script si incolla.
  QLabel      *m_speakersLabel = nullptr;
  void refreshSpeakersLabel();
  QTextEdit   *m_actionField;
  QTextEdit   *m_notesField;
  // Il breakdown dello shot: un bottone nel primo pannello che lo mostra in
  // un popup (Franco, 2026-11-23: una riga fissa allungava il pannello).
  QToolButton *m_breakdownBtn = nullptr;
  QString      m_breakdownShot;  // uuid of the shot the button speaks for
  void showBreakdownPopup();
  QLabel* makeFieldLabel(const QString &text);
  QString framesToTimecode(int frames) const;
  void    updateBorderStyle();
  // ── Light-direction gizmo editing (task 40 FASE 3) ────────────────────────
  // Edit mode + colour are shared by all panels and driven by the Board
  // toolbar; the drag-in-progress points are per-widget (normalized 0-1
  // over the preview area).
  static bool    s_lightEditMode;
  static int     s_openShot;
  static QString s_lightColor;
  bool    m_lightDragging = false;
  QPointF m_lightDragTail, m_lightDragTip;
  double  m_lightDragDepth = 0.0;   // mouse wheel during drag: -1..+1
  // Beam opening angle (degrees, Shift+wheel). Kept across drags so a chosen
  // softness applies to subsequent arrows too.
  double  m_lightDragSpread = 35.0;
  QPointF normalizedPreviewPos(const QPoint &pos) const;
public:
  static void setLightEditMode(bool on)        { s_lightEditMode = on; }
  // The shot open in the viewer (-1 at the animatic level): its panels get
  // the inside-shot yellow, the others are dimmed (Franco, 2026-10-20).
  static void setOpenShot(int si)              { s_openShot = si; }
  static void setLightColor(const QString &c)  { s_lightColor = c; }
  explicit PanelWidget(QWidget *parent = nullptr);
  void setShotIndex(int si);
  void setPanelIndex(int pi, int total);
  // T: takes arrows and typing only on the first panel, and not while the
  // animatic's video track is locked.
  void updateTotalEditable();
  void setFps(int fps);
  void setDuration(int frames);
  void setTotalDuration(int frames);
  void setPreviewPixmap(const QPixmap &px);
  void setSelected(bool sel);
  // «Follow» marker: a playhead-shaped bar on the top edge. Deliberately NOT
  // the selection — the playhead moves every frame in play, and selecting
  // would drag the shared selection and every copy/cut with it.
  void setFollowCurrent(bool on);
  void setDialog(const QString &t);
  void setAction(const QString &t);
  void setNotes(const QString &t);
  // Empty shotUuid hides the button (every panel but the shot's first, and
  // a shot not in the tracker yet).
  void setBreakdown(const QString &shotUuid, int count, const QString &tooltip);
  void setShotNumber(const QString &n);
  void setSeqLabel(const QString &seq);
  void setSeqVisible(bool visible);
  // Collapsed Board view ("one card per shot"): show ◀ ▶ to flip through the
  // shot's panels in place.  total<=1 hides the arrows.
  void setPanelNavigator(bool enabled, int total);
  void rescalePreview();
  int     shotIndex()  const { return m_shotIndex; }
  int     panelIndex() const { return m_panelIndex; }
  int     duration()   const;
  QString dialog()     const;
  QString action()     const;
  QString notes()      const;
  const QPixmap &previewPixmap() const { return m_previewPixmap; }
  bool    isSelected() const { return m_selected; }
  // Returns the full shot label (prefix + number), e.g. "SH020".
  // For Sequence-style combined labels, returns the SH part only.
  QString shotNumber() const;
  QList<QTextEdit *> textFields() const { return {m_dialogField, m_actionField, m_notesField}; }
signals:
  void totalDurationChanged(int frames);
  void editRequested(int shotIndex);
  void matchDurationRequested(int shotIndex);
  void durationChanged(int shotIndex, int panelIndex, int frames);
  void dataChanged(int shotIndex, int panelIndex);
  // Emitted when the user edits the SQ field; fullLabel is the reconstructed
  // sequence label including prefix, e.g. "SQ020".
  void seqLabelEdited(int shotIndex, QString fullLabel);
  void clicked(int shotIndex, int panelIndex, Qt::KeyboardModifiers modifiers);
  // Collapsed view: user clicked ◀ (delta=-1) or ▶ (delta=+1) to change which
  // panel of this shot is shown.
  void panelNavRequested(int shotIndex, int delta);
  void dropReceived(int fromShot, int toShot);
  // Emitted from resizeEvent when the stored pixmap is too small to fill the
  // panel at native (HiDPI) resolution — StoryboardPanel re-renders on receipt.
  void previewRerenderNeeded(int shotIdx, int panelIdx);
  // Light-direction gizmo placed by drag (coords normalized 0-1, depth from
  // mouse wheel) or removal requested by right-click in light edit mode.
  void lightPlaced(int shotIndex, int panelIndex,
                   double tailX, double tailY, double tipX, double tipY,
                   double depth, double spread);
  void lightRemoveRequested(int shotIndex, int panelIndex);
protected:
  //! Draws the selection highlight. Kept out of the stylesheet on purpose:
  //! QWidget::setStyleSheet() reparses the CSS and re-polishes the widget AND
  //! its whole child subtree, and Qt's selector matching runs per rule per
  //! node — doing that on every selection change made clicking clips in the
  //! Animatic timeline cost ~68% of the frame time on a large storyboard
  //! (measured with sample). The base look stays in the stylesheet, applied
  //! once; only the highlight is painted.
  void paintEvent(QPaintEvent *e) override;
  void mousePressEvent(QMouseEvent *e) override;
  void mouseMoveEvent(QMouseEvent *e) override;
  void mouseReleaseEvent(QMouseEvent *e) override;
  void wheelEvent(QWheelEvent *e) override;
  void mouseDoubleClickEvent(QMouseEvent *e) override;
  void resizeEvent(QResizeEvent *e) override;
  void dragEnterEvent(QDragEnterEvent *e) override;
  void dragMoveEvent(QDragMoveEvent *e) override;
  void dropEvent(QDropEvent *e) override;
  void enterEvent(QEvent *e) override;
  void leaveEvent(QEvent *e) override;
private slots:
  void onDurationSpinChanged(int value);
};

#include "saveloadqsettings.h"

class QSettings;

class StoryboardPanel final : public TPanel {
  Q_OBJECT
  QScrollArea *m_scrollArea;
  QWidget     *m_container;
  QGridLayout *m_grid;
  QToolButton *m_addShotButton;
  QToolButton *m_deleteButton;
  QToolButton *m_mergeButton;
  QToolButton *m_copyButton;
  QToolButton *m_cloneButton;
  QToolButton *m_pasteButton;
  QToolButton *m_followBtn = nullptr;  // «Follow» (hidden beside a timeline)
  // «Follow»: the panel currently marked, and where each shot sits on the
  // animatic timeline (true start, net duration, dissolve head offset),
  // cached because the playhead moves every frame in play.
  int m_followShot = -1, m_followPanel = -1;
  struct FollowSpan { int start = 0, duration = 0, head = 0; };
  std::vector<FollowSpan> m_followSpans;
  bool m_followSpansDirty = true;
  void rebuildFollowSpans();
  int  timelineFrameOfPanel(int shotIdx, int panelIdx);
  void setFollowMarker(int shotIdx, int panelIdx, bool scroll);
  void onFollowFrameChanged(bool scroll = true);
QToolButton *m_numberingBtn;   // ⚙ Numbering config button
QToolButton *m_lockBoardBtn = nullptr;  // Lock Storyboard (approved)
  QTimer      *m_panelDetectTimer;
  QToolButton *m_exportPdfButton;
  QToolButton *m_exportSpreadsheetButton;
  QToolButton *m_techniqueButton;
  QToolButton *m_exportShotsButton;
  QToolButton *m_exportAnimaticButton;
  QToolButton *m_exportLayoutButton = nullptr;
  QToolButton *m_camLabelButton;   // toggle camera-move type labels on thumbnails
  bool         m_showCamMoveType = true;  // persisted in QSettings
  // Light-direction gizmo (task 40 FASE 3)
  QToolButton *m_lightEditButton  = nullptr; // checkable: drag-to-place mode
  QToolButton *m_lightShowButton  = nullptr; // checkable: visibility (shortcut L)
  QToolButton *m_lightColorButton = nullptr; // colour swatch → QColorDialog
  bool         m_showLights = true; // persisted in QSettings
  QSpinBox    *m_columnsPerRowSpin;
  // Tetto ai pannelli generati dai livelli in animazione piena — vedi
  // detectAndUpdatePanels(). Persistito in Ztoryc/MaxPanelsPerSecond.
  QSpinBox    *m_maxPanelsPerSecSpin;
  QToolButton *m_excludeHiddenButton;
  // "Compact view": one card per shot (show only the current panel), with
  // ◀ ▶ to navigate panels in place.  Useful for animated scenes that generate
  // one panel per keyframe/frame.  Persisted in QSettings.
  QToolButton *m_collapsePanelsButton = nullptr;
  bool         m_collapsePanels = false;
  QComboBox   *m_numberingCombo;
  QStackedWidget   *m_stack;
  SceneViewerPanel *m_comboViewer;
struct Shot {
    // The shot's data: the model's object, shared with every other Board and
    // with the model itself (docs/SHOT_DOCUMENT_PLAN.md, step 2b) — one copy.
    // Obtained with modelShotFor(column); never null once the shot is built.
    ZtoryShotList::Ptr     data;
    std::vector<PanelWidget*> panels;
    bool selected = false;
    int  viewPanel = 0;  // panel shown in collapsed "Compact view" view
    //! The sub-scene this shot exposes — its STABLE identity.
    //!
    //! xsheetColumn shifts whenever a shot is inserted or removed, so it cannot
    //! tell "same shot, moved" from "different shot". The child level pointer
    //! does: it survives resequencing untouched. onModelResequenced compares
    //! this against the scene's ordered child levels to recognise a plain
    //! insertion or removal and update incrementally, instead of rebuilding
    //! every panel on the board (which is what made Add Shot cost seconds).
    //! Never dereferenced for identity purposes — only compared.
    TXshChildLevel *childLevel = nullptr;
  };
  std::vector<Shot> m_shots;
  // Export Layout, one shot: its folder, or empty when it failed; what went
  // wrong either way in `warnings` (ztorylayoutexport.cpp).
  struct LayoutOptions {
    bool layers = true;  // columns as image sequences + FCPXML
    int psdMode = 2;     // 0 none, 1 panels flattened, 2 columns as layers
    bool clip   = true;  // the shot's animatic as mp4
    bool models = true;  // the breakdown's files, in refs/<type>/
    bool mergeMattes = true;  // an auto-matte comes out with its drawing
  };
  QString exportShotLayout(int si, const QString &root, const QString &sceneName,
                           const LayoutOptions &opt, QStringList *warnings);
  int  m_columnsPerRow;
  int              m_selectedShotIndex;
  std::set<int>     m_selectedIndices;

  bool m_updating = false;   // re-entrancy guard for signal reactions
  // Last camera aspect (w/h) seen by onXsheetChanged.  When the scene camera
  // changes shape (e.g. → square) the previews must be relaid-out and re-rendered
  // at the new aspect; -1 forces a refresh on first run.
  double m_lastCameraAspect = -1.0;
  // Shot clipboard lives in ZtoryModel::sharedClip() — single source of truth
  // shared with the Animatic. The Board no longer keeps a local copy.
  int  m_fps;
  // Numbering mode now lives in ZtoryModel (global, shared by all panels) —
  // see ZtoryModel::autoRenumber(). Kept out of the panel to stop one panel's
  // Auto mode from clobbering another panel's Keep mode on insert.
  // True while loadZtoryc() runs — suppresses the scriptFileChanged→saveZtoryc
  // re-save that would otherwise fire when loadZtoryc() publishes the
  // screenplay path it just read.
  bool m_loadingZtoryc = false;
  bool m_widgetsBuiltByLoad = false;  // loadZtoryc built the panel widgets
  // Previews handed from the widgets a shot operation retires to the ones that
  // replace them, keyed by sub-scene + panel range (see carryPreviewKey).
  bool m_carryPreviews = false;
  QHash<QString, QPixmap> m_carriedPreviews;
  void stashPreviewsForCarry();
  void restoreCarriedPreview(int shotIdx, int panelIdx);
  // The .ztoryc path that corresponds to the current m_shots data.
  // Set at the end of refreshFromScene() (after loadZtoryc completes) and
  // cleared by clearShots(). saveZtoryc() uses this instead of ztoryPath() so
  // that a stale-m_shots / new-scene-path mismatch can never corrupt files:
  // while m_shots is empty (being rebuilt) this is empty → saveZtoryc() returns
  // early.  This eliminates the cross-scene text contamination bug.
  QString m_currentZtoryPath;
  // B3c back-link fields: populated when loadZtoryc reads role="shot".
  QString m_shotBackLinkProject;    // absolute path to production.ztrack
  QString m_shotBackLinkUuid;       // projectShot uuid
  QString m_shotBackLinkTaskStage;  // task short code (e.g. "ANIM")
  QString m_shotBackLinkTechnique;  // shot technique authored at export time
  // The document flags (role shot/character, Production Tracker off, shot
  // identity asked) live in the model: ZtoryModel::shotDocumentState().
  // ensureShotIdentityUnique() can change the shots (it gives them a sequence)
  // but it runs from inside saveZtoryc(), AFTER the file has been written: what
  // it changed would live only in memory. This asks saveZtoryc() for one more
  // pass once it is done.
  bool    m_ztorycNeedsResave = false;
  bool    m_savingZtoryc      = false;  // re-entrancy guard for that second pass
  // La richiesta della sequenza (shot che si chiamano come quelli di un altro
  // storyboard) si fa UNA volta per scena caricata: saveZtoryc() gira a ogni
  // modifica, e una domanda a ogni salvataggio e' insopportabile.
  // ⚠️ STATICA, non per pannello: i Board aperti sono piu' d'uno (Board room,
  // shot editor, board flottante) e ognuno salva il suo .ztoryc. Con un campo
  // per istanza la domanda tornava una volta PER PANNELLO — cioe' sembrava
  // che non si chiudesse mai (2026-08-17).
  // The scene this question has already been answered for.  It used to be a
  // plain bool reset by loadZtoryc() — which does NOT run only when a scene is
  // opened, it runs on every resequence, so the reset came round constantly and
  // the question came back with it.  Keyed on the scene, the answer sticks.
  static QString s_shotIdentityPromptScene;
  // Chiede una sequenza quando gli shot di questa scena si chiamerebbero come
  // quelli di un altro storyboard dello stesso progetto.
  void    ensureShotIdentityUnique(const QString &sourceFile);
  // Column index of the last shot edited while inside a sub-scene.
  // Set when xsheetChanged fires inside a sub-scene; used in showEvent to
  // invalidate that shot's stale thumbnail so it gets re-rendered on Board show.
  int  m_dirtyShotCol = -1;
  // Deferred re-render queue: panels that requested a higher-res thumbnail
  // because the window was resized. Fired 200 ms after the last resize event.
  QTimer                        *m_rerenderTimer = nullptr;
  std::set<std::pair<int,int>>   m_rerenderQueue;
  // Debounce timer for window-resize → column-width recalculation.
  QTimer                        *m_resizeTimer   = nullptr;
  // Coalescing undo for duration spin changes: captures "before" on first change,
  // then commits one UndoBoardState after 600ms of inactivity.
  ZtoryBoardSnap m_pendingDurationBefore;
  QTimer                    *m_durationCommitTimer = nullptr;
  void addPanelWidget(int shotIdx, int panelIdx);
  void connectPanelWidget(PanelWidget *pw);
  // The breakdown strip under each shot's first panel. Coalesced: a tag can
  // touch forty shots, and Kitsu sync rewrites them one by one.
  QTimer *m_breakdownStripTimer = nullptr;
  void scheduleBreakdownStrips();
  void refreshBreakdownStrips();
  void renumberAll();
  // Generate shotLabel for shots[si] using the Board's own m_shots as context
  void assignBoardShotLabel(int si);
  void resequenceXsheet();
  void clearShots();
  void updatePreview(int shotIdx, int panelIdx);
  void updateVisiblePreviews();
  //! Render ONE queued preview, then re-arm for the next on the event loop.
  //! Previews are rendered synchronously on the UI thread, so doing the whole
  //! visible set in one loop freezes the window for as long as it takes —
  //! Windows then paints the "not responding" ghost over it. Spreading them one
  //! per event-loop turn keeps the same total work but leaves the app alive and
  //! makes the thumbnails appear progressively.
  void pumpPendingPreviews();
  std::deque<std::pair<int, int>> m_pendingPreviews;  //!< (shotIdx, panelIdx)
  bool m_previewPumpArmed = false;
  void rebuildGrid();
  // Give every panel the column width for the current viewport. Shared by the
  // grid rebuild, the resize debounce and showEvent: a panel created while the
  // Board sat in another room is never "visible", so without a pass on show it
  // would keep its natural size and stand out from the rest.
  void applyPanelWidths();
  void selectShot(int shotIdx);
  // Mirror the shared selection (set by the Animatic timeline) onto the board
  // grid, highlighting the matching shots — without writing back to the model.
  void applySharedSelection();
  int  currentShotIndex() const;
  void detectAndUpdatePanels(int shotIdx);
  void recountDriftedPanels();
  // After a shot operation: bring m_shots in line with the scene's shot
  // columns by IDENTITY (the sub-scene each one exposes) — keep, move, add,
  // drop — instead of rebuilding the whole Board. false = not attempted
  // (ambiguous or unsafe): the caller does the full rebuild.
  bool reconcileShotsWithScene(TXsheet *xsh, const std::vector<int> &childCols,
                               const std::vector<TXshChildLevel *> &childLevels);
  // true when m_shots matches the scene's shot columns one to one.
  bool boardMatchesScene(const std::vector<int> &childCols,
                         const std::vector<TXshChildLevel *> &childLevels) const;
  void assignKeepNumbers(int insertAt);
  QString ztoryPath() const;
  void    syncWidgetsToData();
  // A shot just built for a pasted column takes back the data its sub-scene
  // had when it was cut (ZtoryModel::cutShotFor). true = adopted.
  bool    adoptCutShot(Shot &shot);
  // The model's shared object for the shot in main-xsheet column `col`; asks
  // the model to reconcile if it does not know the column yet.  A private
  // object only if the column is not a shot.
  ZtoryShotList::Ptr modelShotFor(int col);
  // Light last drawn per panel (key: the PanelData's address), to notice a
  // light edited elsewhere now that the data has one copy.
  QHash<QString, QString> m_lightSeen;
  bool m_gridRebuildPending = false;  // a deferred rebuildGrid is queued
  // After any rebuild of m_shots: make every shot's data THE model's object for
  // its column (one copy).  A fresh model entry takes the Board's object;
  // otherwise the Board takes the model's.
  void bindShotsToModel();
  // The shot's panel widgets match its panels (count), rebuilding them if not:
  // the data is shared, so another Board may have changed the panels.  true if
  // rebuilt (the caller then relays out the grid).
  bool ensurePanelWidgets(int si);
  // Set every shot's column from the scene, in absolute terms, after checking
  // that shot i really is the i-th shot column's sub-scene.  false (nothing
  // written) if the Board's list does not match the scene.
  bool reanchorColumnsFromScene();
  void    updateColumnName(int si);
  void    loadZtoryc();
  // Assign a stable uuid to any shot missing one (or claimed by another
  // storyboard).  The Board's shots are the model's objects, so the model
  // gets the same uuid.
  void    ensureShotUuids();
  void    repairDuplicateShotUuids();  // two shots of this storyboard, one uuid
public:
  explicit StoryboardPanel(QWidget *parent = nullptr);
  void    saveZtoryc();
  void markShotDocumentChanged();  // an edit: the scene is modified (step 3b)
  // First panel's already-rendered thumbnail (for the Production Tracker).
  // Empty pixmap if the Board hasn't rendered it yet (rendering is lazy).
  QPixmap firstPanelThumbnail(int shotIdx) const;
  void refreshFromScene();
  // The animatic's video lock changed: the T: fields follow it.
  void refreshDurationLock();
  ZtoryBoardSnap captureSnapshot();
  void restoreFromSnapshot(const ZtoryBoardSnap &snap);

  // Undo for an edit made from OUTSIDE the Board — today the Thumbnail room's
  // "export panels as a shot", which goes straight to ZtoryModel and so never
  // passed through any of the Board's own undo sites.  Wrap the call:
  //     beginExternalEdit(); ...mutate...; endExternalEdit(tr("..."));
  // The before/after snapshots and the undo item are exactly the ones Merge,
  // Paste and Delete Shot already use — the Board has one undo story, not two.
  void beginExternalEdit();
  void endExternalEdit(const QString &label);
  // Global "New Shot After Current" command (MI_ZtoryNewShotAfter): adds a
  // shot after the selected/open one and, if invoked from inside a sub-scene,
  // enters the new shot directly so drawing can continue without leaving
  // the SHOTEDITOR room.
  void newShotAfterCurrent();
  // Export entry points — also invoked from the File ▸ Export ▸ Ztoryc menu
  // commands, so they must be public.
  void onExportPdf();
  void onExportSpreadsheet();
  void onExportSpreadsheetCsv();
  void onExportShots();
  // Export shots into a brand-new external project (Tahoma or OpenToonz):
  // stages one .tnz per shot in the current project, then hands them to
  // ExportScenePopup which creates the project and collects the assets.
  void onExportShotsToProject();
  void onExportAnimatic();
  void onExportLayout();  // ztorylayoutexport.cpp
  // Lip sync degli shot scelti nel Board, senza entrare in ogni sotto-scena.
  // E' l'altra meta' dell'opzione nell'export: li' le colonne nascono nella
  // scena esportata, qui restano nello storyboard — servono a CONTROLLARE il
  // sincrono mentre lo storyboard e' ancora in lavorazione.
  void onLipSyncShots();
  // Storyboard Settings dialog (production/episode/title/technique/numbering).
  void onStoryboardSettings();
  // Toolbar dedup (Board↔Animatic): hide the shared shot-op buttons
  // (add/delete/merge/copy/clone/paste) when an Animatic panel — the owner of
  // shot ops — lives in the same room. Pure setVisible, no layout rebuild; the
  // Board keeps a complete toolbar in custom rooms that have no Animatic.
  // Driven by MainWindow (room composition is authoritative there), never from
  // showEvent (perturbs detectAndUpdatePanels timing).
  void setShotButtonsHidden(bool hidden);
  // Export entry points. Exports live on the Board; the Animatic toolbar hosts
  // duplicate "Export Shots/Scene" and "Export Animatic" buttons (the Board has
  // little room, the timeline has plenty) that delegate here on the sibling
  // Board. Export logic reads only m_shots + the current scene, so calling it
  // from the Animatic is safe (it never touches the Board↔Animatic sync path).
  void exportShotsCmd() { onExportShots(); }
  void recountShot(int col);
  void exportAnimaticCmd() { onExportAnimatic(); }
protected:
  void showEvent(QShowEvent *e) override;
  void resizeEvent(QResizeEvent *e) override;
  bool eventFilter(QObject *obj, QEvent *e) override;
private slots:
  void onAddShot();
  void onDeleteShot();
  void onCutShot();
  void onCloneShot();
  void onCopyShot();
  void onPasteShot();
protected:
  void keyPressEvent(QKeyEvent *e) override;
  void mouseDoubleClickEvent(QMouseEvent *e) override;
  void onEditShot(int shotIdx);
  void onPanelClicked(int shotIdx, int panelIdx, Qt::KeyboardModifiers modifiers);
  void onDurationChanged(int shotIdx, int panelIdx, int frames);
  void onMoveShot(int fromShot, int toShot);
  void onColumnsChanged(int value);

public:
  // Columns and Compact view are saved in the room's ini, one value per Board
  // pane: a 5-column "Panels" room and a 1-column "Storyboard" room no longer
  // overwrite each other. The env vars stay as the default for a new pane.
  void saveRoomSettings(QSettings &settings) const;
  void loadRoomSettings(QSettings &settings);

protected:
  void onToggleCollapsePanels(bool on);          // "Compact view" view toggle
  void onPanelNavRequested(int shotIdx, int delta); // ◀ ▶ in collapsed view
  void onNumberingChanged(int comboIndex);
  void onNumberingConfig();   // opens the numbering settings dialog
  // Lock numbering to Keep mode once shots exist in Kitsu, so adding a shot
  // never renumbers existing ones (keeps labels + Kitsu links/statuses aligned).
  void updateNumberingLock();
  void onRefreshPreviews();
  void onSetTechnique();
  void onXsheetChanged();
  // The open shot's panels in yellow, the others dimmed (PanelWidget::setOpenShot).
  void updateOpenShotHighlight();
  void onModelResequenced(); // called when ZtoryModel::resequenceXsheet runs
  void onMergeShots();            // merge selected shots (Board → xsheet + sub-scene merge)
  void onShotInserted(int col);   // called when razor/external op inserts a shot at col
  void onShotRemovedAt(int col);  // called when merge/external op deletes a shot at col
  void onMatchDuration(int shotIdx);  // resize timeline column to sub-scene actual duration
  void onLightPlaced(int shotIdx, int panelIdx,
                     double tailX, double tailY, double tipX, double tipY,
                     double depth, double spread);
  void onLightRemoved(int shotIdx, int panelIdx);
  void commitDurationUndo();          // fires after coalescing timer expires
  void commitTextUndo();              // fires when a text field loses focus
  void onBackToBoard();
private:
  // Text-field undo: snapshot taken on focusIn, pushed on focusOut.
  bool m_textEditing = false;
  ZtoryBoardSnap m_textUndoBefore;
  ZtoryBoardSnap m_externalBefore;  // see beginExternalEdit()

public:
  // Le scelte che i due popup di export raccogliono e che il ciclo applica a
  // ogni shot. Uno struct e non altri due bool in coda alla firma: la lista
  // cresce (lip sync, asset dal breakdown...) e una firma piena di bool si
  // sbaglia in silenzio scambiandone due.
  struct ShotExportOptions {
    // .ztoryc con role="shot" accanto alla scena + avanzamento dei task.
    bool writeLink = false;
    // Ogni shot esportato esce con le colonne parole+bocche gia' generate.
    bool lipSync = false;
    // Ogni shot esportato nasce con dentro gli asset del suo breakdown.
    bool importAssets = false;
    // ...and the Reference assets too (a guide video in the shot).
    bool importReferences = false;
  };

private:
  // Shared core of onExportShots / onExportShotsToProject: saves each listed
  // shot as a standalone .tnz (with animatic audio injected) into outDirFp.
  // Returns the exported scene paths; failures are counted in `fail`.
  // assetCopies (optional, out): per exported scene basename, the list of
  // (coded project-folder level path, resolved SOURCE file) that the export
  // machinery won't copy on its own (+extras/+drawings levels). The caller
  // copies these into the destination project after import.
  QList<TFilePath> exportShotScenesToDir(
      const QList<int> &indices, const TFilePath &outDirFp, int version,
      const ShotExportOptions &opts, int &fail,
      QHash<QString, QList<QPair<TFilePath, TFilePath>>> *assetCopies = nullptr);
};

// Room::save/load only look for SaveLoadQSettings on a pane's widget(). The
// Board is a TPanel itself, and in Ztoryc X / T it sits inside a composite
// panel: in both cases the pane's widget is one of these, forwarding to it.
class BoardRoomSettingsHost final : public QWidget, public SaveLoadQSettings {
  StoryboardPanel *m_board = nullptr;

public:
  explicit BoardRoomSettingsHost(QWidget *parent) : QWidget(parent) {}
  void setBoard(StoryboardPanel *board) { m_board = board; }
  void save(QSettings &settings, bool) const override {
    if (m_board) m_board->saveRoomSettings(settings);
  }
  void load(QSettings &settings) override {
    if (m_board) m_board->loadRoomSettings(settings);
  }
};

#endif // STORYBOARDPANEL_H
