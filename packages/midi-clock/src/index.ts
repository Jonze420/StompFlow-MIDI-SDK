import type { MidiMessage } from "@stompflow/midi-core";

export const MIDI_CLOCK_TICKS_PER_QUARTER = 24;

export type MidiRealtimeCommand = "clock" | "start" | "continue" | "stop";

const STATUS: Record<MidiRealtimeCommand, number> = {
  clock: 0xf8,
  start: 0xfa,
  continue: 0xfb,
  stop: 0xfc,
};

export function realtimeMessage(command: MidiRealtimeCommand): MidiMessage {
  return { data: new Uint8Array([STATUS[command]]) };
}

/** Interval between MIDI Timing Clock pulses at the requested BPM. */
export function clockIntervalMs(bpm: number): number {
  if (!Number.isFinite(bpm) || bpm <= 0) {
    throw new RangeError("BPM must be a finite number greater than zero.");
  }
  return 60_000 / (bpm * MIDI_CLOCK_TICKS_PER_QUARTER);
}
