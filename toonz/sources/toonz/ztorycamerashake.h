#pragma once

//============================================================================
// ZtoryCameraShake — «Camera Shake...»: makes the shot's camera tremble.
//
// Franco, 2026-11-28: a camera shake command, on the camera itself rather
// than as an effect, so that it shows in the viewer while animating and in
// every export.
//
// ── WHY KEYS AND NOT AN EXPRESSION ─────────────────────────────────────────
// An expression segment REPLACES the curve (tdoubleparam.cpp, case
// Expression): `random_s(...)` on the camera X would erase a pan already
// animated there. And the Monitor's cut and merge shift and trim the CAMERA
// KEYS of a shot (ztoryanimatic.cpp: trim/shift of CameraId) — an expression
// written with the absolute frame number would fall out of step after a cut,
// and a shake parked on a parent pegbar would be left behind.
// So the shake is written as ordinary keys: on each frame of the stretch, the
// value the camera already had there PLUS the tremble. A pan stays, with the
// shake on top; the keys travel with cuts like every other camera key.
//============================================================================

#include "toonz/tstageobjectid.h"
#include "toonzqt/dvdialog.h"

#include <QString>

class TXsheet;
class QSpinBox;
class QCheckBox;
class QComboBox;
class QLabel;
namespace DVGui {
class MeasuredDoubleLineEdit;
}

struct CameraShakeParams {
  int from     = 1;   //!< first frame shaken, 1-based like the xsheet
  int duration = 12;  //!< how many frames
  int step     = 1;   //!< a new position every 1, 2 or 3 frames
  double ampX  = 0;   //!< largest horizontal move, internal units (inches)
  double ampY  = 0;   //!< largest vertical move, internal units (inches)
  bool fadeOut = true;  //!< the shake dies down to nothing by the last frame
  int variation = 1;    //!< another number, another shake: same number, same
};

namespace ZtoryCameraShake {

//! Writes the shake on the X and Y of camera \p cameraId of \p xsh, with ONE
//! undo. Returns an empty string, or why nothing was written.
QString apply(TXsheet *xsh, const TStageObjectId &cameraId,
              const CameraShakeParams &params);

}  // namespace ZtoryCameraShake

class ZtoryCameraShakePopup final : public DVGui::Dialog {
  Q_OBJECT

public:
  ZtoryCameraShakePopup();

protected:
  void showEvent(QShowEvent *) override;

private slots:
  void onApply();

private:
  QSpinBox *m_from      = nullptr;
  QSpinBox *m_duration  = nullptr;
  DVGui::MeasuredDoubleLineEdit *m_ampX = nullptr;
  DVGui::MeasuredDoubleLineEdit *m_ampY = nullptr;
  QComboBox *m_step     = nullptr;
  QCheckBox *m_fade     = nullptr;
  QSpinBox *m_variation = nullptr;
  QLabel *m_note        = nullptr;
};
