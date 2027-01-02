/* SPDX-License-Identifier: Apache-2.0 */
/* StompFlow MWAVE for the M-VAVE FM-1, on fm1-base. Author: Jonze Ink LLC / StompFlow Studios
 *
 * The sound, the pages and the link are core/ (the VIBE FM build uses the same files); this is the panel, the screen,
 * MIDI, USB audio and what is saved. The audio interrupt (app_render) owns the engine and reads MIDI; the main loop
 * owns the panel and reaches the engine through its ring.
 *
 *   SELECT pages   K1-K4 the four values   ALGO step / drum / device   PRESET sounds   OCT- OCT+
 *   HOME sound   ENV LFO ARP FX SEQ their pages   SEL live   GLO mixer and link
 *   EDIT: the white keys are the 16 steps (on LINK: connect / let go)   PLAY   REC loop (held: clear)   SAVE
 */
typedef struct { const char *id, *name; float min, max, def; const char *unit; int steps; const char *const *choices; } mw_param_t;
#define MW_PARAM mw_param_t
static volatile float mw_val[256];
#define MW_GET(p) mw_val[p]
#define MW_SET(p, v) (mw_val[p] = (v))
#define MW_BIG PLAT_POOL
#define MW_VOICES 6
#define MW_STEREO_FX 0
#define MW_SAMPLE int16_t
#define MW_PACK(x) ((int16_t)((x) * 16000.0f))
#define MW_UNPACK(x) ((float)(x) * (1.0f / 16000.0f))
#define MW_DELAY_N 32768
#define MW_ROLL_N 8192
#define MW_LOOP_N 80000                  /* 3.6 s at 22 kHz, mono: one bar down to 67 BPM */
#define MW_LOOP_DIV 2
#define MW_COMBS 4
#define MW_APS 2
#define MW_REV_SCALE 1
#define MW_CHO_N 2048                    /* the chorus: 46 ms at 44.1 kHz */
#include "../core/mwave_core.h"
#include "../core/mwave_link.h"
#include "../core/mwave_ui.h"
#include "../core/logo.h"
_Static_assert(P_COUNT <= 256, "parameters: two link banks of 128");
_Static_assert(sizeof(mw_state) <= PLAT_STORE_MAX && sizeof(mw_user) <= PLAT_STORE_MAX, "a stored object is 3840 bytes at most");

/* ------------------------------------------------------------------- MIDI --- */
static void midi3(uint8_t st, uint8_t a, uint8_t b) { plat_midi_send((uint32_t)(st >> 4) | (uint32_t)st << 8 | (uint32_t)a << 16 | (uint32_t)b << 24, TO_USB | TO_BLE); }
static void midi_rt(uint8_t st) { plat_midi_send(0x0Fu | (uint32_t)st << 8, TO_USB | TO_BLE); }

/* a clock that comes in: followed from its START to its STOP. PLAY here makes the FM-1 the leader */
#ifdef PLAT_HOST                         /* (the simulator stamps in real time, not its own) */
#define IN_T24() (plat_ms() * 24000u)
#else
#define IN_T24() plat_midi_in_t24()
#endif
static volatile uint8_t ext;             /* 1 following */
static uint32_t ext_n, ext_t; static float ext_bpm, ext_d;
static volatile uint32_t ext_seen; static volatile uint8_t rx_flash;
static void midi_in(void)
{
    uint32_t pkt; int port;
    while (plat_midi_in(&pkt, &port)) {
        int st = (int)(pkt >> 8 & 0xFFu), a = (int)(pkt >> 16 & 0x7Fu), b = (int)(pkt >> 24 & 0x7Fu), hi = st & 0xF0, ch = st & 15;
        if (st == 0xF8) {
            uint32_t t = IN_T24(), d = t - ext_t;
            ext_t = t; ext_seen = plat_ms();
            if (d > 24u * 5000u && d < 24u * 80000u) {                /* the spacing is averaged, not its inverse: a jittery clock reads true */
                ext_d = ext_d > 0.0f ? ext_d + ((float)d - ext_d) * 0.06f : (float)d;
                ext_bpm = 60.0e6f / ext_d;
            }
            if (ext) ext_n++;
        } else if (st == 0xFA || st == 0xFB) {
            ext = 1; ext_n = 0; c_run = 0; mw_run_want = 1;
        } else if (st == 0xFC) {
            if (ext || mw_playing) { ext = 0; mw_run_want = 0; }
        } else if (lk_recv(st, a, b)) rx_flash = 6;
        else if (hi == 0x90 || hi == 0x80) {
            float v = hi == 0x90 ? (float)b * (1.0f / 127.0f) : 0.0f;
            if (ch == 9) { if (v > 0.0f) for (int i = 0; i < MW_TRACKS; i++) if (MW_GM[i] == a || MW_GM[i] == a + 1) { mw_drum_on(i, v); break; } }
            else mw_note_in(a, v);
            rx_flash = 6;
        } else if (hi == 0xB0) lk_cc(a, b);
        else if (hi == 0xE0) mw_bend = ((float)(b << 7 | a) - 8192.0f) * (1.0f / 8192.0f);
    }
}
static volatile uint32_t ck_sent; static float ck_pos; static uint32_t ck_start, ck_stop;
void app_tick(void)                      /* 1 kHz: our own clock out, held to the sequencer's */
{
    static uint8_t on;
    if (ck_start != mw_evt_start) { ck_start = mw_evt_start; if (!ext) { on = 1; ck_pos = 0.0f; ck_sent = 0; midi_rt(0xFA); midi_rt(0xF8); } }
    if (ck_stop != mw_evt_stop) { ck_stop = mw_evt_stop; if (on) midi_rt(0xFC); on = 0; }
    if (!on || ext) return;
    ck_pos += mw_val[P_TEMPO] * (24.0f / 60000.0f);
    ck_pos += ((float)mw_ticks - ck_pos) * 0.01f;
    if ((uint32_t)ck_pos > ck_sent) { ck_sent++; midi_rt(0xF8); }
}

/* ------------------------------------------------------------------ sound --- */
static float ol[APP_BLOCK], or_[APP_BLOCK], il[APP_BLOCK], ir[APP_BLOCK];
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    static float g;
    const int32_t *u = plat_usb_audio_in();
    float g1 = (float)master_q12 * (1.0f / 4096.0f) * 8300000.0f;
    uint32_t i;
    midi_in();
    if (ext && plat_ms() - ext_seen > 1500u) { ext = 0; mw_run_want = 0; }      /* the cable went: stop, don't drift */
    if (ext && ext_bpm > 0.0f) {
        float err = (float)ext_n * (1.0f / 6.0f) - ((float)c_p16 + c_fr);
        mw_bpm_ext = ext_bpm;
        if (err > 1.0f || err < -1.0f) { c_p16 = (int32_t)(ext_n / 6u); c_fr = (float)(ext_n % 6u) * (1.0f / 6.0f); mw_rate = 1.0f; }
        else mw_rate = mw_clamp(1.0f + err * 0.4f, 0.8f, 1.25f);
    } else { mw_bpm_ext = 0.0f; mw_rate = 1.0f; }
    if (u) for (i = 0; i < n; i++) { il[i] = (float)u[2 * i] * (1.0f / 8388608.0f); ir[i] = (float)u[2 * i + 1] * (1.0f / 8388608.0f); }
    mw_render(u ? il : 0, u ? ir : 0, ol, or_, (int)n, 0);
    for (i = 0; i < n; i++) {
        g += (g1 - g) * 0.004f;
        lr[2 * i] = (int32_t)(ol[i] * g); lr[2 * i + 1] = (int32_t)(or_[i] * g);
    }
}
void app_overload(void) { mw_shed = 1; }          /* the render ran late: one voice less */
void app_panic(void) { mw_run_want = 0; for (int i = 0; i < MW_VOICES; i++) mw_v[i].stage = 0; for (int t = 0; t < MW_TRACKS; t++) mw_d[t].e = 0.0f; mw_lstate = LP_STOP; }

static union { mw_state s; mw_user u; } io;
void app_init(void)
{
    mw_init(44100.0f);
    for (int p = 0; p < P_COUNT; p++) mw_val[p] = PARAMS[p].def;
    mw_preset(0);
    if (st_grow(&io.s, plat_store_load(OBJ_SETTINGS, &io.s, sizeof io.s))) st_put(&io.s);
    usr_check(usr_grow(plat_store_load(OBJ_USER, &usr, sizeof usr)));
    lk_known();                          /* two units that wake up don't talk over each other: SEND or FETCH starts it */
    lk_scene_sent = mw_scene_sel;
}

/* ------------------------------------------------------------------ panel --- */
static struct { uint32_t keys, btn, rec_t, msg_until; uint8_t note[NKEYS], grid, dirty; int8_t oct; char msg[2][24]; } ui;

void app_say(const char *a, const char *b)
{
    int i;
    for (i = 0; i < 23 && a && a[i]; i++) ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23 && b && b[i]; i++) ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1200u;
}
static int on_link(void) { return PAGE[ui_page].it[1] == S_DEV; }
static void go(int g)                    /* a page button: the group's first page, then its next */
{
    if (PAGE[ui_page].g == g && ui_page + 1 < N_PAGES && PAGE[ui_page + 1].g == g) ui_page++; else ui_page = pg_first(g);
}
static void save(void)
{
    int ok;
    st_get(&io.s);
    ok = plat_store_save(OBJ_SETTINGS, &io.s, sizeof io.s) == 0;
    if (ui_preset >= N_FACTORY) { ui_store(ui_preset - N_FACTORY); ok &= plat_store_save(OBJ_USER, &usr, sizeof usr) == 0; }
    if (ok) ui.dirty = 0;
    app_say(ok ? "SAVED" : "SAVE FAILED", ok && ui_preset >= N_FACTORY ? "+ SOUND" : "");
}
static const uint8_t WK[16] = PLAT_WHITE_KEYS;
static void input(void)
{
    uint32_t keys, btn = plat_buttons(), k, led = 0, kled = 0; int32_t e;
    touch_poll();
    keys = touch_keys();
    for (k = 0; k < NKEYS; k++) {
        uint32_t bit = 1u << k; int step = -1, i;
        if (!((keys ^ ui.keys) & bit)) continue;
        for (i = 0; i < 16; i++) if (WK[i] == k) step = i;
        if (keys & bit) {
            if (ui.grid) { if (step >= 0) { ui_toggle(step); ui.dirty = 1; } ui.note[k] = 255; continue; }
            i = 53 + (int)k + 12 * ui.oct; ui.note[k] = (uint8_t)i;
            mw_key(i, (float)touch_vel(k) * (1.0f / 127.0f));
            if (mw_val[P_LINK] > 1.5f) midi3(0x90, (uint8_t)i, (uint8_t)touch_vel(k));
        } else if (ui.note[k] != 255) {
            mw_key(ui.note[k], 0.0f);
            if (mw_val[P_LINK] > 1.5f) midi3(0x80, ui.note[k], 0);
        }
    }
    for (k = 0; k < NB; k++) {
        if (!(btn >> k & 1u) || (ui.btn >> k & 1u)) continue;
        switch (k) {
        case B_HOME: go(G_SOUND); ui.grid = 0; break;
        case B_ENV: go(G_ENV); break;
        case B_LFO: go(G_LFO); break;
        case B_ARP: go(G_ARP); break;
        case B_FX: go(G_FX); break;
        case B_SEQ: go(G_SEQ); break;
        case B_SEL: go(G_LIVE); break;
        case B_GLO: go(G_MIX); break;
        case B_EDIT:
            if (on_link()) { int ev = btdev_save(); app_say(btdev_word(ev), ev == BTDEV_CONNECTING ? btdev_name() : ""); }
            else { ui.grid ^= 1u; app_say("KEYS:", ui.grid ? "STEPS 1-16" : "PLAY"); }
            break;
        case B_PLAY: { int on = mw_playing || mw_run_want; if (on) { if (ext) { ext = 0; midi_rt(0xFC); } mw_run_want = 0; } else mw_run_want = 1; break; }
        case B_REC: ui.rec_t = plat_ms() | 1u; break;
        case B_SAVE: save(); break;
        case B_OCTDN: if (ui.oct > -3) ui.oct--; break;
        case B_OCTUP: if (ui.oct < 3) ui.oct++; break;
        default: break;
        }
    }
    if (ui.rec_t) {                      /* REC: on release the loop, held 0.8 s it is cleared */
        if (!(btn >> B_REC & 1u)) { ui.rec_t = 0; mw_loop_cmd(1); }
        else if (plat_ms() - ui.rec_t > 800u) { ui.rec_t = 0; mw_loop_cmd(3); app_say("LOOP", "CLEARED"); }
    }
    for (k = 0; k < 4u; k++) if ((e = plat_enc(EN_K1 + (int)k)) != 0) { it_turn((int)k, (float)e); ui.dirty = 1; }
    if ((e = plat_enc(EN_SELECT)) != 0) ui_page = ui_step(ui_page, e, N_PAGES);
    if ((e = plat_enc(EN_PRESET)) != 0) { ui_load(ui_step(ui_preset, e, N_FACTORY + N_USER)); ui.dirty = 1; }
    if ((e = plat_enc(EN_ALGO)) != 0) {
        if (on_link()) btdev_choose(btdev_pick() + e);
        else if (pg_drums()) ui_track = ui_step(ui_track, e, MW_TRACKS);
        else ui_cur = (ui_cur + e) & 15;
    }
    ui.keys = keys; ui.btn = btn;
    { static const uint8_t B[G_N] = { B_HOME, B_ENV, B_LFO, B_ARP, B_FX, B_SEQ, B_SEL, B_GLO }; led |= 1u << B[PAGE[ui_page].g]; }
    if (ui.grid) { led |= 1u << B_EDIT; for (k = 0; k < 16u; k++) if (((ui_lit((int)k) != 0) ^ ((int)k == mw_step_now))) kled |= 1u << WK[k]; }
    else kled = keys;
    if (mw_playing) led |= 1u << B_PLAY;
    if (mw_lstate == LP_REC || mw_lstate == LP_DUB || ((mw_lstate || mw_larm) && (plat_ms() >> 8 & 1u))) led |= 1u << B_REC;
    if (ui.dirty) led |= 1u << B_SAVE;
    plat_glow(1);
    plat_leds(led | btn, kled);
}
void app_input_only(void) { input(); }
int app_sysex(const uint8_t *p, uint32_t n) { (void)p; (void)n; return 0; }

/* ----------------------------------------------------------------- screen --- */
static uint16_t col[7];                  /* the theme's colours, for this frame */
static void colors(void) { for (int i = 0; i < 7; i++) { uint32_t c = ui_rgb(i); col[i] = RGB(c >> 16 & 255u, c >> 8 & 255u, c & 255u); } }
#define GROUND col[TH_BG]
#define PANEL col[TH_PANEL]
#define CELL col[TH_CELL]
#define ORANGE col[TH_MAIN]
#define BLUE col[TH_TWO]
#define TEXT col[TH_TEXT]
#define MUTED col[TH_DIM]
static void lamp(int32_t x, const char *s, int on, uint16_t c) { cv_text(x, 9, &FONT_XS, s, on ? c : CELL); }
static void draw_head(void)
{
    char t[24]; int32_t y, x;
    cv_begin(240, 52, GROUND);
    for (y = 0; y < 30; y++) for (x = 0; x < 30; x++) cv_pset(3 + x, y, LOGO[y * 30 + x]);
    if (plat_ms() < ui.msg_until) { x = cv_text(38, 6, &FONT_B, ui.msg[0], TEXT); cv_text(x + 7, 6, &FONT_B, ui.msg[1], ORANGE); }
    else {
        cv_text(38, 6, &FONT_B, "MWAVE", TEXT);
        lamp(112, "USB", plat_usb_alive(), BLUE); lamp(138, "BLE", plat_ble_connected(), BLUE);
        lamp(164, "DEV", plat_ble_device() == BLE_DEV_READY, BLUE); lamp(190, "LNK", rx_flash != 0, ORANGE); lamp(216, ext ? "EXT" : "INT", mw_playing, ORANGE);
    }
    cv_rect(0, 31, 240, 20, PANEL);
    x = cv_text(6, 34, &FONT_XS, PAGE[ui_page].name, ORANGE);
    t[0] = (char)('A' + mw_scene_sel); t[1] = 0;
    cv_text(226, 34, &FONT_XS, t, BLUE);
    ui_preset_name(ui_preset, t); t[21] = 0;
    cv_text(218 - text_w(&FONT_XS, t), 34, &FONT_XS, t, MUTED);
    cv_blit(0, 0);
}
static void draw_cells(int row)
{
    int k;
    cv_begin(240, 50, GROUND);
    for (k = 0; k < 2; k++) {
        int it = PAGE[ui_page].it[row * 2 + k]; const char *name = ""; char b[28]; float t; int32_t x = k * 121;
        cv_rect(x, 0, 119, 48, PANEL);
        if (it == S_DEV) {
            char d[22]; name = "Device (ALGO, EDIT)"; t = 0.0f; b[0] = 0;
            if (btdev_busy()) mw_cat(b, btdev_name()); else if (btdev_found(btdev_pick(), d, 0)) { d[13] = 0; mw_cat(b, d); } else mw_cat(b, "LOOKING");
            b[13] = 0;
        } else if (!it_show(it, &name, b, &t)) continue;
        if (it == P_INPUT) name = "USB Audio In";
        cv_text(x + 6, 3, &FONT_XS, name, MUTED);
        cv_text(x + 6, 18, &FONT_B, b, TEXT);
        cv_rect(x + 6, 41, 107, 3, CELL);
        cv_rect(x + 6, 41, (int32_t)(107.0f * t), 3, ORANGE);
    }
    cv_blit(0, (uint32_t)(54 + row * 50));
}
static void draw_steps(void)
{
    int i;
    cv_begin(240, 28, GROUND);
    for (i = 0; i < 16; i++) {
        int l = ui_lit(i); int32_t x = i * 15;
        uint16_t c = i == mw_step_now ? TEXT : l == 2 ? ORANGE : l ? BLUE : (i & 3) ? PANEL : CELL;
        if (i == ui_cur) cv_rect(x, 24, 13, 2, MUTED);
        cv_rect(x, 1, 13, 21, c);
        if (!pg_drums() && (ui_scene()->flags[i] & MW_SLIDE)) cv_rect(x + 9, 1, 4, 4, C_BLACK);
    }
    cv_blit(0, 155);
}
static void draw_foot(void)
{
    static const char *const LS[] = { "REC: LOOP", "RECORDING", "LOOP", "OVERDUB", "LOOP OFF" };
    char t[16]; int i; uint32_t w = mw_scw, pct;
    cv_begin(240, 56, GROUND);
    if (ui_curve_name()) {               /* the page's own curve, as the JamFlow page draws it */
        int32_t y0 = 39 - (int32_t)(ui_curve(0.0f) * 38.0f);
        for (i = 1; i < 80; i++) { int32_t y1 = 39 - (int32_t)(ui_curve((float)i * (1.0f / 79.0f)) * 38.0f); cv_line((i - 1) * 3, y0, i * 3, y1, BLUE); y0 = y1; }
        cv_text(234 - text_w(&FONT_XS, ui_curve_name()), 1, &FONT_XS, ui_curve_name(), CELL);
    } else for (i = 0; i < 119; i++) {   /* what is really played, newest at the right */
        int32_t y0 = 20 - mw_scope[(w + 8u + (uint32_t)i) % MW_SCOPE] * 18 / 127, y1 = 20 - mw_scope[(w + 9u + (uint32_t)i) % MW_SCOPE] * 18 / 127;
        cv_line(i * 2, y0, i * 2 + 2, y1, BLUE);
    }
    cv_rect(0, 42, 240, 14, PANEL);
    if (mw_llen) { uint32_t len = mw_lstate == LP_REC ? MW_LOOP_N : mw_llen; cv_rect(0, 42, (int32_t)(mw_lpos / 4u * 240u / (len / 4u + 1u)), 14, mw_lstate == LP_REC || mw_lstate == LP_DUB ? RGB(200, 40, 40) : CELL); }
    cv_text(5, 43, &FONT_XS, mw_larm ? "AT THE BAR" : LS[mw_lstate], mw_lstate ? TEXT : MUTED);
    mw_num(ext ? mw_bpm_ext : mw_val[P_TEMPO], 0, t); mw_cat(t, " BPM"); cv_text(112, 43, &FONT_XS, t, MUTED);
    pct = plat_cpu_pct(); mw_num((float)pct, 0, t); mw_cat(t, "%"); cv_text(206, 43, &FONT_XS, t, pct > 85u ? ORANGE : MUTED);
    cv_blit(0, 184);
}
void app_ui_init(void) { touch_on(1); lcd_fill(0, 0, 240, 240, C_BLACK); plat_ble_scan(0); }
void app_frame(void)
{
    static uint32_t n, tx_t; int ev;
    input();
    plat_usb_audio_route(mw_val[P_INPUT] > 0.5f);
    btdev_page(on_link() && !btdev_busy());
    while ((ev = btdev_event()) != BTDEV_NONE) if (ev != BTDEV_CONNECTING) app_say(btdev_word(ev), ev == BTDEV_CONNECTED ? btdev_name() : "");
    /* the link: one value every 5 ms, and only while the way out has room */
    while ((int32_t)(plat_ms() - tx_t) >= 0) { tx_t = plat_ms() + 5u; if (plat_midi_out_room(TO_USB | TO_BLE) >= 12u || !(plat_usb_alive() || plat_ble_connected() || plat_ble_device() == BLE_DEV_READY)) lk_poll(midi3); }
    colors();
    if (!(n & 1u)) { draw_head(); if (rx_flash) rx_flash--; }
    draw_cells((int)(n & 1u));
    if (n & 1u) draw_steps(); else draw_foot();
    n++;
}

#ifdef PLAT_HOST
int app_expect(const char *w, int *got)
{
    int p;
    for (p = 0; p < P_COUNT; p++) if (!strcmp(w, PARAMS[p].id)) { *got = (int)(mw_val[p] + (mw_val[p] < 0 ? -0.5f : 0.5f)); return 1; }
    if (!strcmp(w, "page")) *got = ui_page; else if (!strcmp(w, "playing")) *got = mw_playing; else if (!strcmp(w, "ext")) *got = ext;
    else if (!strcmp(w, "bpm")) *got = (int)((ext ? mw_bpm_ext : mw_val[P_TEMPO]) + 0.5f); else if (!strcmp(w, "loop")) *got = mw_lstate;
    else if (!strcmp(w, "ab")) *got = ui_ab;
    else if (!strcmp(w, "scene")) *got = mw_scene_sel; else if (!strcmp(w, "preset")) *got = ui_preset; else if (!strcmp(w, "voices")) { *got = 0; for (p = 0; p < MW_VOICES; p++) *got += mw_v[p].stage && mw_v[p].stage != 3; }
    else if (!strcmp(w, "lit0")) *got = ui_lit(0); else if (!strcmp(w, "lkrx")) *got = (int)lk_rx; else if (!strcmp(w, "looplen")) *got = (int)mw_llen; else if (!strcmp(w, "beat16")) *got = c_p16;
    else return 0;
    return 1;
}
#endif
