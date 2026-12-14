# Installing HALATION

Installing replaces the firmware on your FM-1 and can overwrite data saved on it. Back up what you want to keep.

1. Download `halation-1.0.0.fwsc` from the latest release and check it against `SHA256SUMS`.
2. Get the tools: `git clone --recursive https://github.com/charlesvestal/fm1-base`, then `pip install mido python-rtmidi`.
3. Connect the FM-1 by USB, close programs that use its MIDI port.
4. Run `python fm1-base/tools/fm1_install.py halation-1.0.0.fwsc` and do not unplug until it reports that it is done.

## The way back

Install the stock M-VAVE firmware (or any other FM-1 firmware) the same way, with its own `.fwsc` file.
