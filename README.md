# StompFlow MIDI SDK

Shared MIDI SDK and hardware integration framework for StompFlow Studios.

**First hardware target:** M-VAVE FM-1 running Groove OS.

## Goals
- Provide one reusable MIDI architecture for StompFlow, StompFlow Synth / TeensyApp, and Synth2.
- Start with a carefully scoped FM-1 device profile and driver.
- Support USB MIDI, BLE-MIDI, and Web MIDI through platform adapters.
- Share MIDI routing, clock, controller mapping, device diagnostics, and preset metadata.
- Remain offline-first; no cloud account or backend is required for local hardware communication.

## Workspace
- `packages/midi-core` — transport-independent MIDI types and interfaces.
- `packages/midi-clock` — MIDI realtime clock helpers.
- `packages/driver-mwave-fm1` — conservative FM-1 profile.
- `packages/transport-android-usb` — Android USB MIDI 1.0 Expo native module and SDK adapter.
- `apps/hardware-test-lab` — Android-first Expo diagnostics app.
- `docs/` — architecture, hardware, integration, and validation plans.
- `logs/` — dated development history.

## Development
Requires Node.js 22.13+ for the Expo SDK 58 Hardware Test Lab and pnpm 9.15.0.

```sh
pnpm install
pnpm typecheck
pnpm test
```

For the native Android Hardware Test Lab, see [its README](apps/hardware-test-lab/README.md). The native Kotlin module must be included in an Expo development build; Expo Go is not supported.

## Engineering guardrails
1. GitHub is the version-controlled source of truth.
2. Keep hardware I/O behind transport interfaces; never couple core to OS APIs.
3. Do not assume Expo Go supports custom native MIDI modules.
4. Verify Android and iOS separately with real hardware.
5. MIDI connectivity is not audio capture.
6. Mark findings VERIFIED, SOURCE, INFERENCE, UNVERIFIED, BLOCKED, or TODO.
7. Do not copy, modify, decompile, or redistribute Groove OS firmware.
8. Preserve each application's identity and release pipeline; consume this SDK as a versioned dependency.

## Current evidence
The Android native adapter and Hardware Test Lab source are implemented on the feature branch. They have not yet been compiled or tested on a physical FM-1. See [cross-LLM handoff](docs/CROSS-LLM-HANDOFF.md).
