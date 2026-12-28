"""Kiln Blender editable fixture. Run Kiln.py before this builder."""
from pathlib import Path
import sys,gc
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy
from mathutils import Vector as Point
from Kiln import *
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
scene.render.threads_mode='FIXED';scene.render.threads=1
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
    # Demonstration sweep, complete recoil + moving index and a full magazine pass.
    t=(f-1)/96
    recoil=max(max(0,1-abs(f-a)/4)**2 for a in (18,26,34))
    index=smooth(.05,.19,t)*(1-smooth(.37,.52,t))
    cycle=(smooth(.04,.32,t)*(1-smooth(.33,.47,t)),3*smooth(0,.53,t),0,
        sum(smooth(a-1,a+3,f) for a in (18,26,34)),6*smooth(.19,.55,t))[i]
    u=max(0,min(1,2*t-1))
    recoil=max(recoil,sin(pi*max(0,min(1,(u-.65)*4))))
    for k,p,r in locations(i,cycle,recoil,index):
        if k.endswith('_mag'):
            d=smooth(.16,.4,u)*(1-smooth(.46,.7,u));h=sin(pi*d)
            p=(-4*d-4*h,2*d+(3 if u<.43 else -4)*h+14*d*d*d,-32*d)
            r=(-20*d,(16 if u<.43 else -19)*h,5*d-14*h)
        yield k,p,r,1
def angles(r):return -radians(r[2]),-radians(r[0]),radians(r[1])
def setup():
    build()
    for i,n in enumerate(RIGS):
        col=bpy.data.collections.new(n.title())
        scene.collection.children.link(col)
        root=bpy.data.objects.new(n,None)
        col.objects.link(root)
        root.location=(0,0,111-55*i)
        root['muzzle_cm']=(TIPS[i],0.,2.5)
        root['stroke_cm']=STROKES[i]
        root['support_socket']=tuple(map(float,GRIPS[i][1]))
        root['reload_socket']=tuple(map(float,LOADS[i][1]))
        if i==2:root['split_tip_y']=(-2.72,2.72)
        root['forward']='+X'
        meshes={}
        components=[]
        for k,p,r in locations(i):
            if k not in meshes:meshes[k]=make_mesh(k,library.pop(k))
            mesh,groups=meshes[k]
            o=bpy.data.objects.new(k,mesh)
            col.objects.link(o);o.parent=root
            o['source_file']=k+'.tri'
            o.scale.y=1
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
    cam=bpy.data.cameras.new('Kiln profiles')
    obj=bpy.data.objects.new(cam.name,cam)
    scene.collection.objects.link(obj)
    obj.location=(-48,-265,99)
    obj.rotation_euler=(Point((19,0,0))-obj.location).to_track_quat('-Z','Y').to_euler()
    cam.type='ORTHO'
    cam.ortho_scale=284;scene.camera=obj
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
    for f,label in [(1,'Rest'),(12,'Index'),(18,'Recoil'),(26,'Burst'),(46,'Recover'),(52,'Handover'),(70,'Magazine out'),(90,'Seat'),(97,'Reset')]:
        scene.timeline_markers.new(label,frame=f)
    scene.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Kiln.blend'),compress=True)
def verify():
    bpy.ops.wm.open_mainfile(filepath=str(HERE/'Kiln.blend'))
    scene=bpy.context.scene
    for ob in bpy.data.objects:
        if ob.type!='MESH':continue
        mesh=ob.data
        with (OUT/ob['source_file']).open('rb') as f:
            for poly,(rgb,a,b,c) in zip(mesh.polygons,deserialize(f),strict=True):
                assert tuple(mesh.materials[poly.material_index]['rgb'])==rgb
                for j,v in zip(poly.vertices,(a,b,c)):
                    assert math.dist(mesh.vertices[j].co,v)<.001
    for f in range(1,98):
        scene.frame_set(f)
        for i,name in enumerate(RIGS):
            for key,p,r,sign in motion(i,f):
                ob=bpy.data.objects[key]
                assert math.dist(ob.location,p)<.001 and math.dist(tuple(ob.rotation_euler),angles(r))<.001
                assert ob.scale.y==sign
    print('PASS 485 firearm poses, all local colors, winding and vertex coordinates')
if __name__=='__main__':
    peak()
    setup()
    peak()
    verify()
    peak()
