"""Fluxfall • Gunsmith optical bench. Blender 5.3, centimeter scale.
blender -b --factory-startup -t 2 --python-exit-code 1 -P Art/LensGallery.py
Optional -- --preview makes a gallery still in Saved/QACompanions13.
Optional -- --proof renders the driver-facing view at both zoom stops.
"""
from pathlib import Path
import sys
from math import radians,sin,cos,pi
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
import bpy
from mathutils import Vector
import LensMill as L
import OculusGlass as G

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
if hasattr(bpy.context.preferences.filepaths,'file_preview_type'):
    bpy.context.preferences.filepaths.file_preview_type='NONE'
scene=bpy.context.scene
scene.name='Gunsmith • optical bench'
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.render.fps=60
scene.frame_start=1
scene.frame_end=181
scene.render.engine='CYCLES'
scene.cycles.samples=16
scene.cycles.use_denoising=True
scene.render.resolution_x=1600
scene.render.resolution_y=900
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG'
scene.view_settings.view_transform='AgX'
scene.view_settings.exposure=.32
scene.world=bpy.data.worlds.new('Workshop')
scene.world.color=(.013,.024,.041)
if scene.world.node_tree:
    bg=scene.world.node_tree.nodes.get('Background')
    if bg:bg.inputs['Color'].default_value=(.013,.024,.041,1)
def section(name):
    c=bpy.data.collections.new(name)
    scene.collection.children.link(c)
    return c
def item(name,c,data=None):
    o=bpy.data.objects.new(name,data)
    c.objects.link(o)
    return o
names=('Open iron','Reflex','Dot','Scout','Rangefinder','Night prism','Marksman','Sniper')
powers=((1.05,1.45),(1.25,1.85),(1.4,2.3),(1.8,3.4),(2.1,4.5),(1.6,3.2),(2.6,5.5),(3.5,8))
stage=section('Lighting')
inks={}
def pigment(id):
    if id in inks:return inks[id]
    dye=tuple((v/255)**2.2 for v in bytes.fromhex(G.palette[id]))+(1.,)
    m=bpy.data.materials.new('Optical coating '+G.palette[id])
    m.diffuse_color=dye
    node=m.node_tree.nodes.get('Principled BSDF')
    node.inputs['Base Color'].default_value=dye
    node.inputs['Roughness'].default_value=.29 if id!=G.gasket else .67
    node.inputs['Metallic'].default_value=.09 if id in (G.gasket,G.black) else .81
    node.inputs['Coat Weight'].default_value=.11
    if id in G.signals:
        node.inputs['Emission Color'].default_value=dye
        node.inputs['Emission Strength'].default_value=3.1
    inks[id]=m
    return m
def mesh(name,panels):
    data=bpy.data.meshes.new(name)
    vertices={};faces=[];tags=[];colors=[]
    for mat,points in panels:
        faces.append(tuple(vertices.setdefault(p,len(vertices)) for p in points))
        if mat not in colors:colors.append(mat)
        tags.append(colors.index(mat))
    data.from_pydata(list(vertices),[],faces)
    assert not data.validate(verbose=True)
    for dye in colors:data.materials.append(pigment(dye))
    for polygon,mat in zip(data.polygons,tags):polygon.material_index=mat
    data.update()
    return data

G.shoe()
shoe=mesh('optic_shoe',G.tools['shoe'])
for i,(key,panels) in enumerate(L.build().items()):
    home=section(f'{i+1:02}    {names[i]}')
    root=item('Pivot • '+names[i],home)
    root.location=(0,(1.5-i%4)*13,(.5-i//4)*12+.5)
    root['near']=powers[i][0]
    root['far']=powers[i][1]
    cut,travel=L.partition[key]
    barrel=item('optic_'+key,home,mesh('optic_'+key,panels[:cut]))
    barrel.parent=root
    barrel['runtime']='Content/Models/optic_'+key+'.tri'
    needle=item('Index • '+names[i],home,mesh(key+' power index',panels[cut:]))
    needle.parent=root
    needle['travel']=travel
    foot=item('Saddle • '+names[i],home,shoe)
    foot.parent=root
    foot.location=(0,0,-4.806)
    foot.scale=(1.,1.,1.5)
    for frame in range(1,182,3):
        t=(frame-1)/180
        a=2*pi*t
        root.rotation_euler=(0,radians(-14*sin(a)),radians((32+i%3*3)*sin(a)))
        root.keyframe_insert(data_path='rotation_euler',frame=frame)
        # UE roll about X is clockwise, so reverse that sign in Blender.
        v=travel*(1.-cos(a))*.5
        if travel>0:
            needle.location.z=v
            needle.keyframe_insert(data_path='location',index=2,frame=frame)
        else:
            needle.rotation_euler.x=-radians(v)
            needle.keyframe_insert(data_path='rotation_euler',index=0,frame=frame)
scene.timeline_markers.new('Clear aperture',frame=1)
scene.timeline_markers.new('Near cheek',frame=46)
scene.timeline_markers.new('High power',frame=91)
scene.timeline_markers.new('Far cheek',frame=136)
def aim(o):
    o.rotation_euler=(-o.location).to_track_quat('-Z','Y').to_euler()
def lamp(name,at,watts,width,color):
    l=bpy.data.lights.new(name,'AREA')
    l.shape='DISK';l.size=width;l.energy=watts;l.color=color
    o=item(name,stage,l);o.location=at;aim(o)
lamp('Cold card',(-21,15,42),34000,30,(.75,.89,1))
lamp('Bronze key',(-33,-18,3),25300,24,(1,.83,.67))
lamp('Edge light',(24,0,20),41000,36,(.64,.78,1))
lamp('Fill',(-3,30,-15),10700,35,(.55,.88,1))
lens=bpy.data.cameras.new('Optical bench')
lens.type='ORTHO';lens.ortho_scale=54;lens.clip_end=2000
camera=item('Optical bench',stage,lens)
camera.location=(-120,0,0);aim(camera)
scene.camera=camera
scene.frame_set(28)
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            view=area.spaces.active
            view.clip_end=5000
            view.overlay.show_overlays=False
            view.shading.color_type='MATERIAL'
            view.region_3d.view_perspective='CAMERA'
out=here/'LensGallery.blend'
bpy.ops.wm.save_as_mainfile(filepath=str(out),compress=True)
bpy.ops.wm.open_mainfile(filepath=str(out))
for tag,panels in L.build().items():
    o=bpy.data.objects['optic_'+tag]
    cut,travel=L.partition[tag]
    dial=bpy.data.objects['Index • '+names[L.labels.index(tag)]]
    assert o.parent and o.parent.animation_data.action and len(o.data.polygons)==cut
    assert dial.parent==o.parent and dial.animation_data.action and len(dial.data.polygons)==len(panels)-cut
if '--preview' in sys.argv:
    scene=bpy.context.scene
    scene.render.filepath=str(here.parent/'Saved'/'QACompanions13'/'LensGallery.png')
    scene.cycles.samples=6
    bpy.ops.render.render(write_still=True)
if '--proof' in sys.argv:
    # A disposable low/high proof. Mirror yaw to match Unreal's +Y right.
    # Read transforms from the reopened source instead of recomputing them.
    scene=bpy.context.scene
    originals=[o for o in scene.objects if o.type=='MESH']
    for obj in originals:obj.hide_render=True
    for state,frame in enumerate((1,91)):
        scene.frame_set(frame)
        for i,tag in enumerate(L.labels):
            mount=bpy.data.objects.new(f'{tag} {state}',None)
            scene.collection.objects.link(mount)
            mount.location=(0.,(1.5-2*(i%2)-state)*10,(1.5-i//2)*9.4+.6)
            mount.scale=(1.,-1.,1.)
            for label in ('optic_'+tag,'Index • '+names[i]):
                mesh=bpy.data.objects[label]
                copy=bpy.data.objects.new(f'{label} {state}',mesh.data)
                scene.collection.objects.link(copy)
                copy.parent=mount;copy.matrix_local=mesh.matrix_local.copy()
    scene.camera.data.ortho_scale=40
    scene.render.filepath=str(here.parent/'Saved'/'QACompanions13'/'LensPower.png')
    scene.render.resolution_x=1880;scene.render.resolution_y=1768
    scene.cycles.device='CPU';scene.cycles.samples=8
    bpy.ops.render.render(write_still=True)
