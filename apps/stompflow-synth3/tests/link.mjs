// Synth3's engine as it is built (.wasm) and the FM-1's MWAVE 1.3 firmware in fm1-base's simulator, joined by what each really sends.
// Usage: node tests/link.mjs FM1_HOST build/synth3.wasm OUT_DIR
//   FM1_HOST: fm1-base's tools/build.py <MWAVE 1.3 source>/fm1 --host makes fm1/build/host/mwave_host
// This is a simulator: it says the two programs agree, not that a real FM-1 was tried.
import fs from 'fs'; import {execFileSync} from 'child_process';
const [,, HOST, WASM, OUT] = process.argv; fs.mkdirSync(OUT,{recursive:true});
let fails=0; const ok=(c,t)=>{console.log((c?'ok   ':'FAIL ')+t); if(!c)fails++};
const fm1=(name,script)=>{fs.writeFileSync(`${OUT}/${name}.txt`,script); let o=''; try{o=execFileSync(HOST,[`${OUT}/${name}.txt`,OUT],{encoding:'utf8',maxBuffer:1e8})}catch(e){o=e.stdout}; return o};
const sent=(o,to)=>o.split('\n').filter(l=>/^  out /.test(l)&&l.includes(' '+to)).map(l=>l.trim().split(' ').slice(1,4).map(h=>parseInt(h,16)));
function vibe(sr=48000){
  const store={}; let e; const mem=()=>e.memory.buffer;
  const i=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync(WASM)),{env:{vibe_host_log(){},vibe_host_request(){},vibe_host_store:(op,np,nl,dp,len)=>{const n=Buffer.from(new Uint8Array(mem(),np,nl)).toString(); if(op==1){store[n]=new Uint8Array(mem(),dp,len).slice();return 0} if(op==0&&store[n]){const d=store[n].subarray(0,len);new Uint8Array(mem(),dp).set(d);return d.length} return -1}}});
  e=i.exports; e.vibe_wasm_init(sr);
  const cs=p=>{let s='';const u=new Uint8Array(mem());while(u[p])s+=String.fromCharCode(u[p++]);return s};
  const P=[]; for(let p=0;p<e.vibe_wasm_param_count();p++){const q=e.vibe_wasm_param_info(p),f=new Float32Array(mem(),q+8,3),u=new Uint32Array(mem(),q,8);P.push({i:p,id:cs(u[0]),min:f[0],max:f[1],steps:u[6]})}
  const v={e,P,out:[],audio:[],get:id=>e.vibe_wasm_param_value(P.find(x=>x.id==id).i),set:(id,x)=>e.vibe_wasm_param_set(P.find(y=>y.id==id).i,x),
    midi(a){const s=a[0]&0xF0; if(s==0x90||s==0x80)e.vibe_wasm_event(9,a[1],s==0x90&&a[2]?1:0,a[2]/127,(a[0]&15)|2<<8); else if(a[0]<0xF0)e.vibe_wasm_event(5,0,0,0,a[0]|a[1]<<8|a[2]<<16)},
    run(sec,tr){for(let n=0;n<sec*sr;n+=128){ if(tr)tr(n/sr); e.vibe_wasm_audio(128,0); v.audio.push(new Float32Array(mem(),e.vibe_wasm_io()+1024,128).slice()); if(!(n%1536))e.vibe_wasm_draw();
      const m=e.vibe_wasm_midi_out(),h=new Uint32Array(mem(),m,4),q=new Uint8Array(mem(),m+16,1536); while(h[1]!=h[0]){const k=h[1]%256*6; v.out.push([q[k+2],q[k+3],q[k+4]]);h[1]++}}},
    rms(a){const x=v.audio.slice(-Math.round(a*sr/128)); let s=0; for(const b of x)for(const y of b)s+=y*y; return Math.sqrt(s/x.length/128)}};
  return v}
const S='wait 700\n', hex=n=>n.toString(16).toUpperCase().padStart(2,'0');
const near=(a,b,p)=>Math.abs(a-b)<=(p.max-p.min)*.004+.51*(p.steps?0:1)*(p.max>100?1:0);

// 1. FM-1 -> VIBE, over Bluetooth to a device (Synth3): one knob, a step, a scene
let o=fm1('a',S+'wait 3000\nble connect\nwait 50\nturn K1 -25\nturn K2 20\ntap SEQ\nwait 30\ntap EDIT\ntapkey 2\nwait 30\ntap SEL\nwait 30\nturn K4 2\nwait 300\nout\nexpect cutoff 0\nexpect reso 0\n');
let m=sent(o,'BLE');
let v=vibe(); m.forEach(x=>v.midi(x)); v.run(.1);
ok(m.length>12&&m.length<260,`FM-1 sent ${m.length} messages over Bluetooth`);
console.log('     FM-1 says: '+o.split('\n').filter(l=>/cutoff|reso/.test(l)).map(s=>s.trim()).join(' | ')+`   Synth3 has cutoff ${v.get('cutoff').toFixed(0)}, reso ${v.get('reso').toFixed(0)}`);
const gv=id=>+(/got (\d+)/.exec(o.split('\n').find(l=>l.includes(id+' =='))))[1];
ok(Math.abs(v.get('cutoff')-gv('cutoff'))<1&&Math.abs(v.get('reso')-gv('reso'))<1,'both knobs arrive on Synth3');
v.out=[]; v.run(1); ok(v.out.filter(x=>x[0]==0xBF).length==0,'Synth3 does not send it back');
// 2. everything: a random sound, "Send all", into an FM-1
v=vibe(); const want={}; let seed=7; const rnd=()=>(seed=seed*16807%2147483647)/2147483647;
for(const p of v.P) if(!['volume','input','ingain','link','roll','arp','hold','theme'].includes(p.id)){let x=p.min+(p.max-p.min)*rnd(); if(p.steps)x=Math.round(x); v.set(p.id,x); want[p.id]=x}
v.run(.1); v.out=[]; for(const b of [[0x40,1]]){new Uint8Array(v.e.memory.buffer,v.e.vibe_wasm_editor_inbox()).set(b); v.e.vibe_wasm_editor_data_in(b.length)}
v.run(8); let all=v.out.filter(x=>x[0]==0xBF); ok(all.length>1500,`Synth3 "Send all": ${all.length} messages`);
const NEW=v.P.findIndex(p=>p.id=='fx1'),ids=Object.keys(want).filter(i=>v.P.find(p=>p.id==i).i<NEW); ok(all.some(x=>x[1]==99&&x[2]==83),'the pedalboard goes out in its own bank'); o=fm1('b',S+all.map(x=>`midi BLE-DEV ${x.map(hex).join(' ')}`).join('\n')+'\nwait 100\n'+ids.map(i=>`expect ${i} 99999`).join('\n')+'\n');
let wrong=[]; for(const id of ids){const l=o.split('\n').find(l=>new RegExp(`\\b${id}\\b`).test(l)); const g=+(/(-?\d+)\D*$/.exec(l.replace(/99999/g,''))||[])[1]; const p=v.P.find(x=>x.id==id); if(Math.abs(g-want[id])>Math.max(.51,(p.max-p.min)*.002))wrong.push(`${id} ${want[id].toFixed(2)}->${g}`)}
ok(!wrong.length,`${ids.length} values arrive on the FM-1 ${wrong.join(', ')}`);
// 2b. "Get all": the FM-1 answers with everything it has; Synth3's own pedals stay as they are
v=vibe(); v.set('fx1',5); v.set('choon',1); v.set('cutoff',333); v.run(.1); v.out=[]; new Uint8Array(v.e.memory.buffer,v.e.vibe_wasm_editor_inbox()).set([0x40,2]); v.e.vibe_wasm_editor_data_in(2); v.run(.05); const ask=v.out.filter(x=>x[0]==0xBF).slice(0,4);
o=fm1('b2',S+'wait 3000\nble connect\nwait 200\nturn K1 -9\nwait 200\n'+ask.map(x=>`midi BLE-DEV ${x.map(hex).join(' ')}`).join('\n')+'\nwait 14000\nout\nexpect cutoff 99999\nexpect reso 99999\nexpect decay 99999\nexpect fx1 99999\n'); const has14=/fx1 == 99999, got/.test(o); m=sent(o,'BLE'); m.forEach(x=>v.midi(x)); v.run(.2); const fc=+(/cutoff == 99999, got (-?\d+)/.exec(o)||[])[1];
ok(m.length>1500&&Math.abs(v.get('cutoff')-fc)<=1&&(has14?v.get('fx1')==1&&v.get('choon')==0:v.get('fx1')==5&&v.get('choon')==1),`"Get all" brings ${m.length} messages: cutoff ${v.get('cutoff').toFixed(0)} here, ${fc} on the FM-1; ${has14?'the FM-1\'s pedalboard comes too':'this pedalboard stays, as MWAVE 1.3 has none'}`);
// 3. notes and drums both ways
o=fm1('c',S+'wait 3000\nble connect\ntap GLO\nwait 20\ntap GLO\nwait 20\ntap GLO\nwait 20\nturn K1 1\nwait 30\nkey 7 down\nwait 60\nkey 7 up\nwait 60\nout\n'); m=sent(o,'BLE').filter(x=>(x[0]&0xE0)==0x80); ok(m.length==2,'a key with "+ NOTES": '+JSON.stringify(m));
v=vibe(); v.midi(m[0]); v.run(.3); let a=v.rms(.1); v.midi(m[1]); v.run(4); ok(a>.02&&v.rms(.1)<1e-3,`Synth3 plays it: ${a.toFixed(3)}, then silence`);
// 4. tempo: Synth3 leads, the FM-1 follows its clock (24 a beat at 125 BPM)
o=fm1('d',S+'midi FA 00 00\nclock 192 20\nexpect ext 1\nexpect playing 1\nexpect bpm 0\nexpect beat16 32\nmidi FC 00 00\nwait 60\nexpect playing 0\n'); const bpm=+/bpm == 0, got (\d+)/.exec(o)[1]; ok(Math.abs(bpm-125)<=1&&(o.match(/FAIL expect/g)||[]).length==1,`the FM-1 follows a 125 BPM clock: reads ${bpm}, and is on the exact beat`);
// the FM-1 leads: START, then 24 clocks a beat
const lead=ms=>{o=fm1('e',S+`tap PLAY\nwait ${ms}\nexpect clocks_out 0\ntap PLAY\nwait 50\nout\n`); return +/got (\d+)/.exec(o)[1]};
const c1=lead(5000),c2=lead(15000); m=sent(o,'USB').map(x=>x[0]); ok(m.includes(0xFA)&&m.includes(0xFC)&&Math.abs(c2-c1-512)<=1,`the FM-1 leads: START, ${c2-c1} clocks in 10 s (512 expected), STOP`);
// 5. audio over USB: the computer records the FM-1; the computer's sound goes through MWAVE
const wav=(f,n)=>{const b=Buffer.alloc(44+n.length*4); b.write('RIFF',0);b.writeUInt32LE(36+n.length*4,4);b.write('WAVEfmt ',8);b.writeUInt32LE(16,16);b.writeUInt16LE(1,20);b.writeUInt16LE(2,22);b.writeUInt32LE(44100,24);b.writeUInt32LE(176400,28);b.writeUInt16LE(4,32);b.writeUInt16LE(16,34);b.write('data',36);b.writeUInt32LE(n.length*4,40); n.forEach((x,i)=>{b.writeInt16LE(x*32767|0,44+i*4);b.writeInt16LE(x*32767|0,46+i*4)}); fs.writeFileSync(f,b)};
const rd=f=>{const b=fs.readFileSync(f),bits=b.readUInt16LE(34),ch=b.readUInt16LE(22);let d=b.indexOf('data')+8,s=0,n=0;for(let i=d;i+bits/8<=b.length;i+=bits/8*ch){const x=bits==16?b.readInt16LE(i)/32768:b.readIntLE(i,3)/8388608;s+=x*x;n++}return Math.sqrt(s/n)};
wav(`${OUT}/tone.wav`,Array.from({length:44100*3},(_,i)=>.4*Math.sin(i*2*Math.PI*330/44100)));
fm1('f',S+'master 4096\nwait 100\nusb_rec k.wav\nkey 7 down\nwait 800\nusb_recstop\nkey 7 up\n'); ok(rd(`${OUT}/k.wav`)>.01,`the computer records the FM-1: rms ${rd(`${OUT}/k.wav`).toFixed(3)}`);
fm1('g',S+'master 4096\nusb_play tone.wav\nwait 200\nusb_rec off.wav\nwait 600\nusb_recstop\ntap GLO\nwait 50\nturn K3 1\nwait 300\nusb_rec on.wav\nwait 600\nusb_recstop\n'); ok(rd(`${OUT}/off.wav`)<1e-3&&rd(`${OUT}/on.wav`)>.05,`the computer's sound through MWAVE: input off ${rd(`${OUT}/off.wav`).toFixed(4)}, on ${rd(`${OUT}/on.wav`).toFixed(3)}`);
console.log(fails?`${fails} FAILED`:'all passed'); process.exit(fails?1:0);
