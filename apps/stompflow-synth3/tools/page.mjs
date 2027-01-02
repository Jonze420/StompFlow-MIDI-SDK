// puts the page together: node tools/page.mjs build/synth3.wasm OUT.html
import fs from 'node:fs';
const at=p=>new URL('../'+p,import.meta.url),rd=p=>fs.readFileSync(at(p),'utf8'),b64=p=>fs.readFileSync(p).toString('base64');
const keys={};for(const m of rd('core/params.h').matchAll(/X\((\w+),"(\w+)"/g))keys[m[1]]=m[2];
const font=(n,f,w)=>`@font-face{font-family:"${n}";src:url(data:font/woff2;base64,${b64(at('web/fonts/'+f))}) format("woff2");font-weight:${w};font-display:swap}`;
const files=Object.fromEntries(fs.readdirSync(at('web/fonts')).map(f=>[f.toLowerCase().match(/orbitron|inter|jetbrains/)?.[0],f]));
const css=font('Orbitron',files.orbitron,'400 900')+font('Inter',files.inter,'100 900')+font('JetBrains Mono',files.jetbrains,'100 800')+'\n'+rd('web/style.css');
const svg=n=>'data:image/svg+xml;base64,'+b64(at(`web/brand/synth3-${n}.svg`)),logo={dark:svg('logo-dark'),light:svg('logo-light')};
const js=[`const LOGO=${JSON.stringify(logo)};`,rd('web/icons.js'),rd('web/jamflow-data.js'),`const KEY=${JSON.stringify(keys)};`,rd('tools/jamflow.mjs').replace('export function','function'),rd('web/app.js')].join('\n');
let s=rd('web/page.html');const put=(k,v)=>{if(!s.includes(k))throw new Error('no '+k);s=s.replace(k,()=>v)};
put('/*ICON*/',svg('icon'));put('/*TOUCH*/','data:image/png;base64,'+b64(at('web/brand/synth3-icon-180.png')));put('/*CSS*/',css);put('/*HOST*/',`const MWAVE_WASM="${b64(process.argv[2])}";\n`+rd('web/host.js'));put('/*APP*/',js);
fs.writeFileSync(process.argv[3],s);console.log(process.argv[3],Math.round(s.length/1024)+' KB');
