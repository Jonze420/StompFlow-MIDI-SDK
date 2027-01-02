// Synth3's other half: runs the engine's .wasm in the page, gives the page window.vibe,
// and joins an FM-1 or a VIBE over Web MIDI (USB or Bluetooth). Apache-2.0 - Jonze Ink LLC / StompFlow Studios
"use strict";
(()=>{
const B=atob(MWAVE_WASM),by=new Uint8Array(B.length);for(let i=0;i<B.length;i++)by[i]=B.charCodeAt(i);
const ls={get(k){try{return localStorage.getItem("synth3:"+k)}catch{return null}},set(k,v){try{localStorage.setItem("synth3:"+k,v)}catch{}}},files={};
let e,mod,imp,go,ctx,node,inNode,inBus,anIn,anOut,inKind="",midi,mIn,mOut,ble=null,follow=null;const cbV=[],cbD=[],cbF=[],mem=()=>e.memory.buffer,$=i=>document.getElementById(i),td=new TextDecoder();
const say=(t,l="")=>{const x=$("status-msg");if(x){x.textContent=t;x.className="status-msg"+(l?" is-"+l:"")}},led=(i,c)=>{const x=$("led-"+i);if(x)x.className="led"+(c?" is-"+c:"")};
const str=p=>{const u=new Uint8Array(mem());let n=p;while(u[n])n++;return td.decode(u.slice(p,n))};
const api=window.vibe={params:[],values:[],ready:new Promise(r=>go=r),theme:{accent:"#f97316"},
 onValues(f){cbV.push(f);f(api.values)},onData(f){cbD.push(f)},onFrame(f){cbF.push(f)},
 set(i,v){const p=api.params[i];v=Math.min(p.max,Math.max(p.min,v));e.vibe_wasm_param_set(i,v);e.vibe_wasm_event(10,i,1,v,0);api.values[i]=v;cbV.forEach(f=>f(api.values))},
 send(b){new Uint8Array(mem()).set(b,e.vibe_wasm_editor_inbox());e.vibe_wasm_editor_data_in(b.length)},
 note(n,v){e.vibe_wasm_event(9,n,v>0?1:0,v,0)}};
function boot(sr){if(e)e.vibe_wasm_event(18,0,1,0,0);e=new WebAssembly.Instance(mod,imp).exports;start.sr=sr;e.vibe_wasm_init(sr);api.params=[];const n=e.vibe_wasm_param_count();
 for(let i=0;i<n;i++){const q=e.vibe_wasm_param_info(i),u=new Uint32Array(mem(),q,8),f=new Float32Array(mem(),q,8),st=u[6];
  api.params.push({i,id:str(u[0]),name:str(u[1]),min:f[2],max:f[3],def:f[4],unit:str(u[5]),steps:st,choices:u[7]?Array.from(new Uint32Array(mem(),u[7],st),str):null,group:str(e.vibe_wasm_param_group(i))})}
 api.values=api.params.map(p=>e.vibe_wasm_param_value(p.i))}
const keep=()=>{if(e)e.vibe_wasm_event(18,0,1,0,0)};
function poll(){const h=new Uint32Array(mem(),e.vibe_wasm_editor_outbox(),1),fb=e.vibe_wasm_draw();
 if(h[0]){const d=new Uint8Array(mem(),e.vibe_wasm_editor_outbox()+4,h[0]).slice();h[0]=0;cbD.forEach(f=>f(d))}
 let c=0;for(const p of api.params){const v=e.vibe_wasm_param_value(p.i);if(v!==api.values[p.i]){api.values[p.i]=v;c=1}}if(c)cbV.forEach(f=>f(api.values));
 const px=new Uint16Array(mem(),fb,153600);cbF.forEach(f=>f(px))}
/* ---- sound */
const rec={on:0,a:[],n:0,t:0,blob:null};
function audio(ev){const t0=performance.now()+Math.max(0,ev.playbackTime-ctx.currentTime)*1e3;const L=ev.outputBuffer.getChannelData(0),R=ev.outputBuffer.getChannelData(1),I=inNode?ev.inputBuffer.getChannelData(0):null,io=e.vibe_wasm_io();
 for(let o=0;o<L.length;o+=128){if(I)new Float32Array(mem(),io,128).set(I.subarray(o,o+128));
  const T=new DataView(mem(),e.vibe_wasm_transport(),40);if(follow){follow.b+=128/ctx.sampleRate*follow.bpm/60;const er=follow.n/24-follow.b;follow.b+=Math.abs(er)>.25?er:er*.02;
   T.setInt32(0,1,true);T.setInt32(4,1,true);T.setFloat32(8,follow.bpm,true);T.setInt32(12,4,true);T.setInt32(16,4,true);T.setFloat64(24,follow.b,true);T.setFloat64(32,Math.floor(follow.b/4)*4,true)}else if(T.getInt32(0,true)){T.setInt32(0,0,true);T.setInt32(4,0,true)}
  e.vibe_wasm_audio(128,I?1:0);L.set(new Float32Array(mem(),io+1024,128),o);R.set(new Float32Array(mem(),io+2048,128),o);flush(t0+o/ctx.sampleRate*1e3)}
 if(rec.on){const q=new Int16Array(L.length*2);for(let i=0;i<L.length;i++){q[2*i]=Math.max(-1,Math.min(1,L[i]))*32767;q[2*i+1]=Math.max(-1,Math.min(1,R[i]))*32767}rec.a.push(q);rec.n+=L.length;const t=Math.floor(rec.n/ctx.sampleRate);if(t!=rec.t){rec.t=t;$("rt").textContent=String(t/60|0).padStart(2,0)+":"+String(t%60).padStart(2,0)}}}
/* who is on the other end: "mwave" (an FM-1 with MWAVE, a VIBE, another Synth3) speaks MWAVE Link on channel 16; "gear" is anything
   else with MIDI: it gets notes on the channel you choose, clock, start and stop, and never the link's controllers */
const peer={gear:ls.get("peer")=="gear",ch:Math.min(15,Math.max(0,(ls.get("ch")|0))),clock:ls.get("clock")!="0"};
const isLink=a=>a[0]==0xbf&&(a[1]==99||a[1]==98||a[1]==6||a[1]==38);
function outMsg(a){if(a[0]>=0xf8)return peer.clock||!peer.gear?a:null;if(!peer.gear)return a;if(isLink(a))return null;const h=a[0]&0xf0;return h==0x90||h==0x80?[h|peer.ch,a[1],a[2]]:a}
function flush(when){const m=e.vibe_wasm_midi_out(),h=new Uint32Array(mem(),m,4),q=new Uint8Array(mem(),m+16,1536);while(h[1]!==h[0]){const k=h[1]%256*6,s=q[k+2],a=outMsg(s>=0xf0?[s]:[s,q[k+3],q[k+4]]);if(a){if(mOut)try{when?mOut.send(a,when+(q[k]|q[k+1]<<8)/ctx.sampleRate*1e3):mOut.send(a)}catch{}if(ble)ble.q.push(a)}h[1]++}h[3]=0;if(ble&&ble.q.length)bleFlush()}
function wire(){if(node){node.onaudioprocess=null;node.disconnect()}node=ctx.createScriptProcessor(+(ls.get("lat")||512),1,2);node.onaudioprocess=audio;node.connect(ctx.destination);node.connect(anOut);inBus.connect(node)}
function start(){if(ctx){if(ctx.state!="running")ctx.resume();return}
 ctx=new(window.AudioContext||window.webkitAudioContext)({latencyHint:"interactive"});
 if(ctx.sampleRate!==start.sr){boot(ctx.sampleRate);MWAVE.e=e;api.send([1]);cbV.forEach(f=>f(api.values))}
 inBus=ctx.createGain();anIn=ctx.createAnalyser();anIn.fftSize=4096;inBus.connect(anIn);anOut=ctx.createAnalyser();anOut.fftSize=2048;anOut.smoothingTimeConstant=.75;
 wire();ctx.resume();document.body.classList.add("audio-on");const b=$("h-start");if(b)b.querySelector("span").textContent="Audio on";say(`Sound is on (${ctx.sampleRate} Hz).`,"ok")}
function wav(){const H=new DataView(new ArrayBuffer(44)),w=(o,t)=>[...t].forEach((c,i)=>H.setUint8(o+i,c.charCodeAt(0))),n=rec.n*4,sr=ctx.sampleRate;w(0,"RIFF");H.setUint32(4,36+n,true);w(8,"WAVEfmt ");H.setUint32(16,16,true);H.setUint16(20,1,true);H.setUint16(22,2,true);H.setUint32(24,sr,true);H.setUint32(28,sr*4,true);H.setUint16(32,4,true);H.setUint16(34,16,true);w(36,"data");H.setUint32(40,n,true);return new Blob([H,...rec.a],{type:"audio/wav"})}
/* ---- MIDI: any message in, whole */
const pI=id=>api.params.find(p=>p.id==id).i;
function rx(ev){const a=ev.data,s=a[0],h=s&0xf0,t=ev.timeStamp;if(s==0xfe||peer.gear&&isLink(a))return;rx.n=(rx.n||0)+1;
 if(s==0xf8){if(rx.t){const d=t-rx.t;if(d>5&&d<80)rx.d=rx.d?rx.d+(d-rx.d)*.06:d}rx.t=t;if(follow){follow.n++;if(rx.d)follow.bpm=2500/rx.d}}
 else if(s==0xfa||s==0xfb){follow={n:0,b:0,bpm:rx.d?2500/rx.d:api.values[pI("tempo")]};e.vibe_wasm_event(8,1,1,follow.bpm,0);e.vibe_wasm_event(8,0,1,0,0)}
 else if(s==0xfc){if(follow){follow=null;e.vibe_wasm_event(8,0,0,0,0);e.vibe_wasm_event(8,1,1,0,0)}}
 else if(h==0x90||h==0x80)e.vibe_wasm_event(9,a[1],h==0x90&&a[2]?1:0,a[2]/127,(s&15)|2<<8);
 else if(s<0xf0)e.vibe_wasm_event(5,0,0,0,s|(a[1]||0)<<8|(a[2]||0)<<16)}
function ports(){const sel=$("port"),names=new Set([...midi.inputs.values(),...midi.outputs.values()].map(p=>p.name)),was=sel.value;sel.replaceChildren(new Option("Choose a device",""),...[...names].map(n=>new Option(n,n)));
 const old=ls.get("port"),pick=names.has(was)&&was?was:names.has(old)?old:[...names].find(n=>/mwave|fm-?1|vibe/i.test(n))||"";sel.value=pick;join(pick)}
/* every other MIDI input plays too (a keyboard beside the FM-1), but only the chosen device gives clock and link settings */
function rxKeys(ev){const a=ev.data;if(a[0]<0xf0&&!isLink(a))rx(ev)}
function join(n){for(const p of midi.inputs.values())p.onmidimessage=p.name==n?rx:rxKeys;mIn=[...midi.inputs.values()].find(p=>p.name==n)||null;mOut=[...midi.outputs.values()].find(p=>p.name==n)||null;if(n)start();if(n)ls.set("port",n);led("midi",n?"on":"warn");say(n?`USB MIDI: ${n}.`+(peer.gear?"":" Press Get all to copy its settings here."):"MIDI is ready. Plug in an FM-1, a VIBE or a keyboard, then choose it.",n?"ok":"")}
async function usb(){start();if(!navigator.requestMIDIAccess){say("This browser has no MIDI. Use Chrome or Edge on Android or a computer.","warn");return}
 try{midi=await navigator.requestMIDIAccess();midi.onstatechange=ports;$("port").classList.remove("hide");ports()}catch{led("midi","err");say("MIDI isn't allowed on this page. Open the file from your own https address.","err")}}
/* ---- Bluetooth MIDI, straight from the page */
const SV="03b80e5a-ede8-4b33-a751-6ce34ec4c700",CH="7772e5db-3868-4112-a1a9-f2669d106bf3";let tries=0;
const LEN=s=>s>=0xf8?0:(s&0xe0)==0xc0?1:s<0xf0?2:s==0xf2?2:s==0xf1||s==0xf3?1:0;
function bleParse(d,t,put){let i=1,st=0;while(i<d.length){if(d[i]&0x80){i++;if(i<d.length&&d[i]&0x80){const s=d[i++];if(s>=0xf8){put([s],t);continue}st=s;if(s>=0xf0&&!LEN(s)){st=0;continue}}}if(!st){i++;continue}const n=LEN(st);if(i+n>d.length)break;put([st,...d.slice(i,i+n)],t);i+=n}}
function blePack(q,max){const t=Date.now()&8191,o=[0x80|t>>7];while(q.length&&o.length+1+q[0].length<=max)o.push(0x80|t&127,...q.shift());return new Uint8Array(o)}
async function bleFlush(){const b=ble;if(b.busy||!b.ch)return;b.busy=1;try{while(b.q.length){const keep=b.q.slice(),d=blePack(b.q,b.max);try{await(b.ch.writeValueWithoutResponse?b.ch.writeValueWithoutResponse(d):b.ch.writeValue(d))}catch(x){if(b.max>20&&b.dev.gatt.connected){b.q=keep.concat(b.q.slice(keep.length));b.max=20;continue}throw x}}}catch{b.q=[]}b.busy=0}
async function bleOpen(dev){const g=await dev.gatt.connect(),c=await(await g.getPrimaryService(SV)).getCharacteristic(CH);c.addEventListener("characteristicvaluechanged",v=>{const x=v.target.value;bleParse(new Uint8Array(x.buffer,x.byteOffset,x.byteLength),performance.now(),(m,t)=>rx({data:m,timeStamp:t}))});await c.startNotifications();ble={dev,ch:c,q:[],max:180,busy:0};tries=0;led("ble","on");say(`Bluetooth MIDI: connected to ${dev.name||"a device"}. Press Get all in Settings to copy its settings.`,"ok")}
function bleLost(dev){ble=null;if(tries==99){tries=0;led("ble");say("Bluetooth MIDI disconnected.","");return}led("ble","warn");if(tries>=5){led("ble","err");say("Bluetooth MIDI didn't come back. Press Bluetooth MIDI to try again.","err");return}const w=Math.min(16,2**tries++);say(`Bluetooth MIDI dropped out. Trying again in ${w} s (${tries} of 5).`,"warn");setTimeout(()=>bleOpen(dev).catch(()=>bleLost(dev)),w*1000)}
async function bt(){start();if(ble){api.host.bleOff();return}if(!navigator.bluetooth){say("Bluetooth from a page needs Chrome or Edge, on an https address.","warn");return}
 try{const d=await navigator.bluetooth.requestDevice({filters:[{services:[SV]}]});d.addEventListener("gattserverdisconnected",()=>bleLost(d));await bleOpen(d)}catch{led("ble","err");say("No Bluetooth device was connected.","warn")}}
function inOff(){if(!inNode)return;try{inNode.stop&&inNode.stop()}catch{}inNode.disconnect();inNode.mediaStream?.getTracks().forEach(t=>t.stop());inNode=null;inKind="";api.set(pI("input"),0);led("in");dispatchEvent(new Event("inputchange"))}
function inOn(n,k){inNode=n;inKind=k;n.connect(inBus);api.set(pI("input"),1);led("in","on");dispatchEvent(new Event("inputchange"))}
async function guitar(){start();if(inKind=="mic"){inOff();say("Input off.");return}
 try{const m=await navigator.mediaDevices.getUserMedia({audio:{echoCancellation:false,noiseSuppression:false,autoGainControl:false}});inOff();inOn(ctx.createMediaStreamSource(m),"mic");say("Input on. Use headphones, or it will feed back.","ok")}
 catch{led("in","err");say("The browser didn't allow the microphone. Allow it for this page, or open the file from an https address.","err")}}
async function file(f){start();try{const b=await ctx.decodeAudioData(await f.arrayBuffer());inOff();const n=ctx.createBufferSource();n.buffer=b;n.loop=true;n.start();inOn(n,"file");say(`Playing "${f.name}" through the pedals, looped.`,"ok")}catch{say("That file couldn't be read as audio. Try WAV, MP3, M4A or OGG.","err")}}
api.host={start,peer,setPeer(k,v){peer[k]=v;ls.set(k=="gear"?"peer":k,k=="gear"?v?"gear":"mwave":k=="clock"?+v:v)},bleOff(){const b=ble;if(b){tries=99;b.dev.gatt.disconnect()}},get bleOn(){return !!ble},get midiOn(){return !!(mIn||mOut)},midi:usb,join,ble:bt,input:guitar,file,inOff,get kind(){return inKind},get analyserIn(){return anIn},get analyserOut(){return anOut},get rate(){return ctx?ctx.sampleRate:48000},get recording(){return !!rec.on},get hasWav(){return !!rec.blob},get:ls.get,set:ls.set,
 latency(n){ls.set("lat",n);if(ctx)wire();say(`Latency buffer: ${Math.round(n/(ctx?ctx.sampleRate:48000)*1000)} ms.`,"ok")},
 touch(x,y){e.vibe_wasm_event(16,0,1,y*512+x,0);e.vibe_wasm_event(16,2,0,y*512+x,0)},
 download(n,b){const u=URL.createObjectURL(b),a=document.createElement("a");a.href=u;a.download=n;document.body.append(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(u),1e4)},
 rec(){start();if(!rec.on){rec.on=1;rec.a=[];rec.n=0;rec.t=0;$("rt").textContent="00:00";led("rec","err");document.body.classList.add("is-rec");say("Recording 16-bit stereo WAV.","warn")}else{rec.on=0;rec.blob=wav();rec.a=[];led("rec");document.body.classList.remove("is-rec");say("Recording stopped. Saving the WAV.","ok");api.host.saveWav()}},
 saveWav(){if(rec.blob)api.host.download("stompflow-synth3.wav",rec.blob)}};
addEventListener("DOMContentLoaded",()=>{
 document.addEventListener("visibilitychange",()=>{if(document.hidden)keep();else if(ctx)ctx.resume()});addEventListener("pagehide",keep);
 imp={env:{vibe_host_log(){},vibe_host_request(){},vibe_host_store(op,np,nl,dp,len){
  const n=td.decode(new Uint8Array(mem(),np,nl).slice());if(op==1){const d=new Uint8Array(mem(),dp,len).slice();files[n]=d;let s="";for(const c of d)s+=String.fromCharCode(c);ls.set(n,btoa(s));return 0}
  if(!files[n]){const s=ls.get(n);if(s)try{files[n]=Uint8Array.from(atob(s),c=>c.charCodeAt(0))}catch{}}const d=files[n];if(op==2)return d?d.length:-1;if(op==0&&d){const k=Math.min(len,d.length);new Uint8Array(mem(),dp,k).set(d.subarray(0,k));return k}if(op==3){delete files[n];return 0}return -1}}};
 WebAssembly.compile(by).then(r=>{mod=r;boot(48000);window.MWAVE={e,rx,rec,bleParse,blePack,get ble(){return ble},set ble(v){ble=v},get out(){return mOut},set out(v){mOut=v},start,audio:()=>ctx};go();
  setInterval(()=>{if(!ctx){for(let i=0;i<8;i++)e.vibe_wasm_audio(128,0);flush()}poll()},33)})})
})();
