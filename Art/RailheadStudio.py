"""Editable Blender 5.3 scene, game coordinate frames, two tiers, kinetic preview."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
import bpy
from mathutils import Vector
from Railhead import *

import math
blend=HERE/'Railhead.blend'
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
        bs.samples=2;bs.inputs['Radius'].default_value=1.23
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
    typ=name.split('_')[-1]
    near=not name.endswith('_lo')
    kind=name.split('_')[2]
    key=(index,near)
    folder[key].objects.link(ob)
    y=(index-1.5)*780
    if kind in ('car','rotor'):
        ob.parent=rig[key]
    if kind=='rotor':
        ob.location.z=310;ob['pivot_cm']=(0,0,310)
        for frame in range(1,242):
            t=(frame-1)*tau/240
            ob.rotation_euler.z=(1 if index%2 else -1)*(.2+tau*(1-cos(t)))
            ob.keyframe_insert('rotation_euler',index=2,frame=frame)
    if kind=='beacon':ob.location=(0,y,621)
    if kind=='portal':
        ob.location=(0,y,-503)
        ob['opening_cm']=(482,305)
    if kind=='landing':
        ob.location=(125,y,-503)
        ob['aim_center_cm']=(0,0,136)
    if kind=='facade':ob.location=(0,y,-1139)
    if kind.startswith('story'):
        j=int(kind[-1])
        ob.location=(0,y-.5*464+(j%2)*464,-1533-(j//2)*350)
        # Reachable through separate per-line collections even on tight storefront grids.
        ob.location.y=(index-1.5)*965+(j%2-.5)*464
        ob['route']=chapters[index][j]
        ob['district']=80+6*index+j
rig={}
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
    scene.render.fps=24
    scene.render.engine='BLENDER_WORKBENCH'
    scene.render.resolution_x=1920;scene.render.resolution_y=1080;scene.render.resolution_percentage=100
    scene.display.shading.color_type='MATERIAL'
    scene.display.shading.show_cavity=True
    scene.display.shading.cavity_type='BOTH'
    scene.view_settings.view_transform='Standard'
    for n,label in [(1,'Departure'),(61,'Passing'),(121,'Reversal'),(181,'Return')]:
        scene.timeline_markers.new(label,frame=n)
    for i in range(4):
        for near in [True,False]:
            name=titles[i]+(' | Detailed' if near else ' | Distant')
            c=folder[i,near]=bpy.data.collections.new(name)
            scene.collection.children.link(c)
            c.hide_viewport=c.hide_render=not near
            parent=rig[i,near]=bpy.data.objects.new(name+' • magnetic sled',None)
            c.objects.link(parent)
            for frame in range(1,242):
                t=(frame-1)*tau/240
                parent.location=(-970*cos(t),(i-1.5)*780,9+6*sin(4*t))
                parent.keyframe_insert('location',frame=frame)
    for key,values in models.items():mount(key,values)
    camera('Aerial line study',(1292,-2142,4612),(0,0,204),4078)
    camera('Towers',(7112,-891,1362),(0,0,1012),3298)
    camera('Route emblems',(7123,0,-1740),(0,0,-1740),4096)
    scene.camera=camera('In transit',(811,-3921,1229),(0,-1165,230),1760)
    scene.frame_set(61)
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            v=area.spaces.active
            v.region_3d.view_perspective='CAMERA'
            v.overlay.show_overlays=False;v.shading.color_type='MATERIAL';v.clip_end=15000
    bpy.ops.wm.save_as_mainfile(filepath=str(blend),compress=True)
if __name__=='__main__':build();setup()
