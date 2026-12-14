#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
if [ ! -d fm1-base ]; then
    git clone https://github.com/charlesvestal/fm1-base fm1-base
    git -C fm1-base checkout a62027dd80f663e1bec8e22662c8343872d76cb8
    git -C fm1-base submodule update --init
    git -C fm1-base apply ../app/base.patch
fi
python3 fm1-base/tools/build.py app --release 1.0.0
