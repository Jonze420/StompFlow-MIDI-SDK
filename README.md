# StompFlow MIDI SDK

Shared MIDI SDK and hardware integration framework for StompFlow Studios.

**First hardware target:** M-VAVE FM-1 running Groove OS.

![StompFlow Synth3](docs/images/2027-01-02/synth3-desktop-forge.png)

## Goals

- Provide one reusable MIDI architecture for StompFlow, StompFlow Synth / TeensyApp, and Synth2.
- Start with a carefully scoped FM-1 device profile and driver.
- Support USB MIDI, BLE-MIDI, and Web MIDI through platform adapters.
- Share MIDI routing, clock, controller mapping, device diagnostics, and preset metadata.
- Remain offline-first; no cloud account or backend is required for local hardware communication.

## Repository status

This repository is the initial architecture and SDK foundation. Hardware-specific behavior is not considered verified until tested against a physical FM-1 running the documented Groove OS version.

| Area | Status |
|---|---|
| Initiative and architecture | APPROVED |
| Shared SDK foundation | IN PROGRESS |
| FM-1 protocol verification | TODO |
| USB MIDI hardware test | TODO |
| BLE-MIDI hardware test | TODO |
| StompFlow integration | TODO |
| Synth / TeensyApp integration | UNVERIFIED: built on an unmerged branch, not tried on a phone or FM-1 |
| Synth2 integration | UNVERIFIED: built on an unmerged branch, not tried with an FM-1 |
| Synth3 and MWAVE 1.4 for the FM-1 | IN PROGRESS, simulator-tested only |
| Web MIDI adapter, MWAVE Link, Bluetooth MIDI packets | IMPLEMENTED, UNVERIFIED on hardware |

## Workspace

- `packages/midi-core` — transport-independent MIDI types, messages, and interfaces.
- `packages/driver-mwave-fm1` — FM-1 device profile and driver capability contract.
- `packages/midi-clock` — shared MIDI clock utilities.
- `docs/architecture.md` — system architecture and boundaries.
- `docs/fm1-implementation.md` — first hardware driver plan.
- `docs/hardware-test-plan.md` — verification checklist.
- `packages/mwave-link`, `packages/ble-midi`, `packages/transport-web-midi`, `packages/transport-web-bluetooth` — companion support for the StompFlow apps. See `docs/companion-integration.md`.
- `apps/stompflow-synth3` — StompFlow Synth3 and the MWAVE firmware for the FM-1.
- `apps/hardware-test-lab` — planned diagnostics application.

## Development

Requires Node.js 20+ and pnpm 9+.

```sh
pnpm install
pnpm typecheck
pnpm test
```

The initial packages intentionally contain contracts and utilities, not a claim of working native USB/Bluetooth transport. Native adapters will be implemented and tested per platform in dedicated development builds.

## Engineering guardrails

1. GitHub is the version-controlled source of truth.
2. Keep hardware I/O behind transport interfaces; never couple the core to a specific OS API.
3. Do not assume Expo Go supports native USB MIDI or BLE-MIDI.
4. Verify Android and iOS separately with real hardware.
5. MIDI connectivity is not audio capture. External audio requires a separate audio interface or recording path.
6. Mark findings VERIFIED, SOURCE, INFERENCE, UNVERIFIED, BLOCKED, or TODO.
7. Do not copy, modify, decompile, or redistribute Groove OS firmware. Integrate through supported MIDI and file interchange.
8. Preserve each application's identity and release pipeline; consume this SDK as a versioned dependency.

## First milestone

Establish the FM-1 protocol profile, test USB MIDI connectivity, validate note and controller messages, then verify BLE-MIDI and clock behavior. See [FM-1 implementation plan](docs/fm1-implementation.md).
