import { requireNativeModule } from "expo-modules-core";
import type { AndroidUsbMidiBridge } from "./index.js";

export const AndroidUsbMidiNative =
  requireNativeModule<AndroidUsbMidiBridge>("StompFlowUsbMidi");
