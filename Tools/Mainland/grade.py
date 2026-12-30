"""Generate a graded mainland, independent of the original height field."""
from plan import *
stage=root/'BuildLogs/NoruneTerrain'
spec=json.loads((out/'Mainland.json').read_text())
z=(np.fromfile(lab/'Mainland.r16','<u2').reshape(N,N).astype(float)-32768)/64+220
Y,X=np.ogrid[:N,:N]; X=X*scale;Y=Y*scale
def fade(t):
 t=np.clip(t,0,1);return t*t*(3-2*t)
# Relief beyond the building ring, with a saddle either side of the east road.
for x,y,w,d,h in [(1420,4650,249,420,114),(1740,5150,187,210,64),(2520,4620,143,152,48),(2250,5170,190,140,68),(2230,3950,135,148,56),(2575,4215,136,170,56),(788,4240,300,565,79),(3570,4760,170,240,115),(3640,5590,165,139,104)]:
 r=np.hypot((X-x)/w,(Y-y)/d)
 z+=h*np.exp(-r*r)*(1+.12*np.sin(X/49+Y/80)+.08*np.cos(Y/21-X/60))*fade((np.hypot(X-2050,Y-4650)-270)/130)
# Break up low coastal flats into a beach and narrow littoral shelf.
z+=np.sin(X/31+Y/58)*np.cos(Y/17)*1.5*fade((16-abs(z))/10)
def curve(pts):
 a=path(pts,64);s=np.r_[0,np.cumsum(np.linalg.norm(np.diff(a[:,:2],axis=0),axis=1))]
 t=np.linspace(0,s[-1],int(s[-1]/2)+1)
 return np.column_stack([np.interp(t,s,a[:,i]) for i in range(3)])
def brush(a,w,core,offset=0):
 m=np.full_like(z,w+2);h=np.zeros_like(z)
 for x,y,v in a:
  i=slice(max(0,int((x-w)/scale)),min(N,int((x+w)/scale)+2))
  j=slice(max(0,int((y-w)/scale)),min(N,int((y+w)/scale)+2))
  r=np.hypot(X[:,i]-x,Y[j,:]-y)
  h[j,i]=np.where(r<m[j,i],v,h[j,i]);np.minimum(m[j,i],r,out=m[j,i])
 weight=fade((w-m)/(w-core))
 z[:]+=weight*(h+offset-z)
def anchor(s,t):
 return next([x,y,sites[s][2]] for lab,x,y in spec['sites'][s]['anchors'] if lab==t)
roads=[];waters=[];decks=[]
def grade(a):
 # Limit vertical change to 9.5%, flatten the gate aprons and ease slope breaks.
 for b in (a,a[::-1]):
  v=b[0,2];delta=np.maximum(0,np.arange(len(b))-9)*.19
  b[:,2]=np.clip(b[:,2],v-delta,v+delta)
 for b in (a,a[::-1]):
  for j in range(1,len(b)):b[j,2]=np.clip(b[j,2],b[j-1,2]-.19,b[j-1,2]+.19)
 for _ in range(3):a[:,2]=np.convolve(np.pad(a[:,2],7,mode='edge'),np.ones(15)/15,'valid')
for n,(s,t,r) in enumerate(routes):
 a=curve([anchor(s,t)]+r[1:-1]+[anchor(t,s)])
 grade(a)
 if n<3:
  k=np.argmin(np.linalg.norm(a[:,:2]-r[3][:2],axis=1))
  # Span the full eroded valley. Keep the centreline level between abutments.
  b=38;v=a[k,2];ii=np.arange(len(a));a[:,2]+=fade((b+45-abs(ii-k))/45)*(v-a[:,2])
  decks.append([n,k-b,k+b])
 if n==0:brush(a[:720],85,15)
 if n==3:brush(a[700:],85,15)
 roads.append(a)
a=curve([anchor('Norune','Divine Beast Cave'),[1700,4360,96],[1600,4260,102],doors[0][1:]])
grade(a);brush(a,55,12);roads.append(a)
# Water levels follow distance along each channel. Concentrate a drop on two rock ledges.
for idx,pts in enumerate(rivers+[[[1610,3540,165],[1750,3850,146],[1820,4130,112],[2020,4250,101],[2220,4140,94],[2330,3910,89],[2490,3680,85],[2690,3600,82]]]):
 a=curve(pts)
 a[:,2]=np.minimum.accumulate(a[:,2])
 if idx==0:
  a[:,2]=np.where((a[:,0]>3440)&(a[:,0]<4520),60,a[:,2])
  a[a[:,0]>=6490,2]=0
 if idx==1:a[:,2]=np.maximum(60,a[:,2])
 if idx==2:
  nearest=np.argmin(np.linalg.norm(waters[0][:,:2]-a[-1,:2],axis=1))
  a=curve(pts[:-1]+[waters[0][nearest].tolist()])
  a[:,2]=np.minimum.accumulate(a[:,2])
 if idx in (0,2):
  k=int(len(a)*(.178 if idx==0 else .32));l=k-51;r=k+51
  a[l:r,2]=np.interp(np.arange(l,r),[l,k-2,k+2,r],[a[l,2],a[l,2]-.9,a[r,2]+.9,a[r,2]])
 a[:,2]=np.minimum.accumulate(a[:,2])
 # Maintain banks, cut a bed and blend lake reaches at a single elevation.
 keep=z.copy()
 brush(a,62 if idx!=2 else 35,32 if idx!=2 else 15,4 if idx!=2 else 2.6)
 brush(a,32 if idx!=2 else 15,14 if idx!=2 else 6,-4 if idx!=2 else -6.0)
 if idx<2:
  dist=np.hypot((X-3970)/560,(Y-4020)/438)
  f=fade((1.01-dist)/.17)
  z[:]+=f*(np.minimum(z,keep)-z)
  if idx==0:
   f=fade((X-6360)/160)
   z[:]+=f*(np.minimum(z,keep)-z)
 else:
  f=fade((65-np.hypot(X-a[-1,0],Y-a[-1,1]))/40)
  z[:]+=f*(np.minimum(z,keep)-z)
 waters.append(a)
for u,v,h,d in sites.values():
 f=fade((np.hypot(X-u,Y-v)-d/2)/14)
 z[:]=z*f+h*(1-f)
z=np.round(z*64)/64
np.rint(32768+(z-220)*64).astype('<u2').tofile(stage/'Mainland.r16')
def ground(x,y):
 x=np.clip(x/scale,0,N-1.001);y=np.clip(y/scale,0,N-1.001)
 i=np.floor(x).astype(int);j=np.floor(y).astype(int)
 return (z[j,i]*(1-x+i)+z[j,i+1]*(x-i))*(1-y+j)+(z[j+1,i]*(1-x+i)+z[j+1,i+1]*(x-i))*(y-j)
for n,a in enumerate(roads):
 if n in (1,2):continue
 if n==0:a=a[:700]
 if n==3:a=a[720:]
 t=ground(*a[:,:2].T);mask=np.ones(len(a),bool)
 if n<3:
  _,b,e=decks[n];mask[b:e+1]=False
  print('deck',n,t[b],t[e],a[b,2],a[e,2])
 print('road',n,'grade',abs(np.diff(a[:,2])).max()/2,'error',abs(t-a[:,2])[mask].max())
for a in waters:print('water',a[0],a[-1],np.diff(a[:,2]).max(),(ground(*a[:,:2].T)-a[:,2]).max())
np.savez(stage/'layout.npz',z=z,decks=decks,**{'road'+str(i):a for i,a in enumerate(roads)},**{'flow'+str(i):a for i,a in enumerate(waters)})
