"""A contact-sheet render of the actual wildlife rigs for art direction.
blender --background Art/Wildsignal.blend --threads 3 --python Art/WildsignalStudio.py
Only writes the proof PNG under Saved. Does not modify the source .blend.
"""
import bpy,math
from mathutils import Vector
from pathlib import Path
root=Path(__file__).resolve().parents[1]
scene=bpy.context.scene
scene.frame_set(17)
scene.render.engine='CYCLES'
scene.cycles.device='CPU'
scene.cycles.samples=12
scene.cycles.max_bounces=3
scene.cycles.diffuse_bounces=1
scene.cycles.glossy_bounces=2
scene.cycles.use_denoising=True
scene.render.resolution_x=1680
scene.render.resolution_y=945
scene.render.resolution_percentage=100
scene.render.film_transparent=False
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.view_settings.exposure=0
scene.render.image_settings.file_format='PNG'
scene.render.filepath=str(root/'Saved/Release13/Insignia/WildsignalStudio.png')
world=scene.world
if not world.node_tree:world.use_nodes=True
world.node_tree.nodes['Background'].inputs[0].default_value=(.035,.059,.126,1.)
world.node_tree.nodes['Background'].inputs[1].default_value=.88

def surface(material,paint,rough,metal,coat=.2,glow=0):
    if not material.node_tree:material.use_nodes=True
    m=material.node_tree
    bsdf=m.nodes.get('Principled BSDF')
    bsdf.inputs['Base Color'].default_value=(*paint,1.)
    bsdf.inputs['Roughness'].default_value=rough
    bsdf.inputs['Metallic'].default_value=metal
    bsdf.inputs['Coat Weight'].default_value=coat
    bsdf.inputs['Coat Roughness'].default_value=.19
    if glow:
        bsdf.inputs['Emission Color'].default_value=(*paint,1.)
        bsdf.inputs['Emission Strength'].default_value=glow
    else:
        coord=m.nodes.new('ShaderNodeTexCoord')
        tex=m.nodes.new('ShaderNodeTexNoise')
        tex.inputs['Scale'].default_value=2.12
        tex.inputs['Detail'].default_value=2.7
        tex.inputs['Roughness'].default_value=.66
        bump=m.nodes.new('ShaderNodeBump')
        bump.inputs['Distance'].default_value=.035
        bump.inputs['Strength'].default_value=.19
        m.links.new(coord.outputs['Object'],tex.inputs['Vector'])
        m.links.new(tex.outputs['Fac'],bump.inputs['Height'])
        m.links.new(bump.outputs['Normal'],bsdf.inputs['Normal'])
    return material

for mat in list(bpy.data.materials):
    if 'rgb' not in mat:continue
    tone=mat.name.split(' · ')[-1].split('.')[0]
    enamel=tone in ('enamel','edge','glass','under')
    shine=2.5 if tone=='lamp' else 5.7 if tone=='star' else 0.
    surface(mat,tuple(mat.diffuse_color[:3]),.25 if enamel else mat.roughness,.49 if enamel else mat.metallic,.29 if enamel else .14,shine)

# The preview editor uses local +X forward, camera looking back down -X.
# Give the two fliers their own banks for silhouette and body clearance.
for coll in bpy.data.collections:
    if not coll.name.endswith('| near'):continue
    actor=next(o for o in coll.objects if o.type=='EMPTY')
    if 'Dart' in coll.name:
        actor.location=(14,-154,57)
        actor.rotation_euler=(.18,-.085,.51)
    elif 'Skitter' in coll.name:
        actor.location=(3,-150,-58)
        actor.rotation_euler=(0,0,.64)
    elif 'Kite' in coll.name:
        actor.location=(-8,104,-10)
        actor.rotation_euler=(-.26,.04,.5)

# Single matte cyc. Use the actual toe plane for the ground shadow.
floorZ=-142.8
mat=surface(bpy.data.materials.new('Slate'),(.016,.030,.065),.63,.18,.03)
bpy.ops.mesh.primitive_plane_add(size=4200,location=(0,0,floorZ))
floor=bpy.context.object
floor.data.materials.append(mat)

def light(name,pos,target,tint,power,width,height):
    data=bpy.data.lights.new(name,'AREA')
    data.shape='RECTANGLE'
    data.size=width;data.size_y=height
    data.energy=power
    data.color=tint
    o=bpy.data.objects.new(name,data)
    scene.collection.objects.link(o)
    o.location=pos
    o.rotation_euler=(Vector(target)-o.location).to_track_quat('-Z','Y').to_euler()
light('Frost window',(165,-338,415),(0,-60,0),(.72,.88,1.),5800000,410,110)
light('Spine rim',(-295,-147,124),(0,-10,-14),(.27,.63,1.),3700000,285,48)
light('Amber strip',(-39,340,167),(0,115,-20),(1.,.51,.21),3250000,273,61)
light('Softbox',(360,145,130),(0,20,-5),(1.,.9,.82),3000000,332,166)
light('Ground bounce',(152,-162,-112),(0,-141,-75),(.94,.53,.28),355000,66,144)
scene.camera.location=(920,0,425)
scene.camera.rotation_euler=(Vector((0,-12,-26))-scene.camera.location).to_track_quat('-Z','Y').to_euler()
scene.camera.data.ortho_scale=584
bpy.context.view_layer.update()
if __name__=='__main__':bpy.ops.render.render(write_still=True)

