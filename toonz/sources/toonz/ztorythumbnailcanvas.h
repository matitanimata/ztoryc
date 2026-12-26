#pragma once

// ZtoryThumbnailCanvas — custom raster sketch surface driven by the real Tahoma
// MyPaint brush engine, laid out as a grid of thumbnail panels.
//
// Why this exists: the SceneViewer draws one frame at a time and can't host many
// independently drawable cells at once. To let the user sketch freely across a
// grid of panels we use our own QWidget canvas backed by ONE contiguous
// TRaster32P, and drive MyPaintToonzBrush directly on it — decoupled from
// SceneViewer / TTool. Genuine .myb MyPaint brushes are used, so quality and
// pressure match the app.
//
// Contiguous surface (not per-box rasters) so a stroke can cross panel borders:
// the user can draw a horizontal/vertical panorama spanning several panels as
// one ad-hoc canvas. Panel borders are a thin overlay only. Export-to-board then
// just crops each panel's rectangle out of the big raster (trivial in raster).
//
// The palette is a set of presets (a .myb brush + colour + opacity). Erasers are
// modelled as white paint (the page is opaque white paper): normal eraser =
// opaque white, kneaded = low-opacity white that lightens gradually.

#include "traster.h"
#include "tcolorstyles.h"  // TColorStyleP — the brush style is ref-counted
#include "tpixel.h"

#include <QInputDevice>
#include <QWidget>
#include <QElapsedTimer>
#include <QImage>
#include <QPoint>
#include <QPointF>
#include <QRect>
#include <QSize>
#include <QString>
#include <QTransform>
#include <QVector>

#include <map>
#include <utility>
#include <vector>

class QTouchEvent;
class QGestureEvent;
class QTimer;
class QScrollBar;
class QThreadPool;
class TFilePath;
struct ThumbBand;  // one band of the canvas on its way to disk (.cpp)

#include "mypainttoonzbrush.h"  // RasterController, MyPaintToonzBrush

class TMyPaintBrushStyle;

class ZtoryThumbnailCanvas final : public QWidget, public RasterController {
  Q_OBJECT

public:
  // A palette brush: a .myb file (library-relative, e.g. "classic/pencil.myb"),
  // an opacity multiplier and whether it erases (paints white). Colour is held
  // separately on the canvas so the same brush can draw in any colour.
  // One entry of the brush palette.  Size and opacity live HERE, per brush,
  // not as one global setting: switching from a fine pencil to a broad eraser
  // and back used to hand the pencil the eraser's size, which is the opposite
  // of how every drawing app behaves and a daily annoyance when sketching.
  struct Preset {
    QString brushFile;
    double opacity = 1.0;
    bool eraser    = false;
    // Log-size modifier, same units as setSizeModifier(): 0 = the brush's own
    // default, the UI slider spans [-2 .. +4].
    double sizeMod = 0.0;
    // One of the five that ship with the room.  Replaceable — swap the tip for
    // whatever you prefer — but not removable: they are the fixed slots a
    // storyboard artist reaches for without looking, and an empty strip or a
    // shifting one is worse than a brush you never use.
    bool builtIn = false;
  };

  explicit ZtoryThumbnailCanvas(QWidget *parent = nullptr);
  ~ZtoryThumbnailCanvas() override;

  // The active brush IS a palette style.  Size, opacity and "this one erases"
  // are all MyPaint base settings, so the style carries the whole definition —
  // nothing is applied on top of it here any more, and a .tpl round-trips a
  // brush exactly as the artist tuned it.  The palette owns the style; this is
  // a borrowed pointer.
  void setBrushStyle(TMyPaintBrushStyle *style);
  TMyPaintBrushStyle *brushStyle() const { return m_style; }
  // Live brush radius in canvas pixels — the toolbar shows it as a diameter, so
  // the number next to the slider means something to whoever is drawing.
  double brushRadiusWorld() const;
  void setColor(const TPixel32 &color);     // ink colour (ignored by erasers)
  void setSizeModifier(double logMod);      // brush size (log2 units)
  void addRow();                            // grow the grid by one row

  // Paper-import blit (task 63): drop each imported cell (an upright, top-down
  // QImage) into its grid box, as ONE undoable edit, growing the grid to at
  // least minRows first so a following printed page has empty rows to land in.
  struct ImportedBlit {
    int row = 0;
    int col = 0;
    QImage image;
  };
  void applyImportedCells(const std::vector<ImportedBlit> &cells, int minRows);
  // Last grid row holding any ink, or -1 when the canvas is blank. Paper import
  // appends after it, so scanning order — not the sheet's printed page number —
  // decides where a sheet lands (blank sheets are meant to be photocopied, so
  // every copy carries the same page code).
  int lastNonEmptyRow() const;
  // Scroll (and zoom out if needed) so `row` is on screen. Imported sheets land
  // BELOW whatever is already drawn, which on a tall grid is off-screen — with
  // no view change the import looks like it did nothing.
  void revealRow(int row);
  // The whole contiguous surface as a top-down QImage (world orientation).
  // Used to print the drawn thumbnails; panoramas stay seamless because the
  // printed grid is contiguous too.
  QImage canvasImage() const;

  // --- Panel selection (for export-to-board) -------------------------------
  // In Select mode a left click toggles a panel's membership in the ordered
  // selection (click order == export order); drawing is suspended.
  void setSelectMode(bool on);
  bool isSelectMode() const { return m_selectMode; }
  void clearSelection();

  // --- Transform tool (raster selection: move / copy / scale / rotate) ------
  // A marquee lifts a rectangular region into a floating buffer that can be
  // dragged, scaled (corner handles) and rotated (top handle), then committed
  // back into the canvas. Free across the whole contiguous surface.
  void setTransformMode(bool on);
  bool isTransformMode() const { return m_xformMode; }
  void setLassoMode(bool on) { m_lassoMode = on; }  // freehand vs rectangular
  void commitFloat();   // bake the floating selection into the canvas
  void cancelFloat();   // drop it (restoring the lifted pixels if it was a move)
  void deleteFloat();   // drop it and leave the source cleared
  void copyFloat();     // current selection → internal clipboard
  void pasteFloat();    // clipboard → a new floating selection
  bool hasFloat() const { return !m_floatImg.isNull(); }
  // Region top-left linear indices (row * cols + col) in selection order. A
  // region is a rectangular block of boxes merged into one logical panel (or a
  // single box if unmerged); see m_merges.
  QVector<int> selection() const { return m_selection; }
  int gridCols() const { return m_cols; }
  int gridRows() const { return m_rows; }
  // Span (in boxes, w×h) of the region whose top-left box is `index`.
  QSize panelSpan(int index) const;
  // Merge the current rectangular selection into one panorama panel, or split
  // the selected merge(s) back into boxes. No-op if the selection is neither.
  void toggleMergeSelection();
  // True if the panel's raster region has no ink (all white) — empty panels are
  // not selectable and are skipped by export-to-board.
  bool isPanelEmpty(int index) const;
  // Crop a panel's region out of the contiguous surface and resample it to
  // outRes (the scene camera resolution). Returned raster is independent of
  // m_ras. Null if the index is out of range.
  // `onWhite` false keeps the surface's alpha, so an exported panel can sit
  // over a background instead of being an opaque sheet.  True flattens it onto
  // white, which is what a storyboard panel has always been.
  TRaster32P panelRaster(int index, const TDimension &outRes,
                         bool onWhite = true) const;

signals:
  // Emitted whenever the ordered selection changes (count = panels selected).
  void selectionChanged(int count);

private slots:
  // Live reaction to a scene/camera change: if the camera aspect changed (e.g.
  // edited in Camera Settings while this room is open) re-derive the panel box
  // height and rescale the contiguous raster so existing drawings stay aligned
  // with their panels.
  void onSceneChanged();
  // Load this scene's saved canvas from disk (on scene switch / panel open);
  // clears the canvas if the scene has none.  Save is debounced after edits.
  void persistLoad();
  void persistSave();
  // The worker finished writing: release the slot and honour any edit that
  // arrived while it was busy.
  void onPersistSaveFinished();

  // ── «Chiudi senza salvare» (strada 2, decisa da Franco il 2026-09-23) ──
  // The autosave writes into a WORKING COPY beside the official files; only a
  // scene save makes it official, and a scene left without saving throws it
  // away. So the thumbnails obey "Don't save" like the rest of the scene, and
  // still survive a crash: a working copy found on open is offered back.
  void onSceneSaved();        // ZtoryModel::sceneSaved: working -> official
  void discardWorkingCopy();  // sceneSwitching / aboutToQuit: the user said no

public:

  // Resolve a library-relative brush path ("classic/pencil.myb") to an absolute
  // path; "" if not found. Used by the palette to locate brush preview icons.
  static QString resolveBrushFile(const QString &relPath);

protected:
  void paintEvent(QPaintEvent *) override;
  void tabletEvent(QTabletEvent *) override;
  void mousePressEvent(QMouseEvent *) override;
  void mouseMoveEvent(QMouseEvent *) override;
  void mouseReleaseEvent(QMouseEvent *) override;
  void wheelEvent(QWheelEvent *) override;
  void resizeEvent(QResizeEvent *) override;
  void enterEvent(QEnterEvent *) override;
  void showEvent(QShowEvent *e) override;
  void leaveEvent(QEvent *) override;
  void keyPressEvent(QKeyEvent *) override;
  // App-wide filter: the transform shortcuts (Del/Esc/Enter/Cmd-C/V) must work
  // even when keyboard focus sits on a toolbar button, not the canvas.
  bool eventFilter(QObject *obj, QEvent *ev) override;

  // Tocco e gesti. Senza questi, su uno schermo touch (Surface, iPad in
  // remoto, portatili Windows) un dito diventa un click SINTETIZZATO e il
  // canvas ci disegna sopra: chi prova a spostare la tela si ritrova una riga
  // col pennello attivo. Segnalato da un utente Surface il 2026-09-18.
  // La logica rispecchia quella gia' collaudata di SceneViewer
  // (sceneviewerevents.cpp): un dito sullo schermo touch, due sul trackpad.
  bool event(QEvent *e) override;
  void touchEvent(QTouchEvent *e, int type);
  void gestureEvent(QGestureEvent *e);

  bool m_gestureActive = false;   // un gesto e' in corso: il mouse si ignora
  bool m_touchActive   = false;
  bool m_touchPanning  = false;
  QInputDevice::DeviceType m_touchDevice = QInputDevice::DeviceType::TouchScreen;
  QPointF m_firstPanPoint;
  bool   m_zooming     = false;
  double m_scaleFactor = 0.0;
  // Rotation dead zone, same shape as SceneViewer: a pinch is never perfectly
  // steady, so without it every zoom would wobble the sheet a degree or two.
  bool   m_rotating      = false;
  double m_rotationDelta = 0.0;
  // Quante dita ha visto QUESTO tocco (il massimo raggiunto). Serve alle
  // gesture di undo/redo: 2 dita = annulla, 3 = ripeti, secondo le preferenze.
  // Il valore 100 e' il modo di SceneViewer per dire «questo tocco ha gia'
  // fatto qualcosa (spostamento, zoom), quindi NON contarlo come tocco».
  int m_touchPoints = 0;
  QPointF m_undoPoint;       // riferimento per il trascinamento a tre dita
  QElapsedTimer m_touchClock;

private:
  // Brush
  void ensureStyle();                                  // (re)load m_style
  void beginStroke(const QPointF &widgetPos, double pressure);
  void strokeTo(const QPointF &widgetPos, double pressure);
  void endStroke();

  // Layout / view transform (world == raster px, widget == on-screen px).
  // Every conversion goes through ONE QTransform: with rotation a world
  // rectangle is no longer an upright screen rectangle, so anything that
  // builds a screen rect from a world size + m_zoom is wrong by construction.
  // Draw in WORLD coordinates with viewTransform() set on the painter instead.
  QTransform viewTransform() const;     // world -> widget
  QTransform viewTransformInv() const;  // widget -> world
  QPointF worldToWidget(const QPointF &w) const;
  QPointF widgetToWorld(const QPointF &p) const;
  double gridW() const { return m_cols * m_boxW; }
  double gridH() const { return m_rows * m_boxH; }
  TPointD widgetToRaster(const QPointF &widgetPos) const;
  void zoomAt(const QPointF &widgetAnchor, double factor);
  // Rotation of the VIEW: the whole sheet turns, grid and panel badges with
  // it, the way you turn paper on the table while drawing (Franco, 2026-09-18).
  void rotateAt(const QPointF &widgetAnchor, double degrees);
  void resetRotation();               // without this, straightening by hand is
                                      // a torture - which is why every drawing
                                      // program has the command
  // The page's on-screen box WITHOUT the pan: rotation makes the visible box
  // bigger than gridW*zoom x gridH*zoom and shifts its corner away from the
  // pan, and the scrollbars have to follow the box, not the pan.  At rot == 0
  // it is exactly QRectF(0, 0, gridW()*zoom, gridH()*zoom).
  QRectF pageBoxNoPan() const;
  void updateScrollBars();          // sync the side bars to pan/zoom/grid
  void updateToolCursor();          // brush(blank)/select/transform per mode

  // Persistence: per-scene folder + the contiguous-raster PNG inside it.
  TFilePath persistDir() const;
  QString sceneKey() const;       // identity of the currently loaded scene
  // Storage is BANDED: the canvas goes to disk as horizontal bands of
  // kRowsPerBand grid rows, and a save re-encodes only the bands that changed.
  // A single image does not scale — at feature length (1080 rows) it is a 2.1 GB
  // raster, ~11 s of PNG per save and a 208 ms copy on the UI thread — while a
  // band is ~10 MB and ~52 ms whatever the storyboard's length.
  static const int kRowsPerBand = 5;
  int bandCount() const;
  // Conservative by design: this marks the WHOLE canvas dirty.  There are a
  // dozen paths that write to the raster (rows, imported cells, float paste and
  // lift, merges, camera reflow, undo restore, load) and a forgotten one would
  // mean a change that is never written — no crash, no message, noticed the day
  // after.  Costing performance is recoverable, losing drawings is not: only the
  // brush stroke, whose touched area is known exactly, takes the cheap path.
  void schedulePersistSave();     // (re)arm the debounced autosave — whole canvas
  void schedulePersistSave(const QRect &rasterRect);  // only the bands touched
  void markAllBandsDirty();
  void markBandsDirty(const QRect &rasterRect);
  void schedulePersistSaveTimer();  // arm the debounce, leaving the flags alone
  void loadMerges(const QString &dirStr);
  // Working copy (see onSceneSaved). The folder is derived from the official
  // one REMEMBERED at load, never from the scene: choosing "Discard Changes"
  // clears the scene before it is switched, so by then it cannot say where
  // its thumbnails were.
  QString workDirStr() const;
  // Pages marked dirty, copied out for writing; clears the marks.
  int collectDirtyBands(QVector<ThumbBand> &bands);
  void writeDirtyBandsNow();  // synchronous, into the working copy
  // Lay the working copy over what was just loaded from the official files.
  bool overlayWorkingCopy();
  // A working copy this session did not write: a crash left it. Ask.
  void askAboutRecoveredWork(const QString &workDir);
  void bandRasterRange(int b, int ly, int &y0, int &y1) const;

  // ── Raster per pagina, passo 1: il magazzino ─────────────────────────────
  // Una PAGINA e' esattamente una banda: kRowsPerBand righe di griglia, cioe'
  // il foglio fisico che si disegna e si importa.  E' gia' la forma con cui il
  // canvas vive sul disco (_ztorythumbs_bandNNN.png), quindi qui non si
  // inventa niente: si fa combaciare la memoria con quella struttura.
  //
  // Queste due funzioni sono la GIUNTURA su cui si innestera' la finestra di
  // lavoro (pagine separate in memoria, le ~3 su cui si sta lavorando tenute
  // contigue cosi' pennello, lazo e undo continuano a lavorare come oggi).
  // Finche' la finestra copre tutto il canvas il giro e' l'IDENTITA', ed e'
  // quella proprieta' che rende sicuro introdurle adesso e stringerla dopo.
  std::vector<TRaster32P> pagesFromCanvas(const TRaster32P &canvas) const;
  TRaster32P canvasFromPages(const std::vector<TRaster32P> &pages, int lx,
                             int ly) const;
  // Vero se il giro pagine→tela riproduce `canvas` pixel per pixel.  Usata per
  // dimostrare l'identita' invece di affermarla: un difetto qui non fa
  // rumore, mangia un pezzo di storyboard al salvataggio successivo.
  bool pagingRoundTripIsIdentity(const TRaster32P &canvas) const;

  // ── Passo 2a: le pagine diventano il MAGAZZINO ──────────────────────────
  // m_pages e' dove il canvas vive; m_ras e' la FINESTRA contigua su cui si
  // disegna. Per ora la finestra copre tutte le pagine, quindi il
  // comportamento e' identico a prima — e' quello che rende sicuro spostare
  // qui il percorso di caricamento e salvataggio prima di stringerla.
  //
  // Quando la finestra sara' stretta, pennello, lazo e undo continueranno a
  // lavorare su m_ras senza sapere niente delle pagine: e' il motivo per cui
  // la forma giusta era la finestra e non le tessere.
  void flushWindowToPages();   // finestra -> pagine (confronta, marca da se')
  void rebuildWindowFromPages();  // pagine -> finestra
  void syncPageCount();        // tiene m_pages allineato a bandCount()

  // ── Passo 3: la finestra si STRINGE ─────────────────────────────────────
  // Due sistemi di coordinate raster, entrambi dal basso: la TELA (tutto il
  // foglio, alta canvasLy()) e la FINESTRA (m_ras). Differiscono di winY0():
  //     riga della tela = riga della finestra + winY0()
  // Con la finestra piena winY0() e' 0 e tutto torna com'era.
  // m_windowPages: quante pagine tiene la finestra; 0 = tutte.
  // 3 dal passo 3b (2026-09-24): la pagina su cui si lavora e le due vicine,
  // ~30 MB qualunque sia la lunghezza dello storyboard (617 MB a finestra
  // piena all'obiettivo di produzione). Deciso DOPO che l'autocollaudo ha
  // dato tele identiche byte per byte a finestra piena e a 1/2/3/5 pagine.
  // Una variabile e non una costante perche' l'autocollaudo
  // (runPagingSelfTest) fa girare le stesse operazioni nei due modi.
  int m_windowPages = 3;
  // ZTORYC_THUMBS_SELFTEST=1: stessa sequenza di operazioni vere a finestra
  // piena e a finestra stretta, tele confrontate byte per byte, esito in
  // ~/Desktop/ztory_paging_selftest.log. Lo stato della tela torna com'era e
  // i salvataggi sono bloccati mentre gira.
  void runPagingSelfTest();
  bool m_selfTesting = false;
  int  m_windowMoves = 0;  // quante volte la finestra si e' spostata (per l'autocollaudo)
  int  canvasLy() const;            // altezza raster della tela intera
  int  winFirst() const;            // prima pagina coperta dalla finestra
  int  winCount() const;            // quante pagine copre
  int  winY0() const;               // riga di tela del fondo della finestra
  int  bandOfCanvasRow(int y) const;  // pagina che contiene quella riga
  // La finestra copre le pagine [b0, b1]? Se no, si sposta: riversa, cambia
  // intervallo, ricostruisce. Mai durante una pennellata: il pennello tiene
  // il raster (m_ras) per puntatore.
  void ensureWindowCovers(int b0, int b1);
  void ensureWindowCoversRows(int canvasY0, int canvasY1);
  void moveWindow(int first, int count);
  // Una copia dei pixel della TELA in [x0,x1] x [y0,y1] (righe di tela),
  // presa dalla finestra dove la finestra c'e' e dalle pagine altrove.
  // Per chi LEGGE zone qualsiasi (pannello vuoto?, esportazione, stampa)
  // senza dover spostare la finestra.
  TRaster32P readCanvas(int x0, int y0, int x1, int y1) const;
  // Cambia il numero di righe lavorando sulle PAGINE: cambia solo l'ultima
  // pagina e quelle aggiunte o tolte, invece di ricopiare tutta la tela.
  void resizeRowsPagewise(int newRows);

  // Linear panel index (row*cols+col) at a world point, or -1 if outside grid.
  int panelAtWorld(const QPointF &world) const;
  // World-space rectangle (top-left origin, y down) of a region (top-left index).
  QRectF panelWorldRect(int index) const;

  // Merge support. A region is a w×h block of boxes; m_merges holds the >1-box
  // ones, in BOX coords QRect(col, row, wspan, hspan). Boxes never overlap two
  // merges. A region is named by its top-left box's linear index.
  int mergeIndexAt(int col, int row) const;     // merge covering box, or -1
  int regionIndexOf(int boxIndex) const;        // → region's top-left index
  QRect regionBoxRect(int topLeftIndex) const;  // region rect in box coords

  // Reflow a raster laid out at oldBoxH into the current grid (m_cols/m_rows at
  // m_boxH). Works per region (merged pans stay whole), scales each region
  // uniformly (never deformed) and re-centres it. Used both on a live camera
  // change and when loading a scene whose canvas was saved at another aspect.
  TRaster32P reanchorRaster(const TRaster32P &oldRas, double oldBoxH,
                            double newBoxH) const;

  // --- Transform tool internals --------------------------------------------
  void liftFloat(const QRectF &worldRect, bool copy);  // marquee → floating buf
  void liftFloatLasso(const QVector<QPointF> &worldPath, bool copy);
  bool wantsTransformKey(QKeyEvent *e) const;  // would consume, no side effects
  bool handleTransformKey(QKeyEvent *e);  // → true if the key was consumed

  // --- Undo / redo ----------------------------------------------------------
  // A snapshot is either a full-canvas copy (structural edits: resize, paste,
  // transform…) or, for brush strokes, just the tiles the stroke touched.
  // Cloning the whole surface per stroke cost ~31 MB on a 4x15 grid — the hitch
  // at stroke start, and up to 500 MB of history.
  struct Patch {
    TPoint pos;       // top-left of the tile in raster coords
    TRaster32P before;
  };
  struct Snapshot {
    // Three shapes, cheapest first:
    //   geometryOnly  — only the row count changed.  Adding a row does not
    //                   destroy a pixel (it appends a blank band at the world
    //                   bottom), so undoing it needs no image at all: the old
    //                   code cloned the WHOLE canvas for it, which is what made
    //                   the app slow down the moment rows were added.
    //   patches       — a stroke: the 256x256 tiles it touched.
    //   ras           — everything else (paste, transform, reflow): full copy.
    bool geometryOnly = false;
    TRaster32P ras;   // null when this is a stroke (patches) snapshot
    // ── Fotografia a PAGINE (sostituisce la clonazione dell'intera tela) ──
    // Tiene i RIFERIMENTI alle pagine, non copie: flushWindowToPages() crea un
    // raster NUOVO per ogni pagina sporca, quindi una fotografia che tiene i
    // puntatori vecchi resta valida da sola. Copia-su-scrittura gratis.
    // Costo di una fotografia: le pagine TOCCATE, non tutta la tela.
    std::vector<TRaster32P> pages;
    std::vector<Patch> patches;
    int cols, rows;
    QVector<QRect> merges;
    double boxAspect;  // camera aspect the raster was laid out at — restored
                       // together with it so undoing across a camera-format
                       // change never squishes the drawings into a stale grid
    // Floating Transform selection captured with this snapshot (null image = no
    // float). Lets undo restore a deleted or replaced float — not just the
    // raster — so Cmd+Z after Del re-floats the lifted/pasted drawing.
    QImage floatImg;
    QPointF floatCenter;
    double floatScale = 1.0;
    double floatAngle = 0.0;
    bool floatWasMove = false;
    QRect floatSrcRect;
  };
  void pushUndo();   // snapshot current state before a mutating edit
  void undo();
  void redo();
  // Annulla/ripeti come li intende QUESTA room: la pila del canvas se c'e',
  // altrimenti il comando globale. Stessa politica di handleUndoKey(), cosi'
  // la gesture e la tastiera fanno la stessa cosa — che e' l'unico modo per
  // cui l'utente non debba sapere quale delle due sta usando.
  void gestureUndo();
  void gestureRedo();
  void restoreSnapshot(const Snapshot &s);
  // Apply a geometryOnly snapshot: resize the surface to its row count, keeping
  // the drawings at the same world Y (grow and shrink both happen at the world
  // bottom, exactly as addRow() does it).
  void restoreGeometry(const Snapshot &s);
  Snapshot makeMetaSnapshot() const;      // grid metadata, no pixels
  void applyPatches(const std::vector<Patch> &patches);
  std::vector<Patch> capturePatchesAt(const std::vector<Patch> &like) const;
  void trimHistory();

  // Stroke tile recording (copy-on-write, driven by askWrite()).
  bool askRead(const TRect &rect) override;
  bool askWrite(const TRect &rect) override;
  void beginStrokeRecording();
  void endStrokeRecording();
  bool m_recordingStroke = false;
  std::map<std::pair<int, int>, TRaster32P> m_strokeTiles;  // tile key → before
  bool handleUndoKey(QKeyEvent *e);
  // Il menu Edit legge la pila dell'APPLICAZIONE, la tela ha la sua: da qui
  // le voci Annulla/Ripeti grigie mentre ⌘Z funzionava. Queste due accendono
  // le voci e le fanno agire sulla tela quando e' lei ad avere la storia —
  // ma solo se la pila dell'applicazione e' VUOTA, o un clic ne annullerebbe
  // due (la nostra e la sua).
public:
  void syncAppUndoActions();
  // Chiamata dal router del comando: se la Thumbs room ha qualcosa da
  // annullare/ripetere lo fa e risponde true, altrimenti lascia fare
  // all'applicazione. Le due pile restano separate — sono due programmi
  // adiacenti (Franco, 2026-09-23) — e il comando e' uno solo che smista.
  bool routeUndoHere(bool redoDirection);
  bool isThumbsContextActive() const;

private:  // Cmd/Ctrl+Z, Cmd/Ctrl+Shift+Z
  QTransform floatLocalToWorld() const;   // base-image px → world coords
  QPointF floatHandleWorld(int h) const;  // h: 0..3 corners, 4 = rotate handle
  int floatHandleAt(const QPointF &widgetPos) const;  // hit-test → handle, or -1
  void paintFloat(QPainter &p);

  // Grid (one contiguous raster; boxes are logical rectangles)
  static constexpr int kDefaultCols = 4;  // a fresh canvas starts 4×4 so the
  static constexpr int kDefaultRows = 4;  // grid is square-ish vs the camera box

  TRaster32P m_ras;
  int m_cols    = kDefaultCols;
  int m_rows    = kDefaultRows;
  double m_boxW        = 480.0;  // world units == raster px (16:9 panel)
  double m_boxH        = 270.0;
  double m_boxAspect   = 16.0 / 9.0;  // last applied camera aspect (boxW/boxH)

  // View
  double m_zoom  = 1.0;
  double m_rot   = 0.0;  // degrees, clockwise on screen
  QPointF m_pan  = QPointF(28.0, 28.0);
  bool m_panning = false;
  // Rotazione col MOUSE: ⌥ + trascinamento col tasto centrale, cioe' il
  // fratello della manina (il centrale da solo sposta). Serve perche' senza
  // touch la rotazione si potrebbe usare solo a scatti di 15° da tastiera, e
  // in Tahoma la rotazione col mouse e' uno STRUMENTO (T_Rotate) che qui non
  // arriva: la Thumbs room ha un suo sistema di strumenti.
  bool   m_mouseRotating = false;
  double m_mouseRotAngle = 0.0;  // angolo dell'ultimo punto, attorno al centro
  QPoint m_lastPanPos;
  QScrollBar *m_hbar = nullptr;     // side scrollbars (shown only when needed)
  QScrollBar *m_vbar = nullptr;
  bool m_syncingBars = false;       // guard against scrollbar↔pan feedback
  QPointF m_cursorWidget;           // last mouse pos (brush cursor)
  bool m_cursorOnCanvas = false;
  double m_brushBaseRadiusLog = 2.0;  // cached RADIUS_LOGARITHMIC of the brush

  // Active tool
  // OWNING reference, not a borrowed pointer.  The style belongs to the brush
  // palette, and the Style Editor REPLACES the style when it applies a change
  // (setOldStyleToStyle + notifyColorStyleChanged): a raw pointer here became
  // dangling the moment a parameter was edited, and the very next repaint read
  // the radius out of freed memory — SIGSEGV in paintEvent, which is exactly
  // what happened on 2026-09-16 (Crash-20260916-010115.log).  Holding a
  // reference keeps the old object alive until setBrushStyle() is handed the
  // new one by onBrushStyleEdited().
  TColorStyleP m_styleRef;
  TMyPaintBrushStyle *m_style = nullptr;  // m_styleRef, already downcast
  QString m_styleFile;                     // file currently loaded in m_style
  QString m_brushFile = "classic/pencil.myb";
  TPixel32 m_color    = TPixel32(0, 0, 0, 255);
  double m_opacity    = 1.0;
  bool m_eraser       = false;
  double m_sizeMod    = 0.0;

  // Stroke state
  MyPaintToonzBrush *m_brush = nullptr;
  // Which bands still have to reach the disk.  Sized lazily from bandCount().
  std::vector<bool> m_bandDirty;
  // Il magazzino: una pagina per banda. Vuoto finche' persistLoad non lo
  // riempie; da li' in poi e' la sorgente di verita' del canvas su disco.
  std::vector<TRaster32P> m_pages;
  // Quali pagine copre la finestra. Oggi le copre TUTTE (m_winFirstPage = 0,
  // m_winPageCount = bandCount()), e finche' e' cosi' il comportamento e'
  // identico a prima. Sono i due numeri che stringendo la finestra diventano
  // veri, ed esistono gia' adesso perche' il disegno a schermo e il
  // riversamento possano essere scritti nella forma definitiva mentre sono
  // ancora verificabili contro il caso pieno.
  int m_winFirstPage = 0;
  int m_winPageCount = 0;   // 0 = la finestra copre tutto
  // Union of every dab of the stroke in progress, in raster coordinates: the
  // one case where we know exactly what changed.  m_strokeDirty cannot serve —
  // it is cleared at every repaint, so it only ever holds the last few dabs.
  QRect m_strokeBounds;
  bool m_stroking            = false;
  QElapsedTimer m_timer;

  // Selection state
  bool m_selectMode = false;
  QVector<int> m_selection;  // region top-left indices, in click (export) order
  QVector<QRect> m_merges;   // merged regions in box coords (col,row,wspan,hspan)

  // Transform tool state
  bool m_xformMode = false;
  bool m_lassoMode = false;             // freehand selection instead of a rect
  bool m_marqueeing = false;            // dragging the rubber-band rectangle
  QPointF m_marqueeStart, m_marqueeCur; // world coords during the marquee
  QVector<QPointF> m_lassoPath;         // world points of the freehand path
  QImage m_clip;                        // internal copy/paste buffer
  QImage m_floatImg;                    // lifted pixels (world orientation)
  QPointF m_floatCenter;                // world center of the floating buffer
  double m_floatScale = 1.0;            // uniform scale about the center
  double m_floatAngle = 0.0;            // rotation (radians) about the center
  QRect m_floatSrcRect;                 // original lifted world rect (for cancel)
  bool m_floatWasMove = false;          // source was cleared (vs. copy)
  int m_floatDrag = -1;                 // active handle: -1 none, 0..3 scale, 4 rot, 5 move
  QPointF m_dragStartWorld;             // mouse-down world pos
  double m_dragStartScale = 1.0, m_dragStartAngle = 0.0;
  QPointF m_dragStartCenter;

  // What the brush has touched since the last repaint, in RASTER coordinates
  // (bottom-up).  strokeTo() used to call update() with no rectangle, so every
  // tablet event — a hundred-odd per second — repainted the whole widget; this
  // narrows it to the dab.  Filled by askWrite(), which the brush already calls
  // before writing, so the information costs nothing to collect.
  QRect m_strokeDirty;

  // Raster rect -> widget rect, for the partial repaint above.
  QRect rasterRectToWidget(const QRect &r) const;
  // Where the painted brush circle sits, so a partial repaint can carry it.
  QRect cursorRect(const QPointF &widgetPos) const;
  QPointF m_cursorPrev;  // circle position at the previous stroke sample

  // Persistence
  QTimer *m_saveTimer = nullptr;  // debounced autosave after edits
  QString m_persistKey;           // scene identity currently loaded from disk
  QString m_officialDir;          // the thumbs folder the canvas belongs to
  bool m_revealPending = false;   // mostra il foglio dall'alto al prossimo show
  // The autosave re-encodes the WHOLE canvas, and that cost grows with every
  // page: measured 71 ms at 4x4 but 270 ms at 4x26 (1920x7020) and 515 ms at
  // 4x52 — on an M4, so more on a slower machine.  On the UI thread it lands as
  // a freeze exactly where the user pauses and puts the pen back down, which is
  // the reported "the more thumbs you draw the more the stroke lags".  So the
  // encode and the write happen on a worker; the UI thread only takes a
  // detached copy of the surface (a memcpy, ~10 ms at this size).
  QThreadPool *m_savePool = nullptr;  // exactly one worker, so saves serialise
  bool m_saveRunning = false;         // a worker is encoding right now
  bool m_saveQueued  = false;         // an edit arrived while it was running

  // Undo / redo
  std::vector<Snapshot> m_undo, m_redo;
};
