"""Render the in-game transparent attachment sheet from the fitted 3D modules.
blender -b -t 2 --factory-startup -P Art/WorkshopStudio.py -- --render
"""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT))
import bpy
from math import radians
from mathutils import Vector,Quaternion
from WorkshopForge import STATIONS,NAMES,key,assemble
from TackleForge import build,KEYS
COLORS='ff312e ffc647 5affd5 85aae9 f5f0e2 ff6934 74cdff cf84ff'.split()
def linear(c):
    return c/255/12.92 if c<11 else ((c/255+.055)/1.055)**2.4
def tint(obj,t):
    dye=[linear(v) for v in bytes.fromhex(COLORS[t-1])]
    for i,m in enumerate(KEYS):
        if m not in ('signal','shell','shade'):continue
        mat=obj.data.materials[i].copy()
        obj.data.materials[i]=mat
        mat.name='Kit %d %s'%(t,m)
        if m=='signal':color=dye+[1.]
        elif m=='shell':color=[dye[j]*.38+(.036,.049,.073)[j] for j in range(3)]+[1.]
        elif t>=6:color=[dye[j]*.16+(.017,.023,.041)[j] for j in range(3)]+[1.]
        else:continue
        mat.diffuse_color=color
        bs=mat.node_tree.nodes.get('Principled BSDF')
        bs.inputs['Base Color'].default_value=color
        if m=='signal':
            bs.inputs['Emission Color'].default_value=color
            bs.inputs['Emission Strength'].default_value=1.91
def light(scene,label,position,color,energy,size):
    data=bpy.data.lights.new(label,'AREA')
    data.color=color;data.energy=energy*24*24
    data.shape='RECTANGLE';data.size=24*size;data.size_y=24*size*.67
    ob=bpy.data.objects.new(label,data)
    scene.collection.objects.link(ob)
    ob.location=Vector(position)*24
    ob.rotation_euler=ob.location.to_track_quat('Z','Y').to_euler()
def main():
    assemble()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    scene=bpy.context.scene;scene.name='Gunsmith 8 x 6'
    scene.render.resolution_x=2400;scene.render.resolution_y=960;scene.render.resolution_percentage=100
    scene.render.engine='CYCLES';scene.cycles.device='CPU';scene.cycles.samples=12
    scene.cycles.max_bounces=2;scene.cycles.use_denoising=True
    scene.render.threads_mode='FIXED';scene.render.threads=2
    scene.render.film_transparent=True;scene.render.image_settings.file_format='PNG'
    scene.render.image_settings.color_mode='RGBA';scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.world=bpy.data.worlds.new('Sea haze');scene.world.color=(.34,.40,.48)
    data=bpy.data.cameras.new('Module grid')
    data.type='ORTHO';data.ortho_scale=24.
    cam=bpy.data.objects.new('Gunsmith',data)
    scene.collection.objects.link(cam);scene.camera=cam
    cam.location=Vector((0,-35,0));rot=cam.location.to_track_quat('Z','Y')
    cam.rotation_euler=rot.to_euler()
    light(scene,'Key',(-.51,-.84,.63),(1,.92,.80),12.,1.13)
    light(scene,'Horizon',(.76,-.57,-.44),(.61,.81,1),8.9,.94)
    light(scene,'Rim',(.06,.43,.63),(.73,.89,1),13.,.86)
    light(scene,'Glint',(-.41,.31,-.52),(1,.63,.34),6.2,.67)
    for s,slot in enumerate(STATIONS):
        for t in range(1,9):
            name=key(s,t)
            obj=build(scene,name);obj.name=NAMES[s][t-1]
            tint(obj,t)
            obj['station']=slot;obj['part_id']=t;obj['module']=name
            eye=Vector((.44 if s in (0,1,5) else -.31,-1,.26)).normalized()
            rot0=eye.to_track_quat('Z','Y')@Quaternion((0,0,1),radians(-8 if s in (0,1,5) else -3))
            q=rot@rot0.inverted()
            obj.rotation_mode='QUATERNION';obj.rotation_quaternion=q
            points=[q@v.co for v in obj.data.vertices]
            lo=Vector(tuple(min(p[d] for p in points) for d in range(3)))
            hi=Vector(tuple(max(p[d] for p in points) for d in range(3)))
            center=(lo+hi)*.5
            k=min(2.67/(hi.x-lo.x),1.41/(hi.z-lo.z))
            obj.scale=(k,)*3
            obj.location=Vector(((t-4.5)*3,0,(2.5-s)*1.6))-k*center
            obj['centimeters_per_unit']=1/k
    # Same slot and selection as the vertical grip. Keep this chassis-specific
    # alternate in the editable source but out of the portrait atlas.
    alternate=build(scene,'fit_grip_sleeve')
    alternate.name='Vertical / integral handle adapter'
    tint(alternate,3)
    alternate['station']='grip';alternate['part_id']=3;alternate['module']='fit_grip_sleeve'
    alternate['centimeters_per_unit']=1.
    alternate.hide_render=True;alternate.hide_set(True)
    scene.render.filepath=str(ROOT.parent/'Content'/'Portraits'/'Fittings.png')
    if '--render' in sys.argv:bpy.ops.render.render(write_still=True)
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            area.spaces.active.region_3d.view_perspective='CAMERA'
            area.spaces.active.overlay.show_overlays=False
            area.spaces.active.shading.color_type='MATERIAL'
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'WorkshopFittings.blend'),compress=True)
if __name__=='__main__':main()
