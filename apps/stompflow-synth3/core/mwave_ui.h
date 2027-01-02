/* SPDX-License-Identifier: Apache-2.0 */
/* What the four knobs do on every page, and what is kept over a power cycle: the same on the VIBE FM and the FM-1. */
enum { G_SOUND, G_ENV, G_LFO, G_ARP, G_FX, G_SEQ, G_LIVE, G_MIX, G_N };
static const char *const G_NAME[G_N] = { "SOUND", "ENV", "LFO", "ARP", "FX", "SEQ", "LIVE", "MIX" };
enum { S_NONE = -1, S_MSLOT = -2, S_MSRC = -3, S_MDST = -4, S_MAMT = -5, S_NOTE = -6, S_VEL = -7, S_ACC = -8, S_SLD = -9,
       S_DL = -10, S_DP = -11, S_DD = -12, S_SCENE = -13, S_PUSH = -14, S_PULL = -15, S_DEV = -16, S_TRACK = -17,
       S_TOOL = -18, S_GO = -19, S_RAND = -20, S_AB = -21 };
typedef struct { uint8_t g; const char *name; int16_t it[4]; } mw_page;
static const mw_page PAGE[] = {
  { G_SOUND, "OSC", { P_WAVE, P_OSC1, P_OSC2, P_PWM } },       { G_SOUND, "OSC 2", { P_SEMI, P_DETUNE, P_SUB, P_NOISE } },
  { G_SOUND, "FILTER", { P_CUTOFF, P_RESO, P_ENVAMT, P_FMODE } }, { G_SOUND, "FILTER+", { P_SAT, P_FDRIVE, P_KEYTRK, P_VELFLT } },
  { G_ENV, "AMP", { P_ATTACK, P_DECAY, P_SUSTAIN, P_RELEASE } }, { G_ENV, "VOICE", { P_VOICING, P_GLIDE, P_VELAMP, P_FOLLOW } },
  { G_ENV, "TRIGGER", { P_EGATE, P_RETRIG, P_SPREAD, P_BEND } },
  { G_LFO, "LFO 1", { P_L1WAVE, P_L1RATE, P_L1SYNC, P_L1DLY } }, { G_LFO, "LFO 2", { P_L2WAVE, P_L2RATE, P_L2SYNC, S_NONE } },
  { G_LFO, "MATRIX", { S_MSLOT, S_MSRC, S_MDST, S_MAMT } },  { G_LFO, "SWITCHES", { P_LRETR, P_MATON, S_NONE, S_NONE } },
  { G_ARP, "ARP", { P_ARP, P_AMODE, P_AOCT, P_ARATE } },       { G_ARP, "KEYS", { P_HOLD, P_CHORD, P_SCALE, P_KEY } },
  { G_ARP, "ACID 303", { P_ACID, P_ACUT, P_ARES, P_AENV } },   { G_ARP, "POLY PAD", { P_PAD, P_PDET, P_PCUT, P_PSWL } },
  { G_FX, "DRIVE", { P_DIST, P_TONE, P_DISTMIX, P_TILT } },    { G_FX, "DELAY", { P_DLYMIX, P_DLYFB, P_DLYTIME, S_NONE } },
  { G_FX, "REVERB", { P_REVMIX, P_REVDEC, P_REVDAMP, S_NONE } },
  { G_FX, "OVERDRIVE", { P_ODON, P_ODRV, P_OTONE, P_OLVL } },  { G_FX, "CHORUS", { P_CHOON, P_CRATE, P_CDEP, P_CMIX } },
  { G_FX, "PHASER", { P_PHAON, P_PRATE, P_PDEP, P_PFB } },     { G_FX, "TREMOLO", { P_TREMON, P_TSPD, P_TDEP, P_TWAVE } },
  { G_FX, "PEDAL EQ", { P_PEQON, P_PBASS, P_PMID, P_PTREB } }, { G_FX, "COMPRESSOR", { P_COMPON, P_CTHR, P_CRAT, P_CATK } },
  { G_FX, "SWITCHES", { P_DISTON, P_DLYON, P_REVON, P_DISTLVL } }, { G_FX, "CHAIN 1-4", { P_FX1, P_FX2, P_FX3, P_FX4 } },
  { G_FX, "CHAIN 5-8", { P_FX5, P_FX6, P_FX7, P_FX8 } },  { G_FX, "EQ", { P_EQLO, P_EQMID, P_EQHI, S_NONE } },
  { G_SEQ, "STEPS", { S_NOTE, S_VEL, S_ACC, S_SLD } },         { G_SEQ, "DRUMS", { S_TRACK, S_DL, S_DP, S_DD } },
  { G_SEQ, "CLOCK", { P_TEMPO, P_SWING, P_GATE, P_SDIV } },     { G_SEQ, "TOOLS", { S_TOOL, S_GO, S_RAND, S_AB } },
  { G_LIVE, "LIVE", { P_DJF, P_ROLL, P_LOOPLVL, S_SCENE } },
  { G_MIX, "MIXER", { P_VOLUME, P_DRUMLVL, P_INPUT, P_INGAIN } }, { G_MIX, "LAYERS", { P_ALVL, P_PLVL, P_DRUMON, P_THEME } },
  { G_MIX, "LINK", { P_LINK, S_DEV, S_PUSH, S_PULL } },
};
#define N_PAGES ((int)(sizeof PAGE / sizeof PAGE[0]))
static int ui_page = 2, ui_cur, ui_track, ui_slot, ui_preset, ui_tool, ui_ab;      /* page, step cursor, drum track, matrix slot, preset */
static int pg_first(int g) { for (int i = 0; i < N_PAGES; i++) if (PAGE[i].g == g) return i; return 0; }
static int pg_drums(void) { return PAGE[ui_page].it[0] == S_TRACK; }
static volatile mw_scene *ui_scene(void) { return &mw_sc[mw_scene_sel]; }

static char *mw_cat(char *d, const char *s) { while (*d) d++; while (*s) *d++ = *s++; *d = 0; return d; }
static void mw_num(float v, int dec, char *b) {
  char t[12]; int n = 0, neg = v < 0.0f; int32_t m = 1;
  for (int i = 0; i < dec; i++) m *= 10;
  int32_t u = (int32_t)((neg ? -v : v) * (float)m + 0.5f);
  if (!u) neg = 0;
  do { t[n++] = (char)('0' + u % 10); u /= 10; if (n == dec) t[n++] = '.'; } while ((u || n <= dec + (dec > 0)) && n < 11);
  if (neg) *b++ = '-';
  while (n) *b++ = t[--n];
  *b = 0;
}
static void mw_note_name(int n, char *b) { b[0] = 0; mw_cat(b, C_KEY[n % 12]); mw_num((float)(n / 12 - 1), 0, b + (b[1] ? 2 : 1)); }
static void mw_ptext(int p, float v, char *b) {
  const MW_PARAM *d = &PARAMS[p];
  b[0] = 0;
  if (d->choices) { mw_cat(b, d->choices[(int)(v - d->min + 0.5f)]); return; }
  if (p == P_CUTOFF || p == P_TONE) { if (v >= 1000.0f) { mw_num(v * 0.001f, v < 10000.0f ? 2 : 1, b); mw_cat(b, "k"); } else { mw_num(v, 0, b); mw_cat(b, "Hz"); } return; }
  if (d->unit[0] == 's' && !d->unit[1]) { if (v < 1.0f) { mw_num(v * 1000.0f, 0, b); mw_cat(b, "ms"); } else { mw_num(v, 2, b); mw_cat(b, "s"); } return; }
  mw_num(v, d->steps ? 0 : p == P_VOLUME ? 2 : p == P_L1RATE || p == P_L2RATE ? 2 : p == P_EQLO || p == P_EQMID || p == P_EQHI ? 1 : 0, b);
  mw_cat(b, d->unit);
}
static int it_param(int it) {                              /* the parameter behind an item, or -1 */
  if (it >= 0) return it;
  if (it == S_MSRC) return P_M1SRC + 3 * ui_slot;
  if (it == S_MDST) return P_M1DST + 3 * ui_slot;
  if (it == S_MAMT) return P_M1AMT + 3 * ui_slot;
  if (it == S_DL || it == S_DP || it == S_DD) return P_D1L + 3 * ui_track + (S_DL - it);
  return -1;
}
/* an item's name, text (b: 24 bytes) and place 0..1. 0: nothing there */
static int it_show(int it, const char **name, char *b, float *t) {
  int p = it_param(it); const volatile mw_scene *s = ui_scene();
  b[0] = 0; *t = 0.0f;
  if (p >= 0) { *name = PARAMS[p].name; mw_ptext(p, MW_GET(p), b); *t = mw_to01(p, MW_GET(p)); return 1; }
  switch (it) {
    case S_MSLOT: *name = "Slot"; mw_num((float)(ui_slot + 1), 0, b); *t = (float)ui_slot / 5.0f; return 1;
    case S_NOTE: *name = "Note"; mw_note_name(s->note[ui_cur], b); *t = (float)s->note[ui_cur] / 127.0f; return 1;
    case S_VEL: *name = "Velocity"; mw_num((float)s->vel[ui_cur], 0, b); *t = (float)s->vel[ui_cur] / 127.0f; return 1;
    case S_ACC: *name = "Accent"; mw_cat(b, s->flags[ui_cur] & MW_ACCENT ? "ON" : "OFF"); *t = (s->flags[ui_cur] & MW_ACCENT) ? 1.0f : 0.0f; return 1;
    case S_SLD: *name = "Slide"; mw_cat(b, s->flags[ui_cur] & MW_SLIDE ? "ON" : "OFF"); *t = (s->flags[ui_cur] & MW_SLIDE) ? 1.0f : 0.0f; return 1;
    case S_TRACK: *name = "Drum"; mw_cat(b, MW_TRACK_NAME[ui_track]); *t = (float)ui_track / 5.0f; return 1;
    case S_SCENE: { *name = "Scene"; char c[2] = { (char)('A' + mw_scene_sel), 0 }; mw_cat(b, c); *t = (float)mw_scene_sel / 3.0f; return 1; }
    case S_TOOL: *name = "Pattern tool"; mw_cat(b, MW_TOOL[ui_tool]); *t = (float)ui_tool / (float)(T_N - 1); return 1;
    case S_GO: *name = "Do it"; mw_cat(b, "TURN >"); return 1;
    case S_RAND: *name = "Randomize"; mw_cat(b, "TURN >"); return 1;
    case S_AB: *name = "Compare"; mw_cat(b, ui_ab ? "SLOT B" : "SLOT A"); *t = (float)ui_ab; return 1;
    case S_PUSH: *name = "Send all"; mw_cat(b, "TURN >"); return 1;
    case S_PULL: *name = "Fetch all"; mw_cat(b, "TURN >"); return 1;
    default: return 0;
  }
}
/* A/B: two whole sounds to switch between. B starts as the 303 of preset 5, as on the JamFlow page */
static float ui_other[P_COUNT]; static uint8_t ui_has_other;
static void ui_ab_set(int b) {
  if (b == ui_ab) return;
  if (!ui_has_other) { for (int p = 0; p < P_COUNT; p++) ui_other[p] = PARAMS[p].def; for (int k = 0; k < FACTORY[4].n; k++) ui_other[FACTORY[4].v[k].p] = FACTORY[4].v[k].v; ui_has_other = 1; }
  for (int p = 0; p < P_COUNT; p++) if (IS_SOUND[p]) { float v = MW_GET(p); MW_SET(p, ui_other[p]); ui_other[p] = v; }
  ui_ab = b;
}
static int ui_step(int v, int d, int n) { v += d; return v < 0 ? 0 : v >= n ? n - 1 : v; }
static float it_acc[4];
/* knob k turned by d detents. Returns the parameter that changed, or -1 */
static int it_turn(int k, float d) {
  int it = PAGE[ui_page].it[k], p = it_param(it);
  volatile mw_scene *s = ui_scene();
  if (p >= 0 && !PARAMS[p].steps) {
    float v = MW_GET(p), lo = PARAMS[p].min, hi = PARAMS[p].max;
    if (p == P_TEMPO) v = mw_floor(v + d + 0.5f);
    else if (p == P_DJF && ((v > 0.0f && v + d * 2.0f < 0.0f) || (v < 0.0f && v + d * 2.0f > 0.0f))) v = 0.0f;   /* stops at the middle */
    else v = mw_from01(p, mw_clamp(mw_to01(p, v) + d * 0.01f, 0.0f, 1.0f));
    MW_SET(p, mw_clamp(v, lo, hi));
    return p;
  }
  it_acc[k] += d; int n = (int)it_acc[k]; if (!n) return -1;
  it_acc[k] -= (float)n;
  if (p >= 0) { MW_SET(p, mw_clamp(MW_GET(p) + (float)n, PARAMS[p].min, PARAMS[p].max)); return p; }
  switch (it) {
    case S_MSLOT: ui_slot = ui_step(ui_slot, n, 6); break;
    case S_NOTE: s->note[ui_cur] = (uint8_t)ui_step(s->note[ui_cur], n, 128); break;
    case S_VEL: s->vel[ui_cur] = (uint8_t)(ui_step(s->vel[ui_cur] >> 3, n, 16) << 3 | 7); break;
    case S_ACC: s->flags[ui_cur] = (uint8_t)((s->flags[ui_cur] & ~MW_ACCENT) | (n > 0 ? MW_ACCENT : 0)); break;
    case S_SLD: s->flags[ui_cur] = (uint8_t)((s->flags[ui_cur] & ~MW_SLIDE) | (n > 0 ? MW_SLIDE : 0)); break;
    case S_TRACK: ui_track = ui_step(ui_track, n, MW_TRACKS); break;
    case S_SCENE: mw_scene_sel = (uint8_t)ui_step(mw_scene_sel, n, MW_SCENES); break;
    case S_TOOL: ui_tool = ui_step(ui_tool, n, T_N); break;
    case S_GO: if (n > 0) mw_tool(mw_scene_sel, ui_tool); it_acc[k] = 0.0f; break;
    case S_RAND: if (n > 0) mw_randomize(); it_acc[k] = 0.0f; break;
    case S_AB: ui_ab_set(n > 0); break;
    case S_PUSH: if (n > 0) lk_push = 1; break;
    case S_PULL: if (n > 0) lk_pull = 1; break;
  }
  return -1;
}
/* a step pressed: on / off, on the drum page off / on / accent */
static void ui_toggle(int i) {
  volatile mw_scene *s = ui_scene();
  ui_cur = i;
  if (pg_drums()) s->drum[ui_track][i] = (uint8_t)((s->drum[ui_track][i] + 1) % 3); else s->flags[i] ^= MW_ON;
}
static int ui_lit(int i) { const volatile mw_scene *s = ui_scene();                          /* 0 off, 1 on, 2 accent */
  return pg_drums() ? s->drum[ui_track][i] : (s->flags[i] & MW_ON) ? 1 + ((s->flags[i] & MW_ACCENT) != 0) : 0; }

/* presets: 18 factory ones, then 9 slots of the player's own (they start with the JamFlow page's nine user patches) */
#define MW_MAGIC 0x32574D53u                               /* "SMW2" */
typedef struct { uint32_t magic, n; uint16_t v[N_USER][P_COUNT]; uint8_t used[N_USER]; } mw_user;
static mw_user usr;
static void mw_move(uint8_t *d, const uint8_t *s, int n) { if (d < s) for (int i = 0; i < n; i++) d[i] = s[i]; else while (n--) d[n] = s[n]; }
/* an older save, in place: n parameters a sound instead of P_COUNT */
static int usr_grow(int got) {
  int o = (int)usr.n; uint8_t *v = (uint8_t *)usr.v;
  if (got < 8 || usr.magic != MW_MAGIC) return 0;
  if (o == P_COUNT) return got == (int)sizeof usr;
  if (o < 110 || o > P_COUNT || got < 8 + N_USER * o * 2 + N_USER) return 0;
  mw_move(usr.used, v + N_USER * o * 2, N_USER);
  for (int i = N_USER; i--;) { mw_move((uint8_t *)usr.v[i], v + i * o * 2, o * 2); for (int p = o; p < P_COUNT; p++) usr.v[i][p] = (uint16_t)(mw_to01(p, PARAMS[p].def) * 65535.0f + 0.5f); }
  usr.n = P_COUNT; return 1;
}
static void usr_check(int ok) { if (!ok || usr.magic != MW_MAGIC || usr.n != P_COUNT) { for (int i = 0; i < N_USER; i++) usr.used[i] = 0; usr.magic = MW_MAGIC; usr.n = P_COUNT; } }
static void ui_preset_name(int n, char *b) {
  b[0] = 0;
  if (n < N_FACTORY || !usr.used[n - N_FACTORY]) mw_cat(b, FACTORY[n].name);
  else { mw_cat(b, "USER PATCH "); mw_num((float)(n - N_FACTORY + 1), 0, b + 11); }
}
static void ui_load(int n) {
  ui_preset = n;
  if (n < N_FACTORY || !usr.used[n - N_FACTORY]) mw_preset(n);
  else for (int p = 0; p < P_COUNT; p++) if (IS_SOUND[p]) MW_SET(p, mw_from01(p, (float)usr.v[n - N_FACTORY][p] * (1.0f / 65535.0f)));
}
static void ui_store(int slot) {                           /* the sound as it is now, into slot 0..8 */
  for (int p = 0; p < P_COUNT; p++) usr.v[slot][p] = (uint16_t)(mw_to01(p, MW_GET(p)) * 65535.0f + 0.5f);
  usr.used[slot] = 1; ui_preset = N_FACTORY + slot;
}
/* everything else worth keeping */
typedef struct { uint32_t magic, n; uint8_t scene, preset, rsv[2]; float v[P_COUNT]; mw_scene sc[MW_SCENES]; } mw_state;
static void st_get(mw_state *s) {
  s->magic = MW_MAGIC; s->n = P_COUNT; s->scene = mw_scene_sel; s->preset = (uint8_t)ui_preset; s->rsv[0] = s->rsv[1] = 0;
  for (int p = 0; p < P_COUNT; p++) s->v[p] = MW_GET(p);
  for (unsigned i = 0; i < sizeof s->sc; i++) ((uint8_t *)s->sc)[i] = ((const volatile uint8_t *)mw_sc)[i];
}
static int st_grow(mw_state *s, int got) {
  int o = (int)s->n, sc = (int)sizeof s->sc;
  if (got < 12 || s->magic != MW_MAGIC) return 0;
  if (o == P_COUNT) return got == (int)sizeof *s;
  if (o < 110 || o > P_COUNT || got < 12 + o * 4 + sc) return 0;
  mw_move((uint8_t *)s->sc, (const uint8_t *)(s->v + o), sc);
  for (int p = o; p < P_COUNT; p++) s->v[p] = PARAMS[p].def;
  s->n = P_COUNT; return 1;
}
static int st_put(const mw_state *s) {                     /* 0: not ours, nothing changed */
  if (s->magic != MW_MAGIC || s->n != P_COUNT) return 0;
  for (int p = 0; p < P_COUNT; p++) if (s->v[p] >= PARAMS[p].min && s->v[p] <= PARAMS[p].max && p != P_ROLL) MW_SET(p, s->v[p]);
  for (unsigned i = 0; i < sizeof s->sc; i++) ((volatile uint8_t *)mw_sc)[i] = ((const uint8_t *)s->sc)[i];
  for (int c = 0; c < MW_SCENES; c++) for (int k = 0; k < MW_STEPS; k++) {
    mw_sc[c].note[k] &= 127; mw_sc[c].vel[k] &= 127; mw_sc[c].flags[k] &= 7;
    for (int t = 0; t < MW_TRACKS; t++) if (mw_sc[c].drum[t][k] > 2) mw_sc[c].drum[t][k] = 1; }
  mw_scene_sel = s->scene % MW_SCENES; ui_preset = s->preset < N_FACTORY + N_USER ? s->preset : 0;
  return 1;
}

/* the six themes of the JamFlow page, after StompFlow's own colours: ground, panel, cell, main, second, text, dim */
static const uint32_t THEME[7][7] = {
  { 0x0A0B12, 0x171B28, 0x2A3146, 0xFF8A0A, 0x0093FC, 0xF6F3EC, 0x9AA0B4 }, { 0x0C1214, 0x152024, 0x2A3E47, 0x63C7D6, 0x87D69B, 0xEDF3F5, 0x94A8B0 },
  { 0x0A0A12, 0x141422, 0x2C2C46, 0xFF2D78, 0x00FFCC, 0xE8E0F0, 0xA098B0 }, { 0x120E09, 0x221A11, 0x433422, 0xF59E0B, 0xFBBF24, 0xF5EBD6, 0xB8A484 },
  { 0x12081E, 0x221238, 0x42266A, 0xFF4ECD, 0x38BDF8, 0xF4EBFF, 0xB7A0D4 }, { 0x07120C, 0x102418, 0x224B32, 0x34D399, 0xA3E635, 0xE6F5EC, 0x8EB89F },
  { 0x160B0A, 0x291512, 0x502A23, 0xFB7185, 0xFDBA74, 0xFAECEA, 0xC29B97 } };
enum { TH_BG, TH_PANEL, TH_CELL, TH_MAIN, TH_TWO, TH_TEXT, TH_DIM };
static uint32_t ui_rgb(int k) { int t = (int)(MW_GET(P_THEME) + 0.5f); return THEME[t < 0 || t > 6 ? 0 : t][k]; }

/* the page's curve, if it has one: filter response, envelope, LFO. x 0..1 -> *y 0..1; 0: none, show the scope */
static const char *ui_curve_name(void) {
  int p = PAGE[ui_page].it[0], g = PAGE[ui_page].g;
  return g == G_SOUND && (p == P_CUTOFF || p == P_SAT) ? "FILTER" : p == P_ATTACK ? "ENVELOPE" : p == P_L1WAVE ? "LFO 1" : p == P_L2WAVE ? "LFO 2" : p == P_ACID ? "303 FILTER" : 0;
}
static float ui_res(float r, float q) { float a = 1.0f - r * r, b = r / q; return -0.5f * mw_log2(a * a + b * b + 1e-9f); }      /* in octaves of level */
static float ui_curve(float x) {
  int p = PAGE[ui_page].it[0];
  if (p == P_CUTOFF || p == P_SAT || p == P_ACID) {
    float f = 20.0f * mw_exp2(x * 9.9658f), r = f / MW_GET(p == P_ACID ? P_ACUT : P_CUTOFF), q, l; int m = p == P_ACID ? 1 : (int)(MW_GET(P_FMODE) + 0.5f);
    q = MW_GET(P_RESO) * 0.01f; q = p == P_ACID ? 0.6f + MW_GET(P_ARES) * 0.55f : 0.7f + q * q * 11.0f;
    l = ui_res(r, q); if (m == 0) l += ui_res(r, 0.7143f); if (m == 2) l += mw_log2(r / q);
    return mw_clamp((l * 6.02f + 36.0f) * (1.0f / 60.0f), 0.0f, 1.0f);
  }
  if (p == P_ATTACK) {
    float a = 0.04f + 0.2f * mw_to01(P_ATTACK, MW_GET(P_ATTACK)), d = 0.06f + 0.22f * mw_to01(P_DECAY, MW_GET(P_DECAY)), r = 0.06f + 0.26f * mw_to01(P_RELEASE, MW_GET(P_RELEASE)), s = MW_GET(P_SUSTAIN) * 0.01f, h = 0.98f - r;
    if (x < a) return 0.95f * x / a;
    if (x < h) return 0.95f * (s + (1.0f - s) * mw_exp2(-6.0f * (x - a) / d));
    return 0.95f * (s + (1.0f - s) * mw_exp2(-6.0f * (h - a) / d)) * mw_exp2(-6.0f * (x - h) / r);
  }
  int two = p == P_L2WAVE, w = (int)(MW_GET(two ? P_L2WAVE : P_L1WAVE) + 0.5f); float q = x * 2.0f; static const float SH[8] = { 0.6f, -0.3f, 0.9f, -0.8f, 0.1f, -0.5f, 0.75f, -0.1f };
  return 0.5f + 0.42f * mw_lfo(w, q - mw_floor(q), SH[(int)(x * 7.99f)]);
}
