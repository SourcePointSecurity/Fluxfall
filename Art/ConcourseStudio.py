"""Build the editable product board. CPU Cycles only."""
import bpy,sys
from pathlib import Path
from mathutils import Vector
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Concourse import *
build();write()
bpy.ops.wm.read_factory_settings(use_empty=True)
S=bpy.context.scene
S.unit_settings.system='METRIC'
S.unit_settings.scale_length=.01
S.world=bpy.data.worlds.new('Workshop')
S.world.use_nodes=True
bg=S.world.node_tree.nodes.get('Background')
bg.inputs['Color'].default_value=(.23,.31,.48,1)
bg.inputs['Strength'].default_value=.58
S.render.engine='CYCLES'
S.cycles.samples=6
S.cycles.device='CPU'
S.cycles.max_bounces=2
S.cycles.use_denoising=True
S.render.threads_mode='FIXED'
S.render.threads=2
S.render.resolution_percentage=100
S.render.resolution_x=1540
S.render.resolution_y=1300
S.render.image_settings.file_format='PNG'
S.render.image_settings.color_mode='RGB'
S.view_settings.view_transform='AgX'
S.view_settings.look='AgX - Medium High Contrast'
bpy.context.preferences.filepaths.save_version=0
def shader(k,m,h):
    mat=bpy.data.materials.new(k+' '+m)
    mat.use_nodes=True
    n=mat.node_tree.nodes.get('Principled BSDF')
    a=tuple(((v/255+.055)/1.055)**2.4 for v in bytes.fromhex('58f0fa' if h=='ff63ec' else h))+(1,)
    mat.diffuse_color=a
    n.inputs['Base Color'].default_value=a
    n.inputs['Metallic'].default_value=.68 if m in (oxide,gold) else .18
    n.inputs['Roughness'].default_value=.32 if m in (gold,tube) else .5
    n.inputs['Emission Color'].default_value=a
    n.inputs['Emission Strength'].default_value=1.36 if h.startswith('ff') else .1
    return mat
fixtures={}
def mesh(name,prims,lib,at,c):
    vv=[];ff=[];idx=[]
    for title,mat,v,f in prims:
        j=len(vv)
        vv.extend(v)
        ff.extend([tuple(j+p for p in face)for face in f]);idx.extend([channels.index(mat)]*len(f))
    m=bpy.data.meshes.new(name)
    m.from_pydata(vv,[],ff)
    assert not m.validate(),name
    m.update()
    o=bpy.data.objects.new(name,m);o.location=at;c.objects.link(o)
    for mat in lib:o.data.materials.append(mat)
    for p,i in zip(o.data.polygons,idx):p.material_index=i
    fixtures[name]=o
for i,k in enumerate(names):
    col=bpy.data.collections.new(k.title());S.collection.children.link(col)
    lib=[shader(k,m,colors[i][m]) for m in channels]
    z=(2-i)*292-122
    for item,y,dz in [('desk',-655,0),('rib',-411,1),('shutter',-71,30),('header',560,122),('vent',446,10),('tag',769,22)]:
        name='cc_'+k+'_'+item
        mesh(name,models[name],lib,(0,y,z+dz),col)
        if item=='rib':fixtures[name].scale.z=.585
board=shader('Showcase',ink,'182133')
bpy.ops.mesh.primitive_cube_add(size=1,location=(-6,0,0))
o=bpy.context.object;o.name='Backing board';o.dimensions=(8,2200,2000);o.data.materials.append(board)
def point(o,target=(0,0,0)):
    o.rotation_euler=(Vector(target)-o.location).to_track_quat('-Z','Y').to_euler()
def lamp(name,at,energy,size,color):
    d=bpy.data.lights.new(name,'AREA');d.energy=energy;d.size=size;d.color=color
    o=bpy.data.objects.new(name,d);o.location=at;point(o);S.collection.objects.link(o)
lamp('Service daylight',(1270,-1070,980),12600000,1200,(1,.86,.68))
lamp('Cold return',(940,1220,60),9500000,900,(.58,.8,1))
lamp('Rail glint',(278,130,-1130),2600000,550,(1,.66,.43))
data=bpy.data.cameras.new('Inspector')
cam=bpy.data.objects.new('Inspector',data)
S.collection.objects.link(cam)
data.clip_end=10000
cam.location=(3220,-175,171);point(cam)
data.type='ORTHO';data.ortho_scale=1800
S.camera=cam
S.render.filepath='//ConcourseSheet.png'
bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Concourse.blend'))
bpy.ops.render.render(write_still=True)
print('PASS board',len(fixtures),'units')
