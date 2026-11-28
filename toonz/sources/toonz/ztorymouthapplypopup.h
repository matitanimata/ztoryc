#pragma once

//============================================================================
// ZtoryMouthApplyPopup — «da questo fotogramma a questo, usa questo set».
//
// La forma e' quella chiesta da Franco (2026-08-16): una tabella di TRATTI,
// non una scelta sola. Il motivo e' che durante la stessa battuta il
// personaggio puo' girarsi o cambiare espressione, e allora il set cambia a
// meta' frase — una scelta unica per battuta sarebbe sbagliata proprio nei
// casi che contano.
//
// All'apertura propone UNA riga sola, tutto l'intervallo col primo set: chi
// non deve cambiare niente fa un clic, chi deve spezza. Il costo lo paga solo
// chi ha il caso complicato.
//============================================================================

#include "ztorymouthapply.h"

#include "toonzqt/dvdialog.h"

#include <QVector>

class QComboBox;
class QLabel;
class QPushButton;
class QTableWidget;

class ZtoryMouthApplyPopup final : public DVGui::Dialog {
  Q_OBJECT

public:
  ZtoryMouthApplyPopup();

protected:
  void showEvent(QShowEvent *) override;
  //! Clicking into a row's spin box or set list selects that row, so the
  //! «Mouths» list shows — and changes — the mouths of the row being edited.
  bool eventFilter(QObject *obj, QEvent *e) override;

private slots:
  void onTargetChanged(int);
  void onAddRange();
  void onRemoveRange();
  void onApply();

private:
  //! Riempie la tabella con una riga sola che copre tutta la colonna.
  void resetRanges();
  //! Sceglie il bersaglio che corrisponde alla colonna scelta, quando i
  //! nomi lo permettono. Se non corrisponde niente, non indovina.
  void pairColumnWithTarget();
  //! I tratti scritti nella tabella, scartando quelli senza senso.
  //! \p targets receives, for each range returned, the mouths it uses.
  QVector<MouthApplyRange> readRanges(QString *why,
                                      QVector<int> *targets) const;
  //! The list of the sets of \p target, with \p current selected.
  QComboBox *makeSetCombo(int target, const QString &current) const;

  // ── EVERY STRETCH HAS ITS OWN MOUTHS ─────────────────────────────────────
  // Franco, 2026-11-28: a character talks front-on up to frame 27 and in
  // profile from 28, and the profile mouths are ANOTHER level. With one
  // «Mouths» choice for the whole table, changing it for the new stretch
  // changed it for the old one too. So each row keeps its own, and the list
  // above edits only the row selected.
  //! Gives row \p row the mouths \p target and rebuilds its list of sets,
  //! keeping the set chosen when the new mouths have one of that name.
  void setRowTarget(int row, int target);
  //! The mouths of row \p row (an index into m_targets), or -1.
  int rowTarget(int row) const;
  //! The row the «Mouths» list is editing: the selected one, else the last.
  int editedRow() const;
  //! Shows the mouths of row \p row in the lists above, without changing it.
  void showRowTarget(int row);
  //! Adds a row; \p from / \p to of 0 leave the spin boxes at their minimum.
  int insertRangeRow(int from, int to);
  //! True while the lists are being moved to show a row: not a user choice.
  bool m_showingRow = false;

  //! The character first, then only its mouths (MouthCharacters).
  QComboBox    *m_characterCombo = nullptr;
  QLabel       *m_characterLabel = nullptr;
  QComboBox    *m_targetCombo = nullptr;
  QComboBox    *m_columnCombo = nullptr;
  QTableWidget *m_table       = nullptr;
  QPushButton  *m_addBt       = nullptr;
  QPushButton  *m_removeBt    = nullptr;
  QPushButton  *m_applyBt     = nullptr;
  QLabel       *m_note        = nullptr;

  QVector<MouthApplyTarget> m_targets;
  MouthCharacters m_characters;
  //! The target the «Mouths» list has selected (an index into m_targets), -1.
  int currentTarget() const;
  //! The «Mouths» list for the character chosen; selects \p target if listed.
  void fillTargets(int target = -1);
  //! L'utente ha scelto il bersaglio a mano: da quel momento l'accoppiamento
  //! automatico non ci mette piu' becco.
  //!
  //! Serve davvero: se la scena del personaggio ha un nome che non corrisponde
  //! (un refuso, o una convenzione diversa) l'unica strada e' accoppiare a
  //! mano — e un automatismo che poi te la rovescia al primo cambio di colonna
  //! renderebbe la scelta manuale inutilizzabile (Franco, 2026-08-16).
  bool m_targetChosenByHand = false;
  //! Vero mentre e' l'accoppiamento a muovere la tendina, per non
  //! scambiare la propria scrittura per una scelta dell'utente.
  bool m_pairing = false;
  QVector<int>              m_phonemeCols;
};
