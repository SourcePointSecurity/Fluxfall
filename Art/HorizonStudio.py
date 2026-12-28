"""Native Horizon assembly. Blender 5.3.1, CPU, two threads.
The reference primitives are independent study backings. The game already owns them.
Use -- smoke for only the Frostline test or -- quick for all four with lower samples."""
import bpy,sys
from pathlib import Path
from mathutils import Vector
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from HorizonCompanions import *
args=set(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else ())
build()
write()
bpy.ops.wm.read_factory_settings(use_empty=True)
S=bpy.context.scene
S.unit_settings.system='METRIC';S.unit_settings.scale_length=.01
S.render.engine='CYCLES';S.cycles.device='CPU'
S.cycles.samples=4 if args&{'smoke','quick'} else 9
S.cycles.max_bounces=2;S.cycles.use_denoising=True
S.render.threads_mode='FIXED';S.render.threads=2
S.render.resolution_x=1280;S.render.resolution_y=720
S.render.resolution_percentage=75 if args&{'quick'} else 100
S.render.image_settings.file_format='PNG'
S.render.image_settings.color_mode='RGB'
S.view_settings.view_transform='AgX'
S.view_settings.look='AgX - Medium High Contrast'
bpy.context.preferences.filepaths.save_version=0
S.world=bpy.data.worlds.new('Floodplain')
S.world.use_nodes=True
bg=S.world.node_tree.nodes.get('Background')
bg.inputs['Color'].default_value=(.58,.71,.91,1)
bg.inputs['Strength'].default_value=.91
def orient(o,t):o.rotation_euler=(Vector(t)-o.location).to_track_quat('-Z','Y').to_euler()
def light(name,kind,loc,e,size,c):
    l=bpy.data.lights.new(name,kind)
    l.energy=e;l.color=c
    if kind=='AREA':l.size=size
    else:l.angle=size
    o=bpy.data.objects.new(name,l)
    S.collection.objects.link(o)
    o.location=loc;orient(o,(-1580,0,265))
    return o
light('Parade sun','SUN',(410,-910,2700),2.12,.21,(1,.91,.8))
light('Bounce','AREA',(-2855,991,1851),4190000,830,(.67,.81,1))
camdat=bpy.data.cameras.new('Arrival 94 degrees')
camdat.clip_end=20000;camdat.angle=radians(94)
cam=bpy.data.objects.new('Arrival 94 degrees',camdat)
S.collection.objects.link(cam);S.camera=cam
def camera(at,target,angle=94):
    cam.location=at;orient(cam,target);camdat.angle=radians(angle)
camera((0,0,166),(-5000,0,166))
def tint(i,m):
    h=color(i,m,True)
    a=tuple(((v/255+.055)/1.055)**2.4 for v in bytes.fromhex(h))+(1,)
    mat=bpy.data.materials.new(themes[i]+' '+m);mat.use_nodes=True
    mat.diffuse_color=a
    n=mat.node_tree.nodes.get('Principled BSDF')
    n.inputs['Base Color'].default_value=a
    n.inputs['Metallic'].default_value=.64 if m in (steel,gold,copper,iron,edge)else .1
    n.inputs['Roughness'].default_value=.49 if m!=glass else .23
    n.inputs['Emission Color'].default_value=a
    n.inputs['Emission Strength'].default_value=1.5 if m in (lamp,pulse) else .12
    return mat
libs=[[tint(i,m)for m in channels]for i in range(4)]
def put(i,group,name,vv,ff,mm,at):
    m=bpy.data.meshes.new(name)
    m.from_pydata(vv,[],ff)
    assert not m.validate(),name
    m.update()
    for a in libs[i]:m.materials.append(a)
    for p,k in zip(m.polygons,mm):p.material_index=k
    o=bpy.data.objects.new(name,m);group.objects.link(o);o.location=at
    return o
def shape(i,group,name,src,at,side=1):
    vv=[];ff=[];mm=[]
    for label,m,v,f in src:
        off=len(vv)
        vv.extend((x,y*side,z)for x,y,z in v)
        for q in f:
            ff.append(tuple(j+off for j in (q if side>0 else q[::-1])))
            mm.append(channels.index(m))
    return put(i,group,name,vv,ff,mm,at)
def folder(name,root):
    c=bpy.data.collections.new(name);root.children.link(c)
    return c
def backing(i,h,ringdial):
    part('mock')
    box(edge if i==2 else steel,-1157,0,-40,8600,6000,80)
    for k in range(10):
        box(iron,-400*k,0,.15,2,5000,.1)
    for k in range(-7,8):
        box(iron,-1157,k*400,.21,5200,2,.1)
    box(trim,-448,0,1.47,85,22,.16)
    for s in sides:
        box(iron,-683,290*s,1.47,429,39,.21)
        box(trim if s>0 else ink,-1590,286*s,.44,2340,18,.12)
        for j in range(11):
            at=(-497-37*j,s*290,1.73)
            box(trim,*at,16,41,.15);tilt_last(at,0,0,-s*28)
        if i!=1 and i!=2:
            for j in range(4):box(lamp,-625-611*j,207*s,.63,183,6,.1)
        if i==1:
            box(ink,-1630,-222,.48,2390,69,.14)
            box(lamp,-1630,-222,.58,2360,32,.1)
            for k in range(80):box(iron,-448-k*30,-222,.69,21,59,.1)
        hub(tar,(-1449,s*665,135),54,51,8,Z)
        hub(pulse,(-1449,s*665,167),40,11,8,Z)
    if ringdial:
        ring(tar,-2370,0,h+231,415,46,117,32)
        ring(pulse,-2308,0,h+231,395,13,9,32)
        for s in sides:box(ink,-2370,s*445,h+176,95,280,52)
    else:
        for s in sides:
            rise=520 if s>0 else 786
            box(iron,-2370,s*737,h+rise*.5,133,135,rise)
            box(steel,-2370,s*737,h+rise+121,26,27,260)
            box(lamp,-2370,s*737,h+rise+276,47,47,58)
            for j in range(4):box(lamp if j==0 else ink,-2370,s*737,h+rise-74.-j*51,164,169,16)
    return models['mock']
def raw(i,piece):
    name=index(i,piece)
    file=OUT/(name+'.tri')
    lib={color(i,k):k for k in channels}
    vv=[];ff=[];mm=[]
    for line in file.read_text().splitlines():
        row=line.split();m=bytes(map(int,row[:3])).hex()
        idx=len(vv)
        for j in (3,6,9):vv.append(tuple(map(float,row[j:j+3])))
        ff.append((idx,idx+2,idx+1))
        mm.append(channels.index(lib[m]))
    return vv,ff,mm
def mount(i,h,piece):
    return dict(shoe=(-650,673,0),hearth=(-1449,665,0),gate=(-2370,737,0),finial=(-2370,737,h),tread=(0,0,0))[piece]
def stretch(z,h):
    return z+min(1.,max(0.,(z-154)/430))*(h-715)
guides={}
def setup(i):
    k=themes[i];h=715+73*((0,1,0,2)[i])
    col=folder(k.title(),S.collection)
    assembly=folder(k+' delivery',col)
    work=folder(k+' master',col)
    ref=folder(k+' game mounts',col)
    guides[i]=(col,assembly,work,ref)
    shape(i,ref,k+' reference deck',backing(i,h,i==2),(0,0,0))
    for side in sides:
        tb,tg,th=aligned(i,h,slant=side)
        for unit,parts in [('shoe',tb),('gate',tg),('hearth',th)]:
            x,y,z=mount(i,h,unit)
            shape(i,ref,k+' reference '+unit,parts,(x,y*side,z),side)
        for unit in pieces:
            x,y,z=mount(i,h,unit)
            vv,ff,mm=raw(i,unit)
            if side<0:ff=[f[::-1]for f in ff]
            out=[(a,b*side,stretch(c,h)if unit=='gate'else c)for a,b,c in vv]
            put(i,assembly,index(i,unit)+(' A'if side<0 else ' B'),out,ff,mm,(x,y*side,z))
            if side>0:
                shape(i,work,index(i,unit),models[index(i,unit)],(x,y,715 if unit=='finial' else z))
    work.hide_render=work.hide_viewport=True
def activate(i):
    for j,(col,*a)in guides.items():
        col.hide_render=col.hide_viewport=i!=j
for i in range(4):setup(i)
activate(2)
S.render.filepath='//HorizonFloe.png'
if not args&{'smoke','quick'}:bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Horizon.blend'))
for i in ([2] if 'smoke'in args else [2,0,1,3]):
    activate(i)
    S.render.filepath='//Horizon'+themes[i].title()+'.png' if bpy.data.filepath else str(HERE/('Horizon'+themes[i].title()+'.png'))
    bpy.ops.render.render(write_still=True)
print('PASS assembly',len(guides),'themes')
