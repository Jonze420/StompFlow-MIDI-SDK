import type {
  MidiDeviceInfo,
  MidiInput,
  MidiMessage,
  MidiOutput,
  MidiPortInfo,
  MidiTransport,
} from "@stompflow/midi-core";

export interface AndroidUsbMidiPort {
  portNumber: number;
  name: string;
}

export interface AndroidUsbMidiDevice {
  id: number;
  name: string;
  manufacturer?: string | null;
  product?: string | null;
  inputPorts: AndroidUsbMidiPort[];
  outputPorts: AndroidUsbMidiPort[];
}

export interface AndroidUsbMidiMessage {
  deviceId: number;
  portIndex: number;
  data: number[];
  timestamp: number;
}

export interface AndroidUsbMidiSubscription {
  remove(): void;
}

export interface AndroidUsbMidiBridge {
  getDevices(): AndroidUsbMidiDevice[];
  openDevice(deviceId: number): Promise<unknown>;
  closeDevice(deviceId: number): boolean;
  sendMessage(deviceId: number, portIndex: number, data: number[]): boolean;
  addListener(
    eventName: "onMidiMessage" | "onDeviceAdded" | "onDeviceRemoved",
    listener: (event: AndroidUsbMidiMessage | { device?: AndroidUsbMidiDevice; deviceId?: number }) => void
  ): AndroidUsbMidiSubscription;
}

const nativeId = (id: string): number => {
  const match = /^android-usb:(\d+)$/.exec(id);
  if (!match) throw new Error(`Invalid Android USB MIDI device id: ${id}`);
  return Number(match[1]);
};

function toDeviceInfo(device: AndroidUsbMidiDevice): MidiDeviceInfo {
  const result: MidiDeviceInfo = {
    id: `android-usb:${device.id}`,
    name: device.name,
    transport: "usb",
  };
  if (device.manufacturer) result.manufacturer = device.manufacturer;
  return result;
}

/**
 * Adapts the Expo native bridge to the transport-neutral MidiTransport API.
 * Device input ports are ports on the device (app sends to them); device output
 * ports are received by the app. Android's terminology is intentionally mapped
 * at this boundary to avoid direction confusion in consuming applications.
 */
export function createAndroidUsbMidiTransport(native: AndroidUsbMidiBridge): MidiTransport {
  const deviceCache = new Map<number, AndroidUsbMidiDevice>();

  const refresh = (): AndroidUsbMidiDevice[] => {
    const devices = native.getDevices();
    deviceCache.clear();
    for (const device of devices) deviceCache.set(device.id, device);
    return devices;
  };

  const getDevice = (id: string): AndroidUsbMidiDevice => {
    const numericId = nativeId(id);
    const device = deviceCache.get(numericId) ?? refresh().find((item) => item.id === numericId);
    if (!device) throw new Error("USB MIDI device is no longer available; refresh the device list");
    return device;
  };

  return {
    kind: "usb",
    async listDevices() {
      return refresh().map(toDeviceInfo);
    },
    async listInputs(deviceId) {
      const devices = deviceId ? [getDevice(deviceId)] : refresh();
      return devices.flatMap((device): MidiInput[] =>
        device.outputPorts.map((port) => {
          const info: MidiPortInfo = {
            id: `android-usb:${device.id}:device-output:${port.portNumber}`,
            name: port.name,
            direction: "input",
            deviceId: `android-usb:${device.id}`,
          };
          return {
            info,
            onMessage(listener) {
              const subscription = native.addListener("onMidiMessage", (event) => {
                if ("data" in event && event.deviceId === device.id && event.portIndex === port.portNumber) {
                  const message: MidiMessage = {
                    data: Uint8Array.from(event.data),
                    timestamp: event.timestamp,
                  };
                  listener(message);
                }
              });
              return () => subscription.remove();
            },
          };
        })
      );
    },
    async listOutputs(deviceId) {
      const devices = deviceId ? [getDevice(deviceId)] : refresh();
      return devices.flatMap((device): MidiOutput[] =>
        device.inputPorts.map((port) => ({
          info: {
            id: `android-usb:${device.id}:device-input:${port.portNumber}`,
            name: port.name,
            direction: "output",
            deviceId: `android-usb:${device.id}`,
          },
          send(message) {
            native.sendMessage(device.id, port.portNumber, Array.from(message.data));
          },
        }))
      );
    },
    async connect(deviceId) {
      await native.openDevice(nativeId(deviceId));
    },
    async disconnect(deviceId) {
      native.closeDevice(nativeId(deviceId));
    },
  };
}
