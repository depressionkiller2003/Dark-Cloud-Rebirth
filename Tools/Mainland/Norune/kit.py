"""Norune modular environment library. Blender 5.2, metre units. Build from the project root."""
from pathlib import Path
import bpy,bmesh,random,math,json,csv,sys
from mathutils import Vector,Matrix,noise
from math import sin,cos,pi,exp,sqrt,hypot,atan2,tau
root=Path(__file__).resolve().parents[3]
out=root/'Assets/Norune Village'
folders=['Terrain and Mountains','Water and Riverbanks','Roads and Pathways','Bridges and Passes']
bpy.ops.wm.read_factory_settings(use_empty=True)
S=bpy.context.scene
S.name='Norune | asset library'
S.unit_settings.system='METRIC'
bpy.context.preferences.filepaths.save_version=0
random.seed(3715);rand=random.uniform
def sat(x):return max(0,min(1,x))
def smooth(x):
 x=sat(x);return x*x*(3-2*x)
def fb(x,y,z=0,n=4):
 return noise.fractal(Vector((x,y,z)),.94,2.1,n,noise_basis='PERLIN_NEW')
def mat(name,c,rough=.7,metal=0):
 m=bpy.data.materials.new('NV_'+name);m.use_nodes=True
 b=m.node_tree.nodes.get('Principled BSDF');b.inputs['Base Color'].default_value=(*c,1);b.inputs['Roughness'].default_value=rough;b.inputs['Metallic'].default_value=metal;m.diffuse_color=(*c,1)
 return m
mats={};scale={}
def surface(name,size,flow=0):
 m=mat(name,(.38,.31,.18));mats[name]=m;scale[name]=size
 tr=m.node_tree;nodes=tr.nodes;b=nodes.get('Principled BSDF')
 def new(n,x,y):
  a=nodes.new('ShaderNode'+n);a.location=x,y;return a
 def link(a,s,c,t):tr.links.new(a.outputs[s],c.inputs[t])
 tc=new('TexCoord',-1250,100);mapping=new('Mapping',-1020,100);link(tc,'UV',mapping,'Vector')
 if flow:
  a=mapping.inputs['Location'].driver_add('default_value',1);a.driver.expression=str(flow)+'*frame/24.0'
 def texture(suffix,y,linear=True):
  t=new('TexImage',-730,y);t.image=bpy.data.images.load(str(out/'Materials'/(name+'_'+suffix+'.png')),check_existing=True)
  if linear:t.image.colorspace_settings.name='Non-Color'
  link(mapping,'Vector',t,'Vector');return t
 bc=texture('BaseColor',440,False);rough=texture('Roughness',90);nr=texture('NormalGL',-240)
 link(bc,'Color',b,'Base Color');link(rough,'Color',b,'Roughness')
 norm=new('NormalMap',-310,-270);link(nr,'Color',norm,'Color');link(norm,'Normal',b,'Normal')
 if flow:
  b.inputs['IOR'].default_value=1.333
  norm.inputs['Strength'].default_value=3.25 if name in ('Lake','River') else 1.4
  b.inputs['Transmission Weight'].default_value={'Lake':.23,'River':.37,'Foam':0,'Fall':.12}[name]
  if name in ('Foam','Fall'):
   b.inputs['Emission Color'].default_value=(.38,.73,.76,1)
   b.inputs['Emission Strength'].default_value=.52 if name=='Fall' else .88
   mask=texture('FoamMask',-555);link(mask,'Color',b,'Alpha');m.surface_render_method='DITHERED'
  m['UV_velocity_v_per_second']=flow
for args in [('Cliff',5.8),('Shingle',2.1),('Meadow',2.4),('Paving',3.2),('Track',2.7),('Shore',2.3),('Timber',1.9),('River',4.0,.24),('Foam',2.2,.48),('Fall',3.8,.86),('Lake',6,.034)]:surface(*args)
for name,c,r,metal in [('Iron',(.063,.054,.045),.38,.74),('Brass',(.36,.17,.044),.34,.72),('Mortar',(.095,.083,.059),.89,0)]:
 mats[name]=mat(name,c,r,metal);scale[name]=1
collections=[]
for label in folders:
 co=bpy.data.collections.new(label);S.collection.children.link(co);collections.append(co)
lib={};manifest=[]
class Geo:
 def __init__(self):
  self.v=[];self.f=[];self.tags=[];self.uvs=[];self.shade=[]
 def face(self,idx,m,uv=None,soft=True):
  if uv is None:
   a,b,c=[Vector(self.v[t]) for t in idx[:3]];n=(b-a).cross(c-a)
   if len(idx)==4:n+=(c-a).cross(Vector(self.v[idx[3]])-a)
   k=max(range(3),key=lambda i:abs(n[i]));i,j=[t for t in range(3) if t!=k]
   uv=[(self.v[t][i]/scale[m],self.v[t][j]/scale[m]) for t in idx]
  self.f.append(idx);self.tags.append(m);self.uvs.extend(uv);self.shade.append(soft)
 def grid(self,n,m,fun,tag,uv=None,soft=True):
  k=len(self.v)
  for j in range(m+1):
   for i in range(n+1):self.v.append(fun(i/n,j/m))
  for j in range(m):
   for i in range(n):
    a=k+j*(n+1)+i;idx=(a,a+1,a+n+2,a+n+1)
    t=tag((i+.5)/n,(j+.5)/m) if callable(tag) else tag
    if not t:continue
    uvs=None if uv is None else [uv(ix/n,jy/m) for ix,jy in ((i,j),(i+1,j),(i+1,j+1),(i,j+1))]
    self.face(idx,t,uvs,soft)
 def block(self,center,dims,m='Timber',rot=None,cut=.015):
  # Eight corner chamfers, in longitudinal grain coordinates.
  x,y,z=[v*.5 for v in dims];b=min(cut,x*.38,y*.38,z*.38)
  R=rot or Matrix.Identity(3);C=Vector(center);start=len(self.v);off=(rand(0,10),rand(0,10))
  pts=[(-y+b,-z),(y-b,-z),(y,-z+b),(y,z-b),(y-b,z),(-y+b,z),(-y,z-b),(-y,-z+b)]
  for xx,k in [(-x,b),(-x+b,0),(x-b,0),(x,b)]:
   for yy,zz in pts:self.v.append(tuple(C+R@Vector((xx,yy*(1-k/y),zz*(1-k/z)))))
  def face(ids,axis):
   uv=[]
   for i in ids:
    v=R.transposed()@(Vector(self.v[i])-C)
    uv.append((v[axis[0]]/scale[m]+off[0],v[axis[1]]/scale[m]+off[1]))
   self.face(ids,m,uv,False)
  for ring in range(3):
   for j in range(8):
    a=start+ring*8+j;d=start+ring*8+(j+1)%8
    face((a,d,d+8,a+8),(0,1 if j in (0,1,4,5) else 2))
  face(tuple(start+j for j in reversed(range(8))),(1,2));face(tuple(start+24+j for j in range(8)),(1,2))
 def beam(self,p,q,w,h,m='Timber',cut=.015):
  v=Vector(q)-Vector(p);self.block((Vector(p)+Vector(q))*.5,(v.length,w,h),m,v.to_track_quat('X','Z').to_matrix(),cut)
 def stone(self,center,rad,m='Cliff',n=9,rows=5,rug=.22):
  s=rand(-100,100);r=rand(0,6);p=len(self.v)
  for j in range(rows+1):
   lat=pi*(j/rows-.5);co=max(.08,cos(lat))**.67
   for i in range(n):
    a=i*tau/n;f=1+rug*fb(cos(a)*1.1,sin(a)*1.1,s+j*.35,2)
    ab=lambda a:math.copysign(abs(a)**.76,a)
    x,y=ab(cos(a))*co*f,ab(sin(a))*co*f
    self.v.append((center[0]+rad[0]*(x*cos(r)-y*sin(r)),center[1]+rad[1]*(x*sin(r)+y*cos(r)),center[2]+rad[2]*(ab(sin(lat))*f+x*.13)))
  for j in range(rows):
   for i in range(n):
    a=p+j*n+i;b=p+j*n+(i+1)%n;self.face((a,b,b+n,a+n),m)
  self.face(tuple(p+i for i in reversed(range(n))),m)
  self.face(tuple(p+rows*n+i for i in range(n)),m)
 def finish(self,label,folder,ref,info):
  name='SM_NV_'+label;mesh=bpy.data.meshes.new(name);mesh.from_pydata(self.v,[],self.f);mesh.update()
  kinds=list(dict.fromkeys(self.tags))
  for t in kinds:mesh.materials.append(mats[t])
  mesh.polygons.foreach_set('material_index',[kinds.index(t) for t in self.tags])
  mesh.polygons.foreach_set('use_smooth',self.shade)
  u=mesh.uv_layers.new(name='UV0');u.data.foreach_set('uv',[v for pt in self.uvs for v in pt])
  bm=bmesh.new();bm.from_mesh(mesh);bmesh.ops.delete(bm,geom=[v for v in bm.verts if not v.link_faces],context='VERTS');bm.to_mesh(mesh);bm.free()
  mesh.update();mesh.calc_loop_triangles()
  assert not mesh.validate(verbose=False),label
  o=bpy.data.objects.new(name,mesh);collections[folder].objects.link(o);lib[label]=o
  o['reference']=ref;o['use']=info;o.asset_mark();o.asset_data.description=info
  bpy.context.view_layer.objects.active=o;o.select_set(True);bpy.context.view_layer.update()
  manifest.append(dict(asset=name,folder=folders[folder],reference=ref,use=info,materials=kinds,triangles=len(mesh.loop_triangles),metres=[round(v,3) for v in o.dimensions]))
  if '--skip-fbx' not in sys.argv:
   bpy.ops.export_scene.fbx(filepath=str(out/folders[folder]/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',bake_anim=False,mesh_smooth_type='FACE',path_mode='RELATIVE')
  o.select_set(False);return o
def dist(x,y,arms):
 if arms=='O':return hypot(x,y)
 if arms=='NE':return abs(hypot(6-x,6-y)-6)
 return min([hypot(x,min(y,0)) if k=='N' else hypot(x,max(y,0)) if k=='S' else hypot(y,min(x,0)) if k=='E' else hypot(y,max(x,0)) for k in arms])
def coord(u,v):return 12*u-6,12*v-6
def bounds(x,y):return smooth((6-max(abs(x),abs(y)))/1.2)
def road(i,arms,paved=False):
 g=Geo();w=3.2 if arms=='O' else 2.1
 def edge(x,y):return dist(x,y,arms)-w+bounds(x,y)*.20*fb(x*1.1,y*1.1)
 def point(u,v):
  x,y=coord(u,v);d=edge(x,y);a=bounds(x,y)
  return (x,y,.045-.156*smooth((d+.9)/1.2)+a*(.042*fb(x*2,y*2)+.012*fb(x*9,y*9)))
 def tag(u,v):
  x,y=coord(u,v);e=edge(x,y)
  return None if e>.32 else 'Shingle' if e>.02 else 'Paving' if paved else 'Track'
 g.grid(96,96,point,tag,lambda u,v:(u*4,v*4))
 for k in range(145):
  x,y=rand(-5.85,5.85),rand(-5.85,5.85)
  if -.56<edge(x,y)<.23:
   r=rand(.03,.108);g.stone((x,y,point(x/12+.5,y/12+.5)[2]),(r,r*.78,r*.48),'Cliff',6,3)
 g.finish(('Paved_' if paved else 'Road_')+['Bend','Straight','Tee','Cross','Round','End'][i],2,'e01r%02d / e01b%02d'%(i+1,[9,10,11,12,14,13][i]),'12 m pitch. '+arms+' sockets. Raise the crown 45 mm above grade.')
for i,a in enumerate(('NE','NS','NEW','NSEW','O','N')):
 road(i,a);road(i,a,True)
def channel(i,arms):
 g=Geo();w=3.9 if arms=='O' else 2.8
 def edge(x,y):return dist(x,y,arms)-w+.29*bounds(x,y)*fb(x*.7,y*.7,4.7)
 def bed(u,v):
  x,y=coord(u,v);d=edge(x,y);a=bounds(x,y)
  z=-1.7+1.7*smooth((d+1.55)/3.3)+a*(.12*fb(.72*x,.72*y,13)+.032*fb(x*4,y*4))*sat((2.15-d)*1.7)
  return (x,y,z-.15*smooth((d-1.85)/.45))
 def tag(u,v):
  e=edge(*coord(u,v))
  return None if e>2.35 else 'Meadow' if e>1.25 else 'Track' if e>.94 else 'Shingle'
 g.grid(96,96,bed,tag,lambda u,v:(u*5,v*5))
 g.grid(96,96,lambda u,v:(12*u-6,12*v-6,-.82+.026*bounds(*coord(u,v))*fb(10*u,9*v)),lambda u,v:('Lake' if arms=='O' else 'River') if edge(*coord(u,v))<.43 else None,lambda u,v:(3*u,3*v))
 for j in range(420):
  x,y=rand(-5.6,5.6),rand(-5.6,5.6);d=edge(x,y)
  if -.58<d<1.28:
   r=rand(.065,.31) if j%6 else rand(.27,.53)
   g.stone((x,y,bed(x/12+.5,y/12+.5)[2]-.22*r),(r*1.19,r,r*.88),'Cliff',8,4)
 g.finish('Channel_'+['Bend','Straight','Tee','Cross','Pool','End','Crossing'][i],1,'e01c%02d + e01w%02d'%(i+1,i+1),'12 m pitch. '+arms+' sockets. Set water at -0.82 m. Cut landscape beneath bed. '+('Pair with OakBridge at the same origin.' if i==6 else ''))
for i,a in enumerate(('NE','NS','NSE','NSEW','O','S','NS')):channel(i,a)
def Rx(a):return Matrix.Rotation(a,3,'X')
def Ry(a):return Matrix.Rotation(a,3,'Y')
def Rz(a):return Matrix.Rotation(a,3,'Z')
def bridge():
 g=Geo()
 def deck(x):return .045+.54*(1-(x/6)**2)
 for i in range(49):
  x=12*(i-24)/49;g.block((x,0,deck(x)-.084+rand(-.005,.005)),(3.75+rand(-.07,.07),.24,.17),'Timber',Ry(.02445*x)@Rz(pi/2),.012)
  for y in (-1.31,1.31):
   g.block((x,y,deck(x)+.004),(.046,.046,.021),'Iron',Rz(pi/4),.007)
 for side in (-1,1):
  y=side*1.63
  for i in range(9):
   x=1.385*(i-4);z=deck(x)
   g.beam((x,y,z-.58),(x,y,z+1.18),.235,.235)
   for h in (.145,.84,1.12):
    g.block((x,y,z+h),(.258,.258,.07),'Iron')
   g.block((x,y,z+1.214),(.288,.288,.092),'Timber',cut=.03)
   g.block((x,y,z+1.268),(.185,.185,.055),'Brass')
   for h in (.29,.99):g.block((x,y+side*.133,z+h),(.06,.039,.06),'Brass',Ry(pi/4))
   if i:
    a=x-1.385
    for h,w in ((.37,.104),(.967,.146),(-.32,.29)):g.beam((a,y,deck(a)+h),(x,y,z+h),w,w*1.15)
    g.beam((a,y,deck(a)+(.37 if i%2 else .97)),(x,y,z+(.97 if i%2 else .37)),.079,.084)
  for a in (-3.85,3.85):
   g.beam((a,y,-1.7),(a,y,deck(a)-.23),.35,.35)
   for sign in (-1,1):g.beam((a,y,-.95),(a+sign*1.45,y,deck(a+sign*1.45)-.33),.2,.24)
   for h in (-.68,-.54,-.16):g.block((a,y,h),(.38,.38,.072),'Iron')
   if side==1:g.beam((a,-1.89,deck(a)-.51),(a,1.89,deck(a)-.51),.26,.22)
 for y in (-.66,.66):
  for k in range(-6,6):g.beam((k,y,deck(k)-.295),(k+1,y,deck(k+1)-.295),.20,.265)
 g.finish('OakBridge',3,'e01c07 / e01b15','12 m village span. Centre over a north-south channel. Deck runs east-west.')
bridge()
def arch():
 g=Geo()
 for s in (-1,1):
  y=s*2.17
  for i in range(37):
   a=pi*i/37;b=pi*(i+1)/37;t=(a+b)/2
   p=lambda t:(5.2*cos(t),y,-3.25+3.81*sin(t))
   g.beam(p(a),p(b),.62,.63,'Cliff',.035)
   for k in range(2):
    z=-3.25+3.81*sin(t)+.22;dh=(1.34+.4*sin(t)-z)/2
    g.block((5.2*cos(t),y,z+dh*(k+.5)),(max(.09,5.2*(cos(a)-cos(b)))+.019,.52,dh+.015),'Cliff',cut=.033)
  for i in range(28):
   x=(i-13.5)*.5
   z=1.28+.42*cos(x*pi/14)
   g.block((x,y,z+.12),(.495,.64,.26),'Paving',Ry(.091*sin(x*pi/14)),.029)
  for x in [-6.5,-5.5,5.5,6.5]:
   for j in range(7):g.block((x,y,-3.2+.74*j),(.995,.78,.735),'Cliff',cut=.036)
 for i in range(40):
  x=(i-19.5)*.35;g.block((x,0,.36+.43*cos(x*pi/14)),(.35,4.22,.48),'Paving',Ry(.097*sin(x*pi/14)),.014)
 for i in range(29):
  g.beam((5.2*cos(pi*i/29),0,-3.25+3.8*sin(pi*i/29)),(5.2*cos(pi*(i+1)/29),0,-3.25+3.8*sin(pi*(i+1)/29)),4.16,.41,'Cliff')
 g.finish('StoneArch',3,'Open-world addition','14 m span. Set ends into earth at +0.60 m. For elevated passes.')
arch()
def cliff():
 g=Geo()
 def wall(u,v):
  x=u*18-9;z=12*v-2+1.3*fb(x*.27,11,2)
  return x,2.65*v+fb(x*.35,z*.13,1,5)*1.28+fb(x*.094,z*.5,6,5)*.49+.16*sin(z*5+x*.36),z
 g.grid(158,94,wall,'Cliff',lambda u,v:(3*u,2*v))
 for j in range(70):
  x=rand(-9,9);r=rand(.23,1.7)
  g.stone((x,rand(-.77,1.32),rand(-1,.65)),(1.3*r,r,1.48*r),'Cliff',10,6,.38)
 g.finish('Scarp',0,'e01g02 / e01b05–07','18 m mountain face. Face points south. Bury base in slope.')
cliff()
for i,(label,rad) in enumerate([('Crag',(2.7,1.83,2.44)),('Outcrop',(3.7,2.1,1.1)),('Boulder',(.92,.82,.79)),('BankStone',(.44,.34,.17))]):
 g=Geo();g.stone((0,0,rad[2]*.25),rad,'Cliff',32,19,.29 if i<2 else .195);g.finish(label,0,'e01b06–07 / terrain detailing','Rotate and overlap to break up slopes, shoulders and banks.')
def terrain(label,w,l,h,tag,folder,ref,info):
 g=Geo();g.grid(168,128,lambda u,v:((u-.5)*w,(v-.5)*l,h((u-.5)*w,(v-.5)*l)),lambda u,v:tag((u-.5)*w,(v-.5)*l))
 if label=='Coast':
  for i in range(440):
   x=rand(-33,33);y=rand(-3.6,4);r=rand(.026,.17) if i%9 else rand(.19,.58)
   g.stone((x,y,h(x,y)),(r*1.22,r,r*.65),'Cliff',7,4)
  for j in range(4):
   g.grid(246,5,lambda u,v:((u-.5)*68,.87-1.04*j+.6*sin(14*u+j)+.37*sin(31*u)+.78*fb(26*u,j)+v*.78,.078+.062*sin(pi*v)+.026*fb(49*u,v)),lambda u,v:'Foam' if fb(u*62,v*2,j)>-.47+.13*j else None)
 if label=='MountainPass':
  for j in range(900):
   y=rand(-35.6,35.6);x=2.1*sin(y*.16)+random.choice((-1,1))*rand(1.85,4.7);r=rand(.02,.18)
   g.stone((x,y,h(x,y)),(r*1.14,r,r*.68),'Cliff',6,3)
 g.finish(label,folder,ref,info)
def mtn(x,y):
 v=fb(.024*x,.023*y,3,6)
 return max(0,1-(x/148)**2-(y/94)**2)**1.3*(62+v*25+10*fb(x*.07,y*.035,32,5)-15*abs(sin(.079*x+.03*y+v)))-8
terrain('Mountain',288,184,mtn,lambda x,y:'Cliff' if mtn(x,y)>7+fb(x*.12,y*.1)*16 else 'Meadow',0,'e01g02 / skyline','Standalone distant ridge, blend into landscape.')
terrain('Valley',144,100,lambda x,y:2.4*fb(x*.024,y*.03,3)+smooth((abs(x+8*sin(.06*y))-17)/60)*(23+7*fb(.028*x,y*.05)),lambda x,y:'Meadow',0,'e01g02 / e01b01–05','Broad grassy valley study. Centreline north-south.')
terrain('Foothill',75,62,lambda x,y:exp(-((x/24)**2+(y/19)**2))*(12+3*fb(x*.058,y*.055,5)) -2,lambda x,y:'Meadow',0,'e01g02 / e01b01–05','Low hill to soften transitions into open land.')
terrain('Coast',68,46,lambda x,y:y*.148+.21*fb(x*.3,y*.32,5)+.39*sin(.27*x)+smooth((y-4)/13)*(5+2.4*fb(x*.1,y*.1,3)),lambda x,y:'Shore' if y<6+fb(x*.24,y*.16,1)*3 else 'Cliff',0,'Open-world addition','South-facing beach. Set waterline at Z 0.')
terrain('MountainPass',42,72,lambda x,y:y*.056+smooth((abs(x-2.1*sin(y*.16))-2.4)/16)*(14+6*fb(x*.12,y*.125,7,5))+.048*fb(x,y),lambda x,y:'Track' if abs(x-2.1*sin(y*.16))<2.48 else 'Shingle' if abs(x-2.1*sin(y*.16))<3.94 else 'Cliff',3,'Open-world addition','72 m winding pass. Grade rises northward from -2.016 to +2.016 m.')
for t in ('Lake','River'):
 g=Geo();g.grid(72,72,lambda u,v:(24*u-12,24*v-12,.034*sin(8*pi*u)*sin(10*pi*v)+.012*sin(16*pi*u)) ,t,lambda u,v:(u*4,v*4));g.finish(t+'Sheet',1,'e01b20–23 / e01c08','24 m tileable open water. River flows towards -Y in Blender.')
g=Geo()
for i in range(38):
 x=rand(-5.6,5.6);r=rand(.11,.55);g.stone((x,rand(-.35,.35),r*.15),(r*1.4,r,r*.9),'Cliff')
g.finish('ShoreRubble',1,'e01b15','Linear bank dressing for river mouths and beaches.')
g=Geo()
for j in range(7):
 x=-3.45+j*1.16
 g.stone((x,1.6,2.68),(1.65,1.93,3.35),'Cliff',18,12,.19)
for s in (-1,1):
 for i in range(21):
  a=rand(.52,1.8)
  g.stone((s*rand(3.8,6.35),rand(-1.2,2.6),rand(-.52,4.8)),(a*1.11,a,a*1.54),'Cliff',13,8,.34)
 for j in range(3):
  g.stone((s*(4.67+j*.72),.92,2.6-j*.46),(1.71,2.08,5.36-j*.64),'Cliff',18,11,.24)
for j in range(7):
 def fall(u,v):
  t=1-v;x=(j-3)*.88+(u-.5)*(1.07+t*.34)+.14*sin(5*t+j)+.07*fb(u*6,t*2,j)
  return x,-.47-1.68*t-.23*fb(4*u,3*t,j)-.24*sin(3.2*j),6.94-7.18*t*t+.05*fb(5*u,2*t,j)
 g.grid(16,42,fall,'Fall',lambda u,v:(u*.32+j*.4,v*1.92))
g.grid(52,40,lambda u,v:((u-.5)*6.5,5*v-.56,6.94+.042*fb(7*u,5*v)),'River',lambda u,v:(2*u,v*1.6))
for j in range(64):
 x=rand(-5.7,5.7);r=rand(.14,.79)
 if abs(x)>3.45:g.stone((x,rand(-3,-.78),.13),(r*1.2,r,r*.81),'Cliff')
for j in range(39):
 x=rand(-3.4,3.4);y=rand(-3.8,-1.55);r=rand(.38,1.18)
 g.grid(9,10,lambda u,v:(x+(u-.5)*2*r,y+(v-.5)*2*r,.052+.29*max(0,1-4*((u-.5)**2+(v-.5)**2))+.12*fb(5*u,5*v,j)),lambda u,v:'Foam' if hypot(u-.5,v-.5)<.47 else None)
g.finish('Cascade',1,'Open-world addition / e01b22–23','6.94 m drop with separate stone, upper channel, animated veil and foam slots. Add basin water at Z 0.')
colors=['Timber','Shore','Cliff','Paving','Meadow','Track','Shingle']
for i,k in enumerate(colors):
 mats[k].asset_mark()
for o in lib.values():o.hide_render=True
for co in collections:
 for i,o in enumerate(co.objects):o.location=((i%4)*40,(i//4)*42+folders.index(co.name)*210,0)
for name,x,y in [('Mountain',340,380),('Valley',311,115),('Foothill',328,0),('MountainPass',234,590),('Coast',339,221)]:
 lib[name].location=(x,y,0)
for im in bpy.data.images:
 if im.source=='FILE':im.filepath='//Materials/'+Path(im.filepath).name
for ob in lib.values():
 ob.hide_render=False
 for v in ob.data.vertices:
  if not all(math.isfinite(k) for k in v.co):raise ValueError(ob.name)
for screen in bpy.data.screens:
 for area in screen.areas:
  if area.type=='VIEW_3D':
   v=area.spaces.active;v.clip_end=5000;v.region_3d.view_distance=23;v.region_3d.view_location=lib['OakBridge'].location.copy();v.shading.type='SOLID';v.shading.color_type='TEXTURE';v.overlay.show_overlays=False
S.render.fps=24;S.frame_end=240
(out/'Reference'/'Assets.json').write_text(json.dumps(manifest,indent=2))
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Norune Village.blend'),relative_remap=False)
print('NORUNE EXPORT',len(lib),sum(row['triangles'] for row in manifest))
