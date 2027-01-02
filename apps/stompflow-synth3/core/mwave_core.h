/* SPDX-License-Identifier: Apache-2.0 */
/* StompFlow MWAVE - the sound engine, shared by the VIBE FM and the M-VAVE FM-1 builds.
 * Author: Jonze Ink LLC / StompFlow Studios
 *
 * Plain C, single precision, no libc, no heap. The platform includes it once, after it has defined
 *   MW_PARAM       its parameter struct (id, name, min, max, def, unit, steps, choices)
 *   MW_GET(p)      read parameter p            MW_SET(p, v)  write it
 *   MW_BIG         attribute for big zeroed buffers
 * and, for a smaller machine, the sizes below.
 *
 * Who calls what: mw_render and everything marked (audio) run in the audio flow / interrupt. mw_key, mw_hit, mw_loop_cmd
 * may be called from ONE other flow: they only write a ring or a single word.
 */
#include <stdint.h>
#include "params.h"
#include "presets.h"

#ifndef MW_VOICES
#define MW_VOICES 8
#endif
#ifndef MW_STEREO_FX
#define MW_STEREO_FX 1              /* 1: two delay / reverb channels, 0: one */
#endif
#ifndef MW_SAMPLE
#define MW_SAMPLE float             /* how the delay, reverb and roll keep a sample */
#define MW_PACK(x) (x)
#define MW_UNPACK(x) (x)
#endif
#ifndef MW_DELAY_N
#define MW_DELAY_N (1 << 19)        /* power of two */
#endif
#ifndef MW_ROLL_N
#define MW_ROLL_N (1 << 18)         /* power of two */
#endif
#ifndef MW_LOOP_N
#define MW_LOOP_N (1 << 20)         /* frames the looper holds */
#endif
#ifndef MW_LOOP_DIV
#define MW_LOOP_DIV 1               /* 2: the looper runs at half the sample rate */
#endif
#ifndef MW_COMBS
#define MW_COMBS 8
#define MW_APS 4
#endif
#ifndef MW_FENCE
#define MW_FENCE() __asm__ volatile("" ::: "memory")
#endif
#define MW_FXCH (1 + MW_STEREO_FX)
#define MW_CHUNK 16
#define MW_STEPS 16
#define MW_TRACKS 6
#define MW_SCENES 4
#define MW_SCOPE 128
#define MW_MAXSR 192000

/* ------------------------------------------------------------------ maths --- */
typedef union { float f; int32_t i; uint32_t u; } mw_bits;
static inline float mw_abs(float x) { return x < 0.0f ? -x : x; }
static inline float mw_clamp(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float mw_floor(float x) { float f = (float)(int32_t)x; return f > x ? f - 1.0f : f; }
static float mw_exp2(float x) {
  x = mw_clamp(x, -120.0f, 120.0f);
  float n = mw_floor(x + 0.5f), f = x - n;
  mw_bits b;
  b.f = ((((1.3399931e-3f * f + 9.6184890e-3f) * f + 5.5503288e-2f) * f + 2.4022647e-1f) * f + 6.9314721e-1f) * f + 1.0f;
  b.i += (int32_t)n * (1 << 23);
  return b.f;
}
static float mw_log2(float x) {
  mw_bits b; b.f = x;
  if (b.i <= 0) return -120.0f;
  int32_t e = (b.i >> 23) - 127;
  b.i = (b.i & 0x7FFFFF) | 0x3F800000;
  float m = b.f; if (m > 1.41421356f) { m *= 0.5f; e++; }
  float t = (m - 1.0f) / (m + 1.0f), t2 = t * t;
  return (float)e + t * (2.8853901f + t2 * (0.9617966f + t2 * (0.5770867f + t2 * 0.4115338f)));
}
/* sine of x in turns, any x within +-1e6 */
static float mw_sin(float x) {
  x -= mw_floor(x + 0.5f);                                 /* -0.5 .. 0.5 */
  if (x > 0.25f) x = 0.5f - x; else if (x < -0.25f) x = -0.5f - x;
  float z = x * x;
  return x * (6.2831853f + z * (-41.341702f + z * (81.605249f + z * (-76.705859f + z * 42.058694f))));
}
static inline float mw_soft(float x) {                     /* cubic clip: +-1 at +-1.5, slope 1 at 0 */
  x = mw_clamp(x, -1.5f, 1.5f);
  return x - x * x * x * 0.14814815f;
}
static inline float mw_db(float db) { return mw_exp2(db * 0.16609640f); }
static uint32_t mw_seed = 0x1234567;
static inline float mw_noise(void) { mw_seed = mw_seed * 1664525u + 1013904223u; return (float)(int32_t)mw_seed * 4.656613e-10f; }

/* ------------------------------------------------------- what the player edits --- */
typedef struct { uint8_t flags[MW_STEPS], note[MW_STEPS], vel[MW_STEPS], drum[MW_TRACKS][MW_STEPS]; } mw_scene;
enum { MW_ON = 1, MW_ACCENT = 2, MW_SLIDE = 4 };
static volatile mw_scene mw_sc[MW_SCENES];
static volatile uint8_t mw_scene_sel, mw_scene_now;
static volatile uint8_t mw_run_want;                       /* PLAY as the player left it (own clock) */
static volatile float mw_bend, mw_wheel;                   /* -1..1, 0..1 */
static volatile int32_t mw_root = 48;                      /* the last key, for FOLLOW */
static const char *const MW_TRACK_NAME[MW_TRACKS] = { "KICK", "SNARE", "C.HAT", "O.HAT", "CLAP", "PERC" };
static const uint8_t MW_GM[MW_TRACKS] = { 36, 38, 42, 46, 39, 45 };   /* MIDI channel 10 */

static void mw_kit(int s, int n);
static void mw_scenes_default(void) {
  /* scene A is the JamFlow page's pattern and beat; B, C, D start from it with its two kits and a bare beat */
  static const uint8_t N[16] = { 36,36,48,36, 39,36,43,46, 36,36,48,51, 43,41,39,36 }, V[16] = { 115,85,90,80, 120,80,95,90, 118,80,100,122, 90,85,95,88 };
  for (int s = 0; s < MW_SCENES; s++) {
    for (int k = 0; k < MW_STEPS; k++) {
      mw_sc[s].note[k] = N[k]; mw_sc[s].vel[k] = V[k];
      mw_sc[s].flags[k] = (uint8_t)(((0xFDF7 >> k) & 1) * MW_ON | ((0x0911 >> k) & 1) * MW_ACCENT | ((0x2442 >> k) & 1) * MW_SLIDE);
    }
    mw_kit(s, s);
  }
}
/* drum patterns, two bits a step (0 off, 1 on, 2 accent), step 1 in the lowest: the page's beat, Techno 909, Acid 808, a bare one */
static void mw_kit(int s, int n) {
  static const char *const K[4][MW_TRACKS] = {
    { "2000100020001010", "0000200000002001", "1010101110101010", "0000001000000010", "0000100000001000", "0010010000100101" },
    { "2000200020002010", "0000200000002001", "1121112111211121", "0010001000100010", "0000200000002000", "0001001001001001" },
    { "2001002010002010", "0000200000002000", "1010101110101011", "0000001000000010", "0000100000001001", "0100001001010010" },
    { "2000000000000000", "0000000000000000", "0010001000100010", "0000000000000000", "0000000000000000", "0000000000000000" } };
  for (int t = 0; t < MW_TRACKS; t++) for (int k = 0; k < MW_STEPS; k++) mw_sc[s].drum[t][k] = (uint8_t)(n < 0 ? 0 : K[n & 3][t][k] - '0');
}
/* the page's pattern tools, on scene s */
enum { T_EUCLID, T_MARKOV, T_ROTL, T_ROTR, T_CLEAR, T_909, T_808, T_NODRUMS, T_N };
static const char *const MW_TOOL[T_N] = { "EUCLIDEAN", "MARKOV ACID", "ROTATE <", "ROTATE >", "CLEAR STEPS", "TECHNO 909", "ACID 808", "CLEAR DRUMS" };
static uint32_t mw_rs = 0x2545F491;
static uint32_t mw_rnd(uint32_t n) { mw_rs ^= mw_rs << 13; mw_rs ^= mw_rs >> 17; mw_rs ^= mw_rs << 5; return mw_rs % n; }
static void mw_tool(int s, int t) {
  static const uint8_t SC[8] = { 36, 39, 41, 43, 46, 48, 51, 55 };
  volatile mw_scene *c = &mw_sc[s & 3]; int ix = 0;
  if (t == T_EUCLID) for (int i = 0; i < 16; i++) {
    int g = (i * 7) % 16 < 7; c->flags[i] = (uint8_t)(g ? MW_ON | (i % 4 == 0 ? MW_ACCENT : 0) | (i % 5 == 2 ? MW_SLIDE : 0) : 0);
  } else if (t == T_MARKOV) for (int i = 0; i < 16; i++) {
    uint32_t r = mw_rnd(8); ix += r < 2 ? 2 : r < 5 ? 1 : -1; ix = ix < 0 ? 0 : ix > 7 ? 7 : ix;
    c->note[i] = SC[ix]; c->vel[i] = (uint8_t)(75 + mw_rnd(50));
    c->flags[i] = (uint8_t)((mw_rnd(10) > 1 ? MW_ON : 0) | (mw_rnd(10) > 6 ? MW_ACCENT : 0) | (mw_rnd(100) > 71 ? MW_SLIDE : 0));
  } else if (t == T_ROTL || t == T_ROTR) {
    uint8_t f[16], n[16], v[16];
    for (int i = 0; i < 16; i++) { f[i] = c->flags[i]; n[i] = c->note[i]; v[i] = c->vel[i]; }
    for (int i = 0; i < 16; i++) { int k = (i + (t == T_ROTL ? 1 : 15)) & 15; c->flags[i] = f[k]; c->note[i] = n[k]; c->vel[i] = v[k]; }
  } else if (t == T_CLEAR) for (int i = 0; i < 16; i++) c->flags[i] = 0;
  else if (t == T_909) mw_kit(s & 3, 1); else if (t == T_808) mw_kit(s & 3, 2); else if (t == T_NODRUMS) mw_kit(s & 3, -1);
}
/* the page's Randomize: the same eleven values, in its ranges */
static void mw_randomize(void) {
#define RN(a, b) ((a) + ((b) - (a)) * (float)mw_rnd(10001) * 1e-4f)
  MW_SET(P_OSC1, RN(0, 100)); MW_SET(P_OSC2, RN(0, 100)); MW_SET(P_PWM, RN(15, 85)); MW_SET(P_DETUNE, RN(-20, 20)); MW_SET(P_SUB, RN(0, 76));
  MW_SET(P_CUTOFF, RN(200, 5700)); MW_SET(P_RESO, RN(0, 91)); MW_SET(P_ENVAMT, RN(-15, 50)); MW_SET(P_DECAY, RN(0.08f, 0.98f)); MW_SET(P_SUSTAIN, RN(0, 85)); MW_SET(P_DIST, RN(0, 52));
}
static void mw_preset(int n) {                             /* the sound only: mixer, tempo and pattern stay */
  if (n < 0 || n >= N_FACTORY + N_USER) return;
  for (int p = 0; p < P_COUNT; p++) {
    float v = PARAMS[p].def;
    if (!IS_SOUND[p]) continue;
    for (int k = 0; k < FACTORY[n].n; k++) if (FACTORY[n].v[k].p == p) v = FACTORY[n].v[k].v;
    MW_SET(p, v);
  }
}
/* frequencies and times move evenly under the hand on a logarithmic scale */
static int mw_is_log(int p) { return PARAMS[p].min > 0.0f && PARAMS[p].max > PARAMS[p].min * 20.0f && !PARAMS[p].steps; }
static float mw_to01(int p, float v) {
  const MW_PARAM *d = &PARAMS[p];
  float t = mw_is_log(p) ? mw_log2(v / d->min) / mw_log2(d->max / d->min) : (v - d->min) / (d->max - d->min);
  return mw_clamp(t, 0.0f, 1.0f);
}
static float mw_from01(int p, float t) {
  const MW_PARAM *d = &PARAMS[p];
  float v = mw_is_log(p) ? d->min * mw_exp2(t * mw_log2(d->max / d->min)) : d->min + t * (d->max - d->min);
  if (d->steps) v = mw_floor(v + 0.5f);
  return mw_clamp(v, d->min, d->max);
}

/* ----------------------------------------------------------------- input ring --- */
#define MW_QN 64
static volatile struct { uint8_t kind, note; float vel; } mw_q[MW_QN];   /* kind 0 key, 1 drum hit */
static volatile uint32_t mw_qw, mw_qr;
static void mw_push(int kind, int note, float vel) {
  uint32_t w = mw_qw;
  if (w - mw_qr >= MW_QN) return;
  mw_q[w % MW_QN].kind = (uint8_t)kind; mw_q[w % MW_QN].note = (uint8_t)note; mw_q[w % MW_QN].vel = vel;
  MW_FENCE();
  mw_qw = w + 1;
}
static void mw_key(int note, float vel) { if (note >= 0 && note < 128) mw_push(0, note, vel); }   /* vel 0: up */
static void mw_hit(int track, float vel) { if (track >= 0 && track < MW_TRACKS) mw_push(1, track, vel); }

/* ---------------------------------------------------------------- the audio side --- */
static float SR_ = 44100.0f, P[P_COUNT];                   /* this block's parameters */
typedef struct {
  float ph1, ph2, phs, pitch, target, env, vel, acc, t;    /* pitch in MIDI notes; t seconds since the key went down */
  float s1, s2, s3, s4, amp, pl, pr;
  float pa, aenv, a1, a2, pp1, pp2, penv, q1, q2;            /* the 303 and the pad under this note */
  uint8_t pad;                                             /* 0 off, 1 swelling, 2 letting go */
  uint32_t age;
  uint8_t note, src, stage;                                /* src 0 keys, 1 sequencer, 2 arp; stage 0 off 1 a 2 d/s 3 r */
} mw_voice;
static mw_voice mw_v[MW_VOICES];
static uint32_t mw_age;
static float mw_lp1, mw_lp2, mw_l1, mw_l2, mw_sh1, mw_sh2;  /* LFO phases and values */
static float E_ai, E_dc, E_s, E_s2, E_rc;

static mw_voice *mw_pick(void) {
  mw_voice *b = 0;
  for (int i = 0; i < MW_VOICES; i++) if (!mw_v[i].stage && !mw_v[i].pad) return &mw_v[i];
  for (int i = 0; i < MW_VOICES; i++) if (!mw_v[i].stage && (!b || mw_v[i].penv < b->penv)) b = &mw_v[i];
  if (b) return b;
  for (int i = 0; i < MW_VOICES; i++)
    if (mw_v[i].stage == 3 && (!b || mw_v[i].env < b->env)) b = &mw_v[i];
  if (b) return b;
  b = &mw_v[0];
  for (int i = 1; i < MW_VOICES; i++) if ((int32_t)(mw_v[i].age - b->age) < 0) b = &mw_v[i];
  return b;
}
static mw_voice *mw_start(mw_voice *v, int note, float vel, float acc, int src) {
  float g = P[P_GLIDE];
  static float last = 60.0f;
  v->target = (float)note;
  v->pitch = (P[P_VOICING] > 0.5f && g > 1.0f) ? (v->stage ? v->pitch : last) : (float)note;
  if (!v->stage) { v->env = 0.0f; v->s1 = v->s2 = v->s3 = v->s4 = 0.0f; v->amp = 0.0f; }
  v->note = (uint8_t)note; v->src = (uint8_t)src; v->stage = 1; v->vel = vel; v->acc = acc; v->t = 0.0f; v->age = ++mw_age;
  float a = P[P_SPREAD] * 0.01f * ((mw_age & 1) ? 1.0f : -1.0f) * (0.5f + 0.5f * (float)((mw_age >> 1) & 1));
  v->pl = 1.0f - (a > 0.0f ? a : 0.0f); v->pr = 1.0f + (a < 0.0f ? a : 0.0f);
  last = (float)note;
  if (P[P_ACID] > 0.5f) v->aenv = 1.0f;
  if (P[P_PAD] > 0.5f) v->pad = 1;
  if (P[P_LRETR] > 0.5f) { int n = 0; for (int i = 0; i < MW_VOICES; i++) n += mw_v[i].stage && mw_v[i].stage != 3; if (n < 2) { mw_lp1 = mw_lp2 = 0.0f; } }
  return v;
}
static uint8_t mw_hard;                                    /* 1: let go whatever GATE MODE says (stop, panic) */
static void mw_release(int note, int src) {                /* note -1: all of that source */
  for (int i = 0; i < MW_VOICES; i++)
    if (mw_v[i].src == src && (note < 0 || mw_v[i].note == note) && mw_v[i].stage && mw_v[i].stage != 3) {
      if (mw_v[i].pad) mw_v[i].pad = 2;
      if (P[P_EGATE] > 0.5f || mw_hard) mw_v[i].stage = 3;  /* GATE MODE off: every note runs its attack and decay out */
    }
}
/* keys: mono keeps a stack (last note wins), poly takes a voice each */
static uint8_t mw_stack[16]; static int mw_sn;
static void mw_play_on(int note, float vel) {
  if (P[P_VOICING] > 0.5f) {
    int held = mw_sn > 0;
    if (mw_sn < 16) mw_stack[mw_sn++] = (uint8_t)note;
    mw_voice *v = &mw_v[0];
    if (held && v->src == 0 && v->stage && v->stage != 3) { v->target = (float)note; v->note = (uint8_t)note;   /* legato */
      if (P[P_RETRIG] > 0.5f) { v->stage = 1; v->vel = vel; v->t = 0.0f; if (P[P_ACID] > 0.5f) v->aenv = 1.0f; } }
    else mw_start(v, note, vel, 0.0f, 0);
  } else mw_start(mw_pick(), note, vel, 0.0f, 0);
}
static void mw_play_off(int note) {
  int k = 0;
  for (int i = 0; i < mw_sn; i++) if (mw_stack[i] != note) mw_stack[k++] = mw_stack[i];
  int was = mw_sn; mw_sn = k;
  if (P[P_VOICING] > 0.5f && was > k && k > 0 && mw_v[0].src == 0) { mw_v[0].target = (float)mw_stack[k-1]; mw_v[0].note = mw_stack[k-1]; return; }
  mw_release(note, 0);
}

/* --- arpeggiator: the held notes, walked in time --- */
static uint8_t arp_set[128]; static int arp_n, arp_i, arp_last = -1, arp_was; static int32_t arp_tick = -1;
static int32_t arp_p16; static float arp_fr, arp_gate;
static void mw_note_now(int note, float vel) {
  if (vel > 0.0f) {
    if (P[P_ARP] > 0.5f) { if (!arp_set[note]) { arp_set[note] = (uint8_t)(1 + (int)(vel * 126.0f)); if (!arp_n++) { arp_i = -1; arp_p16 = 0; arp_fr = 0.0f; arp_tick = -1; } } }
    else mw_play_on(note, vel);
  } else {
    if (arp_set[note]) { arp_set[note] = 0; arp_n--; }
    mw_play_off(note);
  }
}
static void arp_step(void) {
  int ord[32], n = 0, oct = (int)P[P_AOCT], mode = (int)P[P_AMODE], tot, k;
  for (int i = 0; i < 128 && n < 32; i++) if (arp_set[i]) ord[n++] = i;
  if (!n) return;
  tot = n * oct; arp_i++;
  if (mode == 0) k = arp_i % tot;
  else if (mode == 1) k = tot - 1 - arp_i % tot;
  else if (mode == 2) { int c = tot > 1 ? 2 * tot - 2 : 1; k = arp_i % c; if (k >= tot) k = c - k; }
  else k = (int)((mw_noise() * 0.5f + 0.5f) * (float)tot) % tot;
  int note = ord[k % n] + 12 * (k / n);
  float vel = (float)arp_set[ord[k % n]] * (1.0f / 127.0f);
  while (note > 127) note -= 12;
  mw_release(-1, 2);
  mw_start(P[P_VOICING] > 0.5f ? &mw_v[0] : mw_pick(), note, vel, 0.0f, 2);
  arp_last = note;
}

/* --- what a key means: HOLD, CHORD, SCALE. Each key remembers what it started --- */
static uint8_t km[128][3], kn[128], phys[128]; static int phys_n;
static int mw_scaled(int n) {
  static const uint16_t S[7] = { 0xFFF, 0xAB5, 0x5AD, 0x6AD, 0x295, 0x4A9, 0x4E9 };
  int s = (int)P[P_SCALE], key = (int)P[P_KEY];
  for (int d = 0; d < 12; d++) if ((S[s] >> ((n - d - key + 144) % 12)) & 1) return n - d < 0 ? n : n - d;
  return n;
}
static void mw_keys_up(int note) { for (int i = 0; i < kn[note]; i++) mw_note_now(km[note][i], 0.0f); kn[note] = 0; }
static void mw_note_in(int note, float vel) {              /* (audio) a key, from the panel or MIDI; vel 0 = up */
  int hold = P[P_HOLD] > 0.5f;
  if (vel > 0.0f) {
    if (hold && !phys_n) for (int i = 0; i < 128; i++) if (kn[i]) mw_keys_up(i);      /* a new chord replaces the latched one */
    if (!phys[note]) { phys[note] = 1; phys_n++; }
    if (kn[note]) mw_keys_up(note);
    int c = (int)P[P_CHORD], k = 0, r = mw_scaled(note);
    km[note][k++] = (uint8_t)r;
    if (c == 1) { int t = P[P_SCALE] > 0.5f ? mw_scaled(note + 4) : note + 4; if (t == r) t = r + 3;
                  km[note][k++] = (uint8_t)(t > 127 ? r : t); km[note][k++] = (uint8_t)(r + 7 > 127 ? r : mw_scaled(r + 7)); }
    if (c == 2) { km[note][k++] = (uint8_t)(r + 7 > 127 ? r : r + 7); km[note][k++] = (uint8_t)(r + 12 > 127 ? r : r + 12); }
    if (c == 3) km[note][k++] = (uint8_t)(r + 12 > 127 ? r : r + 12);
    kn[note] = (uint8_t)k;
    for (int i = 0; i < k; i++) mw_note_now(km[note][i], vel);
    mw_root = note;
  } else {
    if (phys[note]) { phys[note] = 0; phys_n--; }
    if (!hold && kn[note]) mw_keys_up(note);
  }
}
static volatile uint32_t mw_panic_req;                     /* counted up: all notes off */
static void mw_all_off(void) {
  for (int i = 0; i < 128; i++) { kn[i] = 0; phys[i] = 0; arp_set[i] = 0; }
  phys_n = 0; arp_n = 0; mw_sn = 0; mw_hard = 1;
  for (int s = 0; s < 3; s++) mw_release(-1, s);
  mw_hard = 0;
}

/* --- drums: six made from sines and noise --- */
static struct { float ph, e, ec, pe, pc, f, l, hp, bp, lp; int n; } mw_d[MW_TRACKS];
static void mw_drum_on(int t, float vel) {
  float dec = P[P_D1D + 3 * t] * 0.01f, tune = mw_exp2(P[P_D1P + 3 * t] * (1.0f / 12.0f));
  static const float T[MW_TRACKS] = { 0.34f, 0.17f, 0.045f, 0.30f, 0.16f, 0.20f }, F[MW_TRACKS] = { 47.0f, 182.0f, 7800.0f, 7200.0f, 1150.0f, 330.0f };
  float lvl = P[P_D1L + 3 * t] * 0.01f;
  mw_d[t].l = vel * lvl; mw_d[t].e = 1.0f; mw_d[t].pe = 1.0f; mw_d[t].n = 0; mw_d[t].ph = 0.0f;
  mw_d[t].ec = mw_exp2(-4.0f / (T[t] * dec * SR_)); mw_d[t].pc = mw_exp2(-1.44f / ((t == 0 ? 0.028f : 0.02f) * SR_));
  mw_d[t].f = F[t] * tune / SR_;
  if (t == 2) mw_d[3].e *= 0.05f;                          /* the closed hat chokes the open one */
}
static void mw_drums(float *l, float *r, int n, float vol) {
  static const float PAN[MW_TRACKS] = { 0.0f, -0.1f, 0.25f, 0.3f, -0.25f, 0.4f };
  for (int t = 0; t < MW_TRACKS; t++) {
    if (mw_d[t].e < 1e-4f) continue;
    float g = mw_d[t].l * vol * 0.8f, gl = g * (1.0f - PAN[t]), gr = g * (1.0f + PAN[t]);
    float w = mw_clamp(mw_d[t].f * 6.2831853f, 0.0f, 1.2f);
    for (int i = 0; i < n; i++) {
      float s, x;
      mw_d[t].e *= mw_d[t].ec; mw_d[t].pe *= mw_d[t].pc;
      if (t == 0) {
        mw_d[t].ph += mw_d[t].f * (1.0f + 6.0f * mw_d[t].pe);
        s = mw_soft(mw_sin(mw_d[t].ph) * 1.5f) * mw_d[t].e + (mw_d[t].pe > 0.9f ? mw_noise() * 0.15f : 0.0f);
      } else if (t == 5) {
        mw_d[t].ph += mw_d[t].f * (1.0f + 0.8f * mw_d[t].pe);
        s = mw_sin(mw_d[t].ph) * mw_d[t].e * 0.8f;
      } else if (t == 1) {
        x = mw_noise(); mw_d[t].lp += (x - mw_d[t].lp) * 0.18f;
        mw_d[t].ph += mw_d[t].f * (1.0f + 0.9f * mw_d[t].pe);
        s = (mw_sin(mw_d[t].ph) * 0.55f * mw_d[t].e + (x - mw_d[t].lp) * 0.6f) * mw_d[t].e;
      } else {                                             /* hats and clap: noise through a resonant band */
        x = mw_noise();
        mw_d[t].lp += w * mw_d[t].bp; mw_d[t].hp = x - mw_d[t].lp - (t == 4 ? 0.5f : 0.9f) * mw_d[t].bp; mw_d[t].bp += w * mw_d[t].hp;
        mw_d[t].bp = mw_clamp(mw_d[t].bp, -4.0f, 4.0f); mw_d[t].lp = mw_clamp(mw_d[t].lp, -4.0f, 4.0f);
        float e = mw_d[t].e;
        if (t == 4) { float ms = (float)mw_d[t].n * 1000.0f / SR_; if (ms < 30.0f) { float f = ms * 0.1f; e = 1.0f - 0.85f * (f - mw_floor(f)); } }
        s = (t == 4 ? mw_d[t].bp : mw_d[t].hp * 0.55f) * e * 0.5f;
      }
      mw_d[t].n++;
      if (mw_d[t].ph >= 1.0f) mw_d[t].ph -= 1.0f;
      l[i] += s * gl; r[i] += s * gr;
    }
  }
}

/* --- voices --- */
static inline float mw_saw(float p, float dt, float idt) {
  float s = 2.0f * p - 1.0f;
  if (p < dt) { float t = p * idt; s -= t + t - t * t - 1.0f; }
  else if (p > 1.0f - dt) { float t = (p - 1.0f) * idt; s -= t * t + t + t + 1.0f; }
  return s;
}
static inline float mw_pulse(float p, float dt, float idt, float d) {
  float q = p + d; if (q >= 1.0f) q -= 1.0f;
  return mw_saw(p, dt, idt) - mw_saw(q, dt, idt);
}
static float mw_lfo(int w, float p, float sh) {
  if (w == 0) return mw_sin(p);
  if (w == 1) return 1.0f - 4.0f * mw_abs(p - 0.5f);
  if (w == 2) return p < 0.5f ? 1.0f : -1.0f;
  if (w == 3) return 1.0f - 2.0f * p;
  return sh;
}
/* the page's two extra sources under a note: an octave-down 303 with its own quick filter sweep, and a slow pair of saws */
static void mw_layers(mw_voice *v, float *l, float *r, int n) {
  float f = 440.0f * mw_exp2((v->pitch + mw_bend * P[P_BEND] - 69.0f) * (1.0f / 12.0f)) / SR_;
  if (v->aenv > 1e-4f) {
    float lv = P[P_ACID] > 0.5f ? P[P_ALVL] * 0.0042f * (0.6f + 0.4f * v->vel) : 0.0f, d = mw_clamp(f * 0.5f, 1e-5f, 0.45f), id = 1.0f / d;
    float pk = P[P_ACUT] + P[P_AENV] * 42.0f * (1.0f + 0.4f * v->acc), e = v->aenv * v->aenv, fc = mw_clamp(P[P_ACUT] + (pk - P[P_ACUT]) * e, 30.0f, SR_ * 0.4f);
    float th = fc / SR_ * 0.5f, g = mw_sin(th) / mw_sin(th + 0.25f), k = 1.0f / (0.6f + P[P_ARES] * 0.55f), a = 1.0f / (1.0f + g * (g + k)), dc = mw_exp2(-10.0f / (0.28f * SR_)), c = 1.0f / (1.0f + P[P_ARES] * 0.035f);
    for (int j = 0; j < n; j++) {
      float x = mw_saw(v->pa, d, id), hp = (x - (g + k) * v->a1 - v->a2) * a, bp = g * hp + v->a1, lp = g * bp + v->a2;
      v->a1 = g * hp + bp; v->a2 = g * bp + lp;
      if ((v->pa += d) >= 1.0f) v->pa -= 1.0f;
      v->aenv *= dc;
      x = mw_soft(lp * c) * v->aenv * lv * 2.2f; l[j] += x; r[j] += x;
    }
  }
  if (v->pad) {
    float q = mw_exp2(P[P_PDET] * (1.0f / 1200.0f)), d1 = mw_clamp(f / q, 1e-5f, 0.45f), d2 = mw_clamp(f * q, 1e-5f, 0.45f), i1 = 1.0f / d1, i2 = 1.0f / d2;
    float c = 1.0f - mw_exp2(-9.0647f * P[P_PCUT] / SR_), lv = P[P_PAD] > 0.5f ? P[P_PLVL] * 0.0042f : 0.0f, up = 1.0f / (0.18f * SR_), dn = mw_exp2(-7.0f / (P[P_PSWL] * SR_));
    for (int j = 0; j < n; j++) {
      if (v->pad == 1) { v->penv += up; if (v->penv > 1.0f) v->penv = 1.0f; } else { v->penv *= dn; if (v->penv < 3e-4f) { v->penv = 0.0f; v->pad = 0; break; } }
      v->q1 += (mw_saw(v->pp1, d1, i1) - v->q1) * c; v->q2 += (mw_saw(v->pp2, d2, i2) - v->q2) * c;
      if ((v->pp1 += d1) >= 1.0f) v->pp1 -= 1.0f;
      if ((v->pp2 += d2) >= 1.0f) v->pp2 -= 1.0f;
      float e = v->penv * lv; l[j] += (v->q1 * 0.75f + v->q2 * 0.25f) * e; r[j] += (v->q1 * 0.25f + v->q2 * 0.75f) * e;
    }
  }
}
static void mw_voices(float *l, float *r, int n) {
  float inv = 1.0f / SR_, dtc = (float)n * inv;
  float det = mw_exp2((P[P_SEMI] + P[P_DETUNE] * 0.01f) * (1.0f / 12.0f));
  float fd = P[P_FDRIVE] * 0.01f, fdg = 0.6f * (1.0f + 2.5f * fd), fdo = 1.0f / (0.6f * (1.0f + 1.4f * fd)), sat = P[P_SAT] * 0.01f; int mat = P[P_MATON] > 0.5f;
  float lcut = mw_log2(P[P_CUTOFF]), glide = P[P_GLIDE] > 1.0f ? 1.0f - mw_exp2(-dtc * 4320.0f / P[P_GLIDE]) : 1.0f;
  int mode = (int)P[P_FMODE], w1 = (int)P[P_WAVE];
  float nz = P[P_NOISE] * 0.01f, maxc = SR_ * 0.45f > 18000.0f ? 18000.0f : SR_ * 0.45f;
  for (int i = 0; i < MW_VOICES; i++) {
    mw_voice *v = &mw_v[i];
    if (!v->stage) { if (v->pad || v->aenv > 1e-4f) mw_layers(v, l, r, n); continue; }
    v->t += dtc;
    float l1 = mw_l1, m[9] = { 0 };
    if (P[P_L1DLY] > 1.0f) l1 *= mw_clamp(v->t * 1000.0f / P[P_L1DLY], 0.0f, 1.0f);
    for (int k = 0; k < 6 && mat; k++) {
      float a = P[P_M1AMT + 3 * k] * 0.01f, s;
      if (a == 0.0f) continue;
      switch ((int)P[P_M1SRC + 3 * k]) {
        case 0: s = l1; break; case 1: s = mw_l2; break; case 2: s = v->env; break; case 3: s = v->vel; break;
        case 4: s = mw_wheel; break; case 5: s = mw_bend; break; default: s = ((float)v->note - 60.0f) * (1.0f / 36.0f); }
      m[(int)P[P_M1DST + 3 * k]] += s * a;
    }
    v->pitch += (v->target - v->pitch) * glide;
    float pit = v->pitch + mw_bend * P[P_BEND] + m[3] * 12.0f;
    float dt = mw_clamp(440.0f * mw_exp2((pit - 69.0f) * (1.0f / 12.0f)) * inv, 1e-5f, 0.45f);
    float dt2 = mw_clamp(dt * det, 1e-5f, 0.45f), dts = dt * 0.5f, i1 = 1.0f / dt, i2 = 1.0f / dt2, is = i1 * 2.0f;
    float pw = mw_clamp(P[P_PWM] * 0.01f + m[2] * 0.45f, 0.04f, 0.96f);
    float g1 = mw_clamp(P[P_OSC1] * 0.01f + m[4], 0.0f, 1.5f) * 0.5f, g2 = mw_clamp(P[P_OSC2] * 0.01f + m[5], 0.0f, 1.5f) * 0.5f,
          gs = mw_clamp(P[P_SUB] * 0.01f + m[6], 0.0f, 1.5f) * 0.45f;
    float oct = P[P_ENVAMT] * 0.06f * v->env + P[P_KEYTRK] * 0.01f * (pit - 60.0f) * (1.0f / 12.0f)
              + P[P_VELFLT] * 0.01f * (v->vel - 0.7f) * 2.0f + m[0] * 3.0f + v->acc * 0.9f;
    float fc = mw_clamp(mw_exp2(lcut + oct), 20.0f, maxc);
    float res = mw_clamp(P[P_RESO] * 0.01f + m[1] + v->acc * 0.08f, 0.0f, 0.98f), q = 0.7f + res * res * 11.0f;
    float th = fc * inv * 0.5f, g = mw_sin(th) / mw_sin(th + 0.25f);                    /* tan(pi fc / sr) */
    float k1 = 1.0f / q, a1 = 1.0f / (1.0f + g * (g + k1)), b1 = 1.0f / (1.0f + g * (g + 1.4f));
    float comp = 1.0f / (1.0f + 0.35f * res * res * 3.0f);
    float sd = mw_clamp(sat + m[8], 0.0f, 1.5f), sg = 0.5f * (1.0f + 3.0f * sd), so = 1.6f / (1.0f + 1.1f * sd);
    float ve = 1.0f - P[P_VELAMP] * 0.01f * (1.0f - v->vel);
    float amp = mw_clamp(ve * (1.0f + v->acc * 0.35f) * (1.0f + m[7]), 0.0f, 2.0f) * comp, da = (amp - v->amp) / (float)n;
    for (int j = 0; j < n; j++) {
      if (v->stage == 1) { v->env += E_ai; if (v->env >= 1.0f) { v->env = 1.0f; v->stage = 2; } }
      else if (v->stage == 2) { v->env = E_s2 + (v->env - E_s2) * E_dc; if (E_s2 < 1e-6f && v->env < 2e-3f) v->stage = 3; }
      else { v->env *= E_rc; if (v->env < 2e-4f) { v->stage = 0; v->env = 0.0f; break; } }
      float x = g1 * (w1 == 0 ? mw_saw(v->ph1, dt, i1) : w1 == 1 ? mw_pulse(v->ph1, dt, i1, 0.5f) : 4.0f * mw_abs(v->ph1 - 0.5f) - 1.0f)
              + g2 * mw_pulse(v->ph2, dt2, i2, pw) + gs * mw_pulse(v->phs, dts, is, 0.5f) + nz * mw_noise();
      if ((v->ph1 += dt) >= 1.0f) v->ph1 -= 1.0f;
      if ((v->ph2 += dt2) >= 1.0f) v->ph2 -= 1.0f;
      if ((v->phs += dts) >= 1.0f) v->phs -= 1.0f;
      x = mw_soft(x * sg) * so;
      float hp = (x - (g + k1) * v->s1 - v->s2) * a1, bp = g * hp + v->s1, lp = g * bp + v->s2;
      v->s1 = g * hp + bp; v->s2 = g * bp + lp;
      float y = mode == 2 ? bp * k1 : lp;
      y = mw_soft(y * fdg) * fdo;
      if (mode == 0) {
        hp = (y - (g + 1.4f) * v->s3 - v->s4) * b1; bp = g * hp + v->s3; lp = g * bp + v->s4;
        v->s3 = g * hp + bp; v->s4 = g * bp + lp; y = lp;
      }
      v->amp += da;
      y *= v->env * v->amp;
      l[j] += y * v->pl; r[j] += y * v->pr;
    }
    if (v->pad || v->aenv > 1e-4f) mw_layers(v, l, r, n);
  }
}

/* --- pedals, looper, master --- */
static MW_SAMPLE mw_dl[MW_DELAY_N * MW_FXCH] MW_BIG, mw_rl[MW_ROLL_N * MW_FXCH] MW_BIG;
static int16_t mw_lb[MW_LOOP_N * MW_FXCH] MW_BIG;
/* comb and all-pass lengths at 44.1 kHz; the room for them grows with the highest rate the platform runs */
#ifndef MW_REV_SCALE
#define MW_REV_SCALE 5
#endif
static const uint16_t CL[8] = { 1116, 1277, 1422, 1617, 1188, 1356, 1491, 1557 }, AL[4] = { 556, 341, 441, 225 };
#define MW_REV_N ((MW_COMBS * 1660 + MW_APS * 600) * MW_REV_SCALE * MW_FXCH)
static MW_SAMPLE mw_rv[MW_REV_N] MW_BIG;
static int mw_cp[2][8], mw_ap[2][4], mw_cn[2][8], mw_an[2][4]; static MW_SAMPLE *mw_cb[2][8], *mw_ab[2][4];
static float mw_cl[2][8];
static uint32_t mw_dw; static float mw_dlen = 1000.0f;
static float tn[2], tl[2], th_[2], eql[2], eqh[2], dj[2][2], lim = 0.0f, vol_ = 0.0f;
static uint32_t rl_w, rl_from; static int rl_len, rl_pos, rl_was;
enum { LP_EMPTY, LP_REC, LP_PLAY, LP_DUB, LP_STOP };
static volatile uint8_t mw_lstate, mw_larm; static volatile uint32_t mw_llen, mw_lpos;
static volatile uint32_t mw_lcmd;                          /* counter << 8 | command: 1 rec / dub, 2 play / stop, 3 clear */
static uint32_t lcmd_done; static float lp_in[2], lp_out[2], lp_prev[2]; static int lp_div;
static void mw_loop_cmd(int c) { mw_lcmd = (((mw_lcmd >> 8) + 1) << 8) | (uint32_t)c; }
static volatile float mw_pk[4], mw_rms[4];                 /* in, unused, out L, out R */
static volatile uint8_t mw_clip;
static volatile int8_t mw_scope[MW_SCOPE]; static volatile uint32_t mw_scw; static int sc_div;

/* --- the pedalboard: StompFlow's nine pedals, in the order the player puts them ---
 * FX1..FX9 name the pedal in each place (0: none). A pedal is at most once in the chain. The footswitches fade over 10 ms;
 * delay and reverb let their tails ring out when they are switched off or taken away. Knobs 0..100 mean what they mean in
 * StompFlow's own audioEngine.js (rates, depths, shelves, threshold). */
enum { PD_NONE, PD_DIST, PD_OD, PD_DLY, PD_REV, PD_CHO, PD_PHA, PD_TREM, PD_EQ, PD_COMP, PD_N = PD_COMP };
#ifndef MW_CHO_N
#define MW_CHO_N 8192               /* power of two, over 30 ms at the highest rate */
#endif
static MW_SAMPLE mw_ch[MW_CHO_N * MW_FXCH] MW_BIG;
static float pd_g[PD_N + 1], pd_pk[PD_N + 1]; static volatile float mw_pedpk[PD_N + 1];
static uint32_t ch_w; static float ch_ph, ph_ph, tr_ph, tr_g = 1.0f, od_t[2], ap[2][4], ap_o[2], pq_l[2], pq_h[2], pq_m[2][2], cp_e, cp_g = 1.0f;
static inline float mw_tank(float fc) { float t = mw_clamp(fc / SR_, 1e-5f, 0.45f) * 0.5f; return mw_sin(t) / mw_sin(t + 0.25f); }   /* tan(pi fc / sr) */
static float pd_lp(float fc) { return 1.0f - mw_exp2(-9.0647f * fc / SR_); }

static void pd_dist(float *l, float *r, int n) {
  float d = P[P_DIST] * 0.01f, m = P[P_DISTMIX] * 0.01f, g = 1.0f + d * d * 24.0f, o = 1.0f / (1.0f + d * 1.6f), c = pd_lp(P[P_TONE]), lv = P[P_DISTLVL] * (1.0f / 70.0f);
  if (d < 0.005f) m = 0.0f;
  for (int i = 0; i < n; i++) {
    tn[0] += (mw_soft(l[i] * g) * o - tn[0]) * c; tn[1] += (mw_soft(r[i] * g) * o - tn[1]) * c;
    l[i] = (l[i] + (tn[0] - l[i]) * m) * lv; r[i] = (r[i] + (tn[1] - r[i]) * m) * lv;
  }
}
static void pd_od(float *l, float *r, int n) {             /* softer, and not symmetric: even harmonics */
  float d = P[P_ODRV] * 0.01f, g = 1.0f + 3.0f * d + 8.0f * d * d, o = (1.0f / (1.0f + 1.5f * d)) * P[P_OLVL] * (1.0f / 65.0f), c = pd_lp(1000.0f + P[P_OTONE] * 60.0f), b = 0.25f * d, b0 = mw_soft(b);
  for (int i = 0; i < n; i++) {
    od_t[0] += (mw_soft(l[i] * g + b) - b0 - od_t[0]) * c; od_t[1] += (mw_soft(r[i] * g + b) - b0 - od_t[1]) * c;
    l[i] = od_t[0] * o; r[i] = od_t[1] * o;
  }
}
static void pd_dly(float *l, float *r, int n, float per, float g, float g1) {
  static const float DT[6] = { 0.5f, 1, 2, 3, 4, 6 };
  float want = P[P_DLYMS] > 0.5f ? P[P_DLYMS] * 0.001f * SR_ : DT[(int)P[P_DLYTIME]] / per, fb = P[P_DLYFB] * 0.01f, mx = P[P_DLYMIX] * 0.01f;
  while (want > (float)(MW_DELAY_N - 64)) want *= 0.5f;
  if (want < 16.0f) want = 16.0f;
  for (int i = 0; i < n; i++, g += g1) {
    mw_dlen += (want - mw_dlen) * 0.0004f;
    int di = (int)mw_dlen; float df = mw_dlen - (float)di, in[2] = { l[i] * g, r[i] * g }, out[2];
    if (!MW_STEREO_FX) in[0] = 0.5f * (in[0] + in[1]);
    for (int c = 0; c < MW_FXCH; c++) {
      float x = MW_UNPACK(mw_dl[((mw_dw - (uint32_t)di) & (MW_DELAY_N - 1)) * MW_FXCH + c]), y = MW_UNPACK(mw_dl[((mw_dw - (uint32_t)di - 1) & (MW_DELAY_N - 1)) * MW_FXCH + c]);
      out[c] = x + (y - x) * df;
      mw_dl[mw_dw * MW_FXCH + c] = MW_PACK(mw_clamp(in[c] + out[c] * fb + 1e-18f, -1.9f, 1.9f));
    }
    mw_dw = (mw_dw + 1) & (MW_DELAY_N - 1);
    l[i] += out[0] * mx; r[i] += out[MW_FXCH - 1] * mx;
  }
}
static void pd_rev(float *l, float *r, int n, float g, float g1) {
  static float cg[8], was = -1.0f, wsr;
  float mx = P[P_REVMIX] * 0.01f, dm = 1.0f - P[P_REVDAMP] * 0.0056f;      /* 50 is the damping MWAVE always had */
  if (was != P[P_REVDEC] || wsr != SR_) { was = P[P_REVDEC]; wsr = SR_; for (int i = 0; i < MW_COMBS; i++) cg[i] = mw_exp2(-9.9658f * (float)mw_cn[0][i] / (SR_ * was)); }
  for (int i = 0; i < n; i++, g += g1) {
    float in = (l[i] + r[i]) * g * 0.018f * (MW_COMBS == 8 ? 1.0f : 1.7f) + 1e-18f, out[2];
    for (int c = 0; c < MW_FXCH; c++) {
      float s = 0.0f;
      for (int k = 0; k < MW_COMBS; k++) {
        MW_SAMPLE *d = mw_cb[c][k] + mw_cp[c][k]; float y = MW_UNPACK(*d);
        mw_cl[c][k] += (y - mw_cl[c][k]) * dm; *d = MW_PACK(in + mw_cl[c][k] * cg[k]); s += y;
        if (++mw_cp[c][k] >= mw_cn[c][k]) mw_cp[c][k] = 0;
      }
      for (int k = 0; k < MW_APS; k++) {
        MW_SAMPLE *d = mw_ab[c][k] + mw_ap[c][k]; float y = MW_UNPACK(*d); *d = MW_PACK(s + y * 0.5f); s = y - s;
        if (++mw_ap[c][k] >= mw_an[c][k]) mw_ap[c][k] = 0;
      }
      out[c] = s * 2.4f;
    }
    l[i] += out[0] * mx; r[i] += out[MW_FXCH - 1] * mx;
  }
}
static void pd_cho(float *l, float *r, int n) {            /* 20 ms, swept by up to 5 ms; the sides a quarter turn apart */
  float mx = P[P_CMIX] * 0.01f, dry = 1.0f - mx * 0.5f, dep = P[P_CDEP] * 0.00005f * SR_, inc = (0.1f + P[P_CRATE] * 0.05f) * (float)n / SR_;
  float a[2], b[2], *io[2] = { l, r };
  for (int c = 0; c < 2; c++) { a[c] = 0.02f * SR_ + dep * mw_sin(ch_ph + 0.25f * (float)c); b[c] = (0.02f * SR_ + dep * mw_sin(ch_ph + inc + 0.25f * (float)c) - a[c]) / (float)n; }
  ch_ph += inc; ch_ph -= mw_floor(ch_ph);
  for (int i = 0; i < n; i++) {
    if (MW_STEREO_FX) { mw_ch[ch_w * MW_FXCH] = MW_PACK(mw_clamp(l[i], -1.9f, 1.9f)); mw_ch[ch_w * MW_FXCH + MW_FXCH - 1] = MW_PACK(mw_clamp(r[i], -1.9f, 1.9f)); }
    else mw_ch[ch_w] = MW_PACK(mw_clamp(0.5f * (l[i] + r[i]), -1.9f, 1.9f));
    for (int c = 0; c < 2; c++) {
      float d = a[c] + b[c] * (float)i; int di = (int)d; float df = d - (float)di; int k = MW_STEREO_FX ? c : 0;
      float x = MW_UNPACK(mw_ch[((ch_w - (uint32_t)di) & (MW_CHO_N - 1)) * MW_FXCH + k]), y = MW_UNPACK(mw_ch[((ch_w - (uint32_t)di - 1) & (MW_CHO_N - 1)) * MW_FXCH + k]);
      io[c][i] = io[c][i] * dry + (x + (y - x) * df) * mx;
    }
    ch_w = (ch_w + 1) & (MW_CHO_N - 1);
  }
}
static void pd_pha(float *l, float *r, int n) {            /* four all-passes around 1 kHz, up to two octaves either way */
  float *io[2] = { l, r }, fb = P[P_PFB] * 0.007f, dep = P[P_PDEP] * 0.02f;
  ph_ph += (0.1f + P[P_PRATE] * 0.04f) * (float)n / SR_; ph_ph -= mw_floor(ph_ph);
  for (int c = 0; c < 2; c++) {
    float g = mw_tank(1000.0f * mw_exp2(dep * mw_sin(ph_ph + 0.2f * (float)c))), k = (g - 1.0f) / (g + 1.0f);
    for (int i = 0; i < n; i++) {
      float x = io[c][i] + mw_clamp(ap_o[c], -2.0f, 2.0f) * fb;
      for (int j = 0; j < 4; j++) { float y = k * x + ap[c][j]; ap[c][j] = x - k * y; x = y; }
      ap_o[c] = x + 1e-18f; io[c][i] = (io[c][i] + x) * 0.6f;
    }
  }
}
static void pd_trem(float *l, float *r, int n) {           /* WAVE under 50 a sine, over 50 a square */
  float d = P[P_TDEP] * 0.01f, c = pd_lp(120.0f);
  tr_ph += (1.0f + P[P_TSPD] * 0.15f) * (float)n / SR_; tr_ph -= mw_floor(tr_ph);
  float o = P[P_TWAVE] > 50.0f ? (tr_ph < 0.5f ? 1.0f : -1.0f) : mw_sin(tr_ph), w = 1.0f - d * (0.5f - 0.5f * o);
  for (int i = 0; i < n; i++) { tr_g += (w - tr_g) * c; l[i] *= tr_g; r[i] *= tr_g; }
}
static void pd_eq(float *l, float *r, int n) {             /* +-15 dB: a shelf at 200 Hz, a bell at 1 kHz, a shelf at 4 kHz */
  float *io[2] = { l, r }, b = mw_db((P[P_PBASS] - 50.0f) * 0.3f) - 1.0f, m = mw_db((P[P_PMID] - 50.0f) * 0.3f) - 1.0f, t = mw_db((P[P_PTREB] - 50.0f) * 0.3f) - 1.0f;
  float cl = pd_lp(200.0f), ch = pd_lp(4000.0f), g = mw_tank(1000.0f), a = 1.0f / (1.0f + g * (g + 1.0f));
  for (int c = 0; c < 2; c++) for (int i = 0; i < n; i++) {
    float x = io[c][i], hp = (x - (g + 1.0f) * pq_m[c][0] - pq_m[c][1]) * a, bp = g * hp + pq_m[c][0], lp = g * bp + pq_m[c][1];
    pq_m[c][0] = g * hp + bp; pq_m[c][1] = g * bp + lp;
    pq_l[c] += (x - pq_l[c]) * cl; pq_h[c] += (x - pq_h[c]) * ch;
    io[c][i] = x + pq_l[c] * b + bp * m + (x - pq_h[c]) * t;
  }
}
static void pd_comp(float *l, float *r, int n) {           /* both sides together; what it takes away from 0 dB comes back in part, as a browser's compressor does */
  float th = (-50.0f + P[P_CTHR] * 0.5f) * 0.1660964f, sl = 1.0f - 1.0f / (1.0f + P[P_CRAT] * 0.19f), at = P[P_CATK] * 0.001f, mk = mw_exp2(-th * sl * 0.6f);
  float ca = 1.0f - mw_exp2(-1.4427f / ((at < 0.0005f ? 0.0005f : at) * SR_)), cr = 1.0f - mw_exp2(-1.4427f / (0.25f * SR_));
  for (int i = 0; i < n; i++) { float x = mw_abs(l[i]) > mw_abs(r[i]) ? mw_abs(l[i]) : mw_abs(r[i]); cp_e += (x - cp_e) * (x > cp_e ? ca : cr); }
  float ov = mw_log2(cp_e + 1e-6f) - th, w = (ov > 0.0f ? mw_exp2(-ov * sl) : 1.0f) * mk, s = (w - cp_g) / (float)n;
  for (int i = 0; i < n; i++) { cp_g += s; l[i] *= cp_g; r[i] *= cp_g; }
}
static void mw_board(float *l, float *r, int n, float per) {
  static const uint8_t SW[PD_N + 1] = { 0, P_DISTON, P_ODON, P_DLYON, P_REVON, P_CHOON, P_PHAON, P_TREMON, P_PEQON, P_COMPON };
  uint32_t in = 0; int ord[PD_N + 2], m = 0;
  for (int i = 0; i < PD_N; i++) { int k = (int)P[P_FX1 + i]; if (k && !(in >> k & 1)) { in |= 1u << k; ord[m++] = k; } }
  for (int k = PD_DLY; k <= PD_REV; k++) if (!(in >> k & 1)) ord[m++] = k;                   /* taken away: only the tail */
  for (int j = 0; j < m; j++) {
    int k = ord[j]; float g0 = pd_g[k], to = (in >> k & 1) && P[SW[k]] > 0.5f ? 1.0f : 0.0f, st = (float)n * 100.0f / SR_, g1;
    pd_g[k] = to > g0 ? (g0 + st > 1.0f ? 1.0f : g0 + st) : (g0 - st < to ? to : g0 - st);
    g1 = (pd_g[k] - g0) / (float)n;
    if (k == PD_DLY) pd_dly(l, r, n, per, g0, g1);
    else if (k == PD_REV) pd_rev(l, r, n, g0, g1);
    else {
      if (g0 <= 0.0f && pd_g[k] <= 0.0f) continue;
      float a[MW_CHUNK], b[MW_CHUNK]; for (int i = 0; i < n; i++) { a[i] = l[i]; b[i] = r[i]; }
      switch (k) { case PD_DIST: pd_dist(a, b, n); break; case PD_OD: pd_od(a, b, n); break; case PD_CHO: pd_cho(a, b, n); break; case PD_PHA: pd_pha(a, b, n); break;
        case PD_TREM: pd_trem(a, b, n); break; case PD_EQ: pd_eq(a, b, n); break; default: pd_comp(a, b, n); }
      for (int i = 0; i < n; i++) { float g = g0 + g1 * (float)i; l[i] += (a[i] - l[i]) * g; r[i] += (b[i] - r[i]) * g; }
    }
    if (to > 0.0f) for (int i = 0; i < n; i++) if (mw_abs(l[i]) > pd_pk[k]) pd_pk[k] = mw_abs(l[i]);
  }
}
static int32_t c_p16; static float c_fr;
/* the metronome: 1000 Hz on one, 800 Hz on the other beats; on its own clock while the sequencer rests */
static void mw_click(float *l, float *r, int n, float per, int play) {
  static float ph, e, f, fr; static int32_t p, last = -1; static int was;
  if (P[P_METRO] < 0.5f) { was = 0; e = 0.0f; return; }
  if (!was) { was = 1; last = -1; p = 0; fr = 0.0f; }
  int32_t t = (play ? c_p16 : p) >> 2;
  if (t != last) { last = t; e = 1.0f; ph = 0.0f; f = ((t & 3) == 0 ? 1000.0f : 800.0f) / SR_; }
  if (!play) { fr += per * (float)n; while (fr >= 1.0f) { fr -= 1.0f; p++; } } else { p = c_p16; fr = c_fr; }
  if (e < 1e-4f) return;
  float d = mw_exp2(-10.0f / (0.05f * SR_)), g = P[P_METLVL] * 0.006f;
  for (int i = 0; i < n; i++) { float x = mw_sin(ph) * e * g; l[i] += x; r[i] += x; e *= d; if ((ph += f) >= 1.0f) ph -= 1.0f; }
}

static void loop_do(int c) {
  if (c == 1) {
    if (mw_lstate == LP_EMPTY) { mw_llen = 0; mw_lpos = 0; mw_lstate = LP_REC; }
    else if (mw_lstate == LP_REC) { mw_lpos = 0; mw_lstate = mw_llen > 64 ? LP_PLAY : LP_EMPTY; }
    else if (mw_lstate == LP_PLAY) mw_lstate = LP_DUB;
    else if (mw_lstate == LP_DUB) mw_lstate = LP_PLAY;
    else { mw_lpos = 0; mw_lstate = LP_PLAY; }
  } else if (c == 2) {
    if (mw_lstate == LP_REC) { mw_lpos = 0; mw_lstate = mw_llen > 64 ? LP_PLAY : LP_EMPTY; }
    else if (mw_lstate == LP_PLAY || mw_lstate == LP_DUB) mw_lstate = LP_STOP;
    else if (mw_lstate == LP_STOP) { mw_lpos = 0; mw_lstate = LP_PLAY; }
  } else if (c == 3) { mw_lstate = LP_EMPTY; mw_llen = 0; mw_lpos = 0; }
}
/* at the bar: what was asked for happens. Without a running clock it happens at once */
static void loop_poll(int bar, int playing) {
  uint32_t c = mw_lcmd;
  if (c != lcmd_done) {
    lcmd_done = c; int k = (int)(c & 255);
    int quant = playing && k == 1 && (mw_lstate == LP_EMPTY || mw_lstate == LP_REC);
    if (quant) mw_larm ^= 1; else { mw_larm = 0; loop_do(k); }
  }
  if (mw_larm && (bar || !playing)) { mw_larm = 0; loop_do(1); }
}
static void loop_tick(float *l, float *r, float lvl) {
  float a[2] = { *l, *r };
  if (!MW_STEREO_FX) a[0] = 0.5f * (a[0] + a[1]);
  for (int c = 0; c < MW_FXCH; c++) lp_in[c] += a[c];
  if (++lp_div >= MW_LOOP_DIV) {
    lp_div = 0;
    int st = mw_lstate; uint32_t len = mw_llen, pos = mw_lpos;
    for (int c = 0; c < MW_FXCH; c++) {
      float x = lp_in[c] * (1.0f / MW_LOOP_DIV); lp_in[c] = 0.0f; lp_prev[c] = lp_out[c]; lp_out[c] = 0.0f;
      if (st == LP_REC) mw_lb[pos * MW_FXCH + c] = (int16_t)(mw_clamp(x, -1.0f, 1.0f) * 32000.0f);
      else if ((st == LP_PLAY || st == LP_DUB) && len) {
        float o = (float)mw_lb[pos * MW_FXCH + c] * (1.0f / 32000.0f), e = (float)(pos < len - pos ? pos : len - pos) * (1.0f / 64.0f);
        lp_out[c] = o * (e < 1.0f ? e : 1.0f);             /* short fades at the seam: no click */
        if (st == LP_DUB) mw_lb[pos * MW_FXCH + c] = (int16_t)(mw_clamp(o + x, -1.0f, 1.0f) * 32000.0f);
      }
    }
    if (st == LP_REC) { mw_lpos = ++pos; mw_llen = pos; if (pos >= MW_LOOP_N) { mw_lpos = 0; mw_lstate = LP_PLAY; mw_larm = 0; } }
    else if (st == LP_PLAY || st == LP_DUB) { if (++pos >= len) pos = 0; mw_lpos = pos; }
  }
  float f = MW_LOOP_DIV > 1 ? (float)(lp_div + 1) * (1.0f / MW_LOOP_DIV) : 1.0f;
  float o0 = lp_prev[0] + (lp_out[0] - lp_prev[0]) * f, o1 = MW_STEREO_FX ? lp_prev[MW_FXCH-1] + (lp_out[MW_FXCH-1] - lp_prev[MW_FXCH-1]) * f : o0;
  *l += o0 * lvl; *r += o1 * lvl;
}

static volatile uint8_t mw_shed;                           /* the platform ran late: let the oldest voice go */
static void mw_shed_one(void) {
  mw_voice *b = 0;
  for (int i = 0; i < MW_VOICES; i++) if ((mw_v[i].stage || mw_v[i].pad) && (!b || (int32_t)(mw_v[i].age - b->age) < 0)) b = &mw_v[i];
  if (b) { b->stage = b->stage ? 3 : 0; b->pad = 0; b->penv = 0.0f; b->aenv = 0.0f; b->env *= 0.3f; }
}
static void mw_init(float sr) {
  SR_ = sr;
  float k = sr / 44100.0f; if (k > (float)MW_REV_SCALE) k = (float)MW_REV_SCALE;
  MW_SAMPLE *b = mw_rv;
  for (int c = 0; c < MW_FXCH; c++) {
    for (int i = 0; i < MW_COMBS; i++) { mw_cn[c][i] = (int)((float)(CL[i] + 23 * c) * k); mw_cb[c][i] = b; b += mw_cn[c][i]; }
    for (int i = 0; i < MW_APS; i++) { mw_an[c][i] = (int)((float)(AL[i] + 23 * c) * k); mw_ab[c][i] = b; b += mw_an[c][i]; }
  }
  mw_scenes_default();
}

/* --- the clock --- */
typedef struct { int lead, playing; int32_t p16; float frac, bpm; } mw_clock;   /* lead 1: someone else's position */
static int c_run, c_step = -1; static int32_t c_last16 = -1;
static volatile int8_t mw_step_now = -1; static volatile uint8_t mw_playing;
static float seq_gate; static mw_voice *seq_v;
static volatile float mw_rate = 1.0f, mw_bpm_ext;          /* following a MIDI clock: its tempo, and a push or a brake */
static volatile uint32_t mw_ticks;                         /* 24ths of a beat played on our own clock (MIDI clock out) */
static volatile uint32_t mw_evt_start, mw_evt_stop;        /* counted up when our own clock starts / stops */

static void mw_fire(int st, float per) {
  const volatile mw_scene *s;
  if (st == 0) mw_scene_now = mw_scene_sel;
  s = &mw_sc[mw_scene_now % MW_SCENES];
  if (P[P_DRUMON] > 0.5f) for (int t = 0; t < MW_TRACKS; t++) if (s->drum[t][st]) mw_drum_on(t, s->drum[t][st] > 1 ? 1.0f : 0.72f);
  int f = s->flags[st], nx = s->flags[(st + 1) % MW_STEPS];
  if (!(f & MW_ON)) return;
  int note = s->note[st] + (P[P_FOLLOW] > 0.5f ? mw_root - 48 : 0);
  note = note < 0 ? 0 : note > 127 ? 127 : note;
  int mono = P[P_VOICING] > 0.5f && MW_VOICES > 1;
  float acc = (f & MW_ACCENT) ? 1.0f : 0.0f, vel = (float)s->vel[st] * (1.0f / 127.0f);
  if ((f & MW_SLIDE) && seq_v && seq_v->src == 1 && seq_v->stage && seq_v->stage != 3) {
    seq_v->target = (float)note; seq_v->note = (uint8_t)note; seq_v->acc = acc;
    if (P[P_GLIDE] <= 1.0f) seq_v->pitch = (float)note;
  } else { mw_release(-1, 1); seq_v = mw_start(mono ? &mw_v[1] : mw_pick(), note, vel, acc, 1); }
  seq_gate = ((nx & MW_ON) && (nx & MW_SLIDE)) ? 1.6f / per : P[P_GATE] * 0.01f / per;      /* held into a slide */
  if (seq_gate < 16.0f) seq_gate = 16.0f;
}

static void mw_render(const float *il, const float *ir, float *ol, float *or_, int frames, const mw_clock *ck) {
  static uint32_t panic_done; static float pkh[4], sq[4];
  for (int i = 0; i < P_COUNT; i++) { float v = MW_GET(i); P[i] = v >= PARAMS[i].min && v <= PARAMS[i].max ? v : PARAMS[i].def; }
  for (int i = 0; i < P_COUNT; i++) if (PARAMS[i].steps) P[i] = mw_floor(P[i] + 0.5f);
  E_ai = 1.0f / (P[P_ATTACK] * SR_); E_s = P[P_SUSTAIN] * 0.01f; E_s2 = P[P_EGATE] > 0.5f ? E_s : 0.0f;
  E_dc = mw_exp2(-6.0f / (P[P_DECAY] * SR_)); E_rc = mw_exp2(-7.0f / (P[P_RELEASE] * SR_));
  if (panic_done != mw_panic_req) { panic_done = mw_panic_req; mw_all_off(); }
  if (mw_shed) { mw_shed = 0; mw_shed_one(); }
  int arp = P[P_ARP] > 0.5f;
  if (arp != arp_was) { arp_was = arp; mw_all_off(); }
  { static int voicing_was = -1; int vm = P[P_VOICING] > 0.5f; if (vm != voicing_was) { if (voicing_was >= 0) mw_all_off(); voicing_was = vm; } }
  { static int hold_was; int h = P[P_HOLD] > 0.5f; if (hold_was && !h) for (int i = 0; i < 128; i++) if (kn[i] && !phys[i]) mw_keys_up(i); hold_was = h; }
  for (uint32_t w = mw_qw; mw_qr != w; ) {
    MW_FENCE(); uint32_t k = mw_qr % MW_QN;
    if (mw_q[k].kind) mw_drum_on(mw_q[k].note, mw_q[k].vel); else mw_note_in(mw_q[k].note, mw_q[k].vel);
    MW_FENCE(); mw_qr++;
  }

  float bpm = ck && ck->lead ? ck->bpm : mw_bpm_ext > 0.0f ? mw_bpm_ext : P[P_TEMPO];
  float per = bpm * (1.0f / 15.0f) / SR_, rate = per * (ck && ck->lead ? 1.0f : mw_rate);          /* 16ths a sample */
  int play;
  if (ck && ck->lead) { play = ck->playing; if (play) { c_p16 = ck->p16; c_fr = ck->frac; } c_run = mw_run_want; }
  else {
    int want = mw_run_want;
    if (want != c_run) { c_run = want; if (want) { c_p16 = 0; c_fr = 0.0f; c_step = -1; c_last16 = -1; mw_ticks = 0; mw_evt_start++; } else mw_evt_stop++; }
    play = c_run;
  }
  if (!play) { if (mw_playing) { mw_hard = 1; mw_release(-1, 1); mw_hard = 0; seq_gate = 0.0f; } c_step = -1; c_last16 = -1; }
  if (!play || !mw_playing) mw_scene_now = mw_scene_sel;
  mw_playing = (uint8_t)play;

  float tlo = mw_db(-0.5f * P[P_TILT]) - 1.0f, thi = mw_db(0.5f * P[P_TILT]) - 1.0f, tcl = 1.0f - mw_exp2(-9.0647f * 650.0f / SR_), tch = 1.0f - mw_exp2(-9.0647f * 1800.0f / SR_);
  int tilt = P[P_TILT] != 0.0f;
  float tc = 1.0f - mw_exp2(-9.0647f * P[P_TONE] / SR_);
  float gl = mw_db(P[P_EQLO]), gm = mw_db(P[P_EQMID]), gh = mw_db(P[P_EQHI]), cl = 1.0f - mw_exp2(-9.0647f * 220.0f / SR_), ch = 1.0f - mw_exp2(-9.0647f * 3200.0f / SR_);
  int eq = P[P_EQLO] != 0.0f || P[P_EQMID] != 0.0f || P[P_EQHI] != 0.0f;
  float dv = P[P_DJF] * 0.01f; int djm = dv < -0.01f ? -1 : dv > 0.01f ? 1 : 0;
  float dfc = djm < 0 ? 18000.0f * mw_exp2(dv * 7.0f) : 20.0f * mw_exp2(dv * 8.5f); dfc = mw_clamp(dfc, 20.0f, SR_ * 0.42f);
  float dth = dfc / SR_ * 0.5f, djg = mw_sin(dth) / mw_sin(dth + 0.25f), dja = 1.0f / (1.0f + djg * (djg + 1.1f));
  int roll = (int)P[P_ROLL], rlen = 0;
  if (roll) { rlen = (int)((roll == 1 ? 2.0f : roll == 2 ? 1.0f : 0.5f) / per); while (rlen > MW_ROLL_N - 8) rlen >>= 1; }
  if (roll != rl_was) { if (!rl_was) { rl_from = rl_w; rl_pos = 0; } rl_was = roll; }
  rl_len = rlen > 32 ? rlen : 32; if (rl_pos >= rl_len) rl_pos %= rl_len;
  float vol = P[P_VOLUME] * 1.1f, vc = 1.0f - mw_exp2(-144.0f / SR_), lrel = mw_exp2(-12.0f / SR_), lvl = P[P_LOOPLVL] * 0.01f, drl = P[P_DRUMLVL] * 0.01f;
  float ing = P[P_INPUT] > 0.5f ? P[P_INGAIN] * 0.01f : 0.0f;
  float pki = 0.0f, sqi = 0.0f, pl = 0.0f, pr = 0.0f, sl = 0.0f, sr = 0.0f;
  int sdiv = (int)(SR_ / 11025.0f); if (sdiv < 1) sdiv = 1;
  float l1i, l2i; static const float LS[6] = { 0, 16, 8, 4, 2, 1 };
  l1i = P[P_L1SYNC] > 0.5f ? per / LS[(int)P[P_L1SYNC]] : P[P_L1RATE] / SR_;
  l2i = P[P_L2SYNC] > 0.5f ? per / LS[(int)P[P_L2SYNC]] : P[P_L2RATE] / SR_;

  for (int at = 0; at < frames; ) {
    int n = frames - at < MW_CHUNK ? frames - at : MW_CHUNK, bar = 0;
    float a[MW_CHUNK] = { 0 }, b[MW_CHUNK] = { 0 };
    /* time: the sequencer, the arpeggiator, the looper's bar */
    if (play) {
      int dv = (int)P[P_SDIV], st; float sf = c_fr;         /* RATE DIV: a step is an 8th, a 16th or a 32nd */
      if (dv == 0) { st = (int)((c_p16 >> 1) & 15); sf = ((float)(c_p16 & 1) + c_fr) * 0.5f; }
      else if (dv == 2) { st = (int)((c_p16 * 2 + (c_fr >= 0.5f)) & 15); sf = c_fr >= 0.5f ? c_fr * 2.0f - 1.0f : c_fr * 2.0f; }
      else st = (int)(c_p16 & 15);                         /* a count-in is negative: & keeps it 0..15 */
      if (c_p16 != c_last16) { if ((c_p16 & 15) == 0) bar = 1; c_last16 = c_p16; }
      if (seq_gate > 0.0f) { seq_gate -= (float)n; if (seq_gate <= 0.0f) mw_release(-1, 1); }
      if (st != c_step && sf >= ((st & 1) ? P[P_SWING] * 0.005f : 0.0f)) { c_step = st; mw_step_now = (int8_t)st; mw_fire(st, dv == 0 ? per * 0.5f : dv == 2 ? per * 2.0f : per); }
    } else mw_step_now = -1;
    loop_poll(bar, play);
    if (arp && arp_n) {
      int32_t p = play ? c_p16 : arp_p16; float f = play ? c_fr : arp_fr;
      static const int D[4] = { 8, 4, 2, 1 };
      int32_t t = (p * 2 + (f >= 0.5f)) >> (D[(int)P[P_ARATE]] == 8 ? 3 : D[(int)P[P_ARATE]] == 4 ? 2 : D[(int)P[P_ARATE]] == 2 ? 1 : 0);
      if (arp_gate > 0.0f) { arp_gate -= (float)n; if (arp_gate <= 0.0f) mw_release(-1, 2); }
      if (t != arp_tick) { arp_tick = t; arp_step(); arp_gate = P[P_GATE] * 0.005f * (float)D[(int)P[P_ARATE]] / per; if (arp_gate < 16.0f) arp_gate = 16.0f; }
      arp_fr += per * (float)n; while (arp_fr >= 1.0f) { arp_fr -= 1.0f; arp_p16++; }
    } else if (arp_last >= 0) { mw_release(-1, 2); arp_last = -1; }
    if (play) {
      int t0 = (int)(c_fr * 6.0f);
      c_fr += rate * (float)n;
      int t1 = (int)(c_fr * 6.0f); if (t1 > t0) mw_ticks += (uint32_t)(t1 - t0);
      while (c_fr >= 1.0f) { c_fr -= 1.0f; c_p16++; }
    }
    /* LFOs: one value a chunk */
    if ((mw_lp1 += l1i * (float)n) >= 1.0f) { mw_lp1 -= mw_floor(mw_lp1); mw_sh1 = mw_noise(); }
    if ((mw_lp2 += l2i * (float)n) >= 1.0f) { mw_lp2 -= mw_floor(mw_lp2); mw_sh2 = mw_noise(); }
    mw_l1 = mw_lfo((int)P[P_L1WAVE], mw_lp1, mw_sh1); mw_l2 = mw_lfo((int)P[P_L2WAVE], mw_lp2, mw_sh2);

    mw_voices(a, b, n);
    for (int i = 0; i < n; i++) {
      float l = a[i] * 0.42f, r = b[i] * 0.42f;
      if (il && ing > 0.0f) {
        float x = il[at + i] * ing, y = (ir ? ir[at + i] : il[at + i]) * ing, m = mw_abs(x) > mw_abs(y) ? mw_abs(x) : mw_abs(y);
        if (m > pki) pki = m;
        sqi += x * x; l += x; r += y;
      }
      a[i] = l; b[i] = r;
    }
    mw_board(a, b, n, per);
    for (int i = 0; i < n; i++) {
      float l = a[i], r = b[i];
      if (tilt) {
        tl[0] += (l - tl[0]) * tcl; tl[1] += (r - tl[1]) * tcl; th_[0] += (l - th_[0]) * tch; th_[1] += (r - th_[1]) * tch;
        l += tl[0] * tlo + (l - th_[0]) * thi; r += tl[1] * tlo + (r - th_[1]) * thi;
      }
      if (mw_lstate | mw_larm) loop_tick(&l, &r, lvl);
      a[i] = l; b[i] = r;
    }
    mw_drums(a, b, n, drl);
    mw_click(a, b, n, per, play);
    for (int i = 0; i < n; i++) {
      float x[2] = { a[i], b[i] };
      for (int c = 0; c < 2; c++) {
        if (eq) { eql[c] += (x[c] - eql[c]) * cl; eqh[c] += (x[c] - eqh[c]) * ch; x[c] = eql[c] * gl + (eqh[c] - eql[c]) * gm + (x[c] - eqh[c]) * gh; }
        if (djm) {
          float hp = (x[c] - (djg + 1.1f) * dj[c][0] - dj[c][1]) * dja, bp = djg * hp + dj[c][0], lp = djg * bp + dj[c][1];
          dj[c][0] = djg * hp + bp; dj[c][1] = djg * bp + lp; x[c] = djm < 0 ? lp : hp;
        }
      }
      if (!roll) {
        if (MW_STEREO_FX) { mw_rl[rl_w * MW_FXCH] = MW_PACK(mw_clamp(x[0], -1.9f, 1.9f)); mw_rl[rl_w * MW_FXCH + MW_FXCH - 1] = MW_PACK(mw_clamp(x[1], -1.9f, 1.9f)); }
        else mw_rl[rl_w] = MW_PACK(mw_clamp((x[0] + x[1]) * 0.5f, -1.9f, 1.9f));
        rl_w = (rl_w + 1) & (MW_ROLL_N - 1);
      } else {
        uint32_t k = ((rl_from - (uint32_t)rl_len + (uint32_t)rl_pos) & (MW_ROLL_N - 1)) * MW_FXCH;
        float e = (float)(rl_pos < rl_len - rl_pos ? rl_pos : rl_len - rl_pos) * (1.0f / 48.0f); if (e > 1.0f) e = 1.0f;
        x[0] = MW_UNPACK(mw_rl[k]) * e; x[1] = MW_UNPACK(mw_rl[k + MW_FXCH - 1]) * e;
        if (++rl_pos >= rl_len) rl_pos = 0;
      }
      vol_ += (vol - vol_) * vc;
      float l = x[0] * vol_, r = x[1] * vol_, m = mw_abs(l) > mw_abs(r) ? mw_abs(l) : mw_abs(r);
      lim = m > lim * lrel ? m : lim * lrel;
      if (lim > 0.95f) { float g = 0.95f / lim; l *= g; r *= g; if (lim > 1.4f) mw_clip = 1; }
      ol[at + i] = l; or_[at + i] = r;
      if (mw_abs(l) > pl) pl = mw_abs(l);
      if (mw_abs(r) > pr) pr = mw_abs(r);
      sl += l * l; sr += r * r;
      if (++sc_div >= sdiv) { sc_div = 0; uint32_t k = mw_scw; mw_scope[k % MW_SCOPE] = (int8_t)(mw_clamp((l + r) * 0.5f, -1.0f, 1.0f) * 127.0f); mw_scw = k + 1; }
    }
    at += n;
  }
  /* meters: peak falls 20 dB a second, the average over about 300 ms */
  float t = (float)frames / SR_, pd = mw_exp2(-3.32f * t), rc = 1.0f - mw_exp2(-4.8f * t), pk[4] = { pki, 0, pl, pr }, s2[4] = { sqi, 0, sl, sr };
  for (int i = 0; i < 4; i++) { pkh[i] *= pd; if (pk[i] > pkh[i]) pkh[i] = pk[i]; sq[i] += (s2[i] / (float)frames - sq[i]) * rc; mw_pk[i] = pkh[i]; mw_rms[i] = sq[i]; }
  for (int i = 1; i <= PD_N; i++) { mw_pedpk[i] = pd_pk[i]; pd_pk[i] *= pd; }
}
