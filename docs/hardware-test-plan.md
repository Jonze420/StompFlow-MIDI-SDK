# Hardware Test Plan

Record each run in an issue or test report with date, tester, FM-1 hardware revision, Groove OS version, host OS/device, adapter version, and transport.

## USB MIDI

- [ ] Device enumerates and exposes expected MIDI endpoints.
- [ ] User can select input and output explicitly.
- [ ] Note On / Note Off round-trip test succeeds.
- [ ] Disconnect during activity cleans up subscriptions and queues.
- [ ] Reconnect selects the intended device, not a similarly named device.
- [ ] Repeated connect/disconnect does not leak resources.

## BLE-MIDI

- [ ] FM-1 is discoverable and pairing/connection flow is documented.
- [ ] MIDI input and output are confirmed.
- [ ] Reconnection and permission behavior are tested.
- [ ] Latency and jitter are measured under representative load.
- [ ] Single-linked-device constraints, if any, are documented from current source or testing.

## MIDI behavior

- [ ] Note On / Note Off across supported channels.
- [ ] Velocity behavior.
- [ ] CC mapping verified against authoritative documentation or controlled test.
- [ ] Program Change numbering and behavior verified.
- [ ] Clock at multiple tempos.
- [ ] Start / Continue / Stop.
- [ ] SysEx only if an authoritative format and safe test procedure exist.

## Platform matrix

| Platform | USB MIDI | BLE-MIDI | Status |
|---|---|---|---|
| Android | TODO | TODO | UNVERIFIED |
| iOS | TODO | TODO | UNVERIFIED |
| Desktop browser | TODO | Browser-dependent | UNVERIFIED |
| Desktop native | TODO | TODO | UNVERIFIED |

## Evidence policy

A successful simulator build, Expo Go session, or browser mock is not hardware verification. Attach logs and describe the physical device and connection path.
