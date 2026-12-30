"""Blender 5.3, CPU-only gallery and editable source for Tideplate reliefs.

blender -b --factory-startup -t 1 --disable-autoexec --python-exit-code 1
    --python Art/TideplateStudio.py -- --render
"""
import ast,math,re,sys
from pathlib import Path
import bpy
from mathutils import Vector,Matrix,Euler

HERE=Path(__file__).resolve().parent
ROOT=HERE.parent
sys.path.insert(0,str(HERE))
from TideplateForge import CRESTS,LABELS,PIGMENT
catalog=ast.parse((HERE/'TideplateEtch.py').read_text())
colors=next(ast.literal_eval(x.value) for x in catalog.body if isinstance(x,ast.Assign) and x.targets[0].id=='PAINT')
meshdir=ROOT/'Content/Models'
Fit=(ROOT/'Source/Flux/TideplateFit.inl').read_text()
blend=HERE/'Tideplates.blend'
def sockets(name):
    fields=next(row for row in Fit.splitlines() if 'TEXT("'+name+'")' in row)
    return [[float(v) for v in data.split(',')] for data in re.findall(r'\{([0-9,.-]+)\}',fields)]

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
scene=bpy.context.scene
scene.name='TIDEPLATES | Brass Isles'
scene.render.engine='CYCLES'
scene.cycles.device='CPU'
scene.cycles.samples=7
scene.cycles.use_denoising=True
scene.cycles.denoiser='OPENIMAGEDENOISE'
scene.cycles.denoising_use_gpu=False
scene.render.threads_mode='FIXED';scene.render.threads=1
scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=.01
scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGB'
scene.render.use_stamp=False;scene.render.use_file_extension=True
scene.render.resolution_x=2304;scene.render.resolution_y=1280
scene.render.resolution_percentage=100;scene.render.fps=30
scene.frame_start=1;scene.frame_end=180
scene.world=bpy.data.worlds.new('Soft marine reflections')
scene.world.color=(.012,.022,.036)
scene.view_settings.view_transform='AgX'
collection=scene.collection
def make(name,data=None):
    o=bpy.data.objects.new(name,data);collection.objects.link(o);return o
def lin(code):
    def curve(x):
        t=x/255.
        return t/12.92 if t<.04045 else ((t+.055)/1.055)**2.4
    return tuple(curve(x) for x in bytes.fromhex(code))+(1.,)
def nodes(name):
    m=bpy.data.materials.new(name)
    if not m.node_tree:m.use_nodes=True
    tree=m.node_tree
    if not tree.nodes.get('Principled BSDF'):
        p=tree.nodes.new('ShaderNodeBsdfPrincipled')
        out=tree.nodes.new('ShaderNodeOutputMaterial')
        out.location=(320,0);tree.links.new(p.outputs[0],out.inputs['Surface'])
    return m,tree,tree.nodes['Principled BSDF']
def matte(name,hexcolor,emission=0.,metal=.75,rough=.32,pulse=False):
    m,t,p=nodes(name);c=lin(hexcolor);m.diffuse_color=c
    p.inputs['Base Color'].default_value=c
    p.inputs['Roughness'].default_value=rough
    p.inputs['Metallic'].default_value=metal
    if emission:
        p.inputs['Emission Color'].default_value=c
        param=p.inputs['Emission Strength'];param.default_value=emission
        if pulse:
            for frame,strength in [(1,1.),(41,.83),(44,1.6),(61,.93),(106,.84),(109,1.54),(122,.93),(181,1.)]:
                param.default_value=emission*strength;param.keyframe_insert(data_path='default_value',frame=frame)
    return m
def finish(i):
    name=LABELS[i];body,foil,gilt,hot=colors[i]
    m,t,p=nodes(name+' | etched transfer');m.diffuse_color=lin(body)
    p.location=(125,20)
    p.inputs['Metallic'].default_value=.55;p.inputs['Roughness'].default_value=.32
    p.inputs['Coat Weight'].default_value=.36
    pattern=bpy.data.images.load(str(HERE/('T_Tide_'+CRESTS[i]+'.tga')))
    pattern.colorspace_settings.name='Non-Color'
    pattern.alpha_mode='CHANNEL_PACKED'
    pattern.pack()
    pattern.filepath='//T_Tide_'+CRESTS[i]+'.tga'
    def node(key,pos):
        n=t.nodes.new(key);n.location=pos;return n
    tex=node('ShaderNodeTexImage',(-1250,90));tex.image=pattern
    tex.extension='REPEAT';tex.interpolation='Linear'
    uv=node('ShaderNodeTexCoord',(-1460,100));t.links.new(uv.outputs['UV'],tex.inputs['Vector'])
    separate=node('ShaderNodeSeparateColor',(-920,185));t.links.new(tex.outputs[0],separate.inputs[0])
    mix=node('ShaderNodeMixRGB',(-480,250))
    mix.blend_type='MIX';mix.inputs[1].default_value=lin(body);mix.inputs[2].default_value=lin(foil)
    t.links.new(separate.outputs['Blue'],mix.inputs[0]);t.links.new(mix.outputs[0],p.inputs['Base Color'])
    bump=node('ShaderNodeBump',(-440,-60))
    bump.inputs['Strength'].default_value=.55;bump.inputs['Distance'].default_value=.029
    t.links.new(separate.outputs['Blue'],bump.inputs['Height']);t.links.new(bump.outputs['Normal'],p.inputs['Normal'])
    br=node('ShaderNodeMath',(-440,-367));br.operation='MULTIPLY'
    t.links.new(tex.outputs['Alpha'],br.inputs[0])
    p.inputs['Emission Color'].default_value=lin(hot)
    for frame,strength in [(1,.35),(42,.13),(45,1.7),(63,.24),(107,.16),(110,1.65),(123,.25),(181,.35)]:
        br.inputs[1].default_value=strength;br.inputs[1].keyframe_insert(data_path='default_value',frame=frame)
    t.links.new(br.outputs[0],p.inputs['Emission Strength'])
    return [m,matte(name+' | black iron','202c3b',0,.58,.39),
            matte(name+' | gunmetal','93a2b2'),matte(name+' | wire',gilt,.025,.69,.29),
            matte(name+' | signal',hot,1.64,.24,.25,True),
            matte(name+' | polished',foil,.18,.48,.22),matte(name+' | seam',body,.05,.67,.35)]
def load(stem,materials,seat=None):
    mesh=bpy.data.meshes.new(stem)
    for m in materials:mesh.materials.append(m)
    points={};faces=[];ids=[];texcoords=[]
    if seat:x0,y0,z0,k,sink=seat
    for line in (meshdir/(stem+'.tri')).read_text().splitlines():
        r,g,b,*data=line.split()
        rgb=bytes([int(r),int(g),int(b)])
        mark=rgb.hex()
        if seat:
            sid=[1,6,3,3,5,4][PIGMENT.index(mark)]
        else:
            total=sum(rgb)
            sid=1 if total<=106 else 3 if mark in ['c48243','c38140','d79d4c'] else \
                2 if max(rgb)-min(rgb)<52 and total>420 else 4 if max(rgb)>235 and min(rgb)<188 else 0
        ids.append(sid)
        vs=[]
        for j in range(0,9,3):
            x,y,z=map(float,data[j:j+3])
            if seat:
                x=x0+k*x
                z=z0+k*z
                y=y0+math.copysign(1,y0)*y*(k if y>=0 else sink)
            vs.append((x,y,z))
        if not seat or y0>0:vs.reverse()
        faces.append([points.setdefault(v,len(points)) for v in vs])
        n=(Vector(vs[1])-Vector(vs[0])).cross(Vector(vs[2])-Vector(vs[0]))
        a,b,c=map(abs,n)
        for x,y,z in vs:
            u,v=(x,y) if c>max(a,b) else (y,z) if a>b else (x,z)
            s=v*.099+.25
            texcoords.extend((u*.081+.26-.5*s,1.-s))
    mesh.from_pydata(list(points),[],faces)
    mesh.polygons.foreach_set('material_index',ids)
    uv=mesh.uv_layers.new(name='Receiver coordinates')
    uv.data.foreach_set('uv',texcoords);mesh.update()
    assert not mesh.validate(verbose=False)
    return mesh
def glow(name,code,power=1.1):
    m,t,p=nodes(name);c=lin(code)
    p.inputs['Base Color'].default_value=(0.,0.,0.,1.)
    p.inputs['Specular IOR Level'].default_value=0.
    p.inputs['Emission Color'].default_value=c;p.inputs['Emission Strength'].default_value=power
    return m
def stripe(x,z,w,h,ink,y=15):
    data=bpy.data.meshes.new('Register')
    data.from_pydata([(u*w*.5,0,v*h*.5) for u,v in ((-1,-1),(1,-1),(1,1),(-1,1))],[],[(0,1,2,3)])
    o=make('Register',data);o.location=(x,y,z);data.materials.append(ink)
def writing(text,x,z,size,ink,align='LEFT'):
    data=bpy.data.curves.new(text,'FONT');data.body=text
    data.align_x=align;data.align_y='CENTER';data.size=size
    data.materials.append(ink)
    o=make(text,data);o.rotation_euler=(math.pi/2,0,0);o.location=(x,-18,z)
def panel(i,stem):
    global collection
    title=LABELS[i]
    collection=bpy.data.collections.new(title)
    scene.collection.children.link(collection)
    mats=finish(i)
    content=make(stem,load(stem+'_preview',mats))
    content['receiver']=stem
    pts=[Vector(q) for q in content.bound_box]
    pivot=make(title+' | recoil mount')
    x,z=(-60.5 if i%2==0 else 60.5),(26.1 if i<2 else -31.1)
    rotation=Euler((math.radians(9.),math.radians(-4.1),math.radians(-8.5))).to_matrix()
    bounds=[rotation@p for p in pts]
    span=[max(p[k] for p in bounds)-min(p[k] for p in bounds) for k in range(3)]
    center=sum(pts,Vector())/len(pts)
    s=min(85/span[0],34/span[2])
    content.parent=pivot
    content.location=-center
    pivot.scale=(s,s,s)
    for fr,dt in [(1,0),(42,0),(44,1),(52,0),(107,0),(109,1),(117,0),(181,0)]:
        pivot.location=(x+11.-1.53*dt,0,z+6.8+.92*dt)
        pivot.rotation_euler=(Matrix.Rotation(-.035*dt,3,'Y')@rotation).to_euler()
        for key in ('location','rotation_euler'):pivot.keyframe_insert(data_path=key,frame=fr)
    for j,seat in enumerate(sockets(stem)):
        badge=make(title+' | '+('starboard' if j else 'port'),load('tideplate_'+CRESTS[i].lower(),mats,seat))
        badge['position']=seat
        badge.parent=content
    # A separate, real, scaled instance shows the milled detail of the enamel.
    proof=make(title+' | relief detail',load('tideplate_'+CRESTS[i].lower(),mats,[0,-.012,0,1,.18]))
    proof.scale=(8.70,)*3
    proof.location=(x-44.5,0,z+5.4)
    proof.rotation_euler=(math.radians(8),0,math.radians(4.5))
    tone=glow(title+' | color',colors[i][1],1.65)
    stripe(x,z-12.9,110,.18,tone)
    writing('0'+str(i+1),x-54.8,z-17.9,3.1,tone)
    writing(title.upper(),x-47.,z-17.9,4.53,white)
    writing(['GLASS HART','CINDER CRAB','MONSOON DRAGON','ALL THREE GUARDIANS'][i],x+54.6,z-17.9,2.66,tone,'RIGHT')
    writing(stem.upper(),x-44.5,z-6.5,1.92,dim,'CENTER')
    print(title,stem,'faces',len(content.data.polygons),'scale',round(s,2))
def lamp(at,aim,c,power,size):
    area=bpy.data.lights.new('Softbox','AREA')
    area.energy=power;area.color=c;area.size=size
    o=make('Softbox',area);o.location=at
    o.rotation_euler=(Vector(aim)-o.location).to_track_quat('-Z','Y').to_euler()

white=glow('Lettering','f0f8ff',1.6)
dim=glow('Index','99cdee',1.22)
tick=glow('Divider','446974',.72)
back=glow('Night sea','101927',.63)
space=bpy.data.cameras.new('Shop lens')
space.type='ORTHO';space.ortho_scale=248;space.clip_end=750
cam=make('Shop lens',space);cam.location=(0,-325,0)
cam.rotation_euler=(math.pi/2,0,0);scene.camera=cam
stripe(0,0,280,176,back,60)
stripe(0,-2.25,.12,108,tick)
stripe(0,-2.25,232,.12,tick)
stripe(0,54.6,232,.12,tick)
writing('F L U X F A L L',-115.6,61.,3.6,dim)
writing('T I D E P L A T E S',0,61.,5.95,white,'CENTER')
writing('B R A S S   I S L E S',115.6,61.,3.15,dim,'RIGHT')
writing('S K I N    S T U D I O       /       L 3     O R     V',0,-61.,2.73,dim,'CENTER')
for x in [-63,63]:
    lamp((x-41,-72,60),(x,0,4),(1.,.89,.76),76200,60)
    lamp((x+23,30,47),(x,0,1),(.55,.75,1.),89700,65)
    lamp((x+35,-46,-33),(x,0,-14),(.59,.82,1.),52400,71)
for i,stem in enumerate(('fulmar','ox','polestar','catspaw')):
    panel(i,stem)
scene.frame_set(1)
scene.render.filepath='//../Previews/Tideplates.png'
bpy.ops.wm.save_as_mainfile(filepath=str(blend),compress=True)
bpy.ops.wm.open_mainfile(filepath=str(blend))
assert len([o for o in bpy.data.objects if 'receiver' in o])==4
assert len([o for o in bpy.data.objects if 'position' in o])==8
loaded={Path(bpy.path.abspath(i.filepath)).stem:i for i in bpy.data.images if i.packed_file}
for crest in CRESTS:
    tile=loaded['T_Tide_'+crest]
    assert tuple(tile.size)==(2048,2048)
    assert tile.packed_file.data==(HERE/('T_Tide_'+crest+'.tga')).read_bytes()
print('Tideplate studio PASS four physical receiver proofs, eight mounted seals, four packed sheets')
if '--render' in sys.argv:
    bpy.context.scene.render.filepath=str(ROOT/'Previews/Tideplates.png')
    bpy.ops.render.render(write_still=True)
