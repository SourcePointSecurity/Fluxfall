"""Fluxfall | six Departures plates. Blender 5.3, Cycles CPU. Rebuild instructions in Departures.md."""
import sys, json, random, argparse
from math import cos, sin, radians, tau, pi, sqrt
from pathlib import Path
import bpy
import numpy as np
from mathutils import Vector as V, Matrix as M, Euler

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
OUT = HERE.parent/'Content'/'Portraits'
ROOT = next(p for p in HERE.parents if (p/'Content/Models/drift_skiff.tri').is_file())
STAGES = 'Summit/BossArt Summit/World Zenith/Regalia Beacon/Instruments Beacon/Light Beacon/Signals Aurora/Foundry Cistern/Mills'.split()
STORAGE = [ROOT, *(ROOT/'Saved'/s for s in STAGES)]
parser=argparse.ArgumentParser()
parser.add_argument('--proof',action='store_true')
parser.add_argument('--blend',action='store_true')
parser.add_argument('cards',nargs='*',type=int,default=[1,3,4,7,8,9])
args=parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
if not args.cards:args.cards=[1,3,4,7,8,9]
def source(path):
    for base in STORAGE:
        p=base/path
        if p.is_file():return p
    raise FileNotFoundError(path)

def T(p=(0,0,0),a=(0,0,0),scale=1):
    if isinstance(scale,(int,float)):scale=(scale,)*3
    return M.Translation(V(p)) @ Euler(tuple(map(radians,a)),'XYZ').to_matrix().to_4x4() @ M.Diagonal((*scale,1.))
def ue(p,r,k):
    return T(p,(-r[2],-r[0],r[1]),k)
def root(p,yaw=0,k=1):
    return T(p,(0,0,yaw-90),k)
def bind(n,mesh,t):
    obj=bpy.data.objects.new(n,mesh)
    scene.collection.objects.link(obj)
    obj.matrix_world=t
    return obj
def srgb(c):
    return tuple((i/255.)**2.2 for i in bytes.fromhex(c)) if isinstance(c,str) else tuple(c)
def mat(c,metal=.37,rough=.34,emit=0,grain=0):
    if isinstance(c,bpy.types.Material):return c
    if isinstance(c,str) and c in palette:return palette[c]
    key=(c,metal,rough,emit,grain)
    if key in mats:return mats[key]
    m=mats[key]=bpy.data.materials.new(str(c)+' | '+str(len(mats)))
    if not m.node_tree:m.use_nodes=True
    rgb=srgb(c)+(1.,)
    m.diffuse_color=rgb
    n=m.node_tree
    b=n.nodes.get('Principled BSDF')
    b.inputs['Base Color'].default_value=rgb
    b.inputs['Metallic'].default_value=metal
    b.inputs['Roughness'].default_value=rough
    if emit:
        b.inputs['Emission Color'].default_value=rgb
        b.inputs['Emission Strength'].default_value=emit
    if grain:
        noise=n.nodes.new('ShaderNodeTexNoise')
        noise.inputs['Scale'].default_value=grain
        noise.inputs['Detail'].default_value=3.
        noise.inputs['Roughness'].default_value=.66
        bump=n.nodes.new('ShaderNodeBump')
        bump.inputs['Strength'].default_value=.27
        bump.inputs['Distance'].default_value=.38/grain
        tex=n.nodes.new('ShaderNodeTexCoord')
        n.links.new(tex.outputs['Object'],noise.inputs['Vector'])
        n.links.new(noise.outputs['Fac'],bump.inputs['Height'])
        n.links.new(bump.outputs['Normal'],b.inputs['Normal'])
    return m
def init(number,pos,look,lens,ambient,exposure=0,ortho=0):
    global scene,mats,shapes,palette,rng
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    rng=random.Random(563+number)
    mats={};shapes={};palette={}
    scene=bpy.context.scene
    scene.name='Departure '+str(number)
    sc=scene
    sc.render.engine='CYCLES'
    sc.cycles.device='CPU'
    sc.render.threads_mode='FIXED';sc.render.threads=1
    sc.cycles.samples=5 if args.proof else 24
    sc.cycles.seed=117+number
    sc.cycles.use_denoising=True
    sc.cycles.max_bounces=3;sc.cycles.diffuse_bounces=1;sc.cycles.glossy_bounces=2
    sc.cycles.sample_clamp_indirect=4
    sc.cycles.use_adaptive_sampling=True
    sc.render.resolution_percentage=50 if args.proof else 100
    sc.render.resolution_x=960;sc.render.resolution_y=384
    sc.render.image_settings.file_format='PNG'
    sc.render.image_settings.color_mode='RGB'
    sc.view_settings.view_transform='AgX'
    sc.view_settings.look='AgX - Medium High Contrast'
    sc.view_settings.exposure=exposure
    sc.world=bpy.data.worlds.new('Bounce')
    sc.world.color=ambient
    cam=bpy.data.cameras.new('Lens')
    cam.lens=lens;cam.clip_start=.03;cam.clip_end=100000
    if ortho:cam.type='ORTHO';cam.ortho_scale=ortho
    sc.camera=bind('Point of view',cam,lookat(pos,look))
    palette.update(gold=mat('e2a455',.83,.26),glass=mat('147986',.51,.21),
                   navy=mat('0b223a',.62,.37),iron=mat('36526a',.66,.33),
                   bone=mat('f5e0b6',.24,.28),hot=mat('ffb451',.15,.27,6),
                   mint=mat('6cfbff',.18,.2,5),sun=mat('ffd988',0,.5,12))
    # One glare pass with a deliberately narrow halo preserves the tiny silhouettes.
    tree=sc.compositing_node_group=bpy.data.node_groups.new('Lamp diffusion','CompositorNodeTree')
    tree.interface.new_socket(name='Image',in_out='OUTPUT',socket_type='NodeSocketColor')
    layer=tree.nodes.new('CompositorNodeRLayers')
    glare=tree.nodes.new('CompositorNodeGlare')
    glare.inputs['Type'].default_value='Fog Glow';glare.inputs['Quality'].default_value='High'
    for key,val in [('Threshold',1.75),('Size',.36),('Strength',.32)]:
        if key in glare.inputs:glare.inputs[key].default_value=val
    result=tree.nodes.new('NodeGroupOutput')
    tree.links.new(layer.outputs['Image'],glare.inputs['Image'])
    tree.links.new(glare.outputs['Image'],result.inputs['Image'])
def lookat(p,c):
    return M.Translation(V(p))@(V(c)-V(p)).to_track_quat('-Z','Y').to_matrix().to_4x4()
def light(p,c,power,color,size,bar=0):
    m=bpy.data.lights.new('Softbox','AREA')
    m.shape='RECTANGLE' if bar else 'DISK'
    m.energy=power;m.size=size;m.color=color
    if bar:m.size_y=bar
    bind('Strip' if bar else 'Key',m,lookat(p,c))
def point(p,power,color,r):
    m=bpy.data.lights.new('Lantern','POINT');m.energy=power;m.color=color;m.shadow_soft_size=r
    bind('Lantern',m,T(p))
def solar(a,b,strength,tint,spread=5):
    m=bpy.data.lights.new('Sun','SUN')
    m.energy=strength;m.color=tint;m.angle=radians(spread)
    bind('Sun',m,lookat(a,b))
def tri(key,t,signal='mint',haze=None,rich=0):
    ck=key,signal,haze,rich
    if ck not in shapes:
        a=np.loadtxt(source('Content/Models/'+key+'.tri'))
        pts=a[:,3:].reshape(-1,3)
        f=np.arange(len(pts)).reshape(-1,3)[:,[0,2,1]]
        mesh=shapes[ck]=bpy.data.meshes.new(key)
        mesh.from_pydata(pts.tolist(),[],f.tolist())
        pigment,ids=np.unique(a[:,:3].astype(np.uint8),axis=0,return_inverse=True)
        for r,g,b in pigment:
            c=bytes((r,g,b)).hex()
            if key.startswith('sight_bulwark') and r==255:
                surface=mat(c,.48,.31,.22 if g>80 else 1.35)
            elif key.startswith('batt_monk') and c=='6ad1ff':
                surface=mat(c,.18,.22,1.52)
            elif key.startswith('zenith_orbit') and c in ('b57629','f8ca65'):
                surface=mat('743622' if c=='b57629' else 'bf7335',.76,.24)
            elif key.startswith('zenith_') and c=='ff355c':
                surface=mat(('ffcb3b','ac45ff','50ffff')[('orbit','relay','thurible').index(key.split('_')[1])],.05,.22,8)
            elif c=='afff72':
                surface=mat('97ff94',.27,.27,1.75)
            elif key=='focus6' and c in ('bfaaff','dde5ff'):
                surface=mat(c,.23,.21,1.65 if c=='bfaaff' else .48)
            elif r==255:
                surface=mat(signal if c!='fff0ff' else 'fff0cd',.3,.28,2.6)
            elif haze:
                tint,w=haze
                surface=mat(tuple(x*(1-w)+y*w for x,y in zip(srgb(c),srgb(tint))),.2,.4,w*.5)
            else:
                gilded=int(r)>int(b)*1.35 and r>130 and g>90
                surface=mat(c,.72 if gilded else .42,.26 if gilded else .34,grain=rich)
            mesh.materials.append(surface)
        mesh.polygons.foreach_set('material_index',ids.astype(np.int32).flatten())
    return bind(key,shapes[ck],t)
def geo(n,vs,fs,c,t,bev=0):
    mesh=bpy.data.meshes.new(n)
    mesh.from_pydata(vs,[],fs);mesh.materials.append(mat(c))
    o=bind(n,mesh,t)
    if bev:
        b=o.modifiers.new('Edge light','BEVEL')
        b.width=bev;b.segments=3;b.harden_normals=True
        o.modifiers.new('Planar faces','WEIGHTED_NORMAL')
    return o
def poly(points,h,c,t,bev=0):
    n=len(points)
    vs=[(x,y,z) for z in [-h*.5,h*.5] for x,y in points]
    fs=[list(reversed(range(n))),list(range(n,2*n))]
    fs.extend((j,(j+1)%n,(j+1)%n+n,n+j)for j in range(n))
    return geo('Inset',vs,fs,c,t,bev)
def box(t,size,c,bev=0):
    x,y,h=size
    return poly([(i*x/2,j*y/2)for i,j in ((-1,-1),(1,-1),(1,1),(-1,1))],h,c,t,bev)
def circ(r,n,phase=0):
    return [(r*cos(tau*i/n+phase),r*sin(tau*i/n+phase))for i in range(n)]
def disc(t,r,h,c,n=48,bev=0):
    return poly(circ(r,n),h,c,t,bev)
def ring(t,r,th,h,c,n=64,bev=0):
    vs=[(x,y,z)for z in [-h/2,h/2] for x,y in circ(r,n)+circ(r-th,n)]
    fs=[]
    for j in range(n):
        u=(j+1)%n
        for a,b in ((0,2*n),(2*n,3*n),(3*n,n),(n,0)):
            fs.append((a+j,a+u,b+u,b+j))
    return geo('Fillet',vs,fs,c,t,bev)
def line(a,b,r,c,n=10):
    return disc(lookat((V(a)+V(b))*.5,b),r,(V(a)-V(b)).length,c,n)
def planegrad(pos,size,colors):
    x,z=size
    m=bpy.data.materials.new('Radiance')
    if not m.node_tree:m.use_nodes=True
    n=m.node_tree
    cr=n.nodes.new('ShaderNodeValToRGB')
    for i,(f,rgb) in enumerate(colors):
        el=cr.color_ramp.elements[i] if i<2 else cr.color_ramp.elements.new(f)
        el.position=f;el.color=(*rgb,1)
    e=n.nodes.new('ShaderNodeEmission')
    v=n.nodes.new('ShaderNodeSeparateXYZ')
    n.links.new(n.nodes.new('ShaderNodeTexCoord').outputs['Generated'],v.inputs[0])
    n.links.new(v.outputs['Z'],cr.inputs[0]);n.links.new(cr.outputs[0],e.inputs[0])
    n.links.new(e.outputs[0],n.nodes.get('Material Output').inputs[0])
    o=geo('Atmosphere',[(-x,0,-z),(x,0,-z),(x,0,z),(-x,0,z)],[(0,1,2,3)],m,T(pos))
    o.visible_shadow=o.visible_diffuse=False
def specks(center,size,diam,c,count):
    vs=[];fs=[]
    for j in range(count):
        x,y,z=(p+rng.uniform(-d,d) for p,d in zip(center,size))
        a=rng.uniform(.25,1)*diam;b=rng.uniform(.3,1.5)*a
        vs.extend([(x-a,y,z),(x,y,z-b),(x+a,y,z),(x,y,z+b)])
        fs.append(tuple(range(4*j,4*j+4)))
    geo('Suspended',vs,fs,c,T())

def traces(file):
    for row in json.loads((HERE/'DeparturePoses.json').read_text())[file]:
        yield np.asarray(row)
def summit():
    init(3,(0,-1290,55),(0,0,202),41,(.024,.07,.134),-.25)
    pose=next(row for row in traces('SummitSamples') if tuple(row[:2])==(33,290))
    keys='hull heart eye eye guard_l guard_r rim rim phase thigh shin foot thigh shin foot arm lower mantle arm lower mantle fan_l fan_r banner_l banner_r crest_l crest_r'.split()
    for name,transform in zip(keys,pose[9:].reshape(-1,4,3),strict=True):
        p,r,k,lamp=transform
        tri('summit_n_'+name,root((0,0,0),-11)@ue(p,r,k),tuple(lamp),rich=.4)
    planegrad((0,3200,420),(4200,1700),[(0,(.01,.035,.06)),(1,(.055,.18,.33)),(.52,(.14,.56,.72)),(.64,(.6,1.9,2.3))])
    box(T((0,50,-22)),(2800,2800,40),'glass',2)
    tri('cis_pearl_rug',root((0,0,-1)))
    tri('cis_pearl_ring',root((0,680,315),0,.79))
    disc(T((0,650,313),(90,0,0)),415,7,mat('0d4056',.45,.44,.13))
    for sign in (-1,1):
        tri('cis_pearl_post',root((700*sign,800,-175),-sign*8,.97))
        tri('cis_pearl_choir',root((940*sign,1270,0),12*sign))
        tri('cis_pearl_dish',root((sign*440,110,-10),0,.51))
        tri('cis_pearl_flag',root((sign*560,327,681),-sign*15,.62))
        tri('cis_pearl_post',root((sign*497,-261,-260),-sign*11,.78))
        for j in range(6):
            x=sign*(370+j*32)
            line((x,490,0),(x,490,160+j*22),9,'gold')
            line((x,490,160+j*22),(x,490,177+j*22),10,'mint')
        point((sign*337,0,195),76000,(.04,.68,1),45)
    light((270,-435,614),(0,0,180),4000000,(1,.68,.39),300)
    light((-280,-345,190),(0,0,168),1760000,(.37,.71,1),420)
    light((0,256,425),(0,0,239),6300000,(.27,.96,1),520,78)
    light((-332,109,357),(0,0,215),3120000,(1,.32,.14),220)
    specks((0,160,227),(670,390,210),1.45,'hot',176)
    specks((0,-406,125),(450,120,215),1.35,'mint',28)
def captain(kind,transform,frame):
    row=next(row for row in traces('ZenithTrace') if tuple(row[:3])==(kind,0,frame))
    signal=('hot','dd84ff','mint')[kind]
    parts='thigh thigh upper upper torso head shin shin foot foot hand hand'.split()
    actor=('sight_bulwark','batt_harvester','batt_monk')[kind]
    bones=[]
    for part,j in zip(parts,row[13:].reshape(-1,7),strict=True):
        t=transform@ue(j[:3],j[3:6],(1,1,j[6]))
        bones.append(t)
        tri(actor+'_near_'+part,t,signal,rich=1.2)
    name='zenith_'+('orbit','relay','thurible')[kind]+'_'
    tri(name+'pack',bones[4],signal)
    for key,w in zip(['port','star'],row[5:13].reshape(2,4)):
        tri(name+key,bones[4]@ue(w[:3],(0,0,w[3]),1),signal)
def scored():
    init(7,(0,-701,29),(0,0,65),54,(.032,.047,.093),-.12)
    captain(0,root((-149,54,-3),32,1.075),7)
    captain(1,root((150,47,-23),-37,1.043),7)
    captain(2,root((0,-47,-23),-10,1.065),7)
    planegrad((0,420,126),(890,270),[(0,(.025,.015,.085)),(1,(.038,.136,.27)),(.5,(.012,.045,.112))])
    for x,c in [(-163,'ff7428'),(0,'45dafa'),(162,'c370ff')]:
        beam=mat(c,0,.38,2.1)
        for sign in (-1,1):
            line((x+sign*18,210,-120),(x+sign*138,210,219),1.6,beam)
            line((x+sign*26,210,-120),(x+sign*146,210,219),.54,beam)
        light((x,68,162),(x,0,86),530000,srgb(c),106,83)
    light((4,-143,111),(0,-44,74),125000,(.69,.95,1),64,138)
    light((-147,-196,245),(0,0,47),425000,(1,.73,.45),192)
    light((163,-153,94),(14,0,56),620000,(.37,.76,1),209,94)
    light((0,-113,-34),(0,0,70),158000,(.57,.24,.51),252)
    specks((0,10,70),(293,228,110),.69,'hot',121)
    specks((0,40,96),(243,178,99),.54,'mint',82)

def water(z,h,c):
    vs=[];fs=[]
    nx=188;ny=157
    for j in range(ny):
        for i in range(nx):
            x=(i-nx/2)*120;y=(j-ny/2)*83.
            a=sin(.009*y+.001*x)*.26+.28*cos(.003*x-.004*y)+.22*sin(.014*y-.0023*x)+.23*sin(.031*y+.005*x)+.13*rng.random()
            vs.append((x,y,z+h*a))
            if i and j:
                k=j*nx+i
                fs.append((k-1-nx,k-nx,k,k-1))
    ocean=geo('Tidal ripples',vs,fs,c,T())
    ocean.data.polygons.foreach_set('use_smooth',[True]*len(fs))
def gull(p,d,bank,c):
    t=T(p,(93,bank,0),d)
    for s in (-1,1):
        geo('Flock',[(0,0,0),(s*.44,.4,0),(s, .28,0),(s*.44,.28,0),(0,-.11,0)],[(0,1,2,3,4)],c,t)
def keeps():
    init(1,(0,-7020,703),(0,0,1180),39,(.086,.15,.265),-.19)
    planegrad((0,19100,1000),(18500,8000),[(0,(.13,.36,.57)),(1,(.023,.23,.45)),(.44,(1.8,.46,.15)),(.61,(2.7,1.13,.47)),(.70,(1.53,.91,.575)),(.87,(.15,.51,.69))])
    disc(T((-2700,18200,3230),(90,0,0)),1860,20,'sun',112)
    # Knife clouds along the edge of the sinking sun.
    for i in range(31):
        x=rng.uniform(-13750,13750);z=rng.uniform(1800,7230)
        t=T((x,16600,z),(90,0,0),(rng.uniform(523,4030),rng.uniform(46,236),1))
        poly([(-1,0),(-.17,-.47),(.21,-.42),(1,0),(.25,.15),(.15,.76),(-.15,.58)],1,mat('ffd399' if z<4500 else 'f9bf9b',.02,.27,1.6),t)
    water(-24,43,mat('145a72',.66,.21))
    # Distant apartment stacks leave long horizontal gaps between focal landmarks.
    for plane in range(2):
        for j in range(-15,16):
            w=rng.uniform(340,831);x=j*746+rng.uniform(-198,198)
            y=rng.uniform(7160,9200)-plane*3240
            h=rng.uniform(925,3370)*(1.-.13*plane)
            if abs(x+1670)<2020:h*=.51
            m=mat(('ba8175','a28289','cc947a')[j%3] if not plane else ('375972','518594','54878f')[j%3],.04,.51,.65)
            box(T((x,y,h/2)),(w,650,h),m,9)
            box(T((x,y,h*.95)),(w*.77,554,h*.34),m,6)
            if j%3:
                disc(T((x,y,h*1.12)),44,h*.45,m,8)
                disc(T((x,y,h*1.33)),44,24,'hot',8)
                for k in range(4):box(T((x,y-327,h-111-91*k)),(w*.7,21,22),'hot' if not k else m)
    # Cistern clock bastion over the central viaduct.
    for sign in (-1,1):
        for j in range(3):
            x=sign*(2910+220*j);y=620+j*1500
            height=1710-253*j
            box(T((x,y,height/2)),(971,1403,height),'navy',14)
            for f in (0,1):
                tri('cis_clock_facade',root((x,y-727,height*f/2),0,1.45))
            for f in range(4):
                tri('cis_clock_facade',root((x-sign*492,y+(f%2-.5)*654,f//2*565),-sign*90,1.03))
            box(T((x,y,height)),(1059,1472,59),'gold',8)
            tri('rail_leaf_beacon',root((x,y,height),-sign*22,1.27))
    for x,y,h,k in [(1290,2195,662,2.48),(-3210,3830,711,2.25),(-611,5300,334,1.6)]:
        disc(T((x,y,h*.5)),362*k,h,'iron',16)
        for z in (68,h-70):
            disc(T((x,y,z)),376*k,63,'gold',16)
        tri('cis_clock_base',root((x,y,h),-14,k))
        tri('cis_clock_rotor',root((x,y,h+470*k),-19,k))
    # Cross-city express. The perspective places the nose in front of the brightest sky.
    track=T((-343,-425,760),(0,0,-16))
    for y,c,w in [(0,'navy',477),(-248,'gold',22),(248,'gold',22)]:
        box(track@T((0,y,-55)),(9120,w,122),c,6)
    box(track@T((0,-267,-29)),(9120,20,22),'hot')
    for j in range(-3,4):
        p=track@T((1190*j,0,0))
        box(p@T((0,0,-477)),(203,404,921),'navy',8)
        for s in (-1,1):
            box(p@T((s*218,0,-270),(0,s*48,0)),(94,276,652),'iron',7)
        for z,c,w in [(-126,'gold',434),(-516,'bone',304),(-570,'gold',251)]:
            box(p@T((0,0,z)),(w,450,47),c)
    tri('relay_engine',track@T((240,0,53),(0,0,0),1.33),'hot')
    for x in (-1410,-2670):tri('relay_wagon',track@T((x,0,53),(0,0,0),1.33),'hot')
    for sign in (-1,1):
        box(T((sign*2400,-2480,83)),(1994,2640,188),'iron',8)
        for j in range(6):
            p=(sign*1410,-3180+j*254,177)
            tri('cis_clock_rail',T(p))
            if j%2==0:
                tri('cis_clock_endpost',T(p))
        tri('cis_clock_base',root((sign*2280,-2510,175),-14*sign,2.17))
        tri('cis_clock_rotor',root((sign*2280,-2510,1195),-44*sign,2.17))
    for i in range(14):gull((rng.uniform(-2290,1150),1470,rng.uniform(1988,2590)),rng.uniform(24,79),rng.uniform(-26,26),'navy')
    solar((-1,1,1),(0,0,0),5.7,(1,.56,.295))
    light((-403,-2220,3303),(0,30,925),274000000,(1,.71,.43),2620)
    light((1410,-1402,1200),(0,0,1370),44200000,(.31,.77,1),1800)

def ray(x,y,z,d,slope,c,spread):
    m=bpy.data.materials.new('Sweeping beam')
    if not m.node_tree:m.use_nodes=True
    n=m.node_tree
    v=n.nodes.new('ShaderNodeVertexColor')
    v.layer_name='Strength'
    e=n.nodes.new('ShaderNodeEmission')
    e.inputs[0].default_value=(*c,1)
    n.links.new(v.outputs['Alpha'],e.inputs[1])
    add=n.nodes.new('ShaderNodeAddShader')
    n.links.new(e.outputs[0],add.inputs[0])
    n.links.new(n.nodes.new('ShaderNodeBsdfTransparent').outputs[0],add.inputs[1])
    n.links.new(add.outputs[0],n.nodes.get('Material Output').inputs[0])
    vs=[];fs=[];weights=[]
    levels=[(-1,0),(-.75,.25),(-.61,.56),(-.44,.58),(0,.84),(.28,.61),(.63,.6),(.68,.37),(1.,0)]
    for j in range(21):
        f=j/20
        for b,w in levels:
            vs.append((x+f*d,y-abs(f*d)*.09,z+f*slope+b*(64+f*spread)))
            weights.extend((1,1,1,w*(1-f)**2))
        if j:
            for k in range(1,len(levels)):
                i=j*len(levels)+k
                fs.append((i-1-len(levels),i-1,i,i-len(levels)))
    o=geo('Sea mist',vs,fs,m,T())
    attr=o.data.color_attributes.new('Strength','FLOAT_COLOR','POINT')
    attr.data.foreach_set('color',weights)
    o.visible_diffuse=o.visible_glossy=o.visible_shadow=False
def signal():
    init(4,(0,-10200,1070),(0,0,1420),44,(.048,.114,.21),-.26)
    planegrad((0,15480,2300),(16900,7100),[(0,(.085,.33,.56)),(1,(.008,.017,.076)),(.27,(.36,.45,.61)),(.47,(.023,.179,.30)),(.65,(.016,.048,.135))])
    water(-15,128,mat('0f374b',.56,.149))
    disc(T((-860,13000,2960),(90,0,0)),1470,1,mat('abebff',.06,.36,3.45),88)
    for j in range(2):
        m=mat(('496b83','1c455f')[j],.05,.61,.43)
        for ix in range(-9,9):
            x=ix*1232+rng.uniform(-316,316)
            h=rng.uniform(420,1560)*(1.55 if abs(x)>4700 else .72)
            t=T((x,11670-4940*j,-65),(90,0,0),(rng.uniform(1460,2540),h,1))
            poly([(-1,-.3),(1,-.3),(.51,.48),(.28,.83),(-.11,1),(-.29,.74),(-.62,.5)],50,m,t)
    for i in range(21):
        t=T((rng.uniform(-9500,9500),10100,rng.uniform(1460,5160)),(90,0,0),(rng.uniform(316,3400),rng.uniform(26,226),1))
        poly([(-1,0),(-.29,-.1),(.19,-.36),(1,0),(.48,.21),(.25,.7),(-.015,.41)],1,mat('4586a0',.1,.51,.41),t)
    # Lantern assembly matches Beacon's Glass coordinates and gear ratios.
    stand=T((1380,0,0))
    tri('beacon_isle',stand@T((0,0,-180)))
    for z,r,h,c in ((715,424,1020,'bone'),(579,474,66,'gold'),(803,437,181,'glass'),(1080,464,134,'navy'),(1200,531,60,'gold')):
        disc(stand@T((0,0,z)),r,h,c,24,5)
    lamp=stand@T((0,0,2105))
    tri('beacon_gallery',lamp@T((0,0,-789)))
    tri('beacon_fresnel',lamp@T(a=(0,0,-151)),'sun')
    tri('beacon_cap',lamp)
    tri('beacon_cog',lamp@T((0,0,-283)))
    point((1380,-288,2105),15800000,(1,.48,.11),152)
    ray(1370,-311,2105,-6800,-930,(5.1,2.74,.8),626)
    ray(1390,-307,2105,5000,919,(3.38,1.28,.39),592)
    for i in range(14):gull((rng.uniform(-1140,3020),110,rng.uniform(2230,2770)),rng.uniform(30,85),rng.uniform(-49,48),'navy')
    for x,y,k,a in [(-295,320,1.17,5),(-1780,3225,.92,-13),(3360,-471,1.39,-21)]:
        tri('beacon_cutter',T((x,y,40),(3,-4,a),k))
    for a in (-156,-124,-92,-60,-28):
        frame=stand@T(a=(0,0,a))@T((422,0,812))
        box(frame,(41,71,201),'gold',8)
        box(frame@T((20,0,0)),(9,38,149),'hot',4)
        for z in (-32,32):box(frame@T((25,0,z)),(4,49,12),'iron')
    tri('beacon_isle',T((-3340,1850,-283),scale=1.65))
    tri('beacon_isle',T((4780,1414,-466),scale=1.95))
    # Brass speaking bell hung from a weathered davit above the waves.
    bell=T((-805,-5440,1197),(8,-8,105),14.6)
    tri('signal_bell',bell,'mint',rich=.9)
    for i in range(5):
        ring(bell@T((0,0,32+i*6.1),(90,0,90 if i%2==0 else 30)),4.85,1.49,1.25,'gold',24,.25)
    for j in range(3):
        line((-1660-j*61,-5050,-15),(-1850-j*61,-5200,3100),29 if j else 149,'gold' if j else 'navy',20)
    for height in (610,740,1500,1790):
        disc(T((-1740,-5131,height),(3,-3.5,0)),178,63,'gold',18,9)
    line((-1765,-5160,1220),(-1280,-5360,2180),65,'navy')
    line((-1840,-5160,1645),(-930,-5580,2040),39,'iron')
    for i in range(6):
        line((-2126+i*22,-4980,3200),(-1550+i*162,-4500,321),7,'navy')
    specks((0,700,2360),(5210,500,1030),5.3,'mint',215)
    specks((-946,-5240,1160),(978,300,708),2.7,'hot',69)
    solar((-3,3,4),(0,0,0),3.81,(.29,.73,1))
    light((2400,-2820,3970),(1360,0,1380),281000000,(.28,.66,1),2200)
    light((208,-1150,930),(0,0,446),32800000,(.74,.36,.14),719)
    light((-1540,-6710,2110),(-820,-5400,1210),66100000,(1,.65,.29),840)
    light((10,-4900,1370),(-805,-5340,1200),44000000,(.16,.76,1),611,1010)
    light((1160,1280,2860),(1330,0,1230),149000000,(1,.62,.235),1440)

def ranks():
    init(8,(0,-124,255),(0,1.5,1.5),73,(.065,.12,.19),-.55,141)
    velvet=mat('0a1a34',.02,.76,grain=5.9)
    b=velvet.node_tree.nodes.get('Principled BSDF')
    b.inputs['Sheen Weight'].default_value=.57
    b.inputs['Sheen Tint'].default_value=(.033,.071,.18,1)
    b.inputs['Sheen Roughness'].default_value=.47
    cloth=[];faces=[]
    for j in range(110):
        for i in range(180):
            x=i-90;y=j-55
            edge=(.35+.65*min(1,(abs(y)/30)**3))
            z=-1.57+.51*edge*(1.02*sin((x-.57*y)/4.)+1.18*cos((x-.38*y+.017*y*y)/3.2)+1.2*sin(.39*x+.15*y))
            cloth.append((x,y,z))
            if i*j:
                k=j*180+i;faces.append((k-181,k-180,k,k-1))
    mesh=geo('Velvet',cloth,faces,velvet,T())
    mesh.data.polygons.foreach_set('use_smooth',[True]*len(faces))
    # Each badge is built as a stack of struck metal, enamel and raised cloisonne.
    for i,(x,y,angle,k) in enumerate([(-40,-3,17,.9),(-3.5,-2,3,1.),(37,-1,-12,1.08)]):
        tint=['dc7e46','bfd7e8','ffc255'][i]
        field=['9b3425','185579','137665'][i]
        gem=['ef5729','49b8ff','80ffe5'][i]
        metal=mat(tint,.85,.23,grain=3.4)
        enamel=mat(field,.35,.21)
        ribbon=mat(field,.03,.67,grain=5.9)
        t=T((x,y,0),(-1,1.2,angle),k)
        for w,z,c in [(23,.05,ribbon),(18,.15,'navy'),(15.4,.24,ribbon)]:
            box(t@T((0,30,z)),(w,48,.21),c,.08)
        for sign in (-1,1):
            for xoff in (8,9.5,11):
                box(t@T((xoff*sign,30,.33)),(.35,48,.14),tint,.045)
            for j in range(13):
                box(t@T((sign*10.3,14+1.74*j,.34)),(.12,.88,.13),'bone')
        for j in range(i+1):
            poly([(-6,0),(0,-3),(6,0),(6,1.5),(0,-1.5),(-6,1.5)],.28,metal,t@T((0,23+j*3.5,.48)),.07)
        box(t@T((0,16.8,1)),(24,4,1.8),metal,.35)
        box(t@T((0,16.8,2)),(20,2,.38),'navy',.15)
        for q in range(-5,6):
            box(t@T((1.65*q,16.8,2.26),(0,0,25)),(.48,1.5,.25),metal,.12)
        # Enameled backplate and progressively larger rays.
        points=[6,8,12][i]
        outer=[]
        for j in range(points*2):
            u=pi/2+pi*j/points
            d=16.8+(1 if i==2 else 0) if j%2==0 else (14.64 if i==0 else 13.06)
            outer.append((d*cos(u),d*sin(u)))
        poly(outer,2.9,metal,t@T((0,0,1.45)),.33)
        for j in range(points):
            ray=t@T((0,0,2.95),(0,0,j*360/points))
            poly([(-1.4,12.45),(0,10.8),(1.4,12.45),(0,16.28)],.66,metal,ray,.12)
            disc(ray@T((0,14.23,.44)),.62,.65,enamel,8,.08)
        disc(t@T((0,0,3)),13.5,1.3,'navy',80,.23)
        ring(t@T((0,0,3.93)),13.28,.98,.99,metal,72,.18)
        disc(t@T((0,0,3.73)),12,.68,enamel,80,.18)
        ring(t@T((0,0,4.21)),10.33,.32,.34,metal,72,.1)
        for j in range(48):
            clock=t@T((0,0,4.24),(0,0,j*7.5))
            l=1.12 if j%4==0 else .62
            box(clock@T((0,11.27,0)),(.38,l,.24),metal,.06)
        for sign in (-1,1):
            for j in range(5):
                clock=t@T((0,0,4.4),(0,0,sign*(119+j*10)))
                poly([(-.4,8),(.06,7.45),(.64,9),(.15,9.53)],.35,metal,clock,.1)
        # Peaks stack into rank bars under the north-star setting.
        for j in range(i+1):
            d=6.85-.51*j
            poly([(-d,0),(0,-3.5),(d,0),(d,1.67),(0,-1.84),(-d,1.67)],.92,metal,t@T((0,-2.2-1.88*j,4.66)),.21)
        t=t@T((0,2.65+.55*i,4.7))
        outer=[]
        for j in range(16):
            a=pi*j/8
            d=(6.3 if j%4==0 else 4.62) if j%2==0 else 2.84
            outer.append((d*cos(a),d*sin(a)))
        poly(outer,1.7,metal,t,.25)
        disc(t@T((0,0,1)),3.47,.69,'navy',12,.12)
        ring(t@T((0,0,1.32)),2.98,.59,.68,metal,8,.14)
        top=[(x,y,2.72) for x,y in circ(1.54,8,pi/8)]
        bot=[(x,y,1.47) for x,y in circ(2.31,8)]
        geo('Cabochon',top+bot,[tuple(range(8))]+[(j,(j+7)%8,j+8) for j in range(8)]+[(j,8+j,8+(j+1)%8) for j in range(8)],mat(gem,.38,.17,.52),t)
    light((68,-42,24),(28,0,4),34400,(1,.32,.13),39,8)
    light((-54,-21,86),(0,0,0),102000,(1,.75,.48),72,16)
    light((43,21,88),(0,0,0),79000,(.94,.84,.57),48,20)
    light((-15,39,68),(0,0,0),39000,(.65,.84,1),48,7)
    light((58,-39,59),(0,0,0),52000,(.16,.58,1),14,58)

def build():
    init(9,(0,-103,270),(0,0,6),51,(.125,.162,.198),.26,164)
    felt=mat('0b2637',.12,.58,grain=4)
    guide=mat('487785',.21,.36)
    screw=mat('8397b5',.77,.25)
    box(T((0,0,-2)),(200,115,4),'iron',.75)
    box(T((0,0,.2)),(170,76,.4),felt,.09)
    for i in range(-16,17):
        box(T((i*5,0,.43)),(.074 if i%4==0 else .035,76,.031),guide)
    for j in range(-7,8):
        box(T((0,j*5,.43)),(170,.074 if j%4==0 else .035,.031),guide)
    for a,b in [(-29,7),(43,-10)]:
        for r in [14.3,15.1,21.,29.75]:
            ring(T((a,b,.51)),r,.126,.071,guide)
        for j in range(48):
            box(T((a,b,.52),(0,0,7.5*j))@T((0,21.61,0)),(.17,1.37 if j%4 else 3.5,.085),guide)
    for x in (-77,77):
        box(T((x,0,1)),(5,85,1.6),'navy',.4)
        for j in range(-4,5):
            disc(T((x,9*j,2)),1.03,.47,screw,6)
            disc(T((x,9*j,2.3)),.49,.23,'navy',6)
            box(T((x,9*j+4.5,2)),(1.02,4.25,.49),'mint' if x>0 else 'hot',.1)
    # Northglass on a brass V-stand, gold compass to the light, barrel to the right.
    a=T((-48,-3,16.6),(-90,0,14))
    tri('longspur_northglass_preview',a,'mint',rich=1.3)
    for shift in (0,61):
        t=T((-48,-3,.6),(0,0,14))@T((shift,0,0))
        box(t@T((0,0,3.5)),(7,14,7),'navy',.42)
        for s in (-1,1):box(t@T((0,s*5,6)),(6,2,7),'gold',.35)
    b=T((38,-10.8,11),(-97,0,21))
    tri('tine_twinflash_preview',b,mat('df7bff',.32,.24,2.8),rich=1.3)
    for x,y in [(58,-4),(-61,-7)]:
        box(T((x,y,2.18),(0,0,21)),(7,14,3.25),'navy',.5)
    shrine=T((42,19.2,1))
    disc(shrine,12.26,1.2,'gold',12,.32)
    disc(shrine@T((0,0,1)),11.6,1.48,'navy',12,.3)
    ring(shrine@T((0,0,2)),10,.34,.32,mat('bc70ff',.25,.41,2.7))
    for i in range(12):
        box(shrine@T(a=(0,0,30*i))@T((0,10.7,1.88)),(.54,1.37,.38),'gold',.08)
    tri('focus6',shrine@T((0,0,6.1),(0,0,-19),3.98)@T((9.14,-2.49,-7.56)))
    point((42,19.2,11),444,(.53,.17,1),2.6)
    # Open cartridge tray, setting dials and two fine engraving punches.
    tray=T((-4,-23,1),(0,0,-6))
    box(tray,(31,13,1.15),'gold',.5)
    box(tray@T((0,0,.63)),(30,12,.78),'navy',.42)
    for i in range(-4,5):
        shell=tray@T((i*3,0,2.12),(-90,0,0))
        disc(shell,1.09,6.14,'gold',24,.088)
        disc(shell@T((0,0,-3.2)),1.21,.48,'gold',24,.08)
        disc(shell@T((0,0,3.68)),.825,1.92,'iron',24,.12)
        disc(shell@T((0,0,4.68)),.68,.38,'hot',16,.14)
    for i in range(2):
        q=T((-59,23+i*4,2),(0,90,-18))
        disc(q,1.31,15.5,'gold' if i else 'iron',16,.27)
        disc(q@T((0,0,10)),.43,11,screw,12,.05)
        for j in range(-4,5):ring(q@T((0,0,j*1.48)),1.39,.29,.35,'navy',16,.05)
    for i in (0,1):
        p=T((21+i*5,-16-i*9,1))
        disc(p,4.4,1.1,'iron',56,.22)
        ring(p@T((0,0,.6)),4,.74,.8,'gold',56,.12)
        disc(p@T((0,0,.9)),2.6,1,'glass',8,.18)
    light((-16,-70,57),(-34,-2,14),37000,(1,.51,.18),94,13)
    light((-42,-13,91),(0,0,3),84000,(1,.75,.48),81,26)
    light((39,36,77),(42,0,4),67300,(.37,.76,1),56,11)
    light((-29,69,43),(-34,0,11),57000,(.29,.94,1),33,16)
    light((62,-45,64),(50,0,4),28000,(1,.44,.19),57,16)

for card in args.cards:
    {1:keeps,3:summit,4:signal,7:scored,8:ranks,9:build}[card]()
    out=HERE.parent if args.proof else OUT
    out.mkdir(parents=True,exist_ok=True)
    stem=('Draft' if args.proof else 'Departure')+str(card)
    scene.render.filepath=str(out/(stem+'.png'))
    if args.blend:bpy.ops.wm.save_as_mainfile(filepath=str(HERE/(stem+'.blend')))
    bpy.ops.render.render(write_still=True)
