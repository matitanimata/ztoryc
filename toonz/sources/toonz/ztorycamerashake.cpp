#include "ztorycamerashake.h"

#include "menubarcommandids.h"
#include "tapp.h"
#include "cellselection.h"

#include "toonz/tframehandle.h"
#include "toonz/tobjecthandle.h"
#include "toonz/toonzscene.h"
#include "toonz/tscenehandle.h"
#include "toonz/tstageobject.h"
#include "toonz/tstageobjecttree.h"
#include "toonz/txsheet.h"
#include "toonz/txsheethandle.h"
#include "toonzqt/doublefield.h"
#include "toonzqt/menubarcommand.h"
#include "tdoubleparam.h"
#include "tdoublekeyframe.h"
#include "tundo.h"

#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSpinBox>

#include <algorithm>
#include <vector>

namespace {

using Keys = std::vector<TDoubleKeyframe>;

Keys keysOf(const TDoubleParam *p) {
  Keys ks;
  for (int i = 0; i < p->getKeyframeCount(); i++)
    ks.push_back(p->getKeyframe(i));
  return ks;
}

//! Replaces every key of \p p with \p ks (sorted by frame), keeping the
//! «type of the segment before» of each key consistent with its neighbour —
//! TDoubleParam reads it when keys are appended.
void writeKeys(TDoubleParam *p, Keys ks) {
  std::sort(ks.begin(), ks.end());
  for (size_t i = 0; i < ks.size(); i++)
    ks[i].m_prevType = i ? ks[i - 1].m_type : TDoubleKeyframe::None;
  p->clearKeyframes();
  for (const TDoubleKeyframe &k : ks) p->setKeyframe(k);
}

//! The type of the segment that frame \p f falls in: the type of the last
//! key at or before it. None before the first key.
TDoubleKeyframe::Type segmentTypeAt(const Keys &ks, double f) {
  TDoubleKeyframe::Type t = TDoubleKeyframe::None;
  for (const TDoubleKeyframe &k : ks)
    if (k.m_frame <= f) t = k.m_type;
  return t;
}

bool isComputed(TDoubleKeyframe::Type t) {
  return t == TDoubleKeyframe::Expression || t == TDoubleKeyframe::File ||
         t == TDoubleKeyframe::SimilarShape;
}

//! The new keys of one channel. \p seed keeps X and Y independent: with the
//! same numbers the camera would only move along a diagonal.
Keys shaken(const TDoubleParam *orig, const CameraShakeParams &prm,
            double amplitude, quint32 seed) {
  const Keys before = keysOf(orig);
  const int f0      = prm.from - 1;  // 0-based from here on
  const int f1      = f0 + prm.duration - 1;
  const int after   = f1 + 1;

  Keys ks;
  bool keyAtAnchor = false, keyAfter = false;
  for (const TDoubleKeyframe &k : before) {
    if (k.m_frame >= f0 && k.m_frame <= f1) continue;  // rewritten below
    if (k.m_frame == f0 - 1) keyAtAnchor = true;
    if (k.m_frame == after) keyAfter = true;
    ks.push_back(k);
  }

  // Before the stretch: the camera stays where it was. Without this key the
  // frames before it would take the value of the first shaken key.
  if (f0 > 0 && !keyAtAnchor) {
    TDoubleKeyframe k(f0 - 1, orig->getValue(f0 - 1));
    k.m_type = TDoubleKeyframe::Linear;
    k.m_isKeyframe = true;  // as a key made by hand (setValue)
    ks.push_back(k);
  }

  QRandomGenerator rng(seed);
  const TDoubleKeyframe::Type shakeType =
      prm.step > 1 ? TDoubleKeyframe::Constant : TDoubleKeyframe::Linear;
  for (int i = 0; i < prm.duration; i += prm.step) {
    const int f       = f0 + i;
    const double fade = prm.fadeOut ? 1.0 - double(i) / prm.duration : 1.0;
    const double off  = (rng.generateDouble() * 2.0 - 1.0) * amplitude * fade;
    TDoubleKeyframe k(f, orig->getValue(f) + off);
    k.m_type = shakeType;
    k.m_isKeyframe = true;  // as a key made by hand (setValue)
    ks.push_back(k);
  }

  // After the stretch: back on the original curve, continuing as it did. A
  // Speed In/Out segment would need handles fitted to the new key, so it
  // continues as Linear instead.
  if (!keyAfter) {
    TDoubleKeyframe::Type t = segmentTypeAt(before, after);
    if (t == TDoubleKeyframe::None || t == TDoubleKeyframe::SpeedInOut)
      t = TDoubleKeyframe::Linear;
    TDoubleKeyframe k(after, orig->getValue(after));
    k.m_type = t;
    k.m_isKeyframe = true;  // as a key made by hand (setValue)
    ks.push_back(k);
  }
  return ks;
}

class CameraShakeUndo final : public TUndo {
  TXsheet *m_xsh;
  TStageObjectId m_id;
  Keys m_beforeX, m_beforeY, m_afterX, m_afterY;

  void put(const Keys &x, const Keys &y) const {
    TStageObject *cam = m_xsh->getStageObject(m_id);
    writeKeys(cam->getParam(TStageObject::T_X), x);
    writeKeys(cam->getParam(TStageObject::T_Y), y);
    TApp::instance()->getCurrentXsheet()->notifyXsheetChanged();
    TApp::instance()->getCurrentObject()->notifyObjectIdChanged(false);
  }

public:
  CameraShakeUndo(TXsheet *xsh, TStageObjectId id, Keys bx, Keys by, Keys ax,
                  Keys ay)
      : m_xsh(xsh), m_id(id), m_beforeX(bx), m_beforeY(by), m_afterX(ax),
        m_afterY(ay) {}
  void undo() const override { put(m_beforeX, m_beforeY); }
  void redo() const override { put(m_afterX, m_afterY); }
  int getSize() const override {
    return sizeof(*this) + sizeof(TDoubleKeyframe) *
                               (m_beforeX.size() + m_beforeY.size() +
                                m_afterX.size() + m_afterY.size());
  }
  QString getHistoryString() override { return QObject::tr("Camera Shake"); }
};

}  // namespace

//============================================================================

QString ZtoryCameraShake::apply(TXsheet *xsh, const TStageObjectId &cameraId,
                                const CameraShakeParams &prm) {
  if (!xsh) return QObject::tr("No xsheet is open.");
  if (prm.duration < 1 || prm.from < 1 || prm.step < 1)
    return QObject::tr("The stretch to shake is empty.");
  // Looked up without creating: asking the xsheet would make a camera.
  TStageObject *cam =
      xsh->getStageObjectTree()->getStageObject(cameraId, false);
  if (!cam) return QObject::tr("This xsheet has no camera.");

  TDoubleParam *px = cam->getParam(TStageObject::T_X);
  TDoubleParam *py = cam->getParam(TStageObject::T_Y);
  const Keys bx = keysOf(px), by = keysOf(py);

  // An expression or a file drives the camera here: adding keys on top would
  // break it, and its value is not ours to bake. Said, not overwritten.
  const int f0 = prm.from - 1, after = f0 + prm.duration;
  for (const Keys *ks : {&bx, &by})
    for (int f = std::max(0, f0 - 1); f <= after; f++)
      if (isComputed(segmentTypeAt(*ks, f)))
        return QObject::tr(
            "The camera is driven by an expression or a file around frame "
            "%1: nothing was written. Remove it first, or shake another "
            "stretch.")
            .arg(f + 1);

  const quint32 seed = quint32(prm.variation) * 2u;
  const Keys ax      = shaken(px, prm, prm.ampX, seed);
  const Keys ay      = shaken(py, prm, prm.ampY, seed + 1u);

  auto *undo = new CameraShakeUndo(xsh, cameraId, bx, by, ax, ay);
  undo->redo();
  TUndoManager::manager()->add(undo);
  TApp::instance()->getCurrentScene()->setDirtyFlag(true);
  return QString();
}

//============================================================================

ZtoryCameraShakePopup::ZtoryCameraShakePopup()
    // Modal: a non-modal dialog opens behind a fullscreen main window.
    : DVGui::Dialog(TApp::instance()->getMainWindow(), true, false,
                    "ZtoryCameraShake") {
  setWindowTitle(tr("Camera Shake"));

  auto *top  = new QWidget(this);
  auto *grid = new QGridLayout(top);
  grid->setContentsMargins(8, 8, 8, 8);
  grid->setHorizontalSpacing(8);
  grid->setVerticalSpacing(6);

  m_from = new QSpinBox(top);
  m_from->setRange(1, 100000);
  m_duration = new QSpinBox(top);
  m_duration->setRange(1, 10000);
  m_duration->setValue(12);
  m_duration->setSuffix(tr(" frames"));

  m_ampX = new DVGui::MeasuredDoubleLineEdit(top);
  m_ampX->setMeasure("length.x");
  m_ampX->setValue(0.15);
  m_ampY = new DVGui::MeasuredDoubleLineEdit(top);
  m_ampY->setMeasure("length.y");
  m_ampY->setValue(0.15);

  m_step = new QComboBox(top);
  m_step->addItem(tr("on 1s"), 1);
  m_step->addItem(tr("on 2s"), 2);
  m_step->addItem(tr("on 3s"), 3);
  m_step->setToolTip(tr("How often the camera jumps to a new position."));

  m_fade = new QCheckBox(tr("Fade out"), top);
  m_fade->setChecked(true);
  m_fade->setToolTip(tr("The shake dies down to nothing by the last frame."));

  m_variation = new QSpinBox(top);
  m_variation->setRange(1, 9999);
  m_variation->setToolTip(
      tr("Another number gives another shake; the same number, the same."));

  int r = 0;
  grid->addWidget(new QLabel(tr("From frame:"), top), r, 0, Qt::AlignRight);
  grid->addWidget(m_from, r++, 1);
  grid->addWidget(new QLabel(tr("Duration:"), top), r, 0, Qt::AlignRight);
  grid->addWidget(m_duration, r++, 1);
  grid->addWidget(new QLabel(tr("Horizontal:"), top), r, 0, Qt::AlignRight);
  grid->addWidget(m_ampX, r++, 1);
  grid->addWidget(new QLabel(tr("Vertical:"), top), r, 0, Qt::AlignRight);
  grid->addWidget(m_ampY, r++, 1);
  grid->addWidget(new QLabel(tr("Timing:"), top), r, 0, Qt::AlignRight);
  grid->addWidget(m_step, r++, 1);
  grid->addWidget(m_fade, r++, 1);
  grid->addWidget(new QLabel(tr("Variation:"), top), r, 0, Qt::AlignRight);
  grid->addWidget(m_variation, r++, 1);

  m_note = new QLabel(top);
  m_note->setWordWrap(true);
  grid->addWidget(m_note, r++, 0, 1, 2);

  auto *applyBt  = new QPushButton(tr("Apply"), this);
  auto *cancelBt = new QPushButton(tr("Cancel"), this);
  addWidget(top);
  addButtonBarWidget(applyBt, cancelBt);
  connect(applyBt, &QPushButton::clicked, this,
          &ZtoryCameraShakePopup::onApply);
  connect(cancelBt, &QPushButton::clicked, this, &QDialog::reject);
}

void ZtoryCameraShakePopup::showEvent(QShowEvent *) {
  m_note->clear();
  // Cells selected (typically in the camera column): that stretch.
  if (auto *sel = dynamic_cast<TCellSelection *>(TSelection::getCurrent()))
    if (!sel->isEmpty()) {
      int r0, c0, r1, c1;
      sel->getSelectedCells(r0, c0, r1, c1);
      if (r1 > r0) {
        m_from->setValue(r0 + 1);
        m_duration->setValue(r1 - r0 + 1);
        return;
      }
    }
  // Otherwise from where the user is: the frame on screen.
  m_from->setValue(TApp::instance()->getCurrentFrame()->getFrame() + 1);
}

void ZtoryCameraShakePopup::onApply() {
  // Any xsheet, any scene: the camera of the xsheet open now (Franco,
  // 2026-11-28: a shot is not always part of a storyboard).
  CameraShakeParams prm;
  prm.from      = m_from->value();
  prm.duration  = m_duration->value();
  prm.step      = m_step->currentData().toInt();
  prm.ampX      = m_ampX->getValue();
  prm.ampY      = m_ampY->getValue();
  prm.fadeOut   = m_fade->isChecked();
  prm.variation = m_variation->value();

  TXsheet *xsh = TApp::instance()->getCurrentXsheet()->getXsheet();
  const QString why = ZtoryCameraShake::apply(
      xsh, xsh ? xsh->getStageObjectTree()->getCurrentCameraId()
               : TStageObjectId(),
      prm);
  if (!why.isEmpty()) {
    m_note->setText(why);
    return;
  }
  accept();
}

//============================================================================

OpenPopupCommandHandler<ZtoryCameraShakePopup> openZtoryCameraShake(
    MI_ZtoryCameraShake);
