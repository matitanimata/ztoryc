#pragma once

#include "tundo.h"
#include "ztorymodel.h"
#include "toonz/txshlevel.h"
#include "toonz/txshsoundcolumn.h"  // ColumnLevel

#include <QString>
#include <functional>
#include <memory>
#include <vector>

class StoryboardPanel;

// The first Board panel alive, or nullptr.  (Undo no longer needs one: the
// snapshot comes from the model, ztoryCaptureShotSnapshot below.)
//
// NOTE: ztoryanimatic.cpp and ztorymonitorpanel.cpp each carry their own static
// copy of this, written before there was a shared home for it.  They are
// identical; new callers should use this one rather than making a fourth.
StoryboardPanel *ztoryFindBoardPanel();

// Snapshot of a single shot's state for undo/redo.
// TXshLevelP keeps the child level alive even after the xsheet column is deleted.
struct ZtoryShotSnap {
    ShotData   data;
    TXshLevelP level;
    int        duration;  // net: without the rows exposed by a dissolve
};

// A command that cuts or joins shots moves ROWS of their sub-scenes from one
// shot to another: |rows| rows that were at |beforeRow| of the shot number
// |beforeShot| are at |afterRow| of |afterShot|.  The undo needs it to find the
// panel a text written after the command belongs to.
struct ZtoryRowsMove {
    int afterShot, afterRow, beforeShot, beforeRow, rows;
};

// UN livello audio, copiato PER VALORE.
//
// ⚠️ Non un puntatore al livello vivo. Era cosi' fino al 2026-09-23 e rendeva
// l'annullamento cieco: annullare o ripetere un'operazione sull'AUDIO
// (UndoAudioEdit -> TXshSoundColumn::assignLevels) distrugge i ColumnLevel
// della colonna e ne crea di nuovi. Da quel momento nessuno snapshot del Board
// ritrovava piu' i suoi livelli, saltava la colonna in silenzio, e il video
// tornava indietro lasciando l'audio dov'era. Misurato con una sonda: dopo un
// annulla del trascinamento audio (27 -> 40) tutti gli annulla video successivi
// «ripristinavano» 40 su 40.
//
// Con la copia, il ripristino ricostruisce la colonna com'era, qualunque cosa
// sia successa nel frattempo agli oggetti — compreso un segmento tagliato da
// una sovrapposizione, che torna intero.
struct ZtoryAudioLevelSnap {
    std::shared_ptr<const ColumnLevel> copy;
};

// Lo stato di una colonna sonora.
struct ZtoryAudioColSnap {
    int col = -1;
    std::vector<ZtoryAudioLevelSnap> levels;
};

// Lo stato del Board per undo/redo: gli shot, e le posizioni dell'audio.
//
// ⚠️ L'audio serve perche' con il **link audio-video** acceso un'operazione sul
// video sposta anche le colonne sonore (ZtoryAnimaticPanel::resequenceXsheet),
// e lo snapshot non lo sapeva: l'undo rimetteva a posto gli shot e lasciava
// l'audio dove l'operazione l'aveva portato. Segnalato da Franco il 2026-09-18
// facendo «Match Subscene Duration».
//
// ⚠️ E NON basta rifare lo spostamento al contrario: quando un segmento finisce
// sopra il precedente, la colonna **taglia** la coda del precedente
// (TXshSoundColumn::setLevelsVisibleStart). Quel taglio uno spostamento
// inverso non lo ripristina. Per questo qui si salva lo STATO, non il
// movimento — e lo si salva per valore (vedi ZtoryAudioLevelSnap).
//
// I metodi sotto esistono perche' quasi tutto il codice tratta lo snapshot come
// la sola lista di shot, ed e' giusto: l'audio riguarda solo l'undo.
struct ZtoryBoardSnap {
    std::vector<ZtoryShotSnap>     shots;
    std::vector<ZtoryAudioColSnap> audio;
    std::vector<ZtoryRowsMove>     moves;  // only in the snapshot taken BEFORE

    bool   empty() const { return shots.empty(); }
    void   clear()       { shots.clear(); audio.clear(); moves.clear(); }
    size_t size()  const { return shots.size(); }
    const ZtoryShotSnap &operator[](size_t i) const { return shots[i]; }
};

// Legge dallo xsheet principale la posizione di ogni livello audio.
std::vector<ZtoryAudioColSnap> ztoryCaptureAudioSnap();
// Ricostruisce quelle colonne sonore com'erano.
void ztoryRestoreAudioSnap(const std::vector<ZtoryAudioColSnap> &snap);
// Vero se le due fotografie dell'audio differiscono, cioe' se l'operazione ha
// davvero mosso il suono. Undo e redo toccano l'audio SOLO in quel caso: cosi'
// un'operazione che non c'entra niente con l'audio non se lo trascina dietro.
bool ztoryAudioSnapDiffers(const std::vector<ZtoryAudioColSnap> &a,
                           const std::vector<ZtoryAudioColSnap> &b);

// The undo snapshot of the shots, taken from the MODEL (step 6, Franco
// 2026-10-07): an operation made with no Board alive — the Animatic in a
// Cutout workflow — can be undone too.  Restore puts the shot columns and the
// shots' data back, then the Boards rebuild (ZtoryModel::shotsRestored).
ZtoryBoardSnap ztoryCaptureShotSnapshot();
void ztoryRestoreShotSnapshot(const ZtoryBoardSnap &snap);

// A text typed in the shot's own fields, the lip sync's dialogue and a light
// are not steps of the undo: what was written after a command has to survive
// its undo and its redo.  |left| is how the command (or its undo) left the
// panels, |now| how they are: every text and light that differs goes into
// |target|, in the panel that starts at that row or in the one covering it.
// |rowInTarget| (optional) gives the row in |target|, or -1 for none.
void ztoryKeepLaterPanelData(const std::vector<PanelData> &left,
                             const std::vector<PanelData> &now,
                             std::vector<PanelData> &target,
                             const std::function<int(int)> &rowInTarget = {});
// The same for every shot of the model, following the rows the command moved.
void ztoryKeepLaterEdits(const ZtoryBoardSnap &left, ZtoryBoardSnap &target,
                         const std::vector<ZtoryRowsMove> &moves, bool undoing);

// Generic undo item for Board CRUD operations.
// Stores full before/after snapshots and calls restoreFromSnapshot on undo/redo.
class UndoBoardState final : public TUndo {
    QString                    m_label;
    ZtoryBoardSnap             m_before;
    ZtoryBoardSnap             m_after;
    // Levels pulled out of the scene cast because the deleted shots were their
    // last users.  The smart pointers keep them alive while this undo lives, so
    // undo() can put them back and the snapshots' level pointers stay valid.
    std::vector<TXshLevelP>    m_removedLevels;
    // The opposite: levels the operation CREATED (Add's empty sub-scene).
    // Undo takes them out of the cast — left there, every Add + ⌘Z left an
    // orphan sub-scene in the scene (review 0.17, M8) — and redo puts them
    // back; the smart pointers keep them alive in between.
    std::vector<TXshLevelP>    m_addedLevels;
public:
    // `panel` is no longer needed (the model restores, step 6); kept so the
    // call sites stay as they were.  It may be null.
    UndoBoardState(StoryboardPanel * /*panel*/, const QString &label,
                   ZtoryBoardSnap before,
                   ZtoryBoardSnap after,
                   std::vector<TXshLevelP> removedLevels = {},
                   std::vector<TXshLevelP> addedLevels   = {})
        : m_label(label)
        , m_before(std::move(before)), m_after(std::move(after))
        , m_removedLevels(std::move(removedLevels))
        , m_addedLevels(std::move(addedLevels)) {}

    void    undo() const override;
    void    redo() const override;
    int     getSize() const override { return sizeof(*this); }
    QString getHistoryString() override { return m_label; }
};
