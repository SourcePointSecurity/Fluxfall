"""Build and reopen an editable source gallery for the 8 rear-wall reliefs."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
from UndertowStudio import bpy, Vector, material, math
from UndertowStories import *
from UndertowStoryQA import inspect
scene_path=HERE/'UndertowStories.blend'
def make():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    prefs=bpy.context.preferences
    prefs.filepaths.save_version=0
    prefs.edit.use_global_undo=False
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=.01
    scene.render.threads_mode='FIXED'
    scene.render.threads=1
    for n,label in enumerate(districts):
        name=meshname(44+n)
        items=models[name]
        col=bpy.data.collections.new(str(44+n)+' / '+label)
        scene.collection.children.link(col)
        keys=[tag for tag in tags if any(tag==part[1] for part in items)]
        verts=[];faces=[];ids=[];groups={}
        for tag,m,xyz,fs in items:
            k=len(verts)
            verts+=xyz
            groups.setdefault(tag,[]).extend(range(k,len(verts)))
            for p in fs:
                for j in range(1,len(p)-1):
                    faces.append((k+p[0],k+p[j],k+p[j+1]))
                    ids.append(keys.index(m))
        mesh=bpy.data.meshes.new(name)
        mesh.from_pydata(verts,[],faces)
        assert not mesh.validate(verbose=True)
        for key in keys:mesh.materials.append(material(n//2,key))
        mesh.polygons.foreach_set('material_index',ids)
        mesh.update()
        ob=bpy.data.objects.new(name,mesh)
        ob['runtime']=name+'.tri'
        ob['mount_height_cm']=150
        ob['district']=label
        ob.location=(0,(-1 if n%2==0 else 1)*348,436*(1.5-n//2)-182)
        col.objects.link(ob)
        for tag,indices in groups.items():
            ob.vertex_groups.new(name=tag).add(indices,1.,'REPLACE')
    cam=bpy.data.cameras.new('Reliefs')
    ob=bpy.data.objects.new(cam.name,cam)
    scene.collection.objects.link(ob)
    ob.location=(3300,-110,48)
    ob.rotation_euler=(-ob.location).to_track_quat('-Z','Y').to_euler()
    cam.type='ORTHO'
    cam.ortho_scale=1800;cam.clip_end=16000
    scene.camera=ob
    scene.render.engine='BLENDER_WORKBENCH'
    scene.render.resolution_x=1580
    scene.render.resolution_y=2010
    scene.display.shading.color_type='MATERIAL'
    scene.display.shading.show_cavity=True
    scene.display.shading.cavity_type='BOTH'
    scene.view_settings.view_transform='Standard'
    scene.world=bpy.data.worlds.new('Deep')
    scene.world.color=(.009,.014,.027)
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            space=area.spaces.active
            space.clip_end=16500
            space.region_3d.view_perspective='CAMERA'
            space.region_3d.view_camera_zoom=1
            space.overlay.show_overlays=False
            space.shading.color_type='MATERIAL'
            space.shading.show_cavity=True
    bpy.ops.wm.save_as_mainfile(filepath=str(scene_path),compress=True)
def verify():
    bpy.ops.wm.open_mainfile(filepath=str(scene_path))
    count=0
    for name in models:
        ob=bpy.data.objects[name]
        mesh=ob.data
        rows=(OUT/ob['runtime']).read_bytes().splitlines()
        assert len(rows)==len(mesh.polygons)
        for row,poly in zip(rows,mesh.polygons):
            t=row.split()
            assert tuple(mesh.materials[poly.material_index]['export_rgb'])==tuple(map(int,t[:3]))
            for j,v in enumerate(poly.vertices):
                p=(3,9,6)[j]
                assert math.dist(mesh.vertices[v].co,tuple(map(float,t[p:p+3])))<.001
            count+=1
    print('PASS | verified',count,'triangles, materials and winding on reopen')
if __name__=='__main__':
    inspect(True)
    if '--check' not in sys.argv:make()
    verify()
