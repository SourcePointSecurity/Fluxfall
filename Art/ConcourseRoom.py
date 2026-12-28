"""Reload the master, then render a cropped RailCourt pier using game mesh triangles."""
import bpy,csv,sys
from pathlib import Path
from mathutils import Vector
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Concourse import *
S=bpy.context.scene
assert len([o for o in S.objects if o.name.startswith('cc_')])==30
for o in list(S.objects):
    if o.type!='CAMERA':o.hide_render=True
def paste(name,vertices,polys,materials,ids):
    m=bpy.data.meshes.new(name)
    m.from_pydata(vertices,[],polys)
    assert not m.validate()
    o=bpy.data.objects.new(name,m);S.collection.objects.link(o)
    for mat in materials:m.materials.append(mat)
    for p,i in zip(m.polygons,ids):p.material_index=i
    return o
def slab(key,x,y,z,w,d,h):
    bpy.ops.mesh.primitive_cube_add(location=(x,y,z),size=1)
    o=bpy.context.object;o.dimensions=(w,d,h)
    o.data.materials.append(bpy.data.materials[key])
def lamp(x,y,z,energy,color):
    d=bpy.data.lights.new('Inspection','AREA')
    d.energy=energy;d.size=400;d.color=color
    o=bpy.data.objects.new('Inspection',d);o.location=(x,y,z)
    o.rotation_euler=(Vector((0,0,226))-o.location).to_track_quat('-Z','Y').to_euler()
    S.collection.objects.link(o)
family='grow'
lib=colors[names.index(family)]
lookup=[bpy.data.materials[family+' '+k]for k in channels]
count=0
for row in csv.reader((HERE/'ConcourseMounts.csv').read_text().splitlines()):
    n,b,out,k,heading=map(int,row[:5]);x,y,z,w,h,d=map(float,row[5:])
    if (n,b,out,heading)!=(4,1,0,2):continue
    u=list(dimensions)[k];W,H=dimensions[u]
    path=OUT/f'cc_{family}_{u}.tri'
    verts=[];faces=[];idx=[]
    for line in path.read_text().splitlines():
        p=line.split()
        idx.append(list(lib.values()).index(bytes(map(int,p[:3])).hex()))
        a=len(verts)
        for j in (3,6,9):
            l,t,r=map(float,p[j:j+3]);verts.append((l*d,y-t*w/W,z+r*h/H))
        faces.append((a,a+1,a+2))
    count+=len(faces)
    paste(u,verts,faces,lookup,idx)
# East end of the large court. X points inward, Y positive is camera right.
for sign in sides:slab(family+' ink',-32,sign*(1720+64+241)*.5,813/2,64,1720+64-241,813)
slab(family+' ink',765,1752,406,1720,64,813)
slab(family+' ink',-32,0,564,64,482,498)
slab(family+' dark',690,0,-12,1800,4000,28)
slab(family+' key',4,0,381,21,613,57)
slab(family+' blue',750,0,2.04,1560,453,.28)
for sign in sides:slab(family+' tube',750,218*sign,2.38,1560,12,.23)
slab(family+' coat',-615,0,229,12,4000,460)
lamp(460,-370,590,1730000,(1,.78,.6))
lamp(350,920,401,960000,(.43,.83,1))
cam=S.camera;cam.data.type='PERSP';cam.data.angle=radians(85)
cam.location=(691,291,163)
cam.rotation_euler=(Vector((0,606,251))-cam.location).to_track_quat('-Z','Y').to_euler()
S.render.resolution_x=1180;S.render.resolution_y=664;S.cycles.samples=5
S.render.filepath='//ConcourseRoom.png'
bpy.ops.render.render(write_still=True)
print('PASS opened master, wall triangles',count)

