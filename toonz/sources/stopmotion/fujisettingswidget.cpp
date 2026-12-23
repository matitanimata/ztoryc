#include "fujisettingswidget.h"

#include "stopmotion.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QElapsedTimer>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QSignalBlocker>

#include <algorithm>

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

// Histogram of the live view, with the share of burnt and black pixels.
// Indicative only: it reads the small live view, not the photo.
class LevelsView final : public QWidget {
  int m_bins[3][256] = {};  // red, green, blue
  int m_highest    = 0;
  double m_burnt   = 0, m_black = 0;  // percentages
  QElapsedTimer m_sinceUpdate;

public:
  explicit LevelsView(QWidget *parent) : QWidget(parent) {
    setFixedSize(256, 80);
  }

  void read(const TRaster32P &image) {
    // a few times a second are enough to judge the exposure
    if (!image || !isVisible() ||
        (m_sinceUpdate.isValid() && m_sinceUpdate.elapsed() < 250))
      return;
    m_sinceUpdate.start();

    std::fill(&m_bins[0][0], &m_bins[0][0] + 3 * 256, 0);
    int burnt = 0, black = 0, total = 0;
    image->lock();
    for (int y = 0; y < image->getLy(); y += 2) {
      const TPixel32 *pix = image->pixels(y);
      for (int x = 0; x < image->getLx(); x += 2, ++total) {
        int r = pix[x].r, g = pix[x].g, b = pix[x].b;
        ++m_bins[0][r];
        ++m_bins[1][g];
        ++m_bins[2][b];
        // one channel at the limit has already lost its detail
        if (r >= 250 || g >= 250 || b >= 250) ++burnt;
        if (r <= 5 && g <= 5 && b <= 5) ++black;
      }
    }
    image->unlock();
    if (!total) return;
    // the two ends do not set the scale: a black frame would flatten the rest
    m_highest = 0;
    for (auto &channel : m_bins)
      m_highest = std::max(m_highest,
                           *std::max_element(channel + 1, channel + 255));
    m_burnt   = 100.0 * burnt / total;
    m_black   = 100.0 * black / total;
    update();
  }

protected:
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.fillRect(rect(), QColor(30, 30, 30));
    int graph = height() - 16;
    // added light: where the three channels overlap the graph turns white
    const QColor colors[3] = {QColor(190, 0, 0), QColor(0, 170, 0),
                              QColor(0, 60, 210)};
    p.setCompositionMode(QPainter::CompositionMode_Plus);
    if (m_highest > 0)
      for (int c = 0; c < 3; ++c)
        for (int i = 0; i < 256; ++i) {
          int h = std::min(graph, m_bins[c][i] * graph / m_highest);
          p.fillRect(i, graph - h, 1, h, colors[c]);
        }
    p.setCompositionMode(QPainter::CompositionMode_SourceOver);
    bool warn = m_burnt >= 0.5;
    if (warn) p.fillRect(252, 0, 4, graph, QColor(230, 60, 60));
    QRect text(2, graph, width() - 4, 16);
    p.setPen(QColor(190, 190, 190));
    p.drawText(text, Qt::AlignLeft | Qt::AlignVCenter,
               FujiSettingsWidget::tr("Black %1%").arg(m_black, 0, 'f', 1));
    if (warn) p.setPen(QColor(255, 90, 90));
    p.drawText(text, Qt::AlignRight | Qt::AlignVCenter,
               FujiSettingsWidget::tr("Burnt %1%").arg(m_burnt, 0, 'f', 1));
  }
};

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
  // the widest row: it spans the other columns, so that it does not push the
  // histogram away from the shooting values
  layout->addWidget(new QLabel(tr("Focus:"), this), row, 0, Qt::AlignRight);
  layout->addWidget(focusRow, row++, 1, 1, 3, Qt::AlignLeft);
  auto *levels = new LevelsView(this);
  levels->setToolTip(
      tr("Levels of the live view. Burnt: pixels with no detail left."));
  // right beside the shooting values
  layout->addWidget(levels, 0, 2, 4, 1, Qt::AlignRight | Qt::AlignTop);
  connect(StopMotion::instance(), &StopMotion::newLiveViewImageReady, levels,
          [levels]() { levels->read(StopMotion::instance()->m_liveViewImage); });
  layout->setColumnStretch(3, 1);
  layout->setColumnMinimumWidth(2, 256 + 24);  // air after the arrows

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
