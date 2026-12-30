from pathlib import Path
import json,unreal as u
base=Path(__file__).resolve().parents[2]/'BuildLogs/NoruneTerrain'
art=base.parents[1]/'Assets/Norune Village/Materials'
root='/Game/World/Norune'
level='/Game/World/Overworld/L_Mainland'
E=u.EditorAssetLibrary;A=u.AssetToolsHelpers.get_asset_tools();L=u.MaterialEditingLibrary
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
wp=u.WorldPartitionBlueprintLibrary
assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(level)
desc=wp.get_actor_descs()
existing={str(q.label) for q in desc}
def tex(n,k):
 path=root+'/Textures/'+n+'_'+k
 if E.does_asset_exist(path):return E.load_asset(path)
 task=u.AssetImportTask()
 task.set_editor_properties(dict(filename=str(art/(n+'_'+k+'.png')),destination_path=root+'/Textures',automated=True,save=False))
 A.import_asset_tasks([task])
 a=E.load_asset(path);assert a,path
 if k!='BaseColor':
  a.set_editor_property('srgb',False)
  a.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP if k=='NormalDX' else u.TextureCompressionSettings.TC_MASKS)
 else:
  a.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_DEFAULT)
  a.set_editor_property('srgb',True)
 assert E.save_loaded_asset(a)
 return a
def mat(n):
 name='M_NV_'+n;path=root+'/Materials/'+name
 if E.does_asset_exist(path):return E.load_asset(path)
 m=A.create_asset(name,root+'/Materials',u.Material,u.MaterialFactoryNew())
 m.set_editor_property('two_sided',True)
 def node(s,x,y,**args):
  v=L.create_material_expression(m,getattr(u,'MaterialExpression'+s),x,y)
  if args:v.set_editor_properties(args)
  return v
 def link(a,b,pin):
  assert L.connect_material_expressions(a,'',b,pin),str((a,b,pin))
 def emit(a,p):
  assert L.connect_material_property(a,'',getattr(u.MaterialProperty,'MP_'+p))
 def sample(t,k,uv,y):
  a=tex(t,k)
  s=node('TextureSample',-650,y,texture=a,sampler_type=getattr(u.MaterialSamplerType,{'BaseColor':'SAMPLERTYPE_COLOR','NormalDX':'SAMPLERTYPE_NORMAL','Roughness':'SAMPLERTYPE_MASKS'}[k]))
  if uv:link(uv,s,'UVs')
  return s
 if n=='Land':
  world=node('WorldPosition',-1700,0)
  def mask(src,xy,y):
   v=node('ComponentMask',-1510,y,r=xy,g=xy,b=not xy,a=False);link(src,v,'');return v
  def op(src,what,x,y,**args):
   v=node(what,x,y,**args);link(src,v,'A');return v
  uv=op(mask(world,True,0),'Multiply',-1270,0,const_b=.00125)
  h=mask(world,False,240)
  shore=node('Saturate',-810,240)
  link(op(op(h,'Add',-1280,240,const_b=-230.),'Multiply',-1050,240,const_b=.002),shore,'')
  nz=mask(node('PixelNormalWS',-1720,470),False,470)
  slope=node('Saturate',-810,470)
  link(op(op(nz,'Add',-1280,470,const_b=-.69),'Multiply',-1050,470,const_b=3.9),slope,'')
  def lerp(a,b,w,x,y):
   v=node('LinearInterpolate',x,y);link(a,v,'A');link(b,v,'B');link(w,v,'Alpha');return v
  color=lerp(sample('Cliff','BaseColor',uv,0),lerp(sample('Shore','BaseColor',uv,310),sample('Meadow','BaseColor',uv,620),shore,-350,200),slope,-150,0)
  emit(color,'BASE_COLOR');emit(node('Constant',-170,400,r=.83),'ROUGHNESS')
 else:
  uv=None
  if n in ('River','Fall','Foam','Lake'):
   uv=node('Panner',-970,0,speed_x=.016 if n=='Lake' else 0.,speed_y={'River':-.19,'Lake':-.009,'Fall':-.95,'Foam':-.35}[n])
  for i,(k,prop) in enumerate([('BaseColor','BASE_COLOR'),('NormalDX','NORMAL'),('Roughness','ROUGHNESS')]):
   s=sample(n,k,uv,i*340)
   if k=='Roughness':assert L.connect_material_property(s,'R',u.MaterialProperty.MP_ROUGHNESS)
   else:emit(s,prop)
 L.recompile_material(m);assert E.save_loaded_asset(m)
 u.log('NV material '+n);return m
data=json.loads((base/'mesh.json').read_text())
mats={n:mat(n) for n in ['Land','River','Lake','Fall','Foam','Cliff','Paving','Track']}
land=[q.guid for q in desc if q.native_class.get_name() in ('Landscape','LandscapeStreamingProxy')]
wp.load_actors(land)
count=0
for a in actors.get_all_level_actors():
 if isinstance(a,u.LandscapeProxy):
  a.modify();a.set_editor_property('landscape_material',mats['Land']);count+=1
assert count==257,count
u.log('NV terrain '+str(count))
for i,row in enumerate(data):
 name='NV_'+row['name'];path=root+'/Meshes/'+name
 if name in existing:continue
 wet=row['mat'] in ('River','Lake','Foam','Fall')
 if E.does_asset_exist(path):sm=E.load_asset(path)
 else:
  d=u.DynamicMesh();b=u.GeometryScriptSimpleMeshBuffers()
  b.vertices=[tuple(v) for v in row['verts']];b.triangles=[tuple(t) for t in row['tris']];b.uv0=[tuple(v) for v in row['uv']]
  d.append_buffers_to_mesh(b)
  o=u.GeometryScriptCreateNewStaticMeshAssetOptions();o.enable_collision=not wet;o.enable_recompute_normals=True;o.enable_recompute_tangents=True
  if not wet:o.collision_mode=u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE
  sm,ok=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(d,path,o)
  assert sm,(name,ok)
  sm.set_material(0,mats[row['mat']]);assert E.save_loaded_asset(sm,False)
 actor=actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(*row['origin']))
 assert actor,name
 actor.set_actor_label(name);actor.set_folder_path('Mainland/'+('Water' if wet else 'Routes'))
 comp=actor.static_mesh_component
 comp.set_static_mesh(sm)
 comp.set_material(0,mats[row['mat']])
 if wet:
  comp.set_collision_profile_name("NoCollision");actor.set_actor_enable_collision(False);comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION);comp.set_cast_shadow(False)
 else:comp.set_collision_profile_name('BlockAll')
 actor.modify()
 if i%20==0:u.log('NV '+name+' '+str(i))
assert u.EditorLoadingAndSavingUtils.save_dirty_packages(True,True)
u.log('NV GEOGRAPHY SAVED '+str(len(data)))
