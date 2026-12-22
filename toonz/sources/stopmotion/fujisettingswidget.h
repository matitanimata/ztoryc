#pragma once
#ifndef FUJISETTINGSWIDGET_H
#define FUJISETTINGSWIDGET_H

#include "fujiwificamera.h"

#include <QCoreApplication>
#include <QWidget>

class QCheckBox;
class QComboBox;
class QGridLayout;
class QLabel;
class QPushButton;

// Camera settings of a Fujifilm camera on Wi-Fi, in the Stop Motion panel.
class FujiSettingsWidget final : public QWidget {
  Q_DECLARE_TR_FUNCTIONS(FujiSettingsWidget)

public:
  FujiSettingsWidget(FujiWifiCamera *camera, QWidget *parent = nullptr);

private:
  FujiWifiCamera *m_camera;
  QLabel *m_shutter, *m_aperture, *m_exposure, *m_focus;
  QWidget *m_exposureTitle, *m_exposureRow;
  QComboBox *m_iso, *m_film, *m_whiteBalance;
  QCheckBox *m_focusLock, *m_focusPick;
  QPushButton *m_focusButton;

  QWidget *stepRow(QLabel *&value, FujiWifiCamera::Change what);
  void refresh();
};

#endif  // FUJISETTINGSWIDGET_H
