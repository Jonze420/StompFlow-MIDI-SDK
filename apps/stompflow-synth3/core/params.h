/* SPDX-License-Identifier: Apache-2.0 - Jonze Ink LLC / StompFlow Studios */
/* every parameter once: X(ENUM, id, name, min, max, default, unit, steps, choices, group, kind)
   kind 1 = part of a sound (a preset sets it), 0 = not. The id strings are permanent. New ones go at the END. */
#define PARAM_LIST(X) \
X(CUTOFF,"cutoff","Cutoff",20,16000,1800,"Hz",0,0,"FILTER",1) \
X(RESO,"reso","Reso",0,98,56.6f,"%",0,0,"FILTER",1) \
X(ATTACK,"attack","Attack",0.001f,2,0.012f,"s",0,0,"ENVELOPE",1) \
X(RELEASE,"release","Release",0.01f,5,0.32f,"s",0,0,"ENVELOPE",1) \
X(WAVE,"wave","Osc 1 Wave",0,2,0,"",3,C_WAVE,"OSCILLATORS",1) \
X(TEMPO,"tempo","Tempo",40,240,128,"BPM",0,0,"SEQUENCER",0) \
X(SWING,"swing","Swing",0,75,12,"%",0,0,"SEQUENCER",0) \
X(VOLUME,"volume","Volume",0,1,0.8f,"",0,0,"MIXER",0) \
X(DETUNE,"detune","Detune",-50,50,7,"ct",0,0,"OSCILLATORS",1) \
X(DECAY,"decay","Decay",0.01f,3,0.36f,"s",0,0,"ENVELOPE",1) \
X(SUSTAIN,"sustain","Sustain",0,100,60,"%",0,0,"ENVELOPE",1) \
X(GATE,"gate","Gate",5,100,65,"%",0,0,"SEQUENCER",0) \
X(OSC1,"osc1","Osc 1",0,100,75,"%",0,0,"OSCILLATORS",1) \
X(OSC2,"osc2","Osc 2 Pulse",0,100,70,"%",0,0,"OSCILLATORS",1) \
X(PWM,"pwm","Pulse Width",5,95,50,"%",0,0,"OSCILLATORS",1) \
X(SEMI,"semi","Osc 2 Pitch",-24,24,0,"st",49,0,"OSCILLATORS",1) \
X(SUB,"sub","Sub",0,100,48,"%",0,0,"OSCILLATORS",1) \
X(NOISE,"noise","Noise",0,100,4.5f,"%",0,0,"OSCILLATORS",1) \
X(FMODE,"fmode","Filter Mode",0,2,0,"",3,C_FMODE,"FILTER",1) \
X(ENVAMT,"envamt","Env Amount",-100,100,23.5f,"%",0,0,"FILTER",1) \
X(KEYTRK,"keytrack","Key Track",0,100,55,"%",0,0,"FILTER",1) \
X(VELFLT,"velflt","Vel > Filter",0,100,35,"%",0,0,"FILTER",1) \
X(FDRIVE,"fdrive","Filter Drive",0,100,28,"%",0,0,"FILTER",1) \
X(VELAMP,"velamp","Vel > Amp",0,100,67,"%",0,0,"VOICE",1) \
X(SPREAD,"spread","Spread",0,100,25,"%",0,0,"VOICE",1) \
X(VOICING,"voicing","Voicing",0,1,0,"",2,C_VOICING,"VOICE",1) \
X(GLIDE,"glide","Glide",0,1000,45,"ms",0,0,"VOICE",1) \
X(BEND,"bend","Bend Range",0,12,2,"st",13,0,"VOICE",0) \
X(L1WAVE,"lfo1wave","LFO 1 Wave",0,4,0,"",5,C_LWAVE,"LFO",1) \
X(L1RATE,"lfo1rate","LFO 1 Rate",0.1f,20,3.2f,"Hz",0,0,"LFO",1) \
X(L1SYNC,"lfo1sync","LFO 1 Sync",0,5,4,"",6,C_SYNC,"LFO",1) \
X(L1DLY,"lfo1delay","LFO 1 Delay",0,2000,0,"ms",0,0,"LFO",1) \
X(L2WAVE,"lfo2wave","LFO 2 Wave",0,4,1,"",5,C_LWAVE,"LFO",1) \
X(L2RATE,"lfo2rate","LFO 2 Rate",0.1f,20,0.8f,"Hz",0,0,"LFO",1) \
X(L2SYNC,"lfo2sync","LFO 2 Sync",0,5,0,"",6,C_SYNC,"LFO",1) \
X(M1SRC,"mod1src","Mod 1 Source",0,6,0,"",7,C_SRC,"MOD MATRIX",1) \
X(M1DST,"mod1dst","Mod 1 Target",0,8,0,"",9,C_DST,"MOD MATRIX",1) \
X(M1AMT,"mod1amt","Mod 1 Amount",-100,100,8,"%",0,0,"MOD MATRIX",1) \
X(M2SRC,"mod2src","Mod 2 Source",0,6,2,"",7,C_SRC,"MOD MATRIX",1) \
X(M2DST,"mod2dst","Mod 2 Target",0,8,0,"",9,C_DST,"MOD MATRIX",1) \
X(M2AMT,"mod2amt","Mod 2 Amount",-100,100,0,"%",0,0,"MOD MATRIX",1) \
X(M3SRC,"mod3src","Mod 3 Source",0,6,1,"",7,C_SRC,"MOD MATRIX",1) \
X(M3DST,"mod3dst","Mod 3 Target",0,8,2,"",9,C_DST,"MOD MATRIX",1) \
X(M3AMT,"mod3amt","Mod 3 Amount",-100,100,22,"%",0,0,"MOD MATRIX",1) \
X(M4SRC,"mod4src","Mod 4 Source",0,6,3,"",7,C_SRC,"MOD MATRIX",1) \
X(M4DST,"mod4dst","Mod 4 Target",0,8,7,"",9,C_DST,"MOD MATRIX",1) \
X(M4AMT,"mod4amt","Mod 4 Amount",-100,100,0,"%",0,0,"MOD MATRIX",1) \
X(M5SRC,"mod5src","Mod 5 Source",0,6,4,"",7,C_SRC,"MOD MATRIX",1) \
X(M5DST,"mod5dst","Mod 5 Target",0,8,0,"",9,C_DST,"MOD MATRIX",1) \
X(M5AMT,"mod5amt","Mod 5 Amount",-100,100,40,"%",0,0,"MOD MATRIX",1) \
X(M6SRC,"mod6src","Mod 6 Source",0,6,6,"",7,C_SRC,"MOD MATRIX",1) \
X(M6DST,"mod6dst","Mod 6 Target",0,8,0,"",9,C_DST,"MOD MATRIX",1) \
X(M6AMT,"mod6amt","Mod 6 Amount",-100,100,0,"%",0,0,"MOD MATRIX",1) \
X(ARP,"arp","Arp",0,1,0,"",2,C_ONOFF,"ARP + KEYS",1) \
X(AMODE,"arpmode","Arp Mode",0,3,0,"",4,C_AMODE,"ARP + KEYS",1) \
X(AOCT,"arpoct","Arp Octaves",1,3,2,"",3,0,"ARP + KEYS",1) \
X(ARATE,"arprate","Arp Rate",0,3,2,"",4,C_ARATE,"ARP + KEYS",1) \
X(HOLD,"hold","Hold",0,1,0,"",2,C_ONOFF,"ARP + KEYS",0) \
X(CHORD,"chord","Chord",0,3,0,"",4,C_CHORD,"ARP + KEYS",0) \
X(SCALE,"scale","Scale",0,6,0,"",7,C_SCALE,"ARP + KEYS",0) \
X(KEY,"key","Key",0,11,0,"",12,C_KEY,"ARP + KEYS",0) \
X(DIST,"dist","Drive",0,100,20,"%",0,0,"PEDALS",1) \
X(TONE,"tone","Drive Tone",400,12000,5000,"Hz",0,0,"PEDALS",1) \
X(DISTMIX,"distmix","Drive Mix",0,100,60,"%",0,0,"PEDALS",1) \
X(DLYMIX,"dlymix","Delay Mix",0,100,17.6f,"%",0,0,"PEDALS",1) \
X(DLYFB,"dlyfb","Delay Feedback",0,95,38,"%",0,0,"PEDALS",1) \
X(DLYTIME,"dlytime","Delay Time",0,5,3,"",6,C_DTIME,"PEDALS",1) \
X(REVMIX,"revmix","Reverb Mix",0,100,14,"%",0,0,"PEDALS",1) \
X(REVDEC,"revdec","Reverb Decay",0.3f,8,2.2f,"s",0,0,"PEDALS",1) \
X(EQLO,"eqlow","EQ Low",-12,12,0,"dB",0,0,"EQ",0) \
X(EQMID,"eqmid","EQ Mid",-12,12,0,"dB",0,0,"EQ",0) \
X(EQHI,"eqhigh","EQ High",-12,12,0,"dB",0,0,"EQ",0) \
X(DJF,"djfilter","DJ Filter",-100,100,0,"%",0,0,"LIVE",0) \
X(ROLL,"roll","Beat Roll",0,3,0,"",4,C_ROLL,"LIVE",0) \
X(LOOPLVL,"looplvl","Loop Level",0,100,80,"%",0,0,"MIXER",0) \
X(DRUMLVL,"drumlvl","Drums",0,100,70,"%",0,0,"MIXER",0) \
X(INGAIN,"ingain","Input Gain",0,200,100,"%",0,0,"MIXER",0) \
X(INPUT,"input","Guitar / Mic In",0,1,0,"",2,C_ONOFF,"MIXER",0) \
X(FOLLOW,"follow","Follow Keys",0,1,0,"",2,C_ONOFF,"SEQUENCER",0) \
X(D1L,"kicklvl","Kick Level",0,100,88,"%",0,0,"DRUMS",0) X(D1P,"kickpitch","Kick Pitch",-12,12,0,"st",0,0,"DRUMS",0) X(D1D,"kickdecay","Kick Decay",25,300,100,"%",0,0,"DRUMS",0) \
X(D2L,"snarelvl","Snare Level",0,100,75,"%",0,0,"DRUMS",0) X(D2P,"snarepitch","Snare Pitch",-12,12,0,"st",0,0,"DRUMS",0) X(D2D,"snaredecay","Snare Decay",25,300,100,"%",0,0,"DRUMS",0) \
X(D3L,"chlvl","Closed Hat Level",0,100,62,"%",0,0,"DRUMS",0) X(D3P,"chpitch","Closed Hat Pitch",-12,12,0,"st",0,0,"DRUMS",0) X(D3D,"chdecay","Closed Hat Decay",25,300,100,"%",0,0,"DRUMS",0) \
X(D4L,"ohlvl","Open Hat Level",0,100,58,"%",0,0,"DRUMS",0) X(D4P,"ohpitch","Open Hat Pitch",-12,12,0,"st",0,0,"DRUMS",0) X(D4D,"ohdecay","Open Hat Decay",25,300,100,"%",0,0,"DRUMS",0) \
X(D5L,"claplvl","Clap Level",0,100,68,"%",0,0,"DRUMS",0) X(D5P,"clappitch","Clap Pitch",-12,12,0,"st",0,0,"DRUMS",0) X(D5D,"clapdecay","Clap Decay",25,300,100,"%",0,0,"DRUMS",0) \
X(D6L,"perclvl","Perc Level",0,100,64,"%",0,0,"DRUMS",0) X(D6P,"percpitch","Perc Pitch",-12,12,0,"st",0,0,"DRUMS",0) X(D6D,"percdecay","Perc Decay",25,300,100,"%",0,0,"DRUMS",0) \
X(LINK,"link","MIDI Link",0,2,1,"",3,C_LINK,"LINK",0) \
X(SAT,"satur","Mix Saturation",0,100,35,"%",0,0,"OSCILLATORS",1) \
X(EGATE,"envgate","Gate Mode",0,1,1,"",2,C_ONOFF,"ENVELOPE",1) \
X(RETRIG,"retrig","Retrig",0,1,1,"",2,C_ONOFF,"ENVELOPE",1) \
X(LRETR,"lforetrig","LFO Retrig",0,1,1,"",2,C_ONOFF,"LFO",1) \
X(TILT,"tilt","Tilt EQ",-12,12,1.5f,"dB",0,0,"PEDALS",1) \
X(SDIV,"seqdiv","Rate Div",0,2,1,"",3,C_SDIV,"SEQUENCER",0) \
X(MATON,"matrixon","Mod Matrix",0,1,1,"",2,C_ONOFF,"MOD MATRIX",1) \
X(DRUMON,"drumson","Drums On",0,1,1,"",2,C_ONOFF,"DRUMS",0) \
X(ACID,"acid","Acid 303",0,1,0,"",2,C_ONOFF,"ACID 303",1) \
X(ACUT,"acidcut","303 Cutoff",80,4500,520,"Hz",0,0,"ACID 303",1) \
X(ARES,"acidres","303 Reso",1,22,14,"",0,0,"ACID 303",1) \
X(AENV,"acidenv","303 Env Mod",0,100,82,"%",0,0,"ACID 303",1) \
X(ALVL,"acidlvl","303 Level",0,100,55,"%",0,0,"ACID 303",1) \
X(PAD,"pad","Poly Pad",0,1,0,"",2,C_ONOFF,"POLY PAD",1) \
X(PDET,"paddet","Pad Detune",0,50,18,"ct",0,0,"POLY PAD",1) \
X(PCUT,"padcut","Warmth LP",400,8000,2600,"Hz",0,0,"POLY PAD",1) \
X(PSWL,"padswell","Pad Swell",0.1f,2.5f,0.65f,"s",0,0,"POLY PAD",1) \
X(PLVL,"padlvl","Pad Level",0,100,40,"%",0,0,"POLY PAD",1) \
X(THEME,"theme","Screen Theme",0,6,0,"",7,C_THEME,"SCREEN",0) \
X(FX1,"fx1","Chain 1",0,9,1,"",10,C_PEDAL,"PEDALBOARD",1) X(FX2,"fx2","Chain 2",0,9,3,"",10,C_PEDAL,"PEDALBOARD",1) X(FX3,"fx3","Chain 3",0,9,4,"",10,C_PEDAL,"PEDALBOARD",1) X(FX4,"fx4","Chain 4",0,9,0,"",10,C_PEDAL,"PEDALBOARD",1) X(FX5,"fx5","Chain 5",0,9,0,"",10,C_PEDAL,"PEDALBOARD",1) X(FX6,"fx6","Chain 6",0,9,0,"",10,C_PEDAL,"PEDALBOARD",1) X(FX7,"fx7","Chain 7",0,9,0,"",10,C_PEDAL,"PEDALBOARD",1) X(FX8,"fx8","Chain 8",0,9,0,"",10,C_PEDAL,"PEDALBOARD",1) X(FX9,"fx9","Chain 9",0,9,0,"",10,C_PEDAL,"PEDALBOARD",1) \
X(DISTON,"diston","Distortion",0,1,1,"",2,C_ONOFF,"PEDALBOARD",1) X(ODON,"odon","Overdrive",0,1,0,"",2,C_ONOFF,"PEDALBOARD",1) X(DLYON,"dlyon","Delay",0,1,1,"",2,C_ONOFF,"PEDALBOARD",1) \
X(REVON,"revon","Reverb",0,1,1,"",2,C_ONOFF,"PEDALBOARD",1) X(CHOON,"choon","Chorus",0,1,0,"",2,C_ONOFF,"PEDALBOARD",1) X(PHAON,"phaon","Phaser",0,1,0,"",2,C_ONOFF,"PEDALBOARD",1) \
X(TREMON,"tremon","Tremolo",0,1,0,"",2,C_ONOFF,"PEDALBOARD",1) X(PEQON,"peqon","EQ",0,1,0,"",2,C_ONOFF,"PEDALBOARD",1) X(COMPON,"compon","Compressor",0,1,0,"",2,C_ONOFF,"PEDALBOARD",1) \
X(DISTLVL,"distlvl","Dist Level",0,100,70,"",0,0,"PEDALBOARD",1) \
X(ODRV,"oddrive","OD Drive",0,100,40,"",0,0,"PEDALBOARD",1) X(OTONE,"odtone","OD Tone",0,100,55,"",0,0,"PEDALBOARD",1) X(OLVL,"odlvl","OD Level",0,100,65,"",0,0,"PEDALBOARD",1) \
X(DLYMS,"dlyms","Delay Free Time",0,1000,0,"ms",0,0,"PEDALBOARD",1) X(REVDAMP,"revdamp","Reverb Damping",0,100,50,"",0,0,"PEDALBOARD",1) \
X(CRATE,"chorate","Chorus Rate",0,100,40,"",0,0,"PEDALBOARD",1) X(CDEP,"chodepth","Chorus Depth",0,100,50,"",0,0,"PEDALBOARD",1) X(CMIX,"chomix","Chorus Mix",0,100,40,"",0,0,"PEDALBOARD",1) \
X(PRATE,"pharate","Phaser Rate",0,100,35,"",0,0,"PEDALBOARD",1) X(PDEP,"phadepth","Phaser Depth",0,100,50,"",0,0,"PEDALBOARD",1) X(PFB,"phafb","Phaser Feedback",0,100,40,"",0,0,"PEDALBOARD",1) \
X(TSPD,"tremspeed","Tremolo Speed",0,100,50,"",0,0,"PEDALBOARD",1) X(TDEP,"tremdepth","Tremolo Depth",0,100,60,"",0,0,"PEDALBOARD",1) X(TWAVE,"tremwave","Tremolo Wave",0,100,50,"",0,0,"PEDALBOARD",1) \
X(PBASS,"peqbass","EQ Bass",0,100,50,"",0,0,"PEDALBOARD",1) X(PMID,"peqmid","EQ Mid",0,100,50,"",0,0,"PEDALBOARD",1) X(PTREB,"peqtreble","EQ Treble",0,100,50,"",0,0,"PEDALBOARD",1) \
X(CTHR,"compthresh","Comp Threshold",0,100,50,"",0,0,"PEDALBOARD",1) X(CRAT,"compratio","Comp Ratio",0,100,40,"",0,0,"PEDALBOARD",1) X(CATK,"compattack","Comp Attack",0,100,30,"",0,0,"PEDALBOARD",1) \
X(METRO,"metro","Metronome",0,1,0,"",2,C_ONOFF,"SEQUENCER",0) X(METLVL,"metrolvl","Click Level",0,100,50,"%",0,0,"MIXER",0)
static const char *const C_WAVE[] = { "SAW", "SQUARE", "TRI" }, *const C_FMODE[] = { "LP 24", "LP 12", "BP 12" },
  *const C_VOICING[] = { "POLY", "MONO" }, *const C_LWAVE[] = { "SINE", "TRI", "SQUARE", "SAW", "S+H" },
  *const C_SYNC[] = { "FREE", "1/1", "1/2", "1/4", "1/8", "1/16" },
  *const C_SRC[] = { "LFO 1", "LFO 2", "ENV", "VELOCITY", "MOD WHL", "BEND", "KEY" },
  *const C_DST[] = { "CUTOFF", "RESO", "PWM", "PITCH", "OSC 1", "OSC 2", "SUB", "AMP", "DRIVE" },
  *const C_PEDAL[] = { "-", "DISTORTION", "OVERDRIVE", "DELAY", "REVERB", "CHORUS", "PHASER", "TREMOLO", "EQ", "COMPRESSOR" },
  *const C_ONOFF[] = { "OFF", "ON" }, *const C_AMODE[] = { "UP", "DOWN", "UP/DN", "RANDOM" },
  *const C_ARATE[] = { "1/4", "1/8", "1/16", "1/32" }, *const C_CHORD[] = { "OFF", "TRIAD", "POWER", "OCTAVE" },
  *const C_SCALE[] = { "OFF", "MAJOR", "MINOR", "DORIAN", "PENTA MAJ", "PENTA MIN", "BLUES" },
  *const C_KEY[] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" },
  *const C_DTIME[] = { "1/32", "1/16", "1/8", "3/16", "1/4", "3/8" }, *const C_SDIV[] = { "1/8", "1/16", "1/32" }, *const C_THEME[] = { "STOMPFLOW", "SLATE", "CYBER", "AMBER", "SYNTH 80S", "EMERALD", "FLARE" }, *const C_LINK[] = { "OFF", "CONTROLS", "+ NOTES" }, *const C_ROLL[] = { "OFF", "1/8", "1/16", "1/32" };
#define X(e, ...) P_##e,
enum { PARAM_LIST(X) P_COUNT };
#undef X
#define X(e, id, nm, a, b, d, u, st, ch, g, k) { id, nm, a, b, d, u, st, ch },
static const MW_PARAM PARAMS[P_COUNT] = { PARAM_LIST(X) };
#undef X
#define X(e, id, nm, a, b, d, u, st, ch, g, k) g,
static const char *const GROUPS[P_COUNT] = { PARAM_LIST(X) };
#undef X
#define X(e, id, nm, a, b, d, u, st, ch, g, k) k,
static const uint8_t IS_SOUND[P_COUNT] = { PARAM_LIST(X) };
#undef X
