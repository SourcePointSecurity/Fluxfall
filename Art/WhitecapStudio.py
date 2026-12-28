"""Editable Blender 5.3 scene, game coordinate frames, two tiers, kinetic preview."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
import bpy
from mathutils import Vector
from Whitecap import *
import WhitecapContact
import math
blend=HERE/'Whitecap.blend'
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
    ob=bpy.data.objects.new(name,mesh)
    for label,vs in labels.items():ob.vertex_groups.new(name=label).add(vs,1.,'REPLACE')
    ob['runtime']=name+'.tri'
    typ=name.split('_')[-1]
    if typ=='rib':
        folder['props'].objects.link(ob)
        ob.location=(0,-1988,-460)
        return
    if typ in ('portal','console','facade') or typ.startswith('story'):
        folder['props'].objects.link(ob)
        y=(index-1.5)*804
        if typ=='portal':
            ob.location=(0,y,-511)
            ob['opening_width_cm']=490
            ob['opening_height_cm']=315
        elif typ=='console':
            ob.location=(0,y,-462)
            ob['switch_center']=(29,0,110)
        elif typ=='facade':
            ob.location=(0,y,-1156)
        else:
            ob.location=(0,(-1 if index<2 else 1)*(1720+(index%2)*513),1280-int(typ[-1])*411)
            ob['district']=64+4*index+int(typ[-1])
        return
    far=name.endswith('_lo')
    root=folder[index,far]
    root.users_collection[0].objects.link(ob)
    ob.parent=root
    if '_rotor' in name:
        ob.location.z=470
        ob['local_pivot_cm']=(0,0,470)
        for frame in range(1,242):
            ob.rotation_euler.z=-(frame-1)*tau/240
            ob.keyframe_insert(data_path='rotation_euler',index=2,frame=frame)
def setup():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    pref=bpy.context.preferences
    pref.filepaths.save_version=0
    pref.edit.use_global_undo=False
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=.01
    scene.frame_start=1;scene.frame_end=240
    scene.render.fps=24
    scene.render.engine='BLENDER_WORKBENCH'
    scene.render.threads_mode='FIXED';scene.render.threads=1
    scene.display.shading.color_type='MATERIAL'
    scene.display.shading.show_cavity=True
    scene.display.shading.cavity_type='BOTH'
    scene.view_settings.view_transform='Standard'
    scene.world=bpy.data.worlds.new('Blue studio')
    scene.world.color=(.009,.014,.027)
    for far in (False,True):
        group=bpy.data.collections.new('03  Distance' if far else '01  Landmarks')
        scene.collection.children.link(group)
        for i,n in enumerate(names):
            col=bpy.data.collections.new(titles[i]+(' - far' if far else ' - near'))
            group.children.link(col)
            root=bpy.data.objects.new(col.name,None)
            root.empty_display_type='CIRCLE'
            root.empty_display_size=349
            root.location=(0,(i-1.5)*804,1020 if far else 0)
            root['engine_prefix']='white_'+n
            col.objects.link(root)
            folder[i,far]=root
    props=bpy.data.collections.new('02  Architecture and stories')
    scene.collection.children.link(props)
    folder['props']=props
    for name,prims in models.items():mount(name,prims)
    cam=bpy.data.cameras.new('Gallery')
    obj=bpy.data.objects.new(cam.name,cam)
    scene.collection.objects.link(obj)
    obj.location=(6500,-90,1020)
    obj.rotation_euler=(Vector((0,185,395))-obj.location).to_track_quat('-Z','Y').to_euler()
    cam.type='ORTHO'
    cam.ortho_scale=5360;cam.clip_end=12500
    scene.camera=obj
    scene.render.resolution_x=1680;scene.render.resolution_y=1080
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            view=area.spaces.active
            view.clip_end=14500
            view.region_3d.view_perspective='CAMERA'
            view.region_3d.view_camera_zoom=2
            view.overlay.show_overlays=False
            view.shading.color_type='MATERIAL'
            view.shading.show_cavity=True
    for j,tag in enumerate(['Front','Port','Back','Starboard']):scene.timeline_markers.new(tag,frame=j*60+1)
    scene.frame_set(1)
    import WhitecapCinema
    WhitecapCinema.make()
    bpy.ops.wm.save_as_mainfile(filepath=str(blend),compress=True)
def check():
    bpy.ops.wm.open_mainfile(filepath=str(blend))
    scene=bpy.context.scene
    count=0
    for key in models:
        ob=bpy.data.objects[key]
        mesh=ob.data
        raw=(OUT/ob['runtime']).read_bytes().splitlines()
        assert len(mesh.polygons)==len(raw)
        for face,row in zip(mesh.polygons,raw):
            fields=row.split()
            assert tuple(mesh.materials[face.material_index]['export_rgb'])==tuple(map(int,fields[:3]))
            for index,start in zip(face.vertices,(3,9,6)):
                assert math.dist(mesh.vertices[index].co,tuple(map(float,fields[start:start+3])))<.001
            count+=1
    print('Verified',count,'serialized triangles, colors, winding and vertices')
    for frame in range(1,242):
        scene.frame_set(frame)
        for key,parts in models.items():
            if '_rotor' not in key:continue
            ob=bpy.data.objects[key]
            theta=-(frame-1)*tau/240
            for v in (parts[0][2][0],parts[len(parts)//2][2][0],parts[-1][2][-1]):
                expected=add(rot(v,2,theta),(0,0,470))
                actual=ob.matrix_local@Vector(v)
                assert math.dist(actual,expected)<.001
    print('PASS | 1,928 rotor poses across both tiers and four regions')
if __name__=='__main__':
    WhitecapContact.check(True)
    if '--check' not in sys.argv:write();setup()
    check()
    if '--render' in sys.argv:
        import WhitecapCinema
        WhitecapCinema.render()
