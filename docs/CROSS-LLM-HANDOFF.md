# Cross-LLM Project Handoff

**Updated:** 2027-01-02  
**Repository:** `Jonze420/StompFlow-MIDI-SDK`  
**Default branch:** `main`  
**Current SDK version:** `0.1.0`  
**Status:** Initial contracts and clock utilities exist; physical hardware support is not verified.

## Mission and scope
Create one shared MIDI SDK for:
1. StompFlow
2. StompFlow Synth / TeensyApp
3. Synth2

First target is the M-VAVE FM-1 running Groove OS. Later hardware targets may be added through isolated device profiles and drivers. Preserve offline-first behavior and consume the SDK as a pinned/versioned dependency.

## Update 2027-01-02
- **Branch:** `claude/magical-mendel-j0wjat`, started from `875a193`. Not merged.
- **Goal:** the MWAVE app for the FM-1, with companion support in StompFlow (web, iOS, Android) and Synth3.
- **Added:** `apps/stompflow-synth3`, three packages, `MEMORY.md`, `docs/companion-integration.md`, the lockfile and a firmware workflow.
- **Checked:** see `logs/2027-01-02-development-log.md`. All of it ran in simulators or with stand-in ports. Hardware is UNVERIFIED.
- **Blocked:** a physical FM-1 test. The JieLi compiler host was not reachable from the development container, so GitHub Actions compiles the firmware. It passed: [run 53258404821](https://github.com/Jonze420/StompFlow-MIDI-SDK/actions/runs/53258404821).
- **Next:** 1. Test on an FM-1 using `docs/hardware-test-plan.md`. 2. Review and merge StompFlow web's branch [`claude/fm1-companion`](https://github.com/Jonze420/stompflow-original/tree/claude/fm1-companion) (authorized and built 2027-01-02). 3. StompFlow Synth (`TeensyApp`), branch [`claude/fm1-companion`](https://github.com/Jonze420/TeensyApp/tree/claude/fm1-companion) (authorized and built 2027-01-02): make a development build, test on a phone, then merge. 4. Synth2, branch [`claude/fm1-companion`](https://github.com/Jonze420/stompflow-synth2/tree/claude/fm1-companion) (authorized and built 2027-01-02): test with an FM-1, then merge.
- **Do not:** merge, publish, change consumer apps, or send MWAVE Link to Groove OS.

## Repository baseline

Existing areas confirmed in the repository at handoff preparation:
- `packages/midi-core`: transport-independent MIDI types and interfaces.
- `packages/midi-clock`: MIDI realtime message and clock helpers; 24 timing-clock pulses per quarter note.
- `packages/driver-mwave-fm1`: conservative FM-1 identity/capability profile.
- `tests/midi-clock.test.mjs`: deterministic clock utility tests.
- `docs/architecture.md`
- `docs/fm1-implementation.md`
- `docs/hardware-test-plan.md`
- `docs/application-integration.md`
- `.github/workflows/validate.yml`

## Evidence snapshot

| Item | Status | Notes |
|---|---|---|
| Shared SDK repository and initial workspace | VERIFIED | Files fetched from GitHub main during handoff preparation. |
| Core MIDI contracts | SOURCE / INFERENCE | Code exists; review exact contract before extending. |
| MIDI clock helpers and tests | SOURCE | Test source exists; this handoff has not executed tests. |
| FM-1 device profile | UNVERIFIED | Conservative identity/capability matching only; no physical FM-1 validation. |
| Groove OS MIDI behavior | UNVERIFIED | No authoritative protocol map or captured hardware evidence recorded. |
| Native USB MIDI adapter | TODO | Not implemented. |
| BLE-MIDI adapter | TODO | Packet format done in `packages/ble-midi`; no native connection yet. |
| Web Bluetooth adapter | UNVERIFIED | `packages/transport-web-bluetooth`; tested with a stand-in device. |
| Web MIDI adapter | UNVERIFIED | `packages/transport-web-midi`; tested with stand-in ports. |
| Hardware Test Lab app | TODO | Planned only; no app implementation yet. |
| Android/iOS physical testing | TODO | No successful hardware test evidence recorded. |
| CI status | UNVERIFIED | Prior lookup returned no run for the inspected test commit. Do not claim CI passed. |
| Lockfile | SOURCE | `pnpm-lock.yaml` added 2027-01-02. |
| Production app integrations | UNVERIFIED | StompFlow web, StompFlow Synth and Synth2, each on an unmerged branch. |

## Engineering decisions
- Core API remains transport-independent.
- Transport adapters own OS-specific discovery, permissions, connection lifecycle, and byte/message I/O.
- Device drivers describe capabilities; they do not own platform connection lifecycle.
- No guessed CC map, Program Change behavior, SysEx, track/channel mapping, or remote parameter feedback.
- USB and BLE results must be recorded separately.
- MIDI control connectivity is not audio capture; audio requires a separate interface/path.
- Native modules require compatible native builds. Expo Go is not an acceptance environment for custom native MIDI modules.
- Do not inspect, modify, flash, or redistribute Groove OS firmware. Use supported MIDI and file interchange.

## Recommended next sequence
1. Inspect current CI workflow, package manifests, TypeScript project references, and tests. Run install/typecheck/test and capture exact results.
2. Add the missing lockfile and make CI deterministic, if compatible with the current workspace.
3. Define transport adapter interfaces and device/port lifecycle tests using mocks.
4. Implement the Hardware Test Lab as a diagnostics shell that can consume adapters; do not label mocks as hardware tests.
5. Select Android native USB MIDI and BLE-MIDI implementation options only after checking current Expo SDK compatibility and licensing/maintenance.
6. Add Android development-build transport, explicit device selection, input/output monitor, Note On/Off test, disconnect/reconnect cleanup.
7. Test with physical FM-1 and record hardware revision, exact Groove OS version, Android device/OS, adapter version, date, test steps, raw logs, and outcome.
8. Add BLE-MIDI separately; then test MIDI clock, jitter, and latency.
9. Add iOS and desktop/browser adapters only with platform-specific acceptance evidence.
10. Publish a versioned SDK release before integrating into consumer applications.

## Cross-LLM operating protocol
Before work:
- Read `AGENTS.md`, this file, README, the relevant architecture/implementation docs, and latest dated log.
- Fetch latest main and identify the exact commit SHA.
- Confirm which files/subsystems are currently being changed by another agent.

During work:
- Do not assume prior model summaries are authoritative if repository content differs.
- Cite primary documentation for platform/API claims.
- Mark uncertain behavior UNVERIFIED or INFERENCE.
- Add tests and keep platform APIs out of core packages.

After work:
- Run and report exact checks.
- Commit to a focused branch and open a PR for substantive changes.
- Append a new dated log.
- Update this handoff if the baseline or next steps changed.

## Stop conditions
Stop and ask for user direction before:
- Changing application identifiers, signing, store release settings, or consumer app repositories.
- Introducing cloud/backend requirements or telemetry.
- Using firmware dumps, undocumented SysEx, or reverse-engineering procedures.
- Publishing a package or releasing a production app.
- Merging a PR or deploying.
