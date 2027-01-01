# M-VAVE FM-1 Driver — Implementation Plan

## Scope

First hardware target: M-VAVE FM-1 running Groove OS. The driver describes the FM-1 as a MIDI device and maps only behaviors confirmed by documentation or physical tests.

## Initial profile

- Device family: M-VAVE FM-1.
- Firmware: Groove OS; record exact version during each test.
- Candidate transports: USB MIDI and BLE-MIDI.
- Musical interface: standard MIDI channel messages, subject to test.
- Groovebox structure: eight tracks/scenes are product concepts; do not assume a one-to-one mapping to MIDI channels until verified.

## Milestones

1. Identify USB MIDI endpoints and stable device identifiers.
2. Connect and enumerate input/output ports.
3. Send Note On/Off on a controlled test channel; verify audible response.
4. Receive and log MIDI input.
5. Test CC and Program Change with a known patch and documented mapping.
6. Test MIDI Clock, Start, Continue, and Stop; measure stability.
7. Repeat connection and message tests over BLE-MIDI.
8. Investigate SysEx only from an authoritative specification or captured, user-authorized device exchange.
9. Record results with hardware revision, Groove OS version, host OS, transport, and test evidence.

## Driver behavior

The first release should expose a capability profile and delegate byte/message I/O to a transport adapter. Do not hard-code assumed CC numbers, program numbering, SysEx commands, or audio behavior.

## Out of scope for v0.1

- Firmware flashing or firmware modification.
- Groove OS project-file parsing.
- Proprietary preset conversion.
- Audio streaming over MIDI.
- Unsupported remote parameter feedback.

## Acceptance criteria

- Connect/disconnect lifecycle is deterministic.
- Input and output are explicitly selected and observable.
- Note On/Off tests pass without stuck notes.
- Unsupported features are reported as unsupported, not silently emulated.
- USB and BLE test results are separate.
- No cloud service is required for local operation.
