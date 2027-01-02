import { BLE_MIDI_CHARACTERISTIC, BLE_MIDI_SERVICE, packBleMidi, parseBleMidi } from "@stompflow/ble-midi";
import type { MidiDeviceInfo, MidiInput, MidiMessage, MidiOutput, MidiTransport } from "@stompflow/midi-core";

/* The parts of Web Bluetooth used here. TypeScript's DOM library does not include it. */
interface Characteristic extends EventTarget {
  readonly value?: DataView;
  startNotifications(): Promise<unknown>;
  writeValueWithoutResponse(data: Uint8Array): Promise<void>;
}
interface Server { getPrimaryService(id: string): Promise<{ getCharacteristic(id: string): Promise<Characteristic> }> }
interface Device extends EventTarget { readonly id: string; readonly name?: string; readonly gatt?: { connect(): Promise<Server>; disconnect(): void } }
export interface WebBluetooth { requestDevice(options: object): Promise<Device> }

interface Link { device: Device; ch: Characteristic | null; queue: MidiMessage[]; busy: boolean; mtu: number; listeners: Set<(m: MidiMessage) => void> }

/**
 * Bluetooth MIDI for browsers that have Web Bluetooth. Browsers open their own device picker, so call `requestDevice`
 * from a click; a device is known only after the person has picked it. Incoming messages carry the time of arrival.
 */
export class WebBluetoothMidiTransport implements MidiTransport {
  readonly kind = "ble" as const;
  private readonly links = new Map<string, Link>();
  private readonly changed = new Set<() => void>();
  private readonly failed = new Set<(id: string) => void>();

  constructor(private readonly bluetooth: WebBluetooth | undefined = (globalThis.navigator as { bluetooth?: WebBluetooth } | undefined)?.bluetooth) {}

  async requestDevice(): Promise<MidiDeviceInfo> {
    if (!this.bluetooth) throw new Error("This browser has no Web Bluetooth");
    const device = await this.bluetooth.requestDevice({ filters: [{ services: [BLE_MIDI_SERVICE] }] });
    if (!this.links.has(device.id)) {
      const link: Link = { device, ch: null, queue: [], busy: false, mtu: 180, listeners: new Set() };
      this.links.set(device.id, link);
      device.addEventListener("gattserverdisconnected", () => { link.ch = null; link.queue = []; this.changed.forEach((f) => f()); });
    }
    return describe(device);
  }

  /** Called when a device disconnects. Returns a function that stops it. */
  onChange(listener: () => void): () => void {
    this.changed.add(listener);
    return () => { this.changed.delete(listener); };
  }

  /** Called with the device's id when a message could not be written and was dropped. Returns a function that stops it. */
  onSendError(listener: (id: string) => void): () => void {
    this.failed.add(listener);
    return () => { this.failed.delete(listener); };
  }

  async connect(id: string): Promise<void> {
    const link = this.links.get(id);
    if (!link?.device.gatt) throw new Error("That Bluetooth device has not been picked");
    if (link.ch) return;
    const ch = await (await (await link.device.gatt.connect()).getPrimaryService(BLE_MIDI_SERVICE)).getCharacteristic(BLE_MIDI_CHARACTERISTIC);
    ch.addEventListener("characteristicvaluechanged", () => {
      const v = ch.value;
      if (!v || link.ch !== ch) return;
      const now = performance.now();
      for (const { data } of parseBleMidi(new Uint8Array(v.buffer, v.byteOffset, v.byteLength))) link.listeners.forEach((f) => f({ data, timestamp: now }));
    });
    await ch.startNotifications();
    link.ch = ch;
    link.mtu = 180;
  }

  async disconnect(id: string): Promise<void> {
    this.links.get(id)?.device.gatt?.disconnect();
  }

  async listDevices(): Promise<readonly MidiDeviceInfo[]> {
    return [...this.links.values()].map((l) => describe(l.device));
  }

  async listInputs(id?: string): Promise<readonly MidiInput[]> {
    return this.open(id).map((link) => ({
      info: { id: link.device.id, name: link.device.name ?? "Bluetooth MIDI", direction: "input" as const, deviceId: link.device.id },
      onMessage(listener: (message: MidiMessage) => void): () => void {
        link.listeners.add(listener);
        return () => { link.listeners.delete(listener); };
      },
    }));
  }

  /** `send` goes out at once: Bluetooth cannot hold a message until its timestamp. */
  async listOutputs(id?: string): Promise<readonly MidiOutput[]> {
    return this.open(id).map((link) => ({
      info: { id: link.device.id, name: link.device.name ?? "Bluetooth MIDI", direction: "output" as const, deviceId: link.device.id },
      send: (message: MidiMessage): void => { if (link.ch) { link.queue.push(message); void flush(link, () => this.failed.forEach((f) => f(link.device.id))); } },
    }));
  }

  private open(id?: string): Link[] {
    return [...this.links.values()].filter((l) => l.ch && (id === undefined || l.device.id === id));
  }
}

const describe = (d: Device): MidiDeviceInfo => ({ id: d.id, name: d.name ?? "Bluetooth MIDI", transport: "ble" });

async function flush(link: Link, lost: () => void): Promise<void> {
  if (link.busy) return;
  link.busy = true;
  try {
    await Promise.resolve(); /* let messages sent together share a packet */
    while (link.queue.length && link.ch) {
      const batch = link.queue.splice(0, 40);
      const packets = packBleMidi(batch, performance.now(), link.mtu);
      for (let i = 0; i < packets.length; i++) {
        const packet = packets[i];
        if (!packet || !link.ch) break;
        try {
          await link.ch.writeValueWithoutResponse(packet);
        } catch {
          if (link.mtu === 20 || !link.ch) { link.queue = []; lost(); break; }
          link.mtu = 20; /* the connection takes only small packets: send the rest again that way */
          link.queue.unshift(...packets.slice(i).flatMap((p) => parseBleMidi(p)));
          break;
        }
      }
    }
  } finally {
    link.busy = false;
  }
}
