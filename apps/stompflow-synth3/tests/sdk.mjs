// The SDK's companion package against the FM-1 firmware in fm1-base's simulator: node tests/sdk.mjs build/host/mwave_host OUT_DIR (run `pnpm build` first)
import fs from 'node:fs';import {execFileSync} from 'node:child_process';
import {encodeParam,encodeDrum,encodeRequestAll,MwaveLinkDecoder} from '../../../packages/mwave-link/dist/index.js';
const [,,HOST,OUT]=process.argv;fs.mkdirSync(OUT,{recursive:true});let bad=0;const ok=(c,t)=>{console.log((c?'ok   ':'FAIL ')+t);if(!c)bad++};
const m=a=>a.map(x=>`midi ${[...x.data].map(b=>b.toString(16).padStart(2,'0').toUpperCase()).join(' ')} BLE`).join('\n');
fs.writeFileSync(OUT+'/sdk.txt',['wait 700',m(encodeParam('cutoff',777)),m(encodeParam('fx1',6)),m(encodeParam('choon',1)),m(encodeDrum({scene:0,track:0,step:1,level:2})),'wait 100','expect cutoff 777','expect fx1 6','expect choon 1',m(encodeRequestAll()),'wait 14000',''].join('\n'));
let o='';try{o=execFileSync(HOST,[OUT+'/sdk.txt',OUT],{encoding:'utf8'})}catch(e){o=(e.stdout||'')+(e.stderr||'')}
ok(['cutoff == 777','fx1 == 6','choon == 1'].every(x=>o.includes('ok '+x)),'an app sets knobs and pedals on the FM-1');if(bad)console.log(o.slice(0,900));
const d=new MwaveLinkDecoder(),P=new Map(),D=[];let n=0;
for(const l of fs.readFileSync(OUT+'/midi_out.txt','utf8').split('\n')){const r=/: ((?:[0-9A-F]{2} ?){1,3}) -> USB/.exec(l.trim());if(!r)continue;const e=d.push({data:Uint8Array.from(r[1].trim().split(/\s+/),x=>parseInt(x,16))});if(e){n++;e.type=='param'?P.set(e.id,e.value):e.type=='drum'&&D.push(e)}}
ok(Math.abs(P.get('cutoff')-777)<1&&P.get('fx1')==6&&P.size>150&&D.some(x=>x.scene==0&&x.track==0&&x.step==1&&x.level==2),`and reads everything back: ${n} values, ${P.size} parameters`);
console.log(bad?bad+' FAILED':'all passed');process.exit(bad?1:0);
