// Offline PBR texture bake for the Norune kit. Node with sharp.
const sharp=require("sharp"),fs=require("fs"),path=require("path");
const root=path.resolve(__dirname,"../../../Assets/Norune Village"),dir=path.join(root,"Materials");
const N=2048,P=N*N,M=N-1,tau=Math.PI*2,raw={width:N,height:N,channels:3};
const clamp=x=>Math.max(0,Math.min(1,x)),mix=(a,b,t)=>a+t*(b-a),byte=x=>Math.round(clamp(x)*255);
let seed=1331;
function rand(){return (seed=(Math.imul(1664525,seed)+1013904223)>>>0)/4294967296}
function tile(x,y){return (y&M)*N+(x&M)}
function ease(t){return t*t*(3-2*t)}
function weight(x){return .5*ease(clamp((132-Math.min(x,M-x))/132))}
function field(kw,kh){
 const a=Float32Array.from({length:kw*kh},()=>rand()-.5);
 return (x,y)=>{let px=(x+N*2)*kw/N,py=(y+N*2)*kh/N,i=Math.floor(px),j=Math.floor(py),u=ease(px-i),v=ease(py-j);
 let k=i%kw,l=(i+1)%kw,r=j%kh*kw,s=(j+1)%kh*kw;return mix(mix(a[k+r],a[l+r],u),mix(a[k+s],a[l+s],u),v)}
}
function write(name,buf,channels=3){return sharp(buf,{raw:{...raw,channels}}).png({compressionLevel:4}).toFile(path.join(dir,name+".png"))}
async function bake(name,base,strength){
 const water=["River","Foam","Lake","Fall"].includes(name);
 const data=water?null:await sharp(path.join(root,"Reference/Art",name+".png")).removeAlpha().resize(N,N).raw().toBuffer();
 const col=Buffer.alloc(P*3),h=new Float32Array(P),rough=Buffer.alloc(P),norm=Buffer.alloc(3*P),dx=Buffer.alloc(3*P),height=Buffer.alloc(P),mask=Buffer.alloc(P);
 const vert=name==="Fall",a=field(vert?42:17,vert?5:26),b=field(vert?120:56,vert?11:88),c=field(vert?388:180,vert?26:290),d=field(11,13);
 for(let y=0;y<N;y++)for(let x=0;x<N;x++){
  let i=y*N+x,f=rand()-.5;
  if(!water){
   // Symmetric overlap at tile boundaries; preserve continuous UV repetition.
   const u=weight(x),v=weight(y),t=y*N+M-x,r=(M-y)*N+x,s=P-1-i;
   for(let k=0;k<3;k++)col[3*i+k]=Math.round(mix(mix(data[i*3+k],data[t*3+k],u),mix(data[r*3+k],data[s*3+k],u),v));
   const l=(col[3*i]*.27+col[3*i+1]*.61+col[3*i+2]*.12)/255;
   h[i]=clamp(.1+l*.76+f*.023+c(x,y)*.044);
   rough[i]=byte(base+(.48-l)*.27+.042*f+.055*b(x,y));
  }else{
   let q=x+d(x,y)*47,p=y+28*a(x,y),z=a(q,p)*.53+b(q,p)*.28+c(q,p)*.15+.025*f;
   let fo=clamp((z+.02)*2.8),blue=name==="Lake"?[14,73,84]:[31,109,112];
   let w=vert?.32+fo*.58:name==="Foam"?.78+.17*z:.028+z*.12;
   for(let k=0;k<3;k++)col[i*3+k]=byte(mix(blue[k]/255,[.85,.955,.95][k],w));
   h[i]=clamp(.5+z);rough[i]=byte(base+z*.11);mask[i]=byte(vert?.32+.65*fo:fo);
  }
 }
 for(let y=0;y<N;y++)for(let x=0;x<N;x++){
  const i=y*N+x;
  function diff(u,v){return h[tile(x-u,y-v)]-h[tile(x+u,y+v)]}
  const ax=strength*(diff(1,0)+diff(4,0)*.38+diff(13,0)*.14),ay=strength*(diff(0,1)+diff(0,4)*.38+diff(0,13)*.14);
  const inv=.5/Math.hypot(ax,ay,1);
  dx[i*3]=norm[i*3]=byte(.5+ax*inv);dx[i*3+1]=byte(.5+ay*inv);norm[i*3+1]=255-dx[i*3+1];
  dx[i*3+2]=norm[i*3+2]=byte(.5+inv);height[i]=byte(h[i])
 }
 await Promise.all([write(name+"_BaseColor",col),write(name+"_Roughness",rough,1),write(name+"_NormalGL",norm),write(name+"_NormalDX",dx),write(name+"_Height",height,1),...(water?[write(name+"_FoamMask",mask,1)]:[])]);
 console.log(name,"done")
}
(async()=>{for(let spec of [["Cliff",.78,2.55],["Meadow",.87,1.48],["Track",.81,1.95],["Shingle",.49,2.15],["Timber",.64,1.78],["Paving",.72,2.5],["Shore",.8,1.9],["River",.16,.72],["Lake",.11,.36],["Fall",.23,1.55],["Foam",.41,1.85]])await bake(...spec)})()
