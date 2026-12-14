<p align="center">
  <img src="docs/img/banner.png" alt="HALATION" width="720">
</p>

<p align="center"><b>A generative dark synth for the M-VAVE FM-1, and the same instrument as a Vibe for VIBE FM</b><br>
four synth tracks and a drum machine that play by themselves or under your hands, with an ASCII tunnel that follows along</p>

<p align="center">
  <a href="https://github.com/sog-maker/halation/releases/latest"><img src="https://img.shields.io/github/v/release/sog-maker/halation?label=release&color=c62d39" alt="Latest release"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MPL--2.0-blue.svg" alt="License: MPL-2.0"></a>
  <img src="https://img.shields.io/badge/hardware-M--VAVE%20FM--1-555" alt="Hardware: M-VAVE FM-1">
</p>

<p align="center"><b>New in 1.0.0:</b> the first release, for the FM-1 and as a Vibe for VIBE FM ·
<a href="https://github.com/sog-maker/halation/releases/tag/v1.0.0">the release notes</a></p>

<p align="center"><b>New to HALATION?</b> Read the <a href="#controls">controls</a>, keep the <a href="docs/cheatsheet/HALATION-Cheat-Sheet.pdf">cheat sheet</a> (<a href="docs/cheatsheet/HALATION-Cheat-Sheet-DE.pdf">Deutsch</a>) next to the unit, and follow the <a href="INSTALL.md">installation</a>.<br>
<b>In a DAW:</b> <a href="#vibe-fm">VIBE FM</a> runs the same instrument as a Vibe, and follows the DAW's transport.</p>

<p align="center"><img src="docs/img/screens.png" alt="HALATION screens" width="720"></p>

HALATION is a generative dark synth firmware for the M-VAVE FM-1. Four synth tracks and a drum machine that can play by themselves or under your hands, with a visualizer that follows along.

HALATION is free software. It is built on [fm1-base](https://github.com/charlesvestal/fm1-base), the platform layer of the FM-1 firmware, and it is not M-VAVE's firmware: please report its behaviour [here](https://github.com/sog-maker/halation/issues).

## Install

Custom firmware, at your own risk; the way back is below.

Installing replaces the firmware on your FM-1 and can overwrite data saved on it. Back up what you want to keep.

**Download** `halation-1.0.0.fwsc` from the latest release and check it against `SHA256SUMS`.

**With Python 3:**

    git clone --recursive https://github.com/charlesvestal/fm1-base
    pip install mido python-rtmidi
    python fm1-base/tools/fm1_install.py halation-1.0.0.fwsc

**Connecting:** connect the FM-1 by USB and close programs that use its MIDI port. Do not unplug it until the installer reports that it is done.

**Back to the official firmware:** install the stock M-VAVE firmware (or any other FM-1 firmware) the same way, with its own `.fwsc` file.

Step by step: [INSTALL.md](INSTALL.md) · [Deutsch](INSTALL.de.md).

## At a glance

| | |
| --- | --- |
| Tracks | Bass (808), Pad, Lead or Bells, Stabs, Drums |
| Self-running | PLAY starts trap or drum and bass patterns in your key and scale |
| New sounds | turn PRESET: right rolls a new sound, left goes back |
| Scales | Phrygian, minor, harmonic minor, Phrygian dominant, Dorian, Locrian, major |
| Pages | FX, ENV, LFO, ARP and EDIT, four knobs each |
| Visualizer | ASCII or dots, lit from one side; keys and pads bend the picture |
| Memory | 10 slots |
| Processor | uses both cores |

## Controls

| Control | What it does |
| --- | --- |
| PLAY | start or stop the self-running mode |
| ALGORITHM | choose the track |
| PRESET | right: a new sound for the track, left: the one before (the last 8) |
| SELECT | tempo (60 to 200 BPM) |
| K1 to K4 | the track's sound; on an open page, that page |
| FX, ENV, LFO, ARP | open a page, again to close it |
| EDIT | pattern, chords, random, variation |
| SEL | key, scale, and keys that only play the scale's notes |
| GLO | mixer: K1 to K4 the synth tracks, SELECT the drums, PRESET the tempo |
| SEQ | drums on or off |
| SAVE | open the slots: K1 chooses, K2 to the right loads, SAVE again stores |
| OCT- / OCT+ | octave of the keys |
| HOME | ASCII or dots |

### Pages

| Page | Synth tracks, K1 to K4 | Drums, K1 to K4 |
| --- | --- | --- |
| FX | Drive, Crush, Delay, Reverb | Drive, Crush, Pump, Roll |
| ENV | Attack, Decay, Sustain, Release | Kick, Clap, Hat, Open hat (lengths) |
| LFO | Rate, Depth, Shape, Target | Rate, Depth, Shape, Target |
| ARP | On, Rate, Octaves, Order | Hat density, Rolls, Stutter, Swing |
| EDIT | Pattern, Chords, Random, Variation | the same, for the whole generator |

The stabs are latched: a key starts the chord, the same key stops it.

### Pads 9 to 16

Hold REC and press one of the first eight white keys (F, G, A, B, C, D, E, F), or send notes 0 to 7 on MIDI channel 16. They bend the self-running machine.

| Key | Pad | What it does |
| --- | --- | --- |
| F | 9 | stutter, while held |
| G | 10 | scattered notes, while held |
| A | 11 | a new bass figure |
| B | 12 | a new motif |
| C | 13 | new hats |
| D | 14 | octave jumps, while held |
| E | 15 | a random effect on the shown track, while held |
| F | 16 | everything back |

### MIDI

Channels 1 to 5 play Bass, Pad, Lead/Bells, Stabs and Drums; channels 6, 7 and 8 play clap, hat and open hat alone. Note 60 plays the note that fits the current chord. The sound is also available over USB audio; while the computer records, the speaker is silent.

## VIBE FM

HALATION also runs as a Vibe: in the VIBE FM plugin (VST3, AU, CLAP), in the browser playground and on the VIBE, built with the VIBE FM SDK. It is the same engine and picture as on the FM-1.

<p align="center"><img src="docs/img/vibe.png" alt="HALATION in VIBE FM" width="480"></p>

Download `halation.zip` from the latest release and drop it onto the VIBE FM window.

| VIBE FM | What it does |
| --- | --- |
| Keys | play the shown track |
| Pads 1 to 8 | bass, pad, lead, stabs and four drums |
| Pads 9 to 16 | stutter, scatter, new bass, new motif, new hats, octaves, random effect, everything back |
| Encoders 1 to 4 | the four knobs of the page |
| A, B, DATA | track, new sound, tempo |
| F1, F2, F3, F4 | scale, mixer, slots (F3 again stores, K2 loads), drums on or off |
| K1 to K6 | sound, envelope, LFO, arp, FX, pattern and chords |
| PLAY, STOP | start and stop; the DAW's transport and tempo are followed |
| HOME, RETURN | controls overview, ASCII or dots |

It uses what the FM-1 does not have: 16 pads, the 480 x 320 display and the DAW's transport. The DAW project keeps the current sound.

To build it: a VIBE FM SDK checkout, Zig 0.13.0 and `VIBE_SDK=... ZIG=... ./vibe/build.sh`.

## Documentation

| | English | Deutsch |
| --- | --- | --- |
| Overview | [README.md](README.md) | [README.de.md](README.de.md) |
| Installation | [INSTALL.md](INSTALL.md) | [INSTALL.de.md](INSTALL.de.md) |
| Cheat sheet | [HALATION-Cheat-Sheet.pdf](docs/cheatsheet/HALATION-Cheat-Sheet.pdf) | [HALATION-Cheat-Sheet-DE.pdf](docs/cheatsheet/HALATION-Cheat-Sheet-DE.pdf) |
| Changes | [CHANGELOG.md](CHANGELOG.md) | the same file |
| Licences and credits | [LICENSING.md](LICENSING.md), [CREDITS.md](CREDITS.md) | the same files |

## Build from source

Linux or WSL, with Python 3 and Pillow, the JieLi toolchain and the AC79 SDK files (see the [fm1-base](https://github.com/charlesvestal/fm1-base) instructions):

    export AC79_SDK=... JIELI_TOOLCHAIN=...
    ./build.sh

The package is `app/build/`. `build.sh` fetches fm1-base at a fixed commit and applies `app/base.patch`.

## If the device does not start

See [INSTALL.md](INSTALL.md#the-way-back).

## Support

Bugs and questions: [open an issue](https://github.com/sog-maker/halation/issues).

## Credits

- [VIBE FM SDK](https://github.com/Vibe-FM-SDK/vibe-fm-sdk) by Sven Trogus (zvenson): the Vibe is built with it.
- [fm1-base](https://github.com/charlesvestal/fm1-base) by Charles Vestal: the platform layer, the build and install tools.
- [felucca-bsp](https://github.com/hugelton/felucca-bsp) by Leo Kuroshita: the hardware layer, and Felucca, which much of it grew from.
- keremimo and Henri David, for the parts of fm1-base and felucca-bsp named in [CREDITS.md](CREDITS.md).
- Inspiration only, no code taken: [ZEN-1](https://github.com/aceyprime/zen-1), [Mutable Dreams](https://github.com/kidbee85-beep/mutable-dreams), [Niagara Drift](https://github.com/evanyerburgh/niagara-drift), [vizz.fm](https://vizz.fm) for the kinds of pictures and [glyphcss](https://github.com/apresmoi/glyphcss) for strokes that follow the shapes.

## Licence

MPL-2.0. Copyright (C) 2026 Schlensog Audio Lab; platform parts by their authors, see [LICENSING.md](LICENSING.md).

M-VAVE and FM-1 belong to their owners. This project is not affiliated with them. Use at your own risk.
