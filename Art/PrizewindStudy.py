"""Blender. Run against the Prizewind master with -- /path/to/study.png to render, no arguments to check."""
import bpy,sys,math
from mathutils import Vector,Matrix
from mathutils.bvhtree import BVHTree
from pathlib import Path
home=Path(__file__).resolve().parent;sys.dont_write_bytecode=True;sys.path.insert(0,str(home))
import Prizewind as kit
def tree(col,local):
    vertices=[];parts=[];faces=[]
    for o in col.objects:
        if o.type!='MESH':continue
        size=len(vertices)
        xf=local@o.matrix_local
        vertices.extend(xf@v.co for v in o.data.vertices)
        assert max(v.length for v in vertices[size:])<60
        for tri in o.data.polygons:
            faces.append([size+i for i in tri.vertices]);parts.append(o.name.split('.')[0])
    return BVHTree.FromPolygons(vertices,faces),parts
for i,key in enumerate(kit.keys):
    base='cis_prizewind_'+key
    rest,ids=tree(bpy.data.collections[base],Matrix.Identity(4));contacts=set()
    for n in range(101):
        ratio=n*.01
        xf=(Matrix.Translation((0,0,-14*ratio)),Matrix.Translation((0,-19+38*ratio,0)),Matrix.Rotation(math.radians(-120*ratio),4,'X'))[i]
        sample,moving=tree(bpy.data.collections[base+'_arm'],xf)
        for a,b in rest.overlap(sample):contacts.add((ids[a],moving[b]))
    print('BVH',key,contacts);assert not contacts
    total=0
    for suffix in ('','_arm'):
        name=base+suffix
        data=(home.parent/'Content/Models'/(name+'.tri')).read_text().splitlines()
        for row in data:
            values=row.split()
            assert len(values)==12 and all(len(v.split('.')[-1])<=3 for v in values)
            rgb=tuple(map(int,values[:3]));assert rgb[0]!=255 or rgb==(255,240,255)
            a,b,c=[Vector(tuple(map(float,values[j:j+3]))) for j in (3,6,9)]
            assert (c-a).cross(b-a).length>.001
        total+=len(data)
    assert 500<total<=2000
    print('Readback',base,total)
if '--' not in sys.argv:sys.exit(0)
sc=bpy.context.scene
def new(label,data):
    o=bpy.data.objects.new(label,data);sc.collection.objects.link(o);return o
for label,vec,color,power in [('Key',(1.2,-1.4,1.8),(1,.84,.67),3.6),('Rim',(-.5,1.,1.3),(.58,.85,1.),3.),('Fill',(.9,.75,-.65),(.68,.75,1.),1.6)]:
    data=bpy.data.lights.new(label,'SUN');data.energy=power;data.angle=.3;data.color=color
    o=new(label,data);o.rotation_euler=Vector(vec).to_track_quat('Z','Y').to_euler()
sc.world=bpy.data.worlds.new('Blue');sc.world.color=(.033,.056,.106)
cam=new('Cabinet',bpy.data.cameras.new('Study'));sc.camera=cam
cam.data.type='ORTHO';cam.data.ortho_scale=397;cam.data.clip_end=5000
eye=Vector((1,-.12,.08)).normalized()
cam.location=eye*790;cam.rotation_euler=eye.to_track_quat('Z','Y').to_euler()
sc.render.engine='CYCLES';sc.cycles.device='CPU';sc.cycles.samples=10;sc.cycles.use_denoising=True
sc.render.threads_mode='FIXED';sc.render.threads=1
sc.render.resolution_x=1188;sc.render.resolution_y=354;sc.render.resolution_percentage=100
sc.view_settings.look='AgX - Medium High Contrast'
sc.render.image_settings.file_format='PNG';sc.render.image_settings.color_mode='RGB'
sc.frame_set(20);sc.render.filepath=str(Path(sys.argv[-1]).resolve())
bpy.ops.render.render(write_still=True)
