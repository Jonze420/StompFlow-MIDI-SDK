export type MidiTransportKind = "usb" | "ble" | "web" | "virtual";

export interface MidiDeviceInfo {
  id: string;
  name: string;
  manufacturer?: string;
  version?: string;
  transport: MidiTransportKind;
}

export interface MidiPortInfo {
  id: string;
  name: string;
  direction: "input" | "output";
  deviceId?: string;
}

export interface MidiMessage {
  /** Raw MIDI bytes. SysEx framing and transport packetization belong to adapters. */
  data: Uint8Array;
  timestamp?: number;
}

export interface MidiInput {
  readonly info: MidiPortInfo;
  onMessage(listener: (message: MidiMessage) => void): () => void;
}

export interface MidiOutput {
  readonly info: MidiPortInfo;
  send(message: MidiMessage): void;
}

export interface MidiTransport {
  readonly kind: MidiTransportKind;
  listDevices(): Promise<readonly MidiDeviceInfo[]>;
  listInputs(deviceId?: string): Promise<readonly MidiInput[]>;
  listOutputs(deviceId?: string): Promise<readonly MidiOutput[]>;
  connect(deviceId: string): Promise<void>;
  disconnect(deviceId: string): Promise<void>;
}

export interface MidiDeviceDriver {
  readonly id: string;
  readonly displayName: string;
  supports(device: MidiDeviceInfo): boolean;
  getCapabilities(): Readonly<MidiDeviceCapabilities>;
}

export interface MidiDeviceCapabilities {
  midiInput: boolean;
  midiOutput: boolean;
  clock: boolean;
  noteMessages: boolean;
  controlChange: boolean;
  programChange: boolean;
  systemExclusive: "unknown" | "supported" | "unsupported";
}

export function isChannelMessage(message: MidiMessage): boolean {
  const status = message.data[0];
  return status !== undefined && status >= 0x80 && status <= 0xef;
}
