"""Create an editable trophy collection from the same meshes as the icon renderer."""
import sys,bpy
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from RelicStudio import *
from CarillonStudio import init,collection,partmesh,aim
s=init()
gal=collection(s,'Relic cabinet')
for i in range(14):
    trophy(i)
    o=partmesh(0,names[i],None,gal,models[names[i]])
    o.location=(0,120*(i%7-3),120*(.5-i//7))
    del o['source']
    o['icon']='Relic%d.png'%(i+1)
    for slot in o.data.materials:
        if slot.name.split(' / ')[-1].lower() in ('note','jade','sun'):
            slot.name=names[i]+' / '+slot.name.split(' / ')[-1]
    assert not o.data.validate()
canvas=bpy.data.cameras.new('Display')
camera=bpy.data.objects.new('Display',canvas)
gal.objects.link(camera)
aim(camera,(666,0,0),(0,0,0))
s.camera=camera
canvas.type='ORTHO';canvas.ortho_scale=860;canvas.clip_end=2000
s.render.resolution_x=1920;s.render.resolution_y=640
for i,p in enumerate([(420,270,270),(340,-320,245)]):
    light=bpy.data.lights.new('Portrait','AREA');light.size=450
    light.energy=8800000;light.color=[(1,.84,.65),(.58,.8,1)][i]
    o=bpy.data.objects.new(light.name,light);gal.objects.link(o);aim(o,p,(0,0,0))
for screen in bpy.data.screens:
    for a in screen.areas:
        if a.type=='VIEW_3D':
            v=a.spaces.active;v.clip_end=4000;v.region_3d.view_distance=740
            v.region_3d.view_rotation=camera.rotation_euler.to_quaternion()
            v.shading.color_type='MATERIAL';v.overlay.show_floor=False
bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'RelicGallery.blend'),compress=True)
bpy.ops.wm.open_mainfile(filepath=str(HERE/'RelicGallery.blend'))
assert len([o for o in bpy.context.scene.objects if o.type=='MESH'])==14
