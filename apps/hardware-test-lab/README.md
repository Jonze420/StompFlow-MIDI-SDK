# StompFlow Hardware Test Lab

Android-first Expo development app for diagnosing class-compliant USB MIDI devices, beginning with the M-VAVE FM-1 running Groove OS.

## Important
This is a development/test application, not a production StompFlow release. It does not change any StompFlow, LOOPZ, Synth, or Synth2 application identifiers or release workflows.

## Requirements
- Android phone/tablet with USB host/OTG support.
- USB data cable and any required OTG adapter.
- M-VAVE FM-1 powered and running the Groove OS version being tested.
- Node.js 22.13+ and pnpm 9.15.0 (Expo SDK 58 requirement).
- Android Studio/SDK for a native development build.

## Install and build
From the repository root:

```sh
pnpm install
pnpm --filter @stompflow/hardware-test-lab exec expo install --fix
pnpm --filter @stompflow/hardware-test-lab typecheck
pnpm --filter @stompflow/hardware-test-lab android
```

The Expo native module must be included in the generated Android binary. A Metro reload or Expo Go session cannot add native Kotlin code to an already-installed app. Rebuild after changing Kotlin or Expo module configuration.

## Test sequence
1. Connect FM-1 to the Android device using a data-capable USB cable/OTG adapter.
2. Open the Hardware Test Lab and scan USB MIDI devices.
3. Select the device whose identity matches the FM-1. A name match is a candidate identification, not protocol verification.
4. Connect and inspect the hardware's input/output ports.
5. Start monitoring the hardware output port (the app's MIDI input).
6. Send the controlled Note On/Off test to the hardware input port (the app's MIDI output).
7. Confirm the result through the FM-1's own audio output or a separate audio capture path.
8. Disconnect/reconnect and repeat.

## Evidence to capture
Record date, FM-1 hardware revision, exact Groove OS version, Android phone model and OS build, cable/OTG adapter, SDK commit, detected device properties, port names/counts, raw MIDI bytes, test result, and any Android logcat output.

## Known limitations
- Android implementation uses the public `android.media.midi` service for USB MIDI 1.0 devices. It does not manually parse raw USB endpoints.
- Only USB MIDI devices are listed in this adapter; BLE-MIDI is a separate future transport.
- The app currently tests a basic Note On/Off path and monitors incoming raw MIDI byte chunks.
- It does not assert FM-1 CC maps, Program Change semantics, SysEx, track/channel mapping, or audio capture.
- Device port indices are runtime identifiers and must not be persisted across disconnects.
- Physical hardware test has not yet been performed by the implementation agent.
