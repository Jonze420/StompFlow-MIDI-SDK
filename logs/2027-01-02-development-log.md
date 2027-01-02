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
| `.fwsc` for the FM-1 | NOT BUILT here: BLOCKED, the JieLi compiler host is not reachable from the container |
| GitHub Actions | Not run when this was written |

## Evidence
- **UNVERIFIED:** everything on a physical FM-1, real USB and Bluetooth, and iOS and Android.
- **UNVERIFIED:** whether nine pedals at once fit the FM-1's processor time.
- **INFERENCE:** MWAVE 1.3 and 1.4 link with each other because 1.3 ignores bank 83. This held in the simulator.

## Next
1. Read the firmware workflow's result.
2. Test on a physical FM-1, starting with processor load.
3. Add the packages to StompFlow web, after authorization.
4. Native MIDI modules for Android, then iOS.
