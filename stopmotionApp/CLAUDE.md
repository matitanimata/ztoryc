# Setup Fujifilm X-E2 Stop-Motion Bridge per Ztoryc

> Documento di partenza (suggerimenti di Google AI, portati da Franco) piu' le
> verifiche fatte dopo. **Dove le due cose si contraddicono vale la sezione
> «Verifiche».** La cartella resta un esperimento finche' non e' provata con la
> fotocamera vera.

## Verifiche (22/12/2026)

Confronto con [hkr/fuji-cam-wifi-tool](https://github.com/hkr/fuji-cam-wifi-tool)
(pubblico dominio, provato dal suo autore su X-T10, **non** su X-E2):

- Fuji **non** usa i pacchetti PTP/IP standard: ogni messaggio e'
  `[u32 lunghezza][u16 indice][u16 codice][u32 id][dati]`.
- Il live view e' **TCP** sulla porta 55742, non UDP. La 55741 e' il canale eventi.
- La proprieta' `0xD16B` per attivare lo stream non compare: si entra in
  «camera remote» con la sequenza che `fuji_obs_bridge.py` ora riproduce.
- Lo scatto e' `0x100E`; dopo si puo' chiedere solo l'**anteprima** (`0x9022`).
  Il file a piena risoluzione passa da un'altra modalita' della fotocamera:
  lo sviluppo 2 qui sotto (`ObjectAdded` + `GetObject`) non e' dato per buono.
- Il live view della X-E2 esiste **via Wi-Fi** (l'ha usato Franco con Fuji Camera
  Remote): quello che manca e' su USB e HDMI.
- Il vincolo 4 qui sotto e' **sbagliato**: con Camera Remote Franco cambiava i
  parametri di scatto. Il ponte manda tempo, diaframma e ISO; cosa la X-E2
  accetti, e come convivono con le ghiere, e' da provare.
- Lo script originale (nella storia di git) non poteva connettersi.
- Nel testo ricevuto `http://127.0.0` era troncato: l'indirizzo e'
  `http://127.0.0.1:8080/video.mjpg`.

---

## Contesto & Obiettivo
Voglio collegare una **Fujifilm X-E2** (firmware 4.11, architettura X-Trans II) al modulo **Camera Capture di Ztoryc** (fork di Tahoma2D / OpenToonz) su **macOS (Mac mini M4 / Apple Silicon)** per realizzare animazioni in stop-motion.

## Vincoli Hardware & Protocollo della Fujifilm X-E2
1. **Nessun USB Tethering / Webcam:** La X-E2 non supporta `gPhoto2` ne' Fujifilm X Webcam via cavo USB.
2. **Nessun Live View HDMI:** L'uscita Micro-HDMI della X-E2 trasmette segnale video *solo* in modalita' Riproduzione (Playback), mai durante lo scatto dal vivo (gia' testato).
3. **Unica via per il Live View:** Il protocollo Wi-Fi proprietario di Fujifilm (porta TCP `55740` per i comandi, porta `55742` per i JPEG del Live View a ~640x480).
4. **Esposizione:** modalita' Manuale (M), valori fissi per tutta la sequenza; si possono cambiare anche dal ponte (vedi Verifiche).

## Architettura del Ponte Software (`fuji_obs_bridge.py`)
- Il Mac si connette alla rete Wi-Fi generata dalla fotocamera (`FUJIFILM-X-E2-XXXX`), mantenendo eventualmente internet via Ethernet.
- Lo script apre la connessione verso `192.168.0.1:55740`, attiva il controllo remoto e legge il Live View.
- Serve i JPEG su `http://127.0.0.1:8080/video.mjpg`.
- **OBS Studio** legge quell'indirizzo come *Sorgente Multimediale* e lo espone con **OBS Virtual Camera** al modulo *Camera Capture* di Ztoryc (onion skinning e anteprima).
- `INVIO` nel terminale (o `POST /capture`) scatta: la foto ad alta risoluzione resta sulla scheda SD.

## Prossimi Sviluppi
1. **Primo test dal vivo:** raccogliere il log esadecimale (`logs/`) e correggere cio' che la X-E2 fa diversamente.
2. **Download automatico dei fotogrammi HD** in `captures/`.
3. **Integrazione diretta con Ztoryc:** il modulo Camera Capture (`../toonz/sources/stopmotion/`) chiama `POST /capture` quando acquisisce il fotogramma (`StopMotion::captureWebcamImage`, `stopmotion.cpp`).
