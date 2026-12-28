"""Rebuild a fully keyed editorial scene from the same primitives and native actor samples."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy
from mathutils import Vector,Euler
from RedoubtPose import *
blend=HERE/'RedoubtEngines.blend'

def material(i,tag):
    name=CAST[i]+' | '+tag.title()
    if name in bpy.data.materials:return bpy.data.materials[name]
    m=bpy.data.materials.new(name)
    srgb=bytes.fromhex(PALETTE[tag])
    m['tri_srgb']=list(srgb)
    color=tuple(x/3294.6 if x<=10 else ((x/255+.055)/1.055)**2.4 for x in srgb)
    if tag=='lamp':color=TRIM[i]
    color=tuple(color)+(1,)
    m.diffuse_color=color
    m.metallic=.72 if tag in ('gold','metal') else .38 if tag in ('ink','dark') else .14
    m.roughness=.28 if tag in ('silk','edge','gold') else .44 if tag in ('metal','main') else .48
    if not m.node_tree:m.use_nodes=True
    tree=m.node_tree
    node=tree.nodes.get('Principled BSDF')
    v=node.inputs
    v['Base Color'].default_value=color
    v['Metallic'].default_value=m.metallic
    v['Roughness'].default_value=m.roughness
    if tag in ('pulse','lamp'):
        v['Emission Color'].default_value=color;v['Emission Strength'].default_value=1.8
        return m
    # Studio metal finish. RailArt supplies the in-game M_Galleria worn ceramic.
    if tag in ('edge','main','silk'):
        v['Coat Weight'].default_value=.27
        v['Coat Roughness'].default_value=.19
    if i==1 and tag in ('silk','light','edge'):
        v['Thin Film Thickness'].default_value=364
        v['Thin Film IOR'].default_value=1.51
    noise=tree.nodes.new('ShaderNodeTexNoise');noise.location=(-760,77)
    noise.inputs['Scale'].default_value=67
    noise.inputs['Detail'].default_value=3
    mix=tree.nodes.new('ShaderNodeValToRGB');mix.location=(-423,121)
    mix.color_ramp.elements[0].color=tuple(.68*t for t in color[:3])+(1.,)
    mix.color_ramp.elements[1].color=tuple(1.38*t for t in color[:3])+(1.,)
    tree.links.new(noise.outputs['Fac'],mix.inputs['Fac'])
    tree.links.new(mix.outputs['Color'],v['Base Color'])
    normal=tree.nodes.new('ShaderNodeBevel');normal.location=(-380,-207)
    normal.samples=2;normal.inputs['Radius'].default_value=.49
    tree.links.new(normal.outputs['Normal'],v['Normal'])
    return m

def authored_mesh(i,key):
    prims=models[key]
    v=[];faces=[];tags=[];groups={}
    for title,m,pts,indices in prims:
        off=len(v);v.extend(pts)
        groups.setdefault(title,[]).extend(range(off,len(v)))
        for ids in indices:
            faces.append([n+off for n in ids]);tags.append(m)
    me=bpy.data.meshes.new(key)
    me.from_pydata(v,[],faces);me.update()
    slots=list(dict.fromkeys(tags))
    for tag in slots:me.materials.append(material(i,tag))
    me.polygons.foreach_set('material_index',np.array([slots.index(m)for m in tags],dtype=np.int32))
    return me,groups

def rigged(i,j,master,collection,root):
    me,groups=master
    ob=bpy.data.objects.new('%d_%02d_%s'%(i,j,LAYOUT[i].split()[j]),me)
    collection.objects.link(ob)
    parent=int(samples()[i,0][1][j,0])
    ob.parent=root if parent<0 else bpy.data.objects['%d_%02d_%s'%(i,parent,LAYOUT[i].split()[parent])]
    for label,ids in groups.items():ob.vertex_groups.new(name=label).add(ids,1,'REPLACE')
    ob['runtime_joint']=j;ob['asset']=KEYS[i][j]
    signal=None
    for slot in ob.material_slots:
        if slot.material.name.endswith(' | Pulse'):
            signal=slot.material.copy();slot.link='OBJECT';slot.material=signal
            signal.name=CAST[i]+' | %02d lamp'%j
            v=signal.node_tree.nodes.get('Principled BSDF').inputs
    previous=None
    for f in range(300):
        grade,pose,led=samples()[i,f]
        _,shown,x,y,z,pitch,yaw,roll=pose[j]
        ob.location=x,y,z
        ob.hide_render=ob.hide_viewport=not shown
        for name in ('hide_render','hide_viewport'):ob.keyframe_insert(data_path=name,frame=f+1)
        rot=Euler(tuple(map(radians,(-roll,-pitch,yaw))),'XYZ')
        if previous is not None:rot.make_compatible(previous)
        ob.rotation_euler=rot;previous=rot
        for channel in ('location','rotation_euler'):ob.keyframe_insert(data_path=channel,frame=f+1)
        if signal:
            col=tuple(led)+(1.,)
            signal.diffuse_color=col;signal.keyframe_insert(data_path='diffuse_color',frame=f+1)
            v['Emission Strength'].default_value=1.0
            for attr in ('Base Color','Emission Color'):
                v[attr].default_value=col
                v[attr].keyframe_insert(data_path='default_value',frame=f+1)

def camera(title,origin,target,width):
    cam=bpy.data.cameras.new(title);cam.type='ORTHO';cam.ortho_scale=width;cam.clip_end=7500
    ob=bpy.data.objects.new(title,cam)
    bpy.context.scene.collection.objects.link(ob)
    ob.location=origin
    ob.rotation_euler=(Vector(target)-Vector(origin)).to_track_quat('-Z','Y').to_euler()
    return ob
def setup():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.edit.use_global_undo=False
    s=bpy.context.scene;s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.frame_start=1;s.frame_end=300;s.render.fps=30
    s.render.engine='BLENDER_WORKBENCH';s.render.resolution_percentage=100
    s.render.resolution_x=1920;s.render.resolution_y=900
    s.display.shading.color_type='MATERIAL';s.display.shading.show_cavity=True;s.display.shading.cavity_type='BOTH'
    s.view_settings.view_transform='Standard'
    for f,t in [(1,'Arrive'),(26,'Install'),(106,'Upgrade'),(191,'Maximum'),(218,'Restore'),(277,'Supply')]:
        s.timeline_markers.new(t,frame=f)
    for i,layout in enumerate(KEYS):
        coll=bpy.data.collections.new(CAST[i]);s.collection.children.link(coll)
        root=bpy.data.objects.new(CAST[i],None);coll.objects.link(root)
        root.location=(0,(2.5-i)*430,0)
        root['Type']=i
        meshes={key:authored_mesh(i,key) for key in sorted(set(layout))}
        for j,key in enumerate(layout):rigged(i,j,meshes[key],coll,root)
        camera('Study '+CAST[i],(1370,root.location.y-230,471),(0,root.location.y,[193,91,103,103,73,59][i]),[920,510,510,510,430,310][i])
    s.camera=camera('Redoubt workshop',(1472,0,653),(0,0,175),2690)
    s.frame_set(290)
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            v=area.spaces.active;v.region_3d.view_perspective='CAMERA'
            v.overlay.show_overlays=False;v.shading.color_type='MATERIAL';v.clip_end=6000
    bpy.ops.wm.save_as_mainfile(filepath=str(blend),compress=True)
if __name__=='__main__':build();setup()
