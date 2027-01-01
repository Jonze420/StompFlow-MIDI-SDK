# Android USB MIDI Transport

## Implementation choice
Use Android's public `android.media.midi` API rather than manually speaking USB endpoint packets. Android's MIDI service enumerates MIDI devices and provides MIDI input/output ports. This keeps USB-MIDI packet framing inside the OS and exposes MIDI 1.0 byte streams to the SDK.

Primary references:
- [Android MIDI package](https://developer.android.com/reference/android/media/midi/package-summary)
- [Android MidiManager](https://developer.android.com/reference/android/media/midi/MidiManager)
- [Android USB host overview](https://developer.android.com/develop/connectivity/usb/host)
- [Expo standalone native modules](https://docs.expo.dev/more/create-expo-module/)

## Direction mapping
Android port direction is from the peripheral's point of view:
- Device input port: the peripheral receives; SDK exposes this as app output.
- Device output port: the peripheral sends; SDK exposes this as app input.

The adapter intentionally maps this at the platform boundary.

## Lifecycle
- Enumerate USB MIDI devices through MidiManager.
- Open a selected device asynchronously.
- Open each device input port for app-to-device messages.
- Open each device output port and attach a MidiReceiver for device-to-app messages.
- On device removal, close ports and device handles and emit a removal event.
- Explicit disconnect releases all port/device resources.
- IDs are runtime Android MIDI IDs; consumers must not persist them as durable hardware identities.

## Expo integration
This is a standalone Expo native module in a workspace package because the SDK is shared across multiple apps. Consumers must include the package in their native development/production builds. Expo Go is not supported as a hardware validation environment. The module currently uses the Expo Modules API v1 DSL to avoid relying on the SDK 59+ beta API.

## Limitations / evidence
- USB MIDI 1.0 only in this initial adapter; UMP/MIDI 2.0 is not implemented.
- No vendor/product ID allowlist is assumed for the FM-1.
- No proprietary protocol semantics are encoded.
- Native code is implemented but has not yet been compiled on Android or tested with a physical FM-1. Status: UNVERIFIED.
- USB host hardware capability and the Android MIDI service must be available on the target device.
