"""Mainland regional blockout. Metres from NW, east x south, height above sea."""
from pathlib import Path
import numpy as np, json, math
from PIL import Image
root=Path(__file__).resolve().parents[2]
out=root/'output'/'Mainland'
lab=root/'BuildLogs'/'MainlandLab'
out.mkdir(parents=True,exist_ok=True)
N=2017
scale=8000/(N-1)
sites={'Norune':(2050,4650,86,520),'Matataki':(3500,2550,145,460),'Queens':(5880,2980,18,620),'Muska Lacka':(5220,5720,103,500)}
routes=[
 ('Norune','Matataki',[(2050,4650,86),(2340,4380,88),(2450,4090,96),(2830,3720,89),(3060,3430,101),(3065,3160,112),(3360,2930,134),(3500,2550,145)]),
 ('Matataki','Queens',[(3500,2550,145),(3840,2390,142),(4150,2450,121),(4560,2400,113),(4930,2390,104),(5250,2520,76),(5480,2830,45),(5880,2980,18)]),
 ('Queens','Muska Lacka',[(5880,2980,18),(5780,3440,24),(5840,3780,36),(5770,4260,30),(5650,4660,43),(5430,4900,68),(5480,5240,79),(5220,5720,103)]),
 ('Muska Lacka','Norune',[(5220,5720,103),(4810,5740,109),(4390,5500,144),(3960,5480,153),(3650,5240,137),(3200,5270,109),(2820,5030,89),(2450,5020,84),(2050,4650,86)])]
rivers=[[(1100,1450,290),(1420,1960,227),(1330,2440,176),(1870,3070,122),(2370,3160,101),(2600,3520,88),(2830,3720,79),(3100,3950,66),(3450,4010,60),(3940,4020,60),(4520,4090,60),(4920,4120,43),(5240,4300,32),(5540,4200,24),(5770,4260,17),(6040,4380,9),(6490,4240,0),(6730,4220,-22)],
 [(5080,970,260),(4620,1370,187),(4430,1990,134),(4560,2400,101),(4530,2770,88),(4300,3140,72),(4290,3540,60),(3940,4020,60)]]
doors=[('Divine Beast Cave',1470,4130,110),('Wise Owl Forest',3260,1930,165),('Shipwreck',6120,3530,12),('Sun and Moon Temple',4980,6260,136)]
def path(a,n=32):
 a=np.array(a,float); result=[]
 for i in range(len(a)-1):
  b,c,d,e=a[max(i-1,0)],a[i],a[i+1],a[min(i+2,len(a)-1)]
  for t in np.arange(n)/n:
   result.append(.5*(2*c+(d-b)*t+(2*b-5*c+4*d-e)*t*t+(3*c-b-3*d+e)*t**3))
 return np.array(result+[a[-1]])
def smooth(x):
 v=np.clip(x,0,1);return v*v*(3-2*v)
def generate():
 rng=np.random.default_rng(63)
 def noise(k):
  return np.asarray(Image.fromarray(rng.standard_normal((k,k)).astype('f')).resize((N,N),Image.Resampling.BICUBIC))
 y,x=np.ogrid[0:N,0:N];x=x.astype('f')*scale;y=y.astype('f')*scale
 def oval(u,v,a,b):
  return ((x-u)/a)**2+((y-v)/b)**2
 rough=sum(noise(i)*w for i,w in [(12,1),(35,.5),(81,.24),(167,.12),(334,.06),(713,.03)])
 peaks=0
 for u,v,a,b,z in [(600,3400,580,1950,251),(1500,890,1190,780,276),(3200,790,1200,870,222),(5080,1120,870,920,261),(2700,6200,970,690,232),(3710,5200,820,670,134),(950,5350,600,950,174),(5950,6310,940,800,127),(3880,2810,460,580,86),(2620,2560,730,620,104)]:
  peaks+=np.exp(-oval(u,v,a,b))*z
 z=90+rough*14+peaks*(.96+.20*rough+.16*noise(42)-.18*abs(noise(77)))
 z+=18*np.sin(x/60+y/130+rough)*smooth((x-4080)/1750)*smooth((y-4930)/1050)
 coast=np.minimum.reduce([6390-x+rough*121+170*np.sin(y/908)+y*0,7250-y+rough*165+200*np.cos(x/430),x+rough*140+180,y+rough*140+170])
 z=z*smooth((coast-40)/850)+np.minimum(coast*.18,12)*(1-smooth((coast-40)/850))
 z=np.maximum(z,-30+rough*5)
 isle=1-oval(7350,1920,460,765)+.129*rough
 z=np.maximum(z, np.minimum(isle*105,165))
 z=np.maximum(z, np.minimum((1-oval(7120,2770,140,163)+.19*rough)*35,60))
 z=np.clip(z,-29,458)
 # Carve the road corridors and drainage independently. Bridge decks remain open.
 def trace(pts,w,core,depth=0):
  dist=np.full_like(z,w+2);target=np.zeros_like(z)
  a=path(pts,10)
  for (u,v,h),(a1,b1,h1) in zip(a,a[1:]):
   dx=a1-u;dy=b1-v
   j=slice(max(0,int((min(v,b1)-w)/scale)),min(N,int((max(v,b1)+w)/scale)+2))
   i=slice(max(0,int((min(u,a1)-w)/scale)),min(N,int((max(u,a1)+w)/scale)+2))
   X=x[:,i]-float(u);Y=y[j,:]-float(v)
   t=np.clip((X*float(dx)+Y*float(dy))/float(dx*dx+dy*dy),0,1)
   m=np.hypot(X-t*float(dx),Y-t*float(dy))
   target[j,i]=np.where(m<dist[j,i],float(h)+t*float(h1-h),target[j,i]);np.minimum(dist[j,i],m,out=dist[j,i])
  wgt=smooth((w-dist)/(w-core))
  z[:]=z*(1-wgt)+wgt*(target-depth)
  return dist
 for s,t,r in routes:trace(r,206,34)
 for (name,u,v,h), (a,b,c,d) in zip(doors,sites.values()):trace([(a,b,c),((u+a)/2,(v+b)/2,(h+c)/2),(u,v,h)],94,18)
 for r in rivers:
  trace(r,225,72,-6)
  trace(r,72,25,6)
 lake=np.sqrt(oval(3970,4020,560,438))+.065*rough
 z=z*(1-smooth((1.36-lake)/.43))+smooth((1.36-lake)/.43)*(48+17*smooth((lake-.72)/.38))
 trace([(5220,5720,103),(5510,5900,116),(5610,6050,125)],155,28)
 for u,v,h,d in sites.values():
  f=smooth((np.hypot(x-u,y-v)-d/2-12)/185)
  z=z*f+h*(1-f)
 # Reserve a dry harbour approach on the east side of Queens.
 trace([(5880,2980,18),(6140,2980,18),(6520,2980,2)],84,26)
 z=np.clip(z,-30,470)
 raw=np.rint(32768+(z-220)*64).astype('<u2')
 raw.tofile(lab/'Mainland.r16')
 def hgt(u,v):
  return (int(raw[round(v/scale),round(u/scale)])-32768)/64+220
 marks=[];spec={'size_m':8000,'axes':'east, south, height above sea in metres from NW corner','sites':{},'roads':[],'markers':marks}
 def mark(kind,name,u,v,h=None):
  marks.append([kind,name,round(u,2),round(v,2),round(hgt(u,v)+1 if h is None else h,2)])
 for name,(u,v,h,d) in sites.items():
  spec['sites'][name]={'center_m':[u,v,h],'diameter_m':d,'anchors':[]}
  mark('Village',name,u,v)
  for dx,dy,s in [(0,-1,'N'),(1,0,'E'),(0,1,'S'),(-1,0,'W')]:mark('Limit',name+' perimeter '+s,u+dx*d/2,v+dy*d/2)
 def gate(name,pts,label):
  u,v,h,d=sites[name]
  for p in pts:
   if math.hypot(p[0]-u,p[1]-v)>=d/2:
    a,b=p[0]-u,p[1]-v; t=d/2/math.hypot(a,b);gu,gv=u+t*a,v+t*b
    mark('Gate',name+' - '+label,gu,gv)
    spec['sites'][name]['anchors'].append([label,round(gu,2),round(gv,2)])
    return np.array([gu,gv,h])
 for idx,(s,t,r) in enumerate(routes):
  pts=path(r,120);g1=gate(s,pts,t);g2=gate(t,pts[::-1],s)
  dd=np.cumsum(np.r_[0,np.linalg.norm(np.diff(pts,axis=0),axis=1)])
  length=dd[-1];dist=dd[-1]-np.interp(sites[s][3]/2,np.linalg.norm(pts[:121,:2]-pts[0,:2],axis=1),dd[:121])-np.interp(sites[t][3]/2,np.linalg.norm(pts[:-122:-1,:2]-pts[-1,:2],axis=1),length-dd[:-122:-1])
  spec['roads'].append({'from':s,'to':t,'guide_m':r,'center_m':round(length),'outside_m':round(dist),'walk_s':round(dist/1.5),'run_s':round(dist/5.5)})
  for i,(u,v,h) in enumerate(r[1:-1]):
   mark('Bridge' if idx<3 and i==2 else 'Road',f'R{idx+1} - {i+1:02d}',u,v,h+1)
 for name,(door,u,v,h) in zip(sites,doors):
  mark('Door',door,u,v);gate(name,[(u,v)],door)
 mark('Start','Norune approach',2320,4400,hgt(2320,4400)+1.4)
 mark('Dock','Queens pier',6520,2980);gate('Queens',[(6520,2980)],'Pier')
 mark('Travel','Lunar departure',5610,6050);gate('Muska Lacka',[(5610,6050)],'Moon')
 mark('Island','Lantern Isle',7350,1920)
 mark('Dock','Island pier',6950,2210,2)
 for kind,nm,u,v,hh in marks:
  if kind in ('Gate','Dock','Bridge','Travel'):print(kind,nm,u,v,hh,'terrain',hgt(u,v))
 (lab/'Markers.tsv').write_text(''.join(f'{k}\t{nm}\t{(u-4000)*100:.1f}\t{(v-4000)*100:.1f}\t{h*100:.1f}\n' for k,nm,u,v,h in marks))
 (out/'Mainland.json').write_text(json.dumps(spec,indent=2))
 print('markers',len(marks),'relief',z.min(),z.max())
if __name__=='__main__':generate()


