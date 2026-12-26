

#include "startuppopup.h"
#include "ztoryinstance.h"
#include <QMenu>
#include <QTimer>
#include <QCursor>

// Tnz6 includes
#include "mainwindow.h"
#include "tapp.h"
#include "iocommand.h"
#include "ztoryassetimport.h"
#include "toutputproperties.h"
#include "toonzqt/flipconsole.h"
#include "menubarcommandids.h"
#include "tenv.h"
#include "toonz/stage.h"
#include "projectpopup.h"
#include "ztorymodel.h"
#include "ztorycharacter.h"
#include "ztorysceneclass.h"
#include "ztorytaskflow.h"
#include "ztorystartup.h"
#include "columncommand.h"

// TnzQt includes
#include "toonzqt/menubarcommand.h"
#include "toonzqt/gutil.h"
#include "toonzqt/doublefield.h"
#include "toonzqt/lineedit.h"
#include "toonzqt/icongenerator.h"

// TnzLib includes
#include "toonz/toonzscene.h"
#include "toonz/txsheet.h"
#include "toonz/levelproperties.h"
#include "toonz/sceneproperties.h"
#include "toonz/tcamera.h"
#include "toonz/tscenehandle.h"
#include "toonz/levelset.h"
#include "toonz/txsheethandle.h"
#include "toonz/preferences.h"
#include "toonz/tproject.h"

// TnzCore includes
#include "tsystem.h"
#include "filebrowsermodel.h"

// Qt includes
#include <QHBoxLayout>
#include <QComboBox>
#include <QPushButton>
#include <QMainWindow>
#include <QApplication>
#include <QScreen>
#include <QMessageBox>
#include <QFileInfo>
#include <QTextStream>
#include <QFrame>
#include <QGroupBox>
#include <QPainter>
#include <QRegularExpression>
#include <QFile>
#include <QDateTime>
#include <QScrollBar>
#include <QMouseEvent>
#include <QToolButton>
#include <QToolTip>
#include <QDesktopServices>
#include <QCloseEvent>
#include <QCheckBox>
#include <QFileDialog>

using namespace std;
using namespace DVGui;

namespace {

// the first value in the preset list
const QString custom = QObject::tr("<custom>");

void removeAll(QLayout *layout) {
  QLayoutItem *child;
  while (layout->count() != 0) {
    child = layout->takeAt(0);
    if (child->layout() != 0) {
      removeAll(child->layout());
    } else if (child->widget() != 0) {
      delete child->widget();
    }

    delete child;
  }
}

QString removeZeros(QString srcStr) {
  if (!srcStr.contains('.')) return srcStr;

  for (int i = srcStr.length() - 1; i >= 0; i--) {
    if (srcStr.at(i) == '0')
      srcStr.chop(1);
    else if (srcStr.at(i) == '.') {
      srcStr.chop(1);
      break;
    } else
      break;
  }
  return srcStr;
}
}  // namespace

//=============================================================================
/*! \class StartupPopup
                \brief The StartupPopup class provides a modal dialog to
   bring up recent files or create a new scene.

                Inherits \b Dialog.
*/
//-----------------------------------------------------------------------------

// Live instances (any mode), used to avoid spawning duplicate popups when the
// project is changed from the file browser tree (makeCurrent()).
static QList<StartupPopup *> s_instances;

StartupPopup *StartupPopup::visibleDefaultInstance() {
  for (StartupPopup *p : s_instances)
    if (p && p->isVisible()) return p;
  return nullptr;
}

StartupPopup::~StartupPopup() { s_instances.removeAll(this); }

StartupPopup::StartupPopup(Mode mode)
    : Dialog(TApp::instance()->getMainWindow(), true, true, "StartupPopup")
    , m_mode(mode) {
  setObjectName("StartupPopup");
  s_instances.append(this);
  switch (mode) {
    case CreateMode:      setWindowTitle(tr("Create New Scene"));        break;
    case LoadMode:        setWindowTitle(tr("Load Scene"));              break;
    case LoadSubSceneMode:setWindowTitle(tr("Load Scene as Sub-Scene")); break;
    default:              setWindowTitle(tr("Ztoryc Startup"));          break;
  }
  // Only DefaultMode blocks the OS close button.
  setWindowFlag(Qt::WindowCloseButtonHint, mode != DefaultMode);

  m_projectBox = new QGroupBox(tr("Current Project"), this);
  m_scenesTab  = new QTabWidget();
  m_recentBox  = new QGroupBox(tr("Recent Scenes [Project]"), this);
  m_projectBox->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
  m_nameFld               = new LineEdit(this);
  m_pathFld               = new FileField(this);
  QString currProjectPath = TProjectManager::instance()
                                ->getCurrentProjectPath()
                                .getParentDir()
                                .getQString();
  m_projectsCB              = new QComboBox(this);
  m_sceneNameLabel          = new QLabel(tr("Scene Name:"));
  m_widthLabel              = new QLabel(tr("Width:"), this);
  m_widthFld                = new MeasuredDoubleLineEdit(this);
  m_heightLabel             = new QLabel(tr("Height:"), this);
  m_heightFld               = new MeasuredDoubleLineEdit(this);
  m_dpiLabel                = new QLabel(tr("DPI:"), this);
  m_dpiFld                  = new DoubleLineEdit(this, 120);
  m_resXLabel               = new QLabel(tr("X"), this);
  m_resXFld                 = new DoubleLineEdit(this);
  m_resYFld                 = new DoubleLineEdit(this);
  m_resTextLabel            = new QLabel(tr("Resolution:"), this);
  m_fpsLabel                = new QLabel(tr("Frame Rate:"), this);
  m_fpsFld                  = new DoubleLineEdit(this, 24.0);
  m_cameraSettingsWidget    = new CameraSettingsWidget(false);
  m_presetCombo             = new QComboBox(this);
  m_unitsLabel              = new QLabel(tr("Units:"), this);
  m_unitsCB                 = new QComboBox(this);
  m_addPresetBtn            = new QPushButton(tr("Add"), this);
  m_removePresetBtn         = new QPushButton(tr("Remove"), this);
  m_showAtStartCB           = new QCheckBox(tr("Show this at startup"), this);
  m_autoSaveOnCB            = new QCheckBox(tr("Automatically Save Every "));
  m_autoSaveTimeFld         = new IntLineEdit(this, 10);
  QPushButton *createButton = new QPushButton(tr("Create Scene"), this);
  QPushButton *newProjectButton = new QPushButton(tr("New Project..."), this);

  // "Open Another Scene" removed — Explore Folder covers this use case.
  QStringList type;
  type << tr("pixel") << tr("cm") << tr("mm") << tr("inch") << tr("field");
  m_unitsCB->addItems(type);

  QPushButton *openProjectButton =
      new QPushButton(tr("Open Project..."), this);
  QPushButton *exploreProjectButton =
      new QPushButton(tr("Explore Folder"), this);

  m_existingList = new StartupScenesList(this, QSize(96, 54));

  // Exclude all character which cannot fit in a filepath (Win).
  // Dots are also prohibited since they are internally managed by Toonz.
  QRegularExpression rx("[^\\\\/:?*.\"<>|]+");
  m_nameFld->setValidator(new QRegularExpressionValidator(rx, this));

  m_widthFld->setMeasure("camera.lx");
  m_heightFld->setMeasure("camera.ly");
  m_widthFld->setFixedWidth(60);
  m_heightFld->setFixedWidth(60);
  m_resXFld->setFixedWidth(60);
  m_resYFld->setFixedWidth(60);
  m_dpiFld->setFixedWidth(60);

  m_widthFld->setRange(0.1, (std::numeric_limits<double>::max)());
  m_heightFld->setRange(0.1, (std::numeric_limits<double>::max)());
  m_fpsFld->setRange(1.0, (std::numeric_limits<double>::max)());
  m_fpsFld->setFixedWidth(30);
  m_dpiFld->setRange(1.0, (std::numeric_limits<double>::max)());
  m_resXFld->setRange(0.1, (std::numeric_limits<double>::max)());
  m_resYFld->setRange(0.1, (std::numeric_limits<double>::max)());
  m_autoSaveTimeFld->setRange(1, (std::numeric_limits<int>::max)());
  m_autoSaveOnCB->setChecked(Preferences::instance()->isAutosaveEnabled());
  m_autoSaveOnCB->setStyleSheet("QCheckBox{ background-color: none; }");
  m_autoSaveTimeFld->setEnabled(m_autoSaveOnCB->isChecked());
  m_autoSaveTimeFld->setValue(Preferences::instance()->getAutosavePeriod());
  m_showAtStartCB->setChecked(Preferences::instance()->isStartupPopupEnabled());
  m_showAtStartCB->setStyleSheet("QCheckBox{ background-color: none; }");
  m_showAtStartCB->hide();  // startup screen is always shown; preference removed from UI
  m_addPresetBtn->setStyleSheet(
      "QPushButton { padding-left: 4px; padding-right: 4px;}");
  m_removePresetBtn->setStyleSheet(
      "QPushButton { padding-left: 4px; padding-right: 4px;}");
  QLabel *label        = new QLabel();
  QPixmap splashPixmap = QIcon(":Resources/tahoma2d_startup.svg").pixmap(QSize(200, 24));
  label->setPixmap(splashPixmap);

  m_projectBox->setObjectName("SolidLineFrame");
  m_scenesTab->setObjectName("SolidLineFrame");
  m_recentBox->setObjectName("SolidLineFrame");
  m_projectBox->setContentsMargins(10, 10, 10, 10);
  m_scenesTab->setContentsMargins(10, 10, 10, 10);
  m_recentBox->setContentsMargins(10, 10, 10, 10);
  m_recentBox->setFixedWidth(200);
  m_scenesTab->setMinimumWidth(480);
  m_scenesTab->setMinimumHeight(460); // fixed height: rows 0-7 + numbering + stretch + button
  m_projectBox->setMinimumWidth(480);
  m_buttonFrame->setFixedHeight(34);

  //--- layout
  m_topLayout->setContentsMargins(0, 0, 0, 0);
  m_topLayout->setSpacing(0);
  {
    QGridLayout *guiLay      = new QGridLayout();
    QGridLayout *projectLay  = new QGridLayout();
    QGridLayout *newSceneLay = new QGridLayout();
    QWidget *newSceneWidget  = new QWidget();
    m_recentSceneLay         = new QVBoxLayout();
    guiLay->setContentsMargins(10, 10, 10, 10);;
    guiLay->setVerticalSpacing(10);
    guiLay->setHorizontalSpacing(10);

    guiLay->addWidget(label, 0, 0, 1, 2, Qt::AlignLeft);

    //--- Project
    projectLay->setSpacing(8);
    projectLay->setContentsMargins(8, 8, 8, 8);;
    {
      projectLay->addWidget(m_projectsCB, 0, 0, 1, 3);
      projectLay->addWidget(newProjectButton, 1, 0);
      projectLay->addWidget(openProjectButton, 1, 1);
      projectLay->addWidget(exploreProjectButton, 1, 2);
    }
    m_projectBox->setLayout(projectLay);
    guiLay->addWidget(m_projectBox, 1, 0, 1, 1, Qt::AlignCenter);

    //--- Existing scenes (with workflow selector)
    {
      QWidget *loadWidget = new QWidget();
      QVBoxLayout *loadLay = new QVBoxLayout(loadWidget);
      loadLay->setContentsMargins(8, 8, 8, 4);
      loadLay->setSpacing(6);
      QHBoxLayout *wfRow = new QHBoxLayout();
      wfRow->setSpacing(8);
      wfRow->addWidget(new QLabel(tr("Workflow:")));
      m_loadWorkflowCB = new QComboBox(loadWidget);
      m_loadWorkflowCB->addItem(tr("Storyboard Mode"));
      m_loadWorkflowCB->addItem(tr("2D Tradigital Mode"));
      m_loadWorkflowCB->addItem(tr("Cutout Digital Mode"));
      m_loadWorkflowCB->addItem(tr("Stop-Motion Mode"));
      m_loadWorkflowCB->addItem(tr("Character Mode"));
      wfRow->addWidget(m_loadWorkflowCB, 1);
      // Auto-detect: when checked, the workflow follows the scene's role/
      // technique and the manual combo is ignored (and disabled).
      m_autoWorkflowCB = new QCheckBox(tr("Automatic"), loadWidget);
      m_autoWorkflowCB->setToolTip(
          tr("Open each scene in the workflow matching its role/technique "
             "(storyboard → Storyboard; shots → their technique)."));
      m_autoWorkflowCB->setChecked(ZtoryModel::autoWorkflowDetection());
      m_loadWorkflowCB->setEnabled(!m_autoWorkflowCB->isChecked());
      wfRow->addWidget(m_autoWorkflowCB);
      connect(m_autoWorkflowCB, &QCheckBox::toggled, this, [this](bool on) {
        ZtoryModel::setAutoWorkflowDetection(on);
        m_loadWorkflowCB->setEnabled(!on);
      });
      // Hide workflow selector in sub-scene mode (no room switch needed)
      if (mode == LoadSubSceneMode) {
        wfRow->itemAt(0)->widget()->hide();  // label
        m_loadWorkflowCB->hide();
        m_autoWorkflowCB->hide();
      }
      loadLay->addLayout(wfRow);

      if (mode == LoadSubSceneMode) {
        m_existingList->setSelectionMode(QAbstractItemView::ExtendedSelection);
        m_existingList->setMultiSelect(true);
      }

      loadLay->addWidget(m_existingList, 1);

      // "Load Selected" button — shown only in LoadSubSceneMode
      m_loadSelectedButton = new QPushButton(tr("Load Selected"), loadWidget);
      m_loadSelectedButton->setVisible(mode == LoadSubSceneMode);
      loadLay->addWidget(m_loadSelectedButton, 0, Qt::AlignRight);
      connect(m_loadSelectedButton, &QPushButton::clicked,
              this, &StartupPopup::onLoadSelectedButton);

      m_scenesTab->addTab(loadWidget, tr("Open Existing Scene"));
    }

    //--- New scene
    newSceneLay->setContentsMargins(8, 8, 8, 8);;
    newSceneLay->setVerticalSpacing(8);
    newSceneLay->setHorizontalSpacing(8);
    {
      // Scene Name
      newSceneLay->addWidget(m_sceneNameLabel, 0, 0,
                             Qt::AlignRight | Qt::AlignVCenter);
      newSceneLay->addWidget(m_nameFld, 0, 1, 1, 5);

      newSceneLay->addWidget(m_pathFld, 1, 1, 1, 5);
      m_pathFld->hide();
      newSceneLay->addWidget(new QLabel(tr("Preset:")), 2, 0,
                             Qt::AlignRight | Qt::AlignVCenter);
      QHBoxLayout *resListLay = new QHBoxLayout();
      resListLay->setSpacing(3);
      resListLay->setContentsMargins(1, 1, 1, 1);
      {
        resListLay->addWidget(m_presetCombo, 1);
        resListLay->addWidget(m_addPresetBtn, 0);
        resListLay->addWidget(m_removePresetBtn, 0);
      }
      newSceneLay->addLayout(resListLay, 2, 1, 1, 5, Qt::AlignLeft);

      // Width - Height
      newSceneLay->addWidget(m_widthLabel, 3, 0,
                             Qt::AlignRight | Qt::AlignVCenter);
      newSceneLay->addWidget(m_widthFld, 3, 1);
      newSceneLay->addWidget(m_heightLabel, 3, 2,
                             Qt::AlignRight | Qt::AlignVCenter);
      newSceneLay->addWidget(m_heightFld, 3, 3);
      newSceneLay->addWidget(m_fpsLabel, 3, 4,
                             Qt::AlignRight | Qt::AlignVCenter);
      QHBoxLayout *fpsLay = new QHBoxLayout();
      fpsLay->addWidget(m_fpsFld);
      fpsLay->addWidget(new QLabel(tr("fps"), this));
      newSceneLay->addLayout(fpsLay, 3, 5);

      newSceneLay->addWidget(m_resTextLabel, 4, 0, 1, 1, Qt::AlignRight);
      newSceneLay->addWidget(m_resXFld, 4, 1);
      newSceneLay->addWidget(m_resXLabel, 4, 2, 1, 1, Qt::AlignCenter);
      newSceneLay->addWidget(m_resYFld, 4, 3);

      newSceneLay->addWidget(m_unitsLabel, 5, 0,
                             Qt::AlignRight | Qt::AlignVCenter);
      newSceneLay->addWidget(m_unitsCB, 5, 1, 1, 1);
      newSceneLay->addWidget(m_dpiLabel, 5, 2,
                             Qt::AlignRight | Qt::AlignVCenter);
      newSceneLay->addWidget(m_dpiFld, 5, 3, 1, 1);

      // ---- Ztoryc: Workflow section ----
      QFrame *wfSep = new QFrame(this);
      wfSep->setFrameShape(QFrame::HLine);
      wfSep->setStyleSheet("color:#555;");
      newSceneLay->addWidget(wfSep, 6, 0, 1, 6);

      newSceneLay->addWidget(new QLabel(tr("Workflow:")), 7, 0,
                             Qt::AlignRight | Qt::AlignVCenter);
      // Workflow combobox — 4 items matching the existing room-choice system
      m_workflowCB = new QComboBox(this);
      m_workflowCB->addItem(tr("Storyboard Mode"));     // 0 -> switchRoomChoice("Storyboard")
      m_workflowCB->addItem(tr("2D Tradigital Mode"));  // 1 -> switchRoomChoice("Tradigital")
      m_workflowCB->addItem(tr("Cutout Digital Mode")); // 2 -> switchRoomChoice("Cutout")
      m_workflowCB->addItem(tr("Stop-Motion Mode"));    // 3 -> switchRoomChoice("StopMotion")
      m_workflowCB->addItem(tr("Character Mode"));      // 4 -> room del Cutout, per ora
      newSceneLay->addWidget(m_workflowCB, 7, 1, 1, 5);

      // In modalita' Character il nome si sceglie invece di digitarlo.
      m_characterCB = new QComboBox(this);
      m_characterCB->setToolTip(
          tr("Which character this scene is. The list comes from the project's\n"
             "Character assets, so the scene and the asset cannot drift apart."));
      m_characterCB->hide();
      newSceneLay->addWidget(m_characterCB, 0, 1, 1, 5);

      // ---- Ztoryc: scena semplice o shot del tracker (workflow di disegno) ----
      m_sceneKindBox = new QWidget(this);
      {
        QGridLayout *kindLay = new QGridLayout(m_sceneKindBox);
        kindLay->setContentsMargins(0, 4, 0, 0);
        kindLay->setSpacing(4);
        kindLay->addWidget(new QLabel(tr("Scene:")), 0, 0,
                           Qt::AlignRight | Qt::AlignVCenter);
        m_shotCB = new QComboBox(this);
        m_shotCB->setToolTip(
            tr("A plain scene, or the scene where one shot of the Production\n"
               "Tracker is made. A shot that already has its scene cannot get\n"
               "a second one: open that scene instead."));
        kindLay->addWidget(m_shotCB, 0, 1, 1, 4);
        m_shotInfo = new QLabel(this);
        m_shotInfo->setWordWrap(true);
        kindLay->addWidget(m_shotInfo, 1, 1, 1, 3);
        m_openShotScene = new QPushButton(tr("Open its scene"), this);
        kindLay->addWidget(m_openShotScene, 1, 4);
        m_shotInfo->hide();
        m_openShotScene->hide();
      }
      m_sceneKindBox->hide();
      newSceneLay->addWidget(m_sceneKindBox, 8, 0, 1, 6);

      // ---- Ztoryc: Shot numbering (Storyboard Mode only) ----
      // All numbering controls live in m_numberingBox for easy show/hide.
      m_numberingBox = new QWidget(this);
      QGridLayout *numLay = new QGridLayout(m_numberingBox);
      numLay->setContentsMargins(0, 4, 0, 0);
      numLay->setSpacing(4);
      numLay->setColumnStretch(5, 1);

      numLay->addWidget(new QLabel(tr("Numbering:")), 0, 0,
                        Qt::AlignRight | Qt::AlignVCenter);
      m_numberingStyleCB = new QComboBox(m_numberingBox);
      m_numberingStyleCB->addItem(tr("Simple  (sh010, sh020, sh030...)"));
      m_numberingStyleCB->addItem(tr("Sequence  (sq01_sh010, sq01_sh020...)"));
      numLay->addWidget(m_numberingStyleCB, 0, 1, 1, 3);

      m_seqPrefixLabel = new QLabel(tr("Seq prefix:"), m_numberingBox);
      m_seqPrefixFld   = new QLineEdit("sq", m_numberingBox);
      m_seqPrefixFld->setMaximumWidth(40);
      m_seqPrefixLabel->hide();
      m_seqPrefixFld->hide();
      numLay->addWidget(m_seqPrefixLabel, 0, 4, Qt::AlignRight);
      numLay->addWidget(m_seqPrefixFld,   0, 5);

      numLay->addWidget(new QLabel(tr("Shot prefix:")), 1, 0,
                        Qt::AlignRight | Qt::AlignVCenter);
      m_shotPrefixCB = new QComboBox(m_numberingBox);
      m_shotPrefixCB->setObjectName("shotPrefixCB");
      m_shotPrefixCB->setEditable(true);
      m_shotPrefixCB->setInsertPolicy(QComboBox::NoInsert);
      m_shotPrefixCB->setCompleter(nullptr);  // it would turn «SH» into «sh»
      m_shotPrefixCB->addItems({"sh", "sc"});
      m_shotPrefixCB->setFixedWidth(70);
      const QString shotOrScene =
          tr("Shot or scene?\n\n"
             "Strictly speaking, one camera setup is a shot, and a scene is "
             "made of several shots:\nthis is why Ztoryc says \"shot\" "
             "everywhere. In animation, though, a shot is commonly\ncalled a "
             "scene: if that is what you are used to, choose sc and your shots "
             "will be\nnamed sc010, sc020... You can also type a prefix of your "
             "own.\n\n"
             "It only changes the names, and it cannot be changed once the "
             "storyboard is created.");
      m_shotPrefixCB->setToolTip(shotOrScene);
      auto *prefixHelp = new QToolButton(m_numberingBox);
      prefixHelp->setObjectName("shotPrefixHelp");
      prefixHelp->setText("?");
      prefixHelp->setFixedSize(20, 20);
      prefixHelp->setStyleSheet(
          "QToolButton{border:1px solid #888;border-radius:10px;}"
          "QToolButton:hover{background:#555;}");
      prefixHelp->setFocusPolicy(Qt::NoFocus);
      prefixHelp->setToolTip(shotOrScene);
      // A click shows it at once: not everybody waits for a tooltip.
      connect(prefixHelp, &QToolButton::clicked, this,
              [prefixHelp, shotOrScene]() {
                QToolTip::showText(
                    prefixHelp->mapToGlobal(QPoint(0, prefixHelp->height())),
                    shotOrScene, prefixHelp, QRect(), 30000);
              });
      auto *prefixLay = new QHBoxLayout();
      prefixLay->setContentsMargins(0, 0, 0, 0);
      prefixLay->setSpacing(4);
      prefixLay->addWidget(m_shotPrefixCB);
      prefixLay->addWidget(prefixHelp);
      prefixLay->addStretch(1);
      numLay->addLayout(prefixLay, 1, 1);
      connect(m_shotPrefixCB, &QComboBox::currentTextChanged, this,
              [this]() { updateNumberingExamples(); });

      numLay->addWidget(new QLabel(tr("Step:")), 1, 2, Qt::AlignRight);
      m_numberingStepSB = new QSpinBox(m_numberingBox);
      m_numberingStepSB->setRange(1, 1000);
      m_numberingStepSB->setValue(10);
      numLay->addWidget(m_numberingStepSB, 1, 3);

      numLay->addWidget(new QLabel(tr("Padding:")), 1, 4, Qt::AlignRight);
      m_numPaddingSB = new QSpinBox(m_numberingBox);
      m_numPaddingSB->setRange(1, 6);
      m_numPaddingSB->setValue(3);
      numLay->addWidget(m_numPaddingSB, 1, 5);

      numLay->addWidget(new QLabel(tr("Start #:")), 2, 0,
                        Qt::AlignRight | Qt::AlignVCenter);
      m_startNumberSB = new QSpinBox(m_numberingBox);
      m_startNumberSB->setRange(1, 9999);
      m_startNumberSB->setValue(10);
      numLay->addWidget(m_startNumberSB, 2, 1);

      numLay->addWidget(new QLabel(tr("Initial shots:")), 2, 2, Qt::AlignRight);
      m_initialShotCountSB = new QSpinBox(m_numberingBox);
      m_initialShotCountSB->setRange(0, 100);
      m_initialShotCountSB->setValue(1);
      numLay->addWidget(m_initialShotCountSB, 2, 3);

      m_resetOnSeqChangeCB = new QCheckBox(
          tr("Restart shot # at each new sequence"), m_numberingBox);
      m_resetOnSeqChangeCB->setChecked(false);
      m_resetOnSeqChangeCB->hide();   // shown only in Sequence mode
      numLay->addWidget(m_resetOnSeqChangeCB, 3, 0, 1, 6);

      // ---- Production + Title (for PDF export header) ----
      QFrame *metaSep = new QFrame(m_numberingBox);
      metaSep->setFrameShape(QFrame::HLine);
      metaSep->setStyleSheet("color:#555;");
      numLay->addWidget(metaSep, 4, 0, 1, 6);

      numLay->addWidget(new QLabel(tr("Production:")), 5, 0,
                        Qt::AlignRight | Qt::AlignVCenter);
      m_productionFld = new QLineEdit(m_numberingBox);
      m_productionFld->setPlaceholderText(tr("e.g. Studio Name"));
      numLay->addWidget(m_productionFld, 5, 1, 1, 5);

      // Same set and same order as the Production Tracker's Project page:
      // Production / Code / Season / Episode / Title / Technique / Naming
      // pattern. Anything skipped here can be filled in later from the tracker
      // or from Storyboard Settings -- but wanting to fill it all in at
      // creation has to be possible.
      numLay->addWidget(new QLabel(tr("Code:")), 6, 0,
                        Qt::AlignRight | Qt::AlignVCenter);
      m_codeFld = new QLineEdit(m_numberingBox);
      m_codeFld->setPlaceholderText(tr("e.g. MGZ — short code used in {CODE}"));
      m_codeFld->setMaxLength(16);
      numLay->addWidget(m_codeFld, 6, 1, 1, 5);

      numLay->addWidget(new QLabel(tr("Season:")), 7, 0,
                        Qt::AlignRight | Qt::AlignVCenter);
      m_seasonFld = new QLineEdit(m_numberingBox);
      m_seasonFld->setPlaceholderText(tr("e.g. S01"));
      numLay->addWidget(m_seasonFld, 7, 1, 1, 5);

      numLay->addWidget(new QLabel(tr("Title:")), 9, 0,
                        Qt::AlignRight | Qt::AlignVCenter);
      m_titleFld = new QLineEdit(m_numberingBox);
      m_titleFld->setPlaceholderText(tr("e.g. Sequence or Project Title"));
      numLay->addWidget(m_titleFld, 9, 1, 1, 5);

      numLay->addWidget(new QLabel(tr("Episode:")), 8, 0,
                        Qt::AlignRight | Qt::AlignVCenter);
      m_episodeFld = new QLineEdit(m_numberingBox);
      m_episodeFld->setPlaceholderText(tr("e.g. EP01"));
      numLay->addWidget(m_episodeFld, 8, 1, 1, 5);

      // Default production technique: new shots inherit it (so the spreadsheet
      // export already shows the right tasks per shot).
      numLay->addWidget(new QLabel(tr("Technique:")), 10, 0,
                        Qt::AlignRight | Qt::AlignVCenter);
      m_techniqueFld = new QComboBox(m_numberingBox);
      for (const Technique &t : ZtoryModel::instance()->techniques())
        m_techniqueFld->addItem(t.name);
      {
        int di = m_techniqueFld->findText(
            ZtoryModel::instance()->defaultTechnique());
        if (di >= 0) m_techniqueFld->setCurrentIndex(di);
      }
      numLay->addWidget(m_techniqueFld, 10, 1, 1, 5);

      numLay->addWidget(new QLabel(tr("Naming pattern:")), 11, 0,
                        Qt::AlignRight | Qt::AlignVCenter);
      m_patternFld = new QLineEdit(m_numberingBox);
      m_patternFld->setText(ZtoryModel::instance()->defaultNamingPattern());
      m_patternFld->setToolTip(
          tr("Tokens: {PROD} {CODE} {SEASON} {EP} {SEQ} {SHOT} {TASK} {VER}\n"
             "A field left empty leaves nothing behind, separators included."));
      numLay->addWidget(m_patternFld, 11, 1, 1, 5);

      newSceneLay->addWidget(m_numberingBox, 8, 0, 1, 6);

      // Row 9: elastic empty area — absorbs space when numbering box is hidden,
      // so rows 0-7 (including the workflow combobox) keep their fixed position.
      // Future workflow-specific widgets can be placed here.
      newSceneLay->setRowStretch(9, 1);

      // Create button always at the bottom (row 10).
      newSceneLay->addWidget(createButton, 10, 1, 1, 3, Qt::AlignLeft);
      m_createButton = createButton;
      newSceneLay->setColumnStretch(4, 1);

      // Show numbering only for Storyboard Mode (index 0)
      connect(m_workflowCB, QOverload<int>::of(&QComboBox::currentIndexChanged),
              this, [this](int idx) {
                m_numberingBox->setVisible(idx == 0);
                const bool isDrawing = (idx >= 1 && idx <= 3);
                m_sceneKindBox->setVisible(isDrawing);
                if (isDrawing) refreshShotChoices();
                else if (m_createButton) m_createButton->setEnabled(true);
                const bool isCharacter = (idx == 4);
                m_nameFld->setVisible(!isCharacter);
                m_characterCB->setVisible(isCharacter);
                m_sceneNameLabel->setText(isCharacter ? tr("Character:")
                                                      : tr("Scene Name:"));
                if (isCharacter) refreshCharacterChoices();
              });

      connect(m_shotCB, QOverload<int>::of(&QComboBox::currentIndexChanged),
              this, [this](int) { onShotChoiceChanged(); });
      connect(m_openShotScene, &QPushButton::clicked, this, [this] {
        // Lo shot ha gia' la sua scena: si apre quella, come dalla lista.
        const QString path = m_shotCB->currentData(Qt::UserRole + 1).toString();
        if (path.isEmpty()) return;
        openScene(path, true);
      });

      // «activated», non currentIndexChanged: quando «aggiungi» e' l'unica
      // voce e' gia' quella scelta, sceglierla di nuovo non cambia l'indice e
      // il comando non partiva (Franco, 2026-12-07).
      connect(m_characterCB, QOverload<int>::of(&QComboBox::activated),
              this, [this](int idx) {
                // L'ultima voce e' «aggiungi»: chiede il nome e REGISTRA
                // l'asset nel tracker, cosi' un personaggio nuovo non nasce
                // fuori dalla produzione.
                if (idx < 0 || idx != m_characterCB->count() - 1) return;
                const QString name = DVGui::getText(
                    tr("Add Character"), tr("Name of the new character:"));
                if (name.trimmed().isEmpty()) {
                  m_characterCB->setCurrentIndex(0);
                  return;
                }
                ZtoryModel::instance()->addAsset(ZtoryModel::kCharacterType, name.trimmed());
                // Su disco SUBITO: refreshCharacterChoices() rilegge il
                // production.ztrack, e un asset rimasto solo in memoria
                // sparirebbe proprio mentre lo si sceglie.
                ZtoryModel::instance()->saveProjectDb();
                refreshCharacterChoices();
                const int i = m_characterCB->findText(name.trimmed());
                if (i >= 0) m_characterCB->setCurrentIndex(i);
              });
      // Show sequence prefix + resetOnSeq only for Sequence numbering style (index 1)
      connect(m_numberingStyleCB, QOverload<int>::of(&QComboBox::currentIndexChanged),
              this, [this](int idx) {
                m_seqPrefixLabel->setVisible(idx == 1);
                m_seqPrefixFld->setVisible(idx == 1);
                m_resetOnSeqChangeCB->setVisible(idx == 1);
              });
    }
    newSceneWidget->setLayout(newSceneLay);
    m_scenesTab->addTab(newSceneWidget, tr("Create a New Scene"));

    guiLay->addWidget(m_scenesTab, 2, 0, 4, 1, Qt::AlignTop);

    //--- Recent scenes
    m_recentSceneLay->setContentsMargins(5, 5, 5, 5);
    m_recentSceneLay->setSpacing(2);
    {
      // Recent Scene List
      m_recentBox->setLayout(m_recentSceneLay);
      guiLay->addWidget(m_recentBox, 1, 1, 4, 1,
                        Qt::AlignTop | Qt::AlignHCenter);
      // loadOtherSceneButton removed — use Explore Folder instead
    }
    m_topLayout->addLayout(guiLay, 0);
  }

  // Center m_buttonLayout vertically within the button frame.
  // setAlignment(Qt::AlignVCenter) on the VBoxLayout itself has no effect when
  // it is the frame's main layout; the two-arg overload targets the child layout.
  if (m_buttonFrame) {
    auto *outerLay = qobject_cast<QVBoxLayout *>(m_buttonFrame->layout());
    if (outerLay) outerLay->setAlignment(m_buttonLayout, Qt::AlignVCenter);
  }
  m_buttonLayout->setContentsMargins(0, 0, 0, 0);
  m_buttonLayout->setSpacing(10);
  {
    m_cancelButton = new QPushButton(tr("Cancel"), this);
    m_cancelButton->setMinimumSize(65, 25);
    m_buttonLayout->addWidget(m_cancelButton, 0, Qt::AlignLeft | Qt::AlignVCenter);
    connect(m_cancelButton, &QPushButton::clicked, this, &StartupPopup::onCancelButton);

    m_buttonLayout->addStretch();

    m_autoSaveBar = new QWidget(this);
    QHBoxLayout *autoSaveLay = new QHBoxLayout(m_autoSaveBar);
    autoSaveLay->setContentsMargins(0, 0, 0, 0);
    autoSaveLay->setSpacing(5);
    autoSaveLay->addWidget(m_autoSaveOnCB);
    autoSaveLay->addWidget(m_autoSaveTimeFld);
    QLabel *minutesLabel = new QLabel(tr("Minutes"), m_autoSaveBar);
    minutesLabel->setStyleSheet("QLabel{ background-color: none; }");
    autoSaveLay->addWidget(minutesLabel);
    m_buttonLayout->addWidget(m_autoSaveBar, 0, Qt::AlignVCenter);
  }

  TApp *app                 = TApp::instance();
  TSceneHandle *sceneHandle = app->getCurrentScene();

  //---- signal-slot connections
  bool ret = true;
  ret      = ret && connect(sceneHandle, SIGNAL(sceneChanged()), this,
                       SLOT(onSceneChanged()));
  ret = ret && connect(sceneHandle, SIGNAL(sceneSwitched()), this,
                       SLOT(onSceneChanged()));
  ret = ret && connect(newProjectButton, SIGNAL(clicked()), this,
                       SLOT(onNewProjectButtonPressed()));
  ret = ret && connect(openProjectButton, SIGNAL(clicked()), this,
                       SLOT(onOpenProjectButtonPressed()));
  ret      = ret && connect(exploreProjectButton, SIGNAL(clicked()), this,
                       SLOT(onExploreProjectButtonPressed()));
  ret = ret &&
        connect(createButton, SIGNAL(clicked()), this, SLOT(onCreateButton()));
  ret = ret && connect(m_showAtStartCB, SIGNAL(stateChanged(int)), this,
                       SLOT(onShowAtStartChanged(int)));
  ret = ret && connect(m_widthFld, SIGNAL(valueChanged()), this,
                       SLOT(updateResolution()));
  ret = ret && connect(m_heightFld, SIGNAL(valueChanged()), this,
                       SLOT(updateResolution()));
  ret = ret &&
        connect(m_resXFld, SIGNAL(valueChanged()), this, SLOT(updateSize()));
  ret = ret &&
        connect(m_resYFld, SIGNAL(valueChanged()), this, SLOT(updateSize()));
  ret = ret && connect(m_presetCombo, SIGNAL(textActivated(const QString &)),
                       SLOT(onPresetSelected(const QString &)));
  ret = ret && connect(m_addPresetBtn, SIGNAL(clicked()), SLOT(addPreset()));
  ret = ret && connect(m_unitsCB, SIGNAL(currentIndexChanged(int)),
                       SLOT(onCameraUnitChanged(int)));
  ret = ret &&
        connect(m_removePresetBtn, SIGNAL(clicked()), SLOT(removePreset()));
  ret = ret && connect(m_nameFld, SIGNAL(returnPressedNow()), createButton,
                       SLOT(animateClick()));
  ret = ret && connect(m_autoSaveOnCB, SIGNAL(stateChanged(int)), this,
                       SLOT(onAutoSaveOnChanged(int)));
  ret = ret && connect(m_autoSaveTimeFld, SIGNAL(editingFinished()), this,
                       SLOT(onAutoSaveTimeChanged()));
  ret = ret && connect(m_projectsCB, SIGNAL(currentIndexChanged(int)), this,
                       SLOT(onProjectComboChanged(int)));
  ret = ret && connect(m_existingList, SIGNAL(itemClicked(int)), this,
                       SLOT(onExistingSceneClicked(int)));
  // Ztoryc: toggle sequence prefix visibility
  connect(m_numberingStyleCB, QOverload<int>::of(&QComboBox::currentIndexChanged),
          this, [this](int idx){
    bool isSeq = (idx == 1);
    m_seqPrefixLabel->setVisible(isSeq);
    m_seqPrefixFld->setVisible(isSeq);
  });
  assert(ret);
}

//-----------------------------------------------------------------------------

void StartupPopup::showEvent(QShowEvent *) {
  loadPresetList();
  updateProjectCB();
  proposeShotPrefix();

  // Show/hide tab bar and side panels based on mode.
  switch (m_mode) {
    case CreateMode:
      m_scenesTab->tabBar()->hide();
      m_scenesTab->setCurrentIndex(1);
      m_recentBox->hide();
      m_nameFld->setFocus();
      break;
    case LoadMode:
      m_scenesTab->tabBar()->hide();
      m_scenesTab->setCurrentIndex(0);
      m_existingList->setFocus();
      break;
    case LoadSubSceneMode:
      m_scenesTab->tabBar()->hide();
      m_scenesTab->setCurrentIndex(0);
      m_recentBox->hide();
      m_existingList->setFocus();
      break;
    default:  // DefaultMode — everything visible
      m_scenesTab->tabBar()->show();
      m_recentBox->show();
      m_nameFld->setFocus();
      break;
  }

  // Autosave bar only belongs in the cold-start/DefaultMode popup.
  if (m_autoSaveBar) m_autoSaveBar->setVisible(m_mode == DefaultMode);

  // Cancel label: "Quit" only at cold start (untitled scene in DefaultMode).
  if (m_cancelButton) {
    ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
    bool coldStart    = (m_mode == DefaultMode) && scene && scene->isUntitled();
    m_cancelButton->setText(coldStart ? tr("Quit Ztoryc") : tr("Cancel"));
  }
  m_pathFld->setPath(TApp::instance()
                         ->getCurrentScene()
                         ->getScene()
                         ->getProject()
                         ->getScenesPath()
                         .getQString());
  TDimensionD cameraSize = TApp::instance()
                               ->getCurrentScene()
                               ->getScene()
                               ->getCurrentCamera()
                               ->getSize();
  TDimension cameraRes = TApp::instance()
                             ->getCurrentScene()
                             ->getScene()
                             ->getCurrentCamera()
                             ->getRes();
  double fps = TApp::instance()
                   ->getCurrentScene()
                   ->getScene()
                   ->getProperties()
                   ->getOutputProperties()
                   ->getFrameRate();
  m_widthFld->setValue(cameraSize.lx);
  m_heightFld->setValue(cameraSize.ly);

  bool showAdvancedOptions =
      Preferences::instance()->isShowAdvancedOptionsEnabled();
  if (!showAdvancedOptions && m_unitsCB->currentText() != "pixel")
    m_unitsCB->setCurrentText("pixel");

  m_unitsLabel->setVisible(showAdvancedOptions);
  m_unitsCB->setVisible(showAdvancedOptions);
  if (!showAdvancedOptions ||
      Preferences::instance()->getCameraUnits() == "pixel") {
    m_widthFld->setDecimals(0);
    m_heightFld->setDecimals(0);
    m_resTextLabel->hide();
    m_resXFld->hide();
    m_resYFld->hide();
    m_resXLabel->hide();
    m_dpiLabel->hide();
    m_dpiFld->hide();
  } else {
    m_widthFld->setDecimals(4);
    m_heightFld->setDecimals(4);
    m_resXFld->show();
    m_resYFld->show();
    m_resXLabel->show();
    m_resTextLabel->show();
    m_dpiLabel->show();
    m_dpiFld->show();
  }

  m_fpsFld->setValue(fps);
  m_unitsCB->setCurrentText(Preferences::instance()->getCameraUnits());
  m_dpi  = cameraRes.lx / cameraSize.lx;
  m_xRes = cameraRes.lx;
  m_yRes = cameraRes.ly;
  m_resXFld->setValue(m_xRes);
  m_resYFld->setValue(m_yRes);
  m_resXFld->setDecimals(0);
  m_resYFld->setDecimals(0);
  // m_dpiFld->setValue(m_dpi);

  // Select the preset matching the current resolution so the combo reflects the
  // real camera (e.g. "HD 1920x1080") instead of staying on "..." on new scene.
  {
    int sel = 0;
    for (int i = 1; i < m_presetCombo->count(); i++) {
      QString pname, xoff, yoff;
      int pxr = 0, pyr = 0;
      double pfx = -1.0, pfy = -1.0, par = 0.0;
      if (parsePresetString(m_presetCombo->itemText(i), pname, pxr, pyr, pfx,
                            pfy, xoff, yoff, par, false) &&
          pxr == m_xRes && pyr == m_yRes) {
        sel = i;
        break;
      }
    }
    m_presetCombo->setCurrentIndex(sel);
  }

  int boxWidth  = m_scenesTab->width();
  int boxHeight = m_scenesTab->height();
  m_scenesTab->setFixedWidth(boxWidth);
  m_projectBox->setFixedWidth(boxWidth);
  m_recentBox->setMinimumHeight(boxHeight);
  m_autoSaveOnCB->setChecked(Preferences::instance()->isAutosaveEnabled());
  m_autoSaveTimeFld->setEnabled(m_autoSaveOnCB->isChecked());
  m_autoSaveTimeFld->setValue(Preferences::instance()->getAutosavePeriod());
  // update recent scenes
  // clear items if they exist first
  refreshRecentScenes();
  refreshExistingScenes();
  // Sync workflow combos to the currently active workflow
  {
    static const QStringList kChoices = {"Storyboard","Tradigital","Cutout","StopMotion"};
    int idx = kChoices.indexOf(Preferences::instance()->getCurrentRoomChoice());
    if (idx < 0) idx = 0;
    m_workflowCB->setCurrentIndex(idx);
    m_loadWorkflowCB->setCurrentIndex(idx);
  }
  // center window
  QScreen *currentScreen = TApp::instance()->getMainWindow()->screen();
  QPoint activeMonitorCenter = currentScreen->availableGeometry().center();
  QPoint thisPopupCenter         = this->rect().center();
  QPoint centeredOnActiveMonitor = activeMonitorCenter - thisPopupCenter;
  this->move(centeredOnActiveMonitor);
}

//-----------------------------------------------------------------------------

void StartupPopup::closeEvent(QCloseEvent *e) {
  // Load/LoadSubScene modes are opened from a menu — allow closing freely.
  if (m_mode != DefaultMode) {
    DVGui::Dialog::closeEvent(e);
    return;
  }
  // DefaultMode: block if still untitled — user must create or open a scene.
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  if (scene && scene->isUntitled()) {
    e->ignore();
    DVGui::warning(tr("Please create a new scene or load an existing one "
                      "before continuing."));
    return;
  }
  DVGui::Dialog::closeEvent(e);
}

//-----------------------------------------------------------------------------

void StartupPopup::onCancelButton() {
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  bool untitled     = scene && scene->isUntitled();

  if (untitled) {
    // Cold start — confirm quit
    int ret = DVGui::MsgBox(tr("No scene is open. Quit Ztoryc?"),
                            tr("Quit"), tr("Back"), 0);
    if (ret == 1)
      QApplication::quit();
  } else {
    hide();
  }
}

//-----------------------------------------------------------------------------

void StartupPopup::refreshRecentScenes() {
  removeAll(m_recentSceneLay);

  m_sceneNames.clear();
  m_sceneNames = RecentFiles::instance()->getFilesNameList(RecentFiles::Scene);
  m_recentNamesLabels.clear();
  m_recentNamesLabels = QVector<StartupLabel *>(m_sceneNames.count());

  if (m_sceneNames.count() <= 0) {
    m_recentSceneLay->addWidget(new QLabel(tr("No Recent Scenes"), this), 1,
                                Qt::AlignTop);
  } else {
    int i = 0;
    for (QString name : m_sceneNames) {
      if (i > 9) break;  // box can hold 10 scenes
      QString fileName =
          name.remove(0, name.indexOf(" ") + 1);  // remove "#. " prefix
      QString projectName = RecentFiles::instance()->getFileProject(fileName);
      QString justName = QString::fromStdString(TFilePath(fileName).getName()) +
                         (projectName != "-" ? " [" + projectName + "]" : "");
      m_recentNamesLabels[i] = new StartupLabel(justName, this, i);
      m_recentNamesLabels[i]->setToolTip(fileName);
      // Ztoryc: right click opens the scene in a second copy of the app.
      m_recentNamesLabels[i]->setContextMenuPolicy(Qt::CustomContextMenu);
      connect(m_recentNamesLabels[i], &QWidget::customContextMenuRequested,
              this, [this, fileName](const QPoint &) {
                QMenu menu(this);
                QAction *other =
                    menu.addAction(tr("Open in Another Ztoryc Window"));
                if (menu.exec(QCursor::pos()) == other)
                  ztoryOpenInNewInstance(fileName);
              });
      m_recentSceneLay->addWidget(m_recentNamesLabels[i], 0, Qt::AlignTop);
      i++;
    }
  }
  bool ret = true;
  for (int i = 0;
       i < m_recentNamesLabels.count() && i < RECENT_SCENES_MAX_COUNT; i++) {
    ret = ret && connect(m_recentNamesLabels[i], SIGNAL(wasClicked(int)), this,
                         SLOT(onRecentSceneClicked(int)));
  }
  assert(ret);
  m_recentSceneLay->addStretch(1);
}

//-----------------------------------------------------------------------------

// The blank scene Ztoryc starts with may be marked as modified while holding
// nothing: only that one is left without asking. These windows used to clear the
// mark of ANY open scene, and opening another one threw its changes away
// (review of 2026-12-23).
static void forgetBlankScene() {
  TSceneHandle *handle = TApp::instance()->getCurrentScene();
  ToonzScene *scene    = handle->getScene();
  if (scene && scene->isUntitled() &&
      scene->getTopXsheet()->getFrameCount() == 0 &&
      scene->getLevelSet()->getLevelCount() == 0)
    handle->setDirtyFlag(false);
}

//-----------------------------------------------------------------------------

void StartupPopup::updateProjectCB() {
  m_updating = true;
  m_projectPaths.clear();
  m_projectsCB->clear();

  TProjectManager *pm = TProjectManager::instance();

  QString currentProjectPath =
      pm->getCurrentProjectPath().getParentDir().getQString();
  RecentFiles::instance()->addFilePath(currentProjectPath,
                                       RecentFiles::Project);

  // Resolve the sandbox's actual project file (ztorycproject.xml, or the legacy
  // tahomaproject.xml) rather than hard-coding the name.
  TFilePath sandboxFp = pm->getSandboxProjectPath();
  m_projectPaths.push_back(sandboxFp);
  m_projectsCB->addItem("sandbox");
  m_projectsCB->setItemData(0, pm->getSandboxProjectFolder().getQString(),
                            Qt::ToolTipRole);

  QList<QString> recentProjects =
      RecentFiles::instance()->getFilesNameList(RecentFiles::Project);
  int j = 1;
  for (int i = 0; i < recentProjects.size(); i++) {
    TFilePath fp(recentProjects.at(i));
    if (pm->isProject(fp) &&
        recentProjects.at(i) != pm->getSandboxProjectFolder().getQString()) {
      m_projectPaths.push_back(pm->projectFolderToProjectPath(fp));
      TFilePath prjFile = pm->getProjectPathByProjectFolder(fp);
      m_projectsCB->addItem(QString::fromStdString(prjFile.getName()));
      m_projectsCB->setItemData(j, recentProjects.at(i), Qt::ToolTipRole);
      j++;
    }
  }

  int i;
  for (i = 0; i < m_projectPaths.size(); i++) {
    if (pm->getCurrentProjectPath() == m_projectPaths[i]) {
      m_projectsCB->setCurrentIndex(i);
      break;
    }
  }
  m_pathFld->setPath(TApp::instance()
                         ->getCurrentScene()
                         ->getScene()
                         ->getProject()
                         ->getScenesPath()
                         .getQString());
  m_updating = false;
}

//-----------------------------------------------------------------------------

void StartupPopup::onProjectComboChanged(int index) {
  if (m_updating) return;
  TProjectManager *pm = TProjectManager::instance();

  // In LoadSubSceneMode, just browse scenes from the selected project without
  // changing the active project or closing the current scene.
  if (m_mode == LoadSubSceneMode) {
    TFilePath projectFp = m_projectPaths[index];
    std::shared_ptr<TProject> proj(new TProject());
    proj->load(projectFp);
    refreshExistingScenes(proj->getScenesPath());
    return;
  }

  TFilePath projectFp = m_projectPaths[index];

  // Asked BEFORE the project changes: refused afterwards, the open scene was
  // left inside a project that is not its own.
  forgetBlankScene();
  if (!IoCmd::saveSceneIfNeeded(tr("Change Project"))) {
    QTimer::singleShot(0, this, [this]() { updateProjectCB(); });
    return;
  }

  pm->setCurrentProjectPath(projectFp);

  auto currentProject = pm->getCurrentProject();

  // In case the project file was upgraded to current version, save it now
  if (currentProject->getProjectPath() != projectFp) {
    m_projectPaths[index] = currentProject->getProjectPath();
    currentProject->save();
  }

  IoCmd::newScene();
  m_pathFld->setPath(TApp::instance()
                         ->getCurrentScene()
                         ->getScene()
                         ->getProject()
                         ->getScenesPath()
                         .getQString());
  m_fpsFld->setValue(TApp::instance()
                         ->getCurrentScene()
                         ->getScene()
                         ->getProperties()
                         ->getOutputProperties()
                         ->getFrameRate());
  TDimension res = TApp::instance()
                       ->getCurrentScene()
                       ->getScene()
                       ->getCurrentCamera()
                       ->getRes();
  m_xRes = res.lx;
  m_yRes = res.ly;
  m_resXFld->setValue(m_xRes);
  m_resYFld->setValue(m_yRes);
  TDimensionD size = TApp::instance()
                         ->getCurrentScene()
                         ->getScene()
                         ->getCurrentCamera()
                         ->getSize();
  m_widthFld->setValue(size.lx);
  m_heightFld->setValue(size.ly);
  m_dpi = 120.0;
  RecentFiles::instance()->addFilePath(projectFp.getParentDir().getQString(),
                                       RecentFiles::Project);
}

//-----------------------------------------------------------------------------

void StartupPopup::refreshExistingScenes(TFilePath scenesFolder) {
  m_existingList->clearScenes();
  TFilePathSet files, allFiles;

  if (scenesFolder == TFilePath())
    scenesFolder = TProjectManager::instance()->getCurrentProject()->getScenesPath();

  QFileInfo scenesFolderInfo(toQString(scenesFolder));
  if (scenesFolderInfo.isSymLink()) {
    scenesFolder = TFilePath(scenesFolderInfo.symLinkTarget());
  }

  TFileStatus scenesFolderStatus(scenesFolder);
  if (scenesFolderStatus.doesExist() && scenesFolderStatus.isDirectory() &&
      scenesFolderStatus.isReadable()) {
    try {
      TSystem::readDirectory(files, allFiles, scenesFolder);
    } catch (...) {
    }
  }

  TFilePathSet::iterator it;
  for (it = files.begin(); it != files.end(); ++it) {
    if (it->getType() == "tnz") {
      QString name = QString::fromStdWString(it->getWideName());
      QString path = it->getQString();
      m_existingList->addScene(name, path);
    }
  }
  m_existingList->addScene(tr("New Scene"), ":");
  // Production Tracker tile: opens the project tracker standalone (no scene).
  m_existingList->addScene(tr("Production Tracker"), ":PT");

  QList<QString> recentFiles =
      RecentFiles::instance()->getFilesNameList(RecentFiles::Scene);
  m_existingList->findFirstScenePath(recentFiles);
}

//-----------------------------------------------------------------------------

void StartupPopup::onExistingSceneClicked(int index) {
  // In LoadSubSceneMode, single-click only selects — use "Load Selected" button.
  if (m_mode == LoadSubSceneMode) return;

  QString path = m_existingList->getPath(index);
  if (path == ":PT") {
    // Open the Production Tracker as a standalone room set (only the tracker, no
    // other rooms — it's not a scene). It loads the current project's
    // production.ztrack on show and saves edits immediately. The user leaves it
    // by loading or creating a scene (which re-applies a normal workflow).
    if (MainWindow *mw =
            dynamic_cast<MainWindow *>(TApp::instance()->getMainWindow()))
      mw->enterProductionTrackerRoom();
    // enterProductionTrackerRoom() no-ops when we are ALREADY in the Production
    // room (e.g. the user picked a different project, then the PT tile again):
    // the tracker's showEvent won't re-fire, so it would keep showing the old
    // project. Force a reload of the (now current) project's DB and notify the
    // panel to rebuild every tab.
    ZtoryModel::instance()->loadProjectDb();
    emit ZtoryModel::instance()->productionReloaded();
    hide();
    return;
  }
  if (path == ":") {
    m_scenesTab->setCurrentIndex(1);
    m_nameFld->setFocus();
  } else {
    openScene(path, true);
  }
}

//-----------------------------------------------------------------------------

bool StartupPopup::openScene(const QString &path, bool updateRecentFile) {
  forgetBlankScene();
  // refused, or cancelled at "save the changes?": the open scene stays
  if (!IoCmd::loadScene(TFilePath(path.toStdWString()), updateRecentFile, true))
    return false;
  // Il workflow si applica DOPO il caricamento, o le room verrebbero
  // svuotate a meta' caricamento (dava schermo nero al cambio).
  applyWorkflowForScene(path);
  hide();
  return true;
}

//-----------------------------------------------------------------------------

void StartupPopup::onLoadSelectedButton() {
  QList<QListWidgetItem *> selected = m_existingList->selectedItems();
  if (selected.isEmpty()) return;
  for (QListWidgetItem *item : selected) {
    QString path = item->data(Qt::UserRole).toString();
    if (path.isEmpty() || path == ":" || path == ":PT") continue;
    IoCmd::loadSubScene(TFilePath(path.toStdWString()));
  }
  hide();
}

//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// La tendina dei personaggi: gli asset di tipo Character del progetto, piu' la
// voce per aggiungerne uno. Se il progetto non e' aperto la lista e' vuota e
// resta la sola voce «aggiungi»: si puo' comunque creare il personaggio, e
// l'asset nasce con lui.
// Applica il workflow per la scena appena caricata.
//
// ⚠️ Prima questa logica era SCRITTA DUE VOLTE, e la copia usata dai recenti
// era sbagliata in due modi: ignorava la spunta «Automatic» (usando sempre
// l'indice della tendina manuale, che in automatico e' disabilitata e mostra
// un valore vecchio) e aveva una tabella di quattro comandi, senza Character.
// Il commento accanto diceva «same logic as onExistingSceneClicked»: lo era
// stato, e poi le due erano divergute. Ora e' una sola.
void StartupPopup::applyWorkflowForScene(const QString &scenePath) {
  if (m_mode == LoadSubSceneMode) return;

  QString cmd;
  if (ZtoryModel::autoWorkflowDetection()) {
    // Auto: dal .ztoryc della scena (ruolo + tecnica). La tabella sta in
    // ZtorySceneClass::autoWorkflowCommandFor, la stessa che usa ogni altra
    // apertura (Open Recent, Load Scene): vuoto = non classificata o semplice
    // senza workflow, niente cambio.
    cmd = ZtorySceneClass::autoWorkflowCommandFor(scenePath);
    if (cmd.isEmpty()) return;
  } else {
    static const char *kCmds[] = {
      MI_WorkflowStoryboard, MI_Workflow2D,
      MI_WorkflowCutout,     MI_WorkflowStopMotion,
      MI_WorkflowCharacter
    };
    const int kCmdCount = int(sizeof(kCmds) / sizeof(kCmds[0]));
    const int wfIdx = m_loadWorkflowCB ? m_loadWorkflowCB->currentIndex() : -1;
    cmd = (wfIdx >= 0 && wfIdx < kCmdCount) ? kCmds[wfIdx]
                                            : MI_WorkflowStoryboard;
  }
  CommandManager::instance()->execute(cmd.toStdString().c_str());
}

//-----------------------------------------------------------------------------

void StartupPopup::refreshCharacterChoices() {
  if (!m_characterCB) return;
  const QString keep = m_characterCB->currentText();
  // ⚠️ Gli asset si leggono dal production.ztrack del progetto SCELTO QUI, non
  // da quello che il modello ha in memoria. All'avvio il popup si apre prima di
  // qualsiasi scena, il modello e' vuoto e la tendina mostrava solo «Add
  // character…» (Franco, 2026-09-25, a real project). Tocca solo i dati di
  // progetto, non lo storyboard: e' cio' che fa gia' il riquadro del
  // Production Tracker qui accanto. E serve anche alla creazione, che scrive
  // il collegamento alla scena e il Rigging in WIP proprio in questo modello.
  ZtoryModel::instance()->loadProjectDb();
  m_characterCB->blockSignals(true);
  m_characterCB->clear();
  for (const Asset &a : ZtoryModel::instance()->assets())
    if (ZtoryModel::isCharacterType(a.type)) {
      // Un personaggio che ha GIA' la sua scena non si offre di nuovo: una
      // seconda scena dello stesso personaggio ruberebbe il collegamento alla
      // prima (Franco, 2026-09-25). Conta il file vero, non il solo legame:
      // se la scena e' stata cancellata il personaggio torna disponibile.
      // Solo una SCENA conta: il file collegato puo' essere anche il PSD
      // del model sheet, e quel personaggio la scena non ce l'ha ancora
      // (ELEFANTE, GORILLA, COMPARSE 3: Franco, 2026-12-07).
      if (a.filePath.endsWith(".tnz", Qt::CaseInsensitive) &&
          QFile::exists(a.filePath))
        continue;
      m_characterCB->addItem(a.name, a.uuid);
    }
  // Sempre in fondo: l'indice dell'ultima voce e' cio' che lo slot riconosce.
  m_characterCB->addItem(tr("＋ Add character…"), QString());
  const int i = m_characterCB->findText(keep);
  if (i >= 0 && i != m_characterCB->count() - 1) m_characterCB->setCurrentIndex(i);
  else if (m_characterCB->count() > 1) m_characterCB->setCurrentIndex(0);
  m_characterCB->blockSignals(false);
}

//-----------------------------------------------------------------------------

// Ztoryc: il disegno del personaggio entra nella sua scena appena creata
// (Franco, 2026-09-26). Il PSD da riggare collegato, oppure, se non c'e', il
// file che la cartella Model Sheets ha col suo nome — lo stesso che la colonna
// File del Breakdown mostra (Franco, 2026-11-22: a Cascina solo un personaggio
// su dodici aveva il PSD collegato, e gli altri nascevano vuoti senza un
// perche'). Prima si chiede, con le opzioni del tracker modificabili per
// questo import; un file trovato per nome e confermato diventa il PSD da
// riggare. Niente da importare: lo si dice.
static void importCharacterRigPsd(int assetIndex) {
  ZtoryModel *m = ZtoryModel::instance();
  if (assetIndex < 0 || assetIndex >= m->assetCount()) return;
  const Asset a   = m->assets()[assetIndex];  // a copy: dialogs follow
  QString file    = m->resolveAssetRigPsd(a);
  bool byName     = false;
  if (file.isEmpty()) {
    // The asset already points at the scene just created: look in the
    // folder as if it pointed at nothing.
    Asset probe = a;
    probe.filePath.clear();
    QString why;
    file   = m->resolveAssetFile(probe, &why);
    byName = true;
    if (file.isEmpty()) {
      DVGui::info(QObject::tr("No drawing of %1 was imported: %2.\n\nLink "
                              "its PSD to rig in the Production Tracker "
                              "(Assets tab) and it will come in by itself.")
                      .arg(a.name, why));
      return;
    }
  } else if (!QFileInfo::exists(file)) {
    DVGui::warning(QObject::tr("The PSD to rig of %1 was not found:\n%2")
                       .arg(a.name, file));
    return;
  }

  AssetImportPolicy policy = m->effectiveImportPolicy(a);
  if (!ztoryAskCharacterImport(a.name, file, byName, policy)) return;

  const TFilePath fp(file.toStdWString());
  const int col0 =
      TApp::instance()->getCurrentXsheet()->getXsheet()->getColumnCount();
  if (QFileInfo(file).suffix().compare("psd", Qt::CaseInsensitive) == 0) {
    ztoryLoadPsdWithPolicy(fp, policy, col0);
    if (byName) m->setAssetRigPsd(assetIndex, file);
  } else {
    IoCmd::LoadResourceArguments args;
    args.resourceDatas.emplace_back(fp);
    args.importPolicy = policy.mode == AssetImportPolicy::Import
                            ? IoCmd::LoadResourceArguments::IMPORT
                            : IoCmd::LoadResourceArguments::LOAD;
    args.col0 = col0;
    IoCmd::loadResources(args, /*updateRecentFile=*/false);
  }
}

void StartupPopup::refreshShotChoices() {
  if (!m_shotCB) return;
  const QString keep = m_shotCB->currentData().toString();
  // Come per i personaggi: il tracker del progetto scelto QUI.
  ZtoryModel *m = ZtoryModel::instance();
  m->loadProjectDb();
  const QMap<QString, QString> linked =
      ZtorySceneClass::linkedShotScenes(m->projectDbPath());
  m_shotCB->blockSignals(true);
  m_shotCB->clear();
  m_shotCB->addItem(tr("Plain scene (not a shot of the tracker)"), QString());
  for (const ProjectShot &ps : m->projectShots()) {
    const QString sb    = QFileInfo(ps.source).completeBaseName();
    const QString scene = linked.value(ps.uuid);
    const QString label =
        scene.isEmpty()
            ? tr("Shot %1 — %2").arg(ps.label, sb)
            : tr("Shot %1 — %2 — has its scene: %3")
                  .arg(ps.label, sb, QFileInfo(scene).fileName());
    m_shotCB->addItem(label, ps.uuid);
    m_shotCB->setItemData(m_shotCB->count() - 1, scene, Qt::UserRole + 1);
    m_shotCB->setItemData(m_shotCB->count() - 1, ps.label, Qt::UserRole + 2);
  }
  const int i = m_shotCB->findData(keep);
  m_shotCB->setCurrentIndex(i >= 0 ? i : 0);
  m_shotCB->blockSignals(false);
  onShotChoiceChanged();
}

void StartupPopup::onShotChoiceChanged() {
  if (!m_shotCB) return;
  const QString scene = m_shotCB->currentData(Qt::UserRole + 1).toString();
  const bool taken    = !scene.isEmpty();
  // Uno shot, una scena: una seconda dividerebbe il suo lavoro e il tracker
  // non saprebbe quale conta.  Si apre quella che c'e'.
  m_shotInfo->setText(taken ? tr("This shot already has its scene: %1")
                                  .arg(QFileInfo(scene).fileName())
                            : QString());
  m_shotInfo->setVisible(taken);
  m_openShotScene->setVisible(taken);
  if (m_createButton) m_createButton->setEnabled(!taken);
  // Il nome della scena, se non c'e' ancora: quello dello shot.
  const QString label = m_shotCB->currentData(Qt::UserRole + 2).toString();
  if (!taken && !label.isEmpty() && m_nameFld->text().trimmed().isEmpty())
    m_nameFld->setText(label);
}

void StartupPopup::onCreateButton() {
  // In modalita' Character il nome della scena E' il personaggio scelto: non si
  // digita, cosi' scena e asset non divergono per un refuso.
  const bool isCharacterMode = (m_workflowCB->currentIndex() == 4);
  QString characterName, characterUuid;
  if (isCharacterMode) {
    // L'ultima voce e' «aggiungi»: sceglierla e premere Create non e' una
    // scelta, e' non aver scelto.
    const int ci = m_characterCB->currentIndex();
    if (ci < 0 || ci == m_characterCB->count() - 1) {
      DVGui::warning(tr("Pick a character, or add one first."));
      return;
    }
    characterName = m_characterCB->currentText().trimmed();
    characterUuid = m_characterCB->currentData().toString();
    m_nameFld->setText(characterName);
  }
  if (m_nameFld->text().trimmed() == "") {
    DVGui::warning(tr("The name cannot be empty."));
    m_nameFld->setFocus();
    return;
  }
  if (m_widthFld->getValue() <= 0) {
    DVGui::warning(tr("The width must be greater than zero."));
    m_widthFld->setFocus();
    return;
  }
  if (m_heightFld->getValue() <= 0) {
    DVGui::warning(tr("The height must be greater than zero."));
    m_heightFld->setFocus();
    return;
  }
  if (m_fpsFld->getValue() < 1) {
    DVGui::warning(tr("The frame rate must be 1 or more."));
    m_fpsFld->setFocus();
    return;
  }

  TFilePath scenePath =
      TFilePath(m_pathFld->getPath()) +
      TFilePath(m_nameFld->text().trimmed().toStdWString() + L".tnz");

  if (!TSystem::doesExistFileOrLevel(TFilePath(m_pathFld->getPath()))) {
    QString question;
    question = QObject::tr(
        "The chosen folder path does not exist."
        "\nDo you want to create it?");
    int ret = DVGui::MsgBox(question, QObject::tr("Create"),
                            QObject::tr("Cancel"), 0);
    if (ret == 0 || ret == 2) {
      m_pathFld->setFocus();
      return;
    }
    if (!TSystem::touchParentDir(scenePath)) {
      DVGui::warning(tr("Failed to create the folder."));
      m_pathFld->setFocus();
      return;
    }
  } else if (TSystem::doesExistFileOrLevel(scenePath)) {
    QString question;
    question = QObject::tr(
        "The file name already exists."
        "\nDo you want to overwrite it?");
    int ret = DVGui::MsgBox(question, QObject::tr("Yes"), QObject::tr("No"), 0);
    if (ret == 0 || ret == 2) {
      // no (or closed message box window)
      return;
      ;
    }
  }
  // For CreateMode (File > New Scene), create the blank scene now — we
  // intentionally deferred this so Cancel doesn't destroy the open scene.
  // DefaultMode used to trust that the blank scene from TApp init was still
  // the open one. True at cold start, false when the popup is reopened (the
  // standalone Production room, Windows > Startup Popup): the open scene was
  // then just renamed. Any scene that is not that blank one is now replaced
  // first. The Altopascio storyboard was saved as the new character scene
  // SCIMMIA (Franco, 2026-12-05) with no new scene in the log, i.e. through
  // the cancelled-save case handled just below.
  {
    TSceneHandle *sh  = TApp::instance()->getCurrentScene();
    ToonzScene *before = sh->getScene();
    if (m_mode == CreateMode || !before->isUntitled() || sh->getDirtyFlag()) {
      IoCmd::newScene();
      // newScene() gives up in silence, keeping the open scene, when "save the
      // changes?" is cancelled. Going on would rename that scene: stop here.
      if (sh->getScene() == before) return;
    }
  }

  TApp *app2    = TApp::instance();
  ToonzScene *s = app2->getCurrentScene()->getScene();
  s->setScenePath(scenePath);
  TDimensionD size =
      TDimensionD(m_widthFld->getValue(), m_heightFld->getValue());
  TDimension res = TDimension(m_xRes, m_yRes);
  double fps     = m_fpsFld->getValue();
  s->getProperties()->getOutputProperties()->setFrameRate(fps);
  s->getCurrentCamera()->setSize(size);
  s->getCurrentCamera()->setRes(res);

  // A sidecar already at this path belongs to the scene being overwritten, or
  // to one created here and never saved (the role is written at creation).
  // Left there, a new storyboard of the same name reopened as plain or shot
  // and its Board texts were never saved, with no warning (review 0.17, I4).
  // Put aside, not deleted: it may hold an old storyboard's texts.
  {
    const QString old = ZtorySceneClass::sidecarFor(
        QString::fromStdWString(scenePath.getWideString()));
    if (QFile::exists(old))
      QFile::rename(old, old + ".bak-" +
                             QDateTime::currentDateTime().toString(
                                 "yyyyMMdd-HHmmss"));
  }

  // ---- Ztoryc: apply workflow + switch rooms ----
  int wfIdx = m_workflowCB->currentIndex();
  {
    // Trigger the appropriate MI_Workflow* command — this calls the protected
    // switchRoomChoice() + room switch through the normal command path.
    // ⚠️ La tabella era di TRE voci mentre il menu ne aveva quattro: scegliere
    // «Stop-Motion Mode» apriva le room dello Storyboard, in silenzio. Ora le
    // voci sono cinque come il menu — e il conteggio si legge dalla tabella,
    // cosi' aggiungerne una non ripete lo sfasamento.
    static const char *kCmds[] = {
      MI_WorkflowStoryboard, MI_Workflow2D, MI_WorkflowCutout,
      MI_WorkflowStopMotion,
      MI_WorkflowCharacter
    };
    const int kCmdCount = int(sizeof(kCmds) / sizeof(kCmds[0]));
    const char *cmd =
        (wfIdx >= 0 && wfIdx < kCmdCount) ? kCmds[wfIdx] : MI_WorkflowStoryboard;
    CommandManager::instance()->execute(cmd);
  }

  // ── L'ATTO che rende la scena un personaggio ─────────────────────────────
  // Il ruolo non si deduce da dove sta il file: si DICHIARA, scrivendo il
  // sidecar. Da qui in poi il badge e' CH, le room sono quelle giuste, e
  // StoryboardPanel::saveZtoryc() non ci scrive sopra role="storyboard"
  // (il guard e' li' apposta).
  //
  // Si scrive subito, prima ancora del primo salvataggio: e' cio' che rende
  // vera la scelta fatta nel popup. Se poi la scena non viene mai salvata resta
  // un sidecar orfano di pochi byte, che e' molto meno peggio di una scena
  // creata come personaggio che si riapre come storyboard.
  if (isCharacterMode) {
    QString why;
    const QString tnz = QString::fromStdWString(scenePath.getWideString());
    if (!ZtoryCharacter::declareCharacterScene(tnz, characterUuid,
                                               characterName, &why))
      DVGui::warning(tr("Could not mark this scene as a character: %1").arg(why));
    // L'asset punta alla sua scena: e' il collegamento che poi permette di
    // risalire dal personaggio che parla al suo set di bocche. Compilarlo qui
    // toglie di mezzo l'unico passaggio manuale della catena.
    if (!characterUuid.isEmpty()) {
      ZtoryModel *m = ZtoryModel::instance();
      for (int i = 0; i < m->assetCount(); i++)
        if (m->assets()[i].uuid == characterUuid) {
          m->setAssetFilePath(i, tnz);
          // Creare la scena del personaggio E' cominciare il suo rig: il task
          // Rigging passa a WIP (Franco, 2026-09-25). Solo in avanti: uno gia'
          // in revisione o chiuso non si riporta indietro — la regola sta in
          // ZtoryTaskFlow, con le altre.
          ZtoryTaskFlow::characterSceneCreated(characterUuid);
          importCharacterRigPsd(i);
          // Gli asset vivono in production.ztrack, non nel .ztoryc: senza
          // questo il collegamento resterebbe solo in memoria e sparirebbe
          // alla chiusura — e il personaggio si ritroverebbe scollegato senza
          // che nessuno abbia fatto niente di sbagliato.
          m->saveProjectDb();
          break;
        }
    }
  }

  // The other roles are declared here too (ztorysceneclass.h): a storyboard
  // gets its sidecar at the first ⌘S and is not asked about meanwhile; a scene
  // made in a drawing workflow is plain from the start, so its sub-scenes are
  // never taken for shots.
  {
    const QString tnz = QString::fromStdWString(scenePath.getWideString());
    const QString shotUuid =
        (wfIdx >= 1 && wfIdx <= 3 && m_shotCB) ? m_shotCB->currentData().toString()
                                               : QString();
    if (wfIdx == 0)
      ZtoryModel::instance()->noteSceneClassified(tnz);
    else if (!shotUuid.isEmpty()) {
      // La scena di uno shot del tracker: lo stesso legame che scrive l'export.
      QString why;
      if (!ZtorySceneClass::declareShot(tnz, shotUuid,
                                        ZtoryModel::instance()->projectDbPath(),
                                        &why))
        DVGui::warning(tr("Could not link this scene to its shot: %1").arg(why));
    } else if (wfIdx >= 1 && wfIdx <= 3 &&
             !ZtorySceneClass::declarePlain(
                 tnz, wfIdx == 1 ? "Tradigital" : wfIdx == 2 ? "Cutout"
                                                             : "StopMotion"))
      DVGui::warning(tr("Could not mark this scene as a plain scene."));
  }

  // Create initial shots only for Storyboard Mode
  if (wfIdx == 0) {
    // Clear any phantom shots from a previous scene loaded at startup
    TXsheet *xsh2 = app2->getCurrentXsheet()->getXsheet();
    if (xsh2) {
      for (int c = xsh2->getColumnCount() - 1; c >= 0; c--)
        ColumnCmd::deleteColumn(c);
    }
    ZtoryModel::instance()->clearShots();

    int shotCount  = m_initialShotCountSB->value();
    int step       = m_numberingStepSB->value();
    int padding    = m_numPaddingSB->value();
    int startNum   = m_startNumberSB->value();
    QString shotPx = m_shotPrefixCB->currentText().trimmed();
    if (shotPx.isEmpty()) shotPx = "sh";
    bool isSeq     = (m_numberingStyleCB->currentIndex() == 1);
    QString seqPx  = m_seqPrefixFld->text();

    ZtoryStartupDialog::Config cfg;
    cfg.numberingStyle   = isSeq ? ZtoryStartupDialog::Config::Sequence
                                 : ZtoryStartupDialog::Config::Simple;
    cfg.step             = step;
    cfg.padding          = padding;
    cfg.seqPadding       = 2;
    cfg.startNumber      = startNum;
    cfg.initialShotCount = shotCount;
    cfg.seqPrefix        = seqPx;
    cfg.shotPrefix       = shotPx;

    // Store the numbering config in the model so the Board can continue
    // generating consistent names when adding shots later.
    NumberingConfig numCfg;
    numCfg.style       = isSeq ? NumberingConfig::Sequence : NumberingConfig::Simple;
    numCfg.shotPrefix  = shotPx;
    numCfg.seqPrefix   = seqPx;
    numCfg.step        = step;
    numCfg.padding     = padding;
    numCfg.seqPadding  = 2;
    numCfg.startNumber = startNum;
    numCfg.seqNumber        = 1;
    numCfg.resetOnSeqChange = m_resetOnSeqChangeCB->isChecked();
    ZtoryModel::instance()->setNumberingConfig(numCfg);
    // These are the PROJECT's data (production.ztrack), not the scene's, and
    // the fields start empty: written as they were, a new storyboard left
    // blank emptied the production, code, episode, title and naming pattern
    // of a project that had them (found on a copy of a client project, 2026-10-12;
    // the code was the same in 0.16.2).  A field left empty — or the pattern
    // left at its default — keeps what the project already has.
    {
      ZtoryModel *zm = ZtoryModel::instance();
      auto typed = [](QLineEdit *f) {
        return f ? f->text().trimmed() : QString();
      };
      if (!typed(m_productionFld).isEmpty()) zm->setProduction(typed(m_productionFld));
      if (!typed(m_codeFld).isEmpty()) zm->setCode(typed(m_codeFld));
      if (!typed(m_seasonFld).isEmpty()) zm->setSeason(typed(m_seasonFld));
      const QString pattern = typed(m_patternFld);
      if (!pattern.isEmpty() &&
          (pattern != zm->defaultNamingPattern() || zm->namingPattern().isEmpty()))
        zm->setNamingPattern(pattern);
      if (!typed(m_titleFld).isEmpty()) zm->setTitle(typed(m_titleFld));
      if (!typed(m_episodeFld).isEmpty()) zm->setEpisode(typed(m_episodeFld));
    }
    if (m_techniqueFld && !m_techniqueFld->currentText().isEmpty())
      ZtoryModel::instance()->setDefaultTechnique(m_techniqueFld->currentText());

    // In Sequence mode, create a default "sq01" sequence and assign all
    // initial shots to it so they show the SQ field pre-populated.
    if (isSeq) {
      QString defaultSeqLabel = seqPx + QString("%1").arg(1, 2, 10, QChar('0'));
      SequenceData *defSeq =
          ZtoryModel::instance()->findOrCreateSequence(defaultSeqLabel);
      for (int i = 0; i < shotCount; i++) {
        ZtoryModel::instance()->addShotNamed(cfg.shotName(1, i));
        if (defSeq && i < ZtoryModel::instance()->shotCount())
          ZtoryModel::instance()->shot(
              ZtoryModel::instance()->shotCount() - 1).sequenceId = defSeq->uuid;
      }
    } else {
      for (int i = 0; i < shotCount; i++)
        ZtoryModel::instance()->addShotNamed(cfg.shotName(1, i));
    }
  }

  // Save directly to the configured path (no Save As dialog)
  IoCmd::saveScene(scenePath, 0);
  // this makes sure the scene viewers update to the right fps
  app2->getCurrentScene()->notifySceneSwitched();
  app2->getCurrentScene()->notifyNameSceneChange();

  hide();
}

//-----------------------------------------------------------------------------

void StartupPopup::onProjectChanged(int index) {
  if (m_updating) return;
  TFilePath projectFp = m_projectPaths[index];

  TProjectManager *pm = TProjectManager::instance();
  pm->setCurrentProjectPath(projectFp);

  auto currentProject = pm->getCurrentProject();

  // In case the project file was upgraded to current version, save it now
  if (currentProject->getProjectPath() != projectFp) {
    m_projectPaths[index] = currentProject->getProjectPath();
    currentProject->save();
  }

  setupProjectChange();
}

//-----------------------------------------------------------------------------

void StartupPopup::setupProjectChange() {
  TProjectManager *pm      = TProjectManager::instance();
  std::shared_ptr<TProject> currentProject = pm->getCurrentProject();

  IoCmd::newScene();
  m_pathFld->setPath(TApp::instance()
                         ->getCurrentScene()
                         ->getScene()
                         ->getProject()
                         ->getScenesPath()
                         .getQString());
  m_fpsFld->setValue(TApp::instance()
                         ->getCurrentScene()
                         ->getScene()
                         ->getProperties()
                         ->getOutputProperties()
                         ->getFrameRate());
  TDimension res = TApp::instance()
                       ->getCurrentScene()
                       ->getScene()
                       ->getCurrentCamera()
                       ->getRes();
  m_xRes = res.lx;
  m_yRes = res.ly;
  m_resXFld->setValue(m_xRes);
  m_resYFld->setValue(m_yRes);
  TDimensionD size = TApp::instance()
                         ->getCurrentScene()
                         ->getScene()
                         ->getCurrentCamera()
                         ->getSize();
  m_widthFld->setValue(size.lx);
  m_heightFld->setValue(size.ly);
  m_dpi = m_xRes / size.lx;
  // Cambiato progetto: i personaggi sono i SUOI.
  if (m_characterCB && m_workflowCB && m_workflowCB->currentIndex() == 4)
    refreshCharacterChoices();
  // ...e gli shot sono i suoi.
  if (m_shotCB && m_workflowCB && m_workflowCB->currentIndex() >= 1 &&
      m_workflowCB->currentIndex() <= 3)
    refreshShotChoices();
  proposeShotPrefix();
}

//-----------------------------------------------------------------------------

// The examples of the numbering styles, with the prefix chosen below them.
void StartupPopup::updateNumberingExamples() {
  QString px = m_shotPrefixCB->currentText().trimmed();
  if (px.isEmpty()) px = "sh";
  // The number goes in with the prefix: «%1010» would be placeholder 10.
  m_numberingStyleCB->setItemText(
      0, tr("Simple  (%1, %2, %3...)").arg(px + "010", px + "020", px + "030"));
  m_numberingStyleCB->setItemText(
      1, tr("Sequence  (sq01_%1, sq01_%2...)").arg(px + "010", px + "020"));
}

//-----------------------------------------------------------------------------

// A new storyboard starts with the prefix its project already uses, so that the
// Production Tracker does not mix sh and sc.
void StartupPopup::proposeShotPrefix() {
  m_shotPrefixCB->setCurrentText(ZtoryModel::instance()->projectShotPrefix());
}

//-----------------------------------------------------------------------------

void StartupPopup::loadPresetList() {
  m_presetCombo->clear();
  m_presetCombo->addItem("...");
  m_presetListFile = ToonzFolder::getMyReslistPath(false).getQString();
  if (!TFileStatus(TFilePath(m_presetListFile)).doesExist()) {
    // copyFile throws on failure; uncaught from showEvent() terminates the process.
    TSystem::copyFileOrLevel(TFilePath(m_presetListFile),
                             ToonzFolder::getReslistPath(false));
  }
  QFile file(m_presetListFile);
  if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
    QTextStream in(&file);
    while (!in.atEnd()) {
      QString line = in.readLine().trimmed();
      if (line != "") m_presetCombo->addItem(line);
    }
  }
  m_presetCombo->setCurrentIndex(0);
}

//-----------------------------------------------------------------------------

void StartupPopup::savePresetList() {
  QFile file(m_presetListFile);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return;
  QTextStream out(&file);
  int n = m_presetCombo->count();
  for (int i = 1; i < n; i++) out << m_presetCombo->itemText(i) << "\n";
}

//-----------------------------------------------------------------------------

void StartupPopup::addPreset() {
  int xRes  = (int)(m_widthFld->getValue() * m_dpi);
  int yRes  = (int)(m_heightFld->getValue() * m_dpi);
  double lx = m_widthFld->getValue();
  double ly = m_heightFld->getValue();
  double ar = m_widthFld->getValue() / m_heightFld->getValue();

  QString presetString;
  presetString = QString::number(xRes) + "x" + QString::number(yRes) + ", " +
                 removeZeros(QString::number(lx)) + "x" +
                 removeZeros(QString::number(ly)) + ", " +
                 aspectRatioValueToString(ar);

  bool ok;
  QString qs;
  while (1) {
    qs = DVGui::getText(tr("Preset name"),
                        tr("Enter the name for %1").arg(presetString), "", &ok);

    if (!ok) return;

    if (qs.indexOf(",") != -1)
      QMessageBox::warning(this, tr("Error : Preset Name is Invalid"),
                           tr("The preset name must not use ','(comma)."));
    else
      break;
  }

  int oldn = m_presetCombo->count();
  m_presetCombo->addItem(qs + "," + presetString);
  int newn = m_presetCombo->count();
  m_presetCombo->blockSignals(true);
  m_presetCombo->setCurrentIndex(m_presetCombo->count() - 1);
  m_presetCombo->blockSignals(false);

  savePresetList();
}

//-----------------------------------------------------------------------------

void StartupPopup::removePreset() {
  int index = m_presetCombo->currentIndex();
  if (index <= 0) return;

  // confirmation dialog
  int ret = DVGui::MsgBox(QObject::tr("Deleting \"%1\".\nAre you sure?")
                              .arg(m_presetCombo->currentText()),
                          QObject::tr("Delete"), QObject::tr("Cancel"));
  if (ret == 0 || ret == 2) return;

  m_presetCombo->removeItem(index);
  m_presetCombo->setCurrentIndex(0);
  savePresetList();
}

//-----------------------------------------------------------------------------

void StartupPopup::onPresetSelected(const QString &str) {
  if (str == custom || str.isEmpty()) return;
  QString name, arStr;
  int xres = 0, yres = 0;
  double fx = -1.0, fy = -1.0;
  QString xoffset = "", yoffset = "";
  double ar;

  if (parsePresetString(str, name, xres, yres, fx, fy, xoffset, yoffset, ar,
                        false)) {
    m_xRes = xres;
    m_yRes = yres;
    // The current solution is to preserve the DPI so that scenes are less
    // likely to become incompatible with pixels only mode in the future
    // Commented below is the default behavior of the camera settings widget
    // m_widthFld->setValue(m_heightFld->getValue() * ar);
    // m_dpiFld->setValue(m_xRes / m_widthFld->getValue());

    // here is the system that preserves dpi
    m_widthFld->setValue((double)xres / (double)m_dpi);
    m_heightFld->setValue((double)yres / (double)m_dpi);
    if (Preferences::instance()->getPixelsOnly()) {
      m_widthFld->setValue((double)xres / Stage::standardDpi);
      m_heightFld->setValue((double)yres / Stage::standardDpi);
    }
    m_resXFld->setValue(m_xRes);
    m_resYFld->setValue(m_yRes);
  } else {
    QMessageBox::warning(
        this, tr("Bad camera preset"),
        tr("'%1' doesn't seem to be a well formed camera preset. \n"
           "Possibly the preset file has been corrupted")
            .arg(str));
  }
}

//--------------------------------------------------------------------------

bool StartupPopup::parsePresetString(const QString &str, QString &name,
                                     int &xres, int &yres, double &fx,
                                     double &fy, QString &xoffset,
                                     QString &yoffset, double &ar,
                                     bool forCleanup) {
  /*
  parsing preset string with QString::split().
  !NOTE! fx/fy (camera size in inch) and xoffset/yoffset (camera offset used in
  cleanup camera) are optional,
  in order to keep compatibility with default (Harlequin's) reslist.txt
  */

  QStringList tokens = str.split(",", Qt::SkipEmptyParts);

  if (!(tokens.count() == 3 ||
        (!forCleanup && tokens.count() == 4) || /*- with "fx x fy" token -*/
        (forCleanup &&
         tokens.count() ==
             6))) /*- with "fx x fy", xoffset and yoffset tokens -*/
    return false;
  /*- name -*/
  name = tokens[0];

  /*- xres, yres  (like:  1024x768) -*/
  QStringList values = tokens[1].split("x");
  if (values.count() != 2) return false;
  bool ok;
  xres = values[0].toInt(&ok);
  if (!ok) return false;
  yres = values[1].toInt(&ok);
  if (!ok) return false;

  if (tokens.count() >= 4) {
    /*- fx, fy -*/
    values = tokens[2].split("x");
    if (values.count() != 2) return false;
    fx = values[0].toDouble(&ok);
    if (!ok) return false;
    fy = values[1].toDouble(&ok);
    if (!ok) return false;

    /*- xoffset, yoffset -*/
    if (forCleanup) {
      xoffset = tokens[3];
      yoffset = tokens[4];
      /*- remove single space -*/
      if (xoffset.startsWith(' ')) xoffset.remove(0, 1);
      if (yoffset.startsWith(' ')) yoffset.remove(0, 1);
    }
  }

  /*- AR -*/
  ar = aspectRatioStringToValue(tokens.last());

  return true;
}

//-----------------------------------------------------------------------------

double StartupPopup::aspectRatioStringToValue(const QString &s) {
  if (s == "") {
    return 1;
  }
  int i = s.indexOf("/");
  if (i <= 0 || i + 1 >= s.length()) return s.toDouble();
  int num           = s.left(i).toInt();
  int den           = s.mid(i + 1).toInt();
  if (den <= 0) den = 1;
  return (double)num / (double)den;
}

//-----------------------------------------------------------------------------

// A/R : value => string (e.g. '4/3' or '1.23')
QString StartupPopup::aspectRatioValueToString(double value, int width,
                                               int height) {
  double v = value;

  if (width != 0 && height != 0) {
    if (areAlmostEqual(value, (double)width / (double)height, 1e-3))
      return QString("%1/%2").arg(width).arg(height);
  }

  double iv = tround(v);
  if (fabs(iv - v) > 0.01) {
    for (int d = 2; d < 20; d++) {
      int n = tround(v * d);
      if (fabs(n - v * d) <= 0.01)
        return QString::number(n) + "/" + QString::number(d);
    }
    return QString::number(value, 'f', 5);
  } else {
    return QString::number((int)iv);
  }
}

//-----------------------------------------------------------------------------

void StartupPopup::onNewProjectButtonPressed() {
  CommandManager::instance()->execute(MI_NewProject);
}

//-----------------------------------------------------------------------------

void StartupPopup::onOpenProjectButtonPressed() {
  TProjectManager *pm = TProjectManager::instance();

  FileField::BrowserPopupController *bpc =
      FileField::getBrowserPopupController();
  if (!bpc) return;

  QString directory;
  TFilePath cfp = pm->getCurrentProject()->getProjectFolder();
  bpc->openPopup(QStringList(), true, cfp.getQString(), this);
  if (bpc->isExecute()) directory = bpc->getPath(false);
  // Note: if the user picked a project by clicking its red dot, makeCurrent()
  // already changed the project and refreshed this popup, then rejected the
  // browser — so isExecute() is false and the block below is skipped.

  if (!directory.isEmpty()) {
    TFilePath fp(directory);
    TFilePath pfp = pm->projectFolderToProjectPath(fp);

    if (TSystem::doesExistFileOrLevel(pfp))
      pm->setCurrentProjectPath(pfp);
    else
      pm->setCurrentProjectPath(fp);

    setupProjectChange();
    updateProjectCB();
    refreshExistingScenes();
    // Switch to "Open Existing Scene" tab so the user can pick a scene.
    m_scenesTab->setCurrentIndex(0);
    // Re-show the popup only if we ended up on an untitled scene (the normal
    // case after a project switch). If a scene was already loaded and onSceneChanged
    // already hid the popup, don't re-open it.
    if (TApp::instance()->getCurrentScene()->getScene()->isUntitled())
      show();
  }
}

//-----------------------------------------------------------------------------

void StartupPopup::refreshAfterProjectChange() {
  // The current project was already switched (and a new scene created) by the
  // caller; just resync the UI and keep this popup as the single visible window.
  updateProjectCB();
  refreshExistingScenes();
  // Land on the tab that matches this popup's mode (Create uses tab 1).
  m_scenesTab->setCurrentIndex(m_mode == CreateMode ? 1 : 0);
  show();
  raise();
  activateWindow();
}

//-----------------------------------------------------------------------------

void StartupPopup::onExploreProjectButtonPressed() {
  TProjectManager *pm = TProjectManager::instance();
  TFilePath cfp = pm->getCurrentProject()->getProjectFolder();

  QDesktopServices::openUrl(QUrl("file:///" + cfp.getQString()));
}

//-----------------------------------------------------------------------------

void StartupPopup::onSceneChanged() {
  // close the box if a recent scene has been selected
  if (!TApp::instance()->getCurrentScene()->getScene()->isUntitled()) {
    hide();
  } else {
    TFilePath path = TApp::instance()
                         ->getCurrentScene()
                         ->getScene()
                         ->getProject()
                         ->getProjectFolder();
    std::string pathStr = path.getQString().toStdString();
    updateProjectCB();
    refreshExistingScenes();
  }
}

//-----------------------------------------------------------------------------

void StartupPopup::onDpiChanged() {
  if (Preferences::instance()->getPixelsOnly()) {
    m_dpi = Stage::standardDpi;
    updateResolution();
  }
}

//-----------------------------------------------------------------------------

void StartupPopup::onLoadSceneButtonPressed() {
  CommandManager::instance()->execute(MI_LoadScene);
}

//-----------------------------------------------------------------------------

void StartupPopup::onRecentSceneClicked(int index) {
  if (index < 0) return;
  QString path =
      RecentFiles::instance()->getFilePath(index, RecentFiles::Scene);
  if (!TSystem::doesExistFileOrLevel(TFilePath(path.toStdWString()))) {
    RecentFiles::instance()->removeFilePath(index, RecentFiles::Scene);
    RecentFiles::instance()->refreshRecentFilesMenu(RecentFiles::Scene);
    for (int i = 0;
         i < m_recentNamesLabels.count() && i < RECENT_SCENES_MAX_COUNT; i++) {
      disconnect(m_recentNamesLabels[i]);
    }
    QString msg = QObject::tr("The selected scene could not be found.");
    DVGui::warning(msg);
    refreshRecentScenes();
  } else {
    // if (RecentFiles::instance()->getFileProject(index) != "-") {
    //  QString projectName = RecentFiles::instance()->getFileProject(index);
    //  int projectIndex    = m_projectsCB->findText(projectName);
    //  if (projectIndex >= 0) {
    //    TFilePath projectFp = m_projectPaths[projectIndex];
    //    TProjectManager::instance()->setCurrentProjectPath(projectFp);
    //  }
    //}
    if (!openScene(path, false)) return;
    QString origProjectName = RecentFiles::instance()->getFileProject(index);
    QString projectName     = QString::fromStdString(TApp::instance()
                                                     ->getCurrentScene()
                                                     ->getScene()
                                                     ->getProject()
                                                     ->getName()
                                                     .getName());
    if (origProjectName == "-" || origProjectName != projectName) {
      QString fileName =
          RecentFiles::instance()->getFilePath(index, RecentFiles::Scene);
      RecentFiles::instance()->removeFilePath(index, RecentFiles::Scene);
      RecentFiles::instance()->addFilePath(fileName, RecentFiles::Scene,
                                           projectName);
    } else
      RecentFiles::instance()->moveFilePath(index, 0, RecentFiles::Scene);
    RecentFiles::instance()->refreshRecentFilesMenu(RecentFiles::Scene);
    TFilePath projectPath =
        TProjectManager::instance()->getCurrentProjectPath();
    RecentFiles::instance()->addFilePath(
        projectPath.getParentDir().getQString(), RecentFiles::Project);
  }
}

//-----------------------------------------------------------------------------

void StartupPopup::onCameraUnitChanged(int index) {
  Preferences *pref = Preferences::instance();
  QStringList type;
  // preference value should not be translated
  type << "pixel"
       << "cm"
       << "mm"
       << "inch"
       << "field";

  double width  = m_widthFld->getValue();
  double height = m_heightFld->getValue();
  if (index != 0) {
    pref->setValue(pixelsOnly, false);
    pref->setValue(cameraUnits, type[index]);
    m_widthFld->setDecimals(4);
    m_heightFld->setDecimals(4);
    m_resTextLabel->show();
    m_resXFld->show();
    m_resYFld->show();
    m_resXLabel->show();
    m_dpiFld->show();
    m_dpiLabel->show();
    m_widthFld->setMeasure("camera.lx");
    m_heightFld->setMeasure("camera.ly");
    m_widthFld->setValue(width);
    m_heightFld->setValue(height);
  } else {
    pref->setValue(pixelsOnly, true);
    pref->setValue(linearUnits, "pixel");
    pref->setValue(cameraUnits, "pixel");
    m_widthFld->setDecimals(0);
    m_heightFld->setDecimals(0);
    m_resTextLabel->hide();
    m_resXFld->hide();
    m_resYFld->hide();
    m_resXLabel->hide();
    m_dpiFld->hide();
    m_dpiLabel->hide();
    m_widthFld->setMeasure("camera.lx");
    m_heightFld->setMeasure("camera.ly");
    m_widthFld->setValue(m_xRes / Stage::standardDpi);
    m_heightFld->setValue(m_yRes / Stage::standardDpi);
  }
}

//-----------------------------------------------------------------------------

void StartupPopup::onShowAtStartChanged(int index) {
  Preferences::instance()->setValue(startupPopupEnabled, index == Qt::Checked);
}

//-----------------------------------------------------------------------------

void StartupPopup::onAutoSaveOnChanged(int index) {
  Preferences::instance()->setValue(autosaveEnabled, index == Qt::Checked);
  m_autoSaveTimeFld->setEnabled(index);
}

//-----------------------------------------------------------------------------

void StartupPopup::onAutoSaveTimeChanged() {
  Preferences::instance()->setValue(autosavePeriod,
                                    m_autoSaveTimeFld->getValue());
}

//-----------------------------------------------------------------------------

void StartupPopup::updateResolution() {
  if (Preferences::instance()->getPixelsOnly()) {
    m_xRes = m_widthFld->getValue() * Stage::standardDpi;
    m_yRes = m_heightFld->getValue() * Stage::standardDpi;
    m_resXFld->setValue(m_xRes);
    m_resYFld->setValue(m_yRes);
  } else {
    m_xRes = m_widthFld->getValue() * m_dpi;
    m_yRes = m_heightFld->getValue() * m_dpi;
    m_resXFld->setValue(m_xRes);
    m_resYFld->setValue(m_yRes);
  }
  m_presetCombo->setCurrentIndex(0);
}

//-----------------------------------------------------------------------------

void StartupPopup::updateSize() {
  m_xRes = m_resXFld->getValue();
  m_yRes = m_resYFld->getValue();
  if (Preferences::instance()->getPixelsOnly()) {
    m_widthFld->setValue((double)m_xRes / Stage::standardDpi);
    m_heightFld->setValue((double)m_yRes / Stage::standardDpi);
  } else {
    m_widthFld->setValue((double)m_xRes / m_dpi);
    m_heightFld->setValue((double)m_yRes / m_dpi);
  }
  m_presetCombo->setCurrentIndex(0);
}

//-----------------------------------------------------------------------------

StartupLabel::StartupLabel(const QString &text, QWidget *parent, int index)
    : QLabel(parent), m_index(index) {
  setText(text);
  setObjectName("StartupLabel");
}

StartupLabel::~StartupLabel() {}

void StartupLabel::mousePressEvent(QMouseEvent *event) {
  // Left button only: the right one opens the context menu (another window).
  if (event->button() != Qt::LeftButton) {
    QLabel::mousePressEvent(event);
    return;
  }
  m_text              = text();
  std::string strText = m_text.toStdString();
  emit wasClicked(m_index);
}

//-----------------------------------------------------------------------------

StartupScenesList::StartupScenesList(QWidget *parent, const QSize &iconSize)
    : QListWidget(parent), m_iconSize(iconSize) {
  setObjectName("StartupScenesList");

  setMovement(QListWidget::Static);
  setFlow(QListView::Flow::LeftToRight);
  setViewMode(QListWidget::IconMode);
  setIconSize(m_iconSize);
  setUniformItemSizes(true);
  setMouseTracking(true);
  horizontalScrollBar()->setCursor(Qt::ArrowCursor);
  verticalScrollBar()->setCursor(Qt::ArrowCursor);

  bool ret = connect(this, SIGNAL(itemClicked(QListWidgetItem *)), this,
                     SLOT(onItemClicked(QListWidgetItem *)));
  assert(ret);

  clear();
}

StartupScenesList::~StartupScenesList() {}

QPixmap StartupScenesList::createScenePreview(const QString &name,
                                              const TFilePath &fp) {
  TFilePath iconPath = ToonzScene::getIconPath(fp);
  if (TFileStatus(iconPath).doesExist()) {
    QPixmap scenePreview(iconPath.getQString());
    if (!scenePreview.isNull()) {
      QPixmap pixmap(m_iconSize);
      pixmap.fill(Qt::white);
      QPainter painter(&pixmap);
      QPixmap scaledPixmap =
          scenePreview.scaled(m_iconSize, Qt::AspectRatioMode::KeepAspectRatio);
      painter.drawPixmap((m_iconSize.width() - scaledPixmap.width()) / 2,
                         (m_iconSize.height() - scaledPixmap.height()) / 2,
                         scaledPixmap);
      QPen pen(palette().text().color());
      pen.setStyle(Qt::DotLine);
      painter.setPen(pen);
      painter.drawRect((m_iconSize.width() - scaledPixmap.width()) / 2,
                       (m_iconSize.height() - scaledPixmap.height()) / 2,
                       scaledPixmap.width() - 1,
                       scaledPixmap.height() - 1);
      return pixmap;
    }
  }
  QPixmap pixmap(m_iconSize);
  pixmap.fill(Qt::white);
  return pixmap;
}

void StartupScenesList::clearScenes() {
    clear();
}

void StartupScenesList::addScene(const QString &name, const QString &path) {
  QPixmap pixmap;
  if (path == ":")
    pixmap =
        generateIconPixmap("new_scene", 1.0, m_iconSize, Qt::KeepAspectRatio);
  else if (path == ":PT") {
    // Special "Production Tracker" tile — opens the tracker standalone (no scene).
    // A light-blue "PT" pill, mirroring the storyboard "SB" badge.
    pixmap = QPixmap(m_iconSize);
    pixmap.fill(QColor(38, 42, 48));
    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing);
    QFont f = p.font(); f.setBold(true); f.setPixelSize(28); p.setFont(f);
    p.setPen(QColor(80, 190, 245));
    p.drawText(pixmap.rect(), Qt::AlignCenter, "PT");
    const int pad = 3, h = 14, r = 4;
    QString label("PT");
    QFont bf = p.font(); bf.setBold(true); bf.setPixelSize(9); p.setFont(bf);
    int w = p.fontMetrics().horizontalAdvance(label) + pad * 2 + 2;
    QRect badge(pad, pixmap.height() - h - pad, w, h);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(40, 160, 230, 230));  // azzurro
    p.drawRoundedRect(badge, r, r);
    p.setPen(Qt::white);
    p.drawText(badge, Qt::AlignCenter, label);
  } else
    pixmap = createScenePreview(name, TFilePath(path));

  // Pastiglia del RUOLO sulla miniatura: SB storyboard, SH shot, CH personaggio.
  //
  // ⚠️ Prima il ruolo si decideva per ESCLUSIONE (`!contains("role=shot")`), ed
  // era una modellazione a due stati — «storyboard o no» — travestita da tre.
  // Col terzo ruolo si rompeva subito: una scena personaggio avrebbe preso il
  // badge SB. Ora si legge l'attributo e si mostra cio' che c'e' scritto; un
  // ruolo futuro che non conosciamo non prende pastiglia, invece di prendere
  // quella sbagliata.
  if (path != ":" && path != ":PT") {
    QString ztoryPath = path;
    ztoryPath.replace(QRegularExpression("\\.tnz$"), ".ztoryc");
    QString role;
    if (QFile::exists(ztoryPath)) {
      QFile zf(ztoryPath);
      if (zf.open(QIODevice::ReadOnly | QIODevice::Text)) {
        // La radice <ztoryc role="…"> sta in cima: bastano pochi byte.
        const QString head = QString::fromUtf8(zf.read(512));
        QRegularExpressionMatch m =
            QRegularExpression("<ztoryc[^>]*\\brole=\"([^\"]*)\"").match(head);
        // Un sidecar senza attributo e' storyboard: e' cosi' che si scrivevano
        // prima che il ruolo esistesse, e sono ancora in giro.
        role = m.hasMatch() ? m.captured(1) : QString("storyboard");
      }
    }

    QString label;
    QColor  colour;
    if (role == "storyboard")     { label = "SB"; colour = QColor(255, 160,   0, 220); }
    else if (role == "shot")      { label = "SH"; colour = QColor( 90, 160, 255, 220); }
    else if (role == "character") { label = "CH"; colour = QColor( 90, 200, 120, 220); }
    else if (role == "plain")     { label = "PL"; colour = QColor(150, 150, 150, 220); }

    if (!label.isEmpty() && !pixmap.isNull()) {
      QPainter p(&pixmap);
      p.setRenderHint(QPainter::Antialiasing);
      const int pad = 3, h = 14, r = 4;
      QFont f = p.font(); f.setBold(true); f.setPixelSize(9); p.setFont(f);
      int w = p.fontMetrics().horizontalAdvance(label) + pad * 2 + 2;
      QRect badge(pad, pixmap.height() - h - pad, w, h);
      p.setPen(Qt::NoPen);
      p.setBrush(colour);
      p.drawRoundedRect(badge, r, r);
      p.setPen(Qt::white);
      p.drawText(badge, Qt::AlignCenter, label);
    }
  }

  QIcon icon(pixmap);
  QListWidgetItem *lw = new QListWidgetItem(name);
  lw->setData(Qt::UserRole, path);
  lw->setToolTip(name);
  lw->setIcon(icon);
  addItem(lw);
}

void StartupScenesList::findFirstScenePath(const QList<QString> paths) {
  int scenes = count();
  if (scenes == 0) {
    clearSelection();
    return;
  }

  QList<QString> scenesPaths;
  for (int i = 0; i < scenes; ++i) {
    scenesPaths.append(item(i)->data(Qt::UserRole).toString());
  }

  int sceneIndex = 0;
  int pathsCount = paths.count();
  for (int i = 0; i < pathsCount; ++i) {
    QString filename =
        RecentFiles::instance()->getFilePath(i, RecentFiles::Scene);
    int index = scenesPaths.indexOf(filename);
    if (index >= 0) {
      sceneIndex = index;
      break;
    }
  }

  setCurrentItem(item(sceneIndex));
  clearSelection();
}

void StartupScenesList::mouseMoveEvent(QMouseEvent *event) {
  QListWidgetItem *it = itemAt(event->pos());
  if (it) setCursor(Qt::PointingHandCursor);
  else    unsetCursor();
  // In multi-select mode let Qt manage selection normally; don't force hover highlight.
  if (!m_multiSelect) setCurrentItem(it);
  QListWidget::mouseMoveEvent(event);
}

void StartupScenesList::leaveEvent(QEvent *event) {
  unsetCursor();
  // In multi-select mode preserve selection so the user can Shift/Cmd-click.
  if (!m_multiSelect) clearSelection();
}

void StartupScenesList::contextMenuEvent(QContextMenuEvent *event) {
  // Il popup del tipo di scena si apre al RILASCIO del tasto destro
  // (mouseReleaseEvent): su macOS il menu contestuale arriva alla PRESSIONE,
  // e un dialogo modale aperto col tasto ancora giu' si prendeva il rilascio.
  // Qt restava con il destro «premuto» e non consegnava piu' alla lista
  // nessun rilascio: ogni clic seguente era solo una pressione, e tracker e
  // shot non si aprivano piu' (Franco, 2026-12-11; visto sotto lldb: sei
  // pressioni, zero rilasci).
  event->accept();
}

void StartupScenesList::mouseReleaseEvent(QMouseEvent *event) {
  QListWidget::mouseReleaseEvent(event);
  if (event->button() != Qt::RightButton) return;
  QListWidgetItem *it = itemAt(event->pos());
  if (!it) return;
  const QString path = it->data(Qt::UserRole).toString();
  if (path.isEmpty() || path == ":" || path == ":PT") return;
  const QString name = it->text();
  // Lo stesso popup dell'apertura e di Workflow > Scene Type… (ztorysceneclass.h):
  // prima qui c'era un menu a parte che poteva fare di una scena uno «shot»
  // senza legarla a nessuno shot del tracker, e l'unica pulizia degli shot
  // pubblicati stava solo qui.  Ora le regole sono in un posto solo.
  // Dopo l'evento, non dentro: il rilascio deve finire di essere consegnato.
  QTimer::singleShot(0, this, [this, path, name]() {
    if (!ZtorySceneClass::chooseFor(path, this)) return;
    // Rifare la miniatura e' l'unico modo di far vedere subito la pastiglia
    // nuova: senza, la correzione sembrerebbe non aver fatto niente.
    for (int row = 0; row < count(); row++) {
      if (item(row)->data(Qt::UserRole).toString() != path) continue;
      delete takeItem(row);
      addScene(name, path);
      if (row < count() - 1) insertItem(row, takeItem(count() - 1));
      break;
    }
  });
}

void StartupScenesList::onItemClicked(QListWidgetItem *item) {
  emit itemClicked(row(item));
}

OpenPopupCommandHandler<StartupPopup> openStartupPopup(MI_StartupPopup);
