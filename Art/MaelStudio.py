"""Editable Blender 5.3 scene, game coordinate frames, two tiers, kinetic preview."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
import bpy
from mathutils import Vector
from MaelPose import *

import math
blend=HERE/'Maelstrom.blend'
folder={}
def material(i,tag):
    name=(titles[i])+' / '+tag.title()
    existing=bpy.data.materials.get(name)
    if existing:return existing
    mat=bpy.data.materials.new(name)
    raw=bytes.fromhex(colors(i)[tag])
    mat['export_rgb']=list(raw)
    preview=bytes.fromhex(colors(i,True)[tag])
    color=tuple(q/3294.6 if q<=10 else ((q/255+.055)/1.055)**2.4 for q in preview)+(1,)
    mat.diffuse_color=color
    mat.metallic=.81 if tag in ('metal','glint') else .31 if tag in ('ink','deep') else .18
    mat.roughness=.31 if tag=='edge' else .4 if tag in ('metal','glint') else .53
    if not mat.node_tree:mat.use_nodes=True
    shader=mat.node_tree.nodes.get('Principled BSDF')
    shader.inputs['Base Color'].default_value=color
    shader.inputs['Metallic'].default_value=mat.metallic
    shader.inputs['Roughness'].default_value=mat.roughness
    if tag in ('lit','key'):
        shader.inputs['Emission Color'].default_value=color
        shader.inputs['Emission Strength'].default_value=2.65
    elif tag!='ink':
        # Texture only for the art study. Shipping uses M_Galleria and local vertex wear.
        tree=mat.node_tree
        bs=tree.nodes.new('ShaderNodeBevel')
        bs.location=(-385,-222)
        bs.samples=2;bs.inputs['Radius'].default_value=.32
        tree.links.new(bs.outputs['Normal'],shader.inputs['Normal'])
        noise=tree.nodes.new('ShaderNodeTexNoise');noise.location=(-631,121)
        noise.inputs['Scale'].default_value=87
        noise.inputs['Detail'].default_value=3
        mix=tree.nodes.new('ShaderNodeValToRGB');mix.location=(-407,142)
        mix.color_ramp.elements[0].color=tuple(.61*t for t in color[:3])+(1.,)
        mix.color_ramp.elements[1].color=tuple(1.3*t for t in color[:3])+(1.,)
        tree.links.new(noise.outputs['Fac'],mix.inputs['Fac'])
        tree.links.new(mix.outputs['Color'],shader.inputs['Base Color'])
    return mat
def mount(name,prims):
    index=themeof(name)
    keys=[tag for tag in tags if any(p[1]==tag for p in prims)]
    xyz=[];polygons=[];ids=[];labels={}
    for label,m,verts,faces in prims:
        start=len(xyz)
        xyz+=verts
        labels.setdefault(label,[]).extend(range(start,len(xyz)))
        for f in faces:
            for j in range(1,len(f)-1):
                polygons.append((start+f[0],start+f[j],start+f[j+1]));ids.append(keys.index(m))
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(xyz,[],polygons)
    assert not mesh.validate(verbose=True),name
    for tag in keys:mesh.materials.append(material(index,tag))
    mesh.polygons.foreach_set('material_index',ids)
    mesh.update()
    uv=mesh.uv_layers.new(name='Rail paint 150 cm')
    for poly in mesh.polygons:
        n=poly.normal
        u=Vector(X if abs(n.z)>.97 else Z).cross(n).normalized()
        v=n.cross(u)
        for k in poly.loop_indices:
            p=mesh.vertices[mesh.loops[k].vertex_index].co
            uv.data[k].uv=(p.dot(u)/150,p.dot(v)/150)
    ob=bpy.data.objects.new(name,mesh)
    for label,vs in labels.items():ob.vertex_groups.new(name=label).add(vs,1.,'REPLACE')
    ob['runtime']=name+'.tri'
    return ob
def camera(title,origin,target,width):
    s=bpy.context.scene
    data=bpy.data.cameras.new(title)
    data.type='ORTHO';data.ortho_scale=width;data.clip_end=15000
    ob=bpy.data.objects.new(title,data)
    s.collection.objects.link(ob)
    ob.location=origin
    ob.rotation_euler=(Vector(target)-Vector(origin)).to_track_quat('-Z','Y').to_euler()
    return ob
def setup():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.edit.use_global_undo=False
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=.01
    scene.frame_start=1;scene.frame_end=240
    scene.render.fps=30
    scene.render.engine='BLENDER_WORKBENCH'
    scene.render.resolution_x=1920;scene.render.resolution_y=1080;scene.render.resolution_percentage=100
    scene.display.shading.color_type='MATERIAL'
    scene.display.shading.show_cavity=True
    scene.display.shading.cavity_type='BOTH'
    scene.view_settings.view_transform='Standard'
    from mathutils import Euler
    for f,label in [(1,'Walk'),(39,'Undertow • Trident'),(82,'Full charge'),(86,'Release'),(112,'Lash • Crossfire'),(156,'Attack II'),(189,'Ripples • Chorus'),(208,'Socket down'),(223,'Exposure')]:
        scene.timeline_markers.new(label,frame=f)
    masters={key:mount(key,parts) for key,parts in models.items()}
    for i in (0,1):
        coll=bpy.data.collections.new(titles[i])
        scene.collection.children.link(coll)
        rig=bpy.data.objects.new('Kraken'if i==0 else'Hydra',None)
        coll.objects.link(rig)
        rig.location=(0,(.5-i)*301,0)
        rig['runtime_scale']=scales[i]
        for j,name in enumerate(layout[i]):
            key=filename(i,name)
            obj=masters[key]
            if obj.users_collection:
                obj=obj.copy()
                obj.animation_data_clear()
            obj.name='%d_%02d_%s'%(i,j,name)
            coll.objects.link(obj)
            obj.parent=rig
            previous=None
            for f in range(1,241):
                p,(pitch,yaw,roll),size=frames()[i,f][j]
                obj.location=p
                e=Euler(tuple(radians(v)for v in (-roll,-pitch,yaw)))
                if previous is not None:e.make_compatible(previous)
                obj.rotation_euler=e
                previous=e
                obj.scale=size
                for path in ('location','rotation_euler','scale'):
                    obj.keyframe_insert(data_path=path,frame=f)
            for slot in obj.material_slots:
                if ' / Key' not in slot.material.name:continue
                mat=material(i,'key').copy()
                slot.link='OBJECT';slot.material=mat
                m=slot.material
                socket=m.node_tree.nodes.get('Principled BSDF').inputs
                idle=(.075,.84,1,1)if i==0 else (.04,1,.53,1)
                gold=(1,.45,.018,1);fire=(1,.073,.012,1);down=(.1,.12,.15,1)
                core=j==(2 if i==0 else 1)
                center=j==(1 if i==0 else 18)
                first=j==(21 if i==0 else 12)
                for f,col,power in [(1,idle,1.25),(36,idle,1.2),(48,gold,2.5),(82,gold,5.6),(85,fire,3.2),
                    (99,idle,1.2),(112,idle,1.2),(132,gold if first else idle,3 if first else 1.2),
                    (156,gold if first else idle,5 if first else 1.2),(159,fire,3),(181,idle,1.27),(206,gold,4.1),
                    (208,down if first else gold,.21 if first else 3.5),(221,down if first else gold,.21 if first else 3.85),
                    (224,(.63,1,1,1)if center else down,4.2 if center else .2),(240,idle,1.2)]:
                    if core:col,power=(idle,1.28)if f<105 else(fire,2.28)
                    if i==0 and center and f<222:col,power=idle,1.58
                    m.diffuse_color=col;m.keyframe_insert(data_path='diffuse_color',frame=f)
                    for tag,val in [('Base Color',col),('Emission Color',col),('Emission Strength',power)]:
                        socket[tag].default_value=val
                        socket[tag].keyframe_insert(data_path='default_value',frame=f)
    scene.camera=camera('Both machines',(1083,0,82),(0,0,116),578)
    camera('Kraken cutaway',(1000,-422,137),(0,151,132),518)
    camera('Hydra silhouette',(1126,-114,76),(0,-151,111),434)
    scene.frame_set(76)
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            v=area.spaces.active
            v.region_3d.view_perspective='CAMERA'
            v.overlay.show_overlays=False;v.shading.color_type='MATERIAL';v.clip_end=4500
    bpy.ops.wm.save_as_mainfile(filepath=str(blend),compress=True)
if __name__=='__main__':build();setup()

