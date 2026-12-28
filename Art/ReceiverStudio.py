"""Build an editable two-camera Blender study without modifying the base source."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
import bpy
from mathutils import Vector
from ReceiverPose import *
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
s=bpy.context.scene
s.render.engine='BLENDER_WORKBENCH'
s.render.threads_mode='FIXED';s.render.threads=1
s.frame_start=1;s.frame_end=204
s.render.resolution_x,s.render.resolution_y=1920,1080
s.render.resolution_percentage=100
s.render.fps=30
s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
s.display.shading.color_type='MATERIAL'
s.display.shading.show_cavity=True;s.display.shading.cavity_type='WORLD'
s.view_settings.view_transform='Standard'
def mirror(v):return (v[0],-v[1],v[2])
@lru_cache(None)
def material(c):
    name=next((k for k,v in PALETTE.items() if v==c),'hand')
    m=bpy.data.materials.new(name+' '+bytes(c).hex())
    m.diffuse_color=tuple((v/255)**2.2 for v in c)+(1,)
    m.roughness=.29 if name in ('steel','brass') else .61
    m.metallic=.69 if name in ('steel','brass','gun') else .14
    return m
def mesh(key):
    verts=[];faces=[];groups=defaultdict(list)
    channels=[];indices=[]
    def paint(c,count):
        if c not in channels:channels.append(c)
        indices.extend([channels.index(c)]*count)
    if key in library:
        for label,m,points,polys in library[key]:
            base=len(verts)
            verts.extend(mirror(p) for p in points)
            groups[label].extend(range(base,len(verts)))
            faces.extend(tuple(base+j for j in reversed(f)) for f in polys)
            paint(PALETTE[m],len(polys))
    else:
        lookup={}
        for c,*tri in read(key):
            faces.append([lookup.setdefault(mirror(v),len(lookup)) for v in reversed(tri)])
            paint(c,1)
        verts=list(lookup)
    data=bpy.data.meshes.new(key)
    data.from_pydata(verts,[],faces)
    for c in channels:data.materials.append(material(c))
    data.polygons.foreach_set('material_index',indices)
    data.update()
    ob=bpy.data.objects.new(prefix+key,data)
    for label,ids in groups.items():ob.vertex_groups.new(name=label).add(ids,1,'REPLACE')
    return ob
def keys(i,f):
    states,fov=scene(i,f)
    if f>=100:
        _,p,r,scale,_=states[0]
        states=[('Root',p,r,scale,None)]+[(MODELS[i]+'_'+k,A,A,ONE,'Root') for k in ('frame','action','mag') if MODELS[i]+'_'+k in library]
    return states,fov
kestrel();courier()
for i,name in enumerate(MODELS):
    prefix=name.title()+' '
    offset=i*102
    origin=(0,-230*i,0)
    coll=bpy.data.collections.new(prefix+'hero rig');s.collection.children.link(coll)
    root=bpy.data.objects.new(prefix+'Root',None)
    coll.objects.link(root)
    lens=bpy.data.cameras.new(prefix+'horizontal FOV')
    lens.sensor_width=36;lens.sensor_fit='HORIZONTAL'
    lens.clip_start=1
    cam=bpy.data.objects.new(prefix+'camera',lens)
    coll.objects.link(cam)
    cam.location=origin
    cam.rotation_euler=Vector((1,0,0)).to_track_quat('-Z','Y').to_euler()
    if i==0:s.camera=cam
    marker=s.timeline_markers.new(prefix+'hip',frame=offset+1)
    marker.camera=cam
    for f,tag in [(13,'sights'),(17,'recoil'),(41,'reload'),(79,'sprint'),(90,'spell'),(101,'bench')]:
        s.timeline_markers.new(prefix+tag,frame=f+offset)
    frames=[keys(i,f) for f in range(1,103)]
    obs={'Root':root}
    for items,_ in frames:
        for key,p,r,scale,parent in items:
            if key in obs:continue
            ob=mesh(key)
            coll.objects.link(ob)
            if parent:ob.parent=root
            obs[key]=ob
    for f,(items,fov) in enumerate(frames,offset+1):
        lens.lens=18/math.tan(radians(.5*fov))
        lens.keyframe_insert('lens',frame=f)
        for key,ob in obs.items():
            ob.scale=A
        for key,p,r,scale,parent in items:
            ob=obs[key]
            ob.location=add(mirror(p),A if parent else origin)
            ob.rotation_euler=(radians(r[2]),-radians(r[0]),-radians(r[1]))
            ob.scale=scale
            ob.keyframe_insert('location',frame=f)
            ob.keyframe_insert('rotation_euler',frame=f)
        for key,ob in obs.items():
            ob.keyframe_insert('scale',frame=f)
    for key,ob in obs.items():
        if key!='Root':ob['role']=key
s.frame_set(1)
for a in bpy.context.screen.areas:
    if a.type=='VIEW_3D':
        a.spaces.active.region_3d.view_perspective='CAMERA'
        a.spaces.active.shading.color_type='MATERIAL'
        a.spaces.active.overlay.show_overlays=False
        a.spaces.active.clip_end=2000
bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Receiver.blend'),compress=True)
