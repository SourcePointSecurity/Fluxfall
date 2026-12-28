"""Build an individually editable three-bank workshop scene and study lighting."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy
from mathutils import Vector,Matrix
from Airworks import *
qa=ART.parent/'QA'
master=ART/'Airworks.blend'
profiles=('Smelter / annealing','Dynamo / lift power','Brine / refrigeration')
rates=(49.,-35.,24.)
def ink3(code):
    return tuple(((k/255.+.055)/1.055)**2.4 if k>=11 else k/(255*12.92) for k in paint(code))+(1.,)
def material(code,k):
    hot=code.startswith('ff')
    label=profiles[k]+' '+code
    if label in bpy.data.materials:return bpy.data.materials[label]
    mat=bpy.data.materials.new(label)
    real=swatch(code,k)
    mat.diffuse_color=ink3(real)
    mat.use_nodes=True
    nodes=mat.node_tree.nodes
    links=mat.node_tree.links
    core=nodes['Principled BSDF']
    core.inputs['Base Color'].default_value=ink3(real)
    metal=code in [tin,steel,nickel,brass,foil,iron]
    core.inputs['Metallic'].default_value=.74 if metal else .17
    core.inputs['Coat Weight'].default_value=.16
    core.inputs['Coat Roughness'].default_value=.3
    core.inputs['Roughness'].default_value=.4
    if hot:
        core.inputs['Emission Color'].default_value=ink3(real)
        core.inputs['Emission Strength'].default_value=2.
    else:
        co=nodes.new('ShaderNodeTexCoord');co.location=(-840,220)
        noise=nodes.new('ShaderNodeTexNoise');noise.location=(-604,210)
        noise.inputs['Scale'].default_value=.65
        noise.inputs['Detail'].default_value=2.5
        noise.inputs['Roughness'].default_value=.54
        shift=nodes.new('ShaderNodeMapRange');shift.location=(-260,180)
        shift.inputs['To Min'].default_value=.25 if metal else .35
        shift.inputs['To Max'].default_value=.57 if metal else .69
        links.new(co.outputs['Object'],noise.inputs['Vector'])
        links.new(noise.outputs['Fac'],shift.inputs['Value'])
        links.new(shift.outputs[0],core.inputs['Roughness'])
    return mat
def link(c,o,p=None):
    c.objects.link(o)
    if p:o.parent=p
    return o
def group(c,label,p=None):
    o=link(c,bpy.data.objects.new(label,None),p)
    o.empty_display_size=12.
    return o
def forge(s,i):
    name=families[i]
    c=bpy.data.collections.new(profiles[i])
    s.collection.children.link(c)
    root=group(c,profiles[i]);root.location=(0,0,(1-i)*196.)
    for n,tail in enumerate(['','_trunk','_rotor']):
        obj=group(c,name+tail,root)
        if n==2:
            obj.location=(5.37,-66.,0.)
            for frame in range(1,362,6):
                obj.rotation_euler.x=radians((frame-1)*rates[i]/30.)
                obj.keyframe_insert('rotation_euler',frame=frame)
            for layer in obj.animation_data.action.layers:
                for strip in layer.strips:
                    for channels in strip.channelbags:
                        for curve in channels.fcurves:
                            for pt in curve.keyframe_points:pt.interpolation='LINEAR'
        for j,(label,m,v,f)in enumerate(models[name+tail]):
            mesh=bpy.data.meshes.new(label)
            mesh.from_pydata(v,[],f)
            mesh.update()
            part=link(c,bpy.data.objects.new(label,mesh),obj)
            mesh.materials.append(material(m,i))
            if label not in ('Safety screen','Twisted blade'):
                bevel=part.modifiers.new('Cast edge','BEVEL')
                bevel.width=min(.38,.095*min((max(q)-min(q))for q in zip(*v)))
                bevel.segments=2
                bevel.harden_normals=True
def aim(o,v):
    o.rotation_euler=(Vector(v)-o.location).to_track_quat('-Z','Y').to_euler()
def card(s,name,p,power,size,color):
    b=bpy.data.lights.new(name,'AREA')
    b.shape='DISK';b.size=size;b.color=color;b.energy=power
    o=link(s.collection,bpy.data.objects.new(name,b));o.location=p
    aim(o,(10,82,5))
def assembly():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene
    bpy.context.preferences.filepaths.save_version=0
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.frame_start=1;s.frame_end=360;s.render.fps=30
    for i in range(3):forge(s,i)
    s.world=bpy.data.worlds.new('Night watch')
    s.world.use_nodes=True
    s.world.node_tree.nodes['Background'].inputs[0].default_value=(.071,.108,.171,1)
    s.world.node_tree.nodes['Background'].inputs[1].default_value=.54
    for args in [
        ('Soft key',(405,-235,562),7000000,565,(1,.79,.63)),
        ('Cold rim',(152,658,108),5000000,315,(.46,.81,1)),
        ('Bounce',(717,279,-289),3630000,614,(.78,.89,1)),
        ('Toe',(138,-269,-355),1070000,345,(1,.48,.26)),
        ('Edge',(69,-408,146),1700000,219,(.62,.8,1))]:card(s,*args)
    bpy.ops.mesh.primitive_cube_add(size=1,location=(-9,95,0))
    wall=bpy.context.object;wall.name='Studio wall'
    wall.scale=(17.95,2600,1900)
    wall.data.materials.append(material('162736',1))
    c=bpy.data.cameras.new('Bank')
    s.camera=link(s.collection,bpy.data.objects.new(c.name,c))
    s.camera.location=(1240,-27,153)
    aim(s.camera,(0,128,0))
    c.type='ORTHO';c.ortho_scale=771;c.clip_start=.55;c.clip_end=8000
    s.render.engine='CYCLES';s.cycles.device='CPU'
    s.render.threads_mode='FIXED';s.render.threads=1
    s.cycles.samples=16;s.cycles.use_denoising=True;s.cycles.max_bounces=4
    s.render.resolution_x=1792;s.render.resolution_y=1440;s.render.resolution_percentage=100
    s.render.film_transparent=False;s.view_settings.view_transform='AgX'
    s.view_settings.look='AgX - Medium High Contrast'
    s.render.image_settings.file_format='PNG'
    s.frame_set(41)
    return s
def check(s):
    err=0;parts=0
    for i,name in enumerate(families):
        for tail in ['','_trunk','_rotor']:
            o=bpy.data.objects[name+tail]
            assert len(o.children)==len(models[name+tail])
            parts+=len(o.children)
            if tail=='_rotor':
                for frame in range(1,361):
                    s.frame_set(frame)
                    err=max(err,abs(o.rotation_euler.x-radians((frame-1)*rates[i]/30.)))
    assert err<.00002
    print('PASS checked',parts,'editable solids; 1080 rotor samples. Largest angular error',math.degrees(err),'deg')
if __name__=='__main__':
    build();qa.mkdir(exist_ok=True)
    if '--check'in sys.argv:check(bpy.context.scene)
    else:
        s=assembly()
        if '--save'in sys.argv:bpy.ops.wm.save_as_mainfile(filepath=str(master),compress=True)
        if '--draft'in sys.argv or '--render'in sys.argv:
            draft='--draft'in sys.argv
            s.render.resolution_percentage=55 if draft else 100
            s.cycles.samples=5 if draft else 19
            s.render.filepath=str(qa/('BanksDraft.png'if draft else 'Airworks.png'))
            bpy.ops.render.render(write_still=True)
