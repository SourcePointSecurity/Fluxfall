"""Blender 5.3 editable scene, animated gauges, studio camera and portrait lights."""
from pathlib import Path
import bpy,sys,math
from mathutils import Vector
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Starfall import *
import StarfallContact
blend=HERE/'Starfall.blend'
def mat(i,key):
    label=roster[i]+' / '+key.title()
    if label in bpy.data.materials:return bpy.data.materials[label]
    m=bpy.data.materials.new(label)
    raw=list(bytes.fromhex(colors(i)[key]))
    m['rgb']=raw
    c=tuple((v/255)**2.2 for v in raw)+(1,)
    m.diffuse_color=c
    if not m.node_tree:m.use_nodes=True
    tree=m.node_tree
    bs=tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=c
    metal=key in ('bronze','silver','steel','gold','brass','shell')
    glass=key in ('glass','cup','nebula')
    glow=key in ('amber','coal','rose','star','white','aqua')
    soft=key in ('ink','dark')
    m.metallic=.82 if metal else .21 if glass else .05 if soft else .36
    m.roughness=.22 if glass else .36 if metal else .61 if soft else .34
    bs.inputs['Metallic'].default_value=m.metallic
    bs.inputs['Roughness'].default_value=m.roughness
    if not soft:
        bs.inputs['Coat Weight'].default_value=.81 if glass else .22
        bs.inputs['Coat Roughness'].default_value=.16 if glass else .31
    if glow:
        bs.inputs['Emission Color'].default_value=c
        bs.inputs['Emission Strength'].default_value=2.6 if key in ('rose','coal') else 1.34
    if not soft and not glow:
        edge=tree.nodes.new('ShaderNodeBevel')
        edge.location=(-325,-134);edge.samples=3
        edge.inputs['Radius'].default_value=.085 if glass else .118 if metal else .175
        tree.links.new(edge.outputs['Normal'],bs.inputs['Normal'])
    return m
def partmesh(i,key,parent,col,items):
    verts=[];faces=[];groups={};slots=[];ids=[]
    for label,m,pts,polys in items:
        v=len(verts);verts+=pts
        groups.setdefault(label,[]).extend(range(v,len(verts)))
        if m not in slots:slots.append(m)
        for f in polys:
            for k in range(1,len(f)-1):
                faces.append((v+f[0],v+f[k],v+f[k+1]))
                ids.append(slots.index(m))
    g=bpy.data.meshes.new(key)
    g.from_pydata(verts,[],faces)
    assert not g.validate(),key
    for tag in slots:g.materials.append(mat(i,tag))
    g.polygons.foreach_set('material_index',ids);g.update()
    o=bpy.data.objects.new(key,g)
    col.objects.link(o)
    for label,indices in groups.items():o.vertex_groups.new(name=label).add(indices,1,'REPLACE')
    o.parent=parent
    o['source']=key+'.tri'
    return o
def init():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    pref=bpy.context.preferences
    pref.filepaths.save_version=0
    pref.edit.use_global_undo=False
    s=bpy.context.scene
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01;s.unit_settings.length_unit='CENTIMETERS'
    s.frame_start=1;s.frame_end=240;s.render.fps=30
    s.render.threads_mode='FIXED';s.render.threads=2
    s.render.engine='CYCLES'
    s.cycles.device='CPU';s.cycles.samples=12;s.cycles.max_bounces=3;s.cycles.seed=247
    s.cycles.use_denoising=True
    s.render.resolution_x=1008;s.render.resolution_y=1152
    s.render.resolution_percentage=100
    s.render.image_settings.file_format='PNG'
    s.render.image_settings.color_mode='RGBA'
    s.render.film_transparent=True
    s.view_settings.view_transform='AgX'
    s.view_settings.look='AgX - Medium High Contrast';s.view_settings.exposure=.22
    s.world=bpy.data.worlds.new('Flight studio')
    s.world.color=(.105,.128,.18)
    for i,name in enumerate(roster):
        col=bpy.data.collections.new(name)
        s.collection.children.link(col)
        root=bpy.data.objects.new(name+' dock',None);col.objects.link(root)
        root.location.y=i*117-58.5
        partmesh(i,deck(i),root,col,models[deck(i)])
        wheel=partmesh(i,extra[i],root,col,models[extra[i]])
        wheel.location=pivots[i]
        wheel['UE_Roll_rpm']=(4.5,-8)[i]
        for f in range(1,242):
            wheel.rotation_euler.x=-(f-1)*tau/1800*wheel['UE_Roll_rpm']
            wheel.keyframe_insert(data_path='rotation_euler',index=0,frame=f)
        pin=partmesh(i,name.lower(),root,col,models[name.lower()])
        pin.location=(14,0,-80);pin.scale=(4,4,4)
    cam=bpy.data.cameras.new('Crew Camera')
    obj=bpy.data.objects.new(cam.name,cam)
    s.collection.objects.link(obj)
    obj.location=(600,-164,86)
    obj.rotation_euler=(Vector((0,0,-7))-obj.location).to_track_quat('-Z','Y').to_euler()
    cam.type='ORTHO';cam.ortho_scale=240;cam.clip_end=2000
    s.camera=obj
    s.render.resolution_x=1960;s.render.resolution_y=1344
    for name,location,energy,color,size in [
          ('Softbox',(145,-89,141),641000,(1,.91,.79),127),
          ('Spill',(80,164,57),371000,(.5,.71,1),126),
          ('Edge',(-108,36,116),772000,(.21,.68,1),89),
          ('Kicker',(-62,-138,42),496000,(1,.44,.16),48),
          ('Bounce',(138,4,-98),152000,(.56,.61,.8),127)]:
        d=bpy.data.lights.new(name,'AREA')
        d.energy=energy;d.color=color;d.shape='DISK';d.size=size
        o=bpy.data.objects.new(name,d);s.collection.objects.link(o)
        o.location=location;o.rotation_euler=(-o.location).to_track_quat('-Z','Y').to_euler()
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            view=area.spaces.active
            view.clip_end=5000
            view.region_3d.view_perspective='CAMERA'
            view.overlay.show_overlays=False
            view.shading.color_type='MATERIAL'
    s.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(blend),compress=True)
def render(i,scheme,study):
    s=bpy.context.scene
    for j,name in enumerate(roster):
        bpy.data.collections[name].hide_render=i!=j
        bpy.data.objects[name+' dock'].location.y=0
        bpy.data.objects[name.lower()].hide_render=True
    s.frame_set((23,9)[i])
    s.camera.location=(610,-197 if scheme=='cool' else 177,89)
    s.camera.rotation_euler=(Vector((0,0,-3.35 if not i else -5.75))-s.camera.location).to_track_quat('-Z','Y').to_euler()
    s.camera.data.ortho_scale=128.6
    s.render.resolution_x=1008;s.render.resolution_y=1152
    s.render.resolution_percentage=36 if study else 100
    s.cycles.samples=6 if study else 12
    cool=scheme=='cool'
    bpy.data.lights['Softbox'].color=(.86,.92,1) if cool else (1,.84,.69)
    bpy.data.lights['Kicker'].color=(1,.14,.41) if cool else (1,.5,.15)
    bpy.data.lights['Edge'].color=(.32,.53,1) if cool else (.22,.88,.89)
    POR.mkdir(exist_ok=True,parents=True)
    s.render.filepath=str(HERE/(roster[i]+'_'+scheme+'.png') if study else POR/(roster[i]+'.png'))
    bpy.ops.render.render(write_still=True)
if __name__=='__main__':
    build()
    if '--studies' in sys.argv or '--portraits' in sys.argv:
        bpy.ops.wm.open_mainfile(filepath=str(blend))
        for i in range(2):
            if '--studies' in sys.argv:
                for style in ('cool','warm'):render(i,style,True)
            if '--portraits' in sys.argv:render(i,('cool','warm')[i],False)
    else:init()
