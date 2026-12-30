"""Blender 5.3. Model 288 cast emblems and 18 rotating aperture mechanisms.
Run CallingGlyphRelief.py first. Each power mixes its own enamel center with the
shared mechanism of its form. Geometry is exported in centimeters.
"""
import bpy,json
from pathlib import Path
from mathutils import Vector
ART=Path(__file__).resolve().parent
QA=ART.parent/'Saved/Release13/Insignia'
MODELS=ART.parent/'Content/Models'
data=json.loads((QA/'GlyphRelief.json').read_text(encoding='utf8'))
assert len(data)==306

bpy.ops.wm.read_factory_settings(use_empty=True)
MODELS.mkdir(parents=True,exist_ok=True)
bpy.context.preferences.filepaths.save_version=0
bpy.context.preferences.filepaths.file_preview_type='NONE'
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.unit_settings.length_unit='CENTIMETERS'
surfaces={}
def make_material(c,tag):
    key=tuple(c)
    if key in surfaces:return surfaces[key]
    glass=key==(255,53,92)
    m=bpy.data.materials.new('Flux cast lamp' if glass else tag)
    m['rgb']=list(c)
    m.diffuse_color=[(x/255.)**2.2 for x in ((88,229,255) if glass else c)]+[1.]
    m.metallic=.45 if glass else .53
    m.roughness=.23 if glass else .35
    surfaces[key]=m
    return m
def number(v):
    s=f'{v:.3f}'.rstrip('0').rstrip('.')
    return '0' if s=='-0' else s
def make_asset(row,index):
    name=row['name']
    ring=index>=288
    key=row['key']
    mats=[make_material(c,f'Glass and metal {name} {j}')for j,c in enumerate(row['palette'])]
    group=bpy.data.collections.new(f'{key}    {name}')
    scene.collection.children.link(group)
    vertices=[];faces=[];colors=[]
    for points,triangles in row['plates']:
        start=len(vertices)
        # Per-face material assignments preserve every enamel relief's dark
        # sidewalls. Reflect Y and reverse winding for Blender's camera.
        vertices.extend((x,-y,z)for x,y,z in points)
        for k,a,b,c in triangles:
            colors.append(k)
            faces.append((start+c,start+b,start+a))
    mesh=bpy.data.meshes.new(key)
    mesh.from_pydata(vertices,[],faces)
    for mat in mats:mesh.materials.append(mat)
    for p,c in zip(mesh.polygons,colors):p.material_index=c
    mesh.validate(verbose=False);mesh.update()
    obj=bpy.data.objects.new(name,mesh)
    group.objects.link(obj)
    obj['fluxfall']=key
    pos=index
    obj.location=(0,(pos%18-8.5)*52,(8-pos//18)*52)
    lines=[]
    for face in mesh.polygons:
        rgb=tuple(mesh.materials[face.material_index]['rgb'])
        coords=[]
        for n in face.vertices:
            q=mesh.vertices[n].co
            coords.append([number(v)for v in (q.x,-q.y,q.z)])
        a,b,c=[Vector(tuple(float(v)for v in p))for p in coords]
        if (c-a).cross(b-a).length<.00015:continue
        lines.append('%d %d %d '%rgb+' '.join(s for p in coords for s in p))
    assert 0<len(lines)<5400
    (MODELS/(key+'.tri')).write_text('\n'.join(lines)+'\n',encoding='ascii',newline='\n')
    return obj,group

assets=[make_asset(row,i)for i,row in enumerate(data)]
import csv
with (ART.parent/'Rounds/CallingArts.tsv').open(encoding='utf-8-sig',newline='') as f:
    rows=list(csv.DictReader(f,delimiter='\t'))
for i,row in enumerate(rows):
    j=next(j for j in range(288,306) if data[j]['name']==row['form'])
    inner,g=assets[i]
    ring=bpy.data.objects.new(row['name']+' • '+row['form'],assets[j][0].data)
    g.objects.link(ring)
    ring.location=inner.location
    ring['source']=data[j]['key']
    for at,r in [(1,0),(70,3.14159265),(140,6.2831853)]:
        ring.rotation_euler.x=r
        ring.keyframe_insert(data_path='rotation_euler',frame=at,index=0)
scene.frame_start=1;scene.frame_end=140;scene.frame_set(1)
scene.render.engine='BLENDER_WORKBENCH'
scene.render.resolution_x=2340
scene.render.resolution_y=2210
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG'
scene.render.film_transparent=False
scene.world=bpy.data.worlds.new('Meridian')
scene.world.color=(.003,.006,.012)
sh=scene.display.shading
sh.light='STUDIO';sh.studio_light='paint.sl';sh.color_type='MATERIAL'
sh.show_cavity=True;sh.cavity_type='BOTH';sh.show_shadows=True
sh.show_object_outline=False;sh.show_specular_highlight=True;sh.background_type='WORLD'
scene.view_settings.view_transform='Standard'
scene.view_settings.exposure=.99
cam=bpy.data.objects.new('Atelier',bpy.data.cameras.new('Atelier'))
scene.collection.objects.link(cam)
scene.camera=cam
cam.location=(595,-15,8)
cam.rotation_euler=(-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.type='ORTHO';cam.data.ortho_scale=948;cam.data.clip_end=1500
scene.render.filepath='//../Saved/Release13/Insignia/CallingGlyphs3D.png'
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            view=area.spaces.active
            view.clip_end=1000
            view.region_3d.view_perspective='CAMERA'
            view.shading.color_type='MATERIAL'
            view.overlay.show_overlays=False
bpy.context.view_layer.update()
bpy.ops.wm.save_as_mainfile(filepath=str(ART/'CallingGlyphs.blend'),compress=True)
bpy.ops.render.render(write_still=True)
print('Aperture studio exported 306 parts and 288 linked animations')
