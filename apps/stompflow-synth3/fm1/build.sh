#!/bin/sh
# Builds MWAVE for the FM-1 into build/mwave*.fwsc. Linux x86-64 (a GitHub runner does).
#   fm1/build.sh                    a development build
#   fm1/build.sh --release 1.4.0    a release
set -eu
cd "$(dirname "$0")/.."; ROOT=$PWD
BASE_COMMIT=2598136c62d3232b656d5aa16499836feb710924      # fm1-base, 2027-01-01
if [ ! -d .deps/fm1-base/.git ]; then mkdir -p .deps; git clone -q https://github.com/tidelands/fm1-base .deps/fm1-base; fi
(cd .deps/fm1-base && git fetch -q origin && git checkout -q "$BASE_COMMIT" && git submodule update -q --init --recursive)
python3 -c "import PIL" 2>/dev/null || { echo "needs Python's Pillow: pip install pillow"; exit 1; }
python3 -c "from PIL import features as f; raise SystemExit(not f.check('raqm'))" || { echo "installing FriBiDi for the fonts"; sudo apt-get update -qq; sudo apt-get install -y -qq libfribidi0; }
# JieLi's compiler and the three SDK files, each checked against fm1-base's lock. Skipped where they are set already
if [ -z "${JIELI_TOOLCHAIN:-}" ]; then sh .deps/fm1-base/tools/setup_toolchain.sh --only jieli,ac79-sdk; fi
python3 .deps/fm1-base/tools/build.py "$ROOT/fm1" "$@"
mkdir -p build; find fm1/build -name '*.fwsc' -exec cp {} build/ \;
ls build/*.fwsc >/dev/null 2>&1 || { echo "no .fwsc was made"; exit 1; }
(cd build && sha256sum *.fwsc | tee SHA256SUMS)
