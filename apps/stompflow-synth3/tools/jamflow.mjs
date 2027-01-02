// a JamFlow AD-202 patch in MWAVE's units. The page imports JamFlow's own JSON with the same function
export function conv(p,base){
 p={...base,...p,extra:{acid:{...base.extra.acid,...(p.extra?.acid||{})},pad:{...base.extra.pad,...(p.extra?.pad||{})}}};
 const cl=(v,l,h)=>Math.min(h,Math.max(l,v)),ix=(a,v)=>Math.max(0,a.indexOf(v)),free=!p.lfoSync||p.lfo1Div=='free'||p.lfo1Rate!=base.lfo1Rate;
 const o={OSC1:p.saw,OSC2:p.pulse,PWM:p.pwm,DETUNE:p.detune,SUB:p.sub*.8,NOISE:p.noise*.3,SEMI:p.osc2Oct,SAT:p.satDrive,FDRIVE:p.filterDrive,
 CUTOFF:p.cutoff,RESO:cl(Math.sqrt(Math.max(0,(p.resonance*.65-.7)/11))*100,0,98),ENVAMT:cl(Math.log2(Math.max(.02,1+p.envAmt/100*4800/p.cutoff))/6*100,-100,100),KEYTRK:p.keyTrack,VELFLT:p.velAmt,FMODE:ix(["LP24","LP12","BP12"],p.filterMode),
 ATTACK:p.envA/1000,DECAY:p.envD/1000,SUSTAIN:p.envS,RELEASE:p.envR/1000,EGATE:+p.envGate,RETRIG:+p.envRetrig,LRETR:+p.lfoRetrig,
 L1WAVE:ix(["sine","triangle","square","sawtooth","sh"],p.lfo1Wave),L1RATE:p.lfo1Rate,L1DLY:p.lfo1Delay,L1SYNC:free?0:ix(["free","1/1","1/2","1/4","1/8","1/16"],p.lfo1Div),L2WAVE:ix(["sine","triangle","square","sawtooth"],p.lfo2Wave),L2RATE:p.lfo2Rate,
 DIST:p.distDrive*.8,TILT:p.tiltGain,DLYMIX:p.delayMix*.8,DLYFB:p.delayFb,ARP:+p.arpOn,AMODE:ix(["up","down","updown","random"],p.arpMode),AOCT:p.arpOct,GLIDE:p.glideMs,SPREAD:p.spread,VOICING:p.polyMode?0:1,MATON:+p.matrixOn,
 ACID:+p.extra.acid.on,ACUT:p.extra.acid.cutoff,ARES:p.extra.acid.reso,AENV:p.extra.acid.envMod,ALVL:p.extra.acid.level,PAD:+p.extra.pad.on,PDET:p.extra.pad.detune,PCUT:p.extra.pad.cutoff,PSWL:p.extra.pad.release/1000,PLVL:p.extra.pad.level};
 const S=["lfo1","lfo2","env","vel","mod","pitch","key"],D=["cutoff","resonance","pwm","","saw","pulse","sub","amp","drive"],K={lfo1:.3,env:0,vel:0,key:0,lfo2:1,mod:1,pitch:1};
 // JamFlow's matrix moves the cutoff in Hz and takes ENV, VELOCITY and KEY as constants: only what differs from its defaults is carried over in full
 p.matrix.slice(0,6).forEach((m,i)=>{const b=base.matrix[i],same=b.src==m.src&&b.dst==m.dst&&b.amt==m.amt;o[`M${i+1}SRC`]=ix(S,m.src);o[`M${i+1}DST`]=ix(D,m.dst);o[`M${i+1}AMT`]=same?[8,0,22,0,40,0][i]:m.amt*(m.src=="lfo1"?.5:1)});
 if(p.lfo1Wave=="sh")o.M1AMT=30;
 for(const k in o)o[k]=+(+o[k]).toFixed(4);return o}
