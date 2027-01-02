import type { MidiMessage } from "@stompflow/midi-core";

/** The standard Bluetooth MIDI service and its one characteristic. Discovery and connection belong to platform adapters. */
export const BLE_MIDI_SERVICE = "03b80e5a-ede8-4b33-a751-6ce34ec4c700";
export const BLE_MIDI_CHARACTERISTIC = "7772e5db-3868-4112-a1a9-f2669d106bf3";

const dataBytes = (st: number): number =>
  st < 0xc0 || (st >= 0xe0 && st < 0xf0) || st === 0xf2 ? 2 : st < 0xe0 || st === 0xf1 || st === 0xf3 ? 1 : 0;

/** Packs messages into packets of at most `mtu` bytes (20 always fits). System Exclusive is not supported. */
export function packBleMidi(messages: readonly MidiMessage[], now: number, mtu = 20): Uint8Array[] {
  if (mtu < 5) throw new RangeError("mtu must be at least 5");
  const t = Math.floor(now) & 8191;
  const out: Uint8Array[] = [];
  let p: number[] = [];
  for (const { data } of messages) {
    const st = data[0];
    if (st === undefined || st < 0x80 || st === 0xf0 || st === 0xf7 || data.length !== 1 + dataBytes(st)) throw new RangeError("not one complete short MIDI message");
    if (p.length && p.length + 1 + data.length > mtu) { out.push(Uint8Array.from(p)); p = []; }
    if (!p.length) p.push(0x80 | (t >> 7));
    p.push(0x80 | (t & 127), ...data);
  }
  if (p.length) out.push(Uint8Array.from(p));
  return out;
}

/** Reads one packet, running status included. System Exclusive is skipped. `timestamp` is the sender's 13-bit clock. */
export function parseBleMidi(packet: Uint8Array): MidiMessage[] {
  const out: MidiMessage[] = [];
  const at = (i: number): number => packet[i] ?? 0;
  const high = (at(0) & 63) << 7;
  let wrap = 0, last = -1, ts = high, st = 0, i = 1;
  while (i < packet.length) {
    if (at(i) & 0x80) {
      const low = at(i++) & 127;
      if (low < last) wrap += 128;
      last = low;
      ts = (high + wrap + low) & 8191;
      if (i < packet.length && at(i) & 0x80) {
        const s = at(i++);
        if (s >= 0xf8) { out.push({ data: Uint8Array.of(s), timestamp: ts }); continue; }
        if (s === 0xf6) out.push({ data: Uint8Array.of(s), timestamp: ts });
        st = s >= 0xf0 && dataBytes(s) === 0 ? 0 : s;
      }
      continue;
    }
    if (!st) { i++; continue; }
    const n = dataBytes(st);
    if (i + n > packet.length) break;
    out.push({ data: Uint8Array.of(st, ...packet.subarray(i, i + n)), timestamp: ts });
    i += n;
    if (st >= 0xf0) st = 0;
  }
  return out;
}
