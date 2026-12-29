# Ztoryc — il lavoro aperto (ANIMATIC_TASKS)

> **Riordinato il 2026-09-24** su richiesta di Franco: qui resta SOLO il lavoro
> vivo, con i suoi dettagli tecnici. Le **priorita'** stanno in
> `~/ZtorYc/ROADMAP_1.0.md`. Tutto cio' che e' chiuso e' in
> `ANIMATIC_TASKS_ARCHIVE_2026-09.md` (e prima ancora `_2026-05`), senza
> niente di perso: si cerca li' il *perche'* di una scelta.
> Copia integrale di prima del riordino:
> `/Volumes/ZioSam/tahoma2d-workspace/reference/backup_docs/`.

## Come si tiene questo file — perche' le voci chiuse risultavano aperte

Il 24/09 una verifica ha trovato **una ventina di voci segnate aperte che erano
chiuse da settimane**. Le cause, e la regola che ne esce:

1. **La stessa voce viveva in piu' posti** (segnalazioni del 19/7, lista del
   2/8, Priority Order, blocco del 18/8...): chi la chiudeva ne aggiornava uno.
   → **Una voce, un posto solo.** Se serve citarla altrove, si mette un rimando.
2. **Lo stato era scritto a mano, a fine sessione**, e la chiusura avveniva a
   meta' sessione nel codice. → **Si chiude quando si committa**: nello stesso
   giro la voce passa nell'archivio, con commit e data.
3. **«Da collaudare» restava tale**: la conferma di Franco arrivava a voce, in
   chat, e moriva con la chat. → la conferma si scrive quando arriva.
4. **Commit che sistemavano voci senza nominarle.** → il messaggio di commit
   cita la voce, e la voce il commit.
5. **La macchina Windows scrive nel repo, non su Drive** (vedi AGENTS.md,
   «sessione chiusa», punto 4).

## LEGEND

- BUG = existing code that is broken
- NEW = feature that does not exist yet
- MOD = existing code that needs modification

---

## Categorie

Ztoryc (storyboard, animatic, thumbs) · ZtoRig / personaggio · Puppetoonz ·
Kitsu / produzione · Pipeline AI (Anymatix) · Blender · Infrastruttura.
Anymatix e Blender oggi non hanno voci tecniche aperte: il loro stato e le
prossime mosse sono nella ROADMAP. Kitsu ne ha una dal 2026-09-26 (automazione
degli status).

---

## 📋 DA RICORDARE A FRANCO a «nuova sessione» — test e controlli (chiesto da Franco il 29/11)

> Si propone TUTTO nel recap d'apertura. Una voce esce da qui quando Franco l'ha provata o decisa
> (e va nell'archivio con la data).

- [ ] **⌘V delle chiavi al loro posto** (`d7f555d4b`): chiavi a 5, 10, 20; copia la 5, ⌘V sul 10 → la 20
  resta al 20; ⌘Z; Paste Special → Paste Insert Keys sul 10 → la 20 passa al 21.
- [ ] **Paste Into (⌘⌥V) con chiavi copiate non fa niente**: il comando delle celle copre quello delle
  chiavi in `TCellSelection::enableCommands` (cellselection.cpp, ~2000). Decidere: sistemarlo o lasciarlo
  (⌘V ora fa gia' quel lavoro).
- [ ] **Camera Shake prima del tremolio** (`ztorycamerashake.cpp:89-94`): con una chiave Speed In/Out prima,
  il movimento prima del tremolio cambia un poco? (Function Editor, curva X della camera)
- [ ] **GPU Hang dopo l'aggiornamento di MobileDevice** (28/11 21:16): contarli con
  `/usr/bin/log show --last 1d --predicate 'eventMessage CONTAINS "Caused GPU Hang"'`; se finiti, Sidecar
  era la pista.
- [ ] **Secondo ⌘Q durante «Render, Then Quit»** — DECISO da Franco il 2/12: chiede di nuovo («Stop Them
  and Quit» / «Keep Waiting», predefinito aspettare). Fatto in `dab2fcf01`, da provare.
- [ ] **Anteprima dei filmati nel Browser** (`17adbe816`): aprire una cartella con un .mov e vedere
  l'icona comparire subito, senza ffmpeg che lavora per minuti.
- [ ] **Coda dei render, la parte nuova del 2/12** (`ad0bc8f30`, `03dbf9c27`, NON collaudati): al prossimo
  avvio dopo una coda deve comparire «Render queue report» (esito di ogni render + Kitsu); un tcomposer
  morto all'avvio viene rilanciato una volta; la coda lanciata da «Render, Then Quit» ora apre il server
  dei messaggi (porta 10545), che era la causa del crash di sh660.
- [ ] **Shear del controller Plastic con Flip H**: non corretto (solo sposta e ruota, `b0f54392b`). Chiedere
  a Franco se lo usa.
- [ ] **MCP di GroundZero in sola lettura** (installato il 2/12, `/Applications/GroundZero.app` 1.8.1,
  registrato in Claude Code come `groundzero-live`): Windows → Live Automation → *Inspect only* →
  Connect, poi una sessione NUOVA di Claude Code. Serve a capire come ci si trova prima di decidere
  il nostro (`DESIGN_ztoryc_mcp.md`, quattro decisioni aperte in § 8).
- [ ] **Altopascio, personaggi in Puppetoonz** (fuori dal repo): i sette `.ptz` in
  `MODELPACK/CH/lavorati/` (rana, orso, scimmia, gorilla, gufo, elefante, comparse_2) — fonemi dati
  a occhio, gruppi «da sistemare», rana pezzo 21 (bocca attaccata al corpo). Franco li sta guardando.
- [ ] **macOS 26.7.3** da installare a mano (NON la 27: Ztoryc non provato).
  3/12: Franco aggiorna DOPO la consegna del lavoro in corso. Gli dicono che GroundZero gira sulla 27:
  buon segno ma non prova per Ztoryc (librerie Homebrew diverse). L'aggiornamento in sospeso si
  prepara da solo e occupa spazio (istantanea `MSUPrepareUpdate`, Preboot 15 GB): probabile causa del
  disco interno pieno del 2/12 che ha fermato Docker/Kitsu.
- [ ] Collaudi gia' in lista piu' sotto, ancora aperti: chiavi Speed In/Out fra valori uguali
  (`0b6962162`), lucchetto lazyData all'apertura (27/11 notte), correzioni review del 27/11 (`5844ec8fd`),
  mesh `d7ea2643b` (20/11), personaggio aggiornato all'apertura (`f51ba9b2a`).

## 🛑 SOSPESI PER DECISIONE DI FRANCO — non riproporli

- **La parola «Scene» al posto di «Shot» nell'interfaccia** — NON si fa (Franco, 23/12): «scene» da noi ha gia' le categorie
  storyboard, shot, character e plain. Resta solo il **prefisso** `sh`/`sc` (o uno scritto a mano), scelto alla creazione dello
  storyboard e poi fisso, con un «?» che spiega i due termini. Il file si chiama «TNZ» (`1b4887fdc`).
- **Dissolvenze indipendenti dalla sottoscena (giunta nel `.ztoryc`)** — NON si fanno (Franco, 21/12):
  «nella sottoscena e' giusto avere la segnalazione dei frame extra; se riusciamo a gestirle restano cosi'».
  Il formato delle dissolvenze non cambia per la 1.0; i difetti si correggono operazione per operazione.
  Discusso anche (21/12): copie condivise con dissolvenze diverse (materiale nella sottoscena, lunghezza
  per giunta) — «lasciamo cosi' com'e'». Resta: Copy di uno shot con dissolvenza = Clone con avviso.
  Dissolvenza aggiunta DOPO a uno shot con copie condivise: provato il 21/12, il film restava giusto ma
  l'originale si prendeva le colonne XD della copia. ✅ FATTO 21/12, `fbb92169f` (Franco: «fai la 2»; collauda lavorandoci):
  `onTransitionChanged` chiede prima «Clone and Change Dissolve / Cancel» (`resolveSharedShotsForDissolve`),
  clone e dissolvenza in un solo ⌘Z. Prova `ZTORYC_TEST_COPYDISSOLVE`.
- **Exclude from Panels: i testi di un pannello che sparisce passano al pannello prima, senza chiedere** —
  «va bene così» (Franco, 18/12). Niente richiesta di conferma in piu'.
- **Thumbs: tenere selezionato il pannello dopo Merge** — «no, direi che non serve» (Franco, 18/12). Per dividere si riclicca il pannello.

> Leggere PRIMA di proporre qualsiasi cosa. Sono voci ancora aperte piu' in
> basso, ma Franco ha deciso di lasciarle stare: una sessione che le rilancia
> gli fa perdere tempo. Si riaprono solo se **lui** le riapre, o se il sintomo
> ricapita da solo lavorando.


- **Edit in Place nello shot editor** (14/12): NON si tocca. Dentro una sotto-scena, con Edit in Place
  acceso, spostare la camera fa scorrere il disegno al contrario nel viewer (`sceneviewer.cpp:2527-2537`,
  `viewAff * aff.inv()`: l'affine della sotto-scena nella madre contiene la camera dello shot). E' Toonz di
  serie e i dati restano giusti. Franco lo spegne a mano (Scene → Toggle Edit In Place) quando anima la camera.
- **Upload automatico delle anteprime degli asset su Kitsu** (13/12): NON si fa. Le anteprime dei file
  linkati vanno gia' su Kitsu al passo 6 della sincronizzazione (`ztorykitsusync.cpp`, dal 27/09), e
  ricaricate solo se il file cambia. Franco: «se basta sincronizzare lasciamo cosi'». Niente watcher,
  niente sync periodica.

- **Tasto L del Board (frecce della luce) preso da «Loop»: si lascia così (Franco, 13/12).** `mainwindow.cpp:3026`
  da' «L» a MI_Loop, che vince su `StoryboardPanel::keyPressEvent`; si usa il pulsante delle frecce. Una
  correzione (ShortcutOverride in `eventFilter`) era stata fatta e compilata per un malinteso e poi tolta:
  non riproporla. Resta solo il tooltip che dice «(L)».
- **Doppia conferma all'uscita (scena, poi i disegni modificati) e' voluta (Franco, 13/12).** Dopo «Discard
  Changes» arriva «Save Changes / Quit Anyway» per i livelli: non e' un difetto.

- **Plastic, IK e fisica: si sta alla finestra (Franco, 12/12).** Il lavoro sul rigging fra i fork lo
  lasciamo fare a loro: Rodney ha in OT-Dev tre PR aperte, ferme dal 18/10 (#248 Modern Bones sullo
  Skeleton tool, ispirate ad Animation:Master; #212 Constraints; #249 Bullet Physics), e groundzero
  ha la sua IK del Plastic (#17, 25/10, su IKEngine, senza pin). Niente commento sulla #17: Franco ne
  parlera' con Rodney in privato. Quindi: non proporre di avviare da noi la fisica (la spec Box2D di
  Claudio resta in attesa) ne' un modello di ossa nuovo. Il coordinamento l'abbiamo chiesto
  pubblicamente nella discussione #229 di groundzero; si riapre se rispondono o se Franco lo riapre.
- **Convertitore .doc/.docx → .fdx dentro Ztoryc — NON SERVE (Franco, 2/12).** Il pannello dello script
  apre gia' .txt/.docx/.odt (e ora .doc sul Mac) con le regole da sceneggiatura; le regole sono state
  rifinite invece (vedi voce da collaudare).
- **Lip sync scritto su un livello bocche spento — SI LASCIA COSI' (Franco, 28/11).** sh370 aveva due
  livelli bocche uguali e il lip sync e' finito su quello nascosto; proposto di segnare i livelli spenti
  nella lista dell'Assign Mouth Drawings: «lascia così».
- **Interpolazione dei replicatori fra i disegni chiave** (Mirror, Star, Grid, Affine, Jitter): oggi cambiano a scatti, solo le guide degli assistenti si interpolano. Franco, 2026-10-24: «non credo abbia molto senso per ora, lasciamo così».
- **Esc per uscire dallo shot — TOLTO (Franco, 19/10).** Nel visore Esc serve agli strumenti (selezione,
  polilinea) e creerebbe confusione; si esce col **doppio clic sullo shot in cui si e'** (vignetta, clip
  della timeline, Monitor — `6b96cdb12`).
- **Protezione dei colori a ogni tratto vettoriale — NO (Franco, 19/10).** Fotografare i colori di tutto il
  disegno prima di ogni tratto e rimetterli dopo coprirebbe il colore che si perde, ma rallenta il disegno
  e non dice la causa: si cerca la causa vera (voce fra gli aperti del 19/10).
- **Type tool / testo con l'editor dei pannelli — lasciato a Rodney (Franco, 19/10)**: ci sta lavorando lui.
- **Controllo dell'episodio su «Upload shot previews», e verifica degli altri tracker delle scuole — NON SERVE (Franco, 25/10).**
  Upload previews usa l'id memorizzato senza guardare l'episodio; il push ora scarta gli id di un altro episodio
  e li sostituisce, Cascina e' ripulita.

- **Il Clone NON copia dialoghi, azione e note dello shot — SI LASCIA COSI'**
  (Franco, 2026-09-24; riconfermato il 18/12: «clona solo l'immagine»). Lo shot clonato non si porta dietro l'audio, che resta
  nella timeline: *«non ha senso che cloni anche il testo dello shot»*. Il
  testo (dialogo/azione/note per pannello, note e note VFX dello shot)
  descrive il MOMENTO del racconto, non il disegno; copiarlo attribuirebbe due
  volte la stessa battuta e confonderebbe la mappatura dalla sceneggiatura.
  Era la voce B14 della road map 1.0. **Non riproporla.**
- **Room TRADITIONAL (task 38) — RIMANDATA** (Franco, 2026-09-24): *«può
  aspettare, c'è tutto un lavoro da fare sulle room»*. Va dentro un
  ripensamento generale delle room, ancora da definire. Le verifiche fatte
  (cleanup gia' nel codice, scansione tolta da Tahoma nel 2020, HP ENVY 4520
  in wifi → eSCL) restano scritte nel task 38.
- **Entrando in uno shot il VISORE resta sul primo fotogramma — SI LASCIA
  COSI'** (Franco, 2026-09-23). Dal 2026-09-21 entrando in uno shot la cella
  corrente dell'xsheet va su Col1 e sulla riga del MARK OUT, cosi' si allunga
  in fretta la durata dei disegni. Il visore pero' mostra il PRIMO fotogramma
  della colonna, perche' la testina e' governata dal frame handle separato
  dell'animatic, che viene messo di proposito sulla riga dello shot
  nell'xsheet principale.
  Franco ci ha pensato e ha deciso di lasciarlo: *«forse è un caso
  particolare, lascia così»*. Portare anche il visore sul mark out vorrebbe
  dire che entrando in uno shot si vede l'ULTIMO fotogramma invece del primo
  — comodo per allungare, scomodo per vedere da dove parte lo shot.
  **Chi lo vuole ha gia' il comando**: «Last Frame», scorciatoia predefinita
  ⌥. (Option punto). Verificato nel codice: pilota il pulsante «ultimo» del
  FlipConsole, che usa `to = m_markerTo` quando i marker ci sono — e dentro
  uno shot ci sono sempre. Quindi porta sul mark out, non sulla fine scena.
  **Non riproporlo** come difetto.
- **I crash e i problemi sulle SCENE VECCHIE** (2026-08-14): *«per quanto
  riguarda i crash e i problemi con scene vecchie lascerei stare, vediamo se
  ricapita lavorandoci»*. Coperti da questa decisione:
  - crash su «Salva sotto-scena come scena», mesh non trovate
  - il pin va sul vertice sbagliato su scene precedenti all'IK
  - il personaggio «parte» manipolando le anche — solo su animazioni vecchie
- **L'IK resta com'e'** (2026-08-14): dopo la prova col rilevatore di
  ribaltamento, Franco: *«mi pare piu' stabile e controllabile di quel che
  ricordavo, forse possiamo lasciare l'ik com'era»*. Branch
  `feature/ik-pole-vector` non mergiato. Non riproporre annealing ne' pole
  vector senza un sintomo nuovo.
- **Otter (il secondo fork)** — ⚠️ **NON PIU' SOSPESO, ma nemmeno da fare
  adesso** (Franco, 2026-08-16): *«su Otter sono gia' praticamente convinto e
  dobbiamo lavorare COME SE fosse gia' cosi', pero' non ho urgenza di metterlo
  in atto subito»*. Sostituisce il «ci sto ancora ragionando» del 2026-08-13.
  **Cosa vuol dire in pratica**: le scelte di progetto vanno prese tenendo
  separati storyboard/animatic (Ztoryc) e character animation (ZtoRig,
  deformatori, fisica, auto-shadow → Otter), senza pero' spendere tempo nella
  separazione vera. Non proporre il fork come lavoro; non incrociare i due
  mondi in modo che poi separarli costi. Vedi `COMPETITIVE_ROADMAP.md` sez. 8.
- **Import FLA come nuova scena — NO (Franco, 20/10).** In Ztoryc una scena si crea e si salva prima;
  l'import va sempre nella scena aperta, come sotto-scena o come colonne. Niente terza scelta.
- **Comando «Import Tahoma Perspective Grid» negli assistenti — NO (Franco, 20/10: «a che servirebbe?»).**
  Si tengono tutti e due i sistemi; il pennello sceglie con il menu **Guides: Off / Grid / Assistants**.
- 🆕 **OpenPose ↔ scheletro Plastic** (2026-09-29, design, nessun codice):
  export della posa verso ControlNet e import di animazioni estratte da video,
  una tabella di corrispondenza per personaggio in comune. Prima prova su un
  personaggio dalle proporzioni umane. Vedi `DESIGN_openpose.md`; § 8 dice cosa
  procurare prima di cominciare (un JSON vero da DWPose, il personaggio, un
  video di prova).
- **Debito dal 29/09 (deciso da Franco):** `ztoryc-reviewer` in modalita' «debito» sui file
  del 29/09 — `tcolumnfx.cpp`, `plasticdeformerfx.cpp`, `kitsuconnectdialog.cpp/.h`,
  `kitsuclient.cpp/.h`, `ztorykitsusync.cpp`, `ztoryproductionpanel.cpp/.h` — e
  collaudo delle modifiche Kitsu (popup di riconnessione, conferma col nome).

- 🐞 **DUE DIFETTI ZtoRig segnalati usandolo** (Franco, 2026-08-16, mentre
  costruiva il primo personaggio). Non affrontati subito per sua indicazione
  («pero' ora chiudiamo quello che manca sul lipsync»), ma registrati perche'
  vengono da uso vero, non da ispezione:
  1. **Lo sculpt non crea la correttiva su un braccio.** Parole sue: «non mi
     funziona lo sculpt su un braccio non riesco a fare la correttiva». Da
     riprodurre: quale osso, se succede anche su altri arti, se la correttiva
     non nasce o nasce e non si vede nella traccia in gradi.
  2. **`Show SO` resta acceso spegnendo `Order`.** Attivando Order si accende
     Show SO (voluto), ma disattivando Order non si rispegne. E' uno stato che
     si accende in coppia e si spegne da solo: il classico toggle che ricorda
     di accendere e non di ricordare com'era prima.

- **ZtoRig — FERMATO IN PAUSA** (2026-08-14, dopo il collaudo della traccia in
  gradi): *«le correttive impostate cosi' vanno bene [...] riguardo la parte
  ZtoRig mi fermerei un attimo visto che e' piuttosto laboriosa, ma gia' cosi'
  abbiamo degli strumenti utilissimi»*. **Non e' abbandonato, e' in pausa**: si
  riprende quando lo dice lui. Due cose gia' decise, da fare quando si riapre:
  - **evidenziare meglio il diamante della posa che si sta editando** (piccola,
    UI). Vedi la grammatica del diamante in `ztorykeydiamond.h`.
  - **modalita' rig vs modalita' animazione**: in modalita' rig queste
    operazioni **non devono generare chiavi di animazione** — sono modifiche al
    rig del personaggio, come la modalita' «build skeleton». Riferimento
    esplicito di Franco: anche Harmony ha una modalita' Animate e una in cui non
    anima davvero. Stessa direzione gia' registrata il 2026-08-14b (Sculpt e
    Order fuori da Animate).
  - Resta valido, per quando si riapre: il **taglio automatico sulla giuntura**,
    la strada emersa dal disco parcheggiato (memoria
    `project_ztorig_joint_disc`).


---

## 🎬 Ztoryc — storyboard, animatic, thumbs

### 🚧 QT 6 — ramo `experiment/qt6`, si decide il 31/01 (ROADMAP)

- ✅ 27/12: build di prova macOS, Windows (run 52104018496) e Linux (run 52109373958) compilano e partono.
- [ ] Penna su Windows, WinTab e Windows Ink: Companion 2, e Z840 con la Huion **prima** di mettere Linux sulla Z840.
- [ ] Linux su una macchina vera: Mac Pro 2013 con Ubuntu 26.04 (`ssh macpro`), audio compreso.
- [ ] Mai provati: lip sync, miniature, camere, salva e riapri, cambio progetto, ZtoRig, export, Kitsu; spenti: traduzioni e script.
- [ ] Confezionamento macOS. Prima del merge togliere `kTrialSuffix` da `main.cpp`.
- [ ] Dalla review (`reviews/2026-12-28_reviewer.md`): la prova e lo Ztoryc installato **non si avvisano** se aprono la stessa scena
  (provare solo su copie); script macOS ancora su `qt@5` e senza guardia di pubblicazione; CSV senza BOM per Excel; minori.
- [ ] Prima di un rilascio Qt 6 (`reviews/2026-12-28_license.md`): FFmpeg di Qt Multimedia, avviso su Qt, inventario librerie, `linuxdeploy`.

### 🚧 PRIMA DEL PROSSIMO RILASCIO macOS — togliere la tastiera virtuale di Qt (licenza)

- [ ] `QtVirtualKeyboard` e' solo GPL (o commerciale) ed e' nel pacchetto Mac: framework (`tahoma-buildpkg.sh:280`), plugin
  `platforminputcontexts/libqtvirtualkeyboardplugin.dylib` e cartella `PlugIns/virtualkeyboard`. Ereditato da Tahoma2D.
  Visto nella 0.22.0 installata. Tocca il confezionamento: serve una build vera (checklist 4-bis).

## 🆕 Aperti dopo la 0.20.0 (07/11)

### 🚧 PRIMA DELLA 0.23 — dalla review del 23/12 (`reviews/2026-12-23_reviewer.md`), nessun bloccante
- [ ] Minori: validatore del prefisso scritto a mano; scelta riscritta se la finestra ricompare; roll con «Clone and Fit», la
  dissolvenza dello shot clonato non si accorcia (da collaudare); limite di 10 minuti sulle POST piccole.
- [ ] Debito: `ZtoryStartupDialog` forse mai creato; tre formattazioni diverse del nome shot.

### 🚧 RILASCIO 0.23 — cosa manca (24/12)
Tutti i pacchetti sono online dal 24/12 (macOS dalle 15:34, run 51550207521 al quarto tentativo; firma sul DMG montato
`exit=0` su Intel e Apple Silicon, minimo macOS 15, note definitive applicate). Il resto e' in archivio.
- [ ] YouTube: i link nelle descrizioni non sono cliccabili finche' il canale non fa la verifica una tantum (Franco o Rodney).
- [ ] YouTube: controllare che i capitoli di «Overview, Part 2» compaiano (alla pubblicazione non c'erano ancora).

### 🆕 Aperti il 24/12 — copie, trim dei pannelli (chiusi nella 0.23.1: vedi archivio), minori
- [ ] Minore, da prima: l'uuid di uno shot incollato nasce al salvataggio; annullando un'azione fatta prima di quel salvataggio
  ne riceve uno nuovo (se era gia' andato su Kitsu, il legame si perde).
- [ ] Da capire: roll fra due copie, lo shot di destra si allunga (155) ma il suo ultimo pannello resta a 84 invece di 88.
- [ ] `changePanelDuration`: l'indice `panel` e' riusato dopo l'accorciamento della dissolvenza (review C2).
- [ ] Riconteggio rimandato del Board: se il Board non corrisponde alla scena salta fino alla modifica dopo (review C3).
- [ ] Timeline, shot largo meno di ~12 pixel: il bordo dello shot copre quello dell'ultimo pannello; ingrandendo si prende.
- [ ] Shot in animazione piena (pannelli a griglia, es. sh010 di Messina): trascinando il bordo di un pannello lo shot si
  accorcia ma i bordi tornano sulla griglia. E' la regola del 18/08, ma a vedersi confonde: decidere con Franco.

### 🆕 Aperti il 23-24/12 — dalla review prima della 0.23 (`reviews/2026-12-23_reviewer_pre023.md`), minori
- [ ] `captureDslrImage` con un Test Shot ancora in arrivo; la correzione della lente usa la calibrazione caricata in quel momento,
  non quella dello scatto; il messaggio dice «photos» anche per una sola.
- [ ] Scene Type… (`ztorysceneclass.cpp:578`) scollega la fotocamera senza avviso.
- [ ] `fuji_report.py:355-374` e `:456`; il README del kit non cita il saluto alla fotocamera e i valori esadecimali.
- [ ] Uscire da Ztoryc con la Fuji collegata: non verificato.
- [ ] Casella degli asset all'export (`f0a26e958`): non provati la scelta ricordata, gli shot senza breakdown e un vero
  export con «Shots to New Project…».

### 🆕 CI — il sorgente di espeak-ng dipende dal solo job macOS (24/12)
- [ ] Il sorgente GPLv3 di espeak-ng lo allega solo `macOS_build.yml:528-557`. Se Windows e Linux escono prima (0.23.0), i loro pacchetti
  restano senza. Nella 0.23.0 l'ho allegato a mano (stesso file della 0.22.0). Spostarlo in tutti e tre i workflow, o nella checklist.

### 🆕 Visti il 24/12 registrando il tutorial «Overview, Part 2» (build 0.23.0), minori
- [ ] Global Key con «Plastic»: il pulsante chiave del viewer mette anche la chiave della trasformazione (`UndoSetKeyFrame`,
  `stageobjectutil.cpp:287` e `:363`, guarda solo se la scelta e' diversa da zero); `setGlobalKeyframe` (`:160`) la rispetta.
- [ ] Function Editor: «Fit Selection» dopo una selezione a riquadro, senza curva corrente, porta la vista all'origine e la curva sparisce.
- [ ] ZtoRig, Poses: dopo ⌘Z su «Record Pose as Action…» la riga resta e la × non fa niente (`ZtoRigPanel::onRemove`, `ztorigpanel.cpp:2195`).
  Si aggiorna cambiando colonna. Correzione probabile: `rebuild()` anche su annulla e ripeti.
- [ ] Commento superato in `ztoriglibrary.cpp:1600`: dice che le novita' della library entrano da sole in ogni scena; dall'11/12
  in uno shot si chiede.
- [ ] ZtoRig, Mouths: con le bocche in una sotto-scena (`sub_1` di GUFO_v2) le miniature sono illeggibili. Causa non cercata.

### 🆕 Visti il 24/12 registrando il tutorial «Lip sync» (Sofia, sh130 di Messina, copia; build 0.23.1), minori

- [ ] Lip Sync in uno shot esportato: chiede di scrivere il dialogo («No dialogue in this shot») anche se lo Shot Board accanto lo mostra in sola lettura. Potrebbe proporlo gia' scritto.
- [ ] Lip Sync, terza riga: dice «done» appena si apre «Assign Mouth Drawings», prima di Apply.
- [ ] «Assign Mouth Drawings» e ZtoRig ▸ Mouths si aprono sul primo elemento della lista (qui la sotto-scena dello sfondo), non sul personaggio del dialogo o della colonna selezionata.
- [ ] ZtoRig ▸ Mouths, tendina «Set» troppo stretta: i nomi si leggono «sofi…FIA)», tutti uguali.
- [ ] ZtoRig ▸ Mouths: cambiando personaggio resta la scritta «Sets read from CARABINIERA» anche con SOFIA scelta.
- [ ] ZtoRig ▸ Mouths, miniature delle bocche in una sotto-scena: la bocca e' minuscola e fuori centro, quindi alzando lo zoom esce dal riquadro (sembra vuoto). Si rimedia trascinando il riquadro e poi zoomando; potrebbe inquadrarsi da sola. Probabile stessa cosa della voce di `sub_1` di GUFO_v2 qui sopra.

### 🆕 Dalla review del 24/12 (`reviews/2026-12-24_reviewer.md`), dopo la 0.23
- [ ] «Open Project» cambia progetto prima di chiedere di salvare (`startuppopup.cpp:2044`, `projectpopup.cpp:458`, `:799`).
- [ ] Minori: scena vuota all'avvio (`startuppopup.cpp:2118`); Fuji con disco pieno o anteprima aperta altrove (`stopmotion.cpp:2165-2188`,
  `jpgconverter.cpp:118`); copie in `+extras/<shot>` sostituite prima della domanda sul `.tnz` (`ztoryassetimport.cpp`).

### 🆕 Dal controllo licenze del 24/12 (`reviews/2026-12-24_license.md`), dopo la 0.23
- [ ] Testi di licenza mancanti in `stuff/doc/LICENSE/` per librerie incluse nel pacchetto macOS: `libgfortran`, `libquadmath`,
  `libgcc_s`, `libglib`, `libintl` (da verificare sul DMG).
- [ ] `ci-scripts/osx/tahoma-buildffmpeg.sh`: manca un `\` dopo `--extra-libs`, le opzioni `--enable-*` seguenti sono ignorate.
  Cambia la build di ffmpeg: con una tornata di CI, non a ridosso di un rilascio. Forse anche per Tahoma2D.

### 🆕 Visti registrando il tutorial export (23/12) — da guardare, nessuno blocca
- [ ] Save Scene Version chiede se la versione nuova entra nel tracker: domanda poco chiara.
- [ ] La barra di stato resta su «Scene: NibAndDot_SB» quando il titolo dice SB1/SB2/SB_v2, e su «749 Frames» dopo un ripple.
- [ ] Le scene degli shot risultano modificate appena aperte.
- [ ] Export Layout ricorda la cartella di un altro progetto.
- [ ] Dopo lo sblocco dello storyboard la versione nuova si apre in Ztoryc X col viewer non adattato.
- [ ] Gli asset importati all'export hanno un solo fotogramma di esposizione.
- [ ] Sync con Kitsu: la domanda diceva «upload 0 asset previews», poi ne ha caricate 4.

### 🎥 Stop motion Fuji X-E2 — aperti al 22/12 (report `reviews/2026-12-22_reviewer_fuji.md`)

> Fatto e collaudato il 22/12 (`5652298bd` … `02edcd545`): live view, scatto, anteprime e originali, tempo/diaframma/ISO,
> fuoco col quadratino, bordo arancione, elenco salvato, avviso di camera persa.

- [ ] **Anteprima stantia** (vista il 22/12): le anteprime di due scatti consecutivi (B.0023, B.0024) erano lo stesso
  file, gli originali diversi. La camera puo' rimandare la foto precedente: da riprodurre muovendo il soggetto.
- [ ] Il primo clic su «Download originals» dopo una ripresa rifatta non ha scaricato; il secondo si' (causa ignota).
- [ ] **Calibrazione lente per la Fuji** (22/12 notte): scritta e compilata, **non provata e non committata**
  (`stopmotion.cpp/.h`, `stopmotioncontroller.cpp`). Poi CHANGELOG, anche per `9ae18ab17` (trasparenza con Move point).
  **23/12: provata da Franco sul 18-55 a 18 («qualcosa fa»)**; da confrontare sulla foto scattata, perche' i JPEG
  Fuji sono in parte gia' corretti. Aggiunto il nome del profilo in uso e il file Fuji senza nome del computer
  (era l'indirizzo IP). Committata e pushata (`eb8cc34ac`). **Da collaudare:** la correzione sulla foto intera e sugli originali.
  Il 23/12 una ricompilazione ha cancellato i file (`rsync --delete` di stuff nel bundle): ripristinati, escluso
  in `toonz/CMakeLists.txt`. **Da risolvere coi profili:** stanno dentro l'app, quindi un aggiornamento li perde.
  23/12: Test Shot con la Fuji (provato) e conteggio di «Download originals» senza le prove (`af299a0cd`; il conteggio
  e' da guardare).
- [ ] **Cercare tester con altre fotocamere** (Franco, 23/12): script `tools/fuji_wifi_probe/fuji_report.py` (+zip),
  provato sulla X-E2 con tutti i passi riusciti. Manca: pubblicare il post (bozza data in chat) e leggere i resoconti.
- [ ] **Profili di calibrazione per obiettivo** (e focale), da scegliere in un menu — dopo il collaudo (Franco, 22/12).
- [ ] **Istogramma e avviso di zone bruciate** per la Fuji, dal live view (indicativi) — dopo la calibrazione
  (Franco, 23/12, dal confronto con le room di Dragonframe). Oggi l'istogramma e' collegato solo alle webcam.
  DMX e motion control: lasciati da parte finche' non c'e' l'hardware per provarli.
  **23/12: fatto, visto da Franco, commit `d7f2f66d7`**. Con la
  calibrazione accesa gli eventuali bordi neri della correzione contano nel «Black %».
- [ ] Consigliati 3-12 della review (foto identificate solo dal numero, elenco che puo' perdersi, scatto fallito che
  scollega, tasti assorbiti con Move point, controlli Fuji visibili con la webcam, ecc.).
- [ ] Provare su **Windows e Linux**: compila (CI del 23/12), mai provata con una fotocamera.
- [ ] Prova lunga con la **finta batteria** (ordinata il 22/12).
- [ ] **Shutter e ghiera dei tempi** (collaudo di Franco, 27/12, build Qt 6): collegata la X-E2 con la ghiera su **A**
  e spostata dopo, `<` `>` dello Shutter non agiscono; disconnettendo e ricollegando funzionano. In pratica: ghiera fuori da
  **A** (su **T**) prima di collegare. Causa non verificata. Solo annotato, niente avviso nel pannello.
- [ ] Mano vicinissima: a volte verde ma sfocata — confrontare con l'app Fuji.
- [ ] ~~SCANOSS sui file della giornata~~ (confronto locale del 23/12: niente); commento sull'identificativo del saluto (e' quello di libfuji).

### ⏸️ RIMANDATO (Franco, 27/12) — test Nikon D3400 su Windows (stop motion, gphoto2)

Non ancora provata. Si fa in futuro, con Zadig (driver WinUSB) a mano. Da sapere:
senza Zadig Ztoryc la vede? Con WinUSB funzionano live view e scatto? Ripristinato
il driver, ricompare in Esplora file? Solo se il test riesce: nel pannello Stop
Motion un interruttore Windows ⇄ WinUSB, limitato alle Nikon (libwdi: licenza da
controllare).

### 🚧 BLOCCA LA 1.0 — export verso OpenToonz e Tahoma2D da verificare (Franco, 19/12)

> ⏸️ **QUANDO: ULTIMO PASSO prima del rilascio della 1.0**, a 1.0 pronta (Franco, 20/12). Non proporlo prima:
> vale per tutta la voce, maschere verso OpenToonz comprese.


- [ ] File › Export › Ztoryc › Shots to New Project (fatto il 04/07, `36e2c70cc`): da allora il codice e' cambiato molto e la
  prova completa NON e' stata rifatta. Su una **copia**, mai nel progetto vero; aprire nelle app ufficiali
  (`/Applications/OpenToonz`, `/Applications/Tahoma2D`), segnando la versione provata.
  Per tutti e due i bersagli, controllare:
  - il progetto e la scena si aprono senza errori ne' livelli mancanti; i tre modi di organizzare gli asset;
  - numero di fotogrammi, esposizioni (implicit hold → espliciti in OT), chiavi, camera e pegbar;
  - livelli vettoriali, Toonz raster, raster, PSD a gruppi; palette; nomi con `_` e `-`;
  - audio dello shot: presente e a tempo;
  - **maschere**: OpenToonz ritaglia la colonna dopo la maschera, noi quella prima (19/12): invertire nell'export OT;
  - dissolvenze, shot copiati (Copy) e clonati;
  - cio' che c'e' solo in Ztoryc: assistants in Tahoma, ZtoRig/plastic, Speed In/Out, colonne escluse dai pannelli, effetti.
    Deve aprirsi lo stesso, e cio' che si perde va detto all'utente;
  - **render dello stesso fotogramma** in Ztoryc e nell'app ufficiale, confrontati (singolo E intervallo).
  Edge case noto: se lo shot viene rinominato per nome gia' esistente, il `.ztoryc` non lo segue.
  Quando: una prima passata PRIMA del corto di gennaio, l'ultima prima della 1.0.

### 🟡 CORRETTO il 19/12 (`bf36f2117`, provato coi render e da Franco con Pip-Walk) — i `.pli` di altri fork si aprivano vuoti (dalla 0.19.0); restano due punti aperti

- **Sintomo:** le scene di ThreeStars (`featurerequest/Production`) si aprono col solo fondale: tutti i livelli
  vettoriali mancano, senza nessun messaggio.
- **Causa:** il tag PLI **27** vuol dire tre cose diverse. Da noi «region finding mode» (dal port FLA,
  `de990b73d`), in GroundZero `HIDE_LINE_SEGMENTS`, nella build di ThreeStars un terzo dato non identificato.
  Il nostro lettore lo pretendeva di 2 byte e versione 151, e buttava via il disegno; Tahoma e OpenToonz stock
  saltano i tag che non conoscono.
- **Correzione** (`image/pli/pli_io.cpp`, `bf36f2117`): sotto la versione 151 il tag si salta; se un oggetto
  citato non si trova si esce con un errore invece di girare all'infinito.
- **Provato** con la build corretta (tcomposer): BunRun 1/85/110 e Pip-Walk 10 dai file originali mostrano il
  personaggio, MD5 uguali alla copia col tag rinumerato; cinque livelli v151 veri (import FLA) messi nella stessa scena:
  si vedono gli stessi tre (`flash_000025`, `_013`, `_028`) e mancano gli stessi due (`_009`, `_007`) con la 0.22.0 e con la
  build corretta: nessuna regressione. Perche' quei due non si vedano (fuori campo? vuoti?) non e' stato guardato. Collaudato
  il 19/12 nella build di sviluppo.
- **Aperto:** i file di GroundZero con segmenti nascosti citano il tag dentro i gruppi: daranno errore, non il
  disegno. Proposta (19/12, messaggio preparato, lo manda
  Franco): 27 a GroundZero, 28 a ThreeStars, 30 al region finding mode (Ztoryc e PR opentoonz-dev #267, che e' di ThreeStars).
  Aspettare la risposta prima di toccare il codice; poi scrivere il 30 e continuare a leggere il 27 nei file v151.
- **Aperto:** un livello che non si legge sparisce in silenzio nel render: ci vuole un avviso nel log.

### 🟡 CORRETTO il 19/12 (`b3e903b5b`, collaudato da Franco su Pip-Walk) — resta l'export verso OpenToonz — maschere delle scene OpenToonz

- **Sintomo:** nel grembiule di BunRun le foglie escono dalla maschera.
- **Causa:** in OpenToonz (e GroundZero) la maschera ritaglia la colonna DOPO, in Tahoma dalla 1.6 (`f1c16a263`) e in
  Ztoryc quella PRIMA. Il file non lo dice.
- **Correzione** (`toonzlib/toonzscene.cpp`): all'apertura, se `generator` non e' Ztoryc ne' Tahoma >= 1.6, le maschere
  passano dopo la colonna che ritagliano, sotto-scene comprese. Scene di programmi sconosciuti = regola OpenToonz.
- **Limite:** una scena OpenToonz gia' aperta e RISALVATA da noi prima della correzione resta con la regola sbagliata.
- **Aperto, verso l'esterno:** l'export verso OpenToonz dovrebbe fare il giro contrario (vedi «BLOCCA LA 1.0»): oggi una
  scena nostra con maschere si apre in OpenToonz ritagliata male. Dedotto dal codice, non provato.

### ✅ FATTO il 20/12 (`a14cd925a`, collaudato da Franco su Nib and Dot) — durata cambiata, pannelli e tracker indietro

Da spostare in archivio alla chiusura. Prova automatica: `ZTORYC_SCENETEST=matchcontent`. Comando rinominato «Match Shot to Its Content».

- [ ] **Non provato:** Match su shot con dissolvenza; fluidita' mentre si disegna dentro uno shot con l'auto-match acceso.
- [x] **Kitsu:** «One clip per shot» per i soli shot selezionati — ✅ FATTO il 20/12 (`9046153a4`); l'intervallo from/to funzionava gia'. L'upload dopo l'export manda solo le clip appena esportate. Provato su copia in TIFF; caricamento vero su Kitsu collaudato da Franco il 20/12.

### ✅ FATTO il 20/12 (`8c55214d9`, collaudato da Franco) — auto-matte unito al disegno in Export Layout

- [x] Casella «Merge auto-mattes with their drawing» (`ztorylayoutexport.cpp`, `matteBelow`), accesa di default. Prova `ZTORYC_SCENETEST=layoutmatte:<cartella>`
  su filorosso 7 (copia): PNG e PSD uniti = matte + disegno sovrapposti, 27 disegni.
  Non provati: maschera o alpha lock (restano separati, con avviso), disegno con rig o FX.

### 🆕 Aperti il 18/12 — visti registrando il tutorial storyboard («Nib and Dot»)

- [ ] **Viewer bianco «oltre la fine» (712 su 711): NON riprodotto** il 18/12 sera su `prova_razor_1812`: riproduzione,
  Last Frame e Next Frame si fermano a 711. Bianco solo cliccando il righello oltre la fine (contatore fermo a 711).
- [ ] **Barra ferma su «75 Frames (Sub)» dopo Back to Animatic: NON riprodotto** (4 uscite, SH010 compreso: sempre «711 Frames»).
  Ipotesi dal codice, non verificata: uscendo, `ZtoryLeftPanel` nasconde l'xsheet prima di `notifyXsheetChanged()`, e l'xsheet e'
  l'unico che aggiorna la scritta (`XsheetViewer::changeWindowTitle`); si salva se cambia il livello corrente.

### 🆕 Aperti il 18/12 — dalla review dei cinque commit (`reviews/2026-12-18_reviewer.md`)

- [x] **✅ FATTO 21/12, `ed137eb0f`, Franco collauda lavorandoci — Taglio a meno di mezza dissolvenza dal bordo**: riprodotto (`ZTORYC_SCENETEST=dissolveops` con `ZTORYC_TEST_NEARCUT=1`): l'immagine restava giusta, ma uno shot da 1 fotogramma si teneva una dissolvenza da 12 (XML di montaggio e clip per shot). **Decisione di Franco: si accorcia da sola**, a due volte il pezzo, nello stesso ⌘Z del taglio (`onRazorRequested`). Prova completa delle dissolvenze ripassata.
- [ ] **Merge: le cartelle** del secondo shot restano fuori; il loro stato passa alle singole colonne. Plastic copiata, ma non
  provata: la scena di prova non ha rig.
- [ ] **Kitsu: asset rifiutato** (cambio di tipo o creazione): ora si salta con un avviso e l'invio continua. Compila, ma il
  rifiuto vero NON e' stato provato.
- [ ] **Chiave delle miniature con l'indirizzo del livello** (`shotThumbKey`): un indirizzo riusato ridarebbe la miniatura vecchia.
- [ ] Debito: spezzare `detectAndUpdatePanels`, `mergeShotColumns`, `onRazorRequested` e `runDissolveOpsTest`; `thumbMemory()` e' globale fuori da `ZtoryModel`.
- [x] **Superata dal confronto locale (23/12)**, passato su tutto il codice di Ztoryc: nessuna copia. Prima: SCANOSS sospeso il 18/12 (504): quando torna, scansionare tutto `v0.21.0..v0.22.0` (30 file di codice, `reviews/2026-12-18c_license.md`).

### 🆕 Aperti il 13/12 sera — camera nell'Export Layout (dalla review di `ac12e09e5`)

Report: `~/ZtorYc/reviews/2026-12-13_reviewer.md`.

- [ ] **BUG — soglia del 3% di `classifyCameraMove`** (`storyboardpanel.cpp` ~4519): normalizza lo spostamento
  con `camW / s0`, pollici senza `Stage::inch`: ~50 volte piu' sensibile del voluto. Un pannello puo' dire «Pan»
  nel Board e non avere `direction` ne' `cameraMoves` nell'export (che misura giusto). Unificare in una funzione
  sola; cambia le etichette salvate nei `.ztoryc` → collaudo a mano.
- [ ] **Export Layout — movimenti senza chiavi della camera**: camera figlia di un pegbar animato, o con
  espressioni → il pannello ha `camera` ma `cameraMoves` non lo vede (legge solo le chiavi della camera).
  Shear e path non contano per l'interpolazione; una rotazione pura non e' un movimento per `direction`.
- [ ] **Debito — `exportShotLayout` ~510 righe**: estrarre `buildCameraMoves` / `writeCameraMovesJson` /
  `cameraUnitsJson`, una per volta, collaudo a mano.
- [ ] **Collaudo**: deploy della build con le correzioni della review (compilato solo l'oggetto, l'app era
  aperta) e riesportare sh070; poi il parere di filorosso (nota in
  `reference/prove_export_camera/NOTA_PER_FILOROSSO.md`).
  ✓ Deploy fatto la sera del 13/12 (la build contiene anche le miniature); resta da riesportare sh070.

### 🆕 Aperti il 13/12 tarda sera — miniature nella scheda Assets (dalla review di `128848449`)

- [ ] **Un PSD pesante blocca comunque la UI**: si legge una miniatura per tick, ma ogni lettura e'
  sincrona (`ztoryReadAssetPicture`, piu' la scansione della trasparenza). Lettura in un worker solo dopo aver
  provato che i reader Tahoma dei PSD reggono i thread.
- [ ] **Le miniature si caricano anche a scheda chiusa**: `rebuildAssets` parte su `assetsChanged` anche se
  la scheda Assets non e' mai stata aperta. Avviare la coda solo quando la scheda e' visibile.
- [ ] **Risoluzione del file fatta due volte per riga** (`showAssetLink` + `ztoryAssetPictureFile`): far
  passare il file gia' risolto. Solo se si misura lentezza su un progetto vero.
- [ ] **Cache `~/Library/Caches/Ztoryc/Ztoryc/asset_thumbs` mai potata**: ogni file modificato lascia un PNG
  orfano (chiave con la data). Bassa priorita'.
- [ ] **Scrittura del `production.ztrack` vero alle 23:07:34** durante la prima prova delle miniature: Ztoryc
  aveva riaperto il progetto vero prima della copia. Contenuto = dati del progetto vero (titolo sh010-030),
  scritto dal salvataggio normale; non verificabile byte per byte (Drive non scarica revisioni vecchie).
  Se Franco nota qualcosa di diverso nel tracker di filorosso, partire da qui.


### 🆕 Aperti il 13/12 — trovati registrando il tutorial panoramica (Altopascio, copia)

Dettagli e passi in `reference/tutorial_panoramica/DIFETTI_TROVATI_13dic.md`.

- [ ] **BUG — Trim con A/V Link acceso: l'audio si spezza** (Franco, guardando il tutorial). Allungando o
  accorciando due shot attigui col trim, l'audio collegato si spezza e si accorcia invece di seguire il
  taglio. Riprodurre: due shot attigui con audio sotto, A/V Link on, roll del taglio col Trim tool.
- [ ] **BUG — Unlock Storyboard: la v2 perde i PSD e le cartelle script/thumbs.** `ztorystoryboardlock.cpp`,
  `copyVersion()` salta i livelli `psd`, ma i percorsi `+extras/<scena>/...` seguono il nome nuovo
  (`<nome>_v2`): all'apertura «It is not possible to load file +extras/..._v2/VFX_BOOM#frames.psd».
  Non copia neanche `extras/<scena>/script` e `thumbs`.
- [ ] **BUG — miniatura sbagliata nell'Animatic dopo Clone + Paste** (sh070 clonato → sh072 mostra il
  disegno di sh060 nella traccia; viewer e Board giusti). Non si aggiorna spostando la testina.
- [ ] **BUG — la «D» dell'ultimo pannello non segue Fit Last Panel**: shot allungato dal bordo (Fit Last
  Panel e Auto Match accesi), T giusto, l'ultimo pannello resta col vecchio D (13/12 su sh065: D:1 con T:32).
- [ ] **UX — trim muto con tracce bloccate**: nessun avviso; con audio bloccato e shot sbloccato l'A/V Link
  sposta parte dell'audio, avvisa dopo, e ⌘Z non annulla il ripple.
- [ ] **UX — il pannello nato da una chiave di colonna compare solo al cambio di fotogramma** (debounce di
  frameSwitched), non quando si mette la chiave. Forse voluto: decidere.

### 🆕 Aperti il 12/12 — i punti deboli del `.ztoryc` (promessi a groundzero #65)

Elencati nella sezione «Known gaps» di `doc/ztoryc-sidecar.md` (`4019cd126`) e linkati a Rodney
nella #65 del 12/12, con l'impegno di correggerli noi invece di farli aggirare a groundzero.
Si fanno nell'**ordine** del blocco del 26/09 qui sotto (corpus di file veri, modulo di lettura
e scrittura unico, prove in CI, SOLO ALLORA le correzioni): quel blocco resta la strada, questo
dice cosa c'e' in fondo. Dopo ogni punto si aggiorna il documento.

- [ ] **P1 — identita' stabile dei pannelli.** Oggi i testi seguono la posizione del pannello:
  un disegno aggiunto in testa allo shot fa slittare di uno dialogo, azione e note di tutti i
  pannelli dopo. `PanelData::panelLabel` esiste ma non si salva.
- [ ] **P1 — conservare cio' che non si conosce.** Il save dello storyboard riscrive tutto il file
  dal modello: elementi e attributi sconosciuti (di una versione piu' nuova, o di groundzero)
  vanno persi. I personaggi invece li conservano (cambio di ruolo sul posto).
- [ ] **P1 — percorso ASSOLUTO del `.ztrack` nel back-link degli shot** (`project="…"`). Si rompe
  se la cartella si sposta o si apre su un'altra macchina. Era gia' fra le decisioni di Franco
  del 26/09: relativo al progetto, o identita' del progetto.
- [ ] **P2 — leggere davvero `version`.** Scritto `2` e mai letto: un cambio incompatibile futuro
  ha bisogno di un controllo vero (e di sapere cosa fare con una versione piu' nuova).
- [ ] **P2 — legare lo shot all'uuid, non al nome del livello.** Oggi `<shot>` si aggancia al nome
  della sotto-scena: rinominata fuori da Ztoryc, i testi si staccano.
- [ ] **P3 — sidecar dei personaggi scritto con `QFile`**, non con il `QSaveFile` atomico degli altri
  ruoli (`ztorycharacter.cpp`, `ZtoryCharacter::declareCharacterScene`).
- [ ] **P3 — base dei fotogrammi implicita**: frame rate e posizione dello shot nell'xsheet
  principale non sono nel file (vengono dalla scena). Da dichiarare se serve allo scambio.
- [ ] **P2 — i confini dei pannelli dipendono da una preferenza locale** («max panels per second», QSettings
  `Ztoryc/MaxPanelsPerSecond`): con i testi legati alla posizione, due macchine possono legarli a pannelli
  diversi. Da mettere nel file, o da rendere irrilevante con l'identita' stabile dei pannelli (review 12/12, D2).
- [ ] **P3 — nomi di campo storici** (`dialog`, `number` doppio di `label`, `projectPublication`
  doppio di `productionTracker`): si puliscono solo insieme a un cambio di versione.

### 🆕 Aperti il 08/12 — chiavi messe anche sulle colonne vuote (Altopascio sh080)

- [ ] **P1 dati — ripulire i progetti gia' pieni di copie in `extras`** (parte 3). Le parti 1 e 2 (Import che
  non ricopia, Remove Unused Levels and Files) sono in 0.21.0 (`4a7f6b8e6`, archivio 11-12/12). Resta lo
  strumento che deduplica Cascina e Altopascio riscrivendo i percorsi nelle scene. ⚠️ Le stime fatte con regex
  sui .tnz erano sbagliate: contare dall'app.
- [ ] **Remove Unused Levels and Files: rifiniture dalla review 11/12** — C5 barra di avanzamento sulla
  scansione delle scene; D1 spezzare `removeUnusedLevelsAndFiles` (planTrash/executeTrash); «Rimetti al suo
  posto» del Finder mai verificato. (Il testo «1 levels» e' corretto in `472311f41`, 12/12: archiviato.)
  Dalla review 12/12: C3 il ternario dei plurali (`levelcommand.cpp:441-452`) funziona ma e' fragile —
  if/else esplicito; `bytes/(1024*1024)` scritto due volte; sotto 1 MB il dialogo dice «0 MB»; frasi a
  frammenti difficili da tradurre (C4). Si fanno insieme a D1, con collaudo a mano.
- [ ] **Speed In/Out con maniglie piatte (0b6962162): appiattisce anche i movimenti vicini?** (review 11/12 C7)
  `holdEqualNeighbours` azzera speedIn di a e speedOut di a+1. Provare una curva con una chiave fra due uguali
  e un movimento prima/dopo.
- [ ] **Coda di render: messaggio «Stop it or wait» fuorviante** per un task tenuto dalla coda (fermarlo non
  basta finche' la coda non lo supera). Minore.
- [ ] **Da collaudare (build del 09/12):** Show Details del resoconto della coda; Kitsu che aspetta l'anteprima
  dopo un 504; riepilogo delle bocche per personaggio. (Coda, Remove e uid FxPlug collaudati l'11/12.)

- [ ] **ZtoRig: ⌘Z non toglieva la correttiva entrata all'apertura**, mentre il messaggio prometteva «⌘Z takes
  them back» (sh170, 11/12). Probabile azzeramento della cronologia dopo l'aggiornamento (dal caricamento della
  scena?). Da riprodurre su una copia.
- [ ] **ZtoRig: perche' una sola correttiva deforma tutto il drago?** «Vertex _17_7», colonna `Col4_mesh`, la
  mesh risulta la stessa (impronta uguale), il peso e' limitato a 0..1 e gli spostamenti sono di qualche decina
  di pixel: non dovrebbe staccare le ali. Da guardare su una copia di sh170 accettando l'aggiornamento.
- [ ] **Render a intervallo sbagliato, a fotogramma singolo giusto, con il Gelo annidato** (08/12, Altopascio).
  sh280 (contiene sh260 col suo Gelo, piu' un Gelo proprio) resa con `-range` dava fotogrammi sbagliati; gli stessi
  fotogrammi resi uno per uno con `-frame` sono giusti. Stessa famiglia di [[feedback_render_range_vs_single_frame]]
  (stato fra fotogrammi: cache o fx condivise). Ripiego usato: `render_seq.sh` (un tcomposer per fotogramma). Da
  indagare con la scena di prova di sh280 (copia in scratchpad della sessione 08/12, ora persa: rifarla).

- [ ] **Chiavi sulle ali di profilo animando le ali del frontale** (segnalato da Franco, 08/12, scena
  Altopascio `sh080`). Animando la vista frontale del personaggio, una chiave messa sulle ali ne mette una
  anche sulle colonne delle **ali di profilo**, che in quei fotogrammi sono **vuote**. Non dovrebbe: una
  colonna senza disegno in quel fotogramma non si chiava. **Ipotesi da verificare, non controllata:** la
  Global Key (Stage/Plastic/All, `13a9a9deb`) raccoglie le colonne del personaggio o del gruppo senza
  guardare se hanno una cella nel fotogramma corrente. Prima di correggere: riprodurre su una copia di
  sh080 e vedere con quale tool, quale portata della Global Key e quale legame (pegbar, scheletro,
  gruppo) le colonne di profilo vengono incluse.

### 🆕 Aperti il 07/12 — lip sync su una colonna audio scelta

- [ ] **Da verificare — review del 08/12 sui commit 2dbfefd64 / 2e1840383** (minori, nessun bloccante):
  ⌘Z dopo un import PSD a colonne: le colonne vuote inserite da `makeRoomForPsdColumn`
  (iocommand.cpp ~2707) sono fuori dall'undo? se restano colonne vuote, includerle. Save Level As di un
  livello con file sorgente mancante (vettoriale e TLV) dopo la correzione di `fileMissing`
  (txshsimplelevel.cpp ~1837). In `dvdirtreeview.cpp` resta diretta la connessione `layoutChanged`.
- [ ] **Lip sync: scegliere la colonna audio** (07/12, richiesta di Franco, scena 200 di Altopascio).
  Oggi il lip sync mescola SEMPRE tutte le colonne sonore (`ztoryExtractShotAudio`,
  ztorylipsync.cpp ~158: «chi parla lo dice il copione»). Con le scene che non vengono da uno
  storyboard (`ownScene`, il dialogo si scrive a mano nella finestra) questo non basta: se il testo
  ha solo le battute di un personaggio (Luciano) e nell'audio c'e' anche il narratore, l'allineamento
  spalma le parole sulla voce sbagliata. Spostare la voce su una colonna a parte oggi non serve a
  niente. Per ora Franco prova scrivendo il copione completo (`NARRATORE:` + `LUCIANO:`, le colonne
  del narratore poi si cancellano).
  Da fare:
  - nella finestra del lip sync (ztorylipsyncdialog.cpp), una tendina «Audio: tutte le colonne /
    colonna N (nome)», passata a `ztoryPrepareLipSync` → `ztoryExtractShotAudio` (che mixa solo
    quella);
  - rigenerando con una colonna scelta, sostituire **solo le colonne di quel personaggio**: oggi
    `ztoryFindLipSyncColumns` + `removeColumn` (ztorylipsyncdialog.cpp ~406) cancellano tutte le
    colonne del lip sync dello shot, quindi una passata per personaggio cancellerebbe le altre;
  - decidere con Franco se la scelta si ricorda per scena (la stessa colonna = lo stesso personaggio).
  L'export di massa (storyboardpanel.cpp ~7952, ~8309) resta sul mix: li' c'e' il copione dei pannelli.

### 🆕 Aperti il 05/12 (resto)

> Durata dei panel: FATTA e collaudata il 20/12, spostata nell'archivio il 21/12.

- [ ] **FIX — «File … already exists. Overwrite?» falso al primo salvataggio di una scena con un PSD a
  gruppi** (05/12, Altopascio, scena nuova `SCIMMIA`) — **CORRETTO il 05/12, DA COLLAUDARE** (Franco
  l'ha chiesto subito: «mi da noia dal 2006»). La diagnosi scritta prima qui (il primo gruppo copia,
  i seguenti trovano la copia) era SBAGLIATA. La causa vera, misurata con una sonda sulle librerie
  vere: la scena nominata nella Startup popup e salvata la prima volta tiene gia' i livelli in
  `extras/SCIMMIA/`, e la «nuova» destinazione calcolata in
  `IoCmd::takeCareSceneFolderItemsOnSaveSceneAs` (iocommand.cpp, ramo «scene subfolders») E' il file
  stesso: chiedeva di sovrascrivere il PSD con se stesso, una volta per gruppo. «Don't Overwrite» saltava
  anche la copia del `.zmouth`. Correzione: `if (fp == origine) continue;` prima del controllo di
  esistenza. Collaudo: scena nuova da New Scene, import di un PSD a gruppi da `extras/<nome>/`, ⌘S:
  nessun dialogo, bocche ancora mappate. Nota a margine (sonda): `TSystem::copyFileOrLevel` su un
  percorso `X#gruppo#group.psd` FALLISCE (copia il nome letterale): quando la copia serve davvero
  (Save As in un'altra scena) un PSD a gruppi non viene copiato. Non toccato, da verificare.
- [ ] **SESSIONE DEDICATA — ogni scena importata deve avere il suo materiale** (05/12, decisione di
  principio di Franco): «se scelgo import ogni scena deve avere il suo materiale in modo che sia
  autonoma». Oggi Save As verso un altro nome e l'import di scene come sotto-scene «creano un po' di
  confusione con i file». Da verificare nell'app, partendo dal fatto misurato con la sonda:
  `TSystem::copyFileOrLevel` su `X#gruppo#group.psd` copia il nome letterale e fallisce, quindi un PSD a
  gruppi non segue la scena (vedi la voce qui sopra). Quando: lo decide Franco («prima o poi»).

### 🆕 Aperti il 04/12 (crash del render di sh550 B, crash su Windows di Montegiorgio)

- [ ] **CRASH su Windows all'apertura di `chDario.tnz` (Montegiorgio)** — 04/12, portable della preview
  `e44f005c5` su un portatile non di Franco (niente crash log: era in
  `%LOCALAPPDATA%\Ztoryc\Ztoryc\crash\` di quel PC). Progetto copiato intero sul desktop; una scena nuova
  nella sandbox funzionava; `chDario.tnz` crashava SUBITO all'apertura, ogni volta. La scena: 10 livelli
  PSD a gruppi da `extras/chDario/CH_DARIO_piccolo.psd` (nomi con spazi e `@`: `Gruppo 1`, `pupilla fsx`,
  `01@1`) + mesh Plastic `sub..mesh` (`sub.0010`/`sub.0011`). Sul Mac si apre. Sospetti: lettura dei
  gruppi PSD su Windows, oppure mesh/scheletro. Da fare: prova di Franco sulla Companion (crash log), o
  riprodurre sul Dell sotto debugger con una COPIA del progetto (chiedere prima se il Dell e' libero).
- [ ] **Da osservare — crash del render di sh550 B** (04/12 19:49, 0.20.1, render da Ztoryc con una
  seconda camera): `TRaster::getBounds` su raster nullo da `TRasterFx::applyAffine` ←
  `TLevelColumnFx::doCompute`. Un pezzo di livello piu' sottile di un pixel si arrotonda a un rettangolo
  vuoto, `extract()` da' un raster nullo. Guardia aggiunta in `tcolumnfx.cpp` (04/12). NON riprodotto:
  tcomposer sulla stessa scena (130 fotogrammi) e il rilancio da Ztoryc sono andati a buon fine. Codice
  stock: in UPSTREAM_PR_CANDIDATES. Se ricapita, guardare se il crash report e' nello stesso punto.

### 🆕 Aperti il 03/12 (fit dell'ultimo panel, dissolvenze e copie)

- [ ] **Collaudo** (03/12, `f372ed23e`): «Fit Last Panel» — trim/Set Duration/Ripple End/roll
  allungano o accorciano l'ultimo panel fino all'Out (interruttore nella barra dell'Animatic, acceso di
  default); avviso sulle copie condivise con «Clone and Fit»; comando «Fit Last Panel to Out Mark» dal
  tasto destro dell'Animatic, sulla selezione (dal Board TOLTO il 03/12, `b6796e865`: intralciava
  l'incolla del copione nei panel). Togliere una dissolvenza in entrata ora
  toglie le righe di testa da riga 0, non dalla prima cella di ogni colonna (una colonna che partiva
  piu' tardi perdeva le sue prime celle vere).
- [ ] **🟡 CORRETTO 21/12, `1d0af6609`, Franco collauda lavorandoci** — il roll metteva l'Out mark a `newDur - 1` senza
  contare i fotogrammi della dissolvenza; ora `onRollEdit` passa da `syncShotOutMark` come il trim. Prova
  automatica OK su filorosso (passo «roll out», +6 e -9). Nello stesso giro: ⌘Z su «Change All Copies» non
  scambia piu' i testi fra le copie (`ShotIdentity::column` e' un `TXshColumnP`, `ztorymodel.h`).
  Stallo della prova: tolto il `findChildren` in `updateNumberingLock`/`updateOpenShotHighlight`
  (camminava sui pannelli ritirati, `deleteLater` non gira dentro la prova); resta un giro su sei a ~3 min,
  ora nel polish dello stylesheet dei pannelli nuovi (ricostruzioni ripetute del Board): normale costo di
  ricostruzione, non toccato. Collaudo: roll fra due shot con dissolvenza, e ⌘Z su Change All Copies.
- [ ] **Collaudo audio link** (03/12, `f372ed23e`): con il link acceso un segmento
  audio che attraversa l'inizio di uno shot si TAGLIA sul confine e ogni parte segue il suo shot
  (`resequenceXsheet`, «3b»). Confrontato con Resolve 21: fa lo stesso quando non c'e' un taglio audio
  vicino; se ce n'e' uno entro qualche frame (10 si', 38 no) apre il buco li' e sfasa l'audio attorno
  al confine — scorciatoia NON copiata. Avviso se una traccia bloccata resta ferma mentre gli shot si
  muovono; menu «Unlock Shot Track» al tasto destro su uno shot con il lucchetto; la sentinella ora
  scrive l'operazione giusta (prima «nothing in the history» in 271 voci su 273).
  Prova: copia in `reference/test_audio_link/cs_test`, tagli DOPP/BRUSIO sfalsati attorno a un confine,
  allungare lo shot prima, poi ⌘Z. Progetto Resolve «ZTORYC_ripple_test» da cancellare.

### 🆕 Aperti il 26-27/11 (chiavi Speed In/Out, Skeleton Id, lista senza nomi, crash)

- [ ] **Collaudo** (committato in `0b6962162` il 27/11, non provato): fra chiavi uguali il
  tratto resta Speed In/Out con maniglie piatte invece di diventare Linear (`tstageobject.cpp`,
  holdEqualNeighbours); «Skeleton Id» escluso dall'Auto Bezier (`doubleparamcmd.cpp`,
  isStepOnlyCurve); liste Publish/bocche senza emoji ⚠️ (QUESTE collaudate il 27/11) (Qt 5 la disegna come un quadratino e
  sparisce la riga intera) — icona di avviso al suo posto. Le scene gia' animate (sh080: 785
  tratti lineari in movimento) NON si convertono da sole.
- [ ] **Crash sh240, calcolo effetti** (27/11 11:53): thread di render dell'anteprima,
  Motion Blur → Random Wave → TrFx, `trasterfx.cpp:912` (tile senza raster). Franco spegneva e
  accendeva l'occhio di RENDER della colonna (camstand acceso). Nel render due astronavi, nella
  preview normale una. Codice stock; da riprodurre sotto lldb quando Franco puo'.
- [ ] **Crash all'apertura: due thread ricalcolano le chiavi dello stesso oggetto** — CAUSA TROVATA il 27/11
  sera (sh280, 22:48: nel report macOS il viewer e il thread delle icone XsheetIconRenderer sono tutti e due
  dentro `updateKeyframes`). Lucchetto sul ricalcolo in `TStageObject::lazyData()` e `updateKeyframes()`
  (committato il 27/11 sera, build 23:14, DA COLLAUDARE aprendo scene per qualche giorno). Candidato upstream.
  Copre anche la voce qui sotto. **Resta la causa di fondo** (review 27/11 sera, B1): XsheetIconRenderer
  (icongenerator.cpp:911) rende lo xsheet VIVO da un altro thread; il lucchetto serializza i ricalcoli, non le
  letture. Soluzione vera: icona resa su una copia dello xsheet o sul thread principale — voce di lavoro.
- [ ] **Debito Shot Board** (review 27/11 sera): `<label>..png` + withFrame in tre punti (helper unico);
  loadExportedShot da spezzare; campi m_ext* in una struct.
- [ ] **Crash all'apertura di sh030 dai recenti** (26/11 18:53 e 19:50 ×3): `updateKeyframes` su
  due thread, icona della sotto-scena (XsheetIconRenderer) contro il thread principale.
  Sospetto: l'aggiornamento automatico dalla libreria all'apertura scrive le chiavi mentre le
  icone si disegnano. Il 27/11 non si ripete. Non riprodotto sotto lldb (2 tentativi).
- [ ] **Collaudo delle correzioni della review del 27/11** (`5844ec8fd`, build 16:13): v2 dall'xsheet
  principale senza che Board/animatic saltino e con la scena ancora «da salvare». (Popup con Invio =
  keep both e Discard su sh270: provati da Franco il 27/11 sera.)
- [ ] **v2 che si ripropone a ogni salvataggio**: corretto in `5844ec8fd` (la sotto-scena dello shot
  prende il nome della v2), non provato esplicitamente; controllare anche le bocche nello shot rinominato.
- [x] **Shot Board (`f20f9746e`)**: CORRETTO in `3f756cd94`, collaudato da Franco il 27/11 sera — resta
  agganciata nelle sotto-scene; immagini dal livello d'export, poi da extras/, poi dalla miniatura del
  tracker (una sola per shot: sh010 con 31 pannelli mostra la stessa immagine su tutti).
- [ ] **Versione nuova caricata ma non salvata = doppioni nel cast** (sh270, 27/11): la sostituzione
  funziona (verificato col log), ma se non si salva la volta dopo la v2 si ricarica come `_v2_1`;
  sh270 e' passata da 18 a 26 MB. Franco: lasciare cosi' (niente salvataggio automatico, niente riuso
  della copia nel cast). Pulizia: rimuovere i livelli inutilizzati dal cast. «Keep both» non provato.
- [ ] **Debito di `ztoriglibrary.cpp`** (review 27/11): offerNewerVersions ~110 righe e createVersion2
  ~80 da spezzare; walk dell'albero duplicato (usesOf/allContexts); formato `_vN` in due posti;
  createVersion2 ritorna true anche se la v2 non entra nel tracker (tipo mancante). Limiti noti: il
  range In/Out dello shot finisce nel file della v2; «keep both» non copia la posizione della colonna;
  il breakdown del tracker non passa alla v2; una v2 rinominata a mano (non `<scena>_vN`) non si riconosce.
- [ ] **Popup dietro la finestra principale a schermo intero (macOS)** (Franco, 28/11): con Ztoryc a
  schermo intero (Space proprio) i dialoghi non modali (es. Repeat) si aprono nella scrivania normale e
  compaiono solo cambiando scrivania e tornando. `OpenPopupCommandHandler` fa gia' show/raise/activate
  (menubarcommand.h:256). Correzione possibile: marcare i dialoghi `NSWindowCollectionBehavior
  FullScreenAuxiliary` (pezzo .mm, in DVGui::Dialog). Nessun cambio recente trovato (macOS 26.7.1 del 9/10,
  Qt 5.15.18 di marzo, niente sulle finestre nel codice dal 15/10); Franco dice che e' iniziato da poco,
  quel giorno su un monitor solo. Per ora: finestra ingrandita (⌥ Option + clic sul verde). DECISIONE di
  Franco: vedere come va, poi decidere.
- [ ] **Comando «Edit in…» (Krita, Photoshop, poi Puppetoonz)** (richiesta di Franco, 28/11): tasto destro su
  un livello → apre il suo file nell'editor scelto nelle Preferenze; al salvataggio esterno Ztoryc lo
  ricarica da solo (come Level > Reload, MI_RevertToLastSaved). Caso concreto: pulire le sporcature del PSD
  dell'alieno durante il rig, senza strumenti di selezione in Ztoryc. Per un livello da PSD il file e' il
  PSD intero (il livello = un layer): non cambiare nomi/ordine dei layer ne' la tela. Da decidere: cosa
  fare delle copie del PSD negli shot importati (extras/<shot>/<personaggio>/), avviso se la mesh e' stata
  fatta sulla forma vecchia. Puppetoonz come editor: dopo, quando il formato e' chiaro.
  Franco oggi lavora gia' cosi' a mano (modifica il PSD, ricarica la scena): il comando e' una comodita'
  (file giusto aperto subito, ricarica del solo livello al salvataggio), non una mancanza.
- [ ] **Edit in Place: scheletro e pivot dell'Animate tool non sopra il personaggio** (Franco, 28/11, sh330,
  dentro la sotto-scena dell'alieno, viewer normale). Poi non si e' piu' ripetuto. Se ricapita: annotare
  fotogramma e se la camera era stata cambiata. Il crash subito dopo (20:18) era la GPU, non questo.
- [ ] **Dalla review del 29/11** (`~/ZtorYc/reviews/2026-11-29_reviewer.md`): Insert Clip `findLevel`
  (ztorigclips.cpp:381) cerca in tutto lo xsheet — con due personaggi nello stesso xsheet puo' prendere il
  livello dell'altro, e riscansiona a ogni cella; Camera Shake: l'ancora Linear a f0-1 ritocca un segmento
  Speed In/Out precedente, undo con TXsheet* grezzo e senza dirty flag; campionamento colore del gizmo
  duplicato in edittool/plastictool_animate.
- [ ] **Shot Board, dalla review del 30/11** (`~/ZtorYc/reviews/2026-11-30_reviewer.md`): scansione di
  extras a ogni cambio di xsheet quando non trova immagini (cache); loadExportedShot da spezzare; la causa
  vera e' nei dati (registrare il percorso delle immagini nel .ztoryc o nel tracker: decisione di formato).
- [ ] **Dalla review del 2/12** (`~/ZtorYc/reviews/2026-12-02_reviewer.md`): coda — dialogo di salvataggio
  al close finale se la scena torna sporca (di notte non si chiude), task con sotto-task senza report, kill()
  da un altro thread; Kitsu — base di upload condivisa; icone filmati — alpha non premoltiplicato;
  Plastic — Shear/Scale con flip; debito: loadExportedShot, box della coda fuori da batches.cpp.
- [ ] **Ri-posare su una chiave esistente** con Auto Bezier acceso non ricalcola le maniglie dei
  vicini (l'auto bezier lavora solo quando nasce una chiave).

- **0.20.1 pubblicata il 19/11** (crash Windows dell'Export Animatic, undo di Create Mesh, correzioni di Export Layout).
  Resta aperto:
  - **Crash Windows (`49ce44bda`) MAI provato su Windows vero**: riusa la strada provata con `ZTORYC_LEGACY_OFFLINEGL=1`.
    Franco manda il link della 0.20.1 a Slam Rockwell; aspettare il suo esito.
  - **Export Layout, PSD a colonne:** sotto-scene, rig Plastic e colonne con FX provati su poche scene (limite noto
    nelle note della 0.20.1).
  - **Minori della review del 19/11, tutti in `ztorylayoutexport.cpp`:** flag con RAII (`KeptFlags`) e tetto di
    8192 in `drawingInStage` — **FATTI il 20/11, committati in `d7ea2643b`, MAI COLLAUDATI: aspettano il collaudo di Franco**
    (PSD a colonne con una colonna maschera: dopo, la colonna e' ancora maschera; i vettoriali ci sono).
    Resta: la pulizia di `ztorylayouttmp*` presume una cartella dedicata.
  - **Create Mesh:** quando Ztoryc chiede cosa fare con un livello mesh gia' esistente (sovrascrivi / riempi una colonna
    mesh esistente) la cronologia si svuota ancora, come in stock.
  - **Update Mesh, minori della review (`44e25880c`):** `continue` se `!meshImg`, e `getSize` che conta le mesh vere —
    **FATTI il 20/11, committati in `d7ea2643b`, MAI COLLAUDATI: aspettano il collaudo** (aggiorna una mesh esistente, ⌘Z, ⌘Y).
- **Filtro nel Breakdown + import proposto nella scena character nuova (Franco, 22/11)** — commit `551f0e39d`,
  **MAI COLLAUDATI**. Franco prova su Cascina, non subito.
  - Breakdown: tendina Type e ricerca sopra la tabella, stesso filtro nella finestra «+ Add».
  - Breakdown a matrice, nomi nel Dialog, spoglio a parole: collaudati il 22-23/11, nell'archivio.
  - «Mario!» come battuta non e' piu' un'intestazione: corretto in `3dc6c0372`, nell'archivio.
- **Riquadro dell'avanzamento del caricamento su Kitsu dopo l'Export Animatic (Franco, 23/11)** — barra «Clip 3 of
  12 — sh030», verde e si chiude da solo, resta aperto se qualcosa e' saltato o si ferma. Committato in `61191fd05`,
  **MAI COLLAUDATO**: provare con un export vero su `filorosso-TEST` o ZTORYC-AI. Lo scroll nel messaggio c'e' solo
  nel riquadro del render, non in questo (messaggi brevi).
- ✅ **Icone delle scene con i personaggi Plastic** — `a50fe0c07` (26/11), collaudato da Franco su Cascina: l'icona
  ha uno spazio OpenGL suo (le texture Plastic non si mescolano piu' con quelle del viewer). Primo tentativo
  `b9e680e9e` tolto perche' faceva sparire il personaggio dal viewer dopo il salvataggio. Candidato upstream.
- **Avvio di Ztoryc col profilo dentro l'app (26/11 12:44)** — un'istanza partita subito dopo un deploy mostrava
  progetti e recenti del profilo VECCHIO in `Ztoryc.app/ztorycstuff/profiles` invece di Application Support;
  riaprendo e' tornato normale. Non si sa chi l'ha avviata ne' perche' `configureWritablePortableProfiles`
  (`main.cpp:140`) non abbia reindirizzato. Se ricapita: chiedere a Franco come l'ha aperta.
- **Personaggio aggiornato all'apertura della scena (`f51ba9b2a`, 26/11) — DA COLLAUDARE**: bocche e rig, i nuovi
  entrano da soli con avviso, i diversi restano domanda. Update delle bocche anche sulle copie senza mappa (sh080);
  tra mappe con lo stesso nome vince la piu' recente. Impostazioni di Franco: RigLibrary askOnOpen/askOnSave erano
  spente, riaccese il 26/11 (copia in scratchpad).
- ⏸ **Shot Board negli shot esportati (`f20f9746e`, 26/11, collaudato)** — DECISIONE DI FRANCO IN SOSPESO: per ora
  resta pannello FLOTTANTE, non in una room installata ("fammici ragionare"). Da decidere: metterlo nella room cutout
  installata, e il messaggio al posto del pannello vuoto nelle scene che non sono shot. Non riproporlo finche' non ne
  parla lui.
- 🔴 **Popup «Connect» due volte all'avvio (Franco, 25/11)** — aprendo Ztoryc e una scena dalla finestra di avvio, la
  domanda di connessione (`ZtoryKitsuSync::offerConnectOnSceneOpen`, `61191fd05`) compare due volte, la seconda
  mentre si inserisce la password del portachiavi. Riprodotto il 25/11 su kitsuTest01 con tracce: UNA sola entrata
  nella funzione; nello stesso momento macOS apre SecurityAgent (il portachiavi, che chiede due volte di seguito
  anche prima di questa modifica). Da capire: chi apre il portachiavi PRIMA del «Connect», e da dove arriva la
  seconda domanda (ensureConnected? tracker? un secondo sceneSwitched dopo la password?). Ripartire da qui.
- **Regole dei task allineate alle automazioni di Kitsu — DECISIONI DI FRANCO del 25/11, da implementare** (ultima
  regressione: «Layout Done → Animation Ready» su Kitsu ha riportato da WFA a Ready gli Animation di sh010–sh030 il
  24/11 alle 20:05 e 20:23; verificato nel DB, commenti «Change triggered by Layout set to Done»):
  - **Fonte delle regole**: nei progetti collegati il tracker segue le **automazioni di Kitsu** (quando X Done → Y
    Ready solo se c'e' l'automazione). Dove non ce ne sono, gli stati si cambiano a mano. Senza Kitsu resta la
    catena della tecnica. Per Cascina: Storyboard → Layout → Animation → Compositing; VFX e Render liberi.
  - **Blocco in avanti**: Y resta Todo finche' X (legato da automazione) non e' Done. Se X e' WIP, WFA o Retake, Y
    non si muove — vale per tutti i task in sequenza. Vale in TUTTI i punti che scrivono uno stato: tracker, Sync,
    caricamento Animatic e render (rifiutare un ANIM con Layout aperto, e nel render mostrare solo il task aperto).
  - **Task riaperto**: se X torna da Done a Retake/WIP, Y e i successivi tornano in **Todo**, con conferma che li
    elenca.
  - **Permessi**: l'artista fa solo cio' che Kitsu gli consente — leggere ruolo dell'utente e `is_artist_allowed`
    degli stati. Oggi sulla Kitsu di Franco e' acceso per Todo/Ready/WIP/WFA/Retake/Done: se si vuole solo WIP/WFA va
    spento in Kitsu (Impostazioni → Task Status), lo decide Franco.
  - Fatti verificati: Zou 1.0.24 esegue le automazioni SOLO alla creazione di un commento
    (`comments_service.py:121`), senza guardare lo stato del task d'arrivo; un PUT diretto del task non le esegue ma
    richiede supervisor/manager. Con il blocco in avanti non serve: Layout diventa Done solo con Animation in Todo.
  - Prima di scrivere: prova su ZTORYC-AI ricreando le automazioni di Cascina.
- **Cascina: shot con scenografie PNG numerate da rifare** — dopo `04ea227d5` le celle gia' salvate puntano al
  fotogramma 1: `VIRGO_EXT_0.png` in sh020, sh250, sh560; `VIRGO_INT_2.png` (quasi certo) in sh160–sh230, sh270.
  Reimportare o rifare l'export layout. E' Franco che decide quando.
- **`CASA_INT_1.png` e `CASA_INT_2.png` nella stessa cartella sono UN livello di due fotogrammi** per Tahoma: uno shot
  che vuole CASA_INT_2 puo' mostrare l'1. Stesso difetto gia' corretto per le anteprime Kitsu (`b8b8b4e1a`). Aperto.
- **Kitsu, produzione CARTOON SCHOOL 2026: i tipi Key Animation, Inbetweening, Clean up, Ink & Paint restano
  collegati alla produzione** anche se nessun episodio li usa piu' (i task di Cascina sono stati cancellati il 25/11,
  vedi archivio). Toglierli dalla produzione vale per tutti gli episodi: lo decide Franco.
- **Pacchetto Windows `c9d962ab8`** (DLL MSVC e `vcomp140.dll`): va verificato con una build Windows della CI prima
  del rilascio (regola del 29/08), controllando che `vcomp140.dll` sia nell'installer.
- **Note per il rilascio**: (1) «Shot Manager» compare solo a chi installa da zero o ripristina le room — i profili
  esistenti tengono la loro copia; (2) Lazy Nezumi (`68ec32750`): su Windows la tela non e' piu' una finestra nativa
  di default — dirlo ai tester Windows, se cambia qualcosa sul viewer la causa puo' essere questa.
  - Scena character dalla finestra di avvio: compare la proposta di import con le opzioni del tracker (valgono solo
    per questo import). Se il PSD da riggare manca, si cerca il file per nome in Model Sheets; se lo si importa,
    diventa il PSD da riggare. Se non c'e' niente, Ztoryc lo dice. A Cascina, il 22/11, solo ALIENO aveva il PSD da
    riggare. Va provato con un personaggio SENZA scena: quelli con la scena non compaiono nella tendina.
- **Invio per approvazione da scena personaggio senza Kitsu collegato (Franco, 22/11)** — ora chiede di collegarsi e
  apre la finestra Kitsu, invece di fallire. Commit `7343f5c10`, **MAI COLLAUDATO**. Prova in un progetto di prova collegato
  a Kitsu: Ztoryc aperto senza connessione, scena personaggio con task in WIP, chiuderla, «Send for approval», poi
  «Connect…»: l'anteprima deve arrivare su Kitsu e il task passare in WFA.
- **Popup e pannelli flottanti che finiscono dietro la finestra principale (Franco, 20-21/11)** — anche con AeroSpace
  spento. Due casi:
  - **dietro dopo un clic sulla principale:** su macOS DVGui::Dialog e i pannelli flottanti sono gia' `Qt::Tool`,
    che dovrebbe tenerli sopra, quindi la causa non e' spiegata. Quando ricapita, Franco lo lascia dietro e lo
    dice: si lancia la sonda in sola lettura dei livelli finestra (CGWindowList; script nello scratchpad della
    sessione del 21/11, da rifare: 20 righe di swift).
  - **su un'altra scrivania:** Ztoryc e' assegnato a una scrivania in Spaces (`com.apple.spaces app-bindings`).
    Franco: Dock → Opzioni → Assegna a: Nessuno.
- **Errore «Critical» sul PSD di GUIDA-SCIENZIATO (Cascina)** dopo modifiche in Krita: «nomi che non coincidono».
  Ipotesi: i livelli della scena sono agganciati al numero interno del livello PSD (`CH_Lui#67#group.psd`), e
  Krita rinumera e duplica (`01 1 #3` due volte, gruppi vuoti). Serve lo screenshot del messaggio.
- **README, sezione Download superata:** dice ancora `xattr -cr` e «tasto destro → Apri», e non nomina Linux.
  La checklist di rilascio dice il contrario dal 0.13.2. Da riscrivere, col si' di Franco.
- **Shot con lo stesso uuid nel .ztoryc:** riparati all'apertura (`0e62ce7ac`), filorosso riparato e sincronizzato.
  La CAUSA non e' trovata: erano gia' nei pacchetti salvati con la 0.15 dalla storyboardista. Da chiederle come ha
  aggiunto i 7 shot fra il 27/10 e il 2/11, e farla aggiornare.
- **test_asset** (tipo di task nuovo su un asset, Sync) mai provato su Kitsu. Va fatto in un progetto di prova collegato
  a **ZTORYC-AI**, perche' le copie di prova (arquata_copy, messina_copy) puntano a CARTOON SCHOOL 2026/2027, che sono
  progetti veri. I passi sono: collegare il progetto a ZTORYC-AI, dare a un asset (p.es. `vaso`) il tipo `test_asset`,
  lanciare Sync asset. Poi Claude verifica su Kitsu che il tipo sia stato creato, sia collegato al tipo di asset e che
  il task esista. Al 20/11 ZTORYC-AI non ha nessun tipo di task per gli asset: si parte da pulito.
- **Linux:** rapporto del crash e memoryShortage mai eseguiti (Dell fuori uso). Windows: novita' mai provate.
- **groundzero #133:** al commento di JParks123 («windows very slow») NON si risponde (Franco, 07/11): la PR non tocca
  Windows e la domanda e' per Rodney. Si riprende solo se qualcuno chiede a noi.
- La cartella di Export Layout di Franco e' rimasta su `reference/test_projects/filorosso_uuid_2026-11-06/out_prova`:
  rimettere `04_animazione`.

### 🆕 Aperti dopo la sessione del 25/10 (Assistants, Kitsu fra episodi, rinomini, sentinella audio)

- **Fuori sync dell'audio sull'animatic (Franco, 25/10): SENTINELLA ATTIVA solo dove esiste `crash/audio_watch.on` (dal 06/11, `4558286d8`; c'e' sul Mac di Franco).** `ztoryaudiowatch.cpp` scrive in
  `crash/audio_watch.log` ogni spostamento di un clip audio dello xsheet principale, con l'ultima operazione e lo
  stack. Al prossimo fuori sync Franco dice l'ora: si legge il log, si trova la causa, poi la sentinella SI TOGLIE.
  Sospetti letti dal codice e non verificati: l'annullamento di una modifica del Board rimette la foto dell'audio
  (`ztoryRestoreAudioSnap`); i comandi Tahoma che inseriscono/tolgono fotogrammi su tutte le colonne.
- **Collaudi**: Finger tool rimesso nella barra (Toonz Raster); Assistants visibili anche su colonna camera/vuota,
  menu accanto a Show Perspective Grids (anche nel viewer dello shot), interpolazione con Edit Assistants attivo;
  nome del `.fcpxml` al prossimo export uno-per-shot (era quello dell'ultimo shot).
- **Rilascio**: Auto-stretch acceso di default cambia un comportamento → la prossima e' una MINOR, se Franco non la
  considera una correzione.
- **groundzero** (fork OT di Rodney): presentazione nell'issue #8 scritta ma NON pubblicata, Franco aspetta; tenere
  d'occhio Kinematic Output (#22) e export PSD (#16).
- **Export Layout (ex Export for AI, 27/10)**: fatto — colonne visibili come sequenze di pose (`NN_nome/NN_nome.FFFF.png`),
  FCPXML a tracce, PSD (pannelli appiattiti o colonne come livelli/gruppi, FIELD_GUIDE sempre + CAMERA_pNN), manifest v2
  (holdOf, key/beat, casting per pannello, missing). Provato su filorosso sh010 (holdOf = le 6 coppie del feedback).
  **2/11: PSD a colonne in coordinate di scena** — disegni interi (il fondale di sh010 esce intero, Franco), risoluzione
  data dall'inquadratura piu' stretta = risoluzione di camera, tela grande quanto serve (tetto 16000 px), campi camera
  dove sta la camera (FIELD_GUIDE, o FIELD_pNN dove cambia). Reimport con «frames in a column» collaudato il 27/10.
  **Restano:** vettoriali e sotto-scene fuori dal PSD (avviso); da provare uno shot con panoramica e movimento di camera.
- **Export for AI — prova vera su filorosso sh010 (domani, 26/10)**: con la clip di riferimento della sigla
  (asset REF_INTRO_DISNEY, arriva il 26) e il mp4 dello shot. Dalla prova esce cosa manca al manifest. Poi:
  l'opzione «Export panels as image sequence» nella finestra dell'export degli shot (concordata, non fatta);
  cartella predefinita locale invece di +outputs (su filorosso era finita su Drive, 72 MB — Franco sposta).
  Minori in `reviews/2026-10-25_reviewer.md` (M8-M12).
- **filorosso v4 sh010: testi dei pannelli gia' scivolati** prima della correzione: da rimettere a mano (Franco).
- **Puppetoonz come room nelle scene personaggio**: Franco d'accordo; prima si finisce il Python (sessione nella sua
  cartella), poi si decide se la room entra nella 1.0 o nella 1.x.

### 🆕 Aperti dopo la sessione del 23/10 (lock, pennelli per stile, palette e trattino basso — 0.19.0)

- **Collaudi ancora da fare**: Custom Brushes da un preset fatto prima del 23/10 (senza icona, solo impostazioni);
  palette di default con i pennelli → livello nuovo al primo salvataggio; Edit in Place con mesh su un
  personaggio pesante (ridisegna la texture a ogni aggiornamento: se scatta, invalidare solo al rilascio).
- **Lock, limiti noti**: il Board di uno storyboard locked mostra gli stati dalla sua copia nel `.ztoryc`, che
  non si aggiorna (il tracker sì); la `_vN` copia i disegni ma condivide audio e altri riferimenti; nel Board
  gli stati dei task non si vedono affatto (eventuale pallino per shot: funzione nuova, da decidere).
- **Pennelli**: la memoria di un livello non salvato è legata al percorso provvisorio (se il livello si salva
  altrove la memoria in sessione non lo segue); `selectPreset` senza chiamanti; metodi duplicati ×3 nei pennelli.
- **Matte senza palette** nel progetto di test `kitsuTest01` (A/C/D/G_matte): da rigenerare se servono.
- **Review 23/10 sera**: vedi `reviews/2026-10-23_reviewer.md` (secondo giro) per i non bloccanti.
- **«Il mio Drive» sparito dalla vista** sul Mac durante la sessione: riavviare Google Drive prima di
  «sessione chiusa» (i symlink di `~/ZtorYc` puntano lì).

### 🆕 Aperti dopo la sessione del 21/10 (chiavi, bocche, scheletro, controller — su master, pushato)

- **Collaudi da fare** (installati, non provati da Franco):
  - **Global Key unica, accesa di base** (`13a9a9deb`): la stessa casella in Animate, Skeleton e Plastic; menu
    Key anche nello Skeleton; la scelta letta dalla preferenza al momento della chiave (`bcf5d904c`);
  - **due chiavi uguali ferme ovunque** (`426fb4391`): Set Key, chiave globale, pose del Plastic, campi;
  - **Mark as Mouth Level / Column** (`c54fdf61f`, `95a29589f`): livelli e sotto-scene marcati in testa al
    pannello Bocche, anche col filtro;
  - **lo scheletro con le chiavi** (`f6f627a0d`): celle+chiavi su una colonna vuota, poi ⌘Z/⌘Y;
  - **Plastic Skeleton ▸ Controller** nel Function Editor e braccio della scala globale uniforme (`98ff3c345`).
- **Limiti noti**: chiavi uguali — nell'Animate tool cambiare il valore di una chiave GIA' completa fino a
  renderla uguale alla vicina non scatta; l'undo di una chiave nuova lascia Linear il tratto precedente (il
  valore e' giusto). Controller — le espressioni che citassero quei canali col vecchio percorso (dentro il
  vertice radice) andrebbero riscritte. Global Key — ora accesa anche in Animate e Skeleton per chi la teneva
  spenta.
- **Da decidere (Franco)**: un canale «Scale» globale del controller che moltiplichi H e V (voce nuova nel
  formato della scena); oggi la scala globale e' H = V.

### 🆕 Aperti dopo la sessione del 20/10 (assistenti e import FLA — pushato il 21/10)

- ✅ **Push fatto il 21/10** (`92451adf4`, poi `f3c0a0532`). ~~`git push origin master` con `SKIP_LICENSE_SCAN=1`~~ (falso positivo «otx» sui file
  OpenToonz degli assistenti, verificato; il sì di Franco c'e', 20/10). Poi **build sul Dell** (Windows,
  e Linux gcc/clang): gli header `tsmartpointer.h`/`tvariant.h`/`tstringid.h` sostituiti con quelli OT
  (overload su 0/NULL, `operator bool`, `template class DVAPI TSmartPointerT<TGuideline>`), simboli DVAPI
  di tnztools usati da toonz; per il FLA zlib, `renameat2`/`RENAME_NOREPLACE`, `restartmanager.h`.
- **Collaudi ancora da fare** (installato, non provato da Franco): pennello Smart Raster con stile MyPaint
  e le guide; replicatori + ⌘Z/⌘Y sullo Smart Raster a bordo morbido; correzioni della review assistenti
  (`e4438b008`: cambio strumento a meta' tratto, Magnetism un solo undo); FLA: Import as Columns, maschere
  nel viewer, istanze dopo inserimento/cancellazione celle + undo, import su un progetto in Drive;
  **maschere dentro cartelle** in viewer e render, e una scena vecchia con maschere identica a prima.
- **FLA, limiti aperti** (review 20/10): ~~rinomina atomica senza ripiego (D8)~~ corretta su Windows il 23/10
  con la copia verificata (`c7b7408f0`; Drive/NFS su Mac/Linux non provati); livello importato chiamato sempre «scene» (D6); cartella extras
  creata gia' alla scelta del file (D9); costo O(N) delle etichette in insert/remove/moveColumn e nel
  disegno delle celle; profondita' dei simboli annidati in un FLA ostile non verificata; le maschere FLA
  tengono la «portata» numerica (si potrebbero portare a cartelle: lavoro sull'importatore, non urgente).
- **Assistenti, debito** (review 20/10): colonne META grigie nello xsheet (manca `case META_XSHLEVEL`) e
  `assert(false)` di `icongenerator` per livelli META in debug; moduli Ztoryc che enumerano i livelli
  (export, castviewer, ztoriglibrary...) da provare con un `.tzm` in uno shot; nei pennelli `m_snapGrid` e
  `m_assistants` derivati a mano da `m_guideSnap` (unificare); `.tzm` con `"version": 0`.
- **Installato il 21/10 notte** (`build_and_deploy` su master fino a `92451adf4`): Import as Columns
  annullato se si annulla l'esplosione, titolo del visore che non passa piu' sotto le icone. Collaudo del
  titolo da fare.
- **Review 20/10 sera, voci di lavoro**: regola delle maschere duplicata fra `stage.cpp` e
  `txshcolumn.cpp` (`innermostFolder`, `isFolderMask`, `maxMaskScope`): unificarla in un posto solo, se
  divergono viewer e render smettono di coincidere; incolla-duplica, trascinamento e reframe delle celle
  non spostano le istanze Flash; `Flash::Error`/`TException` gestiti diversamente fra paste/insert e
  delete/cut; contesto `GuideSnap` da aggiungere ai file `.ts`.
- **`.zmouth` con il solo `<character>` (livello marcato, non ancora mappato)** — nuovo dal 21/10
  (Mark as Mouth Level, `ztorymouthmap.cpp`): da documentare nel `CLAUDE.md` di **Puppetoonz**, padrone del
  formato, in una sessione aperta la' (Puppetoonz scrive il file e non lo rilegge: nessun effetto sul suo
  codice).
- **Le scene con le guide si aprono solo con una build che ha gli assistenti**: Ztoryc 0.18 e Tahoma stock
  vedono il `.tzm` come file sconosciuto (visto da Franco il 20/10 aprendo con l'app del FLA).

### 🆕 Aperti dopo la sessione del 19/10 (tema, auto-matte, Auto Close Gap — tutto in master)

- **Vettoriale: il colore di un'area lontana si perde aggiungendo un tratto, e l'undo non lo rimette
  (Franco, 19/10).** Visto sui capelli di una testa (`kitsuTest01/demo`, livello G): tratto a destra, i
  capelli perdono il colore, ⌘Z non lo recupera; Franco dice che succede anche senza autofill. Perche'
  l'undo non lo rimette e' chiaro: `UndoPencil` salva i colori solo nel riquadro del tratto
  (`getFillingInformationOverlappingArea(..., stroke->getBBox())`). Perche' un tratto lontano cambi le
  regioni NON e' chiaro. **Non riprodotto**: copia di recupero delle 20:40 (stato «prima», in
  `reference/test_projects/vecfill_lost_2026-10-19/hair.pli`, Auto Close Gap 12) + tratto simulato a
  destra, a 12 e col passaggio a 5 dell'autofill: i capelli restano colorati. Sonda pronta:
  `vecfill_2026-10-19/vprobe.cpp` (regioni) e `scratchpad .../recomp.cpp` (stili prima/dopo un tratto).
  **Franco NON vuole la protezione** (fotografare i colori di tutto il disegno a ogni tratto): vuole la
  causa vera e non rallentare il disegno — vedi SOSPESI. Serve: una copia subito dopo, se Auto Fill era
  acceso, se Auto Close Gap era appena cambiato.
- **Autofill sul raster a colori pieni (#6): Auto Close Gap e pezzi staccati** come su vettoriale e smart
  raster. Due ostacoli: il riempimento oggi e' `fullColorFill()` dai semi, che si espande per colore e
  passa dai buchi → va scritto da noi pixel per pixel con l'antialias; e una forma colorata e' pixel
  opachi come le linee → i pezzi vanno riconosciuti dal colore. Franco: con la matita meglio l'auto-matte.
- **Auto-matte, seguiti** (motore A in master, `bc4904da7` e seguenti): motore B **LazyBrush** per gli
  schizzi molto aperti (taglio di grafo di `naru_lazybrush.cpp`, vedi OPENTOONZ_PORT_CANDIDATES); la
  **tacca a V** sul bordo della sagoma dove c'era l'apertura; la correzione della misura sui vettoriali
  riaperti da file (`dca45f1ce`) e' verificata solo leggendo il codice.
- **.pli a tolleranza > 1,15 aperti in Tahoma/OpenToonz** (review 2026-10-19b, punto 1): il formato e'
  lo stesso, ma il minimo assoluto della chiusura (`ztorycAutocloseFloor2`) chiude in Ztoryc regioni che
  lo stock, sullo stesso file, non chiude: un disegno riempito qui potrebbe avere aree vuote la'. Provare
  su un file vero prima della 0.19.0 e scriverlo nelle note.
- **0.19.0**: dopo qualche giorno d'uso. Minor (tema predefinito nuovo, Fill vettoriale che cambia).
  Prima la review di tutto dal 0.18.0 (checklist, punto 0).
- **Prova da riga di comando che non carica piu' la scena**: dal pomeriggio del 19/10 Ztoryc in modalita'
  prova si ferma sulla finestra Startup e non apre il .tnz passato (prima funzionava). Il collaudo di Open
  Recent (`9f3a67f22`) e' rimasto da fare a mano: da capire.

### 🆕 Aperti dopo la 0.18 (sessioni del 15-19/10)

- **Autofill: seguiti delle PR #5/#6/#7** (in master dal 18/10, collaudate da Franco):
  - **la scelta «Fill Style» non si ricorda al riavvio**, in nessuno dei tre pennelli: i valori
    `palette_N` dipendono dalla palette, serve prima una decisione;
  - **#6, raster**: «tocca il tratto» si decide col RETTANGOLO del tratto: un cerchio piccolo vuoto dentro
    un tratto grande nuovo si riempie anche lui. Usare l'impronta del tratto (le tessere dell'undo),
    come lo smart raster; e la ricerca dell'esterno scorre tutta la tela a ogni tratto (4K non misurato);
  - **#5, vettoriale con Auto Group spento**: `findRegions()` su tutta l'immagine a ogni tratto, non
    misurato su disegni pesanti;
  - **nota per Rodney** pubblicata (https://claude.ai/artifact/MxnTdU2JNgdE9LW9GjtGTS, strada A: le porta
    lui in OT-Dev): Franco deve condividerla e mandargli il messaggio.
- **Autofill nella Thumbs room — RIAPERTO da Franco il 16/10** (era fra i SOSPESI dal 21/09). Il dato
  che cambia tutto: la carta della tela e' **trasparente** (`kPaper = TPixel32(0,0,0,0)`,
  `ztorythumbnailcanvas.cpp:65`), quindi e' lo stesso caso del raster a colori pieni della #6, non un
  riempimento nuovo. Circa un giorno:
  - riusare la ricerca delle zone della #6 (`findAutoFillSeeds`, da spostare in un header comune come
    `autofilllinesplit.h`, coperto dal programma di prova) e `fullColorFill()`;
  - **tela a pagine**: limitare la ricerca alla vignetta del tratto (il suo bordo conta come esterno);
  - **undo a pezzetti** (`Patch`, `capturePatchesAt`/`applyPatches`): i pezzetti del riempimento insieme a
    quelli del tratto; NON `pushUndo()` (istantanea intera, vedi ~`ztorythumbnailcanvas.cpp:3277`);
  - **colore**: la Thumbs room non ha la palette di un livello (palette temporanea con un solo stile, o
    una variante con un `TPixel32`); **da decidere con Franco**: colore del pennello o un secondo colore;
  - interruttore Auto Fill nella barra; prove come la #6 piu' i tratti sul bordo della vignetta.
- **Cadmium: colorazione automatica da un fotogramma di riferimento — DA VALUTARE (Franco, 17/10,
  segnalato da terzi).** [latentspacelabs/cadmium-oss](https://github.com/latentspacelabs/cadmium-oss):
  si colora a mano un fotogramma, il modello **AnT** abbina le zone chiuse degli altri e le riempie a
  colori piatti (c'e' anche un GapCloser). App Electron (macOS arm64, Windows), server locale FastAPI
  (`/segment`, `/colorize`, `/predict`, PNG in base64) o versione Rust senza Python; CoreML/DirectML;
  codice Apache 2.0. Ci interessa perche' lo smart raster (inchiostro + zone con indice di palette) e'
  proprio cio' che vuole e restituisce: zone dal livello → server locale (`QNetworkAccessManager`, come
  Kitsu) → colore → stile di palette → `setPaint` + undo. Versione intelligente dell'«Autofill» del
  secchiello (`tnztools/autofilltlv.cpp`). **Dubbi:** licenza dei modelli e dati di addestramento NON
  dichiarati (niente nel pacchetto, bloccherebbe SignPath; strada pulita solo come **programma esterno
  opzionale**, schema `include/thirdparty.h`, modelli scaricati dall'utente); progetto giovanissimo; limite
  di 255 zone; solo colori piatti. Da verificare: server Rust gia' compilato per Mac/Windows o dentro
  l'app; avvio senza aprire l'app. Passi: provarlo su una sequenza esportata, poi chiedere la licenza.
- **Vecchie scorciatoie di Franco**: stavano in `stuff/profiles/users/francobianco/shortcuts.ini` (profilo
  morto), riportate il 15/10 nel profilo vivo `~/Library/Application Support/Ztoryc/Ztoryc/profiles/users/
  francobianco/`; ⌘⌥V = Paste Into ora e' predefinita (`30eb99eaf`).

### 🆕 Aperti dopo la 0.17 (sessioni del 12-13/10)

- **Export per Premiere: manca il collaudo su Premiere vero.** Il 14/10 nella 0.17.1: dissolvenze con
  start/end ratio (`ec9d2fe38`) e tagli in chiaro invece dei bordi a -1 (`f1daa7cb0`), provati da Franco
  in DaVinci e FilmCraft. Uscito nella 0.17 (`a8146e3cf`..`0687bf83c`,
  storia nell'archivio del 13/10). Da chiedere a chi ha Premiere (SlamRockwell / il suo montatore), con
  una build `preview.yml` se servono correzioni: dissolvenze (bordi a -1 + in/out sulla dissolvenza),
  audio letto come coppia stereo e non mono, 48 kHz assunti.
- **Firma del codice per Windows (Smart App Control) — filone a parte (Franco, 13/10).** La settimana
  del 6/10 Ztoryc non si e' installato su macchine Windows 11: Smart App Control blocca le app non
  firmate e, a differenza di SmartScreen, non ha «Esegui comunque». Strada scelta da valutare per prima:
  **SignPath Foundation** (gratuita per progetti open source; Claudio l'aveva chiamata «opensign», che e'
  invece un programma per firmare documenti). Requisiti (signpath.org/terms): licenza OSI per TUTTI i
  componenti e nessuna parte proprietaria → prima `license-guard` su tutto il pacchetto Windows (Vosk,
  Whisper, espeak-ng, ffmpeg, modelli); pagina «code signing policy» sul sito; build automatica con firma
  dentro `windows_build.yml` (action `signpath/github-action-submit-signing-request`, origin verification);
  editore del certificato = «SignPath Foundation». Alternativa a pagamento: Certum standard con SimplySign
  (~110-170 €/anno; il loro «Open Source» pare non valere per Authenticode). Limite: anche firmata, un'app
  nuova puo' essere bloccata finche' non ha reputazione — firmare installer + exe/dll, eventualmente
  inviarla a Microsoft o passare dallo Store. Nel frattempo: spegnere Smart App Control e' irreversibile
  senza reinstallare Windows.
- **Conform dal montaggio: aggiornare l'animatic dalle modifiche fatte nel montaggio — dopo l'export
  per Premiere (Franco, 13/10).** Storyboard Pro lo fa; da noi e' piu' fattibile del previsto, perche'
  il main e' gia' «quali fotogrammi di quale sotto-scena, in che ordine» e le clip esportate portano il
  nome dello shot. Comando «Conform from edit» che legge l'XML (FCPXML da DaVinci, xmeml da Premiere),
  mostra un riepilogo prima di applicare (shot accorciati, spostati, tolti) e si annulla con un ⌘Z.
  Fasi: (1) ordine, cancellazioni, taglio in coda, dissolvenze; (2) taglio in testa (colonna che parte
  dal fotogramma N della sotto-scena: verificare miniature, durate, export che oggi assumono 1) e shot
  spezzati o riusati (Copy = istanza condivisa con intervalli diversi); (3) audio, partendo dal mix
  finale come traccia unica. Limiti: cambi di velocita' e fermi immagine del montatore; clip rinominate
  nel montaggio perdono il collegamento allo shot.
- **Dalla review dei pin nell'immagine (`reviews/2026-10-13_reviewer.md`, aggiunta), B1/I1/I3 corretti:**
  - I2: nel trascinamento IK con **due pin** e personaggio specchiato il bersaglio dei pin secondari e'
    approssimato (A^-1*W senza il termine d, `pinTargetsAtFrame`): al rilascio puo' saltare. Collaudare,
    poi calcolare lo stesso d di `plantPins`.
  - I4: la conversione dei pin vecchi fa due risoluzioni per chiave, una volta sola: su scene lunghe
    puo' essere una pausa percepibile alla prima modifica del controller. Misurare.
  - `updateMatrix()` a ogni passo del drag IK: misurare su una scena lunga.
  - `anyStageOwned` in `plantPins` e' scritto e mai letto, e il commento dice altro (preesistente).
- **Dalla review di chiusura (`reviews/2026-10-13_reviewer.md`), nessun bloccante:**
  - I-2: altre chiamate a `vertexDeformation(skelId, v)` senza controllo nel Plastic tool; piu' robusto
    azzerare la selezione dei vertici al cambio di colonna. Aspetta il responso di `plastic_watch.log`.
  - I-4: oltre 4096 voci la cache dei pin si svuota tutta (render ZtoRig > ~3 min). Sfratto parziale.
  - M-a: «riprendere lo storyboard di prima» puo' offrire il `.bak` di una scena diversa con lo stesso
    nome (quello del rinomino alla creazione): dargli un suffisso diverso.
- **Crash del Plastic in `updateControls` — guardia `40c2d5c7b`, causa da confermare.** Tre crash il
  12/10 su sh330 al cambio di colonna (clic sull'intestazione, clic sullo scheletro di una colonna
  collegata, undo di un'animazione Plastic). Causa ricavata dai registri, NON presa con lldb: quando
  la guardia scatta scrive `crash/plastic_watch.log`. Se compare una riga dove prima crashava, causa
  confermata. Candidato upstream.
- **Crash della palette su sh280 — causa ignota** (invariato): `e32b865c3` lo previene,
  `crash/palette_watch.log` dice quale palette se ricapita.
- **Prove a mano che restano** del rifacimento shot: Add accanto a una colonna audio; Delete dal Board
  stando dentro uno shot; Cut → Paste di uno shot con un disegno fatto dentro; Copy/Cut/Paste
  incrociati Board ↔ Animatic. In piu' (dalla review): Add + ⌘Z non lascia la sotto-scena nel cast (M8).
- **Una finestra per ogni file mancante** all'apertura (comportamento di Tahoma): sulla copia di
  Messina centinaia di «It is not possible to load», uno alla volta. Proposta: un messaggio solo con
  l'elenco. Non per la 0.17.
- **Le due pose di riposo** (prof_rest, front_rest) di SOFIA stanno nella scena del personaggio ma non
  nel `.zrig` pubblicato: Update from Library non le porta. Da capire se e' giusto cosi'.
- **AGENTS.md cita `ztorybackpanel`** («Back to storyboard»), che non esiste piu': riga da correggere.
- **Piccoli, da osservare** (invariati): alias del tracker riscritti in ordine diverso a ogni apertura;
  sotto-scene di sfondo nella lista dei personaggi delle bocche; Save As di una scena SHOT senza `.ztoryc`.
- **Copie di prova** in `reference/test_projects/`: `messina_full` ora anche con `extras/sh330` e
  `extras/sh310` (3 GB, copiati il 12/10) e `scenes/sh330_render.tnz`; salvataggio del tracker in
  `scenetest/bak_review017/`; `scenetest/tcapp/` e' una COPIA dell'app (385 MB) per provare le
  librerie con tcomposer senza toccare il bundle vero — si puo' cancellare.

### 🆕 2026-09-26 — il `.ztoryc`: estrazione, prove, versione del formato (P1 prima del congelamento)

Audit strutturale in sola lettura: `~/ZtorYc/reviews/2026-09-26_audit-ztoryc.md` (i punti R2, R3 e
il save a ogni apertura li ha ricontrollati la sessione principale sul codice).
- **Difetti che perdono dati, gia' oggi**: testi dei `.ztoryc` v1 scartati al load (servono `<panel>`,
  il v1 non li ha); team/asset/produzione legacy mai passati al `.ztrack` e cancellati al primo save;
  save con `WriteOnly` senza controllo errori, e risalvato a ogni apertura se c'e' la produzione.
  Da CERCARE quanti file v1 esistono davvero nei progetti di Franco.
- `version="2"` scritto e mai letto; il codice morto `ZtoryModel::save/load` scrive un "4".
- Sei letture indipendenti dello stesso file, cinque ricette `.tnz`→`.ztoryc`.
- **Ordine inderogabile**: corpus di file veri + fotografia del comportamento di oggi → header dati solo
  QtCore → modulo `ztorycio` copiato senza correzioni (output identico) → ricollegare save poi load →
  prove Qt Test in CI (target `ZTORYC_BUILD_TESTS`) → SOLO ALLORA correzioni, versione, migrazioni.
- Da decidere (Franco) prima del congelamento: destino dei blocchi legacy e del percorso ASSOLUTO del
  `.ztrack` scritto negli shot esportati.

### 🆕 2026-09-25 — aperti dalla sessione (da decidere / da osservare)

- **Recupero dopo crash — i punti rimandati della review** (`~/ZtorYc/reviews/2026-09-25b_reviewer.md`):
  P2 restore che rimette un livello piu' vecchio di uno salvato a parte; P3 snapshot con livelli
  falliti che sostituisce quello buono + sostituzione non atomica; P4 `replaceFile` che toglie
  l'originale prima di sapere se la copia riesce; M1 marker/startRow nello snapshot; M2 palette di
  scena e frame in piu' al restore; M3 cartella visibile su Windows, pulizia di `kept/`/`replaced/`;
  M7 snapshot ripetuto senza cambiamenti. B1, B2, P1 gia' corretti.
- **Tendina personaggi** (P5): la ricarica del DB puo' perdere un asset aggiunto dal lip sync e non
  salvato (`ztorylipsyncdialog.cpp:162` senza `saveProjectDb`); manca `productionReloaded`.
- **Bocche** (P6 a/b): l'autosave di Tahoma fa aprire da sola la finestra del nome del set; serve
  una guardia di rientro e nessuna finestra dentro `onSceneSaved`.
- **Link anyway** (M5): lascia due asset sulla stessa scena.

- **Repeat con Loop anche su celle+chiavi** — PROPOSTA, non decisa. Oggi il Loop
  c'e' solo sul Repeat di SOLE chiavi (`83882cc3d`, 15/06): non era una
  regressione. Con keys-follow il ciclo continuo si ottiene selezionando un
  fotogramma in meno. Proposta: «l'ultima riga del blocco e' la prima della
  ripetizione dopo», per celle e chiavi insieme.
- **Intercalazioni strane tra chiavi (colonna mesh di FATINA)** — DA OSSERVARE:
  scena vecchia, chiavi buttate. Se ricapita: colonna, chiavi, cosa si vede, e
  salvare prima di cancellare. Forse lo stesso «sussulto fra chiavi» di ZtoRig.

### UX (bassa priorità) — Camera-view editing difficile da controllare

**Priorità: BASSA | Tipo: UX | Segnalato: 2026-05-30**

Comportamento storico di Toonz: stando in **camera view** e provando a modificare
la camera (Animate tool su colonna camera), le modifiche sono quasi impossibili da
controllare — trascinando si muove/zooma la *vista* invece dell'oggetto camera, e i
maniglioni di trasformazione sono ambigui rispetto al frame della camera stessa.

Non è un crash, è un limite di design del tool Animate quando il target è la camera
e si è già nel sistema di riferimento camera.

**Possibili approcci (da valutare):**
- Modalità/toggle "Edit Camera" che disabilita il pan-vista mentre si trascina la
  camera, o inverte la mappatura (drag = muovi camera, non vista).
- Maniglioni dedicati per la camera con feedback chiaro (frame + handle distinti).
- Eventuale gizmo camera custom (come per le annotazioni task 40).

**File (presumibili):** `sceneviewer.cpp` (gestione drag in camera mode),
`edittool.cpp` / `tool.cpp` (Animate tool su camera column).

---

### NEW — Room TRADITIONAL (task 38)

**Priorità: MEDIA | Tipo: NEW**

Workflow tradizionale: Import scansioni → Cleanup → Ink & Paint.
Note: GTS (scanner TWAIN) è solo Windows e separato da Tahoma2D; su macOS la
scansione è esterna. Room dedicata con Cleanup + Xsheet + Viewer + Style Editor.
Pulsante "Import Shot Frames" nel BOARD per caricare immagini scannerizzate
nella sub-scene corretta.

**File:** `mainwindow.cpp` (nuova room), `storyboardpanel.h/.cpp` (pulsante import).

> ✅ **DECISO da Franco il 2026-09-24: si fa, entra nella 1.0 (road map B12).**
> Modello: le room di OpenToonz (Drawing / **Cleanup** / InknPaint…). Deve avere
> la **scansione dall'app** e il **cleanup del segno**.
>
> Cosa c'e' davvero nel codice (verificato il 2026-09-24):
> - **Il cleanup c'e' tutto** (cleanupsettingspane/popup/preview, autocentratura
>   sui fori `autopos.cpp`): manca solo una room che lo metta in vista. La room
>   Cleanup di OpenToonz (`layouts/rooms/OpenToonz/room2.ini`) e' CleanupSettings
>   + Viewer + Xsheet + ToolBar + ToolOptions.
> - **La scansione NON c'e'**: non e' rotta, e' stata **tolta da Tahoma2D** nel
>   2020 (`5957d4d67`, «Remove Scan Stuff»: TWAIN, Epson USB, TScanner, i
>   comandi e i menu). OpenToonz ce l'ha ancora (`tnzbase/tscanner/`).
> - Il codice di OpenToonz parla **TWAIN** (su Windows funziona ancora) e
>   **Epson via USB diretto** (solo vecchi modelli professionali). Sul Mac di
>   Franco lo scanner passa da **Image Capture** (`EPSON Scanner.app` in
>   `/Library/Image Capture/Devices`) e **non ci sono sorgenti TWAIN** → il
>   TWAIN di OpenToonz sul Mac non troverebbe niente. Sul Mac la strada e'
>   **ImageCaptureCore** (`ICScannerDevice`); su Windows il TWAIN di OpenToonz;
>   su Linux SANE (o nessuna scansione nella 1.0).
> - Alternativa unica per i tre sistemi: **eSCL/AirScan** (HTTP in rete), che
>   quasi tutti gli scanner di rete recenti parlano — ma esclude quelli USB.
> - **Lo scanner di Franco e' una multifunzione HP in wifi**: sul Mac e'
>   registrata come `HP ENVY 4520 series` (stampa via `_ipps._tcp`). E' del
>   tipo che parla eSCL → **strada scelta: client eSCL in Qt**, stesso codice sui
>   tre sistemi (GET `/eSCL/ScannerCapabilities`, POST `/eSCL/ScanJobs`, GET
>   `NextDocument`). Scoperta via Bonjour `_uscan._tcp`, con l'indirizzo IP a
>   mano come ripiego (su Windows Bonjour non e' garantito). Il 24/09 la
>   stampante era spenta: **il supporto eSCL va confermato** con una GET delle
>   capabilities appena e' accesa. Piano piatto A4, un foglio alla volta.
> - ⚠️ **Esiste gia' una specifica, di luglio: `SamDrive/Ztoryc/SCAN_MODULE.md`**
>   (Fase 1 solo macOS, **ImageCaptureCore**, soglia B/N con anteprima, import
>   nella cella; dice esplicitamente di NON riciclare il `tscanner` di
>   OpenToonz). Scoperta DOPO l'analisi qui sopra. Le due strade non si
>   escludono: sul Mac ImageCaptureCore vede anche l'HP in wifi (via AirScan)
>   e l'Epson USB; eSCL servirebbe a Windows e Linux. Da decidere quando si
>   riprende la room.

---

---

### 🟡 FATTO 2026-09-24, DA COLLAUDARE — parenthetical dentro la battuta esclusi dal lip sync

Domanda di Franco. Gia' gestiti: parenthetical su riga propria (saltato) ed
estensione sul nome (`MARIO (V.O.)`). Mancava quello DENTRO la battuta
(`MARIO: (ride) Non ci credo`): ora `parseDialogue` toglie `(...)` dal testo
di ogni battuta prima dell'allineamento.

### 🎞️ CONFORM DALL'EDITORIAL — valutato fattibile (2026-08-16)

> Franco, confrontando con Storyboard Pro: *«il pezzo importante e' il conform
> ma per come si lavora in ztoryc la vedo difficile»*. Valutato sul codice: e'
> **fattibile, e meno difficile di come suona**, perche' i pezzi ci sono gia'.

**Cosa esiste gia':**
- **l'ancoraggio d'identita'**: l'export FCPXML scrive `name` su ogni
  `asset-clip` (storyboardpanel.cpp ~6587), e `shotLabel` e' un identificatore
  stabile («primary, v4+» in ztorymodel.h);
- **la durata E' gia' «celle nel main xsheet»**, quindi cambiarla e'
  un'operazione che il programma fa gia' (`onShotDurationChanged`,
  `resequenceXsheet`);
- **riordino, taglio e fusione** esistono come primitive con undo.

Quindi il conform non e' un motore nuovo: e' **leggere l'XML, confrontare, e
applicare con cio' che c'e'**.

**La parte difficile e' semantica, non tecnica**: cosa fare di cio' che il
montatore ha fatto e che nello storyboard non ha corrispettivo — clip nuovi
(non si puo' inventare un pannello), ritempi DENTRO uno shot, transizioni
cambiate. Per questo va fatto come **differenza da approvare**, non
applicazione automatica: «SH020 48→36, SH030 rimosso, ordine cambiato».
Stesso principio con cui l'apply del lip sync elenca i conflitti invece di
sceglierli.

⚠️ **DA PROVARE PRIMA DI SCRIVERE UNA RIGA** (dieci minuti): esportare, importare
in DaVinci, riesportare XML e guardare se `SH020` e' ancora nel nome del clip.
Se DaVinci rinomina o perde il nome, l'aggancio salta e tutto il resto non
serve. Quella prova decide se il conform e' un lavoro o un problema.

---

### 🚪 TOGLIERE L'OBBLIGO DI USCIRE DALLO SHOT

> *«deve essere gestita dal programma senza obbligare ad uscire dallo shot»*
> (Franco, 2026-08-16). ✅ **DECISO il 2026-08-17: si fa, ma IN CODA A TUTTO.**

Ne e' rimasto **UNO solo**: `ztoryanimatic.cpp` ~6270, eliminazione di una
traccia audio mentre si e' dentro uno shot.

> «Exit the shot (Back to Animatic) to delete an audio track.»

⚠️ **STIMA CORRETTA il 2026-08-17 — NON e' piccola**, come era stata valutata il
giorno prima. Guardando il codice:

- `deleteColumnsWithoutUndo()` prende l'xsheet da `TApp::getCurrentXsheet()`, e
  non e' una riga isolata: cancellare una colonna smonta anche gli **FX
  collegati** e la voce nel **peg tree**. Un undo scritto da noi vorrebbe dire
  riscrivere `DeleteColumnsUndo`, che e' una classe intera.
- Scambiare temporaneamente l'xsheet corrente NON e' indolore:
  `TXsheetHandle::setXsheet()` **emette `xsheetSwitched` e invalida le
  texture**. Due scambi = due ricostruzioni di tutti i pannelli, cioe' il costo
  che il 2026-08-16 e' stato tolto a fatica.
- 🎯 **E si capisce perche' quel messaggio esiste**: anche `DeleteColumnsUndo`
  risolve l'xsheet da `TApp` **al momento dell'undo**. Annullare la
  cancellazione di una colonna dopo essere entrati in una sotto-scena la
  ripristinerebbe nell'xsheet sbagliato. Quel guard non e' pigrizia: qualcuno
  ci e' finito dentro e si e' difeso.

**Strada scelta (A)**: rendere i comandi colonna **consapevoli dell'xsheet**,
comando e undo. E' la correzione giusta, vale anche per l'undo, ed e'
**candidato PR upstream** — il difetto e' di Tahoma/OpenToonz, non nostro.
Vedi `UPSTREAM_PR_CANDIDATES.md`.

---

### 🎥 VALUTATO E RIMANDATO — AV1 e l'ffmpeg del 2020

Franco ha chiesto (2026-08-04) se dalle specifiche AV1 di aomedia esca qualcosa
di utile. **Dalla pagina no**: sono definizioni di codec (bitstream, binding
ISOBMFF, payload RTP, HDR10+), roba per chi scrive encoder.

L'unica idea sensata sarebbe **AV1 come formato di uscita** per gli animatic
(30-50% piu' leggeri a parita' di qualita', royalty-free). Ma:
**l'ffmpeg che distribuiamo e' del 2020** (`N-99076`, copyright fino al 2020) e
**non ha alcun encoder AV1** — verificato con `ffmpeg -encoders`, l'unica
corrispondenza e' `wmav1`, che e' audio.

Quindi il costo non e' nel nostro codice (una voce in piu' nella lista formati)
ma nel **sostituire il binario ffmpeg in tre bundle**, e quel binario legge e
scrive TUTTI i video, importazione compresa.

**Decisione: non ora.** Se un giorno si aggiorna ffmpeg, la modifica che si
ripaga non e' AV1 ma [[project_video_import_slow]] — l'importazione che estrae
tutti i frame su disco nel thread dell'interfaccia. Quella fa perdere tempo a
ogni import; AV1 farebbe risparmiare megabyte una volta a consegna. Aggiornando
ffmpeg, AV1 arriva quasi gratis nello stesso giro.

### 🔮 Famiglia futura: GENERATORI di keyframe (overshoot, bounce, shake cam)
Idea di Franco, 2026-08-04. Sono **una feature a se'**, non dei preset:
- **Overshoot** — il valore supera il bersaglio e ci rientra (una posa che non
  si raggiunge ma si oltrepassa: e' la differenza fra meccanico e con peso).
- **Bounce** — la stessa cosa ripetuta e **smorzata**: supera, torna, risupera
  di meno, si posa.
- **Shake cam** — aggiunta da Franco: tremolio di camera.

**Perche' non sono preset**: un segmento fra due chiavi e' una singola bezier
cubica, puo' fare UNA gobba. Un'oscillazione smorzata richiede **piu' chiavi con
ampiezza calante**, cioe' vanno GENERATE. Gli altri preset scrivono due numeri su
un segmento che esiste gia'; questi cambiano quante chiavi ci sono.

**Avranno dei settings** (intuizione di Franco, ed e' giusta): durata, ampiezza,
numero di oscillazioni, smorzamento. Quindi servono un dialogo e delle scelte:
dove finisce l'oscillazione se dopo c'e' un'altra chiave? spostando la chiave
finale, le chiavi generate seguono o restano? il Rove che fa su chiavi non messe
dall'utente? Probabilmente la risposta e' la stessa data al Rove — **one-shot**,
nessun flag serializzato — ma va deciso e collaudato a parte.

✅ **FUNCTION EDITOR COMPLETO — 2026-08-04** (commit `9b8e73921`). Tutte e tre
le voci escluse dalla prima fase sono chiuse e collaudate da Franco: preset di
easing, **speed graph** in sola lettura, **curve linkate**.

Decisioni di progetto prese con Franco, da non ribaltare senza motivo:
- **Speed graph**: riquadro sotto ad asse tempo condiviso (non sovrapposto — lo
  screenshot di una scena vera con sei curve ciano ha mostrato che sovrapporre
  le derivate sarebbe stato illeggibile); **solo curve selezionate**, come
  «only show selected» di Blender; nessun asse verticale etichettato.
- **Curve linkate**: il flusso parte dalle **guide**, non dalla curva da
  pilotare — quella spesso non esiste ancora e non si potrebbe selezionare
  (difetto trovato da Franco al primo collaudo). Canali abbinati **per nome**,
  bersaglio = elenco di **colonne** a scelta multipla. L'intervallo lo decide la
  **selezione**, perche' guidare un tratto e animare a mano il resto e'
  legittimo.
- **Niente trascinamento** dall'albero: e' un gesto uno-a-uno e il modello e'
  molti-a-molti. Scartato da Franco: «per come funziona non avrebbe senso».
- **Niente dialogo di modifica** del collegamento: l'espressione e' gia'
  visibile e modificabile selezionando la curva guidata. Sarebbe stata una
  seconda strada peggiore per la stessa cosa.
- **Marcatori nell'albero**: freccia + colore + corsivo. La freccia perche' un
  canale puo' essere guida E guidato insieme (catena) e il caso misto si mostra
  da se'; il colore serve a trovare la riga scorrendo, non a dire cosa fa.

⬜ ~~Restano DUE voci~~ **(storico, ora chiuse)** delle tre escluse dalla prima fase (i **preset di easing** sono ✅ **FATTI e collaudati il 2026-08-04**, commit `07e6528f7`: quindici curve nominate Sine/Quad/Cubic/Quart/Expo x In/Out/In-Out nel menu contestuale del grafico). Nessuna e' bloccata dal
modello dati — verificato leggendo il codice, la nota iniziale che diceva il
contrario era sbagliata:
- **Speed graph** — vista della derivata, dove gli errori di spacing si vedono
  (nel valore no). In **sola lettura** e' contenuto e vale il 90% del beneficio;
  renderlo editabile e' un progetto a se', perche' un punto spostato nello spazio
  della velocita' va reintegrato in quello del valore.
- **Funzioni linkate** — una curva che pilota piu' parametri con un offset.
  **Gia' possibile oggi**: `TDoubleKeyframe::Expression` + grammatica che
  referenzia altre colonne + rilevamento dei riferimenti circolari, e
  `Channel::getExprRefName()` e' gia' il payload del trascinamento col tasto
  centrale dall'albero. Manca solo la UI: un gesto invece di sintassi digitata.
- ✅ **Preset di easing — FATTO 2026-08-04.** Si sdoppiava, e infatti e' stata fatta solo la meta' facile. Le **forme di ease** sono valori di
  `m_speedIn`/`m_speedOut` su un segmento e viaggiano sulla macchina di
  applicazione in blocco gia' costruita: poche ore. **Overshoot e bounce no**:
  richiedono di GENERARE keyframe, ed e' una feature diversa e piu' grande.

Ordine consigliato per valore/rischio: preset di ease, speed graph in sola
lettura, funzioni linkate.

**🔧 IN LAVORAZIONE — ZtoRig pose-blend (task 59 + correttive di giuntura).**
⚠️ **Worktree separato**: `/Volumes/ZioSam/tahoma2d-workspace/tahoma2d-superplastic`,
branch `feature/ztorig-pose-blend`. **Il bundle da lanciare e deployare è
`Ztoryc-SP.app`, NON `Ztoryc.app`** (quello è master e NON contiene ZtoRig).
Master resta releasabile: il lavoro non va lì.

Stato al 2026-07-26d — il motore c'è (pose assolute/offset, stamping delle chiavi
plastic sull'xsheet, correttive di giuntura milestone 1/3). Franco ha collaudato
il rework finale dello slider auto-keying (l'unica parte mai verificata a mano):

- ✅ **Offset che schizzava via — RISOLTO** (`422461463`, verificato).
- ✅ **Gli altri slider non si azzerano — RISOLTO** (2026-07-26c, verificato). La forza
  ora è REGISTRATA nella curva guida invece che dedotta. Trappola trovata strada
  facendo: `m_guide` alimentava ancora il *blend* a runtime, quindi il fix proposto
  avrebbe applicato la posa due volte → blend rimosso (era vestigiale).
- ✅ **Pose di PERSONAGGIO, non di colonna** (2026-07-26c, verificato). Sparivano
  cambiando colonna sul rig esploso. `characterParts()` usa la stessa risalita di
  `PlasticTool::characterColumns()`; Record scrive su tutte le colonne, le operazioni
  si propagano per nome, un solo undo per gesto.
- ✅ **Posa Base** (2026-07-26c, verificato). Su un rig esploso il riposo vero è il
  disassemblato: si marca un'azione come Base e lo stamping interpola da lì.
- ✅ **Modalità `Part`** (2026-07-26c). Richiamo esatto sui soli parametri registrati —
  per fonemi e pose per-arto. `Offset` rinominato `Add`.
- ✅ **IK spento spegne davvero i pin** (2026-07-26c, verificato). `pinsEnabled` non era
  guardato da NESSUNA parte nella valutazione.
- ✅ **Angle bounds: il gizmo non creava mai la prima chiave** (2026-07-26c). Il ramo
  animato era irraggiungibile. Ora chiavia sempre → i bound seguono anche i livelli.
- ✅ **Multi-pin — MIGLIORATO molto** (2026-07-26d). A/B fatto: non era una regressione,
  era preesistente. Causa vera: `solveMultiAnchor` (drag) non clampa ai limiti d'angolo,
  `plant()` (valutazione) sì → il pin secondario mollava appena un arto aveva bound. Ora
  i limiti cedono al pin; più «il corpo resiste» (bisezione di fattibilità nel drag).
  Residuo peggiore da 10.4% a ~1.5% della diagonale del rig. Nuovo slider **IK Max Step**
  (1-90 gradi/evento, default 15).
- 📐 **Anche e spalle — LE MISURE.** Lo *stato* di questa voce sta in «Aperti al
  2026-08-02», dove il 2/8 Franco l'ha ricaratterizzata ancora: succede **solo su
  animazioni vecchie**, il che sposta il sospetto dal solver al dato già in scena. Qui
  sotto restano le misure del 27/7, che valgono comunque e che nessuno deve rifare.

  RICARATTERIZZATO
  2026-07-27 **con misure**, la diagnosi precedente era sbagliata. Franco: il controllo
  delle anche è ORA BUONO (dopo «il corpo resiste» + IK Max Step del 26d) e va
  **conservato**: NON fare la riscrittura «leva = cursore» a tappeto. Resta che
  «a volte basta poco e il personaggio scatta di colpo».

  **Misura** (build con `[IK_FEASIBLE]`, `lib_gino` rig single level, frame 23, pin sui
  due talloni, anca sx = `v=1`, anca dx = `v=5`, ramo `multiAnchor`):

  | | bersaglio | mouse | movimento |
  |---|---|---|---|
  | v=1, 1° evento | 9.93 | 9.93 | **204.77** (20x), poi il giunto si PIANTA |
  | v=5, metà corsa | 114 | 164 | **360** |
  | v=5, metà corsa | 87 | 486 | **359** — ma 90 → 16 |

  **ESCLUSO con misura** (non per deduzione): NON è la bisezione di fattibilità né i
  limiti d'angolo — `accepted` medio 0.995, 45 eventi su 46 al valore pieno, nessuno
  sotto 0.1: la bisezione non contratta quasi mai. Non è il Distance, non sono i bound
  semiaperti (il codice ripiega correttamente sul limite statico, `plastictool_animate.cpp:2034`).

  **Dove sta**: l'amplificazione è FRA il bersaglio e la posa risolta, con il vincolo
  pienamente soddisfatto. **La posa risolta non è funzione continua del bersaglio**:
  bersagli vicini → pose lontane (90→16, 87→359). Firma di un solver con più bacini di
  convergenza (FABRIK dentro `solveMultiAnchor`), non di un anello di retroazione.

  **Prossimo passo**: strumentare DENTRO `solveMultiAnchor`/`poseAt` — confrontare il
  bersaglio `t` con `P[v]` risolto e vedere se passate FABRIK vicine convergono a
  configurazioni diverse. Serve una build.

  **Strumenti già in codice** (non sono fix, non vanno in release): `ZTORYC_NO_ANGLE_CLAMP`
  spegne il clamp dei limiti (keyed E statici) per A/B; `[IK_FEASIBLE]` logga quanta parte
  del passo sopravvive alla bisezione. **Sono su master** (ci sono arrivati con il merge
  di ZtoRig, non col merge del 3/8): innocui a variabile spenta, ma restano due
  interruttori di debug in una build che si rilascia — da togliere quando la voce si
  chiude. I cinque membri `m_ikSweep*` che erano segnati come inutilizzati **non ci sono
  più**: verificato il 2026-08-03, quella pulizia è già stata fatta.
- ✅ **Angle bounds che risentono della rotazione del padre** (solo multi-colonna) —
  **RISOLTO 2026-07-27, verificato da Franco** («ora questa cosa è perfetta»).
  **Non era un problema di limiti: era il PIAZZAMENTO.** Il parenting a un hook portava
  la POSIZIONE del vertice ma non l'orientamento del suo osso, quindi piegando il busto
  la colonna del braccio non ruotava — e il braccio finiva fuori da bound che invece
  seguivano il corpo. Fix in `TStageObject::computeLocalPlacement` (`tstageobject.cpp`
  ~1884): un figlio agganciato a un vertice di mesh **plastica** eredita anche di quanto
  l'osso di quel vertice ha ruotato dal riposo → `makeRotation(ang + hookAng)`. Guardia
  stretta: un hook ordinario su un disegno normale non ha osso né deformazione e si
  comporta esattamente come prima. Interruttore A/B: `ZTORYC_NO_HOOK_ROT`.
  **Candidato upstream** (è comportamento storico di Toonz, non un bug): vedi
  UPSTREAM_PR_CANDIDATES.md, sezione feature request.

  **Due vicoli ciechi, annotati perché costano ore a chi li ripercorre:**
  1. `parentColumnRefDirs_animate()` cablato nel clamp — il vecchio TODO lo indicava come
     la cura. È la cura sbagliata: una volta che la colonna ruota, lo spazio locale ruota
     con lei e osso/bound/ventaglio seguono da soli. Sommare anche uno scostamento ai
     limiti **conta la rotazione due volte** (sintomo: i bound «si modificano leggermente»
     e compaiono linee con valori diversi da quelli del gizmo). Scritto e ritirato in
     giornata.
  2. Il TODO diceva di strumentare `writeBackAnglesFor_animate`. Misurato: per il drag di
     un giunto non-IK **non viene mai chiamata** (0 righe su 52 eventi). Il clamp che conta
     è `PlasticSkeletonDeformation::updateAngle`. E il range misurato era **identico** nelle
     due pose del busto (-95.38 in entrambe): il range non è mai stato il difetto.
- ✅ **Riattivando l'IK il personaggio salta — RISOLTO** (`fbafaeee5`, mergiato su master
  il 2026-08-03). Uscire dall'IK fa il bake in FK e molla i pin, ma i target di scena
  (PINWX/PINWY) catturati prima restavano indietro: descrivevano dove stava il piede
  quando venne piantato, cioè una posa che il bake aveva già assorbito. Rientrando, il
  primo solve trascinava il personaggio su quel bersaglio stantio. Ora rientrando si
  **ri-piantano i pin ATTIVI dove il personaggio sta in quel momento**, con lo stesso
  identico calcolo di `togglePinAtCurrentFrame` (per non avere due modi di catturare un
  bersaglio che un giorno divergono) e solo per i pin già attivi al frame corrente
  (riaccendere l'IK non deve inventare vincoli che non c'erano).
- ✅ **Correttive di giuntura, milestone 2 (authoring) — FATTA** (`d32e6c5ea` +
  `a9263e0a2` + `960a856e9`, mergiati il 2026-08-03). Il pennello misura la distanza
  **lungo la maglia** (BFS su `buildDistances`) e non a schermo, così col gomito piegato
  lavora su ciò che tocca invece che su ciò che copre; selezione multipla dei giunti con
  shift+clic; lo stacking order si assegna a tutta la selezione in un solo undo.
  ⚠️ Trappola pagata due volte: `buildDistances` scrive **solo** i vertici che la BFS
  visita, quindi con l'array a zero le isole staccate (braccia, gambe) restavano a
  distanza 0 — cioè più vicine di tutto. **Non raggiunto deve voler dire lontano.**

> **Le voci ancora aperte di ZtoRig non stanno più qui.** Vivevano in due posti che
> avevano già cominciato a divergere. Stanno tutte in **«Aperti al 2026-08-02»**, che è
> l'unica lista di stato; qui restano solo le prove e le misure, che è ciò per cui
> questa sezione serve.

**✅ FATTO — Import da carta nella Thumbnail room (task 63)**, completo e mergiato su
master il 2026-07-26 (`d7b7ff283`). Stampa foglio A4 (vuoto fotocopiabile o con i
thumbs), import da file multi-foglio e cattura da webcam, tutto verificato da Franco.
Dettagli nel CHANGELOG del 2026-07-26.

**🆕 NUOVO FILONE — Pose vettoriali / blend shape (avviato 2026-07-27).**
Primo test **funzionante e verificato**: due disegni vettoriali come estremi,
`TInbetween` come motore, slider a pilotare → «è una bocca eccome» (Franco).
Riquadro di test nel pannello ZtoRig, distruttivo e opt-in.

Architettura decisa: **NON serve un nuovo tipo di livello**. Una colonna con
deformazione Plastic espone già UN disegno e cambia forma via parametri
chiaviabili applicati al render — serve una **deformazione nuova sullo stage
object**. E il sistema di pose (Add/Pose/Part + curva di forza) **è già un
sistema di blend shape**: manca solo un secondo tipo di bersaglio, delta di
PUNTI per id di stroke accanto ai delta dei parametri.

Mattoni, in ordine:
1. **ID persistenti sui punti** — primo e non aggirabile. Inserimento a forma
   invariata via suddivisione di de Casteljau (stesso *t* su tutte le pose).
   Cancellazione = punto nascosto con peso 0, mai rimozione vera.
2. **Delta vettoriale dentro `PoseAction`**, accanto ai delta dei parametri.
3. **Sostituzione a render-time**, come le dissolvenze animatic (v0.8.0).

Da decidere prima di partire: stroke interi che compaiono/scompaiono, unione e
divisione di stroke, e che gli ID sopravvivano al salvataggio (entrano nel
formato file — la decisione più vincolante).
⚠️ Il vettoriale è **PLI**. TLV è raster colormappato.

**🆕🆕 POI — M5: Integrazione Kitsu [brainstorming 2026-06-26/27].**
Il prossimo grande filone. Tracking/review della pipeline via Kitsu (CGWire).
- **Client config-driven** (`KitsuClient`, QtNetwork + QJsonDocument): un solo URL+login,
  funziona identico su istanza locale docker, LAN, tunnel Cloudflare e **CGWire hosted**.
- **Modello sync = partizione di autorità** (NON bidirezionale campo-per-campo):
  Ztoryc autorità su struttura pre-produzione (shot/sequenze/timing/tecnica) → *push*;
  Kitsu autorità su review (WFA→DONE/RETAKE del supervisor) → *pull*. Conflitto vero
  ridotto a 1 campo (status stesso task) → last-write-wins su `updated_at`, Kitsu vince
  sugli stati di approvazione.
- **Upload-on-render**: opzione nei Render Settings → a render finito carica il filmato
  come preview sul task e fa **WIP→WFA**. Niente problema 100MB: upload su **endpoint locale**
  (LAN, salta Cloudflare); doppio URL `kitsu_local_url` / `kitsu_remote_url`. Proxy ffmpeg
  opzionale per review leggere da remoto.
- **Deployment-agnostico per altri utenti**: thin launcher sopra il docker-compose
  UFFICIALE CGWire (immagini pullate a runtime, no fork del deploy) come companion opzionale;
  oppure CGWire cloud (solo URL). Status/task_type **letti dal server**, mai hardcoded.
- **Fasi:** (1) login JWT + pull progetti/task_status reali + mappa status; (2) push shot
  list; (3) upload-on-render + sync status. **Partire dalla Fase 1** sull'istanza locale.

**🆕 DOPO KITSU — Export montaggio (DaVinci Resolve) [brainstorming 2026-06-27].**
Ultimo tassello della pipeline. L'animatic È già un rough edit (shot+timing+in/out+audio).
- **Via consigliata:** export **OTIO** (OpenTimelineIO, nativo in Resolve) o FCPXML/EDL —
  one-way Ztoryc→Resolve, portabile anche a Premiere/FCP. Round-trip solo se serve davvero.
- Alternativa "live": Resolve Scripting API (Python) per popolare la timeline con un click.
- Da verificare: cosa importa Resolve più pulito (OTIO vs FCPXML) + relink dei media.

**✅ FATTO — RILASCIATO in 0.6.3 (2026-06-27) — Production Tracker DI PROGETTO (roadmap A→B3d).**
Il tracker è ora un sottosistema di progetto completo (`production.ztrack`): shot list da
TUTTI gli storyboard del progetto con timing + task per-tecnica + status; Asset list, Team,
production data, **naming convention** e **Workflow** definibili/customizzabili. UUID v5
stabili shot+asset, **back-link nei .tnz esportati** (Fase A), pipeline status automatica
(export→READY, primo open→WIP), auto-workflow detection per tecnica, badge SB sugli
storyboard. Restano per il design doc completo: **export-to-AI per animatix** (proiezione
non ancora implementata) e l'integrazione **Kitsu** (M5, sopra). Vedi `DESIGN_production_tracker.md`.

**✅ FATTO — RILASCIATO in 0.6.3 — Export to worksheet (XLSX di progetto).**
`exportFullProject` (QXlsx): un .xlsx con tutti gli storyboard + tutti i tab (Project /
Overview / per-tecnica / Team / Assets / Workflows), status colorati Kitsu + dropdown.
Anche export per-scena sul Board ("Export Storyboard Spreadsheet").

**✅ FATTO — RILASCIATO in 0.6.2 (2026-06-23) — Thumbnail panel (sketch grid → export to board).**
Pannello (non ancora una "room") con griglia di panel su un raster contiguo MyPaint:
export-to-board (ritaglio panel → livello OVL multi-frame + sotto-scena + shot reale) +
shrink; persistenza per scena; **merge panoramiche** (merge esplicito di panel adiacenti, no
slicer geometrico); **transform tool** (move/copy/scale/rotate + lazo); **undo/redo**;
zoom-rotella + scrollbar + cursore pennello; griglia 4x4 default.
Aperti (prossime release): tasto Canc nudo (focus), icone Lucide/Phosphor — vedi
[[project_thumbnail_room_fase3]].

**✅ FATTO — Task 54: Custom logo nel PDF storyboard.** Campo UI + resolve path + render
(`painter.drawPixmap(...logoPixmap)` in `storyboardpanel.cpp`).

**✅ FATTO (auto-return) — Task 53: Shot ops in edit-shot mode.** Copy/Clone/Cut/Paste/Delete
da dentro una sub-scena funzionano: `onCopyShot()` & co. risalgono al main xsheet
(`while getAncestorCount()>0: MI_CloseChild`) prima di operare. Se in futuro serve l'operazione
**in-place** (senza uscire dalla sub-scena), è un raffinamento separato.

**✅ FATTO (2026-06-19, commit `d194149ad`) — Finalizzazione UI dedup: toolbar Board↔Animatic.**
Niente bottoni shot duplicati tra Board e Animatic nelle room Ztoryc. I comandi shot
condivisi vanno sulla toolbar della **timeline Animatic, parte SINISTRA** (così cadono
sotto il Board); i tool di editing a seguire a destra. Questo libera la toolbar del
**Board** per: menu auto/keep/renumber, numbering options, light arrow (+opzioni),
export PDF/scene/animatic (gli export forse anch'essi sull'Animatic). Motivo: il panel
Board può essere ristretto → troppe icone danno problemi.
- **Vincolo invariante:** ogni panel resta self-sufficient — una room custom col solo
  Board deve riavere TUTTI i bottoni. Quindi NON spostare i bottoni: ogni panel tiene la
  toolbar completa e nella room di default **nasconde i duplicati a runtime** se rileva il
  panel "owner" vicino (owner = Animatic).
- **Come:** enumerare i vicini con `currentRoom->findChildren<TPanel*>()` (room è un
  `TMainWindow`; pattern già usato in `floatingpanelcommand.cpp`, `mainwindow.cpp:1584`);
  su `showEvent`/cambio room il Board nasconde i bottoni condivisi se c'è un Animatic.
- **Complementare:** overflow "»" sulla toolbar Board (QToolBar extension o menu More) così
  da sola ristretta non perde mai bottoni.
- **Da decidere a inizio task:** lista canonica dei bottoni condivisi (un posto solo) +
  identificare i file room `.ini` di default (bundle + ~/Library). Logica shot già in
  `ztoryshotops` (dedup di logica fatto); questo è SOLO la parte UI/toolbar.

### ⌨️ Keys-cels — residuo aperto (resto della feature: FATTO, vedi DONE/archivio)

5. **Selezione combinata governata dal link "Keyframes Follow Exposure" [DESIGN, NUOVO].**
   Richiesta utente: con pref ON, *qualsiasi* selezione (incluso il drag sui diamanti)
   deve produrre una `TCellKeyframeSelection` (chiavi + celle sottostanti); con pref OFF
   selezione indipendente. Oggi metà già funziona (selezione CELLE → combinata); manca
   il verso selezione DIAMANTI → combinata quando pref ON. Cambio trasversale alla logica
   di selezione dell'xsheet (xsheetviewer/cell viewer mouse handling), impatta TUTTI i
   comandi combinati → da testare sull'intero repertorio. Priorità: valutare dopo dedup.

### 🔧 Aperti — investigare / bassa priorità

47. ✅ RISOLTO (verificato da Franco 2026-07-21) — Audio scrub meno reattivo dopo il merge.
    Lo scrub del viewer/xsheet normale e' tornato reattivo sul singolo frame; nessun
    intervento ulteriore necessario. (L'indagine A/B pre/post merge non serve piu'.)
41. NEW Cache RAM threshold configurabile (BASSA) — ora a 14.3% shipped in `tsystempd.cpp` (il tentativo di alzarlo al 25% è stato revertito perché l'eviction aggressiva crashava il Save All su scene pesanti, raster liberato durante `TRasterCodecLZO::compress`). Rifarlo in modo MIRATO: non toccare l'eviction globale durante i save; semmai rilevamento per classe di macchina (≤8GB→più aggressivo) + opzione utente. ⚠️ Collegato: cache-leak post-render (frame restano in cache, ~17GB su scena pesante; fix upstream `be20f9512` da portare).

Milestone:
- M2: In/Out Marker, Roll, Slide, Doppio Viewer, Export render
- M3: Quick-shot selector, Export PDF migliorato
- M4: Room REFERENCE (canvas PureRef-style)
- M5: Kitsu Integration (kitsu.ztoryc.org su Mac mini M4)

---
---

---

## 🦴 ZtoRig / personaggio

- **NEW, IDEA (Franco, 2026-11-19) — un MCP dentro Ztoryc, perche' Claude possa usare rig e layout.** Non iniziato.
  **2026-12-02: progetto scritto** in `~/ZtorYc/DESIGN_ztoryc_mcp.md` (P2 nella ROADMAP, Pipeline AI, 1.x
  dopo Natale): impostazione presa da GroundZero 1.8.1, il loro codice NO (~930k righe, tocca il core);
  prima tappa = lettura + export layout + coda render + Kitsu, banco di prova filorosso. Rig e layout
  qui sotto restano le tappe successive.
  Prima si guarda come lo fa groundzero: un maintainer sta mettendo un MCP dentro OpenToonz, ed e' per questo che
  ha chiesto di aspettare con la build Apple Silicon (PR #176).
  - **Rig di un personaggio di Puppetoonz:** le parti hanno gia' un nome, quindi le articolazioni si ricavano da
    dove si toccano. Poi scheletro Plastic e mesh, un render di prova e la correzione. Lavoro a regole: adatto.
  - **Layout dallo storyboard:** leggere il pannello del Board, mettere il personaggio nella posa schizzata e
    posizionare BG, personaggi e props. Per confrontare si mette il pannello semitrasparente sopra il render.
    Il risultato e' un layout grezzo, che Franco rifinisce.
  - **Animazione:** solo la parte meccanica, cioe' lip sync dal `.zmouth`, pose chiave descritte a parole,
    cicli e blocking. La recitazione resta a Franco: Claude vede fotogrammi fermi, non il movimento.
  - **Comandi minimi da esporre:** leggere scena e colonne; render di un fotogramma; posizione, scala e rotazione
    di colonne e pegbar; ossa e mesh Plastic; angoli delle ossa a un fotogramma (con la chiave); leggere i
    pannelli del Board.

- **Proxy 3D per il giro di testa — esperimento PARCHEGGIATO, da riprendere (Franco, 2026-11-02: «non ce lo
  dimentichiamo»).** Idea: agganciare il disegno vero a una forma di riferimento (un ovale) per far girare la testa
  meglio dell'intercalazione 2D. Prova del 2026-08-03 in `reference/exp_3dproxy/` (`RISULTATI.md`: lo scarto del 2D
  cresce con l'ampiezza del giro, e il confronto era favorevole al 2D). Lo strumento che serve, «Dump Vector Level»
  (tratti di un livello vettoriale in JSON, coordinate esatte di Toonz), resta nel codice (`levelcommand.cpp`,
  `MI_ZtoryDumpVectorLevel`) ma e' stato tolto dal menu il 2/11: si rimette in `menubar.cpp` quando si riprende.

### 🟡 FATTO 2026-10-14 (`a882cbf0d`), DA COLLAUDARE — «Mark as Mouth Column…»: il legame bocche ↔ personaggio senza passare dai nomi

**Stato (14/10 sera):** fatto come descritto sotto, provato su copia (sh440 + SOFIA del progetto di prova:
9 set conservati, solo la «sub» giusta riconosciuta; soglia «piu' della meta' dei disegni in comune nei
DUE sensi», altrimenti SOFIA_1/sub_5/sub_4 passavano per bocche). Da collaudare: Franco etichetta la «sub»
in `SOFIA.tnz` vero e riapre sh440. **Resta:** i set creati NELLO shot si salvano ancora per nome di
sotto-scena (quattro «sub» = set condivisi); il lip sync che propone da solo la colonna etichettata.
Nota: un `ninja` scrive dentro `Ztoryc.app` — compilare solo con l'app chiusa.

**Perche'.** Oggi uno shot ritrova i set di bocche di un personaggio per NOMI: quello della
sotto-scena («sub», «SOFIA_1») e quello del file della scena personaggio. I nomi si ripetono e
cambiano (Tahoma aggiunge «_1», un annidamento tolto li cancella, «sub» e' il default), e ogni
volta e' servita una toppa: BRONTOLO 25/09, sh100 11/10 (`sub_3`), sh370 12/10 (ricerca per
contenuto), **sh440 14/10** (`5f370cd52`: quattro «sub», la ricerca prendeva quella di
PRINCENERENTOLA, colonna a sinistra, senza set — SOFIA spariva; ora si cerca per xsheet della
sotto-scena, ma il resto della catena resta per nome).

**Proposta di Franco (14/10).** Tasto destro sull'intestazione della colonna delle bocche, nella
scena del personaggio: **«Mark as Mouth Column…»** con la scelta del personaggio. Rende esplicito
cio' che oggi si indovina, e serve anche a TROVARE la colonna (il lip sync puo' proporla da solo).

**Vincolo: la colonna delle bocche puo' esporre una SOTTO-SCENA**, non i disegni (Franco: una O
duplicata e rimpicciolita fa da U; la cella e' quella della sotto-scena). Quindi niente legame
al singolo file di disegno: si lega alla COLONNA, e la colonna si riconosce dall'**impronta** =
l'insieme dei file di disegno che usa, scendendo nelle sotto-scene (le trasformazioni stanno
nelle pegbar, i file restano quelli; l'import rinomina livelli e sotto-scene, non i file).

**Dove si scrive l'etichetta — verificato sul codice il 14/10:**
- ❌ campo nuovo nella colonna del `.tnz`: Tahoma/OpenToonz si fermano su un tag sconosciuto
  (`txshlevelcolumn.cpp:166`, «unknown tag») — la scena non si aprirebbe piu' fuori da Ztoryc, e
  noi esportiamo verso quei progetti;
- ❌ cell mark: 12 caselle a indice, il NOME lo decide la scena (`sceneproperties.cpp`,
  `m_cellMarks`): importando, l'indice arriva e il nome «MOUTH» no; e ruba un colore;
- ❌ note dello xsheet: ancorate a un numero di colonna, non seguono lo spostamento
  (`xsheetdragtool.cpp:2271`, solo trascinamento a mano);
- ✅ **nel `.zmouth` accanto alla scena**: per ogni colonna etichettata, personaggio + id stabile +
  impronta (file dei disegni, fotogrammi) + nome della colonna e della sotto-scena come ripiego.

**Ricerca nello shot, a strati:** (1) impronta della colonna confrontata con le colonne etichettate
delle librerie (vince chi coincide di piu', pari = nessuno, come `libraryByContent`); (2) i nomi
come oggi, solo come ultima risorsa. Lo stesso legame risolve anche i set creati NELLO shot, oggi
salvati per nome di sotto-scena: con quattro «sub» un set fatto per SOFIA comparirebbe anche per
il principe.

**Da concordare con Puppetoonz** (il formato `.zmouth` lo scrive lui, `~/.claude/CLAUDE.md`,
incrocio 1): campi nuovi opzionali, i `.zmouth` di oggi restano leggibili. Formato da fissare
prima del congelamento di fine novembre.


### 🟡 CORRETTO 2026-10-03 (`b2fe7dde5`), DA RIPRODURRE E COLLAUDARE — Scale V a 6000% con «Mass» nei campi del controller (P1)

Review del 2026-10-03: l'undo dei campi era preso DOPO la scrittura (⌘Z rimetteva meta' dei valori nuovi,
assi scollati) e l'asse vincolato veniva chiavato fuori dal setter. Ora una modifica scritta nei campi e' un
solo undo a fotografia delle curve presa prima (`FieldEditUndo`, hook `TTool::onPropertyAboutToChange`).
Collaudo: Mass, scrivere H, controllare V = 1/H, ⌘Z una volta → tutto com'era, anche sugli altri frame.
Testo originale:

Franco, CS2606: scrivendo nei campi Scale H/V del Plastic tool con vincolo **Mass**, Scale V e' saltato
oltre il 6000%, non proporzionato a H; rimesso 100/100 si e' sistemato su quel frame, ma un altro frame
restava deformato finche' 3-4 ⌘Z non l'hanno riportato. **Quasi certamente nato oggi**: il calcolo del
secondo asse `w = 1/v` in `PlasticTool::onPropertyChanged` (ramo scaleXRelay/scaleYRelay), la chiave
globale aggiunta ai campi (`globalKeyAfterFieldEdit_animate`, che chiava tutta la deformazione) e il nuovo
`ParamUndo` dell'asse vincolato. Finche' non e' risolto: **non usare Mass/A-R nei campi**, usare la
maniglia. Prima di correggere: riprodurlo e salvare la scena, leggere i valori SCALEX/SCALEY nel file.

### 🟡 FATTO 2026-10-03, DA COLLAUDARE

Collaudati da Franco il 3-4/10 (e archiviati): slide delle celle, campi dell'Animate tool e maniglia del
controller con la Global Key, scheletro a scatto, pin che tiene sopra il controller, sgancio esatto del pin,
onion skin del pupazzo. Restano:
- **Shot esportati con dissolvenze** (`0656a2ae3`, 4/10): audio lordo dal fotogramma 1, lip sync allineato.
- **Due chiavi uguali ferme** (`d3b4067da`, 4/10): incolla una copia di una chiave, fra le due nessun movimento.
- **Scheletro che non anticipa** (`81f8686b5`, 4/10): rig a due scheletri, chiave globale dopo l'ultima, il
  cambio di scheletro resta dov'era.
- Dalla review del 4/10, annotati e non corretti: deriva dei pin solo su TransX/Y (pin secondari multi-colonna
  esclusi), onion skin che ricalcola il controller per ogni fantasma, copione del solo shot contro audio lordo.

- Pin a scatto anche incollando chiavi (`SkVD::makePinCurvesStep`, anche all'apertura della scena).
- Paste Pose, maniglia del controller, campi del Plastic tool e dell'Animate tool rispettano la portata
  della Global Key (Stage/Plastic/All); in Plastic l'Animate tool chiava solo il canale mosso + la posa.
- Avviso invece della perdita della posa quando si incollano/trascinano chiavi su una colonna senza scheletro.
- Nomi dei vertici nuovi = numero di aggancio; etichetta senza il doppio numero.
- Due diamanti nuovi (posa completa + transform parziale, transform completo + posa parziale).
- Copy/Paste Pose, Insert Clip con aggancio e spegnimento dei pin, snapshot di recovery tenuti 7 giorni.
- `sh190_finale.tnz` (Messina): finale 58-119 trapiantato da `sh190_rec2133.tnz` — Franco lo controlla.

### 🆕 2026-09-25 — Edit mesh: taglio per percorso e cancellazione di un pezzo (richiesta di Franco)

- **Taglio**: clic sul vertice di partenza e su quello d'arrivo, con ANTEPRIMA
  del percorso di segmenti, poi Cut Mesh. Oggi la multi-selezione c'e' (⌘+clic,
  e dal 25/09 anche ⇧+clic; Cut Mesh su una catena) ma e' un clic per segmento.
  Franco (25/09): il Cut Mesh con la multi-selezione gli va bene cosi'; il taglio
  da vertice a vertice resta un'idea, non urgente.
- **Cancellare un insieme di vertici** = togliere un PEZZO di mesh lasciando il
  buco: serve per le sporcature del disegno finite nella mesh (Franco).
  Nell'edit mesh oggi non esiste nessuna cancellazione.
- Crash in `closestVertex` dopo un Cut Mesh su DOTTO (25/09): NON riprodotto
  sotto lldb; messa una protezione per le mesh vuote (`5cbf0265c`), non una
  correzione dimostrata. Se ricapita: il log nuovo.

> ⚠️ Il blocco «ORDINE DI PRIORITA'» qui sotto e' del 2026-08-16: l'ORDINE
> e' superato dalla ROADMAP; restano validi i progetti (libreria di pose,
> template di scheletro e retargeting).

### Aperti al 2026-08-02 (travasati dalla lista di sessione)

> ⭐ **QUESTA E' L'UNICA LISTA DI STATO.** Unificata il 2026-08-03: le stesse voci
> ZtoRig vivevano anche dentro Priority Order e le due copie avevano gia' cominciato a
> divergere (una diceva aperto cio' che l'altra dava per chiuso). Li' sono rimaste solo
> **le prove e le misure**, che e' a cosa serve quella sezione; qui c'e' cosa e' aperto.
> Chi chiude una voce la chiude **qui**.
>
> Diagnosi raccolte nelle sessioni del 27/7 e del 2/8. Scritte qui perche' la
> lista di lavoro vive nella sessione e sparisce con la chat.

**ZtoRig / IK**

- ⬜ **Il personaggio «parte» manipolando le anche — solo su animazioni VECCHIE.**
  Su chiavi fresche non succede (Franco, 2/8). Sposta il sospetto dal solver al
  DATO GIA' IN SCENA: bersagli dei pin catturati con regole diverse, o chiavi
  scritte quando il write-back aveva un'altra semantica. **Primo test**: stessa
  scena vecchia su 0.11.0 contro branch — se il sintomo c'e' su entrambe, la
  ri-cattura dei pin (`fbafaeee5`) e' innocente. Misurato in precedenza su scene
  nuove: non e' la bisezione (`accepted` medio 0.995) ne' i limiti d'angolo;
  l'amplificazione sta fra bersaglio e posa risolta, firma di piu' bacini di
  convergenza dentro `solveMultiAnchor`.
- ⬜ **Pin legati allo scheletro.** I parametri PIN sono condivisi per nome fra
  gli scheletri della colonna. Serve un campo esplicito in `SkVD` (come
  `m_skelIds` per le pose), con «pin vecchi = ovunque». Tentativo di dedurre lo
  scheletro dal frame di attivazione: ritirato, sbagliato.
- ⬜ **Il personaggio scivola registrando pose con i PIN.** Da indagare, zona
  dell'autorita' del planting. Diagnostica: `ZTORYC_PIN_DIAG`.
- ⬜ **Residuo multi-pin ~1.5%.** La bisezione del drag giudica con
  `solveMultiAnchor`, ma l'ultima parola ce l'ha il solve di personaggio in
  `TStageObject`. Esporre anche quello come query, come `plantPins()` /
  `pinResidualForPose()` per la singola colonna.
- ✅ **Chiudere un loop di camminata — RISOLTO il 2026-08-14, senza scrivere
  codice.** Franco: «ha funzionato con **Part**». La prova che era annotata come
  «da fare prima» ha chiuso la voce da sola: la modalita' `Part` richiama **solo
  i parametri registrati**, quindi copiando una posa non si porta dietro il
  PIAZZAMENTO e il personaggio non torna indietro.
  **Quindi il comando nuovo NON serve.** Il difetto di fondo resta vero e va
  conosciuto — `SkVD::POSE_PARAMS` (`plasticskeletondeformation.cpp:111`)
  mescola FORMA (ANGLE, DISTANCE, SO) e PIAZZAMENTO (ROOTX/Y, TRANS, ROT, SCALE,
  PIVOT, SHEAR), e con i pin il piazzamento non andrebbe copiato affatto perche'
  il pin porta la posizione e gli angoli la forma — ma in pratica `Part` lo
  aggira. Se un giorno servisse copiare pose **senza** passare da Part, il
  rimedio e' un comando che copi solo ANGLE/DISTANCE/SO fra due frame.
  ⚠️ **Da mettere nel manuale**: «per chiudere un ciclo, richiama la posa in
  modalita' Part» e' conoscenza d'uso, non di codice, e senza scriverla si
  riperde. Dal 23/11 (`31fe45854`) anche: sull'ultima posa «Switch support pin
  here» sullo stesso piede del primo fotogramma, salvare la clip CON la posa di
  chiusura (1-25) e inserirla subito dopo (26) con «Repeats move on»: avanza dei
  passi misurati fra le due piantate di quel piede.
- ⬜ **Template di scheletri riusabili + registrazione di animazioni.**
  ✅ **CONFERMATO da Franco il 2026-08-03** — era ricostruito a memoria, ora e' una voce
  vera. Restano aperte le domande di progetto: cosa contiene il template (topologia?
  limiti d'angolo? rigidity? SO?); le correttive **NON sono trasferibili** (sono delta
  per indice di vertice della MAGLIA, che cambia da disegno a disegno); riapplicazione
  **per nome** (unica chiave stabile fra scheletri diversi) o per indice; dove vivono i
  template (accanto alla scena? nella libreria di progetto?). Le azioni di posa ZtoRig
  sono il precedente piu' vicino e vanno guardate per prime.
- 💡 **Colore della linea come chiave di corrispondenza** (idea di Franco,
  2026-08-03, da valutare). Se l'animatore disegna la linea del naso con uno
  STILE dedicato, quella linea si riconosce in tutte le viste senza pickerare
  niente e senza indovinare dalla geometria. Il suo esempio e' preciso: la linea
  del naso a volte cade a sinistra e a volte a destra, e nessun criterio
  posizionale la segue.

  **Perche' e' forte**: lo stile e' **gia' nel formato file** — ogni `TStroke`
  porta il suo `getStyle()` e il PLI lo salva, a differenza di `getId()` che e'
  un contatore a runtime (`++maxStrokeId`) e si riassegna al caricamento. Quindi
  non chiede niente al formato, che era il vincolo peggiore. Ed e' un gesto che
  gli animatori gia' fanno: le palette di lavorazione esistono.

  **Limiti da guardare in faccia**: uno stile identifica una CLASSE, non
  un'istanza — con due occhi dello stesso colore non si distingue destro da
  sinistro (o due stili, o una regola sul lato). Ed e' opt-in: vale solo se
  qualcuno ha colorato apposta. Come **ripiego** invece che come obbligo e'
  perfetto: dove il colore c'e' lo si usa, dove non c'e' si ricade sull'indice
  e sul picker.

- ⬜ **Correttive di giuntura, milestone 3 (UI).** La milestone 2 (authoring, il
  pennello) e' entrata su master il 2026-08-03.
  **2026-08-14**: su branch `feature/ztorig-correttive-ui` (`785b0860d`) c'e' il
  pannello ZtoRig a schede + la scheda Correttive come **traccia in gradi** (una
  corsia per giunto, una chiave per correttiva, clic per andare a quella piega,
  trascinamento per spostarla, tasto destro per cancellare). **Da collaudare.**
  L'idea della traccia e' di Franco, ed e' come funzionano gli Smart Bones di
  Moho. Il dato non e' cambiato per ottenerla: le correttive nascono gia'
  incatenate, quindi erano gia' chiavi su una traccia scritte come tabella.
  Resta fuori: creare una correttiva NUOVA dal modo di rigging, e la
  separazione di Sculpt/Order fuori da Animate (deciso con Franco: modellare e
  riggare non e' animare).

- ⏸️ **Disco rigido di articolazione — PARCHEGGIATO il 2026-08-14.**
  Branch `feature/ztorig-joint-disc` (`50eb4cd95`), preferenza spenta.
  Il gomito pizzica perche' un giunto e' **UN** punto di comando e l'ARAP deve
  far coesistere li' due rotazioni. Il disco (corona di punti sintetici, raggio
  = meta' larghezza dell'arto, rotazione sulla bisettrice) toglie il
  pizzicamento, si vede nel tool e si tara.
  ⚠️ **Ma non puo' dare il bersaglio**: piegando, all'interno i due segmenti si
  SOVRAPPONGONO, e una maglia unica non puo' sovrapporsi a se stessa — puo' solo
  accartocciarsi o aprire un buco. Provato a Joint Blend 0 e 100: cambia solo
  quale difetto prevale.
  **La strada giusta e' il TAGLIO automatico**, che era la prima idea di Franco:
  dove il disco incontra l'arto la maglia si sdoppia in due meta' con calotta
  circolare, i vertici della calotta restano condivisi (quindi non si separano
  mai) e le due meta' si sovrappongono. Tocca la topologia: sessione a se'.
  Dettagli e i sei errori da non ripetere: memoria `project_ztorig_joint_disc`.

**Altro**

- ✅ (2026-10-02, `c8055fd1d`: un solo render di output alla volta; la causa del doppio avvio non e' stata vista, ma ora il secondo non parte) **Save and Render fa partire DUE render** — candidato upstream. ESCLUSI: la
  tavoletta (succede anche col mouse) e l'handler (`onSaveAndRender` fa un solo
  `doRender`). **Biforcazione da risolvere**: il comando parte due volte, oppure
  una esecuzione produce due render? Un contatore all'ingresso di
  `RenderCommand::onSaveAndRender` e uno in `doRender` lo dicono in un clic.
  A parte: i bottoni di `outputsettingspopup.cpp` usano `pressed()` invece di
  `clicked()` — sbagliato comunque, non e' la causa qui.
- ⬜ **CRASH 0.11.0 chiudendo la finestra di cattura — NON riproducibile.**
  Log `Crash-20260727-222814.log`. Backtrace (simbolicazione approssimata, i
  frame 1 e 2 sono identici): `onSelectionChanged` → `storeDeformation` →
  `onColumnSwitched` → `onXsheetChanged` → `saveSceneIfNeeded` → `closeEvent`.
  GIA' ESCLUSI leggendo, tutti guardati: `storeDeformation`, `onSelectionChanged`,
  `rootVd_animate`, `skeletonId()`. **Discrepanza da tirare**: il backtrace dice
  `MainWindow::closeEvent` ma Franco aveva chiuso solo la finestra di cattura.
- ✅ **FATTO (blocco «Special thanks» in `aboutpopup.cpp`, aggiornato a ogni rilascio)** — ~~**Ringraziamento sponsor DENTRO l'app**~~ — generico, senza nomi (deciso da
  Franco 2/8; vuole prima vedere come lo fa Tahoma2D). Se un giorno si passa ai
  nomi, il consenso esplicito va chiesto: essere sponsor pubblico su GitHub non
  e' consenso a comparire nell'About.
- ✅ **Shake camera**: fatto come comando «Camera Shake...» (`a67575f92`, 28/11), non come script — vedi archivio.

---

### 🔝 ORDINE DI PRIORITA' — rifatto da Franco il 2026-08-16

> *«La mia priorità è chiudere il discorso character, mi serve poter usare il
> nuovo lipsync, e vediamo se si riesce a creare un template di scheletro per
> riutilizzare le animazioni. Il resto a questo punto è secondario mi pare.»*

**A. CHIUDERE IL PERSONAGGIO** — e' questo il lavoro, il resto viene dopo.
   1. **MouthSet**, perche' e' cio' che rende il lipsync USABILE: la catena
      fonemi→colonne e' finita e collaudata, ma senza l'associazione
      bocche↔fonemi salvata sul personaggio resta un elenco di sigle. Progetto
      pronto nella sezione «IL PERSONAGGIO COME OGGETTO»: sidecar `.ztoryc` con
      `role="character"`, riferimento per NOME DI LIVELLO + fotogramma.
   2. ✅ **Libreria di pose + ritorno in libreria** — FATTO il 2026-09-27
      (`e306a47bb`, archivio): pose, correttive, clip, bocche.
   3. **Template di scheletro con proporzioni standard, e compensazione**
      (idea di Franco, 2026-08-16): *«creare un template di scheletro con delle
      proporzioni standard; quando viene riadattato sul personaggio, facendo la
      differenza dall'originale si dovrebbe riuscire a compensare le modifiche
      in modo che le animazioni funzionino comunque»*. E' il **retargeting**, ed
      e' la strada giusta.

      💡 **E' economico, e si vede dalla struttura dei dati.** I delta di una
      posa sono salvati per NOME DI VERTICE (`plasticskeletondeformation.h:289`)
      e in **coordinate polari rispetto al padre** (`:139`), non in posizioni
      assolute. Quindi si spezzano in tre nature con destini opposti:
      - **ANGLE** — un angolo. 30° sono 30° su qualunque personaggio:
        **si trasferisce invariato**, nessuna compensazione.
      - **DISTANCE** — una lunghezza. E' **l'UNICO** che rompe cambiando
        proporzioni, ed e' esattamente il limite dichiarato alla riga 330.
      - **SO, PIN, PINTX/PINTY** — passano invariati.

      La compensazione non e' quindi un motore di retargeting, e' **una
      moltiplicazione su un parametro solo**:
      ```
      distanza_bersaglio = distanza_template × (riposo_bersaglio ÷ riposo_template)
      ```

      **Tre verifiche prima di progettare in grande**, in ordine di rischio:
      1. i **nomi dei vertici** devono coincidere — il template e' prima di
         tutto un ELENCO DI NOMI;
      2. le **lunghezze a riposo** devono essere leggibili da entrambi gli
         scheletri: cercando `restLength` non ho trovato un accessore pronto, va
         verificato nel codice vero (potrebbe esserci con altro nome, o si
         ricava dalle posizioni a riposo);
      3. il rapporto va preso **PER OSSO, non globale**: un personaggio con
         gambe lunghe e braccia corte con un fattore unico verrebbe peggio che
         non compensando affatto.

      ⚠️ **Limite onesto**: questo non salva una posa in cui la mano TOCCA il
      fianco. Cambiando proporzioni il contatto si perde comunque, perche' il
      vincolo era geometrico e non angolare. La scala completa sarebbe: angoli
      gratis → distanze in proporzione → **contatti tenuti dai PIN** (che
      esistono gia': `PIN/PINTX/PINTY`, «l'ancoraggio resta piantato anche sugli
      intermedi»). I pin pero' sono la parte collaudata e messa in pausa: e' il
      terzo pezzo naturale, non un lavoro da aprire adesso.

**B. SECONDARIO da qui in poi** (era il Priority Order precedente):
   - **Deformatori** (punto 3 sotto). Stimato il 2026-08-16 in **2-3 sessioni**
     per il primo (Liquify, che serve a misurare l'impalcatura) e 1-2 per
     ciascuno degli altri tre. ⚠️ Scoperta del 2026-08-16: il Plastic e' gia'
     `bind(TTool::AllImages)`, quindi un deformatore ANIMABILE su tutti i tipi
     di livello **esiste gia'** — il buco e' il ritocco DIRETTO, senza mesh ne'
     rig. Nessuna sovrapposizione, l'inquadramento di Claudio era giusto.
   - ~~Assistenti al disegno da OpenToonz~~ — ✅ su master il 2026-10-20 (`6465b829e`).
   - 2.5D Cartoon Models (ricerca), auto-shadow (per ultimo, sua indicazione).

---

**Cosa e' invece VIVO dal 2026-08-14 (ordine dato da Franco)**:
1. ~~**Kitsu — legare il Production Tracker al singolo EPISODIO**~~ ✅ **FATTO
   il 2026-08-14** (`3775c1144`). Legame = coppia (progetto, episodio) per ID;
   filtro su shot e asset; team NON filtrato di proposito. Due bug chiusi per
   strada: 156 task su 591 scartati in silenzio, e i nomi del team invisibili
   *perche'* Franco e' admin (Zou non serializza `full_name` per gli admin).
   ⚠️ **Resta da verificare**: il conteggio shot per episodio e' stato provato
   con **un solo shot**. Gli asset entrati per errore invece sono **chiusi**:
   rimossi a mano da Franco, e il filtro impedisce che ne arrivino altri —
   **non proporre un ripulitore automatico.**
2. ✅ **LIPSYNC — L'ALLINEATORE FORZATO E' FATTO (2026-08-16).**
   **Vosk** ha sostituito Whisper nel ruolo di cronometro. Whisper resta per le
   lingue senza modello e per il rilevamento automatico. Misurato sull'audio
   vero di sh020 con riscontro sulle **fricative dello spettro** (la /s/ di
   «que*s*to», la /f/ di «fa»: eventi fisici, non l'opinione di un altro
   modello):

   | | scarto medio | peggiore |
   |---|---|---|
   | **Vosk small it (48 MB)** | **10 ms — 0,2 fotogrammi** | 30 ms |
   | Whisper base-q5_1 | 30 ms — 0,8 | 110 ms |
   | Whisper + DTW | 191 ms — 4,8 | 400 ms |

   Su 14 battute: Whisper 86 parole a durata ZERO su 263 e un'allucinazione
   (108 parole, coda a 22 s oltre la fine); Vosk zero degenerazioni su 158.

   ⚠️ **Correzione a quanto scritto il 2026-08-15**: `-dtw` non «non ha avuto
   effetto» per la quantizzazione — **non era mai stato eseguito**, perche' il
   flash attention e' attivo di default e lo disabilita stampando una riga nel
   log. Acceso davvero (`-nfa`), PEGGIORA.

   **La catena completa, com'e' adesso**:
   `Vosk` dice QUANDO cade la parola (10 ms) → `espeak-ng --ipa` dice DI COSA e'
   fatta (processo separato, GPL, mai linkato) → l'**ONDA** dice dove cade il
   suono dentro la parola.

   Fatto, in ordine di quanto e' costato scoprirlo:
   - **Il centro delle vocali si aggancia ai massimi di energia** (idea di
     Franco). Non pesare i fonemi con l'energia — provato e MISURATO inutile,
     perche' campionava l'onda nella posizione indovinata, ed e' la posizione a
     essere sbagliata. Vocali sul picco: da 4/13 a **10/13**.
   - **L'accento di espeak e' durata, non punteggiatura.** `fˈatʃile`: la ˈ
     sulla /a/. Lo scartavo coi separatori. Ora moltiplica il peso (×2,5
     primario, ×1,5 secondario).
   - **L'avanzo va un fotogramma alla volta a chi e' piu' sotto il proprio
     peso**, non per arrotondamento: con 6 fonemi e 3 fotogrammi d'avanzo
     l'arrotondamento ne dava al massimo uno a testa e la vocale accentata
     restava al minimo come le altre.
   - **Durata minima 2 fotogrammi imposta sulla COLONNA**, non parola per
     parola, con prelievo **a cascata** (il vicino immediato spesso e' gia' al
     minimo mentre c'e' spazio cinque celle piu' in la').
   - **Mai fondere due bocche uguali e visibili**: togliere la /e/ fra la P di
     «per» e la M di «me» sembra innocuo e fa leggere UNA tenuta dove devono
     esserci due colpi.
   - **Anticipo** 2 fotogrammi regolabile (Preferenze > Import/Export > Lip
     Sync) **+1 sulle labiali**, solo sull'attacco.
   - **Rest esplicito** nelle pause ≥ 2 fotogrammi; buchi piu' corti assorbiti
     dalla cella precedente (una cella vuota TIENE il disegno prima, non chiude
     la bocca).
   - **Due colonne** per personaggio: prima le parole, poi le bocche.

   🧪 **Il banco di prova sta in `reference/forced-align/`** e la verita' di
   riscontro sono le **fricative dello spettro**, non un altro modello:
   `check_align.py`, `sibilance.py`, `robustness.py`, `visemes.py`.

   **Resta da fare**: spostare la generazione delle colonne all'EXPORT, e
   imballare espeak-ng (oggi viene da Homebrew, come whisper-cli — se manca, le
   colonne tornano a contenere le parole intere invece di fallire).

   💡 **POSSIBILE SVILUPPO FUTURO — codici dei fonemi personalizzabili**
   (Franco, 2026-08-16: *«i fonemi potremmo anche farli customizzabili, molto
   spesso le produzioni hanno delle tavole con dei codici»* — poi: *«per adesso
   lasciamo cosi', segniamocela come possibile implementazione futura»*).
   Quando si riapre: i codici sono della **PRODUZIONE**, quindi vanno nel
   progetto come gli alias dei personaggi, non nelle preferenze
   dell'applicazione. Resta da chiarire se basta rinominare le dieci caselle o
   se le tavole vere hanno un numero diverso di bocche — Franco si era offerto
   di mostrarne una.

   Recap originale del 2026-08-14 piu' sotto.
   ✅ **WHISPER E' DECISO**, non e' piu' un'opzione da valutare. Franco: *«whisper
   lo voglio assolutamente visto che sara' utile anche per l'inglese, credo fara'
   la differenza in ogni situazione»*. Ha ragione anche sull'inglese: PocketSphinx
   e' tecnologia dei primi anni 2000, Whisper e' migliore in assoluto, non solo
   sulle lingue che l'altro non copre.

   Vincoli gia' accertati, da non riscoprire:
   - **Usare `whisper.cpp`** (C/C++, licenza **MIT**, nessuna dipendenza Python,
     Metal su Apple Silicon). La versione originale in Python non e'
     distribuibile dentro il bundle.
   - ⚠️ **espeak-ng e' GPL-3.0.** Serve per testo→fonemi, ma NON va linkato:
     va invocato come **processo separato**, esattamente come gia' si fa con
     Rhubarb e ffmpeg. Linkarlo contaminerebbe la BSD di Ztoryc — stessa
     trappola gia' incontrata con Krita e AnimeEffects.
   - I **timestamp per parola** non sono nativi in Whisper: si ricavano
     allineando i pesi di attenzione, ed e' la parte meno solida della catena.
   - Whisper **inventa testo** su silenzio e rumore. In un tool di lipsync, dove
     le pause contano, va gestito esplicitamente.
   - ✅ **DECISO (Franco, 2026-08-14): il modello NON va nel bundle.** *«Se
     pesano tanto dobbiamo prevedere che sia una scelta dell'utente scaricarlo o
     meno e in che versione»*. Quindi serve una UI di gestione modelli: scegli
     quale, scarichi, vedi quanto pesa, lo puoi togliere. Ztoryc deve funzionare
     senza nessun modello scaricato (lipsync col solo Rhubarb, come oggi).
   - ⭐ **Osservazione che puo' ridurre di molto il modello necessario**: se il
     testo lo diamo noi (`PanelData::dialog`), il lavoro non e' piu'
     *riconoscimento* ma **allineamento forzato** — sappiamo gia' cosa e' detto,
     serve solo sapere quando. E' un compito molto piu' facile, su cui un modello
     piccolo se la cava. Il modello grande serve solo quando il copione NON c'e'.
     Da misurare prima di imporre a tutti un download da qualche GB.
   - **WhisperX — l'idea si prende, il codice no.** Franco l'ha segnalato il
     2026-08-14 («esiste una versione whisper X che supporta i fonemi»). Non e'
     un modello diverso: e' una *pipeline* attorno a Whisper (gruppo di Oxford)
     con VAD prima (taglia il silenzio -> meno allucinazioni + piu' veloce),
     **allineamento forzato con un modello CTC** per lingua, e diarizzazione
     opzionale.
     ⚠️ Due precisazioni che cambiano le conclusioni:
     - il modello di allineamento serve a **datare**, non a produrre fonemi da
       mappare sui viseme: l'uscita sono parole/caratteri con tempi precisi. Il
       pezzo testo->fonemi resta comunque da fare.
     - **e' Python e tira dentro PyTorch**: svariati GB, impraticabile in un
       bundle .app firmato. NON e' la versione leggera — quella e' whisper.cpp,
       che e' un'altra cosa.
     **Cosa prendere**: l'idea che i timestamp nativi di Whisper sono la parte
     fragile e un allineatore forzato li batte. In C++: o l'opzione **DTW per
     token gia' presente in whisper.cpp**, o un allineatore CTC invocato come
     processo separato (schema Rhubarb/ffmpeg).
     ❓ **Da verificare prima di adottarlo**: licenza di WhisperX e dei modelli
     di allineamento (quelli di diarizzazione stanno dietro condizioni d'uso su
     HuggingFace). In questo progetto la licenza e' stata la sorpresa finale
     troppe volte — Krita, AnimeEffects, espeak-ng.
   - 👥 **I PERSONAGGI — chi parla, e con quale bocca** (Franco, 2026-08-14).
     Il problema vero non e' il lipsync di una battuta: e' la catena
     **chi parla -> quale audio -> quale testo -> quale livello animare**.

     **Due anelli su tre ci sono gia', senza indovinare niente:**
     - *Chi parla*: una **colonna audio per personaggio**. E' come lavora il
       montaggio del suono, e Ztoryc le colonne sonore le scorre gia'. Se
       l'audio arriva separato, chi parla e' un DATO, non una deduzione.
     - *Chi esiste*: i personaggi sono **gia' asset di tipo Character** (63 nel
       progetto di Franco) e da oggi si sincronizzano da Kitsu. La lista non va
       inventata.

     **L'anello mancante**: `PanelData` ha `dialog`, `action`, `notes` ma **non
     ha un campo personaggio**. Il testo c'e' ed e' anonimo. Aggiungere un
     riferimento all'asset Character e' la modifica che chiude la catena.

     **La diarizzazione e' un ripiego**, non il progetto: serve solo con traccia
     unica mixata e nessuna annotazione, e comunque restituisce SPEAKER_00 /
     SPEAKER_01 — qualcuno deve poi dire chi sono.

   - 👄 **MOUTH SET — assegnare i disegni ai fonemi UNA VOLTA SOLA** (idea di
     Franco, 2026-08-14, ed e' il pezzo di maggior valore pratico).
     *«I fonemi vanno associati a due set diversi di bocche (bocca in su o in
     giu') per ogni posizione. Potremmo fare in modo che tutto questo venga
     registrato e associato al personaggio, cosi' e' un'operazione veloce invece
     di stare ogni volta a riassegnare i disegni ai fonemi: lo si fa una volta e
     basta e poi si sceglie quale set usare (frontale o profilo, felice o
     triste).»*

     Struttura dati che ne segue:
     - un **MouthSet** = mappa viseme (A-H, Preston Blair — gia' quelli che
       usiamo, `--datUsePrestonBlair`) -> disegno specifico (livello + frame);
     - il MouthSet ha i suoi attributi: **vista** (frontale / profilo / 3-4),
       **espressione** (felice / triste), **variante** (bocca in su / in giu');
     - un **personaggio possiede PIU' MouthSet**, e al momento del lipsync si
       sceglie solo quale usare: tutto il resto e' gia' noto.

     **Dove va salvato**: sul PERSONAGGIO, non sullo shot — cosi' viaggia fra
     shot, episodi e produzioni. Il che lo rende **lo stesso problema della
     «libreria di rig riusabili»** (punto 4 delle priorita'): un personaggio
     porta con se' il suo rig, i suoi mouth set, i suoi asset. E' una
     *definizione di personaggio* che esiste una volta sola. Progettarli
     separati sarebbe farlo due volte.

     ⚠️ **Vincolo per il futuro**: oggi il lipsync scambia disegni in un
     livello. Con ZtoRig un personaggio riggato ha la bocca DENTRO il rig,
     quindi prima o poi dovra' scrivere **pose** e non scambi di disegno. Non
     inchiodare il bersaglio al «livello di bocche»: il MouthSet deve poter
     puntare a un disegno OPPURE a una posa.

   - ✅ **FATTO il 2026-08-15 — CHI PARLA, ricavato dal testo.** Era il perno di
     tutta la catena: `PanelData::dialog` era una stringa ANONIMA.

     **Strada scelta da Franco: la convenzione, non un campo strutturato.**
     *«Va bene la B perche' tanto facciamo copia e incolla dallo script, e in
     alcuni formati come l'FDX e il Fountain il character e' riconoscibilissimo
     nel testo.»* Decisiva: la strada strutturata avrebbe toccato **18 punti**
     fra Board, animatic e due serializzatori, e avrebbe fatto compilare due
     campi dove se ne incolla uno solo — perdendo l'unica cosa che rende il
     lipsync automatico, cioe' che il testo c'e' gia'.

     `ZtoryModel::parseDialogue()` riconosce le due forme vere:
     `MARIO: battuta` e la forma sceneggiatura (nome da solo in maiuscolo,
     battuta sotto). Toglie le estensioni `(V.O.)` `(O.S.)`, scarta le
     didascalie fra parentesi, ricompone le battute su piu' righe.

     **Il nome si colora DENTRO il campo** (idea di Franco: *«non potrebbe
     bastare evidenziare in verde il nome?»* — si', ed e' meglio: il riscontro
     va dove sta la causa). Verde = personaggio del progetto, arancione = no.
     Resta una riga di avviso SOLO per i non riconosciuti, che in un campo lungo
     e scrollato resterebbero fuori vista. Nel Board **e** nello Shot Board.

     **ALIAS**: si seleziona un nome e lo si forza su un personaggio (tasto
     destro). Serve davvero — negli script i nomi non coincidono mai del tutto
     con quelli del tracker («PRINCIPESSA» nel copione, «PRINCENERENTOLA» fra
     gli asset) e le alternative erano correggere il copione o rinominare
     l'asset. L'alias e' di PROGETTO, non di pannello.

     ⚠️ **La regola sta in UN posto solo** (`ZtoryModel::speakerAt()`), usata sia
     dal parser sia dall'evidenziatore. Due copie divergono al primo caso
     limite, e in questa feature e' gia' successo.

     🧪 **13 casi di test** sul codice VERO (estratto testualmente, non
     riscritto): `scratchpad/test_parser.cpp`. Ne hanno presi due, e valgono
     piu' del codice:
     1. la prima versione rifiutava un nome sconosciuto, e cosi' «GIOVANNI»
        finiva inghiottito nella battuta — la funzione che deve SEGNALARE i
        personaggi mancanti non poteva vederne nemmeno uno;
     2. correggendo, avevo escluso le didascalie dal «seguito da»: ma
        `MARIO / (sottovoce) / Non ci credo` e' normalissimo e la parentesi
        CONFERMA l'intestazione. Facevo sparire Mario. A negarla e' la riga
        VUOTA, non la parentesi.

     📌 Nel progetto di Franco **51 personaggi su 63 hanno nomi veri e gia' in
     maiuscolo** (BRONTOLO, FATINA, LUPO, SOFIA…), quindi la convenzione morde
     da subito. I 12 chiamati «1».."12" non si riconoscono nella forma
     sceneggiatura — il parser pretende almeno una lettera, o una riga di numeri
     diventerebbe un personaggio — ma funzionano con i due punti.

   - 🎯 **DECISO 2026-08-15: serve un ALLINEATORE FORZATO. I tempi di
     whisper.cpp NON bastano — misurato.** Franco: *«dobbiamo arrivare a un
     sistema preciso, deve funzionare subito senza doverci rimettere le mani,
     altrimenti non ha senso»*. Quindi NON si fa la pezza di ridistribuzione:
     si fa la cosa giusta.

     **La misura che chiude la questione** (audio vero di Franco, 3,24 s, una
     battuta di SOFIA). I tempi per parola di `-ml 1 -sow` non sono un
     allineamento: sono una segmentazione approssimata dei token, ed **erano
     ERRATICI fra un modello e l'altro**:

     | parola | base-q5_1 (57 MB) | base intero (141 MB) |
     |---|---|---|
     | facile? | 680–1430 | 1190–2000 |
     | fa | 2350–2500 | **3240–3240** (durata zero) |
     | me! | 2720–2920 | 3240–**4660** (oltre la fine dell'audio!) |

     ⚠️ **Il modello INTERO da' tempi PEGGIORI del quantizzato**: parole a
     durata zero e coda oltre l'audio. Quindi il problema **non si risolve con
     un modello piu' grande**, e non e' un difetto del nostro codice.
     `-dtw base` provato: nessun effetto (il modello quantizzato non ha le teste
     di allineamento).
     Verificato anche che l'inviluppo complessivo e' giusto: il parlato finisce
     a 2886 ms (silencedetect) e Whisper dice 2920. E' la distribuzione DENTRO
     a sbagliare.

     **La strada**: un modello **CTC di allineamento forzato** che riascolta
     l'audio SAPENDO gia' le parole e dice dove cadono — il secondo stadio di
     WhisperX, e la ragione per cui WhisperX esiste. Precisione a decine di
     millisecondi invece che centinaia. A 25 fps, 200 ms sono 5 fotogrammi:
     nello scrub si vedono.
     Da valutare: wav2vec2 CTC per lingua (quelli usati da WhisperX), oppure un
     allineatore separato invocato come processo (schema Rhubarb/ffmpeg).
     ⚠️ Licenza e peso dei modelli di allineamento **da verificare**, come si e'
     fatto per whisper.cpp.

   - 🔇 **IL SILENZIO E' UN DATO — una traccia audio sola basta**
     (ragionato con Franco il 2026-08-15). Sua domanda: *«come fa a capire che a
     un certo punto quel personaggio deve restare muto e parla un altro? Con
     Rhubarb colleghi il livello delle bocche alla colonna dell'audio.»*

     **Non serve dividere l'audio per personaggio.** Separarlo servirebbe a
     DEDURRE chi parla — ma non lo dobbiamo dedurre, **c'e' scritto** nel testo
     del pannello. Dall'allineamento esce (personaggio, parola, inizio, fine),
     quindi per ogni personaggio si sanno DUE cose: dove parla → viseme, e
     **tutto il resto** → Rest. Il silenzio si ricava per complemento.

     ⚠️ **Il Rest va SCRITTO, non lasciato vuoto.** Una cella vuota tiene
     l'ultimo disegno: il personaggio resterebbe con la bocca aperta a meta'
     parola per tutta la battuta dell'altro. La colonna consegnata all'animatore
     e' una **linea temporale completa**: fonemi dove parla, Rest dove tace.

     **E' MEGLIO della separazione audio, non un aggiramento.** Il legame
     Rhubarb livello-bocche ↔ colonna audio presuppone che quell'audio sia di
     quel personaggio: dandogli un mix, Rhubarb fa muovere la bocca su TUTTE le
     battute, anche quelle degli altri — il difetto che Franco aveva gia'
     individuato chiedendo una colonna per personaggio. Con l'attribuzione dal
     testo sappiamo anche chi NON sta parlando, informazione che nemmeno una
     pista pulita per personaggio da' (li' il silenzio non distingue fra pausa e
     battuta altrui).

     **Cosa creare in automatico e cosa no:**
     - ✅ le **colonne di TESTO** (`TXshSoundTextColumn`), una per personaggio
       che parla in quello shot: dati derivati, si rigenerano, e finiscono
       nell'exposure sheet stampato.
     - ❌ **NON** le tracce audio. L'audio vive nel main xsheet ed e' di tutta la
       scena, i personaggi compaiono shot per shot: uno che parla in un pannello
       solo si porterebbe una traccia per l'intero progetto. E una traccia vuota
       «da riempire correttamente» e' un compito assegnato all'utente senza
       dargli niente in cambio.
     - 🔧 il legame **traccia → personaggio** resta come **RIFINITURA**: quando
       l'audio arriva gia' separato (doppiaggio, una pista per attore) e'
       guadagno netto — Whisper sente una voce sola. Ma e' un di piu' quando
       c'e', non un requisito da soddisfare.

     **Due limiti da tenere presenti:**
     - il testo dev'essere **ragionevolmente completo**: qui Whisper fa
       allineamento forzato, e una BATTUTA INTERA mancante puo' far slittare
       tutto il seguito (un refuso invece non fa danno);
     - il **parlato sovrapposto** e' l'unico caso in cui la traccia separata
       vince davvero — da trattare come eccezione, non come regola che detta
       l'architettura.

   - Primo passo comunque indipendente da Whisper: collegare `PanelData::dialog`
     all'argomento `-d` di Rhubarb. Il copione ce l'abbiamo gia' scritto, e
     nessun riconoscitore batte il testo vero.

---

### 🧍 IL PERSONAGGIO COME OGGETTO — com'e' fatto DAVVERO (rilevato 2026-08-16)

> Franco ha fermato la progettazione del MouthSet: *«prima definiamo il
> PERSONAGGIO»*, perche' e' lo stesso problema della libreria di rig riusabili e
> farlo due volte non ha senso. Poi ha spiegato com'e' fatto oggi e ha indicato
> gli esempi veri. Questa sezione e' OSSERVATA sul suo progetto
> `2604_grottazzolina`, non immaginata.

**Com'e' fatto un personaggio oggi (parole sue):** una **scena** che contiene il
personaggio riggato; la mesh applicata a una **sotto-scena** con le varie parti;
le **bocche di solito sono un livello a parte dentro la sotto-scena della
testa** (che a volte sta insieme al corpo). Quando serve, si **importa come
sotto-scena**.

**Verificato nel progetto reale** (`scenes/LIB_*.tnz`, sette personaggi):
- un personaggio = `scenes/LIB_NOME.tnz` + un PSD in `extras/LIB_NOME/`;
- il PSD e' caricato **a gruppi**: ogni gruppo diventa un livello chiamato
  `CH_nome#@N#group`. ⚠️ **I nomi sono NUMERATI, non descrittivi**: non esiste
  convenzione che permetta di indovinare quale livello sia la bocca. Va indicato
  a mano una volta, e ricordato. E' esattamente il sidecar che dice Franco.
- accanto al PSD stanno i `.mesh` del rig (`sub.0007.mesh`…).

⚠️ **IL PSD E' UN CASO, NON LA REGOLA** (correzione di Franco, 2026-08-16):
*«il sidecar e' legato al livello della scena, non al psd, potrebbe essere anche
un personaggio disegnato direttamente in ztoryc, vettoriale, smart raster o
raster che sia»*. Quindi il MouthSet punta a **un LIVELLO della scena
personaggio** — qualunque tipo, qualunque provenienza — e non va legato ne' al
formato ne' al file d'origine. Il PSD a gruppi e' solo il modo in cui e' fatta
questa produzione.

🎯 **IL FATTO CHE DECIDE L'ARCHITETTURA**: importare il personaggio in uno shot
**COPIA** i suoi file dentro `extras/<shot>/LIB_NOME/` (23 MB di PSD per ogni
shot). Quindi:

```
percorso   +extras/LIB_GIORNALISTA/…   →  +extras/scsh010/LIB_GIORNALISTA/…   CAMBIA
nome       CH_giornalista#@7#group     →  CH_giornalista#@7#group             RESTA
```

**Quindi il MouthSet NON va agganciato al percorso del file, ma al NOME DEL
LIVELLO** (piu' il numero di fotogramma). Il nome sopravvive alla copia, il
percorso no. Un sidecar messo accanto al PSD si romperebbe al primo import — o
costringerebbe a inseguire le copie.

🏠 **DOVE METTERLO: il sidecar `.ztoryc` ESISTE GIA'** accanto alle scene
personaggio (`LIB_GIORNALISTA.ztoryc` c'e' davvero, scritto perche' la scena e'
stata aperta in Ztoryc) e ha gia' un attributo **`role`**. Oggi i ruoli sono due,
`"storyboard"` e `"shot"` (`ztorymodel.cpp:151, 1445`). Un terzo ruolo
**`"character"`** e' il posto naturale per mouth set, pose registrate e
correttive: viaggia col file della scena, e' gia' letto e scritto, e non serve
inventare un formato nuovo.

**Struttura che ne segue** (da implementare, non ancora fatto):
- il MouthSet vive nel sidecar della scena personaggio (`role="character"`),
  con un riferimento incrociato all'**Asset** di progetto via `uuid`;
- una voce = `viseme -> (nome livello, fotogramma)`, dieci voci. **Il nome del
  livello, non il percorso**: e' l'unica cosa che sopravvive alla copia
  nell'import, e non dipende dal tipo di livello;
- un personaggio ne possiede **piu' d'uno**, con attributi vista / espressione /
  variante, e al lip sync si sceglie solo quale;
- ⚠️ deve poter puntare a un disegno **OPPURE a una posa**: con ZtoRig la bocca
  sta dentro il rig, e prima o poi si scrivono pose, non scambi di disegno.
- il personaggio deve conservare anche **pose registrate e correttive** (Franco,
  2026-08-16): il MouthSet e' UNA delle cose che gli appartengono, non un
  oggetto a se'.

**Il pezzo di interfaccia c'e' gia'**: `LipSyncPopup` ha le dieci caselle con
anteprima e frecce per scorrere i disegni del livello. Manca **salvare
quell'assegnazione sul personaggio e ripescarla** — non l'assegnazione in se'.

---

### ♻️ IL RITORNO IN LIBRERIA — ✅ FATTO 2026-09-27 (`e306a47bb`), nell'archivio

Libreria di pose e correttive (`.zrig`), v2 del personaggio, clip di animazione (`.zclip`),
libreria delle bocche: progetto e realizzazione in ANIMATIC_TASKS_ARCHIVE_2026-09.md.
Resta aperta la voce qui sotto, in «Kitsu / produzione»: domande accodate a ogni salvataggio.

---

### 🟢 NON RIPRODOTTO (2026-10-04) — il controller funziona nel viewer e non nel render

Franco, 2026-10-04: «mi pare funzioni bene anche nel render» (CS2606, dopo il lavoro col controller del
3/10). Non si chiude: resta da osservare; se ricapita, confrontare le due matrici come scritto sotto.

Franco, 2026-08-05: «forse e' il nostro controller (quella specie di animate tool
legato allo skeleton) che se lo uso per riposizionare un elemento funziona nel
viewer ma non nel render». **Primo sospetto da verificare** quando si riprende il
render plastico.
Appiglio misurato: `getSquashControllerAffine` in un caso valeva
`[1, 0, 462.308, 0, 1, -2.17253]`, cioe' una **traslazione di 462 unita'**, non
l'identita'. Il codice lo descrive come «un affine SOPRA il risultato deformato»,
e viene composto in **due punti diversi** nelle due strade: `stagevisitor.cpp`
(viewer) fa `... * worldMeshToMeshAff * ctrl * meshToWorldMeshAff`,
`plasticdeformerfx.cpp` (render) fa `... * meshToWorldMeshAff * worldMeshToMeshAff
* squashCtrl * meshToWorldMeshAff`. **Verifica diretta**: stampare le due matrici
finali sullo stesso frame e confrontarle.

### ✅ CHIUSO 2026-10-02 (`c8055fd1d`, un render di output alla volta) — doppio render occasionale

Franco: «succede ogni tanto». Parte due volte lo stesso lavoro. Da capire se
succede lanciando dal Task panel o dal menu — e se due processi scrivono lo
stesso file di output, e' un difetto a se'. Non e' la causa degli artefatti di
oggi (troppo ripetibili per una corsa fra processi).

### 🟠 APERTO — uno zombie si smonta in alcuni frame

Dopo aver reimportato la scena e' rimasto **un solo** caso: un personaggio i cui
pezzi appaiono staccati in un momento. Ipotesi di Franco: il **pin**, che li' sta
su piu' livelli. Ora e' isolato a un caso solo, quindi trattabile.

### 🔴 BUG — sussulto fra due chiavi sui vertici plastici (2026-08-04)

Segnalato da Franco, **ricorrente** («ogni tanto succede»). Fra due chiavi il
valore fa un'escursione che non dovrebbe esserci: visto su
`MaggiolataZombie/sh330` → sotto-scena **lib_armando** → sotto-scena **col1**,
sulle curve dei **vertici dello skeleton plastico** (colonna `Angle`), frames
9-21. A schermo: due chiavi a 0 e in mezzo l'angolo sale a **132** e torna.

**CAUSA (confermata dal rimedio)**: tangenti **non clampate** sulle chiavi dei
vertici. Chiave trovata nel `.tnz`:
```
S  frame 27   valore 55.017   maniglia.x 2.667   maniglia.y +21.69      (VD > Angle)
```
`maniglia.x = 2.667` e' un terzo di 8 frame, cioe' la maniglia standard: la
lunghezza e' giusta, e' la **pendenza** a essere fuori scala — oltre 8 unita'
per frame su un tratto che non deve muoversi.

✅ **Franco conferma che applicando Auto Bezier il problema sparisce**, il che
CONFERMA la diagnosi: il clamp di `KeyframeSetter::setAutoBezier`
(Fritsch-Carlson, tangente limitata a 3x la pendenza del segmento piu' piatto,
piatta sugli estremi locali) e' esattamente cio' che manca.

**Dove si scrive quella chiave** — catena tracciata:
`plastictool_animate.cpp` → `::setKeyframe(vd->m_params[SkVD::ANGLE], ...)` →
`plastictool.cpp:196 setKeyframe(TDoubleParamP&, double)` → `createKeyframe()`.
⚠️ Ma `createKeyframe` NON puo' produrre quella pendenza: con Auto Bezier acceso
clampa, spento assegna maniglie **orizzontali** (`segmentWidth/3, 0`). **Quindi
qualcosa RUOTA le maniglie dopo la creazione.** Due candidati, nessuno
verificato: le **maniglie linkate** (forzano i due lati di una chiave a restare
allineati e possono importare la pendenza del segmento vicino) oppure una
riscrittura successiva dello stamping delle pose.

**DA QUI SI RIPARTE**: trovare chi ruota le maniglie, e applicare li' il clamp
gia' esistente. Rimedio nel frattempo: Auto Bezier sul segmento (o Linear).

⚠️ **QUATTRO misure sbagliate prima di arrivarci, non rifarle**: (1) maniglie vs
lunghezza del segmento; (2) salti di valore; (3) maniglie vs dislivello **con
una soglia assoluta** che scartava i valori piccoli dei vertici plastici;
(4) segmenti **piatti** con tangenti non nulle — e il caso vero non e' piatto
(la chiave vale 55, non 0), quindi cadeva fuori da ogni filtro. Il parser dei
`.tnz` copriva tutto (7349 tag su 7349): non era un problema di copertura ma di
**criterio**. Vedi [[feedback_instrument_before_optimizing]].


---

## 🧩 Puppetoonz (lato Ztoryc)

> Il TODO di Puppetoonz vive nel SUO repo (`puppetoonz/TODO.md`). Qui solo
> cio' che riguarda Ztoryc: il porting come pannello.

**1. Scansioni di personaggio → livelli. ORA E' UN'APP CON UN REPO SUO:
`matitanimata/puppetoonz` (privato).** Si chiama **Puppetoonz**, sta in
`/Volumes/ZioSam/tahoma2d-workspace/puppetoonz/`, si avvia con
`Puppetoonz.command` e ha il suo `TODO.md`. Le voci sotto restano valide come
storia e come indicazioni per il porting in C++, ma il lavoro quotidiano si fa
li'. Il vecchio laboratorio (`reference/ch-layers/`) non e' stato toccato.

La pipeline FUNZIONA gia' in Python: `/Volumes/ZioSam/tahoma2d-workspace/reference/ch-layers/`.
Toglie la carta, separa gli elementi in componenti connesse, raggruppa le
sequenze e scrive un PSD con i gruppi che Ztoryc importa come fotogrammi.
Provata sulla tavola `princenerentolo.tiff`: 19 livelli, 3 gruppi, fotogrammi
registrati fra loro.

Deciso con Franco che **non sara' un'app separata ma una funzione di Ztoryc**:
OpenCV 4.1 e' gia' dipendenza obbligatoria (`sources/CMakeLists.txt:371`) e tutto
cio' che serve e' OpenCV di base, quindi il porting in C++ non aggiunge
dipendenze — mentre un'app a se' vorrebbe un secondo giro di build, firma e
distribuzione su tre sistemi.

**Ordine dei tempi, deciso: NON portare in C++ adesso.** Prima il Python fa da
laboratorio su altre tavole vere, poi il template, e solo dopo il pannello.
Portarlo prima congelerebbe una ricetta ancora in movimento.

**2026-08-22 — il porting si spezza in due, approvato da Franco.** Domanda sua:
«e' pensabile inserirlo dentro Ztoryc e fare tutto li', saltando il passaggio in
Photoshop?». Risposta emersa guardando il codice: **Photoshop non e' nel giro**
— il PSD lo scrive un writer nostro in `puppetoonz_core.py`, quindi togliendolo
si toglie un file intermedio, non un'applicazione. Il passaggio che costa
davvero e' un altro, e si toglie **subito e senza C++**:

- ✅ **PRIMO PASSO — FATTO il 2026-08-27: Puppetoonz scrive il `.zmouth`.**
  Esportando nascono `CH_nome#51#group.zmouth` accanto al PSD, con i viseme
  gia' assegnati: la tavola sa che `01 AI` e' `AI`. Le venti caselle si
  dividono in due `<mouthSet>` sulla regola del **ripetersi** di un viseme, non
  su un conteggio fisso. Le palpebre non ne prendono uno.
  **La domanda aperta aveva una risposta migliore del previsto:** il numero in
  `#7#group` non lo assegna il caricatore, e' la posizione del record nel file —
  scriviamo `lsct` ma non `lyid`, e senza `lyid` il lettore ripiega su `i + 1`.
  Quindi lo decidiamo noi, e arriva da `mappa_out` di `scrivi_psd` invece che da
  un secondo conteggio che divergerebbe al primo fotogramma saltato.
  Trovato con una **sonda compilata contro le librerie vere di Ztoryc**, che ha
  anche scoperto che i fotogrammi di un gruppo arrivavano **all'incontrario**
  (`01 AI` era il fotogramma 14) — raddrizzato.
  La tavola ora ha **dieci viseme per espressione** (aggiunti `WQ` e `REST`,
  raddoppiati `O` e `U`): venti caselle, 12,9 x 16,9 mm l'una.
  ⚠️ **Da guardare prima di stampare:** sono piu' alte che larghe, mentre una
  bocca e' il contrario. Due righe da dieci le porterebbero a 27,5 mm.

- **SECONDO PASSO (C++, quando l'interfaccia smette di muoversi): il pannello.**
  Il guadagno vero non e' saltare il PSD, e' poter correggere un pezzo con gli
  **strumenti di disegno di Ztoryc** invece dei tre pulsanti di Puppetoonz.
  Il porting non e' un salto nel buio: `ztorypapersheet.cpp` sono gia' 710 righe
  di OpenCV in C++ dentro Ztoryc, e fanno **gia' il riconoscimento dei crocini**
  che a Puppetoonz manca (voce aperta nel suo TODO).

  Il rischio se si porta prima e' preciso: due interfacce di correzione, e gli
  esperimenti si continuano a fare in quella che si modifica in dieci minuti,
  non in quella che chiede una compilazione. Cioe' si paga il porting e non si
  smette di usare il Python. Vale ancora di piu' oggi: la modifica delle caselle
  e' di ieri, e restano aperte due voci che toccano l'ossatura dei dati (piu'
  scansioni sullo stesso personaggio rompe l'assunto «un elemento = un'etichetta»;
  i crocini cambiano come si assegnano le caselle).

✅ **Il `.zmouth` VIAGGIA con il personaggio esportato — NON era aperto**
(verificato il 2026-08-29). La voce precedente diceva il contrario ed era
sbagliata **gia' quando e' stata scritta**.

Le prove:
- l'export dello storyboard chiama `TXshSimpleLevel::copyFiles()` in due punti
  (`storyboardpanel.cpp:6630` e `:7159`), nati il **2026-07-06** (`48cb39150`);
- `copyFiles()` copia il `.zmouth` dal **2026-08-16** (`e0ac9527b`), per
  qualsiasi tipo di livello, non solo tlv;
- `storyboardpanel.cpp` non ha commit dal 26 agosto, quindi il 27 era gia' cosi'.
- Le altre due `TSystem::copyFile` (righe 6632 e 7162) sono ripieghi che
  scattano solo se `copyFiles` e' fallita, e la 7207 e' il sidecar `.ztoryc`.

> ⚠️ **Perche' era stato dato per aperto: `grep zmouth storyboardpanel.cpp`
> non trova niente.** Ed e' vero — ma non deve trovare niente, perche' il
> pannello **delega** a `copyFiles()`. Cercare una stringa in un file non vede
> una delega, e una verifica cosi' produce un falso positivo che poi vive nella
> lista per giorni. Se il sospetto e' «questo percorso non porta il file X»,
> si guarda **quale funzione di copia chiama**, non se il nome di X compare.
>
> Costo reale: il 2026-08-29 questa voce e' stata riaperta e richiusa due volte
> nella stessa sessione prima di arrivare alla prova. Se ricompare il dubbio,
> la risposta e' qui — non ricontrollare.

Il resto della catena era gia' a posto: `getFiles()` e `copyFiles()` lo
conoscevano, e il 2026-08-27 sono stati sistemati anche `renameFiles()` e
`removeFiles()` — rinominare un livello di bocche perdeva la mappa in silenzio.
I posti da tenere allineati sono **quattro**, non due come diceva il commento.

⚠️ **Il prodotto non e' l'algoritmo** (sono ~200 righe) ma l'interfaccia di
correzione: il riconoscimento sbagliera' sempre qualcosa, e oggi gli scarti li
ha tolti Claude a mano compilando una tabella. Serve poter riassegnare un nome,
unire due pezzi o buttare una sbavatura in dieci secondi.

Template consegnato a Franco il 2026-08-18: `tavola_personaggio_A4.pdf`, tutto
in ciano chiaro (si filtra dal canale rosso), crocini di registro agli angoli e
un puntino di registro in ogni cella di sequenza. I "due livelli" su carta sono
due colori: grafite = disegno, matita BLU = crocino di destinazione (dove va la
bocca sul viso), che riempie in automatico il `DESTINAZIONE` dello script.


---

## 🗂️ Kitsu / produzione

### 🆕 2026-12-23 — ShotReviewer: le note su Kitsu passano da Ztoryc (deciso da Franco, dopo la 0.23)

ShotReviewer (repo privato `matitanimata/ShotReviewer`, locale `tahoma2d-workspace/OpenReviewer`) resta chiuso alla rete.
- [ ] In Ztoryc «Import review…»: legge il `.review` o l'mp4 con le note, mostra l'elenco, manda a Kitsu disegni e **un solo
  commento per shot** (ogni commento fa partire le automazioni), con il nome dell'autore e i fotogrammi.
- [ ] Lo stato dello shot NON cambia; casella **«Set to Retake»** da spuntare (Franco, 23/12).
- [ ] La clip si riconosce dal `fingerprint` ricordato all'upload; se non coincide, si sceglie lo shot a mano.
- [ ] Revisione dell'animatic intero: ogni nota va allo shot giusto secondo le durate.
- [ ] Reimport senza doppioni: id stabile per ogni segno (Zou salta gli id gia' presenti).
- Kitsu: tratto `PSStroke`, testo `i-text`; disegni solo da manager, supervisor, clienti. `frame` = nostro + 1, `time` = frame *
  durata **arrotondata a 4 decimali** (1/24 -> 0,0417), come fa Kitsu: col valore esatto i tempi si scostano lungo la clip.
- ✅ Prova del 23/12 su ZTORYC-AI sh010, vista in Kitsu: fotogrammi e posizioni giusti, secondo invio senza doppioni. Convertitore
  da portare in C++: `reference/test_projects/_script/review2kitsu.py`. Nella finestra piccola Kitsu mostra i tratti piu' spessi.

### 🆕 2026-12-28 — ShotReviewer: app per iPad e vendita (Franco ci pensa)

- Provato da Franco sull'iPad Pro via browser: funziona, il tratto con la Pencil non e' ancora fluidissimo. Ramo locale
  `tablet` fino a `611239a` (nomi sotto i pulsanti, guida, scelta unica «Save/Share»): **non pushato**, da giudicare.
- [ ] App per iPad: la pagina dentro un'app (prima nel simulatore, poi sul suo iPad con l'account Apple gratuito).
- [ ] Ricostruire le app Mac e Windows e provare i loro menu dopo i pulsanti nuovi.
- Proposta di Claude, NON decisa: iPad a pagamento (circa 20 euro), Mac e Windows gratis (mrv2 e xSTUDIO sono gratuiti e
  piu' completi); prima chiedere a 5-10 persone. L'iscrizione Apple (99 dollari l'anno) vale per tutte le app e
  permetterebbe di notarizzare Ztoryc: per la 1.0 Franco aveva deciso di no, da riparlarne solo se si iscrive.

### Restano dalla 0.23 (i punti chiusi il 21 e 22/12 sono nell'archivio)

- [ ] Non provati: messaggio di D: senza pannello Animatic; ora di Kitsu con l'orologio del Mac sfasato;
  i nuovi testi dei riquadri di upload e i due avvisi di «upload gia' in corso», mai visti a schermo; il tempo massimo
  di attesa con un Kitsu che smette di rispondere.
- [ ] Dalla review del 22/12 restano due casi rari: export per shot col render «multimedia» (aspetta fino al timeout,
  `rendercommand.cpp:1024`); due cambi di stato in coda sullo stesso task quando il secondo invio fallisce.
- Debito (piccolo): costante per `1 << 24`, helper unico per le durate dei panel, `recountShotOnAllBoards`; grosso:
  `ztoryanimatic.cpp` oltre 10.000 righe -> modulo `ztorypanelops.cpp`; `ztorytestmode.cpp` dietro un'opzione CMake.

### 🆕 2026-10-06 — Cut + Paste di uno shot e i dati del production.ztrack (P2, review 0.16.2 D1)

Dalla 0.16.2 Cut + Paste riporta lo shot intero nel `.ztoryc` (testi, uuid, tecnica, task, numero in
Keep). **Non** riporta i dati che stanno solo nel `ProjectShot` del production.ztrack: `kitsuShotId`,
`breakdown`, `hasBreakdownBase`, `breakdownBaseShotId`, `breakdownBase`. Il salvataggio fatto dal Cut
(`onDeleteShot` → `saveZtoryc` → `publishShotsToProjectDb`, ztorymodel.cpp ~1969) toglie la voce dal
tracker; il Paste la ricrea con sola tecnica e task. Non è una regressione (la 0.16.1 perdeva tutto).
- **Da collaudare** su una scena di prova collegata al tracker, con un breakdown compilato: Cut + Paste,
  poi guardare il production.ztrack.
- Strade: tenere in sospeso il `ProjectShot` finché la voce è nella clip, oppure copiarlo nel
  `ZtoryClipEntry` insieme allo `ShotData`. Con la copia unica dei dati (`docs/SHOT_DOCUMENT_PLAN.md`)
  il problema si sposta nel passo 5 (operazioni uniche).
- **2026-10-07, sul ramo `feature/shot-document`: probabilmente risolto dal passo 3b.** Il Cut non salva più
  (il `.ztoryc` si scrive solo col ⌘S), quindi non toglie la voce dal tracker mentre lo shot è nella clip; al ⌘S
  dopo il Paste lo shot ha lo stesso uuid e la pubblicazione ritrova il suo `ProjectShot`. Resta vero se si
  salva FRA Cut e Paste. Da verificare con la prova sopra, sul ramo.

### 🎯 DECISO 2026-09-27 — piu' props nello stesso PSD: il file entra intero, come un set

Franco: niente nome di livello/gruppo per prop («evitiamo di dover essere troppo pignoli»). I props
si collegano tutti allo stesso PSD; all'export, in ogni shot il file entra UNA volta (i doppioni
sono gia' scartati in `ztoryImportShotAssets`) e INTERO, anche coi livelli dei props che quello shot
non ha nel breakdown. Valgono le opzioni PSD del primo asset di quel file nel breakdown.
Segnale del collegamento nella scheda Assets (27/09): pallino verde = ha il suo file (a mano o per
cartella+nome, il tooltip dice quale), blu = trovato con un nome QUASI uguale (scritto in altro modo —
maiuscole, spazi, trattini, accenti — o una lettera di differenza all'interno; mai un pezzo in piu'
come _v03, mai una cifra, mai il nome o il file di un altro asset): usato anche all'export, e col
clic destro «Rename the file…» o «Link … as it is»; rosso = nessun file. Idea di Franco. NON si
mostrano nel dialogo di controllo prima dell'export (Franco, 27/09: non serve).
**Convenzione dei nomi dei file degli asset (27/09 notte):** nella scheda Project due campi nuovi,
«Episode number» ({EPNUM}; vuoto = letto dal nome dell'episodio, CS26 + CS2606_MESSINA → 06) e «Asset
file names» (default `{CODE}{EPNUM}_{TYPE}_{NAME}_V{VER}`; {TYPE} PS/BG/CH/FX, {NAME} minuscolo con
«-»). Serve a RICONOSCERE (CS2606_PS_bacchetta_V1.psd → BACCHETTA MAGICA, in blu; il nome esatto
secondo convenzione → verde; versione piu' alta, psd prima di png; backup `~` e .af ignorati) e a
RINOMINARE (clic destro, secondo la convenzione della produzione). I file con piu' props (PS03-06)
restano al collegamento a mano. Provato su un banco con i file veri della cartella props di CS2606.
**Nessun file, di proposito (27/09 notte, Franco):** clic destro sull'asset → «No file — drawn inside
another asset» (i libri gia' dipinti nello sfondo della libreria). Pallino grigio; niente ricerca ne'
deduzione; all'export non e' fra i mancanti. Non per i personaggi. Un collegamento a mano resta e
ricompare togliendo il segno; collegare un file toglie il segno.
Voce di lavoro dalla review: il blocco <assets> dei .ztoryc vecchi (storyboardpanel ~3663) ricostruisce
gli asset senza filePath/rigPsd/noFile — verificare che production.ztrack li rimetta dopo.

### 🔜 DA FARE A INIZIO PROSSIMA SESSIONE (28/09, limite settimanale al 97%)
- **Patch release** con la correzione della perdita di memoria (`77a99bf38`: 32 GB in una sessione,
  difetto anche nelle versioni pubblicate) + Board piu' svelto, merge, task per uuid. Decisione di
  Franco: si fa quando il limite si ripristina (venerdi').
- CHANGELOG: mancano `d36bf4868` (testina che scorre col trascinamento) e `77a99bf38` (perdita).
- ✅ Review automatiche fatte il 2026-10-02 (reviews/2026-10-02_*.md).
- **Dalla review del 2026-10-02, ancora aperti**: togliere la diagnostica ZTORYC_PLASTIC_DIAG da
  tcolumnfx/plasticdeformerfx (stock, ~140 righe; la causa e' trovata); PR #4: render GL fino a 4096²
  e scrittura PLI a ogni copia sul thread dell'interfaccia, e clone() che copia l'immagine a ogni paste
  (valutare con Rodney); ztrackmerge ignora i nodi di testo (oggi solo attributi: commento/assert);
  Kitsu: removeAssetAt non deve lasciare riferimenti in needs/castSynced; preferenze/env con piu'
  istanze: vince l'ultima che chiude; autosave/backup con due finestre da provare.
- **Cascina (CS2605) non sincronizza con Kitsu**: NON e' una copia (uuid e sorgenti diversi, episodi Kitsu
  diversi e giusti; l'episodio CS2605_CASCINA su Kitsu ha 0 shot). Probabile DIFETTO: abbinamento degli shot
  per NOME su tutto il progetto Kitsu invece che nell'episodio (sh430 di Cascina → sh430/SQ01/CS2606_MESSINA,
  creato il 24/09). Prima correggere l'abbinamento, poi pulire. Dati:
  69 shot su 71 hanno i kitsuShotId degli shot di MESSINA, 11 asset lo stesso kitsuAssetId. Il Sync
  li salta (bene: altrimenti scriverebbe su Messina). Da fare: backup, togliere kitsuShotId /
  kitsuAssetId / basi del Sync dal ztrack di Cascina, episodio giusto nella scheda Project, Sync.
  Poi: impedire che una copia di progetto si porti dietro i collegamenti (o avvisare).

### 🆕 2026-09-28 — Board: operazioni sugli shot piu' svelte, il resto (P2)

Clona+incolla da ~6" a 2-3" (misurato con `sample`, collaudato da Franco): tracker ricostruito una
volta sola, widget del Board costruiti una volta, anteprime riprese dai pannelli che non cambiano.
Restano, sempre da `sample`:
- ✅ **Aggiornare solo lo shot toccato** — FATTO il 28/09 (`8f32bd3fc`, `reconcileShotsWithScene`):
  incolla ~0,5 s. Con lui i task seguono lo shot per uuid (prima un cancella/merge li faceva scivolare).
- **Cio' che cresce ancora con la lunghezza dello storyboard**: un secondo Board mai aperto (room
  Shot?) fa la ricostruzione completa a ogni operazione (~0,4 s su 69 shot, lineare); rimandarla a
  quando si mostra richiede che l'Animatic non legga quel Board per gli snapshot dell'undo
  (`findBoardPanel`). Poi `renumberAll` → `updateColumnName` su tutti gli shot, il salvataggio del
  `.ztoryc` intero e la timeline dell'Animatic: lineari ma leggeri. Da rimisurare su uno storyboard
  di 200+ shot.
- **Ogni anteprima nuova crea un contesto OpenGL** (`ToonzScene::renderFrame` → `TOfflineGL` →
  `initializeOpenGLFunctions`, ~80% del render): riusare il contesto. Codice stock → candidato upstream.
- Merge di uno shot che e' una COPIA condivisa (stessa sotto-scena in piu' colonne): il merge cambia
  tutte le copie, e l'undo ora rimette la copia intatta solo nella colonna di destinazione.

### 🆕 2026-09-27b — aperti dopo casting/anteprime, shot autonomo e librerie

- **Le domande delle librerie si accodano** (review 27/09d, punto 8): ogni salvataggio crea un
  timer (`ztorymouthlibrary.cpp` ~411, idem ztoriglibrary); tre salvataggi con una pubblicazione
  rifiutata = tre dialoghi di fila, e la scena si legge quando scatta il timer. Serve un flag
  «offerta gia' in coda» per tipo.
- **Da collaudare**: Insert Clip con «Keyframes follow exposure» attiva, chiavi+disegni e solo
  chiavi, ⌘Z/⌘Y (corretto dopo la review, la corrente e' saltata prima della prova).
- **Build Windows** da verificare (DVAPI aggiunto a PoseAction/MeshCorrective).
- Costo da misurare: a ogni salvataggio/apertura con un personaggio si carica la sua .tnz e si fa
  l'MD5 dei .mesh (`effectiveLibrary`).
- Note di rilascio: una versione vecchia che risalva production.ztrack perde `castSynced` e
  `previewSig` (il Sync rifa' le basi e ricarica le anteprime una volta).
- **Da cancellare a mano (Franco)**: i vecchi .wav nella radice di extras e le copie vecchie in
  extras/CS26_06ME_STB_NCP_V1.

### Automazione degli status e Sync con Kitsu — cio' che resta (il fatto e' nell'archivio)

Fatto e collaudato il 26-27/09 (commit `1f51dd295`): regole in ZtoryTaskFlow, push sicuro, Sync a
tre vie col pulsante unico, PSD da riggare, WFA con anteprima. Dettagli e decisioni:
ANIMATIC_TASKS_ARCHIVE_2026-09.md. Restano:
- **Automazioni sul lato Kitsu** (le inserisce Franco dall'interfaccia): asset rough→clean,
  clean→color, color→Modeling, Modeling→Rigging; shot Storyboard→Layout; tutte su **Done**.
- In prospettiva (Franco, 26/09): al «Connect to Kitsu» l'utente vede solo i task assegnati a lui.
- «Rigging» come ruolo scelto per tipo di asset (oggi letterale, un punto solo: `characterSceneTask`).
- **Da fare a mano (Franco)**: togliere di nuovo Rigging e Modeling dalla catena di Prop ed Environment
  nella scheda Asset Types di CS2606 (dal 27/09 notte il Sync non li rimette). Su Kitsu restano ~46
  task orfani nascosti (Rigging/Modeling su props ed environment, creati dalla vecchia
  /assets/create-tasks): innocui, Ztoryc ora li ignora; cancellarli e' una scelta di Franco.
- Il push degli asset non aggiunge al progetto Kitsu i tipi di task mancanti (gli shot si').
- Ramo legacy senza DB (`setShotTaskStatus`) fuori da TaskFlow; fusione dei nomi non applicata agli
  status nel `.ztoryc` della scena (due fonti per gli status degli shot).
- `trCheckTask`/`uploadReviewPreview` oltre le ~50 righe.
- Il push automatico serve ancora, ora che c'e' il Sync? (domanda del revisore, 27/09: da decidere).
- Da collaudare a mano: il popup WFA su Quit e cambio progetto (tutto passa da saveSceneIfNeeded).
- Note di rilascio: una versione vecchia che risalva production.ztrack perde `rigPsd` e le basi
  (`synced`); il primo ⌘Z dopo la creazione della scena personaggio toglie le colonne del PSD.

## 🔧 Infrastruttura, rilasci, crash dormienti

### BUG (da investigare) — Crash palette-switch su click/apertura shot (macOS)

**Priorità: MEDIA-ALTA | Tipo: BUG | Segnalato: 2026-05-31 (SB_APPENNINGERS)**

Famiglia di SIGSEGV quando si seleziona/apre uno shot dall'animatic: lo switch di
colonna/xsheet aggiorna la palette del livello corrente → oggetti che ascoltano la
palette crashano mid-switch (palette/livello stale). Due varianti osservate:

- `shotClicked → onColumnIndexSwitched → updateXshLevel → setPalette →
  editLevelPalette → setPalette → StyleEditor::onStyleSwitched()` → SIGSEGV
  (Crash-20260531-015855). Core Tahoma (libtoonzqt).
- `onShotDoubleClicked → openSubXsheet → onXsheetSwitched → updateXshLevel →
  setPalette → ToonzRasterBrushTool::onColorStyleChanged()` re-entrante → SIGSEGV
  (Crash-20260530-231701). **GIÀ FIXATO** in `8f8740628` (guardia re-entrancy).

Lo StyleEditor variant NON è coperto dal fix del brush. Pattern comune: il rapido
cambio colonna/xsheet dall'animatic emette un cascata di setPalette mentre il
livello/palette puntano a dati transitori. Possibile fix Ztoryc-side: deferire
(QTimer 0) il cambio colonna/palette in `shotClicked`/`onShotDoubleClicked`, o
guardia anti-reentrancy lato chiamante. Da indagare con SB_APPENNINGERS.

**Crashlog:** `Crash-20260531-015855.log` (StyleEditor), `Crash-20260530-231701.log` (brush, fixato).

---

### BUG (da investigare) — Stack overflow ricorsione layout QScrollArea (Windows)

**Priorità: MEDIA | Tipo: BUG | Segnalato: crash Windows 2026-05-28 (build 0.3.4)**

Crash `EXCEPTION_STACK_OVERFLOW` su Windows 10. Backtrace = ricorsione infinita
`QScrollArea::eventFilter → QWidget::resize → setGeometry_sys → QScrollArea::eventFilter`
ripetuta ~480+ volte. In cima allo stack: `QLabel::setWordWrap / sizeHint /
QTextEngine::itemize` → un **QLabel word-wrap dentro una QScrollArea** il cui
height-for-width oscilla (la larghezza dipende dalla scroll area che si ridimensiona
in base al sizeHint del label → loop).

**Contesto:** l'utente aveva installato 0.3.4 SOPRA un'installazione precedente
(file stale nella stessa cartella + config/layout `rooms` per-utente in AppData).
Possibile trigger: layout salvato incompatibile. **Workaround utente: clean install.**

**Da fare:** cercare nei pannelli Ztory una `QScrollArea` con dentro un `QLabel`
word-wrap senza larghezza fissata (candidati: StoryboardPanel grid, Script panel,
PanelWidget con label). Fix tipico: `label->setMinimumWidth()` o
`setWordWrap` + size policy fissa, oppure rompere il feedback con
`QScrollArea::setWidgetResizable` / gestione esplicita del resize.
Non riproducibile finora su Mac (probabilmente layout-file-specifico).

**Crashlog:** `SamDrive/Ztoryc/crash_windows/Crash-20260528-191004.log`

---
---

### ⚠️ DA NON PERDERE — la trappola del pin Vosk

**`ZTORYC_VOSK_RELEASE=0.3.42` non va alzato senza controllare gli asset.**
La 0.3.42 e' l'ULTIMA release che pubblica un binario macOS
(`vosk-osx-0.3.42.zip`). Dalla 0.3.45 in poi ci sono solo Linux, Windows e i
wheel Python. Alzando il pin **nessuna build fallirebbe**: macOS resterebbe
senza libvosk e il lip sync si ripiegherebbe su Whisper in silenzio.
Verificato interrogando l'API delle release il 2026-08-16.


