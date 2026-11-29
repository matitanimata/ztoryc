# OpenToonz → Ztoryc/Otter — candidati di porting

> Direzione **opposta** a `UPSTREAM_PR_CANDIDATES.md`: lì si va da Ztoryc verso
> Tahoma2D/OpenToonz, qui si guarda cosa OpenToonz ha e noi no.
> Metodo: `OPENTOONZ_PORT_METHODOLOGY.md` (Claudio, 2026-08-09).
>
> Stesso standard di certezza dell'altro file: ✅ confermato con misura /
> ❓ da verificare / ⚠️ incerto. **Non si scrive niente qui per intuizione.**

## Setup verificato (2026-08-13)

- Remote `opentoonz` presente nel workspace principale, fetch attivo, push `DISABLED`
- Punto di divergenza reale: `dbc8ecd89` — **29 giugno 2020**
- Da lì: **2636 commit solo su OpenToonz**, **3080 solo su Tahoma2D**
- Licenza: entrambi BSD modificata, stessa origine Toonz → **porting legalmente pulito**
  (a differenza di Krita e AnimeEffects, che sono GPL)

---

## ALTA PRIORITÀ

### ✅ Assistenti al disegno — sottosistema INTERO che non abbiamo

**Verificato con misura il 2026-08-13**, su segnalazione di Franco («mi dicono che
la parte di assistenti al disegno è più completa su OT»). La segnalazione è
esatta, e per difetto: non è più completa, è **presente contro assente**.

**Cosa abbiamo noi:** due strumenti isolati e basta —
`tnztools/perspectivetool.cpp` (griglia prospettica) e `tnztools/symmetrytool.cpp`.
Nessun framework, nessuno snap del tratto alle guide.

**Cosa ha OpenToonz:** ~**8.400 righe su 42 file**.

| pezzo | file | righe |
|---|---|---:|
| framework | `include/tools/assistant.h` + `tnztools/assistant.cpp` | 1335 |
| strumento di modifica | `tnztools/editassistantstool.cpp` | 907 |
| assistenti | line, ellipse, **perspective**, **vanishing point**, fisheye | ~2200 |
| replicatori | grid, star, mirror, affine, jitter | ~1240 |
| guideline (matematica dello snap) | guidelineline, guidelineellipse | ~590 |
| pipeline di input | `tnztools/inputmanager.cpp` + header | 947 |
| modificatori | smooth, simplify, segmentation, tangents, line, clone, jitter, assistants, test | ~1100 |

**Il costo vero, ed è qui che va guardato:** gli assistenti non si agganciano al
pennello. Si agganciano a **`TInputManager`**, una catena di modificatori che sta
**fra la tavoletta e il pennello**. In OpenToonz la pilotano tutti e tre i
pennelli — `toonzvectorbrushtool`, `toonzrasterbrushtool`, `fullcolorbrushtool` —
che sono esattamente i file dove Tahoma2D ha divergiuto di più:

| file | OpenToonz | noi |
|---|---:|---:|
| `toonzvectorbrushtool.cpp` | 2431 | 2688 |
| `toonzrasterbrushtool.cpp` | 2485 | 3699 |
| `fullcolorbrushtool.cpp` | 1236 | 1939 |

Solo sul pennello vettoriale il diff fra le due versioni è di **~2957 righe**.
Quindi **non è una copia di file**: è innestare una pipeline di input nuova
dentro tre strumenti già riscritti da un'altra parte.

**Ordine di lavoro proposto (tre tempi):**

1. **Framework + strumento di modifica + un assistente** (punto di fuga), *senza*
   snap. Si piazzano le guide e si vedono. È la parte che tocca meno il nostro
   codice, e da sola non può rompere il disegno.
2. **`inputmanager` + `modifierassistants` innestati in UN pennello solo**, il
   **vettoriale** (il meno divergente). **Qui sta tutto il rischio**: è il
   percorso più usato dell'applicazione.
3. Il resto degli assistenti (ellisse, prospettiva, fisheye) e poi i
   **replicatori**, che sono indipendenti e regalati.

**Valore:** alto per uno strumento di storyboard — le guide prospettiche sono
pane quotidiano. **Rischio:** la fase 2. Non è un lavoro da fare "di lato": o è
la priorità del momento, o si aspetta.

**Stato (2026-10-20): IN PROVA su branch `experiment/ot-assistants`**
(worktree `wt-assistants`, app di prova separata). Non su master.
- Fase 1 (`714855407`, `052c43236`): framework, Edit Assistants, tutti gli
  assistenti e i replicatori, livello assistenti (Level > New > New Assistants
  Level). Collaudato da Franco.
- Fase 2 (`41bfb275f`, `9179e64e1`): snap del tratto **senza** la catena
  `TInputManager` — modulo `tnztools/assistantstrokesnap` (guida scelta nei
  primi ~40 px dello schermo, poi bloccata). Pennello **vettoriale** collaudato
  («le linee vanno verso il punto di fuga»); **Smart Raster** installato, da
  collaudare (aspetta i punti finche' la guida non e' scelta).
- `1783d1261`: la barra opzioni si ricostruisce alla selezione della guida
  (in Tahoma nessuno ascoltava `toolOptionsBoxChanged`).
- **Funzione nuova, solo Ztoryc** (`42cf315b1`): i disegni del livello
  assistenti sono chiavi, opzione *Interpolation* per guida (Constant di
  base, Linear, Ease In/Out con le curve di Cells > Inbetween). Collaudato da
  Franco. ⚠️ Scrive la chiave `interpolation` nei `.tzm`: impegno di formato.
- Collaudati da Franco il 2026-10-20, tutti nel branch:
  - `9ec4f3081` crash Grid Density (RangeError alla prima scrittura di un
    campo; riprodotto con sonda in `reference/test_projects/assist_crash_2026-10-20`)
    + prima scelta di un'opzione nuova non piu' persa;
  - `05b25d761` Grid Density = suddivisione delle celle (cella = lato della scatola);
  - `213aac168` guide sotto il cursore disegnate dal pennello (sporcature Smart Raster);
  - `a77da88aa` menu **Guides: Off / Grid / Assistants** al posto delle due caselle;
  - `c98d22673` pennello raster a colori pieni;
  - `06a354dfe` *View > Perspective Grids* = interruttore generale di tutte le
    guide; col pennello si vede solo il sistema scelto in Guides;
  - `b77c702f8` replicatori sui tre pennelli via `replicamap` (passano per
    `SymmetryTool::getSymmetryPoints`; max 16 tratti; gli annulla Smart Raster
    che ridipingono conservano la fotografia).
- **Licenze (controllo inline, 2026-10-20): LIBERO.** 60 file aggiunti: 55
  identici di percorso a OpenToonz master (autore quasi unico Ivan Mahonin,
  BSD-3 di OpenToonz, coperto dal `LICENSE.txt` del repo), l'icona
  `assistant.svg` identica byte per byte a quella OT, 4 file nostri
  (`assistantstrokesnap`, `replicamap`). Nessuna intestazione GPL, nessuna
  dipendenza nuova. Il `license-guard` vero resta da fare a «sessione chiusa».
- Da decidere con Franco: merge su master (impegno di formato `.tzm`:
  `interpolation`, `gridDensity`).

---

## MEDIA PRIORITÀ

- **LazyBrush Naru (Fx) — candidato (Franco, 17/10/2026).** `toonz/sources/stdfx/naru_lazybrush.cpp` (~975
  righe) + `naru_graph.h` + `stuff/profiles/layouts/fxs/STD_naru_LazyBrushFx.xml` + voci in
  `stuff/config/current.txt` + `stdfx/CMakeLists.txt`. Autore Naru Nino; OpenToonz PR #6040 (30/09/2025) e
  #6946 (30/06/2026), in OpenToonz 1.8.0. Non c'e' in Tahoma2D 1.6. Metodo LazyBrush di Sýkora (come la
  Colorize Mask di Krita): «Source» (tratto) + «Reference» (scarabocchi di colore), taglio di grafo che segue
  le linee anche aperte; Auto Scribble, Auto BG Scribble, LoG, lambda. Colore calcolato in render.
  Dipendenze: OpenCV (c'e'); `naru_graph.h` da `patmjen/maxflow_algorithms` (cartella `reimpls`, **MIT**,
  non la GPL di Boykov-Kolmogorov): verificare l'intestazione con `license-guard`.
  Uso per Ztoryc: 1) il taglio di grafo **come funzione** per il motore B dell'auto-matte (scrive in un
  livello, visibile subito); 2) eventualmente l'effetto intero per colorazioni di prova in render.
  Limite: come effetto si vede solo in anteprima/render, non sostituisce autofill e auto-matte (Franco,
  17/10). Da verificare: velocita' su fotogrammi grandi; che il port sia davvero isolato.


- **❓ Livello VPaint/VGC in OpenToonz — DA SEGUIRE (Franco, 29/11/2026).** Una persona della community
  OpenToonz lo sta integrando (con il vibe coding); **nessun repo pubblico ancora**. Quando esce: chiedere a
  Franco il link e misurare. Fatti gia' verificati (29/11, API GitHub): `dalboris/vpaint` e `vgc/vgc` sono
  **Apache-2.0** (entra in un progetto BSD tenendo intestazioni, LICENSE/NOTICE e segnando le modifiche;
  passare `license-guard`); C++17/Qt5/OpenGL/CMake come noi. VGC e' alpha senza animazione, ultimo push
  31/01/2025. Il nodo vero: VPaint/VGC usano un **modello di dati diverso** (linee e superfici collegate
  nello spazio e nel tempo, il «vector graphics complex») da quello dei livelli Toonz (tratti + regioni):
  non e' una funzione da innestare ma un **tipo di livello nuovo**. Tre controlli prima del port:
  1) **formato su file** fermo (un livello nuovo entra nelle scene salvate: prenderlo solo a formato
  congelato); 2) **quali file condivisi tocca** (viewer, render, undo, salvataggio: li' Ztoryc ha gia'
  molte modifiche); 3) **prova su una scena vera**: undo, copia/incolla, salva e riapri, render a
  intervallo oltre che a fotogramma singolo.

*(vuoto — da riempire quando si farà la passata sistematica sui 2636 commit,
col filtro della sezione 5 del metodo: `toonzlib/`, `tcore/`, `common/`,
`tnztools/`)*

---

## SCARTATI

*(vuoto)*
