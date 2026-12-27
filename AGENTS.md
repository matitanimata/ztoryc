# Ztoryc — AI Agent Rules

> This file is read automatically by Claude Code, Codex, Cursor, Copilot, and Windsurf.
> The canonical copy lives in `~/ZtorYc/AGENTS.md`; the repo copy is kept identical
> at «sessione chiusa».
> In the code repo `CLAUDE.md` is a one-line file, `@AGENTS.md`, that makes Claude Code
> import the repo's `AGENTS.md` (decided by Franco on 2026-09-25). It used to be a
> symlink to an ABSOLUTE path on Franco's Mac: broken on every other clone, and a plain
> text file on Windows.

> ⚠️ **Qui c'e' solo Ztoryc.** Le regole della macchina — dischi, Anymatix e i
> modelli, Kitsu, `git add -A`, i symlink a Drive, come si parla con Franco —
> stanno in **`~/.claude/CLAUDE.md`**, che viene caricato in ogni sessione
> qualunque sia la cartella. **Non riscriverle qui**: erano in due posti e ne
> abbiamo gia' visto il costo con `PR_CANDIDATES_SHARE_EN.md` (due file che si
> scollano, e nessuno dei due e' piu' la fonte di verita').
>
> Gli **altri progetti si aprono nella loro cartella**, non da qui:
> Puppetoonz in `tahoma2d-workspace/puppetoonz`, filorosso in
> `/Volumes/ZioSam/WIP/filorosso`, il video musicale «un anno di te» in `WIP/`.
> Ognuno ha il suo `CLAUDE.md` e il suo «sessione chiusa». La mappa completa,
> con gli incroci e chi ne e' il padrone, e' in `~/.claude/CLAUDE.md`.

-----

## Project Overview

Ztoryc is a fork of Tahoma2D 1.6.0 that adds an integrated storyboard and animatic
pipeline for 2D animation pre-production. It is the first open-source storyboard tool
designed to work natively inside an animation application.

- **Repository:** https://github.com/matitanimata/ztoryc
- **Base:** Tahoma2D 1.6.0 (BSD 3-Clause License, come le aggiunte di Ztoryc: vedi `LICENSE.txt`)
- **Code workspace (Claude Code):** `/Volumes/ZioSam/tahoma2d-workspace/tahoma2d`
- **Code backup (Cowork):** `~/ZtorYc/tahoma2d-workspace_local/tahoma2d`
- **Planning docs:** `~/ZtorYc/` (AGENTS.md, **ROADMAP_1.0.md**, CHANGELOG.md, ANIMATIC_TASKS.md, DESIGN.md)
- **Language:** C++17, Qt5
- **Build system:** CMake + Ninja

-----

## Folder Structure

```
~/ZtorYc/
├── AGENTS.md                    ← questo file (canonical)
├── CHANGELOG.md                 ← symlink → Google Drive/Ztoryc/CHANGELOG.md
├── ANIMATIC_TASKS.md            ← symlink → Google Drive/Ztoryc/ANIMATIC_TASKS.md
├── ROADMAP_1.0.md               ← PRIORITA' per categoria (P1/P2/P3) — si legge per prima
├── PIANO_TUTORIAL.md            ← i video tutorial, in ordine
├── PIANO_STUDIO_CODICE.md       ← symlink → Drive: Franco impara a leggere il codice (binario A/B)
├── DESIGN.md                    ← specifica funzionale (marzo)
├── DESIGN_production_tracker.md ← tracker, fasi A-E
├── DESIGN_export_to_ai.md       ← pipeline export-to-AI (tre macchine, sette passi)
├── DESIGN_ztoryc_mcp.md         ← proposta MCP di Ztoryc (1.x): strumenti, tappe, decisioni aperte
├── UPSTREAM_PR_CANDIDATES.md    ← symlink → Drive: correzioni da proporre a Tahoma/OT
├── OPENTOONZ_PORT_CANDIDATES.md ← symlink → Drive: cosa portare da OpenToonz
├── ARCHIVIO/                    ← documenti superati (riordino del 2026-09-24):
│                                  «copia», note di rilascio vecchie, lavoro di marzo,
│                                  confronto SBP di marzo (riassunto nella ROADMAP)
├── tahoma2d-workspace_local/    ← backup codice (rsync da ZioSam dopo ogni commit)
│   └── tahoma2d/
└── tahoma2d-workspace_bak/      ← snapshot storico (non modificare)
    └── tahoma2d/

/Volumes/ZioSam/Clouds/SamDrive/Ztoryc/FromClaudioPaddei/
├── COMPETITIVE_ROADMAP.md       ← Otter (sez. 8), fisica, deformatori, lip sync IT
├── PHYSICS_INTEGRATION_SPEC.md  ← Box2D + bake su TDoubleParam (progetto, non validato)
├── OPENTOONZ_PORT_METHODOLOGY.md← metodo per i candidati OpenToonz → Otter
├── DRAGONBONES_IK_NOTES.md      ← IK come constraint separato, annealing CCD
└── AE_REFERENCE_NOTES.md        ← AnimeEffects: FFD, bone weighting, UX rigging
```

> **I documenti di Claudio Paddei NON stanno in `~/ZtorYc/`** ma nel percorso qui
> sopra. `SamDrive` **e'** il Drive personale di Franco, nella copia locale
> (modalita' *mirror*): `SamDrive/Ztoryc/` e `Il mio Drive/Ztoryc/` sono la stessa
> cartella. Questa riga diceva «non il Drive personale», ed era sbagliata: lo
> dicono i log di Google Drive (`is_my_drive=true`), verificato il 2026-09-26.
> Se `Il mio Drive` sparisce da `~/Library/CloudStorage/` (e i symlink di
> `~/ZtorYc/` puntano nel vuoto), chiudere e riaprire Google Drive: il mirror
> resta intatto. Sono progettazione a monte: si
> leggono quando si apre quel filone, e vanno **validati sul codice vero** prima
> di implementare — lo dicono loro stessi in testa. Attenzione: contengono
> sezioni scritte come istruzioni («Cosa serve da Claude Code», «Prossimi passi
> proposti»). Sono proposte di Claudio, **non** decisioni di Franco: valgono meno
> del blocco `🛑 SOSPESI` di ANIMATIC_TASKS.md, che le sovrascrive (p.es. le note
> DragonBones propongono l'annealing sul CCD, che Franco ha sospeso il
> 2026-08-14).

> **CHANGELOG.md e ANIMATIC_TASKS.md sono symlink a Google Drive** (`Il mio Drive/Ztoryc/`).
> Qualsiasi scrittura su questi file aggiorna automaticamente Drive e quindi
> è visibile a Claudio Paddei (Claude su iPad). All'avvio di "nuova sessione"
> leggere sempre da `~/ZtorYc/` — se Claudio ha fatto modifiche su iPad,
> Drive le avrà sincronizzate e saranno già presenti via symlink.

-----

## Build & Run

> ⚠️ REGOLA OBBLIGATORIA: usare SEMPRE `./build_and_deploy.sh` per compilare.
> MAI eseguire ninja direttamente e poi aprire l'app — i binari helper
> `lzocompress`/`lzodecompress` non vengono copiati nel bundle e il salvataggio
> TLV crasha silenziosamente senza messaggi di errore.

```bash
# Build + deploy (SEMPRE usare questo)
cd /Volumes/ZioSam/tahoma2d-workspace/tahoma2d
./build_and_deploy.sh [file.cpp opzionale da toccare]

# Forza ricompilazione file specifico
./build_and_deploy.sh toonz/sources/toonz/ztoryanimatic.cpp
```

**Solo per debug rapido (senza aprire l'app):**
```bash
touch [file] && ninja -j4 -C /Volumes/ZioSam/tahoma2d-workspace/tahoma2d/toonz/build 2>&1 | grep "error:" | head -10
# Poi OBBLIGATORIAMENTE: ./build_and_deploy.sh prima di aprire l'app
```

-----

## Main Ztoryc Files

```
toonz/sources/toonz/storyboardpanel.h/.cpp   — Board room, shot grid UI
toonz/sources/toonz/ztorymodel.h/.cpp        — Singleton data model
toonz/sources/toonz/ztoryanimatic.h/.cpp     — Animatic panel + viewer
toonz/sources/toonz/ztorybackpanel.h/.cpp    — Back to storyboard button
```

-----

## Architecture

### Core Concept

- Main xsheet = one column per shot
- Each shot = a sub-scene (subxsheet)
- Metadata saved in `.ztoryc` XML file alongside `.tnz`

### Key Classes

- `ZtoryModel` — singleton, owns `std::vector<ShotData>`
- `StoryboardPanel` — BOARD room, shot grid
- `ZtoryAnimaticPanel` — ANIMATIC room, NLE-style timeline
- `ZtoryAnimaticViewer` — inherits `BaseViewerPanel`, `m_alwaysMainXsheet=true`
- `ZtoryAnimaticTrack` — shot blocks, zoom, ripple edit
- `ZtoryAnimaticRuler` — time ruler

### Important Rules

- Shot duration = cells in main xsheet from `getRange()` (including empty/red cells)
- In/Out markers = play range inside sub-scene, NOT animatic duration
- Audio = main xsheet only, never in sub-scenes
- Camera = edited inside sub-scene only, not from animatic
- Thumbnail refresh = on `frameSwitched` with 1000ms debounce, NOT on `xsheetChanged`
- Copy = shared instance | Clone = fully independent sub-scene

### Board ↔ Animatic sync — REGOLA CRITICA

**Non emettere mai `shotAdded` o `shotRemovedAt` dopo `resequenceXsheet()` nelle
funzioni dell'Animatic.** Causa sempre un double-update nel Board:

```
resequenceXsheet()
  → emit modelReset()
    → StoryboardPanel::onModelResequenced()   ← Board già sincronizzato qui
      → refreshFromScene()  (quando xsheet count ≠ m_shots.size())

[poi]
emit shotAdded(col)
  → onShotInserted()  ← INSERISCE UN ALTRO SHOT → Board ha 1 di troppo ✗

emit shotRemovedAt(col)
  → onShotRemovedAt()  ← RIMUOVE UN ALTRO SHOT → Board ha 1 di meno ✗
```

**Il Board si sincronizza esclusivamente via `onModelResequenced()`** che usa il
conteggio reale delle colonne child-level nell'xsheet come ground truth
(NON `ZtoryModel::m_shots.size()` che può essere stale).

Funzioni Animatic già corrette (non toccare):
- `onRazorRequested()` — nessun emit post-resequence
- `onAddShot()` — nessun emit post-resequence
- `onMergeWithNext()` — nessun emit post-resequence
- `onMergeShots()` — nessun emit post-resequence

### Shared clipboard / selection — REGOLA

- `ZtoryModel::m_sharedClip` — sorgente unica per clipboard Board↔Animatic
- `ZtoryModel::m_sharedSelection` — xsheet columns selezionate, last-panel-wins
- Lo shared clip ha **sempre priorità** su `m_clipboard` locale del Board
- Board scrive shared clip in `onCopyShot/onCutShot/onCloneShot`
- Board scrive shared selection in `onPanelClicked`
- Animatic scrive shared selection su `selectionChanged` signal del track

-----

## Coding Conventions

### General

- Follow existing Tahoma2D code style
- C++17, Qt5 signals/slots
- Use descriptive names — no obscure abbreviations
- Keep functions focused and under ~50 lines; split if longer
- Add a comment explaining *why*, not *what*, for non-obvious logic

### File Editing on macOS (zsh)

**CRITICAL:** Always use Python scripts in `/tmp/` for file modifications.
Never use heredoc with special characters in zsh — it causes encoding issues.

```bash
# CORRECT way to edit files
cat > /tmp/fix_something.py << 'PYEOF'
fname = '/Volumes/ZioSam/.../file.cpp'
content = open(fname).read()
old = """exact text to replace"""
new = """replacement text"""
if old in content:
    open(fname, 'w').write(content.replace(old, new))
    print('Done')
else:
    print('ERROR - text not found')
PYEOF
python3 /tmp/fix_something.py
```

### Before Modifying Any File

Always verify the exact text exists first:

```bash
grep -n "text to find" path/to/file.cpp
```

### Qt Signals/Slots

Use new-style connect syntax where possible:

```cpp
connect(source, &SourceClass::signal, this, &ThisClass::slot);
```

Use old-style SIGNAL/SLOT macros only when connecting to existing Tahoma2D code
that uses them.

### Headers

- Include guards: `#pragma once`
- Group includes: Ztoryc → Tahoma2D → Qt → std

-----

## Tahoma2D Integration Rules

### Do NOT modify these classes without strong reason:

- `TXshSoundColumn` — audio data (read only from Ztoryc)
- `TFrameHandle` — global frame handle (create separate instance for animatic)
- `BaseViewerPanel` — viewer base class
- `TApp` — application singleton

### Reuse existing Tahoma2D functionality:

- Audio waveform: `soundLevel->getValueAtPixel(orientation, pixel, minmax)`
- Delete column: `ColumnCmd::deleteColumn(col)`
- Clone sub-scene: `cloneChildToPosition()`
- Save sub-scene: `IoCmd::saveScene(SAVE_SUBXSHEET)` — do NOT use `SILENTLY_OVERWRITE`
- Open/close sub-scene: `ztoryOpenSubXsheet()` / `ztoryCloseSubXsheet(int)`
- Resequence: `resequenceXsheet()` — call after any duration/order change

### Audio columns

```cpp
// Iterate all sound columns in main xsheet
TXsheet *xsh = TApp::instance()->getCurrentXsheet()->getXsheet();
for (int col = 0; col < xsh->getColumnCount(); col++) {
    TXshSoundColumn *sc = xsh->getColumn(col)->getSoundColumn();
    if (!sc) continue;
    // use sc
}
```

-----

## Before Submitting a PR to Tahoma2D

1. Run clang-format:

```bash
cd toonz/sources && ./beautification.sh
```

2. Verify no regressions in the modified area
3. PR candidates — la lista vive in **`~/ZtorYc/UPSTREAM_PR_CANDIDATES.md`**
   (symlink a Drive, copia anche in repo). Consultarla solo quando si prepara
   davvero una PR: non serve al lavoro quotidiano.

   > ⚠️ **Quando emerge un nuovo candidato PR, aggiungerlo LI', non qui, SUBITO.**
   > `UPSTREAM_PR_CANDIDATES.md` e' la **fonte di verita'** e va tenuto aggiornato
   > in tempo reale, non a fine sessione.
   > Un fix e' candidato upstream se tocca file core condivisi con
   > Tahoma2D/OpenToonz (cioe' fuori dai file Ztoryc: storyboardpanel, ztorymodel,
   > ztoryanimatic, ztorybackpanel). Scrivere: sintomo, file e riga, causa root,
   > fix applicato, commit, e se e' stato **verificato su Tahoma2D stock** o solo
   > diagnosticato. Segnalarlo anche nel CHANGELOG della sessione.
   >
   > **UN FILE SOLO, e in INGLESE** (dal 2026-08-19). `UPSTREAM_PR_CANDIDATES.md`
   > ha una **Parte 1 discorsiva** (cos'e' la lista, quanto e' certa ogni voce, da
   > dove conviene cominciare) e una **Parte 2 tecnica** (correzioni, funzionalita'
   > portabili, funzionalita' esclusive di Ztoryc, come si prepara una PR). E' sia
   > la lista di lavoro sia il documento che si passa a chi da' una mano da fuori.
   > `PR_CANDIDATES_SHARE_EN.md` e' **ritirato**: contiene solo un rimando.
   >
   > Perche' erano due e ora sono uno: si erano scollati male — il file «fonte di
   > verita'» aveva 3 voci (solo quelle emerse da agosto), quello «derivato» ne
   > aveva 32 (tutto lo storico). Cioe' nessuno dei due era la fonte di verita', ed
   > e' esattamente il difetto che avere una fonte di verita' dovrebbe impedire.
   >
   > **Le funzionalita' si dividono su UNA domanda:** serve il sidecar `.ztoryc`
   > per esistere? Se si', § 2.3, e non e' proponibile. Se no, § 2.2.
   > **E si segna quanto sono assestate** — 🟢 consolidata, 🟡 recente, 🔴 in
   > lavorazione. Il 🔴 non parla di qualita' ma di TEMPI: proporre una cosa a
   > monte ne congela l'interfaccia, e congelarne una che si sta ancora muovendo
   > la trasforma in un peso per tutti (indicazione di Franco, 2026-08-19: ZtoRig
   > e' in pausa con due difetti aperti, e chi legge deve saperlo).

-----

## Rooms & Workflow

| Room       | Purpose               | Key panels                               |
|------------|-----------------------|------------------------------------------|
| BOARD      | Storyboard drawing    | StoryboardPanel (shot grid)              |
| SHOTEDITOR | Pose/layout/animation | StoryStrip + ComboViewer + dual timeline |
| ANIMATIC   | Timing + audio        | ZtoryAnimaticPanel (viewer + track)      |

-----

## Known Bugs (do not regress)

Nessuno aperto.

> ✅ Chiusi e verificati da Franco il 2026-08-17:
> - **pannello non rimosso alla cancellazione di un disegno**
>   (`detectAndUpdatePanels` non gestiva la rimozione);
> - **pannelli mancanti all'apertura della scena** (`refreshFromScene` non li
>   caricava tutti) — era rimasto marcato «da verificare» perche' Franco
>   credeva fosse risolto ma non l'aveva ancora provato. Provato: risolto.

-----

## Session Workflow (Claude Code)

### Trigger: "nuova sessione"

When the user says **"nuova sessione"** (with or without additional text), automatically:
1. Read `~/ZtorYc/AGENTS.md` (this file) for rules and architecture
2. Read `~/ZtorYc/CHANGELOG.md` for context — **ONLY the first 60 lines** (recent sessions)
3. Read **`~/ZtorYc/ROADMAP_1.0.md`** (priorita' e filoni) and, in
   `~/ZtorYc/ANIMATIC_TASKS.md`, **the `🛑 SOSPESI PER DECISIONE DI FRANCO`
   block, which is now near the top** (riordino del 2026-09-24: il file tiene
   SOLO il lavoro vivo, per categoria; il chiuso e' in
   `ANIMATIC_TASKS_ARCHIVE_2026-09.md`). Il vecchio `## Priority Order` non
   esiste piu'.
   *(Testo precedente, per memoria:)* leggere a partire da `## Priority Order`,
   e per primo il blocco SOSPESI che stava subito sotto quel titolo. Le voci elencate li' sono ancora scritte come
   aperte piu' in basso nel file, ma Franco ha deciso di lasciarle stare:
   riproporgliele gli fa perdere tempo.
   (L'istruzione precedente diceva «le ultime ~40 righe»: era sbagliata, il
   Priority Order NON e' in fondo al file — seguono centinaia di righe. Una
   sessione che leggeva la coda si perdeva tutto.)
   I dettagli di un task si leggono solo quando lo si sta per implementare.
3b. **Review aperte** (regola del 2026-09-25): leggere l'ultimo report in
   `~/ZtorYc/reviews/` (i due file piu' recenti, `*_license.md` e `*_reviewer.md`).
   Se ci sono punti **BLOCCANTI** ancora aperti, proporli PER PRIMI, prima del
   lavoro nuovo.
4. Report briefly: last session summary + what you'll work on today (starting from
   the highest-priority pending task in ANIMATIC_TASKS.md)

> ⚠️ **Quando Franco decide di NON fare una cosa, si scrive.** Vale quanto
> scrivere cosa si e' fatto. Le decisioni di sospendere vivono nella
> conversazione e muoiono con lei: se non finiscono nel blocco `🛑 SOSPESI` la
> sessione dopo le ripropone, e la colpa e' della lista, non sua. Successo il
> 2026-08-14 con i crash e le scene vecchie.

This keeps startup token cost low. Do NOT read full ANIMATIC_TASKS.md upfront.

> **IMPORTANTE:** il trigger "nuova sessione" funziona SOLO se Claude Code ha già letto
> questo file all'avvio (cioè se è aperto nella directory del progetto con CLAUDE.md presente).
> Se il contesto non viene trovato, usare questo messaggio esplicito come primo messaggio:
>
> ```
> nuova sessione — leggi ~/ZtorYc/AGENTS.md, le prime 60 righe di ~/ZtorYc/CHANGELOG.md,
> e la sezione "Priority Order" di ~/ZtorYc/ANIMATIC_TASKS.md. Poi fammi un recap.
> ```

### Chi decide quando fermarsi — REGOLA (Franco, 2026-07-27)

**Vai avanti finché non ti ferma Franco.** Non proporre di chiudere, non
suggerire di rimandare a domani, non fermarti «perché è tardi» o «perché la
cosa è delicata». Le sue parole: *«sono io quello che si stanca essendo umano,
per cui vai tranquillo finché non ti dico io basta»*.

Questo **non** significa lavorare alla cieca:
- Se una modifica è rischiosa, **dillo e proponi come ridurre il rischio** —
  ma poi procedi, non usarlo come motivo per fermarti.
- Se servono decisioni che solo lui può prendere (semantica, priorità, quale
  comportamento è quello giusto), **chiedi** — quello resta giusto.
- Se hai un dubbio sui **margini di contesto**, **chiediglielo**: lui guarda il
  pannello e ti dice i numeri veri. Non dedurli e non annunciare percentuali
  inventate (già successo: annunciato 60-70% mentre il pannello segnava 31%).

La finestra è da **1M token**: le vecchie soglie tarate su 200k non valgono più.
Nessun allarme prima di **700-800k**, e comunque la decisione di chiudere è sua.

Vale anche la sua indicazione complementare: **se controlli una cosa e non trovi
errori evidenti, non intervenire** — riferire e fermare la modifica, non «già che
ci sono» sistemare.

### Riordinare quello che si tocca — REGOLA (Franco, 2026-09-26)

Quando si mette mano a una parte di codice, a fine lavoro si lancia **`ztoryc-reviewer` in
modalità «debito»** sui file toccati, per intero e non solo sul diff. Resta in sola lettura:
propone. Le correzioni **piccole e sicure** si fanno subito, nella stessa sessione, con la
spiegazione del diff a Franco e il suo collaudo; quelle **grosse** diventano una voce in
ANIMATIC_TASKS. Niente riscritture complete: e' il riordino continuo per priorita' deciso il
26/09 (prima i dati, poi i formati congelati, poi i moduli toccati dalle funzioni nuove).

### Spiegare il diff a Franco — REGOLA (Franco, 2026-09-26)

E' il «binario A» di `~/ZtorYc/PIANO_STUDIO_CODICE.md`: Franco impara a leggere il
codice senza togliere tempo al suo mestiere, dentro il lavoro che si fa gia'.

- **Dopo ogni correzione o funzione, prima del commit:** spiegare il diff in
  **cinque righe al massimo**, in italiano semplice, con accanto a ogni frase il
  `file:riga` vero (o la riga di codice citata). Niente spiegazione senza la riga:
  e' la regola «chiedi la riga» del piano, e vale anche quando Franco non la chiede.
- **Non allungare la sessione:** se Franco dice «vai», si passa oltre. Lo scopo e'
  abituarlo a vedere il codice, non fargli lezione.

---

### Trigger: "sessione chiusa"

When the user says **"sessione chiusa"**, automatically:

0. **Riconciliare `ANIMATIC_TASKS.md`** (regola del 2026-09-24): ogni voce
   chiusa, collaudata o decisa in questa sessione va SPOSTATA nell'archivio
   (`ANIMATIC_TASKS_ARCHIVE_2026-09.md`) con commit e data, e la ROADMAP
   aggiornata. Una voce, un posto solo. E' il passo che mancava: senza, il
   file si riempie di voci «aperte» chiuse da settimane.

0b. **Review di sessione** (regola del 2026-09-25), PRIMA di commit e push:
   eseguire i subagent **`ztoryc-reviewer`** e **`license-guard`**
   (`.claude/agents/`) sulle modifiche della sessione. Salvare i report in
   `~/ZtorYc/reviews/AAAA-MM-GG_reviewer.md` e `~/ZtorYc/reviews/AAAA-MM-GG_license.md`
   (scrivendo con `cat >`, come per gli altri file su Drive).
   - Se `license-guard` chiude con **BLOCCATO**: **non fare push**, riportare a
     Franco e fermarsi.
   - I punti bloccanti di `ztoryc-reviewer` si riportano a Franco: decide lui se
     correggere subito o rimandare (e in quel caso si scrive nel report).
   - Il pre-push (`.githooks/pre-push`) confronta comunque le righe aggiunte con i
     progetti elencati in `tools/license_check/repos.txt`: e' la rete di sicurezza
     deterministica, non sostituisce la review. Una corrispondenza ferma il push.
     Se stampa che il confronto **non** e' stato eseguito (funziona solo sul Mac,
     con ZioSam collegato), il push passa lo stesso: va detto a Franco e scritto
     nel report. SCANOSS e' sospeso (dal 2026-12-23 non ci si conta piu'): l'hook
     lo chiama ancora, nel caso torni.
   - **Un punto per Franco** (regola del 2026-09-26, binario A del piano di
     studio): dal report di `ztoryc-reviewer` proporgli **un** punto da
     controllare con i suoi occhi — il `file:riga` e la domanda a cui rispondere
     («il pulsante predefinito qui e' quello sicuro?»). Scegliere un punto
     leggibile, non il piu' tecnico. Se non ha tempo, si salta senza insistere.

1. **Update `~/ZtorYc/CHANGELOG.md`** — prepend a new entry:
   ```
   ## [YYYY-MM-DD] — title
   ### Fixed / Added / Modified / Upstream candidates / Notes
   ```

   > ⚠️ **MAI usare `mv` (o `>` diretto) per riscrivere CHANGELOG.md,
   > ANIMATIC_TASKS.md o UPSTREAM_PR_CANDIDATES.md: sono SYMLINK a Drive.**
   > `mv file symlink` sostituisce il symlink con un file normale, e da quel
   > momento le scritture restano locali — Drive (e quindi Claudio su iPad) non
   > vede piu' nulla, in silenzio. Successo davvero il 2026-07-20.
   > Per prependere in sicurezza scrivere ATTRAVERSO il symlink:
   > ```bash
   > cat nuova_entry.md ~/ZtorYc/CHANGELOG.md > /tmp/cl.md
   > cat /tmp/cl.md > ~/ZtorYc/CHANGELOG.md   # `cat >` scrive nel target, `mv` no
   > ```
   > Verificare dopo: `ls -la ~/ZtorYc/CHANGELOG.md` deve mostrare `->` a Drive.

2. **Commit and push:**
   ```bash
   cd /Volumes/ZioSam/tahoma2d-workspace/tahoma2d
   git status                       # PRIMA: guardare cosa c'e'
   git add <file> <file> ...        # i file UNO A UNO, mai -A
   git commit -m "descrizione sintetica"
   git push origin master   # SEMPRE esplicito: il branch traccia upstream
                            # (Tahoma2D, push DISABLED). `git push` semplice
                            # fallirebbe silenziosamente. Origin = fork Ztoryc.
   ```

   > ⚠️ **MAI `git add -A` in questo repo** (regola di Franco, 2026-08-14).
   > La directory di build **e' la radice del repo**: ogni compilazione lascia
   > file modificati sparsi nell'albero, e `-A` se li porta dentro in silenzio.
   > E' gia' successo due volte con danni diversi:
   > - `354d6f020` (togliere il core IK) si e' portato dentro un
   >   `AutogenInfo.json` della build di QXlsx;
   > - il 2026-07-04 sono finiti nel repo **pubblico** dei draft privati
   >   (sponsor, manuale, corso).
   >
   > Il `.gitignore` copre le directory di build note, ma **e' un elenco che si
   > riempie a mano**: ogni nuovo target CMake crea una directory nuova alla
   > radice che nessuno ha ancora ignorato — e' esattamente cosi' che e' entrata
   > `qxlsx/`. Aggiungere i file esplicitamente e' l'unica difesa che non
   > dipende dal fatto che qualcuno si sia ricordato di aggiornare l'elenco.

   > ⚠️ **MAI usare `git push` senza argomenti.** Il branch `master` traccia
   > `upstream/master` (tahoma2d/tahoma2d) per poter confrontare le differenze,
   > ma `upstream` ha push URL = `DISABLED`. Usare sempre `git push origin master`
   > per pushare sul fork Ztoryc (`matitanimata/ztoryc`). Verificare l'esito:
   > deve stampare `... master -> master`, non un errore `DISABLED`.

3. **Sync code to local backup:**
   ```bash
   rsync -av --delete \
     /Volumes/ZioSam/tahoma2d-workspace/tahoma2d/ \
     ~/ZtorYc/tahoma2d-workspace_local/tahoma2d/
   ```

4. **Copy planning docs back to repo** (keep them in git history):
   ```bash
   cp ~/ZtorYc/CHANGELOG.md /Volumes/ZioSam/tahoma2d-workspace/tahoma2d/CHANGELOG.md
   cp ~/ZtorYc/ANIMATIC_TASKS.md /Volumes/ZioSam/tahoma2d-workspace/tahoma2d/ANIMATIC_TASKS.md
   cp ~/ZtorYc/AGENTS.md /Volumes/ZioSam/tahoma2d-workspace/tahoma2d/AGENTS.md
   ```
   > CHANGELOG.md e ANIMATIC_TASKS.md sono symlink a Google Drive — il `cp` qui
   > legge da Drive e scrive nel repo. Drive è già aggiornato automaticamente
   > da ogni scrittura via `~/ZtorYc/`. Non serve un passo separato per Drive.

   > ⚠️ **PRIMA di questo `cp`, guardare se i documenti sono stati modificati da
   > un'altra macchina.** Il `cp` va **Drive → repo**: se nel frattempo qualcuno
   > ha committato una modifica a `CHANGELOG.md` o `ANIMATIC_TASKS.md` **dal
   > repo** (tipicamente la macchina **Windows**, dove sono file normali e non
   > symlink), questo passo gliela **cancella in silenzio** — Drive non l'ha mai
   > vista, quindi la sovrascrive con la versione vecchia.
   >
   > Controllo, prima del `cp`:
   > ```bash
   > cd /Volumes/ZioSam/tahoma2d-workspace/tahoma2d
   > git log --oneline -5 -- CHANGELOG.md ANIMATIC_TASKS.md
   > ```
   > Se c'è un commit che **non** viene da questa sessione, fare prima il giro
   > **contrario** (repo → Drive), scrivendo *attraverso* il symlink:
   > ```bash
   > cat CHANGELOG.md      > ~/ZtorYc/CHANGELOG.md
   > cat ANIMATIC_TASKS.md > ~/ZtorYc/ANIMATIC_TASKS.md
   > ```
   > e solo dopo riprendere da qui. Mai `mv`: sostituirebbe il symlink.
   >
   > **Perché è una trappola vera e non teorica:** la macchina Windows è quella
   > che collauda, quindi è proprio lì che nascono le verifiche da scrivere
   > accanto alle voci — ed è l'unica che non può aggiornare Drive, perché lì
   > questi file non sono symlink. Successo il 2026-08-30 con la voce del TLS
   > (commit `22a498632`, verifica scritta da Windows).

5. Confirm to the user: commit hash + files synced.

> **Why two locations:** Cowork (Claude desktop app) reads from `~/ZtorYc/` because
> `/Volumes/ZioSam/` is not accessible from the Cowork sandbox.
> `tahoma2d-workspace_local/` is the live mirror; `tahoma2d-workspace_bak/` is a
> historical snapshot — do not overwrite it.

-----

## Release Checklist

Eseguire **prima di ogni release** (trigger: utente dice "prepara release" o "chiudi sessione con release"):

### 0. Review PRIMA di lanciare la CI — OBBLIGATORIO

Prima di alzare la versione e lanciare i workflow, si eseguono **`ztoryc-reviewer`** e
**`license-guard`** su **tutti i commit dal rilascio precedente non ancora revisionati**
(quelli dopo l'ultimo report in `~/ZtorYc/reviews/`). I bloccanti si correggono **prima**
del rilascio, o Franco decide esplicitamente di rimandarli. Il controllo
licenze del pre-push non basta: guarda le licenze, non i difetti.

> Aggiunto il 2026-10-04 su indicazione di Franco: la 0.16.0 e' partita con la review di
> fine sessione ancora da fare; la review, arrivata dopo la pubblicazione, ha trovato un
> difetto che poteva far cambiare scheletro ai personaggi prima del tempo (B1). La 0.16.0
> e' stata cancellata (zero download) e sostituita dalla 0.16.1 — un'ora e tre quarti di
> CI in piu', e una release da cancellare.

### 1. Diff dal tag precedente

```bash
# Trova l'ultimo tag di release
git tag --sort=-version:refname | head -5

# Tutti i commit dall'ultimo release
git log --oneline <last-tag>..HEAD

# Statistiche file modificati
git diff <last-tag>..HEAD --stat
```

**Regola obbligatoria:** prima di scrivere le release note, classificare ogni commit:
- **User-reported** — bug segnalato dall'utente (include nella release note pubblica)
- **Dev-only** — fix interno a feature non ancora rilasciata (menzione breve o ometti)
- **Tahoma2D PR candidate** — fix in file core condivisi (segnala nella sezione Upstream)

### 1-bis. Guardare le PR e le segnalazioni aperte — OBBLIGATORIO

```bash
gh pr list --repo matitanimata/ztoryc --state open
gh issue list --repo matitanimata/ztoryc --state open   # oggi le issue sono disabilitate
# Discussions senza risposta (attive dal 2026-11-22): nessun commento, o una
# domanda di Help & Questions senza risposta segnata. Announcements escluse.
gh api graphql -f query='query{repository(owner:"matitanimata",name:"ztoryc"){discussions(first:50,orderBy:{field:UPDATED_AT,direction:DESC}){nodes{number title url comments{totalCount} category{name isAnswerable} answer{id}}}}}' \
  --jq '.data.repository.discussions.nodes[] | select(.category.name!="Announcements") | select(.comments.totalCount==0 or (.category.isAnswerable and .answer==null)) | "#\(.number) [\(.category.name)] \(.title) — \(.url)"'
```

> Le **Discussions** valgono come le PR: una domanda o un bug senza risposta e'
> lo stesso silenzio della PR #3. Regola minima: risposta entro una settimana,
> anche solo «l'ho visto, ci guardo» (`~/ZtorYc/DISCUSSIONS_SETUP.md`).

> Aggiunto il 2026-08-28 perche' era gia' successo: la **PR #3** di WizzerWorks
> (cinque righe di CMake per Linux, fatte bene) e' rimasta aperta **un mese
> senza un solo commento**, ed e' saltata fuori solo perche' Franco se l'e'
> ricordata mentre si preparava il rilascio. Un contributo esterno ignorato per
> un mese e' il modo piu' efficace di non riceverne un secondo.

Per ognuna, decidere **prima** di scrivere le note:
- **entra in questa release?** allora si merge PRIMA di lanciare la CI, e la si
  cita nelle note col ringraziamento a chi l'ha mandata;
- **non entra?** si RISPONDE lo stesso, dicendo quando la si guardera'. Il costo
  di un commento e' trenta secondi; quello del silenzio e' un collaboratore in
  meno.

⚠️ **Una PR che tocca il sistema di compilazione non si merge nell'ora prima di
un rilascio**, soprattutto se l'autore dichiara di averla provata su un solo
sistema: si rilascia, poi si merge e si fanno girare i tre workflow per
verificarla davvero.

### 2. Bump versione

```bash
# Unico file da modificare:
toonz/cmake/ZtorycVersion.cmake  # incrementa ZTORYC_VERSION_PATCH (o MINOR)
```

**PATCH o MINOR? La regola (decisa con Franco il 2026-09-24):**
- **patch** (0.14.2 → 0.14.3): correzioni e ritocchi — niente che l'utente
  debba imparare;
- **minor** (0.14 → 0.15): una funzione nuova, un comportamento che CAMBIA
  (anche un tasto che cambia significato), o un cambio nel modo in cui
  salviamo i dati — cio' che va letto nelle note prima di usarlo.
Si guarda l'elenco dei commit dal rilascio precedente: basta UNA voce della
seconda specie per fare minor.

**Quando si rilascia: lo decide la gravita', non il calendario.** Un difetto
che distrugge lavoro esce subito, anche da solo (come la 0.14.2 per l'utente
Surface). Il resto si accumula e esce a blocchi sensati. Per dare una
correzione a UN tester prima del rilascio c'e' la **build di prova su
richiesta**: `gh workflow run preview.yml` (pre-release «preview», macOS +
Windows, rifiuta di partire se una build macOS sta girando). Si lancia SOLO
quando lo chiede Franco.

### 3. Ringraziamento agli sponsor — OBBLIGATORIO, si controlla ogni volta

> Saltato nella **0.11.0** (primo rilascio dopo l'arrivo del primo sponsor):
> nessun ringraziamento, né nell'app né nelle note. Era saltato perché questa
> voce non esisteva in checklist. Ora esiste: non si salta più.

Prima di scrivere le note, aprire la
[dashboard sponsor](https://github.com/sponsors/matitanimata/dashboard) e
confrontarla con `SUPPORTERS.md`. Il token `gh` di questa macchina **non** ha lo
scope `read:user`, quindi da CLI gli sponsor non si leggono: va guardata a mano.

Per ogni sponsor **nuovo** dall'ultimo rilascio:
1. È in `SUPPORTERS.md`, nel tier giusto? (solo se la sponsorizzazione è
   **pubblica** su GitHub — e solo dopo avergli chiesto il permesso)
2. **Il consenso c'è già: i tier dicono che il nome compare nei ringraziamenti.**
   Non richiederlo a parte — è nell'accordo (correzione di Franco, 2026-08-04:
   la versione precedente di questa regola diceva il contrario ed era sbagliata).
   L'unico filtro che resta è che la sponsorizzazione sia **pubblica** su GitHub.
3. → ringraziamento in-app nella schermata About, dove lo vedono anche quelli
   che su GitHub non ci vanno mai. Il blocco esiste (`aboutpopup.cpp`, modellato
   su quello di Tahoma2D: una riga di introduzione, «Special thanks to:», i nomi
   in corsivo, l'invito a sponsorizzare). **Va aggiornato a mano**: il token `gh`
   di questa macchina non ha lo scope `read:user`, quindi la lista non si può
   leggere da script e non si aggiorna da sola.
4. Riga di ringraziamento nelle note di rilascio, in **entrambe** le lingue.

Controllare anche le promesse di tier ancora scoperte (canale di discussione per
i Backer, voto sulle feature per i Pro, logo per Studio/Sponsor): sono manuali,
non c'è nessun automatismo che le onori.

### 4. Release note — SEMPRE bilingue (🇬🇧 EN + 🇮🇹 IT) + istruzioni per i tre OS

**Regola obbligatoria:** le release note GitHub devono essere **bilingue** —
sezioni Novità/Fix sia in **English** che in **Italiano** (es. blocchi
`### 🇬🇧 English` e `### 🇮🇹 Italiano`, **inglese per primo**). Anche le note
macOS, Windows e Linux sotto vanno in entrambe le lingue.

> Il workflow CI pubblica la release con **body vuoto**: le note vanno scritte/
> aggiornate a mano con `gh release edit v0.X.Y --notes-file <file>` dopo che la
> release è creata.

La sezione macOS è obbligatoria in ogni release perché l'app non è notarizzata:

```markdown
**macOS — requisiti / requirements:**
Serve **macOS 15 (Sequoia) o successivo**, sia Intel sia Apple Silicon.
L'eseguibile dichiara `minos 12.0` ma e' falso: le librerie impacchettate da
Homebrew sui runner della CI pretendono di piu' — misurato sulla 0.13.1, Intel
28 librerie a 14.0 e 12 a 15.0, Apple Silicon 40 a 15.0. Su un sistema
precedente l'app **non si avvia**, senza un messaggio che spieghi perche'.

*Requires **macOS 15 (Sequoia) or later**, on both Intel and Apple Silicon.
The executable declares `minos 12.0` but that is wrong: the Homebrew libraries
bundled by the CI runners require more. On an older system the app **will not
launch**, with no message explaining why.*

> ⚠️ Questa riga va tenuta VERA: si rimisura a ogni cambio di runner con
> `otool -l` sulle dylib accanto all'eseguibile dentro il DMG, non sul build
> locale (che ha i minimi della macchina di chi compila, non della CI).

**macOS — prima apertura / first launch:**
L'app non è notarizzata, ma **non serve `xattr -cr`**: non serve dalla **0.13.2**,
quando è stata corretta la sigillatura del bundle (la firma era *malformata*, e
macOS una firma malformata la dichiara «danneggiata» nascondendo del tutto il
pulsante «Apri comunque» — non era un problema di notarizzazione). Copia
`Ztoryc.app` in `/Applications`, aprila, e quando macOS la blocca vai in
**Impostazioni di Sistema → Privacy e sicurezza**, scorri in fondo e clicca
**«Apri comunque»**, poi conferma.

> ⚠️ **Il tasto destro → Apri NON funziona piu' da macOS 15**, e Ztoryc richiede
> proprio macOS 15 o successivo: quella scorciatoia, che per anni e' stata LA
> risposta standard, oggi e' esattamente quella che non serve a niente per i
> nostri utenti. La prima apertura passa dalle Impostazioni di Sistema, e nelle
> note va scritta come procedura numerata: chi scarica un'app bloccata dal
> sistema non e' nelle condizioni di indovinare dove guardare.

*The app is not notarized, but **`xattr -cr` is not needed** — and has not been
since 0.13.2, when the bundle sealing was fixed.*

> ⚠️ Questo blocco diceva il contrario fino al 2026-09-16, cioè **tre settimane
> dopo** che la correzione era stata rilasciata e annunciata nelle note della
> 0.13.2. Preparando la 0.14.0 il testo sbagliato è stato copiato da qui nelle
> note, e sarebbe stato pubblicato se Franco non avesse chiesto «ma non dovrebbe
> più servire xattr?». Un modello che si copia senza rileggere propaga l'errore
> a ogni rilascio: quando una release CAMBIA una di queste istruzioni, la
> correzione va fatta **qui**, non solo nelle note di quella versione.

**Windows — installazione / installation:**
L'installer **non e' firmato** (nessun signtool negli script di confezionamento),
quindi al primo avvio compare SmartScreen: «Windows ha protetto il PC» →
**«Ulteriori informazioni»** (testo piccolo: l'unico PULSANTE visibile e' «Non
eseguire») → **«Esegui comunque»**. Va scritto come procedura numerata, come per
macOS: su entrambi i sistemi l'ostacolo non e' l'installazione ma il blocco del
sistema operativo, ed e' li' che l'utente si ferma.
Si raccomanda un'**installazione pulita**: disinstallare eventuali versioni precedenti prima di installare (installare sopra una vecchia versione può lasciare file/layout stale e causare instabilità).

*A **clean install** is recommended: uninstall any previous version before installing (installing over an old version may leave stale files/layout and cause instability).*

**Linux — installazione / installation:**
Su Debian/Ubuntu usare il pacchetto `.deb`; altrove il `.tar.gz` portatile.
Delle due build, prendere la **gcc**: la `clang` è la stessa applicazione compilata
con l'altro compilatore, utile solo se la gcc dà problemi.

*On Debian/Ubuntu use the `.deb` package; elsewhere the portable `.tar.gz`. Of the two builds, take the **gcc** one — `clang` is the same application built with the other compiler, useful only if the gcc build misbehaves.*
```

### 4-bis. Una correzione al CONFEZIONAMENTO si verifica solo con una build vera

Provarla a mano su un pacchetto gia' costruito **non basta**: non attraversa il
percorso che attraversano gli utenti.

> Aggiunto il 2026-08-29 perche' e' costato una release. Il commit `9abbd5ff5`
> (quello che ha tolto l'obbligo di `xattr -cr`) era stato collaudato scaricando
> un DMG della 0.13.1, rifirmandolo a mano e provandolo su un Mac pulito:
> funzionava. Ma aveva sistemato **la firma e non la verifica** — il controllo
> esaminava ancora l'eseguibile principale isolato dal bundle, mentre la nuova
> sigillatura lo lega all'`Info.plist`. La 0.13.2 e' fallita su tutt'e due le
> architetture macOS, e la release e' rimasta pubblica e incompleta per un'ora
> e mezza. Corretto in `24d9aa9a5`.

Quindi: se una modifica tocca `ci-scripts/`, la firma, il DMG o l'installer, si
mette in conto **una tornata di CI in piu'** prima di considerarla fatta. E la
prova finale si fa sull'artefatto pubblicato:

```bash
gh release download vX.Y.Z -p "*osx-silicon.dmg"
# montare, poi:
codesign --verify --deep --strict /Volumes/Ztoryc/Ztoryc.app; echo "exit=$?"
```
`exit=0` e' cio' che fa comparire «Apri comunque» invece di «app danneggiata».

> ⚠️ **Si verifica il DMG MONTATO, mai una copia installata e gia' avviata.**
> Su `/Applications/Ztoryc.app` la verifica fallisce **sempre**, anche quando la
> release e' perfetta: al primo avvio `TProject::createSandboxIfNeeded()`
> (`toonzlib/tproject.cpp:1211`) crea il progetto sandbox in
> `TEnv::getStuffDir() + "sandbox"`, che in una build portable macOS sta
> **dentro `Contents/Resources`** — l'app scrive nel proprio bundle e rompe il
> sigillo. Si riconosce dal messaggio: `codesign` elenca `file added:`
> (`ztorycproject.xml` e gli `scenes.xml` delle sottocartelle) e nessun
> `file modified`.
>
> E' codice stock OpenToonz, non una regressione Ztoryc, e per l'utente non e'
> un problema: Gatekeeper valuta l'app al **primo lancio**, prima che scriva,
> e una volta ammessa non ci ritorna sopra. Resta latente per una
> *rivalutazione* (copia su un altro Mac), che oggi fallirebbe.
>
> Il pericolo e' qui in checklist: verificare la copia comoda invece del DMG
> fa concludere che un rilascio buono e' rotto. E' la stessa forma dell'errore
> che e' costato la 0.13.2 — la verifica giusta sull'artefatto sbagliato.
> Constatato il 2026-08-29 sulla 0.13.2 installata: DMG montato `exit=0`,
> `/Applications` fallita, stesso bundle.

### 5. Trigger CI

⚠️ **Il tag NON pubblica niente.** I workflow hanno solo `workflow_dispatch`:
pushare un tag fa partire la CI ordinaria, non una release. Verificato il
2026-08-04 — questa sezione diceva il contrario ed era sbagliata.

**Tutti e tre insieme**, Linux compreso — un comando solo, non tre passi:

```bash
for w in macOS_build.yml windows_build.yml linux_build.yml; do
  gh workflow run $w -f publish_release=true -f release_tag=v0.X.Y
done
```

Il tag git si puo' comunque creare, come segnalibro nella storia, ma non e' cio'
che pubblica.

> 🚨 **NON PUSHARE SU `master` MENTRE LA BUILD macOS DEL RILASCIO GIRA.**
> `macOS_build.yml` parte **anche sui push** (`on: push: branches:`) e ha
> ```yaml
> concurrency:
>   group: ztoryc-macos-${{ github.ref }}-${{ matrix.suffix }}
>   cancel-in-progress: true
> ```
> Il gruppo e' indicizzato **solo sul ref**, non sull'evento: quindi un push
> qualsiasi fa partire una run nuova che **annulla quella del rilascio**, anche
> se e' a cinquanta minuti e sta per pubblicare. `windows_build.yml` e
> `linux_build.yml` hanno **solo** `workflow_dispatch` e non ne soffrono — per
> questo il sintomo e' che sparisce SOLO macOS, e sembra un caso.
>
> Successo il 2026-08-18 pushando una correzione Windows mentre la macOS del
> rilascio girava. Se serve pushare qualcosa a meta' rilascio: prima si aspetta
> che macOS abbia finito, oppure si mette in conto di rilanciarla.
>
> ⚠️ **E il contrario NON succede da solo.** Se al momento del lancio c'e' gia'
> una build macOS di un push **in corso** su master, la run del rilascio **non**
> la annulla: resta `pending` dietro di lei finche' non finisce (visto il
> 2026-09-24: una push-build di un commit precedente teneva ferma la 0.14.2).
> Dopo il lancio, guardare `gh run list`: se la run del rilascio e' `pending`
> dietro una push-build di un commit piu' vecchio, annullare quella con
> `gh run cancel <id>` — e' superata comunque.

> Questa sezione descriveva Linux come **un passo a parte**, da lanciare con un
> secondo comando dopo gli altri due. Era un residuo: le tre righe qui sopra lo
> lanciano gia'. Chi seguiva la checklist alla lettera lo lanciava due volte, o
> — leggendo di corsa — nessuna.

**Linux ci mette molto piu' degli altri due.** Misurato il 2026-08-18:
Windows ~49 min, macOS ~53, **Linux ~97**. Cioe' la release NASCE quando
finiscono i primi due, e i quattro pacchetti Linux arrivano circa
tre quarti d'ora dopo. Produce
`Ztoryc-linux-{gcc,clang}.{tar.gz,deb}`.

⚠️ **Non annunciare la release prima di aver verificato che ci siano tutti e
nove gli asset** (`gh release view v0.X.Y`). Chi guarda nella finestra di mezzo
vede solo macOS e Windows e pensa che Linux sia stato dimenticato.

> Perche' la **0.11.0** usci' senza binari Linux: **la CI Linux non esisteva
> ancora**. E' stata impostata dopo, in una sessione dedicata sulla partizione
> Pop!_OS del Dell. (Questa nota diceva «il job e' arrivato otto ore dopo la
> pubblicazione»: sbagliato, e faceva sembrare un problema di tempi una cosa che
> era di infrastruttura mancante — corretto da Franco il 2026-08-18.)

-----

## Do NOT

- Use `SILENTLY_OVERWRITE` when saving sub-scenes (bypasses asset copy)
- Modify camera from the animatic timeline
- Add audio to sub-scenes (audio lives in main xsheet only)
- Use heredoc with special characters in zsh shell scripts
- Use `widget->screen()` for DPR on macOS — use `widget->windowHandle()->screen()`
- Add global mutable state outside `ZtoryModel`
