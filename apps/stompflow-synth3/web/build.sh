#!/bin/sh
# web/build.sh SDK_DIR [OUT]: the whole app as one HTML file. SDK_DIR: a checkout of Vibe-FM-SDK/vibe-fm-sdk. ZIG: zig 0.13.0
set -e
H="$(cd "$(dirname "$0")/.." && pwd)"; SDK="$1"; OUT="${2:-$H/stompflow-synth3.html}"; T="$H/build"; mkdir -p "$T"; ZIG="${ZIG:-zig}"
for f in "$H/vibe/main.c" "$SDK/sdk/src/vibe_sdk.c" "$SDK/sdk/src/vibe_font.c"; do
  "$ZIG" cc -target wasm32-freestanding -O2 -ffast-math -fno-builtin-memset -mbulk-memory -I"$SDK/sdk/include" -I"$SDK/sdk/src" -I"$H/core" -Wall -Wno-unused-function -c -o "$T/$(basename "$f" .c).o" "$f"
done
"$ZIG" wasm-ld --no-entry --export-dynamic --export=__heap_base --export=__data_end -z stack-size=262144 --strip-all -o "$T/synth3.wasm" "$T"/*.o
node "$H/tools/page.mjs" "$T/synth3.wasm" "$OUT"
