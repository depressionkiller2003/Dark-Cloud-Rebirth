import unreal as u,json
from pathlib import Path
from collections import Counter
base=Path(__file__).resolve().parents[2]/'BuildLogs/NoruneTerrain'
data={'NV_'+r['name']:r for r in json.loads((base/'mesh.json').read_text())}
assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level('/Game/World/Overworld/L_Mainland')
wp=u.WorldPartitionBlueprintLibrary
d=wp.get_actor_descs()
u.log('NV '+str(Counter(q.native_class.get_name() for q in d)))
assert sum(q.is_spatially_loaded and q.native_class.get_name()=='LandscapeStreamingProxy' for q in d)==256
assert all(q.is_spatially_loaded for q in d if str(q.label) in data)
wp.load_actors([q.guid for q in d])
seen=set();count=0
for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
 if isinstance(a,u.LandscapeProxy):
  assert a.get_editor_property('landscape_material').get_name()=='M_NV_Land'
  count+=1
 if not isinstance(a,u.StaticMeshActor):continue
 k=a.get_actor_label();r=data[k];seen.add(k)
 c=a.static_mesh_component;sm=c.static_mesh
 assert sm.get_name()==k and c.get_material(0).get_name()=='M_NV_'+r['mat'],k
 assert (a.get_actor_location()-u.Vector(*r['origin'])).length()<1,k
 assert sm.get_num_triangles(0)==len(r['tris']),k
 if r['mat'] in ('Paving','Track','Cliff'):
  assert c.get_collision_enabled()!=u.CollisionEnabled.NO_COLLISION,k
  assert sm.get_editor_property('body_setup').get_editor_property('collision_trace_flag')==u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE,k
 else:assert c.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION,k
assert count==257 and seen==set(data),(count,len(seen))
u.log('NV PASS '+str(Counter(r['mat'] for r in data.values())))
