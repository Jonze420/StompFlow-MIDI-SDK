import test from "node:test";
import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { MWAVE_PARAMS, MwaveLinkDecoder, encodeParam, encodeStep, encodeDrum, encodeScene, encodeRequestAll } from "../packages/mwave-link/dist/index.js";
import { packBleMidi, parseBleMidi } from "../packages/ble-midi/dist/index.js";
import { WebMidiTransport } from "../packages/transport-web-midi/dist/index.js";

const back = (ms) => { const d = new MwaveLinkDecoder(); return ms.map((m) => d.push(m)).filter(Boolean); };

test("the parameter table matches the firmware's", () => { execFileSync(process.execPath, [new URL("../tools/gen-mwave-params.mjs", import.meta.url).pathname, "--check"]); });

test("every shared parameter survives the link at both ends and its default", () => {
  for (const p of MWAVE_PARAMS.filter((x) => x.shared)) for (const v of [p.min, p.def, p.max]) {
    const [e] = back(encodeParam(p.id, v));
    assert.equal(e.id, p.id);
    assert.ok(Math.abs(e.value - v) <= (p.max - p.min) * 6e-4, `${p.id} ${v} came back as ${e.value}`);
  }
  assert.deepEqual([...encodeParam("cutoff", 16000)[3].data], [0xbf, 38, 127]);
  assert.equal(encodeParam("compattack", 1)[0].data[2], 83);
  assert.throws(() => encodeParam("volume", 1), RangeError);
  assert.throws(() => encodeParam("nope", 1), RangeError);
  assert.throws(() => encodeParam("cutoff", NaN), RangeError);
});

test("steps, drums, scenes and the request", () => {
  const step = { scene: 2, step: 5, note: 60, velocity: 103, on: true, accent: false, slide: true };
  assert.deepEqual(back(encodeStep(step)), [{ type: "step", ...step }]);
  const drum = { scene: 3, track: 5, step: 15, level: 2 };
  assert.deepEqual(back(encodeDrum(drum)), [{ type: "drum", ...drum }]);
  assert.deepEqual(back([...encodeScene(1), ...encodeRequestAll()]), [{ type: "scene", scene: 1 }, { type: "request-all" }]);
  assert.throws(() => encodeDrum({ ...drum, track: 6 }), RangeError);
  assert.equal(new MwaveLinkDecoder().push({ data: Uint8Array.of(0xb0, 38, 1) }), null);
});

test("Bluetooth MIDI packets", () => {
  const ms = [...encodeParam("cutoff", 777), { data: Uint8Array.of(0xf8) }, { data: Uint8Array.of(0xc0, 5) }];
  const packets = packBleMidi(ms, 8191);
  assert.ok(packets.length > 1 && packets.every((p) => p.length <= 20));
  const got = packets.flatMap(parseBleMidi);
  assert.deepEqual(got.map((m) => [...m.data]), ms.map((m) => [...m.data]));
  assert.ok(got.every((m) => m.timestamp === 8191));
  const r = parseBleMidi(Uint8Array.of(0x80, 0xff, 0x90, 60, 1, 61, 2, 0x80, 0xf8, 0x81, 62, 3));
  assert.deepEqual(r.map((m) => [[...m.data], m.timestamp]), [[[144, 60, 1], 127], [[144, 61, 2], 127], [[248], 128], [[144, 62, 3], 129]]);
  assert.throws(() => packBleMidi([{ data: Uint8Array.of(0xf0, 1, 0xf7) }], 0), RangeError);
});

test("Web MIDI transport, with a stand-in for the browser", async () => {
  class Port extends EventTarget { constructor(id, name) { super(); Object.assign(this, { id, name, manufacturer: "X", state: "connected", sent: [], opened: 0 }); } async open() { this.opened++; } async close() { this.opened = 0; } send(...a) { this.sent.push(a); } }
  const i = new Port("i", "MWAVE FM-1"), o = new Port("o", "MWAVE FM-1"), gone = new Port("g", "Old"); gone.state = "disconnected";
  const access = Object.assign(new EventTarget(), { inputs: new Map([["i", i], ["g", gone]]), outputs: new Map([["o", o]]) });
  const t = await WebMidiTransport.open({ requestMIDIAccess: async () => access });
  const [d, ...rest] = await t.listDevices();
  assert.equal(d.name, "MWAVE FM-1"); assert.equal(rest.length, 0);
  await t.connect(d.id); assert.ok(i.opened && o.opened);
  const got = []; const [input] = await t.listInputs(d.id); const stop = input.onMessage((m) => got.push([...m.data]));
  const say = () => i.dispatchEvent(Object.assign(new Event("midimessage"), { data: Uint8Array.of(0x90, 60, 1) }));
  say(); stop(); say(); assert.deepEqual(got, [[0x90, 60, 1]]);
  const [out] = await t.listOutputs(d.id); out.send({ data: Uint8Array.of(0xf8), timestamp: 5 }); assert.equal(o.sent[0][1], 5);
  let n = 0; const off = t.onChange(() => n++); access.dispatchEvent(new Event("statechange")); off(); access.dispatchEvent(new Event("statechange")); assert.equal(n, 1);
  await t.disconnect(d.id); assert.equal(i.opened, 0);
  await assert.rejects(t.connect("nope"));
  await assert.rejects(WebMidiTransport.open({}));
});

test("Web Bluetooth transport, with a stand-in for the browser", async () => {
  const { WebBluetoothMidiTransport } = await import("../packages/transport-web-bluetooth/dist/index.js");
  const ch = Object.assign(new EventTarget(), { writes: [], limit: 20, async startNotifications() {}, async writeValueWithoutResponse(d) { if (d.length > this.limit) throw new Error("too long"); this.writes.push(d); } });
  const device = Object.assign(new EventTarget(), { id: "d", name: "MWAVE", gatt: { connect: async () => ({ getPrimaryService: async () => ({ getCharacteristic: async () => ch }) }), disconnect() { device.dispatchEvent(new Event("gattserverdisconnected")); } } });
  const t = new WebBluetoothMidiTransport({ requestDevice: async () => device });
  const d = await t.requestDevice();
  assert.equal((await t.listOutputs()).length, 0);
  await t.connect(d.id);
  const [out] = await t.listOutputs(d.id), [input] = await t.listInputs(d.id);
  const sent = [...encodeParam("cutoff", 500), ...encodeParam("fx1", 2), ...encodeScene(1)];
  sent.forEach((m) => out.send(m));
  await new Promise((r) => setTimeout(r, 20));
  assert.ok(ch.writes.every((w) => w.length <= 20));
  assert.deepEqual(ch.writes.flatMap(parseBleMidi).map((m) => [...m.data]), sent.map((m) => [...m.data]));
  const got = []; input.onMessage((m) => got.push([...m.data]));
  ch.value = new DataView(Uint8Array.of(0x80, 0x80, 0xfa).buffer); ch.dispatchEvent(new Event("characteristicvaluechanged"));
  assert.deepEqual(got, [[0xfa]]);
  let n = 0; t.onChange(() => n++); await t.disconnect(d.id); assert.equal(n, 1); assert.equal((await t.listInputs()).length, 0);
  await assert.rejects(new WebBluetoothMidiTransport(undefined).requestDevice());
});

test("Bluetooth reports a message that could not be written", async () => {
  const { WebBluetoothMidiTransport } = await import("../packages/transport-web-bluetooth/dist/index.js");
  let broken = false;
  const ch = Object.assign(new EventTarget(), { startNotifications: async () => {}, writeValueWithoutResponse: async () => { if (broken) throw new Error("gone"); } });
  const device = Object.assign(new EventTarget(), { id: "x", name: "MWAVE", gatt: { disconnect() {}, connect: async () => ({ getPrimaryService: async () => ({ getCharacteristic: async () => ch }) }) } });
  const t = new WebBluetoothMidiTransport({ requestDevice: async () => device });
  await t.requestDevice();
  await t.connect("x");
  const lost = [];
  t.onSendError((id) => lost.push(id));
  const [out] = await t.listOutputs("x");
  const settle = () => new Promise((resolve) => { setTimeout(resolve, 10); });
  out.send({ data: Uint8Array.of(0x90, 60, 100) });
  await settle();
  assert.deepEqual(lost, []);
  broken = true;
  out.send({ data: Uint8Array.of(0x80, 60, 0) });
  await settle();
  assert.deepEqual(lost, ["x"]);
});
