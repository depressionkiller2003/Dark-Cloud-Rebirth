from plan import *
from PIL import ImageDraw,ImageFont
import random
import argparse
parser=argparse.ArgumentParser(description='Render the terrain atlas from the Unreal height samples and route plan.')
parser.add_argument('--through',choices=list(sites),help='Reveal villages through this story stop. Omit for full developer atlas.')
args=parser.parse_args()
planning=args.through is None
seen=list(sites) if planning else list(sites)[:list(sites).index(args.through)+1]
rng=np.random.default_rng(251)
random.seed(22)
terrain=root/'BuildLogs/NoruneTerrain/Mainland.r16'
z=np.fromfile(terrain if terrain.exists() else lab/'Mainland.r16','<u2').reshape(N,N).astype('f')/64-292
y,x=np.ogrid[0:N,0:N];y=y.astype('f')*scale;x=x.astype('f')*scale
def noise(k):
 return np.asarray(Image.fromarray(rng.standard_normal((k,k)).astype('f')).resize((N,N),Image.Resampling.BICUBIC))
def rgb(c):
 return np.array(list(bytes.fromhex(c)),dtype='f')
def blend(a,b,m):
 return a+(b-a)*m[...,None]
n=noise(28)*.62+noise(98)*.3+noise(258)*.12+noise(612)*.056
desert=smooth((x-3700+n*330)/960)*smooth((y-4330+n*360)/930)
forest=smooth((3740-y+n*306)/750)*smooth((x-1350+n*140)/950)*smooth((5700-x+n*240)/900)
base=blend(rgb('8a965e'),rgb('c5b36a'),smooth(n*.55+.5))
base=blend(base,blend(rgb('224e3d'),rgb('548051'),smooth(n*.53+.5)),forest)
base=blend(base,blend(rgb('c38447'),rgb('e8bd74'),smooth(n*.67+.5)),desert)
base=blend(base,rgb('ecd191'),smooth((20+n*7-z)/16))
base=blend(base,rgb('746654'),smooth((z+n*24-160)/115))
base=blend(base,rgb('bbb098'),smooth((z+n*18-261)/103))
base=blend(base,rgb('f4ebd8'),smooth((z+n*24-333)/110))
gy,gx=np.gradient(z/scale)
shade=np.clip((.91*gx+.69*gy+.8)/np.sqrt(1+gx*gx+gy*gy),-.74,1.29)
base*=np.clip(.63+.48*shade+.045*noise(1280)+.046*n,.36,1.4)[...,None]
base*=1-(.097*(z%25<1.15))[...,None]
sea=blend(rgb('134051'),rgb('4a9997'),smooth((z+34)/34))
sea=blend(sea,rgb('b7d6ba'),smooth((z+5)/6))
sea+=(noise(521)*2.8+np.sin(z*1.3)*2.8)[...,None]
base=blend(sea,base,smooth((z+1)/2))
im=Image.fromarray(np.uint8(np.clip(base,0,255)))
del base,sea,shade,gx,gy
d=ImageDraw.Draw(im,'RGBA')
def at(u,v):return (round(u/scale),round(v/scale))
def stroke(points,col,w):d.line(points,fill=col,width=w,joint='curve')
def trail(pts,col,w):
 stroke([at(u,v) for u,v,*_ in path(pts)],col,w)
def dot(p,r,col,outline=None,w=1):
 a,b=p;d.ellipse((a-r,b-r,a+r,b+r),fill=col,outline=outline,width=w)
ink='#132a27'; snow='#fff1cf';gold='#f5c96e'
def font(sz,style='b'):
 return ImageFont.truetype('C:/Windows/Fonts/'+dict(b='georgiab',r='georgia',i='georgiai',s='segoeuib',l='segoeui')[style]+'.ttf',sz)
def label(p,txt,sz=32,style='b',color=snow,anchor='mm',sw=4):
 d.text(p,txt,fill=color,font=font(sz,style),anchor=anchor,stroke_width=sw,stroke_fill='#142520')
def txt(u,v,*args,**kwargs):label(at(u,v),*args,**kwargs)
def dashed(pts,color,w=6,dash=14,gap=11):
 p=path(pts); ds=np.r_[0,np.cumsum(np.linalg.norm(np.diff(p,axis=0),axis=1))]
 for start in np.arange(0,ds[-1],(dash+gap)*scale):
  stroke([at(*[np.interp(l,ds,b) for b in p.T]) for l in (start,start+dash*scale)],color,w)
for i in range(1,8) if planning else ():
 k=round(i*1000/scale)
 stroke([(0,k),(N,k)],(255,246,199,28),2);stroke([(k,0),(k,N)],(255,246,199,28),2)
for _ in range(15700):
 u,v=random.randrange(8000),random.randrange(8000);a,b=at(u,v)
 if z[b,a]<25 or z[b,a]>242 or random.random()>forest[b,a]*.66+(1-desert[b,a])*.06:continue
 if any(math.hypot(u-X,v-Y)<D/2+60 for X,Y,Z,D in sites.values()):continue
 r=random.randint(3,9);dot((a+2,b+3),r,(13,39,28,122));dot((a,b),r,(21,60,36,155))
 dot((a-1,b-2),r*.69,(136,170,82,random.randrange(40,160)))
for r in rivers:
 trail(r,'#324d3d',22);trail(r,'#b2c39b',17);trail(r,'#317883',13);trail(r,'#6eaca3',5)
lake=np.sqrt(((x-3970)/560)**2+((y-4020)/438)**2)+n*.066
water=blend(rgb('154851'),rgb('479296'),smooth(lake*.93))
water=blend(water,rgb('9bc1a6'),smooth((lake-.95)/.1))
im.paste(Image.fromarray(np.uint8(water)),(0,0),Image.fromarray(np.uint8(255*smooth((1.04-lake)/.045))))
open_roads=[r for r in routes if r[0] in seen and r[1] in seen]
for (s,t,r) in open_roads:
 p=path(r,90)
 pts=[at(a,b) for a,b,_ in p if all(math.hypot(a-u,b-v)>diam/2 for u,v,h,diam in [sites[s],sites[t]])]
 stroke(pts,'#413226',18);stroke(pts,'#c57134',12);stroke(pts,'#ffe59a',7)
for (name,u,v,h),(a,b,c,diam) in zip(doors if planning else (),sites.values()):
 dashed([(u,v),(a,b)],'#382d24',10);dashed([(u,v),(a,b)],'#fff1c1',5)
for r in routes[:3]:
 if r not in open_roads:continue
 x0,y0,_=r[2][3];a,b=at(x0,y0)
 da,db=np.subtract(r[2][4][:2],r[2][2][:2]);l=math.hypot(da,db)
 def br(j,k):return (a+(j*da-k*db)/l,b+(j*db+k*da)/l)
 stroke([br(-26,0),br(26,0)],'#36271e',27)
 for i in range(-23,24,6):stroke([br(i,-11),br(i,11)],'#ecbc75',4)
 for i in [-1,1]:stroke([br(-28,12*i),br(28,12*i)],'#fff0ab',3)
for name,u,v,h in doors if planning else ():
 a,b=at(u,v)
 d.polygon([(a-18,b+12),(a-18,b-6),(a,b-21),(a+18,b-6),(a+18,b+12)],fill='#34291f',outline=snow,width=3)
 d.arc((a-7,b-9,a+7,b+6),180,360,fill=gold,width=4)
 for dx in [-7,7]:stroke([(a+dx,b-3),(a+dx,b+10)],gold,4)
if planning:
 boat=[(6520,2980),(6720,2930),(6780,2510),(6950,2210)]
 for a in [[(5880,2980),(6520,2980)],[(5220,5720),(5610,6050)]]:
  trail(a,ink,11);trail(a,'#ffdf96',5)
 dashed(boat,'#0e4559',11,18,15);dashed(boat,'#b2ffff',6,18,15)
 for p in (boat[0],boat[-1]):dot(at(*p),13,'#184c59','#bcffff',5)
 dot(at(5610,6050),22,'#302648',snow,3);a,b=at(5610,6050);dot((a-1,b),13,snow);dot((a+5,b-4),11,'#302648')
else:
 # Let the player read distant terrain without exposing future destinations.
 radius=np.minimum.reduce([np.hypot(x-sites[s][0],y-sites[s][1]) for s in seen])
 haze=smooth((radius-1180+210*n)/2290)
 fog=blend(rgb('344a52'),rgb('d8d7be'),smooth(.46+.24*n+.073*noise(44)))
 im.paste(Image.fromarray(np.uint8(fog)),(0,0),Image.fromarray(np.uint8(171*haze)))
for idx,((name,(u,v,h,diam)),offset) in enumerate(zip(sites.items(),[(-360,522),(-1350,0),(0,-506),(-260,-415)])):
 if name not in seen:continue
 a,b=at(u,v);rad=int(diam/2/scale)
 dot((a,b),rad+6,ink);dot((a,b),rad,None,gold,5)
 dot((a,b),rad-10,None,'#9e7b47',2)
 if name=='Norune':
  # Tapered windmill and four sails on an enamel medallion.
  d.polygon([(a-12,b-14),(a+12,b-14),(a+19,b+32),(a-19,b+32)],fill=gold)
  d.rectangle((a-5,b+16,a+5,b+33),fill=ink)
  stroke([(a-33,b+34),(a+33,b+34)],snow,3)
  for i in range(4):
   t=i*math.pi/2+.66
   def sail(j,k):return (a+j*math.cos(t)-k*math.sin(t),b-12+j*math.sin(t)+k*math.cos(t))
   stroke([sail(0,0),sail(39,0)],ink,8)
   stroke([sail(0,0),sail(39,0)],snow,3)
   d.polygon([sail(11,0),sail(17,-9),sail(39,-9),sail(39,0)],fill=snow,outline=ink,width=1)
  dot((a,b-12),7,gold,ink,2)
 else:
  d.polygon([(a-32,b-3),(a,b-31),(a+32,b-3),(a+24,b-3),(a+24,b+24),(a-24,b+24),(a-24,b-3)],fill=gold)
  d.rectangle((a-7,b+4,a+7,b+24),fill=ink)
 cap=name+' Village' if idx<2 else name
 txt(u+offset[0],v+offset[1],cap,52 if planning else 60,'b',sw=6)
# engraved compass and distance rule
a,b=174,180
dot((a,b),82,(16,40,40,176),gold,2)
for i in range(8):
 t=i*math.pi/4
 def needle(x,y):return(a+x*math.cos(t)-y*math.sin(t),b+x*math.sin(t)+y*math.cos(t))
 k=75 if i%2==0 else 45
 d.polygon([needle(-12,0),needle(0,-k),needle(0,0)],snow)
 d.polygon([needle(12,0),needle(0,-k),needle(0,0)],'#b48145')
d.polygon([(a,79),(a-9,93),(a+9,93)],fill=gold)
for gap in [9,16]:d.rectangle((gap,gap,N-gap,N-gap),outline=gold,width=3 if gap==9 else 1)
destination='Mainland' if planning else 'PlayerMap'
im.save(out/(destination+'.png'))
im.resize((920,920),Image.Resampling.LANCZOS).save(lab/(destination+'-proof.png'))
