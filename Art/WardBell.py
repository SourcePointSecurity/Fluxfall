"""Fluxfall Starfall | Ward Bell. Blender 5.3 study and centimeter exports."""
import bpy,bmesh
import math,sys
from pathlib import Path
from mathutils import Vector,Matrix
from math import cos,sin,pi,radians
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
TRI=HERE.parent/'Content'/'Models'
POR=HERE.parent/'Content'/'Portraits'
TRI.mkdir(parents=True,exist_ok=True)
POR.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.unit_settings.length_unit='CENTIMETERS'
scene.world=bpy.data.worlds.new('Shipyard')
scene.world.color=(.016,.025,.039)
scene.render.fps=30
scene.frame_end=180
def mat(name,key,metal=.55,rough=.29,glow=0):
    m=bpy.data.materials.new(name)
    srgb=list(bytes.fromhex(key));m['rgb']=srgb
    base=[(v/255)**2.2 for v in srgb]+[1]
    m.diffuse_color=base
    m.use_nodes=True
    n=m.node_tree.nodes.get('Principled BSDF')
    n.inputs['Base Color'].default_value=base
    n.inputs['Metallic'].default_value=metal
    n.inputs['Roughness'].default_value=rough
    if glow:
        n.inputs['Emission Color'].default_value=base
        n.inputs['Emission Strength'].default_value=glow
    return m
def close(g,label,m,b=.12,tip=None):
    bmesh.ops.recalc_face_normals(g,faces=list(g.faces))
    if b:
        bmesh.ops.bevel(g,geom=list(g.edges),offset=b,segments=1,affect='EDGES',clamp_overlap=True)
        bmesh.ops.recalc_face_normals(g,faces=list(g.faces))
    if tip:
        for v in g.verts:v.co=tip(v.co)
    # Each pin is a single closed hull. Check winding explicitly after translation
    # and beveling so far-off thin struts survive Unreal's backface culling.
    g.normal_update()
    assert all(e.is_manifold and e.is_contiguous for e in g.edges), label
    if g.calc_volume(signed=True)<0:
        bmesh.ops.reverse_faces(g,faces=list(g.faces))
        g.normal_update()
    assert g.calc_volume(signed=True)>1.e-5, label
    shape=bpy.data.meshes.new(label)
    g.to_mesh(shape);g.free();shape.update()
    shape.materials.append(m)
    o=bpy.data.objects.new(label,shape)
    coll.objects.link(o);o.parent=pivot
    return o
def block(m,pos,size,b=.28,label='Retainer',rx=0):
    g=bmesh.new()
    bmesh.ops.create_cube(g,size=1.)
    R=Matrix.Rotation(radians(rx),3,'X')
    for v in g.verts:v.co=Vector(pos)+R@Vector([v.co[i]*size[i] for i in range(3)])
    return close(g,label,m,b)
def bar(m,a,b,r,r2=None,k=10,label='Torque pin',chamfer=.09):
    a,b=Vector(a),Vector(b)
    g=bmesh.new()
    bmesh.ops.create_cone(g,cap_ends=True,cap_tris=False,segments=k,depth=(b-a).length,radius1=r,radius2=r if r2 is None else r2)
    R=(b-a).normalized().to_track_quat('Z','Y')
    for v in g.verts:v.co=R@v.co+(a+b)*.5
    return close(g,label,m,chamfer)
def export(key,pivot,coll):
    rows=[]
    pts=[]
    cols=set()
    inv=pivot.matrix_world.inverted()
    for o in sorted(coll.objects,key=lambda o:o.name):
        if o.type!='MESH':continue
        mesh=o.data
        mesh.calc_loop_triangles()
        M=inv@o.matrix_world
        for tr in mesh.loop_triangles:
            c=tuple(mesh.materials[tr.material_index]['rgb']);cols.add(c)
            p=[M@mesh.vertices[i].co for i in tr.vertices]
            if (p[1]-p[0]).cross(p[2]-p[0]).length<1e-4:continue
            pts.extend(p)
            # Origin at the center of the ward sphere, design facing +X.
            points=[(v.x,v.y,v.z) for v in (p[0],p[2],p[1])]
            rows.append('%d %d %d '%c+' '.join('%.4f'%q for pt in points for q in pt))
    ex=[(round(min(p[j] for p in pts),2),round(max(p[j] for p in pts),2)) for j in range(3)]
    assert len(rows)<27000,(key,len(rows))
    assert len(cols)<=10,(key,len(cols))
    print('Export',key,len(rows),len(cols),ex,flush=True)
    (TRI/(key+'.tri')).write_text('\n'.join(rows)+'\n',encoding='ascii',newline='\n')

ash=mat('Iron','162836')
ceramic=mat('Glaze','328980')
gold=mat('Gilt','edaa45')
pearl=mat('Glint','ffedce')
lamp=mat('Oil flame','66fbff',.12,.28,2.)
beacon=mat('Charged','ff3814',.16,.32,1.74)
def cart(az,r,z=0):return Vector((cos(az)*r,sin(az)*r,z))
def dome(az,el,r=100):return cart(az,r*cos(el),r*sin(el))
def bridge(a,b,c,r):
    bar(c,a,b,r,k=5,label='Link',chamfer=0)
def arc(i,n,z,r,d,c,total=.92):
    for j in range(n):
        bridge(cart((i+j*total/n)*pi/3,r,z),cart((i+(j+1)*total/n)*pi/3,r,z),c,d)
frames=[]
for i,title in enumerate(['ward_cage','ward_dial']):
    coll=bpy.data.collections.new(title)
    scene.collection.children.link(coll)
    pivot=bpy.data.objects.new(title+' axis',None)
    coll.objects.link(pivot)
    if i==0:
        # Equatorial slots, six rising guard ribs and a segmented cornice.
        # All decoration occupies <2.4% of the orb's projected area near the bore.
        for k in range(6):
            az=pi*k/3
            arc(k,8,-25,96.8,.74,gold)
            arc(k+.10,6,-22,97.5,.30,lamp,.72)
            arc(k+.20,5,58,81.38,.64,ceramic,.61)
            arc(k+.32,3,60,80.0,.39,lamp,.39)
            for j in range(6):
                a,b=(j-2)*.18,(j-1)*.18
                bridge(dome(az+.4+.18*a,a),dome(az+.4+.18*b,b),gold if j==2 else ceramic,.51)
            for j in range(3):
                e=-.249
                a=az+.4+.18*e+.08*j
                bridge(dome(a,e,98.3),dome(a,e+.046-.007*j,102.2),pearl if j else lamp,.84-.13*j)
            loc=dome(az+.4+.18*.717,.717)
            bar(gold,loc,loc+Vector((0,0,3.7)),2.6,.6,5,'Top pin',0)
            bar(lamp,loc+Vector((0,0,3.75)),loc+Vector((0,0,7)),.87,.08,5,'Tip',0)
    else:
        # The small gravity motor floats well below the aiming point.
        for j,(r,r2,z,h,c) in enumerate([(8,13,-15,3,ash),(13,15,-12,1.8,gold),(15,10,-10.2,2,ceramic),
            (10,9,-8.2,2,pearl),(9,6.5,-6.2,8,ceramic),(6.5,5.7,1.8,1.5,gold),(5.7,3,3.3,2,ash),
            (3,2.6,5.3,3.1,gold),(2.6,.23,8.4,4,lamp),(3.6,1,-16,1,beacon)]):
            bar(c,(0,0,z),(0,0,z+h),r,r2,16,'Bell moulding',.13)
        for k in range(6):
            a=pi*k/3
            arc(k,5,-3,22,.8,gold,.79)
            arc(k+.24,3,-1,22,.36,lamp,.49)
            bridge(cart(a,12,-10),cart(a+.04,22,-3),ash,1.14)
            bridge(cart(a+.04,22,-3),cart(a+.04,17,8),gold,1.12)
            bar(lamp,cart(a+.04,17,8),cart(a+.04,15,13),1.39,.13,5,'Pilot flame',.1)
            bar(pearl,cart(a,12,-11),cart(a,7,1),.66,.52,7,'Stem',0)
            bar(beacon,cart(a,7,1.1),cart(a,6,4),.69,.45,6,'Index',0)
    bpy.context.view_layer.update()
    export(title,pivot,coll)
    frames.append(pivot)
for k,p in enumerate(frames):
    if k:p.location.z=-20
    for f in range(1,182,15):
        p.rotation_euler.z=radians((11 if not k else -63)*(f-1)/30)
        p.keyframe_insert(data_path='rotation_euler',index=2,frame=f)
scene.frame_set(1)
scene.render.engine='BLENDER_WORKBENCH'
scene.render.resolution_percentage=100
scene.render.resolution_x=1120
scene.render.resolution_y=954
scene.render.image_settings.file_format='PNG'
scene.render.film_transparent=False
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
cam=bpy.data.objects.new('Votive cast',bpy.data.cameras.new('Ward hero'))
scene.collection.objects.link(cam)
scene.camera=cam
cam.location=(742,-250,295)
cam.rotation_euler=(Vector((0,0,8))-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.type='ORTHO'
cam.data.ortho_scale=247
cam.data.clip_end=2000
scene.render.filepath='//WardBell.png'
def light(name,pos,power,color,width):
    d=bpy.data.lights.new(name,'AREA')
    d.energy=power;d.color=color;d.shape='DISK';d.size=width
    o=bpy.data.objects.new(name,d)
    scene.collection.objects.link(o)
    o.location=pos
    o.rotation_euler=(Vector((0,0,24))-o.location).to_track_quat('-Z','Y').to_euler()
light('Key',(140,-68,120),549000,(1,.91,.82),80)
light('Fill',(72,142,40),370000,(.52,.75,1),94)
light('Edge',(-62,0,124),640000,(.26,.64,1),90)
for screen in bpy.data.screens:
    for a in screen.areas:
        if a.type=='VIEW_3D':
            sv=a.spaces.active
            sv.clip_end=2000
            sv.region_3d.view_perspective='CAMERA'
            sv.shading.color_type='MATERIAL'
            sv.overlay.show_overlays=False
bpy.context.view_layer.update()
bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'WardBell.blend'))
bpy.ops.render.render(write_still=True)

