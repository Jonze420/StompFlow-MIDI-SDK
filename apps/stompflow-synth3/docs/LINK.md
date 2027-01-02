# How the two MWAVEs talk

| | VIBE FM | FM-1 | How |
|---|---|---|---|
| USB MIDI | yes | yes | through a computer or phone, or the page's USB MIDI button |
| Bluetooth MIDI | shows up as "VIBE FM" | shows up as MWAVE, and can connect to a device itself | on the FM-1: GLO twice (LINK), ALGO picks the device, EDIT connects |
| The web page | BLE MIDI button (Chrome or Edge, https) | the same | reconnects by itself up to five times |
| MIDI cable | in and out | in only (its jack has no output) | VIBE OUT to FM-1 IN |
| Audio over USB | to a computer | records to, and plays from, a computer | FM-1: MIXER, USB Audio In ON sends the computer's sound through its pedals and looper |
| Audio by cable | IN 1 | headphone out | FM-1 headphone out to VIBE IN 1, then VIBE: MIX, Guitar / Mic In ON |

Bluetooth carries MIDI, not sound. The FM-1 base can also send Bluetooth audio to headphones, 150-300 ms late; it is off here.

**MIDI Link** (MIX > LINK): OFF, CONTROLS (knobs and patterns) or + NOTES (your keys play the other one too).
"Send all" and "Fetch all" copy everything. Volume, input and input gain stay separate on purpose.
Whoever gets PLAY leads the clock; the other follows until STOP.

The messages are listed at the top of `core/mwave_link.h`: NRPN on channel 16, no SysEx.

## Added in 1.4: bank 83

Parameters 128 and up (the six extra pedals and the order of the chain) travel in bank 83, as number minus 128. MWAVE 1.3 ignores that bank, so 1.3 and 1.4 still link. `packages/mwave-link` in this repository is the TypeScript version of this protocol for companion apps.
