import test from "node:test";
import assert from "node:assert/strict";
import { createAndroidUsbMidiTransport } from "../packages/transport-android-usb/dist/index.js";

function createFakeBridge() {
  const listeners = new Map();
  const calls = [];
  const devices = [{
    id: 7,
    name: "M-VAVE FM-1",
    manufacturer: "M-VAVE",
    inputPorts: [{ portNumber: 0, name: "FM-1 input" }],
    outputPorts: [{ portNumber: 0, name: "FM-1 output" }],
  }];
  return {
    calls,
    listeners,
    getDevices: () => devices,
    openDevice: async (id) => calls.push(["open", id]),
    closeDevice: (id) => { calls.push(["close", id]); return true; },
    sendMessage: (id, port, data) => { calls.push(["send", id, port, data]); return true; },
    addListener: (name, listener) => {
      const bucket = listeners.get(name) ?? new Set();
      bucket.add(listener);
      listeners.set(name, bucket);
      return { remove: () => bucket.delete(listener) };
    },
    emit: (name, event) => listeners.get(name)?.forEach((listener) => listener(event)),
  };
}

test("enumerates USB devices with stable adapter-prefixed ids", async () => {
  const bridge = createFakeBridge();
  const transport = createAndroidUsbMidiTransport(bridge);
  assert.deepEqual(await transport.listDevices(), [{
    id: "android-usb:7",
    name: "M-VAVE FM-1",
    manufacturer: "M-VAVE",
    transport: "usb",
  }]);
});

test("connect and disconnect address the selected native device", async () => {
  const bridge = createFakeBridge();
  const transport = createAndroidUsbMidiTransport(bridge);
  await transport.connect("android-usb:7");
  await transport.disconnect("android-usb:7");
  assert.deepEqual(bridge.calls, [["open", 7], ["close", 7]]);
});

test("maps device output to app input and receives MIDI bytes", async () => {
  const bridge = createFakeBridge();
  const transport = createAndroidUsbMidiTransport(bridge);
  const [input] = await transport.listInputs("android-usb:7");
  assert.equal(input.info.direction, "input");
  let received;
  const unsubscribe = input.onMessage((message) => { received = [...message.data]; });
  bridge.emit("onMidiMessage", {
    deviceId: 7, portIndex: 0, data: [0x90, 60, 100], timestamp: 123,
  });
  assert.deepEqual(received, [0x90, 60, 100]);
  unsubscribe();
});

test("maps app output to device input and sends MIDI bytes", async () => {
  const bridge = createFakeBridge();
  const transport = createAndroidUsbMidiTransport(bridge);
  const [output] = await transport.listOutputs("android-usb:7");
  output.send({ data: Uint8Array.from([0x80, 60, 0]) });
  assert.deepEqual(bridge.calls, [["send", 7, 0, [0x80, 60, 0]]]);
});

test("rejects malformed native device ids", async () => {
  const transport = createAndroidUsbMidiTransport(createFakeBridge());
  await assert.rejects(() => transport.connect("not-a-device"), /Invalid Android USB MIDI device id/);
});
