"""Original game crew to a reusable 3D operator display. Run in Blender 5.3.
Uses the project's four editable character scenes. Never changes their files.
"""
import bpy,sys,math
from pathlib import Path
from mathutils import Matrix,Vector
from collections import Counter
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
SRC=next(p/'Art' for p in HERE.parents if (p/'Art/Operators.blend').is_file())
OUT=HERE.parent/'Content/Models'
OUT.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.unit_settings.length_unit='CENTIMETERS'
roster=[]
for file,ids,suffix in [('Operators',['vega','moss','lux'],'_bust'),('Outriders',['flint','nyx','sol'],'_portrait'),
                        ('Pathfinders',['rook','iris'],'_portrait'),('HighlinePilots',['Tern','Briar'],'')]:
    expected=[x+suffix for x in ids]
    with bpy.data.libraries.load(str(SRC/(file+'.blend')),link=False) as (r,w):
        assert set(expected)<=set(r.collections),(expected,list(r.collections))
        w.collections=expected
    for item,coll in zip(ids,w.collections):
        coll.hide_render=False
        coll.hide_viewport=False
        scene.collection.children.link(coll)
        pivot=next(x for x in coll.objects if x.type=='EMPTY' and x.parent is None)
        i=len(roster)
        pivot.location=(0,112*(i-4.5),0)
        roster.append((item.lower(),pivot,coll))
bpy.context.view_layer.update()
import bmesh
from mathutils.bvhtree import BVHTree
from math import pi,cos,sin,radians
bpy.context.preferences.filepaths.save_version=0
# The carousel has a continuous mechanical base, a vehicle-grade battery
# cassette with a keyed lid and machined contacts on the helmet and pauldrons.
def enamel(name,code):
    m=bpy.data.materials.new(name)
    c=list(bytes.fromhex(code))
    m['rgb']=c
    m.diffuse_color=[(b/255)**2.2 for b in c]+[1]
    m.metallic=.61
    m.roughness=.28
    return m
frame=enamel('Manganese blue','182838')
steel=enamel('Edge nickel','7f9cad')
well=enamel('Seal','0b121f')
led=enamel('Telemetry','63e8ff')
brass=enamel('Sintered bronze','cf8d41')
palette=[enamel('Trim '+n,c) for (n,_,_),c in zip(roster,[
    'f69234','49cfad','a47cfa','d06132','c05693','e3b645','d85454','5db9e7','3fbcff','aaca69'])]
def built(g,m,pos,label,q=None):
    geo=bpy.data.meshes.new(label)
    bmesh.ops.recalc_face_normals(g,faces=list(g.faces))
    g.to_mesh(geo);g.free();geo.update()
    obj=bpy.data.objects.new(label,geo)
    coll.objects.link(obj)
    obj.parent=pivot
    obj.location=pos
    if q is not None:
        obj.rotation_mode='QUATERNION'
        obj.rotation_quaternion=q
    obj.data.materials.append(m)
    return obj
def block(m,pos,dims,bevel,label,q=None):
    bm=bmesh.new()
    bmesh.ops.create_cube(bm,size=1)
    for v in bm.verts:
        for j,d in enumerate(dims):v.co[j]*=d
    if bevel:
        bmesh.ops.bevel(bm,geom=list(bm.edges),offset=bevel,segments=1,affect='EDGES')
    return built(bm,m,pos,label,q)
def puck(m,pos,r,d,label,axis=Vector((0,0,1)),count=12,r2=None,wide=1):
    bm=bmesh.new()
    bmesh.ops.create_cone(bm,cap_ends=True,cap_tris=False,segments=count,radius1=r,radius2=r if r2 is None else r2,depth=d)
    if wide!=1:
        for v in bm.verts:v.co.y*=wide
    return built(bm,m,pos,label,axis.to_track_quat('Z','Y'))
for i,(hero,pivot,coll) in enumerate(roster):
    inv=pivot.matrix_world.inverted()
    vs=[];fs=[]
    for o in list(coll.objects):
        if o.type!='MESH':continue
        # Reuse the original material colors for a workbench proof.
        for m in o.data.materials:
            if m and 'rgb' in m:m.diffuse_color=[(c/255)**2.2 for c in m['rgb']]+[1]
        M=inv@o.matrix_world
        offset=len(vs)
        vs.extend(M@v.co for v in o.data.vertices)
        fs.extend(tuple(offset+j for j in f.vertices) for f in o.data.polygons)
    hull=BVHTree.FromPolygons(vs,fs,all_triangles=False,epsilon=.00005)
    team=palette[i]
    low=min(p.z for p in vs)
    # Ring datum under each torso. Outer contacts follow the machined taper.
    for z,d,r,r2,material in [(-6.65,1.7,29,28,frame),(-5.56,.56,27.5,27.5,team),
                            (-4.12,2.48,27,25,steel),(-2.75,.8,25,25,well),(-.48,4.4,25.2,21,frame)]:
        puck(material,(0,0,z),r,d,'Cradle',count=32,r2=r2,wide=1.22)
    for j in range(24):
        a=2*pi*j/24
        q=Matrix.Rotation(a,3,'Z').to_quaternion()
        block(led if j%6==0 else well,(26.08*cos(a),31.78*sin(a),-3.76),(2.62,2.7,1.24),.21,'Azimuth',q)
    block(well,(-18,0,25),(15,29,39),2.6,'Capacitance cage')
    block(frame,(-24,0,26),(7,26,36),2,'Service hatch')
    rear=Vector((-1,0,0))
    block(team,(-27.67,0,38),(1.25,19,3.44),.56,'Branch band')
    for j in range(6):
        block(steel if j==5 else well,(-27.65,0,13.5+j*3.65),(1.6,16,1.9),.56,'Radiator')
    for s in (-1,1):
        block(steel,(-21,s*15,26),(9,6,34),1.6,'Catch rail')
        block(well,(-22,s*16,26),(10,5,27),1.6,'Ceramic insulator')
        for z in (17,22,27,32):
            block(led if z==32 or (i+z)%4==0 else team,(-27.18,s*16,z),(1.4,2.65,2.76),.31,'Charge state')
        # Find the outside of the actual shell, including each unique pauldron.
        # Slight embed and hex sockets keep the ornaments attached in profile.
        rays=[((75,s*32,32),(-1,0,0),2.48),((75,s*15,22),(-1,0,0),1.23),
              ((75,s*12,40),(-1,0,0),1.18),((75,s*14,83),(-1,0,0),1.04),
              ((7,s*64,32),(0,-s,0),2.95),((-6,s*64,32),(0,-s,0),1.39),
              ((-3,s*64,71),(0,-s,0),1.64),((0,s*63,82),(0,-s,0),1.1),
              ((0,s*33,126),(0,0,-1),1.3),((-71,s*9,77),(1,0,0),1.35)]
        for origin,direction,r in rays:
            p,n,idx,_=hull.ray_cast(Vector(origin),Vector(direction),90)
            if p is None or n.dot(-Vector(direction))<.65:continue
            puck(well,p-n*.15,r*1.1,.94,'Retainer',n,10,r)
            puck(steel,p+n*.42,r*.79,.53,'Lock nut',n,8,r*.67)
            puck(team if r>2 else well,p+n*.695,r*.43,.17,'Drive',n,6)
            if r>2:puck(led,p+n*.806,r*.245,.16,'Check',n,6)
    rigpos=Vector((0,112*(i-4.5),0))
    for f,yaw in [(1,-19),(49,71),(97,161),(145,251),(193,341)]:
        pivot.rotation_euler.z=radians(yaw)
        pivot.keyframe_insert(data_path='rotation_euler',index=2,frame=f)
scene.frame_start=1;scene.frame_end=192
scene.frame_set(1)
bpy.context.view_layer.update()

for i,(hero,pivot,coll) in enumerate(roster):
    inv=pivot.matrix_world.inverted()
    pts=[];colors=Counter();rows=[]
    for obj in sorted(coll.objects,key=lambda o:o.name):
        if obj.type!='MESH':continue
        geo=obj.data
        geo.calc_loop_triangles()
        M=inv@obj.matrix_world
        for tr in geo.loop_triangles:
            mat=geo.materials[tr.material_index]
            c=tuple(mat['rgb'])
            p=[M@geo.vertices[j].co for j in tr.vertices]
            n=(p[1]-p[0]).cross(p[2]-p[0])
            if n.length<1.e-4:continue
            pts.extend(p);colors[c]+=1
            # Preserve left/right as seen by Blender's front camera at +X. The
            # UE mesh uses clockwise index order for an outward-facing surface.
            coords=[(v.x,v.y,v.z-52) for v in (p[0],p[2],p[1])]
            rows.append('%d %d %d '%c+' '.join('%.4f'%q for pt in coords for q in pt))
    print(hero,len(coll.objects),len(rows),'tris',len(colors),'groups',[(round(min(p[j] for p in pts),1),round(max(p[j] for p in pts),1)) for j in range(3)],flush=True)
    (OUT/('deck_'+hero+'.tri')).write_text('\n'.join(rows)+'\n',encoding='ascii',newline='\n')

scene.render.engine='BLENDER_WORKBENCH'
scene.render.resolution_x=2550
scene.render.resolution_y=570
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG'
scene.render.film_transparent=False
scene.render.fps=24
sh=scene.display.shading
sh.light='STUDIO'
sh.color_type='MATERIAL'
sh.show_cavity=True
sh.cavity_type='BOTH'
sh.show_shadows=True
sh.show_object_outline=False
sh.show_specular_highlight=True
sh.background_type='WORLD'
scene.view_settings.view_transform='Standard'
scene.world=bpy.data.worlds.new('Maritime blue')
scene.world.color=(.009,.016,.028)
cam=bpy.data.objects.new('Flight line',bpy.data.cameras.new('Flight line'))
scene.collection.objects.link(cam)
scene.camera=cam
cam.location=(770,0,128)
cam.rotation_euler=(Vector((0,0,48))-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.type='ORTHO'
cam.data.ortho_scale=585
cam.data.clip_end=3000
# Two rows in a single turntable file. Every parent remains editable.
for i,(_,p,_) in enumerate(roster):
    p.location=(0,(i%5-2)*113,58 if i<5 else -61)
scene.render.resolution_y=1100
scene.render.filepath='//FlightDeck.png'
for workspace in bpy.data.screens:
    for area in workspace.areas:
        if area.type=='VIEW_3D':
            try:
                sv=area.spaces.active
                sv.clip_end=3500
                sv.region_3d.view_perspective='CAMERA'
                sv.shading.color_type='MATERIAL'
                sv.overlay.show_overlays=False
            except:pass
bpy.context.view_layer.update()
bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'FlightDeck.blend'))
bpy.ops.render.render(write_still=True)
