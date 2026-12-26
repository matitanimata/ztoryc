#pragma once

#ifndef PREFERENCESPOPUP_H
#define PREFERENCESPOPUP_H

// TnzQt includes
#include "toonzqt/dvdialog.h"
#include "toonzqt/intfield.h"
#include "toonzqt/doublefield.h"
#include "toonzqt/colorfield.h"
#include "toonzqt/checkbox.h"
#include "toonzqt/filefield.h"

// TnzLib includes
#include "toonz/preferences.h"

// Qt includes
#include <QComboBox>
#include <QFontComboBox>
#include <QTextEdit>
#include <QtOpenGLWidgets/QOpenGLWidget>
#include <QSurfaceFormat>
#include <QOpenGLFunctions>
#include <QListWidget>
#include <QMouseEvent>

//==============================================================

//    Forward declarations

class QLineEdit;
class QPushButton;
class QLabel;
class QGroupBox;
class QScrollArea;

//==============================================================

//**********************************************************************************
//    PreferencesPopup  definition
//**********************************************************************************
typedef QPair<QString, QVariant> ComboBoxItem;

class SizeField final : public QWidget {
  Q_OBJECT
  DVGui::IntLineEdit *m_fieldX, *m_fieldY;

public:
  SizeField(QSize min, QSize max, QSize value = QSize(),
            QWidget* parent = nullptr);
  QSize getValue() const;
  void setValue(const QSize&);
signals:
  void editingFinished();
};

class PreferencesPopup;

typedef void (PreferencesPopup::*OnEditedPopupFunc)();

class PreferencesPopup final : public DVGui::Dialog {
  Q_OBJECT

  QMap<QWidget*, PreferencesItemId> m_controlIdMap;
  QMap<PreferencesItemId, OnEditedPopupFunc> m_onEditedFuncMap;
  QMap<PreferencesItemId, OnEditedPopupFunc> m_preEditedFuncMap;

  typedef std::pair<QString, QWidgetList> LabelsAndWidgets;
  std::vector<LabelsAndWidgets> m_searchableWidgets;

public:
  PreferencesPopup();

private:
  class FormatProperties;
  class AdditionalStyleEdit;
  class Display30bitChecker;
  class CategoryList;

private:
  Preferences* m_pref;
  FormatProperties* m_formatProperties;
  AdditionalStyleEdit* m_additionalStyleEdit;

  // DVGui::CheckBox *m_projectRootDocuments, *m_projectRootDesktop,
  //    *m_projectRootCustom;
  QPushButton* m_editLevelFormat;
  QComboBox* m_levelFormatNames;

  QLabel* m_searchLabel;
  QLineEdit *m_searchEdit;
  CategoryList* m_categoryList;
  std::vector<QGroupBox *> m_categoryBoxes;
  QScrollArea* m_preferenceScrollArea;

  // For importing preferences from a different installation
  DVGui::FileField* m_importPrefpath;
  QCheckBox* m_importPrefsCB;
  QCheckBox* m_importFavoritesCB;
  QCheckBox* m_importRoomsCB;
  QCheckBox* m_importProjectsCB;
  QCheckBox* m_importFxPluginsCB;
  QCheckBox* m_importStudioPalettesCB;
  QCheckBox* m_importLibraryCB;
  QCheckBox* m_importToonzfarmCB;

private:
  void rebuildFormatsList();
  QList<ComboBoxItem> buildFontStyleList() const;
  // Le lingue del lip sync si leggono dai modelli presenti (imballati con
  // l'applicazione o installati dall'utente), non da un elenco scritto a mano:
  // installare un modello deve bastare a vederlo qui.
  QList<ComboBoxItem> buildLipSyncLanguageList() const;
  void onAddLipSyncLanguage();

  QWidget* createUI(
      PreferencesItemId id,
      const QList<ComboBoxItem>& comboItems = QList<ComboBoxItem>(),
      bool isLineEdit = false, bool useMinMaxSlider = false);
  QGridLayout* insertGroupBoxUI(PreferencesItemId id, QGridLayout* layout);
  void insertUI(PreferencesItemId id, QGridLayout* layout,
                const QList<ComboBoxItem>& comboItems = QList<ComboBoxItem>(),
                bool isLineEdit = false, bool useMinMaxSlider = false);
  void insertDualUIs(
      PreferencesItemId leftId, PreferencesItemId rightId, QGridLayout* layout,
      const QList<ComboBoxItem>& leftComboItems  = QList<ComboBoxItem>(),
      const QList<ComboBoxItem>& rightComboItems = QList<ComboBoxItem>(),
      bool leftMinMaxSlider = false, bool rightMinMaxSlider = false);
  QString getUIString(PreferencesItemId id);
  QList<ComboBoxItem> getComboItemList(PreferencesItemId id) const;
  template <typename T>
  inline T getUI(PreferencesItemId id);

  QGridLayout* createGeneralLayout();
  QGridLayout* createInterfaceLayout();
  QGridLayout* createVisualizationLayout();
  QGridLayout* createLoadingLayout();
  QGridLayout* createSavingLayout();
  QGridLayout* createImportExportLayout();
  QGridLayout* createDrawingLayout();
  QGridLayout* createToolsLayout();
  QGridLayout* createXsheetLayout();
  QGridLayout* createAnimationLayout();
  QGridLayout* createPreviewLayout();
  QGridLayout* createOnionSkinLayout();
  QGridLayout* createColorsLayout();
  QGridLayout* createVersionControlLayout();
  QGridLayout* createTouchTabletLayout();
  QGridLayout* createImportPrefsLayout();

  //--- callbacks ---
  // General
  void onDefaultProjectPathChanged();
  void onAutoSaveChanged();
  void onAutoSaveOptionsChanged();
  void onWatchFileSystemClicked();
  void onPathAliasPriorityChanged();
  void onShowAdvancedOptionsChanged();
  // Interface
  void onStyleSheetTypeChanged();
  // void onIconThemeChanged();
  void onPixelsOnlyChanged();
  void beforeUnitChanged();
  void onUnitChanged();
  void beforeRoomChoiceChanged();
  void onColorCalibrationChanged();
  // Saving
  void onRecordAsUserChanged();
  // Drawing
  void onDefLevelTypeChanged();
  void onUseNumpadForSwitchingStylesClicked();
  // Tools
  void onLevelBasedToolsDisplayChanged();
  // Xsheet
  void onShowKeyframesOnCellAreaChanged();
  void onShowQuickToolbarClicked();
  void onZtoryPerWorkflowQuickToolbarChanged();
  void onUnifyColumnVisibilityTogglesChanged();
  void onShowXsheetBreadcrumbsClicked();
  void onShowDragBarsChanged();
  // Animation
  void onModifyExpressionOnMovingReferencesChanged();
  // Preview
  void onBlankCountChanged();
  void onBlankColorChanged();
  // Onion Skin
  void onOnionSkinVisibilityChanged();
  void onOnionColorChanged();
  // Colors
  void onTranspCheckDataChanged();
  void onChessboardChanged();
  void onUseThemeViewerColorsChanged();
  // Version Control
  void onSVNEnabledChanged();
  // Commonly used
  void notifySceneChanged();

private slots:
  void onChange();
  void onColorFieldChanged(const TPixel32&, bool);
  void onSliderChanged(bool);

  void onAutoSaveExternallyChanged();
  void onAutoSavePeriodExternallyChanged();
  // void onProjectRootChanged();

  void onEditAdditionalStyleSheet();
  void onAdditionalStyleSheetEdited();
  void onPixelUnitExternallySelected(bool on);
  void onInterfaceFontChanged(const QString& text);
  void onLutPathChanged();
  void onCheck30bitDisplay();
  void onFrameFormatButton();

  void onAddLevelFormat();
  void onRemoveLevelFormat();
  void onEditLevelFormat();
  void onLevelFormatEdited();
  void onImportPolicyExternallyChanged(int policy);
  void onImportPreferences();
  void onImport();

  void onCategoryListChanged(int);
  void onSelectionCleared();
  void onSearchTextChanged(const QString& text);
};

//**********************************************************************************
//    PreferencesPopup::CategoryList  definition
//**********************************************************************************

class PreferencesPopup::CategoryList : public QListWidget {
  Q_OBJECT
public:
  explicit CategoryList(QWidget* parent = nullptr) : QListWidget(parent) {};

signals:
  void selectionCleared();

protected:
  void mousePressEvent(QMouseEvent* event) override {
    QListWidget::mousePressEvent(event);

    if (!indexAt(event->pos()).isValid()) {
      clearSelection();         // Visually deselects items
      setCurrentItem(nullptr);  // Clears the internal "current" focus
      emit selectionCleared();
    }
  }
};

//**********************************************************************************
//    PreferencesPopup::FormatProperties  definition
//**********************************************************************************

class PreferencesPopup::FormatProperties final : public DVGui::Dialog {
  Q_OBJECT

public:
  FormatProperties(PreferencesPopup* parent);

  void setLevelFormat(const Preferences::LevelFormat& lf);
  Preferences::LevelFormat levelFormat() const;

private:
  QComboBox* m_dpiPolicy;

  DVGui::LineEdit *m_name, *m_regExp;

  DVGui::DoubleLineEdit *m_dpi, *m_colorSpaceGamma;

  DVGui::IntLineEdit *m_priority, *m_subsampling, *m_antialias;

  DVGui::CheckBox *m_premultiply, *m_whiteTransp, *m_doAntialias;

private slots:

  void updateEnabledStatus();
};

//**********************************************************************************
//   PreferencesPopup::Display30bitCheckerView  definition
//**********************************************************************************

class PreferencesPopup::Display30bitChecker final : public DVGui::Dialog {
  Q_OBJECT

  QSurfaceFormat m_currentDefaultFormat;

private:
  class GLView;

public:
  Display30bitChecker(PreferencesPopup* parent);
  ~Display30bitChecker();
};

class PreferencesPopup::Display30bitChecker::GLView final
    : public QOpenGLWidget,
      protected QOpenGLFunctions {
  Q_OBJECT
  bool m_is30bit;

public:
  GLView(QWidget* parent, bool is30bit);

protected:
  void initializeGL() override;
  void resizeGL(int width, int height) override;
  void paintGL() override;
};

//**********************************************************************************
//   PreferencesPopup::AdditionalStyleEdit  definition
//**********************************************************************************

class PreferencesPopup::AdditionalStyleEdit final : public DVGui::Dialog {
  Q_OBJECT

public:
  AdditionalStyleEdit(PreferencesPopup* parent);

private:
  QTextEdit* m_edit;

protected:
  void showEvent(QShowEvent* e) override;

private slots:
  void onOK();
  void onApply();
signals:
  void additionalSheetEdited();
};

#endif  // PREFERENCESPOPUP_H
