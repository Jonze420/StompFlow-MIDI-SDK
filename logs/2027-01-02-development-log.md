# Development Log: 2027-01-02

**Branch:** `claude/magical-mendel-j0wjat`, started from `875a193`
**Work type:** Synth3 app, MWAVE 1.4 for the FM-1, companion packages

## Added
- **StompFlow Synth3** (`apps/stompflow-synth3/stompflow-synth3.html`): the MWAVE engine with the look and pages of the original StompFlow. Nine pedals that can be added, removed and reordered.
- **MIDI in Synth3:** USB with several inputs at once, Bluetooth, MWAVE Link, a mode for other MIDI gear, clock in and out.
- **MWAVE 1.4 source for the FM-1:** the same nine pedals, with pages for each. Older saves are read.
- **Companion packages:** `mwave-link`, `ble-midi`, `transport-web-midi`.
- `MEMORY.md`, `docs/companion-integration.md`, `pnpm-lock.yaml`, and a workflow that compiles the firmware.

## Pictures
![Forge](../docs/images/2027-01-02/synth3-desktop-forge.png)
![Synth](../docs/images/2027-01-02/synth3-desktop-synth.png)
![Drums](../docs/images/2027-01-02/synth3-desktop-drums.png)
![MIDI settings](../docs/images/2027-01-02/synth3-desktop-settings.png)
![Phone](../docs/images/2027-01-02/synth3-phone.png)
![FM-1 simulator](../docs/images/2027-01-02/fm1-simulator.png)
![FM-1 simulator, new pedal pages](../docs/images/2027-01-02/fm1-simulator-pedals.png)

## Found and fixed
- Pedal knobs were blank on the device screen: page items were 8-bit, and the new parameters are numbered past 127.

## Checks
| Check | Outcome |
|---|---|
| `pnpm install`, `pnpm typecheck`, `pnpm test` | Passed, 9 tests |
| Engine test at 44.1 and 48 kHz | Passed |
| Synth3 page in Chromium, stand-in MIDI ports | Passed |
| MWAVE 1.4 in fm1-base's simulator, `basic.txt` and `pedals.txt` | Passed |
| Synth3 linked to MWAVE 1.3 and 1.4 in the simulator | Passed |
| `mwave-link` package against MWAVE 1.4 in the simulator | Passed |
| `.fwsc` for the FM-1, compiled by GitHub Actions at `73ad0aa` | Passed, [run 53258404821](https://github.com/Jonze420/StompFlow-MIDI-SDK/actions/runs/53258404821). Development build, 617,792 bytes, SHA-256 `ce465738aaf1ad6473fff4a6b5ba0b478f390ac7f17e9c8b51fdbe90c9d77804` |
| FM-1 memory, from that build | Fits: RAM 59,100 of 98,304 bytes, pool 293,508 of 344,064 |
| "Validate SDK" workflow | Not run: it starts only for `main` and pull requests |

## Evidence
- **UNVERIFIED:** everything on a physical FM-1, real USB and Bluetooth, and iOS and Android.
- **UNVERIFIED:** whether nine pedals at once fit the FM-1's processor time.
- **INFERENCE:** MWAVE 1.3 and 1.4 link with each other because 1.3 ignores bank 83. This held in the simulator.

## Next
1. Test on a physical FM-1, starting with processor load.
2. Add the packages to StompFlow web, after authorization.
3. Native MIDI modules for Android, then iOS.

---

## Second entry: FM-1 support in StompFlow web

**Authorized by the owner.** Repository `Jonze420/stompflow-original`, branch [`claude/fm1-companion`](https://github.com/Jonze420/stompflow-original/tree/claude/fm1-companion), commit `751458d`, started from `96d0f9f`. Not merged or deployed by this work.

### Added
- **StompFlow web:** an FM-1 & MIDI page. With MWAVE, the pedals, drum pattern, tempo, Play and Stop go both ways. Other MIDI gear gets drum clock only.
- **SDK:** `transport-web-bluetooth`, and `encodeLinkEnd` in `mwave-link`. Packed packages now contain their compiled files.

![FM-1 page](../docs/images/2027-01-02/stompflow-web-fm1.png)
![The FM-1's board in StompFlow](../docs/images/2027-01-02/stompflow-web-board.png)

### Checks
| Check | Outcome |
|---|---|
| SDK: `pnpm typecheck`, `pnpm test` | Passed, 10 tests |
| StompFlow web: `npm ci`, `npm run build`, `npm test` | Passed, 7 tests |
| StompFlow web in Chromium with MWAVE 1.4 in the simulator | Passed |
| StompFlow web: `npm run lint` | 2 errors, both there before this work |
| StompFlow web: `npm run typecheck` | Failed before this work; not run again |

### Evidence
- **UNVERIFIED:** a physical FM-1, real USB and Bluetooth connections, and clock timing by ear.
- **SOURCE:** the simulator does not log clock ticks, so the page test adds them itself.

### Next
1. Review and merge the StompFlow web branch.
2. Test it with a physical FM-1.

---

## Third entry: FM-1 support in StompFlow Synth

**Authorized by the owner.** Repository `Jonze420/TeensyApp`, branch [`claude/fm1-companion`](https://github.com/Jonze420/TeensyApp/tree/claude/fm1-companion), commit `80f55c6`, started from `8905d28`. Not merged, and no store or cloud build was made. StompFlow web's branch is now [pull request 1](https://github.com/Jonze420/stompflow-original/pull/1), open.

### Added
- **FM-1 Link panel:** with MWAVE, the sound, four pedals, lead and drum steps, tempo, swing, Play and Stop go both ways. Other MIDI gear gets ordinary MIDI.
- **Fixed for all gear in that app:** the first step follows the first external clock, and Bluetooth MIDI running status without a timestamp is read.

![FM-1 Link, desktop](../docs/images/2027-01-02/synth-fm1-desktop.png)
![FM-1 Link, phone size](../docs/images/2027-01-02/synth-fm1-phone.png)

### Checks
| Check | Outcome |
|---|---|
| `pnpm typecheck` | Passed |
| `test:midi`, `test:audio`, `test:loopz`, `test:fm1` | Passed: 5, 14, 9 and 9 tests |
| Send and Get against MWAVE 1.4 in the simulator | Passed |
| `expo export` for web, iOS and Android | Bundles built |
| The web app in Chromium with stand-in MIDI ports | Passed |

### Evidence
- **UNVERIFIED:** a physical FM-1, real USB and Bluetooth connections, and any iPhone or Android device.

### Next
1. Development build of StompFlow Synth, tested on a phone with an FM-1.
2. Synth2 (`stompflow-synth2`), after authorization.

---

## Fourth entry: FM-1 support in Synth2, and the Synth3 logo

**Authorized by the owner.** Synth2: repository `Jonze420/stompflow-synth2`, branch [`claude/fm1-companion`](https://github.com/Jonze420/stompflow-synth2/tree/claude/fm1-companion), commit `ac24fa0`, started from `0a4364c`. Not merged or deployed. StompFlow Synth's branch is now [pull request 1](https://github.com/Jonze420/TeensyApp/pull/1), open.

### Added
- **Synth2, FM-1 Link panel:** with MWAVE, the sound, effects, modulation matrix, open pattern, six drum tracks, tempo, swing, Play and Stop go both ways. It works over USB and Bluetooth.
- **Synth2, other MIDI gear:** ordinary MIDI as before, plus clock, start and stop in both directions when switched on.
- **Synth3:** the owner's logo in the header, for dark and light, and as the page icon (commit `0e1dd98`).

![Synth2, desktop](../docs/images/2027-01-02/synth2-fm1-desktop.png)
![Synth2, phone size](../docs/images/2027-01-02/synth2-fm1-phone.png)
![Synth3 logo](../docs/images/2027-01-02/synth3-logo-desktop.png)

### Checks
| Check | Outcome |
|---|---|
| Synth2: `npm run lint`, `npm run build` | Passed |
| Synth2: `npm test`, with Send and Get against MWAVE 1.4 in the simulator | Passed, 9 tests |
| Synth2 in Chromium with stand-in MIDI and Bluetooth ports, and offline | Passed |
| Synth3: `tests/page.mjs` | Passed |

### Evidence
- **UNVERIFIED:** a physical FM-1, real USB and Bluetooth connections, and clock timing by ear.
- **SOURCE:** the conversion of units follows `apps/stompflow-synth3/tools/jamflow.mjs`.
- **INFERENCE:** the same values do not sound identical on both, because the two synths are built differently.

### Next
1. Test the three app branches with a physical FM-1 that runs MWAVE.
2. Review and merge them, after authorization.

---

## Fifth entry: review findings on the app pull requests

Synth2's branch is now [pull request 1](https://github.com/Jonze420/stompflow-synth2/pull/1), open. The automated review of StompFlow Synth's pull request had three findings. All were right and are fixed.

- **A failed write was reported as sent.** Send now stops and says so, in all three apps. `transport-web-bluetooth` 0.1.1 adds `onSendError`, because it dropped such messages silently.
- **An effect switched on before the FM-1's pedal order is known** can stay silent there. StompFlow Synth and Synth2 now say so. StompFlow web sends the slot with the pedal and was not affected.
- **LFO waveform from the FM-1** now also reaches notes that are already sounding in StompFlow Synth.

### Checks
| Check | Outcome |
|---|---|
| SDK: `pnpm typecheck`, `pnpm test` | Passed, 11 tests |
| Synth2: lint, build, `npm test`, browser test | Passed, 11 tests |
| StompFlow web: build, `npm test`, browser test | Passed, 8 tests |
| StompFlow web: lint | The same 2 errors as before this work |
| StompFlow Synth: typecheck, `test:midi`, `test:audio`, `test:loopz`, `test:fm1`, browser test | Passed: 5, 14, 9 and 11 tests |

**UNVERIFIED:** a physical FM-1, and real USB and Bluetooth connections.

---

## Sixth entry: second round of review findings

Nine findings, five on Synth2 and four on StompFlow Synth. One was already answered by the fifth entry. The other eight were right and are fixed, also in the other apps where the same problem existed.

- **Scene (all three apps).** Send assumed scene A. It now asks MWAVE for everything, reads the scene, which comes first in the answer, ignores the rest and replaces that scene. While the scene is unknown, pattern changes wait for Get or Send. MWAVE has no message that asks for the scene alone.
- **Found while testing (all three apps).** A change within about 60 ms of a scene change could carry the old pattern into the new scene.
- **Get during Send (all three apps)** ends that Send, which is no longer reported as complete.
- **Continue (Synth2, StompFlow web)** goes on where Stop was, or at the song position. StompFlow Synth still ignores Continue.
- **Play on a device before Start Engine (Synth2)** now joins in once the engine runs.
- **DX7 patches over Bluetooth (Synth2)** are no longer called sent. The Bluetooth package does not carry SysEx.
- **Notes sent before the link starts (StompFlow Synth, Synth2)** still get their note-off.
- **Osc Mix and mute (StompFlow Synth).** One oscillator changed on the FM-1 moves Osc Mix. A muted track is sent as steps that are off, and a step switched on there unmutes it.

### Checks
| Check | Outcome |
|---|---|
| Synth2: lint, build, `npm test`, browser test | Passed, 15 tests |
| StompFlow web: build, `npm test`, browser test | Passed, 10 tests |
| StompFlow web: lint | The same 2 errors as before this work |
| StompFlow Synth: typecheck, `test:midi`, `test:audio`, `test:loopz`, `test:fm1`, browser test | Passed: 5, 14, 9 and 17 tests |
| StompFlow Synth: web, iOS and Android export | Passed |

The simulator runs of Synth2 and StompFlow Synth use scene B. The note-off fix has no test of its own.

**UNVERIFIED:** a physical FM-1, and real USB and Bluetooth connections.

---

## Seventh entry: StompFlow web merged

The owner merged [StompFlow web's pull request](https://github.com/Jonze420/stompflow-original/pull/1) into `main` (db9806f). The Cloudflare production build that followed succeeded. Synth2's and StompFlow Synth's pull requests are still open.

**UNVERIFIED:** the live page itself, a physical FM-1, and real USB and Bluetooth connections.

---

## Eighth entry: Synth2 merged

The owner merged [Synth2's pull request](https://github.com/Jonze420/stompflow-synth2/pull/1) into `main` (dd9846e). The Cloudflare build that followed succeeded. StompFlow Synth's pull request is still open.

**UNVERIFIED:** the live page itself, a physical FM-1, and real USB and Bluetooth connections.

---

## Ninth entry: StompFlow Synth merged

The owner merged [StompFlow Synth's pull request](https://github.com/Jonze420/TeensyApp/pull/1) into `main` (966d4ed). The FM-1 link is now in `main` of all three apps. No phone build was started.

**UNVERIFIED:** the app on a phone, a physical FM-1, and real USB and Bluetooth connections.

### Next
1. Test the three apps and MWAVE 1.4 with a physical FM-1.
2. Decide which Android ID StompFlow Synth keeps: its two `app.json` files differ.
