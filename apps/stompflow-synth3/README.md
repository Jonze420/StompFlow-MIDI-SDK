<picture><source media="(prefers-color-scheme: dark)" srcset="web/brand/synth3-logo-dark.svg"><img src="web/brand/synth3-logo-light.svg" alt="StompFlow Synth3" width="420"></picture>

# StompFlow Synth3 and MWAVE for the FM-1

One sound engine (`core/`) in two places:

- **StompFlow Synth3** (`stompflow-synth3.html`): the whole app in one offline page. Synth, 16-step sequencer with four scenes, drums, nine pedals, looper, tuner and WAV recording.
- **MWAVE 1.4 for the FM-1** (`fm1/`): StompFlow's own firmware on the open [fm1-base](https://github.com/tidelands/fm1-base). It contains nothing from Groove OS.

![Synth3](../../docs/images/2027-01-02/synth3-desktop-forge.png)
![FM-1 pedal pages in the simulator](../../docs/images/2027-01-02/fm1-simulator-pedals.png)

## What works with what

| Connection | Result | Evidence |
|---|---|---|
| FM-1 with MWAVE 1.3 | Knobs, steps, drums, scenes, tempo, play and stop both ways. Of the pedals: drive, delay and reverb | Simulator only, UNVERIFIED on hardware |
| FM-1 with MWAVE 1.4 | The same, plus all nine pedals and their order | Simulator only, UNVERIFIED on hardware |
| FM-1 with Groove OS, other MIDI gear | Notes on a chosen channel and clock. Choose **Other MIDI gear**: link messages are then never sent | Stand-in ports only, UNVERIFIED on hardware |
| USB MIDI | Browsers with Web MIDI | Stand-in ports |
| Bluetooth MIDI | Browsers with Web Bluetooth, such as Chrome or Edge | Packets between two pages, no radio |

## Build and test

Synth3 needs Zig 0.13 and the VIBE FM SDK:

```sh
ZIG=/path/to/zig sh web/build.sh /path/to/vibe-fm-sdk
gcc -O2 -w -Icore core/test_core.c -lm -o build/test_core && build/test_core 48000
node tests/page.mjs stompflow-synth3.html build/page
```

The FM-1 package needs Linux x86-64. GitHub Actions builds it too ("Build MWAVE for the FM-1"):

```sh
sh fm1/build.sh
```

With fm1-base's simulator (`tools/build.py fm1 --host`):

```sh
fm1/build/host/mwave_host fm1/tests/basic.txt build/shots
fm1/build/host/mwave_host fm1/tests/pedals.txt build/shots
node tests/link.mjs fm1/build/host/mwave_host build/synth3.wasm build/link
node tests/sdk.mjs fm1/build/host/mwave_host build/sdk
```

Before loading firmware on a real FM-1, read [docs/FM1-FIRST-RUN.md](docs/FM1-FIRST-RUN.md).

## Logo

The supplied logo files are in `web/brand/`: `synth3-logo-dark.svg` for dark backgrounds, `synth3-logo-light.svg` for light ones, `synth3-mark.svg` (the mark alone) and `synth3-icon.svg` (app icon). `synth3-icon-180.png` is the icon drawn at 180 px for home screens. `tools/page.mjs` puts them into the page, so it stays one offline file.

## Licences

Apache-2.0 (`LICENSE`). Fonts: Orbitron, Inter and JetBrains Mono (SIL OFL 1.1). Icons: Lucide (ISC). CA-72 and DW-303 are GPL-3.0, so none of their code is used here.
