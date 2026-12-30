"""Blender 5.3. Editable class pin collection and clockwise Fluxfall meshes.

Run Art/CallingPins.py first. No external scenes or external libraries needed.
"""
import bpy,bmesh
import json,math,sys
from pathlib import Path
from mathutils import Matrix,Vector

sys.dont_write_bytecode=True
ART=Path(__file__).resolve().parent
QA=ART.parent/'Saved/Release13/Insignia'
OUTPUT=ART.parent/'Content/Models'
DATA=json.loads((QA/'Relief.json').read_text(encoding='utf-8'))
assert len(DATA)==96

bpy.ops.wm.read_factory_settings(use_empty=True)
OUTPUT.mkdir(parents=True,exist_ok=True)
bpy.context.preferences.filepaths.save_version=0
bpy.context.preferences.filepaths.file_preview_type='NONE'
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.unit_settings.length_unit='CENTIMETERS'
roster=[]
registry={}
def finish(c,label,metal=.38,rough=.3):
    key=tuple(c)
    if key in registry:return registry[key]
    m=bpy.data.materials.new(label)
    m['rgb']=list(c)
    m.diffuse_color=[(k/255.)**2.2 for k in c]+[1.]
    m.metallic=metal
    m.roughness=rough
    registry[key]=m
    return m
seal=finish((11,21,37),'Deep graphite',.16,.49)
frame=finish((63,84,101),'Milled nickel',.72,.27)
metal=finish((235,175,82),'Burnished bronze',.74,.23)
white=finish((247,229,192),'Polished ceramic',.1,.26)
pilot=finish((93,231,245),'Optical stud',.1,.29)
def start(key,title,location):
    global group,pivot
    group=bpy.data.collections.new(title)
    scene.collection.children.link(group)
    pivot=bpy.data.objects.new(key,None)
    group.objects.link(pivot)
    pivot.location=location
    pivot.empty_display_type='CIRCLE'
    pivot.empty_display_size=1.4
    roster.append((key,group,pivot))
def object_for(mesh,materials,label,origin):
    item=bpy.data.objects.new(label,mesh)
    group.objects.link(item)
    item.parent=pivot
    item.location=origin
    for m in materials:mesh.materials.append(m)
    return item
def build(bm,label,m,location):
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    geo=bpy.data.meshes.new(label)
    bm.to_mesh(geo);bm.free();geo.update()
    return object_for(geo,[m],label,location)
def disk(name,m,x,radius,depth,at=(0,0),radius2=None,sides=32):
    bm=bmesh.new()
    bmesh.ops.create_cone(bm,cap_ends=True,cap_tris=False,segments=sides,
            radius1=radius,radius2=radius if radius2 is None else radius2,depth=depth)
    bmesh.ops.rotate(bm,verts=list(bm.verts),matrix=Matrix.Rotation(math.pi/2,3,'Y'),cent=(0,0,0))
    return build(bm,name,m,(x,*at))
def box(name,m,pos,size,bevel=.08):
    bm=bmesh.new()
    bmesh.ops.create_cube(bm,size=1)
    for p in bm.verts:
        for i,d in enumerate(size):p.co[i]*=d
    if bevel:
        bmesh.ops.bevel(bm,geom=list(bm.edges),offset=bevel,segments=1,affect='EDGES')
    return build(bm,name,m,pos)
def relief(vertices,faces,palette):
    geo=bpy.data.meshes.new('Enamel seat')
    # Face the Blender camera. Preserve the artist's left and right again when
    # exporting into the left-handed runtime frame.
    points=[(x,-y,z) for x,y,z in vertices]
    geo.from_pydata(points,[],[r[:0:-1] for r in faces])
    obj=object_for(geo,palette,'Cut enamel',(0,0,0))
    for poly,record in zip(geo.polygons,faces):poly.material_index=record[0]
    geo.validate(verbose=False);geo.update()
    return obj
for i,row in enumerate(DATA):
    key='calling%02d'%i
    start(key,' %02d   '%i+row['name'],(0,(i%12-5.5)*14.5,(3.8-i//12)*14.5))
    palette=[finish(c,row['name']+' '+str(j),.32 if j<6 else .62,.26) for j,c in enumerate(row['palette'])]
    # Socket extends into the existing operator dais. The first taper catches
    # the studio rim. The second encloses a thin class-colored ceramic gasket.
    box('Mount shoe',seal,(-3.12,0,-.9),(6.14,7.9,3.65),.31)
    disk('Undercut',frame,-.37,4.66,1.08,radius2=5.60)
    disk('Coin edge',metal,.235,5.62,.32,radius2=5.52)
    disk('Anodized rim',palette[4],.416,5.41,.138,radius2=5.25)
    disk('Face recess',frame,.544,5.17,.151,radius2=5.11)
    disk('Silk black',seal,.670,5.035,.164,radius2=4.985)
    for s in (-1,1):
        disk('Alignment stud',white,.769,.129,.063,(s*4.78,0),sides=8)
    for verts,faces in row['plates']:relief(verts,faces,palette)
for grade in (1,2,3):
    start('calling_crest%d'%grade,' Crest grade %d'%grade,(0,(grade-2)*14.5,-3.95*14.5))
    pivot.scale=(.45,.45,.45)
    for side in (-1,1):
        span=1.91*grade+1.56
        mid=4.6+span/2
        # Each tier is a new pair of chevrons with a luminous end cap.
        box('Crest foot',seal,(-3.18,side*mid,0),(5.66,span,3.35),.22)
        box('Crest alloy',frame,(-.23,side*mid,0),(.38,span,3.5),.13)
        for j in range(grade):
            y=side*(6.36+j*1.91)
            for d in (-1,1):
                obj=box('Rank stave',metal,(.14,y,d*.66),(.34,.88,1.75),.11)
                obj.rotation_euler.x=side*d*.46
        box('Rank seal',pilot,(.07,side*(4.6+span-.28),0),(.25,.18,1.77),.05)

bpy.context.view_layer.update()
for key,coll,root in roster:
    rows=[]
    for item in sorted(coll.objects,key=lambda o:o.name):
        if item.type!='MESH':continue
        geo=item.data
        geo.calc_loop_triangles()
        local=root.matrix_world.inverted()@item.matrix_world
        for tri in geo.loop_triangles:
            rgb=tuple(geo.materials[tri.material_index]['rgb'])
            p=[local@geo.vertices[v].co for v in tri.vertices]
            n=(p[1]-p[0]).cross(p[2]-p[0])
            if n.length<.00011:continue
            # The Y reflection already changes winding to UE's clockwise mode.
            values=[f'{v:.5f}' for q in p for v in (q.x,-q.y,q.z)]
            rows.append('%d %d %d '%rgb+' '.join(values))
    target=OUTPUT/(key+'.tri')
    target.write_text('\n'.join(rows)+'\n',encoding='ascii',newline='\n')
    print('Flux calling die',key,len(rows),'faces',flush=True)

scene.render.engine='BLENDER_WORKBENCH'
scene.render.resolution_x=2080
scene.render.resolution_y=1456
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG'
scene.render.film_transparent=False
scene.world=bpy.data.worlds.new('Harbor night')
scene.world.color=(.003,.006,.012)
sh=scene.display.shading
sh.light='STUDIO'
sh.studio_light='paint.sl'
sh.color_type='MATERIAL'
sh.show_cavity=True
sh.cavity_type='BOTH'
sh.show_shadows=True
sh.show_object_outline=False
sh.show_specular_highlight=True
sh.background_type='WORLD'
scene.view_settings.view_transform='Standard'
scene.view_settings.exposure=1.1
cam=bpy.data.objects.new('Calling medals',bpy.data.cameras.new('Calling medals'))
scene.collection.objects.link(cam)
scene.camera=cam
cam.location=(265,-13,13)
cam.rotation_euler=(-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.type='ORTHO'
cam.data.ortho_scale=188
cam.data.clip_end=1000
scene.render.filepath='//../Saved/Release13/Insignia/CallingPins.png'
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            view=area.spaces.active
            view.clip_end=1000
            view.region_3d.view_perspective='CAMERA'
            view.shading.color_type='MATERIAL'
            view.overlay.show_overlays=False
bpy.context.view_layer.update()
bpy.ops.wm.save_as_mainfile(filepath=str(ART/'CallingPins.blend'),compress=True)
bpy.ops.render.render(write_still=True)

