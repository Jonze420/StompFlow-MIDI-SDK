# FM-1 companion support in the StompFlow apps

The apps stay in their own repositories and use these packages. So far StompFlow web, StompFlow Synth (`TeensyApp`) and Synth2 have them, each on a branch.

| Package | What it does | Works in |
|---|---|---|
| `@stompflow/mwave-link` | Reads and writes MWAVE Link: knobs, steps, drums, scenes | Any JavaScript runtime |
| `@stompflow/ble-midi` | Bluetooth MIDI packets | Any JavaScript runtime |
| `@stompflow/transport-web-midi` | USB MIDI through the browser | Browsers with Web MIDI |
| `@stompflow/transport-web-bluetooth` | Bluetooth MIDI through the browser | Browsers with Web Bluetooth |

| App | Ready | Still to do |
|---|---|---|
| Synth3 | Built in, with its own copy of the protocol in C | Test with a physical FM-1 |
| StompFlow web (`stompflow-original`) | Built, on the branch [`claude/fm1-companion`](https://github.com/Jonze420/stompflow-original/tree/claude/fm1-companion) | Merge it, and test with a physical FM-1 |
| StompFlow Synth for iPhone, Android and web (`TeensyApp`) | Built, on the branch [`claude/fm1-companion`](https://github.com/Jonze420/TeensyApp/tree/claude/fm1-companion). It already had native USB and Bluetooth MIDI modules | Make a development build, and test with a phone and a physical FM-1 |
| Synth2 (`stompflow-synth2`, web) | Built, on the branch [`claude/fm1-companion`](https://github.com/Jonze420/stompflow-synth2/tree/claude/fm1-companion). USB through Web MIDI, Bluetooth through Web Bluetooth | Test with a physical FM-1 |
| StompFlow pedalboard for iOS and Android | `mwave-link`, `ble-midi` | Its native source was not found in `stompflow-original`. It needs native USB and Bluetooth MIDI modules |

```ts
import { WebMidiTransport } from "@stompflow/transport-web-midi";
import { MwaveLinkDecoder, encodeParam, encodeRequestAll } from "@stompflow/mwave-link";

const midi = await WebMidiTransport.open();            // after a click
const fm1 = (await midi.listDevices()).find((d) => d.name.includes("MWAVE"));
if (fm1) {
  const [input] = await midi.listInputs(fm1.id);
  const [output] = await midi.listOutputs(fm1.id);
  const link = new MwaveLinkDecoder();
  input?.onMessage((m) => { const e = link.push(m); if (e) console.log(e); });
  for (const m of encodeRequestAll()) output?.send(m);
  for (const m of encodeParam("cutoff", 777)) output?.send(m);
}
```

Rules:

- Send link messages only to an FM-1 that runs MWAVE. Groove OS gets notes and clock only.
- After a parameter arrives from the device, do not send it back.
- `packages/mwave-link/src/params.ts` is generated from the firmware. After changing `core/params.h`, run `node tools/gen-mwave-params.mjs`. Only ever add parameters at the end.
