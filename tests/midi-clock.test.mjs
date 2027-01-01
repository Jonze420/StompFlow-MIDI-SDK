import test from "node:test";
import assert from "node:assert/strict";
import {
  MIDI_CLOCK_TICKS_PER_QUARTER,
  clockIntervalMs,
  realtimeMessage,
} from "../packages/midi-clock/dist/index.js";

test("MIDI clock uses 24 pulses per quarter note", () => {
  assert.equal(MIDI_CLOCK_TICKS_PER_QUARTER, 24);
});

test("clock interval is calculated from BPM", () => {
  assert.equal(clockIntervalMs(120), 20.833333333333332);
});

test("clock helper rejects invalid BPM", () => {
  assert.throws(() => clockIntervalMs(0), RangeError);
  assert.throws(() => clockIntervalMs(Number.NaN), RangeError);
});

test("realtime commands emit the correct status bytes", () => {
  assert.deepEqual([...realtimeMessage("clock").data], [0xf8]);
  assert.deepEqual([...realtimeMessage("start").data], [0xfa]);
  assert.deepEqual([...realtimeMessage("continue").data], [0xfb]);
  assert.deepEqual([...realtimeMessage("stop").data], [0xfc]);
});
