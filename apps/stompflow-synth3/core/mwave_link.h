/* SPDX-License-Identifier: Apache-2.0 */
/* MWAVE Link: how two MWAVEs (VIBE FM, FM-1, the web page) keep each other's knobs and patterns in step.
 * Plain MIDI, so it runs over USB, Bluetooth LE and a DIN cable alike, and a DAW can record it.
 *
 *   channel 16, NRPN:  CC 99 = bank, CC 98 = number, CC 6 = high 7 bits, CC 38 = low 7 bits (the value counts on CC 38)
 *   bank 77            parameter = number (its place in params.h), value 0..16383 over its travel
 *   bank 78..81        scene A..D: number 0..15 a step (high = note, low = flags | velocity >> 3 << 3),
 *                      16..111 a drum step, (number - 16) = track * 16 + step, high = 0 off, 1 on, 2 accent
 *   bank 83            parameter = 128 + number (the pedalboard of 1.4; older MWAVEs ignore it)
 *   bank 82            number 0 "send me everything", 1 scene = high
 *   notes              channel 1 both ways when MIDI LINK is "+ NOTES"; channel 10 plays the drums
 *   clock, start, stop MIDI real time
 *
 * Nothing echoes: what came in is remembered as already sent. */
#define LK_SCN (MW_SCENES * 112)
#define LK_N (P_COUNT + LK_SCN)
static uint16_t lk_sent[LK_N];                             /* value + 1 as the other side knows it; 0 = tell it */
static uint16_t lk_at; static volatile uint8_t lk_pull, lk_push, lk_scene_sent = 0xFF; static uint8_t lk_open;
static volatile uint8_t lk_bank = 127, lk_num = 127, lk_hi;
static volatile uint32_t lk_rx, lk_tx;                     /* values in, values out: for the screen */

static int lk_shared(int p) { return p != P_VOLUME && p != P_INPUT && p != P_INGAIN && p != P_LINK && p != P_THEME; }
static uint16_t lk_value(int i) {
  if (i < P_COUNT) return (uint16_t)(mw_to01(i, MW_GET(i)) * 16383.0f + 0.5f);
  i -= P_COUNT; const volatile mw_scene *s = &mw_sc[i / 112]; i %= 112;
  if (i < 16) return (uint16_t)(s->note[i] << 7 | (s->vel[i] >> 3) << 3 | (s->flags[i] & 7));
  i -= 16; return (uint16_t)(s->drum[i / 16][i % 16] << 7);
}
static void lk_known(void) { for (int i = 0; i < LK_N; i++) lk_sent[i] = (uint16_t)(lk_value(i) + 1); }
static void lk_nrpn(void (*out)(uint8_t, uint8_t, uint8_t), int bank, int num, int v) {
  out(0xBF, 99, (uint8_t)bank); out(0xBF, 98, (uint8_t)num); out(0xBF, 6, (uint8_t)(v >> 7 & 127)); out(0xBF, 38, (uint8_t)(v & 127));
  lk_open = 1; lk_tx++;
}
/* call often; sends at most one value (4 messages). 1 = something went out */
static int lk_poll(void (*out)(uint8_t, uint8_t, uint8_t)) {
  if (MW_GET(P_LINK) < 0.5f) return 0;
  if (lk_push) { lk_push = 0; for (int i = 0; i < LK_N; i++) lk_sent[i] = 0; lk_scene_sent = 0xFF; }
  if (lk_pull) { lk_pull = 0; lk_nrpn(out, 82, 0, 0); return 1; }
  if (lk_scene_sent != mw_scene_sel) { lk_scene_sent = mw_scene_sel; lk_nrpn(out, 82, 1, lk_scene_sent << 7); return 1; }
  for (int k = 0; k < 64; k++) {
    int i = lk_at; lk_at = (uint16_t)((lk_at + 1) % LK_N);
    if (i < P_COUNT && !lk_shared(i)) continue;
    uint16_t v = lk_value(i);
    if (lk_sent[i] == v + 1) continue;
    lk_sent[i] = (uint16_t)(v + 1);
    if (i < P_COUNT) lk_nrpn(out, i < 128 ? 77 : 83, i & 127, v); else lk_nrpn(out, 78 + (i - P_COUNT) / 112, (i - P_COUNT) % 112, v);
    return 1;
  }
  if (lk_open) { lk_open = 0; out(0xBF, 99, 127); out(0xBF, 98, 127); }      /* close the NRPN: a stray CC 6 changes nothing */
  return 0;
}
/* a message that came in. 1 = it was the link's */
static int lk_recv(int st, int d1, int d2) {
  if (st != 0xBF || MW_GET(P_LINK) < 0.5f) return 0;
  if (d1 == 99) { lk_bank = (uint8_t)d2; return 1; }
  if (d1 == 98) { lk_num = (uint8_t)d2; return 1; }
  if (d1 == 6) { lk_hi = (uint8_t)d2; return 1; }
  if (d1 != 38) return 0;
  int b = lk_bank, n = lk_num, v = lk_hi << 7 | d2;
  lk_rx++;
  if (b == 83) { n += 128; b = 77; }
  if (b == 77 && n < P_COUNT && lk_shared(n)) { lk_sent[n] = (uint16_t)(v + 1); MW_SET(n, mw_from01(n, (float)v * (1.0f / 16383.0f))); lk_sent[n] = (uint16_t)(lk_value(n) + 1); }
  else if (b >= 78 && b < 78 + MW_SCENES && n < 112) {
    volatile mw_scene *s = &mw_sc[b - 78];
    if (n < 16) { s->note[n] = (uint8_t)(v >> 7); s->vel[n] = (uint8_t)((d2 >> 3 << 3) | 7); s->flags[n] = (uint8_t)(d2 & 7); }
    else s->drum[(n - 16) / 16][(n - 16) % 16] = (uint8_t)((v >> 7) > 2 ? 2 : v >> 7);
    int i = P_COUNT + (b - 78) * 112 + n; lk_sent[i] = (uint16_t)(lk_value(i) + 1);
  } else if (b == 82 && n == 0) lk_push = 1;
  else if (b == 82 && n == 1 && (v >> 7) < MW_SCENES) { mw_scene_sel = (uint8_t)(v >> 7); lk_scene_sent = mw_scene_sel; }
  return 1;
}
/* the common controller numbers, for any keyboard. 1 = taken */
static int lk_cc(int cc, int v) {
  static const uint8_t M[][2] = { {74,P_CUTOFF},{71,P_RESO},{73,P_ATTACK},{75,P_DECAY},{70,P_SUSTAIN},{79,P_SUSTAIN},{72,P_RELEASE},{7,P_VOLUME},{5,P_GLIDE},{91,P_REVMIX},{94,P_DLYMIX},{93,P_DIST} };
  if (cc == 1) { mw_wheel = (float)v * (1.0f / 127.0f); return 1; }
  if (cc == 120 || cc == 123) { mw_panic_req++; return 1; }
  for (unsigned i = 0; i < sizeof M / sizeof M[0]; i++) if (M[i][0] == cc) { MW_SET(M[i][1], mw_from01(M[i][1], (float)v * (1.0f / 127.0f))); return 1; }
  return 0;
}
