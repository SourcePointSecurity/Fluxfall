"""Blender 5.3 CPU-only receivers and tintable UI plates."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import KeeperSignals as art
import AuroraStage as studio
import bpy
filename=art.HERE/'KeeperSignals.blend'
dest=art.HERE.parent/'Content/Portraits'
def create():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    initial=bpy.context.scene
    for name in art.NAMES:
        scene=bpy.data.scenes.new(name)
        scene.render.engine='CYCLES'
        scene.cycles.device='CPU'
        scene.cycles.samples=8;scene.cycles.use_denoising=True;scene.cycles.max_bounces=4
        scene.render.threads_mode='FIXED';scene.render.threads=1
        scene.render.film_transparent=True
        scene.render.resolution_x=scene.render.resolution_y=512
        scene.render.resolution_percentage=100
        scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGBA'
        scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=.01
        scene.world=bpy.data.worlds.new('Bay '+name);scene.world.use_nodes=True
        scene.world.node_tree.nodes.get('Background').inputs[0].default_value=(.4,.52,.69,1)
        scene.view_settings.view_transform='AgX';scene.view_settings.look='AgX - Medium High Contrast'
        scene.view_settings.exposure=.68
        root=studio.create(scene,'Engine axes');root.scale.y=-1
        obj=studio.model(scene,scene.collection,'signal_'+name,root)
        scene.camera=studio.camera(scene,'Face '+name,(-124,0,0),(0,0,0),40)
        scene.camera.data.type='ORTHO';scene.camera.data.ortho_scale=70
        studio.light(scene,(-65,-25,62),(0,0,0),98300,56,(1,.89,.7),'Canopy')
        studio.light(scene,(-51,46,11),(0,0,0),71500,21,(.64,.76,1),'Key')
        studio.light(scene,(45,32,26),(0,0,0),112500,33,(.57,.7,1),'Rim')
        studio.light(scene,(-19,-18,-36),(0,0,0),28200,19,(1,.44,.23),'Quay reflected')
        bpy.context.window.scene=scene
    mask=studio.materials[art.g.PALETTE['signal']]
    m=mask.node_tree.nodes.get('Principled BSDF')
    m.inputs['Base Color'].default_value=(.01,.17,.23,1)
    m.inputs['Emission Color'].default_value=(.08,.8,1,1)
    m.inputs['Emission Strength'].default_value=4
    bpy.data.scenes.remove(initial)
    bpy.ops.wm.save_as_mainfile(filepath=str(filename),compress=True)
def run():
    bpy.ops.wm.open_mainfile(filepath=str(filename))
    dest.mkdir(parents=True,exist_ok=True)
    for scene in bpy.data.scenes:
        bpy.context.window.scene=scene
        obj=next(o for o in scene.objects if o.type=='MESH')
        assert obj['part']=='signal_'+scene.name
        mesh=obj.data;mesh.calc_loop_triangles()
        assert len(mesh.loop_triangles)==len(art.g.data(obj['part'],art.OUT))
        assert all(v.co.length<=35 for v in mesh.vertices)
        print('Keeper',scene.name,len(mesh.loop_triangles),'triangles',flush=True)
        if '--render'in sys.argv:
            scene.render.filepath=str(art.HERE/('Keeper'+scene.name.title()+'.png'))
            bpy.ops.render.render(write_still=True,scene=scene.name)
    if '--render'in sys.argv:
        # Negative space remains clear when drawn as a monochrome 24px glyph.
        for m in bpy.data.materials:
            if not m.use_nodes:continue
            n=m.node_tree.nodes
            hold=m.name.startswith(('signal','black'))
            node=n.new('ShaderNodeHoldout' if hold else 'ShaderNodeEmission')
            if not hold:node.inputs[0].default_value=(1,1,1,1)
            m.node_tree.links.new(node.outputs[0],n.get('Material Output').inputs[0])
        for scene in bpy.data.scenes:
            bpy.context.window.scene=scene
            scene.cycles.use_denoising=False
            scene.view_settings.view_transform='Standard';scene.view_settings.look='None';scene.view_settings.exposure=0
            scene.render.filepath=str(dest/('Signal'+scene.name.title()+'.png'))
            bpy.ops.render.render(write_still=True,scene=scene.name)
if __name__=='__main__':
    if '--existing'not in sys.argv:art.build();create()
    run()
