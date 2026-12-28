"""Run with Blender 5.3 in background mode, factory settings and one thread.
The sight meshes share one master for each design. Socket fits animate from
hip to aim and then to the second zoom. No video or Cycles render required.
"""
from pathlib import Path
import os,sys,math
sys.dont_write_bytecode=True
for name in ('OMP_NUM_THREADS','OPENBLAS_NUM_THREADS','MKL_NUM_THREADS','NUMEXPR_NUM_THREADS'):os.environ[name]='1'
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy
from mathutils import Vector
import OculusGlass as glass
from OculusData import rows,layout,asset,art,hip,aimed,fov
from OculusTrim import select
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.render.engine='CYCLES'
scene.cycles.device='CPU'
scene.cycles.samples=8
scene.render.threads_mode='FIXED'
scene.render.threads=1
scene.render.resolution_x=1408
scene.render.resolution_y=792
scene.render.resolution_percentage=100
scene.render.fps=24
scene.frame_start=1
scene.frame_end=216
scene.world=bpy.data.worlds.new('Harbor daylight')
scene.world.color=(.31,.42,.49)
bpy.context.preferences.filepaths.save_version=0
def group(n):
    result=bpy.data.collections.new(n)
    scene.collection.children.link(result)
    return result
def thing(collection,name,data=None,parent=None):
    ob=bpy.data.objects.new(name,data)
    collection.objects.link(ob)
    if parent:ob.parent=parent
    return ob
def pigment(hexcolor):
    name='Coat '+hexcolor
    if name in bpy.data.materials:return bpy.data.materials[name]
    c=tuple((x/255.)**2.2 for x in bytes.fromhex(hexcolor))+(1.,)
    m=bpy.data.materials.new(name)
    m.diffuse_color=c
    m.use_nodes=True
    n=m.node_tree.nodes.get('Principled BSDF')
    if n:
        n.inputs['Base Color'].default_value=c
        n.inputs['Metallic'].default_value=.65
        n.inputs['Roughness'].default_value=.34
        if hexcolor in [glass.palette[s]for s in glass.signals]:
            n.inputs['Emission Color'].default_value=c
            n.inputs['Emission Strength'].default_value=1.7
    return m
def native(name,palette,panels):
    p=bpy.data.meshes.new(name)
    pool={};faces=[];slots=[]
    for m,points in panels:
        faces.append([pool.setdefault(tuple(v),len(pool)) for v in points])
        slots.append(m)
    p.from_pydata(list(pool.keys()),[],faces)
    for col in palette:p.materials.append(pigment(col))
    p.polygons.foreach_set('material_index',slots)
    p.update()
    assert len(p.polygons)==len(slots)
    return p
def receiver(index):
    a,removed,_=select(index)
    slots={};tri=[]
    for f in a[~removed]:
        m=bytes(int(c) for c in f[:3]).hex()
        tri.append((slots.setdefault(m,len(slots)),(f[3:6],f[9:12],f[6:9])))
    return native('Reference '+rows[index][0],slots.keys(),tri)
def target(o,look):
    o.rotation_euler=(Vector(look)-o.location).to_track_quat('-Z','Y').to_euler()
def key(ob,pr,frame):ob.keyframe_insert(data_path=pr,frame=frame)
assembly=glass.build()
models={n:native('optic_'+n,glass.palette,p) for n,p in assembly.items()}
stage=group('Stage and cameras')
cameras=[]
for position,(index,title) in enumerate(((1,'Quay'),(0,'Beacon'),(5,'Zenith'))):
    name,x,z,top,width,kind,fits=rows[index]
    assert position==kind
    start=position*72+1
    bay=position*265
    rig=group('%02d  %s   •   %s'%(position+1,title,name))
    anchor=thing(rig,'Receiver motion   •   '+title)
    anchor.scale=(1,-1,1)
    anchor.empty_display_size=3.
    thing(rig,'Fit reference   •   '+name,receiver(index),anchor)
    for stem,t,s in layout(index):
        o=thing(rig,title+'   •   '+stem,models[stem.removeprefix('optic_')],anchor)
        o.location=t
        o.scale=s
    camera=bpy.data.cameras.new('Through '+title)
    camera.clip_start=.1
    camera.clip_end=600.
    lens=thing(stage,title+' eye',camera)
    lens.location=(0,bay,0)
    target(lens,(100,bay,0))
    cameras.append(lens)
    for tick,a,zoom in ((0,0,1.),(7,0,1.),(24,1,1.),(36,1,1.),(46,1,(1.25,1.45,1.65)[position]),(68,1,(1.25,1.45,1.65)[position])):
        px,py,pz=[(1-a)*u+a*v for u,v in zip(hip(index),aimed(index))]
        anchor.location=(px,bay-py,pz)
        anchor.rotation_euler=(0,0,math.radians(4*(1-a)))
        key(anchor,'location',start+tick)
        key(anchor,'rotation_euler',start+tick)
        camera.lens=camera.sensor_width*zoom*.5/math.tan(math.radians(.5*(94*(1-a)+a*fov(index))))
        key(camera,'lens',start+tick)
    marker=scene.timeline_markers.new(title+'   •   carry',frame=start)
    marker.camera=lens
    scene.timeline_markers.new(title+'   •   aim',frame=start+24)
    scene.timeline_markers.new(title+'   •   magnifier',frame=start+46)
    for j,(x,y,h,color)in enumerate(((16,-42,60,(1.,.79,.57)),(74,26,44,(.43,.78,1.)))):
        d=bpy.data.lights.new(title+' strip '+str(j),'AREA')
        d.energy=39000.
        d.shape='RECTANGLE'
        d.size=45.
        d.size_y=12.
        d.color=color
        light=thing(stage,d.name,d)
        light.location=(x,y+bay,h)
        target(light,(42,bay,0))
scene.camera=cameras[0]
scene.frame_set(98)
for area in bpy.context.screen.areas if bpy.context.screen else ():
    if area.type=='VIEW_3D':
        area.spaces.active.region_3d.view_perspective='CAMERA'
        area.spaces.active.shading.color_type='MATERIAL'
        area.spaces.active.overlay.show_overlays=False
path=art/'OculusStudio.blend'
bpy.ops.wm.save_as_mainfile(filepath=str(path),compress=True)
bpy.ops.wm.open_mainfile(filepath=str(path),load_ui=False)
for n,panels in assembly.items():
    mesh=bpy.data.meshes['optic_'+n]
    assert len(mesh.polygons)==len(panels)
    for poly,(m,q)in zip(mesh.polygons,panels):
        assert poly.material_index==m and len(poly.vertices)==len(q)
        for k,vi in enumerate(poly.vertices):
            assert (mesh.vertices[vi].co-Vector(q[k])).length<.000002
    print('Verified editable polygons',n,len(panels))
scene=bpy.context.scene
for i,title in enumerate(('Quay','Beacon','Zenith')):
    scene.frame_set(i*72+48)
    mount=bpy.data.objects[title+'   •   optic_'+title.lower()]
    center=scene.camera.matrix_world.inverted()@mount.matrix_world.translation
    assert math.hypot(center.x,center.y)<.0001 and center.z<-20
print('OculusStudio native re-open and registration passed')

