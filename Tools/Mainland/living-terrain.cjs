// Offline cartographic relief. Run with Node + sharp from any working directory.
const fs=require("node:fs"),path=require("node:path"),sharp=require("sharp");
const root=path.resolve(__dirname,"../.."),out=path.join(root,"output/Mainland");
const plan=JSON.parse(fs.readFileSync(path.join(out,"Mainland.json")));
const terrain=path.join(root,"BuildLogs/NoruneTerrain/Mainland.r16");
const raw=fs.readFileSync(fs.existsSync(terrain)?terrain:path.join(root,"BuildLogs/MainlandLab/Mainland.r16"));
const n=Math.sqrt(raw.length/2), size=plan.size_m;
if(n!==2017||size!==8000)throw Error("Check landscape import transform before rebuilding");
const rivers=JSON.parse(fs.readFileSync(path.join(__dirname,"plan.py"),"utf8").match(/^rivers=(\[[\s\S]*?\])\s*^doors=/m)[1].replaceAll('(', '[').replaceAll(')', ']'));
const map={...plan,rivers,grid:n,origin_cm:[-400000,-400000,22000],unitsPerMetre:100};
fs.writeFileSync(path.join(out,"Geography.js"),"window.GEOGRAPHY="+JSON.stringify(map)+";\n");
const z=Float32Array.from(new Uint16Array(raw.buffer,raw.byteOffset,n*n),a=>a/64-292);
const rgb=Buffer.alloc(n*n*3),mist=Buffer.alloc(n*n*3);
let seed=411;
const rnd=()=>((seed=Math.imul(1664525,seed)+1013904223>>>0)/4294967296);
const table=Float32Array.from({length:1024*1024},()=>rnd()-.5);
const clamp=t=>Math.max(0,Math.min(1,t)),mix=(a,b,t)=>a+(b-a)*t;
function smooth(t){t=clamp(t);return t*t*(3-2*t)}
function noise(x,y,k){
 x/=k;y/=k;const i=Math.floor(x),j=Math.floor(y),p=(j&1023)*1024+(i&1023),u=smooth(x-i);
 return mix(mix(table[p],table[(p+1)&1048575],u),mix(table[(p+1024)&1048575],table[(p+1025)&1048575],u),smooth(y-j))
}
function tone(a,b,t){return a.map((v,j)=>mix(v,b[j],smooth(t)))}
const at=(x,y)=>z[Math.min(n-1,Math.max(0,y))*n+Math.min(n-1,Math.max(0,x))];
for(let y=0;y<n;y++)for(let x=0;x<n;x++){
 const i=y*n+x,h=z[i],u=x*size/(n-1),v=y*size/(n-1);
 const grain=rnd()-.5,fine=noise(x,y,4)+.6*noise(x,y,2)+.25*grain;
 const k=noise(x,y,83)+.62*noise(x,y,30)+.42*noise(x,y,12)+.21*fine;
 const cloud=noise(x,y,170)+k*.67+noise(x,y,37)*.25;
 const dx=(at(x+1,y)-at(x-1,y))*.18+(at(x+6,y)-at(x-6,y))*.021;
 const dy=(at(x,y+1)-at(x,y-1))*.18+(at(x,y+6)-at(x,y-6))*.021;
 const light=(.82*dx+.78*dy+.91)/Math.hypot(1,dx,dy);
 let c=tone([61,99,60],[206,191,94],.49+k*.92);
 c=tone(c,[21,71,54],smooth((3900-v)/800)*smooth((u-1250)/1100)*smooth((5650-u)/800)*(.68-k*.5));
 c=tone(c,[225,153,76],smooth((u-3540+400*k)/1430)*smooth((v-4250)/1100));
 c=tone(c,[114,97,86],(h+35*k-136)/107);
 c=tone(c,[247,244,219],(h+37*k-251)/92);
 c=tone(c,[240,211,145],(16-h)/12);
 let shade=.69+.43*light+fine*.12+grain*.054;
 if(h>2 && h%32<.95)shade*=.91;
 if(h<0){
  c=tone([15,51,76],[44,159,160],(h+34)/32);
  c=tone(c,[255,247,193],(h+4)/4);
  shade=.96+fine*.06+k*.12+.045*Math.sin(h*2.4);
 }
 const fog=tone([44,70,84],[224,226,208],.52+cloud*.76);
 for(let j=0;j<3;j++){
  rgb[i*3+j]=Math.min(255,Math.max(0,Math.round(c[j]*shade)));
  mist[i*3+j]=Math.round(fog[j]+grain*9);
 }
}
for(const [data,name] of [[rgb,"Relief"],[mist,"Mist"]])
 sharp(data,{raw:{width:n,height:n,channels:3}}).jpeg({quality:94,chromaSubsampling:"4:4:4"}).toFile(path.join(out,name+".jpg")).catch(e=>{console.error(e);process.exitCode=1});
