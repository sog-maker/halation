# HALATION installieren

Die Installation ersetzt die Firmware auf dem FM-1 und kann gespeicherte Daten überschreiben. Sichere, was du behalten willst.

1. `halation-1.1.0.fwsc` aus dem neuesten Release laden und mit `SHA256SUMS` prüfen.
2. Werkzeuge holen: `git clone --recursive https://github.com/charlesvestal/fm1-base`, dann `pip install mido python-rtmidi`.
3. FM-1 per USB anschließen, Programme schließen, die seinen MIDI-Port benutzen.
4. `python fm1-base/tools/fm1_install.py halation-1.1.0.fwsc` ausführen und nicht abziehen, bis „done“ erscheint.

## Der Weg zurück

Die originale M-VAVE-Firmware (oder eine andere FM-1-Firmware) auf dieselbe Weise mit ihrer eigenen `.fwsc` installieren.
