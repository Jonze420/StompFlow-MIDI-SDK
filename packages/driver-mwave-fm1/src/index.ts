import type {
  MidiDeviceCapabilities,
  MidiDeviceDriver,
  MidiDeviceInfo,
} from "@stompflow/midi-core";

/**
 * Conservative profile: capability flags describe the intended standard-MIDI
 * integration surface. Confirm each capability against a physical FM-1 and
 * the installed Groove OS version before treating it as VERIFIED.
 */
export const FM1_CAPABILITIES: Readonly<MidiDeviceCapabilities> = {
  midiInput: true,
  midiOutput: true,
  clock: true,
  noteMessages: true,
  controlChange: true,
  programChange: true,
  systemExclusive: "unknown",
};

export const fm1Driver: MidiDeviceDriver = {
  id: "mwave.fm1",
  displayName: "M-VAVE FM-1 (Groove OS)",
  supports(device: MidiDeviceInfo): boolean {
    const haystack = [device.name, device.manufacturer ?? ""].join(" ").toLowerCase();
    return haystack.includes("fm-1") || haystack.includes("fm1") ||
      (haystack.includes("m-vave") && haystack.includes("fm"));
  },
  getCapabilities(): Readonly<MidiDeviceCapabilities> {
    return FM1_CAPABILITIES;
  },
};
