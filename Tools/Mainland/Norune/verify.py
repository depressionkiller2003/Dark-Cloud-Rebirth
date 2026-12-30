from pathlib import Path
import bpy,os,json,struct
out=Path(__file__).resolve().parents[3]/'Assets/Norune Village'
rows=json.loads((out/'Reference/Assets.json').read_text())
assert len(rows)==35
for f in (out/'Norune Village.blend',out/'Review/Crossing.blend'):
 bpy.ops.wm.open_mainfile(filepath=str(f))
 bad=[im.filepath for im in bpy.data.images if im.source=='FILE' and not Path(bpy.path.abspath(im.filepath)).exists()]
 assert not bad,bad
 print('REOPEN PASS',f.name,len(bpy.context.scene.objects))
 if f.parent==out:
  for row in rows:assert row['asset'] in bpy.data.objects
  for mat in ('NV_River','NV_Fall','NV_Lake','NV_Foam'):
   n=bpy.data.materials[mat].node_tree
   assert n.animation_data and len(n.animation_data.drivers)==1
   assert n.animation_data.drivers[0].driver.is_valid
  def edge(n,coord,side):
   o=bpy.data.objects['SM_NV_'+n]
   return set((round(v.co[1-coord],4),round(v.co.z,4)) for v in o.data.vertices if abs(v.co[coord]-side*6)<1e-5)
  for n in ['Channel','Road','Paved']:
   target=edge(n+'_Straight',1,1)
   for obj,dirs in [('Straight','NS'),('Bend','NE'),('Cross','NSEW'),('Tee','NSE' if n=='Channel' else 'NEW'),('End','S' if n=='Channel' else 'N')]:
    for dr in dirs:
     a=edge(n+'_'+obj,int(dr in 'NS'),1 if dr in 'NE' else -1)
     if a!=target:print('SOCKET DIFFERENCE',n,obj,dr,len(a),len(target),list(a^target)[:5])
bpy.ops.wm.read_factory_settings(use_empty=True)
for row in rows:
 f=out/row['folder']/(row['asset']+'.fbx')
 assert f.exists()
 bpy.ops.import_scene.fbx(filepath=str(f),use_image_search=False)
 objs=[o for o in bpy.context.selected_objects if o.type=='MESH']
 assert len(objs)==1,(f,objs)
 o=objs[0];m=o.data;m.calc_loop_triangles()
 assert len(m.loop_triangles)==row['triangles'],(f,len(m.loop_triangles))
 assert m.uv_layers and len(m.materials)==len(row['materials']),f
 assert max(abs(a-b) for a,b in zip(o.dimensions,row['metres']))<.005,(f,o.dimensions)
 bpy.data.objects.remove(o,do_unlink=True)
files=list((out/'Materials').glob('*.png'))
assert len(files)==59
for f in files:
 with f.open('rb') as h:assert struct.unpack('>II',h.read(24)[16:24])==(2048,2048)
print('FBX ROUND TRIP PASS',len(rows),'meshes; maps',len(files))
