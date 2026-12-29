## [2026-12-28] — Qt 6 parte su Windows e Linux; ShotReviewer su iPad (sessione sul Mac, 27-28/12)
### Added
- Ramo `experiment/qt6` (non su master): build di prova Windows e Linux, scelta WinTab / Windows Ink, preferenze separate
  (`29aeced36`, `1b3db079b`, `bc46041e8`). Entrambe compilano e partono in CI; la penna su Windows resta da provare.
- ShotReviewer (repo suo, ramo locale `tablet`): nomi sotto i pulsanti, guida, una sola scelta per salvare (`611239a`).
### Upstream candidates
- Style Editor: due classi `ClickableLabel` con lo stesso nome.
### Notes
- **La 1.0 punta a Qt 6; si decide il 31 gennaio** (Franco, 27/12). `master` resta Qt 5, invariato nel codice dalla 0.23.1.
- Macchine: Ubuntu sul Mac Pro 2013 (server e musica), Z840 montata, Dell anche per le build Windows.
- Review: `reviews/2026-12-28_reviewer.md`, `2026-12-28_license.md`.

## [2026-12-28] — Stop motion: ghiera dei tempi Fuji, test Nikon rimandato (sessione cloud)
### Notes
- Fuji X-E2, build Qt 6: con la ghiera dei tempi su A al collegamento, lo Shutter del pannello non risponde anche
  dopo averla spostata; riconnettendo funziona. Solo annotato in ANIMATIC_TASKS, nessuna modifica al codice.
- Test Nikon D3400 su Windows (gphoto2 + Zadig) rimandato.
- Review: reviewer senza bloccanti, license-guard OK (solo documenti). Confronto locale delle licenze **non eseguito**
  (funziona solo sul Mac). Report non salvati in `~/ZtorYc/reviews/`: non raggiungibile da qui.
- **Sul Mac:** portare CHANGELOG.md e ANIMATIC_TASKS.md dal repo a Drive prima del prossimo «sessione chiusa».

## [2026-12-24] — 0.23.1: testi e task degli shot copiati, trim dei pannelli
### Fixed
- «Clone and Change» su una copia condivisa svuotava testi, task e uuid dello shot (solo 0.23.0).
- Incollare uno shot con una dissolvenza univa i testi di altri shot nel primo pannello (solo 0.23.0).
- Timeline: un pannello molto corto non si vedeva e non si riprendeva col mouse; ora e' una barretta bianca.
- Un pannello aperto da una chiave non scende sotto 2 o 3 fotogrammi, o smetterebbe di essere un pannello.
- Annulla di un taglio che accorcia anche la dissolvenza: i pannelli uniti tornano separati, con i loro testi.
- Un contenuto piu' corto dello shot, con una dissolvenza, non apre piu' un pannello vuoto.
### Added
- Prova automatica `paneltrim`.
- Sottotitoli EN/IT/ES sui sei video piu' vecchi del canale YouTube.
### Notes
- Review: `reviews/2026-12-24b_reviewer.md`, `2026-12-24b_license.md`.

## [2026-12-24] — Rilascio 0.23.0 e due tutorial su YouTube

Commit `38385dd18` … `569d6f730` (versione 0.23.0 in `635d04165`), con le due correzioni della CI (`3bd2c9312`, `fed55a2d6`).

### Added
- **Export degli shot: gli asset del breakdown entrano di base** (`f0a26e958`), con la prova automatica `breakdownexport`.
- **Tutorial «Export», parte 2** (7:49): pubblicato da Franco su YouTube.
- **Tutorial «Overview, Part 2»** (6:35: chiavi, tempi, scheletri, ZtoRig, lip sync): pubblicato, https://youtu.be/tNmw_X4V3u0,
  con sottotitoli, titolo e descrizione in inglese, italiano e spagnolo.
- Slide sulla pipeline (PowerPoint, 16 pagine), in `ManualiETutorial/` su Drive.
- Confronto locale delle licenze nel pre-push (`c1195d97a`); kit per i tester della Fuji (`38385dd18`).
### Modified
- Export Shots as TNZ: nome vero del file, niente campo Version (`e4eecb96b`).
### Fixed
- La finestra delle scene buttava via le modifiche senza chiedere (`69256ce4b`).
- Fuji: la scena non si cambia mentre arrivano le foto (`c5eb94a8e`); un originale non salvato resta in elenco (`908bcba47`).
- Kitsu: un upload fermato nomina le clip rimaste (`68ac02212`).
- **Export degli shot: lo storyboard tiene i suoi livelli** (`569d6f730`). L'export toglieva quelli che c'erano gia' e lasciava quelli
  interni dei personaggi. Trovato dalla review prima del rilascio.
### Notes
- **CI macOS**: Intel corretta; Apple Silicon a volte resta senza macchina per mancanza di posti su GitHub: si rilancia.
- **Release 0.23.0 pubblicata il 24/12**: Windows e Linux alle 10:44, macOS (Intel e Apple Silicon) alle 15:34, dopo tre rilanci
  per mancanza di macchine GitHub. Firma verificata sui DMG montati, minimo macOS 15; sorgente di espeak-ng allegato a mano.
- Note di rilascio definitive: `~/ZtorYc/RELEASE_NOTES_0.23.0.md`.
- Dal 24/12 i tutorial hanno i sottotitoli anche in spagnolo (Franco).

## [2026-12-23] — Prefisso degli shot a tendina, export «as TNZ»
### Added
- Alla creazione dello storyboard il prefisso degli shot e' una tendina `sh`/`sc` (o scritto a mano); un «?» spiega shot e scene.
  Propone il prefisso gia' usato nel progetto.
### Modified
- Il prefisso si sceglie solo alla creazione: nelle opzioni di numerazione e' bloccato (cambiarlo rinominava tutti gli shot, e
  anche su Kitsu al push dopo).
- «Export Shots as TNZ» al posto di «Shots / Scenes» (`1b4887fdc`): finestra, menu e pulsanti di Board, Animatic e Monitor.
### Notes
- L'interfaccia dice sempre «Shot» (Franco, 23/12): la scelta della parola «Scene» non si fa.
- Una scena resa storyboard da «Scene Type…» prende il prefisso del progetto (corretto in `1dc72c575`, vedi sotto).

### Fixed (i tre punti della review del 23/12)
- Prefisso proposto con le sequenze: da `sq01_sh010` esce `sh`, non `sq` (`1dc72c575`).
- Prefisso, passo e blocco della numerazione non passano piu' da una scena a quella aperta dopo; uno storyboard vecchio senza
  prefisso riprende quello dei suoi shot (`1dc72c575`).
- Kitsu: se il controllo di una clip non riceve risposta si aspetta (circa 2 minuti); se resta ignoto, il messaggio finale nomina
  lo shot (`94bce6aa9`).
- Provati su copie e su ZTORYC-AI, solo su Mac. SCANOSS non eseguito: il servizio risponde «SUSPENDED» (HTTP 504).

## [2026-12-22] — Stop motion con la Fuji X-E2 via Wi-Fi

Commit `5652298bd`, `147e12556`, `0f1a7f0c6`, `02edcd545`.

### Added
- Cattura con la Fuji X (Wi-Fi): live view, scatto, anteprime durante la ripresa e originali scaricati dopo.
- Impostazioni dal pannello: tempo, diaframma, compensazione, ISO, simulazione pellicola, bilanciamento del bianco.
- Fuoco: pulsante Focus, punto spostato cliccando sul live view, blocco, quadratino verde/rosso.
- Bordo arancione sui fotogrammi che hanno ancora l'anteprima; elenco degli originali salvato accanto alla scena.

### Fixed
- Fotocamera persa: scritta nel pannello invece di una finestra che poteva aprirsi fuori vista e bloccare l'app.
- Rifare un fotogramma DSLR non aggiornava il livello.

### Notes
- Collaudato da Franco sulla X-E2. Il significato dello stato di fuoco (1 riuscito, 2 fallito) e' venuto ascoltando
  l'app Fuji sulla rete della fotocamera.
- I due bloccanti della review sono corretti (`4b684e8d7`): foto vecchia dopo una ripresa rifatta (collaudato) e download a cavallo di un cambio scena (non collaudato). Vista una volta un'anteprima uguale alla precedente.
- Mai compilato su Windows e Linux. Licenze OK, SCANOSS non eseguito (servizio sospeso).

## [2026-12-22] — Ultimi punti della review prima della 0.23

Commit `956414726`. Esce con la 0.23.

### Fixed
- **Kitsu, upload**: un secondo upload durante il primo non parte piu' (poteva mettere lo stato su un altro shot); un avviso lo dice.
- **Kitsu che converte in coda**: Ztoryc aspetta l'esito fino a due minuti, cosi' una clip rotta non resta in WFA.
- **Roll su una copia condivisa**: Cancel non lascia piu' la dissolvenza accorciata; con «Clone and Fit» ⌘Z rimette la copia condivisa.

### Notes
- Provato dall'app su copie e su ZTORYC-AI. Non provati: i due avvisi a schermo, il tempo massimo con un Kitsu che non risponde.

## [2026-12-22] — Kitsu: clip rifiutata, il task torna com'era
### Fixed
- Una clip che Kitsu rifiuta non lascia piu' il task in WFA e non ferma gli altri shot (`0b9c52701`). Il riquadro dice il motivo per
  ogni shot. Provato dall'app su ZTORYC-AI, anche col server in errore.

## [2026-12-22] — Punti della review prima della 0.23, regole nuove per gli stati di Kitsu

Commit `3623efe7a`, `1dfb302cf`, `b45c6aaa1`, `8ab61c774`, `0d7c9b0ba`, `594455603`, `ca4e33464`. Escono con la 0.23.

### Modified
- **Kitsu, clip caricata = sempre WFA** (`3623efe7a`, Franco): anche un task Done. Sostituisce «Done resta Done» del 21/12.
- **Kitsu, stato cambiato da tutte e due le parti: vince il piu' recente** (`b45c6aaa1`, Franco); prima vinceva sempre
  Kitsu. Vale per shot e asset, nel Sync e nell'invio immediato. Solo i cambi fatti a mano in Ztoryc hanno un'ora: contro
  quelli automatici, o precedenti a questa versione, vince Kitsu. Il riepilogo del Sync conta i due casi.

### Fixed
- **Upload**: una clip che Kitsu non riesce a leggere risultava caricata; ora il messaggio nomina gli shot rimasti
  fuori (`8ab61c774`) e il loro task torna allo stato di prima, senza far partire automazioni (`594455603`, Franco).
- **«One clip per shot»**: un clip vecchio non passa piu' per nuovo; un file in sola lettura non blocca l'export (`1dfb302cf`).
- **Shot accorciato sotto mezza dissolvenza** da D:, bordo o roll: la dissolvenza si accorcia, come col Razor (`1dfb302cf`).
- **Board**: i panel di uno shot cortissimo non si ricontano a ogni modifica; D: senza Animatic avvisa (`1dfb302cf`).

### Notes
- Provato su ZTORYC-AI: Sync 7 casi, invio immediato 3, cambio salvato con Kitsu che rifiuta e mandato dal Sync dopo, clip
  troncata. Non provati: il messaggio di D: senza Animatic, la correzione con l'orologio del Mac davvero sfasato.
- Review: nessun bloccante. Corretto subito P1 (`ca4e33464`: un errore del server non decide piu' un conflitto); gli altri punti in
  ANIMATIC_TASKS. Licenze: OK, ma SCANOSS non eseguito (servizio sospeso), da rifare.

## [2026-12-21] — 0.23 chiusa nel codice: durata dei panel, timeline, Kitsu, dissolvenze

Commit da `bf36f2117` a `fbb92169f` (13), dal 19/12 sera. Non ancora rilasciati: escono con la 0.23.

### Added
- **Panel nella timeline** (`0d1d6f243`): linee e miniature dei panel dentro il blocco di ogni shot.
- **Campo D: modificabile** nel Board (`3faef8e09`, `ztorypanellength.cpp`): cambia la durata di quel panel, i successivi
  scivolano, lo shot segue. T: in sola lettura. Sulle copie condivise chiede: Clone and Change / Change All Copies / Cancel.
- **Confini fra panel trascinabili nella timeline** (`83dc56dd3`): strumento normale = ripple, Trim = roll. Collaudato da Franco.
- **Kitsu, descrizione dello shot** (`7d2aa0d81`): il Sync manda l'Action del primo panel che ne ha una. Se la descrizione
  viene cambiata su Kitsu resta quella, e non torna mai nell'Action del panel (base `descriptionSynced` nel tracker).
- **Export Animatic «One clip per shot»** solo per gli shot selezionati (`9046153a4`).
- **Export Layout**: casella auto-matte, la maschera esce col suo disegno (`8c55214d9`).

### Fixed
- **Board**: i panel nuovi compaiono appena uno shot cambia lunghezza, anche con «Match shot to its content» (`a14cd925a`).
- **Roll fra shot con dissolvenza**: l'Out mark conta i fotogrammi della dissolvenza; ⌘Z su «Change All Copies» non
  scambia piu' i testi fra le copie (`1d0af6609`).
- **Kitsu**: caricare un'anteprima lascia Done un task Done; Retake, WIP e Todo vanno in WFA. Se un'automazione parte da
  Done lo shot non si carica e viene elencato (`3ab17190b`). Provato su ZTORYC-AI, anche con un'automazione temporanea.
- **Kitsu, stati sempre uguali** (`fb3a4c368`, regola di Franco): dopo un upload lo stato in Ztoryc e' quello che Kitsu ha
  preso, clip per clip; uno shot saltato resta Done anche in Ztoryc. Prima Ztoryc metteva WFA prima dell'upload. Dalla review.
- **Razor a meno di mezza dissolvenza dal bordo**: la dissolvenza si accorcia al doppio del pezzo, nello stesso ⌘Z
  (`ed137eb0f`). Il film era giusto, ma XML e clip per shot avevano una transizione piu' lunga della clip.
- **Dissolvenza su uno shot con copie condivise**: prima finiva anche nella sottoscena dell'originale (film giusto, colonne
  XD sbagliate). Ora chiede «Clone and Change Dissolve / Cancel»; clone e dissolvenza in un ⌘Z (`fbb92169f`).
- **Livelli vettoriali di altri fork** (`bf36f2117`): il loro tag PLI 27 privato faceva perdere il disegno intero.
- **Scene OpenToonz e Tahoma pre-1.6**: le clipping mask si convertono all'apertura (`b3e903b5b`).

### Decisioni di Franco
- **Le dissolvenze restano nelle sottoscene** (21/12): i fotogrammi extra segnati li' sono giusti. Niente modello «a
  giunta» e niente copie condivise con dissolvenze diverse. Nel blocco SOSPESI.
- Su upload di un'anteprima: Retake e WIP vanno in WFA, Done resta Done.
- Il collaudo di roll Out, Razor, dissolvenza su copia e Kitsu lo fa Franco lavorandoci.

### Upstream candidates
- **Lettore PLI**: un gruppo che punta a un tag saltato gira all'infinito in release (`assert(false)`); ora eccezione
  (`bf36f2117`, aggiunto a UPSTREAM_PR_CANDIDATES, solo letto dal codice). Clipping mask pre-1.6 gia' in lista (`b3e903b5b`).

### Notes
- Prove automatiche nuove: `panelduration`, `kitsuupload`, `kitsusync`, varianti `ZTORYC_TEST_NEARCUT` e
  `ZTORYC_TEST_COPYDISSOLVE` di `dissolveops` (42 passi, film identico).
- Le descrizioni degli shot di ZTORYC-AI su Kitsu sono state cambiate dalle prove (progetto sacrificabile).

## [2026-12-19b] — Tutorial storyboard su YouTube, 1.0 spostata a fine febbraio

Commit `b6c9e9884`.

### Modified
- **Exclude from Panels**: suggerimento e conferma dicono che le colonne «creano» pannelli, non che li «aprono». Corrette
  anche le note pubblicate della 0.22.0. I due testi escono con la prossima versione.

### Added
- **Tutorial «Nib and Dot» versione 3**, pubblicato da Franco sul canale in comune con Rodney: Razor che si aggancia al
  cambio di pannello ed Exclude from Panels con una reference di posa. Sincrono verificato sul video online.
- Testi YouTube (titoli, descrizioni, capitoli) e sottotitoli IT/EN, in `reference/tutorial_storyboard/`.

### Notes
- **1.0 a fine febbraio 2027** (era Natale 2026). Entro fine anno la 0.23 con i panel nella timeline e le durate
  modificabili; a gennaio collaudo sul prossimo corto di Cartoon School, da li' solo correzioni. Tappe in `ROADMAP_1.0.md`.
- **Panel nella timeline**: le stesse due modalita' degli shot, ripple con lo strumento normale e roll con il Trim.
- **Scartato**: accorciare uno shot lasciando un buco.
- Review di sessione fatta a mano (due sole stringhe cambiate).

## [2026-12-19] — Rilasciata la 0.22.0

Release pubblica da `c4ab1ebcc`, nove asset, note bilingui, segnata Latest.

### Notes
- Le tre build CI (macOS Intel e Apple Silicon, Windows, Linux) riuscite al primo colpo.
- I due DMG pubblicati, montati: versione 0.22.0, `codesign --verify --deep --strict` esce 0. Il minimo resta macOS 15
  (librerie a 15.0 su tutte e due le architetture). L'app non e' stata avviata da quei DMG; i pacchetti Windows e Linux
  non sono stati provati su un computer vero.
- Uscita **senza scansione SCANOSS**, col si' di Franco: servizio sospeso (504). Da fare su `v0.21.0..v0.22.0` quando riapre.
- **Dissolvenza provata a mano da Franco**: funziona. Restano mai provati un rifiuto vero di Kitsu e Merge con un rig plastic.

## [2026-12-18 notte] — Dissolvenze: undo, Razor, Merge e Clone non cambiano piu' il film

Commit `77077fb2c` e `1a2dbc010` (Kitsu). Preparazione della **0.22.0**.

### Fixed
- **⌘Z con le dissolvenze allungava gli shot** di circa mezza dissolvenza a ogni passo (711 → 718 → 725...): l'istantanea
  contava anche i fotogrammi esposti sopra gli shot vicini (`ztoryCaptureShotSnapshot`).
- **Razor e Merge con le dissolvenze** tagliavano nel punto sbagliato e cambiavano centinaia di fotogrammi.
- **Mettere una dissolvenza** spostava i disegni dello shot che entra ma non le chiavi di camera, pegbar e opacita', ne' i
  testi dei pannelli. Saltava anche le colonne bloccate.
- **L'undo di Razor, Merge, Delete e Add** cancellava i testi e le luci scritti dopo nei campi dello shot (`ztoryundo.cpp`).
  Nota: i testi scritti nel Board avevano gia' il loro undo («Edit Text»); la voce precedente diceva il contrario.
- **Merge**: il secondo shot porta con se' pegbar, legami fra colonne e deformazione plastic, e tiene la sua inquadratura
  anche se la camera non ha chiavi. Con «Implicit Hold» i disegni del primo non restano piu' sotto il secondo.
- **Clone**: le colonne attaccate a un pegbar si staccavano e la copia perdeva il movimento; i percorsi di movimento di
  camera e pegbar erano condivisi con l'originale (`cloneChildLevel`). Difetto vecchio.
- **Merge** non fonde piu' due pannelli uguali se cambia un effetto, il filtro colore o la maschera.
- **Una nota scritta nel Board costava quattro ⌘Z**: ogni Board di ogni stanza registrava il suo passo «Edit Text».
  Ora e' uno solo. Trovato provando a mano.
- **Kitsu**: un asset rifiutato non ferma piu' l'invio degli altri. Il rifiuto vero non e' stato provato.
- **Dalla review**: una colonna bloccata e poi cancellata durante Merge o Razor (la nota XD) non si tocca piu' dopo la
  cancellazione (`ColumnsUnlocked`); il Razor rimette le dissolvenze anche se si ferma.

### Notes
- Provato da Claude su copie (`ZTORYC_SCENETEST=dissolveops`), confrontando ogni fotogramma: 0 differenze. Poi anche dall'interfaccia, sulla
  copia di «Nib and Dot»: Razor, testi, undo e redo, Merge, Clone. La dissolvenza e' stata messa da codice, non col
  trascinamento. Non a mano da Franco.
- Conteggio pannelli su corti veri: filorosso 311 = 311; Messina uguale in 69 shot su 70, sh010 da 12 a 30 perche'
  l'impostazione «pannelli al secondo» oggi e' 5.
- Per le note di rilascio: le dissolvenze fatte prima vanno tolte e rimesse per riallineare i movimenti; unire due shot con
  una dissolvenza fra loro la trasforma in uno stacco.
- CI: le tre build macOS dal 13/12 risultano fallite solo perche' GitHub non aveva macchine Apple Silicon libere.

### Review
- ztoryc-reviewer: nessun bloccante, due punti corretti. license-guard: approvato con riserva, SCANOSS e' sospeso.
  Report `2026-12-18c_*`.

## [2026-12-18 sera] — Exclude from Panels; Merge e Razor non cambiano piu' colonne e movimenti

### Added
- **Exclude from Panels** (`c4f133d6a`, idea di Franco, provato da lui): una colonna si puo' escludere dalla generazione dei
  pannelli, senza toccare l'occhio. Tasto destro sull'intestazione (anche piu' colonne o una cartella); nel Board un pulsante
  elenca le colonne nascoste e le esclude tutte. Simbolo, menu e pulsante solo nel workflow storyboard. Salvato nel `.tnz`.
  filorosso7: 38 colonne, da 311 a 266 pannelli.

### Fixed
- **Merge** (`0ae42679e`): le colonne del secondo shot perdevano occhio, opacita', maschera, blocco, nome e posizione senza chiavi.
- **Merge e Razor** (`0ae42679e`): con «Auto Bezier Keys» acceso le chiavi messe sul taglio cambiavano i movimenti vicini.
  Gli shot gia' tagliati o uniti prima non vengono riparati.
- L'undo di Exclude tiene i testi scritti dopo (`7a28bedef`).

### Notes
- Merge, Razor e undo provati da Claude su una copia di filorosso7 (`ZTORYC_SCENETEST=mergecolumns`), non a mano da Franco.
- Per le note di rilascio: una versione vecchia di Ztoryc non conosce il segno e ricrea i pannelli esclusi.

### Review
- ztoryc-reviewer: nessun bloccante. license-guard: approvato, ma SCANOSS e' sospeso. Report `2026-12-18b_*`.

## [2026-12-18] — Razor, Merge e Clone; Kitsu cambia tipo agli asset; tutorial storyboard «Nib and Dot»

### Added
- **Razor agganciato ai cambi di pannello** (`ba6f0a638`, idea e collaudo di Franco): con la calamita accesa il taglio
  cade sull'inizio del pannello entro 8 pixel. La linea diventa magenta, piena e piu' spessa, dove inizia un pannello
  (anche a calamita spenta e sulle tracce audio). Non provato con le dissolvenze.
- **Miniature nella scheda Assets** del Production Tracker (`128848449`).
- **Tutorial storyboard «Nib and Dot»** (inglese, 7:42): versione 2, uno shot per inquadratura, tagliato col Razor in
  video. In `reference/tutorial_storyboard/` (`tutorial_storyboard_en.mp4`, la prima in `_v1.mp4`).

### Fixed
- **Razor / Merge / Clone** (`faafaa225`): pannelli e testi della seconda meta' vanno nello shot nuovo; Merge riporta i
  pannelli degli shot che unisce e fa un pannello solo di due disegni uguali con la stessa camera; la selezione segue
  gli shot e non i numeri di colonna (un secondo Delete non toglie piu' lo shot dopo); la miniatura di uno shot nuovo
  non e' piu' quella di uno cancellato.
- **Kitsu**: un asset gia' collegato che cambia tipo in Ztoryc cambia tipo anche su Kitsu (`41bd9010c`, verificato da
  Franco su filorosso).
- **`production.ztrack`** non viene piu' riscritto decine di volte a ogni avvio: 69 scritture prima, 4 dopo (`aed3766f7`).

### Decisioni di Franco
- Due disegni uguali con la stessa camera, uniti con Merge, diventano un pannello solo.
- Thumbs: dopo Merge il pannello puo' restare deselezionato (SOSPESI).
- Il Clone copia solo l'immagine, non dialogo/azione/note (riconfermata la decisione del 24/09).
- Uno shot e' una ripresa continua: cambio d'inquadratura = shot nuovo.

### Notes
- ZioSam: file system danneggiato la mattina del 18/12 (errno 92, «Couldn't save»), riparato; copie di sicurezza su
  miniVip. Un controllo automatico scrive `~/Library/Application Support/ControlloZioSam/registro.csv`.
- Non riprodotti sulla copia: viewer bianco oltre la fine e barra «75 Frames (Sub)» (ANIMATIC_TASKS, 18/12).

### Review
- ztoryc-reviewer: nessun bloccante, quattro punti importanti in ANIMATIC_TASKS; il primo da provare e' il Razor su uno
  shot con dissolvenza in ingresso. license-guard: OK, ma SCANOSS e' sospeso e la scansione non e' stata fatta.

## [2026-12-13 sera] — Export Layout: la camera nei valori di Ztoryc (filorosso, voci 8 e 9)

### Modified
- **Export Layout, manifest:** il campo `camera` dei pannelli non ha piu' le matrici: `from`/`to` sono i
  canali della camera (x, y, z, scale, rotation) e accanto durata, `zoom`, `panX`/`panY`, `direction`.
  Nuovi `cameraMoves` (un movimento = da una chiave della camera alla successiva, con ease) e `cameraUnits`.
  Ogni pannello dice in quale movimento cade (`cameraMove`). CSV invariato. Commit `ac12e09e5`.
  ⚠️ Formato cambiato per chi leggeva le matrici (nessun lettore nel repo; filorosso avvisato).

### Notes
- Verificato su una copia di `IlFiloRosso 7`, sh070: p02+p03 = un movimento, 18 fotogrammi, ed e' uno
  **zoom out** con pan a sinistra (Scale 43% → 82%), non uno zoom in come si leggeva.
- Review: ztoryc-reviewer nessun bloccante, piccole correzioni fatte; license-guard OK, SCANOSS non
  disponibile (limite del servizio) → lo ripete il pre-push. Aperte in ANIMATIC_TASKS: soglia di
  `classifyCameraMove`, movimenti senza chiavi, debito di `exportShotLayout`, collaudo.
- Le correzioni della review sono compilate ma non deployate (Ztoryc aperto da Franco).

## [2026-12-13] — tutorial panoramica, parte 1 (Altopascio)

### Added
- **Tutorial «Ztoryc overview, part 1»** (8:58, inglese, -16 LUFS): da una scena vuota agli shot finiti
  sul corto di Altopascio (copia in `reference/test_projects/altopascio_tutorial`, Kitsu «ZTORYC TUTORIAL»
  con squadra fittizia). In `Drive/Ztoryc/ManualiETutorial/Ztoryc_tutorial_Overview_Part1_EN.mp4`; Franco
  lo manda a Rodney e lo pubblica su YouTube (titolo e descrizione preparati in sessione).
- Montaggio in `reference/tutorial_panoramica/` (`segments.py` → `make_part1.py`, copione
  `COPIONE_PARTE1.md`). Pacchetto del logo da rifinire: `reference/motion/pacchetto/Ztoryc_logo_pack`.

### Modified (tutorial, su indicazione di Franco)
- Capitoli 9-11 rigirati: dentro lo shot si vede l'**Xsheet** mentre si disegna e si mettono le chiavi
  (Brush, Animate tool su colonna e camera), il Board solo dopo, per i pannelli nati.
- Tolto «one column per shot»/«sottoscena» dalla voce: si dice che nello shot si lavora su piu' livelli
  con tutti gli strumenti di Tahoma2D/OpenToonz. Ztoryc va presentato come **applicazione autonoma**,
  compatibile con Tahoma2D e OpenToonz, non come modulo di storyboard.

### Decisioni di Franco
- Tasto L del Board preso da Loop: **si lascia cosi'**, si usa il pulsante (SOSPESI). Una correzione fatta
  per un malinteso e' stata tolta prima del commit.
- La doppia conferma all'uscita (scena, poi disegni) e' voluta.

### Notes
- Sei voci nuove in ANIMATIC_TASKS («Aperti il 13/12»), la prima segnalata da Franco: trim con A/V Link
  acceso spezza l'audio. Le altre: Unlock Storyboard perde i PSD, miniatura sbagliata dopo Clone, «D»
  dell'ultimo pannello che non segue Fit Last Panel, due di UX.

### Review
- Nessuna modifica al codice in questa sessione: reviewer e license-guard non eseguiti.

## [2026-12-12 sera] — tutorial, formato .ztoryc per groundzero, convergenza verso OpenToonz

### Fixed
- **Remove Unused Levels and Files: «1 levels»** — singolare e plurale scritti per esteso (`472311f41`).

### Added
- **`doc/ztoryc-sidecar.md`** (`4019cd126`, corretto dopo la review): il formato del `.ztoryc` descritto dal
  codice — ruoli, documento dello storyboard, cosa e' salvato e cosa ricalcolato dall'xsheet, identita' e
  abbinamento degli shot, punti deboli. Linkato a Rodney nella #65 di groundzero.
- **Tre tutorial** (Remove Unused, Camera Shake, Animatic: timing — Fit Last Panel spiegato entrando nello
  shot, spento e acceso). Strumenti nuovi in `reference/tutorial_removeunused/`: `patch_labels.py` (copre le
  etichette rosse, con tempo d'origine facoltativo), `voice_parts.py`. I cinque tutorial finali in
  `Drive/Ztoryc/ManualiETutorial`.

### Decisioni di Franco
- **Verso OpenToonz passando da groundzero** (ROADMAP): subito Ztoryc porta il codice attraverso groundzero
  (A); meta: agganciarsi a groundzero, anche per Qt 6 (B). Supera il «nessun ribasamento» del 25/09.
- **Plastic/IK/fisica: si sta alla finestra** (SOSPESI): Franco ne parla con Rodney in privato.
- Risposte pubblicate: groundzero #65 (piani di adozione, sidecar) e discussione #229 (cosa copre Ztoryc,
  Plastic/IK da coordinare). Nelle risposte pubbliche non si cita la policy AI di Tahoma come motivo.

### Notes
- Punti deboli del `.ztoryc` in ANIMATIC_TASKS («Aperti il 12/12»): identita' dei pannelli, contenuto
  sconosciuto perso, percorso assoluto nel back-link, preferenza locale che sposta i confini dei pannelli...
- La PR #176 (arm64) di groundzero e' stata chiusa da Rodney come superata: pubblicano gia' DMG arm64.

### Review
- `~/ZtorYc/reviews/2026-12-12_reviewer.md` e `_license.md`: nessun bloccante; licenze OK CON NOTE (SCANOSS
  non raggiungibile per limite del servizio; esempi reali di Cartoon School nel documento: decide Franco se
  anonimizzarli). D1-D5 del documento corretti; C3/C4/N1 in ANIMATIC_TASKS.

## [2026-12-11/12] — extras che non si moltiplica piu', Remove Unused Levels and Files, Cestino macOS, pannello Tasks, rilascio 0.21.0

### Fixed
- **L'Import di una sotto-scena non ricopia piu' cio' che la scena ha gia'** (`iocommand.cpp`, `findImportedTwin`):
  stesso nome, stesso SHA-1 e stessi file compagni -> il livello punta alla copia esistente. Solo PSD/audio/video.
  Era la causa degli `extras` annidati da decine di GB (non il salvataggio). Collaudato da Claude (`4a7f6b8e6`).
- **Cestino di macOS** (`tsystempd.cpp`): `QFile::moveToTrash` prima del vecchio codice; i file vanno nel Cestino
  del loro disco, i nomi uguali non si sovrascrivono. Candidato upstream (`4a7f6b8e6`).
- **Pannello Tasks: Start riavviava anche i render finiti, Stop fermava tutto** (`tasksviewer.cpp/.h`): con due
  pannelli il modello condiviso leggeva la selezione del primo, nascosto e vuoto. Diagnosticato sotto lldb,
  collaudato. Candidato upstream (`8b81097a3`).
- **Startup popup: dopo Scene Type (tasto destro) la griglia non apriva piu' niente** (`startuppopup.cpp`): il popup
  si apre al rilascio del tasto (`d41d3a6cd`, collaudato da Franco).
- **ZtoRig: uno shot animato non si aggiorna piu' da solo all'apertura** (`ztoriglibrary.cpp`): sh170, il drago
  deformato da una correttiva nuova. Decisione di Franco: niente aggiornamenti senza una sua decisione
  (`98878160b`, collaudato da Franco).

### Added
- **Level > Remove Unused Levels and Files...** (`levelcommand.cpp`, anche nel menu del Cast): toglie i livelli
  non usati, salva, e manda al Cestino i loro file nelle cartelle della scena se nessuna scena sotto +scenes li usa.
  Rifiuta una scena fuori da +scenes; i livelli disegnati nel progetto sono elencati a parte (decisione di Franco
  del 12/12: «se e' un livello intero inutilizzato si', magari avvisando»); registro in `trashed_files.txt`;
  dopo il Cestino lo storico Annulla si azzera.

### Release
- **0.21.0** (`f260895b3`): CI lanciata la notte del 12/12 sui tre sistemi. Note bilingui applicate a mano.
  La build macOS Intel automatica del 9/12 era fallita per un 500 di download.osgeo.org (libtiff 4.4): guasto
  passeggero, il server risponde di nuovo.
- **Windows della 0.21.0 fallita al primo giro**: MSVC rifiuta una `const int` locale usata in una lambda
  che non la cattura (C3493, `kitsuclient.cpp` `waitPreviewReady`, introdotta in `1ecf8480b`); clang e gcc
  la accettano. Corretta con `static constexpr` in `c970a0045`, Windows rilanciata da quel commit sulla stessa
  release. Il secondo giro e' caduto prima, al download dei modelli Vosk: cache mancata, e il Git Bash del
  runner Windows non ha `unzip` (difetto latente: finche' i modelli venivano dalla cache non si vedeva).
  `b6d509765` scompatta con `python -m zipfile`. I pacchetti Windows vengono da `b6d509765`, macOS e Linux da
  `f260895b3`: le differenze sono quella riga di codice e lo script della CI.

### Review
- `~/ZtorYc/reviews/2026-12-11_reviewer.md` e `_license.md`: licenze VIA LIBERA (SCANOSS non raggiungibile, anche al
  pre-push); B1 corretto, B2 falso allarme (il suffisso `#` del PSD e' tolto da `extractPsdSuffix`), C1/C2/C3/C6
  corretti e collaudati, C4 deciso da Franco, C5/C7/D1 in ANIMATIC_TASKS.

### Collaudi di Claude (progetto di prova `reference/test_projects/dedup_2026-12-11`)
- Coda di render: aggiunta in corsa, Stop+Start (un solo tcomposer), task in attesa fermato e poi rimosso.
- FCPXML Cross Dissolve in Resolve 21: prova_A (.motn) e prova_B (FxPlug) identiche, 6/6, End Ratio 100;
  si tiene FxPlug. Progetto Resolve usa-e-getta «PROVA_DISSOLVENZE_ztoryc» da cancellare.

### Upstream candidates
- Tasks panel: two panels share one model, Start/Stop/Remove read the first panel's selection — `tasksviewer.cpp`.
- macOS Trash: same-named files overwritten, Put Back broken — `tsystempd.cpp`.

### Notes
- Sponsor: sono DUE, Slam Rockwell e Rodney Baker (correzione di Franco sulla bozza delle note).

## [2026-12-08/09] — Altopascio: Gelo e cenere, montaggio in Resolve, End Ratio, crash della coda di render, extras che si moltiplica

### Fixed
- **Crash della coda di render alla fine di un render** (`toonz/batches.cpp`): un task fermato o rimosso mentre il
  suo `TaskRunner` era ancora in attesa nell'executor veniva cancellato; al suo turno `doRun()` leggeva memoria
  liberata (SIGSEGV in `Dependencies::getTaskCount`, alla fine di sh320). Ora i runner registrano il task che
  tengono, e Remove/Remove All lo rifiutano finche' il runner non e' passato. Diagnosticato dal crash report e dal
  racconto di Franco (stesso task in coda due volte, una copia rimossa); NON riprodotto sotto lldb. Stock.
- **Una scena aggiunta mentre la coda gira entra subito** (`batches.cpp`, `ZtoryRenderQueue::addScene`): prima
  aspettava la fine e, con «Render, Then Quit», veniva persa. Show Details nel resoconto solo se il testo non ci sta.
- **Kitsu: upload la cui risposta si perde (504)** (`toonz/kitsuclient.cpp`): invece di dare errore si interroga
  l'anteprima ogni 10 s (fino a 10 minuti) e, quando e' pronta, si imposta come copertina. Sul server Kitsu
  locale: `proxy_read_timeout`/`proxy_send_timeout` a 600 s in `kitsu-server/nginx-zou.conf`, montato dal compose.
- **Bocche dalle librerie** (`toonz/ztorymouthlibrary.cpp`): una voce per file (LUCIANO, _v2, _v3 condividono il PSD)
  e un riepilogo per personaggio invece di una riga per copia annidata.
- **Dissolvenze con End Ratio 0 in Resolve**: lo script della skill resolve-montaggio scrive ora
  `startratio 0 / endratio 1` (verificato contro un export FCP7 di Resolve). Nell'export FCPXML di Ztoryc
  (`toonz/storyboardpanel.cpp`) l'effetto e' ora la Cross Dissolve di Resolve per uid: **NON verificato**, aspetta
  la prova di Franco con prova_A/prova_B in `05_montaggio/prova_dissolvenze/`.

### Upstream candidates
- Render queue: removing a stopped task that still waits in the executor crashes when its turn comes —
  `batches.cpp`. Scritto in UPSTREAM_PR_CANDIDATES; stesso codice in Tahoma2D master, non verificato su stock.

### Decisioni di Franco
- Le V01 sbagliate di sh280/290/310 si **sovrascrivono** (la timeline di Resolve si aggiorna da sola).
- **Messina 02 spostato fuori da Drive** in `/Volumes/ZioSam/Archivio/CartoonSchool/2026/2606_messina02` (Drive
  pieno). Cascina e Altopascio (anche lui ha il master) si spostano fra qualche giorno.

### Notes
- **Scene di Altopascio** (modificate a scena chiusa, copia e `cmp` prima di installarle):
  - effetto cenere (multitone) sull'orso in sh340 e nella sotto-scena sh310 di sh350;
  - tolto il Gelo del livello principale in sh290 e sh310: il drago e' gia' tornato normale in sh280.
- **Render a intervallo sbagliato, a fotogramma singolo giusto** nelle scene con un Gelo annidato (sh260 dentro)
  piu' il proprio (sh280; sh290/sh310 prima della correzione). Rifatti fotogramma per fotogramma, sovrascritte le
  V01, ricaricati su Kitsu. Causa NON indagata: voce aperta.
- **Resolve bloccato** riscrivendo (`cat >`) un mp4 che teneva aperto: regola nuova, un media aperto non si
  riscrive mai sul posto.
- **`extras` che si moltiplica**: circa 150 GB di doppioni annidati per sotto-scena nei progetti Cartoon School.
  Voce P1 aperta in ANIMATIC_TASKS.
- **Montaggio di Altopascio in Resolve**: shot a sync col MIX (offset 705 fotogrammi), testa e coda per i cartelli.
  Spec e XML in `05_montaggio/`. Le dissolvenze le ha corrette Franco.
- **sh080**: chiavi messe anche sulle colonne vuote delle ali di profilo. Voce aperta.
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

