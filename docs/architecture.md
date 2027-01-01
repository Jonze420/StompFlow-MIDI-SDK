# Architecture

## Design

Applications depend on transport-independent contracts in `@stompflow/midi-core`. Platform adapters implement those contracts for Web MIDI, native USB MIDI, and BLE-MIDI. Device drivers describe device-specific capabilities and behavior without owning the operating-system connection lifecycle.

```text
StompFlow / Synth / Synth2
          |
     Shared SDK API
          |
   Device + MIDI Core
      /    |     \
   USB    BLE    Web MIDI
      \    |     /
       FM-1 Driver
          |
   M-VAVE FM-1 / Groove OS
```

## Package responsibilities

- **midi-core:** MIDI channel messages, ports, transport contract, device identity, capabilities.
- **midi-clock:** MIDI Timing Clock (24 pulses per quarter note), Start, Continue, Stop, tempo helpers.
- **driver-mwave-fm1:** FM-1 profile and capability contract. It must not claim undocumented SysEx, feedback, or parameter semantics.
- **platform adapters:** Native and browser-specific I/O. They are separate packages so unsupported environments do not break core imports.

## Runtime boundaries

- Web MIDI is browser-dependent and generally requires a secure context and user permission.
- Android USB MIDI and BLE-MIDI require native platform integration and device/permission testing.
- iOS BLE-MIDI and USB MIDI require appropriate CoreMIDI / accessory or class-compliant routing support.
- Expo Go is not a reliable target for custom native MIDI modules; use an Expo development build.
- MIDI carries control and performance data, not the FM-1 audio signal.

## Reliability

Use explicit connect/disconnect lifecycle, cancellation, input subscription cleanup, port identity checks, and bounded message queues. Do not silently reconnect to a different device with the same display name. Expose transport diagnostics to the Hardware Test Lab.

## Evidence labels

- VERIFIED: reproduced on physical target and recorded with device/firmware details.
- SOURCE: supported by primary documentation.
- INFERENCE: engineering conclusion not yet reproduced.
- UNVERIFIED: needs documentation or hardware test.
- BLOCKED: cannot proceed until a dependency is resolved.
- TODO: planned work.
