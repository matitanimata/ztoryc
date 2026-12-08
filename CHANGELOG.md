## [2026-12-07/08] — Altopascio: PSD reimportato, colonne del PSD, lista personaggi, mesh perse, crash del File Browser, bufera di neve

### Fixed
- **Crash reimportando un PSD dopo un ⌘Z** (`toonzlib/levelset.cpp`): due livelli con lo stesso nome; `removeLevel`
  toglieva la voce del gemello e il livello nuovo restava a meta' (nella tabella dei nomi, non in `m_levels`),
  liberato mentre l'xsheet lo usava. Riprodotto a comando sotto lldb, corretto, verificato. Stock.
- **PSD importato a colonne che sovrascriveva o mescolava le colonne della scena** (`toonz/iocommand.cpp`): ogni
  gruppo ora ha una colonna vuota, in fila. Collaudato da Franco («le colonne ora vanno in fila»).
- **Lista dei personaggi** (`toonz/startuppopup.cpp`): i personaggi col solo PSD collegato (ELEFANTE, GORILLA,
  COMPARSE 3) mancavano; «Add character» non rispondeva quando era l'unica voce. Collaudato da Franco.
- **Mesh persa al salvataggio** (`toonzlib/txshsimplelevel.cpp`): un livello senza file su disco e non «sporco»
  veniva saltato da Save All in silenzio, e la scena puntava a una mesh mai scritta (COMPARSE 1 e 2). Ora si
  riscrive intero dalla memoria. Riprodotto e corretto sul progetto di prova.
- **Crash chiudendo una cartella nel File Browser** (`toonz/dvdirtreeview.cpp`): il ricalcolo della larghezza
  della colonna, collegato prima dell'altro slot, poteva far buttare a Qt la lista interna mentre il secondo slot
  leggeva il riferimento alla riga. Ora `Qt::QueuedConnection`. Causa trovata dal crash log, NON riprodotta a
  comando (dipende dal tempismo, dopo un aggiornamento dell'albero da disco).

### Upstream candidates
- Crash re-importing a PSD after undo (half-inserted level) — `levelset.cpp`.
- PSD imported as columns overwrites/interleaves existing columns — `iocommand.cpp`.
- Save All silently skips a level whose file is missing — `txshsimplelevel.cpp`.
- File Browser crash collapsing a folder (Qt signal reference freed) — `dvdirtreeview.cpp`.
  Tutti gia' scritti in UPSTREAM_PR_CANDIDATES; nessuno verificato su Tahoma stock.

### Decisioni di Franco
- **Rigging gia' Done**: creando la scena di un personaggio col Rigging in Done, Ztoryc NON chiede di riaprirlo
  e quindi non propone la clip per l'approvazione (07/12: «no, va bene così»). Per riaverla: Rigging in WIP a mano.
- **Lip sync su una colonna audio scelta**: da fare (scene che non vengono da uno storyboard); voce aperta in
  ANIMATIC_TASKS. Per sh200 Franco prova prima col copione completo (NARRATORE + LUCIANO).

### Notes
- **Bufera di neve per Altopascio** (sh200/210/220/230): scena `scenes/NEVE_BUFERA.tnz` nel progetto (solo file
  nuovi: la scena, il suo `.ztoryc` role=plain, `extras/NEVE_BUFERA/fiocchi.0001-0003.png` dai tre fiocchi di
  `snowflakes.psd`). Tre Particles (fondo, medio, primo piano), da destra a sinistra, raffiche come chiavi sul
  vento, 385 fotogrammi con pre-roll. Sandbox e script in `reference/nevicata_altopascio/`. Si usa come
  sotto-scena sopra tutto; per sh200 (neve dal fotogramma ~300): Starting Frame = 1 nei tre fx e sotto-scena dalla riga 300.
- **Trappola tcomposer: il dialogo «Reopen» di macOS.** Un tcomposer ucciso con kill -9 viene preso per Ztoryc
  crashata: al lancio seguente macOS mostra «Reopen / Don't Reopen» e tcomposer resta fermo a 0% di CPU.
  Impostato, col si' di Franco, `defaults write io.github.ztoryc.Ztoryc ApplePersistenceIgnoreState -bool YES`
  (si toglie con `defaults delete io.github.ztoryc.Ztoryc ApplePersistenceIgnoreState`). Memoria aggiornata.
- **Cross Dissolve (fx `blendFx`)**: spiegato a Franco — Value 0 = Source2, 100 = Source1, va animato con due
  chiavi; le colonne non devono andare anche direttamente all'XSheet.

### Review
- `ztoryc-reviewer` (2dbfefd64, 2e1840383): nessun bloccante. Il dubbio sul Save As (`fileMissing` vero per ogni
  livello copiato) e' stato verificato da Claude e non regge: `TXshSimpleLevel::save` copia il sorgente nella
  destinazione prima di `saveSimpleLevel`. Rimandati: Undo dopo un import PSD a colonne (le colonne vuote
  inserite fuori dall'undo?), connessione `layoutChanged` ancora diretta in `dvdirtreeview.cpp`, `.endsWith(".tnz")`
  a mano in `startuppopup.cpp`.
- `license-guard`: vedi `reviews/2026-12-08_license.md`.

## [2026-12-05/07] — Altopascio: bocche e scheletri, coda dei render, crash del pannello Tasks, layout → Done, Shot Board congelato

### Fixed
- **Crash a «Render, Then Quit»** (`tasksviewer.cpp`): il pannello Tasks chiuso restava osservatore di
  `BatchesController` e il `notify` successivo leggeva un oggetto distrutto (`notifyObserver`, sh040).
  Riprodotto sotto lldb, corretto con `detach` nel distruttore, verificato. C'e' anche in Tahoma stock.
- **Coda dei render** (`batches.cpp`, `outputsettingspopup.cpp`): «aggiunto alla coda» ora e' un
  popup vero (prima finiva nel centro messaggi e Franco non sapeva se la scena era stata presa);
  avviso se la scena non ha nome o la coda non si apre; il rapporto non perde piu' un render fallito
  prima della chiusura (dedotto, non osservato); il rapporto si scrive SOLO in «Render, Then Quit»;
  il riquadro «Done» sparisce da solo dopo 8 s (un «Failed» resta).
- **Chiusura con la lista dei task da salvare** (`batches.cpp`, `onExit`): «Save» con la finestra del
  file annullata, o la domanda chiusa con Esc, chiudevano l'app perdendo la lista. Ora resta aperta.
- **Layout che restava in WIP con l'animazione gia' in WFA** (`ztorytaskflow.cpp` `earlierTasksDone`,
  chiamata da `kitsuclient.cpp` e da `ztorycharacterreview.cpp` `uploadShotRender`): i compiti
  precedenti ancora Todo/Ready/WIP vanno a Done. La prima versione copriva solo il caricamento da
  cartella; Franco carica dal render. Solo per i caricamenti futuri.
- **Shot Board che cambiava muovendo la camera dello shot** (`storyboardpanel.cpp`
  `writeStoryboardPanels`, `ztoryanimatic.cpp` `loadExportedShot`): all'export lo shot riceve un PNG
  per pannello, com'e' nel Board, in `extras/<shot>/storyboard/panel_NN.png`; lo Shot Board mostra
  quelli. Gli shot esportati prima restano col vecchio comportamento (deciso da Franco: non serve).
- **Tendina dei livelli bocca** (`ztorigmouths.cpp`): mostrava bocche di altri personaggi (cache non
  ricostruita entrando nella sotto-scena) e la stessa sotto-scena tre volte (`sub_2` ripetuti).
- **Popup «Done:» ripetuto** per lo stesso set di bocche (`ztorymouthlibrary.cpp`, coppie doppie).
- **`.zmouth` non copiato** caricando un personaggio come sotto-scena e salvando
  (`toonzlib/sceneresources.cpp`, `SceneLevel::save`: i livelli PSD a gruppi perdevano la mappa).
- Dalle sessioni del 05/12: popup di avvio che rinominava la scena aperta (SCIMMIA salvata sopra lo
  storyboard), «already exists» per ogni gruppo PSD, chiavi dello scheletro un fotogramma avanti,
  scheletri collegati (`exposedAt`), audio udito durante l'export degli shot, clip turnaround per la
  review dei personaggi, domande ZtoRig ripetute negli shot, campi T: del Board.

### Upstream candidates
- «A closed Tasks panel stays registered with the render queue: crash at the next notify».
- «Quitting with an unsaved task list: Cancel in the Save dialog still quits» — non verificato su stock.

### Notes
- **Altopascio**: in `SCIMMIA.tnz` e in sh040/160/180/280/310 restano livelli inutilizzati
  «occhio 0» (errore di caricamento in sh040): li toglie Franco a mano.
- **Errore mio, 06/12 alle 17:17**: un controllo di sintassi ha preso la riga di LINK di ninja e ha
  copiato le dylib dentro l'app aperta. Rifatta la build; memoria aggiornata (filtro `-c` obbligatorio).
- **Da collaudare** (su progetto di prova): dedupe `sub_2`, `.zmouth` copiato, layout → Done, scena
  senza nome in coda, rapporto dopo un render fallito con «Render, Then Quit», PNG dello Shot Board.

### Review
- `ztoryc-reviewer`: nessun bloccante. Corretto subito: copia del `.zmouth` in `SceneLevel::save` dentro un
  try/catch (non puo' piu' far fallire il salvataggio). Rimandati: PNG dello Shot Board stantii se si
  ridisegna senza riesportare (domanda a Franco), PNG nel progetto sorgente con export in cartella
  esterna, `processEvents` nel render della clip turnaround durante la chiusura, firma della cache
  bocche con l'indirizzo dell'xsheet, `saveDeclined` senza controllo dell'esito.
- `license-guard`: OK con riserve — SCANOSS non completato (OSSKB 504 «at capacity»); 59
  `bad_request-*.txt` non tracciati nella radice, da non committare (proposta: `.gitignore`).

## [2026-12-04 sera] — Montaggio dei render di Cascina in Resolve, crash del render di sh550 B, crash su Windows di Montegiorgio

### Fixed
- **Crash del render con un pezzo di livello sottile meno di un pixel** (`tcolumnfx.cpp`,
  `TLevelColumnFx::doCompute`): l'intersezione fra riquadro e immagine passava il controllo «vuota» in
  decimali, ma arrotondata ai pixel diventava vuota; `extract()` dava un raster nullo e `applyAffine`
  lo leggeva. Due guardie. Visto una volta renderizzando sh550 B (seconda camera) dalla 0.20.1; NON
  riprodotto (tcomposer sulla stessa scena e il rilancio da Ztoryc: a buon fine). Da osservare.

### Upstream candidates
- «Render crash: a sub-pixel sliver of a level rounds to an empty tile» — stesse righe in Tahoma2D
  `upstream/master`; non verificato su stock, non riprodotto.

### Notes
- **Cascina montata in Resolve** (progetto `CS2605_CASCINA_UGC`, timeline `CS2605_CASCINA_ANIM_V03`):
  i 69 render `CS26_26_SHxxx_ANIM` alle posizioni dell'animatic, ognuno col suo audio su A1, voci su A2,
  effetti su A3; le 7 dissolvenze come tagli. FCP7 XML fatto con lo skill resolve-montaggio dall'export
  dell'animatic (`/Volumes/miniVip/CARTOONSCHOOL/CS2605_CASCINA_OUTPUT/`). L'FCPXML con l'audio dei
  clip (V02) Resolve lo ha importato SENZA audio: per l'audio collegato serve l'FCP7 XML. Render diversi
  dall'animatic: sh510 −12 fotogrammi (manca la coda della dissolvenza), sh680 +21, sh690 +45.
  V01/V02 da cancellare (Franco).
- **tcomposer lanciato dal bundle appare nel Dock come Ztoryc**: finche' gira, aprire Ztoryc porta a
  lui e la finestra non compare. Prove headless: avvisare Franco, o `open -n` per aprire l'app.
- **Crash su Windows all'apertura di `chDario.tnz` (Montegiorgio)**, preview `e44f005c5` su un PC non
  di Franco, niente log. Aperto in ANIMATIC_TASKS: Companion o Dell.

### Review
- `ztoryc-reviewer`: nessun bloccante; le due guardie coprono anche il savebox fuori dai bounds. Minori
  rimandati: diagnostica quando scattano, `ti` non controllato nel ramo CM32, stesso schema senza
  controllo in `trasterfx.cpp` (`applyAffine` senza guardia sul raster nullo: candidato upstream).
  `license-guard`: OK con riserve (SCANOSS ha rifiutato la richiesta).

## [2026-12-03 → 2026-12-04] — Audio agganciato sul confine, webcam Windows, room StopMotion, crash del tasto I

### Added
- **Animatic: Set Duration accetta il fotogramma di fine** e **Ripple End to Playhead** (`74a9da1d4`). Da provare.
- **Fit Last Panel** nell'Animatic (`f372ed23e`). Da provare.

### Modified
- **Audio agganciato agli shot: taglio sul confine** (`f372ed23e`, decisione di Franco «1 taglia sul confine»):
  quando uno shot cambia durata, un segmento audio che attraversa il confine viene tagliato all'inizio dello
  shot, e le due meta' seguono ciascuna il proprio shot. Stessa regola di DaVinci Resolve (confrontato a
  mano); Resolve, se c'e' gia' un taglio audio entro una decina di fotogrammi, apre il buco li' e sfasa
  l'audio vicino al confine: quella parte NON e' copiata. Collaudo vero ancora da fare.
- **Traccia audio bloccata** che non segue: avviso «Locked Audio Did Not Follow», con «non avvisare piu' in
  questa sessione» (decisioni 2 e 3). **Traccia shot bloccata**: il tasto destro su un blocco offre
  «Unlock Shot Track».
- **Copia/Clona di uno shot** non si porta piu' dietro le dissolvenze (`f372ed23e`).
- **Room StopMotion**: restano solo **Capture** (il layout attuale di Franco, Xsheet verticale) e **Shot
  Manager** (`cbb8e49c1`, `e44f005c5`); il Stop Motion Controller ha gia' tutto nelle sue schede.
- **Board**: tolto il menu «Fit Last Panel» dal tasto destro, si apriva mentre si incollava il copione nei
  pannelli (`b6796e865`).

### Fixed
- **Stop motion su Windows: si apriva la webcam vicina** (Iriun al posto dell'integrata) e **la risoluzione
  scelta non veniva chiesta** — mancava tutta la coda di `initWebcam` (MJPG, larghezza, altezza)
  (`8da811341`, `87cc91175`). **Collaudato da Franco sulla Companion 2** il 4/12 con la portable della
  preview `e44f005c5`.
- **Crash premendo I mentre si scrive il nome di un asset** nel pannello Production (`0e1f8665a`,
  `c75a4ea98`): `TApp` teneva il puntatore a un Xsheet viewer distrutto; e la tabella degli asset ora si
  tiene le lettere invece di lasciarle alle scorciatoie. Diagnosi dal crash log e dal codice, non riprodotto
  sotto lldb.
- **Sentinella audio**: `lastAction()` leggeva l'indice della storia sbagliato (e' a base 1): 271 voci su
  273 dicevano «niente».

### Upstream candidates
- Le scorciatoie che agiscono sulla timeline «corrente» crashano dopo che quella timeline e' stata distrutta
  (`xsheetviewer.cpp` distruttore, `xshcolumnviewer.cpp` refresh). Scritto in UPSTREAM_PR_CANDIDATES.md.
  Non verificato su Tahoma2D stock.

### Notes
- **Kitsu, Altopascio**: 35 anteprime «broken» — ZioSam si era staccato e rimontato (il disco Romeo
  sovraccarica il dock), il bind mount di Kitsu era morto. `docker restart kitsu`, Franco ha ripushato, le
  35 rotte sono state cancellate. Lo stesso distacco ha appeso Ztoryc (200% CPU, pagine di codice
  illeggibili): non recuperabile, va chiuso forzatamente.
- **Preview** `e44f005c5` pubblicata (Windows: installer e portable).
- Companion 2 che si surriscalda e si spegne: sospetto l'alimentatore non originale (a batteria non scalda).
- Il progetto di prova «ZTORYC_ripple_test» in Resolve e' da cancellare (Franco).

### Review
- `ztoryc-reviewer`: nessun bloccante, 6 minori rimandati (Cancel a meta' del Roll Edit lascia un clone senza undo; clone orfano dopo ⌘Z; `s_silenced` globale; Space non fa piu' Play sulla tabella asset; il fit non sposta le chiavi fx/plastic; CoInitializeEx come in stock). `license-guard`: OK con riserve — SCANOSS non eseguito (OSSKB «at capacity»), nessun bloccante.

## [2026-12-02 → 2026-12-03] — Copione da .doc, secondo ⌘Q della coda, Altopascio, MCP

### Added
- **Import del copione** (`0198846c7`, collaudato su Altopascio: 12 scene): intestazioni «SC.1», nomi dei
  personaggi senza riga vuota prima della battuta, frontespizio, «FINE», e i `.doc` su macOS attraverso
  `textutil`.
- **Progetto dell'MCP di Ztoryc** in `~/ZtorYc/DESIGN_ztoryc_mcp.md` (P2, 1.x dopo Natale): strumenti solo
  di Ztoryc (shot, pannelli, copione, Export Layout, coda render, Kitsu), impostazione presa da GroundZero
  (spento all'avvio, sola lettura predefinita, un ⌘Z per passo), tappe M0-M4, quattro decisioni di Franco.

### Fixed
- **Secondo ⌘Q durante «Render, Then Quit»** (`dab2fcf01`, decisione di Franco del 2/12): chiede di nuovo
  («Stop Them and Quit» / «Keep Waiting», predefinito aspettare). Da provare.
- **Parentetiche FDX** gia' tra parentesi non vengono piu' racchiuse una seconda volta (`1d118b13f`).

### Notes
- **GroundZero 1.8.1** installato in `/Applications` (DMG verificato con sha256); il suo MCP passa il
  `doctor` (385 strumenti); registrato in Claude Code solo `groundzero-live`, che non fa niente finche'
  Franco non preme Connect in *Inspect only*. Il loro MCP NON si porta: ~930k righe in due PR, tocca il core.
- **Altopascio** (fuori dal repo): copione convertito in `.fdx`; MODELPACK lavorato — scenografie con
  cielo e livelli `_ol`/`_ul`, due panoramiche, VFX fiamma (9) e boom (11) in un PSD a livelli, props, e
  sette personaggi con bocche come progetti Puppetoonz `.ptz` + PSD a gruppi + `.zmouth`. Restano ritocchi
  elencati a Franco (casaScimmia_int, titoli, panoramiche, rana pezzo 21, fonemi da controllare).
- Il doppiaggio di Altopascio era un WeTransfer di Mirko scaduto: Franco lo richiede.

### Review
- `ztoryc-reviewer`: nessun bloccante, 6 minori rimandati (upload Kitsu troncato da «Stop Them and Quit», clearListDirty, file temporaneo di textutil a nome fisso, euristiche del .txt). `license-guard`: ATTENZIONE solo perche' SCANOSS era irraggiungibile (504); scansione affidata al pre-push. Report in `~/ZtorYc/reviews/2026-12-03_*`.

## [2026-11-30 → 2026-12-02] — Coda dei render, Shot Board con la camera, Plastic specchiato, Kitsu locale

### Added
- **Coda dei render** (`1b6f15007`, collaudata: sh530 e 13 render nella notte del 2/12): «Save and Add to
  Render Queue» nelle Render Settings; alla chiusura con render in coda «Render, Then Quit», che chiude
  Ztoryc da solo a render e invii finiti; invio a Kitsu a fine render come «Save and Render»; riquadro di
  avanzamento (fotogrammi, poi «writing the movie…») (`ad0bc8f30`). tcomposer confrontato con il render in
  app su sh470: identico salvo la compressione.
- **Report della coda** all'avvio successivo e **un rilancio** se tcomposer muore all'avvio (`ad0bc8f30`,
  NON collaudati).

### Fixed
- **Shot Board** negli shot rinumerati (`01d129a31`: un pannello = disegno esposto al suo primo fotogramma,
  sh490) e **con l'inquadratura della camera** (`952e478aa`). Collaudati.
- **Controller Plastic con Flip H** (`b0f54392b`, collaudato): sposta e ruota seguono il mouse.
- **Invio dei render a Kitsu dall'indirizzo locale** (`80328cc0b`, collaudato): niente piu' 524 di
  Cloudflare con la connessione lenta.
- **Coda: ogni render risultava «Failed»** (timeout del polling), quindi non andava su Kitsu (sh540).
- **Crash di tcomposer all'avvio** (sh660, notte del 2/12): la coda non apriva il server dei messaggi sulla
  porta 10545; riprodotto ~1 lancio su 6, 0 su 14 con un ascoltatore (`03dbf9c27`, NON visto su coda vera).
- **Anteprima dei filmati nel Browser** (`17adbe816`): un solo fotogramma invece dell'intero film su disco
  (2 GB per un .mov di Grottazzolina). Candidato upstream.
- **Review B1** (`ce51b5681`, NON collaudato): «Render, Then Quit» non apre piu' dialoghi sotto la chiusura
  automatica; login Kitsu chiesto una volta prima.

### Notes
- Kitsu: 7 anteprime «broken» del 29/11 (cartella su ZioSam persa da Docker) rimesse al loro posto dai
  render; sh520 e sh490 bloccati in processing rimessi; sh540 caricato; 7 caricamenti bloccati cancellati.
- Indirizzo locale di Kitsu impostato nelle preferenze di Franco (`http://localhost:8012`).
- GroundZero v1.8.1 (prima build Apple Silicon) scaricato e aperto: Kinematic Output c'e', l'export PSD c'e'
  nel codice ma non nell'interfaccia. Backup della vecchia OpenToonz_stuff in reference/groundzero/.
- VPaint/VGC: voce «da seguire» in OPENTOONZ_PORT_CANDIDATES.md.
- Review: un bloccante corretto in sessione, quattro minori corretti, il resto in ANIMATIC_TASKS.
  License-guard OK, SCANOSS 504.

