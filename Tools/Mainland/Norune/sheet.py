from pathlib import Path
import bpy,json,math
from mathutils import Vector
out=Path(__file__).resolve().parents[3]/'Assets/Norune Village'
bpy.ops.wm.open_mainfile(filepath=str(out/'Norune Village.blend'))
S=bpy.context.scene
S.world=bpy.data.worlds.new('Studio');S.world.use_nodes=True;bg=S.world.node_tree.nodes.get('Background');bg.inputs[0].default_value=(.66,.79,.96,1);bg.inputs[1].default_value=.75
light=bpy.data.objects.new('Key',bpy.data.lights.new('Key','SUN'));S.collection.objects.link(light);light.data.energy=4.2;light.data.color=(1,.86,.68);light.data.angle=.18;light.rotation_euler=Vector((.55,.31,-1)).to_track_quat('-Z','Y').to_euler()
cam=bpy.data.objects.new('Lens',bpy.data.cameras.new('Lens'));S.collection.objects.link(cam);S.camera=cam;cam.data.type='ORTHO';cam.data.ortho_scale=52.5;cam.location=(0,0,30)
rows=json.loads((out/'Reference/Assets.json').read_text())
for i,r in enumerate(rows):
 o=bpy.data.objects[r['asset']];o.location=(0,0,0)
 k=r['asset'][6:];degree=20 if k.startswith(('Channel','Paved','Road')) else 52 if k in ['StoneArch','OakBridge','Scarp','Cascade','Mountain','Crag','Outcrop'] else 35
 o.rotation_euler=(math.radians(degree),0,math.radians(-19 if degree>21 else 0))
 bpy.context.view_layer.update()
 vs=[o.matrix_world@v.co for v in o.data.vertices]
 a,b=min(v.x for v in vs),max(v.x for v in vs);d,e=min(v.y for v in vs),max(v.y for v in vs)
 sc=min(8.85/(b-a),6.42/(e-d));o.scale=(sc,sc,sc)
 o.location=((i%5-2)*10-sc*(a+b)*.5,(3-i//5)*7.5-sc*(e+d)*.5,0)
 o.visible_shadow=False
S.render.engine='CYCLES';S.cycles.samples=6;S.cycles.use_denoising=True
S.view_settings.look='AgX - Medium High Contrast';S.render.film_transparent=True
S.render.resolution_x=2400;S.render.resolution_y=2520;S.render.resolution_percentage=100;S.render.image_settings.file_format='PNG';S.render.image_settings.color_mode='RGBA';S.render.filepath=str(out/'Review/Modules.png')
bpy.ops.render.render(write_still=True)
