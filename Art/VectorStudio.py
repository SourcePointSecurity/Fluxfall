"""Vector Blender editable fixture. Run Vector.py before this builder."""
from pathlib import Path
import sys,gc
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy
from mathutils import Vector as Point
from Vector import *
def peak():
    if sys.platform!='win32':return
    import ctypes
    # Read-only memory counter for this background Blender process.
    k=ctypes.WinDLL('kernel32')
    p=ctypes.WinDLL('psapi')
    buf=(ctypes.c_size_t*10)()
    ctypes.c_ulong.from_buffer(buf).value=ctypes.sizeof(buf)
    k.GetCurrentProcess.restype=ctypes.c_void_p
    if p.GetProcessMemoryInfo(ctypes.c_void_p(k.GetCurrentProcess()),ctypes.byref(buf),ctypes.sizeof(buf)):
        print('Peak working set MiB',round(buf[1]/1048576,2))
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
bpy.context.preferences.edit.use_global_undo=False
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.frame_start=1;scene.frame_end=97
scene.render.fps=24
scene.render.threads_mode='FIXED';scene.render.threads=2
mats={}
def material(key):
    if key not in mats:
        m=bpy.data.materials.new(key)
        rgb=PALETTE[key]
        m['rgb']=rgb
        m.diffuse_color=tuple(u/3294.6 if u<=10 else ((u/255+.055)/1.055)**2.4 for u in rgb)+(1,)
        mats[key]=m
    return mats[key]
def make_mesh(name,parts):
    mesh=bpy.data.meshes.new(name)
    points=[];faces=[];ids=[];groups={}
    keys=sorted(set(m for _,m,*_ in parts))
    for label,m,vs,polys in parts:
        count=len(points)
        points.extend(vs)
        groups.setdefault(label,[]).extend(range(count,len(points)))
        for f in polys:
            for i in range(1,len(f)-1):
                faces.append((count+f[0],count+f[i],count+f[i+1]))
                ids.append(keys.index(m))
    mesh.from_pydata(points,[],faces)
    assert not mesh.validate(verbose=True),name
    for k in keys:mesh.materials.append(material(k))
    mesh.polygons.foreach_set('material_index',ids)
    mesh.update()
    return mesh,groups
def motion(i,f):
    t=(f-1)/96
    recoil=smooth(.10,.18,t)*(1-smooth(.18,.38,t))
    if i==1:recoil=smooth(.15,.24,t)*(1-smooth(.24,.36,t))
    cycle=[recoil,0,3*(smooth(.025,.49,t)),4*smooth(.09,.47,t)][i]
    index=smooth(.01,.11,t)*(1-smooth(.33,.48,t))
    for k,p,r,sign in locations(i,cycle,recoil,index):
        if k.endswith('_mag') and t>.5:
            drop=smooth(.53,.69,t)*(1-smooth(.75,.94,t))
            hinge=sin(pi*drop)
            r=(-20*drop,(16 if t<.72 else -19)*hinge,5*drop-14*hinge)
            p=(-4*drop-4*hinge,2*drop+(3 if t<.72 else -4)*hinge,-32*drop)
        yield k,p,r,sign
def angles(r):return -radians(r[2]),-radians(r[0]),radians(r[1])
def setup():
    build()
    for i,n in enumerate(RIGS):
        col=bpy.data.collections.new(n.title())
        scene.collection.children.link(col)
        root=bpy.data.objects.new(n,None)
        col.objects.link(root)
        root.location=(0,0,68-40*i)
        root['muzzle_cm']=(TIPS[i],0.,2.5)
        root['stroke_cm']=STROKES[i]
        root['forward']='+X'
        meshes={}
        components=[]
        for k,p,r,s in locations(i):
            if k not in meshes:meshes[k]=make_mesh(k,library.pop(k))
            mesh,groups=meshes[k]
            o=bpy.data.objects.new(k,mesh)
            col.objects.link(o);o.parent=root
            o['source_file']=k+'.tri'
            o.scale.y=s
            for label,ids in groups.items():
                vg=o.vertex_groups.new(name=label)
                vg.add(ids,1,'REPLACE')
            components.append(o)
        for f in range(1,98):
            for ob,(key,p,r,s) in zip(components,motion(i,f)):
                if key.endswith('_frame'):continue
                ob.location=p
                ob.rotation_euler=angles(r)
                ob.keyframe_insert('location',frame=f)
                ob.keyframe_insert('rotation_euler',frame=f)
        gc.collect()
    cam=bpy.data.cameras.new('Vector profiles')
    obj=bpy.data.objects.new(cam.name,cam)
    scene.collection.objects.link(obj)
    obj.location=(-48,-265,99)
    obj.rotation_euler=(Point((19,0,0))-obj.location).to_track_quat('-Z','Y').to_euler()
    cam.type='ORTHO'
    cam.ortho_scale=180;scene.camera=obj
    scene.render.engine='BLENDER_WORKBENCH'
    scene.render.resolution_x=860;scene.render.resolution_y=1050
    scene.display.shading.color_type='MATERIAL'
    scene.display.shading.show_cavity=True
    scene.display.shading.cavity_type='BOTH'
    scene.view_settings.view_transform='Standard'
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            area.spaces.active.region_3d.view_perspective='CAMERA'
            area.spaces.active.overlay.show_overlays=False
            area.spaces.active.shading.color_type='MATERIAL'
    for f,label in [(1,'Rest'),(12,'Index'),(18,'Cam recoil'),(24,'Pump'),(46,'Recover'),(52,'Handover'),(70,'Magazine out'),(90,'Seat'),(97,'Reset')]:
        scene.timeline_markers.new(label,frame=f)
    scene.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'Vector.blend'),compress=True)
def verify():
    bpy.ops.wm.open_mainfile(filepath=str(ROOT/'Vector.blend'))
    scene=bpy.context.scene
    for ob in bpy.data.objects:
        if ob.type!='MESH':continue
        mesh=ob.data
        with (DEST/ob['source_file']).open('rb') as f:
            for poly,(rgb,a,b,c) in zip(mesh.polygons,deserialize(f),strict=True):
                assert tuple(mesh.materials[poly.material_index]['rgb'])==rgb
                for j,v in zip(poly.vertices,(a,b,c)):
                    assert math.dist(mesh.vertices[j].co,v)<.001
    for f in range(1,98):
        scene.frame_set(f)
        for i,name in enumerate(RIGS):
            for key,p,r,sign in motion(i,f):
                ob=bpy.data.objects[key+('.001' if key=='recurve_cam' and sign==1 else '')]
                assert math.dist(ob.location,p)<.001 and math.dist(tuple(ob.rotation_euler),angles(r))<.001
                assert ob.scale.y==sign
    print('PASS 388 firearm poses, all local colors, winding and vertex coordinates')
if __name__=='__main__':
    peak()
    setup()
    peak()
    verify()
    peak()
