
#include "ztorymaingate.h"  // kInsideShotColor
#include "ztoryanimatic.h"
#include "ztorypanelexclude.h"
#include "ztorystoryboardlock.h"
#include "toonzqt/ztorytheme.h"
#include "ztorylightgizmo.h"
#include "viewerpane.h"
#include "comboviewerpane.h"
#include "ztorymodel.h"
#include "ztorydialoguehighlighter.h"
#include "ztorydialoguecompleter.h"
#include "ztorywordtag.h"
#include "ztoryshotops.h"
#include "ztorypanellength.h"
#include "ztoryaudiowatch.h"
#include "ext/plasticskeletondeformation.h"
#include "toonz/tcolumnhandle.h"
#include "subscenecommand.h"
#include "toonzqt/menubarcommand.h"
#include "menubarcommandids.h"
#include "previewer.h"
#include "columncommand.h"
#include "tapp.h"
#include "toonz/toonzscene.h"
#include "toonz/childstack.h"
#include "toonz/txsheet.h"
#include "toonz/navigationtags.h"
#include "navtageditorpopup.h"
#include "toonz/txshchildlevel.h"
#include "toonz/txshcell.h"
#include "toonz/txshsoundcolumn.h"
#include "toonz/txshsoundlevel.h"
#include "toonz/txshsoundtextcolumn.h"
#include "toonz/tframehandle.h"
#include "toonz/txsheethandle.h"
#include "toonz/tscenehandle.h"
#include "iocommand.h"
#include "xsheetdragtool.h"
#include "toonz/sceneproperties.h"
#include "toutputproperties.h"
#include "toonzqt/gutil.h"
#include "toonzqt/icongenerator.h"
#include "toonzqt/dvdialog.h"
#include "orientation.h"
#include <QDir>
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QHelpEvent>
#include <QToolTip>
#include <QApplication>
#include <QPointer>
#include <QPushButton>
#include <QToolButton>
#include <QTimer>
#include <QCheckBox>
#include <algorithm>
#include <memory>
#include <QRegularExpression>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QScrollBar>
#include <QSplitter>
#include <QMenu>
#include <QInputDialog>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QLabel>
#include <QWindow>
#include <QSettings>
#include <QMessageBox>
#include <QColorDialog>
#include <cmath>
#include <QFileDialog>
#include <QContextMenuEvent>
#include "tsound.h"
#include <QFileInfo>
#include "toonz/txshsimplelevel.h"
#include "toonz/levelset.h"
#include <QXmlStreamReader>
#include "toonz/tstageobject.h"
#include "tdoubleparam.h"
#include "tdoublekeyframe.h"
#include "toonz/tstageobjecttree.h"
#include "toonz/tstageobjectid.h"
#include "toonz/txshleveltypes.h"
#include "toonz/tcamera.h"
#include "toonzqt/stageobjectsdata.h"
#include "toonz/txshlevelcolumn.h"
#include "toonz/fxdag.h"
#include <thread>
extern ToggleCommandHandler mainAudioToggle;
#include "toonzqt/selectioncommandids.h"
#include "pane.h"
#include "mainwindow.h"
#include "storyboardpanel.h"
#include "tools/tool.h"
#include "tools/toolhandle.h"
#include "tools/toolcommandids.h"
#include "../tnztools/symmetrytool.h"
#include "../tnztools/perspectivetool.h"
#include "tundo.h"
#include "tpanels.h"
#include "ztoryscriptpanel.h"
#include "filebrowser.h"
#include "toonz/stage.h"
#include <QSplitter>
#include <QApplication>

// Definita piu' sotto, accanto a refreshSpeakersLabel(): serve al costruttore
// del campo dialogo, che viene prima.
static void ztoryOfferSpeakerAlias(QWidget *parent, QTextEdit *field,
                                   const QPoint &pos);


// Shared label column width — must match ZtoryAudioTrack::labelW (80px).
// Used by ZtoryAnimaticRuler and ZtoryAnimaticTrack to align with audio tracks.
static constexpr int    kLabelW  = 80;
// Audio label density thresholds: as the track shrinks the file name hides
// first, then the volume bar — at minimum height only L/M/S buttons remain.
static constexpr int    kAudioShowVolMinH  = 36;
static constexpr int    kAudioShowNameMinH = 45;
// Zoom limits (pixels per frame).
// kMinPpf = 0.02 supports a 26-minute episode (37 440 frames) in a ~750 px
// viewport without scrolling.  kMaxPpf = 200 gives single-frame editing.
static constexpr double kMinPpf  = 0.02;
static constexpr double kMaxPpf  = 200.0;

// ── Cross-dissolve note columns ──────────────────────────────────────────────
// The XD note columns (SoundText) physically persist inside each sub-scene in
// the .tnz, so they are the single source of truth for transitions: the .ztoryc
// transitionFrames value is only a convenience mirror.  All display and mark-out
// logic derives the transition length by inspecting these columns.
static const char *kXDOutName = "XD-out"; // tail extra frames on outgoing shot A
static const char *kXDInName  = "XD-in";  // head extra frames on incoming shot B

// Returns the number of rows in the named XD note column of a sub-scene (= T/2),
// or 0 if no such column exists.
static int xdNoteHalfCount(TXsheet *subXsh, const char *name) {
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

// ── Snap ──────────────────────────────────────────────────────────────────────
// Snap a frame to the nearest target within kSnapPx screen pixels.  Used by the
// audio tracks and the video track when the magnet toggle is on.  Targets are
// shot boundaries, the playhead and other audio-segment edges (computed by the
// panel and pushed to each widget).
static constexpr int kSnapPx = 8;
static int snapToTargets(int frame, double ppf, const QVector<int> &targets,
                         bool enabled) {
  if (!enabled || targets.isEmpty() || ppf <= 0.0) return frame;
  int best = frame;
  double bestDistPx = kSnapPx + 1.0;
  for (int t : targets) {
    double distPx = std::abs((double)(frame - t) * ppf);
    if (distPx < bestDistPx) { bestDistPx = distPx; best = t; }
  }
  return (bestDistPx <= kSnapPx) ? best : frame;
}

// The razor's line: dashed yellow, solid magenta where a panel starts. With the
// timeline zoomed in the snap alone is hard to notice (Franco, 2026-12-18).
static QPen razorLinePen(bool onPanelStart) {
  return onPanelStart ? QPen(QColor(255, 70, 220), 2, Qt::SolidLine)
                      : QPen(QColor(255, 255, 80, 200), 1, Qt::DashLine);
}

// Find the live StoryboardPanel instance for undo/redo from the Animatic.
// Searches the whole widget tree since the Board can be embedded or floating.
static StoryboardPanel *findBoardPanel() {
  for (QWidget *w : QApplication::allWidgets()) {
    if (auto *b = qobject_cast<StoryboardPanel *>(w)) return b;
  }
  return nullptr;
}


// ---- ZtoryAnimaticController ----

ZtoryAnimaticController::ZtoryAnimaticController() : QObject() {
  m_frameHandle = new TFrameHandle();
  m_frameHandle->setFrame(0);
  // Monitor native-viewer play state so we can stream main-xsheet audio
  // when the user is editing a shot (sub-scene open) and presses play.
  // The signal fires on the main thread, so this is safe to call from here.
  connect(TApp::instance()->getCurrentFrame(),
          &TFrameHandle::isPlayingStatusChanged,
          this, &ZtoryAnimaticController::onNativePlayingStatusChanged);
  connect(TApp::instance()->getCurrentFrame(),
          &TFrameHandle::frameSwitched,
          this, &ZtoryAnimaticController::onNativeFrameSwitched);
}

ZtoryAnimaticController::~ZtoryAnimaticController() {
  delete m_scrubDevice;
  m_scrubDevice = nullptr;
}

ZtoryAnimaticController *ZtoryAnimaticController::instance() {
  static ZtoryAnimaticController ctrl;
  return &ctrl;
}

TSoundOutputDevice *ZtoryAnimaticController::scrubDevice() {
  if (!m_scrubDevice) m_scrubDevice = new TSoundOutputDevice();
  return m_scrubDevice;
}

TXsheet *ZtoryAnimaticController::mainXsheet() const {
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  if (!scene) return nullptr;
  return scene->getChildStack()->getTopXsheet();
}

// Returns true when the animatic viewer is alive AND we are at the main level
// (not inside a sub-scene).  In that case the animatic owns audio and the
// native ComboViewer must yield — otherwise they both call TXsheet::play()
// on the same TSoundOutputDevice and corrupt each other's buffer.
bool ZtoryAnimaticController::ownsAudioAtMainLevel() const {
  if (!ZtoryModel::instance()->isStoryboardWorkflow()) return false;
  if (!m_viewer) return false;
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  if (!scene) return false;
  return scene->getChildStack()->getAncestorCount() == 0;
}

// Returns true when the user is inside a sub-scene (ancestorCount==1) AND
// the main xsheet has at least one non-empty audio column. In that case
// onNativePlayingStatusChanged() streams main-xsheet audio at the correct
// time offset; the native ComboViewer's playAudioFrame() must yield, or the
// user hears two overlapping audio streams (one from sample 0 because the
// native code reads from the current — sub — xsheet at frame 0, plus the
// controller's main-xsheet stream from mainFrame*spf).
bool ZtoryAnimaticController::ownsSubSceneAudio() const {
  // Desired behaviour (mirrors the video toggle):
  //   toggle ON  → hear the MAIN xsheet soundtrack only
  //   toggle OFF → hear the CURRENT sub-scene's own soundtrack
  //
  // OFF → the controller does NOT stream main audio; the native ComboViewer
  // plays the sub-scene's own audio.
  if (!TXsheet::isMainAudioEnabled()) return false;
  // ON, inside a sub-scene at ANY nesting depth → the controller overlays the
  // main soundtrack; the native viewer must yield so the two don't overlap.
  // Returns true even when the main xsheet has no audio — ON means "main
  // only", a silent main included.
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  if (!scene) return false;
  return scene->getChildStack()->getAncestorCount() > 0;
}

// ---- ZtoryAnimaticController::setAnimaticPlayRangeAndSync ----
// Sets the animatic-owned play range AND mirrors it to XsheetGUI (native
// viewer) so both are in sync while at main level.  Ruler and marker code
// should call this instead of XsheetGUI::setPlayRange() directly.
void ZtoryAnimaticController::setAnimaticPlayRange(int r0, int r1) {
  m_animaticR0 = r0;
  m_animaticR1 = r1;
  // Do NOT call XsheetGUI::setPlayRange() here — that would propagate the
  // animatic marker changes to the ComboViewer and the XsheetViewer, which
  // must keep their own independent play range (sub-scene or main xsheet).
  // The animatic FlipConsole gets its markers directly via
  // updateAnimaticFrameMarkers() → m_flipConsole->setMarkers().
  emit playRangeChanged();
}

// Helper: frame count from VIDEO columns only (ignores sound columns).
// mainXsh->getFrameCount() includes audio columns; after a razor cut the
// trailing ColumnLevel keeps endOffset=0 (= full raw file length), inflating
// the count far beyond the actual video range.
static int videoFrameCount(TXsheet *xsh) {
  if (!xsh) return 1;
  int maxFrame = 0;
  for (int c = 0; c < xsh->getColumnCount(); c++) {
    TXshColumn *col = xsh->getColumn(c);
    if (!col || col->getSoundColumn()) continue;
    int r0, r1;
    // ignoreLastStop=true: skip the trailing SFH placed by
    // ZtoryModel::resequenceXsheet() so total video frame count reflects
    // the animatic's actual play length, not +1 per shot.
    if (col->getRange(r0, r1, /*ignoreLastStop=*/true))
      maxFrame = std::max(maxFrame, r1 + 1);
  }
  return maxFrame > 0 ? maxFrame : 1;
}

// Last frame occupied by any sound column's PLACED audio (its ColumnLevel
// visibleEndFrame in the main xsheet) — the user's edit, not the raw file
// beyond it.  Used to let an audio-led montage (audio extends past the last
// shot) play to the end of the audio instead of stopping at the last video
// frame.  NOTE: a very long *untrimmed* guide clip makes the timeline (and the
// audio allocated for it) correspondingly long — trim the clip to bound it.
static int audioPlacedFrameCount(TXsheet *xsh) {
  if (!xsh) return 0;
  int maxFrame = 0;
  for (int c = 0; c < xsh->getColumnCount(); c++) {
    TXshColumn *col     = xsh->getColumn(c);
    TXshSoundColumn *sc = col ? col->getSoundColumn() : nullptr;
    if (!sc || sc->isEmpty()) continue;
    int r0, r1;
    if (col->getRange(r0, r1)) maxFrame = std::max(maxFrame, r1 + 1);
  }
  return maxFrame;
}

// Effective animatic timeline length: the longer of the video timeline and the
// placed audio.  Drives playback length, audio-build caps, the FlipConsole
// range and the default play range so audio-led montages play fully.
static int animaticFrameCount(TXsheet *xsh) {
  return std::max(videoFrameCount(xsh), audioPlacedFrameCount(xsh));
}

void ZtoryAnimaticController::setCurrentFrame(int frame) {
  if (frame < 0) frame = 0;
  m_frameHandle->setFrame(frame);
}

int ZtoryAnimaticController::currentFrame() const {
  return m_frameHandle->getFrame();
}

void ZtoryAnimaticController::startPerColumnAudio(int startMainFrame) {
  validateSoundCache();  // drop stale per-column cache if tracks changed
  TXsheet *xsh = mainXsheet();
  if (!xsh) return;
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  if (!scene) return;
  double fps = scene->getProperties()->getOutputProperties()->getFrameRate();
  if (fps <= 0.0) fps = 24.0;
  // No Main Audio check: in the Animatic the tracks' own mute and solo
  // decide. The toggle is about hearing the main soundtrack from inside a
  // sub-scene (ownsSubSceneAudio), and off it left the timeline silent while
  // scrubbing sounded (Franco, 2026-10-23).
  if (!TSoundOutputDevice::installed()) return;
  for (int c = 0; c < xsh->getColumnCount(); c++) {
    TXshColumn *column = xsh->getColumn(c);
    if (!column) continue;
    TXshSoundColumn *sc = column->getSoundColumn();
    if (!sc || sc->isEmpty()) continue;
    TSoundTrackP colTrack = requireColumnSoundTrack(c);
    if (!colTrack) continue;
    double colSpf = colTrack->getSampleRate() / fps;
    TINT32 ts0 = (TINT32)(startMainFrame * colSpf);
    TINT32 colSamples = (TINT32)colTrack->getSampleCount();
    if (ts0 >= colSamples) continue;
    TINT32 ts1 = colSamples - 1;
    if (ts1 <= ts0) continue;
    sc->play(colTrack, ts0, ts1, false);
  }
}

void ZtoryAnimaticController::stopPerColumnAudio() {
  TXsheet *xsh = mainXsheet();
  if (!xsh) return;
  for (int c = 0; c < xsh->getColumnCount(); c++) {
    TXshColumn *column = xsh->getColumn(c);
    TXshSoundColumn *sc = column ? column->getSoundColumn() : nullptr;
    if (sc) sc->stop();
  }
}

qint64 ZtoryAnimaticController::getMasterAudioUsecs() const {
  TXsheet *xsh = mainXsheet();
  if (!xsh) return 0;
  // Use the MAX processedUsecs across all audio columns, not the first one.
  // All per-column players start together, so the furthest-along player tracks
  // the real elapsed time.  Taking the first column would freeze the playhead
  // at the end of the SHORTEST/first track (its clock stops advancing) even
  // though longer tracks — and the video — still have content to play.
  qint64 maxUs = 0;
  for (int c = 0; c < xsh->getColumnCount(); c++) {
    TXshColumn *column = xsh->getColumn(c);
    TXshSoundColumn *sc = column ? column->getSoundColumn() : nullptr;
    if (!sc || sc->isEmpty()) continue;
    qint64 us = sc->getProcessedUsecs();
    if (us > maxUs) maxUs = us;
  }
  return maxUs;
}

TSoundTrackP ZtoryAnimaticController::requireColumnSoundTrack(int col) {
  TXsheet *xsh = mainXsheet();
  if (!xsh) return TSoundTrackP();
  TXshColumn *column = xsh->getColumn(col);
  if (!column) return TSoundTrackP();
  TXshSoundColumn *sc = column->getSoundColumn();
  if (!sc || sc->isEmpty()) return TSoundTrackP();
  // Cache is keyed by the sound-column pointer, resolved AFTER we have a
  // valid column — index keying aliased to the wrong column after a
  // delete/reorder.
  auto it = m_columnSoundTracks.find(sc);
  if (it != m_columnSoundTracks.end() && it->second) return it->second;
  TSoundTrackP track;
  try {
    // Pass fromFrame=0 explicitly so the resulting track is indexed by
    // absolute main-xsheet frame: sample 0 == main frame 0.  Without this,
    // getOverallSoundTrack defaults to fromFrame = getFirstRow() (the column's
    // first non-empty row), making sample 0 == that row's frame.  Then the
    // per-frame mapping `mainFrame * spf` reads the wrong portion of the
    // track — for two columns whose first rows differ from 0 we'd hear them
    // both from sample 0 ("frame 1") regardless of clip placement.
    //
    // CRITICAL: cap toFrame at videoFrameCount() — NOT sc->getMaxFrame().
    // sc->getMaxFrame() returns the end frame of the audio FILE (can be hours).
    // If an audio file is 2 hours long but the video is 1700 frames,
    // getOverallSoundTrack(0, 172800) allocates ~1.27 GB per track.
    // 18 such tracks = 23 GB.  We only need audio up to the last video frame.
    int audioEnd = std::max(sc->getMaxFrame(), 0);
    int vidEnd   = animaticFrameCount(xsh) - 1;
    int toFrame  = std::min(audioEnd, vidEnd);
    if (toFrame < 0) toFrame = 0;
    track = sc->getOverallSoundTrack(0, toFrame);
  } catch (...) {
    track = TSoundTrackP();
  }
  m_columnSoundTracks[sc] = track;
  return track;
}

// Collect all non-empty sound columns from |xsh| into |out|.
static void collectSoundColumns(TXsheet *xsh,
                                std::vector<TXshSoundColumn *> &out) {
  for (int col = 0; col < xsh->getColumnCount(); col++) {
    TXshColumn *c = xsh ? xsh->getColumn(col) : nullptr;
    TXshSoundColumn *sc = c ? c->getSoundColumn() : nullptr;
    if (sc && !sc->isEmpty()) out.push_back(sc);
  }
}

// Cheap fingerprint of the sound columns: order + pointer + length.  Changes
// whenever a track is added, removed, reordered or edited.
//
// CRITICAL: the cached audio tracks are clipped to videoFrameCount() (see
// requireColumnSoundTrack / requireSoundTrack).  When the VIDEO timeline grows
// — e.g. the user loads more frames into a shot's sub-scene from the
// SHOTEDITOR room — the sound columns themselves do not change, so without
// folding the video length into the fingerprint the cache stays clipped to the
// OLD (shorter) length.  Because playback is audio-clocked, the playhead would
// then freeze at that stale end (observed: stops far before the real content).
// Mixing videoFrameCount() in makes any video-length change invalidate the
// audio caches on the next play/scrub.
static size_t soundColumnsFingerprint(TXsheet *xsh) {
  size_t h = 1469598103934665603ULL;  // FNV-ish seed
  if (!xsh) return h;
  h = (h ^ (size_t)animaticFrameCount(xsh)) * 1099511628211ULL;
  for (int col = 0; col < xsh->getColumnCount(); col++) {
    TXshColumn *c = xsh->getColumn(col);
    TXshSoundColumn *sc = c ? c->getSoundColumn() : nullptr;
    if (!sc || sc->isEmpty()) continue;
    h = (h ^ reinterpret_cast<size_t>(sc)) * 1099511628211ULL;
    h = (h ^ (size_t)std::max(sc->getMaxFrame(), 0)) * 1099511628211ULL;
  }
  return h;
}

// Self-invalidate the audio caches if the live sound columns no longer match
// what was cached.  Catch-all: any add/remove/reorder/edit path is covered
// without having to hook each call site.
void ZtoryAnimaticController::validateSoundCache() {
  size_t fp = soundColumnsFingerprint(mainXsheet());
  if (fp != m_soundFingerprint) {
    invalidateSoundTrack();
    m_soundFingerprint = fp;
  }
}

TSoundTrackP ZtoryAnimaticController::requireSoundTrack() {
  validateSoundCache();  // drop stale cache if tracks changed
  if (m_soundTrack) return m_soundTrack;
  TXsheet *xsh = mainXsheet();
  if (!xsh) return TSoundTrackP();
  try {
    // CRITICAL: call mixingTogether() directly instead of xsh->makeSound().
    // makeSound() writes to xsh->m_imp->m_mixedSound — a shared non-atomic
    // pointer that preBuildSoundTrackAsync() also writes from a background
    // thread.  Concurrent writes cause reference-count corruption → unbounded
    // memory leak (observed: 40 GB+ on long scenes).
    // mixingTogether() is read-only on the ColumnLevel list and returns a
    // fresh TSoundTrackP that we own privately — no shared state touched.
    std::vector<TXshSoundColumn *> sounds;
    collectSoundColumns(xsh, sounds);
    if (sounds.empty()) return TSoundTrackP();
    ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
    double fps = scene
        ? scene->getProperties()->getOutputProperties()->getFrameRate()
        : 24.0;
    int toFrame = animaticFrameCount(xsh) - 1;
    if (toFrame < 0) return TSoundTrackP();
    m_soundTrack = sounds[0]->mixingTogether(sounds, 0, toFrame, fps);
  } catch (...) {
    m_soundTrack = TSoundTrackP();
  }
  return m_soundTrack;
}

// ---- ZtoryAnimaticController::preBuildSoundTrackAsync ----
// Starts a detached std::thread that calls makeSound() in the background.
// The result is delivered to the main thread via QMetaObject::invokeMethod
// with Qt::QueuedConnection — no main-thread blocking, no mutex needed.
// Thread safety note: makeSound() is read-only on the xsheet's ColumnLevel list.
// We accept the small race window; a stale or null result is harmless because
// requireSoundTrack() will rebuild synchronously on first play if needed.
void ZtoryAnimaticController::preBuildSoundTrackAsync() {
  validateSoundCache();  // drop stale cache before deciding to skip
  if (m_soundTrack || m_soundBuildPending) return;
  TXsheet *xsh = mainXsheet();
  if (!xsh) return;
  int toFrame = animaticFrameCount(xsh) - 1;
  if (toFrame < 0) return;

  // Collect sound columns on the main thread before spawning (safe, xsh stable).
  std::vector<TXshSoundColumn *> sounds;
  collectSoundColumns(xsh, sounds);
  if (sounds.empty()) return;

  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  double fps = scene
      ? scene->getProperties()->getOutputProperties()->getFrameRate()
      : 24.0;

  m_soundBuildPending = true;

  // Capture the current generation.  invalidateSoundTrack() bumps it; if it
  // changes before this build finishes (scene switched, track deleted, …) the
  // result belongs to a stale scene and must be discarded — otherwise audio
  // from a previously open scene leaks into the current one.
  unsigned gen = m_soundGen;

  // CRITICAL: call mixingTogether() directly — never call xsh->makeSound()
  // from a background thread.  makeSound() writes to xsh->m_imp->m_mixedSound
  // which the main thread also writes; concurrent non-atomic writes on the
  // TSoundTrackP reference count → memory leak → 40 GB+ RAM on long scenes.
  // mixingTogether() only reads the ColumnLevel list and audio sample data —
  // safe to call concurrently as long as the main thread isn't editing the
  // same columns simultaneously (invariant: this thread is spawned at rest).
  ZtoryAnimaticController *ctrl = this;
  std::thread([ctrl, sounds, toFrame, fps, gen]() {
    TSoundTrackP st;
    try {
      st = sounds[0]->mixingTogether(sounds, 0, toFrame, fps);
    } catch (...) {}
    // Post result to main thread via QueuedConnection (thread-safe).
    QMetaObject::invokeMethod(ctrl, [ctrl, st, gen]() {
      ctrl->m_soundBuildPending = false;
      // Discard if a newer invalidation happened while we were building.
      if (gen != ctrl->m_soundGen) return;
      if (!ctrl->m_soundTrack) ctrl->m_soundTrack = st;
    }, Qt::QueuedConnection);
  }).detach();
}

// ---- ZtoryAnimaticController::onNativePlayingStatusChanged ----
// Called whenever the NATIVE viewer (ComboViewer / FlipConsole) starts or
// stops playback via TApp::getCurrentFrame()->isPlayingStatusChanged.
//
// Goal: when the user is editing a shot (sub-scene open, ancestorCount == 1)
// and presses play, stream the main-xsheet audio at the correct offset so
// they can hear the soundtrack while animating to picture.
//
// Guard: if the animatic viewer is already playing it handles its own audio
// (continuous-play mode) — we must not start a second concurrent stream.
void ZtoryAnimaticController::onNativePlayingStatusChanged() {
  TFrameHandle *fh     = TApp::instance()->getCurrentFrame();
  TXsheet      *mainXsh = mainXsheet();

  if (!fh->isPlaying()) {
    // Playback stopped — stop any audio we started.
    if (mainXsh) mainXsh->stopScrub();
    stopPerColumnAudio();
    m_nativeAudioPlaying  = false;
    m_lastNativePlayFrame = -1;
    return;
  }
  // Play start: no work here.  onNativeFrameSwitched plays each frame's
  // audio per-frame, so audio always follows the current frame mapping
  // (like the video display).  This avoids the "permanent mute after a
  // silent stretch" caused by buffering the entire range up-front.
}

void ZtoryAnimaticController::restartNativeAudioIfPlaying() {
  // Re-enter the same logic as onNativePlayingStatusChanged — it already guards
  // against isMainAudioEnabled() == false, animatic playing, wrong depth, etc.
  onNativePlayingStatusChanged();
}

// ---- ZtoryAnimaticController::onNativeFrameSwitched ----
// Provides per-frame scrub audio from the main xsheet when the user drags
// the playhead inside a shot sub-scene.  Mirrors the per-frame scrub logic
// in ZtoryAnimaticViewer::playAnimaticAudioFrame but uses the native frame
// handle and maps the sub-scene frame through ChildStack::getAncestor().
void ZtoryAnimaticController::onNativeFrameSwitched() {
  TFrameHandle *fh = TApp::instance()->getCurrentFrame();
  // The animatic owning audio always wins.
  if (m_viewer && m_viewer->isContinuousPlaying()) return;

  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  if (!scene) return;
  ChildStack *cs = scene->getChildStack();
  // Inside a sub-scene at ANY nesting depth.  At main level the FlipConsole's
  // normal audio path handles things.  ChildStack::getAncestor() already
  // chains the row mapping through every stack level, so depth 2+ works.
  if (!cs || cs->getAncestorCount() < 1) return;

  TSoundTrackP st = requireSoundTrack();
  TXsheet *mainXsh = mainXsheet();
  if (!st || !mainXsh) return;

  // Map the current sub-frame all the way up to its main-xsheet row.  If the
  // mapping does not reach the main xsheet, the sub-frame has no main audio
  // source — silent.
  int subFrame = fh->getFrame();
  std::pair<TXsheet *, int> ancestor = cs->getAncestor(subFrame);
  if (ancestor.first != mainXsh) return;
  int mainFrame = ancestor.second;

  double fps = scene->getProperties()->getOutputProperties()->getFrameRate();
  if (fps <= 0.0) fps = 24.0;
  double spf = st->getSampleRate() / fps;

  TINT32 s0 = (TINT32)(mainFrame * spf);
  // Minimum audible scrub chunk — one frame (~41 ms at 24 fps) is too short.
  double scrubLen = std::max(spf, st->getSampleRate() * 0.15);
  TINT32 totalSamples = (TINT32)st->getSampleCount();
  if (s0 >= totalSamples) return;

  if (!TXsheet::isMainAudioEnabled()) return;
  if (TXsheet::isAudioSuppressed()) return;  // an export is walking the shots
  if (!TSoundOutputDevice::installed()) return;

  // Per-frame audio: each sub-frame plays one frame of its mapped main-
  // xsheet audio.  Mirrors the video frame mapping — when the sub-scene
  // shows main frame N, we hear main frame N's audio.
  if (fh->isPlaying()) {
    // During play, push 1 frame of audio per audio column on its OWN
    // TSoundOutputDevice (sc->m_player).  This gives each track an
    // independent QAudioOutput whose volume can be changed in real time
    // via TXshSoundColumn::setVolume() → m_player->setVolume().  CoreAudio
    // mixes the per-track outputs in hardware, so multiple tracks play in
    // sync without us having to rebuild a baked mix on every volume change.
    for (int c = 0; c < mainXsh->getColumnCount(); c++) {
      TXshColumn *column = mainXsh->getColumn(c);
      if (!column) continue;
      TXshSoundColumn *sc = column->getSoundColumn();
      if (!sc || sc->isEmpty()) continue;
      TSoundTrackP colTrack = requireColumnSoundTrack(c);
      if (!colTrack) continue;
      double colSpf = colTrack->getSampleRate() / fps;
      TINT32 ts0 = (TINT32)(mainFrame * colSpf);
      TINT32 ts1 = (TINT32)(ts0 + colSpf);
      TINT32 colSamples = (TINT32)colTrack->getSampleCount();
      if (ts0 >= colSamples) continue;
      if (ts1 >= colSamples) ts1 = colSamples - 1;
      sc->play(colTrack, ts0, ts1, false);
    }
    m_nativeAudioPlaying = true;
  } else {
    // Scrub: play a short (~150 ms) audible chunk of the merged main soundtrack
    // on the MAIN xsheet's OWN sound device — exactly the path the animatic
    // ruler scrub uses (ZtoryAnimaticRuler::mouseMoveEvent), which works.
    //
    // The previous implementation used scrubDevice() — a bare
    // TSoundOutputDevice that is never opened/configured with the audio format,
    // so inside a shot it produced NO sound (play branch works because it uses
    // each column's own managed device).  Routing through mainXsh->play()
    // reuses the xsheet's properly-initialised player.
    TINT32 sg0 = (TINT32)(mainFrame * spf);
    TINT32 sg1 = (TINT32)(sg0 + scrubLen);
    if (sg0 >= totalSamples) return;
    if (sg1 > totalSamples) sg1 = totalSamples;
    if (sg0 < sg1) mainXsh->playScrubChunk(st, sg0, sg1);
  }
}

// ---- ZtoryAnimaticRuler ----

ZtoryAnimaticRuler::ZtoryAnimaticRuler(QWidget *parent) : QWidget(parent) {
  setFixedHeight(18);
  setMouseTracking(true);
  // Entering or leaving a shot changes the darkened span (ztoryDimOutsideShot).
  connect(TApp::instance()->getCurrentXsheet(), &TXsheetHandle::xsheetSwitched,
          this, [this]() { update(); });
}

// The open shot's frames in the main xsheet; false at the animatic level.
// The timeline can be browsed anywhere while the viewer shows this shot only,
// so clips, ruler and audio darken outside it (Franco, 2026-10-19).
static bool ztoryActiveShotSpan(int &f0, int &f1) {
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  ChildStack *cs    = scene ? scene->getChildStack() : nullptr;
  if (!cs || cs->getAncestorCount() == 0) return false;
  AncestorNode *node = cs->getAncestorInfo(0);
  TXsheet *mainXsh   = ZtoryAnimaticController::instance()->mainXsheet();
  if (!node || !mainXsh) return false;
  int ts = 0, td = 0;
  if (!ZtoryShotOps::shotTrueSpan(mainXsh, node->m_col, ts, td) || td <= 0)
    return false;
  f0 = ts;
  f1 = ts + td - 1;
  return true;
}

// Darkens [left, right) outside the open shot's span, and returns its x range.
static bool ztoryDimOutsideShot(QPainter &p, int left, int right, int top,
                                int height, double ppf, int *sx0 = nullptr,
                                int *sx1 = nullptr) {
  int f0, f1;
  if (!ztoryActiveShotSpan(f0, f1)) return false;
  const int x0 = left + (int)(f0 * ppf), x1 = left + (int)((f1 + 1) * ppf);
  const QColor shade(0, 0, 0, 120);
  if (x0 > left) p.fillRect(left, top, x0 - left, height, shade);
  if (x1 < right) p.fillRect(x1, top, right - x1, height, shade);
  if (sx0) *sx0 = x0;
  if (sx1) *sx1 = x1;
  return true;
}

void ZtoryAnimaticRuler::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing);
  const int h = height();
  const int rulerY = 0;
  const int rulerH = h;

  // Background
  p.fillRect(rect(), ZtoryTheme::g(40));
  p.fillRect(0, 0, kLabelW, h, ZtoryTheme::g(25));
  p.setPen(ZtoryTheme::g(60));
  p.drawLine(kLabelW, 0, kLabelW, h);

  // ---- In/Out range highlight ----
  // Read from the animatic-owned range — independent from XsheetGUI which
  // gets overwritten by the native viewer when entering/leaving sub-scenes.
  auto *ctrl = ZtoryAnimaticController::instance();
  int r0, r1;
  ctrl->getAnimaticPlayRange(r0, r1);
  bool rangeEnabled = (r0 <= r1 && r1 >= 0);
  if (!rangeEnabled) {
    TXsheet *mainXsh = ctrl->mainXsheet();
    r0 = 0;
    r1 = mainXsh ? std::max(0, animaticFrameCount(mainXsh) - 1) : 0;
  }
  if (r1 >= r0) {
    int x0 = kLabelW + (int)(r0 * m_ppf);
    int x1 = kLabelW + (int)((r1 + 1) * m_ppf);
    p.fillRect(x0, rulerY, x1 - x0, rulerH,
               QColor(255, 165, 0, rangeEnabled ? 45 : 20));
  }

  // ---- Tick marks ----
  // Choose label interval dynamically: smallest "nice" interval (in frames) such
  // that adjacent labels are at least kMinLabelPx apart.
  // Intervals follow animation-friendly units: frames → seconds (×24) → minutes.
  p.setFont(QFont("", 8));
  p.setPen(ZtoryTheme::g(180));
  int w = width() - kLabelW;
  // Fully adaptive tick spacing — fps-agnostic, works in both directions:
  //   zoom in  → labels every 1/2/5/10 frames (frame-accurate at high zoom)
  //   zoom out → labels every 25/50/100/250/... frames (no crowding)
  // Series: 1 2 5 10 25 50 100 250 500 1000 ... (base-10/5, universally readable)
  p.setFont(QFont());  // use application default font (same as original)

  // Label formatter: frame number or timecode (HH:MM:SS:FF)
  auto fmtFrame = [&](int f) -> QString {
    if (!m_showTimecode || m_fps <= 0) return QString::number(f);
    int fps   = qMax(1, (int)qRound(m_fps));
    int fr    = f % fps;
    int total = f / fps;
    int ss    = total % 60;
    int mm    = (total / 60) % 60;
    int hh    = total / 3600;
    if (hh > 0)
      return QString("%1:%2:%3:%4")
          .arg(hh).arg(mm,2,10,QChar('0')).arg(ss,2,10,QChar('0')).arg(fr,2,10,QChar('0'));
    return QString("%1:%2:%3")
        .arg(mm,2,10,QChar('0')).arg(ss,2,10,QChar('0')).arg(fr,2,10,QChar('0'));
  };

  static const int kNice[] = {
      1, 2, 5, 10, 25, 50, 100, 250, 500,
      1000, 2500, 5000, 10000, 25000, 50000
  };
  // Minimum px between label centres — must fit the actual label text plus a
  // gap. Timecode strings are far wider than frame numbers, so measure the
  // widest label that can appear on screen (the rightmost frame has the most
  // digits / the largest hours field) and size the spacing to it. This is what
  // thins the labels out progressively as we zoom in on timecode.
  int lastVisibleFrame = (m_ppf > 0) ? (int)(w / m_ppf) : 0;
  QFontMetrics fm(p.font());
  // 64, not 40: at 40 the numbers ran into each other (UI audit, 2026-10-19).
  int kMinLabelPx =
      qMax(64, fm.horizontalAdvance(fmtFrame(lastVisibleFrame)) + 14);
  int labelEvery = kNice[0];
  for (int iv : kNice) {
    if ((int)(iv * m_ppf) >= kMinLabelPx) { labelEvery = iv; break; }
  }
  // Minor ticks: next finer level, at least 4 px apart (0 = no minor ticks)
  int tickEvery = 0;
  for (int iv : kNice) {
    if (iv >= labelEvery) break;
    if ((int)(iv * m_ppf) >= 4) tickEvery = iv;
  }

  for (int f = 0; (int)(f * m_ppf) < w; f++) {
    int x = kLabelW + (int)(f * m_ppf);
    if (f % labelEvery == 0) {
      p.drawLine(x, rulerY, x, rulerY + 12);
      p.drawText(x + 2, rulerY + 11, fmtFrame(f));
    } else if (tickEvery > 0 && f % tickEvery == 0) {
      p.drawLine(x, rulerY + 6, x, rulerY + 12);
    }
  }

  // ---- In/Out triangular markers ----
  static const int kM = 8;
  if (r1 >= r0) {
    int x0 = kLabelW + (int)(r0 * m_ppf);
    int x1 = kLabelW + (int)((r1 + 1) * m_ppf);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 200, 0));
    QPolygon inTri;
    inTri << QPoint(x0, rulerY) << QPoint(x0 + kM, rulerY) << QPoint(x0, rulerY + kM);
    p.drawConvexPolygon(inTri);
    QPolygon outTri;
    outTri << QPoint(x1, rulerY) << QPoint(x1 - kM, rulerY) << QPoint(x1, rulerY + kM);
    p.drawConvexPolygon(outTri);
  }

  // ---- Navigation tag markers ----
  // Drawn from the MAIN xsheet's navigation tags (Tahoma2D's native tag system),
  // so markers persist with the scene and are shared with the native xsheet.
  {
    TXsheet *tagXsh = ctrl->mainXsheet();
    NavigationTags *nav = tagXsh ? tagXsh->getNavigationTags() : nullptr;
    if (nav) {
      QFont mf("", 8, QFont::Bold);
      p.setFont(mf);
      QFontMetrics fm(mf);
      for (auto &tag : nav->getTags()) {
        int tx = kLabelW + (int)(tag.m_frame * m_ppf) + (int)(m_ppf / 2);
        if (tx < kLabelW || (tx - kLabelW) > w) continue;
        QColor c = tag.m_color.isValid() ? tag.m_color
                                         : ZtoryTheme::activeShot();
        // Faint guide line from the pin tip down to the bottom of the ruler.
        p.setPen(QPen(c, 1));
        p.drawLine(tx, rulerY + 13, tx, h);
        // Downward pin — same shape as Tahoma2D's native navigation tag
        // (PredefinedPath::NAVIGATION_TAG, horizontal-timeline variant).
        QPainterPath pin(QPointF(tx - 3, rulerY));
        pin.lineTo(QPointF(tx + 3, rulerY));
        pin.lineTo(QPointF(tx + 3, rulerY + 9));
        pin.lineTo(QPointF(tx,     rulerY + 13));
        pin.lineTo(QPointF(tx - 3, rulerY + 9));
        pin.closeSubpath();
        p.setPen(QPen(Qt::black, 1));
        p.setBrush(c);
        p.drawPath(pin);
        // Label shown only while hovering this marker — drawn on a translucent
        // dark chip for readability so it never clutters the ruler otherwise.
        if (!tag.m_label.isEmpty() && tag.m_frame == m_hoverTagFrame) {
          int tw = fm.horizontalAdvance(tag.m_label);
          QRect chip(tx + 6, rulerY, tw + 6, h);
          p.setBrush(QColor(0, 0, 0, 180));  // dark scrim in both themes
          p.setPen(Qt::NoPen);
          p.drawRoundedRect(chip, 2, 2);
          p.setPen(c.lighter(140));
          p.drawText(chip.adjusted(3, 0, -3, 0),
                     Qt::AlignVCenter | Qt::AlignLeft, tag.m_label);
        }
      }
    }
  }

  // ---- Open shot: darker outside, a light band and a yellow edge inside ----
  {
    int sx0, sx1;
    if (ztoryDimOutsideShot(p, kLabelW, width(), 0, h, m_ppf, &sx0, &sx1)) {
      const QColor yellow(ZtoryMainGate::kInsideShotColor);
      p.fillRect(sx0, 0, sx1 - sx0, h, QColor(255, 255, 255, 28));
      p.fillRect(sx0, h - 3, sx1 - sx0, 3, yellow);
    }
  }

  // ---- Playhead — downward triangle + line ----
  static const int kPH = 8;
  int px = kLabelW + (int)(m_currentFrame * m_ppf) + (int)(m_ppf / 2);
  p.setPen(Qt::NoPen);
  p.setBrush(ZtoryTheme::playhead());
  QPolygon tri;
  tri << QPoint(px - 5, rulerY) << QPoint(px + 5, rulerY) << QPoint(px, rulerY + kPH);
  p.drawConvexPolygon(tri);
  p.setPen(QPen(ZtoryTheme::playhead(), 1));
  p.drawLine(px, rulerY + kPH, px, h);
}

void ZtoryAnimaticRuler::mousePressEvent(QMouseEvent *e) {
  if (e->button() != Qt::LeftButton) return;

  int mx    = qMax(0, e->x() - kLabelW);
  int frame = (int)(mx / m_ppf);

  auto *ctrlR = ZtoryAnimaticController::instance();

  // Shift+click = set In, Alt+click = set Out
  if (e->modifiers() & Qt::ShiftModifier) {
    int r0, r1;
    ctrlR->getAnimaticPlayRange(r0, r1);
    if (r0 > r1) { r0 = frame; r1 = frame; }
    ctrlR->setAnimaticPlayRange(frame, std::max(frame, r1));
    ctrlR->notifyPlayRangeChanged();
    update();
    return;
  }
  if (e->modifiers() & Qt::AltModifier) {
    int r0, r1;
    ctrlR->getAnimaticPlayRange(r0, r1);
    if (r0 > r1) { r0 = frame; r1 = frame; }
    ctrlR->setAnimaticPlayRange(std::min(r0, frame), frame);
    ctrlR->notifyPlayRangeChanged();
    update();
    return;
  }

  // Hit-test In/Out markers for drag (8px tolerance)
  static const int kM = 8;
  m_dragMode = None;
  if (ctrlR->isAnimaticPlayRangeEnabled()) {
    int r0, r1;
    ctrlR->getAnimaticPlayRange(r0, r1);
    int x0 = (int)(r0 * m_ppf);
    int x1 = (int)((r1 + 1) * m_ppf);
    if (std::abs(mx - x0) <= kM) { m_dragMode = DragIn;  return; }
    if (std::abs(mx - x1) <= kM) { m_dragMode = DragOut; return; }
  }

  // Plain click: move playhead
  if (e->modifiers() == Qt::NoModifier) {
    m_currentFrame = frame;
    update();
    emit frameChanged(m_currentFrame);
    // Audio scrub — requireSoundTrack() builds the track lazily if not cached
    auto *ctrl = ZtoryAnimaticController::instance();
    TSoundTrackP st = ctrl->requireSoundTrack();
    TXsheet *xsh = ctrl->mainXsheet();
    if (st && xsh) {
      ToonzScene *sc = TApp::instance()->getCurrentScene()->getScene();
      double fps = (sc && m_fps <= 0)
                   ? sc->getProperties()->getOutputProperties()->getFrameRate()
                   : (m_fps > 0 ? m_fps : 24.0);
      TINT32 sr = st->getSampleRate();
      TINT32 s0 = qBound((TINT32)0, (TINT32)(m_currentFrame * sr / fps),
                         st->getSampleCount() - 1);
      TINT32 s1 = qBound(s0 + 1, (TINT32)((m_currentFrame + 1) * sr / fps),
                         st->getSampleCount());
      if (s0 < s1) xsh->playScrubChunk(st, s0, s1);
    }
  }
}

void ZtoryAnimaticRuler::mouseMoveEvent(QMouseEvent *e) {
  int mx = qMax(0, e->x() - kLabelW);

  // Hover detection for marker labels — runs with no button pressed too
  // (the ruler has mouse tracking enabled).
  {
    TXsheet *tagXsh = ZtoryAnimaticController::instance()->mainXsheet();
    NavigationTags *nav = tagXsh ? tagXsh->getNavigationTags() : nullptr;
    int hover = -1;
    if (nav) {
      int best = 9;
      for (auto &t : nav->getTags()) {
        int tx = (int)(t.m_frame * m_ppf) + (int)(m_ppf / 2);
        int d  = std::abs(tx - mx);
        if (d < best) { best = d; hover = t.m_frame; }
      }
    }
    if (hover != m_hoverTagFrame) { m_hoverTagFrame = hover; update(); }
    setCursor(hover >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
  }

  if (!(e->buttons() & Qt::LeftButton)) return;
  int frame = (int)(mx / m_ppf);

  if (m_dragMode == DragIn) {
    auto *ctrlD = ZtoryAnimaticController::instance();
    int r0, r1;
    ctrlD->getAnimaticPlayRange(r0, r1);
    ctrlD->setAnimaticPlayRange(std::min(frame, r1), r1);
    ctrlD->notifyPlayRangeChanged();
    update();
    return;
  }
  if (m_dragMode == DragOut) {
    auto *ctrlD = ZtoryAnimaticController::instance();
    int r0, r1;
    ctrlD->getAnimaticPlayRange(r0, r1);
    ctrlD->setAnimaticPlayRange(r0, std::max(frame, r0));
    ctrlD->notifyPlayRangeChanged();
    update();
    return;
  }

  // The mouse moves many times within one frame: do not repeat its audio.
  if (frame == m_currentFrame) return;
  m_currentFrame = frame;
  update();
  emit frameChanged(m_currentFrame);
  // Audio scrub (12b) — requireSoundTrack() builds lazily if not cached yet
  auto *ctrl = ZtoryAnimaticController::instance();
  TSoundTrackP st = ctrl->requireSoundTrack();
  TXsheet *xsh = ctrl->mainXsheet();
  if (st && xsh) {
    ToonzScene *sc = TApp::instance()->getCurrentScene()->getScene();
    double fps = (sc) ? sc->getProperties()->getOutputProperties()->getFrameRate() : (m_fps > 0 ? m_fps : 24.0);
    TINT32 sr = st->getSampleRate();
    TINT32 s0 = qBound((TINT32)0, (TINT32)(m_currentFrame * sr / fps), st->getSampleCount()-1);
    TINT32 s1 = qBound(s0+1, (TINT32)((m_currentFrame+1) * sr / fps), st->getSampleCount());
    if (s0 < s1) xsh->playScrubChunk(st, s0, s1);
  }
}

void ZtoryAnimaticRuler::mouseReleaseEvent(QMouseEvent *) {
  m_dragMode = None;
  ZtoryAnimaticController::instance()->frameHandle()->stopScrubbing();
}

void ZtoryAnimaticRuler::leaveEvent(QEvent *) {
  setCursor(Qt::ArrowCursor);
  m_hoverTagFrame = -1;  // hide the hovered marker label
  update();
}

void ZtoryAnimaticRuler::resetPlayRangeToFull() {
  auto *ctrl = ZtoryAnimaticController::instance();
  TXsheet *xsh = ctrl->mainXsheet();
  if (!xsh) return;
  int lastFrame = std::max(0, animaticFrameCount(xsh) - 1);
  ctrl->setAnimaticPlayRange(0, lastFrame);
  ctrl->notifyPlayRangeChanged();
  update();
}

void ZtoryAnimaticRuler::clampPlayRangeToTimeline() {
  // After shots are deleted/trimmed, the mark-out may be beyond the new end.
  // Clamp it without touching a valid mark-out that is still within range.
  auto *ctrl = ZtoryAnimaticController::instance();
  TXsheet *xsh = ctrl->mainXsheet();
  if (!xsh) return;
  int lastFrame = std::max(0, animaticFrameCount(xsh) - 1);
  int r0, r1;
  ctrl->getAnimaticPlayRange(r0, r1);
  if (r1 > lastFrame) {
    ctrl->setAnimaticPlayRange(std::min(r0, lastFrame), lastFrame);
    ctrl->notifyPlayRangeChanged();
    update();
  }
}

void ZtoryAnimaticRuler::initPlayRangeIfNeeded() {
  // Initialise In/Out markers to full range on first show, if not yet set.
  auto *ctrl = ZtoryAnimaticController::instance();
  int r0, r1;
  ctrl->getAnimaticPlayRange(r0, r1);
  if (r0 <= r1) return;  // already set
  TXsheet *xsh = ctrl->mainXsheet();
  if (!xsh) return;
  int lastFrame = std::max(0, animaticFrameCount(xsh) - 1);
  ctrl->setAnimaticPlayRange(0, lastFrame);
  ctrl->notifyPlayRangeChanged();
  update();
}

void ZtoryAnimaticRuler::editMarker(int frame) {
  TXsheet *xsh = ZtoryAnimaticController::instance()->mainXsheet();
  NavigationTags *nav = xsh ? xsh->getNavigationTags() : nullptr;
  if (!nav) return;
  QString label = nav->getTagLabel(frame);
  QColor color  = nav->getTagColor(frame);
  NavTagEditorPopup popup(frame, label, color);
  if (popup.exec() != QDialog::Accepted) return;
  nav->setTagLabel(frame, popup.getLabel());
  nav->setTagColor(frame, popup.getColor());
  TApp::instance()->getCurrentScene()->setDirtyFlag(true);
  TApp::instance()->getCurrentXsheet()->notifyXsheetChanged();
  update();
}

void ZtoryAnimaticRuler::contextMenuEvent(QContextMenuEvent *e) {
  int mx = qMax(0, e->x() - kLabelW);
  int frame = (int)(mx / m_ppf);  // frame under cursor, NOT playhead

  auto *ctrlM = ZtoryAnimaticController::instance();

  // Locate a navigation tag near the click (within ~7 px), for rename/remove.
  TXsheet *tagXsh = ctrlM->mainXsheet();
  NavigationTags *nav = tagXsh ? tagXsh->getNavigationTags() : nullptr;
  int hitFrame = -1;
  if (nav) {
    int best = 8;
    for (auto &t : nav->getTags()) {
      int tx = (int)(t.m_frame * m_ppf) + (int)(m_ppf / 2);
      int d  = std::abs(tx - mx);
      if (d < best) { best = d; hitFrame = t.m_frame; }
    }
  }

  QMenu menu(this);
  QAction *inAct    = menu.addAction(tr("Mark IN here"));
  QAction *outAct   = menu.addAction(tr("Mark OUT here"));
  menu.addSeparator();
  QAction *autoAct  = menu.addAction(tr("Set OUT to last frame"));
  QAction *resetAct = menu.addAction(tr("Reset IN/OUT to full range"));
  menu.addSeparator();
  QAction *addMarkerAct = nullptr, *editMarkerAct = nullptr,
          *removeMarkerAct = nullptr;
  if (nav) {
    if (hitFrame >= 0) {
      editMarkerAct   = menu.addAction(tr("Edit Marker…"));
      removeMarkerAct = menu.addAction(tr("Remove Marker"));
    } else {
      addMarkerAct = menu.addAction(tr("Add Marker here"));
    }
  }

  QAction *chosen = menu.exec(e->globalPos());
  // ---- Navigation tag actions ----
  if (nav && chosen && (chosen == addMarkerAct ||
                        chosen == editMarkerAct ||
                        chosen == removeMarkerAct)) {
    if (chosen == addMarkerAct) {
      nav->addTag(frame);    // create, then open the editor for label + color
      editMarker(frame);
    } else if (chosen == editMarkerAct) {
      editMarker(hitFrame);  // editMarker() handles dirty flag + repaint
    } else {                 // removeMarkerAct
      nav->removeTag(hitFrame);
      TApp::instance()->getCurrentScene()->setDirtyFlag(true);
      TApp::instance()->getCurrentXsheet()->notifyXsheetChanged();
      update();
    }
    return;
  }

  if (chosen == inAct) {
    int r0, r1;
    ctrlM->getAnimaticPlayRange(r0, r1);
    if (r0 > r1) { r0 = 0; r1 = frame; }
    ctrlM->setAnimaticPlayRange(frame, std::max(frame, r1));
  } else if (chosen == outAct) {
    int r0, r1;
    ctrlM->getAnimaticPlayRange(r0, r1);
    if (r0 > r1) { r0 = 0; r1 = frame; }
    ctrlM->setAnimaticPlayRange(std::min(r0, frame), frame);
  } else if (chosen == autoAct) {
    TXsheet *xsh = ctrlM->mainXsheet();
    int last = std::max(0, animaticFrameCount(xsh) - 1);
    int r0, r1;
    ctrlM->getAnimaticPlayRange(r0, r1);
    if (r0 > r1) r0 = 0;
    ctrlM->setAnimaticPlayRange(r0, last);
  } else if (chosen == resetAct) {
    TXsheet *xsh = ctrlM->mainXsheet();
    int last = std::max(0, animaticFrameCount(xsh) - 1);
    ctrlM->setAnimaticPlayRange(0, last);
  } else {
    return;
  }
  ctrlM->notifyPlayRangeChanged();
  update();
}

void ZtoryAnimaticRuler::wheelEvent(QWheelEvent *e) {
  int delta = e->angleDelta().y();
  double factor = (delta > 0) ? 1.15 : (1.0 / 1.15);
  double newPpf = qBound(kMinPpf, m_ppf * factor, kMaxPpf);
  emit zoomChanged(newPpf);
  e->accept();
}

// ---- ZtoryAudioTrack ----

ZtoryAudioTrack::ZtoryAudioTrack(int col, const QString &name, QWidget *parent)
    : QWidget(parent), m_col(col), m_name(name) {
  setFixedHeight(m_trackHeight);
  setMinimumWidth(100);
  setFocusPolicy(Qt::ClickFocus);
  setMouseTracking(true);
  setAttribute(Qt::WA_Hover);
  // Entering or leaving a shot changes the darkened span (ztoryDimOutsideShot).
  connect(TApp::instance()->getCurrentXsheet(), &TXsheetHandle::xsheetSwitched,
          this, [this]() { update(); });

  // Read initial volume from the underlying audio column (saved in the .tnz).
  // Also cache the TXshSoundColumn* — this pointer is stable across column
  // index shifts (insertColumn / deleteColumn renumber indices but don't
  // recreate the column object), so it can be used as a stable identity key.
  TXsheet *xsh = ZtoryAnimaticController::instance()->mainXsheet();
  if (xsh) {
    TXshColumn *column = xsh->getColumn(m_col);
    m_soundCol = column ? column->getSoundColumn() : nullptr;
    if (m_soundCol) m_volume = m_soundCol->getVolume();
  }

  // L/M/S state is driven purely via paintEvent + mousePressEvent hit-test.
  // No child QToolButton widgets — they don't render reliably inside custom-
  // painted QWidgets on macOS.
}

int ZtoryAudioTrack::frameAtX(int x) const {
  return std::max(0, (int)((x - kLabelW) / m_ppf));
}

void ZtoryAudioTrack::setLocked(bool on) {
  if (m_locked == on) return;
  m_locked = on;
  update();
  emit lockedChanged(m_col, on);
}

void ZtoryAudioTrack::setMuted(bool on) {
  if (m_muted == on) return;
  m_muted = on;
  update();
}

void ZtoryAudioTrack::setSolo(bool on) {
  if (m_solo == on) return;
  m_solo = on;
  update();
}

// ── Audio undo ────────────────────────────────────────────────────────────────
// Stores before/after clones of the sound column for a single edit operation.
// assignLevels() reconstructs the column from the clone's internal level list.
class UndoAudioEdit final : public TUndo {
  int               m_col;
  TXshSoundColumn  *m_before;
  TXshSoundColumn  *m_after;
  QString           m_label;

  void restore(TXshSoundColumn *src) const {
    TXsheet *xsh = ZtoryAnimaticController::instance()->mainXsheet();
    if (!xsh) return;
    TXshColumn *col = xsh->getColumn(m_col);
    TXshSoundColumn *sc = col ? col->getSoundColumn() : nullptr;
    if (!sc) return;
    sc->assignLevels(src);
    TApp::instance()->getCurrentXsheet()->notifyXsheetChanged();
  }
public:
  UndoAudioEdit(int col, TXshSoundColumn *before, TXshSoundColumn *after,
                const QString &label)
      : m_col(col), m_before(before), m_after(after), m_label(label) {}
  ~UndoAudioEdit() { delete m_before; delete m_after; }
  void    undo() const override { restore(m_before); }
  void    redo() const override { restore(m_after); }
  int     getSize() const override { return sizeof(*this); }
  QString getHistoryString() override { return m_label; }
};

// Undo/redo of a cross-dissolve transition edit.  Replays the change through the
// panel (reaching the stored half from the current XD state, which is fully
// reversible) rather than snapshotting cells.  QPointer makes undo a safe no-op
// if the animatic panel was closed in the meantime.
class UndoTransition final : public TUndo {
  QPointer<ZtoryAnimaticPanel> m_panel;
  int m_colA, m_colB, m_oldFrames, m_newFrames;

public:
  UndoTransition(ZtoryAnimaticPanel *panel, int colA, int colB, int oldFrames,
                 int newFrames)
      : m_panel(panel)
      , m_colA(colA)
      , m_colB(colB)
      , m_oldFrames(oldFrames)
      , m_newFrames(newFrames) {}
  void undo() const override {
    if (m_panel) m_panel->undoRedoTransition(m_colA, m_colB, m_oldFrames);
  }
  void redo() const override {
    if (m_panel) m_panel->undoRedoTransition(m_colA, m_colB, m_newFrames);
  }
  int getSize() const override { return sizeof(*this); }
  QString getHistoryString() override {
    return QObject::tr("Change Cross-Dissolve");
  }
};

class UndoAddAudioTrack final : public TUndo {
  int m_col;  // column index that was inserted
public:
  explicit UndoAddAudioTrack(int col) : m_col(col) {}
  void undo() const override {
    TXsheet *xsh = ZtoryAnimaticController::instance()->mainXsheet();
    if (!xsh) return;
    xsh->removeColumn(m_col);
    TApp::instance()->getCurrentXsheet()->notifyXsheetChanged();
  }
  void redo() const override {
    TXsheet *xsh = ZtoryAnimaticController::instance()->mainXsheet();
    if (!xsh) return;
    xsh->insertColumn(m_col, TXshColumn::eSoundType);
    TApp::instance()->getCurrentXsheet()->notifyXsheetChanged();
  }
  int     getSize() const override { return sizeof(*this); }
  QString getHistoryString() override { return QObject::tr("Add Audio Track"); }
};

// ── Audio clipboard ───────────────────────────────────────────────────────────
// Stores cloned ColumnLevel objects from the copied/cut selection.
// One entry per source track, so a selection spanning several tracks pastes
// back onto the same relative tracks instead of collapsing into one.
struct AudioClipEntry {
  int colOffset = 0;                  // source column - anchor column
  std::vector<ColumnLevel *> levels;  // owned clones
};
struct AudioClipboard {
  int originFrame = 0;          // earliest visibleStartFrame across all entries
  std::vector<AudioClipEntry> entries;
  bool empty() const {
    for (const auto &e : entries)
      if (!e.levels.empty()) return false;
    return true;
  }
  void clear() {
    for (auto &e : entries)
      for (auto *l : e.levels) delete l;
    entries.clear();
  }
  ~AudioClipboard() { clear(); }
};
static AudioClipboard s_audioClip;

std::vector<ZtoryAudioTrack::Segment> ZtoryAudioTrack::findSegments() const {
  std::vector<Segment> segs;
  TXsheet *xsh = ZtoryAnimaticController::instance()->mainXsheet();
  if (!xsh) return segs;
  TXshColumn *column = xsh->getColumn(m_col);
  if (!column) return segs;
  TXshSoundColumn *sc = column->getSoundColumn();
  if (!sc) return segs;
  // Iterate ColumnLevels directly so that razor splits created by
  // splitLevelAtFrame (which share audio data but have distinct visible
  // ranges) are each reported as a separate segment — without losing the
  // frame at the cut boundary the way clearCells() would.
  int n = sc->getColumnLevelCount();
  for (int i = 0; i < n; i++) {
    ColumnLevel *cl = sc->getColumnLevel(i);
    if (!cl) continue;
    segs.push_back({cl->getVisibleStartFrame(), cl->getVisibleEndFrame()});
  }
  return segs;
}

// The file a clip plays. Audio with no file on disk yet falls back to the name
// of its level.
static QString ztoryAudioFileName(const ColumnLevel *cl) {
  TXshSoundLevel *sl = cl ? cl->getSoundLevel() : nullptr;
  if (!sl) return QString();
  const TFilePath path = sl->getPath();
  return QString::fromStdWString(path.isEmpty()
                                     ? sl->getName()
                                     : path.withoutParentDir().getWideString());
}

// File name in the top-left corner of every clip, so that the pieces left by a
// razor cut still say where they come from.
static void ztoryDrawAudioNames(QPainter &p, TXshSoundColumn *sc, double ppf,
                                int left) {
  if (!sc) return;
  static const int kPad = 3, kMinTextW = 24;
  p.save();
  p.setFont(QFont("Arial", 8));
  const QFontMetrics fm = p.fontMetrics();
  for (int i = 0; i < sc->getColumnLevelCount(); i++) {
    const ColumnLevel *cl = sc->getColumnLevel(i);
    if (!cl) continue;
    const int x0   = left + (int)(cl->getVisibleStartFrame() * ppf);
    const int x1   = left + (int)((cl->getVisibleEndFrame() + 1) * ppf);
    const int room = x1 - x0 - 2 - 2 * kPad;
    if (room < kMinTextW) continue;  // too narrow to read: the tooltip has it
    const QString text =
        fm.elidedText(ztoryAudioFileName(cl), Qt::ElideMiddle, room);
    if (text.isEmpty()) continue;
    const QRect box(x0 + 1, 1, fm.horizontalAdvance(text) + 2 * kPad,
                    fm.height());
    p.fillRect(box, QColor(0, 0, 0, 150));  // readable over the waveform
    p.setPen(QColor(235, 235, 235));
    p.drawText(box, Qt::AlignCenter, text);
  }
  p.restore();
}

void ZtoryAudioTrack::paintEvent(QPaintEvent *e) {
  QPainter p(this);
  const int labelW = kLabelW;
  const int trackW = width() - labelW;
  const int trackH = height();
  const int center = trackH / 2;

  // Sfondo
  p.fillRect(rect(), ZtoryTheme::g(25));

  // ---- Label area ----
  p.fillRect(0, 0, labelW, trackH, ZtoryTheme::g(35));

  // L/M/S buttons — horizontal row at top of label area
  // Layout: 3 buttons each 22px wide, 2px gap, starting at x=2, y=2
  // Coordinates also used in mousePressEvent hit-test — keep in sync!
  static const int kBtnY  = 2;
  static const int kBtnH  = 16;
  static const int kBtnW  = 22;
  static const int kBtnGap = 3;
  // Lock = padlock open/closed; Mute = native audio speaker (waves when
  // audible, plain when muted); Solo stays a textual "S".
  struct BtnInfo { const char *txt; const char *icon; QColor offColor; QColor onColor; bool active; };
  BtnInfo btns[3] = {
    {"L", m_locked ? "ztoryc_lock_on" : "ztoryc_lock", QColor(100, 65, 20), QColor(220, 140, 50), m_locked},
    {"M", m_muted  ? "sound"          : "sound_on",    QColor(100, 30, 30), QColor(210, 64, 64),  m_muted},
    {"S", nullptr,                                     QColor(20, 90, 95),  QColor(50, 190, 200), m_solo},
  };
  p.setFont(QFont("Arial", 8, QFont::Bold));
  for (int i = 0; i < 3; i++) {
    QRect r(2 + i * (kBtnW + kBtnGap), kBtnY, kBtnW, kBtnH);
    p.fillRect(r, btns[i].active ? btns[i].onColor : btns[i].offColor);
    p.setPen(btns[i].active ? ZtoryTheme::g(255) : btns[i].onColor);
    p.drawRect(r.adjusted(0, 0, -1, -1));
    if (btns[i].icon) {
      QPixmap pm = createQIcon(btns[i].icon).pixmap(12, 12);
      p.drawPixmap(r.x() + (r.width() - 12) / 2, r.y() + (r.height() - 12) / 2, pm);
    } else {
      p.drawText(r, Qt::AlignCenter, btns[i].txt);
    }
  }

  // Progressive label density: the file name hides first as the track shrinks,
  // then the volume bar — at minimum height only the L/M/S buttons remain.
  const bool showVol  = (trackH >= kAudioShowVolMinH);
  const bool showName = (trackH >= kAudioShowNameMinH);

  // Volume slider — thin horizontal bar at the bottom of the label area.
  // Coordinates also used in mousePressEvent hit-test — keep in sync!
  static const int kVolBarH    = 6;
  static const int kVolBarBotMargin = 4;
  const int volBarY  = trackH - kVolBarH - kVolBarBotMargin - kZtoryResizeGrip;
  const int volBarX  = 4;
  const int volBarW  = labelW - 8;
  if (showVol) {
    QRect volBar(volBarX, volBarY, volBarW, kVolBarH);
    // Background track
    p.fillRect(volBar, ZtoryTheme::g(28));
    // Filled portion
    int filledW = (int)(m_volume * (volBarW - 2));
    p.fillRect(volBar.x() + 1, volBar.y() + 1, filledW, kVolBarH - 2,
               m_muted || m_effectiveMuted ? ZtoryTheme::g(70)
                                           : QColor(80, 140, 200));
    // Knob position marker
    int knobX = volBar.x() + 1 + filledW;
    p.setPen(QPen(QColor(220, 230, 245), 1));
    p.drawLine(knobX, volBar.y() - 1, knobX, volBar.y() + kVolBarH);
  }

  // Track name — between the buttons (top) and the volume slider (bottom).
  if (showName) {
    p.setPen(ZtoryTheme::g(210));
    p.setFont(QFont("Arial", 8));
    int nameY = kBtnY + kBtnH + 2;
    int nameBottom = showVol ? (volBarY - 2) : (trackH - kZtoryResizeGrip - 2);
    int nameH = nameBottom - nameY;
    if (nameH > 0)
      p.drawText(2, nameY, labelW - 4, nameH, Qt::AlignVCenter | Qt::AlignLeft, m_name);
  }

  p.setPen(ZtoryTheme::g(65));
  p.drawLine(labelW, 0, labelW, trackH);

  // Viewport-aware waveform cache.
  // We only allocate and render pixels within the VISIBLE area + a small
  // overscan, so a 10,000-frame scene never creates a 80,000px-wide QPixmap.
  // Cache miss = visible area scrolled outside the cached band, or data changed.
  const int kOverscan = 600;  // extra pixels rendered beyond clip on each side
  const QRect clip = e->rect();
  // Visible range in track coordinates (relative to the label-right edge)
  const int visX0 = qMax(0, clip.left() - labelW);
  const int visX1 = qMin(trackW, clip.right() - labelW + 1);

  // Desired cache band: clamp to actual track width
  const int bandX0 = qMax(0, visX0 - kOverscan);
  const int bandX1 = qMin(trackW, visX1 + kOverscan);
  const int bandW  = qMax(1, bandX1 - bandX0);

  // Cache is stale if: data changed, height changed, or visible area
  // scrolled outside the rendered band.
  bool needRebuild = m_waveformDirty
      || m_waveformCache.isNull()
      || m_waveformCache.height() != trackH
      || visX0 < m_cacheOffsetX
      || visX1 > m_cacheOffsetX + m_waveformCache.width();

  if (needRebuild) {
    m_cacheOffsetX  = bandX0;
    m_waveformCache = QPixmap(bandW, trackH);
    m_waveformCache.fill(ZtoryTheme::g(25));
    m_waveformDirty = false;

    TXsheet *xsh = ZtoryAnimaticController::instance()->mainXsheet();
    TXshColumn *column = xsh ? xsh->getColumn(m_col) : nullptr;
    TXshSoundColumn *sc = column ? column->getSoundColumn() : nullptr;

    // Draw per-ColumnLevel waveform. Each CL references the same audio file
    // but may have different startOffset/endOffset (from splits/trims).
    // Reading sample positions directly from each CL avoids any merging
    // artefacts that getOverallSoundTrack() could introduce.
    QPainter cp(&m_waveformCache);
    cp.setPen(ZtoryTheme::g(60));
    cp.drawLine(0, center, bandW, center);

    if (sc && sc->getColumnLevelCount() > 0) {
      double fps = 24.0;
      ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
      if (scene)
        fps = scene->getProperties()->getOutputProperties()->getFrameRate();

      // Collect one TSoundTrackP per CL (may be null if file not loaded).
      int nCL = sc->getColumnLevelCount();
      struct CLData {
        ColumnLevel *cl;
        TSoundTrackP track;
        TINT32       sampleRate;
      };
      std::vector<CLData> cldata;
      cldata.reserve(nCL);
      for (int i = 0; i < nCL; i++) {
        ColumnLevel *cl = sc->getColumnLevel(i);
        if (!cl) continue;
        TSoundTrackP t;
        try { t = cl->getSoundLevel()->getSoundTrack(); } catch (...) {}
        if (!t) continue;
        cldata.push_back({cl, t, (TINT32)t->getSampleRate()});
      }

      if (!cldata.empty()) {
        // Global peak normalisation across all CLs
        double peak = 1.0;
        for (auto &d : cldata) {
          TINT32 s0 = (TINT32)(d.cl->getStartOffset() * d.sampleRate / fps);
          TINT32 visFrames = d.cl->getVisibleFrameCount();
          TINT32 s1 = s0 + (TINT32)(visFrames * d.sampleRate / fps);
          s0 = qBound((TINT32)0, s0, d.track->getSampleCount() - 1);
          s1 = qBound((TINT32)0, s1, d.track->getSampleCount() - 1);
          if (s1 > s0) {
            double mn = 0, mx = 0;
            d.track->getMinMaxPressure(s0, s1, TSound::MONO, mn, mx);
            peak = std::max(peak, std::max(std::fabs(mn), std::fabs(mx)));
          }
        }

        const int halfH = (trackH - 4) / 2;
        cp.setPen(QColor(80, 200, 120));

        for (auto &d : cldata) {
          double samplesPerPixel = d.sampleRate / fps / m_ppf;
          int vsf = d.cl->getVisibleStartFrame();
          // Clamp CL pixel range to the cache band
          int pxL = qBound(bandX0, (int)(vsf * m_ppf), bandX1);
          int pxR = qBound(bandX0, (int)((d.cl->getVisibleEndFrame() + 1) * m_ppf), bandX1);

          for (int px = pxL; px < pxR; px++) {
            // px is in track coords; cp paints in cache coords (px - bandX0)
            double relFrame = (double)px / m_ppf - vsf;
            TINT32 s0 = (TINT32)((d.cl->getStartOffset() + relFrame)
                                  * d.sampleRate / fps);
            TINT32 s1 = s0 + (TINT32)(samplesPerPixel) + 1;
            TINT32 sc2 = d.track->getSampleCount();
            s0 = qBound((TINT32)0, s0, sc2 - 1);
            s1 = qBound((TINT32)0, s1, sc2 - 1);
            if (s0 > s1) continue;

            double minV = 0, maxV = 0;
            d.track->getMinMaxPressure(s0, s1, TSound::MONO, minV, maxV);

            int yMax = center - (int)(maxV / peak * halfH);
            int yMin = center - (int)(minV / peak * halfH);
            yMax = qBound(2, yMax, trackH - 2);
            yMin = qBound(2, yMin, trackH - 2);
            if (yMax > yMin) std::swap(yMax, yMin);
            // Draw into cache: x offset by -bandX0
            cp.drawLine(px - bandX0, yMax, px - bandX0, yMin);
          }
        }
      }
    }
  }

  // Draw segments and gaps:
  // - Gaps (empty areas between segments) → gray background, no waveform
  // - Segments → blit only the corresponding slice of the waveform cache
  // - Segment edges → 1px dark border
  {
    auto segs = findSegments();

    if (segs.empty()) {
      // No segments at all — fill entire track area with gap color
      p.fillRect(labelW, 0, trackW, trackH, ZtoryTheme::g(42));
    } else {
      // 1. Fill entire area with gap color first (covers gaps before first
      //    segment, between segments, and after last segment)
      p.fillRect(labelW, 0, trackW, trackH, ZtoryTheme::g(42));

      // 2. For each segment, blit the corresponding slice from the waveform
      //    cache (cache covers [m_cacheOffsetX .. m_cacheOffsetX+cache.width()))
      for (auto &s : segs) {
        int x0 = (int)(s.r0 * m_ppf);          // offset in track coords
        int x1 = (int)((s.r1 + 1) * m_ppf);
        int w  = x1 - x0;
        if (w <= 0) continue;
        // Clamp to the cached band; fall back to gap color outside it
        int cx0 = qMax(x0, m_cacheOffsetX);
        int cx1 = qMin(x1, m_cacheOffsetX + m_waveformCache.width());
        if (cx0 < cx1) {
          p.drawPixmap(labelW + cx0, 0, m_waveformCache,
                       cx0 - m_cacheOffsetX, 0, cx1 - cx0, trackH);
        }
      }

      // 3. Draw 1px borders at each segment edge
      p.setPen(ZtoryTheme::g(70));
      for (auto &s : segs) {
        int x0 = labelW + (int)(s.r0 * m_ppf);
        int x1 = labelW + (int)((s.r1 + 1) * m_ppf);
        p.drawLine(x0, 0, x0, trackH - 1);
        p.drawLine(x1 - 1, 0, x1 - 1, trackH - 1);
      }

      // 4. Name of the file each clip plays
      TXsheet *xsh       = ZtoryAnimaticController::instance()->mainXsheet();
      TXshColumn *column = xsh ? xsh->getColumn(m_col) : nullptr;
      ztoryDrawAudioNames(p, column ? column->getSoundColumn() : nullptr, m_ppf,
                          labelW);
    }
  }

  // Dim overlay whenever the track is silent: either user-muted (M) or
  // silenced by another track's solo (effectiveMuted).
  if (m_muted || m_effectiveMuted)
    p.fillRect(labelW, 0, trackW, trackH, QColor(0, 0, 0, 130));  // dim veil, both themes

  // Highlight every selected segment
  for (const Segment &sel : m_selSegs) {
    if (sel.r0 < 0 || sel.r1 < sel.r0) continue;
    int x0 = labelW + (int)(sel.r0 * m_ppf);
    int x1 = labelW + (int)((sel.r1 + 1) * m_ppf);
    p.fillRect(x0, 0, x1 - x0, trackH, QColor(100, 180, 255, 50));
    p.setPen(QColor(100, 180, 255, 150));
    p.drawRect(x0, 0, x1 - x0 - 1, trackH - 1);
  }

  // Preview bar (12c) — thin strip just above the reserved resize grip.
  static const int kScrubBarH = 6;
  const int scrubY = trackH - kScrubBarH - kZtoryResizeGrip;
  p.fillRect(labelW, scrubY, trackW, kScrubBarH, ZtoryTheme::g(55));
  if (m_previewR0 >= 0 && m_previewR1 >= m_previewR0) {
    int x0 = labelW + (int)(m_previewR0 * m_ppf);
    int x1 = labelW + (int)((m_previewR1 + 1) * m_ppf);
    p.fillRect(x0, scrubY, x1 - x0, kScrubBarH, QColor(255, 165, 0));
  }

  // NOTE: m_cutFrames (video shot boundaries) are intentionally NOT drawn here.
  // Audio segment edges are already visible as the 1px borders around each block.
  // Drawing shot boundaries on the audio track caused ghost lines when segments
  // were moved away from those positions.

  // Razor hover preview line — shown when razor is active and cursor hovers
  if (m_razorHoverFrame >= 0) {
    int rx = labelW + (int)(m_razorHoverFrame * m_ppf);
    p.setPen(razorLinePen(m_razorOnPanel));
    p.drawLine(rx, 0, rx, trackH);
  }

  // Open shot: the audio outside it darkened, like clips and ruler.
  ztoryDimOutsideShot(p, labelW, width(), 0, trackH, m_ppf);

  // Playhead (always on top, not cached) — centered on frame like the ruler
  int phx = labelW + (int)(m_currentFrame * m_ppf) + (int)(m_ppf / 2);
  p.setPen(ZtoryTheme::playhead());
  p.drawLine(phx, 0, phx, trackH);

  // Focus indicator: bright border around the whole track when keyboard-focused
  if (m_hasFocus) {
    p.setPen(QPen(QColor(80, 160, 255), 2));
    p.drawRect(1, 1, width() - 2, trackH - 2);
  }

  // Bottom-edge resize grip — thin separator + a short centered handle hint.
  p.fillRect(0, trackH - kZtoryResizeGrip, width(), kZtoryResizeGrip,
             ZtoryTheme::g(20));
  p.setPen(ZtoryTheme::g(110));
  p.drawLine(labelW / 2 - 12, trackH - 3, labelW / 2 + 12, trackH - 3);
}

void ZtoryAudioTrack::setRazorActive(bool on) {
  m_razorActive = on;
  setCursor(on ? Qt::CrossCursor : Qt::ArrowCursor);
}

void ZtoryAudioTrack::clearSelection() {
  if (!m_selSegs.empty()) { m_selSegs.clear(); update(); }
}

// ── Selection helpers ─────────────────────────────────────────────────────────
// Segments are identified by their frame range: findSegments() rebuilds them
// from the column on every click, so pointer identity is not available.
bool ZtoryAudioTrack::isSegmentSelected(const Segment &s) const {
  for (const Segment &sel : m_selSegs)
    if (sel.r0 == s.r0 && sel.r1 == s.r1) return true;
  return false;
}

void ZtoryAudioTrack::selectOnlySegment(const Segment &s) {
  m_selSegs.clear();
  m_selSegs.push_back(s);
}

void ZtoryAudioTrack::toggleSegmentSelected(const Segment &s) {
  for (auto it = m_selSegs.begin(); it != m_selSegs.end(); ++it)
    if (it->r0 == s.r0 && it->r1 == s.r1) { m_selSegs.erase(it); return; }
  m_selSegs.push_back(s);
  sortSelection();
}

void ZtoryAudioTrack::sortSelection() {
  std::sort(m_selSegs.begin(), m_selSegs.end(),
            [](const Segment &a, const Segment &b) { return a.r0 < b.r0; });
}

// Scene fps, rounded — the timecode readouts are frame-based, so an int is the
// honest granularity here.
static int ztorySceneFps() {
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  int fps = scene ? (int)qRound(
                        scene->getProperties()->getOutputProperties()->getFrameRate())
                  : 24;
  return fps > 0 ? fps : 24;
}

// Duration readout shared by the trim HUD and the Set Duration dialog, in the
// Board's own format (mm:ss:ff) followed by the raw frame count — so the two
// panels can be compared without converting in your head.
static QString ztoryFormatDuration(int frames, int fps) {
  int ff = frames % fps, ts = frames / fps;
  return QString("%1:%2:%3  (%4f)")
      .arg(ts / 60, 2, 10, QChar('0'))
      .arg(ts % 60, 2, 10, QChar('0'))
      .arg(ff, 2, 10, QChar('0'))
      .arg(frames);
}

// Shift several selected ranges of one sound column by the same delta.
// Order matters: a segment moved right can land on the original position of the
// next one, so a positive delta has to be applied right-to-left (and a negative
// one left-to-right).  `segs` is expected sorted by r0.
static void shiftSelectedRanges(TXshSoundColumn *sc,
                                const std::vector<ZtoryAudioTrack::Segment> &segs,
                                int delta) {
  if (!sc || delta == 0) return;
  if (delta > 0)
    for (auto it = segs.rbegin(); it != segs.rend(); ++it)
      sc->shiftLevelInRange(it->r0, it->r1, delta);
  else
    for (const auto &s : segs) sc->shiftLevelInRange(s.r0, s.r1, delta);
}

// ── Group move (multi-track) ──────────────────────────────────────────────────
// beginGroupDrag: called by the panel on every selected track when a group drag
// starts.  Captures the selection's origin and takes an undo snapshot.
void ZtoryAudioTrack::beginGroupDrag() {
  m_groupOrigSegs.clear();
  if (m_selSegs.empty()) return;
  m_groupOrigSegs = m_selSegs;
  delete m_undoBefore; m_undoBefore = nullptr;
  TXsheet *xsh = ZtoryAnimaticController::instance()->mainXsheet();
  TXshColumn *c = xsh ? xsh->getColumn(m_col) : nullptr;
  TXshSoundColumn *sc = c ? c->getSoundColumn() : nullptr;
  if (sc) m_undoBefore = dynamic_cast<TXshSoundColumn *>(sc->clone());
}

// previewGroupMove: visual-only move of this track's selection by deltaFrames
// from its captured origin (clamped to >= 0).  Used for sibling tracks.
void ZtoryAudioTrack::previewGroupMove(int deltaFrames) {
  if (m_groupOrigSegs.empty()) return;
  // Clamp once for the whole set: shifting each segment independently would
  // squash the gaps between them as soon as the leftmost one hits frame 0.
  int minR0 = m_groupOrigSegs.front().r0;
  for (const Segment &s : m_groupOrigSegs) minR0 = std::min(minR0, s.r0);
  int applied = std::max(deltaFrames, -minR0);
  m_selSegs.clear();
  for (const Segment &s : m_groupOrigSegs)
    m_selSegs.push_back({s.r0 + applied, s.r1 + applied});
  update();
}

// commitGroupMove: apply the shift to the audio data and push an undo step.
void ZtoryAudioTrack::commitGroupMove(int deltaFrames) {
  if (m_groupOrigSegs.empty()) return;
  int minR0 = m_groupOrigSegs.front().r0;
  for (const Segment &s : m_groupOrigSegs) minR0 = std::min(minR0, s.r0);
  int applied = std::max(deltaFrames, -minR0);
  TXsheet *xsh = ZtoryAnimaticController::instance()->mainXsheet();
  TXshColumn *c = xsh ? xsh->getColumn(m_col) : nullptr;
  TXshSoundColumn *sc = c ? c->getSoundColumn() : nullptr;
  if (sc && applied != 0) {
    shiftSelectedRanges(sc, m_groupOrigSegs, applied);
    TXshSoundColumn *after = dynamic_cast<TXshSoundColumn *>(sc->clone());
    TUndoManager::manager()->add(
        new UndoAudioEdit(m_col, m_undoBefore, after, tr("Move Audio")));
    m_undoBefore = nullptr;  // ownership transferred
    invalidateWaveform();
    m_selSegs.clear();
    for (const Segment &s : m_groupOrigSegs)
      m_selSegs.push_back({s.r0 + applied, s.r1 + applied});
  } else {
    delete m_undoBefore; m_undoBefore = nullptr;
  }
  m_groupOrigSegs.clear();
  update();
}

void ZtoryAudioTrack::focusInEvent(QFocusEvent *e) {
  m_hasFocus = true;
  update();
  QWidget::focusInEvent(e);
}

void ZtoryAudioTrack::focusOutEvent(QFocusEvent *e) {
  m_hasFocus = false;
  update();
  QWidget::focusOutEvent(e);
}

void ZtoryAudioTrack::setCutFrames(const QVector<int> &frames) {
  m_cutFrames = frames;
  update();
}

void ZtoryAudioTrack::setRazorHoverFrame(int frame, bool onPanelStart) {
  if (m_razorHoverFrame == frame && m_razorOnPanel == onPanelStart) return;
  m_razorHoverFrame = frame;
  m_razorOnPanel    = onPanelStart;
  update();
}

// ---- ZtoryAudioTrack mouse events (12c: preview bar, razor) ----

static bool nearSegmentEdge(int mx, double ppf, const std::vector<ZtoryAudioTrack::Segment> &segs, int widgetW) {
  for (auto &s : segs) {
    int xLeft    = kLabelW + (int)(s.r0 * ppf);
    int xRightRaw = kLabelW + (int)((s.r1 + 1) * ppf);
    if (mx >= xLeft && mx < xLeft + 10) return true;
    if (xRightRaw < widgetW && mx > xRightRaw - 10 && mx <= xRightRaw + 1) return true;
  }
  return false;
}

// Tooltip of a clip: full path, length on the timeline, audio format.
static QString ztoryAudioClipInfo(const ColumnLevel *cl) {
  TXshSoundLevel *sl = cl ? cl->getSoundLevel() : nullptr;
  if (!sl) return QString();
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  TFilePath path    = sl->getPath();
  if (scene && !path.isEmpty()) path = scene->decodeFilePath(path);
  QString info = path.isEmpty() ? ztoryAudioFileName(cl)
                                : QDir::toNativeSeparators(path.getQString());
  info += "\n" + ztoryFormatDuration(cl->getVisibleFrameCount(), ztorySceneFps());
  if (TSoundTrackP st = sl->getSoundTrack()) {
    const int ch = st->getChannelCount();
    info += QString("\n%1 kHz, %2 bit, %3")
                .arg(st->getSampleRate() / 1000.0)
                .arg(st->getBitPerSample())
                .arg(ch == 1   ? QObject::tr("mono")
                     : ch == 2 ? QObject::tr("stereo")
                               : QObject::tr("%1 channels").arg(ch));
  }
  return info;
}

bool ZtoryAudioTrack::event(QEvent *e) {
  if (e->type() == QEvent::ToolTip) {
    auto *he           = static_cast<QHelpEvent *>(e);
    TXsheet *xsh       = ZtoryAnimaticController::instance()->mainXsheet();
    TXshColumn *column = xsh ? xsh->getColumn(m_col) : nullptr;
    TXshSoundColumn *sc = column ? column->getSoundColumn() : nullptr;
    QString info;
    if (sc && he->pos().x() >= kLabelW) {
      const int frame = frameAtX(he->pos().x());
      for (int i = 0; i < sc->getColumnLevelCount(); i++) {
        const ColumnLevel *cl = sc->getColumnLevel(i);
        if (cl && frame >= cl->getVisibleStartFrame() &&
            frame <= cl->getVisibleEndFrame())
          info = ztoryAudioClipInfo(cl);
      }
    }
    if (info.isEmpty())
      QToolTip::hideText();
    else
      QToolTip::showText(he->globalPos(), info, this);
    return true;
  }
  // Claim keyboard shortcuts before Qt/CommandManager steals them on macOS.
  // Without this, ShortcutOverride propagates and Delete never reaches
  // keyPressEvent because a global action absorbs it first.
  if (e->type() == QEvent::ShortcutOverride && !m_locked) {
    auto *ke = static_cast<QKeyEvent *>(e);
    bool ctrl = ke->modifiers() & Qt::ControlModifier;
    if (ctrl && (ke->key() == Qt::Key_X || ke->key() == Qt::Key_C || ke->key() == Qt::Key_V))
      { ke->accept(); return true; }
    if (!ctrl && (ke->key() == Qt::Key_Delete || ke->key() == Qt::Key_Backspace))
      { ke->accept(); return true; }
  }
  // WA_Hover delivers HoverMove/HoverLeave even without mouse button — more
  // reliable than setMouseTracking inside QScrollArea on macOS.
  if (e->type() == QEvent::HoverMove && m_dragMode == NoDrag && !m_razorActive) {
    auto *he = static_cast<QHoverEvent *>(e);
    // Bottom-edge resize grip takes priority over the segment-edge cursor.
    if (he->pos().y() >= height() - kZtoryResizeGrip) {
      setCursor(Qt::SizeVerCursor);
      return true;
    }
    int mx = he->pos().x();
    // Avoid identifier name 'near' — it's a macro in Windows windef.h.
    bool nearEdge = nearSegmentEdge(mx, m_ppf, findSegments(), width());
    setCursor(nearEdge ? Qt::SizeHorCursor : Qt::ArrowCursor);
    return true;
  }
  if (e->type() == QEvent::HoverLeave) {
    unsetCursor();
    return true;
  }
  return QWidget::event(e);
}

void ZtoryAudioTrack::wheelEvent(QWheelEvent *e) {
  if (e->modifiers() & Qt::ControlModifier) {
    int delta = e->angleDelta().y();
    double factor = (delta > 0) ? 1.15 : (1.0 / 1.15);
    double newPpf = qBound(kMinPpf, m_ppf * factor, kMaxPpf);
    emit zoomChanged(newPpf);
    e->accept();
  } else {
    e->ignore();  // plain scroll → scroll area
  }
}

void ZtoryAudioTrack::mousePressEvent(QMouseEvent *e) {
  // Bottom-edge resize grip — reserved strip, takes priority over everything.
  if (e->button() == Qt::LeftButton && e->y() >= height() - kZtoryResizeGrip) {
    m_dragMode = Resize;
    setCursor(Qt::SizeVerCursor);
    return;
  }
  // L/M/S button hit-test — must match coordinates in paintEvent exactly
  // Buttons: horizontal row, each 22px wide, 3px gap, starting at x=2, y=2, h=16
  if (e->button() == Qt::LeftButton && e->y() >= 2 && e->y() < 18) {
    static const int kBtnW = 22, kBtnGap = 3;
    for (int i = 0; i < 3; i++) {
      int bx = 2 + i * (kBtnW + kBtnGap);
      if (e->x() >= bx && e->x() < bx + kBtnW) {
        if (i == 0) {        // Lock
          m_locked = !m_locked;
          update();
          emit lockedChanged(m_col, m_locked);
        } else if (i == 1) { // Mute
          m_muted = !m_muted;
          update();
          // Delegate volume/cache/restart to the panel via applyMuteSolo(),
          // so solo state and live-play restart are always considered.
          emit muteToggleRequested(m_col);
        } else {             // Solo
          m_solo = !m_solo;
          update();
          emit soloToggleRequested(m_col);
        }
        return;
      }
    }
  }
  // Volume slider hit-test — must match coordinates in paintEvent exactly.
  // Skip when the bar is hidden at small track heights.
  if (e->button() == Qt::LeftButton && m_trackHeight >= kAudioShowVolMinH) {
    static const int kVolBarH = 6, kVolBarBotMargin = 4;
    const int volBarY = m_trackHeight - kVolBarH - kVolBarBotMargin - kZtoryResizeGrip;
    const int volBarX = 4;
    const int volBarW = kLabelW - 8;
    if (e->y() >= volBarY - 2 && e->y() <= volBarY + kVolBarH + 2 &&
        e->x() >= volBarX && e->x() <= volBarX + volBarW) {
      m_draggingVolume = true;
      double v = double(e->x() - volBarX - 1) / double(volBarW - 2);
      m_volume = qBound(0.0, v, 1.0);
      TXsheet *xsh = ZtoryAnimaticController::instance()->mainXsheet();
      if (xsh) {
        TXshColumn *column = xsh->getColumn(m_col);
        TXshSoundColumn *sc = column ? column->getSoundColumn() : nullptr;
        if (sc) sc->setVolume(m_volume);
      }
      update();
      return;
    }
  }
  // Ignore other label area clicks
  if (e->x() < kLabelW) return;

  // Scrub bar sits just above the reserved resize grip.
  static const int kScrubBarH = 6;
  const int scrubTop = height() - kScrubBarH - kZtoryResizeGrip;
  // Razor tool: click anywhere on the waveform area (not in the scrub bar)
  if (m_razorActive && !m_locked && e->y() < scrubTop) {
    int frame = frameAtX(e->x());
    // Clear selection so the highlight doesn't persist after the cut
    if (!m_selSegs.empty()) { m_selSegs.clear(); update(); }
    emit razorRequested(m_col, frame);
    return;
  }
  // Scrub bar drag — allowed even when locked (read-only preview)
  if (e->y() >= scrubTop) {
    m_draggingPreview  = true;
    int frame = frameAtX(e->x());
    m_previewDragStart = frame;
    m_previewR0 = m_previewR1 = frame;
    update();
    return;
  }
  // Select / drag / trim segment — blocked when locked
  if (e->button() == Qt::LeftButton && !m_razorActive && !m_locked) {
    setFocus(Qt::MouseFocusReason);
    // Ctrl/Cmd toggles a clip in or out of the selection; Shift extends the
    // selection over every clip between the anchor and the clicked one.
    bool additive = (e->modifiers() & (Qt::ControlModifier | Qt::MetaModifier));
    bool ranged   = (e->modifiers() & Qt::ShiftModifier);
    int frame = frameAtX(e->x());
    int mx = e->x();
    auto segs = findSegments();
    m_dragMode = NoDrag;
    delete m_undoBefore; m_undoBefore = nullptr;
    bool wasSelected = false;
    bool hitSegment  = false;
    for (auto &s : segs) {
      if (frame < s.r0 || frame > s.r1) continue;
      hitSegment  = true;
      wasSelected = isSegmentSelected(s);
      if (ranged && !m_selSegs.empty()) {
        // Extend from the current selection's outer bounds to the clicked clip.
        int lo = std::min(m_selSegs.front().r0, s.r0);
        int hi = std::max(m_selSegs.back().r1, s.r1);
        m_selSegs.clear();
        for (auto &cand : segs)
          if (cand.r0 >= lo && cand.r1 <= hi) m_selSegs.push_back(cand);
        sortSelection();
      } else if (additive) {
        toggleSegmentSelected(s);
      } else if (!wasSelected) {
        // Plain click on an unselected clip: it becomes the whole selection.
        selectOnlySegment(s);
      }
      // else: plain click on an already-selected clip keeps the multi-selection
      // intact so the whole group can be dragged.
      m_dragOrigR0 = s.r0;
      m_dragOrigR1 = s.r1;
      m_dragStartFrame = frame;
      // Snapshot for undo — taken once at drag start
      TXsheet *xsh = ZtoryAnimaticController::instance()->mainXsheet();
      TXshColumn *c = xsh ? xsh->getColumn(m_col) : nullptr;
      TXshSoundColumn *sc = c ? c->getSoundColumn() : nullptr;
      if (sc) m_undoBefore = dynamic_cast<TXshSoundColumn *>(sc->clone());
      // Edge detection: 6px zone at each border
      int xLeft  = kLabelW + (int)(s.r0 * m_ppf);
      int xRight = kLabelW + (int)((s.r1 + 1) * m_ppf);
      if (mx - xLeft < 6 && mx - xLeft >= 0) {
        m_dragMode = TrimLeft;
        setCursor(Qt::SizeHorCursor);
      } else if (xRight - mx < 6 && xRight - mx >= 0) {
        m_dragMode = TrimRight;
        setCursor(Qt::SizeHorCursor);
      } else {
        m_dragMode = SegmentDrag;
        setCursor(Qt::ClosedHandCursor);
      }
      break;
    }
    if (hitSegment) {
      // Plain click on an UNselected segment selects it exclusively (panel
      // clears the other tracks).  Ctrl/Cmd and Shift extend the selection, and
      // a plain click on an ALREADY-selected segment keeps the multi-selection
      // so it can be dragged as a group.
      if (!additive && !ranged && !wasSelected) emit exclusiveSelectRequested();
      // Tell the panel to arm a group move across all selected tracks so a
      // SegmentDrag here moves every selected segment by the same delta.
      if (m_dragMode == SegmentDrag) {
        // Freeze where this track's selection started, so the drag math stays
        // relative to the press even after several mouse-move updates.
        m_dragOrigSegs  = m_selSegs;
        m_isGroupLeader = true;
        emit groupDragStarted();
      }
    } else {
      // Clicked empty area — clear this track and notify siblings.
      emit selectionCleared();
    }
    update();
  }
}

void ZtoryAudioTrack::mouseMoveEvent(QMouseEvent *e) {
  // Active resize drag — track top is fixed, so local y == desired height.
  if (m_dragMode == Resize) {
    setTrackHeight(e->y());
    return;
  }
  // Volume slider drag — must precede other drag handlers.
  // sc->setVolume() updates the column's m_volume AND, if its m_player is
  // currently playing, calls m_player->setVolume() which is applied by
  // QAudioOutput in real time (zero-latency volume change during playback).
  if (m_draggingVolume) {
    const int volBarX = 4;
    const int volBarW = kLabelW - 8;
    double v = double(e->x() - volBarX - 1) / double(volBarW - 2);
    double newVol = qBound(0.0, v, 1.0);
    if (newVol != m_volume) {
      m_volume = newVol;
      TXsheet *xsh = ZtoryAnimaticController::instance()->mainXsheet();
      if (xsh) {
        TXshColumn *column = xsh->getColumn(m_col);
        TXshSoundColumn *sc = column ? column->getSoundColumn() : nullptr;
        if (sc) sc->setVolume(m_volume);
      }
      update();
    }
    return;
  }

  if (m_draggingPreview) {
    int frame = frameAtX(e->x());
    m_previewR0 = std::min(m_previewDragStart, frame);
    m_previewR1 = std::max(m_previewDragStart, frame);
    update();
    return;
  }

  // Segment drag with overlap clamping — the WHOLE selection of this track
  // moves by one shared delta, so the clamps are computed over all of it.
  if (m_dragMode == SegmentDrag && !m_dragOrigSegs.empty()) {
    int frame = frameAtX(e->x());
    int delta = frame - m_dragStartFrame;

    // Allowed delta window: never before frame 0, and never onto a segment that
    // is NOT part of the selection (the selected ones travel together, so they
    // can't collide with each other).
    int minR0 = m_dragOrigSegs.front().r0;
    for (const Segment &s : m_dragOrigSegs) minR0 = std::min(minR0, s.r0);
    int minDelta = -minR0;
    int maxDelta = INT_MAX;
    auto segs = findSegments();
    // Compare against the ORIGINS: m_selSegs already holds moved positions by
    // the time the second mouse-move arrives, so it would no longer match.
    auto isDragged = [this](const Segment &s) {
      for (const Segment &o : m_dragOrigSegs)
        if (o.r0 == s.r0 && o.r1 == s.r1) return true;
      return false;
    };
    for (const Segment &sel : m_dragOrigSegs) {
      for (const Segment &s : segs) {
        if (isDragged(s)) continue;
        if (s.r1 < sel.r0) minDelta = std::max(minDelta, (s.r1 + 1) - sel.r0);
        if (s.r0 > sel.r1) maxDelta = std::min(maxDelta, (s.r0 - 1) - sel.r1);
      }
    }
    if (minDelta > maxDelta) minDelta = maxDelta;  // boxed in: no room to move
    int applied = qBound(minDelta, delta, maxDelta);

    // Snap: align the leading segment's start or the trailing one's end,
    // whichever correction is smaller.
    if (m_snapEnabled && !m_snapFrames.isEmpty()) {
      int startR = m_dragOrigSegs.front().r0 + applied;
      int endR   = m_dragOrigSegs.back().r1 + applied + 1;  // one-past-end
      int corrStart = snapToTargets(startR, m_ppf, m_snapFrames, true) - startR;
      int corrEnd   = snapToTargets(endR,   m_ppf, m_snapFrames, true) - endR;
      int corr = 0;
      if (corrStart != 0 && (corrEnd == 0 || std::abs(corrStart) <= std::abs(corrEnd)))
        corr = corrStart;
      else if (corrEnd != 0)
        corr = corrEnd;
      applied = qBound(minDelta, applied + corr, maxDelta);
    }

    m_selSegs.clear();
    for (const Segment &s : m_dragOrigSegs)
      m_selSegs.push_back({s.r0 + applied, s.r1 + applied});
    // Broadcast the applied delta so the panel moves every other selected
    // track's segments by the same amount (group move).
    emit groupDragDelta(applied);
    update();
    return;
  }

  // Trim left/right edge: visual feedback.  A trim always applies to the single
  // clip whose edge was grabbed, so it collapses the selection down to it.
  if ((m_dragMode == TrimLeft || m_dragMode == TrimRight) && m_dragOrigR0 >= 0) {
    int frame = frameAtX(e->x());
    int delta = frame - m_dragStartFrame;
    Segment trimmed{m_dragOrigR0, m_dragOrigR1};
    if (m_dragMode == TrimLeft) {
      int newR0 = m_dragOrigR0 + delta;
      newR0 = snapToTargets(newR0, m_ppf, m_snapFrames, m_snapEnabled);
      if (newR0 < 0) newR0 = 0;
      if (newR0 > m_dragOrigR1 - 1) newR0 = m_dragOrigR1 - 1;
      trimmed.r0 = newR0;
    } else {
      int newR1 = m_dragOrigR1 + delta;
      newR1 = snapToTargets(newR1 + 1, m_ppf, m_snapFrames, m_snapEnabled) - 1;
      if (newR1 < m_dragOrigR0 + 1) newR1 = m_dragOrigR0 + 1;
      trimmed.r1 = newR1;
    }
    selectOnlySegment(trimmed);
    update();
    return;
  }

  // Razor hover: track cursor position to show the cut preview line
  if (m_razorActive) {
    int frame = frameAtX(e->x());
    setRazorHoverFrame(frame);  // cuts the audio only: panels do not matter
    return;
  }

  // Hover cursor: show SizeHorCursor near segment edges
  {
    int mx = e->x();
    auto segs = findSegments();
    bool nearEdge = false;
    for (auto &s : segs) {
      int xLeft    = kLabelW + (int)(s.r0 * m_ppf);
      int xRightRaw = kLabelW + (int)((s.r1 + 1) * m_ppf);
      // Cap to widget width — getVisibleEndFrame() returns full file duration
      // for uncut audio (endOffset=0), making xRightRaw far off-screen.
      int xRight = qMin(xRightRaw, width() - 1);
      bool nearLeft  = (mx >= xLeft && mx < xLeft + 8);
      // Only show right-edge cursor when the actual audio end is on-screen.
      bool nearRight = (xRightRaw < width()) &&
                       (mx > xRight - 8 && mx <= xRight + 1);
      if (nearLeft || nearRight) {
        nearEdge = true;
        break;
      }
    }
    setCursor(nearEdge ? Qt::SizeHorCursor : Qt::ArrowCursor);
  }
}

void ZtoryAudioTrack::leaveEvent(QEvent *) {
  if (m_razorHoverFrame >= 0) {
    m_razorHoverFrame = -1;
    update();
  }
}

void ZtoryAudioTrack::contextMenuEvent(QContextMenuEvent *e) {
  // Only show the menu when right-clicking in the label area (left of the
  // waveform), where the L/M/S buttons live — consistent with other DAW UX.
  if (e->x() >= kLabelW) { e->ignore(); return; }

  QMenu menu(this);
  QAction *delAct = menu.addAction(tr("Delete Audio Track"));
  delAct->setIcon(QIcon::fromTheme("edit-delete"));
  if (menu.exec(e->globalPos()) == delAct)
    emit deleteRequested(m_col);
}

void ZtoryAudioTrack::mouseReleaseEvent(QMouseEvent *e) {
  if (m_draggingVolume) {
    m_draggingVolume = false;
    // Invalidate the merged sound track cache so the next scrub uses the
    // new volume.  During play this isn't needed (per-column players are
    // used), but scrub still goes through the merged track on scrubDevice.
    TXsheet *xsh = ZtoryAnimaticController::instance()->mainXsheet();
    if (xsh) xsh->invalidateSound();
    ZtoryAnimaticController::instance()->invalidateSoundTrack();
    return;
  }

  DragMode finishedMode = m_dragMode;
  m_dragMode = NoDrag;
  setCursor(m_razorActive ? Qt::CrossCursor : Qt::ArrowCursor);

  if (finishedMode == Resize) {
    emit trackHeightChanged(m_trackHeight);  // panel applies to all + persists
    return;
  }

  // Finish segment drag — commit via shiftLevelInRange on the ColumnLevel
  if (finishedMode == SegmentDrag) {
    // Cross-track drop: if mouse is outside this widget vertically
    QPoint localPos = e->pos();
    if (localPos.y() < 0 || localPos.y() >= height()) {
      m_isGroupLeader = false;  // a vertical drop is a cross-track move, not a group move
      m_dragOrigSegs.clear();   // drag state ends here — don't leave it armed
      int dragOffset = m_dragStartFrame - m_dragOrigR0;
      emit segmentDroppedOutside(m_col, m_dragOrigR0, m_dragOrigR1,
                                 dragOffset, e->globalPos());
      update();
      return;
    }

    // The whole selection moved by the same delta — read it off any one of
    // them (they are all in lockstep with their captured origins).
    int finalDelta = (!m_selSegs.empty() && !m_dragOrigSegs.empty())
                         ? m_selSegs.front().r0 - m_dragOrigSegs.front().r0
                         : 0;
    m_isGroupLeader = false;
    // Group the leader's move and every sibling's move (committed synchronously
    // via the groupDragCommitted signal below) into one undo step.
    TUndoScopedBlock undoBlock;
    if (finalDelta != 0 && !m_dragOrigSegs.empty()) {
      TXsheet *xsh = ZtoryAnimaticController::instance()->mainXsheet();
      TXshColumn *column = xsh ? xsh->getColumn(m_col) : nullptr;
      TXshSoundColumn *sc = column ? column->getSoundColumn() : nullptr;
      if (sc) {
        shiftSelectedRanges(sc, m_dragOrigSegs, finalDelta);
        TXshSoundColumn *after = dynamic_cast<TXshSoundColumn *>(sc->clone());
        TUndoManager::manager()->add(
            new UndoAudioEdit(m_col, m_undoBefore, after, tr("Move Audio")));
        m_undoBefore = nullptr;  // ownership transferred
        invalidateWaveform();
        ZtoryAnimaticController::instance()->invalidateSoundTrack();
        emit segmentMoved();
      } else {
        m_selSegs = m_dragOrigSegs;  // no column: snap the highlight back
        delete m_undoBefore; m_undoBefore = nullptr;
      }
    } else {
      delete m_undoBefore; m_undoBefore = nullptr;
    }
    m_dragOrigSegs.clear();
    // Commit the same delta on every other selected (sibling) track.
    emit groupDragCommitted(finalDelta);
    update();
    return;
  }

  // Finish edge trim — commit via modifyCellRange
  if (finishedMode == TrimLeft || finishedMode == TrimRight) {
    TXsheet *xsh = ZtoryAnimaticController::instance()->mainXsheet();
    TXshColumn *column = xsh ? xsh->getColumn(m_col) : nullptr;
    TXshSoundColumn *sc = column ? column->getSoundColumn() : nullptr;
    if (sc) {
      bool changed = false;
      // mouseMove collapsed the selection to the trimmed clip alone.
      const Segment trimmed = m_selSegs.empty() ? Segment{m_dragOrigR0, m_dragOrigR1}
                                                : m_selSegs.front();
      if (finishedMode == TrimLeft) {
        int delta = trimmed.r0 - m_dragOrigR0;
        if (delta != 0) { sc->modifyCellRange(m_dragOrigR0, delta, true); changed = true; }
      } else {
        int delta = trimmed.r1 - m_dragOrigR1;
        if (delta != 0) { sc->modifyCellRange(m_dragOrigR1, delta, false); changed = true; }
      }
      if (changed) {
        TXshSoundColumn *after = dynamic_cast<TXshSoundColumn *>(sc->clone());
        TUndoManager::manager()->add(
            new UndoAudioEdit(m_col, m_undoBefore, after, tr("Trim Audio")));
        m_undoBefore = nullptr;  // ownership transferred
      } else {
        delete m_undoBefore; m_undoBefore = nullptr;
      }
      invalidateWaveform();
      ZtoryAnimaticController::instance()->invalidateSoundTrack();
      emit segmentMoved();
    } else {
      delete m_undoBefore; m_undoBefore = nullptr;
    }
    update();
    return;
  }

  // Finish preview bar drag
  if (m_draggingPreview) {
    m_draggingPreview = false;
    if (m_previewR0 < 0 || m_previewR1 < m_previewR0) return;

    auto *ctrl = ZtoryAnimaticController::instance();
    TXsheet *xsh = ctrl->mainXsheet();
    if (!xsh) return;
    ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
    double fps = scene ? scene->getProperties()->getOutputProperties()->getFrameRate() : 24.0;

    TSoundTrackP st = ctrl->requireSoundTrack();
    if (!st) return;

    TINT32 sr = st->getSampleRate();
    TINT32 s0 = (TINT32)(m_previewR0 * sr / fps);
    TINT32 s1 = (TINT32)((m_previewR1 + 1) * sr / fps);
    s0 = qBound((TINT32)0, s0, st->getSampleCount() - 1);
    s1 = qBound((TINT32)0, s1, st->getSampleCount() - 1);
    if (s0 >= s1) return;
    xsh->play(st, s0, s1, false);
  }
}

// ---- Clipboard operations ----

// Clone every level overlapping this track's selection.  Levels are appended,
// so the caller decides how to group them.
void ZtoryAudioTrack::copySelectionInto(std::vector<ColumnLevel *> &out) const {
  if (m_selSegs.empty()) return;
  TXsheet *xsh = ZtoryAnimaticController::instance()->mainXsheet();
  if (!xsh) return;
  TXshColumn *c = xsh->getColumn(m_col);
  TXshSoundColumn *sc = c ? c->getSoundColumn() : nullptr;
  if (!sc) return;
  for (int i = 0; i < sc->getColumnLevelCount(); i++) {
    ColumnLevel *cl = sc->getColumnLevel(i);
    for (const Segment &sel : m_selSegs) {
      if (cl->getVisibleEndFrame() < sel.r0 ||
          cl->getVisibleStartFrame() > sel.r1)
        continue;
      out.push_back(cl->clone());
      break;  // a level overlapping two selected ranges is still copied once
    }
  }
}

// Clear every selected range on this track, as a single undo step.
bool ZtoryAudioTrack::deleteSelection() {
  if (m_selSegs.empty()) return false;
  TXsheet *xsh = ZtoryAnimaticController::instance()->mainXsheet();
  if (!xsh) return false;
  TXshColumn *c = xsh->getColumn(m_col);
  TXshSoundColumn *sc = c ? c->getSoundColumn() : nullptr;
  if (!sc) return false;
  TXshSoundColumn *before = dynamic_cast<TXshSoundColumn *>(sc->clone());
  // Right to left: clearCells does not renumber the frames after it, but going
  // backwards keeps the ranges valid regardless of that implementation detail.
  for (auto it = m_selSegs.rbegin(); it != m_selSegs.rend(); ++it)
    sc->clearCells(it->r0, it->r1 - it->r0 + 1);
  TXshSoundColumn *after = dynamic_cast<TXshSoundColumn *>(sc->clone());
  TUndoManager::manager()->add(
      new UndoAudioEdit(m_col, before, after, QObject::tr("Delete Audio")));
  m_selSegs.clear();
  invalidateWaveform();
  return true;
}

void ZtoryAudioTrack::clipboardCopy(const QList<ZtoryAudioTrack *> &tracks,
                                    ZtoryAudioTrack *anchor) {
  if (!anchor) return;
  s_audioClip.clear();
  int origin = INT_MAX;
  for (ZtoryAudioTrack *t : tracks) {
    if (!t || !t->hasSelection()) continue;
    AudioClipEntry entry;
    entry.colOffset = t->m_col - anchor->m_col;
    t->copySelectionInto(entry.levels);
    if (entry.levels.empty()) continue;
    for (const Segment &sel : t->m_selSegs) origin = std::min(origin, sel.r0);
    s_audioClip.entries.push_back(std::move(entry));
  }
  // Frames are stored absolute; originFrame is what a paste rebases them on.
  s_audioClip.originFrame = (origin == INT_MAX) ? 0 : origin;
}

void ZtoryAudioTrack::clipboardCut(const QList<ZtoryAudioTrack *> &tracks,
                                   ZtoryAudioTrack *anchor) {
  if (!anchor) return;
  clipboardCopy(tracks, anchor);
  // One undo step for the whole cut, however many tracks it spans.
  TUndoScopedBlock undoBlock;
  bool any = false;
  for (ZtoryAudioTrack *t : tracks)
    if (t && t->deleteSelection()) any = true;
  if (any) {
    ZtoryAnimaticController::instance()->invalidateSoundTrack();
    TApp::instance()->getCurrentXsheet()->notifyXsheetChanged();
  }
}

void ZtoryAudioTrack::clipboardPaste(const QList<ZtoryAudioTrack *> &tracks,
                                     ZtoryAudioTrack *dst, int targetFrame) {
  if (s_audioClip.empty() || !dst) return;
  TXsheet *xsh = ZtoryAnimaticController::instance()->mainXsheet();
  if (!xsh) return;
  const int offset = targetFrame - s_audioClip.originFrame;
  TUndoScopedBlock undoBlock;
  bool any = false;
  for (const AudioClipEntry &entry : s_audioClip.entries) {
    // Rebuild the cross-track layout relative to the destination track.
    const int wantCol = dst->m_col + entry.colOffset;
    ZtoryAudioTrack *target = nullptr;
    for (ZtoryAudioTrack *t : tracks)
      if (t && t->m_col == wantCol) { target = t; break; }
    // No track at that offset (pasted too close to the edge of the stack) —
    // drop those levels rather than piling them onto the wrong track.
    if (!target) continue;
    TXshColumn *c = xsh->getColumn(target->m_col);
    TXshSoundColumn *sc = c ? c->getSoundColumn() : nullptr;
    if (!sc) continue;
    TXshSoundColumn *before = dynamic_cast<TXshSoundColumn *>(sc->clone());
    for (ColumnLevel *cl : entry.levels) {
      // A level can start before the selection that captured it, so a paste
      // near frame 0 could land negative — skip those instead of corrupting
      // the column.
      int newVsf = cl->getVisibleStartFrame() + offset;
      if (newVsf < 0) continue;
      sc->adoptLevel(cl->clone(), newVsf);
    }
    TXshSoundColumn *after = dynamic_cast<TXshSoundColumn *>(sc->clone());
    TUndoManager::manager()->add(new UndoAudioEdit(
        target->m_col, before, after, QObject::tr("Paste Audio")));
    target->invalidateWaveform();
    any = true;
  }
  if (any) {
    ZtoryAnimaticController::instance()->invalidateSoundTrack();
    TApp::instance()->getCurrentXsheet()->notifyXsheetChanged();
  }
}

void ZtoryAudioTrack::keyPressEvent(QKeyEvent *e) {
  if (m_locked) { QWidget::keyPressEvent(e); return; }
  // These are routed through the panel: a selection can span several tracks and
  // only the panel owns the full track list, so acting on `this` alone would
  // silently drop the rest of the selection.
  bool ctrl = (e->modifiers() & Qt::ControlModifier);
  if (ctrl && e->key() == Qt::Key_X) { emit cutSelectionRequested(); e->accept(); return; }
  if (ctrl && e->key() == Qt::Key_C) { emit copySelectionRequested(); e->accept(); return; }
  if (ctrl && e->key() == Qt::Key_V) {
    // Paste at the playhead (cursor), not at the lingering copy selection —
    // standard NLE behaviour: position the playhead, then paste there.
    emit pasteRequested(m_currentFrame);
    e->accept();
    return;
  }
  if (!ctrl && (e->key() == Qt::Key_Delete || e->key() == Qt::Key_Backspace)) {
    if (m_selSegs.empty()) { QWidget::keyPressEvent(e); return; }
    emit deleteSelectionRequested();
    e->accept();
    return;
  }
  QWidget::keyPressEvent(e);
}

// ---- ZtoryAnimaticTrack ----

ZtoryAnimaticTrack::ZtoryAnimaticTrack(QWidget *parent) : QWidget(parent) {
  setFixedHeight(m_trackHeight);
  setMouseTracking(true);
  // ClickFocus: clicking a shot block focuses the track, so the eventFilter on
  // ZtoryAnimaticPanel can verify focus is inside its subtree and fire shortcuts.
  setFocusPolicy(Qt::ClickFocus);

  // NOT cleared on modelReset any more: the cache is keyed by sub-scene level
  // name, so shots added/deleted/reordered keep valid entries and a new shot
  // simply misses.  Clearing there made every trim (which resequences, hence
  // resets) re-render every thumbnail through a fresh offline GL context.

  // Drawings can only change from inside a shot, so refresh the render of THAT
  // shot when we come back up to the main xsheet — not all of them.
  // Clearing the whole cache here was what made "Back to Animatic" slow:
  // measured with `sample` (2026-09-24), 7.7 s in refreshFromScene
  // re-rendering every thumbnail, 77% of it creating a fresh offline GL
  // context per shot — while entering a shot, which renders nothing, was
  // instant. The Monitor's track is this same class, and paid it again.
  connect(TApp::instance()->getCurrentXsheet(), &TXsheetHandle::xsheetSwitched,
          this, [this]() {
            ToonzScene *sc = TApp::instance()->getCurrentScene()->getScene();
            if (!sc) return;
            ChildStack *cs = sc->getChildStack();
            if (cs->getAncestorCount() == 1) {
              // Entering (or back at) the shot level: remember which shot.
              m_openShotThumbKey = ZtoryShotOps::shotThumbKeyForXsheet(
                  cs->getTopXsheet(), cs->getXsheet());
            } else if (cs->getAncestorCount() == 0) {
              // Unknown shot (e.g. the panel was created inside one): drop
              // everything, as before — correct, only slower.
              if (m_openShotThumbKey.isEmpty())
                clearThumbCache();
              else
                dropShotThumbs(m_openShotThumbKey);
              m_openShotThumbKey.clear();
            }
          });

  // Level names repeat across scenes: never reuse the previous scene's renders.
  connect(TApp::instance()->getCurrentScene(), &TSceneHandle::sceneSwitched,
          this, &ZtoryAnimaticTrack::clearThumbCache);

  m_panelThumbTimer = new QTimer(this);
  m_panelThumbTimer->setSingleShot(true);
  connect(m_panelThumbTimer, &QTimer::timeout, this,
          &ZtoryAnimaticTrack::renderNextPanelThumb);
  // The Board recounts the panels after the resequence that redraws the blocks.
  connect(ZtoryModel::instance(), &ZtoryModel::shotDataChanged, this,
          [this](int) { update(); });

  // Shots were added, removed or moved: the selection follows the shots.
  connect(ZtoryModel::instance(), &ZtoryModel::sharedSelectionFollowedShots,
          this, [this]() {
            const std::set<int> &sel =
                ZtoryModel::instance()->sharedSelection();
            m_lastClickedCol = sel.size() == 1 ? *sel.begin() : -1;
            setSelectedColsFromShared(sel);
          });

  // Lock button is painted in paintEvent and activated via mousePressEvent
  // hit-test — no child QToolButton needed.
}

void ZtoryAnimaticTrack::setLocked(bool on) {
  if (m_locked == on) return;
  m_locked = on;
  update();
  emit lockedChanged(on);
}

void ZtoryAnimaticTrack::updateCursor() {
  if (m_tool == RazorTool)
    setCursor(Qt::CrossCursor);
  else
    unsetCursor();
}

void ZtoryAnimaticTrack::setTrackHeight(int h) {
  h = qBound(kZtoryMinTrackH, h, kZtoryMaxTrackH);
  if (h == m_trackHeight) return;
  m_trackHeight = h;
  setFixedHeight(h);
  update();
}

void ZtoryAnimaticTrack::setRazorHoverFrame(int frame, bool onPanelStart) {
  if (m_razorHoverFrame == frame && m_razorOnPanel == onPanelStart) return;
  m_razorHoverFrame = frame;
  m_razorOnPanel    = onPanelStart;
  update();
}

int ZtoryAnimaticTrack::razorFrameAt(int mx, int *colOut) const {
  for (const ShotBlock &b : m_blocks) {
    const int duration = b.f1 - b.f0 + 1;
    const int x0       = (int)(b.startFrameInMain * m_ppf);
    const int x1       = (int)((b.startFrameInMain + duration) * m_ppf);
    if (mx < x0 || mx >= x1) continue;

    int rel = (int)((mx - x0) / m_ppf);
    if (m_snapEnabled) {
      // Measured from the mouse and not from the frame under it, so the pull is
      // the same on both sides of the change at any zoom.
      const ZtoryModel *model = ZtoryModel::instance();
      const int si            = model->shotIndexForCol(b.col);
      double best             = kSnapPx;
      if (si >= 0)
        for (const PanelData &pd : model->shot(si).panels) {
          const int cut = pd.startFrame - b.headOffset;
          if (cut <= 0 || cut >= duration - 1) continue;
          const double dist =
              std::abs((b.startFrameInMain + cut) * m_ppf - mx);
          if (dist <= best) {
            best = dist;
            rel  = cut;
          }
        }
    }
    if (rel <= 0 || rel >= duration - 1) return -1;
    if (colOut) *colOut = b.col;
    return b.startFrameInMain + rel;
  }
  return -1;
}

std::vector<ZtoryAnimaticTrack::PanelSpan> ZtoryAnimaticTrack::panelSpans(
    const ShotBlock &b) const {
  std::vector<PanelSpan> spans;
  const int duration      = b.f1 - b.f0 + 1;
  const ZtoryModel *model = ZtoryModel::instance();
  const int si            = model->shotIndexForCol(b.col);
  if (si >= 0)
    for (const PanelData &pd : model->shot(si).panels) {
      // The first panel also holds the rows of the incoming dissolve.
      const int start =
          spans.empty() ? 0 : pd.startFrame - b.headOffset;
      if (start >= duration) break;
      if (!spans.empty()) {
        if (start <= spans.back().start) continue;
        spans.back().end = start;
      }
      spans.push_back({start, duration, pd.startFrame});
    }
  if (spans.empty()) spans.push_back({0, duration, 0});
  // A panel edge being dragged: show the result before it is made.
  const int k = m_dragSpan;
  if ((m_dragMode == PanelRipple || m_dragMode == PanelRoll) &&
      b.col == m_dragColA && k > 0 && k < (int)spans.size()) {
    const int d = m_dragPanelDelta;
    if (m_dragMode == PanelRoll) {
      spans[k - 1].end += d;
      spans[k].start += d;
    } else {
      spans[k - 1].end += d;
      for (int j = k; j < (int)spans.size(); j++) {
        spans[j].start += d;
        if (j + 1 < (int)spans.size()) spans[j].end += d;
      }
    }
  }
  return spans;
}

int ZtoryAnimaticTrack::labelWidth() { return kLabelW; }

bool ZtoryAnimaticTrack::panelEdgeAt(int mx, int *block, int *span) const {
  for (int bi = 0; bi < (int)m_blocks.size(); bi++) {
    const ShotBlock &b = m_blocks[bi];
    const int x0       = (int)(b.startFrameInMain * m_ppf);
    const int x1       = (int)((b.startFrameInMain + b.f1 - b.f0 + 1) * m_ppf);
    // The shot's own edges come first.
    if (mx < x0 + 3 || mx > x1 - 7) continue;
    const std::vector<PanelSpan> spans = panelSpans(b);
    // The nearest one: the two edges of a very short panel are both in reach,
    // and the first one found left its end impossible to catch. On the same
    // pixel, the side of the mouse chooses.
    int best = 5;
    for (int k = 1; k < (int)spans.size(); k++) {
      int x = (int)((b.startFrameInMain + spans[k].start) * m_ppf);
      // Under the shot's own edge it could not be reached: moved inside.
      if (x1 - x0 >= 24) x = qBound(x0 + 5, x, x1 - 9);
      const int dist = std::abs(mx - x);
      if (dist < best || (dist == best && dist < 5 && mx >= x)) {
        best   = dist;
        *block = bi;
        *span  = k;
      }
    }
    if (best < 5) return true;
  }
  return false;
}

void ZtoryAnimaticTrack::dropShotThumbs(const QString &thumbKey) {
  m_thumbCache.remove(thumbKey);
  const QString prefix = thumbKey + "|";
  for (auto it = m_panelThumbs.begin(); it != m_panelThumbs.end();)
    if (it.key().startsWith(prefix))
      it = m_panelThumbs.erase(it);
    else
      ++it;
}

// The panel's picture if there is one, otherwise nothing yet: it is queued and
// the track repaints when it is ready. Never renders from inside a paint.
QPixmap ZtoryAnimaticTrack::panelThumb(const ShotBlock &b, int subRow) {
  if (b.thumbKey.isEmpty()) return QPixmap();
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  TXsheet *top      = scene ? scene->getChildStack()->getTopXsheet() : nullptr;
  TXsheet *sub = top ? ZtoryShotOps::columnSubXsheet(top, b.col) : nullptr;
  if (!sub) return QPixmap();
  // What the row exposes is part of the key: after a retime the same row can
  // hold another drawing.
  QString key = b.thumbKey + "|" + QString::number(subRow);
  for (int c = 0; c < sub->getColumnCount(); c++) {
    const TXshCell cell = sub->getCell(subRow, c);
    if (cell.isEmpty() || !cell.m_level) continue;
    TXshColumn *column = sub->getColumn(c);
    key += QString("|%1%2:%3")
               .arg(column && column->isCamstandVisible() ? "" : "x")
               .arg(QString::fromStdWString(cell.m_level->getName()))
               .arg(QString::fromStdString(cell.m_frameId.expand()));
  }
  auto it = m_panelThumbs.constFind(key);
  if (it != m_panelThumbs.constEnd()) return it.value();
  for (const PendingThumb &pt : m_pendingThumbs)
    if (pt.key == key) return QPixmap();
  m_pendingThumbs.push_back({key, b.col, subRow});
  if (!m_panelThumbTimer->isActive()) m_panelThumbTimer->start(0);
  return QPixmap();
}

void ZtoryAnimaticTrack::renderNextPanelThumb() {
  if (m_pendingThumbs.empty()) return;
  if (!isVisible()) {  // asked again when the track is painted
    m_pendingThumbs.clear();
    return;
  }
  // A render takes tens of milliseconds: not in the middle of a stroke, of a
  // drag or of the playback.
  if (QApplication::mouseButtons() != Qt::NoButton ||
      TApp::instance()->getCurrentFrame()->isPlaying()) {
    m_panelThumbTimer->start(300);
    return;
  }
  const PendingThumb job = m_pendingThumbs.front();
  m_pendingThumbs.erase(m_pendingThumbs.begin());
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  TXsheet *top      = scene ? scene->getChildStack()->getTopXsheet() : nullptr;
  TXsheet *sub = top ? ZtoryShotOps::columnSubXsheet(top, job.col) : nullptr;
  // The column may hold another shot by now: the paint asks again with the
  // right one.
  if (sub && job.key.startsWith(
                 ZtoryShotOps::shotThumbKeyForXsheet(top, sub) + "|")) {
    const int thH = 90;
    const int thW =
        qMax(1, qRound(thH * ZtoryShotOps::xsheetCameraAspect(sub)));
    // A failed render is kept as an empty picture, or it would be retried at
    // every paint.
    m_panelThumbs.insert(job.key, IconGenerator::renderXsheetFrame(
                                      sub, job.row, TDimension(thW, thH)));
  }
  update();
  if (!m_pendingThumbs.empty()) m_panelThumbTimer->start(0);
}

bool ZtoryAnimaticTrack::isPanelStart(int frame) const {
  for (const ShotBlock &b : m_blocks) {
    const int rel = frame - b.startFrameInMain;
    if (rel <= 0 || rel > b.f1 - b.f0) continue;
    const ZtoryModel *model = ZtoryModel::instance();
    const int si            = model->shotIndexForCol(b.col);
    if (si < 0) return false;
    for (const PanelData &pd : model->shot(si).panels)
      if (pd.startFrame - b.headOffset == rel) return true;
    return false;
  }
  return false;
}

void ZtoryAnimaticTrack::refreshFromScene() {
  m_blocks.clear();
  TApp *app = TApp::instance();
  ToonzScene *scene = app->getCurrentScene()->getScene();
  if (!scene) return;
  TXsheet *mainXsh = scene->getChildStack()->getTopXsheet();
  if (!mainXsh) return;

  // Invalidate cached thumbnails if the scene camera changed shape (e.g. → square)
  // so they re-render at the new aspect instead of staying letterboxed/squished.
  double curAspect = ZtoryShotOps::cameraAspect(scene);
  if (qAbs(curAspect - m_thumbCacheAspect) > 1e-4) {
    clearThumbCache();
    m_thumbCacheAspect = curAspect;
  }

  int numCols = mainXsh->getColumnCount();
  for (int col = 0; col < numCols; col++) {
    // Usa getMinFrame/getMaxFrame per avere durata reale incluse celle vuote
    TXshColumn *column = mainXsh->getColumn(col);
    if (!column || column->isEmpty()) continue;
    int r0 = 0, r1 = 0;
    // ignoreLastStop=true: the SFH placed by ZtoryModel::resequenceXsheet()
    // at row r1+1 must not inflate the shot block's duration in the animatic
    // track (otherwise every shot would render 1 frame too long).
    column->getRange(r0, r1, /*ignoreLastStop=*/true);
    if (r1 < r0) continue;
    // Cerca child level per identificare lo shot
    TXshChildLevel *cl = nullptr;
    for (int r = r0; r <= r1; r++) {
      TXshCell cell = mainXsh->getCell(r, col);
      if (!cell.isEmpty() && cell.m_level && cell.m_level->getChildLevel()) {
        cl = cell.m_level->getChildLevel();
        break;
      }
    }
    if (!cl) continue;
    int startFrame = r0;
    int duration = r1 - r0 + 1;
    // Exclude cross-dissolve overlap cells (head-extra / tail-extra) so the
    // block sits at the shot's TRUE position and length — otherwise a dissolve
    // stretches the block and swallows the transition triangle.
    {
      int ts = 0, td = 0;
      if (ZtoryShotOps::shotTrueSpan(mainXsh, col, ts, td)) {
        startFrame = ts;
        duration   = td;
      }
    }

    ShotBlock b;
    b.col = col;
    b.startFrameInMain = startFrame;
    b.f0 = 0;
    b.f1 = duration - 1;
    // Legge il numero shot dal nome della colonna (impostato da StoryboardPanel)
    QString colName = QString::fromStdString(
        mainXsh->getStageObject(mainXsh->getColumnObjectId(col))->getName());
    // Tahoma's default stage name ("Col5") means the Ztoryc rename hasn't run
    // yet for this column (block built between shot insertion and the model
    // resequence): fall back to positional numbering instead of leaking the
    // internal default into the track.
    static const QRegularExpression kDefaultColName("^Col\\d+$");
    if (colName.isEmpty() || kDefaultColName.match(colName).hasMatch())
      colName = QString("%1").arg((int)m_blocks.size() + 1, 2, 10, QChar('0'));
    b.shotNumber = colName;

    // Transition length derived from the XD-out note column in this shot's
    // sub-scene — the physical, persisted source of truth (survives reload).
    b.transitionFrames = xdNoteHalfCount(cl->getXsheet(), kXDOutName) * 2;
    b.headOffset       = ZtoryShotOps::xdInHeadOffset(cl->getXsheet());

    // Thumbnail: render the composed sub-xsheet frame (all layers) at a small
    // fixed size.  Cached by the sub-scene level (shotThumbKey), which survives
    // reorders and duration changes — so trimming a shot reuses the renders instead of
    // rebuilding an offline GL context per shot.
    const QString thumbKey = ZtoryShotOps::shotThumbKey(cl);
    b.thumbKey             = thumbKey;
    if (!thumbKey.isEmpty() && m_thumbCache.contains(thumbKey)) {
      b.thumbnail = m_thumbCache.value(thumbKey);
    } else if (cl) {
      TXsheet *subXsh = cl->getXsheet();
      if (subXsh) {
        // Render at the SUB-xsheet camera aspect (height fixed at 90): cameras
        // are per-xsheet and renderFrame fits the rendered xsheet's camera into
        // the raster — sizing on the main camera would bake gray letterbox
        // bands into the thumb whenever main/sub cameras diverge (reloaded
        // scenes, sync arriving after this render). The draw code derives
        // thumbW from the pixmap's own aspect.
        double camAsp = ZtoryShotOps::xsheetCameraAspect(subXsh);
        int thH = 90, thW = qMax(1, qRound(thH * camAsp));
        QPixmap px = IconGenerator::renderXsheetFrame(
            subXsh, 0, TDimension(thW, thH));
        if (!px.isNull()) {
          m_thumbCache.insert(thumbKey, px);
          b.thumbnail = px;
        }
      }
    }
    m_blocks.push_back(b);
  }
  // Ordina per startFrameInMain per garantire ordine corretto nel ripple
  std::sort(m_blocks.begin(), m_blocks.end(),
    [](const ShotBlock &a, const ShotBlock &b) {
      return a.startFrameInMain < b.startFrameInMain;
    });

  // Calcola larghezza totale dai SOLI blocchi video (come ZtoryAnimaticPanel::
  // updateTrackWidths): NON usare l'estensione audio qui. Dopo un razor un
  // ColumnLevel audio con endOffset=0 fa restituire a getVisibleEndFrame la
  // durata del FILE raw (anche minuti/ore) -> minWidth abnorme -> la track
  // glitcha/sparisce per un refresh, poi updateTrackWidths la rimette a posto.
  int totalFrames = 0;
  for (auto &b : m_blocks)
    totalFrames = qMax(totalFrames, b.startFrameInMain + (b.f1 - b.f0 + 1));
  if (totalFrames <= 0) totalFrames = 1;
  setMinimumWidth(kLabelW + (int)(totalFrames * m_ppf) + 100);
  update();
}

void ZtoryAnimaticTrack::paintEvent(QPaintEvent *e) {
  QPainter p(this);

  p.fillRect(rect(), ZtoryTheme::g(30));

  // Label column — aligned with audio track label and ruler
  p.fillRect(0, 0, kLabelW, height(), ZtoryTheme::g(40));
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  QString sceneName = scene
      ? QString::fromStdWString(scene->getSceneName())
      : tr("Animatic");
  // Track name (left of lock button)
  p.setPen(ZtoryTheme::g(210));
  p.setFont(QFont("Arial", 9));
  p.drawText(4, 0, kLabelW - 30, height(),
             Qt::AlignVCenter | Qt::AlignLeft, sceneName);

  // Painted lock button (right of label area) — padlock open/closed.
  {
    const int bw = 22, bh = 20;
    QRect r(kLabelW - bw - 4, (height() - bh) / 2, bw, bh);
    p.fillRect(r, m_locked ? QColor(220, 140, 50) : ZtoryTheme::g(45));
    p.setPen(m_locked ? ZtoryTheme::g(255) : QColor(220, 140, 50));
    p.drawRect(r.adjusted(0, 0, -1, -1));
    QPixmap pm =
        createQIcon(m_locked ? "ztoryc_lock_on" : "ztoryc_lock").pixmap(14, 14);
    p.drawPixmap(r.x() + (r.width() - 14) / 2, r.y() + (r.height() - 14) / 2, pm);
  }

  p.setPen(ZtoryTheme::g(60));
  p.drawLine(kLabelW, 0, kLabelW, height());

  // Active shot column: when the user is editing a shot (sub-scene open), the
  // first ancestor node's column is the active shot's column in the main
  // xsheet. -1 when at the animatic top level (no shot being edited).
  int activeShotCol = -1;
  if (scene) {
    ChildStack *cs = scene->getChildStack();
    if (cs && cs->getAncestorCount() > 0) {
      AncestorNode *node = cs->getAncestorInfo(0);
      if (node) activeShotCol = node->m_col;
    }
  }

  for (auto &b : m_blocks) {
    int duration = b.f1 - b.f0 + 1;
    int x = kLabelW + (int)(b.startFrameInMain * m_ppf);
    int w = (int)(duration * m_ppf);
    int h = height() - 4;
    // Out of the repainted part: nothing of this block to draw.
    if (x - 4 > e->rect().right() || x + w + 4 < e->rect().left()) continue;
    bool selected = m_selectedCols.count(b.col) > 0;
    bool active   = (b.col == activeShotCol);

    // Sfondo shot
    QColor bg = selected ? QColor(80, 110, 160) : QColor(60, 90, 130);
    p.fillRect(x + 1, 2, w - 2, h, bg);
    p.setPen(selected ? ZtoryTheme::selection() : QColor(100, 140, 200));
    p.drawRect(x + 1, 2, w - 2, h);
    // Active shot (being edited): the inside-shot yellow, as the xsheet's
    // «Animatic / sh020». The timeline can be browsed anywhere while the
    // viewer shows this shot only, so the clip says which segment you are
    // working on (Franco, 2026-10-18). A solid band on top tells it from the
    // orange selection border. Drawn on top of the selection.
    if (active) {
      const QColor yellow(ZtoryMainGate::kInsideShotColor);
      p.setOpacity(0.22);
      p.fillRect(x + 1, 2, w - 2, h, yellow);
      p.setOpacity(1.0);
      p.setPen(QPen(yellow, 3));
      p.drawRect(x + 2, 3, w - 4, h - 2);
      p.fillRect(x + 1, 2, w - 2, 5, yellow);
    }

    // One section per panel: its picture where there is room for one, and
    // (below, over the selection) a line where it starts.
    const std::vector<PanelSpan> spans = panelSpans(b);
    auto frameX = [&](int frame) {  // as the block's own edges
      return kLabelW + (int)((b.startFrameInMain + frame) * m_ppf);
    };
    // Zoomed out, no panel has room for a picture: the shot keeps its own.
    bool roomForPanels = false;
    for (const PanelSpan &s : spans)
      roomForPanels = roomForPanels || frameX(s.end) - frameX(s.start) > 40;
    const int pictures = roomForPanels ? (int)spans.size() : 1;
    const int nameEnd  = roomForPanels ? frameX(spans[0].end) : x + w;
    int thumbW = 0;
    for (int k = 0; k < pictures; k++) {
      const int sx = frameX(spans[k].start);
      const int sw = roomForPanels ? frameX(spans[k].end) - sx : w;
      if (sw <= 40 || sx > e->rect().right() || sx + sw < e->rect().left())
        continue;
      const QPixmap px = k == 0 ? b.thumbnail : panelThumb(b, spans[k].subRow);
      if (px.isNull()) continue;
      const double aspect = px.width() / (double)qMax(px.height(), 1);
      int tH = h - 4, tW = (int)(tH * aspect), tY = 4;
      if (tW > sw - 6) {
        // Narrow section: shrink uniformly (recompute height from the clamped
        // width) instead of squeezing only the width — a stretched drawPixmap
        // deforms the preview.
        tW = sw - 6;
        tH = qMax(1, (int)(tW / qMax(aspect, 1e-6)));
        tY = 4 + (h - 4 - tH) / 2;
      }
      p.setOpacity(0.85);
      p.drawPixmap(sx + 2, tY, tW, tH, px);
      p.setOpacity(1.0);
      if (k == 0) thumbW = tW;
    }

    // Selection AFTER the thumbnail: drawn before it, the 2px border was
    // covered on three sides and the selection barely showed (Franco,
    // 2026-10-19). A blue wash over the picture plus a 3px frame.
    if (selected) {
      QColor wash = ZtoryTheme::selection();
      wash.setAlpha(70);
      p.fillRect(x + 1, 2, w - 2, h, wash);
      p.setPen(QPen(ZtoryTheme::selection(), 3));
      p.drawRect(x + 2, 3, w - 4, h - 2);
    }

    // Panel changes. Left out where they would be a solid comb of lines.
    p.setPen(QColor(255, 255, 255, 170));
    for (int k = 1; k < (int)spans.size(); k++) {
      const int sx = frameX(spans[k].start);
      if (sx - frameX(spans[k - 1].start) >= 4) p.drawLine(sx, 3, sx, h + 1);
    }
    // A panel too short for its two lines, between longer ones, looked gone
    // (Franco, 2026-12-24): a solid mark in its place, at any zoom. Not where
    // short panels follow one another: that is the comb left out above.
    auto isShort = [&](int k) {
      return frameX(spans[k].end) - frameX(spans[k].start) < 4;
    };
    for (int k = 0; k < (int)spans.size() && spans.size() > 1;) {
      int last = k;
      while (last < (int)spans.size() && isShort(last)) last++;
      if (last > k && last - k <= 3 && last - k < (int)spans.size()) {
        const int from = qMin(frameX(spans[k].start), x + w - 8);
        const int upTo = frameX(spans[last - 1].end);
        p.fillRect(qMax(from, x + 1), 3, qMax(3, upTo - from), h - 1,
                   QColor(255, 255, 255, 230));
      }
      k = last + 1;
    }

    // Numero shot — to the right of the thumbnail when it fits whole;
    // otherwise whole over the thumbnail, top-left on a dark box. Squeezed
    // beside the picture it was cut to «sh0» (UI audit, 2026-10-19): the
    // name wins over the thumbnail.
    p.setPen(ZtoryTheme::g(255));
    const int nameW = p.fontMetrics().horizontalAdvance(b.shotNumber);
    int textX = x + 4 + (thumbW > 0 ? thumbW + 2 : 0);
    // In the first panel's section: beyond it there is the next picture.
    int textW = nameEnd - x - 8 - (thumbW > 0 ? thumbW + 2 : 0);
    if (textW >= nameW)
      p.drawText(textX, 2, textW, h, Qt::AlignVCenter | Qt::AlignLeft, b.shotNumber);
    else {
      const int boxH = p.fontMetrics().height() + 2;
      const int boxW = qMin(nameW + 6, w - 4);
      p.fillRect(x + 2, 4, boxW, boxH, QColor(0, 0, 0, 150));
      p.drawText(x + 5, 4, boxW - 4, boxH, Qt::AlignVCenter | Qt::AlignLeft,
                 b.shotNumber);
    }

    // Cross-dissolve transition indicator: overlapping triangles on the right edge
    if (b.transitionFrames > 0) {
      int transW = qMax(4, (int)(b.transitionFrames * m_ppf / 2)); // T/2 belongs to this block
      // Trapezoid fill (alpha blend) on the tail of block A
      QColor transColor(255, 160, 60, 160);
      QPolygon tri;
      tri << QPoint(x + w - transW, 2)
          << QPoint(x + w, 2)
          << QPoint(x + w, h + 2);
      p.save();
      p.setRenderHint(QPainter::Antialiasing, true);
      QPainterPath path;
      path.addPolygon(tri);
      p.fillPath(path, transColor);
      // Right-edge tick marking the transition boundary
      p.setPen(QPen(QColor(255, 160, 60), 2));
      p.drawLine(x + w - transW, 2, x + w - transW, h + 2);
      // Frame count label above the triangle
      if (transW > 18) {
        p.setPen(QColor(255, 220, 100));
        p.setFont(QFont("Arial", 7));
        p.drawText(x + w - transW + 2, 2, transW - 2, 12,
                   Qt::AlignLeft | Qt::AlignVCenter,
                   QString("%1f").arg(b.transitionFrames));
      }
      p.restore();
    }

    // Handle resize (bordo destro) — drawn on top of transition indicator
    p.fillRect(x + w - 4, 2, 4, h, QColor(180, 180, 80));
  }

  // Draw incoming-side (head) triangles for blocks that have an outgoing transition on the previous block
  for (int bi = 1; bi < (int)m_blocks.size(); bi++) {
    auto &prev = m_blocks[bi - 1];
    if (prev.transitionFrames <= 0) continue;
    auto &cur = m_blocks[bi];
    int x  = kLabelW + (int)(cur.startFrameInMain * m_ppf);
    int h  = height() - 4;
    int transW = qMax(4, (int)(prev.transitionFrames * m_ppf / 2));
    QColor transColor(255, 160, 60, 120);
    QPolygon tri;
    tri << QPoint(x, 2)
        << QPoint(x + transW, 2)
        << QPoint(x, h + 2);
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    QPainterPath path;
    path.addPolygon(tri);
    p.fillPath(path, transColor);
    p.restore();
  }

  // Open shot: the other clips darkened, this one lightened (its yellow
  // border is drawn with the clip above).
  {
    int sx0, sx1;
    if (ztoryDimOutsideShot(p, kLabelW, width(), 0, height(), m_ppf, &sx0,
                            &sx1))
      p.fillRect(sx0, 2, sx1 - sx0, height() - 4, QColor(255, 255, 255, 30));
  }

  // Playhead — centered on frame like the ruler
  int px = kLabelW + (int)(m_currentFrame * m_ppf) + (int)(m_ppf / 2);
  p.setPen(ZtoryTheme::playhead());
  p.drawLine(px, 0, px, height());

  // Razor hover preview — bright vertical line snapped to the frame boundary
  if (m_tool == RazorTool && m_razorHoverFrame >= 0) {
    int rx = kLabelW + (int)(m_razorHoverFrame * m_ppf);
    p.setPen(razorLinePen(m_razorOnPanel));
    p.drawLine(rx, 0, rx, height());
  }

  // ── Trim HUD ──────────────────────────────────────────────────────────────
  // While dragging, show the resulting timing right at the edge being moved,
  // so the shot can be timed by reading instead of by guessing.  m_blocks is
  // already updated live by mouseMoveEvent, so it is the source of truth here.
  if (m_dragMode == RippleTrim || m_dragMode == Roll ||
      m_dragMode == TransitionTrim) {
    const int fps = ztorySceneFps();
    auto fmtDur = [fps](int frames) {
      return ztoryFormatDuration(frames, fps);
    };

    const ShotBlock *blockA = nullptr;
    const ShotBlock *blockB = nullptr;
    for (const auto &b : m_blocks) {
      if (b.col == m_dragColA) blockA = &b;
      if (b.col == m_dragColB) blockB = &b;
    }

    // A badge hangs off `frame`, on the given side of it.  A roll changes both
    // shots at once, so it gets one badge per side of the seam — each sitting
    // over the shot it describes.
    struct Badge { QString text; int frame; bool onLeft; };
    std::vector<Badge> badges;
    if (m_dragMode == RippleTrim && blockA) {
      int dur = blockA->f1 - blockA->f0 + 1;
      badges.push_back({fmtDur(dur), blockA->startFrameInMain + dur, true});
    } else if (m_dragMode == Roll && blockA && blockB) {
      int seam = blockB->startFrameInMain;
      badges.push_back({fmtDur(blockA->f1 - blockA->f0 + 1), seam, true});
      badges.push_back({fmtDur(blockB->f1 - blockB->f0 + 1), seam, false});
    } else if (m_dragMode == TransitionTrim && blockA) {
      badges.push_back({tr("dissolve %1f").arg(blockA->transitionFrames),
                        blockA->startFrameInMain +
                            (blockA->f1 - blockA->f0 + 1),
                        true});
    }

    if (!badges.empty()) {
      p.save();
      p.setFont(QFont("Arial", 14, QFont::Bold));
      QFontMetrics fm(p.font());
      p.setRenderHint(QPainter::Antialiasing, true);
      const int padX = 10, padY = 5, kGap = 14;
      for (const Badge &badge : badges) {
        int tw = fm.horizontalAdvance(badge.text) + padX * 2;
        int th = fm.height() + padY * 2;
        // Keep a gap from the edge so the badge never sits under the cursor,
        // and flip to the other side when that side has no room left.
        int edgeX = kLabelW + (int)(badge.frame * m_ppf);
        int bx;
        if (badge.onLeft) {
          bx = edgeX - kGap - tw;
          if (bx < kLabelW + 2) bx = edgeX + kGap;
        } else {
          bx = edgeX + kGap;
          if (bx + tw > width() - 2) bx = edgeX - kGap - tw;
        }
        bx = qBound(kLabelW + 2, bx, qMax(kLabelW + 2, width() - tw - 2));
        QRect box(bx, 4, tw, th);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(20, 20, 20, 225));
        p.drawRoundedRect(box, 3, 3);
        p.setPen(QPen(QColor(255, 190, 80), 1));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(box, 3, 3);
        p.setPen(QColor(255, 225, 160));
        p.drawText(box, Qt::AlignCenter, badge.text);
      }
      p.restore();
    }
  }

  // Bottom-edge resize grip — thin separator + a short centered handle hint.
  p.fillRect(0, height() - kZtoryResizeGrip, width(), kZtoryResizeGrip,
             ZtoryTheme::g(20));
  p.setPen(ZtoryTheme::g(110));
  p.drawLine(kLabelW / 2 - 12, height() - 3, kLabelW / 2 + 12, height() - 3);
}

// Type a shot's duration instead of dragging for it.  Goes through the very
// same signal as a trim, so undo, resequence and the Board↔Animatic sync all
// behave exactly as they do for a dragged edit.
void ZtoryAnimaticTrack::promptShotDuration(int col, int currentDuration,
                                            int startFrame) {
  const int fps = ztorySceneFps();
  // Two linked fields: the length, or the frame the shot ends ON (1-based and
  // inclusive, as the frame counter and the native Repeat read it). Reading the
  // destination off the cursor and typing it saves the subtraction.
  QDialog dlg(this);
  dlg.setWindowTitle(tr("Set Shot Duration"));
  auto *form = new QFormLayout(&dlg);
  form->addRow(new QLabel(tr("Current: %1 at %2 fps")
                              .arg(ztoryFormatDuration(currentDuration, fps))
                              .arg(fps)));
  auto *durBox = new QSpinBox(&dlg);
  durBox->setRange(1, 100000);
  durBox->setValue(currentDuration);
  auto *endBox = new QSpinBox(&dlg);
  // From frame 1, not from the shot start: a range starting at the shot start
  // silently turned a too-small number into "1 frame long" (Franco, 03/12).
  endBox->setRange(1, startFrame + 100000);
  endBox->setValue(startFrame + currentDuration);
  form->addRow(tr("Duration (frames):"), durBox);
  form->addRow(tr("Ends on frame:"), endBox);
  auto *readout = new QLabel(&dlg);
  form->addRow(readout);
  auto refresh = [&](int dur) {
    // The end also as the player's timecode (frame 820 at 25 fps = 00:32:20),
    // so either number read off the cursor can be checked against it.
    const int end = startFrame + dur, ts = end / fps;
    readout->setText(tr("Shot: frame %1 – %2 (ends at %3)   length %4")
                         .arg(startFrame + 1)
                         .arg(end)
                         .arg(QString("%1:%2:%3")
                                  .arg(ts / 60, 2, 10, QChar('0'))
                                  .arg(ts % 60, 2, 10, QChar('0'))
                                  .arg(end % fps, 2, 10, QChar('0')))
                         .arg(ztoryFormatDuration(dur, fps)));
  };
  connect(durBox, QOverload<int>::of(&QSpinBox::valueChanged), &dlg,
          [&](int dur) {
            QSignalBlocker block(endBox);
            endBox->setValue(startFrame + dur);
            refresh(dur);
          });
  connect(endBox, QOverload<int>::of(&QSpinBox::valueChanged), &dlg,
          [&](int end) {
            if (end <= startFrame) {  // before the shot: not a length
              readout->setText(tr("Frame %1 is before the start of the shot "
                                  "(frame %2)")
                                   .arg(end)
                                   .arg(startFrame + 1));
              return;
            }
            QSignalBlocker block(durBox);
            durBox->setValue(end - startFrame);
            refresh(end - startFrame);
          });
  refresh(currentDuration);
  auto *buttons =
      new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
  connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
  form->addRow(buttons);
  // The cursor starts on Duration, the field of the dialog as it always was:
  // starting on the end field, a duration typed out of habit became an end
  // frame (Franco, 03/12).
  durBox->setFocus();
  durBox->selectAll();
  if (dlg.exec() != QDialog::Accepted) return;
  if (endBox->value() <= startFrame) {
    QMessageBox::warning(this, tr("Set Shot Duration"),
                         tr("Frame %1 is before the start of the shot "
                            "(frame %2): nothing changed.")
                             .arg(endBox->value())
                             .arg(startFrame + 1));
    return;
  }
  const int newDuration = durBox->value();
  if (newDuration == currentDuration) return;
  // f0 is always 0 for animatic shots, so f1 = duration - 1 (same convention
  // RippleTrim uses when it commits).
  emit shotDurationChanged(col, newDuration - 1);
}

// Il menu di uno shot lo apre mousePressEvent. Il QContextMenuEvent che Qt
// manda subito dopo, se nessuno lo accetta, risale a ZtoryAnimaticPanel e apre
// anche Load Audio… / Add Audio Track: sopra un blocco lo si ferma qui.
void ZtoryAnimaticTrack::contextMenuEvent(QContextMenuEvent *e) {
  const int mx = e->pos().x() - kLabelW;
  for (auto &b : m_blocks) {
    const int x = (int)(b.startFrameInMain * m_ppf);
    const int w = (int)((b.f1 - b.f0 + 1) * m_ppf);
    if (mx >= x && mx < x + w) {
      e->accept();
      return;
    }
  }
  e->ignore();
}

void ZtoryAnimaticTrack::mousePressEvent(QMouseEvent *e) {
  setFocus(Qt::MouseFocusReason);  // guarantee focus for keyboard shortcuts
  // Bottom-edge resize grip — takes priority over every other interaction.
  if (e->button() == Qt::LeftButton && e->y() >= height() - kZtoryResizeGrip) {
    m_dragMode = Resize;
    setCursor(Qt::SizeVerCursor);
    return;
  }
  int mx = e->x() - kLabelW;
  // Ztoryc: a locked (approved) storyboard's clips are not moved, trimmed or
  // cut. Silently: a popup at every click made the track unusable; the label
  // (track lock, mute) and the grip above still work.
  if (mx >= 0 && e->button() == Qt::LeftButton &&
      ZtoryStoryboardLock::refuse(true))
    return;
  // Lock button hit-test in label area
  if (mx < 0) {
    if (e->button() == Qt::LeftButton) {
      const int bw = 22, bh = 20;
      QRect lockRect(kLabelW - bw - 4, (height() - bh) / 2, bw, bh);
      if (lockRect.contains(e->pos()))
        setLocked(!m_locked);
    }
    return;
  }
  // Avviso (decisione di Franco, 2026-12-03): il tasto destro su uno shot con
  // la traccia bloccata non faceva nulla, e l'evento scivolava al pannello che
  // mostrava Load Audio… — sembrava che il menu degli shot fosse sparito. Un
  // menu, non una finestra: non blocca e offre la via d'uscita.
  if (m_locked && e->button() == Qt::RightButton) {
    for (auto &b : m_blocks) {
      const int x = (int)(b.startFrameInMain * m_ppf);
      const int w = (int)((b.f1 - b.f0 + 1) * m_ppf);
      if (mx < x || mx >= x + w) continue;
      QMenu menu(this);
      QAction *info = menu.addAction(tr("The shot track is locked"));
      info->setEnabled(false);
      QAction *unlockAct = menu.addAction(tr("Unlock Shot Track"));
      if (menu.exec(e->globalPos()) == unlockAct) setLocked(false);
      e->accept();
      return;
    }
  }
  if (m_locked) return; // track is locked — block all editing

  // Razor tool: split shot at click position
  if (m_tool == RazorTool && e->button() == Qt::LeftButton) {
    int col         = -1;
    const int frame = razorFrameAt(mx, &col);  // same frame as the hover line
    if (frame >= 0) emit razorRequested(col, frame);
    return;
  }

  // Tasto destro — context menu
  if (e->button() == Qt::RightButton) {
    for (auto &b : m_blocks) {
      int duration = b.f1 - b.f0 + 1;
      int x = (int)(b.startFrameInMain * m_ppf);
      int w = (int)(duration * m_ppf);
      if (mx >= x && mx < x + w) {
        QMenu menu(this);
        QAction *durationAct = menu.addAction(tr("Set Duration…"));
        // The cut lands ON the playhead (the next shot starts on that frame),
        // exactly where a magnet-snapped trim of the right edge puts it.
        const int toPlayhead = m_currentFrame - b.startFrameInMain;
        QAction *playheadAct = menu.addAction(tr("Ripple End to Playhead"));
        playheadAct->setEnabled(toPlayhead >= 1 && toPlayhead != duration);
        menu.addSeparator();
        QAction *matchAct   = menu.addAction(tr("Match Shot to Its Content"));
        QAction *fitAct = menu.addAction(tr("Fit Last Panel to Out Mark"));
        QAction *mergeAct   = menu.addAction(tr("Merge with Next Shot"));
        QAction *chosen = menu.exec(e->globalPos());
        if (chosen == durationAct)
          promptShotDuration(b.col, duration, b.startFrameInMain);
        else if (chosen == playheadAct)
          emit shotDurationChanged(b.col, toPlayhead - 1);  // f1 = duration - 1
        else if (chosen == matchAct)
          emit matchSubsceneDuration(b.col);
        else if (chosen == fitAct)
          emit fitLastPanelRequested(b.col);
        else if (chosen == mergeAct)
          emit mergeWithNextRequested(b.col);
        return;
      }
    }
    return;
  }

  // ── A panel edge inside a shot: the same two modes as the shots ─────────
  // (Franco, 2026-12-19): the normal tool ripples (the panel changes length,
  // the next ones and the shot follow), the Trim tool rolls (only the cut
  // between the two panels moves).
  int edgeBlock = -1, edgeSpan = -1;
  if (e->button() == Qt::LeftButton && !(e->modifiers() & Qt::AltModifier) &&
      (m_tool == SelectTool || m_tool == TrimTool) &&
      panelEdgeAt(mx, &edgeBlock, &edgeSpan)) {
    refreshFromScene();  // fresh lengths before the drag starts
    if (panelEdgeAt(mx, &edgeBlock, &edgeSpan)) {
      const ShotBlock &b = m_blocks[edgeBlock];
      const std::vector<PanelSpan> spans = panelSpans(b);
      const ZtoryModel *model = ZtoryModel::instance();
      const int si            = model->shotIndexForCol(b.col);
      m_dragPanel             = -1;
      for (int p = 0; si >= 0 && p < (int)model->shot(si).panels.size(); p++)
        if (model->shot(si).panels[p].startFrame == spans[edgeSpan].subRow)
          m_dragPanel = p - 1;  // the panel BEFORE the edge
      if (m_dragPanel >= 0) {
        m_dragMode       = m_tool == TrimTool ? PanelRoll : PanelRipple;
        m_dragStartX     = mx;
        m_dragColA       = b.col;
        m_dragSpan       = edgeSpan;
        m_dragPanelDelta = 0;
        m_dragPanelDur   = spans[edgeSpan - 1].end - spans[edgeSpan - 1].start;
        m_dragNextDur    = spans[edgeSpan].end - spans[edgeSpan].start;
        m_dragCutFrame   = b.startFrameInMain + spans[edgeSpan].start;
        m_dragPanelMin   = ZtoryPanelExclude::minPanelFrames(
            b.col, spans[edgeSpan - 1].subRow, m_dragMode == PanelRipple);
        m_dragNextMin = ZtoryPanelExclude::minPanelFrames(
            b.col, spans[edgeSpan].subRow, false);
        m_origStarts.clear();
        m_origDurations.clear();
        for (auto &sb : m_blocks) {
          m_origStarts[sb.col]    = sb.startFrameInMain;
          m_origDurations[sb.col] = sb.f1 - sb.f0 + 1;
        }
        setCursor(m_dragMode == PanelRoll ? Qt::SplitHCursor : Qt::SizeHorCursor);
        return;
      }
    }
  }

  for (int bi = 0; bi < (int)m_blocks.size(); bi++) {
    auto &b = m_blocks[bi];
    int duration = b.f1 - b.f0 + 1;
    int x = (int)(b.startFrameInMain * m_ppf);
    int w = (int)(duration * m_ppf);

    // ── TrimTool: Roll on seam, RippleTrim on last edge ──────────────────
    if (m_tool == TrimTool && e->button() == Qt::LeftButton) {
      if (mx >= x + w - 6 && mx <= x + w + 6) {
        bool hasNext = (bi + 1 < (int)m_blocks.size());
        if (hasNext) {
          // Roll: seam between b and the next block
          auto &nb = m_blocks[bi + 1];
          int nextDur = nb.f1 - nb.f0 + 1;
          m_dragMode       = Roll;
          m_dragStartX     = mx;
          m_dragColA       = b.col;
          m_dragColB       = nb.col;
          m_dragOrigDurA   = duration;
          m_dragOrigDurB   = nextDur;
          m_dragOrigStartB = nb.startFrameInMain;
          setCursor(Qt::SplitHCursor);
        } else {
          // RippleTrim: last shot — same as SelectTool drag
          m_dragMode  = RippleTrim;
          m_dragColA  = b.col;
          m_dragStartX = mx;
          m_dragOrigDurA = duration;
          refreshFromScene();
          m_origStarts.clear();
          m_origDurations.clear();
          for (auto &sb : m_blocks) {
            m_origStarts[sb.col] = sb.startFrameInMain;
            m_origDurations[sb.col] = sb.f1 - sb.f0 + 1;
          }
          setCursor(Qt::SizeHorCursor);
        }
        return;
      }
    }

    // ── SelectTool: Alt+drag on seam → TransitionTrim ────────────────────
    if (m_tool == SelectTool && e->button() == Qt::LeftButton &&
        (e->modifiers() & Qt::AltModifier)) {
      bool hasNext = (bi + 1 < (int)m_blocks.size());
      if (hasNext && mx >= x + w - 12 && mx <= x + w + 6) {
        m_dragMode           = TransitionTrim;
        m_dragStartX         = mx;
        m_dragColA           = b.col;
        m_dragColB           = m_blocks[bi + 1].col;
        m_dragOrigTransition = b.transitionFrames;
        setCursor(Qt::SplitHCursor);
        return;
      }
    }

    // ── SelectTool: resize (RippleTrim) on right edge ────────────────────
    if (m_tool == SelectTool && e->button() == Qt::LeftButton) {
      if (mx >= x + w - 6 && mx <= x + w + 2) {
        m_dragMode   = RippleTrim;
        m_dragColA   = b.col;
        m_dragStartX = mx;
        m_dragOrigDurA = duration;
        // Refresh prima di salvare originals per avere dati aggiornati
        refreshFromScene();
        m_origStarts.clear();
        m_origDurations.clear();
        for (auto &sb : m_blocks) {
          m_origStarts[sb.col] = sb.startFrameInMain;
          m_origDurations[sb.col] = sb.f1 - sb.f0 + 1;
        }
        return;
      }
    }
    // Click su shot
    if (mx >= x && mx < x + w) {
      Qt::KeyboardModifiers mods = e->modifiers();
      if (mods & Qt::ShiftModifier && m_lastClickedCol >= 0) {
        // Selezione a range: seleziona tutti i blocchi tra m_lastClickedCol e b.col
        bool inRange = false;
        for (auto &sb : m_blocks) {
          if (sb.col == m_lastClickedCol || sb.col == b.col) {
            inRange = !inRange;
            m_selectedCols.insert(sb.col);
          } else if (inRange) {
            m_selectedCols.insert(sb.col);
          }
        }
        // Garantisce che anche il punto finale sia incluso
        m_selectedCols.insert(b.col);
      } else if (mods & Qt::ControlModifier) {
        // Toggle selezione
        if (m_selectedCols.count(b.col)) m_selectedCols.erase(b.col);
        else m_selectedCols.insert(b.col);
      } else {
        // Click semplice: seleziona solo questo
        m_selectedCols.clear();
        m_selectedCols.insert(b.col);
      }
      m_lastClickedCol = b.col;
      update();
      emit selectionChanged(m_selectedCols);
      emit shotClicked(b.col);
      return;
    }
  }
  // Click su area vuota: deseleziona tutto
  if (!(e->modifiers() & (Qt::ShiftModifier | Qt::ControlModifier))) {
    m_selectedCols.clear();
    m_lastClickedCol = -1;
    update();
    emit selectionChanged(m_selectedCols);
  }
}

void ZtoryAnimaticTrack::mouseMoveEvent(QMouseEvent *e) {
  int mx = e->x() - kLabelW;

  // ── Active resize drag ─────────────────────────────────────────────────
  // The track top stays put in the layout, so the cursor's local y maps
  // directly to the desired height (clamped inside setTrackHeight).
  if (m_dragMode == Resize) {
    setTrackHeight(e->y());
    return;
  }

  // ── Active drag update ─────────────────────────────────────────────────
  if (m_dragMode == RippleTrim) {
    int dx = mx - m_dragStartX;
    int delta = (int)(dx / m_ppf);
    int origDur = m_dragOrigDurA;
    int newDuration = qMax(origDur + delta, 1);
    // Snap the dragged (right) edge to a target (playhead / audio edge / boundary).
    if (m_snapEnabled && !m_snapFrames.isEmpty()) {
      int startA  = m_origStarts.value(m_dragColA, 0);
      int snapped = snapToTargets(startA + newDuration, m_ppf, m_snapFrames, true);
      newDuration = qMax(1, snapped - startA);
    }
    int newF1 = newDuration - 1;  // f0 is always 0 for RippleTrim

    // Aggiorna durata shot draggato e ricalcola posizioni successive
    int nextStart = -1;
    for (int i = 0; i < (int)m_blocks.size(); i++) {
      if (m_blocks[i].col == m_dragColA) {
        m_blocks[i].f1 = m_blocks[i].f0 + newF1;
        nextStart = m_origStarts[m_blocks[i].col] + newDuration;
      } else if (nextStart >= 0) {
        int origBlockDur = m_origDurations.value(m_blocks[i].col, m_blocks[i].f1 - m_blocks[i].f0 + 1);
        m_blocks[i].startFrameInMain = nextStart;
        nextStart += origBlockDur;
      }
    }
    update();
    return;
  }

  if (m_dragMode == PanelRipple || m_dragMode == PanelRoll) {
    int d = (int)std::lround((mx - m_dragStartX) / m_ppf);
    if (m_snapEnabled && !m_snapFrames.isEmpty())
      d = snapToTargets(m_dragCutFrame + d, m_ppf, m_snapFrames, true) -
          m_dragCutFrame;
    // Each panel stays a panel: see minPanelFrames.
    d = qMax(d, qMin(0, m_dragPanelMin - m_dragPanelDur));
    if (m_dragMode == PanelRoll)
      d = qMin(d, qMax(0, m_dragNextDur - m_dragNextMin));
    m_dragPanelDelta = d;
    if (m_dragMode == PanelRipple) {  // the shot and the next ones follow
      int nextStart = -1;
      for (ShotBlock &b : m_blocks) {
        const int dur = m_origDurations.value(b.col, b.f1 - b.f0 + 1);
        if (b.col == m_dragColA) {
          b.f1      = b.f0 + dur + d - 1;
          nextStart = m_origStarts.value(b.col) + dur + d;
        } else if (nextStart >= 0) {
          b.startFrameInMain = nextStart;
          nextStart += dur;
        }
      }
    }
    update();
    return;
  }

  if (m_dragMode == Roll) {
    int dx = mx - m_dragStartX;
    int delta = (int)(dx / m_ppf);
    // Snap the seam (boundary between colA and colB) to a target.
    if (m_snapEnabled && !m_snapFrames.isEmpty()) {
      int seam    = m_dragOrigStartB + delta;
      int snapped = snapToTargets(seam, m_ppf, m_snapFrames, true);
      delta = snapped - m_dragOrigStartB;
    }
    // Clamp: each side must keep at least 1 frame
    delta = qMax(delta, -(m_dragOrigDurA - 1));
    delta = qMin(delta,   m_dragOrigDurB - 1);
    int newDurA = m_dragOrigDurA + delta;
    int newDurB = m_dragOrigDurB - delta;

    for (auto &b : m_blocks) {
      if (b.col == m_dragColA) {
        b.f1 = b.f0 + newDurA - 1;
      } else if (b.col == m_dragColB) {
        b.startFrameInMain = m_dragOrigStartB + delta;
        b.f1 = b.f0 + newDurB - 1;
      }
    }
    update();
    return;
  }

  if (m_dragMode == TransitionTrim) {
    int dx = mx - m_dragStartX;
    int delta = (int)(dx / m_ppf) * 2; // drag 1 frame pixel → 2 total (T/2 each side)
    int newTrans = qMax(0, m_dragOrigTransition + delta);
    newTrans = (newTrans / 2) * 2; // keep even so T/2 is integer
    // Clamp to min duration of the two shots minus 1
    for (int bi = 0; bi < (int)m_blocks.size(); bi++) {
      if (m_blocks[bi].col == m_dragColA) {
        int maxA = m_blocks[bi].f1 - m_blocks[bi].f0; // durA - 1
        int maxB = (bi + 1 < (int)m_blocks.size()) ? (m_blocks[bi+1].f1 - m_blocks[bi+1].f0) : maxA;
        newTrans = qMin(newTrans, qMin(maxA, maxB));
        m_blocks[bi].transitionFrames = newTrans;
        break;
      }
    }
    update();
    return;
  }

  // ── Hover cursor (no active drag) ─────────────────────────────────────
  // Bottom-edge grip: show the vertical-resize cursor, override tool cursors.
  if (e->y() >= height() - kZtoryResizeGrip) {
    setCursor(Qt::SizeVerCursor);
    TApp::instance()->showZtoryHint(
        tr("Drag to resize the track height"));
    return;
  }
  if (m_tool == SelectTool) {
    // Modifier label matching the platform (Option on macOS, Alt elsewhere) so
    // the transition shortcut is discoverable in the hint bar.
    static const QString kMod =
#ifdef Q_OS_MAC
        QStringLiteral("⌥ Option");
#else
        QStringLiteral("Alt");
#endif
    bool nearSeam = false;
    if (e->modifiers() & Qt::AltModifier) {
      for (int bi = 0; bi + 1 < (int)m_blocks.size(); bi++) {
        int duration = m_blocks[bi].f1 - m_blocks[bi].f0 + 1;
        int bx1 = (int)((m_blocks[bi].startFrameInMain + duration) * m_ppf);
        if (mx >= bx1 - 12 && mx <= bx1 + 6) { nearSeam = true; break; }
      }
    }
    if (nearSeam) {
      setCursor(Qt::SplitHCursor);
      TApp::instance()->showZtoryHint(
          tr("Drag the seam to add or remove a cross-dissolve between the two "
             "shots"));
    } else {
      bool nearEdge     = false;
      bool edgeHasNext  = false;  // a following shot exists → a transition is possible
      for (int bi = 0; bi < (int)m_blocks.size(); bi++) {
        auto &b = m_blocks[bi];
        int duration = b.f1 - b.f0 + 1;
        int bx1 = (int)((b.startFrameInMain + duration) * m_ppf);
        if (mx >= bx1 - 6 && mx <= bx1 + 2) {
          nearEdge    = true;
          edgeHasNext = (bi + 1 < (int)m_blocks.size());
          break;
        }
      }
      int pb = -1, ps = -1;
      const bool nearPanel = !nearEdge && panelEdgeAt(mx, &pb, &ps);
      setCursor(nearEdge || nearPanel ? Qt::SizeHorCursor : Qt::ArrowCursor);
      if (nearPanel) {
        TApp::instance()->showZtoryHint(
            tr("Drag the panel edge: the panel changes length, the next panels "
               "and the shot follow  --  With the Trim tool only the cut moves"));
      } else if (nearEdge) {
        QString hint = tr("Drag the right edge to ripple-trim the shot");
        if (edgeHasNext)
          hint += tr("  --  hold %1 and drag to add a cross-dissolve").arg(kMod);
        TApp::instance()->showZtoryHint(hint);
      } else {
        // Over the shot you are inside the double-click takes you out
        // (ztorymodel.h).
        bool overOpenShot = false;
        for (auto &b : m_blocks) {
          const int bx0 = (int)(b.startFrameInMain * m_ppf);
          const int bx1 = (int)((b.startFrameInMain + b.f1 - b.f0 + 1) * m_ppf);
          if (mx >= bx0 && mx < bx1) {
            overOpenShot = ztoryIsInsideShot(b.col);
            break;
          }
        }
        TApp::instance()->showZtoryHint(
            overOpenShot
                ? tr("Double-click to return to the Animatic")
                : tr("Double-click to enter the shot and draw  --  "
                     "Timing and audio are edited here in the Animatic"));
      }
    }
  } else if (m_tool == TrimTool) {
    Qt::CursorShape cur = Qt::ArrowCursor;
    QString trimHint;
    for (int bi = 0; bi < (int)m_blocks.size(); bi++) {
      int duration = m_blocks[bi].f1 - m_blocks[bi].f0 + 1;
      int bx1 = (int)((m_blocks[bi].startFrameInMain + duration) * m_ppf);
      if (mx >= bx1 - 6 && mx <= bx1 + 6) {
        bool hasNext = (bi + 1 < (int)m_blocks.size());
        cur = hasNext ? Qt::SplitHCursor : Qt::SizeHorCursor;
        trimHint = hasNext
            ? tr("Roll edit: extend one side, shorten the other -- total duration unchanged")
            : tr("Ripple trim: resize the shot, the rest of the sequence shifts accordingly");
        break;
      }
    }
    int pb = -1, ps = -1;
    if (panelEdgeAt(mx, &pb, &ps)) {  // before the shots, as the click does
      cur      = Qt::SplitHCursor;
      trimHint = tr("Roll the cut between two panels: one gets longer, the "
                    "other shorter, the shot keeps its length");
    }
    setCursor(cur);
    if (!trimHint.isEmpty())
      TApp::instance()->showZtoryHint(trimHint);
    else
      TApp::instance()->clearZtoryHint();
  }

  // Razor hover: show where the cut would fall
  if (m_tool == RazorTool) {
    TApp::instance()->showZtoryHint(
        tr("Click to split the shot in two  --  With the magnet on, the cut snaps to panel changes"));
    const int hoverFrame = razorFrameAt(mx);
    const bool onPanel   = isPanelStart(hoverFrame);
    if (hoverFrame != m_razorHoverFrame || onPanel != m_razorOnPanel) {
      setRazorHoverFrame(hoverFrame, onPanel);
      emit razorHoverFrameChanged(hoverFrame, onPanel);
    }
  }
}

void ZtoryAnimaticTrack::leaveEvent(QEvent *) {
  unsetCursor();
  TApp::instance()->clearZtoryHint();
  if (m_tool == RazorTool && m_razorHoverFrame >= 0) {
    setRazorHoverFrame(-1);
    emit razorHoverFrameChanged(-1, false);
  }
}

void ZtoryAnimaticTrack::mouseReleaseEvent(QMouseEvent *) {
  DragMode finished = m_dragMode;
  m_dragMode = NoDrag;
  unsetCursor();

  if (finished == Resize) {
    emit trackHeightChanged(m_trackHeight);  // persist via the panel
    return;
  }

  if (finished == RippleTrim) {
    bool found = false;
    for (auto &b : m_blocks) {
      if (b.col == m_dragColA) {
        emit shotDurationChanged(m_dragColA, b.f1 - b.f0);  // newF1 relative to f0
        found = true;
      } else if (found) {
        emit shotMoved(b.col, b.startFrameInMain);
      }
    }
    m_dragColA = -1;
    return;
  }

  if (finished == PanelRipple || finished == PanelRoll) {
    const int d = m_dragPanelDelta;
    m_dragSpan  = -1;
    m_dragPanelDelta = 0;
    if (d == 0)
      refreshFromScene();
    else if (finished == PanelRipple)
      emit panelDurationChanged(m_dragColA, m_dragPanel, m_dragPanelDur + d);
    else
      emit panelCutRolled(m_dragColA, m_dragPanel, d);
    m_dragColA = -1;
    return;
  }

  if (finished == Roll) {
    int newDurA = -1, newDurB = -1;
    for (auto &b : m_blocks) {
      if (b.col == m_dragColA) newDurA = b.f1 - b.f0 + 1;
      if (b.col == m_dragColB) newDurB = b.f1 - b.f0 + 1;
    }
    if (newDurA > 0 && newDurB > 0 &&
        (newDurA != m_dragOrigDurA || newDurB != m_dragOrigDurB))
      emit rollEdit(m_dragColA, newDurA, m_dragColB, newDurB);
    m_dragColA = m_dragColB = -1;
    return;
  }

  if (finished == TransitionTrim) {
    int newTrans = m_dragOrigTransition;
    for (auto &b : m_blocks) {
      if (b.col == m_dragColA) { newTrans = b.transitionFrames; break; }
    }
    emit transitionChanged(m_dragColA, m_dragColB, newTrans);
    m_dragColA = m_dragColB = -1;
    return;
  }

}

void ZtoryAnimaticTrack::mouseDoubleClickEvent(QMouseEvent *e) {
  int mx = e->x() - kLabelW;
  if (mx < 0) return;
  for (auto &b : m_blocks) {
    int duration = b.f1 - b.f0 + 1;
    int x = (int)(b.startFrameInMain * m_ppf);
    int w = (int)(duration * m_ppf);
    if (mx >= x && mx < x + w) {
      emit shotDoubleClicked(b.col);
      return;
    }
  }
  // Double-click on empty space → return to main xsheet (close any open sub-scene)
  emit returnToMainRequested();
}

void ZtoryAnimaticTrack::wheelEvent(QWheelEvent *e) {
  if (e->modifiers() & Qt::ControlModifier) {
    // Ctrl+Scroll: zoom in/out, keeping the frame under the cursor fixed.
    int delta = e->angleDelta().y();
    double factor = (delta > 0) ? 1.15 : (1.0 / 1.15);
    double newPpf = qBound(kMinPpf, m_ppf * factor, kMaxPpf);
    emit zoomChanged(newPpf);
    e->accept();
  } else {
    e->ignore();  // plain scroll → horizontal pan via scroll area
  }
}

// ---- ZtoryStoryStrip ----

ZtoryStoryStrip::ZtoryStoryStrip(QWidget *parent) : QWidget(parent) {
  setFixedHeight(kThumbH + 8);
  setMinimumWidth(100);
  setStyleSheet("background:#1a1a1a;");
  // Keyed by sub-scene level name, so a resequence (trim, reorder) no longer
  // invalidates every render — each miss costs a fresh offline GL context.
  // Drawings only change from inside a shot: on the way back up, refresh the
  // render of the shot we were in, not all of them (see ZtoryAnimaticTrack).
  connect(TApp::instance()->getCurrentXsheet(), &TXsheetHandle::xsheetSwitched,
          this, [this]() {
            ToonzScene *sc = TApp::instance()->getCurrentScene()->getScene();
            if (!sc) return;
            ChildStack *cs = sc->getChildStack();
            if (cs->getAncestorCount() == 1) {
              m_openShotThumbKey = ZtoryShotOps::shotThumbKeyForXsheet(
                  cs->getTopXsheet(), cs->getXsheet());
            } else if (cs->getAncestorCount() == 0) {
              if (m_openShotThumbKey.isEmpty())
                m_thumbCache.clear();
              else
                m_thumbCache.remove(m_openShotThumbKey);
              m_openShotThumbKey.clear();
            }
          });
  // Level names repeat across scenes: never reuse the previous scene's renders.
  connect(TApp::instance()->getCurrentScene(), &TSceneHandle::sceneSwitched,
          this, [this]() { m_thumbCache.clear(); });
}

void ZtoryStoryStrip::refreshFromScene() {
  m_entries.clear();
  TApp *app = TApp::instance();
  ToonzScene *scene = app->getCurrentScene()->getScene();
  if (!scene) { update(); return; }
  TXsheet *xsh = scene->getChildStack()->getTopXsheet();
  if (!xsh) { update(); return; }

  // Invalidate cached thumbnails if the scene camera changed shape.
  double curAspect = ZtoryShotOps::cameraAspect(scene);
  if (qAbs(curAspect - m_thumbCacheAspect) > 1e-4) {
    m_thumbCache.clear();
    m_thumbCacheAspect = curAspect;
  }

  int numCols = xsh->getColumnCount();
  for (int col = 0; col < numCols; col++) {
    TXshColumn *column = xsh->getColumn(col);
    if (!column || column->isEmpty()) continue;
    int r0 = 0, r1 = 0;
    column->getRange(r0, r1);
    TXshChildLevel *cl = nullptr;
    for (int r = r0; r <= r1; r++) {
      TXshCell cell = xsh->getCell(r, col);
      if (!cell.isEmpty() && cell.m_level && cell.m_level->getChildLevel()) {
        cl = cell.m_level->getChildLevel();
        break;
      }
    }
    if (!cl) continue;
    ThumbEntry e;
    e.col = col;
    e.shotNumber = ZtoryModel::instance()->shotCount() > col
        ? QString::fromStdString("")  // will use column name below
        : QString("%1").arg(col + 1, 2, 10, QChar('0'));
    QString colName = QString::fromStdString(
        xsh->getStageObject(xsh->getColumnObjectId(col))->getName());
    if (!colName.isEmpty()) e.shotNumber = colName;
    // Render composed frame — cached by sub-scene level name, so trims and
    // reorders reuse the render instead of rebuilding an offline GL context.
    const QString thumbKey = ZtoryShotOps::shotThumbKey(cl);
    if (!thumbKey.isEmpty() && m_thumbCache.contains(thumbKey)) {
      e.thumb = m_thumbCache.value(thumbKey);
    } else {
      // Render at the scene camera aspect (height fixed at 90) so a non-16:9
      // camera isn't squished.
      double camAsp = ZtoryShotOps::cameraAspect(
          TApp::instance()->getCurrentScene()->getScene());
      int thH = 90, thW = qMax(1, qRound(thH * camAsp));
      QPixmap px = IconGenerator::renderXsheetFrame(
          cl->getXsheet(), 0, TDimension(thW, thH));
      if (!px.isNull()) {
        m_thumbCache.insert(thumbKey, px);
        e.thumb = px;
      }
    }
    m_entries.push_back(e);
  }
  update();
}

void ZtoryStoryStrip::setCurrentCol(int col) {
  m_currentCol = col;
  // Ensure the current shot is visible (auto-scroll)
  int idx = -1;
  for (int i = 0; i < (int)m_entries.size(); i++)
    if (m_entries[i].col == col) { idx = i; break; }
  if (idx >= 0) {
    int x = idx * (kThumbW + kSpacing);
    if (x < m_scrollOffset) m_scrollOffset = x;
    else if (x + kThumbW > m_scrollOffset + width()) m_scrollOffset = x + kThumbW - width();
    m_scrollOffset = qMax(0, m_scrollOffset);
  }
  update();
}

void ZtoryStoryStrip::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.fillRect(rect(), ZtoryTheme::g(25));

  int x = 4 - m_scrollOffset;
  for (auto &e : m_entries) {
    bool current = (e.col == m_currentCol);
    QRect r(x, 4, kThumbW, kThumbH);

    // Background
    p.fillRect(r, current ? QColor(70, 100, 150) : ZtoryTheme::g(45));

    // Thumbnail
    if (!e.thumb.isNull())
      p.drawPixmap(r, e.thumb.scaled(r.size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));

    // Border
    p.setPen(current ? ZtoryTheme::insideShot() : ZtoryTheme::g(80));
    p.drawRect(r);

    // Shot number overlay
    p.setPen(ZtoryTheme::g(255));
    p.setFont(QFont("Arial", 8, QFont::Bold));
    p.drawText(r.adjusted(2, 2, -2, -2), Qt::AlignBottom | Qt::AlignLeft, e.shotNumber);

    x += kThumbW + kSpacing;
  }
}

void ZtoryStoryStrip::mousePressEvent(QMouseEvent *e) {
  int mx = e->x();
  int x = 4 - m_scrollOffset;
  for (auto &entry : m_entries) {
    if (mx >= x && mx < x + kThumbW) {
      setCurrentCol(entry.col);
      emit shotClicked(entry.col);
      return;
    }
    x += kThumbW + kSpacing;
  }
}

void ZtoryStoryStrip::wheelEvent(QWheelEvent *e) {
  m_scrollOffset -= e->angleDelta().y() / 2;
  int maxOffset = qMax(0, (int)m_entries.size() * (kThumbW + kSpacing) - width());
  m_scrollOffset = qBound(0, m_scrollOffset, maxOffset);
  update();
  e->accept();
}

// ---- ZtoryAnimaticViewer (standalone) ----

ZtoryAnimaticViewer::~ZtoryAnimaticViewer() {
  if (ZtoryAnimaticController::instance()->viewer() == this)
    ZtoryAnimaticController::instance()->setViewer(nullptr);
  // Stop FlipConsole's internal play timer/thread before Qt destroys child
  // widgets. QThread::~QThread calls abort() if the thread is still running,
  // which crashes the app on room switch or panel close while playing.
  stopAudio();
  if (m_flipConsole && ZtoryAnimaticController::instance()->frameHandle()->isPlaying())
    m_flipConsole->pressButton(FlipConsole::ePause);
}

ZtoryAnimaticViewer::ZtoryAnimaticViewer(QWidget *parent)
    : BaseViewerPanel(parent) {
  m_sceneViewer->setAlwaysMainXsheet(true);
  m_sceneViewer->setReferenceMode(SceneViewer::CAMERA_REFERENCE);
  // Block Animate-tool editing in the animatic preview (see eventFilter).
  m_sceneViewer->installEventFilter(this);

  // --- Dedicated frame handle from the animatic controller ---
  auto *ctrl = ZtoryAnimaticController::instance();
  ctrl->setViewer(this);  // allow panel to call restartAudioIfPlaying()
  // Override FlipConsole so playback uses the animatic frame, not the global
  m_flipConsole->setFrameHandle(ctrl->frameHandle());
  // Override SceneViewer so rendering reads the animatic frame
  m_sceneViewer->setCustomFrameHandle(ctrl->frameHandle());
  // Disconnect playback from global frame handle, connect to ours
  disconnect(m_flipConsole, SIGNAL(playStateChanged(bool)),
             TApp::instance()->getCurrentFrame(), SLOT(setPlaying(bool)));
  connect(m_flipConsole, SIGNAL(playStateChanged(bool)),
          ctrl->frameHandle(), SLOT(setPlaying(bool)));

  // Hide the Set Key (keyframe navigator) on the console by default: the animatic
  // is a timing/preview surface, and Set Key here drops a keyframe on the shot's
  // first frame in the sub-scene — meaningless and surprising. Still re-enablable
  // from the console's customize (☰) menu. setCustomizemask is instance-local and
  // not persisted, so the normal Scene Viewer console is unaffected.
  m_flipConsole->setCustomizemask(m_flipConsole->getCustomizeMask() &
                                  ~eShowCustom);

  // Don't let this viewer become the global active viewer
  disconnect(TApp::instance(), SIGNAL(activeViewerChanged()),
             this, SLOT(onActiveViewerChanged()));

  // Repaint when the animatic frame changes
  connect(ctrl->frameHandle(), &TFrameHandle::frameSwitched, this, [this]() {
    if (m_sceneViewer) m_sceneViewer->update();
  });

  // Set up layout: scene viewer + flip console (like SceneViewerPanel)
  m_mainLayout->insertWidget(0, m_fsWidget, 1);
  setLayout(m_mainLayout);
  m_visiblePartsFlag = VPPARTS_ALL;
}

// ---- initializeAnimaticTitleBar ----
// Creates a focused set of title-bar buttons for the animatic viewer:
//   • Camera Stand View  (NORMAL_REFERENCE)
//   • Camera View        (CAMERA_REFERENCE) — default
//   • Preview            (full render preview toggle)
// We deliberately skip 3D view, symmetry, perspective, safe area, grids,
// freeze, and sub-camera preview — not meaningful for a timeline viewer.
// IMPORTANT: m_subcameraPreviewButton must be created even if not shown,
// because enableFullPreview() and onSceneSwitched() call setPressed() on it.
void ZtoryAnimaticViewer::initializeAnimaticTitleBar(TPanelTitleBar *titleBar) {
  // Hidden dummy widgets — base-class slots dereference these without null guards.
  m_symmetryButton = new TPanelTitleBarButton(this, getIconPath("pane_symmetry"));
  m_symmetryButton->hide();
  m_perspectiveButton =
      new TPanelTitleBarButton(this, getIconPath("pane_perspective"));
  m_perspectiveButton->hide();

  int x         = -156;
  int iconWidth = 20;

  // ---- Always-visible overlay toggles ----

  // Safe area
  auto *safeBtn =
      new TPanelTitleBarButtonForSafeArea(titleBar, getIconPath("pane_safe"));
  safeBtn->setToolTip(tr("Safe Area (Right Click to Select)"));
  titleBar->add(QPoint(x, 0), safeBtn);
  connect(safeBtn, SIGNAL(toggled(bool)),
          CommandManager::instance()->getAction(MI_SafeArea), SLOT(trigger()));
  connect(CommandManager::instance()->getAction(MI_SafeArea),
          SIGNAL(triggered(bool)), safeBtn, SLOT(setPressed(bool)));
  safeBtn->setPressed(
      CommandManager::instance()->getAction(MI_SafeArea)->isChecked());

  // Field guide
  x += 1 + iconWidth;
  auto *gridBtn = new TPanelTitleBarButton(titleBar, getIconPath("pane_grid"));
  gridBtn->setToolTip(tr("Field Guide"));
  titleBar->add(QPoint(x, 0), gridBtn);
  connect(gridBtn, SIGNAL(toggled(bool)),
          CommandManager::instance()->getAction(MI_FieldGuide), SLOT(trigger()));
  connect(CommandManager::instance()->getAction(MI_FieldGuide),
          SIGNAL(triggered(bool)), gridBtn, SLOT(setPressed(bool)));
  gridBtn->setPressed(
      CommandManager::instance()->getAction(MI_FieldGuide)->isChecked());

  // ---- View mode button set: Camera Stand View + Camera View ----
  TPanelTitleBarButtonSet *viewModeButtonSet = new TPanelTitleBarButtonSet();
  m_referenceModeBs                         = viewModeButtonSet;

  // 10px gap before the camera view group
  x = -105;
  TPanelTitleBarButton *button =
      new TPanelTitleBarButton(titleBar, getIconPath("pane_table"));
  button->setToolTip(tr("Camera Stand View"));
  titleBar->add(QPoint(x, 0), button);
  button->setButtonSet(viewModeButtonSet, SceneViewer::NORMAL_REFERENCE);

  x += 1 + iconWidth;
  button = new TPanelTitleBarButton(titleBar, getIconPath("pane_cam"));
  button->setToolTip(tr("Camera View"));
  titleBar->add(QPoint(x, 0), button);
  button->setButtonSet(viewModeButtonSet, SceneViewer::CAMERA_REFERENCE);
  button->setPressed(true);

  connect(viewModeButtonSet, SIGNAL(selected(int)), m_sceneViewer,
          SLOT(setReferenceMode(int)));

  // Preview button
  x += 10 + iconWidth;
  m_previewButton = new TPanelTitleBarButtonForPreview(
      titleBar, getIconPath("pane_preview"));
  titleBar->add(QPoint(x, 0), m_previewButton);
  m_previewButton->setToolTip(tr("Preview"));
  connect(m_previewButton, SIGNAL(toggled(bool)), this,
          SLOT(enableFullPreview(bool)));

  // Sub-camera preview: hidden, kept non-null for base-class safety.
  m_subcameraPreviewButton = new TPanelTitleBarButtonForPreview(
      this, getIconPath("pane_subpreview"));
  m_subcameraPreviewButton->hide();
}

// ---- onDrawFrame override ----
// Called by FlipConsole's internal play timer once per frame.
// The base implementation writes the frame to TApp::getCurrentFrame() (global).
// When a sub-scene is open, that means the sub-scene's frame advances during
// animatic play — wrong behaviour.  We redirect to the dedicated controller
// handle so the animatic stays isolated from the native timeline state.
void ZtoryAnimaticViewer::onDrawFrame(
    int frame, const ImagePainter::VisualSettings &settings,
    QElapsedTimer * /*timer*/, qint64 /*targetInstant*/) {
  m_sceneViewer->setVisual(settings);
  auto *ctrl = ZtoryAnimaticController::instance();

  // When render preview is active, trigger rendering for this frame —
  // the base onDrawFrame does this but we override it entirely.
  // drawPreview() already calls getRaster() from paintGL(), but only
  // after setVisual(); calling it here as well ensures the frame is
  // scheduled even on the very first tick (before paintGL runs).
  if (m_sceneViewer->isPreviewEnabled()) {
    Previewer *pr = Previewer::instance(
        m_sceneViewer->getPreviewMode() == SceneViewer::SUBCAMERA_PREVIEW);
    pr->getRaster(frame - 1, settings.m_recomputeIfNeeded);
  }

  // Handle deferred audio restart (from mute/solo changes during playback).
  // onDrawFrame is called by a Qt timer — between CoreAudio XPC callbacks —
  // making it the safe place to call stopScrub()/play().
  if (m_pendingAudioRestart) {
    m_pendingAudioRestart = false;
    restartAudioIfPlaying();
    // restartAudioIfPlaying() resets m_playStartFrame/m_first so the audio
    // master clock will re-sync on the next iteration — no extra work needed.
  }

  if (!settings.m_drawBlankFrame) {
    int targetFrame;

    if (m_continuousPlay && m_fps > 0) {
      // Detect loop-back: FlipConsole wrapped its internal counter from
      // mark-out back to mark-in.  When frame < m_prevFlipFrame the loop
      // fired — restart the audio stream from the new start position.
      if (m_prevFlipFrame > 0 && frame < m_prevFlipFrame) {
        TXsheet *mainXsh2 = ctrl->mainXsheet();
        if (mainXsh2) mainXsh2->stopScrub();
        ctrl->stopPerColumnAudio();
        m_continuousPlay = false;
        // Restart audio from FlipConsole's new start frame (0-based).
        int newStart = frame - 1;
        m_playStartFrame = newStart;
        m_lastMasterAudioUsecs = 0;  // fresh audio-clock for the new segment
        if (m_sound && m_hasSoundtrack && mainXsh2) {
          ToonzScene *sc3 = TApp::instance()->getCurrentScene()->getScene();
          double fps3 = sc3
              ? sc3->getProperties()->getOutputProperties()->getFrameRate()
              : 24.0;
          double spf3 = m_sound->getSampleRate() / fps3;
          TINT32 startSmp = (TINT32)(newStart * spf3);
          TINT32 totalSmp = (TINT32)m_sound->getSampleCount();
          int stopFr = animaticFrameCount(mainXsh2);
          // Use animatic's own play range — NOT XsheetGUI::getPlayRange which
          // can hold a stale mark-out from a previous native-xsheet session and
          // would cut audio short even after resequenceXsheet() updated the
          // total duration.
          {
            int ar0, ar1;
            ctrl->getAnimaticPlayRange(ar0, ar1);
            if (ar1 >= 0) stopFr = ar1 + 1;
          }
          TINT32 endSmp = std::min((TINT32)(stopFr * spf3), totalSmp - 1);
          if (startSmp <= endSmp) {
            ctrl->startPerColumnAudio(newStart);
            m_continuousPlay = true;
          }
        }
        targetFrame = newStart;
      } else {
        // Audio-master clock: use the first audio column's QAudioOutput
        // processedUSecs() as the authoritative time source.  We can't use
        // mainXsh->m_player anymore — when its volume is 0 (muted because
        // per-column players carry the audible audio), CoreAudio on macOS
        // doesn't advance processedUSecs reliably.  Any column player works
        // since they all start at the same time.
        TXsheet *mainXsh = ctrl->mainXsheet();
        qint64 audioUsecs = ctrl->getMasterAudioUsecs();
        // Mark-out: use the animatic's own play range (NOT XsheetGUI::getPlayRange
        // which can be stale from a sub-scene/previous session), falling back to
        // the animatic length.  Markers are cleared inside a sub-scene.
        int markOut = animaticFrameCount(mainXsh) - 1;
        {
          int ar0, ar1;
          ctrl->getAnimaticPlayRange(ar0, ar1);
          if (ar1 >= 0) markOut = ar1;
        }
        if (audioUsecs > 0 && audioUsecs != m_lastMasterAudioUsecs) {
          // Audio is still advancing → it is the authoritative A/V clock.
          targetFrame = m_playStartFrame + (int)(audioUsecs * m_fps / 1000000.0);
          targetFrame = std::max(0, std::min(targetFrame, markOut));
          m_lastMasterAudioUsecs = audioUsecs;
        } else {
          // The DAC has not started yet (usecs == 0) OR the audio has finished
          // (usecs frozen).  Drive the playhead from the FlipConsole wall-clock
          // so a video that is LONGER than the audio keeps playing to the
          // mark-out instead of freezing at the end of the audio.
          targetFrame = std::max(0, std::min(frame - 1, markOut));
        }
      }
    } else {
      // Not playing (scrubbing) — use FlipConsole frame directly.
      targetFrame = frame - 1;  // 1-based → 0-based
    }
    m_prevFlipFrame = frame;

    int oldFrame = ctrl->currentFrame();
    ctrl->setCurrentFrame(targetFrame);

    // Audio scrub when scrubbing (not during play) — mirrors native onDrawFrame.
    if (!ctrl->frameHandle()->isPlaying() && oldFrame != targetFrame) {
      TXsheet *xsh = ctrl->mainXsheet();
      if (xsh) {
        ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
        double fps = scene
            ? scene->getProperties()->getOutputProperties()->getFrameRate()
            : 24.0;
        ctrl->frameHandle()->scrubXsheet(targetFrame, targetFrame, xsh, fps);
      }
    }
  } else if (settings.m_blankColor != TPixel::Transparent) {
    if (m_sceneViewer) m_sceneViewer->update();
  }
}

// ---- updateAnimaticFrameRange ----
// Sets the FlipConsole play range from the MAIN xsheet total frame count.
// The base updateFrameRange() uses TApp::getCurrentFrame()->getMaxFrameIndex()
// which, when inside a sub-scene, returns the sub-scene's (shorter) frame
// count — causing play to stop too early.
void ZtoryAnimaticViewer::updateAnimaticFrameRange() {
  auto *ctrl       = ZtoryAnimaticController::instance();
  TXsheet *mainXsh = ctrl->mainXsheet();
  if (!mainXsh) return;

  // Effective animatic length = max(video timeline, placed audio).  Using the
  // audio extent too lets an audio-led montage play past the last video frame
  // (animaticFrameCount also skips the trailing SFH on video columns and never
  // uses mainXsh->getFrameCount(), which a razor cut can inflate to the raw
  // audio file length).
  int totalFrames = animaticFrameCount(mainXsh);
  if (totalFrames <= 0) totalFrames = 1;

  int currentFrame = ctrl->currentFrame();  // 0-based
  // Clamp: currentFrame can exceed totalFrames if audio was longer than video
  // during the last play session (onDrawFrame advances it via audio clock).
  currentFrame = qBound(0, currentFrame, totalFrames - 1);
  // FlipConsole expects 1-based from/to/current values.
  m_flipConsole->setFrameRange(1, totalFrames, 1, currentFrame + 1);
}

// ---- updateAnimaticFrameMarkers ----
// Sets the FlipConsole in/out markers from the MAIN xsheet play range.
// When inside a sub-scene, ToonzScene::getPreviewProperties() has been swapped
// by subscenecommand.cpp to the sub-scene's play range.  The animatic must
// always use the main xsheet markers (or no markers if none are set on main).
// Override of BaseViewerPanel::updateFrameMarkers() — called by the base's
// onSceneChanged() which fires on xsheetChanged (sub-scene open/close).
// Delegates to updateAnimaticFrameMarkers() so markers always come from main.
void ZtoryAnimaticViewer::updateFrameMarkers() {
  updateAnimaticFrameMarkers();
}

void ZtoryAnimaticViewer::updateAnimaticFrameMarkers() {
  auto *ctrl = ZtoryAnimaticController::instance();
  int r0, r1;
  ctrl->getAnimaticPlayRange(r0, r1);
  m_flipConsole->setMarkers(r0, r1);
}

// ---- refreshAnimaticSound ----
// Sets m_sound / m_hasSoundtrack from the controller's CACHED sound track.
//
// IMPORTANT: do NOT call makeSound() here.
// makeSound() for a long audio file can take 1–3 seconds. It is called from
// onAnimaticPlayingStatusChanged() which fires AFTER PlaybackExecutor has
// already started. Because the executor uses BlockingQueuedConnection, it
// blocks waiting for the main thread, accumulating the makeSound() delay.
// When it finally unblocks it skips frames to catch up — but audio starts
// from the original frame, creating an audio-vs-video desync of several
// seconds.  Using the pre-built cache (requireSoundTrack) is instantaneous
// and eliminates the skip entirely.
void ZtoryAnimaticViewer::refreshAnimaticSound() {
  m_sound         = nullptr;
  m_hasSoundtrack = false;
  m_first         = true;
  // requireSoundTrack() builds lazily on first call and caches the result.
  // The cache is invalidated (set to null) whenever audio ColumnLevels change.
  auto *ctrl       = ZtoryAnimaticController::instance();
  m_soundTrackRef  = ctrl->requireSoundTrack(); // keep our own ref alive
  m_sound          = m_soundTrackRef.getPointer(); // safe: ref keeps object alive
  m_hasSoundtrack  = (m_sound != nullptr);
}

// ---- playAnimaticAudioFrame ----
// Used ONLY for per-frame scrub audio (ruler drag, preview bar drag).
// During continuous play the audio streams on its own — this function is a
// no-op so it does not interrupt or replace the streaming buffer.
void ZtoryAnimaticViewer::playAnimaticAudioFrame(int frame) {
  if (m_continuousPlay) return;   // audio already streaming — do nothing
  if (!m_sound) return;
  if (m_first) {
    m_first           = false;
    ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
    if (!scene) return;
    m_fps             = scene->getProperties()->getOutputProperties()
                            ->getFrameRate();
    m_samplesPerFrame = m_sound->getSampleRate() / std::abs(m_fps);
  }
  auto *ctrl = ZtoryAnimaticController::instance();
  if (!ctrl->mainXsheet()) return;
  m_viewerFps = m_flipConsole->getCurrentFps();
  double s0   = frame * m_samplesPerFrame;
  double s1   = s0 + m_samplesPerFrame;
  // Use the dedicated scrub device so ruler scrub doesn't overwrite the
  // continuous-play buffer on mainXsh->m_player.
  if (!TSoundOutputDevice::installed()) return;
  ctrl->scrubDevice()->play(m_sound, s0, s1, false);
}

// ---- onAnimaticPlayingStatusChanged ----
// Runs AFTER base's onPlayingStatusChanged (both connected to playStateChanged).
// Base calls hasSoundtrack() using the sub-scene xsheet → m_sound = null.
// We immediately override with the correct main-xsheet sound, then start a
// single continuous-play call from the current frame to end-of-track.
// Continuous play avoids per-frame buffer replacement (which causes glitches).
void ZtoryAnimaticViewer::onAnimaticPlayingStatusChanged(bool playing) {
  auto *ctrl = ZtoryAnimaticController::instance();
  TXsheet *mainXsh = ctrl->mainXsheet();
  if (!playing) {
    // Stop the continuous audio stream.
    m_continuousPlay = false;
    m_prevFlipFrame  = 0;   // reset so next play starts fresh
    if (mainXsh) {
      mainXsh->stopScrub();
      // Restore the master volume — was muted during play because per-column
      // players carried the audible signal.  Future plays start at full mix.
      mainXsh->setMasterVolume(1.0);
    }
    ctrl->stopPerColumnAudio();
    // Clamp ctrl frame to valid video range — audio clock can advance it past
    // the video end if audio is longer than video.
    if (mainXsh) {
      auto *ctrl2 = ZtoryAnimaticController::instance();
      int videoFrames = 0;
      for (int c = 0; c < mainXsh->getColumnCount(); c++) {
        TXshColumn *col = mainXsh->getColumn(c);
        if (!col || col->getSoundColumn()) continue;
        int r0, r1;
        // ignoreLastStop=true: align with videoFrameCount() / totalFrames so
        // the post-stop clamp doesn't leave the playhead past mark-out.
        if (col->getRange(r0, r1, /*ignoreLastStop=*/true))
          videoFrames = std::max(videoFrames, r1 + 1);
      }
      if (videoFrames > 0) {
        int cur = ctrl2->currentFrame();
        if (cur >= videoFrames) ctrl2->setCurrentFrame(videoFrames - 1);
      }
    }
    return;
  }

  // Rebuild m_sound from the main xsheet (base's hasSoundtrack() used the
  // wrong sub-scene xsheet, giving null m_sound and m_hasSoundtrack=false).
  refreshAnimaticSound();

  if (!m_sound || !m_hasSoundtrack || !mainXsh) return;

  // Compute the sample position that corresponds to the current animatic frame.
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  if (!scene) return;
  double fps = scene->getProperties()->getOutputProperties()->getFrameRate();
  if (fps <= 0.0) fps = 24.0;
  double spf           = m_sound->getSampleRate() / fps;
  int startFrame       = ZtoryAnimaticController::instance()->currentFrame();
  TINT32 startSample  = (TINT32)(startFrame * spf);
  TINT32 totalSamples = (TINT32)m_sound->getSampleCount();
  if (startSample >= totalSamples) return;

  // Cap endSample at the animatic timeline length, NOT the raw audio file
  // length.  After a razor cut the trailing ColumnLevel keeps endOffset=0, so
  // its visibleEndFrame equals the raw file length (potentially hours).
  // makeSound() then produces a track with getSampleCount() = raw file size.
  // play(st, s0, rawEnd) calls m_buffer.resize(rawBytes) + memcpy which can
  // allocate/copy hundreds of MB — causing 1-3 s startup delay while the
  // PlaybackExecutor has already advanced video frames, causing A/V desync.
  int    animFrames      = animaticFrameCount(mainXsh);
  // Cap audio at the animatic's own mark-out (NOT XsheetGUI::getPlayRange
  // which can be stale and cut audio at the wrong frame).
  int stopFrame = animFrames;
  {
    int ar0, ar1;
    ZtoryAnimaticController::instance()->getAnimaticPlayRange(ar0, ar1);
    if (ar1 >= 0) stopFrame = ar1 + 1;  // exclusive end
  }
  TINT32 animEndSample   = (TINT32)(stopFrame * spf);
  TINT32 endSample       = std::min(animEndSample, totalSamples - 1);
  if (startSample > endSample) return;

  // Also cache fps/samplesPerFrame for any scrub calls that happen before
  // the next refreshAnimaticSound (e.g., if play is cancelled mid-frame).
  m_fps             = fps;
  m_samplesPerFrame = spf;
  m_first           = false;

  // Record the 0-based animatic frame at play-start so that onDrawFrame can
  // compute the audio-master target frame: targetFrame = m_playStartFrame +
  // (int)(audioUsecs * fps / 1e6).  Captured BEFORE play() so that
  // processedUsecs() = 0 at the moment the first onDrawFrame fires.
  m_playStartFrame = startFrame;
  m_lastMasterAudioUsecs = 0;  // reset audio-clock tracker for the new play

  // Start streaming audio from current frame to animatic end in one shot.
  // TSoundOutputDeviceImp uses QAudioOutput with a 100 ms hardware buffer,
  // refilled every 50 ms via QAudioOutput::notify.  One call avoids the
  // per-frame m_buffer replacement that caused glitches in the old approach.
  // Per-column audio playback only — no mainXsh mix.  Each column's
  // m_player runs at its column's m_volume (real-time updates via
  // column->setVolume).  The audio-master clock for onDrawFrame comes from
  // ctrl->getMasterAudioUsecs() which reads the first column's processedUsecs.
  ZtoryAnimaticController::instance()->startPerColumnAudio(startFrame);
  m_continuousPlay = true;
}

// ---- restartAudioIfPlaying ----
// Called by the panel after mute/solo changes.  If continuous play is active,
// rebuilds the merged sound track with updated volumes and calls play()
// directly.  m_soundTrackRef keeps the OLD TSoundTrack alive (refcount > 0)
// until refreshAnimaticSound() atomically replaces it — so m_sound is always
// valid and we never hand the audio device a dangling pointer.
void ZtoryAnimaticViewer::restartAudioIfPlaying() {
  if (!m_continuousPlay) return;
  auto *ctrl = ZtoryAnimaticController::instance();
  TXsheet *mainXsh = ctrl->mainXsheet();
  if (!mainXsh) return;

  // Ensure QAudioOutput is fully idle before rebuilding.
  // stopScrub() clears m_buffer so that any pending sendBuffer() callbacks
  // return immediately without writing stale data.
  mainXsh->stopScrub();
  ctrl->stopPerColumnAudio();

  int startFrame = ctrl->currentFrame();

  // Rebuild sound with updated volumes (caches already invalidated by caller).
  // refreshAnimaticSound() swaps m_soundTrackRef atomically: old ref kept alive
  // until the assignment, so m_sound never points to freed memory.
  refreshAnimaticSound();
  if (!m_sound) return;

  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  if (!scene) return;
  double fps = scene->getProperties()->getOutputProperties()->getFrameRate();
  if (fps <= 0.0) fps = 24.0;
  double spf = m_sound->getSampleRate() / fps;

  TINT32 startSample  = (TINT32)(startFrame * spf);
  TINT32 totalSamples = (TINT32)m_sound->getSampleCount();
  if (startSample >= totalSamples) return;

  int stopFrame = animaticFrameCount(mainXsh);
  // Use animatic play range, not XsheetGUI mark-out (same reasoning as
  // refreshAnimaticSound — avoids stale mark-out cutting audio short).
  {
    int ar0, ar1;
    ctrl->getAnimaticPlayRange(ar0, ar1);
    if (ar1 >= 0) stopFrame = ar1 + 1;
  }
  TINT32 endSample = std::min((TINT32)(stopFrame * spf), totalSamples - 1);
  if (startSample > endSample) return;

  m_fps             = fps;
  m_samplesPerFrame = spf;
  m_first           = false;
  m_playStartFrame  = startFrame;
  m_lastMasterAudioUsecs = 0;  // reset audio-clock tracker for the new play

  // Per-column audio playback only.  Each column's player carries audible
  // audio at its own volume; clock comes from getMasterAudioUsecs().
  ctrl->startPerColumnAudio(startFrame);
}

void ZtoryAnimaticViewer::stopAudio() {
  ZtoryAnimaticController *ctrl = ZtoryAnimaticController::instance();
  TXsheet *mainXsh = ctrl ? ctrl->mainXsheet() : nullptr;
  if (mainXsh) mainXsh->stopScrub();
  m_continuousPlay = false;
  // Also stop controller-managed native audio (used inside sub-scenes)
  if (ctrl) ctrl->stopNativeAudio();
}


void ZtoryAnimaticViewer::setEssential() {
  m_essential = true;
  // Playback controls and the frame slider: where the room shows the shot's
  // own timeline (Ztoryc T), the slider is the only way along the animatic.
  setVisiblePartsFlag(VPPARTS_PLAYBAR | VPPARTS_FRAMESLIDER);
  // On the playbar, the playback buttons and nothing else (Franco,
  // 2026-10-20): no fps, sound, viewer controls (☰ can bring them back).
  m_flipConsole->setCustomizemask(eShowVcr);
  // Hiding the Soundtrack button also switches it off (FlipConsole::
  // enableButton presses a checked button it disables), and the monitor
  // played silent while scrubbing still sounded. The sound stays on.
  m_flipConsole->setChecked(FlipConsole::eSound, true);
  m_playSound = true;
  m_sceneViewer->setReferenceMode(SceneViewer::CAMERA_REFERENCE);
  QTimer::singleShot(0, this, [this]() { m_sceneViewer->fitToCamera(); });
}

bool ZtoryAnimaticViewer::eventFilter(QObject *obj, QEvent *e) {
  // Essential (the small monitor): the image only shows; its framing stays on
  // the camera whatever the size.
  if (m_essential && obj == m_sceneViewer) {
    switch (e->type()) {
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonRelease:
    case QEvent::MouseButtonDblClick:
    case QEvent::MouseMove:
    case QEvent::Wheel:
    case QEvent::TabletPress:
    case QEvent::TabletMove:
    case QEvent::TabletRelease:
    case QEvent::ContextMenu:
    case QEvent::Gesture:
    case QEvent::NativeGesture:
      return true;
    case QEvent::Resize:
    case QEvent::Show:
      QTimer::singleShot(0, this, [this]() { m_sceneViewer->fitToCamera(); });
      break;
    default:
      break;
    }
  }
  // The animatic viewer is a timing/preview surface: the Animate (Edit) tool
  // must not transform shot objects here. Swallow its left-button and tablet
  // actions; hover, pan (middle/space) and zoom (wheel) still pass through.
  if (obj == m_sceneViewer) {
    const QEvent::Type t = e->type();
    bool isToolAction    = false;
    if (t == QEvent::MouseButtonPress || t == QEvent::MouseButtonDblClick ||
        t == QEvent::MouseButtonRelease)
      isToolAction = (static_cast<QMouseEvent *>(e)->button() == Qt::LeftButton);
    else if (t == QEvent::MouseMove)
      isToolAction =
          (static_cast<QMouseEvent *>(e)->buttons() & Qt::LeftButton) != 0;
    else if (t == QEvent::TabletPress || t == QEvent::TabletMove ||
             t == QEvent::TabletRelease)
      isToolAction = true;

    if (isToolAction) {
      ToolHandle *th = TApp::instance()->getCurrentTool();
      TTool *tool    = th ? th->getTool() : nullptr;
      if (tool && tool->getName() == "T_Edit") {
        if (t == QEvent::MouseButtonPress)
          TApp::instance()->showZtoryHint(
              tr("Animate tool disabled in the animatic — enter a shot to edit "
                 "transforms."));
        return true;  // swallow: no object editing in the animatic preview
      }
    }
  }
  return BaseViewerPanel::eventFilter(obj, e);
}

void ZtoryAnimaticViewer::showEvent(QShowEvent *e) {
  // BaseViewerPanel::showEvent connects TApp::getCurrentFrame() signals to
  // slots such as updateFrameRange() and changeWindowTitle().  Those would
  // set the FlipConsole range from the sub-scene's frame count (wrong).
  BaseViewerPanel::showEvent(e);

  // Enforce on every show: no Set Key in the always-main animatic preview.
  // This viewer targets the MAIN xsheet, where dropping a keyframe on a shot
  // column is not allowed — so keep the keyframe navigator (the console's custom
  // widget) hidden even if a customize toggle or a base re-init turned it back on.
  if (m_flipConsole)
    m_flipConsole->setCustomizemask(m_flipConsole->getCustomizeMask() &
                                    ~eShowCustom);

  TApp *app  = TApp::instance();
  auto *ctrl = ZtoryAnimaticController::instance();

  // Remove EVERY connection from the global frame handle to this viewer:
  // - frameSwitched → onFrameSwitched (would advance our FlipConsole in sync
  //   with ComboViewer play, making both appear to play together)
  // - frameSwitched → updateFrameRange (would reset range to sub-scene count)
  // - frameTypeChanged → onFrameTypeChanged (wrong frame type handling)
  // - frameSwitched → changeWindowTitle (cosmetic but wrong)
  disconnect(app->getCurrentFrame(), nullptr, this, nullptr);

  // After base's onSceneChanged() (triggered by sceneSwitched/sceneChanged)
  // calls updateFrameRange() and updateFrameMarkers() with wrong values
  // (sub-scene data), run our corrections right after.
  // hideEvent() (from base) disconnects all sceneHandle→this signals, so
  // these connections are cleaned up automatically on hide.
  connect(app->getCurrentScene(), &TSceneHandle::sceneSwitched,
          this, &ZtoryAnimaticViewer::updateAnimaticFrameRange);
  connect(app->getCurrentScene(), &TSceneHandle::sceneSwitched,
          this, &ZtoryAnimaticViewer::updateAnimaticFrameMarkers);
  connect(app->getCurrentScene(), &TSceneHandle::sceneChanged,
          this, &ZtoryAnimaticViewer::updateAnimaticFrameRange);
  connect(app->getCurrentScene(), &TSceneHandle::sceneChanged,
          this, &ZtoryAnimaticViewer::updateAnimaticFrameMarkers);

  // xsheetChanged needs the same correction: the base connects it to
  // onSceneChanged() too (viewerpane.cpp), and updateFrameRange() there reads
  // TApp's GLOBAL frame handle — which the animatic never moves, since it runs
  // on its own.  Any edit to the xsheet (a trim, most of all) therefore pushed
  // that stale global frame into the FlipConsole, and the next Play jumped to
  // it instead of resuming from the animatic playhead.  Unlike the sceneHandle
  // signals above, hideEvent() does not drop xshHandle→this connections, so
  // disconnect first or they accumulate across show/hide cycles.
  disconnect(app->getCurrentXsheet(), &TXsheetHandle::xsheetChanged,
             this, &ZtoryAnimaticViewer::updateAnimaticFrameRange);
  disconnect(app->getCurrentXsheet(), &TXsheetHandle::xsheetChanged,
             this, &ZtoryAnimaticViewer::updateAnimaticFrameMarkers);
  connect(app->getCurrentXsheet(), &TXsheetHandle::xsheetChanged,
          this, &ZtoryAnimaticViewer::updateAnimaticFrameRange);
  connect(app->getCurrentXsheet(), &TXsheetHandle::xsheetChanged,
          this, &ZtoryAnimaticViewer::updateAnimaticFrameMarkers);

  // ctrl frame handle: re-add the range-update connection, removing any
  // previous one first to avoid accumulation across show/hide cycles.
  if (m_frameRangeConn) disconnect(m_frameRangeConn);
  m_frameRangeConn = connect(ctrl->frameHandle(), &TFrameHandle::frameSwitched,
                             this, &ZtoryAnimaticViewer::updateAnimaticFrameRange);

  // Ruler In/Out marker changes: keep FlipConsole markers in sync.
  // hideEvent() from base disconnects all sceneHandle→this signals but NOT ctrl→this,
  // so disconnect first to avoid accumulating connections across show/hide cycles.
  disconnect(ctrl, &ZtoryAnimaticController::playRangeChanged,
             this, &ZtoryAnimaticViewer::updateAnimaticFrameMarkers);
  connect(ctrl, &ZtoryAnimaticController::playRangeChanged,
          this, &ZtoryAnimaticViewer::updateAnimaticFrameMarkers);

  // Camera/drawing changes inside a sub-scene: xsheetChanged fires on the
  // current (sub) xsheet but the animatic SceneViewer won't repaint unless we
  // connect it explicitly.  Use xsheetHandle so the connection always targets
  // the currently-active xsheet (native or sub-scene).
  // xsheetChanged: covers structural changes (add/remove keyframe, etc.)
  disconnect(app->getCurrentXsheet(), &TXsheetHandle::xsheetChanged,
             m_sceneViewer, static_cast<void(QWidget::*)()>(&QWidget::update));
  connect(app->getCurrentXsheet(), &TXsheetHandle::xsheetChanged,
          m_sceneViewer, static_cast<void(QWidget::*)()>(&QWidget::update));
  // objectChanged: covers camera/peg drag in real-time (SceneViewer connects
  // this in its own showEvent, but re-adding here ensures it survives any
  // disconnect cycle that happens when entering/leaving sub-scenes).
  disconnect(app->getCurrentObject(), SIGNAL(objectChanged(bool)),
             m_sceneViewer, SLOT(update()));
  connect(app->getCurrentObject(), SIGNAL(objectChanged(bool)),
          m_sceneViewer, SLOT(update()));

  // Audio: reconnect our handler (disconnect first to avoid accumulation).
  disconnect(m_flipConsole, SIGNAL(playStateChanged(bool)),
             this, SLOT(onAnimaticPlayingStatusChanged(bool)));
  connect(m_flipConsole, SIGNAL(playStateChanged(bool)),
          this, SLOT(onAnimaticPlayingStatusChanged(bool)));

  // Audio: play sound from main xsheet on each animatic frame change during play.
  if (m_audioConn) disconnect(m_audioConn);
  m_audioConn = connect(ctrl->frameHandle(), &TFrameHandle::frameSwitched,
                        this, [this]() {
    if (!m_playing || !m_playSound || !m_hasSoundtrack) return;
    int frame = ZtoryAnimaticController::instance()->currentFrame();
    playAnimaticAudioFrame(frame);
  });

  // Set correct range and markers immediately (overrides what base just set).
  updateAnimaticFrameRange();
  updateAnimaticFrameMarkers();

  // Pre-build the merged sound track in a background thread so the main
  // thread is never blocked by makeSound() (1–3 s for long audio files).
  // preBuildSoundTrackAsync() detaches a std::thread; the result arrives via
  // QueuedConnection after makeSound() completes — zero UI blocking.
  // If the user presses play before the async build finishes, requireSoundTrack()
  // in refreshAnimaticSound() will build synchronously as a fallback.
  ZtoryAnimaticController::instance()->preBuildSoundTrackAsync();

  if (m_sceneViewer) m_sceneViewer->update();
}


// ---- ZtoryPanelNavigator ----
// Shot panel navigator for ZTORYC T drawing room.
// Shows the active panel of the current shot as a large preview with
// prev/next navigation, editable Dialog/Action/Notes fields, and a
// Sync-to-timeline toggle.

ZtoryPanelNavigator::ZtoryPanelNavigator(QWidget *parent)
    : TPanel(parent) {
  setWindowTitle(tr("Shot Board"));
  setPanelType("ZtoryPanelNavigator");

  QWidget *container = new QWidget(this);
  QVBoxLayout *lay   = new QVBoxLayout(container);
  lay->setContentsMargins(4, 4, 4, 4);
  lay->setSpacing(4);

  // --- Header: shot label ---
  m_headerLabel = new QLabel(tr("No shot"), container);
  m_headerLabel->setAlignment(Qt::AlignCenter);
  m_headerLabel->setStyleSheet("font-weight: bold; color: #d0d0d0;");
  lay->addWidget(m_headerLabel);

  // --- Large single-panel preview ---
  m_previewLabel = new QLabel(container);
  m_previewLabel->setAlignment(Qt::AlignCenter);
  m_previewLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
  m_previewLabel->setMinimumHeight(120);
  m_previewLabel->setStyleSheet("QLabel{background:#1e1e1e;border:1px solid #444;}");
  lay->addWidget(m_previewLabel, 1);

  // --- Nav row: [<]  P 2/5  [>] ---
  QWidget *navRow     = new QWidget(container);
  QHBoxLayout *navLay = new QHBoxLayout(navRow);
  navLay->setContentsMargins(0, 0, 0, 0);
  navLay->setSpacing(4);
  m_prevBtn = new QToolButton(navRow);
  m_prevBtn->setText(tr("<"));
  m_prevBtn->setFixedWidth(36);
  m_prevBtn->setFixedHeight(28);
  m_panelCountLabel = new QLabel(tr("-"), navRow);
  m_panelCountLabel->setAlignment(Qt::AlignCenter);
  m_panelCountLabel->setStyleSheet("color: #aaa; font-size: 11px;");
  m_nextBtn = new QToolButton(navRow);
  m_nextBtn->setText(tr(">"));
  m_nextBtn->setFixedWidth(36);
  m_nextBtn->setFixedHeight(28);
  navLay->addWidget(m_prevBtn);
  navLay->addWidget(m_panelCountLabel, 1);
  navLay->addWidget(m_nextBtn);
  lay->addWidget(navRow);

  // --- Panel info row (label + duration) and shot total ---
  m_panelInfoLabel = new QLabel(tr("-"), container);
  m_panelInfoLabel->setAlignment(Qt::AlignCenter);
  m_panelInfoLabel->setStyleSheet("color: #c0c0c0; font-size: 11px; font-weight: bold;");
  lay->addWidget(m_panelInfoLabel);
  m_shotInfoLabel = new QLabel(tr("-"), container);
  m_shotInfoLabel->setAlignment(Qt::AlignCenter);
  m_shotInfoLabel->setStyleSheet("color: #909090; font-size: 10px;");
  lay->addWidget(m_shotInfoLabel);

  // --- Text fields ---
  auto makeField = [&](const QString &placeholder) -> QTextEdit * {
    auto *te = new QTextEdit(container);
    te->setPlaceholderText(placeholder);
    te->setFixedHeight(52);
    te->setAcceptRichText(false);
    te->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    return te;
  };
  auto makeLbl = [&](const QString &text) -> QLabel * {
    QLabel *l = new QLabel(text, container);
    l->setStyleSheet("color: #a0a0a0; font-size: 10px;");
    return l;
  };
  lay->addWidget(makeLbl(tr("Dialog:")));
  m_dialogField = makeField(tr("Enter dialogue..."));
  lay->addWidget(m_dialogField);
  // Chi parla si ricava dal testo, come in sceneggiatura («MARIO:» oppure il
  // nome da solo in maiuscolo con la battuta sotto). E' una convenzione, quindi
  // DEVE vedersi: una convenzione che fallisce in silenzio e' peggio di un
  // campo in piu'. Qui si legge chi e' stato riconosciuto e chi no.
  new ZtoryDialogueHighlighter(m_dialogField->document());
  // Scrivendo l'inizio di un nome, propone i personaggi del progetto.
  new ZtoryDialogueCompleter(m_dialogField);
  // Tasto destro sul campo: se c'e' una selezione, si puo' forzarla su un
  // personaggio. Il menu standard (taglia/copia/incolla) resta.
  m_dialogField->setContextMenuPolicy(Qt::CustomContextMenu);
  connect(m_dialogField, &QWidget::customContextMenuRequested, this,
          [this](const QPoint &p) {
            ztoryOfferSpeakerAlias(this, m_dialogField, p);
            refreshSpeakersLabel();
          });
  m_speakersLabel = new QLabel(container);
  m_speakersLabel->setWordWrap(true);
  m_speakersLabel->setStyleSheet("font-size: 10px;");
  m_speakersLabel->hide();
  lay->addWidget(m_speakersLabel);
  lay->addWidget(makeLbl(tr("Action:")));
  m_actionField = makeField(tr("Enter action notes..."));
  lay->addWidget(m_actionField);
  // Spoglio a parole anche nell'Action: li' si descrivono oggetti e luoghi.
  new ZtoryDialogueHighlighter(m_actionField->document(), /*speakers=*/false);
  m_actionField->setContextMenuPolicy(Qt::CustomContextMenu);
  connect(m_actionField, &QWidget::customContextMenuRequested, this,
          [this](const QPoint &p) {
            ztoryOfferWordTagMenu(this, m_actionField, p);
          });
  lay->addWidget(makeLbl(tr("Notes:")));
  m_notesField = makeField(tr("Enter notes..."));
  lay->addWidget(m_notesField);
  // Spoglio a parole anche nelle Notes, come nel Board.
  new ZtoryDialogueHighlighter(m_notesField->document(), /*speakers=*/false);
  m_notesField->setContextMenuPolicy(Qt::CustomContextMenu);
  connect(m_notesField, &QWidget::customContextMenuRequested, this,
          [this](const QPoint &p) {
            ztoryOfferWordTagMenu(this, m_notesField, p);
          });
  for (QTextEdit *f : {m_actionField, m_notesField})  // il Dialog no
    new ZtoryWordTagWatcher(f, [this]() {
      return hasValidShot() ? ZtoryModel::instance()->shot(m_shotIdx).uuid
                            : QString();
    });

  // --- Bottom row: Sync + Auto-match toggles ---
  QWidget *toggleRow     = new QWidget(container);
  QHBoxLayout *toggleLay = new QHBoxLayout(toggleRow);
  toggleLay->setContentsMargins(0, 0, 0, 0);
  toggleLay->setSpacing(4);

  m_syncBtn = new QToolButton(toggleRow);
  m_syncBtn->setText(tr("Sync timeline"));
  m_syncBtn->setCheckable(true);
  m_syncBtn->setChecked(true);
  m_syncBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  toggleLay->addWidget(m_syncBtn);

  // Auto-match mirror button — same state as the animatic toolbar button
  auto *autoMatchBtn = new QToolButton(toggleRow);
  autoMatchBtn->setIcon(createQIcon("ztoryc_automatch"));
  autoMatchBtn->setIconSize(QSize(16, 16));
  autoMatchBtn->setFixedSize(28, 28);
  autoMatchBtn->setCheckable(true);
  autoMatchBtn->setChecked(ZtoryModel::instance()->autoMatch());
  autoMatchBtn->setToolTip(tr("Auto Match Duration\nAutomatically resize the animatic slot\nto match the shot drawing content."));
  autoMatchBtn->setStyleSheet(
      "QToolButton{background:transparent;border:1px solid #555;border-radius:4px;}"
      "QToolButton:hover{background:#555;}"
      "QToolButton:checked{background:#c8703a;border-color:#c8703a;}");
  // New Shot After Current — same as Shift+N: from inside a shot it adds the
  // new shot right after this one and enters it directly.
  auto *newShotBtn = new QToolButton(toggleRow);
  newShotBtn->setText("+");
  newShotBtn->setFixedSize(28, 28);
  newShotBtn->setToolTip(
      tr("New shot after this one (%1).\nCreated right after the shot "
         "you are editing; you enter it directly and keep drawing.")
          .arg(trModKey("Shift+N")));
  newShotBtn->setStyleSheet(
      "QToolButton{background:transparent;color:#ccc;border:1px solid #555;border-radius:4px;font-size:15px;}"
      "QToolButton:hover{background:#555;}");
  toggleLay->addWidget(newShotBtn);
  connect(newShotBtn, &QToolButton::clicked, this, [](){
    CommandManager::instance()->execute(MI_ZtoryNewShotAfter);
  });

  // Light-direction placement (same gizmo as the Board, bigger canvas here)
  m_lightEditBtn = new QToolButton(toggleRow);
  m_lightEditBtn->setText(QString::fromUtf8("☀"));
  m_lightEditBtn->setFixedSize(28, 28);
  m_lightEditBtn->setCheckable(true);
  m_lightEditBtn->setToolTip(
      tr("Place light-direction arrow: drag on the preview, mouse wheel tilts "
         "toward camera/background, Shift+wheel sets the beam spread "
         "(right-click removes)"));
  m_lightEditBtn->setStyleSheet(
      "QToolButton{background:transparent;color:#ccc;border:1px solid #555;border-radius:4px;font-size:12px;}"
      "QToolButton:hover{background:#555;}"
      "QToolButton:checked{background:#5c4a1e;color:#ffd27d;border-color:#5c4a1e;}");
  toggleLay->addWidget(m_lightEditBtn);
  connect(m_lightEditBtn, &QToolButton::toggled, this, [this](bool on) {
    m_previewLabel->setCursor(on ? Qt::CrossCursor : Qt::ArrowCursor);
    if (on && m_lightShowBtn && !m_lightShowBtn->isChecked())
      m_lightShowBtn->setChecked(true);  // arrows must be visible to place them
  });
  m_previewLabel->installEventFilter(this);

  // Colour swatch — same QSettings key as the Board, kept in lockstep.
  auto lightSwatchStyle = [](const QString &c) {
    return QString("QToolButton{background:%1;border:1px solid #555;"
                   "border-radius:4px;margin:6px;}"
                   "QToolButton:hover{border:1px solid #aaa;}").arg(c);
  };
  QString lightColor =
      QSettings().value("Ztoryc/LightColor", "#FFC34D").toString();
  m_lightColorBtn = new QToolButton(toggleRow);
  m_lightColorBtn->setFixedSize(28, 28);
  m_lightColorBtn->setToolTip(tr("Light colour (temperature)"));
  m_lightColorBtn->setStyleSheet(lightSwatchStyle(lightColor));
  toggleLay->addWidget(m_lightColorBtn);
  connect(m_lightColorBtn, &QToolButton::clicked, this, [this, lightSwatchStyle]() {
    QColor cur(QSettings().value("Ztoryc/LightColor", "#FFC34D").toString());
    QColor c = QColorDialog::getColor(cur, this, tr("Light colour"));
    if (!c.isValid()) return;
    QSettings().setValue("Ztoryc/LightColor", c.name());
    m_lightColorBtn->setStyleSheet(lightSwatchStyle(c.name()));
    emit ZtoryModel::instance()->overlayDisplayChanged();
  });

  // Visibility toggle — mirrors the Board's "L" button bidirectionally.
  m_lightShowBtn = new QToolButton(toggleRow);
  m_lightShowBtn->setIcon(createQIcon("ztoryc_light_arrow"));
  m_lightShowBtn->setIconSize(QSize(18, 18));
  m_lightShowBtn->setFixedSize(28, 28);
  m_lightShowBtn->setCheckable(true);
  m_lightShowBtn->setChecked(
      QSettings().value("Ztoryc/ShowLightDirection", true).toBool());
  m_lightShowBtn->setToolTip(tr("Show light-direction arrows"));
  m_lightShowBtn->setStyleSheet(
      "QToolButton{background:transparent;border:none;border-radius:4px;}"
      "QToolButton:hover{background:#555;}"
      "QToolButton:checked{background:#666;}");
  toggleLay->addWidget(m_lightShowBtn);
  connect(m_lightShowBtn, &QToolButton::toggled, this, [this](bool on) {
    QSettings().setValue("Ztoryc/ShowLightDirection", on);
    if (!on && m_lightEditBtn->isChecked()) m_lightEditBtn->setChecked(false);
    refreshPreview();
    emit ZtoryModel::instance()->overlayDisplayChanged();
  });

  // Mirror changes made from the Board (or another Shot Board instance).
  connect(ZtoryModel::instance(), &ZtoryModel::overlayDisplayChanged, this,
          [this, lightSwatchStyle]() {
    QString color = QSettings().value("Ztoryc/LightColor", "#FFC34D").toString();
    m_lightColorBtn->setStyleSheet(lightSwatchStyle(color));
    bool show = QSettings().value("Ztoryc/ShowLightDirection", true).toBool();
    if (show != m_lightShowBtn->isChecked()) {
      m_lightShowBtn->blockSignals(true);
      m_lightShowBtn->setChecked(show);
      m_lightShowBtn->blockSignals(false);
      if (!show && m_lightEditBtn->isChecked()) m_lightEditBtn->setChecked(false);
    }
    if (hasValidShot()) refreshPreview();
  });

  toggleLay->addWidget(autoMatchBtn);
  lay->addWidget(toggleRow);

  // Keep in sync with ZtoryModel (shared with the animatic toolbar button)
  connect(autoMatchBtn, &QToolButton::toggled,
          ZtoryModel::instance(), &ZtoryModel::setAutoMatch);
  connect(ZtoryModel::instance(), &ZtoryModel::autoMatchChanged,
          autoMatchBtn, &QToolButton::setChecked);

  setWidget(container);

  // Debounce timer for xsheet changes (draws, erases inside sub-scene)
  m_refreshTimer = new QTimer(this);
  m_refreshTimer->setSingleShot(true);
  m_refreshTimer->setInterval(800);
  connect(m_refreshTimer, &QTimer::timeout, this, [this]() {
    if (hasShot()) refreshPreview();
  });

  // --- Connections ---
  connect(ZtoryModel::instance(), &ZtoryModel::shotActivatedForViewing,
          this, &ZtoryPanelNavigator::onShotActivated);
  connect(ZtoryModel::instance(), &ZtoryModel::returnToViewerMainRequested,
          this, &ZtoryPanelNavigator::onReturnToMain);
  connect(ZtoryModel::instance(), &ZtoryModel::shotDataChanged,
          this, &ZtoryPanelNavigator::onShotDataChanged);
  connect(ZtoryModel::instance(), &ZtoryModel::modelReset,
          this, &ZtoryPanelNavigator::onModelReset);
  connect(TApp::instance()->getCurrentFrame(), &TFrameHandle::frameSwitched,
          this, &ZtoryPanelNavigator::onFrameSwitched);

  // Live thumbnail update when drawing/erasing inside the sub-scene
  connect(TApp::instance()->getCurrentXsheet(), &TXsheetHandle::xsheetChanged,
          this, &ZtoryPanelNavigator::onXsheetChanged);
  connect(TApp::instance()->getCurrentXsheet(), &TXsheetHandle::xsheetSwitched,
          this, [this]() {
    disconnect(TApp::instance()->getCurrentXsheet(), &TXsheetHandle::xsheetChanged,
               this, nullptr);
    connect(TApp::instance()->getCurrentXsheet(), &TXsheetHandle::xsheetChanged,
            this, &ZtoryPanelNavigator::onXsheetChanged);
    // Sync mode on sub-scene enter/exit
    syncFromScene();
  });

  connect(m_prevBtn, &QToolButton::clicked, this, [this]() {
    if (!hasShot() || m_panelIdx <= 0) return;
    setActivePanel(m_panelIdx - 1, m_syncEnabled);
  });
  connect(m_nextBtn, &QToolButton::clicked, this, [this]() {
    const std::vector<PanelData> *panels = currentPanels();
    if (!panels || m_panelIdx >= (int)panels->size() - 1) return;
    setActivePanel(m_panelIdx + 1, m_syncEnabled);
  });
  // A scene opened: the model reads the shot's back-link in its own handler
  // of the same signal, so this one looks a moment later.
  connect(TApp::instance()->getCurrentScene(), &TSceneHandle::sceneSwitched,
          this, [this]() {
            QTimer::singleShot(200, this, [this]() { syncFromScene(); });
          });
  connect(m_syncBtn, &QToolButton::toggled, this, [this](bool on) {
    m_syncEnabled = on;
  });

  auto onTextChanged = [this]() {
    if (m_blockSignals || !hasValidShot()) return;
    const auto &panels = ZtoryModel::instance()->shot(m_shotIdx).panels;
    if (m_panelIdx < 0 || m_panelIdx >= (int)panels.size()) return;
    PanelData &pd = ZtoryModel::instance()->shot(m_shotIdx).panels[m_panelIdx];
    pd.dialog = m_dialogField->toPlainText();
    refreshSpeakersLabel();
    pd.action = m_actionField->toPlainText();
    pd.notes  = m_notesField->toPlainText();
    // The scene now has unsaved work: ⌘S writes the .ztoryc (a Board, or the
    // model when none is alive), and closing asks first instead of dropping
    // it in silence.
    TApp::instance()->getCurrentScene()->setDirtyFlag(true);
    emit ZtoryModel::instance()->shotDataChanged(m_shotIdx);
  };
  connect(m_dialogField, &QTextEdit::textChanged, this, onTextChanged);
  connect(m_actionField, &QTextEdit::textChanged, this, onTextChanged);
  connect(m_notesField,  &QTextEdit::textChanged, this, onTextChanged);
}

void ZtoryPanelNavigator::onShotActivated(int col) {
  int si = ZtoryModel::instance()->shotIndexForCol(col);
  if (si < 0) return;
  m_shotIdx  = si;
  m_panelIdx = 0;
  const auto &shot = ZtoryModel::instance()->shot(si);
  int n = (int)shot.panels.size();
  m_prevBtn->setEnabled(false);
  m_nextBtn->setEnabled(n > 1);
  m_panelCountLabel->setText(n > 0 ? tr("P 1 / %1").arg(n) : tr("-"));
  refreshInfoLabels();
  refreshPreview();
  refreshTextFields();
}

void ZtoryPanelNavigator::onReturnToMain() {
  m_shotIdx  = -1;
  m_panelIdx = 0;
  m_ext      = false;
  m_extPanels.clear();
  m_cachedPreview = QPixmap();
  for (QTextEdit *f : {m_dialogField, m_actionField, m_notesField})
    f->setReadOnly(false);
  m_headerLabel->setText(tr("No shot"));
  m_panelCountLabel->setText(tr("-"));
  m_panelInfoLabel->setText(tr("-"));
  m_shotInfoLabel->setText(tr("-"));
  m_previewLabel->clear();
  m_dialogField->clear();
  m_actionField->clear();
  m_notesField->clear();
}

void ZtoryPanelNavigator::onShotDataChanged(int shotIdx) {
  if (shotIdx != m_shotIdx) return;
  refreshInfoLabels();
  refreshPreview();
  // Skip text refresh if the user is currently typing in one of our fields.
  // setPlainText() resets the cursor to position 0, so calling it on every
  // keystroke makes new characters appear at the start instead of after the
  // caret (the "letters going left" bug).
  QWidget *fw = QApplication::focusWidget();
  if (fw == m_dialogField || fw == m_actionField || fw == m_notesField)
    return;
  refreshTextFields();
}

void ZtoryPanelNavigator::onModelReset() {
  // The shot list may have changed under m_shotIdx: re-bind to the sub-scene
  // we are in before reading anything through it.
  syncFromScene();
  if (!hasShot()) return;
  refreshPreview();
  refreshTextFields();
}

bool ZtoryPanelNavigator::hasValidShot() const {
  return m_shotIdx >= 0 && m_shotIdx < ZtoryModel::instance()->shotCount();
}

void ZtoryPanelNavigator::onFrameSwitched() {
  if (!m_syncEnabled || !hasShot()) return;
  refreshActivePanelFromFrame();
}

void ZtoryPanelNavigator::onXsheetChanged() {
  // Re-sync first so we always reflect the current sub-scene, even when
  // the user jumps from one shot to another without xsheetSwitched firing
  // (e.g. via timeline navigation or direct cell double-click).
  syncFromScene();
  if (hasValidShot()) m_refreshTimer->start();  // the exported shot's images do not change here
}

void ZtoryPanelNavigator::syncFromScene() {
  TApp *app = TApp::instance();
  ToonzScene *scene = app && app->getCurrentScene() ? app->getCurrentScene()->getScene() : nullptr;
  if (!scene) return;
  auto *cs = scene->getChildStack();
  if (!cs) return;
  // An exported SHOT scene stays itself in its sub-scenes (a character's, a
  // background's): they are not a storyboard's shots, and going in used to
  // drop the panels (Franco, 2026-11-27).
  if (cs->getAncestorCount() == 0 ||
      !ZtoryModel::instance()->currentShotSceneUuid().isEmpty()) {
    if (m_shotIdx >= 0) onReturnToMain();
    // Not inside a storyboard's shot: maybe this scene IS an exported shot.
    if (loadExportedShot()) return;
    if (m_ext) onReturnToMain();
    return;
  }
  if (m_ext) onReturnToMain();
  AncestorNode *node = cs->getAncestorInfo(0);
  if (!node) return;
  int newSi = ZtoryModel::instance()->shotIndexForCol(node->m_col);
  if (newSi < 0) {
    // This sub-scene has no entry in the model (yet): keeping the previous
    // index would show — and read — another shot's data. Clear instead; the
    // next modelReset re-binds once the model has caught up.
    if (m_shotIdx >= 0) onReturnToMain();
    return;
  }
  if (newSi != m_shotIdx) onShotActivated(node->m_col);
}

const std::vector<PanelData> *ZtoryPanelNavigator::currentPanels() const {
  if (m_ext) return &m_extPanels;
  if (!hasValidShot()) return nullptr;
  return &ZtoryModel::instance()->shot(m_shotIdx).panels;
}

// The exported shot this scene is: its panels from the storyboard's .ztoryc,
// read only. False when this scene is not an exported shot (it then shows
// nothing, as before).
bool ZtoryPanelNavigator::loadExportedShot() {
  ZtoryModel *m      = ZtoryModel::instance();
  const QString uuid = m->currentShotSceneUuid();
  if (uuid.isEmpty()) return false;
  const int si = m->projectShotIndex(uuid);
  if (si < 0) return false;
  const ProjectShot &ps = m->projectShots()[si];
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  if (!scene) return false;

  // The storyboard's .ztoryc: next to the shot's scene, else in the project's
  // scenes folder (the tracker names it by file name only).
  const QString sceneDir =
      QFileInfo(scene->decodeFilePath(scene->getScenePath()).getQString())
          .absolutePath();
  QStringList candidates;
  if (!ps.source.isEmpty()) {
    candidates << sceneDir + "/" + ps.source;
    candidates << QFileInfo(m->projectDbPath()).absolutePath() + "/scenes/" +
                      ps.source;
  }
  QString source;
  for (const QString &cnd : candidates)
    if (QFileInfo::exists(cnd)) { source = cnd; break; }
  // Called at every xsheet change: the storyboard is read again only when it
  // changed on disk. The images are looked for every time: the export's level
  // or a thumbnail may appear after the first look (review 2026-11-27).
  const qint64 stamp =
      source.isEmpty() ? 0 : QFileInfo(source).lastModified().toMSecsSinceEpoch();
  const bool unchanged = m_ext && m_extUuid == uuid && m_extSource == source &&
                         m_extStamp == stamp;

  std::vector<PanelData> panels;
  QString problem;
  if (unchanged) {
    panels  = m_extPanels;
    problem = m_extProblem;
  } else if (source.isEmpty()) {
    problem = ps.source.isEmpty()
                  ? tr("The tracker does not say which storyboard this shot "
                       "comes from.")
                  : tr("Storyboard «%1» not found.").arg(ps.source);
  } else {
    QFile f(source);
    if (f.open(QIODevice::ReadOnly)) {
      QXmlStreamReader xml(&f);
      bool inShot = false;
      PanelData *cur = nullptr;
      while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement()) {
          const auto n = xml.name();
          if (n == QLatin1String("shot")) {
            inShot = xml.attributes().value("uuid").toString() == uuid;
          } else if (inShot && n == QLatin1String("panel")) {
            PanelData pd;
            pd.startFrame = xml.attributes().value("startFrame").toInt();
            pd.duration   = xml.attributes().value("duration").toInt();
            pd.panelLabel =
                QString("P%1").arg((int)panels.size() + 1, 3, 10, QChar('0'));
            panels.push_back(pd);
            cur = &panels.back();
          } else if (inShot && cur && n == QLatin1String("dialog")) {
            cur->dialog = xml.readElementText();
          } else if (inShot && cur && n == QLatin1String("action")) {
            cur->action = xml.readElementText();
          } else if (inShot && cur && n == QLatin1String("notes")) {
            cur->notes = xml.readElementText();
          }
        } else if (xml.isEndElement() && xml.name() == QLatin1String("shot")) {
          if (inShot) break;
        }
      }
    }
    if (panels.empty())
      problem = tr("Storyboard «%1» has no panels for %2.")
                    .arg(QFileInfo(source).fileName(), ps.label);
  }

  // The shot's storyboard frames: the export's level «<label>..png».
  // ⚠️ Two things the name and the panel count do NOT say (Franco,
  // 2026-11-30, Cascina):
  //  - the level keeps the label the shot had WHEN IT WAS EXPORTED (sh470's
  //    frames are «sh430B..png»): failing the name, the png SEQUENCE sitting
  //    directly in this shot's extras folder, when it is the only one;
  //  - panels are not drawings: a camera-move panel shows the drawing of the
  //    panel before it (sh490: five panels, two drawings). So each panel's
  //    image is the drawing the xsheet exposes at the panel's first frame.
  const QString projectDir = QFileInfo(m->projectDbPath()).absolutePath();
  const QString extrasDir =
      ps.label.isEmpty()
          ? QString()
          : QDir::cleanPath(projectDir + "/extras/" + ps.label);
  auto inExtras = [&](const QString &file) {
    // macOS and Windows volumes ignore case: «Extras/» is the same folder.
    return !extrasDir.isEmpty() &&
           QDir::cleanPath(QFileInfo(file).absolutePath())
                   .compare(extrasDir, Qt::CaseInsensitive) == 0;
  };
  TXshSimpleLevel *framesLevel = nullptr;
  QList<TXshSimpleLevel *> sequences;  // more than one: guess no
  TLevelSet *ls = scene->getLevelSet();
  for (int i = 0; ls && i < ls->getLevelCount(); i++) {
    TXshSimpleLevel *sl = ls->getLevel(i)->getSimpleLevel();
    if (!sl) continue;
    const TFilePath p = sl->getPath();
    if (p.getType() != "png") continue;
    if (QString::fromStdWString(p.getWideName())
            .compare(ps.label, Qt::CaseInsensitive) == 0) {
      framesLevel = sl;
      break;
    }
    if (p.getDots() == ".." &&
        inExtras(scene->decodeFilePath(p).getQString()))
      sequences << sl;
  }
  if (!framesLevel && sequences.size() == 1) framesLevel = sequences.first();

  QStringList panelFiles;  // one image per panel, or empty
  QVector<ExtPanelCam> panelCams;
  // First choice: the images the export wrote, the storyboard as the Board
  // showed it (Franco, 2026-12-06). Already framed: the shot's camera, moved
  // or animated later, does not touch them. Only when there is one for every
  // panel — otherwise the storyboard changed since, and the level is read.
  if (!panels.empty()) {
    const TFilePath boardDir =
        scene->decodeFilePath(TFilePath("+extras") + scene->getSavePath() +
                              TFilePath("storyboard"));
    QStringList files;
    for (int k = 0; k < (int)panels.size(); k++) {
      const QString f =
          (boardDir + TFilePath(QString("panel_%1.png")
                                    .arg(k + 1, 2, 10, QChar('0'))
                                    .toStdWString()))
              .getQString();
      if (!QFileInfo::exists(f)) { files.clear(); break; }
      files << f;
    }
    if (!files.isEmpty()) {
      panelFiles = files;
      panelCams  = QVector<ExtPanelCam>(files.size());  // no framing: as is
    }
  }
  if (panelFiles.isEmpty() && framesLevel) {
    const TFilePath decoded = scene->decodeFilePath(framesLevel->getPath());
    std::vector<TFrameId> fids;
    framesLevel->getFids(fids);
    // The shot's own xsheet, also while the user is inside a character's.
    TXsheet *xsh = scene->getTopXsheet();
    // The shot's camera, to frame each panel as the Board does (Franco,
    // 2026-12-01: the panels showed the whole drawing, not the shot).
    TCamera *cam = xsh ? xsh->getStageObjectTree()->getCurrentCamera() : nullptr;
    for (int k = 0; k < (int)panels.size(); k++) {
      TFrameId fid;
      bool found = false;
      ExtPanelCam pc;
      for (int c = 0; xsh && c < xsh->getColumnCount() && !found; c++) {
        const int row = panels[k].startFrame;
        const TXshCell cell = xsh->getCell(row, c);
        if (cell.getSimpleLevel() != framesLevel) continue;
        fid   = cell.getFrameId();
        found = true;
        if (!cam) continue;
        const TDimensionD camSize = cam->getSize();  // inches
        const TPointD dpi         = framesLevel->getDpi(fid);
        if (camSize.lx <= 0 || camSize.ly <= 0 || dpi.x <= 0) continue;
        // stage → camera-local → normalized: the aperture is ±inch*size/2
        // around the camera affine (same reading as the Board's overlay).
        const double hw = Stage::inch * camSize.lx / 2.0;
        const double hh = Stage::inch * camSize.ly / 2.0;
        const TAffine toCam =
            xsh->getCameraAff(row).inv() *
            xsh->getPlacement(TStageObjectId::ColumnId(c), row);
        const TAffine norm(1.0 / (2 * hw), 0, 0.5, 0, -1.0 / (2 * hh), 0.5);
        const TAffine a = norm * toCam;  // column-local stage → normalized
        pc.ok = true;
        pc.m[0] = a.a11, pc.m[1] = a.a12, pc.m[2] = a.a13;
        pc.m[3] = a.a21, pc.m[4] = a.a22, pc.m[5] = a.a23;
        pc.pxPerUnit = dpi.x / Stage::inch;
        pc.aspect    = camSize.lx / camSize.ly;
      }
      // Not exposed there (column moved or trimmed): the k-th drawing, or
      // the last one for a camera move past the end.
      if (!found && !fids.empty())
        fid = fids[std::min<size_t>(k, fids.size() - 1)];
      panelFiles << (fids.empty() ? QString()
                                  : decoded.withFrame(fid).getQString());
      panelCams << pc;
    }
  }

  // Not in the scene (an older export, or the column taken out): the files
  // where the export writes them — «<label>..png», else the only png
  // sequence in the shot's extras folder. Without the xsheet the k-th panel
  // takes the k-th drawing (camera moves cannot be told apart here).
  if (panelFiles.isEmpty() && !extrasDir.isEmpty() && !panels.empty()) {
    const QDir dir(extrasDir);
    static const QLatin1String firstSuffix(".0001.png");
    QStringList bases;
    for (const QString &first :
         dir.entryList({"*" + QString(firstSuffix)}, QDir::Files, QDir::Name))
      bases << first.left(first.size() - firstSuffix.size());
    QString base;
    for (const QString &b : bases)
      if (b.compare(ps.label, Qt::CaseInsensitive) == 0) base = b;
    if (base.isEmpty() && bases.size() == 1) base = bases.first();
    if (!base.isEmpty()) {
      const TFilePath seq((extrasDir + "/" + base + "..png").toStdWString());
      int last = 1;
      while (QFileInfo::exists(seq.withFrame(TFrameId(last + 1)).getQString()))
        last++;
      for (int k = 0; k < (int)panels.size(); k++)
        panelFiles << seq.withFrame(TFrameId(std::min(k + 1, last))).getQString();
    }
  }
  // Last: the tracker's thumbnail of the shot — one image, not one per panel.
  const QString thumb = projectDir + "/thumbs/" + uuid + ".png";
  const QString thumbFound = QFileInfo::exists(thumb) ? thumb : QString();
  // A camera keyed meanwhile changes the framing, not the files.
  auto sameCams = [&]() {
    if (panelCams.size() != m_extPanelCams.size()) return false;
    for (int i = 0; i < panelCams.size(); i++) {
      const ExtPanelCam &a = panelCams[i], &b = m_extPanelCams[i];
      if (a.ok != b.ok || a.pxPerUnit != b.pxPerUnit || a.aspect != b.aspect ||
          !std::equal(a.m, a.m + 6, b.m))
        return false;
    }
    return true;
  };
  if (unchanged && panelFiles == m_extPanelFiles && sameCams() &&
      thumbFound == m_extThumb)
    return true;

  const bool same = m_ext && m_extUuid == uuid && m_extSource == source;
  m_ext        = true;
  m_extUuid    = uuid;
  m_extLabel   = ps.label;
  m_extSource  = source;
  m_extProblem = problem;
  m_extPanels  = panels;
  m_extPanelFiles = panelFiles;
  m_extPanelCams  = panelCams;
  m_extThumb   = thumbFound;
  m_extStamp   = stamp;
  if (!same) {
    m_panelIdx      = 0;
    m_cachedPreview = QPixmap();
  }
  for (QTextEdit *fld : {m_dialogField, m_actionField, m_notesField})
    fld->setReadOnly(true);
  const int n = (int)m_extPanels.size();
  if (m_panelIdx >= n) m_panelIdx = 0;
  m_prevBtn->setEnabled(m_panelIdx > 0);
  m_nextBtn->setEnabled(m_panelIdx < n - 1);
  m_panelCountLabel->setText(
      n > 0 ? tr("P %1 / %2").arg(m_panelIdx + 1).arg(n) : tr("-"));
  refreshInfoLabels();
  refreshPreview();
  refreshTextFields();
  if (m_syncEnabled) refreshActivePanelFromFrame();
  return true;
}

void ZtoryPanelNavigator::setActivePanel(int panelIdx, bool updateFrame) {
  const std::vector<PanelData> *pp = currentPanels();
  if (!pp) return;
  const auto &panels = *pp;
  if (panelIdx < 0 || panelIdx >= (int)panels.size()) return;

  m_panelIdx = panelIdx;
  int n = (int)panels.size();
  m_prevBtn->setEnabled(panelIdx > 0);
  m_nextBtn->setEnabled(panelIdx < n - 1);
  m_panelCountLabel->setText(tr("P %1 / %2").arg(panelIdx + 1).arg(n));

  refreshInfoLabels();
  refreshPreview();
  refreshTextFields();

  if (updateFrame) {
    TApp::instance()->getCurrentFrame()->setFrame(panels[panelIdx].startFrame);
  }
}

// Maps a position inside m_previewLabel to normalized 0-1 coords over the
// DISPLAYED pixmap (which is centered in the label and aspect-correct).
QPointF ZtoryPanelNavigator::normalizedPreviewPos(const QPoint &labelPos) const {
  // Do NOT use QLabel::pixmap(): its signature differs across the Qt builds
  // we target (pointer vs by-value — broke the Windows CI twice). The label
  // always shows m_cachedPreview scaled into the label keeping aspect ratio,
  // so the displayed logical size can be derived from the cache directly.
  if (m_cachedPreview.isNull()) return QPointF(0.5, 0.5);
  QSizeF logical(m_cachedPreview.size());
  logical.scale(QSizeF(m_previewLabel->size()), Qt::KeepAspectRatio);
  QPointF origin((m_previewLabel->width() - logical.width()) / 2.0,
                 (m_previewLabel->height() - logical.height()) / 2.0);
  if (logical.width() <= 0 || logical.height() <= 0) return QPointF(0.5, 0.5);
  return QPointF(
      qBound(0.0, (labelPos.x() - origin.x()) / logical.width(), 1.0),
      qBound(0.0, (labelPos.y() - origin.y()) / logical.height(), 1.0));
}

// Live drag feedback: redraw the cached preview with the in-progress gizmo
// (editing=true → sun glyph + beam + readout, like the Board rubber-band).
void ZtoryPanelNavigator::drawLightRubberBand() {
  if (m_cachedPreview.isNull()) return;
  qreal dpr = 1.0;
  if (QWindow *win = window()->windowHandle()) dpr = win->devicePixelRatio();
  QPixmap scaled = m_cachedPreview;
  scaled.setDevicePixelRatio(1.0);
  scaled = scaled.scaled(m_previewLabel->size() * dpr, Qt::KeepAspectRatio,
                         Qt::SmoothTransformation);
  scaled.setDevicePixelRatio(dpr);
  QPainter p(&scaled);
  QString color = QSettings().value("Ztoryc/LightColor", "#FFC34D").toString();
  ztoryDrawLightGizmo(p, scaled.width() / dpr, scaled.height() / dpr,
                      m_lightDragTail.x(), m_lightDragTail.y(),
                      m_lightDragTip.x(), m_lightDragTip.y(),
                      m_lightDragDepth, m_lightDragSpread, QColor(color),
                      /*editing=*/true);
  p.end();
  m_previewLabel->setPixmap(scaled);
}

// Writes the placed/removed gizmo into ZtoryModel and notifies — the Board
// re-bakes the thumbnail via shotDataChanged; the scene is modified and ⌘S
// writes the .ztoryc (step 3b).
void ZtoryPanelNavigator::commitLightEdit(bool remove) {
  if (!hasValidShot()) return;
  auto &panels = ZtoryModel::instance()->shot(m_shotIdx).panels;
  if (m_panelIdx < 0 || m_panelIdx >= (int)panels.size()) return;
  PanelData &pd = panels[m_panelIdx];
  if (remove) {
    if (!pd.hasLight) return;
    pd.hasLight = false;
  } else {
    pd.hasLight    = true;
    pd.lightTailX  = m_lightDragTail.x();
    pd.lightTailY  = m_lightDragTail.y();
    pd.lightTipX   = m_lightDragTip.x();
    pd.lightTipY   = m_lightDragTip.y();
    pd.lightDepth  = m_lightDragDepth;
    pd.lightSpread = m_lightDragSpread;
    pd.lightColor  = QSettings().value("Ztoryc/LightColor", "#FFC34D").toString();
  }
  ZtoryModel::instance()->markShotDocumentDirty();
  emit ZtoryModel::instance()->shotDataChanged(m_shotIdx);
  refreshPreview();
}

bool ZtoryPanelNavigator::eventFilter(QObject *obj, QEvent *e) {
  if (obj == m_previewLabel && m_lightEditBtn && m_lightEditBtn->isChecked()) {
    switch (e->type()) {
    case QEvent::MouseButtonPress: {
      auto *me = static_cast<QMouseEvent *>(e);
      if (me->button() == Qt::LeftButton) {
        m_lightDragging  = true;
        m_lightDragDepth = 0.0;
        m_lightDragTail = m_lightDragTip = normalizedPreviewPos(me->pos());
        return true;
      }
      if (me->button() == Qt::RightButton) {
        commitLightEdit(/*remove=*/true);
        return true;
      }
      break;
    }
    case QEvent::MouseMove:
      if (m_lightDragging) {
        m_lightDragTip = normalizedPreviewPos(
            static_cast<QMouseEvent *>(e)->pos());
        drawLightRubberBand();
        return true;
      }
      break;
    case QEvent::MouseButtonRelease:
      if (m_lightDragging &&
          static_cast<QMouseEvent *>(e)->button() == Qt::LeftButton) {
        m_lightDragging = false;
        QPointF d = m_lightDragTip - m_lightDragTail;
        if (std::hypot(d.x() * m_previewLabel->width(),
                       d.y() * m_previewLabel->height()) >= 12.0)
          commitLightEdit(/*remove=*/false);
        else
          refreshPreview();  // discard the rubber-band
        return true;
      }
      break;
    case QEvent::Wheel:
      if (m_lightDragging) {
        auto *we = static_cast<QWheelEvent *>(e);
        if (we->modifiers() & Qt::ShiftModifier)
          m_lightDragSpread = qBound(12.0,
              m_lightDragSpread + (we->angleDelta().y() > 0 ? 3.0 : -3.0), 90.0);
        else
          m_lightDragDepth = qBound(-1.0,
              m_lightDragDepth + (we->angleDelta().y() > 0 ? 0.1 : -0.1), 1.0);
        drawLightRubberBand();
        return true;
      }
      break;
    default:
      break;
    }
  }
  return TPanel::eventFilter(obj, e);
}

void ZtoryPanelNavigator::refreshPreview() {
  if (m_ext) {
    // The export's storyboard frame for this panel: frame k+1 of the level.
    QPixmap px;
    if (m_panelIdx >= 0 && m_panelIdx < m_extPanelFiles.size() &&
        !m_extPanelFiles[m_panelIdx].isEmpty())
      px.load(m_extPanelFiles[m_panelIdx]);
    // Framed by the shot's camera at the panel's first frame: the image's
    // pixels → its column's stage space (centred, y up) → the camera rect.
    if (!px.isNull() && m_panelIdx < m_extPanelCams.size() &&
        m_extPanelCams[m_panelIdx].ok) {
      const ExtPanelCam &pc = m_extPanelCams[m_panelIdx];
      const int outW = 1280, outH = qMax(1, qRound(outW / pc.aspect));
      const double k = pc.pxPerUnit;
      const TAffine pixToStage(1.0 / k, 0, -px.width() / (2 * k), 0, -1.0 / k,
                               px.height() / (2 * k));
      const TAffine camN(pc.m[0], pc.m[1], pc.m[2], pc.m[3], pc.m[4], pc.m[5]);
      const TAffine t = TScale(outW, outH) * camN * pixToStage;
      QPixmap framed(outW, outH);
      framed.fill(Qt::white);
      QPainter p(&framed);
      p.setRenderHint(QPainter::SmoothPixmapTransform);
      p.setTransform(QTransform(t.a11, t.a21, t.a12, t.a22, t.a13, t.a23));
      p.drawPixmap(0, 0, px);
      p.end();
      px = framed;
    }
    if (px.isNull() && !m_extThumb.isEmpty()) px.load(m_extThumb);
    if (px.isNull()) {
      m_previewLabel->setPixmap(QPixmap());
      m_previewLabel->setText(m_extProblem.isEmpty()
                                  ? tr("(no storyboard image)")
                                  : m_extProblem);
      return;
    }
    qreal dpr = 1.0;
    if (QWindow *win = window()->windowHandle()) dpr = win->devicePixelRatio();
    QSize avail = m_previewLabel->size();
    if (avail.isEmpty()) avail = QSize(320, 180);
    px = px.scaled(avail * dpr, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    px.setDevicePixelRatio(dpr);
    m_cachedPreview = px;
    m_previewLabel->setPixmap(px);
    return;
  }
  if (!hasValidShot()) return;
  const auto &shot = ZtoryModel::instance()->shot(m_shotIdx);
  if (m_panelIdx >= (int)shot.panels.size()) return;

  // Logical size of the preview label (may be 0 before first layout pass).
  QSize avail = m_previewLabel->size();
  if (avail.isEmpty()) avail = QSize(320, 180);

  // Device pixel ratio — use the top-level window's handle; windowHandle() on
  // a child widget returns nullptr, so we walk up to window().
  qreal dpr = 1.0;
  if (QWindow *win = window()->windowHandle())
    dpr = win->devicePixelRatio();

  // Fit the render size to the CAMERA aspect inside the available label area.
  // Rendering at the raw label size stretched the frame to the panel's
  // arbitrary proportions (image "too big" / wrong aspect on resize); the
  // Board never had the issue because its labels are hard-locked to 16:9.
  TApp *app = TApp::instance();
  ToonzScene *scene = app->getCurrentScene()->getScene();
  double aspect = 16.0 / 9.0;
  if (scene && scene->getCurrentCamera()) {
    TDimension res = scene->getCurrentCamera()->getRes();
    if (res.lx > 0 && res.ly > 0) aspect = (double)res.lx / res.ly;
  }
  QSize fit(avail.width(), qMax(1, qRound(avail.width() / aspect)));
  if (fit.height() > avail.height())
    fit = QSize(qMax(1, qRound(avail.height() * aspect)), avail.height());
  // Physical pixel size, capped at 1280 wide (proportionally) so very large
  // panels don't trigger a slow full-resolution render.
  QSize physSize = fit * dpr;
  if (physSize.width() > 1280)
    physSize = QSize(1280, qMax(1, qRound(1280.0 / aspect)));
  QPixmap px;
  if (scene) {
    TXsheet *xsh = scene->getChildStack()->getTopXsheet();
    int col = shot.xsheetColumn;
    TXshChildLevel *cl = nullptr;
    if (xsh) {
      for (int r = 0; r <= xsh->getFrameCount(); r++) {
        TXshCell cell = xsh->getCell(r, col);
        if (!cell.isEmpty() && cell.m_level && cell.m_level->getChildLevel()) {
          cl = cell.m_level->getChildLevel();
          break;
        }
      }
    }
    if (cl) {
      // Same render path as the Board thumbnails: backed-out camera-move
      // framing + rectangles/letters overlay, then the light gizmo.
      int moveOrdinal = 0;
      for (int k = 0; k < m_panelIdx && k < (int)shot.panels.size(); k++)
        if (shot.panels[k].cameraMoveType != PanelData::CamNone) moveOrdinal++;
      bool showCamLabel =
          QSettings().value("Ztoryc/ShowCamMoveType", true).toBool();
      px = ztoryRenderPanelPreview(cl->getXsheet(), shot.panels[m_panelIdx],
                                   physSize.width(), physSize.height(),
                                   moveOrdinal, showCamLabel, 0,
                                   QString::fromStdWString(cl->getName()));
      // Tag with DPR so Qt maps the physical pixels back to logical coordinates.
      px.setDevicePixelRatio(dpr);
      if (QSettings().value("Ztoryc/ShowLightDirection", true).toBool())
        ztoryApplyLightOverlay(px, shot.panels[m_panelIdx]);
    }
  }

  // Helper: fit a HiDPI-tagged pixmap into the label without upscaling.
  // The pixmap's logical size (physSize / dpr ≈ avail) fills the label exactly.
  auto display = [&](const QPixmap &src) {
    // If the cached pixmap has the wrong physical size (e.g. panel was resized),
    // scale it smoothly rather than showing a blurry upscale.
    QSize srcPhys = src.size();  // physical pixels, ignoring DPR tag
    if (srcPhys != physSize) {
      QPixmap rescaled = src;
      rescaled.setDevicePixelRatio(1.0);
      rescaled = rescaled.scaled(physSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
      rescaled.setDevicePixelRatio(dpr);
      m_previewLabel->setPixmap(rescaled);
    } else {
      m_previewLabel->setPixmap(src);
    }
  };

  if (!px.isNull()) {
    m_cachedPreview = px;
    display(px);
  } else if (!m_cachedPreview.isNull()) {
    display(m_cachedPreview);
  } else {
    QString lbl = shot.panels[m_panelIdx].panelLabel;
    m_previewLabel->setText(lbl.isEmpty() ? tr("(no preview)") : lbl);
  }
}

void ZtoryPanelNavigator::showEvent(QShowEvent *e) {
  TPanel::showEvent(e);
  syncFromScene();
}

void ZtoryPanelNavigator::resizeEvent(QResizeEvent *e) {
  TPanel::resizeEvent(e);
  if (!hasShot()) return;
  // Cheap immediate feedback: rescale the cached pixmap (keeps aspect), then
  // re-render at the new resolution only after the resize burst settles —
  // refreshPreview() does a full sub-scene render and lagged on every tick.
  if (!m_cachedPreview.isNull()) {
    qreal dpr = 1.0;
    if (QWindow *win = window()->windowHandle()) dpr = win->devicePixelRatio();
    QPixmap scaled = m_cachedPreview;
    scaled.setDevicePixelRatio(1.0);
    scaled = scaled.scaled(m_previewLabel->size() * dpr, Qt::KeepAspectRatio,
                           Qt::SmoothTransformation);
    scaled.setDevicePixelRatio(dpr);
    m_previewLabel->setPixmap(scaled);
  }
  if (!m_resizeRenderTimer) {
    m_resizeRenderTimer = new QTimer(this);
    m_resizeRenderTimer->setSingleShot(true);
    m_resizeRenderTimer->setInterval(250);
    connect(m_resizeRenderTimer, &QTimer::timeout, this, [this]() {
      if (hasShot()) refreshPreview();
    });
  }
  m_resizeRenderTimer->start();
}

void ZtoryPanelNavigator::refreshTextFields() {
  const std::vector<PanelData> *pp = currentPanels();
  if (!pp) return;
  const auto &panels = *pp;
  if (m_panelIdx >= (int)panels.size()) {
    if (m_ext) {
      m_blockSignals = true;
      m_dialogField->clear();
      m_actionField->clear();
      m_notesField->clear();
      m_blockSignals = false;
    }
    return;
  }

  m_blockSignals = true;
  const PanelData &pd = panels[m_panelIdx];
  m_dialogField->setPlainText(pd.dialog);
  refreshSpeakersLabel();
  m_actionField->setPlainText(pd.action);
  m_notesField->setPlainText(pd.notes);
  m_blockSignals = false;
}

void ZtoryPanelNavigator::refreshInfoLabels() {
  if (m_ext) {
    ZtoryModel *m = ZtoryModel::instance();
    const int fps = m->fps() > 0 ? m->fps() : 24;
    const int n   = (int)m_extPanels.size();
    m_headerLabel->setText(
        tr("%1  -  %2 panels  (storyboard, read-only)").arg(m_extLabel).arg(n));
    if (m_panelIdx >= 0 && m_panelIdx < n) {
      const PanelData &pd = m_extPanels[m_panelIdx];
      m_panelInfoLabel->setText(tr("%1  -  %2f / %3s")
                                    .arg(pd.panelLabel)
                                    .arg(pd.duration)
                                    .arg((double)pd.duration / fps, 0, 'f', 2));
    } else
      m_panelInfoLabel->setText(tr("-"));
    int total = 0;
    for (const PanelData &pd : m_extPanels) total += pd.duration;
    m_shotInfoLabel->setText(
        tr("Total: %1f / %2s").arg(total).arg((double)total / fps, 0, 'f', 2));
    return;
  }
  if (!hasValidShot()) return;
  ZtoryModel *m = ZtoryModel::instance();
  const ShotData &shot = m->shot(m_shotIdx);
  int n   = (int)shot.panels.size();
  int fps = m->fps() > 0 ? m->fps() : 24;

  // Header: full label (SQxxx_SHxxx if sequenced) + panel count
  m_headerLabel->setText(tr("%1  -  %2 panels")
    .arg(m->fullLabel(m_shotIdx))
    .arg(n));

  // Panel info: "P003 - 24f / 1.00s"
  if (m_panelIdx >= 0 && m_panelIdx < n) {
    const PanelData &pd = shot.panels[m_panelIdx];
    QString plabel = pd.panelLabel.isEmpty()
                       ? QString("P%1").arg(m_panelIdx + 1, 3, 10, QChar('0'))
                       : pd.panelLabel;
    double sec = (double)pd.duration / (double)fps;
    m_panelInfoLabel->setText(tr("%1  -  %2f / %3s")
                                .arg(plabel)
                                .arg(pd.duration)
                                .arg(sec, 0, 'f', 2));
  } else {
    m_panelInfoLabel->setText(tr("-"));
  }

  // Shot info: "Total: 96f / 4.00s"
  int total = shot.totalDuration();
  double secTot = (double)total / (double)fps;
  m_shotInfoLabel->setText(tr("Total: %1f / %2s")
                             .arg(total)
                             .arg(secTot, 0, 'f', 2));
}

void ZtoryPanelNavigator::refreshActivePanelFromFrame() {
  const std::vector<PanelData> *pp = currentPanels();
  if (!pp) return;
  const auto &panels = *pp;
  int frame = TApp::instance()->getCurrentFrame()->getFrame();
  for (int i = 0; i < (int)panels.size(); i++) {
    if (frame >= panels[i].startFrame &&
        frame < panels[i].startFrame + panels[i].duration) {
      if (i != m_panelIdx) setActivePanel(i, false);
      return;
    }
  }
}


// ---- ZtoryRightPanel ----

ZtoryRightPanel::ZtoryRightPanel(QWidget *parent)
    : TPanel(parent) {
  // No window title: the switcher row (SCRIPT | PALETTE) already labels this
  // composite panel — a title bar caption would just duplicate it. The title
  // bar strip itself is kept (drag handle for docking in custom rooms).
  setWindowTitle("");
  setPanelType("ZtoryRightPanel");

  QWidget *container = new QWidget(this);
  QVBoxLayout *lay   = new QVBoxLayout(container);
  lay->setContentsMargins(0, 0, 0, 0);
  lay->setSpacing(0);

  // Toggle bar
  QWidget *bar      = new QWidget(container);
  QHBoxLayout *barL = new QHBoxLayout(bar);
  barL->setContentsMargins(2, 2, 2, 2);
  barL->setSpacing(2);

  m_toggleBtn = new QToolButton(bar);
  m_toggleBtn->setText(tr("SCRIPT | PALETTE"));
  m_toggleBtn->setCheckable(true);
  m_toggleBtn->setChecked(false);
  m_toggleBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  m_toggleBtn->setFixedHeight(22);
  // Quiet brand colour, not the theme's saturated accent: the header was the
  // loudest thing on screen (UI review, 2026-10-20).
  m_toggleBtn->setStyleSheet(
      QString("QToolButton { background: %1; color: #E8E2E7; border: none;"
              " border-radius: 3px; font-weight: bold; }"
              "QToolButton:hover { background: %2; }")
          .arg(ZtoryTheme::panelHeader().name(),
               ZtoryTheme::panelHeader().lighter(125).name()));
  barL->addWidget(m_toggleBtn);

  m_linkBtn = new QToolButton(bar);
  m_linkBtn->setText(tr("🔗"));
  m_linkBtn->setCheckable(true);
  m_linkBtn->setChecked(ZtoryModel::instance()->sidePanelsLinked());
  m_linkBtn->setFixedSize(28, 22);
  barL->addWidget(m_linkBtn);
  lay->addWidget(bar);

  m_stack = new QStackedWidget(container);

  // ── Page 0: animatic mode ─────────────────────────────────────────────────
  QSplitter *animaticSplit = new QSplitter(Qt::Vertical, m_stack);

  // Script viewer
  ZtoryScriptView *scriptView = new ZtoryScriptView(animaticSplit);
  animaticSplit->addWidget(scriptView);

  // Record audio mic button bar
  QWidget *micBar     = new QWidget(animaticSplit);
  QHBoxLayout *micLay = new QHBoxLayout(micBar);
  micLay->setContentsMargins(4, 2, 4, 2);
  QToolButton *micBtn = new QToolButton(micBar);
  micBtn->setText(tr("🎙 Record Audio"));
  micBtn->setToolTip(tr("Open Audio Recording panel"));
  micBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  micBtn->setFixedHeight(26);
  micLay->addWidget(micBtn);
  animaticSplit->addWidget(micBar);

  // Script gets all space, mic bar stays compact
  animaticSplit->setStretchFactor(0, 1);
  animaticSplit->setStretchFactor(1, 0);

  m_stack->addWidget(animaticSplit);  // page 0

  lay->addWidget(m_stack, 1);
  setWidget(container);

  // Mic button → open AudioRecordingPopup (floating dialog, existing Tahoma2D command)
  connect(micBtn, &QToolButton::clicked, []() {
    CommandManager::instance()->execute(MI_AudioRecording);
  });

  // Manual toggle
  connect(m_toggleBtn, &QToolButton::toggled, this, [this](bool shotMode) {
    if (shotMode) showShotMode();
    else          showAnimaticMode();
  });

  connect(m_linkBtn, &QToolButton::toggled, this, [](bool on) {
    ZtoryModel::instance()->setSidePanelsLinked(on);
  });

  // Viewer-driven auto-switch
  connect(ZtoryModel::instance(), &ZtoryModel::shotActivatedForViewing,
          this, &ZtoryRightPanel::showShotMode);
  connect(ZtoryModel::instance(), &ZtoryModel::returnToViewerMainRequested,
          this, &ZtoryRightPanel::showAnimaticMode);
  connect(TApp::instance()->getCurrentXsheet(), &TXsheetHandle::xsheetSwitched,
          this, [this]() {
    if (m_stack->currentIndex() != 1) return;
    ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
    if (scene && scene->getChildStack()->getAncestorCount() == 0)
      showAnimaticMode();
  });
}

void ZtoryRightPanel::showAnimaticMode() {
  if (!ZtoryModel::instance()->sidePanelsLinked()) return;
  m_stack->setCurrentIndex(0);
  m_toggleBtn->blockSignals(true);
  m_toggleBtn->setChecked(false);
  m_toggleBtn->setText(tr("SCRIPT | PALETTE"));
  m_toggleBtn->blockSignals(false);
}

void ZtoryRightPanel::showShotMode(int /*col*/) {
  if (!ZtoryModel::instance()->sidePanelsLinked()) return;
  // Lazy-create shot-mode panels on first activation
  if (!m_styleEditor) {
    QSplitter *shotSplit = new QSplitter(Qt::Vertical, m_stack);

    m_studioPalette = new StudioPaletteViewerPanel(shotSplit);
    m_studioPalette->getTitleBar()->hide();
    m_studioPalette->setEmbedded();
    shotSplit->addWidget(m_studioPalette);

    m_styleEditor = new StyleEditorPanel(shotSplit);
    m_styleEditor->getTitleBar()->hide();
    m_styleEditor->setEmbedded();
    shotSplit->addWidget(m_styleEditor);

    m_levelPalette = new PaletteViewerPanel(shotSplit);
    m_levelPalette->getTitleBar()->hide();
    m_levelPalette->setEmbedded();
    shotSplit->addWidget(m_levelPalette);

    shotSplit->setStretchFactor(0, 3);
    shotSplit->setStretchFactor(1, 4);
    shotSplit->setStretchFactor(2, 3);

    m_stack->addWidget(shotSplit);  // page 1
  }
  // Defer the stack switch so the sub-scene palette is fully loaded before
  // PaletteViewer::showEvent → onPaletteSwitched → updateTabBar runs.
  // Showing the palette viewer before the palette handle is populated causes
  // a null-deref crash inside updateTabBar.
  QTimer::singleShot(0, this, [this]() {
    m_stack->setCurrentIndex(1);
    m_toggleBtn->blockSignals(true);
    m_toggleBtn->setChecked(true);
    m_toggleBtn->setText(tr("PALETTE | SCRIPT"));
    m_toggleBtn->blockSignals(false);
  });
}

// ---- ZtoryLeftPanel ----

ZtoryLeftPanel::ZtoryLeftPanel(QWidget *parent)
    : TPanel(parent) {
  // No window title: the switcher row (BOARD | XSHEET) already labels this
  // composite panel — see ZtoryRightPanel for rationale.
  setWindowTitle("");
  setPanelType("ZtoryLeftPanel");

  BoardRoomSettingsHost *container = new BoardRoomSettingsHost(this);
  QVBoxLayout *lay    = new QVBoxLayout(container);
  lay->setContentsMargins(0, 0, 0, 0);
  lay->setSpacing(0);

  // Toggle bar: [BOARD | XSHEET (checkable)] [🔗 link]
  QWidget *bar      = new QWidget(container);
  QHBoxLayout *barL = new QHBoxLayout(bar);
  barL->setContentsMargins(2, 2, 2, 2);
  barL->setSpacing(2);

  m_toggleBtn = new QToolButton(bar);
  m_toggleBtn->setText(tr("BOARD | XSHEET"));
  m_toggleBtn->setToolTip(tr("Toggle between Board (storyboard) and XSheet views"));
  m_toggleBtn->setCheckable(true);
  m_toggleBtn->setChecked(false);  // false = Board, true = XSheet
  m_toggleBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  m_toggleBtn->setFixedHeight(22);
  // Quiet brand colour, not the theme's saturated accent: the header was the
  // loudest thing on screen (UI review, 2026-10-20).
  m_toggleBtn->setStyleSheet(
      QString("QToolButton { background: %1; color: #E8E2E7; border: none;"
              " border-radius: 3px; font-weight: bold; }"
              "QToolButton:hover { background: %2; }")
          .arg(ZtoryTheme::panelHeader().name(),
               ZtoryTheme::panelHeader().lighter(125).name()));
  barL->addWidget(m_toggleBtn);

  m_linkBtn = new QToolButton(bar);
  m_linkBtn->setText(tr("🔗"));
  m_linkBtn->setToolTip(tr("Link to viewer toggle\n"
                            "When active, switches with the Animatic/Shot viewer"));
  m_linkBtn->setCheckable(true);
  m_linkBtn->setChecked(ZtoryModel::instance()->sidePanelsLinked());
  m_linkBtn->setFixedSize(28, 22);
  barL->addWidget(m_linkBtn);

  lay->addWidget(bar);

  // Stack: page 0 = Board, page 1 = XSheet (lazy)
  m_stack = new QStackedWidget(container);

  m_boardPanel = new StoryboardPanel(m_stack);
  m_boardPanel->getTitleBar()->hide();
  m_boardPanel->setEmbedded();  // prevents drag-to-float when inside ZtoryLeftPanel
  container->setBoard(m_boardPanel);  // its columns are saved with this room
  m_stack->addWidget(m_boardPanel);  // page 0

  lay->addWidget(m_stack, 1);
  setWidget(container);

  // Manual toggle button
  connect(m_toggleBtn, &QToolButton::toggled, this, [this](bool xsheetMode) {
    if (xsheetMode) {
      // Lazy-create XSheet panel on first switch
      if (!m_xsheetPanel) {
        m_xsheetPanel = new XsheetViewerPanel(m_stack);
        m_xsheetPanel->getTitleBar()->hide();
        m_xsheetPanel->setEmbedded();
        m_xsheetPanel->reset();
        m_stack->addWidget(m_xsheetPanel);  // page 1
      }
      m_stack->setCurrentIndex(1);
    } else {
      m_stack->setCurrentIndex(0);
    }
    m_toggleBtn->setText(xsheetMode ? tr("XSHEET | BOARD") : tr("BOARD | XSHEET"));
  });

  // Link button syncs state to ZtoryModel
  connect(m_linkBtn, &QToolButton::toggled, this, [](bool on) {
    ZtoryModel::instance()->setSidePanelsLinked(on);
  });

  // Viewer mode signals — only react when linked
  connect(ZtoryModel::instance(), &ZtoryModel::shotActivatedForViewing,
          this, &ZtoryLeftPanel::showShotMode);
  connect(ZtoryModel::instance(), &ZtoryModel::returnToViewerMainRequested,
          this, &ZtoryLeftPanel::showBoardMode);
  // Edge case: xsheet navigated back to main by any path
  connect(TApp::instance()->getCurrentXsheet(), &TXsheetHandle::xsheetSwitched,
          this, [this]() {
    updateMainLock();
    if (m_stack->currentIndex() != 1) return;
    ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
    if (scene && scene->getChildStack()->getAncestorCount() == 0)
      showBoardMode();
  });
  connect(TApp::instance()->getCurrentScene(), &TSceneHandle::sceneSwitched,
          this, [this]() { updateMainLock(); });
  QTimer::singleShot(0, this, [this]() { updateMainLock(); });
}

void ZtoryLeftPanel::updateMainLock() {
  const bool locked = ZtoryMainGate::isStoryboardMain();
  if (locked) {
    // On the Board whether or not the panels are linked to the viewer.
    m_stack->setCurrentIndex(0);
    m_toggleBtn->blockSignals(true);
    m_toggleBtn->setChecked(false);
    // Only «BOARD»: there is nothing to switch to here (Franco, 2026-10-20).
    m_toggleBtn->setText(tr("BOARD"));
    m_toggleBtn->blockSignals(false);
  } else if (!m_toggleBtn->isEnabled()) {
    // Just entered a shot: the toggle is back, labelled by the page shown.
    m_toggleBtn->setText(m_stack->currentIndex() == 1 ? tr("XSHEET | BOARD")
                                                       : tr("BOARD | XSHEET"));
  }
  m_toggleBtn->setEnabled(!locked);
  m_toggleBtn->setToolTip(
      locked ? tr("In the Animatic the Board is shown: the shots are managed "
                  "from the Animatic and the Board.\nThe XSheet is available "
                  "inside a shot.")
             : tr("Toggle between Board (storyboard) and XSheet views"));
}

void ZtoryLeftPanel::showBoardMode() {
  if (!ZtoryModel::instance()->sidePanelsLinked()) return;
  m_stack->setCurrentIndex(0);
  m_toggleBtn->blockSignals(true);
  m_toggleBtn->setChecked(false);
  m_toggleBtn->setText(tr("BOARD | XSHEET"));
  m_toggleBtn->blockSignals(false);
  updateMainLock();  // back in the Animatic: only «BOARD»
}

void ZtoryLeftPanel::showShotMode(int /*col*/) {
  if (!ZtoryModel::instance()->sidePanelsLinked()) return;
  if (!m_xsheetPanel) {
    m_xsheetPanel = new XsheetViewerPanel(m_stack);
    m_xsheetPanel->getTitleBar()->hide();
    m_xsheetPanel->setEmbedded();
    m_xsheetPanel->reset();
    m_stack->addWidget(m_xsheetPanel);  // page 1
  }
  m_stack->setCurrentIndex(1);
  m_toggleBtn->blockSignals(true);
  m_toggleBtn->setChecked(true);
  m_toggleBtn->setText(tr("XSHEET | BOARD"));
  m_toggleBtn->blockSignals(false);
}

// ---- ZtoryAnimaticViewerPanel ----

// Persist visible-parts (toolbars) of the embedded viewers — see definitions
// below. Forward-declared so the constructor can restore them.
static void ztoryLoadViewerParts(BaseViewerPanel *v, const char *group);
static void ztorySaveViewerParts(BaseViewerPanel *v, const char *group);

ZtoryAnimaticViewerPanel::ZtoryAnimaticViewerPanel(QWidget *parent)
    : TPanel(parent) {
  setWindowTitle("Ztory Viewer");

  // Container: back button (top, hidden in animatic mode) + stacked viewer (below)
  QWidget *container = new QWidget(this);
  QVBoxLayout *lay   = new QVBoxLayout(container);
  lay->setContentsMargins(0, 0, 0, 0);
  lay->setSpacing(0);

  // Top bar: [← Back to Animatic (expanding)] [🔗 link side panels (fixed)]
  // The whole bar is hidden in animatic mode and shown in shot mode.
  QWidget *topBar   = new QWidget(container);
  QHBoxLayout *barLay = new QHBoxLayout(topBar);
  barLay->setContentsMargins(0, 0, 0, 0);
  barLay->setSpacing(2);

  // Where you are is said by the panel title and the xsheet's path
  // («Animatic / sh020»); this stays the plain way back (Franco, 2026-10-18).
  m_backBtn = new QToolButton(topBar);
  m_backBtn->setText(tr("← Back to Animatic"));
  m_backBtn->setToolTip(tr("Return to Animatic viewer and close sub-scene"));
  m_backBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  m_backBtn->setFixedHeight(22);
  // In the inside-shot yellow, as «sh030» in the xsheet's path (Franco,
  // 2026-10-20): the way out reads as part of the same signal.
  m_backBtn->setStyleSheet(
      QString("QToolButton { color: %1; font-weight: bold; }")
          .arg(ZtoryMainGate::kInsideShotColor));
  barLay->addWidget(m_backBtn);

  m_linkBtn = new QToolButton(topBar);
  m_linkBtn->setText(tr("🔗"));
  m_linkBtn->setToolTip(tr("Link side panels to viewer toggle\n"
                            "When active, Board/Xsheet and other panels\n"
                            "switch automatically with the viewer"));
  m_linkBtn->setCheckable(true);
  m_linkBtn->setChecked(ZtoryModel::instance()->sidePanelsLinked());
  m_linkBtn->setFixedSize(28, 22);
  barLay->addWidget(m_linkBtn);

  m_topBar = topBar;
  m_topBar->hide();  // hidden until user enters a shot
  lay->addWidget(m_topBar);

  // QStackedWidget: page 0 = animatic viewer (always present),
  // page 1 = shot viewer (created lazily on first enterShotMode call).
  m_stack = new QStackedWidget(container);

  m_viewer = new ZtoryAnimaticViewer(m_stack);
  m_viewer->setMinimumHeight(120);
  m_stack->addWidget(m_viewer);  // index 0
  // Embedded viewer: the room can't serialise its parts → restore them here.
  ztoryLoadViewerParts(m_viewer, "ZtoryAnimaticViewerParts");

  lay->addWidget(m_stack, 1);
  setWidget(container);

  // Title bar buttons for the animatic viewer.
  m_viewer->initializeAnimaticTitleBar(getTitleBar());

  // Track the shared view-mode selection (Camera Stand / Camera View) so it can
  // be re-applied to whichever viewer becomes active on an animatic↔shot switch.
  if (auto *bs = m_viewer->referenceModeButtonSet())
    connect(bs, &TPanelTitleBarButtonSet::selected, this,
            [this](int id) { m_currentRefMode = id; });

  // Symmetry and perspective grid buttons — only meaningful in shot edit mode.
  // Created here (hidden) so they share the panel title bar; shown/hidden by
  // enterShotMode() / restoreAnimaticButtons().
  auto makeOverlayBtn = [&](int x, const QString &icon, const QString &tip,
                             const char *actionId) -> TPanelTitleBarButton * {
    auto *btn = new TPanelTitleBarButton(getTitleBar(), getIconPath(icon));
    btn->setToolTip(tr(tip.toUtf8().constData()));
    getTitleBar()->add(QPoint(x, 0), btn);
    connect(btn, SIGNAL(toggled(bool)),
            CommandManager::instance()->getAction(actionId), SLOT(trigger()));
    connect(CommandManager::instance()->getAction(actionId),
            SIGNAL(triggered(bool)), btn, SLOT(setPressed(bool)));
    // the switch is shared with the other viewers: start from its state
    btn->setPressed(
        CommandManager::instance()->getAction(actionId)->isChecked());
    btn->hide();
    return btn;
  };
  m_overlayButtons.append(makeOverlayBtn(-219, "pane_symmetry",    "Show Symmetry Guide",    MI_ShowSymmetryGuide));
  m_overlayButtons.append(makeOverlayBtn(-198, "pane_perspective", "Show Perspective Grids", MI_ShowPerspectiveGrids));
  // What the grids switch shows, as in the other viewers (viewerpane.cpp)
  {
    auto *guidesBtn = new TPanelTitleBarButtonForGuides(
        getTitleBar(), getIconPath("pane_more"));
    guidesBtn->setToolTip(tr("Perspective Grids Settings"));
    getTitleBar()->add(QPoint(-177, 0), guidesBtn);
    connect(guidesBtn, &TPanelTitleBarButtonForGuides::updateViewer, this,
            [this]() {
              if (m_shotViewer && m_shotViewer->sceneViewer())
                m_shotViewer->sceneViewer()->update();
            });
    guidesBtn->hide();
    m_overlayButtons.append(guidesBtn);
  }

  // Fit to Window, the same icon as the timeline's Fit All: one click, not a
  // toggle. Acts on whichever viewer is showing, animatic or shot (Franco,
  // 2026-10-19).
  {
    auto *fitBtn = new TPanelTitleBarButton(getTitleBar(),
                                            getIconPath("pane_fit"));
    fitBtn->setToolTip(tr("Fit to Window"));
    getTitleBar()->add(QPoint(-250, 0), fitBtn);
    connect(fitBtn, &TPanelTitleBarButton::toggled, this, [this, fitBtn]() {
      fitBtn->setPressed(false);
      BaseViewerPanel *v = m_viewer;
      if (m_stack->currentIndex() == 1 && m_shotViewer) v = m_shotViewer;
      if (v && v->sceneViewer()) v->sceneViewer()->fitToCamera();
    });
  }

  // The CommandManager action toggling alone is not enough — the tool object must
  // also be notified via setGuideEnabled() (normally done in onSymmetryGuideToggled,
  // which is only wired in viewers that call initializeTitleBar()).  Mirror that
  // call here so symmetry/perspective drawing works in shot edit mode.
  connect(CommandManager::instance()->getAction(MI_ShowSymmetryGuide),
          &QAction::triggered, this, [](bool on) {
    SymmetryTool *t = dynamic_cast<SymmetryTool *>(
        TTool::getTool(T_Symmetry, TTool::RasterImage));
    if (t) t->setGuideEnabled(on);
  });
  connect(CommandManager::instance()->getAction(MI_ShowPerspectiveGrids),
          &QAction::triggered, this, [](bool on) {
    PerspectiveTool *t = dynamic_cast<PerspectiveTool *>(
        TTool::getTool(T_PerspectiveGrid, TTool::RasterImage));
    if (t) t->setGuideEnabled(on);
  });

  // Back button → return to animatic mode.
  connect(m_backBtn, &QToolButton::clicked,
          this, &ZtoryAnimaticViewerPanel::returnToAnimaticMode);

  // Link button → persist the linked state in ZtoryModel.
  connect(m_linkBtn, &QToolButton::toggled, this, [](bool on) {
    ZtoryModel::instance()->setSidePanelsLinked(on);
  });

  // Model signals: double-click anywhere (board or timeline) triggers enterShotMode;
  // any "back to main" request triggers returnToAnimaticMode.
  connect(ZtoryModel::instance(), &ZtoryModel::shotActivatedForViewing,
          this, &ZtoryAnimaticViewerPanel::enterShotMode);
  connect(ZtoryModel::instance(), &ZtoryModel::returnToViewerMainRequested,
          this, &ZtoryAnimaticViewerPanel::returnToAnimaticMode);

  // Edge case: user navigates back to main xsheet via any path other than the
  // back button (e.g., double-click on empty area in the Board panel, or
  // MI_CloseChild from keyboard/menu).  When we detect the xsheet switched back
  // to main level (ancestorCount == 0) while we are in shot view, auto-return.
  connect(TApp::instance()->getCurrentXsheet(), &TXsheetHandle::xsheetSwitched,
          this, [this]() {
    if (m_stack->currentIndex() == 1) {
      ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
      if (scene && scene->getChildStack()->getAncestorCount() == 0) {
        // Xsheet returned to main level via any path — restore button routing
        // before hiding the shot viewer (same cleanup as returnToAnimaticMode).
        restoreAnimaticButtons();
        m_stack->setCurrentIndex(0);
        m_topBar->hide();
      }
    }
    updateTitle();
  });

  // Keep the title in sync with shot-data updates (e.g. shot/sequence relabel).
  connect(ZtoryModel::instance(), &ZtoryModel::shotDataChanged,
          this, [this](int){ updateTitle(); });
  connect(ZtoryModel::instance(), &ZtoryModel::modelReset,
          this, &ZtoryAnimaticViewerPanel::updateTitle);
  connect(TApp::instance()->getCurrentScene(), &TSceneHandle::sceneSwitched,
          this, &ZtoryAnimaticViewerPanel::updateTitle);

  // Deferred: the factory calls setWindowTitle("Ztoryc Viewer") right after
  // constructing us, which would reset our title. Running updateTitle() on the
  // next event-loop tick guarantees it wins over the factory's hardcoded string.
  QTimer::singleShot(0, this, &ZtoryAnimaticViewerPanel::updateTitle);
}

void ZtoryAnimaticViewerPanel::updateTitle() {
  TApp *app = TApp::instance();
  ToonzScene *scene = (app && app->getCurrentScene()) ? app->getCurrentScene()->getScene() : nullptr;
  QString title, accent;
  if (!scene) {
    title = tr("Animatic");
  } else {
    auto *cs = scene->getChildStack();
    if (!cs || cs->getAncestorCount() == 0) {
      // Animatic (main xsheet) mode — show "Animatic - <scene name>"
      QString sceneName = QString::fromStdWString(scene->getSceneName());
      if (sceneName.isEmpty()) sceneName = tr("Untitled");
      title = tr("Animatic - %1").arg(sceneName);
    } else {
      // Shot editing — show full label (sequence + shot)
      AncestorNode *node = cs->getAncestorInfo(0);
      int si = node ? ZtoryModel::instance()->shotIndexForCol(node->m_col) : -1;
      QString shot = si >= 0 ? ZtoryModel::instance()->fullLabel(si) : tr("Shot");
      // Deeper sub-scenes inside the shot: their names follow, as a path.
      for (int a = 1; a < cs->getAncestorCount(); a++)
        if (AncestorNode *n = cs->getAncestorInfo(a))
          if (n->m_cl.getPointer())
            shot += " › " + QString::fromStdWString(n->m_cl->getName());
      title = tr("Animatic / %1").arg(shot);
      accent = shot;
    }
  }
  // The shot's name drawn in the inside-shot yellow (TPanelTitleBar).
  setProperty("ztoryTitleAccent", accent);
  setProperty("ztoryTitleAccentColor", QString(ZtoryMainGate::kInsideShotColor));
  setWindowTitle(title);
  // TPanel propagates window title to its title bar widget; force a refresh.
  if (getTitleBar()) getTitleBar()->update();
}

// The shot-drawing viewer is a ComboViewerPanel embedded in m_stack, NOT a
// top-level room panel, so the room layout never serialises its visible-parts
// flags (toolbar / tool options / playbar / frame slider). Result: the user's
// choice to hide those toolbars in Ztoryc's drawing area was lost on every
// restart, unlike stock Tahoma where viewer panels persist these flags. Persist
// them ourselves in the app QSettings, mirroring BaseViewerPanel::save/load.
static void ztoryLoadViewerParts(BaseViewerPanel *v, const char *group) {
  if (!v) return;
  QSettings settings;
  settings.beginGroup(group);
  v->load(settings);  // no-op when nothing was saved yet (keeps defaults)
  settings.endGroup();
}

static void ztorySaveViewerParts(BaseViewerPanel *v, const char *group) {
  if (!v) return;
  QSettings settings;
  settings.beginGroup(group);
  v->save(settings);
  settings.endGroup();
}

ZtoryAnimaticViewerPanel::~ZtoryAnimaticViewerPanel() {
  // Persist toolbar/parts visibility of both embedded viewers on app close.
  ztorySaveViewerParts(m_shotViewer, "ZtoryShotViewerParts");
  ztorySaveViewerParts(m_viewer, "ZtoryAnimaticViewerParts");
}

void ZtoryAnimaticViewerPanel::enterShotMode(int /*col*/) {
  // Caller (onShotDoubleClicked / onEditShot) has already opened the sub-scene.
  // Here we only switch the viewer page, show the top bar, and (if linked)
  // switch the side panels to shot mode.
  if (!m_shotViewer) {
    m_shotViewer = new ComboViewerPanel(m_stack);
    m_shotViewer->setMinimumHeight(120);
    m_stack->addWidget(m_shotViewer);  // index 1
    // Double-click on the shot viewer returns to animatic mode,
    // mirroring the double-click-to-enter gesture.
    m_shotViewer->installEventFilter(this);
    // Restore the persisted toolbar visibility for the embedded drawing viewer.
    ztoryLoadViewerParts(m_shotViewer, "ZtoryShotViewerParts");
  }

  // Redirect title bar buttons (view mode + preview) from the animatic viewer
  // to the shot viewer so they control the visible panel.
  if (auto *bs = m_viewer->referenceModeButtonSet()) {
    disconnect(bs, SIGNAL(selected(int)), m_viewer->sceneViewer(), SLOT(setReferenceMode(int)));
    connect(bs, SIGNAL(selected(int)), m_shotViewer->sceneViewer(), SLOT(setReferenceMode(int)));
  }

  // Align the now-active shot viewer with the shared button selection so the
  // visible view always matches the pressed button (no toggling needed).
  m_shotViewer->sceneViewer()->setReferenceMode(m_currentRefMode);
  if (auto *pb = m_viewer->previewButton()) {
    disconnect(pb, SIGNAL(toggled(bool)), m_viewer, SLOT(enableFullPreview(bool)));
    connect(pb, SIGNAL(toggled(bool)), m_shotViewer, SLOT(enableFullPreview(bool)));
  }

  for (auto *btn : m_overlayButtons) btn->show();

  m_stack->setCurrentIndex(1);
  m_topBar->show();
}

bool ZtoryAnimaticViewerPanel::eventFilter(QObject *obj, QEvent *e) {
  // Double-click anywhere on the shot viewer exits shot mode —
  // mirrors the double-click-to-enter gesture on the board/timeline.
  if (m_shotViewer &&
      obj == m_shotViewer &&
      e->type() == QEvent::MouseButtonDblClick) {
    returnToAnimaticMode();
    return true;  // consume event
  }
  return TPanel::eventFilter(obj, e);
}

void ZtoryAnimaticViewerPanel::restoreAnimaticButtons() {
  // Re-route title bar buttons (view mode + preview) from shot viewer back to
  // the animatic viewer. Safe to call even if buttons were never rerouted —
  // disconnect() is a no-op when the connection doesn't exist.
  for (auto *btn : m_overlayButtons) btn->hide();
  if (!m_shotViewer) return;
  if (auto *bs = m_viewer->referenceModeButtonSet()) {
    disconnect(bs, SIGNAL(selected(int)), m_shotViewer->sceneViewer(), SLOT(setReferenceMode(int)));
    connect(bs, SIGNAL(selected(int)), m_viewer->sceneViewer(), SLOT(setReferenceMode(int)));
  }
  // Align the animatic viewer with the shared button selection (see enterShotMode).
  m_viewer->sceneViewer()->setReferenceMode(m_currentRefMode);
  if (auto *pb = m_viewer->previewButton()) {
    if (pb->isChecked()) pb->setPressed(false);
    disconnect(pb, SIGNAL(toggled(bool)), m_shotViewer, SLOT(enableFullPreview(bool)));
    connect(pb, SIGNAL(toggled(bool)), m_viewer, SLOT(enableFullPreview(bool)));
  }
}

void ZtoryAnimaticViewerPanel::returnToAnimaticMode() {
  restoreAnimaticButtons();

  // Persist the drawing-area toolbar visibility when leaving shot mode, so a
  // change made this session survives even without an app restart.
  ztorySaveViewerParts(m_shotViewer, "ZtoryShotViewerParts");

  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  if (scene) {
    while (scene->getChildStack()->getAncestorCount() > 0)
      CommandManager::instance()->execute("MI_CloseChild");
  }
  m_stack->setCurrentIndex(0);
  m_topBar->hide();
}

void ZtoryAnimaticViewerPanel::showEvent(QShowEvent *e) {
  TPanel::showEvent(e);
  // QStackedWidget manages visibility of the current page; no manual show() needed.
  updateTitle();
}

// ---- ZtoryStoryStripPanel ----

ZtoryStoryStripPanel::ZtoryStoryStripPanel(QWidget *parent)
    : TPanel(parent) {
  setWindowTitle("Ztory Story Strip");
  m_strip = new ZtoryStoryStrip(this);
  setWidget(m_strip);

  // Refresh when scene or xsheet changes
  connect(TApp::instance()->getCurrentScene(), &TSceneHandle::sceneSwitched,
          this, &ZtoryStoryStripPanel::refreshFromScene);
  connect(TApp::instance()->getCurrentXsheet(), &TXsheetHandle::xsheetChanged,
          this, [this]() {
    // Defer: xsheetChanged fires mid-import (xsheet not yet stable).
    // Calling IconGenerator::getIcon() synchronously here can trigger
    // PlasticDeformerStorage::process() with an uninitialized GL context → crash.
    QTimer::singleShot(0, this, [this]() {
      ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
      if (scene && scene->getChildStack()->getAncestorCount() == 0)
        refreshFromScene();
    });
  });
  // Highlight current column when column selection changes
  connect(TApp::instance()->getCurrentColumn(), &TColumnHandle::columnIndexSwitched,
          this, [this]() {
    m_strip->setCurrentCol(TApp::instance()->getCurrentColumn()->getColumnIndex());
  });
  // Clicking a shot in the strip selects its column
  connect(m_strip, &ZtoryStoryStrip::shotClicked,
          this, [](int col) {
    TApp::instance()->getCurrentColumn()->setColumnIndex(col);
  });
}

void ZtoryStoryStripPanel::refreshFromScene() {
  m_strip->refreshFromScene();
}

void ZtoryStoryStripPanel::showEvent(QShowEvent *e) {
  TPanel::showEvent(e);
  refreshFromScene();
}

// ---- ZtoryAnimaticPanel (timeline only) ----

ZtoryAnimaticPanel::ZtoryAnimaticPanel(QWidget *parent, bool switchEnabled)
    : TPanel(parent), m_switchEnabled(switchEnabled) {
  setWindowTitle(tr("Animatic"));
  setFocusPolicy(Qt::StrongFocus);

  // Keyboard shortcuts via qApp event filter (same approach as StoryboardPanel).
  // QShortcut + WidgetWithChildrenShortcut was unreliable because CommandManager's
  // ApplicationShortcut QActions consume Cmd+C/X/V/D before KeyPress arrives.
  // The event filter intercepts both ShortcutOverride (to claim the key) and
  // KeyPress (to dispatch the action).
  qApp->installEventFilter(this);

  QWidget *container = new QWidget(this);
  QVBoxLayout *lay = new QVBoxLayout(container);
  lay->setContentsMargins(0, 0, 0, 0);
  lay->setSpacing(0);

  m_ruler = new ZtoryAnimaticRuler(container);
  m_track = new ZtoryAnimaticTrack(container);
  connect(m_track, &ZtoryAnimaticTrack::lockedChanged, this, [](bool on) {
    bool &locked = ZtoryModel::instance()->shotDocumentState().animaticVideoLocked;
    if (locked == on) return;
    locked = on;
    TApp::instance()->getCurrentScene()->setDirtyFlag(true);
    if (StoryboardPanel *board = findBoardPanel()) board->refreshDurationLock();
  });

  // Toolbar
  QWidget *toolbar = new QWidget(container);
  toolbar->setFixedHeight(28);
  toolbar->setStyleSheet("background:#2a2a2a;");
  QHBoxLayout *tbLay = new QHBoxLayout(toolbar);
  tbLay->setContentsMargins(6, 2, 6, 2);
  tbLay->setSpacing(4);
  QLabel *zoomLabel = new QLabel(toolbar);
  zoomLabel->setPixmap(createQIcon("ztoryc_zoom").pixmap(16, 16));
  zoomLabel->setToolTip(tr("Zoom (pixels per frame)"));
  m_zoomSlider = new QSlider(Qt::Horizontal, toolbar);
  m_zoomSlider->setRange(2, 20000);  // 0.02–200 ppf (×100 scale)
  m_zoomSlider->setValue((int)(m_ppf * 100));
  m_zoomSlider->setMaximumWidth(160);
  m_zoomSlider->setToolTip("Zoom (pixels per frame)");

  // Fit All: zoom out to show the entire animatic in one view. Lives right
  // next to the zoom slider (left), since it is a zoom control, not a shot op.
  m_fitAllBtn = new QToolButton(toolbar);
  m_fitAllBtn->setIcon(createQIcon("ztoryc_fit_all"));
  m_fitAllBtn->setIconSize(QSize(20, 20));
  m_fitAllBtn->setFixedSize(28, 28);
  m_fitAllBtn->setToolTip(tr("Fit All — zoom to show the entire animatic (%1)").arg(trModKey("Ctrl+0")));
  m_fitAllBtn->setStyleSheet(
      "QToolButton{background:transparent;border:none;border-radius:4px;}"
      "QToolButton:hover{background:#555;}");

  tbLay->addWidget(zoomLabel);
  tbLay->addWidget(m_zoomSlider);
  tbLay->addWidget(m_fitAllBtn);
  tbLay->addSpacing(16);

  QToolButton *selectBtn = new QToolButton(toolbar);
  m_selectBtn            = selectBtn;
  selectBtn->setIcon(createQIcon("ztoryc_select"));
  selectBtn->setIconSize(QSize(20, 20));
  selectBtn->setFixedSize(28, 28);
  selectBtn->setToolTip(tr("Select  (S)\nClick to select shots, drag right edge to resize"));
  selectBtn->setCheckable(true);
  selectBtn->setStyleSheet("QToolButton{background:transparent;border:none;border-radius:4px;}QToolButton:hover{background:#555;}QToolButton:checked{background:#666;}");
  selectBtn->setChecked(true);

  QToolButton *trimBtn = new QToolButton(toolbar);
  m_trimBtn            = trimBtn;
  trimBtn->setIcon(createQIcon("ztoryc_trim"));
  trimBtn->setIconSize(QSize(20, 20));
  trimBtn->setFixedSize(28, 28);
  trimBtn->setToolTip(tr("Trim / Roll  (T)\nDrag seam between two shots to roll the edit point\nDrag last shot edge to ripple trim"));
  trimBtn->setCheckable(true);
  trimBtn->setStyleSheet("QToolButton{background:transparent;border:none;border-radius:4px;}QToolButton:hover{background:#555;}QToolButton:checked{background:#666;}");

  QToolButton *razorBtn = new QToolButton(toolbar);
  m_razorBtn            = razorBtn;
  razorBtn->setIcon(createQIcon("ztoryc_razor"));
  razorBtn->setIconSize(QSize(20, 20));
  razorBtn->setFixedSize(28, 28);
  razorBtn->setToolTip(tr("Razor  (C)\nClick to cut a shot at the cursor position\n"
                          "With the magnet on, the cut snaps to panel changes"));
  razorBtn->setCheckable(true);
  razorBtn->setStyleSheet("QToolButton{background:transparent;border:none;border-radius:4px;}QToolButton:hover{background:#555;}QToolButton:checked{background:#666;}");

  QToolButton *linkBtn = new QToolButton(toolbar);
  linkBtn->setIcon(createQIcon("ztoryc_av_link"));
  linkBtn->setIconSize(QSize(20, 20));
  linkBtn->setFixedSize(28, 28);
  linkBtn->setToolTip(tr("A/V Link"));
  linkBtn->setCheckable(true);
  linkBtn->setChecked(ZtoryModel::instance()->audioLinked());
  linkBtn->setStyleSheet("QToolButton{background:transparent;border:none;border-radius:4px;}QToolButton:hover{background:#555;}QToolButton:checked{background:#666;}");
  linkBtn->setToolTip("Link/Unlink audio and video tracks");
  linkBtn->setToolTip("Link/Unlink audio and video tracks");

  QToolButton *mergeBtn = new QToolButton(toolbar);
  mergeBtn->setIcon(createQIcon("ztoryc_merge"));
  mergeBtn->setIconSize(QSize(20, 20));
  mergeBtn->setFixedSize(28, 28);
  mergeBtn->setToolTip(tr("Merge Shots"));
  mergeBtn->setStyleSheet("QToolButton{background:transparent;border:none;border-radius:4px;}QToolButton:hover{background:#555;}QToolButton:checked{background:#666;}");
  mergeBtn->setToolTip("Merge selected shots into the first selected shot");

  QToolButton *addShotBtn = new QToolButton(toolbar);
  addShotBtn->setIcon(createQIcon("ztoryc_add_shot"));
  addShotBtn->setIconSize(QSize(20, 20));
  addShotBtn->setFixedSize(28, 28);
  addShotBtn->setToolTip(tr("Add Shot"));
  addShotBtn->setStyleSheet("QToolButton{background:transparent;border:none;border-radius:4px;}QToolButton:hover{background:#555;}QToolButton:checked{background:#666;}");

  connect(addShotBtn, &QToolButton::clicked,
          this, &ZtoryAnimaticPanel::onAddShot);

  // ── Delete — right next to Add (+ -), matching Board toolbar layout ──────
  auto makeAnimaticBtn = [&](const char *icon, const QString &tip) {
    QToolButton *btn = new QToolButton(toolbar);
    btn->setIcon(createQIcon(icon));
    btn->setIconSize(QSize(20, 20));
    btn->setFixedSize(28, 28);
    btn->setToolTip(tip);
    btn->setStyleSheet("QToolButton{background:transparent;border:none;border-radius:4px;}"
                       "QToolButton:hover{background:#555;}");
    return btn;
  };
  QToolButton *deleteBtn = makeAnimaticBtn("ztoryc_delete_shot", tr("Delete selected shots  (Del)"));
  connect(deleteBtn, &QToolButton::clicked, this, &ZtoryAnimaticPanel::onDeleteShots);

  // ── Copy / Clone / Paste ─────────────────────────────────────────────────
  auto makeAnimaticBtn2 = [&](const char *icon, const QString &tip) {
    QToolButton *btn = new QToolButton(toolbar);
    btn->setIcon(createQIcon(icon));
    btn->setIconSize(QSize(20, 20));
    btn->setFixedSize(28, 28);
    btn->setToolTip(tip);
    btn->setStyleSheet("QToolButton{background:transparent;border:none;border-radius:4px;}"
                       "QToolButton:hover{background:#555;}");
    return btn;
  };
  QToolButton *copyBtn  = makeAnimaticBtn2("ztoryc_copy",  tr("Copy selected shots  (%1)").arg(trModKey("Ctrl+C")));
  QToolButton *cloneBtn = makeAnimaticBtn2("ztoryc_clone", tr("Clone selected shots  (%1)").arg(trModKey("Ctrl+D")));
  QToolButton *pasteBtn = makeAnimaticBtn2("ztoryc_paste", tr("Paste shots  (%1)").arg(trModKey("Ctrl+V")));
  connect(copyBtn,  &QToolButton::clicked, this, &ZtoryAnimaticPanel::onCopyShots);
  connect(cloneBtn, &QToolButton::clicked, this, &ZtoryAnimaticPanel::onCloneShots);
  connect(pasteBtn, &QToolButton::clicked, this, &ZtoryAnimaticPanel::onPasteShots);

  // ── Toolbar order: shared SHOT OPS on the LEFT (so they fall under the
  // Board, which owns them in the default room), then EDITING / nav tools to
  // the right. Board↔Animatic dedup hides the duplicate set on the Board. ──
  tbLay->addWidget(addShotBtn);
  tbLay->addWidget(deleteBtn);
  tbLay->addWidget(mergeBtn);
  tbLay->addSpacing(8);
  tbLay->addWidget(copyBtn);
  tbLay->addWidget(cloneBtn);
  tbLay->addWidget(pasteBtn);
  tbLay->addSpacing(16);
  tbLay->addWidget(selectBtn);
  tbLay->addWidget(trimBtn);
  tbLay->addWidget(razorBtn);
  tbLay->addSpacing(8);
  tbLay->addWidget(linkBtn);
  tbLay->addSpacing(8);

  // Frame / Timecode toggle
  m_timecodeBtn = new QToolButton(toolbar);
  m_timecodeBtn->setText("TC");
  m_timecodeBtn->setCheckable(true);
  m_timecodeBtn->setFixedSize(32, 22);
  m_timecodeBtn->setToolTip(tr("Toggle between frame numbers and timecode (MM:SS:FF)"));
  m_timecodeBtn->setStyleSheet(
      "QToolButton{background:transparent;border:1px solid #555;border-radius:3px;"
      "color:#aaa;font-size:10px;font-weight:bold;}"
      "QToolButton:hover{background:#555;}"
      "QToolButton:checked{background:#3a6a9a;color:#fff;border-color:#5599cc;}");
  connect(m_timecodeBtn, &QToolButton::toggled, this, [this](bool on) {
    m_ruler->setShowTimecode(on);
  });
  tbLay->addWidget(m_timecodeBtn);
  tbLay->addSpacing(8);

  // Snap (magnet) toggle: snap dragged shot/audio edges to shot boundaries,
  // the playhead and other audio-segment edges.
  m_snapBtn = new QToolButton(toolbar);
  // Icon swaps automatically: base = magnet-off (snap disabled), _on = magnet
  // (snap enabled) — createQIcon picks the _on SVG for the checked state.
  m_snapBtn->setIcon(createQIcon("ztoryc_snap"));
  m_snapBtn->setIconSize(QSize(18, 18));
  m_snapBtn->setCheckable(true);
  m_snapBtn->setChecked(m_snapEnabled);
  m_snapBtn->setFixedSize(28, 28);
  m_snapBtn->setToolTip(tr("Snap (magnet) — snap dragged edges to shot "
                           "boundaries, the playhead and audio clip edges, "
                           "and the Razor to panel changes"));
  m_snapBtn->setStyleSheet(
      "QToolButton{background:transparent;border:none;border-radius:4px;}"
      "QToolButton:hover{background:#555;}"
      "QToolButton:checked{background:#3a6a9a;}");
  connect(m_snapBtn, &QToolButton::toggled, this, [this](bool on) {
    m_snapEnabled = on;
    updateSnapFrames();
  });
  tbLay->addWidget(m_snapBtn);
  tbLay->addSpacing(8);

  // Fit last panel: trimming a shot also stretches/shortens the last panel of
  // its sub-scene to the Out mark.  On by default, remembered between runs.
  m_fitLastPanel =
      QSettings().value("Ztoryc/Animatic/FitLastPanel", true).toBool();
  m_fitPanelBtn = new QToolButton(toolbar);
  m_fitPanelBtn->setIcon(createQIcon("ztoryc_fill_panel"));
  m_fitPanelBtn->setIconSize(QSize(18, 18));
  m_fitPanelBtn->setCheckable(true);
  m_fitPanelBtn->setChecked(m_fitLastPanel);
  m_fitPanelBtn->setFixedSize(28, 28);
  m_fitPanelBtn->setToolTip(
      tr("Fit Last Panel — trimming a shot also lengthens or shortens its "
         "last panel to the Out mark (only still frames are removed)"));
  m_fitPanelBtn->setStyleSheet(
      "QToolButton{background:transparent;border:none;border-radius:4px;}"
      "QToolButton:hover{background:#555;}"
      "QToolButton:checked{background:#3a6a9a;}");
  connect(m_fitPanelBtn, &QToolButton::toggled, this, [this](bool on) {
    m_fitLastPanel = on;
    QSettings().setValue("Ztoryc/Animatic/FitLastPanel", on);
  });
  tbLay->addWidget(m_fitPanelBtn);
  tbLay->addSpacing(8);

  // «Follow»: Board panel <-> playhead. The switch lives in ZtoryModel, shared
  // with the Board's own button — which the Board hides when this timeline is
  // docked in the same room, so the room shows ONE (updateZtoryToolbarDedup).
  {
    QToolButton *followBtn = new QToolButton(toolbar);
    followBtn->setIcon(createQIcon("ztoryc_follow"));
    followBtn->setIconSize(QSize(20, 20));
    followBtn->setFixedSize(28, 28);
    followBtn->setCheckable(true);
    followBtn->setChecked(ZtoryModel::instance()->followEnabled());
    followBtn->setToolTip(
        tr("Follow\nBoard and timeline follow each other: click a panel in "
           "the Board to put the playhead on it; move the playhead to "
           "highlight its panel in the Board."));
    followBtn->setStyleSheet(
        "QToolButton{background:transparent;border:none;border-radius:4px;}"
        "QToolButton:hover{background:#555;}"
        "QToolButton:checked{background:#c8703a;}");
    tbLay->addWidget(followBtn);
    connect(followBtn, &QToolButton::toggled, ZtoryModel::instance(),
            &ZtoryModel::setFollowEnabled);
    connect(ZtoryModel::instance(), &ZtoryModel::followChanged, followBtn,
            &QToolButton::setChecked);
    tbLay->addSpacing(8);
  }

  // Auto-match toggle: when ON, automatically syncs the animatic slot
  // duration to the sub-scene's drawing content whenever it changes.
  m_autoMatchBtn = new QToolButton(toolbar);
  m_autoMatchBtn->setIcon(createQIcon("ztoryc_automatch"));
  m_autoMatchBtn->setIconSize(QSize(20, 20));
  m_autoMatchBtn->setFixedSize(28, 28);
  m_autoMatchBtn->setCheckable(true);
  m_autoMatchBtn->setToolTip(tr("Auto Match Duration\nWhen enabled, the animatic slot automatically\nresizes to match the shot drawing content."));
  m_autoMatchBtn->setStyleSheet(
      "QToolButton{background:transparent;border:none;border-radius:4px;}"
      "QToolButton:hover{background:#555;}"
      "QToolButton:checked{background:#c8703a;}");
  tbLay->addWidget(m_autoMatchBtn);
  // Sync button ↔ ZtoryModel (shared state with ZtoryPanelNavigator)
  connect(m_autoMatchBtn, &QToolButton::toggled,
          ZtoryModel::instance(), &ZtoryModel::setAutoMatch);
  connect(ZtoryModel::instance(), &ZtoryModel::autoMatchChanged,
          m_autoMatchBtn, &QToolButton::setChecked);
  tbLay->addSpacing(12);
  tbLay->addStretch(1);

  // ── Export (far right): the Board toolbar is cramped while the timeline has
  // free space, so "Export Shots/Scene" and "Export Animatic" live here and
  // delegate to the sibling Board (PDF export stays on the Board). ──
  auto makeExportBtn = [&](const char *icon, const QString &tip) {
    QToolButton *b = new QToolButton(toolbar);
    b->setIcon(createQIcon(icon));
    b->setIconSize(QSize(20, 20));
    b->setFixedSize(28, 28);
    b->setToolTip(tip);
    b->setStyleSheet("QToolButton{background:transparent;border:none;border-radius:4px;}"
                     "QToolButton:hover{background:#555;}");
    return b;
  };
  QToolButton *exportShotsBtn =
      makeExportBtn("ztoryc_export_shots", tr("Export Shots as TNZ"));
  QToolButton *exportAnimBtn =
      makeExportBtn("ztoryc_export_animatic", tr("Export Animatic"));
  connect(exportShotsBtn, &QToolButton::clicked, this, [this]() {
    if (QWidget *top = window())
      if (StoryboardPanel *b = top->findChild<StoryboardPanel *>())
        b->exportShotsCmd();
  });
  connect(exportAnimBtn, &QToolButton::clicked, this, [this]() {
    if (QWidget *top = window())
      if (StoryboardPanel *b = top->findChild<StoryboardPanel *>())
        b->exportAnimaticCmd();
  });
  tbLay->addWidget(exportShotsBtn);
  tbLay->addWidget(exportAnimBtn);

  // Debounce timer: fires 300ms after the last xsheetChanged while inside
  // a sub-scene with auto-match ON.
  m_autoMatchTimer = new QTimer(this);
  m_autoMatchTimer->setSingleShot(true);
  connect(m_autoMatchTimer, &QTimer::timeout, this, [this]() {
    if (m_autoMatchCol < 0 || m_autoMatchBusy) return;
    m_autoMatchBusy = true;
    onMatchSubsceneDuration(m_autoMatchCol);
    m_autoMatchBusy = false;
    m_autoMatchCol  = -1;
  });

  connect(selectBtn, &QToolButton::clicked, this, [this, selectBtn, trimBtn, razorBtn](){
    m_track->setTool(ZtoryAnimaticTrack::SelectTool);
    selectBtn->setChecked(true);
    trimBtn->setChecked(false);
    razorBtn->setChecked(false);
    for (auto *at : m_audioTracks) at->setRazorActive(false);
  });
  connect(trimBtn, &QToolButton::clicked, this, [this, selectBtn, trimBtn, razorBtn](){
    m_track->setTool(ZtoryAnimaticTrack::TrimTool);
    trimBtn->setChecked(true);
    selectBtn->setChecked(false);
    razorBtn->setChecked(false);
    for (auto *at : m_audioTracks) at->setRazorActive(false);
  });
  connect(razorBtn, &QToolButton::clicked, this, [this, selectBtn, trimBtn, razorBtn](){
    m_track->setTool(ZtoryAnimaticTrack::RazorTool);
    razorBtn->setChecked(true);
    selectBtn->setChecked(false);
    trimBtn->setChecked(false);
    // Always activate razor on audio tracks so the user can cut them directly.
    // m_audioLinked only controls whether a video cut also cuts audio.
    for (auto *at : m_audioTracks) at->setRazorActive(true);
  });
  // The switch lives in ZtoryModel, shared with the Monitor's own button.
  m_audioLinked = ZtoryModel::instance()->audioLinked();
  connect(linkBtn, &QToolButton::toggled, ZtoryModel::instance(),
          &ZtoryModel::setAudioLinked);
  connect(ZtoryModel::instance(), &ZtoryModel::audioLinkedChanged, this,
          [this, linkBtn](bool on) {
            m_audioLinked = on;
            linkBtn->setChecked(on);
          });
  connect(mergeBtn, &QToolButton::clicked, this, &ZtoryAnimaticPanel::onMergeShots);

  // Scroll area with ruler + track + audio
  QScrollArea *scroll = new QScrollArea(container);
  m_scroll = scroll;
  m_scrollContent = new QWidget();
  m_scrollLay = new QVBoxLayout(m_scrollContent);
  m_scrollLay->setContentsMargins(0, 0, 0, 0);
  m_scrollLay->setSpacing(0);
  m_scrollLay->addWidget(m_ruler);
  m_scrollLay->addWidget(m_track);
  m_scrollLay->addStretch(1);
  scroll->setWidget(m_scrollContent);
  scroll->setWidgetResizable(true);
  scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
  scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
  // On macOS, mouse-move events without button press only reach child widgets
  // if every ancestor up to the scroll viewport also has mouse tracking.
  scroll->viewport()->setMouseTracking(true);
  m_scrollContent->setMouseTracking(true);
  // Pan event filter: intercepts middle-mouse and space+left on ruler/track.
  m_ruler->installEventFilter(this);
  m_track->installEventFilter(this);

  // Layout: toolbar on top, scroll below
  lay->addWidget(toolbar);
  lay->addWidget(scroll, 1);

  // Outer stacked widget: page 0 = animatic, page 1 = native timeline
  m_outerStack = new QStackedWidget(this);
  m_outerStack->addWidget(container);  // page 0

  // Left: the small animatic monitor (updateMiniMonitor), hidden until needed.
  QWidget *root       = new QWidget(this);
  QHBoxLayout *rootLay = new QHBoxLayout(root);
  rootLay->setContentsMargins(0, 0, 0, 0);
  rootLay->setSpacing(0);
  m_miniHost = new QWidget(root);
  m_miniHost->setFixedWidth(280);
  QVBoxLayout *miniLay = new QVBoxLayout(m_miniHost);
  miniLay->setContentsMargins(0, 0, 2, 0);
  miniLay->setSpacing(0);
  m_miniHost->hide();
  rootLay->addWidget(m_miniHost);
  rootLay->addWidget(m_outerStack, 1);
  setWidget(root);
  connect(TApp::instance()->getCurrentXsheet(), &TXsheetHandle::xsheetSwitched,
          this, &ZtoryAnimaticPanel::updateMiniMonitor);

  connect(m_ruler, &ZtoryAnimaticRuler::frameChanged,
          this, &ZtoryAnimaticPanel::onFrameChanged);
  connect(m_track, &ZtoryAnimaticTrack::shotClicked,
          this, &ZtoryAnimaticPanel::onShotClicked);
  // Clear audio track selection when the video track is clicked
  connect(m_track, &ZtoryAnimaticTrack::shotClicked, this, [this]() {
    for (auto *at : m_audioTracks) at->clearSelection();
  });
  connect(m_track, &ZtoryAnimaticTrack::shotDoubleClicked,
          this, &ZtoryAnimaticPanel::onShotDoubleClicked);
  // Sync selection to ZtoryModel so Board's merge button can use it.
  connect(m_track, &ZtoryAnimaticTrack::selectionChanged,
          [](std::set<int> sel){
              ZtoryModel::instance()->setSharedSelection(std::move(sel));
          });
  // Mirror selection changes coming from the Board (or elsewhere): highlight
  // the matching clip(s) in the timeline. The no-op guard in
  // setSelectedColsFromShared / setSharedSelection prevents an update loop.
  connect(ZtoryModel::instance(), &ZtoryModel::sharedSelectionChanged,
          this, [this]() {
            m_track->setSelectedColsFromShared(
                ZtoryModel::instance()->sharedSelection());
          });
  connect(m_track, &ZtoryAnimaticTrack::zoomChanged,
          this, &ZtoryAnimaticPanel::onZoomChanged);
  connect(m_ruler, &ZtoryAnimaticRuler::zoomChanged,
          this, &ZtoryAnimaticPanel::onZoomChanged);
  connect(m_zoomSlider, &QSlider::valueChanged, this, [this](int v){
    onZoomChanged(v / 100.0);
  });
  connect(m_fitAllBtn, &QToolButton::clicked, this, &ZtoryAnimaticPanel::onFitAll);
  connect(m_track, &ZtoryAnimaticTrack::matchSubsceneDuration,
          this, &ZtoryAnimaticPanel::onMatchSubsceneDuration);
  connect(m_track, &ZtoryAnimaticTrack::fitLastPanelRequested,
          this, &ZtoryAnimaticPanel::onFitLastPanelToOut);
  connect(m_track, &ZtoryAnimaticTrack::razorRequested,
          this, &ZtoryAnimaticPanel::onRazorRequested);
  connect(m_track, &ZtoryAnimaticTrack::mergeWithNextRequested,
          this, &ZtoryAnimaticPanel::onMergeWithNext);
  connect(m_track, &ZtoryAnimaticTrack::returnToMainRequested,
          this, &ZtoryAnimaticPanel::onReturnToMain);
  connect(m_track, &ZtoryAnimaticTrack::shotDurationChanged,
          this, &ZtoryAnimaticPanel::onShotDurationChanged);
  connect(m_track, &ZtoryAnimaticTrack::rollEdit,
          this, &ZtoryAnimaticPanel::onRollEdit);
  // Panel edges: whatever the answer, the track draws the scene again.
  connect(m_track, &ZtoryAnimaticTrack::panelDurationChanged, this,
          [this](int col, int panel, int frames) {
            changePanelDuration(col, panel, frames);
            m_track->refreshFromScene();
          });
  connect(m_track, &ZtoryAnimaticTrack::panelCutRolled, this,
          [this](int col, int panel, int delta) {
            rollPanelCut(col, panel, delta);
            m_track->refreshFromScene();
          });
  connect(m_track, &ZtoryAnimaticTrack::shotMoved,
          this, &ZtoryAnimaticPanel::onShotMoved);
  connect(m_track, &ZtoryAnimaticTrack::transitionChanged,
          this, &ZtoryAnimaticPanel::onTransitionChanged);
  // Track height — restore the persisted value and persist any user resize.
  m_track->setTrackHeight(
      QSettings().value("Ztoryc/VideoTrackHeight", 80).toInt());
  connect(m_track, &ZtoryAnimaticTrack::trackHeightChanged, this, [](int h) {
    QSettings().setValue("Ztoryc/VideoTrackHeight", h);
  });
  // Video lock state — no persistence map needed (single track)
  // The lock state lives directly on m_track and survives refreshFromScene()
  // because m_track itself is not rebuilt (only its blocks are refreshed).

  // BUG-02 fix: sceneSwitched fires when entering a sub-scene too.
  // Without this guard, refreshFromScene() would call getTopXsheet() which
  // returns the sub-scene, causing the timeline to show its columns instead
  // of the main shot-list.  Same guard already used for xsheetChanged below.
  //
  // Also invalidate the controller's sound track cache here: requireSoundTrack()
  // caches the mixed TSoundTrackP lazily and never resets it on scene switch,
  // causing the play-on-selection bar to play audio from the previous scene.
  connect(TApp::instance()->getCurrentScene(), &TSceneHandle::sceneSwitched,
          this, [this]() {
    ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
    if (!scene) return;
    // Invalidate regardless of level — a new scene always needs fresh audio.
    ZtoryAnimaticController::instance()->invalidateSoundTrack();
    if (scene->getChildStack()->getAncestorCount() != 0) return;
    // A new scene starts at frame 0 — reset the scroll BEFORE refreshFromScene
    // so its scroll-preserve logic pins 0 instead of the previous scene's offset.
    if (m_scroll) m_scroll->horizontalScrollBar()->setValue(0);
    refreshFromScene();
    m_ruler->resetPlayRangeToFull();
  });
  // Animatic panel listens to the controller's dedicated frame handle,
  // NOT the global TApp frame.  This decouples the animatic playhead from
  // the native timeline cursor (BUG-03 fix).
  auto *animCtrl = ZtoryAnimaticController::instance();
  connect(animCtrl->frameHandle(), &TFrameHandle::frameSwitched,
          this, [this](){
    int frame = ZtoryAnimaticController::instance()->currentFrame();
    m_ruler->setCurrentFrame(frame);
    m_track->setCurrentFrame(frame);
    for (auto *at : m_audioTracks)
      at->setCurrentFrame(frame);
    updateSnapFrames();  // keep the playhead snap target current
    keepPlayheadVisible(frame);
  });
  // Repaint the timeline whenever the current xsheet switches (entering or
  // leaving a shot). The active-shot highlight depends on the child-stack
  // depth, which only changes here — not on frameSwitched/xsheetChanged. A bare
  // update() is enough: it does not rebuild blocks, just redraws them.
  connect(TApp::instance()->getCurrentXsheet(), &TXsheetHandle::xsheetSwitched,
          this, [this](){ m_track->update(); });
  // Rebuild the blocks on every model resequence, even while a sub-scene is
  // open (the xsheetChanged refresh below is guarded by ancestorCount == 0):
  // covers New Shot After Current invoked from inside a shot, which would
  // otherwise leave the timeline stale. refreshFromScene() reads the TOP
  // xsheet, so the open sub-scene is irrelevant. Deferred: modelReset can
  // fire mid-operation while the xsheet is not yet stable.
  connect(ZtoryModel::instance(), &ZtoryModel::modelReset,
          this, [this](){
    QTimer::singleShot(0, this, [this](){ refreshFromScene(); });
  });
  connect(TApp::instance()->getCurrentXsheet(), &TXsheetHandle::xsheetChanged,
          this, [this](){
    // Defer: xsheetChanged fires mid-import (xsheet not yet stable).
    // Calling IconGenerator::getIcon() synchronously here can trigger
    // PlasticDeformerStorage::process() with an uninitialized GL context → crash.
    QTimer::singleShot(0, this, [this](){
      ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
      if (scene && scene->getChildStack()->getAncestorCount() == 0)
        refreshFromScene();
    });

    // Auto-match: if the toggle is ON and we're inside a sub-scene, find
    // the corresponding main-xsheet column and schedule a debounced resize.
    if (!ZtoryModel::instance()->autoMatch()) return;
    if (m_autoMatchBusy) return;  // re-entrancy guard: our own resize fired this
    ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
    if (!scene || scene->getChildStack()->getAncestorCount() == 0) return;
    // Find which main-xsheet column owns the currently open sub-scene
    TXsheet *curXsh  = scene->getChildStack()->getXsheet();
    TXsheet *mainXsh = scene->getChildStack()->getTopXsheet();
    if (!curXsh || !mainXsh) return;
    // Optimization: all cells in a shot column point to the same child level,
    // so checking only the first non-empty cell is sufficient — O(cols) not O(cols×rows).
    int foundCol = -1;
    for (int col = 0; col < mainXsh->getColumnCount() && foundCol < 0; col++) {
      TXshColumn *c = mainXsh->getColumn(col);
      if (!c) continue;
      int r0 = 0, r1 = 0;
      c->getRange(r0, r1);
      TXshCell cell = mainXsh->getCell(r0, col);
      if (!cell.isEmpty() && cell.m_level && cell.m_level->getChildLevel() &&
          cell.m_level->getChildLevel()->getXsheet() == curXsh)
        foundCol = col;
    }
    if (foundCol < 0) return;
    m_autoMatchCol = foundCol;
    m_autoMatchTimer->start(300);  // debounce: restart on every change burst
  });

  // If this is the T-variant (m_switchEnabled), connect timeline switch
  if (m_switchEnabled) {
    connect(ZtoryModel::instance(), &ZtoryModel::shotActivatedForViewing,
            this, [this](int) { showShotTimeline(); });
    connect(ZtoryModel::instance(), &ZtoryModel::returnToViewerMainRequested,
            this, [this]() { showAnimaticTimeline(); });
    connect(TApp::instance()->getCurrentXsheet(), &TXsheetHandle::xsheetSwitched,
            this, [this]() {
      ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
      if (!scene) return;
      if (scene->getChildStack()->getAncestorCount() == 0)
        showAnimaticTimeline();
      else
        showShotTimeline();
    });
  }
}

//-----------------------------------------------------------------------------
// «Seleziona il nome e forzalo su un personaggio» (richiesta di Franco,
// 2026-08-15). Negli script i nomi non coincidono mai del tutto con quelli del
// tracker — «PRINCIPESSA» nel copione, «PRINCESS_01» fra gli asset — e le
// due alternative sarebbero correggere il copione o rinominare l'asset: due
// cose che non si fanno per far contento un riconoscimento.
// L'alias vale per TUTTO il progetto: se e' quel personaggio qui, lo e' anche
// negli altri quaranta pannelli.
static void ztoryOfferSpeakerAlias(QWidget *parent, QTextEdit *field,
                                   const QPoint &pos) {
  ZtoryModel *m = ZtoryModel::instance();
  QMenu *menu = field->createStandardContextMenu();
  // Il nome senza i due punti: selezionando «Scienziato:» l'alias si
  // salvava con i due punti, e non corrispondeva piu' a niente.
  QString sel = field->textCursor().selectedText().trimmed();
  while (sel.endsWith(':')) sel = sel.left(sel.length() - 1).trimmed();

  if (!sel.isEmpty() && sel.length() <= 40) {
    menu->addSeparator();
    QMenu *sub = menu->addMenu(
        QObject::tr("Treat «%1» as character").arg(sel));
    QHash<QAction *, QString> byAction;
    const QString curAlias = m->speakerAlias(sel);
    for (const Asset &a : m->assets()) {
      if (!ZtoryModel::isCharacterType(a.type)) continue;
      QAction *act = sub->addAction(a.name);
      act->setCheckable(true);
      act->setChecked(!curAlias.isEmpty() && curAlias == a.uuid);
      byAction.insert(act, a.uuid);
    }
    QAction *clearAct = nullptr;
    if (!curAlias.isEmpty()) {
      sub->addSeparator();
      clearAct = sub->addAction(QObject::tr("Remove this alias"));
    }
    if (sub->isEmpty()) sub->setEnabled(false);
    // Niente spoglio a parole nel Dialog (Franco, 2026-11-23): nominare un
    // oggetto in una battuta non lo mette in scena. Si segna nell'Action o
    // nelle Notes.

    QAction *chosen = menu->exec(field->viewport()->mapToGlobal(pos));
    if (chosen) {
      if (chosen == clearAct) {
        m->setSpeakerAlias(sel, QString());
        m->saveProjectDb();
      } else if (byAction.contains(chosen)) {
        m->setSpeakerAlias(sel, byAction.value(chosen));
        m->saveProjectDb();
      }
      // Ridisegna: l'evidenziazione deve cambiare colore SUBITO, altrimenti
      // non si capisce se l'assegnazione ha avuto effetto.
      field->document()->markContentsDirty(0, field->toPlainText().length());
    }
    delete menu;
    return;
  }
  menu->exec(field->viewport()->mapToGlobal(pos));
  delete menu;
}

void ZtoryPanelNavigator::refreshSpeakersLabel() {
  if (!m_speakersLabel) return;
  // Stessa regola dell'evidenziatore: se lui tace, tace anche l'avviso.
  if (!ZtoryDialogueHighlighter::enabled()) { m_speakersLabel->hide(); return; }
  ZtoryModel *m = ZtoryModel::instance();
  const QString text = m_dialogField ? m_dialogField->toPlainText() : QString();

  QStringList known, unknown;
  for (const DialogueLine &dl : m->parseDialogue(text)) {
    if (dl.character.isEmpty()) continue;
    if (dl.matched) { if (!known.contains(dl.character)) known << dl.character; }
    else if (!unknown.contains(dl.character)) unknown << dl.character;
  }
  Q_UNUSED(known);
  // Vedi il commento gemello nel Board: i riconosciuti si vedono in verde nel
  // testo, qui resta solo l'avviso su chi non lo e'.
  if (unknown.isEmpty()) { m_speakersLabel->hide(); return; }
  m_speakersLabel->setText(
      QString("<span style='color:#F5A623;'>%1</span>")
          .arg(tr("Not a character: %1").arg(unknown.join(", "))));
  m_speakersLabel->show();
}

void ZtoryAnimaticPanel::refreshFromScene() {
  if (m_refreshing) return;
  m_refreshing = true;
  // Preserve the horizontal scroll across the rebuild: refreshing the tracks
  // never changes absolute frame positions, so the view must stay put.  This
  // covers every edit that fires notifyXsheetChanged() (razor, audio paste/cut/
  // delete/drag).  An explicit pin (m_restoreScrollX, set before a deferred
  // cascade) takes precedence; otherwise we re-pin the current value.  Scene
  // switches reset the scroll to 0 separately in the sceneSwitched handler.
  int keepScrollX = (m_restoreScrollX >= 0)
      ? m_restoreScrollX
      : (m_scroll ? m_scroll->horizontalScrollBar()->value() : -1);
  m_track->refreshFromScene();
  refreshAudioTracks();
  updateTrackWidths();
  // Keep ruler FPS in sync so the TC toggle shows correct timecode after
  // the user changes frame rate in Scene Settings (fires sceneChanged).
  if (m_ruler) {
    ToonzScene *sc = TApp::instance()->getCurrentScene()->getScene();
    if (sc) {
      double fps = sc->getProperties()->getOutputProperties()->getFrameRate();
      m_ruler->setFps(fps);
    }
  }
  if (keepScrollX >= 0 && m_scroll) {
    if (m_scrollContent && m_scrollContent->layout())
      m_scrollContent->resize(m_scrollContent->layout()->sizeHint().width(),
                              m_scrollContent->height());
    m_scroll->horizontalScrollBar()->setValue(keepScrollX);
  }
  m_refreshing = false;
}

void ZtoryAnimaticPanel::updateTrackWidths() {
  // Use video block extents only.  Audio ColumnLevel extents are NOT used here:
  // after a razor cut the right segment's endOffset=0 makes getVisibleEndFrame()
  // return the raw file duration (potentially minutes/hours), inflating totalW
  // and making the ruler/cursor appear to jump to that frame.
  // Animatic length is driven by video shots, not audio placement.
  int maxFrame = 0;
  for (auto &b : m_track->blocks())
    maxFrame = qMax(maxFrame, b.startFrameInMain + (b.f1 - b.f0 + 1));
  if (maxFrame <= 0) maxFrame = 1;
  int totalW = kLabelW + (int)(maxFrame * m_ppf) + 200;
  m_ruler->setMinimumWidth(totalW);
  m_track->setMinimumWidth(totalW);
  for (auto *at : m_audioTracks)
    at->setMinimumWidth(totalW);
}

void ZtoryAnimaticPanel::updateCutFrames() {
  QVector<int> cutFrames;
  for (auto &b : m_track->blocks()) {
    if (b.startFrameInMain > 0)
      cutFrames.append(b.startFrameInMain);
  }
  for (auto *at : m_audioTracks)
    at->setCutFrames(cutFrames);
  updateSnapFrames();
}

void ZtoryAnimaticPanel::updateSnapFrames() {
  // Build the snap-target list: shot boundaries (start + end of every block),
  // the playhead, and every audio segment edge (start + one-past-end).
  QVector<int> targets;
  for (auto &b : m_track->blocks()) {
    int dur = b.f1 - b.f0 + 1;
    targets.append(b.startFrameInMain);
    targets.append(b.startFrameInMain + dur);
  }
  targets.append(ZtoryAnimaticController::instance()->currentFrame());
  for (auto *at : m_audioTracks) {
    for (const auto &s : at->findSegments()) {
      targets.append(s.r0);
      targets.append(s.r1 + 1);
    }
  }
  // Push to every track.
  m_track->setSnapEnabled(m_snapEnabled);
  m_track->setSnapFrames(targets);
  for (auto *at : m_audioTracks) {
    at->setSnapEnabled(m_snapEnabled);
    at->setSnapFrames(targets);
  }
}

void ZtoryAnimaticPanel::applyMuteSolo() {
  // Visual state is already set on the widgets by the click handler.
  // Apply effective volume to each xsheet sound column.
  // Solo logic: if any track is solo'd, only solo tracks are audible.
  TApp *app = TApp::instance();
  ToonzScene *scene = app->getCurrentScene()->getScene();
  TXsheet *xsh = scene ? scene->getChildStack()->getTopXsheet() : nullptr;
  if (!xsh) return;

  // Check if any track is solo'd
  bool hasSolo = false;
  for (auto *at : m_audioTracks)
    if (at->isSolo()) { hasSolo = true; break; }

  for (auto *at : m_audioTracks) {
    int col = at->columnIndex();
    // M wins over S: a muted track is silent even if solo'd.
    // A non-solo track is silenced when any other track is solo'd.
    bool effectiveMute = at->isMuted() || (hasSolo && !at->isSolo());
    // Dim waveform for solo-silenced tracks (M already shown via button color)
    at->setEffectiveMuted(hasSolo && !at->isSolo());
    TXshColumn *xshCol = xsh->getColumn(col);
    TXshSoundColumn *sc = xshCol ? xshCol->getSoundColumn() : nullptr;
    if (sc) sc->setVolume(effectiveMute ? 0.0 : 1.0);
  }
  // Invalidate BOTH caches: TXsheet's internal m_mixedSound AND our controller
  // cache. Without xsh->invalidateSound(), makeSound() returns stale data.
  xsh->invalidateSound();
  auto *ctrl = ZtoryAnimaticController::instance();
  ctrl->invalidateSoundTrack();

  // Schedule an audio restart on the next onDrawFrame tick.
  // We CANNOT call stopScrub()/play() here directly: this slot runs during a
  // button-click event, and a CoreAudio XPC callback may be in-flight
  // concurrently.  onDrawFrame is called from a Qt timer, which fires between
  // XPC callbacks on the main thread — it is the safe place to replace the
  // audio stream.
  if (ctrl->viewer()) ctrl->viewer()->requestAudioRestart();
}

void ZtoryAnimaticPanel::restoreTrackStates() {
  // Called after refreshAudioTracks() rebuilds widgets — re-apply persisted
  // UI state (button checked/unchecked) only.  Do NOT call applyMuteSolo()
  // here: it triggers invalidateSound() + restartAudioIfPlaying() which can
  // destroy the sound track while the audio device thread is still playing,
  // causing heap corruption / SIGSEGV.  The column volumes were already set
  // before the rebuild and remain valid.
  // The locks are saved with the scene (Franco, 2026-10-25: an animatic sent
  // to the musician must stay put before the storyboard is locked): an audio
  // track is its column's own lock, the video track an attribute of the
  // storyboard's .ztoryc.
  m_track->setLocked(ZtoryModel::instance()->shotDocumentState().animaticVideoLocked);
  for (auto *at : m_audioTracks) {
    int col = at->columnIndex();
    if (TXshSoundColumn *sc = at->soundColumn()) at->setLocked(sc->isLocked());
    if (m_colMuted.value(col, false))  at->setMuted(true);
    if (m_colSolo.contains(col))       at->setSolo(true);
  }
}

void ZtoryAnimaticPanel::refreshAudioTracks() {
  if (m_refreshingAudio) return;

  // Check preconditions BEFORE setting the re-entrancy guard so that an early
  // return never leaves m_refreshingAudio stuck at true.
  TApp *app = TApp::instance();
  ToonzScene *scene = app->getCurrentScene()->getScene();
  if (!scene) return;
  TXsheet *xsh = scene->getChildStack()->getTopXsheet();
  if (!xsh) return;

  m_refreshingAudio = true;

  // ── Fast path: match by TXshSoundColumn* pointer ─────────────────────────
  // Column indices shift whenever shots are added/removed, but the SC pointer
  // is stable (insert/delete renumbers indices, does not recreate objects).
  // Build SC→newCol map, then update existing tracks in-place if all SCs match.
  // This eliminates flicker for any operation that doesn't add/remove audio tracks.
  {
    QMap<TXshSoundColumn*, int> scToCol;
    for (int col = 0; col < xsh->getColumnCount(); col++) {
      TXshColumn *c = xsh->getColumn(col);
      if (!c) continue;
      TXshSoundColumn *sc = c->getSoundColumn();
      if (sc) scToCol[sc] = col;
    }
    // Check that every existing track's SC is still present (no add/remove)
    bool canReuse = (scToCol.size() == m_audioTracks.size());
    if (canReuse) {
      for (auto *at : m_audioTracks)
        if (!scToCol.contains(at->soundColumn())) { canReuse = false; break; }
    }
    if (canReuse) {
      // Update column indices (may have shifted) and repaint in-place — no flicker
      for (auto *at : m_audioTracks) {
        at->setColumnIndex(scToCol[at->soundColumn()]);
        at->invalidateWaveform();
      }
      updateTrackWidths();
      restoreTrackStates();
      m_refreshingAudio = false;
      return;
    }
  }

  // ── Full rebuild: column structure changed ────────────────────────────────
  // Rimuovi tracce audio esistenti.
  // cancelDrag() prevents spurious shiftLevelInRange commits on stale widgets.
  // deleteLater() (not delete) defers destruction until after the current
  // event finishes — avoids SIGABRT when refreshAudioTracks() is called
  // from inside a ZtoryAudioTrack event handler (e.g. razorRequested).
  for (auto *at : m_audioTracks) {
    at->cancelDrag();
    m_scrollLay->removeWidget(at);
    at->hide();       // hide immediately — deleteLater defers destruction but
    at->deleteLater(); // the widget stays visible until the event loop ticks
  }
  m_audioTracks.clear();

  // Trova tutte le colonne audio nel main xsheet
  for (int col = 0; col < xsh->getColumnCount(); col++) {
    TXshColumn *column = xsh->getColumn(col);
    if (!column) continue;
    TXshSoundColumn *sc = column->getSoundColumn();
    if (!sc) continue;

    QString name = QString::fromStdString(xsh->getStageObject(xsh->getColumnObjectId(col))->getName());
    if (name.isEmpty()) name = tr("Audio %1").arg(col + 1);

    ZtoryAudioTrack *at = new ZtoryAudioTrack(col, name, m_scrollContent);
    at->setPixelsPerFrame(m_ppf);
    // Restore the shared (per-app) audio track height.
    at->setTrackHeight(QSettings().value("Ztoryc/AudioTrackHeight", 50).toInt());
    // Resizing one audio track resizes them all (shared height) and persists it.
    connect(at, &ZtoryAudioTrack::trackHeightChanged, this, [this](int h) {
      QSettings().setValue("Ztoryc/AudioTrackHeight", h);
      for (auto *other : m_audioTracks) other->setTrackHeight(h);
    });
    at->setCurrentFrame(m_track->property("currentFrame").toInt());
    // Propagate current razor state to newly created audio track.
    // m_audioLinked only controls whether a video cut also cuts audio;
    // audio tracks are always razerable when the razor tool is active.
    at->setRazorActive(m_track->tool() == ZtoryAnimaticTrack::RazorTool);

    // Cut frames will be set by updateCutFrames() after all tracks are created

    // Sync razor hover across video ↔ audio tracks
    connect(m_track, &ZtoryAnimaticTrack::razorHoverFrameChanged,
            at, &ZtoryAudioTrack::setRazorHoverFrame);

    connect(at, &ZtoryAudioTrack::razorRequested,
            this, &ZtoryAnimaticPanel::onAudioRazorRequested);
    // Ctrl+Scroll on audio track: zoom the whole animatic (same as ruler/video track)
    connect(at, &ZtoryAudioTrack::zoomChanged,
            this, &ZtoryAnimaticPanel::onZoomChanged);
    // segmentMoved: audio segment was dragged. Notify the xsheet via a queued
    // (deferred) call so we are NOT inside the widget's event handler when
    // notifyXsheetChanged fires — that would trigger refreshAudioTracks() and
    // delete the widget mid-event.
    connect(at, &ZtoryAudioTrack::segmentMoved, this, [this]() {
      // NOTE: do NOT call xsh->updateFrameCount() here. Audio moves do not
      // change the animatic length (determined by video shots). Calling it
      // would include the long trailing ColumnLevel extent after a razor cut,
      // making getFrameCount() huge and causing the ruler/cursor to jump right.
      TApp *app = TApp::instance();
      app->getCurrentScene()->notifyCastChange();
      updateCutFrames();
      updateTrackWidths();
    }, Qt::QueuedConnection);

    connect(at, &ZtoryAudioTrack::segmentDroppedOutside,
            this, &ZtoryAnimaticPanel::onSegmentDroppedOutside,
            Qt::QueuedConnection);

    // Lock / mute / solo signals
    connect(at, &ZtoryAudioTrack::lockedChanged, this, [at](int, bool on) {
      TXshSoundColumn *sc = at->soundColumn();
      if (!sc || sc->isLocked() == on) return;
      sc->lock(on);
      TApp::instance()->getCurrentScene()->setDirtyFlag(true);
    });
    connect(at, &ZtoryAudioTrack::muteToggleRequested, this, [this, at](int col){
      // Persist so restoreTrackStates() can re-apply after refreshAudioTracks()
      m_colMuted[col] = at->isMuted();
      applyMuteSolo();
    });
    connect(at, &ZtoryAudioTrack::soloToggleRequested, this, [this, at](int col){
      // Persist so restoreTrackStates() can re-apply after refreshAudioTracks()
      if (at->isSolo()) m_colSolo.insert(col);
      else              m_colSolo.remove(col);
      applyMuteSolo();
    });
    connect(at, &ZtoryAudioTrack::deleteRequested, this, [this](int col){
      // Audio tracks always reference MAIN xsheet columns, but
      // ColumnCmd::deleteColumns() operates on the CURRENT xsheet. Inside a
      // shot the current xsheet is the sub-scene, so the delete would hit the
      // wrong column (or nothing). Require main level.
      TApp *app = TApp::instance();
      ToonzScene *scene = app->getCurrentScene()->getScene();
      if (!scene) return;
      if (scene->getChildStack()->getAncestorCount() != 0) {
        DVGui::warning(tr("Exit the shot (Back to Animatic) to delete an "
                          "audio track."));
        return;
      }
      std::set<int> cs; cs.insert(col);
      // onlyColumns=false (also clears cells), withoutUndo=false (native undo).
      ColumnCmd::deleteColumns(cs, false, false);
      app->getCurrentXsheet()->notifyXsheetChanged();
      app->getCurrentXsheet()->notifyXsheetSoundChanged();
      // Rebuild the audio strip immediately so the deleted track disappears
      // even if the deferred xsheetChanged refresh path is skipped.
      refreshAudioTracks();
      updateTrackWidths();
    }, Qt::QueuedConnection);  // Queued: we are inside the track widget's event

    // Inserisci prima dello stretch finale
    int insertIdx = m_scrollLay->count() - 1;
    if (insertIdx < 0) insertIdx = 0;
    m_scrollLay->insertWidget(insertIdx, at);
    m_audioTracks.append(at);
  }

  // Cross-connect: when one track clears its selection, clear all others.
  // Also clear audio selection when the video track receives a click.
  for (auto *src : m_audioTracks) {
    connect(src, &ZtoryAudioTrack::selectionCleared, this, [this, src]() {
      for (auto *other : m_audioTracks)
        if (other != src) other->clearSelection();
    });
    // Plain click on a segment selects it exclusively — clear the other tracks.
    connect(src, &ZtoryAudioTrack::exclusiveSelectRequested, this, [this, src]() {
      for (auto *other : m_audioTracks)
        if (other != src) other->clearSelection();
    });
    // Group move: a SegmentDrag on one track moves every other selected track's
    // segment by the same delta.  src is the leader; the siblings are armed,
    // previewed and committed here.
    // Clipboard / delete: apply to EVERY track that holds a selection, not just
    // the focused one, so a multi-track (or multi-clip) selection is never cut
    // or deleted only in part.
    connect(src, &ZtoryAudioTrack::copySelectionRequested, this, [this, src]() {
      ZtoryAudioTrack::clipboardCopy(m_audioTracks, src);
    });
    connect(src, &ZtoryAudioTrack::cutSelectionRequested, this, [this, src]() {
      ZtoryAudioTrack::clipboardCut(m_audioTracks, src);
    });
    connect(src, &ZtoryAudioTrack::pasteRequested, this, [this, src](int frame) {
      ZtoryAudioTrack::clipboardPaste(m_audioTracks, src, frame);
    });
    connect(src, &ZtoryAudioTrack::deleteSelectionRequested, this, [this]() {
      TUndoScopedBlock undoBlock;  // one undo step for the whole selection
      bool any = false;
      for (auto *t : m_audioTracks)
        if (t->deleteSelection()) any = true;
      if (any) {
        ZtoryAnimaticController::instance()->invalidateSoundTrack();
        TApp::instance()->getCurrentXsheet()->notifyXsheetChanged();
      }
    });
    connect(src, &ZtoryAudioTrack::groupDragStarted, this, [this, src]() {
      for (auto *other : m_audioTracks)
        if (other != src && other->hasSelection()) other->beginGroupDrag();
    });
    connect(src, &ZtoryAudioTrack::groupDragDelta, this, [this, src](int delta) {
      for (auto *other : m_audioTracks)
        if (other != src && other->hasSelection()) other->previewGroupMove(delta);
    });
    connect(src, &ZtoryAudioTrack::groupDragCommitted, this, [this, src](int delta) {
      for (auto *other : m_audioTracks)
        if (other != src && other->hasSelection()) other->commitGroupMove(delta);
      ZtoryAnimaticController::instance()->invalidateSoundTrack();
    });
  }

  updateCutFrames();
  restoreTrackStates();
  m_refreshingAudio = false;
}

void ZtoryAnimaticPanel::updateMiniMonitor() {
  if (!m_miniHost) return;
  bool show = !ZtoryMainGate::currentShotName().isEmpty();
  if (show) {
    // Only where this room's main viewer switched to the shot (Ztoryc X):
    // a room without that viewer shows the animatic some other way.
    bool roomHasViewer = false;
    for (QWidget *w = parentWidget(); w; w = w->parentWidget())
      if (w->inherits("Room")) {
        roomHasViewer = !w->findChildren<ZtoryAnimaticViewerPanel *>().isEmpty();
        break;
      }
    show = roomHasViewer;
  }
  if (show && !m_miniViewer) {
    // A new viewer registers itself with the controller; the room's main one
    // keeps that role (audio restarts on mute/solo).
    auto *ctrl                     = ZtoryAnimaticController::instance();
    ZtoryAnimaticViewer *mainViewer = ctrl->viewer();
    m_miniViewer = new ZtoryAnimaticViewer(m_miniHost);
    m_miniViewer->setEssential();
    m_miniHost->layout()->addWidget(m_miniViewer);
    if (mainViewer) ctrl->setViewer(mainViewer);
  }
  m_miniHost->setVisible(show);
}

void ZtoryAnimaticPanel::showEvent(QShowEvent *e) {
  TPanel::showEvent(e);
  updateMiniMonitor();
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  if (m_switchEnabled && scene && scene->getChildStack()->getAncestorCount() > 0) {
    showShotTimeline();
  } else {
    showAnimaticTimeline();
    refreshFromScene();
    m_ruler->initPlayRangeIfNeeded();
  }
}

void ZtoryAnimaticPanel::showShotTimeline() {
  if (!m_timelinePanel) {
    m_timelinePanel = new TimelineViewerPanel(m_outerStack);
    m_timelinePanel->getTitleBar()->hide();
    m_timelinePanel->setEmbedded();
    m_timelinePanel->reset();
    m_outerStack->addWidget(m_timelinePanel);  // page 1
  }
  m_outerStack->setCurrentIndex(1);
}

void ZtoryAnimaticPanel::showAnimaticTimeline() {
  m_outerStack->setCurrentIndex(0);
}

// Helper: returns shot index in ZtoryModel for a given xsheet column, or -1.





// ── Cmd+C/X/V slot implementations ───────────────────────────────────────────
// All operations work directly on xsheet columns — no ZtoryModel::shot() lookup
// needed, which avoids stale xsheetColumn values.


void ZtoryAnimaticPanel::onCopyShots() {
  // Non-destructive: read from the MAIN xsheet even inside a sub-scene,
  // without yanking the artist out of edit mode.
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  if (!scene) return;
  const std::set<int> *selPtr = &m_track->selectedCols();
  const std::set<int> &shared = ZtoryModel::instance()->sharedSelection();
  if (selPtr->empty() && !shared.empty()) selPtr = &shared;
  if (selPtr->empty()) return;
  // The same entries as the Board's (step 5).
  ZtoryModel::instance()->setSharedClip(ZtoryShotOps::makeShotClip(
      scene->getChildStack()->getTopXsheet(),
      std::vector<int>(selPtr->begin(), selPtr->end()),
      ZtoryShotOps::ClipKind::Copy));
}

// Cut = immediate: shot disappears right away; TXshLevel kept alive in cutLevel
// so paste can restore sub-scene content without loss.
void ZtoryAnimaticPanel::onCutShots() {
  if (ZtoryStoryboardLock::refuseShotEdit()) return;  // locked: export only
  // Structural op: works from inside a sub-scene by closing it first — the
  // same Cut as the Board's (step 5): the clip carries the shot's data (from
  // the model, so no Board is needed) and the Delete drops the orphan levels.
  const std::set<int> *selPtr = &m_track->selectedCols();
  const std::set<int> &shared = ZtoryModel::instance()->sharedSelection();
  if (selPtr->empty() && !shared.empty()) selPtr = &shared;
  if (selPtr->empty()) return;
  const std::vector<int> cols(selPtr->begin(), selPtr->end());
  StoryboardPanel *board = findBoardPanel();
  ZtoryBoardSnap before;
  before = ztoryCaptureShotSnapshot();  // from the model (step 6)
  ZtoryShotOps::closeSubScenes();
  TXsheet *xsh = TApp::instance()->getCurrentXsheet()->getXsheet();
  ZtoryModel::instance()->setSharedClip(
      ZtoryShotOps::makeShotClip(xsh, cols, ZtoryShotOps::ClipKind::Cut));
  std::vector<TXshLevelP> removedLevels = ZtoryShotOps::deleteShotColumns(cols);
  ZtoryModel::instance()->resequenceXsheet();
  refreshFromScene();
  m_track->setFocus(Qt::OtherFocusReason);
  {
    auto after = ztoryCaptureShotSnapshot();
    TUndoManager::manager()->add(
        new UndoBoardState(board, tr("Cut Shot"), std::move(before),
                           std::move(after), std::move(removedLevels)));
  }
}


void ZtoryAnimaticPanel::onPasteShots() {
  if (ZtoryStoryboardLock::refuseShotEdit()) return;  // locked: export only
  const auto &clip = ZtoryModel::instance()->sharedClip();
  if (clip.empty()) return;
  // Structural op: closes any open sub-scene below, then pastes into the main
  // xsheet — works from inside a sub-scene like the Board's onPasteShot.

  StoryboardPanel *board = findBoardPanel();
  ZtoryBoardSnap before;
  before = ztoryCaptureShotSnapshot();  // from the model (step 6)

  // The selection first: closing a sub-scene refreshes the track.
  const std::set<int> sel = m_track->selectedCols();
  ZtoryShotOps::closeSubScenes();
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  TXsheet *xsh = TApp::instance()->getCurrentXsheet()->getXsheet();
  // After the selected shot, or after the last shot (as the Board, as Add).
  int insertCol = sel.empty() ? ZtoryShotOps::columnAfterLastShot(xsh)
                              : *sel.rbegin() + 1;
  ZtoryShotOps::pasteSharedClip(clip, insertCol, xsh, scene);
  xsh->updateFrameCount();
  ZtoryModel::instance()->resequenceXsheet();
  refreshFromScene();
  ZtoryShotOps::dropOneShotClipEntries();
  m_track->setFocus(Qt::OtherFocusReason);

  {
    auto after = ztoryCaptureShotSnapshot();
    TUndoManager::manager()->add(
        new UndoBoardState(board, tr("Paste Shot"), std::move(before), std::move(after)));
  }
}

void ZtoryAnimaticPanel::onDeleteShots() {
  if (ZtoryStoryboardLock::refuseShotEdit()) return;  // locked: export only
  const std::set<int> *selPtr = &m_track->selectedCols();
  const std::set<int> &shared = ZtoryModel::instance()->sharedSelection();
  if (selPtr->empty() && !shared.empty()) selPtr = &shared;
  const std::set<int> &sel = *selPtr;
  if (sel.empty()) return;

  StoryboardPanel *board = findBoardPanel();
  ZtoryBoardSnap before;
  before = ztoryCaptureShotSnapshot();  // from the model (step 6)

  // The same Delete as the Board's (step 5): it also drops the levels left
  // with no user, which this version used to leave orphaned in the cast.
  // The selection is copied first: closing a sub-scene refreshes the track.
  const std::vector<int> cols(sel.begin(), sel.end());
  ZtoryShotOps::closeSubScenes();
  std::vector<TXshLevelP> removedLevels = ZtoryShotOps::deleteShotColumns(cols);
  ZtoryModel::instance()->resequenceXsheet();
  refreshFromScene();
  m_track->setFocus(Qt::OtherFocusReason);

  {
    auto after = ztoryCaptureShotSnapshot();
    TUndoManager::manager()->add(
        new UndoBoardState(board, tr("Delete Shot"), std::move(before),
                           std::move(after), std::move(removedLevels)));
  }
}

// Cmd+D: puts selected shots in clipboard as clones; Cmd+V inserts them.
void ZtoryAnimaticPanel::onCloneShots() {
  if (ZtoryStoryboardLock::refuseShotEdit()) return;  // locked: export only
  // Non-destructive: read from the MAIN xsheet (top) without leaving edit mode.
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  if (!scene) return;
  const std::set<int> *selPtr = &m_track->selectedCols();
  const std::set<int> &shared = ZtoryModel::instance()->sharedSelection();
  if (selPtr->empty() && !shared.empty()) selPtr = &shared;
  if (selPtr->empty()) return;
  ZtoryModel::instance()->setSharedClip(ZtoryShotOps::makeShotClip(
      scene->getChildStack()->getTopXsheet(),
      std::vector<int>(selPtr->begin(), selPtr->end()),
      ZtoryShotOps::ClipKind::Clone));
}

bool ZtoryAnimaticPanel::eventFilter(QObject *obj, QEvent *e) {
  const QEvent::Type t = e->type();


  // ── Middle-mouse / Space+drag panning on ruler or track ──────────────────
  if (m_scroll && (obj == m_ruler || obj == m_track)) {
    if (t == QEvent::MouseButtonPress) {
      auto *me = static_cast<QMouseEvent *>(e);
      bool wantPan = me->button() == Qt::MiddleButton ||
                     (me->button() == Qt::LeftButton && m_spaceDown);
      if (wantPan) {
        m_panning         = true;
        m_panAnchorGlobal = me->globalPos();
        m_panAnchorScrollX = m_scroll->horizontalScrollBar()->value();
        static_cast<QWidget *>(obj)->setCursor(Qt::ClosedHandCursor);
        return true;
      }
    }
    if (t == QEvent::MouseMove && m_panning) {
      auto *me = static_cast<QMouseEvent *>(e);
      int dx = m_panAnchorGlobal.x() - me->globalPos().x();
      m_scroll->horizontalScrollBar()->setValue(qMax(0, m_panAnchorScrollX + dx));
      return true;
    }
    if (t == QEvent::MouseButtonRelease && m_panning) {
      auto *me = static_cast<QMouseEvent *>(e);
      if (me->button() == Qt::MiddleButton || me->button() == Qt::LeftButton) {
        m_panning = false;
        auto *w = static_cast<QWidget *>(obj);
        if (m_spaceDown) w->setCursor(Qt::OpenHandCursor);
        else             w->unsetCursor();
        return true;
      }
    }
  }

  // ── Key events ────────────────────────────────────────────────────────────
  if (t != QEvent::ShortcutOverride && t != QEvent::KeyPress &&
      t != QEvent::KeyRelease)
    return false;

  // Check focus is inside this panel's subtree
  QWidget *fw = QApplication::focusWidget();
  bool inPanel = false;
  for (QWidget *w = fw; w; w = w->parentWidget())
    if (w == this) { inPanel = true; break; }

  if (!inPanel) return false;

  // ── S / T / C — tool selection, as announced by the toolbar tooltips ──────
  // Handled before the audio-track bail-out below so switching tool works
  // wherever the focus sits inside the animatic (the audio tracks don't use
  // these keys).  They are bound globally to drawing tools in
  // deftahoma2d.ini (T_Selection=S, T_Tape=T, T_ControlPointEditor=C), hence
  // the same two-phase claim/dispatch as the shot ops further down.  Bare keys
  // only, so Cmd+C (copy shots) is untouched.  Clicking the toolbar button
  // reuses its clicked() slot, keeping the checked state and the audio-track
  // razor in sync for free.
  if (t != QEvent::KeyRelease) {
    auto *tke = static_cast<QKeyEvent *>(e);
    QToolButton *toolBtn = nullptr;
    if (tke->modifiers() == Qt::NoModifier) {
      if (tke->key() == Qt::Key_S)      toolBtn = m_selectBtn;
      else if (tke->key() == Qt::Key_T) toolBtn = m_trimBtn;
      else if (tke->key() == Qt::Key_C) toolBtn = m_razorBtn;
    }
    if (toolBtn) {
      if (t == QEvent::KeyPress) toolBtn->click();
      tke->accept();
      return true;
    }
  }

  // Audio tracks handle their own shortcuts (Delete, Ctrl+C/X/V) — don't intercept.
  if (qobject_cast<ZtoryAudioTrack *>(fw)) return false;

  QKeyEvent *ke = static_cast<QKeyEvent *>(e);

  // Space key: track pressed state for pan mode; do NOT consume so play still works.
  if (ke->key() == Qt::Key_Space && !ke->isAutoRepeat()) {
    if (t == QEvent::KeyPress && !m_spaceDown) {
      m_spaceDown = true;
      m_ruler->setCursor(Qt::OpenHandCursor);
      m_track->setCursor(Qt::OpenHandCursor);
    } else if (t == QEvent::KeyRelease) {
      m_spaceDown = false;
      m_panning   = false;
      m_ruler->unsetCursor();
      m_track->unsetCursor();
    }
    return false;
  }

  if (t == QEvent::KeyRelease) return false;

  const bool cmd   = ke->modifiers() & Qt::ControlModifier;
  const bool shift = ke->modifiers() & Qt::ShiftModifier;
  const bool noMod = ke->modifiers() == Qt::NoModifier;

  const bool isDelete = noMod && (ke->key() == Qt::Key_Delete ||
                                  ke->key() == Qt::Key_Backspace);
  const bool isCopy   = cmd && !shift && ke->key() == Qt::Key_C;
  const bool isCut    = cmd && !shift && ke->key() == Qt::Key_X;
  const bool isPaste  = cmd && !shift && ke->key() == Qt::Key_V;
  const bool isClone  = cmd && !shift && ke->key() == Qt::Key_D;

  if (!isDelete && !isCopy && !isCut && !isPaste && !isClone) return false;

  // Paste works even with empty selection (inserts at end).
  // All other operations require at least one shot selected.
  if (!isPaste && m_track->selectedCols().empty()) return false;

  // Phase 1: claim the key to prevent CommandManager from stealing it
  if (t == QEvent::ShortcutOverride) { ke->accept(); return true; }

  // Phase 2: dispatch the shot operation
  if (isCopy)        onCopyShots();
  else if (isCut)    onCutShots();
  else if (isPaste)  onPasteShots();
  else if (isClone)  onCloneShots();
  else if (isDelete) onDeleteShots();

  ke->accept();
  return true;
}

void ZtoryAnimaticPanel::keyPressEvent(QKeyEvent *e) {
  const Qt::KeyboardModifiers mod = e->modifiers();
  const bool cmd  = mod & Qt::ControlModifier;
  const bool shift = mod & Qt::ShiftModifier;

  // ── Cmd+C / Cmd+X / Cmd+V — delegated to named slots ────────────────────
  if (cmd && !shift && e->key() == Qt::Key_C) { onCopyShots(); e->accept(); return; }
  if (cmd && !shift && e->key() == Qt::Key_X) { onCutShots();  e->accept(); return; }
  if (cmd && !shift && e->key() == Qt::Key_V) { onPasteShots(); e->accept(); return; }

  // Cmd+D — duplicate (clone) selected shots
  if (cmd && !shift && e->key() == Qt::Key_D) { onCloneShots(); e->accept(); return; }

  // Delete / Backspace — delete selected shots
  if (!cmd && (e->key() == Qt::Key_Delete || e->key() == Qt::Key_Backspace)) {
    onDeleteShots(); e->accept(); return;
  }

  // Cmd+N — add new shot after selection
  if (cmd && e->key() == Qt::Key_N) {
    onAddShot();
    e->accept();
    return;
  }

  // Ctrl+0 — Fit All: zoom to show the entire animatic
  if (cmd && e->key() == Qt::Key_0) {
    onFitAll();
    e->accept();
    return;
  }

  TPanel::keyPressEvent(e);
}

void ZtoryAnimaticPanel::keyReleaseEvent(QKeyEvent *e) {
  if (e->key() == Qt::Key_Space && !e->isAutoRepeat()) {
    m_spaceDown = false;
    m_panning   = false;
    m_ruler->unsetCursor();
    m_track->unsetCursor();
    e->accept();
    return;
  }
  TPanel::keyReleaseEvent(e);
}

void ZtoryAnimaticPanel::onShotClicked(int col) {
  // `col` is the shot's column in the MAIN xsheet.  Inside a sub-scene the
  // current xsheet is the shot's own, where that number addresses a completely
  // different column: clicking from shot to shot on the timeline while editing
  // one dragged the cursor to column 49 of a sub-scene whose content lives in
  // the first columns (Franco, 2026-09-21 — shot 490 is the 49th).
  // Selecting a shot on the timeline must not move the cursor inside the
  // sub-scene; entering one does, via positionCursorInsideShot().
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  if (scene && scene->getChildStack()->getAncestorCount() > 0) return;
  TApp::instance()->getCurrentColumn()->setColumnIndex(col);
}

void ZtoryAnimaticPanel::onShotDoubleClicked(int col) {
  if (ZtoryStoryboardLock::refuse()) return;  // locked: export only
  // On the shot you are inside: back to the animatic (ztorymodel.h).
  if (ztoryIsInsideShot(col)) {
    ztoryExitShot();
    return;
  }
  TApp *app = TApp::instance();
  ToonzScene *scene = app->getCurrentScene()->getScene();
  if (!scene) return;
  // Close any open sub-scene first
  while (scene->getChildStack()->getAncestorCount() > 0)
    CommandManager::instance()->execute("MI_CloseChild");
  app->getCurrentColumn()->setColumnIndex(col);
  TXsheet *xsh = app->getCurrentXsheet()->getXsheet();
  TXshColumn *column = xsh->getColumn(col);
  if (!column || column->isEmpty()) return;
  // BUG-01 fix: shots 2+ start at row r0 > 0; getCell(0,col) returned an
  // empty cell for them, so MI_OpenChild never fired.
  int r0 = 0, r1 = 0;
  // ignoreLastStop=true: skip the trailing SFH so the sub-scene's play
  // range mark-out matches the shot's actual animatic length, not +1.
  column->getRange(r0, r1, /*ignoreLastStop=*/true);
  // Measured now, on the main xsheet, before entering (see shotMarkOut).
  const int outF = ZtoryShotOps::shotMarkOut(xsh, col);
  TXshCell cell = xsh->getCell(r0, col);
  if (cell.m_level && cell.m_level->getChildLevel()) {
    app->getCurrentFrame()->setFrame(r0);
    CommandManager::instance()->execute("MI_OpenChild");
    // Set the native play range to the full animatic duration of this shot.
    // Do NOT clamp to subXsh->getFrameCount(): in Ztoryc the sub-scene
    // typically has fewer drawings than the animatic slot (implicit hold
    // fills the rest), so clamping would set mark-out to the drawing count
    // instead of the shot's timing.
    //
    // Cross-dissolve: extend the mark-out by the extra dissolve frames (XD-out
    // tail / XD-in head) so the animator sees and works on them.  Derived from
    // the persisted XD note columns, so it survives reload.  Mark-in stays at 0.
    // Mark-out = true length + half dissolve per side. It used the raw column
    // length, extras included, and then added the extras again: shot + WHOLE
    // dissolve instead of shot + half (Franco, 2026-09-24).
    if (outF >= 0) XsheetGUI::setPlayRange(0, outF, 1, false);
    ZtoryShotOps::positionCursorInsideShot(outF);
    // Keep the animatic controller's frame at the shot's main-xsheet row
    // so the animatic viewer renders at the correct position.
    ZtoryAnimaticController::instance()->setCurrentFrame(r0);
    // Switch the viewer panel to shot view (ZtoryAnimaticViewerPanel listens).
    ZtoryModel::instance()->activateShotForViewing(col);
  }
}

void ZtoryAnimaticPanel::onReturnToMain() {
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  if (!scene) return;
  while (scene->getChildStack()->getAncestorCount() > 0)
    CommandManager::instance()->execute("MI_CloseChild");
  // returnToAnimaticMode() in the viewer panel will also close the sub-scene,
  // but since we already closed it above it becomes a no-op there.
  ZtoryModel::instance()->requestReturnToViewer();
}

void ZtoryAnimaticPanel::onShotMoved(int col, int newStartFrame) {
  if (ZtoryStoryboardLock::refuseShotEdit()) return;  // locked: export only
  // NOTE: this signal fires after resequenceXsheet() has already run, so
  // delta computation from getRange() would always be 0.  Audio shifting
  // on ripple is handled directly inside onShotDurationChanged().
  Q_UNUSED(col); Q_UNUSED(newStartFrame);
}

// Split the ColumnLevel covering |splitFrame| into two parts using offset
// trimming — no audio frames are lost at the cut boundary.
// findSegments() iterates ColumnLevels directly, so both halves are
// independently selectable and draggable after the split.
static void splitAudioColumn(TXsheet *xsh, int audioCol, int splitFrame) {
  TXshColumn *ac = xsh ? xsh->getColumn(audioCol) : nullptr;
  TXshSoundColumn *sc = ac ? ac->getSoundColumn() : nullptr;
  if (!sc) return;
  sc->splitLevelAtFrame(splitFrame);
}

// Helper: insert a TStageObject keyframe (without undo) on every column
// and the first camera of the given child xsheet at 0-based |frame|.
static void addRazorKeyframes(TXshChildLevel *cl, int frame) {
  if (!cl) return;
  TXsheet *childXsh = cl->getXsheet();
  if (!childXsh) return;
  TStageObjectTree *tree = childXsh->getStageObjectTree();
  if (!tree) return;
  int numCols = childXsh->getColumnCount();
  for (int c = 0; c < numCols; c++) {
    if (ZtoryShotOps::isDissolveNote(childXsh, c)) continue;
    TStageObject *obj =
        tree->getStageObject(TStageObjectId::ColumnId(c), false);
    if (obj) obj->setKeyframeWithoutUndo(frame, /*keepCurves=*/true);
  }
  // What else moves: pegbars and the other cameras, when they have keys.
  for (int i = 0; i < tree->getStageObjectCount(); i++) {
    TStageObject *obj = tree->getStageObject(i);
    if (!obj || obj->getId().isColumn() ||
        obj->getId() == TStageObjectId::CameraId(0))
      continue;
    TStageObject::KeyframeMap kfs;
    obj->getKeyframes(kfs);
    if (!kfs.empty()) obj->setKeyframeWithoutUndo(frame, /*keepCurves=*/true);
  }
  TStageObject *cam =
      tree->getStageObject(TStageObjectId::CameraId(0), false);
  if (cam) cam->setKeyframeWithoutUndo(frame, /*keepCurves=*/true);
}

// Helper: materialize "hold" cells in a child xsheet.
// In Tahoma2D, drawing cells are stored only at transition points; intermediate
// frames are "held" (empty in storage but rendered as the previous drawing).
// Before trimming/shifting we must make held frames explicit so that neither
// shot ends up with empty columns at the cut boundary.
// |duration|   = total number of frames that the child xsheet must cover.
// |fillToEnd|  = when true, fill implicit holds all the way to duration-1
//                (needed for split so shiftChildXsheetBy has real cells to
//                shift even if the last drawing is before the cut point).
//                When false (default, merge), stop at lastContent to avoid
//                spurious held frames in merged sub-scenes where columns have
//                different time ranges.
void materializeCells(TXshChildLevel *cl, int duration, bool fillToEnd = false) {
  if (!cl) return;
  TXsheet *xsh = cl->getXsheet();
  if (!xsh) return;
  int nCols = xsh->getColumnCount();
  for (int c = 0; c < nCols; c++) {
    // Held to the end, a dissolve note would say the whole shot is dissolve.
    if (ZtoryShotOps::isDissolveNote(xsh, c)) continue;
    // Find the last row that actually has content in this column.
    int lastContent = -1;
    for (int r = std::min(duration, xsh->getFrameCount()) - 1; r >= 0; r--) {
      if (!xsh->getCell(r, c).isEmpty()) { lastContent = r; break; }
    }
    if (lastContent < 0) continue;  // column entirely empty up to duration

    // fillToEnd=true: fill holds all the way to duration-1 so that
    // shiftChildXsheetBy can find real cells even past lastContent.
    // fillToEnd=false (merge): stop at lastContent to avoid filling old
    // columns past their range in merged sub-scenes.
    int fillEnd = fillToEnd ? (duration - 1) : lastContent;

    TXshCell last;
    for (int r = 0; r <= fillEnd; r++) {
      TXshCell cell = xsh->getCell(r, c);
      if (!cell.isEmpty()) {
        if (cell.getFrameId().isStopFrame()) {
          // SFH terminates the implicit hold chain — do NOT propagate it into
          // subsequent empty frames; reset the carry cell.
          last = TXshCell();
        } else {
          last = cell;
        }
      } else if (!last.isEmpty()) {
        // Held frame: write the last explicit cell so it becomes explicit.
        xsh->setCell(r, c, last);
      }
    }
  }
}

// Keeps a pristine copy of the sub-scene at main column `col` for the undo of
// an operation that changes it IN PLACE (merge). UndoBoardState's snapshot
// holds only a POINTER to the level: undoing a merge put the main columns back
// but left the first shot's sub-scene with the second shot's drawings and the
// junction keys in it — hidden past its end, and the next merge showed them as
// extra panels (Franco, 2026-09-28, sh220+sh230 of an episode). Same technique as
// the razor: cloneChild deep-copies the sub-scene, its column is orphaned
// (the level pointer keeps it alive), and `before` is repointed at the copy.
void backupChildForUndo(int col, ZtoryBoardSnap &before) {
  // cloneChild works on the CURRENT xsheet: only when it is the main one.
  TXsheet *mainXsh = TApp::instance()->getCurrentXsheet()->getXsheet();
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  if (!scene || mainXsh != scene->getChildStack()->getTopXsheet()) return;
  TXshColumn *column = mainXsh ? mainXsh->getColumn(col) : nullptr;
  if (!column) return;
  int r0 = 0, r1 = 0;
  column->getRange(r0, r1);
  ColumnCmd::cloneChild(col);
  TUndoManager::manager()->popUndo(1);  // covered by the caller's UndoBoardState
  const int backupCol = col + 1;
  TXshLevelP backupLevel;
  for (int r = r0; r <= r1; r++) {
    TXshCell cell = mainXsh->getCell(r, backupCol);
    if (!cell.isEmpty() && cell.m_level && cell.m_level->getChildLevel()) {
      backupLevel = cell.m_level;
      break;
    }
  }
  mainXsh->removeColumn(backupCol);
  mainXsh->updateFrameCount();
  if (backupLevel)
    for (auto &s : before.shots)
      if (s.data.xsheetColumn == col) {
        s.level = backupLevel;
        break;
      }
}

// Helper: trim a child xsheet to |keepFrames| frames.
// Removes cells >= keepFrames and removes stage-object keyframes >= keepFrames.
void trimChildXsheetTo(TXshChildLevel *cl, int keepFrames) {
  if (!cl) return;
  TXsheet *xsh = cl->getXsheet();
  if (!xsh) return;
  int nCols = xsh->getColumnCount();
  for (int c = 0; c < nCols; c++) {
    // Up to the column's own last cell, not getFrameCount(): that one leaves
    // out a closing stop frame. The razor puts one at the cut, and merging the
    // two halves back left it in the middle of the shot, as a 1-frame panel.
    TXshColumn *column = xsh->getColumn(c);
    if (!column) continue;
    const int last = column->getMaxFrame();
    if (last >= keepFrames)
      xsh->clearCells(keepFrames, c, last - keepFrames + 1);
  }
  TStageObjectTree *tree = xsh->getStageObjectTree();
  if (tree) {
    auto trim = [&](TStageObject *obj) {
      if (!obj) return;
      TStageObject::KeyframeMap kfs;
      obj->getKeyframes(kfs);
      for (auto &kv : kfs)
        if (kv.first >= keepFrames)
          obj->removeKeyframeWithoutUndo(kv.first);
    };
    for (int i = 0; i < tree->getStageObjectCount(); i++)
      trim(tree->getStageObject(i));
  }
  xsh->updateFrameCount();
}

// Helper: shift a child xsheet left by |offset| frames.
// Cells at [offset .. end] become [0 .. end-offset].
// Stage-object keyframes are shifted by -offset; keyframes < 0 are removed.
static void shiftChildXsheetBy(TXshChildLevel *cl, int offset) {
  if (!cl || offset <= 0) return;
  TXsheet *xsh = cl->getXsheet();
  if (!xsh) return;
  int nCols = xsh->getColumnCount();
  // Including the closing stop frames, which getFrameCount() leaves out: they
  // must move with the cells they close, not stay behind at the old row.
  int maxF = xsh->getFrameCount();
  for (int c = 0; c < nCols; c++)
    if (TXshColumn *column = xsh->getColumn(c))
      maxF = std::max(maxF, column->getMaxFrame() + 1);
  int keep = maxF - offset;
  if (keep <= 0) { /* nothing would remain */ return; }
  for (int c = 0; c < nCols; c++) {
    std::vector<TXshCell> buf(keep);
    for (int r = 0; r < keep; r++)
      buf[r] = (offset + r < maxF) ? xsh->getCell(offset + r, c) : TXshCell();
    for (int r = 0; r < maxF; r++) xsh->clearCells(r, c);
    for (int r = 0; r < keep; r++)
      if (!buf[r].isEmpty()) xsh->setCell(r, c, buf[r]);
  }
  ZtoryShotOps::SubSceneKeys(xsh).shiftBy(-offset);
  xsh->updateFrameCount();
}

// Gives a column created by the merge the state of the one it comes from: eye,
// preview, lock, opacity, mask, filter, «Exclude from Panels».  Without it a
// reference hidden in the second shot came back visible.  Folders are not
// rebuilt by the merge, so what a column got from its folder becomes its own;
// insertColumn() may have put the new one in a folder of the first shot.
static void copyColumnState(const TXshColumn *src, TXshColumn *dst,
                            int frameOffset) {
  dst->removeFromAllFolders();
  dst->setCamstandVisible(src->isCamstandVisible());
  dst->setPreviewVisible(src->isPreviewVisible());
  dst->lock(src->isLocked());
  dst->setExcludedFromPanels(src->isExcludedFromPanels());
  dst->setIsMask(src->isMask());
  dst->setInvertedMask(src->isInvertedMask());
  dst->setMaskScope(src->getMaskScope());
  dst->setAlphaLocked(src->isAlphaLocked());
  dst->setOpacity(src->getOpacity());
  dst->setColorFilterId(src->getColorFilterId());
  dst->setColorTag(src->getColorTag());

  const TDoubleParam *srcCurve = src->getOpacityCurve();
  TDoubleParam *dstCurve       = dst->getOpacityCurve();
  dstCurve->setDefaultValue(srcCurve->getDefaultValue());
  std::map<int, TDoubleKeyframe> keys;
  for (int k = 0; k < srcCurve->getKeyframeCount(); k++) {
    keys[k] = srcCurve->getKeyframe(k);
    keys[k].m_frame += frameOffset;
  }
  if (!keys.empty()) {
    dstCurve->clearKeyframes();
    for (const auto &key : keys) dstCurve->setKeyframe(key.second);
  }
}

// The same for its stage object: the name, and the position, scale and centre
// set without a key (the keys are copied one by one by the caller).
static void copyObjectRestState(const TStageObject *src, TStageObject *dst) {
  if (src->hasSpecifiedName()) dst->setName(src->getName());
  TPointD center, offset;
  src->getCenterAndOffset(center, offset);
  dst->setCenterAndOffset(center, offset);
  dst->setNoScaleZ(src->getNoScaleZ());
  for (int c = 0; c < TStageObject::T_ChannelCount; c++) {
    const auto channel = (TStageObject::Channel)c;
    TDoubleParam *from = src->getParam(channel), *to = dst->getParam(channel);
    if (from && to) to->setDefaultValue(from->getDefaultValue());
  }
}

// Helper: merge srcCl's content into dstCl starting at |dstOffset|.
//
// Design rules (matching the cut behaviour):
//  - Each drawing column of srcCl is appended as a NEW column in dstCl so
//    that the two shots never share column indices (no cell/keyframe mixing).
//  - The camera track IS shared: srcCl's camera keyframes are copied (with
//    offset) into dstCl's existing camera object.
//  - Boundary keyframes are inserted at the junction to freeze animation:
//      dstOffset-1 : added BEFORE inserting new cols (only existing cols)
//      dstOffset   : added AFTER  inserting new cols (all cols incl. new)
//      dstOffset+srcDuration-1 : added AFTER (end of the new segment, needed
//                                for 3+-shot merges where it becomes a middle).
//  - srcCl's cells are materialized (held cells → explicit) before copying.
//  - |srcHead| rows at the top of srcCl are left out: the held frames of an
//    incoming dissolve, which ends with the cut it belonged to.
void mergeChildXsheetContent(TXshChildLevel *dstCl,
                                    TXshChildLevel *srcCl,
                                    int dstOffset, int srcDuration,
                                    int srcHead = 0) {
  if (!dstCl || !srcCl) return;
  TXsheet *dstXsh = dstCl->getXsheet();
  TXsheet *srcXsh = srcCl->getXsheet();
  if (!dstXsh || !srcXsh) return;

  // The columns to copy, and which of them are locked: an edit needs them all
  // unlocked, the copies take the lock back at the end.
  std::vector<int> srcCols;
  std::vector<bool> srcLocked;
  for (int c = 0; c < srcXsh->getColumnCount(); c++) {
    if (ZtoryShotOps::isDissolveNote(srcXsh, c)) continue;
    srcCols.push_back(c);
    srcLocked.push_back(srcXsh->getColumn(c) && srcXsh->getColumn(c)->isLocked());
  }
  ZtoryShotOps::ColumnsUnlocked unlockedSrc(srcXsh), unlockedDst(dstXsh);

  // Step 1: materialize srcCl's held cells for its full duration.
  materializeCells(srcCl, srcHead + srcDuration);
  // Keys at both ends of what is copied, so that nothing outside them is
  // needed.  The source goes back as it was: the undo shows it again.
  ZtoryShotOps::SubSceneKeys srcKeys(srcXsh);
  addRazorKeyframes(srcCl, srcHead);
  addRazorKeyframes(srcCl, srcHead + srcDuration - 1);
  auto copyKeys = [=](const TStageObject *from, TStageObject *to) {
    TStageObject::KeyframeMap kfs;
    from->getKeyframes(kfs);
    for (const auto &kv : kfs)
      if (kv.first >= srcHead && kv.first < srcHead + srcDuration)
        to->setKeyframeWithoutUndo(kv.first - srcHead + dstOffset, kv.second);
  };

  // Step 2: keyframe at end of previous content — BEFORE inserting new cols.
  // This pins only the already-existing dst columns at that boundary.
  addRazorKeyframes(dstCl, dstOffset - 1);
  // With «Implicit Hold» on, the last drawings would stay under the next shot.
  if (Preferences::instance()->isImplicitHoldEnabled())
    for (int c = 0; c < dstXsh->getColumnCount(); c++) {
      TXshColumn *column = dstXsh->getColumn(c);
      if (!column || column->isEmpty() || column->getSoundColumn() ||
          column->getSoundTextColumn())
        continue;
      const TXshCell last = dstXsh->getCell(dstOffset - 1, c);
      if (!last.isEmpty() && !last.getFrameId().isStopFrame())
        dstXsh->setCell(dstOffset, c,
                        TXshCell(last.m_level, TFrameId(TFrameId::STOP_FRAME)));
    }

  // Step 3: append new columns in dstXsh for each drawing column of srcCl.
  int srcNCols    = (int)srcCols.size();
  int dstColBase  = dstXsh->getColumnCount(); // first new column index
  for (int c = 0; c < srcNCols; c++)
    dstXsh->insertColumn(dstColBase + c);

  // Step 4: copy cells into the new columns at dstOffset.
  for (int c = 0; c < srcNCols; c++) {
    for (int r = 0; r < srcDuration; r++) {
      TXshCell cell = srcXsh->getCell(srcHead + r, srcCols[c]);
      if (!cell.isEmpty())
        dstXsh->setCell(dstOffset + r, dstColBase + c, cell);
    }
    // After the cells: a locked column takes none.
    TXshColumn *srcColumn = srcXsh->getColumn(srcCols[c]);
    TXshColumn *dstColumn = dstXsh->getColumn(dstColBase + c);
    if (srcColumn && dstColumn && !srcColumn->getFolderColumn()) {
      copyColumnState(srcColumn, dstColumn, dstOffset - srcHead);
      dstColumn->lock(srcLocked[c]);
    }
  }

  // Step 5: position, plastic deformation and keys of the columns, the pegbars
  // they hang from, and who hangs from whom.
  TStageObjectTree *srcTree = srcXsh->getStageObjectTree();
  TStageObjectTree *dstTree = dstXsh->getStageObjectTree();
  std::map<TStageObjectId, TStageObjectId> copies;
  for (int c = 0; c < srcNCols; c++)
    copies[TStageObjectId::ColumnId(srcCols[c])] =
        TStageObjectId::ColumnId(dstColBase + c);
  for (int c = 0; c < srcNCols; c++) {
    TStageObject *obj =
        srcTree->getStageObject(TStageObjectId::ColumnId(srcCols[c]), false);
    for (int depth = 0; obj && depth < 100; depth++) {
      const TStageObjectId id = obj->getParent();
      if (id.isPegbar() && !copies.count(id)) {
        int n = 0;  // one the first shot does not have
        while (dstTree->getStageObject(TStageObjectId::PegbarId(n), false)) n++;
        copies[id] = TStageObjectId::PegbarId(n);
        dstTree->getStageObject(copies[id], true);
      }
      obj = id == TStageObjectId::NoneId ? nullptr
                                         : srcTree->getStageObject(id, false);
    }
  }
  for (const auto &copy : copies) {
    const TStageObject *srcObj = srcTree->getStageObject(copy.first, false);
    TStageObject *dstObj       = dstTree->getStageObject(copy.second, false);
    if (!srcObj || !dstObj) continue;
    copyObjectRestState(srcObj, dstObj);
    if (PlasticSkeletonDeformationP sd = srcObj->getPlasticSkeletonDeformation()) {
      dstObj->setPlasticSkeletonDeformation(new PlasticSkeletonDeformation(*sd));
      // It brings its keys, at the rows of the source.
      TStageObject::KeyframeMap kfs;
      dstObj->getKeyframes(kfs);
      for (const auto &kv : kfs) dstObj->removeKeyframeWithoutUndo(kv.first);
    }
    copyKeys(srcObj, dstObj);
  }
  for (const auto &copy : copies) {
    const TStageObject *srcObj = srcTree->getStageObject(copy.first, false);
    TStageObject *dstObj       = dstTree->getStageObject(copy.second, false);
    if (!srcObj || !dstObj) continue;
    const TStageObjectId parent = srcObj->getParent();
    const auto it               = copies.find(parent);
    if (it != copies.end())
      dstObj->setParent(it->second);
    else if (parent.isTable() || parent == TStageObjectId::CameraId(0))
      dstObj->setParent(parent);  // shared by the two shots
    else
      continue;
    dstObj->setParentHandle(srcObj->getParentHandle());
    dstObj->setHandle(srcObj->getHandle());
  }

  // Step 7a: boundary keyframe at start of new segment — pins all columns
  // (including the new drawing columns) at their current interpolated values.
  // Must run BEFORE copying the src camera keyframes: the single-arg
  // setKeyframeWithoutUndo() materialises the interpolated value at that frame,
  // so it would overwrite the correct second-shot camera value if called after.
  addRazorKeyframes(dstCl, dstOffset);

  // Step 6: the camera, one for both shots.  After step 7a, whose key at the
  // junction holds the first shot's framing; the second starts from its own,
  // also when its camera never moves.
  {
    TStageObject *srcCam =
        srcTree->getStageObject(TStageObjectId::CameraId(0), false);
    TStageObject *dstCam =
        dstTree->getStageObject(TStageObjectId::CameraId(0), false);
    if (srcCam && dstCam) copyKeys(srcCam, dstCam);
  }

  srcKeys.shiftBy(0);

  // Step 7b: boundary keyframe at end of new segment.
  addRazorKeyframes(dstCl, dstOffset + srcDuration - 1);

  dstXsh->updateFrameCount();
}

static void removeXDNoteCol(TXsheet *subXsh, const std::string &name);
static void addXDNoteCol(TXsheet *subXsh, int startRow, int count,
                         const std::string &name, bool keysMoved = false);

namespace ZtoryShotOps {
std::vector<TXshLevelP> mergeShotColumns(std::vector<int> cols,
                                         ZtoryBoardSnap *before) {
  std::vector<TXshLevelP> removed;
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  TXsheet *xsh      = scene ? scene->getChildStack()->getTopXsheet() : nullptr;
  if (!xsh || cols.size() < 2) return removed;
  auto childOf = [xsh](int col, int r0, int r1) -> TXshChildLevel * {
    for (int r = r0; r <= r1; r++) {
      TXshCell cell = xsh->getCell(r, col);
      if (!cell.isEmpty() && cell.m_level && cell.m_level->getChildLevel())
        return cell.m_level->getChildLevel();
    }
    return nullptr;
  };
  auto shotAt = [](int col) -> ShotData * {
    ZtoryModel *m = ZtoryModel::instance();
    for (int i = 0; i < m->shotCount(); i++)
      if (m->shot(i).xsheetColumn == col) return &m->shot(i);
    return nullptr;
  };
  // Without the rows a dissolve exposes over the neighbours, every column is as
  // long as its shot.  The caller's resequence puts them back.
  teardownCrossDissolves(xsh);
  // In timeline order.
  std::sort(cols.begin(), cols.end(), [xsh](int a, int b) {
    int r0a = 0, r1a = 0, r0b = 0, r1b = 0;
    if (xsh->getColumn(a)) xsh->getColumn(a)->getRange(r0a, r1a);
    if (xsh->getColumn(b)) xsh->getColumn(b)->getRange(r0b, r1b);
    return r0a < r0b;
  });
  const int dstCol      = cols[0];
  TXshColumn *dstColumn = xsh->getColumn(dstCol);
  if (!dstColumn) return removed;
  // ignoreLastStop: the trailing stop frame is not a frame of the shot;
  // appendAt lands on it and the new cells overwrite it.
  int dstR0 = 0, dstR1 = 0;
  dstColumn->getRange(dstR0, dstR1, /*ignoreLastStop=*/true);
  TXshChildLevel *dstCl = childOf(dstCol, dstR0, dstR1);
  if (!dstCl) return removed;
  int appendAt     = dstR1 + 1;
  // Rows of its sub-scene: the held frames of an incoming dissolve stay at the
  // top, those of the outgoing one go with the cut they belonged to.
  const int dstHead = xdInHeadOffset(dstCl->getXsheet());
  int dstDuration   = dstHead + dstR1 - dstR0 + 1;
  int lastFrameNum  = dstDuration;  // 1-based frame index for continuation
  if (before) backupChildForUndo(dstCol, *before);
  // Where the rows of each shot end up, for the undo (ZtoryRowsMove).
  auto snapIndex = [before](int col) {
    for (int i = 0; before && i < (int)before->shots.size(); i++)
      if (before->shots[i].data.xsheetColumn == col) return i;
    return -1;
  };
  const int dstBefore = snapIndex(dstCol);
  int dstAfter        = dstBefore;
  for (int i = 1; i < (int)cols.size(); i++)
    if (snapIndex(cols[i]) >= 0 && snapIndex(cols[i]) < dstBefore) dstAfter--;
  if (before) before->moves = {{dstAfter, 0, dstBefore, 0, dstDuration}};
  // Materialize held cells, then trim to the timeline duration: frames of the
  // sub-scene beyond it (hidden from the main xsheet) would overlap the
  // incoming content, inserted from row dstDuration.
  {
    ColumnsUnlocked unlocked(dstCl->getXsheet());
    materializeCells(dstCl, dstDuration);
    // A movement that goes on past the cut keeps its value there.
    addRazorKeyframes(dstCl, dstDuration - 1);
    trimChildXsheetTo(dstCl, dstDuration);
    removeXDNoteCol(dstCl->getXsheet(), kXDOutName);
  }
  if (ShotData *dstShot = shotAt(dstCol)) dstShot->transitionFrames = 0;
  std::vector<int> srcCols;
  for (int i = 1; i < (int)cols.size(); i++) {
    const int srcCol      = cols[i];
    TXshColumn *srcColumn = xsh->getColumn(srcCol);
    if (!srcColumn) continue;
    int r0 = 0, r1 = 0;
    srcColumn->getRange(r0, r1, /*ignoreLastStop=*/true);
    const int duration    = r1 - r0 + 1;
    TXshChildLevel *srcCl = childOf(srcCol, r0, r1);
    TXsheet *srcXsh       = srcCl ? srcCl->getXsheet() : nullptr;
    const int srcHead     = xdInHeadOffset(srcXsh);
    // The last shot's outgoing dissolve becomes the merged shot's.
    const int tail = i + 1 == (int)cols.size() ? xdOutTailCount(srcXsh) : 0;
    // Its panels follow, with their texts and lights: they went away with the
    // source shot, and the dialogue of every shot but the first was lost.
    ShotData *dstShot = shotAt(dstCol), *srcShot = shotAt(srcCol);
    if (dstShot && srcShot)
      for (PanelData pd : srcShot->panels) {
        pd.startFrame = std::max(0, pd.startFrame - srcHead);
        if (pd.startFrame >= duration) continue;
        pd.startFrame += lastFrameNum;
        dstShot->panels.push_back(pd);
      }
    if (dstShot && srcShot && tail > 0)
      dstShot->transitionFrames = srcShot->transitionFrames;
    if (before)
      before->moves.push_back(
          {dstAfter, lastFrameNum, snapIndex(srcCol), srcHead, duration});
    // New columns per shot, shared camera, boundary keys at the junction.
    mergeChildXsheetContent(dstCl, srcCl, lastFrameNum, duration + tail, srcHead);
    addXDNoteCol(dstCl->getXsheet(), lastFrameNum + duration, tail, kXDOutName);
    for (int r = 0; r < duration; r++)
      xsh->setCell(appendAt + r, dstCol, TXshCell(dstCl, TFrameId(++lastFrameNum)));
    appendAt += duration;
    srcCols.push_back(srcCol);
  }
  // The sources go like a Delete: their sub-scenes, now empty, leave the cast
  // (their drawings live on inside the destination and stay).
  removed = deleteShotColumns(srcCols);
  TApp::instance()->getCurrentXsheet()->notifyXsheetChanged();
  return removed;
}
}  // namespace ZtoryShotOps

void ZtoryAnimaticPanel::onMergeShots() {
  if (ZtoryStoryboardLock::refuseShotEdit()) return;  // locked: export only
  StoryboardPanel *board = findBoardPanel();
  ZtoryBoardSnap before;
  before = ztoryCaptureShotSnapshot();  // from the model (step 6)

  // Own selection if >= 2; otherwise the shared one (set by the Board).
  const std::set<int> *selPtr = &m_track->selectedCols();
  const std::set<int> &shared = ZtoryModel::instance()->sharedSelection();
  if (selPtr->size() < 2 && shared.size() >= 2) selPtr = &shared;
  if (selPtr->size() < 2) return;
  const std::vector<int> cols(selPtr->begin(), selPtr->end());

  // The same Merge as the Board's (step 5), from inside a sub-scene too.
  ZtoryShotOps::closeSubScenes();
  std::vector<TXshLevelP> removedLevels =
      ZtoryShotOps::mergeShotColumns(cols, &before);
  ZtoryModel::instance()->resequenceXsheet();
  m_track->refreshFromScene();

  {
    auto after = ztoryCaptureShotSnapshot();
    TUndoManager::manager()->add(
        new UndoBoardState(board, tr("Merge Shots"), std::move(before),
                           std::move(after), std::move(removedLevels)));
  }
}

// ── Board sync contract ───────────────────────────────────────────────────────
// REGOLA: NON emettere shotAdded/shotRemovedAt dopo resequenceXsheet() in
// nessuna delle funzioni qui sotto. Il Board si sincronizza esclusivamente via:
//   resequenceXsheet() → emit modelReset()
//   → StoryboardPanel::onModelResequenced() → refreshFromScene() (se count ≠)
// Emettere shotAdded/shotRemovedAt DOPO causa double-update:
// onModelResequenced() ha già ricostruito il Board da xsheet ground-truth,
// poi il segnale ridondante inserisce/rimuove un shot in più → Board errato.
// ─────────────────────────────────────────────────────────────────────────────

// ---- Add Shot ----
void ZtoryAnimaticPanel::onAddShot() {
  if (ZtoryStoryboardLock::refuseShotEdit()) return;  // locked: export only
  if (!ZtoryModel::assertMainXsheet(/*showWarning=*/false)) {
    // Inside a sub-scene: instead of refusing with a warning, behave like the
    // global New Shot After Current — add after the shot being edited and
    // re-enter it so the artist keeps drawing.
    if (StoryboardPanel *board = findBoardPanel())
      board->newShotAfterCurrent();
    return;
  }

  TApp *app = TApp::instance();
  ToonzScene *scene = app->getCurrentScene()->getScene();
  if (!scene) return;
  TXsheet *xsh = scene->getChildStack()->getTopXsheet();
  if (!xsh) return;

  StoryboardPanel *board = findBoardPanel();
  ZtoryBoardSnap before;
  before = ztoryCaptureShotSnapshot();  // from the model (step 6)

  // After the rightmost selected shot, or after the last shot (not after the
  // sound columns, where the end of the xsheet used to put it).
  int insertAt = ZtoryShotOps::columnAfterLastShot(xsh);
  const std::set<int> *selPtr = &m_track->selectedCols();
  const std::set<int> &shared = ZtoryModel::instance()->sharedSelection();
  if (selPtr->empty() && !shared.empty()) selPtr = &shared;
  if (!selPtr->empty())
    insertAt = *std::max_element(selPtr->begin(), selPtr->end()) + 1;

  // The same Add as the Board's (step 5).
  TXshChildLevel *addedLevel = ZtoryShotOps::insertNewShot(insertAt);
  if (!addedLevel) return;
  ZtoryModel::instance()->resequenceXsheet();
  m_track->refreshFromScene();
  // Board syncs via resequenceXsheet() → modelReset() → onModelResequenced()
  // (xsheet count check). No shotAdded() needed — it would cause double-insert.

  {
    auto after = ztoryCaptureShotSnapshot();
    TUndoManager::manager()->add(new UndoBoardState(
        board, tr("Add Shot"), std::move(before), std::move(after), {},
        {TXshLevelP(addedLevel)}));
  }
}

void ZtoryAnimaticPanel::onMergeWithNext(int col) {
  if (ZtoryStoryboardLock::refuseShotEdit()) return;  // locked: export only
  if (!ZtoryModel::assertMainXsheet(/*showWarning=*/true)) return;

  StoryboardPanel *board = findBoardPanel();
  ZtoryBoardSnap before;
  before = ztoryCaptureShotSnapshot();  // from the model (step 6)

  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  TXsheet *xsh      = scene ? scene->getChildStack()->getTopXsheet() : nullptr;
  const int nextCol = ZtoryShotOps::nextShotColumn(xsh, col);
  if (nextCol < 0) return;
  // The same Merge as the others (step 5), on two shots.
  std::vector<TXshLevelP> removedLevels = ZtoryShotOps::mergeShotColumns(
      {col, nextCol}, &before);
  ZtoryModel::instance()->resequenceXsheet();
  m_track->refreshFromScene();

  {
    auto after = ztoryCaptureShotSnapshot();
    TUndoManager::manager()->add(
        new UndoBoardState(board, tr("Merge with Next"), std::move(before),
                           std::move(after), std::move(removedLevels)));
  }
}

// Helper: log column range to debug file

// The panels after a razor cut go with the second half, texts and lights too:
// the new shot used to start blank, and their dialogue stayed in the first.
static void movePanelsToSecondHalf(int col, int newCol, int splitRel) {
  ZtoryModel *model = ZtoryModel::instance();
  model->reconcileWithXsheet();  // the model's entry for the new column
  const int from = model->shotIndexForCol(col),
            to   = model->shotIndexForCol(newCol);
  if (from < 0 || to < 0 || from == to) return;
  std::vector<PanelData> &first = model->shot(from).panels;
  if (first.empty()) return;

  std::vector<PanelData> kept, moved;
  for (const PanelData &pd : first)
    (pd.startFrame < splitRel ? kept : moved).push_back(pd);
  if (kept.empty()) return;
  for (PanelData &pd : moved) pd.startFrame -= splitRel;
  if (moved.empty() || moved.front().startFrame > 0) {
    // The cut falls inside a drawing: the second half opens on the same one,
    // with its light. What is said there stays where it was written.
    PanelData pd = kept.back();
    pd.startFrame = 0;
    pd.dialog.clear();
    pd.action.clear();
    pd.notes.clear();
    moved.insert(moved.begin(), pd);
  }
  // The outgoing dissolve is the second half's now.
  model->shot(to).transitionFrames   = model->shot(from).transitionFrames;
  model->shot(from).transitionFrames = 0;
  // Durations are counted again by the Board, from the two sub-scenes.
  first                  = std::move(kept);
  model->shot(to).panels = std::move(moved);
}

void ZtoryAnimaticPanel::onRazorRequested(int col, int splitFrame) {
  if (ZtoryStoryboardLock::refuseShotEdit()) return;  // locked: export only
  if (!ZtoryModel::assertMainXsheet(/*showWarning=*/true)) return;

  // A razor cut does not move any absolute frame position (shot 1 keeps its
  // frames, shot 2 takes the tail in a new column at the same frames), so the
  // view should stay put.  notifyXsheetChanged() schedules a cascade of deferred
  // refreshFromScene() calls; set m_restoreScrollX so each of them re-pins the
  // scroll, then clear it once the cascade has drained.
  if (m_scroll) m_restoreScrollX = m_scroll->horizontalScrollBar()->value();

  StoryboardPanel *board = findBoardPanel();
  ZtoryBoardSnap before;
  before = ztoryCaptureShotSnapshot();  // from the model (step 6)

  TApp *app = TApp::instance();
  ToonzScene *scene = app->getCurrentScene()->getScene();
  if (!scene) return;
  TXsheet *mainXsh = scene->getChildStack()->getTopXsheet();
  if (!mainXsh) return;

  TXshColumn *srcColumn = mainXsh->getColumn(col);
  if (!srcColumn) return;
  int r0 = 0, r1 = 0;
  // ignoreLastStop=true: exclude the trailing SFH placed by resequenceXsheet()
  // so that totalDuration and secondHalf are the real frame counts.
  srcColumn->getRange(r0, r1, /*ignoreLastStop=*/true);
  {
    int start = r0, length = r1 - r0 + 1;
    ZtoryShotOps::shotTrueSpan(mainXsh, col, start, length);
    if (splitFrame <= start || splitFrame >= start + length) return;
  }
  // Without the rows a dissolve exposes over the neighbours; resequenceXsheet()
  // puts them back.
  ZtoryShotOps::teardownCrossDissolves(mainXsh);
  srcColumn->getRange(r0, r1, /*ignoreLastStop=*/true);
  // frames that stay in the original shot (rows r0..splitFrame-1)
  const int splitMain = splitFrame - r0;
  int totalDuration = r1 - r0 + 1;
  int secondHalf    = totalDuration - splitMain;  // frames for the new shot

  // Grab original child level before cloning.
  TXshChildLevel *origCL = nullptr;
  for (int r = r0; r <= r1; r++) {
    TXshCell cell = mainXsh->getCell(r, col);
    if (!cell.isEmpty() && cell.m_level && cell.m_level->getChildLevel()) {
      origCL = cell.m_level->getChildLevel();
      break;
    }
  }
  if (!origCL) {
    ZtoryModel::instance()->resequenceXsheet();  // the dissolves, back
    return;
  }
  // The same cut in ROWS of the sub-scene, where the held frames of the
  // incoming dissolve come first and those of the outgoing one last.
  const int splitRel = ZtoryShotOps::xdInHeadOffset(origCL->getXsheet()) + splitMain;
  const int subRows  = splitRel + secondHalf +
                      ZtoryShotOps::xdOutTailCount(origCL->getXsheet());

  // ── Step 0: pristine backup of the original sub-scene for a lossless undo ──
  // The split mutates origCL IN PLACE (trimChildXsheetTo below removes the tail
  // drawings).  UndoBoardState's snapshot only stores a POINTER to the level, so
  // undo would re-expose the already-trimmed origCL and the second half would be
  // gone.  Clone origCL into a standalone level NOW (cloneChild deep-copies the
  // whole sub-scene), orphan its column, and repoint the `before` snapshot at the
  // clone — so undo restores every original drawing.
  backupChildForUndo(col, before);  // same helper as the merges
  for (int i = 0; i < (int)before.shots.size(); i++)
    if (before.shots[i].data.xsheetColumn == col)
      before.moves = {{i, 0, i, 0, splitRel}, {i + 1, 0, i, splitRel, secondHalf}};

  // The clone copies the columns unlocked: it takes its locks at the end.
  std::vector<int> lockedCols;
  for (int c = 0; c < origCL->getXsheet()->getColumnCount(); c++)
    if (TXshColumn *column = origCL->getXsheet()->getColumn(c))
      if (column->isLocked(false)) lockedCols.push_back(c);
  ZtoryShotOps::ColumnsUnlocked unlocked(origCL->getXsheet());

  // ── Step 1: materialize held cells for the full shot duration ──────────────
  // Tahoma2D stores drawing cells only at transition points; intermediate
  // frames are empty in storage ("held"). We must make them explicit so that
  // after trim/shift neither shot has gaps at the cut boundary.
  // fillToEnd=true: fill holds all the way to totalDuration-1 so that
  // shiftChildXsheetBy can find real cells even when splitRel > lastContent.
  materializeCells(origCL, subRows, /*fillToEnd=*/true);

  // ── Step 2: bake boundary keyframes BEFORE cloning ────────────────────────
  // Adding keyframes to origCL now means the clone inherits them automatically.
  // splitRel-1 = last frame of shot 1; splitRel = first frame of shot 2.
  addRazorKeyframes(origCL, splitRel - 1);
  addRazorKeyframes(origCL, splitRel);

  // ── Step 3: Clone ──────────────────────────────────────────────────────────
  ColumnCmd::cloneChild(col);
  TUndoManager::manager()->popUndo(1);  // strip CloneChildUndo: our UndoBoardState covers this
  int newCol = col + 1;

  // Grab clone's child level.
  TXshChildLevel *cloneCL = nullptr;
  for (int r = r0; r <= r1; r++) {
    TXshCell cell = mainXsh->getCell(r, newCol);
    if (!cell.isEmpty() && cell.m_level && cell.m_level->getChildLevel()) {
      cloneCL = cell.m_level->getChildLevel();
      break;
    }
  }

  // ── Step 4: Trim original child xsheet to splitRel frames ─────────────────
  // Also removes stage-object keyframes beyond the cut point.
  trimChildXsheetTo(origCL, splitRel);
  removeXDNoteCol(origCL->getXsheet(), kXDOutName);

  // ── Step 4b: Place SFH at frame splitRel in Shot 1's sub-scene columns ─────
  // After materialization + trim, every frame 0..splitRel-1 that had content
  // is a real cell. Placing STOP_FRAME at splitRel prevents the last drawing
  // from bleeding as an implicit hold if the sub-scene is opened for editing.
  // onMatchSubsceneDuration correctly skips it via ignoreLastStop=true.
  {
    TXsheet *origXsh = origCL->getXsheet();
    int origNCols = origXsh->getColumnCount();
    for (int c = 0; c < origNCols; c++) {
      TXshColumn *oc = origXsh->getColumn(c);
      if (!oc || oc->isEmpty() || ZtoryShotOps::isDissolveNote(origXsh, c))
        continue;
      int cr0 = 0, cr1 = 0;
      oc->getRange(cr0, cr1);
      if (cr1 < 0) continue;
      // Find any real drawing cell to get the level pointer for the SFH.
      TXshLevelP sfhLevel;
      for (int r = cr0; r <= cr1; r++) {
        TXshCell cell = origXsh->getCell(r, c);
        if (!cell.isEmpty() && !cell.getFrameId().isStopFrame() && cell.m_level) {
          sfhLevel = cell.m_level;
          break;
        }
      }
      if (sfhLevel)
        origXsh->setCell(splitRel, c,
                         TXshCell(sfhLevel, TFrameId(TFrameId::STOP_FRAME)));
    }
    origXsh->updateFrameCount();
  }

  // ── Step 5: Shift clone child xsheet left by splitRel ─────────────────────
  // Cells and keyframes at [splitRel..end] become [0..secondHalf-1].
  shiftChildXsheetBy(cloneCL, splitRel);
  if (cloneCL) {
    for (int c : lockedCols)
      if (TXshColumn *column = cloneCL->getXsheet()->getColumn(c))
        column->lock(true);
    // Last: it may shift the columns after it.
    removeXDNoteCol(cloneCL->getXsheet(), kXDInName);
  }

  // ── Step 6: Fix main-xsheet columns ───────────────────────────────────────
  // Trim original column: remove the tail (secondHalf cells).
  mainXsh->removeCells(r0 + splitMain, col, secondHalf);

  // Rebuild clone column: wipe then repopulate with TFrameId(1..secondHalf).
  mainXsh->clearCells(r0, newCol, totalDuration + 2);
  if (cloneCL) {
    for (int r = 0; r < secondHalf; r++)
      mainXsh->setCell(r0 + r, newCol, TXshCell(cloneCL, TFrameId(r + 1)));
  }

  mainXsh->updateFrameCount();
  movePanelsToSecondHalf(col, newCol, splitRel);
  app->getCurrentXsheet()->notifyXsheetChanged();
  ZtoryModel::instance()->resequenceXsheet();

  // Linked razor: also split audio tracks at the same absolute frame.
  // cloneChild(col) inserted a new column at newCol=col+1, shifting every
  // column that was at index >= newCol by +1.  m_audioTracks still carry
  // pre-insert indices, so we must correct them before accessing the xsheet.
  struct AudioRazorEntry { int oldIdx; int newIdx; TXshSoundColumn *before = nullptr; };
  QList<AudioRazorEntry> audioEntries;
  if (m_audioLinked) {
    for (auto *at : m_audioTracks) {
      int oldIdx = at->columnIndex();
      int newIdx = (oldIdx >= newCol) ? oldIdx + 1 : oldIdx;
      TXshColumn *c = mainXsh->getColumn(newIdx);
      TXshSoundColumn *sc = c ? c->getSoundColumn() : nullptr;
      if (!sc) continue;  // shouldn't happen, but skip non-sound columns
      AudioRazorEntry e;
      e.oldIdx = oldIdx;
      e.newIdx = newIdx;
      e.before = dynamic_cast<TXshSoundColumn *>(sc->clone());
      audioEntries.append(e);
    }
    for (auto &e : audioEntries) splitAudioColumn(mainXsh, e.newIdx, splitFrame);
  }

  m_track->refreshFromScene();
  refreshAudioTracks();

  // Group board state + audio edits into a single undoable step.
  {
    TUndoScopedBlock undoBlock;
    {
      auto after = ztoryCaptureShotSnapshot();
      TUndoManager::manager()->add(
          new UndoBoardState(board, tr("Razor"), std::move(before), std::move(after)));
    }
    for (auto &e : audioEntries) {
      TXshColumn *c = mainXsh->getColumn(e.newIdx);
      TXshSoundColumn *sc = c ? c->getSoundColumn() : nullptr;
      TXshSoundColumn *aft = sc ? dynamic_cast<TXshSoundColumn *>(sc->clone()) : nullptr;
      TUndoManager::manager()->add(
          new UndoAudioEdit(e.newIdx, e.before, aft, tr("Razor Audio")));
    }
    // Inside the same undo block: one ⌘Z takes back the cut and this.
    for (int c : {col, newCol}) {
      int start = 0, length = 0;
      ZtoryShotOps::shotTrueSpan(mainXsh, c, start, length);
      fitDissolvesToLength(c, length);
    }
  }

  // Pin the scroll now (synchronous refreshes above) and again after the whole
  // deferred-refresh cascade drains, then stop pinning so normal scrolling works.
  if (m_restoreScrollX >= 0 && m_scroll)
    m_scroll->horizontalScrollBar()->setValue(m_restoreScrollX);
  QTimer::singleShot(0, this, [this]() { m_restoreScrollX = -1; });
}

void ZtoryAnimaticPanel::onAudioRazorRequested(int col, int frame) {
  if (ZtoryStoryboardLock::refuse()) return;  // locked: export only
  // Audio lives in the MAIN xsheet only and this handler operates on it
  // explicitly (controller->mainXsheet()), so the razor is allowed even while
  // a shot's sub-scene is open — handy for trimming/moving the guide audio
  // without leaving the shot.
  bool insideSub = !ZtoryModel::assertMainXsheet(/*showWarning=*/false);
  TXsheet *xsh   = ZtoryAnimaticController::instance()->mainXsheet();
  if (!xsh) return;
  TXshColumn *c = xsh->getColumn(col);
  TXshSoundColumn *sc = c ? c->getSoundColumn() : nullptr;
  if (!sc) return;
  // Pin the scroll across the deferred refresh cascade (notifyXsheetChanged
  // schedules refreshFromScene) so the view stays anchored on the cut point.
  if (m_scroll) m_restoreScrollX = m_scroll->horizontalScrollBar()->value();
  TXshSoundColumn *before = dynamic_cast<TXshSoundColumn *>(sc->clone());
  splitAudioColumn(xsh, col, frame);
  TXshSoundColumn *after = dynamic_cast<TXshSoundColumn *>(sc->clone());
  TUndoManager::manager()->add(
      new UndoAudioEdit(col, before, after, tr("Razor Audio")));
  if (insideSub)
    // Inside a sub-scene getCurrentXsheet() is the sub-scene: notifying it would
    // fire a main-level refresh cascade from the wrong context.  A cast-change
    // notification + the direct audio refresh below is enough (mirrors the
    // audio segmentMoved path).
    TApp::instance()->getCurrentScene()->notifyCastChange();
  else
    TApp::instance()->getCurrentXsheet()->notifyXsheetChanged();
  refreshAudioTracks();
  updateTrackWidths();
  if (m_restoreScrollX >= 0 && m_scroll)
    m_scroll->horizontalScrollBar()->setValue(m_restoreScrollX);
  QTimer::singleShot(0, this, [this]() { m_restoreScrollX = -1; });
}

void ZtoryAnimaticPanel::onSegmentDroppedOutside(int srcCol, int origR0,
                                                  int origR1, int dragOffset,
                                                  QPoint globalPos) {
  if (ZtoryStoryboardLock::refuse()) return;  // locked: export only
  // Find the target audio track under the drop position
  ZtoryAudioTrack *target = nullptr;
  for (auto *at : m_audioTracks) {
    if (at->columnIndex() == srcCol) continue;
    QRect r = QRect(at->mapToGlobal(QPoint(0, 0)), at->size());
    if (r.contains(globalPos)) { target = at; break; }
  }
  if (!target) return;

  TXsheet *xsh = ZtoryAnimaticController::instance()->mainXsheet();
  if (!xsh) return;

  // Detach from source
  TXshColumn *srcColumn = xsh->getColumn(srcCol);
  TXshSoundColumn *srcSc = srcColumn ? srcColumn->getSoundColumn() : nullptr;
  if (!srcSc) return;
  int dstCol = target->columnIndex();
  TXshColumn *dstColumn = xsh->getColumn(dstCol);
  TXshSoundColumn *dstSc = dstColumn ? dstColumn->getSoundColumn() : nullptr;
  if (!dstSc) return;

  // Snapshot both columns before the move.
  TXshSoundColumn *srcBefore = dynamic_cast<TXshSoundColumn *>(srcSc->clone());
  TXshSoundColumn *dstBefore = dynamic_cast<TXshSoundColumn *>(dstSc->clone());

  int midFrame = (origR0 + origR1) / 2;
  ColumnLevel *cl = srcSc->detachLevelByFrame(midFrame);
  if (!cl) { delete srcBefore; delete dstBefore; return; }

  // Compute target vsf: frame under cursor minus the grab offset inside the segment
  QPoint localPos = target->mapFromGlobal(globalPos);
  int cursorFrame = target->frameAtX(localPos.x());
  int targetVsf = qMax(0, cursorFrame - dragOffset);

  // Clamp against existing segments on destination track to avoid overlap.
  int segLen = origR1 - origR0;
  auto dstSegs = target->findSegments();
  for (auto &s : dstSegs) {
    if (s.r1 < targetVsf && targetVsf <= s.r1 + 1)
      targetVsf = s.r1 + 1;
    if (s.r0 >= targetVsf && targetVsf + segLen >= s.r0)
      targetVsf = s.r0 - segLen - 1;
  }
  if (targetVsf < 0) targetVsf = 0;

  // Adopt into target track
  dstSc->adoptLevel(cl, targetVsf);

  // Push undo for both columns as a single grouped operation.
  {
    TUndoScopedBlock undoBlock;
    TXshSoundColumn *srcAfter = dynamic_cast<TXshSoundColumn *>(srcSc->clone());
    TXshSoundColumn *dstAfter = dynamic_cast<TXshSoundColumn *>(dstSc->clone());
    TUndoManager::manager()->add(
        new UndoAudioEdit(srcCol, srcBefore, srcAfter, tr("Move Audio")));
    TUndoManager::manager()->add(
        new UndoAudioEdit(dstCol, dstBefore, dstAfter, tr("Move Audio")));
  }

  // Refresh — invalidate waveform via a queued call so it fires AFTER
  // all pending Qt paint events from refreshAudioTracks() have settled.
  ZtoryAnimaticController::instance()->invalidateSoundTrack();
  xsh->updateFrameCount();
  TApp::instance()->getCurrentScene()->notifyCastChange();
  refreshAudioTracks();
  updateTrackWidths();
  // Force a second waveform rebuild in the next event-loop iteration:
  // the first paint of the new widgets may happen before Qt finishes
  // processing all pending column-data updates.
  QTimer::singleShot(0, this, [this]() {
    for (auto *at : m_audioTracks) {
      at->invalidateWaveform();
      at->update();
    }
  });
}

// Fit Last Panel helpers, defined further down (next to onShotDurationChanged).
namespace {
TUndo *fitLastPanel(TXshChildLevel *cl, int netDuration);
TXshChildLevel *mainColumnChildLevel(TXsheet *mainXsh, int col);
TUndo *reanchorXDOutNotes(int col, TXsheet *sub, int netDuration);
TUndo *syncShotOutMark(ToonzScene *scene, int col, int newDuration);
}  // namespace

// ── onRollEdit ────────────────────────────────────────────────────────────────
// Resize colA and colB symmetrically so the seam moves without changing total
// animatic duration.  resequenceXsheet() re-packs the columns afterwards.
void ZtoryAnimaticPanel::onRollEdit(int colA, int newDurA, int colB, int newDurB) {
  if (ZtoryStoryboardLock::refuseShotEdit()) return;  // locked: export only
  TApp *app = TApp::instance();
  ToonzScene *scene = app->getCurrentScene()->getScene();
  if (!scene) return;
  TXsheet *xsh = scene->getChildStack()->getTopXsheet();
  if (!xsh) return;

  // Fit Last Panel: both shots of the roll change length at their END (the
  // cells are added/removed at the tail of each column), so both last panels
  // follow.  Shared copies are asked about BEFORE anything changes, the
  // dissolves included: Cancel on the second shot used to leave the first
  // one's dissolve shortened.
  bool fitA = m_fitLastPanel, fitB = m_fitLastPanel;
  bool cloneA = false, cloneB = false;
  if ((fitA && !askSharedShotForFit(xsh, colA, &fitA, &cloneA)) ||
      (fitB && !askSharedShotForFit(xsh, colB, &fitB, &cloneB,
                                    cloneA ? colA : -1))) {
    m_track->refreshFromScene();  // the dragged seam goes back
    return;
  }

  // Before the snapshot: the dissolve has an undo step of its own.
  std::unique_ptr<TUndoScopedBlock> dissolveUndo;  // closed at the end
  fitDissolvesToLength(colA, newDurA, &dissolveUndo);
  fitDissolvesToLength(colB, newDurB, &dissolveUndo);
  StoryboardPanel *board = findBoardPanel();
  ZtoryBoardSnap before  = ztoryCaptureShotSnapshot();  // from the model (step 6)
  // After it: undoing the roll gives the shared sub-scene back.
  if (cloneA) ZtoryShotOps::makeShotIndependent(xsh, colA);
  if (cloneB) ZtoryShotOps::makeShotIndependent(xsh, colB);

  // Helper lambda: resize column to newDur frames
  auto resizeCol = [&](int col, int newDur) {
    TXshColumn *column = xsh->getColumn(col);
    if (!column || column->isEmpty()) return;
    int r0 = 0, r1 = 0;
    // ignoreLastStop=true: skip the trailing SFH so curDur is the shot's
    // actual animatic length.  Without this, rolling edit would think the
    // shot is +1 frame longer than it really is and miscompute the delta.
    column->getRange(r0, r1, /*ignoreLastStop=*/true);
    int curDur = r1 - r0 + 1;
    TXshCell typeCell;
    for (int r = r0; r <= r1; r++) {
      TXshCell cell = xsh->getCell(r, col);
      if (!cell.isEmpty() && cell.m_level && cell.m_level->getChildLevel()) {
        typeCell = cell; break;
      }
    }
    if (typeCell.isEmpty()) return;
    if (newDur > curDur) {
      int lastFrameNum = typeCell.m_frameId.getNumber();
      for (int r = r0; r <= r1; r++) {
        TXshCell c = xsh->getCell(r, col);
        if (!c.isEmpty()) lastFrameNum = c.m_frameId.getNumber();
      }
      for (int r = r0 + curDur; r < r0 + newDur; r++) {
        TXshCell c = typeCell;
        c.m_frameId = TFrameId(++lastFrameNum);
        xsh->setCell(r, col, c);
      }
    } else if (newDur < curDur) {
      xsh->removeCells(r0 + newDur, col, curDur - newDur);
    }
  };

  // newDurA/newDurB vengono dai blocchi della traccia, cioe' durate NETTE
  // (shotTrueSpan, dissolvenza esclusa). resizeCol misura con getRange, che
  // include i frame esposti della dissolvenza: con una dissolvenza in entrata
  // su A, un roll che chiedeva 60 frame ne dava 56 — misurava 61 lordi contro
  // 60 netti e TAGLIAVA invece di allungare. La fine dell'animatic arretrava
  // di mezza dissolvenza a ogni roll (misurato con una sonda, 2026-09-24).
  // Stessa cura del trim (onShotDurationChanged): si toglie l'esposizione
  // prima di misurare, e resequenceXsheet() la rimette alla fine.
  ZtoryShotOps::teardownCrossDissolves(xsh);
  resizeCol(colA, newDurA);
  resizeCol(colB, newDurB);

  std::vector<TUndo *> fitUndos;
  auto fitShot = [&](int col, int netDur) {
    TXshChildLevel *cl = mainColumnChildLevel(xsh, col);
    if (!cl) return;
    if (TUndo *u = fitLastPanel(cl, netDur)) fitUndos.push_back(u);
    if (TUndo *u = reanchorXDOutNotes(col, cl->getXsheet(), netDur))
      fitUndos.push_back(u);
  };
  if (fitA) fitShot(colA, newDurA);
  // A and B copies of the same sub-scene: fit it once, for A.
  if (fitB && mainColumnChildLevel(xsh, colB) != mainColumnChildLevel(xsh, colA))
    fitShot(colB, newDurB);

  resequenceXsheet();
  // The Out mark, the outgoing dissolve notes and the open shot's play range,
  // as the trim does: newDur is NET, and with a dissolve the Out has to count
  // its frames too (here it was newDur - 1, one dissolve short).
  for (const std::pair<int, int> &shot : {std::make_pair(colA, newDurA),
                                          std::make_pair(colB, newDurB)})
    if (TUndo *u = syncShotOutMark(scene, shot.first, shot.second))
      fitUndos.push_back(u);

  m_track->refreshFromScene();

  {
    TUndoScopedBlock undoBlock;  // one ⌘Z for the roll and both panels
    for (TUndo *u : fitUndos) TUndoManager::manager()->add(u);
    auto after = ztoryCaptureShotSnapshot();
    TUndoManager::manager()->add(
        new UndoBoardState(board, tr("Roll Edit"),
                           std::move(before), std::move(after)));
  }
}


// ── helpers for XD note columns ──────────────────────────────────────────────
// A SoundText column named kXDOutName / kXDInName is inserted in the sub-scene
// to mark the extra cross-dissolve frames (tail of A / head of B).  These names
// are declared near the top of the file (kXDOutName/kXDInName).  The column is
// removed/recreated on every transition change so its length always matches the
// current T/2 value, and read back via xdNoteHalfCount() to reconstruct the
// transition after reload.

static void removeXDNoteCol(TXsheet *subXsh, const std::string &name) {
  for (int c = subXsh->getColumnCount() - 1; c >= 0; c--) {
    TXshColumn *col = subXsh->getColumn(c);
    if (!col || !col->getSoundTextColumn()) continue;
    std::string colName =
        subXsh->getStageObject(subXsh->getColumnObjectId(c))->getName();
    if (colName == name) {
      subXsh->removeColumn(c);
      return;
    }
  }
}

static void addXDNoteCol(TXsheet *subXsh, int startRow, int count,
                         const std::string &name, bool keysMoved) {
  if (count <= 0) return;
  TXshSoundTextColumn *col = new TXshSoundTextColumn();
  col->setXsheet(subXsh);
  QList<QString> textList;
  textList << QString("[ %1 %2f%3 ]")
                  .arg(QString::fromStdString(name))
                  .arg(count)
                  .arg(keysMoved ? QString(", ") + ZtoryShotOps::kKeysMovedNote
                                 : QString());
  for (int i = 1; i < count; i++) textList << "";
  col->createSoundTextLevel(startRow, textList);
  // Append at the end so existing column indices are never shifted.
  int insertIdx = subXsh->getColumnCount();
  subXsh->insertColumn(insertIdx, col);
  subXsh->getStageObject(subXsh->getColumnObjectId(insertIdx))->setName(name);
}

// First row occupied by a named XD note column, or -1 if there is none.
static int xdNoteStartRow(TXsheet *subXsh, const std::string &name) {
  if (!subXsh) return -1;
  for (int c = 0; c < subXsh->getColumnCount(); c++) {
    TXshColumn *col = subXsh->getColumn(c);
    if (!col || !col->getSoundTextColumn()) continue;
    std::string colName =
        subXsh->getStageObject(subXsh->getColumnObjectId(c))->getName();
    if (colName != name) continue;
    int r0 = 0, r1 = 0;
    if (col->getRange(r0, r1)) return r0;
    return -1;
  }
  return -1;
}

// Sub-xsheet exposed by a main-xsheet shot column.  Resolved on demand from the
// column index — the same approach undoRedoTransition uses — so an undo object
// never has to hold a TXsheet pointer across a sub-scene's lifetime.
static TXsheet *ztorySubXsheetOfColumn(int col) {
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  if (!scene) return nullptr;
  TXsheet *mainXsh = scene->getChildStack()->getTopXsheet();
  if (!mainXsh) return nullptr;
  TXshColumn *column = mainXsh->getColumn(col);
  if (!column || column->isEmpty()) return nullptr;
  int r0 = 0, r1 = 0;
  column->getRange(r0, r1, /*ignoreLastStop=*/true);
  for (int r = r0; r <= r1; r++) {
    TXshCell cell = mainXsh->getCell(r, col);
    if (!cell.isEmpty() && cell.m_level && cell.m_level->getChildLevel())
      return cell.m_level->getChildLevel()->getXsheet();
  }
  return nullptr;
}

// Undo for the XD-out note re-anchoring done by onShotDurationChanged.  The
// duration itself is restored by the UndoBoardState this is grouped with; the
// notes live in the sub-scene, which that snapshot does not cover.
class UndoXDOutNotes final : public TUndo {
  int m_col, m_oldStart, m_oldCount, m_newStart, m_newCount;

  static void place(int col, int start, int count) {
    TXsheet *subXsh = ztorySubXsheetOfColumn(col);
    if (!subXsh) return;
    removeXDNoteCol(subXsh, kXDOutName);
    if (count > 0 && start >= 0)
      addXDNoteCol(subXsh, start, count, kXDOutName);
    subXsh->updateFrameCount();  // the notes may have been its last rows
    TApp::instance()->getCurrentXsheet()->notifyXsheetChanged();
  }

public:
  UndoXDOutNotes(int col, int oldStart, int oldCount, int newStart,
                 int newCount)
      : m_col(col)
      , m_oldStart(oldStart)
      , m_oldCount(oldCount)
      , m_newStart(newStart)
      , m_newCount(newCount) {}
  void undo() const override { place(m_col, m_oldStart, m_oldCount); }
  void redo() const override { place(m_col, m_newStart, m_newCount); }
  int getSize() const override { return sizeof(*this); }
  QString getHistoryString() override {
    return QObject::tr("Move Cross-Dissolve Notes");
  }
};

// ── onTransitionChanged ──────────────────────────────────────────────────────
// Sets the cross-dissolve duration on the seam between colA (outgoing) and
// colB (incoming).  T/2 hold frames are added/removed at the tail of subA and
// at the head of subB.  For subB, the main-xsheet cell frame IDs are shifted
// by +actualDelta so the animatic continues to show the original content.
// Mark out of A and B is extended to cover the extra frames so the animator
// can work on the dissolve content.  A SoundText column (XD-out / XD-in) marks
// the extra frames visually in SHOTEDITOR.
void ZtoryAnimaticPanel::onTransitionChanged(int colA, int colB, int frames) {
  if (ZtoryStoryboardLock::refuseShotEdit()) return;  // locked: export only
  TApp *app = TApp::instance();
  ToonzScene *scene = app->getCurrentScene()->getScene();
  if (!scene) return;
  TXsheet *xsh = scene->getChildStack()->getTopXsheet();
  if (!xsh) return;

  // A dissolve is written into the sub-scenes of the two shots.  A shot that
  // shares its sub-scene (Copy) would give it to every copy as well: asked
  // BEFORE anything changes, and the clone shares the undo step with the
  // dissolve (Franco, 2026-12-21: a dissolve on one copy does not touch the
  // others).  Not while undo/redo replays a change.
  std::unique_ptr<TUndoScopedBlock> cloneUndo;
  if (!m_suppressTransitionUndo &&
      !resolveSharedShotsForDissolve(xsh, colA, colB, frames, cloneUndo)) {
    m_track->refreshFromScene();
    return;
  }

  // Strip any currently-exposed cross-dissolve overlap cells FIRST, while the XD
  // note columns still hold the OLD half (they match the exposed overlap).  If
  // we let the code below rewrite the XD columns first, a later teardown would
  // read the NEW half and strip the wrong cell count — leaving stale overlap on
  // the main columns that inflates getRange() and grows the shot duration
  // cumulatively (observed: a 24-frame shot became 40 after editing/removing the
  // dissolve).  resequenceXsheet() re-exposes the overlap for the new half at
  // the end.
  ZtoryShotOps::teardownCrossDissolves(xsh);

  // Helper: find the TXsheet of a child-level column in mainXsh
  auto getSubXsh = [&](int col) -> TXsheet * {
    TXshColumn *c = xsh->getColumn(col);
    if (!c || c->isEmpty()) return nullptr;
    int r0 = 0, r1 = 0;
    c->getRange(r0, r1);
    for (int r = r0; r <= r1; r++) {
      TXshCell cell = xsh->getCell(r, col);
      if (!cell.isEmpty() && cell.m_level && cell.m_level->getChildLevel())
        return cell.m_level->getChildLevel()->getXsheet();
    }
    return nullptr;
  };

  // Helper: last occupied row in a sub-scene (skips audio and note columns)
  auto subLastRow = [](TXsheet *sub) -> int {
    int last = -1;
    for (int c = 0; c < sub->getColumnCount(); c++) {
      TXshColumn *sc = sub->getColumn(c);
      if (!sc || sc->isEmpty() || sc->getSoundColumn() || sc->getSoundTextColumn()) continue;
      int sr0 = 0, sr1 = 0;
      sc->getRange(sr0, sr1);
      last = qMax(last, sr1);
    }
    return last;
  };

  TXsheet *subA = getSubXsh(colA);
  TXsheet *subB = (colB >= 0) ? getSubXsh(colB) : nullptr;

  // Previous transition length comes from the XD-out note column (source of
  // truth), NOT from the model which may be stale after reload.
  int prevHalf = xdNoteHalfCount(subA, kXDOutName);
  int newHalf  = frames / 2;
  int delta    = newHalf - prevHalf; // >0 add, <0 remove
  int oldFrames = prevHalf * 2;      // captured for undo before any XD change

  // Keep the model mirror in sync for any other consumer.
  ZtoryModel *model = ZtoryModel::instance();
  for (int si = 0; si < model->shotCount(); si++) {
    if (model->shot(si).xsheetColumn == colA) {
      model->shot(si).transitionFrames = frames;
      break;
    }
  }

  if (delta == 0) {
    StoryboardPanel *board = findBoardPanel();
    if (board) board->markShotDocumentChanged();
    m_track->refreshFromScene();
    return;
  }

  // ── Tail of A: extend / shrink hold at end of sub-scene ──────────────────
  if (subA) {
    ZtoryShotOps::ColumnsUnlocked unlocked(subA);
    int lastRow = subLastRow(subA);
    if (lastRow >= 0) {
      if (delta > 0) {
        for (int c = 0; c < subA->getColumnCount(); c++) {
          TXshColumn *sc = subA->getColumn(c);
          if (!sc || sc->isEmpty() || sc->getSoundColumn() || sc->getSoundTextColumn()) continue;
          TXshCell lastCell;
          for (int r = lastRow; r >= 0; r--) {
            TXshCell cell = subA->getCell(r, c);
            if (!cell.isEmpty()) { lastCell = cell; break; }
          }
          if (lastCell.isEmpty()) continue;
          for (int i = 1; i <= delta; i++)
            subA->setCell(lastRow + i, c, lastCell);
        }
      } else {
        int toRemove = -delta;
        for (int c = 0; c < subA->getColumnCount(); c++) {
          TXshColumn *sc = subA->getColumn(c);
          if (!sc || sc->isEmpty() || sc->getSoundColumn() || sc->getSoundTextColumn()) continue;
          int sr0 = 0, sr1 = 0;
          sc->getRange(sr0, sr1);
          int canRemove = qMin(toRemove, sr1 - sr0); // keep at least 1 cell
          if (canRemove > 0)
            subA->removeCells(sr1 - canRemove + 1, c, canRemove);
        }
      }
      // Mark out: extend to cover extra frames so animator can work on dissolve
      int newLastA = subLastRow(subA);
      if (newLastA >= 0) ztorySetShotRange(colA, 0, newLastA);
    }
  }

  // ── Head of B: insert / remove hold at start of sub-scene ────────────────
  int actualBDelta = 0; // actual shift applied (may be clamped per-column)
  // The keys go with the drawings, unless the dissolve is an old one that left
  // them behind: that one is taken away as it was made.
  const bool keysMoved = ZtoryShotOps::headMovedKeys(subB);
  if (subB) {
    // How many rows to take away: the XD-in note says; A's XD-out half if the
    // note is missing (the two are always written together).
    const int headNow = xdNoteHalfCount(subB, kXDInName);
    actualBDelta =
        delta > 0 ? delta : -qMin(-delta, headNow > 0 ? headNow : prevHalf);
    ZtoryShotOps::shiftSubSceneHead(subB, actualBDelta, keysMoved);
    // The panels start at rows of the sub-scene: left where they were, the
    // next count gave their texts to the panel before.
    for (int si = 0; si < model->shotCount(); si++) {
      if (getSubXsh(model->shot(si).xsheetColumn) != subB) continue;
      for (PanelData &pd : model->shot(si).panels)
        if (pd.startFrame > 0)
          pd.startFrame = qMax(1, pd.startFrame + actualBDelta);
    }
    // Shift main-xsheet frame IDs for colB by actualBDelta
    if (actualBDelta != 0) {
      TXshColumn *mainColB = xsh->getColumn(colB);
      if (mainColB && !mainColB->isEmpty()) {
        int r0 = 0, r1 = 0;
        mainColB->getRange(r0, r1, /*ignoreLastStop=*/true);
        for (int r = r0; r <= r1; r++) {
          TXshCell cell = xsh->getCell(r, colB);
          if (!cell.isEmpty() && cell.m_level && cell.m_level->getChildLevel()) {
            int newId = cell.m_frameId.getNumber() + actualBDelta;
            if (newId < 1) newId = 1;
            cell.m_frameId = TFrameId(newId);
            xsh->setCell(r, colB, cell);
          }
        }
      }
    }
    // Mark out: extend to cover extra head frames (mark in stays at 0)
    int newLastB = subLastRow(subB);
    if (newLastB >= 0) ztorySetShotRange(colB, 0, newLastB);
  }

  // ── XD note columns: remove old, re-add if T > 0 ─────────────────────────
  if (subA) {
    removeXDNoteCol(subA, kXDOutName);
    if (newHalf > 0) {
      int lastA = subLastRow(subA);
      if (lastA >= 0)
        addXDNoteCol(subA, lastA - newHalf + 1, newHalf, kXDOutName);
    }
  }
  if (subB) {
    removeXDNoteCol(subB, kXDInName);
    if (newHalf > 0)
      addXDNoteCol(subB, 0, newHalf, kXDInName, keysMoved);
  }

  // Live-update the play range if colA or colB is currently open in SHOTEDITOR,
  // so changing/clearing the transition immediately moves the mark-out without
  // needing to reopen the shot.  Mark-out = last drawing row (extra frames
  // included); mark-in stays at 0.
  {
    ChildStack *cs = scene->getChildStack();
    if (cs && cs->getAncestorCount() == 1) {
      TXsheet *curXsh = cs->getXsheet();
      auto tryUpdate = [&](TXsheet *sub) {
        if (sub && sub == curXsh) {
          int last = subLastRow(sub);
          if (last >= 0) XsheetGUI::setPlayRange(0, last, 1, false);
        }
      };
      tryUpdate(subA);
      tryUpdate(subB);
    }
  }

  // Re-run the resequence so the cross-dissolve overlap cells are (re)built from
  // the XD note columns we just wrote.  This is the single source that renders
  // the real dissolve (the blend is injected at render time in scenefx.cpp) in
  // both the animatic viewer and the MOV export; it also re-derives colB's
  // head-offset frameIds authoritatively.
  ZtoryModel::instance()->resequenceXsheet();

  StoryboardPanel *board = findBoardPanel();
  if (board) board->markShotDocumentChanged();
  m_track->refreshFromScene();
  app->getCurrentScene()->notifySceneChanged();
  app->getCurrentXsheet()->notifyXsheetChanged();

  // Make the transition edit undoable.  We replay the change (reach the target
  // half from the current XD state) rather than snapshot cells, because a single
  // onTransitionChanged() reaches any target value reversibly.  Suppressed while
  // an undo/redo is itself replaying, to avoid re-registering.
  if (!m_suppressTransitionUndo && oldFrames != frames)
    TUndoManager::manager()->add(
        new UndoTransition(this, colA, colB, oldFrames, frames));
}

// The shots on the two sides of the dissolve that share their sub-scene, and
// whose sub-scene the change would touch: A loses or gains its tail, B its
// head.  One question for both; «Clone» makes them independent and opens the
// undo block the dissolve joins.  False = cancelled.
bool ZtoryAnimaticPanel::resolveSharedShotsForDissolve(
    TXsheet *xsh, int colA, int colB, int frames,
    std::unique_ptr<TUndoScopedBlock> &cloneUndo) {
  TXshChildLevel *levelA = mainColumnChildLevel(xsh, colA);
  const int oldFrames =
      levelA ? 2 * ZtoryShotOps::xdOutTailCount(levelA->getXsheet()) : 0;
  if (frames / 2 == oldFrames / 2) return true;  // nothing will change
  std::vector<int> shared;
  int copies = 0;
  for (int col : {colA, colB}) {
    if (col < 0) continue;
    const std::vector<int> others = ZtoryShotOps::sharedCopiesOf(xsh, col);
    if (others.empty()) continue;
    shared.push_back(col);
    copies += (int)others.size();
  }
  if (shared.empty()) return true;
  QMessageBox box(QMessageBox::Warning, tr("Shared Sub-Scene"),
                  tr("This dissolve touches a shot that shares its sub-scene "
                     "with %n other shot(s).", "", copies),
                  QMessageBox::NoButton, this);
  box.setInformativeText(
      tr("A cross-dissolve is written into the sub-scene, so every copy would "
         "get it too.\n\nClone the sub-scene first to give the dissolve to "
         "this shot only."));
  QPushButton *clone =
      box.addButton(tr("Clone and Change Dissolve"), QMessageBox::AcceptRole);
  box.addButton(QMessageBox::Cancel);
  box.setDefaultButton(clone);
  box.exec();
  if (box.clickedButton() != clone) return false;
  cloneUndo.reset(new TUndoScopedBlock);
  ZtoryBoardSnap before = ztoryCaptureShotSnapshot();
  for (int col : shared)
    // The shot on the other side may have become independent already (a copy
    // next to itself).
    if (!ZtoryShotOps::sharedCopiesOf(xsh, col).empty() &&
        !ZtoryShotOps::makeShotIndependent(xsh, col))
      return false;
  TUndoManager::manager()->add(
      new UndoBoardState(findBoardPanel(), tr("Clone Shot"), std::move(before),
                         ztoryCaptureShotSnapshot()));
  return true;
}

namespace {
// The texts of a shot one after the other, however its panels share them.
QStringList allTexts(const std::vector<PanelData> &panels) {
  QStringList out;
  for (QString PanelData::*field :
       {&PanelData::dialog, &PanelData::action, &PanelData::notes}) {
    QStringList lines;
    for (const PanelData &p : panels)
      if (!(p.*field).trimmed().isEmpty()) lines << (p.*field).trimmed();
    out << lines.join('\n');
  }
  return out;
}

// The last step undone with a dissolve that was shortened to fit. While the
// others are undone one by one, the shot is long again and the dissolve still
// short: a panel can fall out of the count and join the one before it. Here
// both are back, and the panels go back too. Nothing to redo: the caller's own
// step brings the final state.
class UndoJoinedPanels final : public TUndo {
  ZtoryBoardSnap m_before;

public:
  explicit UndoJoinedPanels(ZtoryBoardSnap before)
      : m_before(std::move(before)) {}
  void undo() const override {
    const ZtoryBoardSnap now = ztoryCaptureShotSnapshot();
    if (now.size() != m_before.size()) return;
    ZtoryBoardSnap left = m_before;
    bool joined         = false;
    for (size_t i = 0; i < now.size(); i++) {
      const std::vector<PanelData> &is  = now[i].data.panels;
      const std::vector<PanelData> &was = m_before[i].data.panels;
      if (is.size() >= was.size()) continue;
      joined = true;
      // The same texts, only put together: not something written later, which
      // UndoBoardState would keep where it is now.
      if (allTexts(is) == allTexts(was)) left.shots[i].data.panels = is;
    }
    if (joined) UndoBoardState(nullptr, QString(), m_before, left).undo();
  }
  void redo() const override {}
  int getSize() const override { return sizeof(*this); }
};
}  // namespace

// A shot about to be (or just made) shorter than the half of a dissolve it
// keeps: the dissolve shortens to fit, to twice the shot (Franco, 2026-12-21).
// Left as it was, a 1-frame shot carried a 12-frame dissolve: the editing XML
// and the per-shot clips got a transition longer than their clip, and the Board
// kept counting panels that could not match the shot's length.
// With `block` (opened only if a dissolve changes) nothing is asked: a dissolve
// between shots that share their sub-scene is left alone.
void ZtoryAnimaticPanel::fitDissolvesToLength(
    int col, int newLength, std::unique_ptr<TUndoScopedBlock> *block) {
  ZtoryModel *model = ZtoryModel::instance();
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  TXsheet *top      = scene ? scene->getChildStack()->getTopXsheet() : nullptr;
  const int si      = model->shotIndexForCol(col);
  TXsheet *sub      = top ? ZtoryShotOps::columnSubXsheet(top, col) : nullptr;
  if (!sub || si < 0 || newLength < 1) return;
  auto shorten = [&](int colA, int colB) {
    if (block) {
      if (!ZtoryShotOps::sharedCopiesOf(top, colA).empty() ||
          !ZtoryShotOps::sharedCopiesOf(top, colB).empty())
        return;
      if (!*block) block->reset(new TUndoScopedBlock);
    }
    // Added before the dissolve's own step, so undone after it.
    TUndoManager::manager()->add(
        new UndoJoinedPanels(ztoryCaptureShotSnapshot()));
    onTransitionChanged(colA, colB, 2 * newLength);
  };
  if (si > 0 && ZtoryShotOps::xdInHeadOffset(sub) > newLength)
    shorten(model->shot(si - 1).xsheetColumn, col);
  if (si + 1 < model->shotCount() &&
      ZtoryShotOps::xdOutTailCount(sub) > newLength)
    shorten(col, model->shot(si + 1).xsheetColumn);
}

// Replay a transition change during undo/redo without registering a new undo.
void ZtoryAnimaticPanel::undoRedoTransition(int colA, int colB, int frames) {
  m_suppressTransitionUndo = true;
  onTransitionChanged(colA, colB, frames);
  m_suppressTransitionUndo = false;
}

// ── Fit Last Panel to Out ────────────────────────────────────────────────────
// Franco, 2026-12-03: trimming a shot from the Animatic also stretches (or
// shortens) the LAST panel of its sub-scene, so the drawing reaches the Out
// mark instead of leaving empty frames after it.  Only the tail of the
// sub-scene moves: the last drawing row is held for the extra frames, and what
// comes after it (the XD-out dissolve frames, stop frames) slides with the
// keyframes after it — camera and pegbars included.
// Shortening removes ONLY frames that are a pure hold of the last drawing with
// no keyframe on them and no move running through them: animation is never cut.
namespace {

bool isPanelContentColumn(TXshColumn *c) {
  return c && c->getCellColumn() && !c->getSoundColumn() &&
         !c->getSoundTextColumn();
}

// Last row holding a drawing (not a stop frame), -1 if the sub-scene is empty.
// Same scan as onMatchSubsceneDuration.
int subContentLastRow(TXsheet *sub) {
  int last = -1;
  for (int c = 0; c < sub->getColumnCount(); c++) {
    TXshColumn *column = sub->getColumn(c);
    if (!isPanelContentColumn(column)) continue;
    int r0 = 0, r1 = -1;
    column->getRange(r0, r1, /*ignoreLastStop=*/true);
    for (int r = r1; r >= r0 && r > last; r--) {
      TXshCell cell = sub->getCell(r, c);
      if (!cell.isEmpty() && !cell.getFrameId().isStopFrame()) {
        last = r;
        break;
      }
    }
  }
  return last;
}

struct PanelFitCells {
  int fromRow = 0, rowCount = 0;
  std::vector<std::pair<int, std::vector<TXshCell>>> cols;
};

PanelFitCells capturePanelFitCells(TXsheet *sub, const std::vector<int> &cols,
                                   int fromRow, int rowCount) {
  PanelFitCells s;
  s.fromRow  = fromRow;
  s.rowCount = rowCount;
  for (int c : cols) {
    std::vector<TXshCell> cells(rowCount);
    for (int i = 0; i < rowCount; i++) cells[i] = sub->getCell(fromRow + i, c);
    s.cols.push_back({c, std::move(cells)});
  }
  return s;
}

void restorePanelFitCells(TXsheet *sub, const PanelFitCells &s) {
  std::vector<int> cols;
  for (auto &pc : s.cols) cols.push_back(pc.first);
  ZtoryShotOps::ColumnsUnlocked unlock(sub, cols);
  for (auto &pc : s.cols) {
    sub->clearCells(s.fromRow, pc.first, s.rowCount);
    for (int i = 0; i < s.rowCount; i++)
      if (!pc.second[i].isEmpty())
        sub->setCell(s.fromRow + i, pc.first, pc.second[i]);
  }
  sub->updateFrameCount();
}

struct PanelFitKeys {
  TStageObjectId id;
  std::set<int> frames;  // where the keys were BEFORE the move
};

void movePanelFitKeys(TXsheet *sub, const std::vector<PanelFitKeys> &keys,
                      int delta, bool forward) {
  for (const PanelFitKeys &k : keys) {
    TStageObject *obj = sub->getStageObject(k.id);
    if (!obj) continue;
    std::set<int> frames;
    if (forward)
      frames = k.frames;
    else
      for (int f : k.frames) frames.insert(f + delta);
    obj->moveKeyframes(frames, forward ? delta : -delta);
  }
}

class UndoFitLastPanel final : public TUndo {
  TXshLevelP m_level;  // keeps the sub-scene alive as long as the undo
  PanelFitCells m_before, m_after;
  std::vector<PanelFitKeys> m_keys;
  int m_delta;

  TXsheet *sub() const {
    TXshChildLevel *cl = m_level ? m_level->getChildLevel() : nullptr;
    return cl ? cl->getXsheet() : nullptr;
  }

public:
  UndoFitLastPanel(TXshChildLevel *cl, PanelFitCells before,
                   PanelFitCells after, std::vector<PanelFitKeys> keys,
                   int delta)
      : m_level(cl)
      , m_before(std::move(before))
      , m_after(std::move(after))
      , m_keys(std::move(keys))
      , m_delta(delta) {}
  void undo() const override {
    if (TXsheet *s = sub()) {
      restorePanelFitCells(s, m_before);
      movePanelFitKeys(s, m_keys, m_delta, false);
    }
    TApp::instance()->getCurrentXsheet()->notifyXsheetChanged();
  }
  void redo() const override {
    if (TXsheet *s = sub()) {
      restorePanelFitCells(s, m_after);
      movePanelFitKeys(s, m_keys, m_delta, true);
    }
    TApp::instance()->getCurrentXsheet()->notifyXsheetChanged();
  }
  int getSize() const override {
    return sizeof(*this) + (m_before.rowCount + m_after.rowCount) *
                               (int)m_before.cols.size() * sizeof(TXshCell);
  }
  QString getHistoryString() override {
    return QObject::tr("Fit Last Panel to Out Mark");
  }
};

// Makes the sub-scene's content end on its Out mark for a shot of netDuration
// frames.  Returns the undo of what it did, nullptr if nothing changed.
TUndo *fitLastPanel(TXshChildLevel *cl, int netDuration) {
  TXsheet *sub = cl ? cl->getXsheet() : nullptr;
  if (!sub || netDuration <= 0) return nullptr;
  const int head    = ZtoryShotOps::xdInHeadOffset(sub);
  const int tail    = ZtoryShotOps::xdOutTailCount(sub);
  const int lastRow = subContentLastRow(sub);
  if (lastRow < 0) return nullptr;
  // First row after the last panel: the XD-out frames are content too, but
  // they belong to the dissolve and must stay at the very end.
  const int insertRow = lastRow + 1 - tail;
  if (insertRow <= head) return nullptr;
  int delta = (head + netDuration + tail - 1) - lastRow;
  if (delta == 0) return nullptr;

  std::vector<int> cols;
  for (int c = 0; c < sub->getColumnCount(); c++)
    if (isPanelContentColumn(sub->getColumn(c))) cols.push_back(c);
  if (cols.empty()) return nullptr;

  TStageObjectTree *tree = sub->getStageObjectTree();
  if (delta < 0) {
    // How many trailing rows are a pure hold of the last row?
    const int ref = insertRow - 1;
    auto sameAsRef = [&](int r) {
      for (int c : cols)
        if (!(sub->getCell(r, c) == sub->getCell(ref, c))) return false;
      return true;
    };
    int s = ref;  // first row of the hold
    while (s - 1 >= head && sameAsRef(s - 1)) s--;
    // A keyframe inside the hold ends what may be removed; a move running
    // from before the hold to after it means the hold is not still at all.
    for (int i = 0; i < tree->getStageObjectCount(); i++) {
      TStageObject::KeyframeMap km;
      tree->getStageObject(i)->getKeyframes(km);
      bool before = false, after = false;
      for (auto &kv : km) {
        if (kv.first < insertRow) {
          before = true;
          if (kv.first > s) s = kv.first;
        } else
          after = true;
      }
      if (before && after) s = ref;
    }
    delta = -std::min(-delta, ref - s);
    if (delta == 0) return nullptr;
  }

  // Rows [insertRow, end) slide by delta; the gap (delta > 0) holds the last
  // drawing of each column.
  const int end  = std::max(sub->getFrameCount(), lastRow + 1);
  const int from = std::min(insertRow, insertRow + delta);
  const int span = end + std::max(delta, 0) - from;
  PanelFitCells before = capturePanelFitCells(sub, cols, from, span);
  {
    ZtoryShotOps::ColumnsUnlocked unlock(sub, cols);
    for (int c : cols) {
      std::vector<TXshCell> moved;
      for (int r = insertRow; r < end; r++) moved.push_back(sub->getCell(r, c));
      const TXshCell hold = sub->getCell(insertRow - 1, c);
      sub->clearCells(from, c, span);
      for (int i = 0; i < (int)moved.size(); i++)
        if (!moved[i].isEmpty()) sub->setCell(insertRow + delta + i, c, moved[i]);
      if (delta > 0 && !hold.isEmpty() && !hold.getFrameId().isStopFrame())
        for (int r = insertRow; r < insertRow + delta; r++)
          sub->setCell(r, c, hold);
    }
  }

  // Keyframes after the panel move with it (camera, pegbars, columns).  Not
  // TXsheet::insertCells/removeCells: with "Keyframes follow exposure" on they
  // would move the column keys a second time.
  std::vector<PanelFitKeys> keys;
  for (int i = 0; i < tree->getStageObjectCount(); i++) {
    TStageObject *obj = tree->getStageObject(i);
    TStageObject::KeyframeMap km;
    obj->getKeyframes(km);
    PanelFitKeys k;
    k.id = obj->getId();
    for (auto &kv : km)
      if (kv.first >= insertRow) k.frames.insert(kv.first);
    if (k.frames.empty()) continue;
    std::set<int> frames = k.frames;
    if (obj->moveKeyframes(frames, delta)) keys.push_back(std::move(k));
  }
  sub->updateFrameCount();
  PanelFitCells after = capturePanelFitCells(sub, cols, from, span);
  return new UndoFitLastPanel(cl, std::move(before), std::move(after),
                              std::move(keys), delta);
}

TXshChildLevel *mainColumnChildLevel(TXsheet *mainXsh, int col) {
  TXshColumn *column = mainXsh ? mainXsh->getColumn(col) : nullptr;
  if (!column || column->isEmpty()) return nullptr;
  int r0 = 0, r1 = -1;
  column->getRange(r0, r1);
  for (int r = r0; r <= r1; r++) {
    TXshCell cell = mainXsh->getCell(r, col);
    if (!cell.isEmpty() && cell.m_level && cell.m_level->getChildLevel())
      return cell.m_level->getChildLevel();
  }
  return nullptr;
}

// The XD-out notes mark the last tail rows of the editing range, which a fit
// has just moved.  Same re-anchor as onShotDurationChanged; nullptr if none.
TUndo *reanchorXDOutNotes(int col, TXsheet *sub, int netDuration) {
  const int tail = sub ? ZtoryShotOps::xdOutTailCount(sub) : 0;
  if (tail <= 0) return nullptr;
  const int out = ZtoryShotOps::xdInHeadOffset(sub) + netDuration + tail - 1;
  const int oldStart = xdNoteStartRow(sub, kXDOutName);
  const int newStart = out - tail + 1;
  if (oldStart == newStart) return nullptr;
  removeXDNoteCol(sub, kXDOutName);
  addXDNoteCol(sub, newStart, tail, kXDOutName);
  sub->updateFrameCount();
  return new UndoXDOutNotes(col, oldStart, tail, newStart, tail);
}

// Gives the shot's column its new NET length (dissolves already torn down).
// Returns one of its cells, empty if the column holds no shot.
TXshCell setMainShotLength(TXsheet *mainXsh, int col, int newDuration) {
  TXshColumn *column = mainXsh->getColumn(col);
  if (!column || column->isEmpty()) return TXshCell();
  int r0 = 0, r1 = 0;
  // ignoreLastStop=true: skip the trailing SFH so currentDuration is the
  // shot's actual length, not +1.  Otherwise the trim math would compare
  // newDuration against an inflated count and add/remove the wrong number
  // of cells (off-by-one shrinking, missing growth).
  column->getRange(r0, r1, /*ignoreLastStop=*/true);
  int currentDuration = r1 - r0 + 1;

  // Trova tipo cella
  TXshCell typeCell;
  for (int r = r0; r <= r1; r++) {
    TXshCell cell = mainXsh->getCell(r, col);
    if (!cell.isEmpty() && cell.m_level && cell.m_level->getChildLevel()) {
      typeCell = cell;
      break;
    }
  }
  if (typeCell.isEmpty()) return typeCell;

  if (newDuration > currentDuration) {
    // Trova l'ultimo frame index usato
    int lastFrameNum = currentDuration; // frame index dell'ultima cella (0-based -> 1-based)
    for (int r = r1; r >= r0; r--) {
      TXshCell cell = mainXsh->getCell(r, col);
      if (!cell.isEmpty()) {
        lastFrameNum = cell.m_frameId.getNumber();
        break;
      }
    }
    for (int r = r0 + currentDuration; r < r0 + newDuration; r++) {
      TXshCell newCell = typeCell;
      newCell.m_frameId = TFrameId(++lastFrameNum);
      mainXsh->setCell(r, col, newCell);
    }
  } else if (newDuration < currentDuration) {
    mainXsh->removeCells(r0 + newDuration, col, currentDuration - newDuration);
  }
  return typeCell;
}

// After a shot changed length: its Out mark, the notes of its outgoing dissolve
// and, if the shot is open, the play range.  Returns the undo of the notes,
// nullptr if they did not move.
TUndo *syncShotOutMark(ToonzScene *scene, int col, int newDuration) {
  TXsheet *mainXsh   = scene->getChildStack()->getTopXsheet();
  TXshChildLevel *cl = mainColumnChildLevel(mainXsh, col);
  TXsheet *sub       = cl ? cl->getXsheet() : nullptr;
  // newDuration is NET; with a cross-dissolve the sub-scene carries held copies
  // before the real content and extra frames after it, and the editing range
  // covers them too (see onTransitionChanged) so the animator can work on them.
  int rangeOut = newDuration - 1;
  if (sub)
    rangeOut +=
        ZtoryShotOps::xdInHeadOffset(sub) + ZtoryShotOps::xdOutTailCount(sub);
  // Updates s_frameRangeMap, so the right Out is shown the next time the shot
  // is opened.
  ztorySetShotRange(col, 0, rangeOut);
  // The XD-out notes are placed when the transition is created and nothing else
  // moves them: without this a later timing change left them stranded in the
  // middle of the shot.  (The XD-in notes sit at row 0, which never moves.)
  TUndo *notesUndo = reanchorXDOutNotes(col, sub, newDuration);
  // The shot is open now: move the FlipConsole markers too.
  ChildStack *cs = scene->getChildStack();
  if (sub && cs->getAncestorCount() == 1 && cs->getXsheet() == sub)
    XsheetGUI::setPlayRange(0, rangeOut, 1, false);
  return notesUndo;
}

// One ⌘Z for a panel that changed length: the sub-scene FIRST, then the shots.
// The other way round the Board would count the panels on drawings still in
// their new place, and join the texts of panels that no longer match.
class UndoPanelLength final : public TUndo {
  // Shared: restoring the shots may close a sub-scene, which adds an undo of
  // its own and deletes this one while it runs.
  std::shared_ptr<ZtoryPanelLengthEdit> m_edit;
  std::shared_ptr<TUndo> m_notes, m_shots;

public:
  UndoPanelLength(std::shared_ptr<ZtoryPanelLengthEdit> edit, TUndo *notes,
                  TUndo *shots)
      : m_edit(std::move(edit)), m_notes(notes), m_shots(shots) {}
  void undo() const override {
    const std::shared_ptr<TUndo> shots = m_shots;
    m_edit->apply(false);
    if (m_notes) m_notes->undo();
    shots->undo();
  }
  void redo() const override {
    // The notes are found through the shot's column, which after «Clone» must
    // expose the clone again first.
    const std::shared_ptr<TUndo> shots = m_shots, notes = m_notes;
    m_edit->apply(true);
    shots->redo();
    if (notes) notes->redo();
  }
  int getSize() const override { return sizeof(*this) + m_edit->size(); }
  QString getHistoryString() override {
    return QObject::tr("Change Panel Duration");
  }
};

}  // namespace

// The shot shares its sub-scene with other columns (Copy = shared instance):
// changing the panel would change them too.  Asks; false = cancelled.
// On return *fit says whether to touch the panel at all.
bool ZtoryAnimaticPanel::resolveSharedShotForFit(TXsheet *mainXsh, int col,
                                                 bool *fit) {
  bool clone = false;
  if (!askSharedShotForFit(mainXsh, col, fit, &clone)) return false;
  return !clone || ZtoryShotOps::makeShotIndependent(mainXsh, col);
}

// Only asks. `leaving`: a copy that is about to be cloned away, not counted.
bool ZtoryAnimaticPanel::askSharedShotForFit(TXsheet *mainXsh, int col,
                                             bool *fit, bool *clone,
                                             int leaving) {
  *fit   = true;
  *clone = false;
  std::vector<int> copies = ZtoryShotOps::sharedCopiesOf(mainXsh, col);
  copies.erase(std::remove(copies.begin(), copies.end(), leaving),
               copies.end());
  if (copies.empty()) return true;
  QMessageBox box(this);
  box.setIcon(QMessageBox::Warning);
  box.setWindowTitle(tr("Shared Sub-Scene"));
  box.setText(tr("This shot shares its sub-scene with %n other shot(s).", "",
                 (int)copies.size()));
  box.setInformativeText(
      tr("Fitting the last panel to the new length changes the sub-scene, "
         "and with it every copy.\n\nClone the sub-scene first to make this "
         "shot independent, or change only the shot length."));
  QPushButton *cloneBtn = box.addButton(tr("Clone and Fit"),
                                        QMessageBox::AcceptRole);
  QPushButton *onlyBtn  = box.addButton(tr("Shot Length Only"),
                                        QMessageBox::DestructiveRole);
  QPushButton *cancelBtn = box.addButton(QMessageBox::Cancel);
  box.setDefaultButton(cloneBtn);
  box.exec();
  if (box.clickedButton() == cloneBtn) {
    *clone = true;
    return true;
  }
  if (box.clickedButton() == onlyBtn) {
    *fit = false;
    return true;
  }
  (void)cancelBtn;
  return false;
}

void ZtoryAnimaticPanel::onShotDurationChanged(int col, int newF1) {
  if (ZtoryStoryboardLock::refuseShotEdit()) return;  // locked: export only
  // Belt-and-suspenders: if newF1 somehow arrives < 0 the duration becomes
  // 0 or negative and removeCells() would wipe the entire column — i.e.
  // delete the shot's cells from the main xsheet.  The drag math already
  // clamps to >= 1 frame but a defensive check here makes that impossible
  // to bypass via any other code path or future regression.  A user reported
  // "adjusted scene length and everything disappeared" on Windows.
  if (newF1 < 0) return;

  // Before the snapshot: the dissolve has an undo step of its own.
  std::unique_ptr<TUndoScopedBlock> dissolveUndo;  // closed at the end
  fitDissolvesToLength(col, newF1 + 1, &dissolveUndo);

  StoryboardPanel *board = findBoardPanel();
  ZtoryBoardSnap before;
  before = ztoryCaptureShotSnapshot();  // from the model (step 6)

  int newDuration = newF1 + 1;
  TApp *app = TApp::instance();
  ToonzScene *scene = app->getCurrentScene()->getScene();
  if (!scene) return;
  TXsheet *mainXsh = scene->getChildStack()->getTopXsheet();
  if (!mainXsh) return;

  TXshColumn *column = mainXsh->getColumn(col);
  if (!column || column->isEmpty()) return;

  // Fit the last panel too (toolbar switch, on by default).  The question about
  // shared copies comes BEFORE anything is touched: Cancel must leave the
  // scene exactly as it was (the teardown below already changes it).
  bool fitPanel = m_fitLastPanel && !m_suppressPanelFit;
  if (fitPanel && !resolveSharedShotForFit(mainXsh, col, &fitPanel)) {
    m_track->refreshFromScene();  // the dragged block goes back
    return;
  }

  // newF1 comes from the track blocks, which are built on shotTrueSpan() —
  // i.e. NET durations, dissolve overlap excluded.  Strip any exposed overlap
  // cells FIRST (same as ZtoryModel::resequenceXsheet does) so currentDuration
  // below is net too; otherwise with a dissolve the gross getRange() is
  // compared against a net target and the shot grows/shrinks by the extra
  // frames.  resequenceXsheet() re-exposes the overlap at the end.
  ZtoryShotOps::teardownCrossDissolves(mainXsh);

  const TXshCell typeCell = setMainShotLength(mainXsh, col, newDuration);
  if (typeCell.isEmpty()) return;

  // The sub-scene follows the new length: the last panel ends on the Out mark.
  TUndo *fitUndo = nullptr;
  if (fitPanel)
    fitUndo = fitLastPanel(typeCell.m_level->getChildLevel(), newDuration);

  // Audio shift for subsequent shots is handled entirely by resequenceXsheet()
  // (audio-linked variant records deltas before/after and applies them).
  // Do NOT shift audio here — doing so and then calling resequenceXsheet()
  // causes a double-shift that pushes audio too far and makes it disappear.
  resequenceXsheet();

  TUndo *notesUndo = syncShotOutMark(scene, col, newDuration);

  m_track->refreshFromScene();

  // One history entry for the whole edit: the board snapshot restores the
  // duration, the XD-out step puts the dissolve notes back where they were.
  // Without the block a single Ctrl+Z would undo only half of it.
  TUndoScopedBlock undoBlock;
  if (fitUndo) TUndoManager::manager()->add(fitUndo);
  if (notesUndo) TUndoManager::manager()->add(notesUndo);
  {
    auto after = ztoryCaptureShotSnapshot();
    TUndoManager::manager()->add(
        new UndoBoardState(board, tr("Resize Shot Duration"),
                           std::move(before), std::move(after)));
  }
}

// A panel's D: changed (Franco, 2026-12-05): the frames are added or taken away
// at the end of THAT panel, the next ones slide and the shot gets longer or
// shorter by as much.  Here and not in the Board because the audio follows the
// shots through resequenceXsheet() below.  False = nothing was changed.
// The shot shares its sub-scene (Copy): changing a panel changes every copy.
// Asks; false = cancelled.  *copies: the other shots that will change too,
// empty after «Clone and Change».
bool ZtoryAnimaticPanel::askAboutCopies(TXsheet *mainXsh, int col,
                                        std::vector<int> *copies) {
  *copies = ZtoryShotOps::sharedCopiesOf(mainXsh, col);
  if (copies->empty()) return true;
  QMessageBox box(QMessageBox::Warning, tr("Shared Sub-Scene"),
                  tr("This shot shares its sub-scene with %n other shot(s).",
                     "", (int)copies->size()),
                  QMessageBox::NoButton, this);
  box.setInformativeText(
      tr("Changing the length of a panel changes the sub-scene, and with it "
         "every copy.\n\nClone the sub-scene first to change only this shot, "
         "or change all the copies."));
  QPushButton *clone =
      box.addButton(tr("Clone and Change"), QMessageBox::AcceptRole);
  QPushButton *all =
      box.addButton(tr("Change All Copies"), QMessageBox::DestructiveRole);
  box.addButton(QMessageBox::Cancel);
  box.setDefaultButton(clone);
  box.exec();
  if (box.clickedButton() == clone) {
    copies->clear();
    return ZtoryShotOps::makeShotIndependent(mainXsh, col);
  }
  return box.clickedButton() == all;
}

// Roll between two panels (the Trim tool on a panel edge in the timeline): the
// cut after panel `panel` moves by delta, the shot keeps its length.
bool ZtoryAnimaticPanel::rollPanelCut(int col, int panel, int delta) {
  if (ZtoryStoryboardLock::refuseShotEdit()) return false;
  ZtoryModel *m     = ZtoryModel::instance();
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  TXsheet *mainXsh  = scene ? scene->getChildStack()->getTopXsheet() : nullptr;
  const int si      = m->shotIndexForCol(col);
  if (!mainXsh || si < 0 || delta == 0) return false;
  const std::vector<PanelData> panels = m->shot(si).panels;
  if (panel < 0 || panel + 1 >= (int)panels.size()) return false;
  // Each side stays a panel.
  if ((delta < 0 &&
       panels[panel].duration + delta <
           ZtoryPanelExclude::minPanelFrames(col, panels[panel].startFrame,
                                             false)) ||
      (delta > 0 && panels[panel + 1].duration - delta <
                        ZtoryPanelExclude::minPanelFrames(
                            col, panels[panel + 1].startFrame, false)))
    return false;
  if (!mainColumnChildLevel(mainXsh, col)) return false;

  ZtoryBoardSnap before = ztoryCaptureShotSnapshot();
  std::vector<int> copies;
  if (!askAboutCopies(mainXsh, col, &copies)) return false;
  TXshChildLevel *cl = mainColumnChildLevel(mainXsh, col);
  const int head     = ZtoryShotOps::xdInHeadOffset(cl->getXsheet());
  const int startRow = std::max(head, panels[panel].startFrame);
  const int cut      = panels[panel + 1].startFrame;

  auto edit = std::make_shared<ZtoryPanelLengthEdit>(
      ZtoryPanelLengthEdit::Roll(), cl, startRow, cut, delta);
  edit->apply(true);
  copies.push_back(col);
  for (int c : copies) {
    const int i = m->shotIndexForCol(c);
    if (i < 0) continue;
    // A text written later goes to the panel that starts on the moved cut.
    const int lo = std::min(cut, cut + delta), hi = std::max(cut, cut + delta);
    before.moves.push_back({i, 0, i, 0, lo});
    before.moves.push_back({i, cut + delta, i, cut, 1});
    before.moves.push_back({i, hi + 1, i, hi + 1, 1 << 24});
    for (PanelData &pd : m->shot(i).panels)
      if (pd.startFrame == cut) pd.startFrame = cut + delta;
    std::vector<PanelData> &p = m->shot(i).panels;
    for (int k = 0; k + 1 < (int)p.size(); k++)
      p[k].duration = std::max(1, p[k + 1].startFrame - std::max(head, p[k].startFrame));
    int start = 0, net = 0;
    if (!p.empty() && ZtoryShotOps::shotTrueSpan(mainXsh, c, start, net))
      p.back().duration =
          std::max(1, head + net - std::max(head, p.back().startFrame));
  }
  for (QWidget *w : QApplication::allWidgets())
    if (auto *b = qobject_cast<StoryboardPanel *>(w))
      for (int c : copies) b->recountShot(c);
  TApp::instance()->getCurrentXsheet()->notifyXsheetChanged();
  TApp::instance()->getCurrentScene()->setDirtyFlag(true);
  m->markShotDocumentDirty();
  m_track->refreshFromScene();
  TUndoManager::manager()->add(new UndoPanelLength(
      std::move(edit), nullptr,
      new UndoBoardState(findBoardPanel(), tr("Roll Panel Cut"),
                         std::move(before), ztoryCaptureShotSnapshot())));
  return true;
}

bool ZtoryAnimaticPanel::changePanelDuration(int col, int panel,
                                             int newDuration) {
  if (ZtoryStoryboardLock::refuseShotEdit()) return false;
  ZtoryModel *m     = ZtoryModel::instance();
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  TXsheet *mainXsh  = scene ? scene->getChildStack()->getTopXsheet() : nullptr;
  const int si      = m->shotIndexForCol(col);
  if (!mainXsh || si < 0 || newDuration < 1) return false;
  if (panel < 0 || panel >= (int)m->shot(si).panels.size()) return false;
  const int duration = m->shot(si).panels[panel].duration;
  if (newDuration < duration)  // not so short that it stops being a panel
    newDuration = std::min(
        duration, std::max(newDuration,
                           ZtoryPanelExclude::minPanelFrames(
                               col, m->shot(si).panels[panel].startFrame,
                               true)));
  const int delta = newDuration - duration;
  if (delta == 0 || !mainColumnChildLevel(mainXsh, col)) return false;

  // Before the snapshot and the panels: a shorter incoming dissolve moves them.
  std::unique_ptr<TUndoScopedBlock> dissolveUndo;  // closed at the end
  int shotStart = 0, shotLength = 0;
  if (delta < 0 &&
      ZtoryShotOps::shotTrueSpan(mainXsh, col, shotStart, shotLength))
    fitDissolvesToLength(col, std::max(1, shotLength + delta), &dissolveUndo);

  const std::vector<PanelData> panels = m->shot(si).panels;
  if (panel >= (int)panels.size()) return false;  // recounted just above
  ZtoryBoardSnap before   = ztoryCaptureShotSnapshot();
  std::vector<int> copies;
  if (!askAboutCopies(mainXsh, col, &copies)) return false;

  TXshChildLevel *cl = mainColumnChildLevel(mainXsh, col);
  const int head     = ZtoryShotOps::xdInHeadOffset(cl->getXsheet());
  // Sub-scene rows of the panel.  The held frames of an incoming dissolve come
  // before it, those of the outgoing one after it and slide like the rest.
  const int startRow = std::max(head, panels[panel].startFrame);
  const int endRow   = startRow + panels[panel].duration;

  // The new length of each shot that shows this sub-scene: a copy may have been
  // trimmed on its own, and lose or gain only the frames it was showing.
  std::vector<std::pair<int, int>> lengths;
  copies.push_back(col);
  for (int c : copies) {
    int start = 0, net = 0;
    if (!ZtoryShotOps::shotTrueSpan(mainXsh, c, start, net)) continue;
    const int end = head + net;
    if (delta > 0)
      net += endRow <= end ? delta : 0;
    else
      net -= std::max(0, std::min(end, endRow) - (endRow + delta));
    lengths.push_back({c, std::max(1, net)});
  }

  ZtoryShotOps::teardownCrossDissolves(mainXsh);
  auto edit =
      std::make_shared<ZtoryPanelLengthEdit>(cl, startRow, endRow, delta);
  edit->apply(true);
  for (const auto &length : lengths) {
    setMainShotLength(mainXsh, length.first, length.second);
    // The panels after this one start later (or earlier) from now on.  Told
    // before anyone counts them again: their texts go with the start frame.
    const int i = m->shotIndexForCol(length.first);
    if (i < 0) continue;
    // A text written after this change survives its undo: in which panel.
    const int rows = 1 << 24;  // to the end of the shot
    before.moves.push_back({i, 0, i, 0, endRow + std::min(delta, 0)});
    before.moves.push_back({i, endRow + delta, i, endRow, rows});
    std::vector<PanelData> &p = m->shot(i).panels;
    for (PanelData &pd : p)
      if (pd.startFrame >= endRow) pd.startFrame += delta;
    for (int k = 0; k < (int)p.size(); k++) {
      const int next =
          k + 1 < (int)p.size() ? p[k + 1].startFrame : head + length.second;
      p[k].duration = std::max(1, next - std::max(head, p[k].startFrame));
    }
  }
  resequenceXsheet();

  TUndo *notesUndo = nullptr;  // one sub-scene: its notes move once
  for (const auto &length : lengths) {
    TUndo *u = syncShotOutMark(scene, length.first, length.second);
    if (u && notesUndo)
      delete u;
    else if (u)
      notesUndo = u;
  }
  for (QWidget *w : QApplication::allWidgets())
    if (auto *b = qobject_cast<StoryboardPanel *>(w))
      for (const auto &length : lengths) b->recountShot(length.first);
  TApp::instance()->getCurrentXsheet()->notifyXsheetChanged();
  TApp::instance()->getCurrentScene()->setDirtyFlag(true);
  m->markShotDocumentDirty();
  m_track->refreshFromScene();

  TUndoManager::manager()->add(new UndoPanelLength(
      std::move(edit), notesUndo,
      new UndoBoardState(findBoardPanel(), tr("Change Panel Duration"),
                         std::move(before), ztoryCaptureShotSnapshot())));
  return true;
}

// La testina resta sempre in vista (Franco, 2026-09-24: «va a finire fuori
// campo e si perde tempo a ritrovarla»). Come in DaVinci Resolve:
//  - in PLAY la timeline scatta di una pagina quando la testina arriva al
//    bordo destro, e la testina riparte da sinistra (e se il play torna
//    indietro — loop — la pagina la segue);
//  - da FERMA (clic nel Board col Follow, frecce, salti) la timeline si
//    centra sulla testina SOLO se e' fuori vista: se si vede, la vista non si
//    muove, cosi' non si sposta sotto le mani di chi sta lavorando.
void ZtoryAnimaticPanel::keepPlayheadVisible(int frame) {
  if (!m_scroll || m_ppf <= 0.0) return;
  QScrollBar *hb = m_scroll->horizontalScrollBar();
  const int w    = m_scroll->viewport()->width();
  if (!hb || w <= kLabelW + 40) return;
  const int x   = kLabelW + (int)(frame * m_ppf + m_ppf / 2);  // contenuto
  const int v   = hb->value();
  const int pad = 24;  // margine: la testina non va incollata al bordo
  const bool playing =
      ZtoryAnimaticController::instance()->frameHandle()->isPlaying();
  if (playing) {
    if (x > v + w - pad)
      hb->setValue(x - kLabelW - pad);  // pagina avanti: riparte da sinistra
    else if (x < v + kLabelW)
      hb->setValue(qMax(0, x - kLabelW - pad));  // loop: torna indietro
  } else if (QApplication::mouseButtons() != Qt::NoButton) {
    // Testina trascinata a mano (trim, scrub): la vista la segue di quanto
    // basta, come prima dello scatto a pagina. Lo scatto al centro, sotto il
    // mouse, spostava i fotogrammi mentre si cercava il punto di taglio
    // (Franco, 2026-09-28).
    if (x > v + w - pad)
      hb->setValue(x - w + pad);
    else if (x < v + kLabelW)
      hb->setValue(qMax(0, x - kLabelW));
  } else if (x < v + kLabelW || x > v + w - pad) {
    hb->setValue(qMax(0, x - w / 2));  // fuori vista da ferma: al centro
  }
}

void ZtoryAnimaticPanel::resequenceXsheet() {
  if (!m_audioLinked) {
    ZtoryModel::instance()->resequenceXsheet();
    return;
  }

  // Audio-video link: shift audio ColumnLevels to follow their associated shots.
  // We shift startFrame directly on each ColumnLevel instead of the broken
  // clear+setCell approach (TXshSoundColumn::setCell is designed for sequential
  // insertion, not for restoring cells read via getCell from different positions).
  TApp *app = TApp::instance();
  ToonzScene *scene = app->getCurrentScene()->getScene();
  if (!scene) { ZtoryModel::instance()->resequenceXsheet(); return; }
  TXsheet *xsh = scene->getChildStack()->getTopXsheet();
  if (!xsh) { ZtoryModel::instance()->resequenceXsheet(); return; }

  // 1. Record shot positions BEFORE resequence.
  struct ShotPos { int col; int r0; int duration; };
  std::vector<ShotPos> oldPositions;
  for (int col = 0; col < xsh->getColumnCount(); col++) {
    TXshColumn *column = xsh->getColumn(col);
    if (!column || column->isEmpty()) continue;
    int r0 = 0, r1 = 0;
    column->getRange(r0, r1);
    bool isChild = false;
    for (int r = r0; r <= r1; r++) {
      TXshCell cell = xsh->getCell(r, col);
      if (!cell.isEmpty() && cell.m_level && cell.m_level->getChildLevel()) {
        isChild = true; break;
      }
    }
    if (!isChild) continue;
    // ⚠️ POSIZIONE VERA, non quella grezza. Con una dissolvenza in entrata il
    // r0 di getRange sta PRIMA dell'inizio reale dello shot, di headHalf frame
    // (lo dice shotTrueSpan: trueStart = r0 + headHalf). Misurando di li', lo
    // «spostamento» calcolato al passo 3 non e' di quanto si e' mosso lo shot
    // ma di quanto e' cambiata la sovrapposizione — e puo' venire NEGATIVO
    // mentre lo shot si allunga a destra.
    //
    // Segnalato da Franco il 2026-09-23: allungando uno shot, l'audio si
    // spostava a SINISTRA e tagliava il segmento precedente. Il taglio arriva
    // da shiftLevelFromFrame(), che non e' invertibile: spostando a sinistra,
    // quando due livelli si sovrapporrebbero TAGLIA il precedente.
    //
    // Nota: shotTrueSpan NON filtra le colonne shot (restituisce durationOut>0,
    // quindi direbbe di si' anche a una colonna audio), percio' la scansione
    // del child level qui sopra resta necessaria.
    int ts = 0, td = 0;
    if (ZtoryShotOps::shotTrueSpan(xsh, col, ts, td) && td > 0)
      oldPositions.push_back({col, ts, td});
    else
      oldPositions.push_back({col, r0, r1 - r0 + 1});
  }

  // 2. ANCORE, prese prima di ricompattare.
  //
  //    Principio di Franco (2026-09-23): «se l'audio inizia al frame 5 dello
  //    shot 02, qualsiasi operazione faccio sempre da quel frame dovra'
  //    iniziare». La posizione di un segmento audio e' quindi la coppia
  //    (shot di ancoraggio, scarto dal suo inizio VERO), e dopo il
  //    ricompattamento si RICALCOLA segmento per segmento.
  //
  //    Prima qui c'era un delta comune applicato da un punto in poi
  //    (shiftLevelFromFrame): giusto solo se tutti gli shot dopo quel punto si
  //    spostano uguale. Nel roll non e' cosi' — si sposta B e non C — e l'audio
  //    di C, D… veniva trascinato insieme a B.
  //
  //    L'ancora e' il PRIMO shot che il segmento tocca: l'ultimo il cui inizio
  //    e' <= dell'inizio visibile del segmento (decisione di Franco). Un
  //    segmento trascinato a mano cambia ancora da se': qui si guarda dove sta
  //    ADESSO, non dove stava quando e' stato creato.
  struct Anchor {
    int audioCol;
    ColumnLevel *level;
    int shotCol;
    int offset;
  };
  // Shot di ancoraggio di un inizio visibile: l'ultimo il cui inizio (VECCHIO)
  // e' <= di quel frame (decisione di Franco, vedi sopra).
  auto anchorShotFor = [&oldPositions](int frame) -> const ShotPos * {
    const ShotPos *best = &oldPositions.front();
    for (const ShotPos &op : oldPositions)
      if (op.r0 <= frame && op.r0 >= best->r0) best = &op;
    return best;
  };

  // 3. Ricompatta le colonne video. ZtoryModel::resequenceXsheet NON tocca le
  //    colonne audio (ztorymodel.cpp, `if (!cl) continue;`): dopo questa
  //    chiamata l'audio sta ancora nelle coordinate VECCHIE, e le ancore si
  //    possono prendere qui, dopo aver saputo di quanto si e' mosso ogni shot.
  ZtoryModel::instance()->resequenceXsheet();

  std::map<int, int> newStart;
  for (const ShotPos &op : oldPositions) {
    int nts = 0, ntd = 0;
    if (ZtoryShotOps::shotTrueSpan(xsh, op.col, nts, ntd) && ntd > 0) {
      newStart[op.col] = nts;
    } else if (TXshColumn *column = xsh->getColumn(op.col)) {
      int nr0 = 0, nr1 = 0;
      column->getRange(nr0, nr1);
      newStart[op.col] = nr0;
    }
  }
  auto shotDelta = [&newStart](const ShotPos &op, int &delta) {
    auto it = newStart.find(op.col);
    if (it == newStart.end()) return false;
    delta = it->second - op.r0;
    return true;
  };

  // 3b. TAGLIO SUL CONFINE (decisione di Franco, 2026-12-03).
  //     Un segmento segue lo shot in cui COMINCIA. Se attraversa l'inizio di
  //     uno shot che si sposta di una quantita' diversa, la parte dopo il
  //     confine restava agganciata allo shot di prima: due tracce tagliate in
  //     punti diversi attorno allo stesso confine finivano sfasate fra loro
  //     (Altopascio, DOPPIAGGIO contro BRUSIO, 16 frame). Ora il segmento si
  //     taglia sul confine e ogni parte segue il suo shot.
  //     L'undo lo ridà intero: lo snapshot del Board copia i livelli per valore.
  //
  //     Le tracce bloccate restano ferme e intere; se avrebbero dovuto
  //     seguire uno shot, a fine operazione si avvisa (lockedLeftBehind).
  int lockedLeftBehind = 0;
  if (!oldPositions.empty()) {
    std::vector<const ShotPos *> byStart;
    for (const ShotPos &op : oldPositions) byStart.push_back(&op);
    std::sort(byStart.begin(), byStart.end(),
              [](const ShotPos *a, const ShotPos *b) { return a->r0 < b->r0; });
    for (auto *at : m_audioTracks) {
      TXshColumn *ac      = xsh->getColumn(at->columnIndex());
      TXshSoundColumn *sc = ac ? ac->getSoundColumn() : nullptr;
      if (!sc) continue;
      if (sc->isLocked()) {
        for (int i = 0; i < sc->getColumnLevelCount(); i++) {
          ColumnLevel *l = sc->getColumnLevel(i);
          if (!l) continue;
          int d = 0;
          if (shotDelta(*anchorShotFor(l->getVisibleStartFrame()), d) && d != 0)
            ++lockedLeftBehind;
        }
        continue;
      }
      for (const ShotPos *boundary : byStart) {
        const int S     = boundary->r0;
        ColumnLevel *l  = nullptr;  // getColumnLevelByFrame e' protetto
        for (int i = 0; i < sc->getColumnLevelCount() && !l; i++) {
          ColumnLevel *c = sc->getColumnLevel(i);
          if (c && c->getVisibleStartFrame() < S && S <= c->getVisibleEndFrame())
            l = c;
        }
        if (!l) continue;
        int dLeft = 0, dRight = 0;
        if (!shotDelta(*anchorShotFor(l->getVisibleStartFrame()), dLeft) ||
            !shotDelta(*boundary, dRight) || dLeft == dRight)
          continue;
        sc->splitLevelAtFrame(S);
      }
    }
  }

  std::vector<Anchor> anchors;
  if (!oldPositions.empty()) {
    for (auto *at : m_audioTracks) {
      const int audioCol = at->columnIndex();
      TXshColumn *ac     = xsh->getColumn(audioCol);
      TXshSoundColumn *sc = ac ? ac->getSoundColumn() : nullptr;
      if (!sc || sc->isLocked()) continue;  // a locked track stays put
      for (int i = 0; i < sc->getColumnLevelCount(); i++) {
        ColumnLevel *l = sc->getColumnLevel(i);
        if (!l) continue;
        const int vsf        = l->getVisibleStartFrame();
        const ShotPos *best  = anchorShotFor(vsf);
        anchors.push_back({audioCol, l, best->col, vsf - best->r0});
      }
    }
  }

  // 4. Ogni segmento torna al suo scarto dal nuovo inizio del suo shot.
  //    Misura VERA dell'inizio (shotTrueSpan), la stessa usata per le ancore:
  //    con una dissolvenza in entrata il r0 grezzo sta prima dell'inizio reale
  //    e darebbe uno spostamento fasullo pari agli extra.
  //    Riordinare e risolvere le sovrapposizioni lo fa la colonna
  //    (setLevelsVisibleStart): m_levels e' suo, e una lista fuori ordine manda
  //    in confusione forma d'onda, riproduzione e lettura delle celle.
  //    Una sovrapposizione taglia la coda del segmento precedente; l'undo lo
  //    ridà intero, perche' lo snapshot del Board copia i livelli per valore.
  {
    std::map<int, QList<QPair<ColumnLevel *, int>>> movesByCol;
    for (const Anchor &a : anchors) {
      auto it = newStart.find(a.shotCol);
      if (it == newStart.end()) continue;
      const int wanted = it->second + a.offset;
      if (wanted != a.level->getVisibleStartFrame())
        movesByCol[a.audioCol].append(qMakePair(a.level, wanted));
    }
    for (auto &m : movesByCol) {
      TXshColumn *ac      = xsh->getColumn(m.first);
      TXshSoundColumn *sc = ac ? ac->getSoundColumn() : nullptr;
      if (sc) sc->setLevelsVisibleStart(m.second);
    }
  }

  // Avviso (decisione di Franco, 2026-12-03): con il link acceso una traccia
  // bloccata non segue gli shot, e le altre si'. Era una delle due cause
  // possibili dello sfasamento di Altopascio, e non lasciava traccia.
  // Differito: qui siamo dentro un'operazione che non ha ancora chiuso l'undo.
  if (lockedLeftBehind > 0) {
    // Franco sees this warning while only scrolling the Board (2026-12-05):
    // write down who asked for the resequence before guessing why.
    ZtoryAudioWatch::instance()->note(
        QString("locked audio left behind: %1 segment(s)").arg(lockedLeftBehind));
    static bool s_silenced = false;
    if (!s_silenced) {
      QTimer::singleShot(0, this, [this, lockedLeftBehind]() {
        if (s_silenced) return;
        QMessageBox box(QMessageBox::Warning, tr("Locked Audio Did Not Follow"),
                        tr("The audio-video link moved the audio, but %n "
                           "segment(s) on locked audio tracks stayed where "
                           "they were.\n\nIf they belong to the shots that "
                           "moved, they are now out of sync: undo, unlock the "
                           "track and repeat.",
                           "", lockedLeftBehind),
                        QMessageBox::Ok, this);
        QCheckBox *cb = new QCheckBox(tr("Don't warn again in this session"));
        box.setCheckBox(cb);
        box.exec();
        if (cb->isChecked()) s_silenced = true;
      });
    }
  }

  // Invalidate waveform caches and repaint all audio tracks.
  // xsheetChanged (fired inside ZtoryModel::resequenceXsheet) rebuilds the
  // widgets via refreshAudioTracks() BEFORE the shift, so the cache is stale.
  // A plain update() won't rebuild the cache — we must mark it dirty first.
  for (auto *at : m_audioTracks) at->invalidateWaveform();

  // Invalidate the cached merged sound track so the next scrub/play rebuilds
  // it with the updated ColumnLevel positions.
  ZtoryAnimaticController::instance()->invalidateSoundTrack();

  xsh->updateFrameCount();

  // Clamp the animatic play range mark-out to the new total duration.
  // If shots were deleted or trimmed, the old mark-out might be beyond the
  // end of the timeline — causing playback to stop at a phantom position.
  m_ruler->clampPlayRangeToTimeline();
}

void ZtoryAnimaticPanel::onMatchSubsceneDuration(int col) {
  if (ZtoryStoryboardLock::refuseShotEdit()) return;  // locked: export only
  TApp *app = TApp::instance();
  ToonzScene *scene = app->getCurrentScene()->getScene();
  if (!scene) return;
  TXsheet *mainXsh = scene->getChildStack()->getTopXsheet();
  if (!mainXsh) return;

  // Trova la prima riga reale della colonna
  TXshColumn *mainCol = mainXsh->getColumn(col);
  if (!mainCol) return;
  int r0 = 0, r1 = 0;
  mainCol->getRange(r0, r1);
  // Entra nella sottoscena per trovare l'ultimo frame non vuoto
  TXshCell cell = mainXsh->getCell(r0, col);
  if (!cell.m_level || !cell.m_level->getChildLevel()) return;
  TXsheet *subXsh = cell.m_level->getChildLevel()->getXsheet();
  if (!subXsh) return;

  // Trova l'ultimo frame non vuoto in tutta la sottoscena.
  // Sentinel -1 = nessun contenuto trovato.  Non usare 0 come sentinel perché
  // una sottoscena con un solo disegno al frame 0 ha lastFrame==0 e
  // il vecchio guard "if (lastFrame <= 0) return" bloccava quel caso.
  int lastFrame = -1;
  for (int c = 0; c < subXsh->getColumnCount(); c++) {
    int r0 = 0, r1 = 0;
    TXshColumn *column = subXsh->getColumn(c);
    // Skip audio and the XD-in/XD-out dissolve note columns: they are utility
    // columns, not drawing content, and must not drive the shot duration.
    if (!column || column->getSoundColumn() || column->getSoundTextColumn())
      continue;
    // ignoreLastStop=true: skip trailing SFH so r1 lands on the last real
    // drawing, not on the stop-frame cell (which is NOT empty and would
    // inflate lastFrame by +1 → empty frame at mark-out).
    column->getRange(r0, r1, /*ignoreLastStop=*/true);
    // Cerca l'ultimo frame con cella non vuota e non SFH (doppia protezione)
    for (int r = r1; r >= r0; r--) {
      TXshCell sc = subXsh->getCell(r, c);
      if (!sc.isEmpty() && !sc.getFrameId().isStopFrame()) {
        lastFrame = qMax(lastFrame, r);
        break;
      }
    }
  }

  if (lastFrame < 0) return;  // sottoscena completamente vuota

  // NET duration: with a cross-dissolve the sub-scene content includes
  // headHalf hold copies at the start (XD-in) and tailHalf extra frames at
  // the end (XD-out).  Those belong to the transition overlap, not to the
  // shot's on-timeline length — matching against the gross content grew the
  // shot by the extra frames (and desynced audio and Board durations).
  int headHalf = ZtoryShotOps::xdInHeadOffset(subXsh);
  int tailHalf = ZtoryShotOps::xdOutTailCount(subXsh);
  int newDuration = lastFrame + 1 - headHalf - tailHalf;
  if (newDuration <= 0) return;

  // No-op guard: while drawing inside the sub-scene every stroke burst lands
  // here (xsheetChanged → auto-match debounce), but the duration almost never
  // changes. Without this check each burst ran a full column resize +
  // resequenceXsheet + refreshFromScene, lagging the brush badly.
  // Compare NET vs NET: shotTrueSpan excludes any exposed dissolve overlap
  // (getRange would be gross → guard never hits → resize storm on dissolves).
  {
    int ts = 0, td = 0, length = 0;
    if (ZtoryShotOps::shotTrueSpan(mainXsh, col, ts, td)) {
      length = td;
    } else {
      int m0 = 0, m1 = 0;
      mainCol->getRange(m0, m1, /*ignoreLastStop=*/true);
      length = m1 - m0 + 1;
    }
    if (length == newDuration) {
      // Asked by hand: the drawings may have changed within the same length.
      // Not on the auto-match, which runs while drawing.
      if (!m_autoMatchBusy)
        for (QWidget *w : QApplication::allWidgets())
          if (auto *b = qobject_cast<StoryboardPanel *>(w)) b->recountShot(col);
      return;
    }
  }

  // Apply new duration. Call directly — the signal connection would cause a
  // double execution since onShotDurationChanged is also connected to
  // m_track::shotDurationChanged.  The track visuals are rebuilt by
  // resequenceXsheet() → refreshFromScene() inside onShotDurationChanged.
  // The content already defines the length: nothing to fit, and no question
  // about shared copies while drawing (this runs on every auto-match).
  m_suppressPanelFit = true;
  onShotDurationChanged(col, newDuration - 1);
  m_suppressPanelFit = false;
}

// «Fit Last Panel to Out Mark» (right-click on a shot): the length stays, the
// last panel of each sub-scene is stretched or shortened to reach the Out mark.
// Acts on the selected shots when the clicked one is among them.
void ZtoryAnimaticPanel::onFitLastPanelToOut(int col) {
  std::vector<int> cols;
  const std::set<int> &sel = m_track->selectedCols();
  if (sel.count(col))
    cols.assign(sel.begin(), sel.end());
  else
    cols.push_back(col);
  fitLastPanelToOut(cols);
}

// Also called by the Board's right-click menu, with the Board's selection.
void ZtoryAnimaticPanel::fitLastPanelToOut(const std::vector<int> &cols) {
  if (ZtoryStoryboardLock::refuseShotEdit()) return;  // locked: export only
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  TXsheet *mainXsh  = scene ? scene->getChildStack()->getTopXsheet() : nullptr;
  if (!mainXsh) return;

  StoryboardPanel *board = findBoardPanel();
  ZtoryBoardSnap before  = ztoryCaptureShotSnapshot();
  std::vector<TUndo *> undos;
  std::set<TXshChildLevel *> done;  // a shared sub-scene is fitted once
  for (int c : cols) {
    int ts = 0, netDuration = 0;
    if (!ZtoryShotOps::shotTrueSpan(mainXsh, c, ts, netDuration) ||
        netDuration <= 0)
      continue;
    bool fit = true;
    if (!resolveSharedShotForFit(mainXsh, c, &fit)) break;  // Cancel: stop
    if (!fit) continue;
    TXshChildLevel *cl = mainColumnChildLevel(mainXsh, c);
    if (!cl || done.count(cl)) continue;
    done.insert(cl);
    TXsheet *sub = cl->getXsheet();
    TUndo *u     = fitLastPanel(cl, netDuration);
    if (!u) continue;
    undos.push_back(u);
    if (TUndo *n = reanchorXDOutNotes(c, sub, netDuration)) undos.push_back(n);
  }
  // A clone made by «Clone and Fit» changed the shot columns even when the
  // panel already fitted: the board snapshot below restores that too.
  TApp::instance()->getCurrentXsheet()->notifyXsheetChanged();
  m_track->refreshFromScene();
  TUndoScopedBlock undoBlock;
  for (TUndo *u : undos) TUndoManager::manager()->add(u);
  auto after = ztoryCaptureShotSnapshot();
  TUndoManager::manager()->add(new UndoBoardState(
      board, tr("Fit Last Panel to Out Mark"), std::move(before),
      std::move(after)));
}

void ZtoryAnimaticPanel::onFitAll() {
  // Compute the ppf that fits all video blocks into the current viewport width.
  int maxFrame = 0;
  for (auto &b : m_track->blocks())
    maxFrame = qMax(maxFrame, b.startFrameInMain + (b.f1 - b.f0 + 1));
  if (maxFrame <= 0) return;
  int vpW = m_scroll ? m_scroll->viewport()->width() - kLabelW : 800;
  if (vpW <= 0) vpW = 800;
  double fitPpf = qBound(kMinPpf, (double)vpW / maxFrame, kMaxPpf);
  onZoomChanged(fitPpf);
  // Scroll back to frame 0 so the whole timeline is in view from the start.
  if (m_scroll)
    m_scroll->horizontalScrollBar()->setValue(0);
}

void ZtoryAnimaticPanel::onZoomChanged(double ppf) {
  // Zoom-to-cursor: compute cursor position in content coords BEFORE changing ppf.
  int oldScrollX = m_scroll ? m_scroll->horizontalScrollBar()->value() : 0;
  int cursorScreenX = -1;
  if (m_scroll) {
    QPoint vp = m_scroll->viewport()->mapFromGlobal(QCursor::pos());
    if (m_scroll->viewport()->rect().contains(vp))
      cursorScreenX = vp.x();
  }

  double oldPpf = m_ppf;
  m_ppf = ppf;
  m_ruler->setPixelsPerFrame(ppf);
  m_track->setPixelsPerFrame(ppf);
  for (auto *at : m_audioTracks)
    at->setPixelsPerFrame(ppf);
  // Sync slider without triggering another valueChanged
  if (m_zoomSlider) {
    m_zoomSlider->blockSignals(true);
    m_zoomSlider->setValue((int)(ppf * 100));
    m_zoomSlider->blockSignals(false);
  }
  updateTrackWidths();

  // Force the scroll content to its new (zoomed) width NOW, so the horizontal
  // scrollbar's maximum is updated before we reposition it below.  Without this,
  // setValue() is clamped to the pre-zoom maximum when zooming in, and the frame
  // under the cursor drifts off-center.
  if (m_scrollContent && m_scrollContent->layout())
    m_scrollContent->resize(m_scrollContent->layout()->sizeHint().width(),
                            m_scrollContent->height());

  // Adjust scrollbar so the frame under the cursor stays at the same screen position.
  if (m_scroll && oldPpf > 0 && cursorScreenX >= 0) {
    int contentX = cursorScreenX + oldScrollX;
    if (contentX >= kLabelW) {
      double frame = (double)(contentX - kLabelW) / oldPpf;
      int newScrollX = (int)(kLabelW + frame * ppf) - cursorScreenX;
      m_scroll->horizontalScrollBar()->setValue(qMax(0, newScrollX));
    }
  }
}

void ZtoryAnimaticPanel::onFrameChanged(int frame) {
  m_ruler->setCurrentFrame(frame);
  m_track->setCurrentFrame(frame);
  for (auto *at : m_audioTracks)
    at->setCurrentFrame(frame);
  // Write to the dedicated animatic frame handle — this drives the animatic
  // viewer without touching TApp's global frame (BUG-03 fix).
  ZtoryAnimaticController::instance()->setCurrentFrame(frame);
}



void ZtoryAnimaticPanel::contextMenuEvent(QContextMenuEvent *e) {
  QMenu menu(this);
  QAction *loadAudio = menu.addAction(tr("Load Audio..."));
  QAction *addTrack  = menu.addAction(tr("Add Audio Track"));
  QAction *chosen = menu.exec(e->globalPos());
  if (chosen == addTrack) {
    TApp *app = TApp::instance();
    ToonzScene *scene = app->getCurrentScene()->getScene();
    if (!scene) return;
    // Audio lives in the main xsheet only — if inside a shot, close the
    // sub-scene(s) first so the new column lands on (and notifies) the main.
    while (scene->getChildStack()->getAncestorCount() > 0)
      CommandManager::instance()->execute("MI_CloseChild");
    TXsheet *xsh = scene->getChildStack()->getTopXsheet();
    if (!xsh) return;
    int insertCol = xsh->getColumnCount();
    xsh->insertColumn(insertCol, TXshColumn::eSoundType);
    TUndoManager::manager()->add(new UndoAddAudioTrack(insertCol));
    TApp::instance()->getCurrentXsheet()->notifyXsheetChanged();
    refreshAudioTracks();
    updateTrackWidths();
    app->getCurrentScene()->notifyCastChange();
    return;
  }
  if (chosen == loadAudio) {
    // Audio lives in the main xsheet only. If the user is inside a shot, close
    // the sub-scene(s) first and load onto the main xsheet — same pattern as the
    // structural shot ops (Task 53), so import no longer requires a manual
    // "Back to Animatic". Done before the file dialog so loadResources targets
    // the (now current) main xsheet.
    {
      ToonzScene *checkScene = TApp::instance()->getCurrentScene()->getScene();
      if (checkScene)
        while (checkScene->getChildStack()->getAncestorCount() > 0)
          CommandManager::instance()->execute("MI_CloseChild");
    }
    // Formati nativi: wav, aiff. mp3/ogg richiedono FFmpeg configurato.
    // NOTE: pass nullptr as parent (not 'this') — on macOS a docked panel widget
    // can cause the native sheet to open behind the main window or not appear.
    QString path = QFileDialog::getOpenFileName(
        nullptr, tr("Load Audio"),
        QString(),
        tr("Audio Files (*.wav *.aiff *.aif *.mp3 *.ogg);;WAV (*.wav);;AIFF (*.aiff *.aif);;All Files (*)"));
    if (path.isEmpty()) return;

    TApp *app = TApp::instance();
    ToonzScene *scene = app->getCurrentScene()->getScene();
    if (!scene) return;
    TXsheet *xsh = scene->getChildStack()->getTopXsheet();
    if (!xsh) return;

    // Inserisci nella prima colonna libera dopo le colonne esistenti
    int insertCol = xsh->getColumnCount();

    IoCmd::LoadResourceArguments args(TFilePath(path.toStdWString()));
    args.row0 = 0;
    args.col0 = insertCol;
    args.expose = true;
    IoCmd::loadResources(args);
    refreshAudioTracks();
  }
}

class ZtoryAnimaticPanelTFactory final : public TPanelFactory {
public:
  ZtoryAnimaticPanelTFactory() : TPanelFactory("ZtoryAnimaticT") {}
  TPanel *createPanel(QWidget *parent) override {
    auto *panel = new ZtoryAnimaticPanel(parent, /*switchEnabled=*/true);
    panel->setObjectName("ZtoryAnimaticT");
    return panel;
  }
  void initialize(TPanel *panel) override { assert(0); }
} ztoryAnimaticPanelTFactory;

class ZtoryAnimaticPanelFactory final : public TPanelFactory {
public:
  ZtoryAnimaticPanelFactory() : TPanelFactory("ZtoryAnimatic") {}
  TPanel *createPanel(QWidget *parent) override {
    TPanel *panel = new ZtoryAnimaticPanel(parent);
    panel->setObjectName("ZtoryAnimatic");
    panel->setWindowTitle(QObject::tr("Animatic"));
    return panel;
  }
  void initialize(TPanel *panel) override { assert(0); }
} ztoryAnimaticPanelFactory;

class ZtoryAnimaticViewerPanelFactory final : public TPanelFactory {
public:
  ZtoryAnimaticViewerPanelFactory() : TPanelFactory("ZtoryAnimaticViewer") {}
  TPanel *createPanel(QWidget *parent) override {
    TPanel *panel = new ZtoryAnimaticViewerPanel(parent);
    panel->setObjectName("ZtoryAnimaticViewer");
    panel->setWindowTitle("Ztoryc Viewer");
    return panel;
  }
  void initialize(TPanel *panel) override { assert(0); }
} ztoryAnimaticViewerPanelFactory;

class ZtoryStoryStripPanelFactory final : public TPanelFactory {
public:
  ZtoryStoryStripPanelFactory() : TPanelFactory("ZtoryStoryStrip") {}
  TPanel *createPanel(QWidget *parent) override {
    TPanel *panel = new ZtoryStoryStripPanel(parent);
    panel->setObjectName("ZtoryStoryStrip");
    panel->setWindowTitle("Ztoryc Story Strip");
    return panel;
  }
  void initialize(TPanel *panel) override { assert(0); }
} ztoryStoryStripPanelFactory;

class ZtoryRightPanelFactory final : public TPanelFactory {
public:
  ZtoryRightPanelFactory() : TPanelFactory("ZtoryRightPanel") {}
  TPanel *createPanel(QWidget *parent) override {
    TPanel *panel = new ZtoryRightPanel(parent);
    panel->setObjectName("ZtoryRightPanel");
    // Title intentionally left empty: switcher row labels the panel.
    return panel;
  }
  void initialize(TPanel *panel) override { assert(0); }
} ztoryRightPanelFactory;

class ZtoryLeftPanelFactory final : public TPanelFactory {
public:
  ZtoryLeftPanelFactory() : TPanelFactory("ZtoryLeftPanel") {}
  TPanel *createPanel(QWidget *parent) override {
    TPanel *panel = new ZtoryLeftPanel(parent);
    panel->setObjectName("ZtoryLeftPanel");
    // Title intentionally left empty: switcher row labels the panel.
    return panel;
  }
  void initialize(TPanel *panel) override { assert(0); }
} ztoryLeftPanelFactory;


// ---- ZtoryDrawLeftPanel ----

ZtoryDrawLeftPanel::ZtoryDrawLeftPanel(QWidget *parent)
    : TPanel(parent) {
  // No window title: the switcher row (BOARD / SHOT) already labels this
  // composite panel — see ZtoryRightPanel for rationale.
  setWindowTitle("");
  setPanelType("ZtoryDrawLeftPanel");

  BoardRoomSettingsHost *container = new BoardRoomSettingsHost(this);
  QVBoxLayout *lay   = new QVBoxLayout(container);
  lay->setContentsMargins(0, 0, 0, 0);
  lay->setSpacing(0);

  // Toggle bar: BOARD / SHOT (manual switch, also auto-driven by shotActivatedForViewing)
  QWidget *bar      = new QWidget(container);
  QHBoxLayout *barL = new QHBoxLayout(bar);
  barL->setContentsMargins(2, 2, 2, 2);
  barL->setSpacing(2);
  m_toggleBtn = new QToolButton(bar);
  m_toggleBtn->setText(tr("BOARD / SHOT"));
  m_toggleBtn->setCheckable(true);
  m_toggleBtn->setChecked(false);
  m_toggleBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  m_toggleBtn->setFixedHeight(22);
  // Quiet brand colour, not the theme's saturated accent: the header was the
  // loudest thing on screen (UI review, 2026-10-20).
  m_toggleBtn->setStyleSheet(
      QString("QToolButton { background: %1; color: #E8E2E7; border: none;"
              " border-radius: 3px; font-weight: bold; }"
              "QToolButton:hover { background: %2; }")
          .arg(ZtoryTheme::panelHeader().name(),
               ZtoryTheme::panelHeader().lighter(125).name()));
  barL->addWidget(m_toggleBtn);

  m_linkBtn = new QToolButton(bar);
  m_linkBtn->setText(tr("\xF0\x9F\x94\x97"));  // 🔗
  m_linkBtn->setToolTip(tr("Link side panels to viewer toggle\n"
                            "When active, Board/Shot switches automatically\n"
                            "with the viewer on shot enter/exit"));
  m_linkBtn->setCheckable(true);
  m_linkBtn->setChecked(ZtoryModel::instance()->sidePanelsLinked());
  m_linkBtn->setFixedSize(28, 22);
  barL->addWidget(m_linkBtn);
  lay->addWidget(bar);

  m_stack = new QStackedWidget(container);

  // Page 0: Board
  m_boardPanel = new StoryboardPanel(m_stack);
  m_boardPanel->getTitleBar()->hide();
  m_boardPanel->setEmbedded();
  container->setBoard(m_boardPanel);  // its columns are saved with this room
  m_stack->addWidget(m_boardPanel);  // page 0

  // Page 1: Panel Navigator
  m_navigator = new ZtoryPanelNavigator(m_stack);
  m_navigator->getTitleBar()->hide();
  m_navigator->setEmbedded();
  m_stack->addWidget(m_navigator);  // page 1

  lay->addWidget(m_stack, 1);
  setWidget(container);

  // Manual toggle
  connect(m_toggleBtn, &QToolButton::toggled, this, [this](bool shotMode) {
    if (shotMode) showNavigatorMode();
    else          showBoardMode();
  });

  connect(m_linkBtn, &QToolButton::toggled, this, [](bool on) {
    ZtoryModel::instance()->setSidePanelsLinked(on);
  });

  // Auto-switch on shot activated / returned to main (only when linked)
  connect(ZtoryModel::instance(), &ZtoryModel::shotActivatedForViewing,
          this, [this](int) { showNavigatorMode(); });
  connect(ZtoryModel::instance(), &ZtoryModel::returnToViewerMainRequested,
          this, &ZtoryDrawLeftPanel::showBoardMode);
  // Safety net: xsheet navigated back to main by any path (not just via Board)
  connect(TApp::instance()->getCurrentXsheet(), &TXsheetHandle::xsheetSwitched,
          this, [this]() {
    ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
    if (!scene) return;
    if (scene->getChildStack()->getAncestorCount() == 0)
      showBoardMode();
    else
      showNavigatorMode();
  });
}

void ZtoryDrawLeftPanel::showEvent(QShowEvent *e) {
  TPanel::showEvent(e);
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  if (!scene) return;
  if (scene->getChildStack()->getAncestorCount() > 0)
    showNavigatorMode();
  else
    showBoardMode();
}

void ZtoryDrawLeftPanel::showBoardMode() {
  if (!ZtoryModel::instance()->sidePanelsLinked()) return;
  m_stack->setCurrentIndex(0);
  m_toggleBtn->blockSignals(true);
  m_toggleBtn->setChecked(false);
  m_toggleBtn->setText(tr("BOARD / SHOT"));
  m_toggleBtn->blockSignals(false);
}

void ZtoryDrawLeftPanel::showNavigatorMode() {
  if (!ZtoryModel::instance()->sidePanelsLinked()) return;
  m_stack->setCurrentIndex(1);
  m_toggleBtn->blockSignals(true);
  m_toggleBtn->setChecked(true);
  m_toggleBtn->setText(tr("SHOT / BOARD"));
  m_toggleBtn->blockSignals(false);
}


class ZtoryDrawLeftPanelFactory final : public TPanelFactory {
public:
  ZtoryDrawLeftPanelFactory() : TPanelFactory("ZtoryDrawLeftPanel") {}
  TPanel *createPanel(QWidget *parent) override {
    TPanel *panel = new ZtoryDrawLeftPanel(parent);
    panel->setObjectName("ZtoryDrawLeftPanel");
    // Title intentionally left empty: switcher row labels the panel.
    return panel;
  }
  void initialize(TPanel *panel) override { assert(0); }
} ztoryDrawLeftPanelFactory;

class ZtoryPanelNavigatorFactory final : public TPanelFactory {
public:
  ZtoryPanelNavigatorFactory() : TPanelFactory("ZtoryPanelNavigator") {}
  TPanel *createPanel(QWidget *parent) override {
    TPanel *panel = new ZtoryPanelNavigator(parent);
    panel->setObjectName("ZtoryPanelNavigator");
    panel->setWindowTitle("Shot Board");
    return panel;
  }
  void initialize(TPanel *panel) override { assert(0); }
} ztoryPanelNavigatorFactory;


