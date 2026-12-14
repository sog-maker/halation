<p align="center"><img src="docs/img/banner.png" alt="HALATION" width="720"></p>

<p align="center"><img src="docs/img/screens.png" alt="HALATION Bildschirme" width="720"></p>

**HALATION ist eine generative, dunkle Synth-Firmware für den M-VAVE FM-1.** Vier Synth-Spuren und eine Drum-Maschine, die von selbst oder unter deinen Händen spielen, mit einem Visualizer dazu.

[English](README.md) · [Installation](INSTALL.de.md) · [VIBE FM](#vibe-fm) · Lizenz: MPL-2.0 · Hardware: M-VAVE FM-1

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

Die Stabs rasten ein: eine Taste startet den Akkord, dieselbe Taste stoppt ihn.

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

HALATION läuft auch als Vibe: im Plugin VIBE FM (VST3, AU, CLAP), im Web-Player und auf der VIBE, gebaut mit dem VIBE FM SDK. Klang und Bild sind dieselben wie am FM-1.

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

## Selbst bauen

Siehe [README.md](README.md#build-from-source).

## Wenn das Gerät nicht startet

Siehe [INSTALL.de.md](INSTALL.de.md#der-weg-zurück).

## Danke an

Siehe [README.md](README.md#credits) und [CREDITS.md](CREDITS.md).

## Lizenz

MPL-2.0. Copyright (C) 2026 Schlensog Audio Lab; Plattformteile von ihren Autoren, siehe [LICENSING.md](LICENSING.md).

M-VAVE und FM-1 gehören ihren Inhabern. Dieses Projekt ist nicht mit ihnen verbunden. Nutzung auf eigenes Risiko.
