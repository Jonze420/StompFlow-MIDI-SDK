# Cross-LLM Project Handoff

**Updated:** 2027-01-01  
**Repository:** `Jonze420/StompFlow-MIDI-SDK`  
**Default branch:** `main`  
**Implementation branch:** `feat/android-usb-midi-hardware-lab`  
**Pull request:** [#1](https://github.com/Jonze420/StompFlow-MIDI-SDK/pull/1) — open, not merged  
**SDK version:** `0.1.0`  
**Scope:** Android USB MIDI 1.0 transport and Expo Hardware Test Lab.

## Mission
Build one offline-first MIDI SDK for StompFlow, StompFlow Synth / TeensyApp, and Synth2. First target is M-VAVE FM-1 running Groove OS.

## Implementation added on feature branch
- `packages/transport-android-usb`: standalone Expo native module plus TypeScript `MidiTransport` adapter.
- Native side uses Android `android.media.midi.MidiManager` to enumerate USB MIDI devices, open ports, forward device-output MIDI events, send to device-input ports, and close resources on disconnect/removal.
- `apps/hardware-test-lab`: Expo SDK 58 development app for scanning/selecting devices, connecting, inspecting ports, monitoring input, sending a controlled Note On/Off test, and reviewing in-memory logs.
- `tests/android-usb-midi.test.mjs`: mock bridge tests for adapter mapping, events, and connect/send/disconnect calls.
- `docs/android-usb-midi.md` and `docs/hardware-test-lab.md`: architecture and physical acceptance procedures.

## Evidence snapshot
| Item | Status | Notes |
|---|---|---|
| Android MIDI API selection | SOURCE | Public Android `android.media.midi` API supports USB MIDI and MIDI input/output ports. |
| Expo native module architecture | SOURCE | Standalone Expo modules are intended for reusable native code across multiple apps. |
| Feature branch and source files | VERIFIED | Branch and files are present on GitHub; PR #1 is open and not merged. |
| TypeScript adapter tests | UNVERIFIED | Test source added; not executed in this environment. No GitHub Actions run was returned for the latest inspected PR head. |
| Kotlin/Gradle compilation | UNVERIFIED | Not built. |
| Expo prebuild / Android dev build | UNVERIFIED | Not run. |
| Physical USB MIDI enumeration | TODO | Requires Android host device and USB MIDI hardware. |
| M-VAVE FM-1 / Groove OS behavior | UNVERIFIED | No physical FM-1 test or protocol mapping evidence yet. |
| Audio capture | OUT OF SCOPE | MIDI transport does not capture audio. |

## Implementation notes
- Android MIDI device IDs are runtime-only; do not persist them.
- Device input ports map to SDK app outputs; device output ports map to SDK app inputs.
- MIDI data callbacks can contain partial or multiple MIDI messages; preserve raw byte chunks.
- This first adapter filters to USB MIDI 1.0 devices; BLE-MIDI and UMP/MIDI 2.0 are separate future work.
- No undocumented CC maps, Program Change semantics, SysEx, track/channel assumptions, or audio behavior.
- Expo SDK 58 uses React Native 0.88 / React 19.3; the Hardware Test Lab package is aligned to these versions.
- Rebuild the native app after changes to Kotlin or Expo module configuration. Expo Go cannot load this custom native module.

## Next actions
1. Resolve PR #1 validation status; the current workflow lookup returned no run/status for the latest branch commit. Run checks in a real checkout if Actions remains unavailable.
2. Run pnpm install in a real checkout and commit the generated lockfile.
3. Run pnpm typecheck and pnpm test; fix all failures.
4. Run Expo prebuild and compile/install the Android development build.
5. Confirm USB MIDI feature support and test a known class-compliant USB MIDI device.
6. Test physical FM-1: enumerate, inspect ports, monitor incoming bytes, send Note On/Off, disconnect/reconnect.
7. Record device revision, exact Groove OS version, Android model/build, cable/OTG adapter, SDK commit, raw messages, audible result, and logcat.
8. Add exportable diagnostic report and regression coverage for hotplug/repeated connections.
9. Only after USB validation, implement BLE-MIDI separately.

## Guardrails
No consumer app repository, application ID, signing configuration, store release pipeline, or Groove OS firmware was modified. Do not merge, publish a package, or deploy without explicit user authorization.
