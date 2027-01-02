import type { MidiDeviceInfo, MidiInput, MidiMessage, MidiOutput, MidiPortInfo, MidiTransport } from "@stompflow/midi-core";

/**
 * Web MIDI for browsers that have it. The app calls `open` after a click, so the permission prompt is expected.
 * Web MIDI lists ports, not devices: ports that share a maker and a name are shown as one device.
 */
export class WebMidiTransport implements MidiTransport {
  readonly kind = "web" as const;
  private constructor(private readonly access: MIDIAccess) {}

  static async open(nav: Pick<Navigator, "requestMIDIAccess"> = navigator): Promise<WebMidiTransport> {
    if (typeof nav.requestMIDIAccess !== "function") throw new Error("This browser has no Web MIDI");
    return new WebMidiTransport(await nav.requestMIDIAccess({ sysex: false }));
  }

  /** Called when a device is plugged in or removed. Returns a function that stops it. */
  onChange(listener: () => void): () => void {
    this.access.addEventListener("statechange", listener);
    return () => this.access.removeEventListener("statechange", listener);
  }

  async listDevices(): Promise<readonly MidiDeviceInfo[]> {
    const found = new Map<string, MidiDeviceInfo>();
    for (const p of this.ports()) {
      const id = deviceId(p);
      if (!found.has(id)) found.set(id, { id, name: p.name ?? "MIDI device", transport: "web", ...(p.manufacturer ? { manufacturer: p.manufacturer } : {}), ...(p.version ? { version: p.version } : {}) });
    }
    return [...found.values()];
  }

  async listInputs(id?: string): Promise<readonly MidiInput[]> {
    return [...this.access.inputs.values()].filter((p) => live(p) && (id === undefined || deviceId(p) === id)).map((port) => ({
      info: info(port, "input"),
      onMessage(listener: (message: MidiMessage) => void): () => void {
        const on = (e: Event): void => {
          const { data } = e as MIDIMessageEvent;
          if (data) listener({ data: Uint8Array.from(data), timestamp: e.timeStamp });
        };
        port.addEventListener("midimessage", on);
        void port.open().catch(() => undefined); /* addEventListener, unlike onmidimessage, does not open the port */
        return () => port.removeEventListener("midimessage", on);
      },
    }));
  }

  async listOutputs(id?: string): Promise<readonly MidiOutput[]> {
    return [...this.access.outputs.values()].filter((p) => live(p) && (id === undefined || deviceId(p) === id)).map((port) => ({
      info: info(port, "output"),
      send: ({ data, timestamp }: MidiMessage): void => (timestamp === undefined ? port.send(data) : port.send(data, timestamp)),
    }));
  }

  async connect(id: string): Promise<void> {
    const ports = this.ports().filter((p) => deviceId(p) === id);
    if (!ports.length) throw new Error("That MIDI device is not connected");
    await Promise.all(ports.map((p) => p.open()));
  }

  async disconnect(id: string): Promise<void> {
    await Promise.all(this.ports().filter((p) => deviceId(p) === id).map((p) => p.close()));
  }

  private ports(): MIDIPort[] {
    return [...this.access.inputs.values(), ...this.access.outputs.values()].filter(live);
  }
}

const live = (p: MIDIPort): boolean => p.state !== "disconnected";
const deviceId = (p: MIDIPort): string => `${p.manufacturer ?? ""}|${p.name ?? p.id}`;
const info = (p: MIDIPort, direction: MidiPortInfo["direction"]): MidiPortInfo => ({ id: p.id, name: p.name ?? p.id, direction, deviceId: deviceId(p) });
