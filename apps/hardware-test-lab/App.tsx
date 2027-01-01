import React, { useEffect, useMemo, useRef, useState } from "react";
import {
  ActivityIndicator,
  Pressable,
  SafeAreaView,
  ScrollView,
  StyleSheet,
  Text,
  View,
} from "react-native";
import { createAndroidUsbMidiTransport } from "@stompflow/transport-android-usb";
import { AndroidUsbMidiNative } from "@stompflow/transport-android-usb/native";
import type { MidiDeviceInfo, MidiInput, MidiOutput, MidiMessage } from "@stompflow/midi-core";
import { fm1Driver } from "@stompflow/driver-mwave-fm1";

const transport = createAndroidUsbMidiTransport(AndroidUsbMidiNative);
type LogEntry = { at: string; level: "info" | "success" | "warning" | "error"; text: string };

export default function App() {
  const [devices, setDevices] = useState<readonly MidiDeviceInfo[]>([]);
  const [selectedId, setSelectedId] = useState<string | null>(null);
  const [connected, setConnected] = useState(false);
  const [inputs, setInputs] = useState<readonly MidiInput[]>([]);
  const [outputs, setOutputs] = useState<readonly MidiOutput[]>([]);
  const [logs, setLogs] = useState<LogEntry[]>([]);
  const [busy, setBusy] = useState(false);
  const [lastMessage, setLastMessage] = useState("No MIDI input received yet.");
  const subscriptions = useRef(new Map<string, () => void>());
  const activeDeviceId = useRef<string | null>(null);
  const selectedIdRef = useRef<string | null>(null);

  const selectedDevice = useMemo(
    () => devices.find((device) => device.id === selectedId) ?? null,
    [devices, selectedId]
  );
  const isFm1 = selectedDevice ? fm1Driver.supports(selectedDevice) : false;

  const log = (text: string, level: LogEntry["level"] = "info") => {
    setLogs((current) => [{ at: new Date().toLocaleTimeString(), level, text }, ...current].slice(0, 100));
  };

  const stopMonitoring = () => {
    subscriptions.current.forEach((unsubscribe) => unsubscribe());
    subscriptions.current.clear();
  };

  const refresh = async () => {
    setBusy(true);
    try {
      const found = await transport.listDevices();
      setDevices(found);
      const currentSelectedId = selectedIdRef.current;
      if (currentSelectedId && !found.some((device) => device.id === currentSelectedId)) {
        stopMonitoring();
        activeDeviceId.current = null;
        selectedIdRef.current = null;
        setSelectedId(null);
        setConnected(false);
        setInputs([]);
        setOutputs([]);
        log("Selected device disconnected.", "warning");
      }
      log(`USB MIDI scan complete: ${found.length} device(s).`, "success");
    } catch (error) {
      log(error instanceof Error ? error.message : "Device scan failed.", "error");
    } finally {
      setBusy(false);
    }
  };

  useEffect(() => {
    void refresh();
    const added = AndroidUsbMidiNative.addListener("onDeviceAdded", () => {
      log("USB MIDI device attached.", "success");
      void refresh();
    });
    const removed = AndroidUsbMidiNative.addListener("onDeviceRemoved", (event) => {
      log(`USB MIDI device removed: ${"deviceId" in event ? event.deviceId : "unknown"}`, "warning");
      void refresh();
    });
    return () => {
      added.remove();
      removed.remove();
      stopMonitoring();
      const deviceId = activeDeviceId.current;
      activeDeviceId.current = null;
      if (deviceId) void transport.disconnect(deviceId);
    };
    // This effect owns the native hotplug subscriptions for the app lifetime.
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, []);

  const selectDevice = (device: MidiDeviceInfo) => {
    if (activeDeviceId.current) {
      void transport.disconnect(activeDeviceId.current);
      activeDeviceId.current = null;
    }
    stopMonitoring();
    selectedIdRef.current = device.id;
    setSelectedId(device.id);
    setConnected(false);
    setInputs([]);
    setOutputs([]);
    log(`Selected ${device.name}.`);
  };

  const connect = async () => {
    if (!selectedId) return;
    setBusy(true);
    try {
      await transport.connect(selectedId);
      activeDeviceId.current = selectedId;
      const [deviceInputs, deviceOutputs] = await Promise.all([
        transport.listInputs(selectedId),
        transport.listOutputs(selectedId),
      ]);
      setInputs(deviceInputs);
      setOutputs(deviceOutputs);
      setConnected(true);
      log(`Connected to ${selectedDevice?.name ?? selectedId}; ${deviceInputs.length} input and ${deviceOutputs.length} output port(s) visible.`, "success");
    } catch (error) {
      log(error instanceof Error ? error.message : "Could not connect to MIDI device.", "error");
    } finally {
      setBusy(false);
    }
  };

  const disconnect = async () => {
    if (!selectedId) return;
    try {
      stopMonitoring();
      await transport.disconnect(selectedId);
      activeDeviceId.current = null;
      setConnected(false);
      setInputs([]);
      setOutputs([]);
      log("Disconnected; native ports released.", "success");
    } catch (error) {
      log(error instanceof Error ? error.message : "Disconnect failed.", "error");
    }
  };

  const listen = (input: MidiInput) => {
    subscriptions.current.get(input.info.id)?.();
    const unsubscribe = input.onMessage((message: MidiMessage) => {
      const hex = [...message.data].map((byte) => byte.toString(16).padStart(2, "0")).join(" ");
      setLastMessage(`${input.info.name}: ${hex}`);
    });
    subscriptions.current.set(input.info.id, unsubscribe);
    log(`Monitoring ${input.info.name}.`);
  };

  const sendNoteTest = async () => {
    const output = outputs[0];
    if (!output) {
      log("No device input port is available for sending.", "warning");
      return;
    }
    try {
      output.send({ data: Uint8Array.from([0x90, 60, 96]) });
      log("Sent Note On: channel 1, middle C (60), velocity 96.", "success");
      await new Promise((resolve) => setTimeout(resolve, 350));
      output.send({ data: Uint8Array.from([0x80, 60, 0]) });
      log("Sent matching Note Off. Confirm the FM-1 response through its audio output.", "success");
    } catch (error) {
      log(error instanceof Error ? error.message : "MIDI note test failed.", "error");
    }
  };

  return (
    <SafeAreaView style={styles.safe}>
      <ScrollView contentContainerStyle={styles.container}>
        <Text style={styles.eyebrow}>STOMPFLOW STUDIOS / ENGINEERING</Text>
        <Text style={styles.title}>Hardware Test Lab</Text>
        <Text style={styles.subtitle}>Android USB MIDI • M-VAVE FM-1 / Groove OS</Text>

        <View style={styles.notice}>
          <Text style={styles.noticeTitle}>Test scope</Text>
          <Text style={styles.noticeText}>This tool tests MIDI control data only. It does not record or monitor the FM-1 audio signal. Use a separate audio interface for audio capture.</Text>
        </View>

        <Section title="1. USB MIDI devices">
          <Action label="Scan USB MIDI devices" onPress={() => void refresh()} disabled={busy}>
            {busy ? <ActivityIndicator color="#fff" /> : null}
          </Action>
          {devices.length === 0 ? <Text style={styles.muted}>No USB MIDI devices detected. Connect the FM-1 using a data-capable USB cable and scan again.</Text> : null}
          {devices.map((device) => (
            <Pressable key={device.id} style={[styles.device, selectedId === device.id && styles.selected]} onPress={() => selectDevice(device)}>
              <View style={styles.deviceRow}>
                <Text style={styles.deviceName}>{device.name}</Text>
                {fm1Driver.supports(device) ? <Text style={styles.tag}>FM-1 MATCH</Text> : null}
              </View>
              <Text style={styles.muted}>{device.manufacturer ?? "Manufacturer unknown"} • {device.id}</Text>
            </Pressable>
          ))}
          {selectedDevice ? <Text style={styles.status}>Selected: {selectedDevice.name} {isFm1 ? "(FM-1 profile match; protocol still unverified)" : ""}</Text> : null}
          <View style={styles.actions}>
            <Action label={connected ? "Disconnect" : "Connect selected"} onPress={() => void (connected ? disconnect() : connect())} disabled={!selectedId || busy} secondary={connected} />
          </View>
          <Text style={styles.muted}>Android manages USB MIDI access. Approve the system connection prompt if shown.</Text>
        </Section>

        <Section title="2. MIDI ports">
          {!connected ? <Text style={styles.muted}>Connect a device to inspect its ports.</Text> : null}
          {inputs.map((input) => (
            <View key={input.info.id} style={styles.portRow}>
              <View style={styles.portCopy}>
                <Text style={styles.portName}>App input ← {input.info.name}</Text>
                <Text style={styles.muted}>Receives messages from the hardware</Text>
              </View>
              <Action label={subscriptions.current.has(input.info.id) ? "Monitoring" : "Monitor"} onPress={() => listen(input)} small />
            </View>
          ))}
          {outputs.map((output) => (
            <View key={output.info.id} style={styles.portRow}>
              <View style={styles.portCopy}>
                <Text style={styles.portName}>App output → {output.info.name}</Text>
                <Text style={styles.muted}>Sends messages to the hardware</Text>
              </View>
            </View>
          ))}
          <Text style={styles.message}>{lastMessage}</Text>
        </Section>

        <Section title="3. Controlled MIDI test">
          <Text style={styles.muted}>Sends Note On then Note Off on MIDI channel 1, note 60. This is a basic transport/message test, not an FM-1 feature certification.</Text>
          <Action label="Send Note On / Note Off test" onPress={() => void sendNoteTest()} disabled={!connected || outputs.length === 0} />
        </Section>

        <Section title="4. Session log">
          <Text style={styles.muted}>Local in-memory diagnostic log. Export is not yet implemented.</Text>
          {logs.map((entry, index) => (
            <View key={`${entry.at}-${index}`} style={styles.logRow}>
              <Text style={styles.logTime}>{entry.at}</Text>
              <Text style={[styles.logText, entry.level === "error" && styles.error, entry.level === "success" && styles.success]}>{entry.text}</Text>
            </View>
          ))}
        </Section>
        <Text style={styles.footer}>SDK 0.1.0 • Android USB MIDI • Hardware verification: NOT YET PERFORMED</Text>
      </ScrollView>
    </SafeAreaView>
  );
}

function Section({ title, children }: { title: string; children: React.ReactNode }) {
  return <View style={styles.section}><Text style={styles.sectionTitle}>{title}</Text>{children}</View>;
}

function Action({ label, onPress, disabled, secondary, small, children }: {
  label: string; onPress: () => void; disabled?: boolean; secondary?: boolean; small?: boolean; children?: React.ReactNode;
}) {
  return <Pressable onPress={onPress} disabled={disabled} style={[styles.button, secondary && styles.buttonSecondary, small && styles.buttonSmall, disabled && styles.buttonDisabled]}>
    {children}<Text style={styles.buttonText}>{label}</Text>
  </Pressable>;
}

const styles = StyleSheet.create({
  safe: { flex: 1, backgroundColor: "#101319" },
  container: { padding: 20, gap: 16, paddingBottom: 40 },
  eyebrow: { color: "#8d9aaa", fontSize: 11, letterSpacing: 1.8, fontWeight: "700" },
  title: { color: "#f4f6f8", fontSize: 30, fontWeight: "800" },
  subtitle: { color: "#aab5c2", fontSize: 14 },
  notice: { backgroundColor: "#29251b", borderColor: "#69552a", borderWidth: 1, borderRadius: 12, padding: 14, gap: 6 },
  noticeTitle: { color: "#f4d58a", fontWeight: "800" },
  noticeText: { color: "#e6d8b8", lineHeight: 20 },
  section: { backgroundColor: "#1a2029", borderColor: "#303a48", borderWidth: 1, borderRadius: 14, padding: 15, gap: 12 },
  sectionTitle: { color: "#f2f5f8", fontSize: 17, fontWeight: "800" },
  button: { minHeight: 44, borderRadius: 10, backgroundColor: "#365fbb", alignItems: "center", justifyContent: "center", paddingHorizontal: 14, flexDirection: "row", gap: 8 },
  buttonSecondary: { backgroundColor: "#3a4656" },
  buttonSmall: { minHeight: 34, paddingHorizontal: 10 },
  buttonDisabled: { opacity: 0.4 },
  buttonText: { color: "#fff", fontWeight: "700" },
  device: { borderWidth: 1, borderColor: "#3a4656", borderRadius: 10, padding: 12, gap: 5 },
  selected: { borderColor: "#80a9ff", backgroundColor: "#202d42" },
  deviceRow: { flexDirection: "row", justifyContent: "space-between", alignItems: "center", gap: 8 },
  deviceName: { color: "#f4f6f8", fontWeight: "700", flexShrink: 1 },
  tag: { color: "#9cc3ff", fontSize: 10, fontWeight: "800" },
  muted: { color: "#aab5c2", fontSize: 12, lineHeight: 18 },
  status: { color: "#b7d1ff", fontSize: 13 },
  actions: { flexDirection: "row", gap: 8 },
  portRow: { flexDirection: "row", justifyContent: "space-between", alignItems: "center", gap: 8, borderTopWidth: 1, borderTopColor: "#303a48", paddingTop: 10 },
  portCopy: { flex: 1, gap: 3 },
  portName: { color: "#f2f5f8", fontWeight: "700", fontSize: 13 },
  message: { color: "#9cc3ff", fontFamily: "monospace", fontSize: 12, padding: 10, backgroundColor: "#101319", borderRadius: 8 },
  logRow: { flexDirection: "row", gap: 10, borderTopWidth: 1, borderTopColor: "#303a48", paddingTop: 8 },
  logTime: { color: "#778596", fontSize: 10, width: 68 },
  logText: { color: "#d9e0e8", fontSize: 12, flex: 1, lineHeight: 17 },
  error: { color: "#ff9b9b" },
  success: { color: "#9cddb2" },
  footer: { color: "#778596", fontSize: 11, textAlign: "center", marginTop: 4 },
});
