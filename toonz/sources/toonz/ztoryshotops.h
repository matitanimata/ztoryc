#pragma once

//=============================================================================
// ZtoryShotOps — shared shot/sub-scene xsheet operations
//-----------------------------------------------------------------------------
// Pure xsheet/scene logic shared by StoryboardPanel (BOARD) and
// ZtoryAnimaticPanel (ANIMATIC).  These functions operate ONLY on the
// xsheet/scene — no panel state, no selection, no UI — so both panels can
// delegate to a single implementation instead of keeping drifting copies.
//
// The panels keep their own slots (onCopyShot/onCopyShots, …) because the
// selection source (shot index vs xsheet column), the clipboard mirroring and
// the undo wrapping differ; only the underlying column manipulation is shared
// here.
//=============================================================================

#include "toonz/txshcolumn.h"
#include "ztorymodel.h"  // ZtoryClipEntry
#include "toonz/tstageobject.h"
#include "tgeometry.h"   // TDimension

#include <utility>
#include <vector>

struct ZtoryBoardSnap;

class TXsheet;
class TXshColumn;
class ToonzScene;
class TXshChildLevel;

namespace ZtoryShotOps {

// Force a freshly-created sub-scene's camera(s) to match the MAIN xsheet's
// camera (resolution + size).  Only safe for BRAND-NEW empty sub-scenes — never
// call on a clone with camera animation (changing size reframes keyframes).
void syncChildCameraToMain(TXsheet *parentXsh, TXshChildLevel *cl);

// Propagate the camera resolution + size of srcXsh to EVERY other xsheet in the
// scene (the main xsheet and all sub-scenes), matching cameras by id.  Tahoma2D
// treats the camera framing as a single scene-wide setting that applies to the
// main xsheet and all sub-scenes, so a Camera Settings change made from any
// xsheet (main OR inside a shot) must reach all the others.  Only res+size are
// copied — per-shot camera-move keyframes (transform) are left untouched.
// Returns true if any camera was actually modified.
bool syncAllCamerasFrom(ToonzScene *scene, TXsheet *srcXsh);

// Clone the sub-scene in column srcCol into a new (independent) sub-scene at
// dstCol.  Inserts a column at dstCol, deep-clones the child xsheet (columns,
// fx, camera, pegbars — preserving camera keyframes) and re-exposes the cells.
void cloneChildToPosition(int srcCol, int dstCol);

// Deep-clone a sub-scene (columns, fx, camera and pegbar keys) into a new child
// level of the scene.  Exposes nothing: the caller puts it in a column.
TXshChildLevel *cloneChildLevel(ToonzScene *scene, TXshChildLevel *childLevel);

// The other main-xsheet columns exposing the same sub-scene as `col` — the
// shot's Copies (shared instance).  Empty if the shot is the only user.
std::vector<int> sharedCopiesOf(TXsheet *mainXsh, int col);

// Stop shot `col` sharing its sub-scene with its Copies: clone the sub-scene
// and point this column's cells at the clone (the Copies keep the original).
// No undo of its own: the Board snapshot records the column's level.
bool makeShotIndependent(TXsheet *mainXsh, int col);

// Paste shared-clipboard entries (ZtoryClipEntry) into the xsheet starting at
// insertCol.  Handles copy (shared sub-scene), clone (independent) and cut
// (re-insert via kept-alive level, or a new empty sub-scene).
// Caller must run xsh->updateFrameCount(), resequenceXsheet(), refresh after.
void pasteSharedClip(const std::vector<ZtoryClipEntry> &clip, int insertCol,
                     TXsheet *xsh, ToonzScene *scene);

// Close every open sub-scene: a shot operation acts on the main xsheet.  From
// inside a shot a main-xsheet column index is also a valid index in the
// sub-scene, and deleting there destroyed the drawing column.
void closeSubScenes();

// Delete shot columns (main-xsheet indices, any order) from the top down, then
// drop from the cast the levels they exposed — the sub-scene and everything
// used inside it — that nothing uses any more, so a deleted shot frees its
// level names (an orphan forced export-to-board to disambiguate, or hang).
// A Copy sharing the sub-scene keeps it.  No undo of its own: the dropped
// levels are returned for the caller's undo item to keep alive.  The caller
// resequences afterwards.  (Step 5: one Delete for the Board and the Animatic;
// the Animatic's own version never dropped the orphans.)
std::vector<TXshLevelP> deleteShotColumns(std::vector<int> xshCols);

// The main-xsheet column right after the last shot (0 with no shots): where
// a new shot goes when none is selected — not after the sound columns.
int columnAfterLastShot(TXsheet *mainXsh);

// Insert a new, empty shot at main-xsheet column insertCol: a fresh
// sub-scene of `duration` frames with the main camera.  With shots already in
// Kitsu the numbering is frozen to Keep # first, so the insert cannot renumber
// them out from under their links.  The caller resequences.  Returns the new
// sub-scene, or nullptr.  (Step 5: one Add for the Board and the Animatic.)
TXshChildLevel *insertNewShot(int insertCol, int duration = 24);

// Removes the Cast folders that hold no level, at any depth (the root folder
// always stays).  For shot scenes: their export used to copy the storyboard's
// folders empty (TLevelSet::saveFolder).  In memory only — the file loses them
// at the next save.  Returns how many were removed.
int removeEmptyCastFolders(ToonzScene *scene);

// Clipboard entries for shot columns (main-xsheet indices, any order; the
// entries come out in xsheet order).  Every kind takes the shot's TRUE length
// (shotTrueSpan — not its first panel, nor the column with the closing stop
// frame).  A Cut also carries the shot's data (a copy, from the model: the
// column goes away) and keeps its sub-scene alive for the paste.
enum class ClipKind { Copy, Clone, Cut };
std::vector<ZtoryClipEntry> makeShotClip(TXsheet *mainXsh, std::vector<int> cols,
                                         ClipKind kind);

// After a paste: drop the one-shot entries (cut, clone) from the shared clip,
// keep plain copies for another paste.  Only once the Boards have rebuilt the
// pasted columns — they take a cut shot's data back from the clip.
void dropOneShotClipEntries();

// Merge shot columns (main-xsheet indices, at least two) into the one that
// starts first: the others' sub-scene content is appended to its sub-scene,
// the main column grows by their real length (the closing stop frame is NOT
// a frame of the shot), their columns go and their now empty sub-scenes leave
// the cast — returned for the caller's undo, with `before` (may be null)
// receiving the destination's sub-scene backup.  The caller resequences.
// (Step 5: one Merge for the Board, the Animatic and Merge with Next.  The
// Board's version counted the stop frame: each merged shot came out one frame
// longer.)  Defined next to its helpers, in ztoryanimatic.cpp.
std::vector<TXshLevelP> mergeShotColumns(std::vector<int> cols,
                                         ZtoryBoardSnap *before);

// The next shot column after `col` (sound columns skipped), or -1.
int nextShotColumn(TXsheet *mainXsh, int col);

// Make sure every level the scene exposes (sub-scenes included, recursively)
// is in the scene cast.  The Board's Cut drops the cut shot's levels from the
// cast (the clip alone keeps them alive), and so does an undo/redo of a Delete;
// a level exposed in the cells but missing from the cast is NOT saved by Save
// All (it saves only the level set), so a drawing made in a pasted shot never
// reached disk until the scene was reopened.  A name freed meanwhile and taken
// by another level gets the returning level renamed, never two levels sharing
// a name.
void returnUsedLevelsToCast(ToonzScene *scene);

// Cell count of a column (r1 - r0 + 1), or 24 if empty/invalid.
int colDuration(TXsheet *xsh, int col);

// Place the cursor where an animator needs it right after entering a shot:
// FIRST column, mark-out frame.
// The mark-out is deliberate, and NOT the last actual drawing: it lands the
// cursor on the held cell at the end of the animatic slot, which is where you
// drag from to extend the drawings over the whole duration the animatic set.
// That is the move it is there to make quick (Franco, 2026-09-21).  Ztoryc always builds a shot's sub-scene with
// its content in the first columns, so the column index that identifies the
// shot in the MAIN xsheet means nothing inside it — entering shot 490 (the
// 49th) used to leave the cursor on column 49 of a sub-scene that only uses a
// handful (Franco, 2026-09-21).
// `outFrame` is passed in rather than read back from XsheetGUI::getPlayRange()
// on purpose: in animatic context that range is not the authority (see the
// several warnings in ztoryanimatic.cpp), and every caller has just computed
// the value itself.
// ⚠️ Two doors, two targets (Franco, 2026-09-25): the animatic and the Monitor
// pass the MARK OUT (you come from trimming, to fill the empty frames); the
// Board passes 0, the MARK IN (you come to draw the shot from the start).
void positionCursorInsideShot(int outFrame);

// The key under which the Animatic caches a shot's thumbnail: the sub-scene
// level's name AND identity. The name alone is not enough: a deleted or undone
// shot frees it, the next sub-scene created takes it, and the new shot showed
// the old one's picture (or the white of an undone empty shot).
QString shotThumbKey(const TXshLevel *level);

// The same key, for the shot whose sub-xsheet is \a sub, or an empty string if
// no column of the main xsheet exposes it. Used on the way back from a shot to
// drop only THAT shot's thumbnail: the others cannot have changed.
QString shotThumbKeyForXsheet(TXsheet *mainXsh, TXsheet *sub);

// The child-level sub-scene exposed in a main-xsheet column, or nullptr.
TXsheet *columnSubXsheet(TXsheet *mainXsh, int col);

// Aspect ratio (width/height) of the scene camera, read from the MAIN xsheet
// camera resolution.  Board previews, the PDF export and the Thumbnail room
// grid use this so a non-16:9 camera (e.g. square) is framed correctly instead
// of being letterboxed inside a fixed 16:9 box.  Falls back to 16:9.
double cameraAspect(ToonzScene *scene);

// Pixel resolution of the scene camera, read from the MAIN xsheet camera.
// Used by the Thumbnail room export to rasterize panels at the real shot
// framing.  Falls back to 1920x1080.
TDimension cameraRes(ToonzScene *scene);

// Per-xsheet variants: cameras are per-xsheet, so a thumbnail raster must be
// sized on the camera of the xsheet actually rendered (renderFrame FITS that
// camera inside the raster and letterboxes the rest with the bg color — a
// main/sub camera mismatch bakes gray bands into the thumbnail otherwise).
TDimension xsheetCameraRes(TXsheet *xsh);
double xsheetCameraAspect(TXsheet *xsh);

// Head-hold frame count (= T/2) baked into a sub-scene by a cross-dissolve on
// its INCOMING edge, read from the persisted "XD-in" SoundText note column
// (the single source of truth — it survives save/reload/undo, unlike the
// transient main-xsheet frameIds).  resequenceXsheet() offsets the shot's
// main-xsheet frameIds by this value so the dissolve head-hold copies are
// skipped in the animatic (they stay visible only when the shot is opened in
// SHOTEDITOR).  Returns 0 when the shot has no incoming cross-dissolve.
int xdInHeadOffset(TXsheet *subXsh);

// Tail-hold frame count (= T/2) baked into a sub-scene by a cross-dissolve on
// its OUTGOING edge, read from the persisted "XD-out" SoundText note column.
// Mirror of xdInHeadOffset() for the outgoing side.  Returns 0 when the shot has
// no outgoing cross-dissolve.
int xdOutTailCount(TXsheet *subXsh);

// Placement of one shot on the main xsheet after resequenceXsheet()'s layout
// pass: which column, where it starts, how many cells it spans and its
// sub-scene.  Collected during the placement loop and handed to
// applyCrossDissolves() so the dissolve pass never re-reads getRange() (which
// the exposed overlap cells would inflate).
struct ShotLayout {
  int col;
  int startFrame;
  int duration;
  TXsheet *subXsh;
};

// Real cross-dissolve rendering in the animatic viewer AND the MOV export.
// For every consecutive shot pair that carries a cross-dissolve
// (half = xdOutTailCount(A) == xdInHeadOffset(B) > 0) this exposes the overlap
// material on the main xsheet WITHOUT shifting any shot — colA's tail-extra is
// laid strictly after its boundary stop-frame, colB's head-extra strictly
// before its start — and inserts a keyframed native blendFx ("blendFx") that
// cross-dissolves colA (down) into colB (up) across the window centred on the
// cut.  The blend replaces the two column fxs as an xsheet terminal.  Must run
// at the END of resequenceXsheet(), after teardownCrossDissolves() cleared the
// previous pass.  Idempotent for a given layout.
void applyCrossDissolves(TXsheet *mainXsh, const std::vector<ShotLayout> &shots);

// True on-timeline span of a shot column, EXCLUDING the cross-dissolve overlap
// cells that applyCrossDissolves() exposes for rendering (head-extra before the
// shot's start, tail-extra after its boundary stop-frame).  Both the animatic
// track (block layout) and any duration consumer must use this instead of a raw
// getRange(), or the overlap inflates durations and hides the transition marker.
// Writes the true start row + cell count and returns false for empty/non-shot
// columns.
bool shotTrueSpan(TXsheet *mainXsh, int col, int &startOut, int &durationOut);

// Mark-out (0-based, inside the sub-scene) of the shot in main-xsheet column
// \p col: its TRUE length (shotTrueSpan) plus the XD-in / XD-out halves the
// animator works on. -1 when the column holds no shot.
// THE formula for every way into a shot — animatic, Monitor, Board and the
// xsheet's own Open Sub-xsheet. There were three, and they disagreed on a
// dissolve (review of ad3184c65, 2026-09-25).
int shotMarkOut(TXsheet *mainXsh, int col);

// Undo of applyCrossDissolves(): removes every "ZXD_" blendFx node (restoring
// its two column fxs as terminals) and strips the exposed overlap cells so
// getRange() reports each shot's TRUE duration again.  Must run at the START of
// resequenceXsheet(), before the layout loop measures durations.  A no-op when
// no dissolves are present, so it is always safe to call.
void teardownCrossDissolves(TXsheet *mainXsh);

// Is this sub-scene column one of the two dissolve notes (XD-in / XD-out)?
// They measure the dissolve by their length: nothing may hold, trim or copy
// them along with the drawings.
bool isDissolveNote(TXsheet *subXsh, int col);

// setCell / clearCells / insertCells do nothing on a locked column: unlock the
// columns of a sub-scene for an edit, then lock them again.
class ColumnsUnlocked {
  // Held, not just pointed at: an edit may remove a column (a dissolve note)
  // before they are locked again.
  std::vector<TXshColumnP> m_relock;

public:
  explicit ColumnsUnlocked(TXsheet *subXsh);
  ColumnsUnlocked(TXsheet *subXsh, const std::vector<int> &cols);
  ~ColumnsUnlocked();
  ColumnsUnlocked(const ColumnsUnlocked &) = delete;
  ColumnsUnlocked &operator=(const ColumnsUnlocked &) = delete;
};

// Every key of a sub-scene — columns, pegbars, cameras, and the opacity of the
// columns — as it was at construction; shiftBy() writes them |delta| rows
// later.  Built BEFORE the cells move: with «Keyframes Follow Exposure» on,
// insertCells/removeCells already move the keys of the columns, only those.
// Stage keys that would fall before row 0 are dropped.  shiftBy(0) puts back
// the stage keys as they were.
class SubSceneKeys {
  TXsheet *m_xsh;
  std::vector<std::pair<TStageObject *, TStageObject::KeyframeMap>> m_keys;

public:
  explicit SubSceneKeys(TXsheet *subXsh);
  void shiftBy(int delta);
};

// The head of an incoming dissolve: |rows| held copies of the first frame at
// the top of the sub-scene (rows > 0), or taken away again (rows < 0), with
// the keys and the texts' rows following the drawings.  In a dissolve made by
// a version that left the keys behind they stay where they are:
// |moveKeys| says which one it is (see headMovedKeys).
void shiftSubSceneHead(TXsheet *subXsh, int rows, bool moveKeys);
// Whether the XD-in note says the keys were moved with the drawings.  True
// when there is no incoming dissolve yet.
bool headMovedKeys(TXsheet *subXsh);
// Written in the XD-in note of a dissolve whose keys moved with the drawings.
extern const char *const kKeysMovedNote;

}  // namespace ZtoryShotOps
