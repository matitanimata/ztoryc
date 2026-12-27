FUJI WI-FI CAMERA TEST  -  PROVA DELLA FOTOCAMERA FUJI VIA WI-FI

(English first, italiano più sotto)


=====================================================================
ENGLISH
=====================================================================

WHAT IT IS
Ztoryc is an open source animation program that also does stop motion.
This small script checks whether it can work with your Fujifilm camera
over Wi-Fi. You do not need to install Ztoryc.

So far it has been tried only with a Fujifilm X-E2 (firmware 4.01),
from a Mac. Windows and Linux have not been tried: if it fails there,
that is useful to know too.

WHAT IT DOES
It connects to the camera, reads the live view and the list of settings,
takes ONE photo, downloads it and writes a report.
It deletes nothing and changes none of your settings (shutter, aperture,
ISO and so on). The photo stays on your card.

WHAT YOU NEED
- Python 3 (free, https://www.python.org/downloads/). Nothing else.
- A charged battery.
- A memory card with nothing important on it, or already backed up.

BEFORE YOU START
1. Set the camera to JPEG only (no RAW).
2. Close the Fujifilm app on your phone or tablet: the camera accepts
   one connection at a time.
3. Turn on the wireless function of the camera, as you would to use the
   Fujifilm Camera Remote app.
4. Connect your computer to the camera's Wi-Fi network. Unplug the
   network cable and turn off any VPN. You will have no internet while
   you are connected: keep this file open.

RUN IT
Unzip the file, then:

  Mac / Linux: open Terminal, type "cd " (with a space), drag the folder
  into the window, press Enter, then type:
      python3 fuji_report.py

  Windows: open the folder, right-click an empty area, "Open in
  Terminal", then type:
      py fuji_report.py

It asks for your camera model and firmware version. If the camera asks
for confirmation, press OK on it. It takes about a minute. If it seems
stuck, press Ctrl+C: the report is saved anyway.

SEND US
- The file "report.txt" from the new "fuji-report-..." folder.
  It contains the names and dates of a few photos on your card.
- The file "FORM.txt", filled in: it tells us what you saw (for example
  whether "photo.jpg" is the photo just taken).
The pictures stay on your computer. A failed test is useful too: send
the report all the same.

This is experimental software, provided without any warranty.


=====================================================================
ITALIANO
=====================================================================

COS'È
Ztoryc è un programma di animazione open source che fa anche stop motion.
Questo piccolo script controlla se può funzionare con la tua fotocamera
Fujifilm via Wi-Fi. Non serve installare Ztoryc.

Finora è stato provato solo con una Fujifilm X-E2 (firmware 4.01), da un
Mac. Windows e Linux non sono stati provati: se lì non funziona, è utile
saperlo.

COSA FA
Si collega alla fotocamera, legge il live view e l'elenco delle
regolazioni, scatta UNA foto, la scarica e scrive un resoconto.
Non cancella niente e non cambia le tue impostazioni (tempo, diaframma,
ISO e il resto). La foto resta sulla scheda.

COSA SERVE
- Python 3 (gratuito, https://www.python.org/downloads/). Nient'altro.
- La batteria carica.
- Una scheda di memoria senza niente di importante, o già salvata.

PRIMA DI COMINCIARE
1. Imposta la fotocamera solo su JPEG (niente RAW).
2. Chiudi l'app Fujifilm sul telefono o sul tablet: la fotocamera accetta
   un collegamento per volta.
3. Attiva il wireless della fotocamera, come faresti per usare l'app
   Fujifilm Camera Remote.
4. Collega il computer alla rete Wi-Fi della fotocamera. Stacca il cavo
   di rete e spegni eventuali VPN. Finché sei collegato non avrai
   internet: tieni aperto questo file.

COME SI LANCIA
Scompatta lo zip, poi:

  Mac / Linux: apri il Terminale, scrivi "cd " (con lo spazio), trascina
  la cartella nella finestra, premi Invio, poi scrivi:
      python3 fuji_report.py

  Windows: apri la cartella, clic destro in un punto vuoto, "Apri nel
  Terminale", poi scrivi:
      py fuji_report.py

Ti chiede il modello della fotocamera e la versione del firmware. Se la
fotocamera chiede conferma, premi OK. Dura circa un minuto. Se sembra
bloccato, premi Ctrl+C: il resoconto si salva comunque.

COSA MANDARCI
- Il file "report.txt" della nuova cartella "fuji-report-...".
  Contiene nomi e date di alcune foto presenti sulla scheda.
- Il file "FORM.txt" compilato: ci dice quello che hai visto (per esempio
  se "photo.jpg" è la foto appena scattata).
Le immagini restano sul tuo computer. Anche una prova fallita è utile:
manda lo stesso il resoconto.

Software sperimentale, fornito senza alcuna garanzia.
