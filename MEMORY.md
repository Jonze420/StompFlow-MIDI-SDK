# Project memory

Updated 2027-01-02. Short facts that every session needs. Rules are in `AGENTS.md`, history in `logs/`. This repository is public: no keys, personal details or stock firmware here.

## Goal
An MWAVE app for the FM-1, with companion support in the StompFlow apps (web, iOS, Android) and in StompFlow Synth3. It has to work over MIDI, USB MIDI and Bluetooth MIDI.

## Where things are
- `apps/stompflow-synth3/`: Synth3 (one HTML page) and the FM-1 firmware. They share `core/`.
- `packages/mwave-link`, `ble-midi`, `transport-web-midi`, `transport-web-bluetooth`: for the companion apps. See `docs/companion-integration.md`.
- `docs/images/<date>/`: pictures for each dev log.
- The firmware is compiled by the GitHub workflow "Build MWAVE for the FM-1". Its package is the artifact `mwave-fm1-UNTESTED`.
- StompFlow web is the repository `stompflow-original`. Its FM-1 support is on the branch [`claude/fm1-companion`](https://github.com/Jonze420/stompflow-original/tree/claude/fm1-companion), not merged. It takes the packages as pinned files in `vendor/`.
- StompFlow Synth is the repository `TeensyApp`: one Expo app for iPhone, Android and web. Its FM-1 support is on the branch [`claude/fm1-companion`](https://github.com/Jonze420/TeensyApp/tree/claude/fm1-companion), not merged. It takes the packages from `vendor/` too.
- Synth2 is the web app `stompflow-synth2` (private repository). Its FM-1 support is on the branch [`claude/fm1-companion`](https://github.com/Jonze420/stompflow-synth2/tree/claude/fm1-companion), not merged. Its sound model is the AD-202 patch that MWAVE's factory sounds were converted from, so it shares more with the FM-1 than the other apps. The units are in its `src/lib/synth/fm1-link.js`.
- Synth3's logo files are in `apps/stompflow-synth3/web/brand/`. `tools/page.mjs` puts them in the page.

## Decisions
- MWAVE is StompFlow's own firmware on the open fm1-base. It is not Groove OS, and the ban on touching Groove OS firmware stands.
- Parameters are numbered by their place in `core/params.h`. Add new ones only at the end, then run `node tools/gen-mwave-params.mjs`.
- Parameters 128 and up use link bank 83. MWAVE 1.3 ignores it, so both versions link.
- CA-72 and DW-303 are GPL-3.0. Synth3 is Apache-2.0, so their code stays out unless the owner chooses to change the licence.
- `iOS-synth` was an empty repository on 2027-01-02.
- StompFlow web sends link messages only when the device's name contains MWAVE or the person says so. Otherwise it sends drum clock only.
- MWAVE names its open scene only when it changes, or first in its answer to "send me everything". An app must know it before it writes pattern steps; never assume scene A (2027-01-02).

## Open
- Nothing has been tested on a physical FM-1.
- StompFlow web's FM-1 link was merged on 2027-01-02, before a test on a physical FM-1. Synth2 and StompFlow Synth have open pull requests.
- MWAVE 1.4 fits the FM-1's memory. It is not known whether nine pedals fit the FM-1's processor time. The simulator does not measure that.
- StompFlow Synth has native MIDI modules, but the FM-1 link has not run on a phone. That needs a development build.
- The phone apps of the StompFlow pedalboard still need native MIDI modules.
