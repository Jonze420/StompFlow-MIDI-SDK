/* SPDX-License-Identifier: Apache-2.0 */
/* StompFlow MWAVE for VIBE FM (SDK 31). Author: Jonze Ink LLC / StompFlow Studios
 *
 * The sound, the pages and the link are the files of core/, shared with the M-VAVE FM-1 build. This is the VIBE's half:
 * 8 voices, stereo pedals, a stereo looper of 21 s and more, IN 1 (guitar, mic), the touch screen and the Editor page.
 *
 * Two flows: the control flow (events, draw) owns the pattern and the pages and reaches the engine through a ring; the
 * audio flow owns the engine and everything sent as MIDI.
 */
#include "vibe.h"
#include "vibe_gfx.h"
VIBE_PARALLEL_AUDIO

#define MW_PARAM vibe_param
#define MW_GET(p) vibe_param_get(p)
#define MW_SET(p, v) vibe_param_set(p, v)
#define MW_BIG
#define MW_FENCE() VIBE_RELEASE()
#include "mwave_core.h"
#include "mwave_link.h"
#include "mwave_ui.h"
#include "logo.h"

#define C_BG     ui_rgb(TH_BG)
#define C_PANEL  ui_rgb(TH_PANEL)
#define C_CELL   ui_rgb(TH_CELL)
#define C_ORANGE ui_rgb(TH_MAIN)
#define C_BLUE   ui_rgb(TH_TWO)
#define C_TEXT   ui_rgb(TH_TEXT)
#define C_DIM    ui_rgb(TH_DIM)
#define C_RED    0xE5484D

/* ================= audio flow ================= */
static void midi_out(uint8_t st, uint8_t a, uint8_t b) { vibe_midi_send(st, a, b); }
static volatile struct { uint8_t note, vel; } nq[32]; static volatile uint32_t nqw, nqr;     /* keys for "+ NOTES" */
static volatile uint8_t host_now;
void vibe_on_audio(const float *in, float *out_l, float *out_r, int frames) {
  static uint32_t ev_a, ev_b; static int wait;
  const vibe_transport_info *tp = vibe_transport();
  mw_clock ck = { 0, 0, 0, 0.0f, 120.0f };
  if (tp->has && tp->bpm > 0.0f) {
    double p = tp->beat * 4.0; int32_t i = (int32_t)p; if ((double)i > p) i--;
    ck.lead = 1; ck.playing = tp->playing; ck.p16 = i; ck.frac = (float)(p - (double)i); ck.bpm = tp->bpm;
  }
  host_now = (uint8_t)ck.lead;
  mw_render(in, 0, out_l, out_r, frames, &ck);
  if (ev_a != mw_evt_start) { ev_a = mw_evt_start; if (!ck.lead) vibe_transport_out(1); }
  if (ev_b != mw_evt_stop) { ev_b = mw_evt_stop; if (!ck.lead) vibe_transport_out(0); }
  for (uint32_t w = nqw; nqr != w; ) { VIBE_ACQUIRE(); uint32_t k = nqr % 32; if (nq[k].vel) vibe_midi_send(0x90, nq[k].note, nq[k].vel); else vibe_midi_send(0x80, nq[k].note, 0); VIBE_RELEASE(); nqr++; }
  if ((wait -= frames) <= 0) { wait = (int)(SR_ * 0.005f); lk_poll(midi_out); }       /* one value every 5 ms: a DIN cable keeps up */
}

/* ================= control flow ================= */
static volatile uint8_t mw_seen;                           /* 1: a note came in since the page last heard */
static uint8_t shift, help, rx_lamp, ed_on, in_asked; static int dirty, note_hint = 48;
static void changed(int p) {
  dirty = 90;
  if (p < 0 || p == P_TEMPO) vibe_tempo_set(vibe_param_get(P_TEMPO));
  if ((p < 0 || p == P_INPUT) && vibe_param_get(P_INPUT) > 0.5f && !in_asked) { in_asked = 1; vibe_input_mode(0, VIBE_IN_HIZ); vibe_request(VIBE_REQ_AUDIO_INPUT); }
}
static mw_state st;
static void save_state(void) { st_get(&st); vibe_store_write("state.bin", &st, (int)sizeof st); dirty = 0; }
static void save_user(int slot) { ui_store(slot); vibe_store_write("user.bin", &usr, (int)sizeof usr); save_state(); }
static void load(int n) { ui_load(n); changed(-1); }
static void play_set(int on) {
  const vibe_transport_info *tp = vibe_transport();
  if (tp->has && tp->bpm > 0.0f) vibe_transport_ask_play(on); else mw_run_want = (uint8_t)on;
}
static void open_group(int g) { if (PAGE[ui_page].g != g) ui_page = pg_first(g); help = 0; }
static void open_sub(int k) { int f = pg_first(PAGE[ui_page].g) + k; if (f < N_PAGES && PAGE[f].g == PAGE[ui_page].g) ui_page = f; help = 0; }
static void step_press(int i) { ui_toggle(i); dirty = 90; }

void vibe_on_init(float sr) {
  vibe_notes(VIBE_NOTES);
  vibe_params(PARAMS, P_COUNT);
  vibe_param_groups(GROUPS);
  vibe_editor_accent(0xFF8A0A);
  mw_init(sr > 0.0f ? sr : 44100.0f);
  mw_preset(0);
  if (st_grow(&st, vibe_store_read("state.bin", &st, (int)sizeof st))) st_put(&st);
  usr_check(usr_grow(vibe_store_read("user.bin", &usr, (int)sizeof usr)));
  lk_known(); lk_scene_sent = mw_scene_sel;
  vibe_clock_out(1);
  changed(-1); dirty = 0;
  vf_mode(VF_ON_HOLD);
  static const char *const K[6] = { "SOUND", "ENV", "LFO", "ARP", "FX", "SEQ" };
  for (int i = 0; i < 6; i++) vibe_label(VB_K1 + i, K[i]);
  vibe_label(VB_F5, "LIVE"); vibe_label(VB_F6, "MIX"); vibe_label(VB_REC, "LOOP");
}

/* the Editor page's bytes (editor/index.html says the same list) */
static void from_page(const uint8_t *b, int n) {
  if (n < 1) return;
  volatile mw_scene *s = ui_scene(); int a = n > 1 ? b[1] : 0;
  switch (b[0]) {
    case 0x01: ed_on = 1; break;
    case 0x10: if (n >= 5 && a < 16) { s->flags[a] = b[2] & 7; s->note[a] = b[3] & 127; s->vel[a] = b[4] & 127; ui_cur = a; dirty = 90; } break;
    case 0x12: if (n >= 4 && a < MW_TRACKS && b[2] < 16 && b[3] < 3) { s->drum[a][b[2]] = b[3]; ui_track = a; dirty = 90; } break;
    case 0x13: if (n >= 145) { for (int i = 0; i < 16; i++) { s->flags[i] = b[1 + i] & 7; s->note[i] = b[17 + i] & 127; s->vel[i] = b[33 + i] & 127; } for (int i = 0; i < 96; i++) s->drum[i / 16][i % 16] = b[49 + i] > 2 ? 2 : b[49 + i]; dirty = 90; } break;
    case 0x50: if (a < T_N) { mw_tool(mw_scene_sel, a); dirty = 90; } break;
    case 0x51: mw_randomize(); changed(-1); break;
    case 0x52: ui_ab_set(a == 1); changed(-1); break;
    case 0x60: if (n >= 3) mw_bend = ((float)(b[1] | b[2] << 7) - 8192.0f) * (1.0f / 8192.0f); break;
    case 0x61: mw_wheel = (float)a * (1.0f / 127.0f); break;
    case 0x14: mw_hit(a, 1.0f); break;
    case 0x20: play_set(a != 0); break;
    case 0x21: if (a >= 1 && a <= 3) mw_loop_cmd(a); break;
    case 0x30: if (a < N_FACTORY + N_USER) load(a); break;
    case 0x31: if (a < N_USER) save_user(a); break;
    case 0x32: if (a < MW_SCENES) { mw_scene_sel = (uint8_t)a; dirty = 90; } break;
    case 0x33: if (a < N_PAGES) ui_page = a; break;
    case 0x40: if (a == 1) lk_push = 1; else lk_pull = 1; break;
    case 0x7F: mw_panic_req++; break;
  }
}
static uint8_t pm[28 + 48 + 96 + MW_SCOPE + PD_N];
static uint8_t m8(float v) { return (uint8_t)(mw_clamp(v, 0.0f, 1.0f) * 255.0f); }
static float rt(float x) { return x < 1e-9f ? 0.0f : mw_exp2(0.5f * mw_log2(x)); }
static void to_page(void) {
  const volatile mw_scene *s = ui_scene(); uint32_t w = mw_scw; int n = 0; int u = 0, vc = 0;
  for (int i = 0; i < N_USER; i++) u |= (usr.used[i] ? 1 : 0) << i;
  for (int i = 0; i < MW_VOICES; i++) vc += mw_v[i].stage != 0;
  pm[n++] = 0x80; pm[n++] = 3; pm[n++] = mw_playing; pm[n++] = (uint8_t)mw_step_now; pm[n++] = mw_scene_sel; pm[n++] = mw_scene_now;
  pm[n++] = (uint8_t)ui_preset; pm[n++] = mw_lstate; pm[n++] = mw_larm; pm[n++] = mw_llen ? m8((float)mw_lpos / (float)(mw_lstate == LP_REC ? MW_LOOP_N : mw_llen)) : 0;
  pm[n++] = m8(mw_pk[0]); pm[n++] = m8(rt(mw_rms[0])); pm[n++] = m8(mw_pk[2]); pm[n++] = m8(rt(mw_rms[2])); pm[n++] = m8(mw_pk[3]); pm[n++] = m8(rt(mw_rms[3]));
  pm[n++] = mw_clip; mw_clip = 0; pm[n++] = (uint8_t)ui_page; pm[n++] = (uint8_t)ui_track; pm[n++] = (uint8_t)u; pm[n++] = host_now; pm[n++] = (uint8_t)lk_rx; pm[n++] = (uint8_t)lk_tx; pm[n++] = (uint8_t)((float)mw_llen / SR_ * 10.0f);
  pm[n++] = (uint8_t)(u >> 8); pm[n++] = (uint8_t)ui_ab; pm[n++] = (uint8_t)vc; pm[n++] = mw_seen; mw_seen = 0;
  for (int i = 0; i < 16; i++) pm[n++] = s->flags[i];
  for (int i = 0; i < 16; i++) pm[n++] = s->note[i];
  for (int i = 0; i < 16; i++) pm[n++] = s->vel[i];
  for (int t = 0; t < MW_TRACKS; t++) for (int i = 0; i < 16; i++) pm[n++] = s->drum[t][i];
  for (int i = 0; i < MW_SCOPE; i++) pm[n++] = (uint8_t)mw_scope[(w + (uint32_t)i) % MW_SCOPE];
  for (int i = 1; i <= PD_N; i++) pm[n++] = m8(mw_pedpk[i]);      /* what leaves each pedal, in the order of C_PEDAL */
  vibe_editor_post(pm, n);
}

/* geometry, shared by the picture and the touch */
#define TAB_W 60
#define CX(k) (6 + (k) * 118)
#define SX(i) (8 + (i) * 29)
enum { TAB_Y = 36, SUB_Y = 288, CELL_Y = 68, STEP_Y = 142, VIEW_Y = 184 };

void vibe_on_event(const vibe_event *e) {
  int id;
  if (!e) return;
  if (e->type != VIBE_EV_MIDI && e->type != VIBE_EV_EDITOR_DATA && e->type != VIBE_EV_SAVE && vf_event(e, &id) != VF_NO) return;
  switch (e->type) {
  case VIBE_EV_NOTE:
    if (e->midi[0] == 9 && e->midi[1] == VIBE_NOTE_MIDI) {
      if (e->down) for (int i = 0; i < MW_TRACKS; i++) if (MW_GM[i] == e->id || MW_GM[i] + 1 == e->id) { mw_hit(i, e->value); break; }
      break;
    }
    mw_key(e->id, e->down ? (e->value > 0.01f ? e->value : 0.01f) : 0.0f);
    if (e->down) { note_hint = e->id; mw_seen = 1; }
    if (e->midi[1] != VIBE_NOTE_MIDI && vibe_param_get(P_LINK) > 1.5f && nqw - nqr < 32) {
      uint32_t k = nqw % 32; int v = (int)(e->value * 127.0f + 0.5f); nq[k].note = (uint8_t)e->id; nq[k].vel = (uint8_t)(e->down ? (v < 1 ? 1 : v) : 0); VIBE_RELEASE(); nqw++; }
    break;
  case VIBE_EV_MIDI: {
    int hi = e->midi[0] & 0xF0;
    if (lk_recv(e->midi[0], e->midi[1], e->midi[2])) { rx_lamp = 8; dirty = 90; if (lk_bank == 77 && lk_num == P_TEMPO) changed(P_TEMPO); }
    else if (hi == 0xB0) lk_cc(e->midi[1], e->midi[2]);
    else if (hi == 0xE0) mw_bend = ((float)(e->midi[2] << 7 | e->midi[1]) - 8192.0f) * (1.0f / 8192.0f);
    break; }
  case VIBE_EV_PARAM: changed(e->id); break;
  case VIBE_EV_EDITOR_DATA: from_page(vibe_editor_data(), (int)e->value); break;
  case VIBE_EV_SAVE: save_state(); break;
  case VIBE_EV_PAD: if (e->down && e->id < 16) step_press(e->id); break;
  case VIBE_EV_ENCODER: {
    int d = e->value > 0.0f ? 1 : -1;
    if (e->id <= VE_4) { int p = it_turn(e->id, e->value); dirty = 90; if (p >= 0) changed(p); }
    else if (e->id == VE_A) { if (pg_drums()) ui_track = ui_step(ui_track, d, MW_TRACKS); else ui_cur = (ui_cur + d) & 15; }
    else if (e->id == VE_B && PAGE[ui_page].g == G_SEQ) { volatile mw_scene *s = ui_scene(); if (!pg_drums()) s->note[ui_cur] = (uint8_t)ui_step(s->note[ui_cur], d, 128); else ui_cur = (ui_cur + d) & 15; dirty = 90; }
    else if (e->id == VE_B || e->id == VE_DATA) load(ui_step(ui_preset, d, N_FACTORY + N_USER));
    break; }
  case VIBE_EV_BUTTON:
    if (e->id == VB_SHIFT) { shift = (uint8_t)e->down; break; }
    if (!e->down) break;
    if (e->id <= VB_F4) open_sub(e->id - VB_F1);
    else if (e->id == VB_F5) open_group(G_LIVE);
    else if (e->id == VB_F6) { if (PAGE[ui_page].g == G_MIX && ui_page + 1 < N_PAGES) ui_page++; else ui_page = pg_first(G_MIX); help = 0; }
    else if (e->id >= VB_K1 && e->id <= VB_K6) open_group(e->id - VB_K1);
    else if (e->id == VB_PLAY) play_set(!(mw_playing || (!host_now && mw_run_want)));
    else if (e->id == VB_STOP) { play_set(0); if (shift) mw_panic_req++; }
    else if (e->id == VB_REC) mw_loop_cmd(shift ? 3 : 1);
    else if (e->id == VB_LEFT) ui_cur = (ui_cur + 15) & 15;
    else if (e->id == VB_RIGHT) ui_cur = (ui_cur + 1) & 15;
    else if (e->id == VB_ENTER || e->id == VB_DATA_PUSH) { if (shift) save_user(ui_preset >= N_FACTORY ? ui_preset - N_FACTORY : 0); else step_press(ui_cur); }
    else if (e->id == VB_MENU) mw_loop_cmd(2);
    else if (e->id == VB_HOME) help = !help;
    else if (e->id == VB_RETURN) { if (help) help = 0; else ui_page = pg_first(G_SOUND); }
    break;
  case VIBE_EV_TOUCH: {
    int x = VIBE_TOUCH_X(e), y = VIBE_TOUCH_Y(e);
    if (e->id != VIBE_TOUCH_DOWN) break;
    if (help) { help = 0; break; }
    if (y >= TAB_Y && y < TAB_Y + 28) open_group(x / TAB_W < G_N ? x / TAB_W : G_N - 1);
    else if (y >= SUB_Y) open_sub(x / 120);
    else if (y >= STEP_Y && y < STEP_Y + 38 && x >= 8) { int i = (x - 8) / 29; if (i < 16) step_press(i); }
    else if (y >= VIEW_Y && x >= 364) { int i = (y - VIEW_Y) / 33; if (i == 0) play_set(!mw_playing); else if (i == 1) mw_loop_cmd(1); else mw_loop_cmd(mw_lstate == LP_STOP ? 3 : 2); }
    else if (y < 34 && x > 190 && x < 400) load((ui_preset + (x > 295 ? 1 : N_FACTORY + N_USER - 1)) % (N_FACTORY + N_USER));
    break; }
  default: break;
  }
}

static const char *const HELP[] = {
  "K1-K6, F5, F6", "SOUND ENV LFO ARP FX SEQ, LIVE, MIX", "F1-F4", "the pages of that group",
  "ENCODERS 1-4", "the four values shown", "DATA or B", "choose a sound", "PADS, A", "steps on / off, step or drum",
  "PLAY / STOP", "the sequencer (SHIFT+STOP: panic)", "REC", "loop: record, play, overdub (SHIFT: clear)", "MENU", "loop on / off",
  "SHIFT+ENTER", "save the sound (9 user slots)", "MIX > LINK", "keeps an FM-1 and this VIBE in step" };

static void bar(int x, int y, int w, int h, float pk, float rms) {
  vg_rect(x, y, w, h, C_CELL); vg_rect(x, y, (int)((float)w * mw_clamp(rt(rms), 0, 1)), h, C_BLUE);
  int px = x + (int)((float)(w - 3) * mw_clamp(pk, 0, 1)); vg_rect(px, y, 3, h, pk > 0.94f ? C_RED : C_TEXT);
}
void vibe_on_draw(uint16_t *fb) {
  char b[40]; float t; const char *name; int first = pg_first(PAGE[ui_page].g);
  for (int i = 0; i < 16; i++) { int l = ui_lit(i); vibe_led_pad(i, i == mw_step_now ? C_TEXT : l == 2 ? C_ORANGE : C_BLUE, i == mw_step_now ? 1.0f : l ? 0.8f : 0.1f); }
  for (int i = 0; i < 6; i++) vibe_led_button(VB_K1 + i, C_ORANGE, PAGE[ui_page].g == i ? 1.0f : 0.12f);
  vibe_led_button(VB_F5, C_ORANGE, PAGE[ui_page].g == G_LIVE ? 1.0f : 0.12f); vibe_led_button(VB_F6, C_ORANGE, PAGE[ui_page].g == G_MIX ? 1.0f : 0.12f);
  vibe_led_button(VB_PLAY, C_BLUE, mw_playing ? 1.0f : 0.15f); vibe_led_button(VB_REC, C_RED, mw_lstate == LP_REC || mw_lstate == LP_DUB ? 1.0f : mw_lstate || mw_larm ? 0.5f : 0.15f);
  if (ed_on) to_page();
  if (rx_lamp) rx_lamp--;
  if (dirty && --dirty == 0) save_state();
  if (help) { vg_controls("STOMPFLOW MWAVE", HELP, (int)(sizeof HELP / sizeof HELP[0] / 2)); return; }

  vg_clear(C_BG);
  for (int y = 0; y < 30; y++) for (int x = 0; x < 30; x++) fb[(y + 2) * 480 + x + 4] = LOGO[y * 30 + x];
  vg_text("STOMPFLOW MWAVE", 40, 9, VG_MED, C_TEXT, VG_LEFT);
  ui_preset_name(ui_preset, b); vg_text("<", 200, 9, VG_MED, C_DIM, VG_LEFT); vg_text(b, 295, 10, VG_SMALL, C_ORANGE, VG_CENTER); vg_text(">", 390, 9, VG_MED, C_DIM, VG_RIGHT);
  if (rx_lamp) vg_circle(408, 17, 4, C_ORANGE);
  mw_num(host_now ? vibe_transport()->bpm : vibe_param_get(P_TEMPO), 0, b); mw_cat(b, host_now ? " EXT" : " BPM");
  vg_text(b, 472, 10, VG_SMALL, mw_playing ? C_BLUE : C_DIM, VG_RIGHT);

  vf_begin();
  for (int i = 0; i < G_N; i++) {
    int on = PAGE[ui_page].g == i;
    vg_round(i * TAB_W + 2, TAB_Y, TAB_W - 4, 26, 5, on ? C_ORANGE : C_PANEL);
    vg_text(G_NAME[i], i * TAB_W + TAB_W / 2, TAB_Y + 6, VG_SMALL, on ? 0x000000 : C_DIM, VG_CENTER);
    vf_key(i < 6 ? VB_K1 + i : VB_F5 + i - 6, i * TAB_W + 2, TAB_Y, TAB_W - 4, 26);
  }
  for (int k = 0; k < 4; k++) {
    int it = PAGE[ui_page].it[k];
    vg_round(CX(k), CELL_Y, 114, 66, 6, C_PANEL);
    if (it == S_DEV) { vg_text("Devices", CX(k) + 8, CELL_Y + 6, VG_SMALL, C_DIM, VG_LEFT); vg_text("USB BLE DIN", CX(k) + 8, CELL_Y + 26, VG_MED, C_TEXT, VG_LEFT); continue; }
    if (!it_show(it, &name, b, &t)) continue;
    vg_text(name, CX(k) + 8, CELL_Y + 6, VG_SMALL, C_DIM, VG_LEFT);
    vg_text(b, CX(k) + 8, CELL_Y + 26, VG_MED, C_TEXT, VG_LEFT);
    vg_rect(CX(k) + 8, CELL_Y + 54, 98, 5, C_CELL); vg_rect(CX(k) + 8, CELL_Y + 54, (int)(98.0f * t), 5, C_ORANGE);
    vibe_led_ring(VE_1 + k, t, 0); vibe_link_encoder(VE_1 + k, name, b); vf_encoder(VE_1 + k, CX(k), CELL_Y, 114, 66);
  }
  vibe_link_page(PAGE[ui_page].name);
  for (int i = 0; i < 16; i++) {
    int l = ui_lit(i);
    if (i == ui_cur) vg_frame(SX(i) - 2, STEP_Y - 2, 29, 40, 2, C_DIM);
    vg_round(SX(i), STEP_Y, 25, 36, 4, i == mw_step_now ? C_TEXT : l == 2 ? C_ORANGE : l ? C_BLUE : (i & 3) ? C_PANEL : C_CELL);
    if (!pg_drums() && l) { mw_note_name(ui_scene()->note[i], b); vg_text(b, SX(i) + 12, STEP_Y + 11, VG_SMALL, 0x000000, VG_CENTER); }
  }
  /* what is played; the meters; transport and loop */
  vg_round(6, VIEW_Y, 232, 98, 6, C_PANEL);
  if (ui_curve_name()) {
    float y0 = ui_curve(0.0f);
    for (int i = 1; i < 110; i++) { float y1 = ui_curve((float)i * (1.0f / 109.0f)); vg_line(10.0f + i * 2, VIEW_Y + 93.0f - y0 * 88.0f, 12.0f + i * 2, VIEW_Y + 93.0f - y1 * 88.0f, 2.0f, C_BLUE); y0 = y1; }
    vg_text(ui_curve_name(), 230, VIEW_Y + 5, VG_SMALL, C_DIM, VG_RIGHT);
  } else {
    uint32_t w = mw_scw;
    for (int i = 0; i < 110; i++) {
      float y0 = (float)mw_scope[(w + 16u + (uint32_t)i) % MW_SCOPE], y1 = (float)mw_scope[(w + 17u + (uint32_t)i) % MW_SCOPE];
      vg_line(12.0f + i * 2, VIEW_Y + 49.0f - y0 * 0.35f, 14.0f + i * 2, VIEW_Y + 49.0f - y1 * 0.35f, 1.5f, C_BLUE);
    }
  }
  vg_round(242, VIEW_Y, 118, 98, 6, C_PANEL);
  vg_text("IN", 250, VIEW_Y + 7, VG_SMALL, C_DIM, VG_LEFT); bar(274, VIEW_Y + 10, 78, 9, mw_pk[0], mw_rms[0]);
  vg_text("L", 250, VIEW_Y + 25, VG_SMALL, C_DIM, VG_LEFT); bar(274, VIEW_Y + 28, 78, 9, mw_pk[2], mw_rms[2]);
  vg_text("R", 250, VIEW_Y + 43, VG_SMALL, C_DIM, VG_LEFT); bar(274, VIEW_Y + 46, 78, 9, mw_pk[3], mw_rms[3]);
  static const char *const LS[] = { "LOOP EMPTY", "RECORDING", "LOOP PLAYING", "OVERDUB", "LOOP OFF" };
  vg_text(mw_larm ? "AT THE BAR" : LS[mw_lstate], 250, VIEW_Y + 62, VG_SMALL, mw_lstate == LP_REC || mw_lstate == LP_DUB ? C_RED : C_DIM, VG_LEFT);
  vg_rect(250, VIEW_Y + 84, 102, 6, C_CELL);
  if (mw_llen) vg_rect(250, VIEW_Y + 84, (int)(102.0f * (float)mw_lpos / (float)(mw_lstate == LP_REC ? MW_LOOP_N : mw_llen)), 6, C_ORANGE);
  static const char *const BT[3] = { "PLAY", "LOOP", "LOOP ON/OFF" };
  for (int i = 0; i < 3; i++) {
    int on = i == 0 ? mw_playing : i == 1 ? mw_lstate == LP_REC || mw_lstate == LP_DUB : mw_lstate == LP_PLAY || mw_lstate == LP_DUB;
    vg_round(364, VIEW_Y + i * 33, 110, 31, 5, on ? (i == 1 ? C_RED : C_BLUE) : C_CELL);
    vg_text(i == 0 && mw_playing ? "STOP" : BT[i], 419, VIEW_Y + i * 33 + 8, VG_SMALL, on ? 0x000000 : C_TEXT, VG_CENTER);
  }
  vg_rect(0, SUB_Y, 480, 32, 0x05060A);
  for (int k = 0; k < 4; k++) {
    int p = first + k;
    if (p >= N_PAGES || PAGE[p].g != PAGE[ui_page].g) continue;
    vg_text(PAGE[p].name, k * 120 + 60, SUB_Y + 8, VG_BOLD, p == ui_page ? C_ORANGE : C_DIM, VG_CENTER);
    vf_key(VB_F1 + k, k * 120 + 2, SUB_Y + 1, 116, 30);
  }
  vf_end(C_ORANGE);
}
