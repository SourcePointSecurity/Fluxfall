"""Independent reference portrait from the keyed Blender models. No scene edits saved."""
import sys,bpy
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from SlipstreamStudio import *
def render():
    bpy.ops.wm.open_mainfile(filepath=str(HERE/'Slipstream.blend'))
    s=bpy.context.scene
    s.render.engine='CYCLES';s.render.threads_mode='FIXED';s.render.threads=2
    s.cycles.device='CPU';s.cycles.samples=12;s.cycles.max_bounces=3;s.cycles.seed=314
    s.cycles.use_denoising=True
    s.render.resolution_x=2200;s.render.resolution_y=770
    s.render.resolution_percentage=100
    s.render.image_settings.file_format='PNG';s.render.image_settings.color_mode='RGBA'
    s.render.film_transparent=True
    s.view_settings.view_transform='AgX';s.view_settings.look='AgX - Medium High Contrast'
    s.world=bpy.data.worlds.new('Powder sky')
    s.world.color=(.14,.17,.24)
    s.frame_set(104)
    for m in bpy.data.materials:
        if 'srgb' not in m:continue
        k=m.name.split()[0]
        if not m.node_tree:m.use_nodes=True
        node=m.node_tree.nodes.get('Principled BSDF')
        node.inputs['Base Color'].default_value=m.diffuse_color
        node.inputs['Metallic'].default_value=.68 if k in ('steel','ink') else .21
        node.inputs['Roughness'].default_value=.33 if k!='ink' else .48
        if k=='eye':
            node.inputs['Emission Color'].default_value=m.diffuse_color
            node.inputs['Emission Strength'].default_value=4.8
        else:
            node.inputs['Coat Weight'].default_value=.32
            edge=m.node_tree.nodes.new('ShaderNodeBevel');edge.samples=2
            edge.inputs['Radius'].default_value=.186 if k=='steel' else .28
            m.node_tree.links.new(edge.outputs['Normal'],node.inputs['Normal'])
    def aim(o,p,t):
        o.location=p
        o.rotation_euler=(Vector(t)-Vector(p)).to_track_quat('-Z','Y').to_euler()
    for j,t in enumerate(NAMES):
        obj=bpy.data.objects[rig_name(t,0,4)].parent
        obj.location=(0,(j-1.5)*221,[105,93,108,112][j])
        obj.rotation_euler.z=radians([26,-21,18,-27][j])
    s.camera.data.ortho_scale=863
    aim(s.camera,(1610,0,204),(0,0,123))
    for k,p,color,size,energy in [
        ('Softbox',(318,-190,488),(1,.8,.66),490,4800000),
        ('Fill',(215,466,191),(.68,.8,1),380,2700000),
        ('Edge',(-137,0,368),(.4,.65,1),515,6000000),
        ('Strip',(120,-413,-85),(.39,.62,1),258,980000),
        ('Bounce',(-210,415,94),(1,.47,.21),227,1700000)]:
        l=bpy.data.lights.new(k,'AREA');l.size=size;l.energy=energy;l.color=color
        o=bpy.data.objects.new(k,l);s.collection.objects.link(o)
        aim(o,p,(0,0,146))
    s.render.filepath=str(HERE/'SlipstreamHero.png')
    bpy.ops.render.render(write_still=True)
if __name__=='__main__':render()
