

// TnzCore includes
#include "tstream.h"

// TnzBase includes
#include "toutputproperties.h"
#include "tfx.h"
#include "tparamcontainer.h"
#include "tparamset.h"
#include "tfxattributes.h"
#include "historytypes.h"

// TnzLib includes
#include "toonz/fxdag.h"
#include "toonz/txshchildlevel.h"
#include "toonz/txshcell.h"
#include "toonz/observer.h"
#include "toonz/controlpointobserver.h"
#include "toonz/tcolumnfx.h"
#include "toonz/tcolumnfxset.h"
#include "toonz/txshlevelcolumn.h"
#include "toonz/txshpalettecolumn.h"
#include "toonz/txshzeraryfxcolumn.h"
#include "toonz/txshsoundcolumn.h"
#include "toonz/sceneproperties.h"
#include "toonz/toonzscene.h"
#include "toonz/childstack.h"
#include "toonz/columnfan.h"
#include "toonz/txshleveltypes.h"
#include "toonz/txshnoteset.h"
#include "toonz/txshsimplelevel.h"
#include "toonz/stage.h"
#include "toonz/textureutils.h"
#include "xshhandlemanager.h"
#include "orientation.h"
#include "toonz/expressionreferencemonitor.h"
#include "toonz/navigationtags.h"
#include "toonz/txshfoldercolumn.h"
#include "toonz/txshpegbarcolumn.h"

#include "toonz/txsheet.h"
#include "toonz/preferences.h"
#include "toonz/tstageobjectkeyframe.h"  // full def per getKeyframe() by-value

#include <QJsonDocument>
#include <QHash>
#include <QJsonObject>
#include <QJsonParseError>
#include <QUuid>

// STD includes
#include <set>

using namespace std;

DEFINE_CLASS_CODE(TXsheet, 18)

//-----------------------------------------------------------------------------
namespace {
//-----------------------------------------------------------------------------

constexpr size_t maxFlashFrameLabels      = 100000;
constexpr int maxFlashFrameLabelBytes     = 65536;
constexpr qint64 maxFlashFrameLabelsBytes = 64ll * 1024 * 1024;
constexpr int maxFlashFrameLabelRow       = 10000000;

bool validFlashFrameLabelType(const QString &type) {
  return type == "name" || type == "comment" || type == "anchor";
}

QJsonObject flashFrameLabelJson(const FlashFrameLabelData &label) {
  return {{"nativeLabelId", label.nativeLabelId},
          {"sourceTimelineId", label.sourceTimelineId},
          {"sourceLayerId", label.sourceLayerId},
          {"sourceFrameId", label.sourceFrameId},
          {"sourceFrameXmlId", label.sourceFrameXmlId},
          {"sourceLayerName", label.sourceLayerName},
          {"name", label.name},
          {"type", label.type},
          {"sourceFrameIndex", label.sourceFrameIndex},
          {"row", label.row},
          {"nativeColumn", label.nativeColumn},
          {"detached", label.detached}};
}

QByteArray encodedFlashFrameLabel(const FlashFrameLabelData &label) {
  const bool linked = !label.sourceTimelineId.isEmpty() &&
                      !label.sourceLayerId.isEmpty() &&
                      !label.sourceFrameId.isEmpty();
  const bool detached = label.sourceTimelineId.isEmpty() &&
                        label.sourceLayerId.isEmpty() &&
                        label.sourceFrameId.isEmpty();
  if (label.nativeLabelId.isEmpty() || (!linked && !detached) ||
      (detached && !label.sourceFrameXmlId.isEmpty()) ||
      label.sourceFrameXmlId.size() > 2048 || label.name.isEmpty() ||
      !validFlashFrameLabelType(label.type) || label.sourceFrameIndex < 0 ||
      label.sourceFrameIndex > maxFlashFrameLabelRow || label.row < 0 ||
      label.row > maxFlashFrameLabelRow || label.nativeColumn < -1 ||
      label.nativeColumn > maxFlashFrameLabelRow)
    throw TException("Invalid Flash frame label metadata.");
  const QByteArray encoded =
      QJsonDocument(flashFrameLabelJson(label)).toJson(QJsonDocument::Compact);
  if (encoded.size() > maxFlashFrameLabelBytes)
    throw TException("Flash frame label metadata record is too large.");
  return encoded;
}

FlashFrameLabelData decodeFlashFrameLabel(const QByteArray &encoded,
                                          bool versionTwo) {
  if (encoded.size() > maxFlashFrameLabelBytes)
    throw TException("Flash frame label metadata record is too large.");
  QJsonParseError error;
  const auto document = QJsonDocument::fromJson(encoded, &error);
  if (error.error != QJsonParseError::NoError || !document.isObject())
    throw TException("Invalid Flash frame label metadata JSON.");
  const auto json       = document.object();
  const char *strings[] = {"nativeLabelId", "sourceTimelineId", "sourceLayerId",
                           "sourceFrameId", "sourceLayerName",  "name",
                           "type"};
  for (const char *key : strings)
    if (!json.value(key).isString())
      throw TException("Invalid Flash frame label metadata string.");
  if (!json.value("sourceFrameXmlId").isUndefined() &&
      !json.value("sourceFrameXmlId").isString())
    throw TException("Invalid Flash frame label source locator.");
  const auto integralField = [&](const char *key, int minimum,
                                 bool optional = false) {
    const QJsonValue value = json.value(key);
    if (optional && value.isUndefined()) return -1;
    if (!value.isDouble())
      throw TException("Invalid Flash frame label metadata row.");
    const double number = value.toDouble();
    if (!std::isfinite(number) || number < minimum ||
        number > maxFlashFrameLabelRow || std::floor(number) != number)
      throw TException("Invalid Flash frame label metadata row.");
    return static_cast<int>(number);
  };
  FlashFrameLabelData label;
  label.nativeLabelId    = json.value("nativeLabelId").toString();
  label.sourceTimelineId = json.value("sourceTimelineId").toString();
  label.sourceLayerId    = json.value("sourceLayerId").toString();
  label.sourceFrameId    = json.value("sourceFrameId").toString();
  label.sourceFrameXmlId = json.value("sourceFrameXmlId").toString();
  label.sourceLayerName  = json.value("sourceLayerName").toString();
  label.name             = json.value("name").toString();
  label.type             = json.value("type").toString();
  label.sourceFrameIndex = integralField("sourceFrameIndex", 0);
  label.row              = integralField("row", 0);
  label.nativeColumn     = integralField("nativeColumn", -1, true);
  if (versionTwo && !json.value("detached").isBool())
    throw TException("Invalid Flash frame label detached state.");
  label.detached = versionTwo && json.value("detached").toBool();
  encodedFlashFrameLabel(label);
  return label;
}

string getColumnDefaultName(TXsheet *xsh, int col, QString oldName) {
  TXshColumn *column = xsh->getColumn(col);
  if (column) {
    TXshLevelColumn *lc = column->getLevelColumn();
    if (lc) {
      int r0, r1;
      if (lc->getRange(r0, r1)) {
        TXshCell cell = lc->getCell(r0);
        assert(!cell.isEmpty());
        TXshLevel *level = cell.m_level.getPointer();
        if (level) {
          bool isNumber = true;
          oldName.right(oldName.size() - 3).toInt(&isNumber);
          if (oldName.left(3) == "Col" && isNumber)
            return ::to_string(level->getName());
          else
            return "";
        }
      }
    }
  }
  return "Col" + std::to_string(col + 1);
}

//-----------------------------------------------------------------------------

void setColumnName(TXsheet *xsh, int col) {
  TStageObject *obj = xsh->getStageObject(TStageObjectId::ColumnId(col));
  QString oldName   = QString::fromStdString(obj->getName());
  string name       = getColumnDefaultName(xsh, col, oldName);
  if (!name.empty()) obj->setName(name);
}

}  // namespace

//=============================================================================
// TXsheetImp

struct TXsheet::TXsheetImp {
  unsigned long m_id;  //!< The xsheet instance's unique identifier

  TColumnSetT<TXshColumn> m_columnSet;
  TStageObjectTree *m_pegTree;
  FxDag *m_fxDag;

  int m_frameCount;
  int m_soloColumn;
  int m_viewColumn;

  TSoundTrackP m_mixedSound;
  ColumnFan m_columnFans[Orientations::COUNT];
  XshHandleManager *m_handleManager;
  ToonzScene *m_scene;

  ExpressionReferenceMonitor *m_expRefMonitor;

  int m_folderIdCount;

public:
  TXsheetImp();
  ~TXsheetImp();

  static inline unsigned long newIdentifier() {
    static unsigned long currentId = 0;
    return ++currentId;
  }

  void copyFoldedState();

private:
  void initColumnFans();

  // not implemented
  TXsheetImp(const TXsheetImp &);
  TXsheetImp &operator=(const TXsheetImp &);
};

//-----------------------------------------------------------------------------

TXsheet::SoundProperties::SoundProperties()
    : m_fromFrame(-1), m_toFrame(-1), m_frameRate(-1), m_isPreview(false) {}

//-----------------------------------------------------------------------------

TXsheet::SoundProperties::~SoundProperties() {}

//-----------------------------------------------------------------------------

inline bool TXsheet::SoundProperties::operator==(
    const SoundProperties &c) const {
  return m_fromFrame == c.m_fromFrame && m_toFrame == c.m_toFrame &&
         m_frameRate == c.m_frameRate && m_isPreview == c.m_isPreview;
}

inline bool TXsheet::SoundProperties::operator!=(
    const SoundProperties &c) const {
  return !(*this == c);
}

//-----------------------------------------------------------------------------

TXsheet::TXsheetImp::TXsheetImp()
    : m_id(newIdentifier())
    , m_pegTree(new TStageObjectTree)
    , m_handleManager(0)
    , m_fxDag(new FxDag())
    , m_frameCount(0)
    , m_soloColumn(-1)
    , m_viewColumn(-1)
    , m_mixedSound(0)
    , m_scene(0)
    , m_expRefMonitor(new ExpressionReferenceMonitor())
    , m_folderIdCount(0) {
  initColumnFans();
}

//-----------------------------------------------------------------------------

TXsheet::TXsheetImp::~TXsheetImp() {
  assert(m_pegTree);
  assert(m_fxDag);
  assert(m_handleManager);
  delete m_pegTree;
  delete m_fxDag;
  delete m_handleManager;
}

//-----------------------------------------------------------------------------

void TXsheet::TXsheetImp::initColumnFans() {
  for (auto o : Orientations::all()) {
    int index = o->dimension(PredefinedDimension::INDEX);
    m_columnFans[index].setDimensions(
        o->dimension(PredefinedDimension::LAYER),
        o->dimension(PredefinedDimension::CAMERA_LAYER));
  }
}

void TXsheet::TXsheetImp::copyFoldedState() {
  for (int i = 1; i < Orientations::COUNT; i++)
    m_columnFans[i].copyFoldedStateFrom(m_columnFans[0]);
}

//=============================================================================
// TXsheet

TXsheet::TXsheet()
    : TSmartObject(m_classCode)
    , m_player(0)
    , m_imp(new TXsheet::TXsheetImp)
    , m_notes(new TXshNoteSet())
    , m_cameraColumnIndex(0)
    , m_observer(nullptr)
    , m_navigationTags(new NavigationTags())
    , m_currentDrawingOnTop(false) {
  // extern TSyntax::Grammar *createXsheetGrammar(TXsheet*);
  m_soundProperties      = new TXsheet::SoundProperties();
  m_imp->m_handleManager = new XshHandleManager(this);
  m_imp->m_pegTree->setHandleManager(m_imp->m_handleManager);
  m_imp->m_pegTree->createGrammar(this);

  // Dummy camera column
  m_cameraColumn          = TXshColumn::createEmpty(0);
  m_cameraColumn->m_index = -1;
  m_cameraColumn->setXsheet(this);
}

//-----------------------------------------------------------------------------

TXsheet::~TXsheet() {
  texture_utils::invalidateTextures(this);

  assert(m_imp);
  if (m_notes) delete m_notes;
  if (m_soundProperties) delete m_soundProperties;
  if (m_navigationTags) delete m_navigationTags;
}

//-----------------------------------------------------------------------------

unsigned long TXsheet::id() const { return m_imp->m_id; }

//-----------------------------------------------------------------------------

int TXsheet::getFrameCount() const {
  if (!Preferences::instance()->isImplicitHoldEnabled()) 
    return m_imp->m_frameCount;

  // For implicit holds, use last Stop Frame marker or last Key frame marker as
  // frame count
  int r0, r1;

  int frameCount = m_imp->m_frameCount;
  for (int c = 0; c < getColumnCount(); c++) {

    r1            = getMaxFrame(c);
    TXshCell cell = getCell(r1, c);
    // If last frame is a stop frame, don't check for keyframe in the same
    // column in case of overshoot
    if (cell.getFrameId().isStopFrame()) {
      frameCount = std::max(frameCount, r1);
      continue;
    }

    TStageObject *pegbar = getStageObject(getColumnObjectId(c));
    if (!pegbar) continue;
    if (!pegbar->getKeyframeRange(r0, r1)) continue;
    frameCount = std::max(frameCount, (r1 + 1));
  }

  // Check camera keys
  TStageObjectId cameraId = getStageObjectTree()->getCurrentCameraId();
  TStageObject *camera    = getStageObject(cameraId);
  if (camera && camera->getKeyframeRange(r0, r1))
    frameCount = std::max(frameCount, (r1 + 1));

  return frameCount;
}

//-----------------------------------------------------------------------------

const TXshCell &TXsheet::getCell(int row, int col, bool implicitLookup,
                                 bool loopedLookup) const {
  return getCell(CellPosition(row, col), implicitLookup, loopedLookup);
}

const TXshCell &TXsheet::getCell(const CellPosition &pos, bool implicitLookup,
                                 bool loopedLookup) const {
  static const TXshCell emptyCell;

  TXshColumnP column = m_imp->m_columnSet.getColumn(pos.layer());
  if (!column) return emptyCell;
  TXshCellColumn *xshColumn = column->getCellColumn();
  if (!xshColumn) return emptyCell;
  int frame = pos.frame();
  return xshColumn->getCell(frame, implicitLookup, loopedLookup);
}

//-----------------------------------------------------------------------------

bool TXsheet::isImplicitCell(int row, int col) const {
  return isImplicitCell(CellPosition(row, col));
}

bool TXsheet::isImplicitCell(const CellPosition &pos) const {
  if (pos.layer() < 0 || !Preferences::instance()->isImplicitHoldEnabled())
    return false;

  TXshColumnP column = m_imp->m_columnSet.getColumn(pos.layer());
  if (!column) return false;
  TXshCellColumn *xshColumn = column->getCellColumn();
  if (!xshColumn) return false;

  return xshColumn->isCellImplicit(pos.frame());
}

//-----------------------------------------------------------------------------

bool TXsheet::isLoopedCell(int row, int col) const {
  return isLoopedCell(CellPosition(row, col));
}

bool TXsheet::isLoopedCell(const CellPosition &pos) const {
  if (pos.layer() < 0) return false;

  TXshColumnP column = m_imp->m_columnSet.getColumn(pos.layer());
  if (!column) return false;

  return column->isLoopedFrame(pos.frame());
}

//-----------------------------------------------------------------------------

bool TXsheet::setCell(int row, int col, const TXshCell &cell) {
  if (row < 0 || col < 0) return false;

  bool wasColumnEmpty = isColumnEmpty(col);
  TXshCellColumn *cellColumn;
  if (!cell.isEmpty()) {
    TXshLevel *level = cell.m_level.getPointer();
    assert(level);

    int levelType = level->getType();

    if (levelType == TXshColumn::eFolderType) return false;

    TXshColumn::ColumnType type = TXshColumn::eLevelType;

    if (levelType == SND_XSHLEVEL)
      type = TXshColumn::eSoundType;
    else if (levelType == SND_TXT_XSHLEVEL)
      type = TXshColumn::eSoundTextType;
    else if (levelType == PLT_XSHLEVEL)
      type = TXshColumn::ePaletteType;
    else if (levelType == ZERARYFX_XSHLEVEL)
      type = TXshColumn::eZeraryFxType;
    else if (levelType == MESH_XSHLEVEL)
      type = TXshColumn::eMeshType;

    cellColumn = touchColumn(col, type)->getCellColumn();
  } else {
    TXshColumn *column = getColumn(col);
    cellColumn         = column ? column->getCellColumn() : 0;
  }

  if (!cellColumn || cellColumn->isLocked()) return false;

  cellColumn->setXsheet(this);

  if (!cellColumn->setCell(row, cell)) {
    if (wasColumnEmpty) {
      removeColumn(col);
      insertColumn(col);
    }

    return false;
  }

  TFx *fx = cellColumn->getFx();
  if (wasColumnEmpty && fx && fx->getOutputConnectionCount() == 0 &&
      cellColumn->getPaletteColumn() == 0)
    getFxDag()->addToXsheet(fx);

  if (cell.isEmpty())
    updateFrameCount();
  else if (row >= m_imp->m_frameCount)
    m_imp->m_frameCount = row + (cell.getFrameId().isStopFrame() ? 0 : 1);

  TNotifier::instance()->notify(TXsheetChange());

  return true;
}

//-----------------------------------------------------------------------------

void TXsheet::getCells(int row, int col, int rowCount, TXshCell cells[],
                       bool implicitLookup, bool loopedLookup) const {
  static const TXshCell emptyCell;
  int i;
  TXshColumnP column = m_imp->m_columnSet.getColumn(col);
  if (!column) {
    for (i = 0; i < rowCount; i++) cells[i] = emptyCell;
    return;
  }
  TXshCellColumn *xshColumn = column->getCellColumn();
  if (!xshColumn) {
    for (i = 0; i < rowCount; i++) cells[i] = emptyCell;
    return;
  }
  xshColumn->getCells(row, rowCount, cells, implicitLookup, loopedLookup);
}

//-----------------------------------------------------------------------------

bool TXsheet::setCells(int row, int col, int rowCount, const TXshCell cells[]) {
  static const TXshCell emptyCell;
  int i = 0;
  while (i < rowCount && cells[i].isEmpty()) i++;

  // inserito da Elisa verso novembre 2009.
  // cosi' ha il difetto che se assegno celle vuote non fa nulla
  // per ora lo commento. bisogna indagare se questo rompe qualcosa

  // ho modificato il seguito per gestire il caso in cui i>=rowCount
  // => niente livelli dentro cells

  // if(i>=rowCount)
  //  return false;

  TXshColumn::ColumnType type = TXshColumn::eLevelType;
  if (i < rowCount) {
    TXshLevel *level = cells[i].m_level.getPointer();
    int levelType    = level->getType();

    if (levelType == TXshColumn::eFolderType) return false;

    if (levelType == SND_XSHLEVEL)
      type = TXshColumn::eSoundType;
    else if (levelType == SND_TXT_XSHLEVEL)
      type = TXshColumn::eSoundTextType;
    else if (levelType == PLT_XSHLEVEL)
      type = TXshColumn::ePaletteType;
    else if (levelType == ZERARYFX_XSHLEVEL)
      type = TXshColumn::eZeraryFxType;
    else if (levelType == MESH_XSHLEVEL)
      type = TXshColumn::eMeshType;
  }
  bool wasColumnEmpty = isColumnEmpty(col);
  if (col < 0) return false;
  TXshCellColumn *column = touchColumn(col, type)->getCellColumn();
  if (!column) return false;

  int oldColRowCount = column->getMaxFrame(true) + 1;
  bool ret           = column->setCells(row, rowCount, cells);
  if (!ret || column->isLocked()) {
    if (wasColumnEmpty) {
      removeColumn(col);
      insertColumn(col);
    }
    return false;
  }
  int newColRowCount = column->getMaxFrame(true) + 1;

  TFx *fx = column->getFx();
  if (wasColumnEmpty && fx && fx->getOutputConnectionCount() == 0)
    getFxDag()->addToXsheet(fx);
  column->setXsheet(this);

  if (newColRowCount > m_imp->m_frameCount)
    m_imp->m_frameCount = newColRowCount;
  else {
    if (oldColRowCount == m_imp->m_frameCount &&
        newColRowCount < m_imp->m_frameCount)
      updateFrameCount();
  }

  return true;
}

//-----------------------------------------------------------------------------

void TXsheet::insertCells(int row, int col, int rowCount) {
  TXshColumnP column = m_imp->m_columnSet.getColumn(col);
  if (!column || column->isLocked()) return;
  TXshCellColumn *xshColumn = column->getCellColumn();
  if (!xshColumn) return;
  xshColumn->insertEmptyCells(row, rowCount);
  // aggiorno il frame count
  int fc = xshColumn->getMaxFrame(true) + 1;
  if (fc > m_imp->m_frameCount) m_imp->m_frameCount = fc;

  // "Keyframes follow exposure" (Preference, default off): i keyframe della
  // colonna a partire da `row` slittano in basso di `rowCount`, così restano
  // incollati alle loro celle.  Simmetrico con removeCells() → undo-safe perché
  // le operazioni (Level Extender, Insert…) rieseguono il do/undo passando da
  // queste primitive.
  if (rowCount > 0 &&
      Preferences::instance()->isKeyframesFollowExposureEnabled()) {
    TStageObject *obj = getStageObject(getColumnObjectId(col));
    if (obj) {
      TStageObject::KeyframeMap km;
      obj->getKeyframes(km);
      std::set<int> toShift;
      for (auto &kv : km)
        if (kv.first >= row) toShift.insert(kv.first);
      if (!toShift.empty()) obj->moveKeyframes(toShift, rowCount);
    }
  }
}

//-----------------------------------------------------------------------------

void TXsheet::removeCells(int row, int col, int rowCount, bool keepCellMarks) {
  TXshColumnP column = m_imp->m_columnSet.getColumn(col);
  if (!column || column->isLocked()) return;

  TXshCellColumn *xshCellColumn = column->getCellColumn();
  if (!xshCellColumn) return;

  int oldColRowCount = xshCellColumn->getMaxFrame(true) + 1;
  xshCellColumn->removeCells(row, rowCount, keepCellMarks);

  // "Keyframes follow exposure" (Preference): rimuovo i keyframe nello span
  // cancellato e slitto in alto di rowCount quelli successivi.  Simmetrico con
  // insertCells() → undo-safe.
  if (rowCount > 0 &&
      Preferences::instance()->isKeyframesFollowExposureEnabled()) {
    TStageObject *obj = getStageObject(getColumnObjectId(col));
    if (obj) {
      for (int r = row; r < row + rowCount; r++)
        if (obj->isKeyframe(r)) obj->removeKeyframeWithoutUndo(r);
      TStageObject::KeyframeMap km;
      obj->getKeyframes(km);
      std::set<int> toShift;
      for (auto &kv : km)
        if (kv.first >= row + rowCount) toShift.insert(kv.first);
      if (!toShift.empty()) obj->moveKeyframes(toShift, -rowCount);
    }
  }

  // aggiornamento framecount
  if (oldColRowCount == m_imp->m_frameCount) updateFrameCount();

  TNotifier::instance()->notify(TXsheetChange());
}

//-----------------------------------------------------------------------------

void TXsheet::clearCells(int row, int col, int rowCount) {
  const TXshColumnP &column = m_imp->m_columnSet.getColumn(col);
  if (!column || column->isLocked()) return;

  TXshCellColumn *xshCellColumn = column->getCellColumn();
  if (!xshCellColumn) return;

  int oldColRowCount = xshCellColumn->getMaxFrame(true) + 1;
  xshCellColumn->clearCells(row, rowCount);

  // aggiornamento framecount
  if (oldColRowCount == m_imp->m_frameCount) updateFrameCount();
}

//-----------------------------------------------------------------------------

void TXsheet::clearAll() {
  int c0 = 0, c1 = m_imp->m_columnSet.getColumnCount() - 1;
  int r0 = 0, r1 = getFrameCount() - 1;
  m_imp->m_columnSet.clear();
  m_flashFrameLabels.clear();
  m_flashFrameLabelIds.clear();
  m_flashFrameLabelBytes = 0;
  m_removedColumnFlashLabels.clear();

  if (m_imp->m_pegTree) {
    delete m_imp->m_pegTree;
    m_imp->m_pegTree = new TStageObjectTree();
    m_imp->m_pegTree->setHandleManager(m_imp->m_handleManager);
    m_imp->m_pegTree->createGrammar(this);
  }

  if (m_imp->m_fxDag) {
    delete m_imp->m_fxDag;
    m_imp->m_fxDag = new FxDag();
  }

  m_imp->m_frameCount = 0;
  m_imp->m_mixedSound = 0;
}

//-----------------------------------------------------------------------------

int TXsheet::getCellRange(int col, int &r0, int &r1) const {
  r0                 = 0;
  r1                 = -1;
  TXshColumnP column = m_imp->m_columnSet.getColumn(col);
  if (!column) return 0;
  TXshCellColumn *cellColumn = column->getCellColumn();
  if (!cellColumn) return 0;
  return cellColumn->getRange(r0, r1);
}

//-----------------------------------------------------------------------------

int TXsheet::getMaxFrame(int col) const {
  TXshColumnP column = m_imp->m_columnSet.getColumn(col);
  if (!column) return 0;
  return column->getMaxFrame();
}

//-----------------------------------------------------------------------------

void TXsheet::getUpdateRanges(int col, int frame, int endFrame,
                              std::vector<QPair<int, int>> *output,
                              int channel = TStageObject::T_DrawingNumber) {
  TStageObject *pegbar = getStageObject(TStageObjectId::ColumnId(col));
  if (pegbar == nullptr) return;
  TDoubleParamP drawingNumberParamP =
      pegbar->getParam((TStageObject::Channel)channel);
  TXshColumn *column = getColumn(col);
  if (column == nullptr) return;
  int keyframeAmount = drawingNumberParamP->getKeyframeCount();
  if (keyframeAmount == 0) return;
  int firstFrame = drawingNumberParamP->getKeyframe(0).m_frame;
  int lastFrame  = drawingNumberParamP->getKeyframe(keyframeAmount - 1).m_frame;
  if ((frame < firstFrame || frame > lastFrame) && endFrame < 0) return;

  if (frame > lastFrame) {
    output->push_back(QPair<int, int>(lastFrame, frame));
    return;
  }

  int f = frame;
  for (int i = 0; i < keyframeAmount; i++) {
    int nf = drawingNumberParamP->getKeyframe(i).m_frame;
    if (nf < f) continue;
    if (f > nf) break;
    int pf = i == 0 ? frame : drawingNumberParamP->getKeyframe(i - 1).m_frame;
    QPair<int, int> range(pf, nf);
    output->push_back(range);
    f = nf;
  }
  if (f < endFrame) output->push_back(QPair<int, int>(f, endFrame));
}

//-----------------------------------------------------------------------------

void TXsheet::updateNonZeroDrawingNumberCellsParam(TXshColumn *column,
                                                   const TParamChange &c) {
  if (!column) return;
  updateNonZeroDrawingNumberCells(column->getIndex(), c.m_firstAffectedFrame,
                                  c.m_lastAffectedFrame);
}

//-----------------------------------------------------------------------------

bool TXsheet::updateNonZeroDrawingNumberCellsBox(int r, int c0, int c1) {
  for (int c = c0; c <= c1; c++) {
    updateNonZeroDrawingNumberCells(c, r);
  }

  return true;
}

//-----------------------------------------------------------------------------

void TXsheet::updateNonZeroDrawingNumberCells(int col, int frame,
                                              int endFrame) {
  if (col < 0 || frame < 0) return;

  TXshColumn *column = getColumn(col);
  if (column == nullptr || column->isEmpty() ||
      column->getColumnType() != TXshColumn::eLevelType)
    return;

  // do not alter locked columns
  if (column->isLocked() ||
      column->getParentFolder() != nullptr && column->isParentFolderLocked())
    return;

  TStageObject *pegbar = getStageObject(TStageObjectId::ColumnId(col));
  if (pegbar == nullptr) return;

  // only alter if it has keyframes for drawingnumber
  TDoubleParamP drawingNumberParamP = pegbar->getDrawingNumberParamP();
  if (!drawingNumberParamP->hasKeyframes()) return;

  int overrideOutside = true;

  // get keyframe indexes
  if (frame == INT_MAX) frame = column->getMaxFrame();
  std::vector<QPair<int, int>> updateRanges;
  getUpdateRanges(col, frame, endFrame, &updateRanges);
  if (!updateRanges.size()) return;

  int r0, r1;
  column->getLevelColumn()->getRange(r0, r1);

  TXshCell cell;
  TXshCell zeroCell  = TXshCell(0, 0);
  TXshCell firstcell = getCell(r0, col);

  int prevDrawingNumber = -1;

  int firstkeyframeindex = drawingNumberParamP->keyframeIndexToFrame(0);
  int lastkeyframeindex =
      /* pegbar->isCycleEnabled()
          ? INT_MAX
          : */drawingNumberParamP->keyframeIndexToFrame(
                drawingNumberParamP->getKeyframeCount() - 1);

  bool implicitMode = Preferences::instance()->isImplicitHoldEnabled();

  foreach (auto updateRange, updateRanges) {
    for (int r = updateRange.first; r <= updateRange.second; r++) {
      double drawingNumberDouble = pegbar->getDrawingNumber(r);
      int drawingNumber          = drawingNumberDouble;
      if (overrideOutside &&
          (r < firstkeyframeindex || r > lastkeyframeindex)) {
        if (drawingNumber >= 0) {
          setCell(r, col, zeroCell);
        }
        continue;
      }

      if (r != updateRange.first && r != updateRange.second) {
        if (prevDrawingNumber && prevDrawingNumber >= drawingNumberDouble)
          drawingNumber = std::ceil(drawingNumberDouble);
        else
          drawingNumber = std::floor(drawingNumberDouble);
      }
      if (!implicitMode || prevDrawingNumber != drawingNumber ||
          r == updateRange.first || r == updateRange.second) {
        cell = getCell(r, col);
        if (cell.isEmpty()) cell.m_level = firstcell.m_level;
        cell.m_frameId = drawingNumber;
        setCell(r, col, cell);
      } else
        setCell(r, col, zeroCell);

      prevDrawingNumber = drawingNumber;
    }
  }
}

//-----------------------------------------------------------------------------

class UndoDrawingNumberChange final : public TUndo {
  TXsheet *m_xsh;
  int m_col;
  std::vector<std::pair<int, TXshCell>> m_frameCells;

public:
  UndoDrawingNumberChange(TXsheet *xsh, int col,
                          std::vector<std::pair<int, TXshCell>> frameCells)
      : m_xsh(xsh), m_col(col), m_frameCells(frameCells) {
  }

  void undo() const override {
    if (m_xsh) {
      foreach (auto frameCell , m_frameCells)
        m_xsh->setCell(frameCell.first, m_col, frameCell.second);
    }
  };
  void redo() const override {};
  int getSize() const override { return sizeof(*this); }

  QString getHistoryString() override { return ""; }
  int getHistoryType() override { return HistoryType::EditTool_Move; }
};

bool TXsheet::addUndoDrawingNumberChange(int row, TStageObjectId objId) {
  if (!objId.isColumn()) return false;

  TStageObject *stgObj = getStageObject(objId);

  TStageObject::KeyframeMap keyframes;
  stgObj->getKeyframes(keyframes);
  int col = objId.getIndex();
  int r0, r1;

  std::set<double> frames;

  foreach (auto keys, keyframes) frames.insert(keys.first);

  getCellRange(col, r0, r1);
  int n = r1 + 1;
  std::vector<TXshCell> cells(n);
  getCells(0, col, n, &cells[0], false, false);

  return addUndoDrawingNumberChange(row, col, frames, cells);
}

bool TXsheet::addUndoDrawingNumberChange(int row, int col,
                                         std::set<double> frames,
                                         std::vector<TXshCell> cells) {
  int firstKeyframe = row;
  int lastKeyframe  = row;
  if (frames.size()) {
    firstKeyframe = *frames.begin();
    lastKeyframe  = *frames.rbegin();
    if (row >= firstKeyframe && row <= lastKeyframe) return false;
  }

  std::vector<std::pair<int, TXshCell>> frameCells;
  int r0, r1;
  if (row < firstKeyframe) {
    r0 = row;
    r1 = firstKeyframe;
  } else if (row > lastKeyframe) {
    r0 = lastKeyframe + 1;
    r1 = row + 1;
  } else {
    r0 = row;
    r1 = row + 1;
  }
  if (r0 < 0) r0 = 0;
  if (r1 >= cells.size()) r1 = cells.size();

  for (int r = r0; r < r1; r++) {
    if (cells[r].isEmpty()) continue;
    frameCells.push_back(std::pair(r, cells[r]));
  }

  if (frameCells.empty())
    frameCells.push_back(std::pair(r0, TXshCell(0, TFrameId::EMPTY_FRAME)));

  UndoDrawingNumberChange *undo =
      new UndoDrawingNumberChange(this, col, frameCells);
  TUndoManager::manager()->add(undo);

  return true;
}

//-----------------------------------------------------------------------------

void TXsheet::restoreDrawings(int col, int from, int to, TXsheet *xsh,
                              QMap<int, std::vector<TXshCell>> drawings) {
  for (int f = from; f <= to; f++) {
    if (f >= drawings[col].size()) continue;
    xsh->setCell(f, col, drawings[col][f]);
  }
}

//-----------------------------------------------------------------------------

bool TXsheet::isColumnEmpty(int col) const {
  TXshColumnP column = m_imp->m_columnSet.getColumn(col);
  return column ? column->isEmpty() : true;
}

//-----------------------------------------------------------------------------

void TXsheet::getUsedLevels(set<TXshLevel *> &levels) const {
  set<const TXsheet *> visitedXshs;
  vector<const TXsheet *> todoXshs;

  visitedXshs.insert(this);
  todoXshs.push_back(this);

  while (!todoXshs.empty()) {
    const TXsheet *xsh = todoXshs.back();
    todoXshs.pop_back();

    auto retainLevel = [&](TXshLevel *level) {
      if (!level) return;
      levels.insert(level);
      if (auto *child = level->getChildLevel()) {
        TXsheet *childXsh = child->getXsheet();
        if (visitedXshs.insert(childXsh).second) todoXshs.push_back(childXsh);
      }
    };

    int c0 = 0, c1 = xsh->getColumnCount() - 1;
    for (int c = c0; c <= c1; ++c) {
      TXshColumnP column = const_cast<TXsheet *>(xsh)->getColumn(c);
      if (!column) continue;

      // Deleted Flash artwork keeps a detached source occurrence in an empty
      // native column. Keep its level (and nested sheet) in the cast so Remove
      // Unused cannot make that lineage impossible to resolve after reopen.
      if (auto *native = column->getLevelColumn())
        for (const auto &placement : native->flashPlacements())
          if (placement.detached) retainLevel(placement.level.getPointer());

      TXshCellColumn *cellColumn = column->getCellColumn();
      if (!cellColumn) continue;

      int r0, r1;
      if (!cellColumn->getRange(r0, r1)) continue;

      TXshLevel *level = 0;
      for (int r = r0; r <= r1; r++) {
        TXshCell cell = cellColumn->getCell(r);
        if (cell.isEmpty() || !cell.m_level) continue;

        if (level != cell.m_level.getPointer()) {
          level = cell.m_level.getPointer();
          retainLevel(level);
        }
      }
    }
  }
}

//-----------------------------------------------------------------------------

bool TXsheet::isLevelUsed(TXshLevel *level) const {
  set<TXshLevel *> levels;
  getUsedLevels(levels);
  return levels.count(level) > 0;
}

//-----------------------------------------------------------------------------

TStageObject *TXsheet::getStageObject(const TStageObjectId &id) const {
  assert(id != TStageObjectId::NoneId);
  return m_imp->m_pegTree->getStageObject(id);
}

//-----------------------------------------------------------------------------

TStageObjectTree *TXsheet::getStageObjectTree() const {
  return m_imp->m_pegTree;
}

//-----------------------------------------------------------------------------

TAffine TXsheet::getPlacement(const TStageObjectId &id, int frame) const {
  assert(id != TStageObjectId::NoneId);
  return m_imp->m_pegTree->getStageObject(id)->getPlacement(frame);
}

//-----------------------------------------------------------------------------

double TXsheet::getZ(const TStageObjectId &id, int frame) const {
  assert(id != TStageObjectId::NoneId);
  return m_imp->m_pegTree->getStageObject(id)->getZ(frame);
}

//-----------------------------------------------------------------------------

double TXsheet::getNoScaleZ(const TStageObjectId &id) const {
  assert(id != TStageObjectId::NoneId);
  return m_imp->m_pegTree->getStageObject(id)->getNoScaleZ();
}

//-----------------------------------------------------------------------------

TAffine TXsheet::getParentPlacement(const TStageObjectId &id, int frame) const {
  assert(id != TStageObjectId::NoneId);
  return m_imp->m_pegTree->getStageObject(id)->getParentPlacement(frame);
}

//-----------------------------------------------------------------------------

TPointD TXsheet::getCenter(const TStageObjectId &id, int frame) const {
  assert(id != TStageObjectId::NoneId);
  return m_imp->m_pegTree->getStageObject(id)->getCenter(frame);
}

//-----------------------------------------------------------------------------

void TXsheet::setCenter(const TStageObjectId &id, int frame,
                        const TPointD &centerPoint, const TPointD &frameCenter,
                        bool resetOrigin) {
  assert(id != TStageObjectId::NoneId);
  m_imp->m_pegTree->getStageObject(id)->setCenter(frame, centerPoint,
                                                  frameCenter, resetOrigin);
}

//-----------------------------------------------------------------------------

TStageObjectId TXsheet::getStageObjectParent(const TStageObjectId &id) {
  assert(id != TStageObjectId::NoneId);
  return m_imp->m_pegTree->getStageObject(id)->getParent();
}

//-----------------------------------------------------------------------------

void TXsheet::setStageObjectParent(const TStageObjectId &id,
                                   const TStageObjectId &parentId) {
  assert(id != TStageObjectId::NoneId);
  m_imp->m_pegTree->getStageObject(id)->setParent(parentId);
}

//-----------------------------------------------------------------------------

bool TXsheet::hasChildren(const TStageObjectId &id) const {
  assert(id != TStageObjectId::NoneId);
  return m_imp->m_pegTree->getStageObject(id)->hasChildren();
}

//-----------------------------------------------------------------------------

TAffine TXsheet::getCameraAff(int frame) const {
  TStageObjectId cameraId = getStageObjectTree()->getCurrentCameraId();
  TAffine cameraAff       = getPlacement(cameraId, frame);
  double cameraZ          = getZ(cameraId, frame);
  TAffine aff             = cameraAff * TScale((1000 + cameraZ) / 1000);
  return aff;
}

//-----------------------------------------------------------------------------

void TXsheet::reverseCells(int r0, int c0, int r1, int c1) {
  int rowCount = r1 - r0;
  if (rowCount < 0 || c1 - c0 < 0) return;

  for (int j = c0; j <= c1; j++) {
    int i1, i2;
    for (i1 = r0, i2 = r1; i1 < i2; i1++, i2--) {
      TXshCell app1 = getCell(CellPosition(i1, j), false, false);
      TXshCell app2 = getCell(CellPosition(i2, j), false, false);
      setCell(i1, j, app2);
      setCell(i2, j, app1);
    }
  }

  // "Keyframes follow exposure": specchia anche i keyframe nel range (chiave a
  // r → r0+r1-r).  setCell non tocca i keyframe, quindi lo facciamo qui.  È
  // un'involuzione → ReverseUndo (undo==redo) resta valido senza codice extra.
  if (Preferences::instance()->isKeyframesFollowExposureEnabled()) {
    for (int j = c0; j <= c1; j++) {
      TStageObject *obj = getStageObject(getColumnObjectId(j));
      if (!obj) continue;
      TStageObject::KeyframeMap km;
      obj->getKeyframes(km);
      std::vector<std::pair<int, TStageObject::Keyframe>> inRange;
      for (auto &kv : km)
        if (kv.first >= r0 && kv.first <= r1) inRange.push_back(kv);
      if (inRange.empty()) continue;
      for (auto &kv : inRange) obj->removeKeyframeWithoutUndo(kv.first);
      for (auto &kv : inRange)
        obj->setKeyframeWithoutUndo(r0 + r1 - kv.first, kv.second);
    }
  }
}

//-----------------------------------------------------------------------------

void TXsheet::swingCells(int r0, int c0, int r1, int c1) {
  int rowCount = r1 - r0;
  if (rowCount < 0 || c1 - c0 < 0) return;
  int r0Mod = r1 + 1;
  for (int c = c0; c <= c1; ++c) {
    insertCells(r0Mod, c, rowCount);
    shiftMarkers(r1, c, rowCount);
  }

  // "Keyframes follow exposure": il tail è la copia rovesciata di [r0, r1-1]
  // (il pivot r1 non si duplica).  Chiave a s → 2*r1 - s.  L'undo (SwingUndo)
  // rimuove il tail con removeCells → simmetrico, undo gratis.
  bool followExp = Preferences::instance()->isKeyframesFollowExposureEnabled();

  for (int j = c0; j <= c1; j++) {
    std::map<int, TStageObject::Keyframe> srcKeys;
    TStageObject *obj =
        followExp ? getStageObject(getColumnObjectId(j)) : nullptr;
    if (obj) {
      TStageObject::KeyframeMap km;
      obj->getKeyframes(km);
      for (auto &kv : km)
        if (kv.first >= r0 && kv.first <= r1 - 1) srcKeys[kv.first] = kv.second;
    }
    for (int i1 = r0Mod, i2 = r1 - 1; i2 >= r0; i1++, i2--) {
      TXshCell cell = getCell(CellPosition(i2, j), false, false);
      setCell(i1, j, cell);
      if (obj) {
        auto it = srcKeys.find(i2);
        if (it != srcKeys.end()) obj->setKeyframeWithoutUndo(i1, it->second);
      }
    }
  }
}

//-----------------------------------------------------------------------------

bool TXsheet::incrementCells(int r0, int c0, int r1, int c1,
                             vector<std::pair<TRect, TXshCell>> &forUndo) {
  for (int j = c0; j <= c1; j++) {
    int i = r0;
    while (getCell(CellPosition(i, j), true, false).isEmpty() && i <= r1 - 1)
      i++;

    for (; i <= r1 - 1; i++) {
      if (getCell(CellPosition(i + 1, j)).isEmpty()) break;
      const TXshCell &ce1 = getCell(CellPosition(i, j), true, false),
                     &ce2 = getCell(CellPosition(i + 1, j), true, false);
      if (ce2.getSimpleLevel() != ce1.getSimpleLevel() ||
          ce2.getFrameId().getNumber() < ce1.getFrameId().getNumber())
        return false;
    }
    i = r0;
    while (getCell(CellPosition(i, j), true, false).isEmpty() && i <= r1 - 1)
      i++;
    int count;
    for (; i <= r1 - 1; i++) {
      count = 1;
      if (getCell(CellPosition(i + 1, j), true, false).isEmpty()) continue;

      int frame1 =
          getCell(CellPosition(i, j), true, false).getFrameId().getNumber();
      if (frame1 == TFrameId::EMPTY_FRAME || frame1 == TFrameId::STOP_FRAME)
        break;
      while ((i + 1 <= r1) &&
             !getCell(CellPosition(i + 1, j), true, false).isEmpty() &&
             !getCell(CellPosition(i + 1, j), true, false)
                  .getFrameId()
                  .isStopFrame() &&
             getCell(CellPosition(i + 1, j), true, false)
                     .getFrameId()
                     .getNumber() ==
              getCell(CellPosition(i, j), true, false).getFrameId().getNumber())
        i++, count++;

      int frame2 =
          getCell(CellPosition(i + 1, j), true, false).getFrameId().getNumber();
      if (frame2 == TFrameId::EMPTY_FRAME || frame2 == TFrameId::STOP_FRAME)
        break;

      if (frame1 + count == frame2)
        continue;
      else if (frame1 + count < frame2)  // add
      {
        int numCells = frame2 - frame1 - count;
        insertCells(i + 1, j, numCells);
        TXshCell cell(0, TFrameId::NO_FRAME);
        forUndo.push_back(std::pair<TRect, TXshCell>(
            TRect(i + 1, j, i + 1 + numCells - 1, j), cell));
        if (!Preferences::instance()->isImplicitHoldEnabled()) {
          for (int k = 1; k <= numCells; k++) {
            TXshCell cell = getCell(CellPosition(i, j), false, false);
            setCell(i + k, j, cell);
          }
        }
        i += numCells;
        r1 += numCells;
      } else  // remove
      {
        int numCells = count - frame2 + frame1;
        i            = i - numCells;
        TXshCell cell = getCell(CellPosition(i + 1, j), false, false);
        forUndo.push_back(std::pair<TRect, TXshCell>(
            TRect(i + 1, j, i + 1 + numCells - 1, j), cell));
        removeCells(i + 1, j, numCells, true);
        r1 -= numCells;
      }
    }
  }
  return true;
}

//-----------------------------------------------------------------------------

void TXsheet::duplicateCells(int r0, int c0, int r1, int c1, int upTo) {
  if (upTo < r1 + 1) return;
  int chunk = r1 - r0 + 1;

  // "Keyframes follow exposure": duplico anche i keyframe del chunk sorgente
  // su ogni copia.  L'undo (DuplicateUndo) rimuove il tail con removeCells →
  // cancella i keyframe duplicati e ri-slitta → simmetrico, undo gratis.
  bool followExp = Preferences::instance()->isKeyframesFollowExposureEnabled();

  for (int j = c0; j <= c1; j++) {
    std::map<int, TStageObject::Keyframe> srcKeys;
    TStageObject *obj =
        followExp ? getStageObject(getColumnObjectId(j)) : nullptr;
    if (obj) {
      TStageObject::KeyframeMap km;
      obj->getKeyframes(km);
      for (auto &kv : km)
        if (kv.first >= r0 && kv.first <= r1) srcKeys[kv.first] = kv.second;
    }

    insertCells(r1 + 1, j, upTo - (r1 + 1) + 1);
    shiftLoopMarkers(r1, j, upTo - (r1 + 1) + 1);
    shiftCellMarks(r1 + 1, j, upTo - (r1 + 1) + 1);
    for (int i = r1 + 1; i <= upTo; i++) {
      int row = r0 + ((i - (r1 + 1)) % chunk);
      TXshCell cell = getCell(CellPosition(row, j), false, false);
      setCell(i, j, cell);
      if (obj) {
        auto it = srcKeys.find(row);
        if (it != srcKeys.end()) obj->setKeyframeWithoutUndo(i, it->second);
      }
    }
  }
}

//-----------------------------------------------------------------------------

void TXsheet::stepCells(int r0, int c0, int r1, int c1, int type) {
  int nr = r1 - r0 + 1;
  int nc = c1 - c0 + 1;
  if (nr < 1 || nc <= 0) return;
  int size = nr * nc;
  std::unique_ptr<TXshCell[]> cells(new TXshCell[size]);
  if (!cells) return;
  // salvo il contenuto delle celle in cells
  int k = 0;
  for (int r = r0; r <= r1; r++)
    for (int c = c0; c <= c1; c++) {
      const TXshCell &cell = getCell(CellPosition(r, c), false, false);
      cells[k++] = cell;
    }

  int nrows = nr * (type - 1);

  for (int c = c0; c <= c1; ++c) insertCells(r1 + 1, c, nrows);

  bool useImplicitHold = Preferences::instance()->isImplicitHoldEnabled();
  for (int j = c0; j <= c1; j++) {
    int i, k;
    for (i = r0, k = j - c0; k < size; k += nc) {
      for (int i1 = 0; i1 < type; i1++) {
        if (cells[k].isEmpty() || (useImplicitHold && i1 > 0))
          clearCells(i + i1, j);
        else
          setCell(i + i1, j, cells[k]);
      }
      shiftLoopMarkers(i, j, (type - 1));
      shiftCellMarks(i + 1, j, (type - 1));
      i += type;  // dipende dal tipo di step (2 o 3 per ora)
    }
  }
}

//-----------------------------------------------------------------------------

void TXsheet::increaseStepCells(int r0, int c0, int &r1, int c1) {
  int c, size = r1 - r0 + 1;
  QList<int> ends;
  bool useImplicit = Preferences::instance()->isImplicitHoldEnabled();
  for (c = c0; c <= c1; c++) {
    int r = r0, i = 0, rEnd = r1;
    while (r <= rEnd) {
      TXshCell cell = getCell(CellPosition(r, c), true, false);
      if (!cell.isEmpty()) {
        if (useImplicit)
          insertCells(r + 1, c);
        else {
          insertCells(r, c);
          setCell(r, c, cell);
        }
        shiftLoopMarkers(r, c, 1);
        shiftCellMarks(r + 1, c, 1);
        rEnd++;
        r++;
        while (cell == getCell(CellPosition(r, c), true, false) && r <= rEnd)
          r++;
      } else
        r++;
      i++;
    }
    ends.append(rEnd);
  }
  if (ends.isEmpty()) return;
  // controllo se devo cambiare la selezione
  bool allIncreaseIsEqual = true;
  for (c = 0; c < ends.size() - 1 && allIncreaseIsEqual; c++)
    allIncreaseIsEqual       = allIncreaseIsEqual && ends[c] == ends[c + 1];
  if (allIncreaseIsEqual) r1 = ends[0];
}

//-----------------------------------------------------------------------------

void TXsheet::decreaseStepCells(int r0, int c0, int &r1, int c1) {
  int c, size = r1 - r0 + 1;
  QList<int> ends;
  for (c = c0; c <= c1; c++) {
    int r = r0, i = 0, rEnd = r1;
    while (r <= rEnd) {
      TXshCell cell = getCell(CellPosition(r, c), true, false);
      if (!cell.isEmpty()) {
        r++;
        bool removed = false;
        while (cell == getCell(CellPosition(r, c), true, false) && r <= rEnd) {
          if (!removed) {
            removed = true;
            removeCells(r, c);
            shiftMarkers(r, c, -1);
            rEnd--;
          } else
            r++;
        }
      } else
        r++;
      i++;
    }
    ends.append(rEnd);
  }
  if (ends.isEmpty()) return;
  // controllo se devo cambiare la selezione
  bool allDecreaseIsEqual = true;
  for (c = 0; c < ends.size() - 1 && allDecreaseIsEqual; c++)
    allDecreaseIsEqual       = allDecreaseIsEqual && ends[c] == ends[c + 1];
  if (allDecreaseIsEqual) r1 = ends[0];
}

//-----------------------------------------------------------------------------

void TXsheet::eachCells(int r0, int c0, int r1, int c1, int type) {
  int nr = r1 - r0 + 1;
  int nc = c1 - c0 + 1;
  if (nr < type || nc <= 0) return;

  int newRows = nr % type ? nr / type + 1 : nr / type;

  int size = newRows * nc;
  assert(size > 0);
  std::unique_ptr<TXshCell[]> cells(new TXshCell[size]);
  assert(cells);

  int i, j, k;
  for (j = r0, i = 0; i < size;
       j += type)  // in cells copio il contenuto delle celle che mi interessano
  {
    for (k = c0; k <= c1; k++, i++) {
      const TXshCell &cell = getCell(CellPosition(j, k), true, false);
      cells[i] = cell;
    }
  }

  for (int c = c0; c <= c1; ++c) {
    int deletedRows = nr - newRows;
    removeCells(r0 + newRows, c, deletedRows);

    for (int r = r0; r < r0 + newRows; r++) {
      for (int i = 0; i < (type - 1); i++) {
        if (!deletedRows) break;
        shiftMarkers(r + 1, c, -1);
        deletedRows--;
      }
    }
  }

  for (i = r0, k = 0; i < r0 + newRows && k < size; i++)
    for (j = c0; j <= c1; j++) {
      //----110523 iwasawa
      // Eachでできた空きセルに、操作前のセルの中身が残ってしまう不具合を修正
      if (cells[k].isEmpty())
        clearCells(i, j);
      else
        setCell(i, j, cells[k]);
      k++;
    }
}

//-----------------------------------------------------------------------------
/*! force cells order in n-steps. returns the row amount after process
 */
int TXsheet::reframeCells(int r0, int r1, int col, int step, int withBlank) {
  // Row amount in the selection
  int nr = r1 - r0 + 1;

  if (nr < 1) return 0;

  QVector<TXshCell> cells;
  QVector<int> cellSpan;

  cells.clear();

  for (int r = r0; r <= r1; r++) {
    const TXshCell &cell = getCell(CellPosition(r, col), true, false);
    if (cells.size() == 0 || cells.last() != cell) {
      if (cell.isEmpty() && cells.size() &&
          cells.last().getFrameId() == TFrameId::STOP_FRAME)
        continue;
      cells.push_back(cell);
      cellSpan.push_back(1);
    } else
      cellSpan.back()++;
  }

  // if withBlank is greater than -1, remove empty cells from cell order
  if (withBlank >= 0) {
    auto itr  = cells.begin();
    auto itr2 = cellSpan.begin();
    while (itr != cells.end()) {
      if ((*itr).isEmpty() || (*itr).getFrameId().isStopFrame()) {
        itr  = cells.erase(itr);
        itr2 = cellSpan.erase(itr2);
      } else {
        itr++;
        itr2++;
      }
    }

    // Convert implicit cell at end of selected range into a populated cell
    if (withBlank > 0 && isImplicitCell((r1 + 1), col)) {
      const TXshCell &origCell = getCell((r1 + 1), col, true, false);
      setCell((r1 + 1), col, origCell);
    }
  }

  if (cells.empty()) return 0;

  // row amount after n-step
  int nrows = cells.size() * step;

  if (withBlank > 0) {
    nrows += cells.size() * withBlank * step;
  }

  // if needed, insert cells
  if (nr < nrows) {
    insertCells(r1 + 1, col, nrows - nr);
  }
  // if needed, remove cells
  else if (nr > nrows) {
    removeCells(r0 + nrows, col, nr - nrows, true);
  }

  bool useImplicitHold = Preferences::instance()->isImplicitHoldEnabled();
  for (int i = r0, k = 0; i < r0 + nrows; k++) {
    TXshLevelP level = cells[k].m_level;
    if (useImplicitHold && !level) level = getCell(i, col, true, false).m_level;
    for (int i1 = 0; i1 < step; i1++) {
      // Cell is empty, find last level
      if (cells[k].isEmpty() ||
          (useImplicitHold &&
           (i1 > 0 || (k == 0 && i == r0 && getCell(i, col, false, false).isEmpty()))))
        clearCells(i + i1, col);
      else
        setCell(i + i1, col, cells[k]);
    }
    i += step;  // dipende dal tipo di step (2 o 3 per ora)

    if (withBlank > 0) {
      for (int i1 = 0; i1 < withBlank * step; i1++) {
        if (useImplicitHold && i1 == 0)
          setCell(i + i1, col, TXshCell(level, TFrameId::STOP_FRAME));
        else
          clearCells(i + i1, col);
      }
      i += withBlank * step;
    }
  }

  // Shift loop markers based on expansion/contraction of cells
  int n = step + (withBlank > 0 ? (withBlank * step) : 0);
  int r = r0;
  for (int i = 0; i < cellSpan.size(); i++) {
    int d = n - cellSpan[i];
    if (d != 0) shiftMarkers(r + cellSpan[i] - 1, col, d);
    r += n;
  }

  return nrows;  // return row amount after process
}

//-----------------------------------------------------------------------------

void TXsheet::resetStepCells(int r0, int c0, int r1, int c1) {
  int c, size = r1 - r0 + 1;
  for (c = c0; c <= c1; c++) {
    int r = r0, i = 0;
    TXshCell *cells = new TXshCell[size];
    QVector<int> cellSpan;
    while (r <= r1) {
      // mi prendo le celle che mi servono
      cells[i] = getCell(CellPosition(r, c), true, false);
      cellSpan.push_back(1);
      r++;
      while (cells[i] == getCell(CellPosition(r, c), true, false) && r <= r1) {
        r++;
        cellSpan.back()++;
      }
      i++;
    }

    removeCells(r0, c, size, true);
    insertCells(r0, c, i);
    size = i;
    i    = 0;
    r = r0;
    for (i = 0; i < size; i++, r++) setCell(r, c, cells[i]);

    // Shift loop markers based on expansion/contraction of cells
    r = r0;
    for (i = 0; i < cellSpan.size(); i++) {
      int d = 1 - cellSpan[i];
      if (d != 0) {
        shiftLoopMarkers(r, c, d);
        shiftCellMarks(r + 1, c, d);
      }
      r++;
    }
  }
}

//-----------------------------------------------------------------------------
/*! Roll first cells of rect r0,c0,r1,c1. Move cells contained in first row to
 * last row.
 */
void TXsheet::rollupCells(int r0, int c0, int r1, int c1) {
  int nc   = c1 - c0 + 1;
  int size = 1 * nc;
  assert(size > 0);
  std::unique_ptr<TXshCell[]> cells(new TXshCell[size]);
  assert(cells);

  // in cells copio il contenuto delle celle che mi interessano
  int k;
  for (k          = c0; k <= c1; k++)
    cells[k - c0] = getCell(CellPosition(r0, k), false, false);

  // "Keyframes follow exposure": la cella di bordo r0 ruota a r1, ma removeCells
  // la cancellerebbe come keyframe.  La salvo e la riposiziono a r1 dopo; gli
  // interni li slittano già insert/removeCells.  rolldownCells è l'inverso esatto
  // → RollupUndo (undo=rolldown) resta valido senza codice extra.
  bool followExp = Preferences::instance()->isKeyframesFollowExposureEnabled();
  std::vector<std::pair<bool, TStageObject::Keyframe>> boundaryKeys(nc);
  if (followExp) {
    for (k = c0; k <= c1; k++) {
      TStageObject *obj = getStageObject(getColumnObjectId(k));
      if (obj && obj->isKeyframe(r0))
        boundaryKeys[k - c0] = {true, obj->getKeyframe(r0)};
    }
  }

  for (k = c0; k <= c1; k++) removeCells(r0, k, 1, true);

  for (k = c0; k <= c1; k++) {
    insertCells(r1, k, 1);
    setCell(r1, k, cells[k - c0]);  // setto le celle
  }

  if (followExp) {
    for (k = c0; k <= c1; k++)
      if (boundaryKeys[k - c0].first) {
        TStageObject *obj = getStageObject(getColumnObjectId(k));
        if (obj) obj->setKeyframeWithoutUndo(r1, boundaryKeys[k - c0].second);
      }
  }
}

//-----------------------------------------------------------------------------
/*! Roll last cells of rect r0,c0,r1,c1. Move cells contained in last row to
 * first row.
 */
void TXsheet::rolldownCells(int r0, int c0, int r1, int c1) {
  int nc   = c1 - c0 + 1;
  int size = 1 * nc;
  assert(size > 0);
  std::unique_ptr<TXshCell[]> cells(new TXshCell[size]);
  assert(cells);

  // in cells copio il contenuto delle celle che mi interessano
  int k;
  for (k          = c0; k <= c1; k++)
    cells[k - c0] = getCell(CellPosition(r1, k), false, false);

  // "Keyframes follow exposure": la cella di bordo r1 ruota a r0 — speculare a
  // rollupCells (vedi nota lì).
  bool followExp = Preferences::instance()->isKeyframesFollowExposureEnabled();
  std::vector<std::pair<bool, TStageObject::Keyframe>> boundaryKeys(nc);
  if (followExp) {
    for (k = c0; k <= c1; k++) {
      TStageObject *obj = getStageObject(getColumnObjectId(k));
      if (obj && obj->isKeyframe(r1))
        boundaryKeys[k - c0] = {true, obj->getKeyframe(r1)};
    }
  }

  for (k = c0; k <= c1; k++) removeCells(r1, k, 1, true);

  for (k = c0; k <= c1; k++) {
    insertCells(r0, k, 1);
    setCell(r0, k, cells[k - c0]);  // setto le celle
  }

  if (followExp) {
    for (k = c0; k <= c1; k++)
      if (boundaryKeys[k - c0].first) {
        TStageObject *obj = getStageObject(getColumnObjectId(k));
        if (obj) obj->setKeyframeWithoutUndo(r0, boundaryKeys[k - c0].second);
      }
  }
}

//-----------------------------------------------------------------------------
/*! Stretch cells contained in rect r0,c0,r1,c1, from r1-r0+1 to nr.
                If nr>r1-r0+1 add cells, otherwise remove cells. */
void TXsheet::timeStretch(int r0, int c0, int r1, int c1, int nr) {
  int oldNr = r1 - r0 + 1;
  if (nr == oldNr) return;
  bool useImplicitHold = Preferences::instance()->isImplicitHoldEnabled();
  if (nr > oldNr) /* ingrandisce */
  {
    int c;
    for (c = c0; c <= c1; c++) {
      int dn = nr - oldNr;
      assert(oldNr > 0);
      std::unique_ptr<TXshCell[]> cells(new TXshCell[oldNr]);
      assert(cells);
      getCells(r0, c, oldNr, cells.get(), true);
      insertCells(r0 + 1, c, dn);
      int i;

      if (useImplicitHold) {
        // Set to explicit
        for (i = 0; i < oldNr; i++) {
          setCell(i + r0, c, cells[i]);
        }
      }

      for (i = 0; i < nr; i++) {
        int j = i * double(oldNr) / double(nr);
        if (j < i) {
          int prevj = (i - 1) * double(oldNr) / double(nr);
          setCell(i + r0, c, cells[j]);
          if (j == prevj) shiftMarkers(i + r0 - 1, c, 1);
        }
      }

      if (useImplicitHold) {
        // Reset implicit cells
        for (i = 1; i < nr; i++) {
          if (getCell(i + r0, c, true) == getCell(i - 1 + r0, c, true))
            setCell(i + r0, c, TXshCell());
        }
      }
    }
  } else /* rimpicciolisce */
  {
    int c;
    for (c = c0; c <= c1; c++) {
      int dn = oldNr - nr;
      std::unique_ptr<TXshCell[]> cells(new TXshCell[oldNr + 1]);
      assert(cells);
      getCells(r0, c, oldNr + 1, cells.get(), true);
      int i;

      if (useImplicitHold) {
        // Set to explicit
        for (i = 0; i < (oldNr + 1); i++) {
          setCell(i + r0, c, cells[i]);
        }
      }

      for (i = 0; i < nr; i++) {
        int j = i * double(oldNr) / double(nr);
        if (j > i) setCell(i + r0, c, cells[j]);
      }

      if (useImplicitHold) {
        // Reset implicit cells
        for (i = 1; i < nr; i++) {
          if (getCell(i + r0, c, true) == getCell(i - 1 + r0, c, true))
            setCell(i + r0, c, TXshCell());
        }
      }

      removeCells(r1 - dn + 1, c, dn);

      // Shift loops based on how cells were removed
      int r = r0;
      for (i = 0; i < oldNr; i++) {
        if (cells[i] == getCell(r, c, true)) {
          r++;
          continue;
        }
        shiftMarkers(r, c, -1);
      }
      shiftMarkers(r, c, -1);
    }
  }
}

//-----------------------------------------------------------------------------

int TXsheet::exposeLevel(int row, int col, TXshLevel *xl, bool overwrite) {
  if (!xl) return 0;
  std::vector<TFrameId> fids;
  xl->getFids(fids);
  int frameCount = 1;
  if (fids.empty()) {
    setCell(row, col, TXshCell(xl, TFrameId(1)));
    updateFrameCount();
    return frameCount;
  }
  exposeLevel(row, col, xl, fids, overwrite);
  return (int)fids.size();
}

//-----------------------------------------------------------------------------
// customized version for load level popup
int TXsheet::exposeLevel(int row, int col, TXshLevel *xl,
                         std::vector<TFrameId> &fIds_, TFrameId xFrom,
                         TFrameId xTo, int step, int inc, int frameCount,
                         bool doesFileActuallyExist) {
  if (!xl) return 0;
  std::vector<TFrameId> fids;

  if (doesFileActuallyExist)
    xl->getFids(fids);
  else {
    for (int i = 0; i < (int)fIds_.size(); i++) {
      fids.push_back(fIds_[i]);
    }
  }

  // multiple exposing
  if (frameCount < 0 || xFrom < 0 || xTo < 0 || step < 0 || inc < 0) {
    insertCells(row, col, xl->getFrameCount());

    frameCount = 1;
    if (fids.empty())
      setCell(row, col, TXshCell(xl, TFrameId(1)));
    else {
      frameCount = (int)fids.size();
      insertCells(row, col, frameCount);
      std::vector<TFrameId>::iterator it;
      for (it = fids.begin(); it != fids.end(); ++it)
        setCell(row++, col, TXshCell(xl, *it));
    }
    updateFrameCount();
    return frameCount;
  }

  // single exposing

  insertCells(row, col, frameCount);

  if (fids.empty()) {
    setCell(row, col, TXshCell(xl, TFrameId(1)));
  } else {
    if (inc == 0)  // inc = Auto
    {
      std::vector<TFrameId>::iterator it;
      it = fids.begin();
      while (*it < xFrom) it++;

      if (step == 0)  // Step = Auto
      {
        std::vector<TFrameId>::iterator next_it;
        next_it = it;
        next_it++;

        for (int f = 0; f < frameCount; f++) {
          setCell(row++, col, TXshCell(xl, *it));
          if (next_it != fids.end()) {
            it++;
            next_it++;
          }
        }
      }

      else  // Step != Auto
      {
        int loopCount = frameCount / step;
        for (int loop = 0; loop < loopCount; loop++) {
          for (int s = 0; s < step; s++) {
            setCell(row++, col, TXshCell(xl, *it));
          }
          it++;
        }
      }

    } else  // inc != Auto
    {
      int loopCount;
      if (step == 0)  // Step = Auto
        step = inc;

      loopCount = frameCount / step;

      for (int loop = 0; loop < loopCount; loop++) {
        TFrameId id(xFrom.getNumber() + loop * inc, xFrom.getLetter());
        for (int s = 0; s < step; s++) {
          setCell(row++, col, TXshCell(xl, id));
        }
      }
    }
  }
  updateFrameCount();
  return frameCount;
}

//-----------------------------------------------------------------------------

void TXsheet::exposeLevel(int row, int col, TXshLevel *xl,
                          std::vector<TFrameId> fids, bool overwrite) {
  int frameCount = (int)fids.size();
  if (!overwrite) insertCells(row, col, frameCount);
  std::vector<TFrameId>::iterator it;
  for (it = fids.begin(); it != fids.end(); ++it)
    setCell(row++, col, TXshCell(xl, *it));
  updateFrameCount();
}

//-----------------------------------------------------------------------------

void TXsheet::updateFrameCount() {
  m_imp->m_frameCount = 0;
  for (int i = 0; i < m_imp->m_columnSet.getColumnCount(); ++i) {
    TXshColumnP cc = m_imp->m_columnSet.getColumn(i);
    if (cc && !cc->isEmpty()) {
      int maxFrame  = cc->getMaxFrame();
      TXshCell cell = getCell(maxFrame, i);
      if (cell.getFrameId().isStopFrame()) maxFrame--;
      m_imp->m_frameCount = std::max(m_imp->m_frameCount, maxFrame + 1);
    }
  }
}

//-----------------------------------------------------------------------------

void TXsheet::loadData(TIStream &is) {
  clearAll();
  TStageObjectId cameraId   = TStageObjectId::CameraId(0);
  TStageObject *firstCamera = getStageObject(cameraId);
  m_imp->m_pegTree->removeStageObject(cameraId);

  int col = 0;
  string tagName;
  bool readFlashFrameLabels    = false;
  qint64 flashFrameLabelsBytes = 0;
  while (is.openChild(tagName)) {
    if (tagName == "columns") {
      while (!is.eos()) {
        TPersist *p = 0;
        is >> p;
        TXshColumn *column = dynamic_cast<TXshColumn *>(p);
        if (!column) throw TException("expected xsheet column");
        m_imp->m_columnSet.insertColumn(col++, column);
        column->setXsheet(this);
        addDrawingNumberObserver(column); 
        if (TXshZeraryFxColumn *zc =
                dynamic_cast<TXshZeraryFxColumn *>(column)) {
          TFx *fx         = zc->getZeraryColumnFx()->getZeraryFx();
          int fxTypeCount = m_imp->m_fxDag->getFxTypeCount(fx);
          int maxFxTypeId = std::max(fxTypeCount, fx->getAttributes()->getId());
          m_imp->m_fxDag->updateFxTypeTable(fx, maxFxTypeId);
          m_imp->m_fxDag->updateFxIdTable(fx);
          for (int j = 0; j < fx->getParams()->getParamCount(); j++) {
            TParam *param = fx->getParams()->getParam(j);
            if (TDoubleParam *dp = dynamic_cast<TDoubleParam *>(param))
              getStageObjectTree()->setGrammar(dp);
            else if (dynamic_cast<TPointParam *>(param) ||
                     dynamic_cast<TRangeParam *>(param) ||
                     dynamic_cast<TPixelParam *>(param)) {
              TParamSet *paramSet = dynamic_cast<TParamSet *>(param);
              assert(paramSet);
              int f;
              for (f = 0; f < paramSet->getParamCount(); f++) {
                TDoubleParam *dp = dynamic_cast<TDoubleParam *>(
                    paramSet->getParam(f).getPointer());
                if (!dp) continue;
                getStageObjectTree()->setGrammar(dp);
              }
            }
          }
        }
        if (column->getFolderColumn() &&
            m_imp->m_folderIdCount < column->getFolderColumn()->getFolderColumnFolderId())
          m_imp->m_folderIdCount =
              column->getFolderColumn()->getFolderColumnFolderId();
      }
    } else if (tagName == "cameraColumn") {
      while (is.openChild(tagName)) {
        if (!m_cameraColumn->getCellColumn()->loadCellMarks(tagName, is))
          throw TException("Camera Column, unknown tag: " + tagName);
        is.closeChild();
      }
    } else if (tagName == "pegbars") {
      TPersist *p = m_imp->m_pegTree;
      m_imp->m_pegTree->loadData(is, this);
    } else if (tagName == "fxnodes") {
      m_imp->m_fxDag->loadData(is);
      std::vector<TFx *> fxs;
      m_imp->m_fxDag->getFxs(fxs);
      for (int i = 0; i < (int)fxs.size(); i++) {
        TFx *fx = fxs[i];
        for (int j = 0; j < fx->getParams()->getParamCount(); j++) {
          TParam *param = fx->getParams()->getParam(j);
          if (TDoubleParam *dp = dynamic_cast<TDoubleParam *>(param))
            getStageObjectTree()->setGrammar(dp);
          else if (dynamic_cast<TPointParam *>(param) ||
                   dynamic_cast<TRangeParam *>(param) ||
                   dynamic_cast<TPixelParam *>(param)) {
            TParamSet *paramSet = dynamic_cast<TParamSet *>(param);
            assert(paramSet);
            int f;
            for (f = 0; f < paramSet->getParamCount(); f++) {
              TDoubleParam *dp = dynamic_cast<TDoubleParam *>(
                  paramSet->getParam(f).getPointer());
              if (!dp) continue;
              getStageObjectTree()->setGrammar(dp);
            }
          }
        }
      }

      if (is.matchEndTag()) continue;

      // was ist dass?
      TFxSet fxSet;
      fxSet.loadData(is);
    } else if (tagName == "columnFan") {
      m_imp->m_columnFans[0].loadData(is);
      m_imp->copyFoldedState();
    } else if (tagName == "columnFanVisibility") {
      m_imp->m_columnFans[0].loadVisibilityData(is);
      m_imp->copyFoldedState();
    } else if (tagName == "noteSet") {
      m_notes->loadData(is);
    } else if (tagName == "navigationTags") {
      m_navigationTags->loadData(is);
    } else if (tagName == "inOutMarkers") {
      is >> m_markerIn >> m_markerOut;
    } else if (tagName == "flashFrameLabels") {
      const std::string version = is.getTagAttribute("version");
      if (readFlashFrameLabels || (version != "1" && version != "2"))
        throw TException("Unsupported or repeated Flash frame labels.");
      readFlashFrameLabels = true;
      while (is.openChild(tagName)) {
        if (tagName != "label")
          throw TException("Unknown Flash frame label metadata tag.");
        std::string encoded;
        is >> encoded;
        flashFrameLabelsBytes += encoded.size();
        if (flashFrameLabelsBytes > maxFlashFrameLabelsBytes)
          throw TException("Flash frame label metadata budget exceeded.");
        addFlashFrameLabel(decodeFlashFrameLabel(
            QByteArray::fromStdString(encoded), version == "2"));
        is.closeChild();
      }
    } else {
      throw TException("xsheet, unknown tag: " + tagName);
    }
    is.closeChild();
  }
  updateFrameCount();

  // Restore peg column widths — not stored in file, must be reapplied on load
  {
    ColumnFan &vtFan = m_imp->m_columnFans[0];
    int n = getColumnCount();
    for (int c = 0; c < n; c++) {
      TXshColumn *col = getColumn(c);
      if (col && col->getPegbarColumn())
        vtFan.setColumnWidth(c, vtFan.getCameraColumnDim());
    }
  }
}

//-----------------------------------------------------------------------------

void TXsheet::saveData(TOStream &os) {
  os.openChild("columns");
  for (int c = 0; c < m_imp->m_columnSet.getColumnCount(); ++c) {
    TXshColumnP column = m_imp->m_columnSet.getColumn(c);
    if (column && c < getFirstFreeColumnIndex()) os << column.getPointer();
  }
  os.closeChild();

  // save cell marks in the camera column
  if (!m_cameraColumn->getCellColumn()->getCellMarks().isEmpty()) {
    os.openChild("cameraColumn");
    m_cameraColumn->getCellColumn()->saveCellMarks(os);
    os.closeChild();
  }

  os.openChild("pegbars");
  m_imp->m_pegTree->saveData(os, getFirstFreeColumnIndex(), this);
  // os << *(m_imp->m_pegTree);
  os.closeChild();

  FxDag *fxDag = getFxDag();
  os.openChild("fxnodes");
  fxDag->saveData(os, getFirstFreeColumnIndex());
  os.closeChild();

  // does not matter which Orientation to take, as all fans share folded data
  ColumnFan *columnFan = getColumnFan(Orientations::topToBottom());
  if (!columnFan->isEmpty()) {
    os.openChild("columnFan");
    columnFan->saveData(os);
    os.closeChild();

    columnFan->saveVisibilityData(os);
  }

  TXshNoteSet *notes = getNotes();
  if (notes->getCount() > 0) {
    os.openChild("noteSet");
    notes->saveData(os);
    os.closeChild();
  }

  NavigationTags *navigationTags = getNavigationTags();
  if (navigationTags->getCount() > 0) {
    os.openChild("navigationTags");
    navigationTags->saveData(os);
    os.closeChild();
  }

  // Per-xsheet In/Out play-range markers (only when a range is actually set)
  if (m_markerOut >= 0) os.child("inOutMarkers") << m_markerIn << m_markerOut;
  if (!m_flashFrameLabels.empty()) {
    os.openChild("flashFrameLabels", {{"version", "2"}});
    qint64 encodedBytes = 0;
    for (const auto &label : m_flashFrameLabels) {
      const QByteArray encoded = encodedFlashFrameLabel(label);
      encodedBytes += encoded.size();
      if (encodedBytes > maxFlashFrameLabelsBytes)
        throw TException("Flash frame label metadata budget exceeded.");
      os.openChild("label");
      os << encoded.toStdString();
      os.closeChild();
    }
    os.closeChild();
  }
}

//-----------------------------------------------------------------------------

PERSIST_IDENTIFIER(TXsheet, "xsheet")

//-----------------------------------------------------------------------------

void TXsheet::insertColumn(int col, TXshColumn::ColumnType type) {
  insertColumn(col, TXshColumn::createEmpty(type));
}

//-----------------------------------------------------------------------------

void TXsheet ::addDrawingNumberObserversAll() {
  for (int c = 0; c < getColumnCount(); c++) {
    TXshColumn *column = getColumn(c);
    if (!column) continue;
    addDrawingNumberObserver(column);
  }
}

//-----------------------------------------------------------------------------

void TXsheet::addDrawingNumberObserver(TXshColumn *column) {
  if (!column) return;
  TStageObject *pegbar = getStageObjectTree()->getStageObject(
      TStageObjectId::ColumnId(column->getIndex()));

  pegbar->setDrawingNumberCallback(
      std::bind(&TXsheet::updateNonZeroDrawingNumberCellsParam, this, column,
                std::placeholders::_1));
}

//-----------------------------------------------------------------------------

void TXsheet ::removeDrawingNumberObserversAll() {
  for (int c = 0; c < getColumnCount(); c++) {
    TXshColumn *column = getColumn(c);
    if (!column) continue;
    removeDrawingNumberObserver(column);
  }
}

//-----------------------------------------------------------------------------

void TXsheet::removeDrawingNumberObserver(TXshColumn *column) {
  if (!column) return;

  TStageObject *pegbar = getStageObjectTree()->getStageObject(
      TStageObjectId::ColumnId(column->getIndex()));

  pegbar->setDrawingNumberCallback(nullptr);
}

//-----------------------------------------------------------------------------

void TXsheet::pruneRemovedColumnFlashLabels() {
  // Only the deletion undo keeps a removed column alive. Once it is gone,
  // this list is the last owner and its labels can never be re-anchored.
  m_removedColumnFlashLabels.erase(
      std::remove_if(m_removedColumnFlashLabels.begin(),
                     m_removedColumnFlashLabels.end(),
                     [](const std::pair<TXshColumnP, std::vector<QString>> &e) {
                       return !e.first || e.first->getRefCount() <= 1;
                     }),
      m_removedColumnFlashLabels.end());
}

void TXsheet::insertColumn(int col, TXshColumn *column) {
  if (col < 0) col = 0;
  pruneRemovedColumnFlashLabels();
  // Re-inserting a column object removed earlier (column deletion undo)
  // re-anchors the frame labels that removeColumn orphaned.
  QSet<QString> reanchored;
  auto stashed = m_removedColumnFlashLabels.end();
  for (auto it = m_removedColumnFlashLabels.begin();
       it != m_removedColumnFlashLabels.end(); ++it)
    if (it->first.getPointer() == column) {
      stashed = it;
      for (const auto &id : it->second) reanchored.insert(id);
      break;
    }
  std::vector<FlashFrameLabelData> remapped = m_flashFrameLabels;
  qint64 remappedBytes                      = 0;
  for (auto &label : remapped) {
    if (label.nativeColumn >= col)
      ++label.nativeColumn;
    else if (label.nativeColumn == -1 &&
             reanchored.contains(label.nativeLabelId))
      label.nativeColumn = col;
    remappedBytes += encodedFlashFrameLabel(label).size();
    if (remappedBytes > maxFlashFrameLabelsBytes)
      throw TException("Flash frame label metadata budget exceeded.");
  }
  column->setXsheet(this);
  if (col > 0) {
    TXshColumn *prevColumn = getColumn(col - 1);
    if (prevColumn) column->setFolderIdStack(prevColumn->getFolderIdStack());
  }
  m_imp->m_columnSet.insertColumn(col, column);
  m_imp->m_pegTree->insertColumn(col);
  addDrawingNumberObserver(column); 
  
  if (column->getPaletteColumn() ==
      0)  // palette column are not connected to the xsheet fx node
  {
    TFx *fx = column->getFx();
    if (fx) getFxDag()->addToXsheet(fx);
  }

  for (ColumnFan &columnFan : m_imp->m_columnFans) {
    columnFan.shiftFoldedStates(col, 1);
  }
  // Peg columns are rendered as narrow as the camera column in vertical timeline
  if (column->getPegbarColumn())
    m_imp->m_columnFans[0].setColumnWidth(col, m_imp->m_columnFans[0].getCameraColumnDim());

  m_flashFrameLabels.swap(remapped);
  m_flashFrameLabelBytes = remappedBytes;
  if (stashed != m_removedColumnFlashLabels.end())
    m_removedColumnFlashLabels.erase(stashed);

  notify(TXsheetColumnChange(TXsheetColumnChange::Insert, col));
}

//-----------------------------------------------------------------------------

void TXsheet::removeColumn(int col) {
  pruneRemovedColumnFlashLabels();
  std::vector<FlashFrameLabelData> remapped = m_flashFrameLabels;
  std::vector<QString> orphaned;
  qint64 remappedBytes = 0;
  for (auto &label : remapped) {
    if (label.nativeColumn == col) {
      label.nativeColumn = -1;
      orphaned.push_back(label.nativeLabelId);
    } else if (label.nativeColumn > col)
      --label.nativeColumn;
    remappedBytes += encodedFlashFrameLabel(label).size();
    if (remappedBytes > maxFlashFrameLabelsBytes)
      throw TException("Flash frame label metadata budget exceeded.");
  }
  TXshColumn *column = getColumn(col);
  // Keep the label anchors with the removed column object so that undo,
  // which re-inserts this same object, restores them.
  if (column && col >= 0 && !orphaned.empty())
    m_removedColumnFlashLabels.emplace_back(TXshColumnP(column),
                                            std::move(orphaned));
  if (column) {
    TFx *fx = column->getFx();
    if (fx) {
      getFxDag()->removeFromXsheet(fx);

      // disconnetto dal columnFx tutti gli effetti connessi in uscita
      TFxPort *outPort = 0;
      while ((outPort = fx->getOutputConnection(0))) outPort->setFx(0);
    }
  }
  m_imp->m_columnSet.removeColumn(col);
  m_imp->m_pegTree->removeColumn(col);

  for (ColumnFan &columnFan : m_imp->m_columnFans) {
    columnFan.shiftFoldedStates(col + 1, -1);
  }

  m_flashFrameLabels.swap(remapped);
  m_flashFrameLabelBytes = remappedBytes;

  notify(TXsheetColumnChange(TXsheetColumnChange::Remove, col));
}

//-----------------------------------------------------------------------------

void TXsheet::moveColumn(int srcIndex, int dstIndex) {
  if (srcIndex == dstIndex) return;
  assert(srcIndex >= 0);
  assert(dstIndex >= 0);
  int col = std::max(srcIndex, dstIndex);
  if (col >= m_imp->m_columnSet.getColumnCount()) {
    int n = m_imp->m_columnSet.getColumnCount();
    touchColumn(col, TXshColumn::eLevelType);
    while (n <= col) {
      TXshColumn *column = getColumn(n);
      assert(column);
      column->setXsheet(this);
      n++;
    }
  }
  assert(m_imp->m_columnSet.getColumnCount() > srcIndex);
  assert(m_imp->m_columnSet.getColumnCount() > dstIndex);

  std::vector<FlashFrameLabelData> remapped = m_flashFrameLabels;
  qint64 remappedBytes                      = 0;
  for (auto &label : remapped) {
    if (label.nativeColumn == srcIndex)
      label.nativeColumn = dstIndex;
    else if (srcIndex < dstIndex && label.nativeColumn > srcIndex &&
             label.nativeColumn <= dstIndex)
      --label.nativeColumn;
    else if (srcIndex > dstIndex && label.nativeColumn >= dstIndex &&
             label.nativeColumn < srcIndex)
      ++label.nativeColumn;
    remappedBytes += encodedFlashFrameLabel(label).size();
    if (remappedBytes > maxFlashFrameLabelsBytes)
      throw TException("Flash frame label metadata budget exceeded.");
  }

  if (srcIndex < dstIndex) {
    int c0 = srcIndex;
    int c1 = dstIndex;
    assert(c0 < c1);
    m_imp->m_columnSet.rollLeft(c0, c1 - c0 + 1);
    for (ColumnFan &columnFan : m_imp->m_columnFans)
      columnFan.rollLeftFoldedState(c0, c1 - c0 + 1);
    for (int c = c0; c < c1; ++c) m_imp->m_pegTree->swapColumns(c, c + 1);
  } else {
    int c0 = dstIndex;
    int c1 = srcIndex;
    assert(c0 < c1);
    m_imp->m_columnSet.rollRight(c0, c1 - c0 + 1);
    for (ColumnFan &columnFan : m_imp->m_columnFans)
      columnFan.rollRightFoldedState(c0, c1 - c0 + 1);
    for (int c = c1 - 1; c >= c0; --c) m_imp->m_pegTree->swapColumns(c, c + 1);
  }

  m_flashFrameLabels.swap(remapped);
  m_flashFrameLabelBytes = remappedBytes;

  notify(TXsheetColumnChange(TXsheetColumnChange::Move, srcIndex, dstIndex));
}

//-----------------------------------------------------------------------------

TXshColumn *TXsheet::getColumn(int col) const {
  if (col < 0) return m_cameraColumn;
  return m_imp->m_columnSet.getColumn(col).getPointer();
}

//-----------------------------------------------------------------------------

TStageObjectId TXsheet::getColumnObjectId(int col) const {
  if (col < 0) return TStageObjectId::ColumnId(m_cameraColumnIndex);

  TXshColumn *column = getColumn(col);

  if (column && column->getPegbarColumn())
    return column->getPegbarColumn()->getPegbarObjectId();

  return TStageObjectId::ColumnId(col);
}

//-----------------------------------------------------------------------------

int TXsheet::getColumnCount() const {
  return m_imp->m_columnSet.getColumnCount();
}

//-----------------------------------------------------------------------------

int TXsheet::getFirstFreeColumnIndex() const {
  int i = getColumnCount();
  while (i > 0 && isColumnEmpty(i - 1)) {
    // A label-only Flash layer is an editable native column even though it
    // has no drawing cells. Include it in scene serialization and keep its
    // Xsheet layer available after reopen.
    const bool labeled =
        std::any_of(m_flashFrameLabels.begin(), m_flashFrameLabels.end(),
                    [i](const FlashFrameLabelData &label) {
                      return !label.detached && label.nativeColumn == i - 1;
                    });
    if (labeled) break;
    --i;
  }
  return i;
}

//-----------------------------------------------------------------------------

TXshColumn *TXsheet::touchColumn(int index, TXshColumn::ColumnType type) {
  if (index < 0) return 0;

  TXshColumn *column = m_imp->m_columnSet.getColumn(index).getPointer();
  if (!column) {
    column = m_imp->m_columnSet.touchColumn(index, type).getPointer();
    if (!column) return 0;
    addDrawingNumberObserver(column);
  }

  // NOTE (Daniele): The following && should be a bug... but I fear I'd break
  // something changing it.
  // Observe that the implied behavior is that of REPLACING AN EXISTING
  // LEGITIMATE COLUMN!
  // Please, Inquire further if you're not upon release!

  if (column->isEmpty() && column->getColumnType() != type) {
    removeColumn(index);
    insertColumn(index, type);
    column = getColumn(index);
  }

  return column;
}

//=============================================================================
namespace {  // Utility function
//-----------------------------------------------------------------------------

void searchAudioColumn(TXsheet *xsh, std::vector<TXshSoundColumn *> &sounds,
                       bool isPreview = true, int col = -1) {
  int i       = 0;
  int columns = xsh->getColumnCount();

  for (; i < columns; ++i) {
    if (col > -1 && col != i) continue;
    TXshColumn *column = xsh->getColumn(i);
    if (column) {
      TXshSoundColumn *soundCol = column->getSoundColumn();
      if (soundCol && !soundCol->isEmpty() &&
          ((isPreview && soundCol->isCamstandVisible()) ||
           (!isPreview && soundCol->isPreviewVisible()))) {
        sounds.push_back(soundCol);
        continue;
      }
    }
  }
}
//-----------------------------------------------------------------------------
}  // namespace
//-----------------------------------------------------------------------------

TSoundTrack *TXsheet::makeSound(SoundProperties *properties, int col) {
  std::vector<TXshSoundColumn *> sounds;
  searchAudioColumn(this, sounds, properties->m_isPreview, col);
  if (!m_imp->m_mixedSound || *properties != *m_soundProperties) {
    if (!sounds.empty() && properties->m_fromFrame <= properties->m_toFrame)
      m_imp->m_mixedSound = sounds[0]->mixingTogether(
          sounds, properties->m_fromFrame, properties->m_toFrame,
          properties->m_frameRate);
    else
      m_imp->m_mixedSound = 0;
    delete m_soundProperties;
    m_soundProperties = properties;
  } else
    delete properties;
  return m_imp->m_mixedSound.getPointer();
}

//-----------------------------------------------------------------------------

// Frame up to which native scrub audio has been played — lets consecutive
// scrub events sweep the range gaplessly instead of restarting each frame.
static int s_scrubAudioFrame = -1;

void TXsheet::scrub(int frame, bool isPreview) {
  if (TXsheet::isAudioSuppressed()) return;  // Ztoryc: an export is walking the shots
  // Native per-frame scrub audio.  Plays THIS xsheet's own soundtrack.
  // Yield only when the ZtoryAnimaticController owns the audio: that is when
  // the Main Audio toggle is ON *and* we are inside a sub-scene — there the
  // controller streams the MAIN soundtrack instead, and playing here too
  // would double the audio.  In every other case (toggle OFF, or at main
  // level) the native scrub must play, otherwise the sub-scene's own audio
  // (toggle OFF) goes silent while scrubbing.
  if (TXsheet::isMainAudioEnabled() && getScene() &&
      getScene()->getChildStack()->getAncestorCount() > 0)
    return;
  // Gapless scrub: never interrupt a segment that is still playing —
  // interrupting drops the middle of the audio, so slow scrubbing
  // "esatto articolo tre" came out "esatto art--olo tre".  Let the current
  // segment finish; the next idle event sweeps from where the audio ended up
  // to the new frame, so the whole scrubbed range is heard.
  if (m_player && m_player->isPlaying()) return;
  try {
    double fps =
        getScene()->getProperties()->getOutputProperties()->getFrameRate();

    TXsheet::SoundProperties *prop = new TXsheet::SoundProperties();
    prop->m_isPreview              = isPreview;

    TSoundTrack *st = makeSound(prop);  // Absorbs prop's ownership
    if (!st) return;

    double samplePerFrame = st->getSampleRate() / fps;
    // ~150 ms minimum window — one frame (~41 ms) is too short to be audible.
    double scrubLen = std::max(samplePerFrame, st->getSampleRate() * 0.15);
    const int kMaxScrubGap = 48;  // frames; bigger jump → resync, don't sweep

    int from = s_scrubAudioFrame;
    if (from < 0 || frame < from || frame - from > kMaxScrubGap)
      from = frame;  // first scrub / backward / big jump → resync
    double s0 = from * samplePerFrame;
    double s1 = std::max((double)frame * samplePerFrame, s0 + scrubLen);
    double total = (double)st->getSampleCount();
    if (s0 >= total) return;
    if (s1 > total) s1 = total;
    play(st, s0, s1, false);
    s_scrubAudioFrame = (int)(s1 / samplePerFrame);  // audio content end
  } catch (TSoundDeviceException &e) {
    if (e.getType() == TSoundDeviceException::NoDevice) {
      std::cout << ::to_string(e.getMessage()) << std::endl;
    } else {
      throw TSoundDeviceException(e.getType(), e.getMessage());
    }
  } catch (...) {
  }
}

//-----------------------------------------------------------------------------

void TXsheet::stopScrub() {
  if (m_player) m_player->stop();
}

void TXsheet::setMasterVolume(double v) {
#ifndef _WIN32
  // TSoundOutputDevice exposes setVolume only on non-Windows backends
  // (see tsound.h — Windows audio path has no per-device volume API).
  if (m_player) m_player->setVolume(v);
#else
  (void)v;
#endif
}

//-----------------------------------------------------------------------------

// Default false to match mainAudioToggle.m_status initial value (also false).
// When MainAudioToggleAction env var is 1, createToggle()->action->trigger()
// runs ToggleCommandHandler::execute() which calls setMainAudioEnabled(true)
// and brings this in sync; when the env var is 0 no trigger fires, so this
// must default to false to match the (off) toggle state.
static bool s_mainAudioEnabled = false;

void TXsheet::setMainAudioEnabled(bool on) { s_mainAudioEnabled = on; }

static bool s_audioSuppressed = false;
void TXsheet::setAudioSuppressed(bool on) { s_audioSuppressed = on; }
bool TXsheet::isAudioSuppressed() { return s_audioSuppressed; }
bool TXsheet::isMainAudioEnabled() { return s_mainAudioEnabled; }

//-----------------------------------------------------------------------------

qint64 TXsheet::getAudioPlayedUSecs() const {
  return m_player ? m_player->processedUsecs() : 0;
}

//-----------------------------------------------------------------------------

void TXsheet::play(TSoundTrackP soundtrack, int s0, int s1, bool loop,
                   bool scrubbing) {
  if (!TSoundOutputDevice::installed()) return;

  if (!m_player) m_player = new TSoundOutputDevice();

  if (m_player) {
    try {
      m_player->play(soundtrack, s0, s1, loop, scrubbing);
    } catch (TSoundDeviceException &) {
    } catch (...) {
    }
  }
}

//-----------------------------------------------------------------------------

void TXsheet::playScrubChunk(TSoundTrackP soundtrack, int s0, int s1) {
#ifdef _WIN32
  // The Windows backend QUEUES every play(), the others replace what is
  // sounding: a drag piled up chunks that kept playing after the mouse stopped.
  // Skip instead of stop(): emptying the queue frees buffers its notify thread
  // may still be about to read.
  if (m_player && m_player->isPlaying()) return;
#endif
  play(soundtrack, s0, s1, false);
}

//-----------------------------------------------------------------------------

FxDag *TXsheet::getFxDag() const { return m_imp->m_fxDag; }

//-----------------------------------------------------------------------------

ColumnFan *TXsheet::getColumnFan(const Orientation *o) const {
  int index = o->dimension(PredefinedDimension::INDEX);
  return &m_imp->m_columnFans[index];
}

//-----------------------------------------------------------------------------

ToonzScene *TXsheet::getScene() const { return m_imp->m_scene; }

//-----------------------------------------------------------------------------

void TXsheet::setScene(ToonzScene *scene) { m_imp->m_scene = scene; }

//-----------------------------------------------------------------------------

bool TXsheet::checkCircularReferences(const TXshCell &cellCandidate) {
  if (cellCandidate.isEmpty() || !cellCandidate.m_level->getChildLevel())
    return false;
  TXsheet *childCandidate = cellCandidate.m_level->getChildLevel()->getXsheet();
  return checkCircularReferences(childCandidate);
}

//-----------------------------------------------------------------------------

bool TXsheet::checkCircularReferences(TXshColumn *columnCandidate) {
  if (!columnCandidate || !columnCandidate->getLevelColumn()) return false;
  TXshLevelColumn *lc = columnCandidate->getLevelColumn();
  int r0 = 0, r1 = -1;
  if (lc->getRange(r0, r1) <= 0) return false;
  int r;
  TXshCell oldCell;
  for (r = r0; r <= r1; r++) {
    TXshCell cell = lc->getCell(r);
    // to speed up:
    if (cell.m_level.getPointer() == oldCell.m_level.getPointer()) continue;
    if (checkCircularReferences(cell)) return true;
    oldCell = cell;
  }
  return false;
}

//-----------------------------------------------------------------------------

void TXsheet::invalidateSound() { m_imp->m_mixedSound = TSoundTrackP(); }

//-----------------------------------------------------------------------------

bool TXsheet::checkCircularReferences(TXsheet *childCandidate) {
  if (this == childCandidate) return true;
  if (childCandidate == 0) return false;
  int i;
  for (i = 0; i < childCandidate->getColumnCount(); i++)
    if (checkCircularReferences(childCandidate->getColumn(i))) return true;
  return false;
}

//-----------------------------------------------------------------------------

// Builds the camstand bbox associated to the specified xsheet
TRectD TXsheet::getBBox(int r) const {
  static const double maxDouble = (std::numeric_limits<double>::max)();
  static const TRectD voidRect(maxDouble, maxDouble, -maxDouble, -maxDouble);

  //-----------------------------------------------------------------------

  struct locals {
    static TRectD getBBox(const TXsheet *xsh, int r, int c) {
      // Discriminate cell content
      const TXshCell &cell = xsh->getCell(CellPosition(r, c));
      if (cell.isEmpty()) return voidRect;

      if (TXshChildLevel *cl = cell.getChildLevel())
        return cl->getXsheet()->getBBox(cell.getFrameId().getNumber() - 1);

      TXshSimpleLevel *sl = cell.getSimpleLevel();
      if (!sl ||
          !(sl->getType() &
            LEVELCOLUMN_XSHLEVEL))  // Avoid other mesh levels - which could
        return voidRect;            // be deformed too...

      // Retrieve column affine
      TAffine columnZaff;
      {
        TStageObject *colObj = xsh->getStageObject(TStageObjectId::ColumnId(c));

        const TAffine &columnAff = colObj->getPlacement(r);  // ...
        double columnZ           = colObj->getZ(r);          // ...
        double columnNoScaleZ    = colObj->getGlobalNoScaleZ();

        TStageObjectId cameraId =
            xsh->getStageObjectTree()->getCurrentCameraId();
        TStageObject *camera = xsh->getStageObject(cameraId);

        const TAffine &cameraAff = camera->getPlacement(r);  // ...
        double cameraZ           = camera->getZ(r);          // ...

        if (!TStageObject::perspective(columnZaff, cameraAff, cameraZ,
                                       columnAff, columnZ, columnNoScaleZ))
          return voidRect;
      }

      const TRectD &bbox = sl->getBBox(cell.getFrameId());
      if (bbox.getLx() <= 0.0 || bbox.getLy() <= 0.0) return voidRect;

      return columnZaff * TScale(Stage::inch, Stage::inch) * bbox;
    }
  };

  //-----------------------------------------------------------------------

  // Initialize a union-neutral rect
  TRectD bbox(voidRect);

  // Traverse the xsheet's columns, adding the bbox of each
  int c, cCount = getColumnCount();
  for (c = 0; c != cCount; ++c) {
    // Skip empty or invisible columns
    TXshColumn *column = getColumn(c);
    if (column->isEmpty() || !column->isCamstandVisible()) continue;

    const TRectD &colBBox = locals::getBBox(this, r, c);

    // Make the union
    bbox.x0 = std::min(bbox.x0, colBBox.x0);
    bbox.y0 = std::min(bbox.y0, colBBox.y0);
    bbox.x1 = std::max(bbox.x1, colBBox.x1);
    bbox.y1 = std::max(bbox.y1, colBBox.y1);
  }

  return bbox;
}

//-----------------------------------------------------------------------

bool TXsheet::isRectEmpty(const CellPosition &pos0,
                          const CellPosition &pos1) const {
  for (int frame = pos0.frame(); frame <= pos1.frame(); frame++)
    for (int layer = pos0.layer(); layer <= pos1.layer(); layer++)
      if (!getCell(CellPosition(frame, layer)).isEmpty()) return false;
  return true;
}

//-----------------------------------------------------------------------
// Function triggered by AutoInputCellNumberPopup.
// executing this on column selection, set r1 = -1.
// Here are the expected behaviors
// 1. Cell Selection + Overwrite
//    Cells will be input from the top of the selected range.
//    New arrangement CANNOT run over the selected range.
//    If the new arrangement is shorter than the selected range,
//    excess cells will not be cleared but keep their contents.
//    (It is the same behavior as Celsys' QuickChecker)
// 2. Cell Selection + Insert
//    New arrangement will be inserted before the selected range.
//    If the selected range has multiple columns, then the inserted
//    cells will be expanded to the longest arrangement with empty cells.
// 3. Column Selection + Overwrite
//    Cells will be input from the top of the columns.
//    New arrangement CAN run over the existing column range.
//    If the new arrangement is shorter than the selected range,
//    excess cells will not be cleared but keep their contents.
// 4. Column Selection + Insert
//    New arrangement will be inserted at the top of the columns.
//    If multiple columns are selected, then the inserted cells
//    will be expanded to the longest arrangement with empty cells.
//
void TXsheet::autoInputCellNumbers(int increment, int interval, int step,
                                   int repeat, int from, int to, int r0, int r1,
                                   bool isOverwrite,
                                   std::vector<int> columnIndices,
                                   std::vector<TXshLevelP> levels,
                                   int rowsCount) {
  int rowUpTo = (r1 == -1) ? rowsCount - 1
                           : ((isOverwrite) ? std::min(r1, r0 + rowsCount - 1)
                                            : r0 + rowsCount - 1);
  bool useImplicitHold = Preferences::instance()->isImplicitHoldEnabled();

  // for each column
  for (int c = 0; c < columnIndices.size(); c++) {
    int columnIndex  = columnIndices.at(c);
    TXshLevelP level = levels.at(c);

    // on insertion, insert empty cells first
    if (!isOverwrite) {
      // If implicit cell, convert to real cell
      if (isImplicitCell(r0, columnIndex)) {
        TXshCell cell = getCell(r0, columnIndex);
        setCell(r0, columnIndex, cell);
      }
      insertCells(r0, columnIndex, rowsCount);
      shiftMarkers(r0, columnIndex, rowsCount);
    }

    // obtain fids to be input
    std::vector<TFrameId> fids;
    if (increment == 0) {
      std::vector<TFrameId> wholeFids;
      level->getFids(wholeFids);
      if (from <= to) {
        for (auto itr = wholeFids.begin(); itr != wholeFids.end(); ++itr) {
          if ((*itr).getNumber() >= from && (*itr).getNumber() <= to)
            fids.push_back(*itr);
          else if ((*itr).getNumber() > to)
            break;
        }
      } else {  // from > to
        for (auto itr = wholeFids.rbegin(); itr != wholeFids.rend(); ++itr) {
          if ((*itr).getNumber() <= from && (*itr).getNumber() >= to)
            fids.push_back(*itr);
          else if ((*itr).getNumber() < to)
            break;
        }
      }
    } else {  // increment != 0
      int f = from;
      if (from <= to) {
        while (f <= to) {
          fids.push_back(TFrameId(f));
          f += increment;
        }
      } else {  // from > to
        while (f >= to) {
          fids.push_back(TFrameId(f));
          f -= increment;
        }
      }
    }

    // input cells
    int row             = r0;
    int repeat_itr      = 0;
    int fid_itr         = 0;
    int step_interv_itr = 0;
    while (row <= rowUpTo) {
      // input cell
      if (step_interv_itr < step) {
        TXshCell cell;
        if (useImplicitHold && step_interv_itr == 0)
          cell = TXshCell(level, fids.at(fid_itr));
        setCell(row, columnIndex, cell);
      }
      // .. or set empty cell as interval
      else {
        TXshCell emptyCell;
        if (useImplicitHold && step_interv_itr == step)
          emptyCell = TXshCell(level, TFrameId::STOP_FRAME);
        setCell(row, columnIndex, emptyCell);
      }

      // increment
      step_interv_itr++;
      // next frame
      if (step_interv_itr == step + interval) {
        fid_itr++;
        step_interv_itr = 0;
      }
      // next repeat cycle
      if (fid_itr == fids.size()) {
        repeat_itr++;
        fid_itr = 0;
      }
      if (repeat_itr == repeat) break;

      row++;
    }
  }
}

//---------------------------------------------------------

void TXsheet::setObserver(TXsheetColumnChangeObserver *observer) {
  m_observer = observer;
}

//---------------------------------------------------------

void TXsheet::notify(const TXsheetColumnChange &change) {
  if (m_observer) m_observer->onChange(change);
}
void TXsheet::notifyFxAdded(const std::vector<TFx *> &fxs) {
  if (m_observer) m_observer->onFxAdded(fxs);
}
void TXsheet::notifyStageObjectAdded(const TStageObjectId id) {
  if (m_observer) m_observer->onStageObjectAdded(id);
}
bool TXsheet::isReferenceManagementIgnored(TDoubleParam *param) {
  if (m_observer) return m_observer->isIgnored(param);
  return false;
}
ExpressionReferenceMonitor *TXsheet::getExpRefMonitor() const {
  return m_imp->m_expRefMonitor;
}
//---------------------------------------------------------

void TXsheet::convertToImplicitHolds() {
  int cols = getColumnCount();
  if (!cols) return;

  set<const TXsheet *> visitedXshs;
  visitedXshs.insert(this);

  for (int c = 0; c < cols; c++) {
    TXshColumn *column = getColumn(c);
    if (!column || column->isEmpty()) continue;

    TXshCellColumn *cc = column->getCellColumn();
    if (!cc || cc->getColumnType() == TXshColumn::ColumnType::eSoundTextType ||
        cc->getColumnType() == TXshColumn::ColumnType::eSoundType)
      continue;

    int r0, r1;
    if (!cc->getRange(r0, r1)) continue;

    bool stopFrameSet = false;
    TXshCell prevCell;
    for (int r = r0; r <= r1; r++) {
      TXshCell cell = cc->getCell(r);

      if (cell.isEmpty()) {
        if (!stopFrameSet && !cc->isLoopedFrame(r)) {
          // Set a stop frame if one hasn't been set yet
          prevCell = TXshCell(prevCell.m_level, TFrameId::STOP_FRAME);
          cc->setCell(r, prevCell);
          stopFrameSet = true;
        }
      } else if (cell.getFrameId().isStopFrame())
        stopFrameSet = true;
      else {
        TXshLevel *level = cell.m_level.getPointer();
        if (level && level->getChildLevel()) {
          TXsheet *childXsh = level->getChildLevel()->getXsheet();
          if (visitedXshs.count(childXsh) == 0) {
            visitedXshs.insert(childXsh);
            childXsh->convertToImplicitHolds();
          }
        }

        // Keep 1st instance of new cells, replace duplicates with an empty
        // frame
        if (cell != prevCell)
          prevCell = cell;
        else if (cc->getColumnType() == TXshColumn::ColumnType::eZeraryFxType) {
          std::vector<TXshCell> cells;
          cells.push_back(TXshCell(0, TFrameId::EMPTY_FRAME));
          cc->setCells(r, 1, &cells[0]);
        } else
          cc->setCell(r, TXshCell(0, TFrameId::EMPTY_FRAME));

        stopFrameSet = false;
      }
    }

    // Add a final stop frame
    if (!stopFrameSet)
      cc->setCell(r1 + 1, TXshCell(prevCell.m_level, TFrameId::STOP_FRAME));
  }
}

//---------------------------------------------------------

void TXsheet::convertToExplicitHolds(int endPlayRange) {
  int cols = getColumnCount();
  if (!cols) return;

  set<const TXsheet *> visitedXshs;
  visitedXshs.insert(this);

  for (int c = 0; c < cols; c++) {
    TXshColumn *column = getColumn(c);
    if (!column || column->isEmpty()) continue;

    TXshCellColumn *cc = column->getCellColumn();
    if (!cc || cc->getColumnType() == TXshColumn::ColumnType::eSoundTextType ||
        cc->getColumnType() == TXshColumn::ColumnType::eSoundType)
      continue;

    int r0, r1;
    if (!cc->getRange(r0, r1)) continue;

    int frameCount = getFrameCount() - 1;
    if (endPlayRange > frameCount &&
        Preferences::instance()->isImplicitHoldEnabled())
      frameCount = endPlayRange;

    TXshCell prevCell;

    r1 = std::max(r1, frameCount);

    for (int r = r0; r <= r1; r++) {
      TXshCell cell = cc->getCell(r, false, false);

      TXshLevel *level = cell.m_level.getPointer();
      if (level && level->getChildLevel()) {
        TXsheet *childXsh = level->getChildLevel()->getXsheet();
        if (visitedXshs.count(childXsh) == 0) {
          visitedXshs.insert(childXsh);
          // Recurse with the child's own length: converting the parent to
          // explicit holds must not leave implicit holds inside sub-xsheets
          // (was convertToImplicitHolds — copy-paste bug from the inverse
          // function).
          childXsh->convertToExplicitHolds(0);
        }
      }

      if (cell != prevCell && !cell.isEmpty()) prevCell = cell;

      if (cell.getFrameId().isStopFrame() || cc->isLoopedFrame(r)) {
        prevCell = TXshCell(0, TFrameId::EMPTY_FRAME);
        if (cc->getColumnType() == TXshColumn::ColumnType::eZeraryFxType) {
          std::vector<TXshCell> cells;
          cells.push_back(prevCell);
          cc->setCells(r, 1, &cells[0]);
        } else
          cc->setCell(r, prevCell);
      } else
        cc->setCell(r, prevCell);
    }
  }
}

//---------------------------------------------------------

bool TXsheet::isFrameTagged(int frame) const {
  if (frame < 0) return false;

  return m_navigationTags->isTagged(frame);
}

QString TXsheet::addFlashFrameLabel(FlashFrameLabelData label) {
  if (m_flashFrameLabels.size() >= maxFlashFrameLabels)
    throw TException("Flash frame label count budget exceeded.");
  if (label.nativeLabelId.isEmpty())
    label.nativeLabelId = QUuid::createUuid().toString(QUuid::WithoutBraces);
  const qint64 encodedBytes = encodedFlashFrameLabel(label).size();
  if (encodedBytes > maxFlashFrameLabelsBytes - m_flashFrameLabelBytes)
    throw TException("Flash frame label metadata budget exceeded.");
  if (m_flashFrameLabelIds.contains(label.nativeLabelId))
    throw TException("Duplicate native Flash frame label ID.");
  m_flashFrameLabelIds.insert(label.nativeLabelId);
  m_flashFrameLabels.push_back(std::move(label));
  m_flashFrameLabelBytes += encodedBytes;
  return m_flashFrameLabels.back().nativeLabelId;
}

bool TXsheet::editFlashFrameLabel(const QString &nativeLabelId,
                                  const QString &name, const QString &type,
                                  int row) {
  for (auto &label : m_flashFrameLabels) {
    if (label.nativeLabelId != nativeLabelId) continue;
    FlashFrameLabelData edited = label;
    edited.name                = name;
    edited.type                = type;
    edited.row                 = row;
    const qint64 oldBytes      = encodedFlashFrameLabel(label).size();
    const qint64 newBytes      = encodedFlashFrameLabel(edited).size();
    if (newBytes >
        maxFlashFrameLabelsBytes - (m_flashFrameLabelBytes - oldBytes))
      throw TException("Flash frame label metadata budget exceeded.");
    label = std::move(edited);
    m_flashFrameLabelBytes += newBytes - oldBytes;
    return true;
  }
  return false;
}

std::pair<std::vector<FlashFrameLabelData>, qint64>
TXsheet::prepareFlashFrameLabelPositions(
    const std::vector<FlashFrameLabelPosition> &positions) const {
  QHash<QString, FlashFrameLabelPosition> changes;
  for (const auto &entry : positions) {
    if (!m_flashFrameLabelIds.contains(entry.id) ||
        changes.contains(entry.id) || entry.row < 0 ||
        entry.row > maxFlashFrameLabelRow)
      throw TException("Invalid Flash frame label position edit.");
    changes.insert(entry.id, entry);
  }
  std::vector<FlashFrameLabelData> remapped = m_flashFrameLabels;
  qint64 remappedBytes                      = 0;
  for (auto &label : remapped) {
    const auto changed = changes.constFind(label.nativeLabelId);
    if (changed != changes.constEnd()) {
      label.row      = changed.value().row;
      label.detached = changed.value().detached;
    }
    remappedBytes += encodedFlashFrameLabel(label).size();
    if (remappedBytes > maxFlashFrameLabelsBytes)
      throw TException("Flash frame label metadata budget exceeded.");
  }
  return {std::move(remapped), remappedBytes};
}

void TXsheet::validateFlashFrameLabelPositions(
    const std::vector<FlashFrameLabelPosition> &positions) const {
  if (!positions.empty()) prepareFlashFrameLabelPositions(positions);
}

void TXsheet::setFlashFrameLabelPositions(
    const std::vector<FlashFrameLabelPosition> &positions) {
  if (positions.empty()) return;
  // Undo/redo replays positions captured earlier; a label that no longer
  // exists (deleted, or its xsheet was reloaded) is skipped, not an error.
  std::vector<FlashFrameLabelPosition> known;
  known.reserve(positions.size());
  for (const auto &entry : positions)
    if (m_flashFrameLabelIds.contains(entry.id)) known.push_back(entry);
  if (known.empty()) return;
  auto remapped = prepareFlashFrameLabelPositions(known);
  m_flashFrameLabels.swap(remapped.first);
  m_flashFrameLabelBytes = remapped.second;
}

void TXsheet::cloneFlashFrameLabelsFrom(const TXsheet &source) {
  if (this == &source)
    throw TException("Cannot clone Flash frame labels onto themselves.");
  if (source.m_flashFrameLabels.size() >
      maxFlashFrameLabels - m_flashFrameLabels.size())
    throw TException("Flash frame label count budget exceeded.");
  std::vector<FlashFrameLabelData> staged;
  staged.reserve(source.m_flashFrameLabels.size());
  QSet<QString> stagedIds;
  qint64 addedBytes = 0;
  for (const auto &original : source.m_flashFrameLabels) {
    FlashFrameLabelData clone = original;
    do {
      clone.nativeLabelId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    } while (m_flashFrameLabelIds.contains(clone.nativeLabelId) ||
             stagedIds.contains(clone.nativeLabelId));
    clone.sourceTimelineId.clear();
    clone.sourceLayerId.clear();
    clone.sourceFrameId.clear();
    clone.sourceFrameXmlId.clear();
    clone.sourceLayerName.clear();
    clone.sourceFrameIndex = clone.row;
    addedBytes += encodedFlashFrameLabel(clone).size();
    if (addedBytes > maxFlashFrameLabelsBytes - m_flashFrameLabelBytes)
      throw TException("Flash frame label metadata budget exceeded.");
    stagedIds.insert(clone.nativeLabelId);
    staged.push_back(std::move(clone));
  }
  for (auto &clone : staged) addFlashFrameLabel(std::move(clone));
}

//---------------------------------------------------------

void TXsheet::toggleTaggedFrame(int frame) {
  if (frame < 0) return;

  if (isFrameTagged(frame))
    m_navigationTags->removeTag(frame);
  else
    m_navigationTags->addTag(frame);
}

//---------------------------------------------------------

int TXsheet::getNewFolderId() { return ++m_imp->m_folderIdCount; }

//---------------------------------------------------------

bool TXsheet::isFolderColumn(int col) {
  TXshColumn *column = getColumn(col);
  if (!column) return false;

  return column->getFolderColumn() ? true : false;
}

//---------------------------------------------------------

bool TXsheet::isPegbarColumn(int col) {
  TXshColumn *column = getColumn(col);
  if (!column) return false;

  return column->getPegbarColumn() ? true : false;
}

//---------------------------------------------------------

TXshColumn *TXsheet::getColumnForPegbarObjectId(TStageObjectId pegbarObjId) const {
  for (int i = 0; i < getColumnCount(); i++) {
    TXshColumn *column = getColumn(i);
    if (!column || !column->getPegbarColumn() ||
        column->getPegbarColumn()->getPegbarObjectId() !=
            pegbarObjId)
      continue;
    return column;
  }

  return nullptr;
}

//---------------------------------------------------------

void TXsheet::openCloseFolder(int folderCol, bool openFolder) {
  if (folderCol < 0) return;

  TXshColumn *folder = getColumn(folderCol);
  if (!folder) return;

  TXshFolderColumn *folderColumn = folder->getFolderColumn();
  if (!folderColumn) return;

  // No change
  if (folderColumn->isExpanded() == openFolder) return;

  int folderId = folderColumn->getFolderColumnFolderId();
  std::set<int> closedSubFolders;

  folderColumn->setExpanded(openFolder);
  for (int i = folderCol - 1; i >= 0; i--) {
    TXshColumn *folderItem = getColumn(i);
    if (!folderItem->isContainedInFolder(folderId)) break;

    if (openFolder) {
      // When opening, keep closed subfolders closed.
      TXshFolderColumn *subfolder = folderItem->getFolderColumn();
      if (subfolder && !subfolder->isExpanded())
        closedSubFolders.insert(subfolder->getFolderColumnFolderId());

      QStack<int> folderList = folderItem->getFolderIdStack();
      bool keepHidden        = false;
      for (int j = 0; j < folderList.size(); j++) {
        if (closedSubFolders.find(folderList[j]) != closedSubFolders.end())
          keepHidden = true;
      }
      if (keepHidden) continue;
    }

    for (auto o : Orientations::all()) {
      ColumnFan *columnFan = getColumnFan(o);
      if (openFolder)
        columnFan->show(i);
      else
        columnFan->hide(i);
    }
  }
}

//---------------------------------------------------------

void TXsheet::shiftLoopMarkers(int row, int col, int rowCount) {
  TXshColumnP column = m_imp->m_columnSet.getColumn(col);
  if (!column || column->isLocked()) return;
  TXshCellColumn *xshColumn = column->getCellColumn();
  if (!xshColumn) return;
  xshColumn->shiftLoopMarkers(row, rowCount);
}

//---------------------------------------------------------

void TXsheet::shiftCellMarks(int row, int col, int rowCount) {
  TXshColumnP column = m_imp->m_columnSet.getColumn(col);
  if (!column || column->isLocked()) return;
  TXshCellColumn *xshColumn = column->getCellColumn();
  if (!xshColumn) return;
  xshColumn->shiftCellMarks(row, rowCount);
}

//---------------------------------------------------------

void TXsheet::shiftMarkers(int row, int col, int rowCount) {
  shiftLoopMarkers(row, col, rowCount);
  shiftCellMarks(row, col, rowCount);
}
