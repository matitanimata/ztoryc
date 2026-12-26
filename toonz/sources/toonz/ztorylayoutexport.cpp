// Ztoryc: Export Layout (Franco, 2026-10-25, generalised 2026-10-27).
//
// One folder per shot, <chosen folder>/layout/<shot>/, for whoever works the
// shot after the storyboard — an animator, compositing, a generator:
//   panels/<shot>_pNN_fFFFF_dDD.png   every panel's first frame as the camera
//                                     sees it, named with start and duration
//   NN_<column>/NN_<column>.FFFF.png  every drawing of every column whose
//                                     preview is on, alone and with alpha,
//                                     named with the shot frame it starts at
//   <shot>.fcpxml                     the columns as tracks, to rebuild the
//                                     shot's compositing in an editor
//   <shot>.psd                        the panels flattened, or the columns as
//                                     layers (a group for a column with more
//                                     drawings), with the camera fields
//   <shot>_panels.csv, manifest.json  timing, texts, layers, casting
//   refs/<type>/                      the files of the shot's breakdown
//   <shot>_audio.wav, <shot>_animatic.mp4
// A column whose preview is off is not rendered: that is how a reference
// (frames of another film, say) stays out of the package.
// The format is decided by its use (filorosso's 08_ai/doc/export_ai_feedback.md).

#include "storyboardpanel.h"
#include "ztoryautomatte.h"
#include "ztorymodel.h"
#include "ztoryshotops.h"
#include "ztorypsdwriter.h"

extern bool ztoryOutputRenderStarted();  // rendercommand.cpp

// Tnz6 includes
#include "tapp.h"
#include "menubarcommandids.h"

// TnzQt includes
#include "toonzqt/menubarcommand.h"
#include "toonzqt/dvdialog.h"

// TnzLib includes
#include "toonz/toonzscene.h"
#include "toonz/childstack.h"
#include "toonz/tcamera.h"
#include "toonz/stage.h"
#include "toonz/sceneproperties.h"
#include "toonz/tstageobject.h"
#include "toonz/txsheet.h"
#include "toonz/txshcell.h"
#include "toonz/txshchildlevel.h"
#include "toonz/txshlevel.h"
#include "toonz/txshsoundcolumn.h"
#include "toonz/tscenehandle.h"
#include "toonz/preferences.h"
#include "toonz/dpiscale.h"
#include "toonz/txshsimplelevel.h"
#include "toonz/tstageobjecttree.h"
#include "toonzqt/gutil.h"
#include "ext/plasticskeletondeformation.h"
#include "tfx.h"
#include "trasterimage.h"
#include "tvectorimage.h"
#include "tvectorrenderdata.h"
#include "tofflinegl.h"
#include "ttoonzimage.h"
#include "trop.h"
#include "toutputproperties.h"

// TnzCore includes
#include "tproperty.h"
#include "tsound_io.h"
#include "tsystem.h"

// Qt includes
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCryptographicHash>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QProgressDialog>
#include <QPushButton>
#include <QSettings>
#include <QTextStream>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

#include <cmath>

namespace {

// One progress bar for the whole export, instead of a flipbook per render.
QProgressDialog *s_progress = nullptr;

QString csvField(QString s) {
  s.replace('"', "\"\"");
  return '"' + s.replace('\n', ' ') + '"';
}

QString safeName(QString s) {
  s = s.simplified();
  for (QChar &c : s)
    if (!c.isLetterOrNumber() && c != '_' && c != '-') c = '_';
  return s.isEmpty() ? QString("col") : s;
}

double round2(double v) { return qRound(v * 100.0) / 100.0; }

// A camera move as Ztoryc shows it and in words (filorosso, 2026-12-13,
// voci 8 e 9; Franco: "usiamo i valori di Ztoryc").
//
// The channels are the camera's own, the ones the Animate tool shows: x and y
// in inches (right and up), z as the stage depth (the field grows by
// (1000 + z) / 1000), scale and rotation as given. Careful with the camera
// scale: a BIGGER scale is a WIDER field, i.e. a zoom out. For that the words
// and the fractions below are measured on the camera as it actually frames
// (getCameraAff, parents and z included), in the START framing.
struct CamMotion {
  double field = 1;           // end field width / start field width
  double panX = 0, panY = 0;  // camera centre travel, in start framings
};

CamMotion camMotion(const TAffine &A, const TAffine &B, double camW, double camH) {
  CamMotion m;
  if (camW < 1e-6 || camH < 1e-6 || std::fabs(A.det()) < 1e-12) return m;
  const TAffine rel = A.inv() * B;
  m.field = std::sqrt(std::fabs(rel.det()));
  m.panX  = rel.a13 / (Stage::inch * camW);
  m.panY  = rel.a23 / (Stage::inch * camH);
  return m;
}

// A move is a move above 3% of the framing. The Board's classifyCameraMove
// means the same 3% but measures it differently (see ANIMATIC_TASKS): the
// two can disagree on a very small move.
QString camDirection(const CamMotion &m) {
  const double T = 0.03;
  QStringList w;
  if (m.field > 1 + T) w << "zoom out";
  else if (m.field < 1 / (1 + T)) w << "zoom in";
  if (m.panX > T) w << "pan right";
  else if (m.panX < -T) w << "pan left";
  if (m.panY > T) w << "tilt up";
  else if (m.panY < -T) w << "tilt down";
  return w.join(", ");
}

// zoom is how big the subject gets: end/start magnification, < 1 = zoom out.
void writeCamMotion(QJsonObject &o, const CamMotion &m, int frames, double fps) {
  o["durationFrames"]  = frames;
  o["durationSeconds"] = round2(fps > 0 ? frames / fps : 0);
  o["zoom"]            = round2(m.field > 1e-9 ? 1 / m.field : 1);
  o["panX"]            = round2(m.panX);
  o["panY"]            = round2(m.panY);
  o["direction"]       = camDirection(m);
}

double round3(double v) { return qRound(v * 1000.0) / 1000.0; }

const TStageObject::Channel kCamChannels[] = {
    TStageObject::T_X,      TStageObject::T_Y,      TStageObject::T_Z,
    TStageObject::T_Scale,  TStageObject::T_ScaleX, TStageObject::T_ScaleY,
    TStageObject::T_Angle};

// The camera's channels at `row`, as the Animate tool shows them. Scale X/Y
// only when they are not 100%: almost never, and noise otherwise.
QJsonObject camChannels(TStageObject *cam, int row) {
  QJsonObject o;
  o["x"]        = round3(cam->getParam(TStageObject::T_X, row));
  o["y"]        = round3(cam->getParam(TStageObject::T_Y, row));
  o["z"]        = round3(cam->getParam(TStageObject::T_Z, row));
  o["scale"]    = round2(100 * cam->getParam(TStageObject::T_Scale, row));
  o["rotation"] = round2(cam->getParam(TStageObject::T_Angle, row));
  const double sx = cam->getParam(TStageObject::T_ScaleX, row);
  const double sy = cam->getParam(TStageObject::T_ScaleY, row);
  if (std::fabs(sx - 1) > 1e-6 || std::fabs(sy - 1) > 1e-6) {
    o["scaleX"] = round2(100 * sx);
    o["scaleY"] = round2(100 * sy);
  }
  return o;
}

QString keyTypeName(TDoubleKeyframe::Type t) {
  switch (t) {
  case TDoubleKeyframe::Constant: return "constant";
  case TDoubleKeyframe::Linear: return "linear";
  case TDoubleKeyframe::SpeedInOut: return "speed";
  case TDoubleKeyframe::EaseInOut:
  case TDoubleKeyframe::EaseInOutPercentage: return "ease";
  case TDoubleKeyframe::Exponential: return "exponential";
  case TDoubleKeyframe::Expression: return "expression";
  case TDoubleKeyframe::File: return "file";
  case TDoubleKeyframe::SimilarShape: return "similarShape";
  default: return "none";
  }
}

// How the camera goes from key r0 to key r1: the interpolation lives on the
// key where the stretch starts. Only the channels that change count; if they
// disagree the move is "mixed". For an ease, how many frames the camera takes
// to get going and to settle (percentages turned into frames).
void writeCamInterpolation(QJsonObject &o, TStageObject *cam, int r0, int r1) {
  QString type;
  double easeStart = -1, easeEnd = -1;
  for (TStageObject::Channel ch : kCamChannels) {
    TDoubleParam *p = cam->getParam(ch);
    if (!p || std::fabs(p->getValue(r0) - p->getValue(r1)) < 1e-9) continue;
    const int k = p->getClosestKeyframe(r0);
    if (k < 0 || k + 1 >= p->getKeyframeCount()) continue;
    const TDoubleKeyframe &k0 = p->getKeyframe(k), &k1 = p->getKeyframe(k + 1);
    if ((int)std::lround(k0.m_frame) != r0 || (int)std::lround(k1.m_frame) != r1)
      continue;  // this channel's stretch is not this move's
    const QString name = keyTypeName(k0.m_type);
    type = type.isEmpty() || type == name ? name : QString("mixed");
    if (k0.m_type == TDoubleKeyframe::EaseInOut ||
        k0.m_type == TDoubleKeyframe::EaseInOutPercentage) {
      const double f = k0.m_type == TDoubleKeyframe::EaseInOutPercentage
                           ? (k1.m_frame - k0.m_frame) * 0.01 : 1.0;
      easeStart = qMax(easeStart, qMax(k0.m_speedOut.x, 0.0) * f);
      easeEnd   = qMax(easeEnd, qMax(-k1.m_speedIn.x, 0.0) * f);
    }
  }
  if (type.isEmpty()) return;
  o["interpolation"] = type;
  if (type == "ease") {
    o["easeStartFrames"] = round2(easeStart);
    o["easeEndFrames"]   = round2(easeEnd);
  }
}

// The column of the main xsheet that shows `cl`; `fallback` when none does.
int columnShowing(TXsheet *xsh, TXshChildLevel *cl, int fallback) {
  if (!cl) return fallback;
  for (int c = 0; c < xsh->getColumnCount(); c++) {
    int a, b;
    if (!xsh->getCellRange(c, a, b)) continue;
    for (int r = a; r <= b; r++) {
      const TXshCell &cell = xsh->getCell(r, c);
      if (cell.isEmpty()) continue;
      if (cell.getChildLevel() == cl) return c;
      break;
    }
  }
  return fallback;
}

bool isPictureColumn(TXshColumn *column) {
  return column && !column->isEmpty() && !column->getSoundColumn() &&
         !column->getSoundTextColumn();
}

enum class MatteMerge { None, Merge, Differs };

// Can the auto-matte below column `col` come out in the same image as the
// drawing? Not when a mask or the alpha lock treats the two differently
// (Differs): one image could not say it, and the rebuilt shot would be wrong.
MatteMerge matteBelow(TXsheet *sub, int col, int rows) {
  if (col <= 0 || !ZtoryAutoMatte::hasMatteBelow(sub, col)) return MatteMerge::None;
  TXshColumn *drawing = sub->getColumn(col), *matte = sub->getColumn(col - 1);
  if (!drawing->isPreviewVisible() || !matte->isPreviewVisible())
    return MatteMerge::None;
  if (drawing->isMask() || matte->isMask() || drawing->isAlphaLocked() ||
      matte->isAlphaLocked())
    return MatteMerge::Differs;
  for (int r = 0; r < rows; r++)
    if (!sub->getCell(r, col).isEmpty() && !sub->getCell(r, col - 1).isEmpty() &&
        drawing->getColumnMasks(r) != matte->getColumnMasks(r))
      return MatteMerge::Differs;
  return MatteMerge::Merge;
}

// Renders main-xsheet rows [r0, r1] to `out` — a .png still or a .mp4 clip,
// by its extension — with the shot column `ownCol` alone among the shots, as
// the per-shot animatic export does. With `sub`, also only the column
// `subKeep` of the shot's sub-xsheet (-1: all of them) and, if there is one,
// its auto-matte `subMatte`. Tahoma names a still
// «name.FFFF.png»; the result is renamed to `out`.
bool renderRange(ToonzScene *scene, int r0, int r1, int ownCol, TXsheet *sub,
                 int subKeep, const QString &out, int subMatte = -1) {
  if (s_progress) {
    if (s_progress->wasCanceled()) return false;
    s_progress->setLabelText(QFileInfo(out).fileName());
    s_progress->setValue(s_progress->value() + 1);
    QApplication::processEvents();
  }
  TOutputProperties *prop = scene->getProperties()->getOutputProperties();
  const QFileInfo fi(out);
  // A fixed name, with no digits. Any number at its end («name.0001», also
  // «name-0001») reads as a frame of the level: the render writes it under the
  // frame of the MAIN xsheet (name-0406.png) and the search below finds nothing.
  // Only a shot starting at frame 1 got away with it.
  const QString stem = "ztorylayouttmp";
  {
    QDir folder(fi.absolutePath());  // what an interrupted export left
    for (const QString &old : folder.entryList({stem + "*"}, QDir::Files))
      folder.remove(old);
  }
  prop->setPath(TFilePath(fi.absolutePath().toStdWString()) +
                TFilePath((stem + "." + fi.suffix()).toStdWString()));
  prop->setRange(r0, r1, 1);

  std::vector<TXshColumn *> hidden;
  auto hide = [&hidden](TXshColumn *column) {
    if (!column || !column->isPreviewVisible()) return;
    column->setPreviewVisible(false);
    hidden.push_back(column);
  };
  TXsheet *top = scene->getChildStack()->getTopXsheet();
  for (int c = 0; c < top->getColumnCount(); c++) {
    TXshColumn *column = top->getColumn(c);
    if (c == ownCol || !column || column->isEmpty()) continue;
    int a, b;
    if (!top->getCellRange(c, a, b)) continue;
    for (int r = a; r <= b; r++) {
      const TXshCell &cell = top->getCell(r, c);
      if (cell.isEmpty()) continue;
      if (cell.getChildLevel()) hide(column);
      break;
    }
  }
  if (sub && subKeep >= 0)
    for (int c = 0; c < sub->getColumnCount(); c++)
      if (c != subKeep && c != subMatte && isPictureColumn(sub->getColumn(c)))
        hide(sub->getColumn(c));

  QEventLoop loop;
  QMetaObject::Connection conn = QObject::connect(
      ZtoryModel::instance(), &ZtoryModel::renderFinished, &loop, &QEventLoop::quit);
  QTimer timeout;
  timeout.setSingleShot(true);
  QObject::connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);
  // A mask or an alpha-locked column renders nothing on its own: it only acts
  // on another column. Its image is the drawing itself, for whoever rebuilds
  // the shot.
  // The flags go back when this scope ends, however it ends — not only on
  // the straight path: a column left as a non-mask would change the scene.
  struct KeptFlags {
    TXshColumn *column;
    bool mask, locked;
    ~KeptFlags() {
      if (mask) column->setIsMask(true);
      if (locked) column->setAlphaLocked(true);
    }
  };
  TXshColumn *kept = sub && subKeep >= 0 ? sub->getColumn(subKeep) : nullptr;
  {
    KeptFlags restore{kept, kept && kept->isMask(), kept && kept->isAlphaLocked()};
    if (restore.mask) kept->setIsMask(false);
    if (restore.locked) kept->setAlphaLocked(false);
    CommandManager::instance()->execute(MI_Render);
    for (TXshColumn *column : hidden) column->setPreviewVisible(true);
    timeout.start(10 * 60 * 1000);
    if (ztoryOutputRenderStarted()) loop.exec();
    QObject::disconnect(conn);
    // The flags come back only here: the column's fx asks whether it is a mask
    // while it computes, in the render, after MI_Render has returned
    // (tcolumnfx.cpp).
  }

  const QStringList made =
      QDir(fi.absolutePath()).entryList({stem + "*"}, QDir::Files);
  if (made.isEmpty()) return false;
  QFile::remove(out);
  return QFile::rename(fi.absolutePath() + "/" + made.first(), out);
}

// The camera fields of a panel with a camera move, on a transparent canvas:
// the rendered frame (the whole canvas) and where the camera goes, with an
// arrow — the overlay the Board draws on the thumbnails.
QImage cameraFields(const PanelData &p, int w, int h) {
  QImage img(w, h, QImage::Format_ARGB32);
  img.fill(Qt::transparent);
  if (p.cameraMoveType == PanelData::CamNone || p.camW < 1e-6 || p.camH < 1e-6)
    return img;
  const double hw = Stage::inch * p.camW / 2.0, hh = Stage::inch * p.camH / 2.0;
  const TAffine a0(p.camA0[0], p.camA0[1], p.camA0[2], p.camA0[3], p.camA0[4], p.camA0[5]);
  const TAffine a1(p.camA1[0], p.camA1[1], p.camA1[2], p.camA1[3], p.camA1[4], p.camA1[5]);
  const TAffine m = a0.inv() * a1;  // end camera, in the start camera's frame
  auto px = [&](const TPointD &q) {
    return QPointF((q.x + hw) / (2 * hw) * w, (hh - q.y) / (2 * hh) * h);
  };
  const TPointD loc[4] = {TPointD(-hw, hh), TPointD(hw, hh), TPointD(hw, -hh),
                          TPointD(-hw, -hh)};
  QPolygonF from, to;
  for (const TPointD &q : loc) {
    from << px(q);
    to << px(m * q);
  }
  QPainter g(&img);
  g.setRenderHint(QPainter::Antialiasing);
  QPen pen(QColor(255, 60, 60), qMax(2, w / 400));
  g.setPen(pen);
  g.drawPolygon(from);
  pen.setStyle(Qt::DashLine);
  g.setPen(pen);
  g.drawPolygon(to);
  const QPointF c0 = (from[0] + from[2]) / 2, c1 = (to[0] + to[2]) / 2;
  g.drawLine(c0, c1);
  g.setFont(QFont("Helvetica", qMax(12, h / 40)));
  g.drawText(to[0] + QPointF(8, h / 30.0), p.cameraMoveLabel);
  return img;
}

// The camera field, always there in the PSD (Franco, 2026-10-27): the frame
// with its centre cross, so what is framed shows even on a still shot.
QImage fieldGuide(int w, int h) {
  QImage img(w, h, QImage::Format_ARGB32);
  img.fill(Qt::transparent);
  QPainter g(&img);
  g.setRenderHint(QPainter::Antialiasing);
  const int t = qMax(2, w / 400);
  g.setPen(QPen(QColor(255, 60, 60), t));
  g.drawRect(QRectF(t / 2.0, t / 2.0, w - t, h - t));
  const double cx = w / 2.0, cy = h / 2.0, arm = h / 20.0;
  g.drawLine(QPointF(cx - arm, cy), QPointF(cx + arm, cy));
  g.drawLine(QPointF(cx, cy - arm), QPointF(cx, cy + arm));
  return img;
}

// ── The PSD in scene space (Franco, 2026-10-27) ─────────────────────────────
// A layer is the WHOLE drawing, not what the camera frames: a panorama comes
// out entire, ready to be the base of a final background. The resolution is
// set by the tightest framing of the shot, which gets the camera's own
// resolution (HD → 1920 pixels across it); the canvas is as large as the
// drawings need. The camera fields are drawn where the camera is, so a
// camera move moves the field, not the drawings.

// A drawing as an image (top row first) and the affine that places it in the
// stage: its pixel grid, origin at the raster's centre and y up, through the
// level's dpi and the column's placement — how Tahoma places it.
bool drawingInStage(TXsheet *sub, int col, int row, double vectorScale,
                    QImage &img, TAffine &aff, int &lx, int &ly) {
  const TXshCell cell = sub->getCell(row, col);
  TXshSimpleLevel *sl = cell.getSimpleLevel();
  if (!sl) return false;
  TImageP ip = sl->getFrame(cell.getFrameId(), false);
  // A vector drawing has no pixels of its own: it is drawn at the resolution of
  // the canvas (vectorScale, pixels per stage unit), on the box around it.
  if (TVectorImageP vi = ip) {
    TRectD box = vi->getBBox();
    if (box.x0 >= box.x1 || box.y0 >= box.y1 || vectorScale <= 0) return false;
    // One drawing becomes one offscreen buffer and two image copies: at
    // 8192 px a side that is 256 MB each, at 16000 it was 1 GB each.
    const double maxSide = 8192;
    const double longest = qMax(box.getLx(), box.getLy()) * vectorScale;
    const double scale =
        longest > maxSide ? vectorScale * maxSide / longest : vectorScale;
    box = TScale(scale) * box;
    const TRect r(tfloor(box.x0) - 2, tfloor(box.y0) - 2, tceil(box.x1) + 1,
                  tceil(box.y1) + 1);
    TOfflineGL gl(r.getSize());
    gl.makeCurrent();
    const TVectorRenderData rd(TTranslation(-convert(r.getP00())) * TScale(scale),
                               TRect(r.getSize()), vi->getPalette(), 0, true, true);
    gl.draw(vi, rd, false);
    TRaster32P out = gl.getRaster();
    gl.doneCurrent();
    if (!out) return false;
    lx  = out->getLx();
    ly  = out->getLy();
    img = rasterToQImage(out, true, true).convertToFormat(QImage::Format_ARGB32_Premultiplied);
    aff = sub->getPlacement(TStageObjectId::ColumnId(col), row) * TScale(1.0 / scale) *
          TTranslation(convert(r.getP00()) + TPointD(lx / 2.0, ly / 2.0));
    return true;
  }
  TRasterP ras;
  if (TToonzImageP ti = ip) {
    TRasterCM32P cm = ti->getRaster();
    if (!cm) return false;
    TRaster32P out(cm->getLx(), cm->getLy());
    out->clear();
    TRop::over(out, cm, sl->getPalette());
    ras = out;
  } else if (TRasterImageP ri = ip) {
    ras = ri->getRaster();
  }
  if (!ras) return false;  // mesh, sub-scene: not yet
  lx  = ras->getLx();
  ly  = ras->getLy();
  img = rasterToQImage(ras, true, true).convertToFormat(QImage::Format_ARGB32_Premultiplied);
  aff = sub->getPlacement(TStageObjectId::ColumnId(col), row) *
        getDpiAffine(sl, cell.getFrameId());
  return true;
}

// What the file on disk cannot show as the render does: a sub-scene, a rig that
// deforms the drawing, an FX on the column, anything without a drawing of its
// own. These come from the column's render.
bool needsColumnRender(TXsheet *sub, int col, int row) {
  const TXshCell cell = sub->getCell(row, col);
  if (!cell.getSimpleLevel()) return true;
  if (sub->getStageObject(TStageObjectId::ColumnId(col))->getPlasticSkeletonDeformation())
    return true;
  TXshColumn *column = sub->getColumn(col);
  TFx *fx            = column ? column->getFx() : nullptr;
  return fx && fx->getOutputConnectionCount() > 0;
}

struct StageCanvas {
  double minX = 1e30, minY = 1e30, maxX = -1e30, maxY = -1e30, ppu = 1;
  int w = 0, h = 0;
  void add(const TPointD &p) {
    minX = qMin(minX, p.x); maxX = qMax(maxX, p.x);
    minY = qMin(minY, p.y); maxY = qMax(maxY, p.y);
  }
  QPointF px(const TPointD &p) const {
    return QPointF((p.x - minX) * ppu, (maxY - p.y) * ppu);
  }
  // the transform from a drawing's QImage pixels to canvas pixels
  QTransform transform(const TAffine &a, int lx, int ly) const {
    return QTransform(ppu * a.a11, -ppu * a.a21, -ppu * a.a12, ppu * a.a22,
                      ppu * (-a.a11 * lx / 2.0 + a.a12 * ly / 2.0 + a.a13 - minX),
                      ppu * (maxY + a.a21 * lx / 2.0 - a.a22 * ly / 2.0 - a.a23));
  }
};

// The camera's four corners in the stage at sub-xsheet row `row`.
QPolygonF cameraCorners(TXsheet *sub, int row, const StageCanvas *cv,
                        QVector<TPointD> *stage = nullptr) {
  const TStageObjectId camId = sub->getStageObjectTree()->getCurrentCameraId();
  TCamera *cam = sub->getStageObject(camId)->getCamera();
  const TDimensionD sz = cam->getSize();
  const double hw = sz.lx * Stage::inch / 2.0, hh = sz.ly * Stage::inch / 2.0;
  const TAffine a = sub->getPlacement(camId, row);
  QPolygonF poly;
  for (const TPointD &q : {TPointD(-hw, hh), TPointD(hw, hh), TPointD(hw, -hh), TPointD(-hw, -hh)}) {
    const TPointD s = a * q;
    if (stage) *stage << s;
    if (cv) poly << cv->px(s);
  }
  return poly;
}

QImage fieldLayer(const StageCanvas &cv, const QPolygonF &cam) {
  QImage img(cv.w, cv.h, QImage::Format_ARGB32);
  img.fill(Qt::transparent);
  QPainter g(&img);
  g.setRenderHint(QPainter::Antialiasing);
  g.setPen(QPen(QColor(255, 60, 60), qMax(2.0, cv.ppu * 2)));
  g.drawPolygon(cam);
  const QPointF c = (cam[0] + cam[2]) / 2;
  const double arm = QLineF(cam[0], cam[3]).length() / 20;
  g.drawLine(c - QPointF(arm, 0), c + QPointF(arm, 0));
  g.drawLine(c - QPointF(0, arm), c + QPointF(0, arm));
  return img;
}

QString fcpTime(int frames, double fps) {
  if (qAbs(fps - qRound(fps)) < 1e-6)
    return QString("%1/%2s").arg(frames).arg(qRound(fps));
  return QString("%1/%2s").arg(qint64(frames) * 1001).arg(qRound(fps * 1000));
}

struct Pose {
  QString file;  // relative to the shot folder
  int start = 0, duration = 0;  // shot frames, from 1
};
struct Column {
  int index = 0;
  int matte = -1;  // its auto-matte's column, when it comes out with it
  QString name, folder;  // «02_cupido»
  QVector<Pose> poses;
  bool mask = false, maskInverted = false;
  QStringList maskedBy;  // folders of the columns that clip this one
};

// The columns as tracks (column 1 lowest) and every drawing as a clip, on a
// gap as long as the shot: an editor rebuilds the compositing from it.
void writeFcpxml(const QString &path, const QString &shotName,
                 const QVector<Column> &cols, const QString &dir, int frames,
                 double fps, int w, int h) {
  QString res = QString("    <format id=\"r1\" frameDuration=\"%1\" width=\"%2\" height=\"%3\"/>\n")
                    .arg(fcpTime(1, fps)).arg(w).arg(h);
  QString clips;
  int n = 2;
  for (int lane = 0; lane < cols.size(); lane++) {
    // A mask as a track would cover what it should clip: the manifest says it.
    if (cols[lane].mask) continue;
    for (const Pose &p : cols[lane].poses) {
      const QString id = QString("r%1").arg(n++);
      res += QString("    <asset id=\"%1\" name=\"%2\" src=\"%3\" start=\"0s\" duration=\"0s\" hasVideo=\"1\" format=\"r1\"/>\n")
                 .arg(id, QFileInfo(p.file).fileName(),
                      QUrl::fromLocalFile(dir + "/" + p.file).toString(QUrl::FullyEncoded));
      clips += QString("            <video ref=\"%1\" lane=\"%2\" offset=\"%3\" duration=\"%4\" start=\"0s\"/>\n")
                   .arg(id).arg(lane + 1).arg(fcpTime(p.start - 1, fps)).arg(fcpTime(p.duration, fps));
    }
  }
  const QString total = fcpTime(frames, fps);
  QFile f(path);
  if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) return;
  QTextStream s(&f);
  s.setEncoding(QStringConverter::Utf8);
  s << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<!DOCTYPE fcpxml>\n<fcpxml version=\"1.9\">\n"
    << "  <resources>\n" << res << "  </resources>\n"
    << "  <library>\n    <event name=\"" << shotName << "\">\n"
    << "      <project name=\"" << shotName << "_layout\">\n"
    << "        <sequence format=\"r1\" duration=\"" << total << "\" tcStart=\"0s\">\n"
    << "          <spine>\n          <gap name=\"" << shotName << "\" offset=\"0s\" duration=\""
    << total << "\" start=\"0s\">\n" << clips
    << "          </gap>\n          </spine>\n        </sequence>\n      </project>\n"
    << "    </event>\n  </library>\n</fcpxml>\n";
}

QByteArray fileHash(const QString &path) {
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly)) return QByteArray();
  return QCryptographicHash::hash(f.readAll(), QCryptographicHash::Md5);
}

}  // namespace

//-----------------------------------------------------------------------------

void StoryboardPanel::onExportLayout() {
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  if (!scene || m_shots.empty()) {
    DVGui::warning(tr("There are no shots to export."));
    return;
  }
  const QString sceneName = QString::fromStdWString(scene->getSceneName());

  // ── The dialog ──────────────────────────────────────────────────────────
  QDialog dlg(this);
  dlg.setWindowTitle(tr("Export Layout"));
  auto *lay  = new QVBoxLayout(&dlg);
  auto *form = new QFormLayout;
  auto *folderEdit = new QLineEdit(&dlg);
  folderEdit->setText(QSettings().value("Ztoryc/LayoutExportDir",
      scene->decodeFilePath(TFilePath("+outputs")).getQString()).toString());
  auto *browse = new QPushButton(tr("…"), &dlg);
  browse->setFixedWidth(28);
  auto *folderRow = new QHBoxLayout;
  folderRow->addWidget(folderEdit, 1);
  folderRow->addWidget(browse);
  form->addRow(tr("Output folder:"), folderRow);
  auto *fromCombo = new QComboBox(&dlg), *toCombo = new QComboBox(&dlg);
  for (const Shot &s : m_shots) {
    fromCombo->addItem(s.data->label());
    toCombo->addItem(s.data->label());
  }
  const int cur = (m_selectedShotIndex >= 0 && m_selectedShotIndex < (int)m_shots.size())
                      ? m_selectedShotIndex : 0;
  fromCombo->setCurrentIndex(cur);
  toCombo->setCurrentIndex(cur);
  form->addRow(tr("From shot:"), fromCombo);
  form->addRow(tr("To shot:"), toCombo);
  QSettings st;
  auto *layersChk = new QCheckBox(tr("Columns as image sequences, and an FCPXML to rebuild them"), &dlg);
  layersChk->setChecked(st.value("Ztoryc/LayoutExportLayers", true).toBool());
  layersChk->setToolTip(tr("Every drawing of every column whose preview is on, alone and with "
                           "alpha. A column with its preview off (a reference) is left out."));
  form->addRow(QString(), layersChk);
  auto *matteChk = new QCheckBox(tr("Merge auto-mattes with their drawing"), &dlg);
  matteChk->setObjectName("layoutMergeMattes");
  matteChk->setChecked(st.value("Ztoryc/LayoutExportMergeMattes", true).toBool());
  matteChk->setToolTip(tr("The drawing and the matte in the column below it come out as one "
                          "image, in the sequences and in the PSD. The scene does not change."));
  form->addRow(QString(), matteChk);
  auto *psdCombo = new QComboBox(&dlg);
  psdCombo->addItems({tr("No PSD"), tr("PSD: panels as flattened images"),
                      tr("PSD: columns as layers")});
  psdCombo->setCurrentIndex(st.value("Ztoryc/LayoutExportPsd", 2).toInt());
  form->addRow(tr("Photoshop:"), psdCombo);
  auto *clipChk = new QCheckBox(tr("Include the shot's animatic clip (mp4)"), &dlg);
  clipChk->setChecked(st.value("Ztoryc/LayoutExportClip", true).toBool());
  form->addRow(QString(), clipChk);
  auto *modelsChk = new QCheckBox(tr("Include the breakdown's models (model sheets, backgrounds, props, references)"), &dlg);
  modelsChk->setChecked(st.value("Ztoryc/LayoutExportModels", true).toBool());
  modelsChk->setToolTip(tr("The files of the assets in each shot's breakdown, in refs/ "
                           "by type. The manifest lists them either way."));
  form->addRow(QString(), modelsChk);
  lay->addLayout(form);
  auto *bbox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
  bbox->button(QDialogButtonBox::Ok)->setText(tr("Export"));
  lay->addWidget(bbox);
  connect(bbox, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
  connect(bbox, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
  connect(browse, &QPushButton::clicked, &dlg, [&dlg, folderEdit]() {
    const QString d = QFileDialog::getExistingDirectory(
        &dlg, StoryboardPanel::tr("Export Layout"), folderEdit->text());
    if (!d.isEmpty()) folderEdit->setText(d);
  });
  if (dlg.exec() != QDialog::Accepted) return;

  const QString root = folderEdit->text().trimmed();
  if (root.isEmpty() || !QDir().mkpath(root + "/layout")) {
    DVGui::warning(tr("The folder cannot be created: %1").arg(root));
    return;
  }
  LayoutOptions opt;
  opt.layers  = layersChk->isChecked();
  opt.psdMode = psdCombo->currentIndex();
  opt.clip    = clipChk->isChecked();
  opt.models  = modelsChk->isChecked();
  opt.mergeMattes = matteChk->isChecked();
  st.setValue("Ztoryc/LayoutExportDir", root);
  st.setValue("Ztoryc/LayoutExportLayers", opt.layers);
  st.setValue("Ztoryc/LayoutExportPsd", opt.psdMode);
  st.setValue("Ztoryc/LayoutExportClip", opt.clip);
  st.setValue("Ztoryc/LayoutExportModels", opt.models);
  st.setValue("Ztoryc/LayoutExportMergeMattes", opt.mergeMattes);
  int from = fromCombo->currentIndex(), to = toCombo->currentIndex();
  if (from > to) std::swap(from, to);

  // The scene's render settings, burn-in and PNG alpha: put back afterwards.
  TOutputProperties *prop = scene->getProperties()->getOutputProperties();
  const TFilePath origPath = prop->getPath();
  int origR0, origR1, origStep;
  prop->getRange(origR0, origR1, origStep);
  const ZtoryBurnInConfig origBurnIn = ZtoryModel::instance()->burnIn();
  ZtoryModel::instance()->burnIn() = ZtoryBurnInConfig();
  TBoolProperty *alpha = nullptr;
  bool origAlpha       = true;
  if (TPropertyGroup *pg = prop->getFileFormatProperties("png"))
    if ((alpha = dynamic_cast<TBoolProperty *>(pg->getProperty("Alpha Channel")))) {
      origAlpha = alpha->getValue();
      alpha->setValue(true);
    }

  // Every render would open its result in a flipbook: off while exporting.
  Preferences *pref     = Preferences::instance();
  const bool origFlip   = pref->isGeneratedMovieViewEnabled();
  pref->setValue(generatedMovieViewEnabled, false, false);
  // the renders to come: the panels, every drawing of the shown columns, the clip
  int steps = 0;
  for (int si = from; si <= to; si++) {
    steps += (int)m_shots[si].data->panels.size() + (opt.clip ? 1 : 0);
    TXsheet *sub = m_shots[si].childLevel ? m_shots[si].childLevel->getXsheet() : nullptr;
    if (!sub || !(opt.layers || opt.psdMode == 2)) continue;
    for (int c = 0; c < sub->getColumnCount(); c++) {
      if (!isPictureColumn(sub->getColumn(c)) || !sub->getColumn(c)->isPreviewVisible())
        continue;
      if (opt.mergeMattes && c + 1 < sub->getColumnCount() &&
          matteBelow(sub, c + 1, sub->getFrameCount()) == MatteMerge::Merge)
        continue;  // comes out with the drawing above
      TXshCell prev;
      for (int r = 0; r < sub->getFrameCount(); r++) {
        const TXshCell cell = sub->getCell(r, c);
        if (cell != prev && !cell.isEmpty()) steps++;
        prev = cell;
      }
    }
  }
  QProgressDialog progress(tr("Exporting the layout…"), tr("Cancel"), 0, qMax(1, steps), this);
  progress.setWindowModality(Qt::WindowModal);
  progress.setMinimumDuration(0);
  s_progress = &progress;

  QStringList done, problems;
  // The same remark on many shots is one line, with the shots it applies to.
  QStringList remarks;
  QHash<QString, QStringList> remarkShots;
  for (int si = from; si <= to && !progress.wasCanceled(); si++) {
    QStringList why;
    const QString dir = exportShotLayout(si, root + "/layout", sceneName, opt, &why);
    if (dir.isEmpty()) problems << QString("%1: %2").arg(m_shots[si].data->label(), why.join("; "));
    else {
      done << dir;
      for (const QString &w : why) {
        if (!remarks.contains(w)) remarks << w;
        remarkShots[w] << m_shots[si].data->label();
      }
    }
  }
  for (const QString &w : remarks)
    problems << QString("%1: %2").arg(remarkShots[w].join(", "), w);

  // Asked before close(): closing a QProgressDialog counts as cancelling it,
  // and every export ended announcing a cancellation.
  const bool cancelled = progress.wasCanceled();
  s_progress = nullptr;
  progress.close();
  pref->setValue(generatedMovieViewEnabled, origFlip, false);
  prop->setPath(origPath);
  prop->setRange(origR0, origR1, origStep);
  ZtoryModel::instance()->burnIn() = origBurnIn;
  if (alpha) alpha->setValue(origAlpha);
  if (cancelled) problems.prepend(tr("Export cancelled: the last shot is incomplete."));

  QString msg = tr("Exported %1 shot(s) to %2").arg(done.size()).arg(root + "/layout");
  if (!problems.isEmpty()) msg += "\n\n" + problems.join("\n");
  QMessageBox::information(this, tr("Export Layout"), msg);
}

//-----------------------------------------------------------------------------

QString StoryboardPanel::exportShotLayout(int si, const QString &root,
                                          const QString &sceneName,
                                          const LayoutOptions &opt,
                                          QStringList *warnings) {
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  ZtoryModel *m     = ZtoryModel::instance();
  const ShotData &sd = *m_shots[si].data;
  TXsheet *top = scene->getChildStack()->getTopXsheet();
  const int col = columnShowing(top, m_shots[si].childLevel, sd.xsheetColumn);
  int ts = 0, td = 0;
  if (!ZtoryShotOps::shotTrueSpan(top, col, ts, td) || td <= 0) {
    if (warnings) *warnings << tr("the shot has no frames in the main xsheet");
    return QString();
  }
  TXsheet *sub = m_shots[si].childLevel ? m_shots[si].childLevel->getXsheet() : nullptr;
  const int head = sub ? ZtoryShotOps::xdInHeadOffset(sub) : 0;
  // a sub-xsheet row as a main-xsheet row (the head copies of a dissolve)
  auto mainRow = [ts, head](int subRow) { return ts + qMax(0, subRow - head); };

  QString shotName = sd.label();
  if (const SequenceData *seq = m->findSequence(sd.sequenceId))
    shotName = seq->label + "_" + shotName;
  const QString dir = QDir(root).filePath(shotName);
  QDir().mkpath(dir + "/panels");
  const double fps = scene->getProperties()->getOutputProperties()->getFrameRate();
  const TDimension res = scene->getCurrentCamera()->getRes();

  // ── Columns: names, and every drawing change while the shot plays ───────
  QVector<Column> cols;
  QHash<QString, QString> assetByName;  // lower-case column/level name → asset
  const ProjectShot *ps = nullptr;
  for (const ProjectShot &p : m->projectShots())
    if (p.uuid == sd.uuid) ps = &p;
  if (ps)
    for (const BreakdownEntry &be : ps->breakdown)
      if (const Asset *a = m->assetByUuid(be.assetUuid))
        assetByName.insert(a->name.toLower(), a->name);
  const int rows = td + head;
  if (sub)
    for (int c = 0; c < sub->getColumnCount(); c++) {
      TXshColumn *column = sub->getColumn(c);
      if (!isPictureColumn(column) || !column->isPreviewVisible()) continue;
      Column cd;
      cd.index = c;
      cd.mask         = column->isMask();
      cd.maskInverted = column->isInvertedMask();
      cd.name  = QString::fromStdString(
          sub->getStageObject(TStageObjectId::ColumnId(c))->getName());
      if (cd.name == QString("Col%1").arg(c + 1))  // unnamed: the level's name
        for (int r = 0; r < rows; r++) {
          const TXshCell cell = sub->getCell(r, c);
          if (!cell.isEmpty() && cell.m_level) {
            cd.name = QString::fromStdWString(cell.m_level->getName());
            break;
          }
        }
      cd.folder = QString("%1_%2").arg(c + 1, 2, 10, QChar('0')).arg(safeName(cd.name));
      if (opt.mergeMattes) {
        const MatteMerge merge = matteBelow(sub, c, rows);
        if (merge == MatteMerge::Merge) {
          cd.matte = c - 1;  // the matte's own column was the last one added
          if (!cols.isEmpty() && cols.last().index == c - 1) cols.removeLast();
        } else if (merge == MatteMerge::Differs && warnings)
          *warnings << tr("%1: the auto-matte stays a separate column, a mask or "
                          "the alpha lock does not treat it as the drawing").arg(cd.name);
      }
      TXshCell prev, prevMatte;
      for (int r = 0; r <= rows; r++) {
        TXshCell cell = r < rows ? sub->getCell(r, c) : TXshCell();
        const TXshCell matte =
            r < rows && cd.matte >= 0 ? sub->getCell(r, cd.matte) : TXshCell();
        if (r < rows && cell == prev && matte == prevMatte) continue;
        if (!cd.poses.isEmpty() && cd.poses.last().duration == 0)
          cd.poses.last().duration = r + 1 - cd.poses.last().start;
        prev      = cell;
        prevMatte = matte;
        if (r >= rows || (cell.isEmpty() && matte.isEmpty())) continue;
        Pose p;
        p.start = r + 1;
        p.file  = QString("%1/%1.%2.png").arg(cd.folder).arg(r + 1, 4, 10, QChar('0'));
        cd.poses << p;
      }
      cols << cd;
    }

  // Who clips whom, while every column is still visible: the renders below hide
  // them, and a column comes out whole.
  for (Column &cd : cols) {
    TXshColumn *column = sub->getColumn(cd.index);
    for (const Pose &p : cd.poses)
      for (TXshColumn *maskColumn : column->getColumnMasks(p.start - 1))
        for (const Column &other : cols)
          if (&other != &cd && sub->getColumn(other.index) == maskColumn &&
              !cd.maskedBy.contains(other.folder))
            cd.maskedBy << other.folder;
  }

  if (opt.layers || opt.psdMode == 2)
    for (const Column &cd : cols) {
      QDir().mkpath(dir + "/" + cd.folder);
      for (const Pose &p : cd.poses)
        if (!renderRange(scene, mainRow(p.start - 1), mainRow(p.start - 1), col, sub,
                         cd.index, dir + "/" + p.file, cd.matte)) {
          if (warnings) *warnings << tr("%1 was not rendered").arg(p.file);
        }
    }

  // ── Panels ──────────────────────────────────────────────────────────────
  QJsonArray panels;
  QStringList csv = {"image,start_frame,duration_frames,duration_seconds,key,beat,hold_of,action,dialog,notes,camera"};
  QByteArray prevHash;
  QString prevId;
  int beat = 0;
  QVector<QPair<QString, QString>> panelFiles;  // id, file
  // Camera moves (voce 9): one move is the stretch between two camera keys
  // where the camera changes. Panels are cut over it as the story needs, so a
  // move can span several of them; each panel names the move it falls in.
  TStageObject *camObj = nullptr;
  double camW = 0, camH = 0;
  struct CamKeyMove { int r0, r1; };
  QVector<CamKeyMove> moves;
  if (sub) {
    camObj = sub->getStageObject(sub->getStageObjectTree()->getCurrentCameraId());
    if (camObj && camObj->getCamera()) {
      camW = camObj->getCamera()->getSize().lx;
      camH = camObj->getCamera()->getSize().ly;
    }
    if (camObj) {
      TStageObject::KeyframeMap keys;
      camObj->getKeyframes(keys);
      QVector<int> rows;
      for (const auto &k : keys) rows << k.first;
      for (int i = 0; i + 1 < rows.size(); i++) {
        const CamMotion cm = camMotion(sub->getCameraAff(rows[i]),
                                       sub->getCameraAff(rows[i + 1]), camW, camH);
        if (camDirection(cm).isEmpty()) continue;
        // a move no panel sees (keys past the shot's end) says nothing
        bool seen = false;
        for (const PanelData &p : sd.panels)
          seen = seen || (p.startFrame < rows[i + 1] && rows[i] < p.startFrame + p.duration);
        if (seen) moves.push_back({rows[i], rows[i + 1]});
      }
    }
  }
  auto inMove = [&](const PanelData &p, int mi) {
    return p.startFrame < moves[mi].r1 && moves[mi].r0 < p.startFrame + p.duration;
  };
  // a panel across two moves names the first; cameraMoves lists it in both
  auto moveOf = [&](const PanelData &p) {
    for (int mi = 0; mi < moves.size(); mi++)
      if (inMove(p, mi)) return mi;
    return -1;
  };
  for (int pi = 0; pi < (int)sd.panels.size(); pi++) {
    const PanelData &p = sd.panels[pi];
    const QString id  = QString("p%1").arg(pi + 1, 2, 10, QChar('0'));
    const QString img = QString("%1_%2_f%3_d%4.png").arg(shotName, id)
                            .arg(p.startFrame + 1, 4, 10, QChar('0')).arg(p.duration);
    const QString file = "panels/" + img;
    if (!renderRange(scene, mainRow(p.startFrame), mainRow(p.startFrame), col, nullptr,
                     -1, dir + "/" + file)) {
      if (warnings) *warnings << tr("panel %1 was not rendered").arg(pi + 1);
      return QString();
    }
    panelFiles << qMakePair(id, file);
    const QString action = p.action.simplified();
    const bool key       = !action.isEmpty();
    if (key || beat == 0) beat++;
    QJsonObject o;
    o["id"]              = id;
    o["image"]           = file;
    o["startFrame"]      = p.startFrame + 1;
    o["durationFrames"]  = p.duration;
    o["durationSeconds"] = round2(fps > 0 ? p.duration / fps : 0);
    o["key"]             = key;
    o["beat"]            = beat;
    // the same picture as the panel before: a held pose, not a new one
    const QByteArray hash = fileHash(dir + "/" + file);
    QString holdOf;
    if (!hash.isEmpty() && hash == prevHash) holdOf = prevId;
    else { prevHash = hash; prevId = id; }
    if (!holdOf.isEmpty()) o["holdOf"] = holdOf;
    o["action"] = action;
    o["dialog"] = p.dialog.simplified();
    o["notes"]  = p.notes.simplified();
    QString camText;
    if (p.cameraMoveType != PanelData::CamNone) {
      camText = p.cameraMoveLabel;
      QJsonObject cam;
      cam["move"] = p.cameraMoveLabel;
      const int last = p.startFrame + qMax(0, p.duration - 1);
      if (camObj) {
        cam["from"] = camChannels(camObj, p.startFrame);
        cam["to"]   = camChannels(camObj, last);
        writeCamMotion(cam, camMotion(sub->getCameraAff(p.startFrame),
                                      sub->getCameraAff(last), camW, camH),
                       p.duration, fps);
      }
      o["camera"] = cam;
    }
    if (moveOf(p) >= 0) {
      o["cameraMove"] = QString("m%1").arg(moveOf(p) + 1);
    }
    // casting: the assets whose column shows a drawing at the panel's start
    QJsonArray cast, layers;
    if (sub)
      for (int c = 0; c < sub->getColumnCount(); c++) {
        const TXshCell cell = sub->getCell(p.startFrame, c);
        if (cell.isEmpty() || !cell.m_level) continue;
        const QString colName = QString::fromStdString(
            sub->getStageObject(TStageObjectId::ColumnId(c))->getName()).toLower();
        const QString lvName = QString::fromStdWString(cell.m_level->getName()).toLower();
        const QString asset = assetByName.value(colName, assetByName.value(lvName));
        if (!asset.isEmpty() && !cast.contains(asset)) cast.append(asset);
      }
    for (const Column &cd : cols)
      for (const Pose &ps2 : cd.poses)
        if (ps2.start <= p.startFrame + 1 && p.startFrame + 1 < ps2.start + ps2.duration) {
          QJsonObject l;
          l["column"] = cd.folder;
          l["file"]   = ps2.file;
          layers.append(l);
        }
    o["assets"] = cast;
    if (!layers.isEmpty()) o["layers"] = layers;
    panels.append(o);
    csv << QStringList{csvField(file), QString::number(p.startFrame + 1),
                       QString::number(p.duration),
                       QString::number(round2(fps > 0 ? p.duration / fps : 0), 'f', 2),
                       key ? "1" : "0", QString::number(beat), holdOf, csvField(action),
                       csvField(p.dialog.simplified()), csvField(p.notes.simplified()),
                       csvField(camText)}.join(',');
  }

  // the moves whole, key to key, in the camera's own values
  QJsonArray cameraMoves;
  for (int mi = 0; camObj && sub && mi < moves.size(); mi++) {
    const int r0 = moves[mi].r0, r1 = moves[mi].r1;
    QJsonObject mv;
    mv["id"] = QString("m%1").arg(mi + 1);
    QJsonArray ids;
    for (int pi = 0; pi < (int)sd.panels.size(); pi++)
      if (inMove(sd.panels[pi], mi))
        ids.append(QString("p%1").arg(pi + 1, 2, 10, QChar('0')));
    mv["panels"]     = ids;
    mv["startFrame"] = r0 + 1;
    mv["endFrame"]   = r1 + 1;
    mv["from"]       = camChannels(camObj, r0);
    mv["to"]         = camChannels(camObj, r1);
    writeCamInterpolation(mv, camObj, r0, r1);
    writeCamMotion(mv, camMotion(sub->getCameraAff(r0), sub->getCameraAff(r1), camW, camH),
                   r1 - r0, fps);
    cameraMoves.append(mv);
  }

  // ── References: the breakdown's files ───────────────────────────────────
  QJsonArray assets;
  if (ps)
    for (const BreakdownEntry &be : ps->breakdown) {
      const Asset *a = m->assetByUuid(be.assetUuid);
      if (!a) continue;
      QJsonObject o;
      o["name"] = a->name;
      o["type"] = a->type;
      const QString file = a->noFile ? QString() : m->resolveAssetFile(*a);
      // A character linked to its scene: a .tnz says nothing to a generator and
      // has no levels of its own. It counts as missing until it has a sheet.
      const bool scene =
          QFileInfo(file).suffix().compare("tnz", Qt::CaseInsensitive) == 0;
      if (!a->noFile && !scene && !file.isEmpty() && QFileInfo::exists(file)) {
        if (opt.models) {
          const QString sub2 = "refs/" + safeName(a->type) + "/";
          QDir().mkpath(dir + "/" + sub2);
          const QString copy = safeName(a->name) + "__" + QFileInfo(file).fileName();
          QFile::remove(dir + "/" + sub2 + copy);
          if (QFile::copy(file, dir + "/" + sub2 + copy))
            o["file"] = sub2 + copy;
          else if (warnings)
            *warnings << tr("could not copy the file of %1").arg(a->name);
        }
      } else if (!a->noFile) {
        o["missing"] = true;
        if (scene) o["reason"] = "scene, no model sheet";
        if (opt.models && warnings)
          *warnings << (scene ? tr("%1 is linked to a scene, not to a model sheet: not copied")
                              : tr("%1 has no file")).arg(a->name);
      }
      assets.append(o);
    }
  // Said, because an empty refs/ looks the same as one that was never asked for.
  if (opt.models && warnings && (!ps || ps->breakdown.empty()))
    *warnings << tr("the breakdown is empty: no models");

  // ── Audio: the shot's slice of each sound column ────────────────────────
  QJsonArray audio;
  int n = 0;
  for (int c = 0; c < top->getColumnCount(); c++) {
    TXshColumn *column  = top->getColumn(c);
    TXshSoundColumn *sc = column ? column->getSoundColumn() : nullptr;
    if (!sc) continue;
    TSoundTrackP track = sc->getOverallSoundTrack(ts, ts + td, fps);  // end exclusive
    if (!track || track->getSampleCount() == 0) continue;
    const QString wav = shotName + "_audio" + (++n > 1 ? QString::number(n) : QString()) + ".wav";
    try {
      const TFilePath out(QString(dir + "/" + wav).toStdWString());
      if (TSystem::doesExistFileOrLevel(out)) TSystem::removeFileOrLevel(out);
      TSoundTrackWriter::save(out, track);
      audio.append(wav);
    } catch (...) {
      if (warnings) *warnings << tr("the audio was not written");
    }
  }

  // ── FCPXML: the columns as tracks ───────────────────────────────────────
  QJsonArray columnsJson;
  for (const Column &cd : cols) {
    QJsonObject o;
    o["column"] = cd.index + 1;
    o["name"]   = cd.name;
    o["folder"] = cd.folder;
    if (cd.mask) {
      o["mask"]         = true;
      o["maskInverted"] = cd.maskInverted;
    }
    if (!cd.maskedBy.isEmpty()) o["maskedBy"] = QJsonArray::fromStringList(cd.maskedBy);
    QJsonArray poses;
    for (const Pose &p : cd.poses) {
      QJsonObject q;
      q["file"]           = p.file;
      q["startFrame"]     = p.start;
      q["durationFrames"] = p.duration;
      poses.append(q);
    }
    o["poses"] = poses;
    columnsJson.append(o);
  }
  QString fcpxml;
  if (opt.layers && !cols.isEmpty()) {
    fcpxml = shotName + ".fcpxml";
    writeFcpxml(dir + "/" + fcpxml, shotName, cols, dir, td, fps, res.lx, res.ly);
  }

  // ── PSD ─────────────────────────────────────────────────────────────────
  QString psd;
  if (opt.psdMode == 1) {
    // the panels flattened, as the camera sees them, with the camera fields
    QVector<ZtoryPsdGroup> groups;
    ZtoryPsdGroup camGroup;
    for (int pi = 0; pi < (int)sd.panels.size(); pi++)
      if (sd.panels[pi].cameraMoveType != PanelData::CamNone)
        camGroup.layers << ZtoryPsdLayer{QString("CAMERA_%1").arg(panelFiles[pi].first),
                                         cameraFields(sd.panels[pi], res.lx, res.ly), true};
    camGroup.layers << ZtoryPsdLayer{"FIELD_GUIDE", fieldGuide(res.lx, res.ly), true};
    groups << camGroup;
    ZtoryPsdGroup g;
    g.name = shotName;
    for (const auto &pf : panelFiles)
      g.layers << ZtoryPsdLayer{QFileInfo(pf.second).completeBaseName(),
                                QImage(dir + "/" + pf.second), true};
    groups << g;
    psd = shotName + ".psd";
    QString why;
    const QImage merged = panelFiles.isEmpty() ? QImage()
                                               : QImage(dir + "/" + panelFiles.first().second);
    if (!ztoryWritePsd(dir + "/" + psd, res.lx, res.ly, groups, merged, &why)) {
      if (warnings) *warnings << tr("the PSD was not written: %1").arg(why);
      psd.clear();
    }
  } else if (opt.psdMode == 2 && sub) {
    // the columns in SCENE space: whole drawings, at the resolution the
    // tightest framing of the shot needs
    StageCanvas cv;
    double minCamW = 1e30;
    QVector<QVector<TPointD>> camAt(sd.panels.size());
    for (int r = 0; r < rows; r++) {
      QVector<TPointD> c;
      cameraCorners(sub, r, nullptr, &c);
      minCamW = qMin(minCamW, std::hypot(c[1].x - c[0].x, c[1].y - c[0].y));
    }
    for (int pi = 0; pi < (int)sd.panels.size(); pi++) {
      cameraCorners(sub, sd.panels[pi].startFrame, nullptr, &camAt[pi]);
      for (const TPointD &q : camAt[pi]) cv.add(q);
    }
    // A drawing with its auto-matte is two pictures in one layer, matte first.
    struct Picture { QImage img; TAffine aff; int lx, ly; };
    struct Placed { QString name; QVector<Picture> pictures; };
    auto paint = [&cv](QPainter &pt, const Placed &pl) {
      for (const Picture &pic : pl.pictures) {
        pt.setTransform(cv.transform(pic.aff, pic.lx, pic.ly));
        pt.drawImage(0, 0, pic.img);
      }
    };
    QVector<QVector<Placed>> placed(cols.size());
    for (int k = 0; k < cols.size(); k++)
      for (const Pose &p : cols[k].poses) {
        Placed pl;
        pl.name = cols[k].poses.size() > 1 ? QFileInfo(p.file).completeBaseName() : cols[k].folder;
        // Everything the render shows goes in the PSD: whole drawings where the
        // file says it all, otherwise the column's render, as the camera frames
        // it, placed where the camera is.
        bool placedOk = true;
        for (int c : {cols[k].matte, cols[k].index}) {
          if (c < 0 || (cols[k].matte >= 0 && sub->getCell(p.start - 1, c).isEmpty()))
            continue;
          Picture pic;
          placedOk = placedOk && !needsColumnRender(sub, c, p.start - 1) &&
                     drawingInStage(sub, c, p.start - 1,
                                    minCamW > 0 ? res.lx / minCamW : 1, pic.img,
                                    pic.aff, pic.lx, pic.ly);
          if (placedOk) pl.pictures << pic;
        }
        if (!placedOk) {
          const QImage rendered(dir + "/" + p.file);
          if (!rendered.isNull()) {
            const TStageObjectId camId = sub->getStageObjectTree()->getCurrentCameraId();
            const TDimensionD size     = sub->getStageObject(camId)->getCamera()->getSize();
            Picture pic;
            pic.img = rendered.convertToFormat(QImage::Format_ARGB32_Premultiplied);
            pic.lx  = rendered.width();
            pic.ly  = rendered.height();
            pic.aff = sub->getPlacement(camId, p.start - 1) *
                      TScale(size.lx * Stage::inch / pic.lx, size.ly * Stage::inch / pic.ly);
            pl.pictures = {pic};
            placedOk    = true;
          }
        }
        if (!placedOk) {
          if (warnings) *warnings << tr("%1: not rendered, left out of the PSD").arg(pl.name);
          continue;
        }
        for (const Picture &pic : pl.pictures) {
          const double hw = pic.lx / 2.0, hh = pic.ly / 2.0;
          for (const TPointD &q : {TPointD(-hw, hh), TPointD(hw, hh), TPointD(hw, -hh),
                                   TPointD(-hw, -hh)})
            cv.add(pic.aff * q);
        }
        placed[k] << pl;
      }
    cv.ppu = minCamW > 0 ? res.lx / minCamW : 1;
    const double maxSide = 16000;  // Photoshop's PSD limit is 30000
    const double big = qMax(cv.maxX - cv.minX, cv.maxY - cv.minY) * cv.ppu;
    if (big > maxSide) {
      cv.ppu *= maxSide / big;
      if (warnings) *warnings << tr("the PSD was scaled down to %1 pixels on its long side").arg(maxSide);
    }
    cv.w = qMax(1, int(std::ceil((cv.maxX - cv.minX) * cv.ppu)));
    cv.h = qMax(1, int(std::ceil((cv.maxY - cv.minY) * cv.ppu)));

    QVector<ZtoryPsdGroup> groups;
    // the camera fields: one layer while the framing stays, a new one where it changes
    ZtoryPsdGroup fields;
    QPolygonF last;
    for (int pi = 0; pi < (int)sd.panels.size(); pi++) {
      QPolygonF poly;
      for (const TPointD &q : camAt[pi]) poly << cv.px(q);
      bool same = !last.isEmpty();
      for (int i = 0; same && i < 4; i++) same = QLineF(poly[i], last[i]).length() < 1.0;
      if (same) continue;
      fields.layers.prepend(ZtoryPsdLayer{QString("FIELD_%1").arg(panelFiles[pi].first),
                                          fieldLayer(cv, poly), true});
      last = poly;
    }
    if (fields.layers.size() == 1) fields.layers[0].name = "FIELD_GUIDE";
    groups << fields;
    QImage merged(cv.w, cv.h, QImage::Format_ARGB32_Premultiplied);
    merged.fill(Qt::transparent);
    for (int k = cols.size() - 1; k >= 0; k--) {  // the higher column on top
      ZtoryPsdGroup g;
      if (placed[k].size() > 1) g.name = cols[k].folder;
      for (const Placed &pl : placed[k]) {
        QImage layer(cv.w, cv.h, QImage::Format_ARGB32_Premultiplied);
        layer.fill(Qt::transparent);
        QPainter pt(&layer);
        pt.setRenderHint(QPainter::SmoothPixmapTransform);
        paint(pt, pl);
        pt.end();
        // A mask is there to be used, not to cover the drawings: off by default.
        g.layers << ZtoryPsdLayer{cols[k].mask ? pl.name + " (mask)" : pl.name, layer,
                                  !cols[k].mask};
      }
      if (!g.layers.isEmpty()) groups << g;
    }
    {  // the flattened picture: every column's first drawing, bottom up
      QPainter pm(&merged);
      for (int k = 0; k < cols.size(); k++)
        if (!placed[k].isEmpty() && !cols[k].mask) paint(pm, placed[k][0]);
    }
    psd = shotName + ".psd";
    QString why;
    if (!ztoryWritePsd(dir + "/" + psd, cv.w, cv.h, groups, merged, &why)) {
      if (warnings) *warnings << tr("the PSD was not written: %1").arg(why);
      psd.clear();
    }
  }

  // ── The animatic clip ───────────────────────────────────────────────────
  QString clip;
  if (opt.clip) {
    clip = shotName + "_animatic.mp4";
    if (!renderRange(scene, ts, ts + td - 1, col, nullptr, -1, dir + "/" + clip)) {
      if (warnings) *warnings << tr("the animatic clip was not rendered");
      clip.clear();
    }
  }

  // ── The panel list and the manifest ─────────────────────────────────────
  QFile csvFile(dir + "/" + shotName + "_panels.csv");
  if (csvFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
    QTextStream out(&csvFile);
    out.setEncoding(QStringConverter::Utf8);
    out << csv.join('\n') << '\n';
  }
  QJsonObject manifest;
  manifest["version"]        = 2;
  manifest["scene"]          = sceneName;
  manifest["shot"]           = shotName;
  manifest["fps"]            = fps;
  manifest["width"]          = res.lx;
  manifest["height"]         = res.ly;
  manifest["durationFrames"] = td;
  manifest["panels"]         = panels;
  if (!cameraMoves.isEmpty()) {
    manifest["cameraMoves"] = cameraMoves;
    QJsonObject units;
    units["x"]        = "inch, right";
    units["y"]        = "inch, up";
    units["z"]        = "stage depth: the field grows by (1000 + z) / 1000";
    units["scale"]    = "% of the camera: bigger = wider field = zoom out";
    units["rotation"] = "degrees, counterclockwise";
    units["zoom"]     = "end/start size of the subject: < 1 = zoom out";
    units["panX"]     = "camera travel in start framings, + = right";
    units["panY"]     = "camera travel in start framings, + = up";
    units["note"] =
        "x, y, z, scale, rotation are the camera's own channels; zoom, pan and "
        "direction are measured on what it frames (parents included). A move "
        "goes from one camera key to the next. A panel's camera goes from its "
        "first to its last frame.";
    manifest["cameraUnits"] = units;
  }
  manifest["columns"]        = columnsJson;
  manifest["assets"]         = assets;
  manifest["audio"]          = audio;
  if (!fcpxml.isEmpty()) manifest["fcpxml"] = fcpxml;
  if (!psd.isEmpty()) manifest["psd"] = psd;
  if (!clip.isEmpty()) manifest["animatic"] = clip;
  QFile mf(dir + "/manifest.json");
  if (mf.open(QIODevice::WriteOnly))
    mf.write(QJsonDocument(manifest).toJson(QJsonDocument::Indented));
  return dir;
}
