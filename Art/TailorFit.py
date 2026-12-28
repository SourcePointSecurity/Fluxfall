"""Tailor fitting sheet. Blender in background mode after the main kit is exported."""
from mathutils import Vector
from pathlib import Path
from math import radians
import bpy
HERE=Path(__file__).resolve().parent
D=HERE.parent/'Content'/'Models'
DK=D if (D/'deck_vega.tri').exists() else HERE.parents[2]/'Sightline'/'Runtime'/'Content'/'Models'
bpy.ops.wm.read_factory_settings(use_empty=True)
s=bpy.context.scene
s.world=bpy.data.worlds.new('Drydock')
s.world.color=(.017,.032,.049)
s.render.engine='BLENDER_WORKBENCH'
s.render.resolution_percentage=100
s.render.resolution_x=2432
s.render.resolution_y=1068
s.render.image_settings.file_format='PNG'
sh=s.display.shading
sh.light='STUDIO'
sh.color_type='MATERIAL'
sh.show_cavity=True
sh.cavity_type='BOTH'
sh.show_shadows=True
sh.show_object_outline=False
sh.show_specular_highlight=True
sh.background_type='WORLD'
s.view_settings.view_transform='Standard'
cam=bpy.data.objects.new('Cut sheet',bpy.data.cameras.new('Fitting room'))
s.collection.objects.link(cam)
s.camera=cam
cam.location=(1000,0,113)
cam.rotation_euler=(Vector((0,0,-4))-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.type='ORTHO'
cam.data.ortho_scale=748
cam.data.clip_end=2200
from functools import lru_cache
@lru_cache(None)
def material(rgb):
    m=bpy.data.materials.new('RGB'+str(rgb))
    m.diffuse_color=tuple((v/255.)**2.2 for v in rgb)+(1.,)
    return m
@lru_cache(None)
def read(path):
    pts=[]
    faces=[]
    cols=[]
    colors={}
    for row in path.read_text().splitlines():
        words=row.split()
        rgb=tuple(map(int,words[:3]))
        cols.append(colors.setdefault(rgb,len(colors)))
        x=len(pts)
        faces.append((x,x+2,x+1))
        pts.extend(tuple(map(float,words[j:j+3])) for j in range(3,12,3))
    m=bpy.data.meshes.new(path.stem)
    m.from_pydata(pts,[],faces)
    for c in colors:m.materials.append(material(c))
    m.polygons.foreach_set("material_index",cols)
    return m
pilots=sorted(DK.glob('deck_*.tri'))
for i in range(12):
    for row in range(2):
        idx=i+12*row
        base=pilots[(idx+row*3)%len(pilots)]
        p=bpy.data.objects.new(base.stem,read(base));s.collection.objects.link(p)
        p.location=(0,(idx%6-2.5)*119,69-138*(i//6))
        p.rotation_euler.z=radians([-17,17,-31,30,-5,-24,39,-51,5,-14,22,-10][i])
        m=bpy.data.objects.new('test',read(D/('plate%d.tri'%(1+i%6))));s.collection.objects.link(m)
        m.parent=p
        m.location=(5.5,0,-26)
        m.scale=(1,1,1)
        p.hide_render=m.hide_render=bool(row)
s.render.filepath=str(HERE/'TailorFit.png')
bpy.ops.render.render(write_still=True)

