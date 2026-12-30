from pathlib import Path
import bpy,sys,math,random
from mathutils import Vector,noise
from math import sin,cos,pi
out=Path(__file__).resolve().parents[3]/'Assets/Norune Village'
bpy.ops.wm.open_mainfile(filepath=str(out/'Norune Village.blend'))
S=bpy.context.scene
S.name='Norune | material review'
bpy.context.preferences.filepaths.save_version=0
p=bpy.context.preferences.addons['cycles'].preferences
p.compute_device_type='OPTIX';p.refresh_devices()
gpu=False
for d in p.devices:
 d.use=d.type=='OPTIX';gpu|=d.use
S.render.engine='CYCLES'
S.cycles.device='GPU' if gpu else 'CPU'
S.cycles.samples=10 if '--draft' in sys.argv else 36
S.cycles.use_denoising=True;S.cycles.max_bounces=5;S.cycles.transparent_max_bounces=8
S.cycles.use_adaptive_sampling=True;S.cycles.adaptive_threshold=.045
S.render.resolution_x=1024 if '--draft' in sys.argv else 1920
S.render.resolution_y=S.render.resolution_x*9//16;S.render.resolution_percentage=100
S.render.image_settings.file_format='PNG';S.render.image_settings.color_mode='RGB'
S.render.film_transparent=False
S.view_settings.view_transform='AgX';S.view_settings.look='AgX - Medium High Contrast';S.view_settings.exposure=-.46
S.world=bpy.data.worlds.new('Sunlit valley');S.world.use_nodes=True;nt=S.world.node_tree
sky=nt.nodes.new('ShaderNodeTexSky');sky.sky_type='MULTIPLE_SCATTERING';sky.sun_disc=False;sky.sun_elevation=.53;sky.sun_rotation=.5
bg=nt.nodes.get('Background');nt.links.new(sky.outputs[0],bg.inputs[0]);bg.inputs[1].default_value=.32
def obj(n,d):
 o=bpy.data.objects.new(n,d);S.collection.objects.link(o);return o
sun=obj('Evening sun',bpy.data.lights.new('Low sun','SUN'));sun.data.energy=5.6;sun.data.color=(1,.78,.55);sun.data.angle=.065
sun.rotation_euler=Vector((.8,.38,-.66)).to_track_quat('-Z','Y').to_euler()
cam=obj('Preview',bpy.data.cameras.new('Preview'));S.camera=cam;cam.data.clip_end=2500
lib={o.name[6:]:o.data for o in list(S.objects) if o.name.startswith('SM_NV_')}
for o in list(S.objects):
 if o.type=='MESH':bpy.data.objects.remove(o,do_unlink=True)
stage=[]
R=random.uniform
def inst(n,x=0,y=0,z=0,scale=1,angle=0):
 a=obj(n,lib[n]);a.location=(x,y,z);a.scale=scale if isinstance(scale,tuple) else (scale,)*3;a.rotation_euler.z=angle;stage.append(a);return a
def reset():
 for o in stage:bpy.data.objects.remove(o,do_unlink=True)
 stage.clear()
def field(x1,x2,y1,y2,fn,n=110,tile=3):
 vs=[];fs=[]
 for i in range(n+1):
  for j in range(n+1):
   x=x1+(x2-x1)*j/n;y=y1+(y2-y1)*i/n
   vs.append((x,y,fn(x,y)))
   if i*j:
    k=len(vs)-1;fs.append((k-n-2,k-n-1,k,k-1))
 m=bpy.data.meshes.new('Preview ground');m.from_pydata(vs,[],fs);m.materials.append(bpy.data.materials['NV_Meadow']);m.update();uv=m.uv_layers.new(name='UV0')
 for p in m.polygons:
  p.use_smooth=True
  for j in p.loop_indices:uv.data[j].uv=tuple(v/tile for v in vs[m.loops[j].vertex_index][:2])
 stage.append(obj('Preview ground',m))
def hills():
 for i in range(9):inst('Mountain',-300+i*76,220+R(-26,76),-10,(R(.82,1.45),R(.78,1.08),R(.8,1.35)),R(-.5,.5))
 for i in range(8):inst('Foothill',-106+i*30,62+R(-6,8),-2,(1,.95,R(.42,.84)),R(-2,2))
def bridge():
 random.seed(13)
 hills()
 for i in (-1,1):
  field(4.67*i if i>0 else -134,134 if i>0 else -4.67,-50,120,lambda x,y:-.052+max(0,min(1,(abs(x)-5)*.48))*(max(0,abs(y)-2.4)**1.23*.057+.055*noise.noise(Vector((x,y,2))))+.008*cos(y*1.3))
  for j in range(-1,7):
   inst('Paved_Straight' if i==1 else 'Road_Straight',i*(12+12*j),0,0,1,pi*.5) if j>=0 else None
  for j in range(18):
   x=i*R(6.3,17);y=R(8.9,30);inst('Crag',x,y,.06*abs(y),R(.64,1.74),R(-3,3))
  for j in range(28):
   y=R(-12,14)
   if abs(y)<2.5:continue
   inst('Boulder',i*R(3.44,5.4),y,R(-.69,-.13),R(.38,1.16),R(-3,3))
 for j in (-2,-1,0,1,2):inst('Channel_Straight' if j else 'Channel_Crossing',0,12*j)
 inst('OakBridge');inst('Cascade',.12,13.5,-.82,(1.12,1,1.24))
 for i in (-1,1):inst('Scarp',i*12,16,-.9,(1,.92,1.11),i*.37)
 inst('Scarp',0,22,1.4,(1,1,1.18))
 for i in (-1,1):
  inst('ShoreRubble',i*3.11,-7,-.72,(.99,1,1),pi/2)
  inst('ShoreRubble',i*5.7,-2.2,-.032,(.43,.34,.38))
  inst('Outcrop',i*7,6,.14,1.28)
 for i in range(6):inst('Mountain',-160,100-48*i,-4,(1.16,.85,.78),1.46)
 for i in (-1,1):
  for k in range(15):
   inst('Crag',-R(9,30),i*R(5,9),.04,R(.75,1.2),R(-2,2))
 inst('Foothill',-47,0,-1,(1,.87,.41))
 for i in range(30):inst('Boulder',-R(7.9,23),-R(3.2,8),-.11,R(.22,1.1))
def shoot(n,eye,aim,lens,save=False):
 cam.location=eye;cam.rotation_euler=(Vector(aim)-Vector(eye)).to_track_quat('-Z','Y').to_euler();cam.data.lens=lens
 S.render.filepath=str(out/'Review'/(n+'.png'))
 if save:
  for screen in bpy.data.screens:
   for area in screen.areas:
    if area.type=='VIEW_3D':area.spaces.active.region_3d.view_perspective='CAMERA'
  bpy.ops.wm.save_as_mainfile(filepath=str(out/'Review'/'Crossing.blend'),relative_remap=True)
 bpy.ops.render.render(write_still=True)
bridge()
shoot('Crossing',(8.7,-14.4,4.5),(0,2.1,1.58),35,True)
if '--first' not in sys.argv:
 shoot('On the bridge',(6.7,-1.35,1.65),(-2.6,1.07,1.09),34)
 shoot('Falls',(1.62,2.7,1.8),(0,11,2.85),22)
if '--first' not in sys.argv and '--local' not in sys.argv:
 reset();hills();inst('MountainPass')
 for i in (-1,1):
  for j in range(100):
   y=R(-17,23);x=i*R(2.9,9.6)+2.1*sin(y*.16);s=R(.21,.75) if abs(x-2.1*sin(y*.16))<4.5 else R(.57,1.84)
   inst('Boulder',x,y,y*.056+max(0,abs(x-2.1*sin(y*.16))-3)*.48-.16,s,R(-pi,pi))
 shoot('Pass',(-1.3,-13.4,1.25),(.6,5,2),27)
 reset();hills();inst('Coast')
 for j in range(-5,4):
  for k in range(-2,1):inst('LakeSheet',24*j,-8+k*24,.021)
 inst('Mountain',-70,23,-3,(.47,.32,.37))
 for i in range(46):
  x=R(-32,32);y=R(4,12);inst('Outcrop',x,y,.148*y,R(.18,1.22),R(-pi,pi))
 shoot('Cove',(14,-4,2.55),(-7,3.1,1),32)
 reset();inst('StoneArch')
 for i in (-1,1):
  for j in range(6):inst('Crag',i*R(7.8,10),-5+j*2,-2,R(1.03,1.41),R(-pi,pi))
 for j in range(3):inst('RiverSheet',0,24*j,-2.57)
 for s in (-1,1):
  for j in range(20):
   inst('Crag',s*R(6.8,10.7),R(5,34),R(-2.8,1.4),R(1.2,2.6),R(-pi,pi))
 hills()
 shoot('Stone span',(7,-16,.48),(0,0,.14),35)
