#include "fujisettingswidget.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>

namespace {

QString shutterText(quint32 value) {
  if (!value || value == 0xFFFFFFFF) return "-";
  double n = (value & 0x0FFFFFFF) / 1000.0;
  // the high bit means a fraction of a second
  return (value & 0x80000000 ? QString("1/%1 s") : QString("%1 s")).arg(n);
}

QString apertureText(quint32 value) {
  if (!value || value == 0xFFFF) return "-";
  return QString("f/%1").arg(value / 100.0);
}

QString isoText(quint32 value) {
  quint32 iso = value & 0x00FFFFFF;
  if (value & 0x80000000)
    return FujiSettingsWidget::tr("Auto (up to %1)").arg(iso);
  return QString::number(iso);
}

QString filmText(quint32 value) {
  static const char *names[] = {
      "PROVIA / Standard", "Velvia / Vivid",    "ASTIA / Soft",
      "Monochrome",        "Sepia",             "PRO Neg. Hi",
      "PRO Neg. Std",      "Monochrome + Ye",   "Monochrome + R",
      "Monochrome + G",    "CLASSIC CHROME"};
  if (value >= 1 && value <= 11) return names[value - 1];
  return QString("0x%1").arg(value, 0, 16);
}

QString whiteBalanceText(quint32 value) {
  switch (value) {
  case 0x0002:
    return FujiSettingsWidget::tr("Auto");
  case 0x0004:
    return FujiSettingsWidget::tr("Fine");
  case 0x0006:
    return FujiSettingsWidget::tr("Incandescent");
  case 0x8001:
  case 0x8002:
  case 0x8003:
    return FujiSettingsWidget::tr("Fluorescent %1").arg(value - 0x8000);
  case 0x8006:
    return FujiSettingsWidget::tr("Shade");
  case 0x800A:
    return FujiSettingsWidget::tr("Underwater");
  case 0x800B:
    return FujiSettingsWidget::tr("Color temperature");
  case 0x800C:
    return FujiSettingsWidget::tr("Custom");
  }
  return QString("0x%1").arg(value, 0, 16);
}

void fill(QComboBox *combo, const QList<quint32> &values, quint32 current,
          QString (*text)(quint32)) {
  // not while the user is choosing
  if (combo->view()->isVisible()) return;
  QSignalBlocker blocker(combo);
  combo->clear();
  for (quint32 value : values) combo->addItem(text(value), value);
  combo->setCurrentIndex(combo->findData(current));
  combo->setEnabled(!values.isEmpty());
}

}  // namespace

FujiSettingsWidget::FujiSettingsWidget(FujiWifiCamera *camera, QWidget *parent)
    : QWidget(parent), m_camera(camera) {
  auto *layout = new QGridLayout(this);
  layout->setSpacing(5);

  QWidget *shutterRow  = stepRow(m_shutter, FujiWifiCamera::StepShutter);
  QWidget *apertureRow = stepRow(m_aperture, FujiWifiCamera::StepAperture);
  m_exposureRow        = stepRow(m_exposure, FujiWifiCamera::StepExposure);
  m_exposureTitle      = new QLabel(tr("Exposure:"), this);
  m_iso                = new QComboBox(this);
  m_film               = new QComboBox(this);
  m_whiteBalance       = new QComboBox(this);
  for (QComboBox *combo : {m_iso, m_film, m_whiteBalance})
    combo->setSizeAdjustPolicy(QComboBox::AdjustToContents);

  auto *focusRow    = new QWidget(this);
  auto *focusLayout = new QHBoxLayout(focusRow);
  focusLayout->setContentsMargins(0, 0, 0, 0);
  m_focusButton = new QPushButton(tr("Focus"), this);
  m_focusButton->setToolTip(tr("Focus on the square, like a half press."));
  m_focusPick = new QCheckBox(tr("Move point"), this);
  m_focusPick->setToolTip(
      tr("Click on the live view to move the focus point, without focusing."));
  m_focusLock = new QCheckBox(tr("Lock focus"), this);
  m_focusLock->setToolTip(
      tr("Disables the Focus button, so the focus is not changed by mistake."));
  m_focus = new QLabel(this);
  focusLayout->addWidget(m_focusButton);
  focusLayout->addWidget(m_focusPick);
  focusLayout->addWidget(m_focusLock);
  focusLayout->addWidget(m_focus, 1);

  int row  = 0;
  auto add = [&](QWidget *title, QWidget *control) {
    layout->addWidget(title, row, 0, Qt::AlignRight);
    layout->addWidget(control, row++, 1, Qt::AlignLeft);
  };
  add(new QLabel(tr("Shutter:"), this), shutterRow);
  add(new QLabel(tr("Aperture:"), this), apertureRow);
  add(m_exposureTitle, m_exposureRow);
  add(new QLabel(tr("ISO:"), this), m_iso);
  add(new QLabel(tr("Film Simulation:"), this), m_film);
  add(new QLabel(tr("White Balance:"), this), m_whiteBalance);
  add(new QLabel(tr("Focus:"), this), focusRow);
  layout->setColumnStretch(1, 1);

  auto choose = [this](QComboBox *combo, FujiWifiCamera::Change what) {
    connect(combo, QOverload<int>::of(&QComboBox::activated), this,
            [=](int index) {
              m_camera->change(what, combo->itemData(index).toUInt());
            });
  };
  choose(m_iso, FujiWifiCamera::Iso);
  choose(m_film, FujiWifiCamera::FilmSimulation);
  choose(m_whiteBalance, FujiWifiCamera::WhiteBalance);
  connect(m_focusButton, &QPushButton::clicked, this,
          [this]() { m_camera->change(FujiWifiCamera::Focus); });
  connect(m_focusLock, &QCheckBox::toggled, this,
          [this](bool on) { m_focusButton->setEnabled(!on); });
  connect(m_focusPick, &QCheckBox::toggled, this,
          [this](bool on) { m_camera->setPickingFocus(on); });
  connect(m_camera, &FujiWifiCamera::settingsChanged, this,
          [this]() { refresh(); });
  refresh();
}

QWidget *FujiSettingsWidget::stepRow(QLabel *&value,
                                     FujiWifiCamera::Change what) {
  auto *row    = new QWidget(this);
  auto *layout = new QHBoxLayout(row);
  layout->setContentsMargins(0, 0, 0, 0);
  auto *down = new QPushButton("<", row);
  auto *up   = new QPushButton(">", row);
  value      = new QLabel(row);
  value->setAlignment(Qt::AlignCenter);
  value->setMinimumWidth(70);
  down->setFixedWidth(28);
  up->setFixedWidth(28);
  layout->addWidget(down);
  layout->addWidget(value);
  layout->addWidget(up);
  connect(down, &QPushButton::clicked, this,
          [this, what]() { m_camera->change(what, 0); });
  connect(up, &QPushButton::clicked, this,
          [this, what]() { m_camera->change(what, 1); });
  return row;
}

void FujiSettingsWidget::refresh() {
  FujiWifiCamera::Settings s = m_camera->settings();
  m_shutter->setText(shutterText(s.shutter));
  m_aperture->setText(apertureText(s.aperture));
  m_exposure->setText(QString("%1 EV").arg(s.exposure / 1000.0, 0, 'f', 1));
  m_exposureTitle->setVisible(s.hasExposure);
  m_exposureRow->setVisible(s.hasExposure);
  fill(m_iso, s.isoValues, s.iso, isoText);
  fill(m_film, s.filmValues, s.filmSimulation, filmText);
  fill(m_whiteBalance, s.whiteBalanceValues, s.whiteBalance, whiteBalanceText);
  m_focusPick->setChecked(m_camera->isPickingFocus());
  // the X-E2 reports 1 while it holds a focus and 2 when it failed
  m_focus->setText(s.pickedPoint       ? QString()
                   : s.focusPending ? QString()
                   : s.focusFailed || s.focusState == 2 ? tr("Not in focus")
                   : s.focusState == 1 ? tr("In focus")
                                       : QString());
}
