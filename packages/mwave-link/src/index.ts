import type { MidiMessage } from "@stompflow/midi-core";
import { MWAVE_PARAMS, type MwaveParam } from "./params.js";
export { MWAVE_PARAMS, type MwaveParam } from "./params.js";

/**
 * MWAVE Link: keeps a companion app in step with MWAVE on an FM-1. Plain MIDI (NRPN on channel 16), so any transport
 * carries it. This is StompFlow's own protocol for its own firmware (apps/stompflow-synth3/docs/LINK.md). It says
 * nothing about Groove OS, and must not be sent to an FM-1 that runs Groove OS.
 */
export type MwaveLinkEvent =
  | { type: "param"; id: string; value: number }
  | { type: "step"; scene: number; step: number; note: number; velocity: number; on: boolean; accent: boolean; slide: boolean }
  | { type: "drum"; scene: number; track: number; step: number; level: 0 | 1 | 2 }
  | { type: "scene"; scene: number }
  | { type: "request-all" };

const CC = 0xbf;
const MAX = 16383;
const index = new Map(MWAVE_PARAMS.map((p, i) => [p.id, i]));

function param(id: string): { p: MwaveParam; i: number } {
  const i = index.get(id);
  const p = i === undefined ? undefined : MWAVE_PARAMS[i];
  if (i === undefined || !p) throw new RangeError(`unknown MWAVE parameter: ${id}`);
  return { p, i };
}
function int(name: string, v: number, max: number): number {
  if (!Number.isInteger(v) || v < 0 || v > max) throw new RangeError(`${name} must be 0..${max}`);
  return v;
}
const clamp = (v: number, lo: number, hi: number): number => Math.min(hi, Math.max(lo, v));

function toWire(p: MwaveParam, v: number): number {
  if (!Number.isFinite(v)) throw new RangeError(`${p.id} must be a finite number`);
  const c = clamp(v, p.min, p.max);
  const t = p.log ? Math.log(c / p.min) / Math.log(p.max / p.min) : (c - p.min) / (p.max - p.min);
  return Math.floor(t * MAX + 0.5);
}
function fromWire(p: MwaveParam, w: number): number {
  const t = w / MAX;
  const v = p.log ? p.min * (p.max / p.min) ** t : p.min + t * (p.max - p.min);
  return clamp(p.steps ? Math.floor(v + 0.5) : v, p.min, p.max);
}
function nrpn(bank: number, num: number, v: number): MidiMessage[] {
  return [[99, bank], [98, num], [6, v >> 7], [38, v & 127]].map(([c, d]) => ({ data: Uint8Array.of(CC, c ?? 0, d ?? 0) }));
}

/** Messages that set one parameter. Throws for a parameter that stays on its own device (volume, input, theme...). */
export function encodeParam(id: string, value: number): MidiMessage[] {
  const { p, i } = param(id);
  if (!p.shared) throw new RangeError(`${id} is not shared over the link`);
  return nrpn(i < 128 ? 77 : 83, i & 127, toWire(p, value));
}
/** Velocity travels in steps of 8. */
export function encodeStep(s: Omit<Extract<MwaveLinkEvent, { type: "step" }>, "type">): MidiMessage[] {
  const low = (int("velocity", s.velocity, 127) >> 3 << 3) | (s.on ? 1 : 0) | (s.accent ? 2 : 0) | (s.slide ? 4 : 0);
  return nrpn(78 + int("scene", s.scene, 3), int("step", s.step, 15), int("note", s.note, 127) << 7 | low);
}
export function encodeDrum(d: Omit<Extract<MwaveLinkEvent, { type: "drum" }>, "type">): MidiMessage[] {
  return nrpn(78 + int("scene", d.scene, 3), 16 + int("track", d.track, 5) * 16 + int("step", d.step, 15), int("level", d.level, 2) << 7);
}
export const encodeScene = (scene: number): MidiMessage[] => nrpn(82, 1, int("scene", scene, 3) << 7);
/** Asks the device for everything it has: about 2400 messages come back. */
export const encodeRequestAll = (): MidiMessage[] => nrpn(82, 0, 0);
/** Send once the last value is out, so a stray CC 6 or 38 from another source changes nothing. */
export const encodeLinkEnd = (): MidiMessage[] => [{ data: Uint8Array.of(CC, 99, 127) }, { data: Uint8Array.of(CC, 98, 127) }];

/** Turns incoming MIDI into link events. Keep one per input port. Messages that are not the link's give null. */
export class MwaveLinkDecoder {
  private bank = 127;
  private num = 127;
  private high = 0;

  push(message: MidiMessage): MwaveLinkEvent | null {
    const [st, cc, v] = message.data;
    if (st !== CC || cc === undefined || v === undefined) return null;
    if (cc === 99) this.bank = v;
    else if (cc === 98) this.num = v;
    else if (cc === 6) this.high = v;
    else if (cc === 38) return this.value(this.high, v);
    return null;
  }

  private value(high: number, low: number): MwaveLinkEvent | null {
    const { bank, num } = this;
    if (bank === 77 || bank === 83) {
      const p = MWAVE_PARAMS[num + (bank === 83 ? 128 : 0)];
      return p?.shared ? { type: "param", id: p.id, value: fromWire(p, high << 7 | low) } : null;
    }
    if (bank >= 78 && bank <= 81 && num < 112) {
      const scene = bank - 78;
      if (num < 16) return { type: "step", scene, step: num, note: high, velocity: (low >> 3 << 3) | 7, on: !!(low & 1), accent: !!(low & 2), slide: !!(low & 4) };
      return { type: "drum", scene, track: (num - 16) >> 4, step: (num - 16) & 15, level: Math.min(2, high) as 0 | 1 | 2 };
    }
    if (bank === 82 && num === 0) return { type: "request-all" };
    if (bank === 82 && num === 1 && high < 4) return { type: "scene", scene: high };
    return null;
  }
}
