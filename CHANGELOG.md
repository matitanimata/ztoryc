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

