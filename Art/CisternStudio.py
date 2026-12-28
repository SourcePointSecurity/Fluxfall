"""Editable Blender 5.3 scene, game coordinate frames, two tiers, kinetic preview."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
import bpy
from mathutils import Vector
from Cistern import *

import math
blend=HERE/'Cistern.blend'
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
    mat.metallic=.59 if tag in ('metal','gold') else .31 if tag in ('ink','deep') else .18
    mat.roughness=.31 if tag=='edge' else .4 if tag in ('metal','gold') else .53
    if not mat.node_tree:mat.use_nodes=True
    shader=mat.node_tree.nodes.get('Principled BSDF')
    shader.inputs['Base Color'].default_value=color
    shader.inputs['Metallic'].default_value=mat.metallic
    shader.inputs['Roughness'].default_value=mat.roughness
    if tag in ('lit','key'):
        shader.inputs['Emission Color'].default_value=color
        shader.inputs['Emission Strength'].default_value=2.65
    elif tag!='ink':
        # Texture only for the art study. Shipping uses M_Cistern and local vertex wear.
        tree=mat.node_tree
        bs=tree.nodes.new('ShaderNodeBevel')
        bs.location=(-385,-222)
        bs.samples=2;bs.inputs['Radius'].default_value=.44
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
    uv=mesh.uv_layers.new(name='Cistern 150 cm')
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

def angle(i,f):
    t=tau*(f-1)/288
    return t-.43 if not i else radians(45)*sin(t+.21)
def wheel(f):
    t=(f-1)/288
    u=min(1,max(0,(t-.09)/.77))
    return tau*u*u*(3-2*u)
def display(ob,n):
    i=themeof(n);detail=not n.endswith('_lo')
    k=n.split('_')[2];y=(i-.5)*1250
    folder[i,detail].objects.link(ob)
    ob.location=(0,y,0)
    if k=='rotor':
        ob.location.z=470;ob['pivot_cm']=(0,0,470)
        for f in range(1,290):
            ob.rotation_euler.z=angle(i,f);ob.keyframe_insert('rotation_euler',index=2,frame=f)
    if k=='portal':ob.location.z=-600;ob['clear_halfwidth']=245;ob['clear_ceiling']=315
    if k=='facade':ob.location.z=-1250
    if k=='rail':ob.location=(50,y,-738)
    if k=='endpost':ob.location=(50,y+133,-738)
    if k=='rib':ob.location=(0,y,-1850)
    if k=='console':ob.location=(49,y+444,-600)
    if k=='valve':
        ob.location=(71,y+444,-494);ob['pivot_cm']=(22,0,106)
        for f in range(1,290):
            ob.rotation_euler.x=wheel(f);ob.keyframe_insert('rotation_euler',index=0,frame=f)
    if k.startswith('story'):
        j=int(k[-1]);ob.location=(0,y+(j%2-.5)*531,-2210-(j//2)*326)
def camera(s,n,p,c,width):
    data=bpy.data.cameras.new(n);ob=bpy.data.objects.new(n,data)
    s.collection.objects.link(ob);data.type='ORTHO';data.ortho_scale=width;data.clip_end=30000
    ob.location=p;ob.rotation_euler=(Vector(c)-Vector(p)).to_track_quat('-Z','Y').to_euler()
    return ob
def setup():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    s=bpy.context.scene;s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.render.fps=24;s.frame_start=1;s.frame_end=288
    s.render.resolution_x=1920;s.render.resolution_y=1080
    s.render.engine='BLENDER_WORKBENCH';s.display.shading.color_type='MATERIAL'
    s.display.shading.show_cavity=True;s.display.shading.cavity_type='BOTH'
    s.view_settings.view_transform='Standard'
    for i in range(2):
        for near in [True,False]:
            group=folder[i,near]=bpy.data.collections.new(titles[i]+(' | Near' if near else ' | Far'))
            s.collection.children.link(group);group.hide_viewport=group.hide_render=not near
    for k,prims in models.items():display(mount(k,prims),k)
    for n,f in [('Start',1),('Quarter',73),('Opposite',145),('Return',217)]:
        s.timeline_markers.new(n,frame=f)
    s.frame_set(1)
    s.camera=camera(s,'Two waterworks',(7340,-1800,1417),(0,0,450),2320)
    camera(s,'Thresholds',(6490,80,-344),(0,0,-344),2450)
    camera(s,'Local trades',(6840,0,-2310),(0,0,-2310),2460)
    for a in bpy.context.screen.areas:
        if a.type=='VIEW_3D':
            a.spaces.active.region_3d.view_perspective='CAMERA'
            a.spaces.active.overlay.show_overlays=False;a.spaces.active.shading.color_type='MATERIAL';a.spaces.active.clip_end=30000
    from CisternStage import colonnade
    for i in range(2):colonnade(i,material)
    bpy.ops.wm.save_as_mainfile(filepath=str(blend),compress=True)
if __name__=='__main__':build();setup()


