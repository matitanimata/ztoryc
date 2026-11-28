#include "ztorymouthapplypopup.h"

#include "menubarcommandids.h"
#include "tapp.h"

#include "toonz/childstack.h"
#include "toonz/toonzscene.h"
#include "toonz/tscenehandle.h"
#include "toonz/txshcolumn.h"
#include "toonz/txsheet.h"
#include "toonz/tstageobject.h"
#include "toonzqt/menubarcommand.h"
#include "tundo.h"

#include <QMainWindow>

#include <QComboBox>
#include <QEvent>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

//============================================================================

ZtoryMouthApplyPopup::ZtoryMouthApplyPopup()
    : DVGui::Dialog(TApp::instance()->getMainWindow(), true, false,
                    "ZtoryMouthApply") {
  setWindowTitle(tr("Assign Mouth Drawings"));
  setMinimumWidth(560);

  auto *top = new QWidget(this);
  auto *lay = new QVBoxLayout(top);
  lay->setContentsMargins(8, 8, 8, 8);
  lay->setSpacing(6);

  {
    auto *row = new QHBoxLayout();
    row->setSpacing(6);
    row->addWidget(new QLabel(tr("Phonemes:"), top));
    m_columnCombo = new QComboBox(top);
    m_columnCombo->setToolTip(
        tr("The column holding the phoneme names. One per character:\n"
           "pick the one belonging to the character you are animating."));
    row->addWidget(m_columnCombo, 1);
    m_characterLabel = new QLabel(tr("Character:"), top);
    row->addWidget(m_characterLabel);
    m_characterCombo = new QComboBox(top);
    m_characterCombo->setToolTip(
        tr("The character whose mouths you are assigning: the list on the\n"
           "right then shows only its levels and sub-scenes."));
    row->addWidget(m_characterCombo, 1);
    row->addWidget(new QLabel(tr("Mouths:"), top));
    m_targetCombo = new QComboBox(top);
    m_targetCombo->setToolTip(
        tr("Where the mouths are. Only levels and sub-scenes that already\n"
           "have a mapping appear here — map them in ZtoRig ▸ Mouths first."));
    row->addWidget(m_targetCombo, 1);
    lay->addLayout(row);
  }

  // Column 2 holds each stretch's mouths, HIDDEN: they are chosen with the
  // «Mouths» list above, which edits the selected row (Franco, 2026-11-28: the
  // list is already there, a column repeating it is only clutter).
  m_table = new QTableWidget(0, 4, top);
  m_table->setHorizontalHeaderLabels(QStringList() << tr("From") << tr("To")
                                                   << tr("Mouths") << tr("Set"));
  m_table->setColumnHidden(2, true);
  m_table->verticalHeader()->setVisible(false);
  m_table->horizontalHeader()->setStretchLastSection(true);
  m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
  m_table->setSelectionMode(QAbstractItemView::SingleSelection);
  m_table->setMinimumHeight(140);
  lay->addWidget(m_table, 1);
  connect(m_table, &QTableWidget::currentCellChanged, this,
          [this](int row, int, int, int) { showRowTarget(row); });

  {
    auto *row = new QHBoxLayout();
    row->setSpacing(6);
    m_addBt    = new QPushButton(tr("+ Split"), top);
    m_removeBt = new QPushButton(tr("− Remove"), top);
    m_addBt->setToolTip(
        tr("Add a stretch. Use it where the character turns or changes mood\n"
           "halfway through a line and the mouths change with them.\n"
           "Each stretch keeps its own mouths: «Mouths» above changes\n"
           "only the stretch selected."));
    row->addWidget(m_addBt);
    row->addWidget(m_removeBt);
    row->addStretch();
    lay->addLayout(row);
  }

  m_note = new QLabel(top);
  m_note->setWordWrap(true);
  lay->addWidget(m_note);

  m_applyBt = new QPushButton(tr("Apply"), this);
  // Apply does not close: the report stays to be read. So a way out that is
  // not the window's title bar (Franco, 2026-09-27).
  auto *closeBt = new QPushButton(tr("Close"), this);
  addWidget(top);
  addButtonBarWidget(m_applyBt, closeBt);
  connect(closeBt, &QPushButton::clicked, this, &QDialog::close);

  connect(m_targetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
          this, &ZtoryMouthApplyPopup::onTargetChanged);
  connect(m_characterCombo, QOverload<int>::of(&QComboBox::activated), this,
          [this](int) {
            m_targetChosenByHand = true;  // the user said whose
            fillTargets();
          });
  connect(m_columnCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
          this, [this](int) {
            pairColumnWithTarget();
            resetRanges();  // l'intervallo e' quello della colonna scelta
          });
  connect(m_addBt, &QPushButton::clicked, this,
          &ZtoryMouthApplyPopup::onAddRange);
  connect(m_removeBt, &QPushButton::clicked, this,
          &ZtoryMouthApplyPopup::onRemoveRange);
  connect(m_applyBt, &QPushButton::clicked, this,
          &ZtoryMouthApplyPopup::onApply);
}

//----------------------------------------------------------------------------

void ZtoryMouthApplyPopup::showEvent(QShowEvent *) {
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  // Lo stesso xsheet che usa il motore: quello CORRENTE. In uno storyboard le
  // colonne dei fonemi stanno dentro la sotto-scena dello shot.
  TXsheet *top      = ZtoryMouthApply::workingXsheet();

  // Riaprendo il popup si riparte pulito: la scelta manuale vale per la
  // sessione di lavoro, non per sempre.
  m_targetChosenByHand = false;
  QStringList lostMaps;
  m_targets     = ZtoryMouthApply::findTargets(scene, &lostMaps);
  m_phonemeCols = ZtoryMouthApply::findPhonemeColumns(top);

  // The characters that HAVE mouths here, in column order; ● none needed:
  // a character with no mapped mouths has nothing to apply.
  m_characters = ZtoryMouthApply::characters(scene);
  m_characterCombo->blockSignals(true);
  m_characterCombo->clear();
  for (const QString &key : m_characters.keys)
    for (const MouthApplyTarget &t : m_targets)
      if (m_characters.groupOf.value(t.level, QString()) == key) {
        m_characterCombo->addItem(m_characters.labels.value(key), key);
        break;
      }
  // A target outside the tree of the working xsheet (rare: an unexposed
  // copy) still has to be reachable.
  bool orphan = false;
  for (const MouthApplyTarget &t : m_targets)
    if (!m_characters.groupOf.contains(t.level)) orphan = true;
  if (orphan && m_characterCombo->findData(QString()) < 0)
    m_characterCombo->addItem(tr("Other levels"), QString());
  m_characterCombo->blockSignals(false);
  // With one character there is nothing to choose: the row stays quiet.
  m_characterCombo->setVisible(m_characterCombo->count() > 1);
  m_characterLabel->setVisible(m_characterCombo->count() > 1);
  fillTargets();

  m_columnCombo->clear();
  for (int col : m_phonemeCols) {
    // Il nome della colonna, se l'utente gliene ha dato uno: e' cosi' che
    // distingue quella di SOFIA da quella di MARIO.
    QString name = tr("Column %1").arg(col + 1);
    if (top)
      if (TStageObject *so = top->getStageObject(top->getColumnObjectId(col))) {
        const QString n = QString::fromStdString(so->getName());
        if (!n.isEmpty()) name = n;
      }
    m_columnCombo->addItem(name, col);
  }

  // Le due cose che mancano si dicono SEPARATE: si risolvono in posti diversi,
  // e un messaggio unico manderebbe l'utente a cercare nel posto sbagliato.
  QStringList missing;
  if (m_phonemeCols.isEmpty())
    // ⚠️ Il nome del comando sta SCRITTO qui dentro: rinominandolo (2026-08-17,
    // «Lip Sync from Storyboard Dialogue...» → «Lip Sync...») questo messaggio
    // ha continuato a mandare l'utente a cercare una voce di menu che non
    // esisteva piu'. Se il comando cambia nome di nuovo, cambia anche qui.
    missing << tr("no phoneme column here — generate them with Xsheet ▸ Lip "
                  "Sync…, which also says what else is missing.\n"
                  "In a storyboard the columns live INSIDE the shot: open the "
                  "shot's sub-scene first.");
  if (m_targets.isEmpty())
    missing << tr("no mapped mouths — map them in ZtoRig ▸ Mouths, on the "
                  "character's own drawings (once per character: the map "
                  "travels with them)");
  const bool ready = missing.isEmpty();
  m_applyBt->setEnabled(ready);
  m_table->setEnabled(ready);
  m_addBt->setEnabled(ready);
  m_removeBt->setEnabled(ready);
  // The maps that are there and could not be used are said even when
  // another character is ready: they are the mouths someone expects to see.
  m_note->setText((ready ? lostMaps : missing + lostMaps).join("\n"));

  if (ready) {
    pairColumnWithTarget();
    resetRanges();
  }
}

//----------------------------------------------------------------------------

void ZtoryMouthApplyPopup::pairColumnWithTarget() {
  // Scelto a mano: non si tocca. L'automatismo e' un suggerimento, non una
  // regola.
  if (m_targetChosenByHand) return;
  // ── ACCOPPIARE DA SOLI COLONNA E PERSONAGGIO ─────────────────────────────
  // Con due personaggi in scena ci sono due colonne di fonemi e due gruppi di
  // bocche, e sbagliare accoppiamento da' un lip sync perfetto sulla faccia
  // sbagliata. Le colonne generate portano il nome di chi parla, e le mappe
  // sanno di chi sono: quando i due nomi si toccano, si sceglie da soli.
  //
  // Se non si toccano NON si indovina: restano le due tendine come le ha
  // lasciate l'utente.
  const QString colName = m_columnCombo->currentText();
  if (colName.isEmpty()) return;
  for (int i = 0; i < m_targets.size(); i++) {
    const QString who = m_targets[i].map.characterName;
    // Il nome del personaggio compare nel nome della colonna («SOFIA mouths»)
    // e, per i set recuperati da libreria, dentro l'etichetta del bersaglio.
    const bool hit =
        (!who.isEmpty() && colName.contains(who, Qt::CaseInsensitive)) ||
        m_targets[i].label.contains(colName.section(' ', 0, 0),
                                    Qt::CaseInsensitive);
    if (!hit) continue;
    m_pairing = true;
    const int ci = m_characterCombo->findData(
        m_characters.groupOf.value(m_targets[i].level, QString()));
    if (ci >= 0) m_characterCombo->setCurrentIndex(ci);
    fillTargets(i);
    m_pairing = false;
    return;
  }
}

//----------------------------------------------------------------------------

QComboBox *ZtoryMouthApplyPopup::makeSetCombo(int target,
                                              const QString &current) const {
  auto *cb = new QComboBox();
  if (target >= 0 && target < m_targets.size())
    // The set's NAME rides in the item's data: it is what apply looks the set
    // up by, and the text may say where it comes from.
    for (const MouthSet &ms : m_targets[target].map.sets)
      cb->addItem(ms.fromLibrary.isEmpty()
                      ? ms.name
                      : tr("%1 — from %2").arg(ms.name, ms.fromLibrary),
                  ms.name);
  const int i = cb->findData(current);
  if (i >= 0) cb->setCurrentIndex(i);
  cb->installEventFilter(const_cast<ZtoryMouthApplyPopup *>(this));
  return cb;
}

int ZtoryMouthApplyPopup::rowTarget(int row) const {
  const QTableWidgetItem *it = m_table->item(row, 2);
  return it ? it->data(Qt::UserRole).toInt() : -1;
}

void ZtoryMouthApplyPopup::setRowTarget(int row, int target) {
  if (row < 0 || row >= m_table->rowCount()) return;
  auto *it = new QTableWidgetItem(
      target >= 0 && target < m_targets.size() ? m_targets[target].label
                                               : QString());
  it->setData(Qt::UserRole, target);
  it->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);  // shown, not typed
  m_table->setItem(row, 2, it);
  // The set lists change with the mouths: the old one would offer names the
  // new mouths may not have.
  auto *old = qobject_cast<QComboBox *>(m_table->cellWidget(row, 3));
  m_table->setCellWidget(
      row, 3,
      makeSetCombo(target, old ? old->currentData().toString() : QString()));
}

int ZtoryMouthApplyPopup::editedRow() const {
  const int r = m_table->currentRow();
  return r >= 0 ? r : m_table->rowCount() - 1;
}

void ZtoryMouthApplyPopup::showRowTarget(int row) {
  const int t = rowTarget(row);
  if (t < 0 || t >= m_targets.size()) return;
  m_showingRow = true;
  const int ci = m_characterCombo->findData(
      m_characters.groupOf.value(m_targets[t].level, QString()));
  if (ci >= 0) m_characterCombo->setCurrentIndex(ci);
  fillTargets(t);
  m_showingRow = false;
}

int ZtoryMouthApplyPopup::insertRangeRow(int from, int to) {
  const int r = m_table->rowCount();
  m_table->insertRow(r);
  auto *fromBox = new QSpinBox();
  fromBox->setRange(1, 100000);
  if (from > 0) fromBox->setValue(from);
  auto *toBox = new QSpinBox();
  toBox->setRange(1, 100000);
  if (to > 0) toBox->setValue(to);
  fromBox->installEventFilter(this);
  toBox->installEventFilter(this);
  m_table->setCellWidget(r, 0, fromBox);
  m_table->setCellWidget(r, 1, toBox);
  // A new stretch starts with the mouths the list shows now: the usual case
  // is to split, then pick the other mouths for the new part.
  setRowTarget(r, currentTarget());
  m_table->setCurrentCell(r, 0);
  return r;
}

bool ZtoryMouthApplyPopup::eventFilter(QObject *obj, QEvent *e) {
  if (e->type() == QEvent::FocusIn)
    for (int r = 0; r < m_table->rowCount(); r++)
      for (int c : {0, 1, 3})
        if (m_table->cellWidget(r, c) == obj) {
          if (m_table->currentRow() != r) m_table->setCurrentCell(r, 0);
          return DVGui::Dialog::eventFilter(obj, e);
        }
  return DVGui::Dialog::eventFilter(obj, e);
}

void ZtoryMouthApplyPopup::resetRanges() {
  m_table->setRowCount(0);
  if (m_phonemeCols.isEmpty() || m_targets.isEmpty()) return;

  TXsheet *top  = ZtoryMouthApply::workingXsheet();
  const int col = m_columnCombo->currentData().toInt();
  int r0 = 0, r1 = 0;
  if (top && top->getColumn(col)) top->getColumn(col)->getRange(r0, r1);

  // Una riga sola che copre tutta la colonna: chi non deve cambiare set fa un
  // clic e basta.
  insertRangeRow(r0 + 1, r1 + 1);
}

int ZtoryMouthApplyPopup::currentTarget() const {
  const QVariant d = m_targetCombo->currentData();
  return d.isValid() ? d.toInt() : -1;
}

void ZtoryMouthApplyPopup::fillTargets(int target) {
  const QString key = m_characterCombo->currentData().toString();
  const bool pairing = m_pairing;
  m_pairing = true;  // refilling is not the user choosing
  m_targetCombo->clear();
  for (int i = 0; i < m_targets.size(); i++) {
    const MouthApplyTarget &t = m_targets[i];
    // No character list (one character, or none known): every target.
    const QString g = m_characters.groupOf.value(t.level, QString());
    if (m_characterCombo->count() > 0 && g != key) continue;
    m_targetCombo->addItem(t.label, i);
  }
  const int pick = m_targetCombo->findData(target);
  if (pick >= 0) m_targetCombo->setCurrentIndex(pick);
  m_pairing = pairing;
  onTargetChanged(m_targetCombo->currentIndex());
}

void ZtoryMouthApplyPopup::onTargetChanged(int) {
  // Moved to show a row's mouths: nothing was chosen, nothing to write.
  if (m_showingRow) return;
  // Arrivato dall'utente e non da pairColumnWithTarget (che scrive con la
  // tendina bloccata): da qui in poi comanda lui.
  if (!m_pairing) m_targetChosenByHand = true;
  // Only the row being edited takes the new mouths: the others keep theirs.
  const int r = editedRow();
  if (r >= 0) setRowTarget(r, currentTarget());
}

void ZtoryMouthApplyPopup::onAddRange() {
  // Il tratto nuovo parte dove finisce il precedente: spezzare una battuta e'
  // il caso normale, e ricominciare da 1 costringerebbe a ridigitare sempre.
  int start = 0;
  if (const int last = m_table->rowCount() - 1; last >= 0)
    if (auto *prevTo = qobject_cast<QSpinBox *>(m_table->cellWidget(last, 1)))
      start = prevTo->value() + 1;
  insertRangeRow(start, start);
}

void ZtoryMouthApplyPopup::onRemoveRange() {
  const int r = m_table->currentRow();
  if (r >= 0) m_table->removeRow(r);
}

//----------------------------------------------------------------------------

QVector<MouthApplyRange> ZtoryMouthApplyPopup::readRanges(
    QString *why, QVector<int> *targets) const {
  QVector<MouthApplyRange> out;
  for (int r = 0; r < m_table->rowCount(); r++) {
    auto *from = qobject_cast<QSpinBox *>(m_table->cellWidget(r, 0));
    auto *to   = qobject_cast<QSpinBox *>(m_table->cellWidget(r, 1));
    auto *set  = qobject_cast<QComboBox *>(m_table->cellWidget(r, 3));
    const int target = rowTarget(r);
    if (!from || !to || !set) continue;
    if (target < 0 || target >= m_targets.size()) continue;
    if (set->currentData().toString().isEmpty()) continue;
    // Un tratto rovesciato e' quasi sempre un refuso: si dice invece di
    // ignorarlo in silenzio, o l'utente crederebbe applicato un pezzo che non
    // lo e'.
    if (to->value() < from->value()) {
      if (why)
        *why = tr("Row %1 ends before it starts (%2 → %3).")
                   .arg(r + 1).arg(from->value()).arg(to->value());
      return QVector<MouthApplyRange>();
    }
    MouthApplyRange rg;
    rg.from    = from->value();
    rg.to      = to->value();
    rg.setName = set->currentData().toString();
    out.push_back(rg);
    if (targets) targets->push_back(target);
  }
  return out;
}

void ZtoryMouthApplyPopup::onApply() {
  QString why;
  QVector<int> targets;
  const QVector<MouthApplyRange> ranges = readRanges(&why, &targets);
  if (!why.isEmpty()) {
    m_note->setText(why);
    return;
  }
  if (ranges.isEmpty()) {
    m_note->setText(tr("Nothing to apply: add a stretch first."));
    return;
  }

  // One pass per mouths, in the order they first appear, inside ONE undo
  // block: ⌘Z takes away the whole lip sync just applied, as before.
  QVector<int> order;
  for (int t : targets)
    if (!order.contains(t)) order.push_back(t);

  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  const int col     = m_columnCombo->currentData().toInt();
  MouthApplyReport rep;
  TUndoManager::manager()->beginBlock();
  for (int t : order) {
    QVector<MouthApplyRange> mine;
    for (int i = 0; i < ranges.size(); i++)
      if (targets[i] == t) mine.push_back(ranges[i]);
    const MouthApplyReport one =
        ZtoryMouthApply::apply(scene, col, m_targets[t], mine);
    rep.written += one.written;
    rep.noMap += one.noMap;
    rep.poses += one.poses;
    rep.offStage += one.offStage;
    rep.noPhoneme += one.noPhoneme;
    rep.unknownShape += one.unknownShape;
    rep.noSet += one.noSet;
    rep.destinations += one.destinations;
    for (int c : one.conflicts)
      if (!rep.conflicts.contains(c)) rep.conflicts.push_back(c);
  }
  TUndoManager::manager()->endBlock();

  // Il resoconto resta nel popup invece di sparire in una finestra da chiudere:
  // se ci sono scontri l'utente deve poterli leggere mentre guarda l'xsheet.
  m_note->setText(rep.summary());
}

//============================================================================

OpenPopupCommandHandler<ZtoryMouthApplyPopup> openZtoryMouthApply(
    MI_ZtoryApplyMouths);
