"""Build an animated Blender cast that preserves the engine's positive-scale joint convention."""
import sys,bpy
from pathlib import Path
from mathutils import Vector,Euler,Quaternion
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from WitnessPose import *

def color(i,code,eye):
    lens=code=='ff355c'
    title=FORMS[i].title()+' / '+('Face' if eye else 'Tool')+' signal' if lens else FORMS[i].title()+' / '+code
    if title in bpy.data.materials:return bpy.data.materials[title]
    m=bpy.data.materials.new(title)
    if not m.node_tree:m.use_nodes=True
    s=tuple(x/3294.6 if x<=10 else ((x/255+.055)/1.055)**2.4 for x in bytes.fromhex(code))
    node=m.node_tree.nodes.get('Principled BSDF')
    v=node.inputs
    mark=code=='fff0ff'
    m['srgb']=code
    if mark or lens:
        m.diffuse_color=tuple(BASE[i])+(1,)
        v['Base Color'].default_value=(.02,.021,.025,1)
        v['Emission Color'].default_value=m.diffuse_color
        v['Emission Strength'].default_value=1.1 if mark else 1.0
        if lens:
            for f in range(210):
                c=tuple(lights(i,f)[0 if eye else 1])+(1,)
                v['Emission Color'].default_value=c
                v['Emission Color'].keyframe_insert('default_value',frame=f+1)
                m.diffuse_color=tuple(min(1.,k) for k in c)
                m.keyframe_insert('diffuse_color',frame=f+1)
    else:
        metal=code in (METAL[i],'718388','b4874e','e5aa69','e0a451','d6ae73') or (.08<max(s)<.4)
        m.diffuse_color=s+(1,)
        m.metallic=.77 if metal else .24
        m.roughness=.29 if metal else .4
        v['Base Color'].default_value=m.diffuse_color
        v['Roughness'].default_value=m.roughness
        v['Metallic'].default_value=m.metallic
        v['Coat Weight'].default_value=.28 if metal else .17
        v['Coat Roughness'].default_value=.35 if metal else .25
        if code in (*METAL,'718388','0e1821','e0f2e7',ACCENT[i]):
            bevel=m.node_tree.nodes.new('ShaderNodeBevel')
            bevel.inputs['Radius'].default_value=.073
            bevel.samples=3
            bevel.location=(-370,-160)
            m.node_tree.links.new(bevel.outputs['Normal'],v['Normal'])
            grain=m.node_tree.nodes.new('ShaderNodeTexNoise')
            grain.inputs['Scale'].default_value=88
            grain.inputs['Detail'].default_value=2
            grain.location=(-640,155)
            ramp=m.node_tree.nodes.new('ShaderNodeValToRGB')
            ramp.location=(-335,150)
            ramp.color_ramp.elements[0].color=(.22,.22,.22,1)
            ramp.color_ramp.elements[1].color=(.44,.44,.44,1)
            m.node_tree.links.new(grain.outputs['Fac'],ramp.inputs[0])
            m.node_tree.links.new(ramp.outputs[0],v['Roughness'])
    return m
def mesh(i,j,key):
    if key in bpy.data.meshes:return bpy.data.meshes[key]
    me=bpy.data.meshes.new(key)
    if j in (3,21,22):
        verts=[];faces=[];codes=[]
        for label,m,v,polys in models[key]:
            offset=len(verts); verts+=v
            faces+=[list(k+offset for k in p) for p in polys]
            codes+=[palette(i)[m]]*len(polys)
    else:
        c,q=read(key)
        verts,indexes=np.unique(q.reshape((-1,3)),axis=0,return_inverse=True)
        verts=verts.tolist()
        faces=indexes.reshape((-1,3)).tolist()
        codes=[bytes(row).hex() for row in c]
    me.from_pydata(verts,[],faces);me.update()
    slots=sorted(set(codes))
    for code in slots:me.materials.append(color(i,code,j==3))
    me.polygons.foreach_set('material_index',np.array([slots.index(k)for k in codes],dtype=np.int32))
    return me
def group(i,scene):
    name=FORMS[i].title()
    coll=bpy.data.collections.new(name)
    scene.collection.children.link(coll)
    root=bpy.data.objects.new(name,None);coll.objects.link(root)
    root.empty_display_size=6
    root.location.y=(i-3)*225
    objs=[]
    for j,key in rig(i).items():
        ob=bpy.data.objects.new('%02d_%02d_%s'%(i,j,key),mesh(i,j,key))
        coll.objects.link(ob)
        ob['slot']=j
        ob['asset']=key
        ob.parent=root if j<21 else objs[3]
        if j in (3,21,22):
            first=0
            for title,m,v,_ in models[key]:
                vg=ob.vertex_groups.get(title) or ob.vertex_groups.new(name=title)
                vg.add(list(range(first,first+len(v))),1,'REPLACE')
                first+=len(v)
        objs.append(ob)
        previous=None
        for f in range(210):
            x,y,z,p,a,b,sz,w=samples()[i,f,10:].reshape((-1,8))[j]
            ob.location=x,y,z
            ob.scale=(1,1,sz)
            q=Euler(tuple(map(radians,(-b,-p,a))),'XYZ').to_quaternion()@Quaternion((0,0,1),radians(w))
            r=q.to_euler('XYZ') if previous is None else q.to_euler('XYZ',previous)
            previous=r;ob.rotation_euler=r
            for prop in ('location','rotation_euler','scale'):ob.keyframe_insert(data_path=prop,frame=f+1)
    for f in range(210):
        root.location.z=channels(i,f)[3]
        root.keyframe_insert(data_path='location',frame=f+1)
def camera(scene,name,origin,target,width):
    data=bpy.data.cameras.new(name);data.type='ORTHO';data.ortho_scale=width;data.clip_end=6500
    ob=bpy.data.objects.new(name,data);scene.collection.objects.link(ob)
    ob.location=origin;ob.rotation_euler=(Vector(target)-Vector(origin)).to_track_quat('-Z','Y').to_euler()
    return ob
def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.edit.use_global_undo=False
    s=bpy.context.scene
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.frame_start=1;s.frame_end=210;s.render.fps=30
    s.render.engine='BLENDER_WORKBENCH';s.render.resolution_percentage=100
    s.render.resolution_x=2370;s.render.resolution_y=536
    s.display.shading.color_type='MATERIAL';s.display.shading.show_cavity=True;s.display.shading.cavity_type='BOTH'
    s.view_settings.view_transform='Standard'
    build()
    for frame,tag in [(1,'First sight'),(36,'Stride'),(84,'Commit'),(100,'Release'),
                      (140,'Second action'),(162,'Precision'),(164,'Close'),(170,'Rebound'),(202,'Recover')]:
        s.timeline_markers.new(tag,frame=frame)
    for i,key in enumerate(FORMS):
        group(i,s)
        y=(i-3)*225
        z=164+channels(i,93)[3]
        camera(s,'Study '+key,(420,y-68,z+11),(20,y,z),368)
    s.camera=camera(s,'Guard',(1700,0,190),(0,0,144),1590)
    s.frame_set(94)
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            v=area.spaces.active;v.region_3d.view_perspective='CAMERA'
            v.overlay.show_overlays=False;v.shading.color_type='MATERIAL';v.clip_end=6000
    bpy.ops.wm.save_as_mainfile(filepath=str(ART/'WitnessIrons.blend'),compress=True)
if __name__=='__main__':main()
