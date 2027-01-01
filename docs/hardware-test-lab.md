# Hardware Test Lab — Acceptance Plan

## Goal
Provide a repeatable Android development-build environment for USB MIDI diagnostics against the M-VAVE FM-1 / Groove OS.

## Initial features
- Enumerate currently connected USB MIDI devices.
- Display device name/manufacturer and port inventory.
- Explicitly select and connect one device.
- Monitor device output ports as app MIDI inputs.
- Send controlled messages to device input ports as app MIDI outputs.
- Log connection and message activity locally in memory.
- Disconnect and release native resources.

## Acceptance tests
- [ ] Android phone reports USB host capability.
- [ ] FM-1 appears in Android MIDI device enumeration.
- [ ] App permission/connection flow succeeds.
- [ ] Port count and names match Android MIDI service data.
- [ ] Incoming MIDI byte chunks appear in monitor.
- [ ] Note On / Note Off bytes are sent to selected device input port.
- [ ] No stuck note after Note Off.
- [ ] Device removal closes session and updates UI.
- [ ] Reconnect creates a fresh session without leaked ports.
- [ ] Repeated connect/disconnect works.
- [ ] Android logcat contains no unhandled module or port exceptions.

## Evidence record template
```text
Date/time:
SDK commit:
App build/version:
FM-1 hardware revision:
Groove OS version:
Android device/model:
Android OS/build:
USB cable / OTG adapter:
Detected USB MIDI device properties:
Input ports:
Output ports:
Incoming message sample:
Outgoing test message:
Audible result (separate from MIDI connectivity):
Disconnect/reconnect result:
Logcat attachment:
Evidence label: VERIFIED / UNVERIFIED / BLOCKED
```

Do not mark the FM-1 as verified until a physical device session with the above metadata and evidence is recorded.
