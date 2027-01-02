/* made by tools/presets.mjs from the JamFlow AD-202 page (18 factory + 9 user patches): what differs from the defaults */
typedef struct { uint8_t p; float v; } preset_val;
static const preset_val PV0[] = { {P_OSC1,85}, {P_OSC2,65}, {P_DETUNE,14}, {P_CUTOFF,2800}, {P_RESO,51.1237f}, {P_ENVAMT,17.4107f}, {P_DECAY,0.54f}, {P_SUSTAIN,72}, {P_RELEASE,0.48f}, {P_DLYMIX,27.2f}, {P_VOICING,0} };
static const preset_val PV1[] = { {P_OSC1,90}, {P_OSC2,45}, {P_SUB,68}, {P_CUTOFF,760}, {P_RESO,60.1513f}, {P_ENVAMT,41.7381f}, {P_DECAY,0.26f}, {P_SUSTAIN,22}, {P_DIST,28}, {P_VOICING,1} };
static const preset_val PV2[] = { {P_OSC1,72}, {P_OSC2,72}, {P_DETUNE,22}, {P_CUTOFF,1950}, {P_ENVAMT,22.2824f}, {P_ATTACK,0.085f}, {P_DECAY,0.6f}, {P_SUSTAIN,80}, {P_RELEASE,0.7f}, {P_VOICING,0}, {P_PAD,1}, {P_PLVL,45} };
static const preset_val PV3[] = { {P_OSC1,60}, {P_OSC2,85}, {P_PWM,28}, {P_CUTOFF,3400}, {P_RESO,44.9747f}, {P_ENVAMT,15.1186f}, {P_DECAY,0.19f}, {P_SUSTAIN,15}, {P_DLYMIX,24}, {P_ARP,1}, {P_VOICING,1} };
static const preset_val PV4[] = { {P_OSC1,95}, {P_OSC2,15}, {P_SUB,16}, {P_CUTOFF,440}, {P_RESO,95.4654f}, {P_ENVAMT,56.7665f}, {P_DECAY,0.24f}, {P_SUSTAIN,10}, {P_DIST,38.4f}, {P_GLIDE,65}, {P_VOICING,1} };
static const preset_val PV5[] = { {P_OSC1,100}, {P_OSC2,0}, {P_SUB,24}, {P_SAT,60}, {P_CUTOFF,360}, {P_RESO,98}, {P_ENVAMT,62.1622f}, {P_DECAY,0.29f}, {P_SUSTAIN,5}, {P_DIST,49.6f}, {P_VOICING,1} };
static const preset_val PV6[] = { {P_OSC1,20}, {P_OSC2,95}, {P_PWM,48}, {P_CUTOFF,520}, {P_RESO,90.7043f}, {P_ENVAMT,51.1291f}, {P_DECAY,0.21f}, {P_SUSTAIN,8}, {P_DIST,44}, {P_VOICING,1} };
static const preset_val PV7[] = { {P_OSC1,85}, {P_OSC2,80}, {P_SUB,76}, {P_FDRIVE,55}, {P_CUTOFF,640}, {P_RESO,68.4238f}, {P_ENVAMT,43.4802f}, {P_DECAY,0.18f}, {P_SUSTAIN,18}, {P_DIST,46.4f}, {P_VOICING,1} };
static const preset_val PV8[] = { {P_OSC1,70}, {P_OSC2,60}, {P_SUB,80}, {P_NOISE,10.5f}, {P_CUTOFF,420}, {P_RESO,78.4799f}, {P_ENVAMT,50.2563f}, {P_DECAY,0.31f}, {P_DIST,57.6f}, {P_TILT,-4}, {P_VOICING,1} };
static const preset_val PV9[] = { {P_OSC1,55}, {P_OSC2,75}, {P_CUTOFF,1400}, {P_RESO,66.2296f}, {P_ENVAMT,27.4031f}, {P_DECAY,0.16f}, {P_SUSTAIN,12}, {P_DLYMIX,33.6f}, {P_DLYFB,55}, {P_VOICING,1} };
static const preset_val PV10[] = { {P_OSC1,65}, {P_OSC2,65}, {P_SEMI,7}, {P_CUTOFF,2100}, {P_RESO,73.4228f}, {P_ENVAMT,21.2217f}, {P_L1WAVE,4}, {P_L1RATE,8.5f}, {P_L1SYNC,0}, {P_DLYMIX,28.8f}, {P_VOICING,1}, {P_M1AMT,30} };
static const preset_val PV11[] = { {P_OSC1,50}, {P_OSC2,60}, {P_DETUNE,18}, {P_CUTOFF,1250}, {P_RESO,37.8394f}, {P_ENVAMT,29.2894f}, {P_ATTACK,0.42f}, {P_DECAY,1.2f}, {P_SUSTAIN,85}, {P_RELEASE,1.6f}, {P_DLYMIX,36}, {P_VOICING,0}, {P_PAD,1}, {P_PLVL,65}, {P_REVMIX,38}, {P_REVDEC,5} };
static const preset_val PV12[] = { {P_OSC1,60}, {P_OSC2,40}, {P_SUB,64}, {P_SEMI,-12}, {P_CUTOFF,680}, {P_RESO,53.936f}, {P_ENVAMT,40.4443f}, {P_ATTACK,0.65f}, {P_SUSTAIN,90}, {P_RELEASE,2.2f}, {P_VOICING,0}, {P_REVMIX,38}, {P_REVDEC,5} };
static const preset_val PV13[] = { {P_OSC1,35}, {P_OSC2,75}, {P_PWM,32}, {P_SEMI,12}, {P_CUTOFF,3200}, {P_ENVAMT,15.81f}, {P_ATTACK,0.12f}, {P_DECAY,0.9f}, {P_SUSTAIN,68}, {P_RELEASE,1.2f}, {P_DLYMIX,38.4f}, {P_VOICING,0}, {P_REVMIX,38}, {P_REVDEC,5} };
static const preset_val PV14[] = { {P_OSC1,0}, {P_OSC2,95}, {P_PWM,25}, {P_SUB,36}, {P_NOISE,1.5f}, {P_SAT,10}, {P_CUTOFF,12000}, {P_RESO,15.8114f}, {P_ENVAMT,5.327f}, {P_DECAY,0.14f}, {P_SUSTAIN,45}, {P_RELEASE,0.06f}, {P_DIST,0}, {P_VOICING,1} };
static const preset_val PV15[] = { {P_OSC1,0}, {P_OSC2,100}, {P_PWM,15}, {P_SUB,0}, {P_CUTOFF,14000}, {P_RESO,0}, {P_ENVAMT,4.6345f}, {P_DECAY,0.11f}, {P_SUSTAIN,20}, {P_ARP,1}, {P_AOCT,3}, {P_VOICING,1} };
static const preset_val PV16[] = { {P_OSC1,15}, {P_OSC2,90}, {P_SUB,56}, {P_CUTOFF,9500}, {P_RESO,25.7611f}, {P_ENVAMT,6.5526f}, {P_DECAY,0.22f}, {P_SUSTAIN,55}, {P_GLIDE,25}, {P_VOICING,1} };
static const preset_val PV17[] = { {P_OSC1,40}, {P_OSC2,95}, {P_SUB,68}, {P_SEMI,-12}, {P_CUTOFF,4200}, {P_RESO,40.1135f}, {P_ENVAMT,12.8798f}, {P_DECAY,0.2f}, {P_SUSTAIN,30}, {P_DIST,32}, {P_VOICING,1} };
static const preset_val PV18[] = { {P_OSC1,40}, {P_OSC2,95}, {P_PWM,35}, {P_CUTOFF,580}, {P_RESO,92.3186f}, {P_ENVAMT,50.1034f}, {P_L1WAVE,3}, {P_DIST,36}, {P_VOICING,1}, {P_ACID,1}, {P_ALVL,48} };
static const preset_val PV19[] = { {P_OSC1,60}, {P_OSC2,30}, {P_SUB,80}, {P_SAT,70}, {P_FDRIVE,65}, {P_CUTOFF,460}, {P_RESO,51.1237f}, {P_ENVAMT,48.3504f}, {P_DECAY,0.3f}, {P_SUSTAIN,40}, {P_DIST,41.6f}, {P_VOICING,1} };
static const preset_val PV20[] = { {P_OSC1,95}, {P_OSC2,85}, {P_DETUNE,24}, {P_SEMI,12}, {P_CUTOFF,4400}, {P_RESO,61.6073f}, {P_ENVAMT,12.4223f}, {P_DIST,54.4f}, {P_DLYMIX,22.4f}, {P_GLIDE,75}, {P_VOICING,1} };
static const preset_val PV21[] = { {P_OSC1,55}, {P_OSC2,55}, {P_DETUNE,16}, {P_CUTOFF,1550}, {P_RESO,35.4196f}, {P_ENVAMT,25.7661f}, {P_ATTACK,0.26f}, {P_RELEASE,1.35f}, {P_TILT,-3.5f}, {P_DLYMIX,32}, {P_DLYFB,52}, {P_VOICING,0}, {P_PAD,1}, {P_PLVL,55}, {P_REVMIX,38}, {P_REVDEC,5} };
static const preset_val PV22[] = { {P_OSC1,80}, {P_OSC2,50}, {P_SUB,60}, {P_CUTOFF,880}, {P_RESO,46.9042f}, {P_ENVAMT,34.2974f}, {P_DECAY,0.28f}, {P_SUSTAIN,25}, {P_VOICING,1} };
static const preset_val PV23[] = { {P_OSC1,10}, {P_OSC2,95}, {P_CUTOFF,2200}, {P_RESO,55.0207f}, {P_ENVAMT,20.5722f}, {P_DECAY,0.2f}, {P_SUSTAIN,10}, {P_DLYMIX,25.6f}, {P_VOICING,1} };
static const preset_val PV24[] = { {P_OSC1,95}, {P_OSC2,80}, {P_DETUNE,32}, {P_SEMI,7}, {P_CUTOFF,2600}, {P_RESO,67.5547f}, {P_ENVAMT,18.3453f}, {P_DECAY,0.23f}, {P_SUSTAIN,18}, {P_DIST,33.6f}, {P_VOICING,0} };
static const preset_val PV25[] = { {P_OSC1,50}, {P_SUB,76}, {P_CUTOFF,540}, {P_RESO,80.3402f}, {P_ENVAMT,45.0484f}, {P_L1RATE,4.5f}, {P_L1SYNC,0}, {P_VOICING,1}, {P_M1AMT,34} };
static const preset_val PV26[] = { {P_VOICING,1} };
#define N_FACTORY 18
#define N_USER 9
static const struct { const char *name; const preset_val *v; int n; } FACTORY[N_FACTORY + N_USER] = {
  { "NEON HORIZON LEAD", PV0, sizeof PV0 / sizeof PV0[0] },
  { "MIDNIGHT DRIVE BASS", PV1, sizeof PV1 / sizeof PV1[0] },
  { "VHS DREAM BRASS", PV2, sizeof PV2 / sizeof PV2[0] },
  { "OUTRUN ARPEGGIO", PV3, sizeof PV3 / sizeof PV3[0] },
  { "CHICAGO 303 SQUELCH", PV4, sizeof PV4 / sizeof PV4[0] },
  { "PHUTURE RESONANT SAW", PV5, sizeof PV5 / sizeof PV5[0] },
  { "TOXIC SQUARE ACID", PV6, sizeof PV6 / sizeof PV6[0] },
  { "RAVE WAREHOUSE BASS", PV7, sizeof PV7 / sizeof PV7[0] },
  { "INDUSTRIAL RUMBLE", PV8, sizeof PV8 / sizeof PV8[0] },
  { "BERLIN HYPNO PLUCK", PV9, sizeof PV9 / sizeof PV9[0] },
  { "MODULAR TELEMETRY", PV10, sizeof PV10 / sizeof PV10[0] },
  { "GLACIER DRIFT PAD", PV11, sizeof PV11 / sizeof PV11[0] },
  { "DEEP ORBITAL DRONE", PV12, sizeof PV12 / sizeof PV12[0] },
  { "AURORA SHIMMER KEYS", PV13, sizeof PV13 / sizeof PV13[0] },
  { "8-BIT HERO PULSE", PV14, sizeof PV14 / sizeof PV14[0] },
  { "NES ARPEGGIO CHIP", PV15, sizeof PV15 / sizeof PV15[0] },
  { "GAMEBOY SUB LEAD", PV16, sizeof PV16 / sizeof PV16[0] },
  { "RETRO BOSS BASS", PV17, sizeof PV17 / sizeof PV17[0] },
  { "SEQ-SYNC ACID PULSE", PV18, sizeof PV18 / sizeof PV18[0] },
  { "CUSTOM DRIVE SUB BASS", PV19, sizeof PV19 / sizeof PV19[0] },
  { "HYPERDRIVE LEAD", PV20, sizeof PV20 / sizeof PV20[0] },
  { "WARM TAPE ATMOSPHERE", PV21, sizeof PV21 / sizeof PV21[0] },
  { "VELVET BASSLINE", PV22, sizeof PV22 / sizeof PV22[0] },
  { "HOLLOW SQUARE PLUCK", PV23, sizeof PV23 / sizeof PV23[0] },
  { "DETUNED WAREHOUSE STAB", PV24, sizeof PV24 / sizeof PV24[0] },
  { "SUBTERRANEAN WOBBLE", PV25, sizeof PV25 / sizeof PV25[0] },
  { "USER INIT SKETCH", PV26, sizeof PV26 / sizeof PV26[0] } };
