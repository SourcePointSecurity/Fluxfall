"""Slipstream | windlass. Run in Blender 5.3 with --background --factory-startup --python."""
import bpy,bmesh,sys
from pathlib import Path
from mathutils import Vector,Matrix
from math import sin,cos,pi,radians,hypot
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
tri=here.parent/'Content'/'Models'
tri.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
s=bpy.context.scene
s.render.fps=30
s.frame_start=1
s.frame_end=180
s.unit_settings.system='METRIC'
s.unit_settings.scale_length=.01
s.unit_settings.length_unit='CENTIMETERS'
s.world=bpy.data.worlds.new('Beacon vault')
s.world.color=(.012,.027,.047)
def coat(name,c,metal=.34,frost=.24,live=False):
    m=bpy.data.materials.new(name)
    m['swatch']=list(bytes.fromhex(c))
    m.use_nodes=True
    q=m.node_tree.nodes.get('Principled BSDF')
    color=[.09,.86,1.,1] if live else [(v/255)**2.2 for v in m['swatch']]+[1]
    m.diffuse_color=color
    q.inputs['Base Color'].default_value=color
    q.inputs['Metallic'].default_value=metal
    q.inputs['Roughness'].default_value=frost
    if live:
        q.inputs['Emission Color'].default_value=color
        q.inputs['Emission Strength'].default_value=2.
    return m
charcoal=coat('Black nickel','142234',.76,.41)
body=coat('Deep ocean','146275',.58)
fin=coat('Lacquered pearl','cee4d9')
brass=coat('Ceramic orange','e26a25')
latch=coat('Cartridge gold','f2b353',.67)
live=coat('Signal • variable current','ffda62',.09,.22,True)
h=bpy.data.collections.new('Slipstream    /    tether wheel')
s.collection.children.link(h)
joint=bpy.data.objects.new('Bridle • rotation and heave',None)
h.objects.link(joint)
joint.empty_display_size=10
def piece(name,m,pts,faces):
    b=bmesh.new()
    vs=[b.verts.new(v) for v in pts]
    for f in faces:b.faces.new([vs[k] for k in f])
    bmesh.ops.recalc_face_normals(b,faces=list(b.faces))
    b.normal_update()
    assert all(e.is_manifold and e.is_contiguous for e in b.edges)
    if b.calc_volume(signed=True)<0:
        bmesh.ops.reverse_faces(b,faces=list(b.faces))
        b.normal_update()
    assert b.calc_volume(signed=True)>0
    me=bpy.data.meshes.new(name)
    b.to_mesh(me);b.free();me.update();me.materials.append(m)
    ob=bpy.data.objects.new(name,me)
    ob.parent=joint;h.objects.link(ob)
    return ob
def xy(a,r,x,off=0):
    return (x,cos(a)*r-sin(a)*off,sin(a)*r+cos(a)*off)
def sweep(name,m,profile,steps,start=0,arc=360):
    close=(arc==360)
    n=len(profile);pts=[];fs=[]
    for i in range(steps+int(not close)):
        a=radians(start+arc*i/steps)
        pts.extend(xy(a,r,x) for x,r in profile)
    for i in range(steps):
        for j in range(n):
            b=i*n;c=((i+1)%steps if close else i+1)*n;k=(j+1)%n
            fs.append([b+j,b+k,c+k,c+j])
    if not close:
        fs.extend([list(reversed(range(n))),list(range(n*steps,n*steps+n))])
    return piece(name,m,pts,fs)
def shoe(name,m,a,lo,hi,outline):
    n=len(outline)
    v=[xy(a,r,x,d) for x in (lo,hi) for d,r in outline]
    fs=[list(range(n)),list(range(n,2*n))]
    for j in range(n):
        k=(j+1)%n
        fs.append([j,k,k+n,j+n])
    return piece(name,m,v,fs)
def bolt(name,m,a,r,x1,x2,d,k=6):
    return shoe(name,m,a,x1,x2,[(d*cos(j*2*pi/k),r+d*sin(j*2*pi/k)) for j in range(k)])
# Integral cable wheel, dark inner well for the glowing target.
sweep('Drum',charcoal,[(-12,52),(-9,48),(6,48),(11,53),(11,63),(8,67),(-10,67),(-12,64)],24)
sweep('Copper rim',latch,[(2,66.7),(3,69),(7,69),(8,66.7)],24)
sweep('Aperture',live,[(3,47),(6,46),(9,49),(7,51)],24)
for i in range(3):
    a=pi/2+2*pi*i/3
    az=90+120*i
    sweep('Ceramic guard',fin,[(10,54),(14,54),(15,63),(10,66)],6,az+17,83)
    sweep('Current runway',live,[(14,57),(16,57),(16,60),(14,60)],5,az+21,68)
    shoe('Balance housing',body,a,-14,16,[(-12,48),(0,43.2),(12,48),(17,66),(11,82),(-11,82),(-17,66)])
    shoe('Cable spur',brass,a,-10,17,[(-10,76),(-8,86),(8,86),(10,76)])
    shoe('Lock indicator',live,a,16,18,[(-8,51),(0,46),(8,51),(0,49)])
    bolt('Clutch',charcoal,a,65,15,19,10)
    bolt('Crank pin',latch,a,65,18,22,7)
    bolt('Heart',live,a,65,21,22.5,3.7)
bpy.context.view_layer.update()
parts=[q for q in h.objects if q.type=='MESH']
rows=[]
for o in sorted(parts,key=lambda o:o.name):
    o.data.calc_loop_triangles()
    for tr in o.data.loop_triangles:
        x,y,z=[o.data.vertices[k].co for k in tr.vertices]
        assert (y-x).cross(z-x).length>.001
        rows.append('%d %d %d '%tuple(o.data.materials[0]['swatch'])+' '.join('%.4f'%q for p in (x,z,y) for q in p))
print('Live mesh',len(rows),'triangles |',len(parts),'pieces')
assert len(rows)<=1400
(tri/'slip_halo.tri').write_text('\n'.join(rows)+'\n',encoding='ascii',newline='\n')
for i in range(1,182,3):
    t=(i-1)/30
    joint.rotation_euler.x=radians(31*t)
    joint.location.z=5*sin(2*t)
    joint.keyframe_insert(data_path='rotation_euler',index=0,frame=i)
    joint.keyframe_insert(data_path='location',index=2,frame=i)
s.frame_set(1)
s.render.engine='CYCLES'
s.cycles.samples=9
s.cycles.use_denoising=True
s.view_settings.view_transform='AgX'
s.render.resolution_percentage=100
s.render.resolution_x=960
s.render.resolution_y=960
s.render.filepath='//Windlass.png'
s.render.image_settings.file_format='PNG'
cam=bpy.data.objects.new('Inspection',bpy.data.cameras.new('Mount'))
s.collection.objects.link(cam)
cam.location=(440,-135,40)
cam.rotation_euler=(-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.type='ORTHO'
cam.data.ortho_scale=204
s.camera=cam
def light(name,pos,power,k,width):
    l=bpy.data.lights.new(name,'AREA')
    l.energy=power;l.shape='DISK';l.size=width;l.color=k
    o=bpy.data.objects.new(name,l)
    s.collection.objects.link(o);o.location=pos
    o.rotation_euler=(-o.location).to_track_quat('-Z','Y').to_euler()
light('Cool key',(247,122,104),735000,(.84,.96,1),208)
light('Fill',(211,-170,-133),493000,(.80,.71,.68),165)
light('Rim',(-59,189,118),923000,(.52,.89,1),99)
light('Sun',(-18,-116,164),642000,(1,.55,.27),125)
for screen in bpy.data.screens:
    for a in screen.areas:
        if a.type=='VIEW_3D':
            sv=a.spaces.active
            sv.region_3d.view_perspective='CAMERA'
            sv.shading.color_type='MATERIAL'
            sv.overlay.show_overlays=False
bpy.ops.wm.save_as_mainfile(filepath=str(here/'Windlass.blend'))
bpy.ops.render.render(write_still=True)
