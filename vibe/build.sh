#!/usr/bin/env bash
# SPDX-License-Identifier: MPL-2.0
set -euo pipefail
cd "$(dirname "$0")"
: "${VIBE_SDK:?folder of github.com/Vibe-FM-SDK/vibe-fm-sdk}" "${ZIG:?path to the zig 0.13.0 binary}"
if [ ! -d ../fm1-base ]; then
    git clone https://github.com/charlesvestal/fm1-base ../fm1-base
    git -C ../fm1-base checkout a62027dd80f663e1bec8e22662c8343872d76cb8
fi
stage=$(mktemp -d)/halation
mkdir -p "$stage/freestanding" build
cp halation/main.c halation/firmware.json halation/icon.png "$stage/"
cp ../app/app.c ../app/app.h ../app/screen.h ../app/viz.h ../fm1-base/include/plat.h ../fm1-base/include/fastmath.h "$stage/freestanding/"
: > "$stage/freestanding/plat_uid.h"
ZIG="$ZIG" sh "$VIBE_SDK/tools/build.sh" "$stage"
cp "$VIBE_SDK/build/halation.wasm" "$VIBE_SDK/build/halation.json" "$VIBE_SDK/build/halation.png" build/
python3 strip_wasm.py build/halation.wasm
(cd build && python3 -c "import zipfile; z = zipfile.ZipFile('halation.zip', 'w', zipfile.ZIP_DEFLATED); [z.write(f) for f in ('halation.wasm', 'halation.json', 'halation.png')]")
