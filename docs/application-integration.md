# Application Integration Strategy

## Consumers

- StompFlow: external instrument routing, MIDI recording/sequencing, clock sync, and separate audio capture.
- StompFlow Synth / TeensyApp: keyboard performance, MIDI output, patch selection, and controller mapping.
- Synth2: external instrument management, sequencing, and hardware presets.

## Adoption rules

1. Integrate the SDK behind an application-level hardware service.
2. Keep the app UI independent of transport implementation.
3. Request permissions and connect only after explicit user action.
4. Persist user device preferences locally; never persist transient port handles.
5. Handle disconnects and app background/foreground transitions.
6. Pin a released SDK version in each app; do not copy source files between repos.
7. Add app-specific tests and hardware acceptance evidence before enabling the feature by default.

## Expo guidance

Native USB/BLE implementations must be supplied by compatible native modules and included in development/production builds. Confirm current Expo SDK compatibility before choosing a module. Expo Go should not be used as proof of native hardware support.
