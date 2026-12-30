"""Generate local-space mesh strips and masonry viaducts at surveyed elevations."""
from plan import *
stage=root/'BuildLogs/NoruneTerrain'
g=np.load(stage/'layout.npz')
z=g['z']; decks=g['decks']; pieces=[]
def ground(x,y):
 x=np.clip(x/scale,0,N-1.001);y=np.clip(y/scale,0,N-1.001)
 i=np.floor(x).astype(int);j=np.floor(y).astype(int)
 return (z[j,i]*(1-x+i)+z[j,i+1]*(x-i))*(1-y+j)+(z[j+1,i]*(1-x+i)+z[j+1,i+1]*(x-i))*(y-j)
def mesh(name,mat,P,T,uv):
 p=np.array(P);o=(p.max(0)+p.min(0))/2
 pieces.append(dict(name=name,mat=mat,origin=((o-[4000,4000,0])*100).round(3).tolist(),verts=((p-o)*100).round(3).tolist(),tris=T,uv=np.round(uv,5).tolist()))
def strip(name,mat,line,w,tile,road=False,bridge=False):
 a=line.copy();n=len(a);d=np.gradient(a[:,:2],axis=0);d/=np.linalg.norm(d,axis=1)[:,None]
 v=np.r_[0,np.cumsum(np.linalg.norm(np.diff(a,axis=0),axis=1))]
 p=[];uv=[];t=[]
 widths=[-w-.55,-w,0,w,w+.55] if road else [-w,0,w]
 for i,((x,y,h),(dx,dy)) in enumerate(zip(a,d)):
  for j,L in enumerate(widths):
   xx=x-dy*L;yy=y+dx*L
   zz=h
   if road:zz=ground(xx,yy)+(.12 if abs(L)<=w else -.17)
   if bridge:zz=h+.12
   k=len(p);p.append([xx,yy,zz]);uv.append([L/tile,v[i]/tile])
   if i*j:
    l=k-len(widths);t.extend([(l-1,l,k),(l-1,k,k-1)])
 mesh(name,mat,p,t,uv)
def chunks(name,mat,a,w,tile,road=False):
 for i in range(0,len(a)-1,150):strip(name+'_%03d'%(i//150),mat,a[i:i+151],w,tile,road)
def bridge(n,a):
 strip('Deck'+str(n),'Paving',a,4,3,bridge=True)
 P=[];T=[];U=[]
 def prism(A,B,half,top,bottom):
  x,y,_=A;X,Y,_=B;dx=X-x;dy=Y-y;length=math.hypot(dx,dy)
  nx=-dy/length;ny=dx/length
  poly=[(x-nx*half,y-ny*half),(X-nx*half,Y-ny*half),(X+nx*half,Y+ny*half),(x+nx*half,y+ny*half)]
  def quad(q,w,h):
   k=len(P);P.extend(q);T.extend([(k,k+2,k+1),(k,k+3,k+2)]);U.extend([(0,0),(w/3,0),(w/3,h/3),(0,h/3)])
  quad([(x,y,top) for x,y in poly],length,half*2)
  quad([(x,y,bottom) for x,y in poly[::-1]],length,half*2)
  for i in range(4):
   x,y=poly[i];X,Y=poly[(i+1)%4]
   quad([(x,y,bottom),(X,Y,bottom),(X,Y,top),(x,y,top)],length if i%2==0 else half*2,top-bottom)
 h=a[0,2]
 d=np.gradient(a[:,:2],axis=0);d/=np.linalg.norm(d,axis=1)[:,None]
 def pt(i,m,l=0):
  x,y,h=a[i];dx,dy=d[i];return x-dy*m+l*dx,y+dx*m+l*dy,h
 for i in range(len(a)-1):
  prism(pt(i,0,-.06),pt(i+1,0,.06),4.13,h+.09,h-1)
  for m in [-3.95,3.95]:prism(pt(i,m,-.05),pt(i+1,m,.05),.19,h+1.08,h+.04)
  if i%10==6:
   prism(pt(i,-3.7),pt(i,3.7),1.28,h-.8,h-30)
   prism(pt(i,-4),pt(i,4),2.1,h-.8,h-2.4)
  if i%5==0:
   for m in [-3.95,3.95]:prism(pt(i,m,-.33),pt(i,m,.33),.33,h+1.36,h)
 mesh('Viaduct'+str(n),'Cliff',P,T,U)
for n in (0,3,4):
 a=g['road'+str(n)]
 if n==0:a=a[:700]
 if n==3:a=a[720:]
 if n<3:
  _,b,e=map(int,decks[n]);bridge(n,a[b:e+1]);parts=[a[:b+1],a[e:]]
 else:parts=[a]
 for i,part in enumerate(parts):chunks('Pass%d_%d'%(n,i),'Track' if n!=4 else 'Paving',part,3.85 if n!=4 else 2.6,5,True)
for n in range(3):
 a=g['flow'+str(n)].copy();w=31 if n<2 else 15
 # Submerge the tails under the receiving water.
 if n==2:a[-16:,2]-=np.linspace(0,.42,16)
 if n==0:a[a[:,0]>6490,2]-=.14
 a[a[:,2]==60,2]-=.1
 split=np.where(np.diff(a[:,2])<-1.1)[0]
 if len(split):
  l,r=split[0],split[-1]+1
  chunks('Water%dA'%n,'River',a[:l+1],w,10)
  strip('Falls%d'%n,'Fall',a[l:r+1],w,5)
  foam=a[r:r+6].copy();foam[:,2]+=.065
  strip('Foam%d'%n,'Foam',foam,w*.74,5)
  chunks('Water%dB'%n,'River',a[r:],w,10)
 else:chunks('Water%d'%n,'River',a,w,10)
# Align tiled water planes in global texture space.
def sheet(name,x,y,w,h,z):
 p=[[x,y,z],[x+w,y,z],[x+w,y+h,z],[x,y+h,z]]
 mesh(name,'Lake',p,[(0,2,1),(0,3,2)],[[i/14,j/14] for i,j,k in p])
for i in range(3):
 for j in range(3):sheet('Lake%d%d'%(i,j),3310+i*402,3480+j*360,402,360,60)
for i in range(-1,9):
 for j in range(-1,9):
  if 0<=i<8 and 0<=j<8 and z[j*252:(j+1)*252+1,i*252:(i+1)*252+1].min()>0:continue
  sheet('Sea%d%d'%(i+1,j+1),i*1000,j*1000,1000,1000,0)
(stage/'mesh.json').write_text(json.dumps(pieces,separators=(',',':')))
print(len(pieces),'meshes',sum(len(p['tris']) for p in pieces),'triangles')
