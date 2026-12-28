"""Blender background builder for the animated, editable Highline source.
Run Highline.py before opening Blender. This step only writes Highline.blend.
"""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy
from mathutils import Quaternion,Vector
from HighlinePose import *
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
generate()
scene=bpy.context.scene
scene.frame_start=1
scene.frame_end=193
scene.render.fps=24
scene.render.threads_mode='FIXED'
scene.render.threads=2
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
collection=bpy.data.collections.new('Highline | Wrist rig')
scene.collection.children.link(collection)
def new(label,mesh=None,parent=None):
    ob=bpy.data.objects.new(label,mesh)
    collection.objects.link(ob)
    ob.parent=parent
    ob.empty_display_size=.8
    return ob
def mkmat(key,rgb):
    m=bpy.data.materials.new(key)
    m['rgb']=rgb
    m.diffuse_color=tuple(u/3294.6 if u<=10 else ((u/255+.055)/1.055)**2.4 for u in rgb)+(1,)
    return m
mats={k:mkmat(k,v) for k,v in PALETTE.items()}
def editable(name,parent):
    pts=[];faces=[];groups=[];ids=[]
    for title,mat,verts,polys in library[name]:
        k=len(pts)
        pts.extend(verts)
        groups.append((title,list(range(k,len(pts)))))
        for f in polys:
            for j in range(1,len(f)-1):
                faces.append((k+f[0],k+f[j],k+f[j+1]))
                ids.append(list(PALETTE).index(mat))
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(pts,[],faces)
    assert not mesh.validate(),name
    for m in mats.values():mesh.materials.append(m)
    for poly,id in zip(mesh.polygons,ids):poly.material_index=id
    ob=new(name,mesh,parent)
    for title,indices in groups:
        grp=ob.vertex_groups.get(title) or ob.vertex_groups.new(name=title)
        grp.add(indices,1,'REPLACE')
    mesh.update()
    return ob
def fixture(name,parent,folder):
    rows=list(deserialize(data(name,folder)))
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata([p for c,*tri in rows for p in tri],[],[(3*i,3*i+1,3*i+2) for i in range(len(rows))])
    ids=sorted(set(row[0] for row in rows))
    for rgb in ids:mesh.materials.append(mkmat('Reference | '+bytes(rgb).hex(),rgb))
    for i,(c,*_) in enumerate(rows):mesh.polygons[i].material_index=ids.index(c)
    mesh.update()
    ob=new(name,mesh,parent)
    ob.hide_select=True
    return ob
root=new('Camera space | +X forward')
root.scale.y=-1
weapon=new('Weapon',parent=root)
receiver_mesh=fixture('rifle_frame',weapon,OUT)
mag=fixture('rifle_mag',weapon,SRC)
right=editable('hand_right',weapon)
right.location=RIGHT
trigger=editable('hand_trigger',right)
trigger.location=TRIGGER
left=editable('hand_vertical',root)
left.rotation_mode='QUATERNION'
left.name='Support | animated glove'
base=left.shape_key_add(name='hand_vertical')
base.interpolation='KEY_LINEAR'
poses={}
for key in ('cradle','pair','load','box','ready','cast','cup','point'):
    name='hand_'+key
    sk=left.shape_key_add(name=name)
    sk.interpolation='KEY_LINEAR'
    points=[p for _,_,verts,_ in library[name] for p in verts]
    assert len(points)==len(base.data)
    assert all(a[3]==b[3] for a,b in zip(library['hand_vertical'],library[name]))
    for point,(x,y,z) in zip(sk.data,points):point.co=(y,z,x) if key in ('cradle','box') else (x,y,z)
    poses[key]=sk
left['orient']='For cradle and box, rotate +120 degrees around local (1,1,1) before exporting.'
left['tip']='All left poses share topology. Use vertex groups to isolate individual phalanges.'
forearms=[editable(n,root) for n in ['sleeve_left','sleeve_right']]
def quat(r):
    p,y,l=r
    return Quaternion(Z,radians(y))@Quaternion(Y,radians(-p))@Quaternion(X,radians(-l))
def pose(ob,position,r,scale=(1,1,1)):
    ob.rotation_mode='QUATERNION'
    ob.location=position
    ob.rotation_quaternion=r if isinstance(r,Quaternion) else quat(r)
    ob.scale=scale
    for key in ('location','rotation_quaternion','scale'):ob.keyframe_insert(key,frame=f)
cycle=[(1,'Hip'),(13,'Trigger'),(25,'Aim'),(37,'Aim out'),(43,'Reload grip'),(56,'Magazine out'),(70,'Magazine in'),
       (80,'Return'),(92,'Withdraw'),(104,'Cast'),(120,'Heal'),(136,'Point'),(148,'Recover'),(160,'Grip'),(176,'Sprint'),(193,'Hip')]
for frame,label in cycle:scene.timeline_markers.new(label,frame=frame)
previous=None
for f in range(1,194):
    reload=max(0,min(1,(f-37)/43))
    sprint=smooth(160,176,f)*(1-smooth(176,193,f))
    spell=smooth(80,92,f)*(1-smooth(148,160,f))
    ads=smooth(14,25,f)*(1-smooth(25,37,f))
    wp,wr=receiver(0,ads,reload,sprint,spell)
    pose(weapon,wp,wr)
    kick=smooth(10,13,f)*(1-smooth(13,16,f))
    trigger.rotation_euler.z=radians(-10*kick)
    trigger.keyframe_insert('rotation_euler',index=2,frame=f)
    mp,mr,vis=magazine(reload)
    pose(mag,mp,mr)
    mag.hide_viewport=mag.hide_render=not vis
    mag.keyframe_insert('hide_viewport',frame=f)
    mag.keyframe_insert('hide_render',frame=f)
    key,p,r=reload_wrist(0,reload)
    a=add(wp,spin(p,wr))
    q=quat(wr)@quat(r)
    values={k:0. for k in poses}
    values['load']=smooth(.035,.15,reload)*(1-smooth(.70,.92,reload))
    if spell:
        phases=[(92,'ready'),(104,'cast'),(120,'cup'),(136,'point'),(148,'ready')]
        j=next((i for i in range(4) if f<=phases[i+1][0]),3)
        t0,n0=phases[j];t1,n1=phases[j+1]
        b=smooth(t0,t1,f)
        p0,r0=cast_wrist(n0);p1,r1=cast_wrist(n1)
        a=add(mix(a,mix(p0,p1,b),spell),(0,-9*sin(pi*spell),-3*sin(pi*spell)))
        q=q.slerp(quat(r0).slerp(quat(r1),b),spell)
        values[n0]+=spell*(1-b)
        values[n1]+=spell*b
    for k,value in values.items():
        poses[k].value=value
        poses[k].keyframe_insert('value',frame=f)
    if previous and previous.dot(q)<0:q.negate()
    previous=q.copy()
    pose(left,a,q)
    for ob,w,el in [(forearms[0],a,(6,-25,-42)),(forearms[1],add(wp,spin(RIGHT,wr)),(6,28,-42))]:
        sr,ss=sleeve(w,el)
        pose(ob,w,sr,ss)
cam=bpy.data.cameras.new('Glove study')
cam.lens=20
cam.clip_start=.5
obj=new('Glove study',cam)
obj.rotation_euler=Vector((1,-.065,-.26)).to_track_quat('-Z','Y').to_euler()
scene.camera=obj
scene.render.engine='BLENDER_WORKBENCH'
scene.display.shading.color_type='MATERIAL'
scene.display.shading.show_cavity=True
scene.display.shading.cavity_type='BOTH'
scene.view_settings.view_transform='Standard'
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        area.spaces.active.region_3d.view_perspective='CAMERA'
        area.spaces.active.overlay.show_overlays=False
        area.spaces.active.shading.color_type='MATERIAL'
scene.frame_set(104)
bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Highline.blend'),compress=True)
bpy.ops.wm.open_mainfile(filepath=str(HERE/'Highline.blend'))
scene=bpy.context.scene
ob=bpy.data.objects['Support | animated glove']
for frame in range(1,194):
    scene.frame_set(frame)
    assert 0<=sum(sk.value for sk in ob.data.shape_keys.key_blocks[1:])<=1.0001
    assert ob.location.x>20
    assert math.isfinite(ob.matrix_world.determinant())
for name in ('hand_right','hand_trigger','sleeve_left','sleeve_right'):
    assert len(bpy.data.objects[name].data.polygons)==len(data(name,OUT))
for sk in ob.data.shape_keys.key_blocks:
    deployed=list(deserialize(data(sk.name,OUT)))
    assert len(deployed)==len(ob.data.polygons)
    for poly,(rgb,*tri) in zip(ob.data.polygons,deployed):
        assert tuple(ob.data.materials[poly.material_index]['rgb'])==rgb
        for idx,v in zip(poly.vertices,tri):
            x,y,z=sk.data[idx].co
            assert math.dist(v,(z,x,y) if sk.name in ('hand_box','hand_cradle') else (x,y,z))<.001
print('PASS 193 sample frames, all 9 support shapes and serialized color + vertex correspondence')
