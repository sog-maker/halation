<p align="center"><img src="docs/img/banner.png" alt="HALATION" width="720"></p>

<p align="center"><b>Eine generative, dunkle Synth-Firmware für den M-VAVE FM-1, und dasselbe Instrument als Vibe für VIBE FM</b><br>
vier Synth-Spuren und eine Drum-Maschine, die von selbst oder unter deinen Händen spielen, mit einem ASCII-Tunnel, der mitfliegt</p>

<p align="center">
  <a href="https://github.com/sog-maker/halation/releases/latest"><img src="https://img.shields.io/github/v/release/sog-maker/halation?label=release&color=c62d39" alt="Neueste Version"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/Lizenz-MPL--2.0-blue.svg" alt="Lizenz: MPL-2.0"></a>
  <img src="https://img.shields.io/badge/Hardware-M--VAVE%20FM--1-555" alt="Hardware: M-VAVE FM-1">
</p>

<p align="center"><b>Neu in 1.1.0:</b> jede Taste hat einen festen Effekt und einen festen Akkord oder ein Arpeggio, auch bei gestopptem Sequenzer ·
<a href="https://github.com/sog-maker/halation/releases/tag/v1.1.0">die Versionshinweise</a></p>

<p align="center"><b>Neu bei HALATION?</b> Lies die <a href="#bedienung">Bedienung</a>, lege den <a href="docs/cheatsheet/HALATION-Cheat-Sheet-DE.pdf">Spickzettel</a> (<a href="docs/cheatsheet/HALATION-Cheat-Sheet.pdf">English</a>) neben das Gerät und folge der <a href="INSTALL.de.md">Installation</a>.<br>
<b>In der DAW:</b> <a href="#vibe-fm">VIBE FM</a> spielt dasselbe Instrument als Vibe und folgt dem Transport der DAW.</p>

<p align="center"><img src="docs/img/screens.png" alt="HALATION Bildschirme" width="720"></p>

**HALATION ist eine generative, dunkle Synth-Firmware für den M-VAVE FM-1.** Vier Synth-Spuren und eine Drum-Maschine, die von selbst oder unter deinen Händen spielen, mit einem Visualizer dazu.

HALATION ist freie Software. Sie baut auf [fm1-base](https://github.com/charlesvestal/fm1-base) auf, der Plattformschicht der FM-1-Firmware, und ist nicht die Firmware von M-VAVE: Fehlverhalten bitte [hier](https://github.com/sog-maker/halation/issues) melden.

## Installation

Eigene Firmware, auf eigenes Risiko; der Weg zurück steht unten.

Die Installation ersetzt die Firmware auf dem FM-1 und kann gespeicherte Daten überschreiben. Sichere, was du behalten willst.

**Herunterladen:** `halation-1.1.0.fwsc` aus dem neuesten Release laden und mit `SHA256SUMS` prüfen.

**Mit Python 3:**

    git clone --recursive https://github.com/charlesvestal/fm1-base
    pip install mido python-rtmidi
    python fm1-base/tools/fm1_install.py halation-1.1.0.fwsc

**Anschließen:** FM-1 per USB verbinden und Programme schließen, die seinen MIDI-Port benutzen. Nicht abziehen, bis das Installationsprogramm „done“ meldet.

**Zurück zur Original-Firmware:** die originale M-VAVE-Firmware (oder eine andere FM-1-Firmware) auf dieselbe Weise mit ihrer eigenen `.fwsc`-Datei installieren.

Schritt für Schritt: [INSTALL.de.md](INSTALL.de.md) · [English](INSTALL.md).

## Auf einen Blick

| | |
| --- | --- |
| Spuren | Bass (808), Pad, Lead oder Bells, Stabs, Drums |
| Selbstlauf | PLAY startet Trap- oder Drum-and-Bass-Muster in deiner Tonart und Skala |
| Neue Sounds | PRESET drehen: rechts würfelt, links geht zurück |
| Skalen | Phrygisch, Moll, harmonisch Moll, phrygisch dominant, Dorisch, Lokrisch, Dur |
| Seiten | FX, ENV, LFO, ARP und EDIT mit je vier Reglern |
| Visualizer | ASCII oder Punkte, von einer Seite beleuchtet; Tasten und Pads verbiegen das Bild |
| Speicher | 10 Plätze |
| Prozessor | nutzt beide Kerne |

## Bedienung

| Bedienelement | Funktion |
| --- | --- |
| PLAY | Selbstlauf starten oder stoppen |
| ALGORITHM | Spur wählen |
| PRESET | rechts: neuer Sound für die Spur, links: der vorige (die letzten 8) |
| SELECT | Tempo (60 bis 200 BPM) |
| K1 bis K4 | Klang der Spur; bei offener Seite die Seite |
| FX, ENV, LFO, ARP | Seite öffnen, nochmal schließen |
| EDIT | Pattern, Chords, Random, Variation |
| SEL | Tonart, Skala und Tasten, die nur Töne der Skala spielen |
| GLO | Mixer: K1 bis K4 die Synth-Spuren, SELECT die Drums, PRESET das Tempo |
| SEQ | Drums an oder aus |
| SAVE | Plätze öffnen: K1 wählt, K2 nach rechts lädt, SAVE nochmal speichert |
| OCT- / OCT+ | Oktave der Tasten |
| HOME | ASCII oder Punkte |

### Seiten

| Seite | Synth-Spuren, K1 bis K4 | Drums, K1 bis K4 |
| --- | --- | --- |
| FX | Drive, Crush, Delay, Reverb | Drive, Crush, Pump, Roll |
| ENV | Attack, Decay, Sustain, Release | Kick, Clap, Hat, Open Hat (Längen) |
| LFO | Rate, Depth, Shape, Target | Rate, Depth, Shape, Target |
| ARP | An, Rate, Octaves, Order | Hat-Dichte, Rolls, Stutter, Swing |
| EDIT | Pattern, Chords, Random, Variation | dasselbe, für den ganzen Generator |

### Tasten

Jede der 27 Tasten, von der tiefsten (F3, Taste 1) bis zur höchsten (G5, Taste 27), hat einen festen Effekt und eine feste Variante. Sie spielen auch bei gestopptem Sequenzer; läuft PLAY, kommen sie zum Pattern dazu.

| Tasten | Variante |
| --- | --- |
| 1 bis 8 | ein Ton |
| 9 bis 16 | Akkord: der Ton mit Terz und Quinte der Skala |
| 17 bis 24 | Arpeggio aufwärts, vier Töne |
| 25 bis 27 | Arpeggio auf und ab, vier Töne |

Der Effekt wiederholt sich alle acht Tasten:

| Tasten | Effekt |
| --- | --- |
| 1, 9, 17, 25 | der Ton, solange die Taste gehalten wird |
| 2, 10, 18, 26 | Rasten: der erste Druck startet, der nächste stoppt |
| 3, 11, 19, 27 | eine Oktave höher |
| 4, 12, 20 | eine Oktave tiefer |
| 5, 13, 21 | Stutter, solange gehalten |
| 6, 14, 22 | Echo, solange gehalten |
| 7, 15, 23 | eine Quinte höher |
| 8, 16, 24 | kurz: der Ton endet nach einem Sechzehntel |

### Pads 9 bis 16

REC halten und eine der ersten acht weißen Tasten drücken (F, G, A, H, C, D, E, F), oder Noten 0 bis 7 auf MIDI-Kanal 16 senden. Sie greifen in den Selbstlauf ein.

| Taste | Pad | Funktion |
| --- | --- | --- |
| F | 9 | Stutter, solange gehalten |
| G | 10 | verstreute Noten, solange gehalten |
| A | 11 | neue Bass-Figur |
| H | 12 | neues Motiv |
| C | 13 | neue Hats |
| D | 14 | Oktavsprünge, solange gehalten |
| E | 15 | ein Zufalls-Effekt auf der gezeigten Spur, solange gehalten |
| F | 16 | alles zurück |

### MIDI

Kanal 1 bis 5 spielen Bass, Pad, Lead/Bells, Stabs und Drums; Kanal 6, 7 und 8 Clap, Hat und Open Hat einzeln. Note 60 spielt den zum aktuellen Akkord passenden Ton. Der Klang liegt auch als USB-Audio an; während der Computer aufnimmt, ist der Lautsprecher stumm.

## VIBE FM

HALATION läuft auch als Vibe: im Plugin VIBE FM (VST3, AU, CLAP), im Browser-Playground und auf der VIBE, gebaut mit dem VIBE FM SDK. Klang und Bild sind dieselben wie am FM-1.

<p align="center"><img src="docs/img/vibe.png" alt="HALATION in VIBE FM" width="480"></p>

`halation.zip` aus dem neuesten Release laden und ins Fenster von VIBE FM ziehen.

| VIBE FM | Funktion |
| --- | --- |
| Tasten | spielen die gezeigte Spur |
| Pads 1 bis 8 | Bass, Pad, Lead, Stabs und vier Drums |
| Pads 9 bis 16 | Stutter, verstreute Noten, neuer Bass, neues Motiv, neue Hats, Oktaven, Zufalls-Effekt, alles zurück |
| Encoder 1 bis 4 | die vier Regler der Seite |
| A, B, DATA | Spur, neuer Sound, Tempo |
| F1, F2, F3, F4 | Skala, Mixer, Plätze (F3 nochmal speichert, K2 lädt), Drums an oder aus |
| K1 bis K6 | Sound, Envelope, LFO, Arp, FX, Pattern und Chords |
| PLAY, STOP | Start und Stopp; Transport und Tempo der DAW werden übernommen |
| HOME, RETURN | Bedienübersicht, ASCII oder Punkte |

Genutzt wird, was der FM-1 nicht hat: 16 Pads, das Display mit 480 x 320 und der Transport der DAW. Das DAW-Projekt behält den aktuellen Sound.

Selbst bauen: VIBE FM SDK, Zig 0.13.0 und `VIBE_SDK=... ZIG=... ./vibe/build.sh`.

## Dokumentation

| | English | Deutsch |
| --- | --- | --- |
| Übersicht | [README.md](README.md) | [README.de.md](README.de.md) |
| Installation | [INSTALL.md](INSTALL.md) | [INSTALL.de.md](INSTALL.de.md) |
| Spickzettel | [HALATION-Cheat-Sheet.pdf](docs/cheatsheet/HALATION-Cheat-Sheet.pdf) | [HALATION-Cheat-Sheet-DE.pdf](docs/cheatsheet/HALATION-Cheat-Sheet-DE.pdf) |
| Änderungen | [CHANGELOG.md](CHANGELOG.md) | dieselbe Datei |
| Lizenzen und Danksagungen | [LICENSING.md](LICENSING.md), [CREDITS.md](CREDITS.md) | dieselben Dateien |

## Selbst bauen

Siehe [README.md](README.md#build-from-source).

## Wenn das Gerät nicht startet

Siehe [INSTALL.de.md](INSTALL.de.md#der-weg-zurück).

## Support

Fehler und Fragen: [Issue öffnen](https://github.com/sog-maker/halation/issues).

## Danke an

Siehe [README.md](README.md#credits) und [CREDITS.md](CREDITS.md).

## Lizenz

MPL-2.0. Copyright (C) 2026 Schlensog Audio Lab; Plattformteile von ihren Autoren, siehe [LICENSING.md](LICENSING.md).

M-VAVE und FM-1 gehören ihren Inhabern. Dieses Projekt ist nicht mit ihnen verbunden. Nutzung auf eigenes Risiko.
