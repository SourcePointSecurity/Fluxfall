"""Fluxfall - Confluence. Author the dies, pennants and illuminated index directly in Blender 5.3."""
import sys, bpy, math, argparse
from math import sin,cos,radians,pi,atan2,hypot
from pathlib import Path
from mathutils import Vector
from mathutils.geometry import tessellate_polygon
HERE=Path(__file__).resolve().parent
QA=HERE.parent/"QA"
QA.mkdir(exist_ok=True)
ap=argparse.ArgumentParser()
ap.add_argument('--master',action='store_true')
ap.add_argument('--master-only',action='store_true')
ap.add_argument('--draft',action='store_true')
ap.add_argument('--samples',type=int)
ap.add_argument('ids',nargs='*',type=int)
args=ap.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
NAMES=['Dungeon','Summit','Redoubt','Last Signal','Passage','Theatre','Estuary','Pennants','Pockets','Index']
TINT=['26DCD1','61B7FF','FF924D','FFCB58','CE99FF','FF718C','91E277']
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
sc=bpy.context.scene
sc.name='Striking table'
sc.unit_settings.system='METRIC'
sc.unit_settings.scale_length=.01
sc.render.engine='CYCLES'
sc.cycles.device='CPU'
sc.cycles.samples=args.samples or (4 if args.draft else 22)
sc.cycles.max_bounces=5
sc.cycles.use_denoising=True
sc.render.threads_mode='FIXED'
sc.render.threads=1
sc.render.resolution_y=sc.render.resolution_x=256 if args.draft else 768
sc.render.resolution_percentage=100
sc.render.image_settings.file_format='PNG'
sc.render.image_settings.color_mode='RGBA'
sc.render.image_settings.color_depth='8'
sc.render.film_transparent=True
sc.world=bpy.data.worlds.new('Cool pavilion')
sc.world.color=(.079,.117,.215)
sc.view_settings.view_transform='AgX'
sc.view_settings.look='AgX - Medium High Contrast'
sc.view_settings.exposure=-.28
def emitter(p,w,h,e,c,name):
    l=bpy.data.lights.new(name,'AREA')
    l.shape='RECTANGLE';l.size=w;l.size_y=h;l.energy=e;l.color=c
    o=bpy.data.objects.new(name,l)
    sc.collection.objects.link(o)
    o.location=p
    o.rotation_euler=(-Vector(p)).to_track_quat('-Z','Y').to_euler()
def light():
    emitter((-8,10,9),10,3,1750,(1,.83,.61),'Winter sun')
    emitter((10,-7,8),4,8,612,(.68,.85,1),'Reflected sky')
    emitter((-8,-2,1),2,11,1180,(.26,.78,1),'Turquoise rim')
    emitter((6,6,1),3,10,1350,(1,.55,.28),'Amber rim')
    emitter((-2,-8,-1),8,4,855,(1,.66,.33),'Copper bounce')
    emitter((-6,4,16),4,8,388,(1,.95,.83),'Soft box')
light()
data=bpy.data.cameras.new('Flatbed')
data.type='ORTHO';data.ortho_scale=10
cam=bpy.data.objects.new('Catalogue',data)
sc.collection.objects.link(cam);sc.camera=cam
cam.location=(0,-.78125,34)
def rgb(s):return tuple((i/255.)**2.2 for i in bytes.fromhex(s))
def paint(name,s,metal=.1,rough=.3,emit=0,coat=False):
    m=bpy.data.materials.new(name)
    if not m.node_tree:m.use_nodes=True
    b=m.node_tree.nodes.get('Principled BSDF')
    c=rgb(s)
    m.diffuse_color=(*c,1)
    m.metallic=metal;m.roughness=rough
    for k,v in [('Base Color',(*c,1)),('Roughness',rough),('Metallic',metal),('Emission Color',(*c,1)),('Emission Strength',emit),('Coat Weight',.29 if coat else .08),('Coat Roughness',.22)]:b.inputs[k].default_value=v
    if metal>.38:
        t=m.node_tree
        tc=t.nodes.new('ShaderNodeTexCoord');tc.location=(-1020,60)
        grain=t.nodes.new('ShaderNodeTexNoise');grain.location=(-780,60)
        grain.inputs['Scale'].default_value=63
        grain.inputs['Detail'].default_value=2
        t.links.new(tc.outputs['Object'],grain.inputs['Vector'])
        tune=t.nodes.new('ShaderNodeMapRange');tune.location=(-450,160)
        tune.inputs['To Min'].default_value=rough-.048
        tune.inputs['To Max'].default_value=rough+.055
        t.links.new(grain.outputs['Fac'],tune.inputs['Value'])
        t.links.new(tune.outputs['Result'],b.inputs['Roughness'])
        bump=t.nodes.new('ShaderNodeBump');bump.location=(-450,-170)
        bump.inputs['Distance'].default_value=.005
        bump.inputs['Strength'].default_value=.16
        t.links.new(grain.outputs['Fac'],bump.inputs['Height'])
        t.links.new(bump.outputs['Normal'],b.inputs['Normal'])
    return m
iron=paint('Navy gunmetal','243247',.7,.37)
blue=paint('Twilight silver','73879D',.62,.33)
ivory=paint('Opal relief','FFF8DF',.27,.25,.33,True)
amber=paint('Fire gilding','FAB253',.56,.28,.13)
gold=paint('Struck edge','FFDC88',.58,.25,.16)
bronze=paint('Oxidised bronze','995026',.66,.38)
black=paint('Ink trench','081025',.19,.53)
cool=paint('Glacier enamel','13C6E5',.21,.29,.14,True)
hot=paint('Sunset enamel','FF620D',.19,.29,.19,True)
jewel=paint('Ice cap','1CD8F6',.22,.22,.78,True)
beacon=paint('Sun cap','FFAE24',.23,.22,.84,True)
COL=None
def geom(n,v,f,m,b):
    mesh=bpy.data.meshes.new(n)
    mesh.from_pydata(v,[],f)
    assert not mesh.validate(),n
    mesh.update()
    mesh.materials.append(m)
    o=bpy.data.objects.new(n,mesh)
    COL.objects.link(o)
    if b:
        a=o.modifiers.new('Soft cut','BEVEL')
        a.width=b;a.segments=3;a.harden_normals=True;a.angle_limit=.36
        w=o.modifiers.new('Polished flats','WEIGHTED_NORMAL')
        w.keep_sharp=True
    return o
def poly(n,q,z,t,m,b=.025):
    if sum(x*Y-y*X for (x,y),(X,Y) in zip(q,q[1:]+q[:1]))<0:q=q[::-1]
    N=len(q)
    v=[(x,y,Z) for Z in [z,z+t] for x,y in q]
    f=[tuple(range(N-1,-1,-1)),tuple(range(N,2*N))]
    f+=[(i,(i+1)%N,(i+1)%N+N,i+N) for i in range(N)]
    return geom(n,v,f,m,min(b,t*.48))
def at(x,y,r,d):
    a=radians(d)
    return x+cos(a)*r,y+sin(a)*r
def disk(n,x,y,r,z,t,m,b=.025,s=88,off=0):
    return poly(n,[at(x,y,r,off+360*i/s) for i in range(s)],z,t,m,b)
def arc(n,x,y,r,R,start,end,z,t,m,b=.019):
    steps=max(3,int((end-start)/3))
    q=[start+(end-start)*i/steps for i in range(steps+1)]
    return poly(n,[at(x,y,R,a) for a in q]+[at(x,y,r,a) for a in q[::-1]],z,t,m,b)
def bar(n,x,y,w,h,z,t,m,b=.023,d=0):
    a=radians(d)
    return poly(n,[(x+cos(a)*X-sin(a)*Y,y+sin(a)*X+cos(a)*Y) for X,Y in [(-w/2,-h/2),(w/2,-h/2),(w/2,h/2),(-w/2,h/2)]],z,t,m,b)
def facet(n,x,y,w,h,z,t,m,b=.035):
    return poly(n,[(x-w/2,y),(x,y+h/2),(x+w/2,y),(x,y-h/2)],z,t,m,b)
def mirror(q,s):return [(s*x,y) for x,y in q]
def index(lit):
    for i in range(20):
        a=i*18
        m=(jewel if 90<=a<270 else beacon) if lit else iron
        arc('Minute glass',0,0,3.154,3.461,a+1.70,a+16.30,.44,.136,m,.064)
def fade(m,low,high):
    t=m.node_tree
    b=t.nodes.get('Principled BSDF')
    tc=t.nodes.new('ShaderNodeTexCoord');tc.location=(-1100,-380)
    angle=t.nodes.new('ShaderNodeVectorMath');angle.location=(-795,-510)
    angle.operation='DOT_PRODUCT';angle.inputs[1].default_value=(-.51,.64,0)
    t.links.new(tc.outputs['Object'],angle.inputs[0])
    remap=t.nodes.new('ShaderNodeMapRange');remap.location=(-608,-451)
    remap.inputs['From Min'].default_value=-2
    remap.inputs['From Max'].default_value=2
    t.links.new(angle.outputs['Value'],remap.inputs['Value'])
    strip=t.nodes.new('ShaderNodeValToRGB');strip.location=(-378,-488)
    strip.color_ramp.elements[0].color=(*low,1)
    strip.color_ramp.elements[1].color=(*high,1)
    t.links.new(remap.outputs['Result'],strip.inputs['Fac'])
    t.links.new(strip.outputs['Color'],b.inputs['Base Color'])
def gem(n,x,y,w,h,z,t,m):
    p=[(x-w/2,y,z),(x,y-h/2,z),(x+w/2,y,z),(x,y+h/2,z)]
    p.extend((x+.58*(X-x),y+.56*(Y-y),z+t) for X,Y,Z in p[:])
    f=[(3,2,1,0),(4,5,6,7)]
    for i in range(4):f.append((i,(i+1)%4,(i+1)%4+4,i+4))
    return geom(n,p,f,m,.015)
def backing(i):
    global fill,shade
    fill=paint(NAMES[i]+' | vitrified',TINT[i],.11,.28,.27,True)
    shade=paint(NAMES[i]+' | petrol blue',bytes(int(k*.26) for k in bytes.fromhex(TINT[i])).hex(),.22,.39)
    disk('Staked back',0,0,3.915,-.14,.35,iron,.068,16,11.25)
    disk('Gold cast',0,0,3.88,.14,.21,amber,.082,16,11.25)
    disk('Groove',0,0,3.608,.33,.097,black,.035)
    disk('Dial',0,0,3.087,.375,.125,gold,.036)
    disk('Porthole',0,0,2.949,.445,.1,shade,.04)
    field=paint(NAMES[i]+' | midnight','081429',.28,.4)
    c=rgb(TINT[i])
    fade(field,rgb('040B1B'),tuple(v*.092+k for v,k in zip(c,(.003,.009,.027))))
    fade(fill,tuple(v*.54 for v in c),tuple(v*1.08 for v in c))
    disk('Letter space',0,0,2.797,.519,.078,field,.028)
    for d in [0,90,180,270]:
        x,y=at(0,0,3.734,d)
        disk('Scallop',x,y,.176,.35,.142,bronze,.03,6,d)
        disk('Rivet',x,y,.11,.492,.045,gold,.018,6,d)
        disk('Firing pin',x,y,.054,.533,.021,fill,.009,12,d)
    for i in range(48):
        if i%12==0:continue
        d=i*7.5
        x,y=at(0,0,3.554,d)
        bar('Escapement',x,y,.082,.099 if i%3 else .222,.41,.04,gold if i%3==0 else bronze,.008,d)
    for s in [-1,1]:
        q=[(3.34,.99),(3.65,1.37),(4.51,.54),(4.51,-.54),(3.65,-1.37),(3.34,-.99),(3.6,0)]
        poly('Side hasp',mirror(q,s),-.083,.281,bronze,.042)
        for k in [-1,0,1]:
            d=-k*19*s
            bar('Lock tine',s*(4.09-.171*abs(k)),.606*k,.665,.43,.149,.117,amber,.046,d)
            if k:
                bar('Keystone',s*(4.09-.171*abs(k)),.606*k,.362,.224,.255,.068,fill,.024,d)
            else:
                disk('Black washer',s*4.085,0,.189,.251,.067,iron,.022,16)
                disk('Button',s*4.085,0,.139,.31,.093,gold,.026,8,22.5)
                bar('Screw slot',s*4.085,0,.177,.031,.391,.021,bronze,.008,-18*s)
    for i in range(12):
        d=i*30
        x,y=at(0,0,2.851,d)
        disk('Pearl dot',x,y,.047,.545,.037,gold,.012,12)
    for p in range(16):
        d=22.5*p
        if p%4==0:continue
        x,y=at(0,0,3.702,d)
        bar('Coin edge',x,y,.073,.665,.34,.026,bronze,.009,d)
        for s in [-1,1]:
            x,y=at(0,0,3.72,d+s*7.38)
            disk('Hammer mark',x,y,.044,.351,.02,gold,.006,8)
    index(False)

def blade(n,q,m,l=0,b=.091):
    poly(n,q,.586+l*.172,.201,m,b)
def emblem(i):
    if i==0:
        # A split key with a suspended crystal
        for s in [-1,1]:
            q=[(.085,2.45),(1.44,1.27),(1.44,.59),(.38,-.34),(.38,-1.06),(.084,-1.29),(.084,-.04),(.96,.918),(.085,1.827)]
            blade('Split bow',mirror(q,s),ivory)
            blade('Gate fin',mirror([(1.586,-.042),(2.069,.205),(2.13,-.52),(1.506,-.829)],s),gold)
        gem('Jewel',0,.945,1.19,1.22,.59,.24,fill)
        blade('Wards',[(-.417,-.35),(0,-.13),(.417,-.35),(.417,-.9),(1.322,-.9),(1.322,-1.36),(.417,-1.36),(.417,-1.596),(1.16,-1.596),(1.16,-2.02),(.417,-2.02),(0,-2.42),(-.417,-2.02)],ivory,1)
        bar('Shaft',0,-1.163,.239,1.488,.932,.067,fill)
    elif i==1:
        # White summit carved from two slabs, with a prism at dawn
        for s in [-1,1]:
            blade('Mountain',mirror([(.045,1.71),(1.85,-1.713),(1.04,-1.713),(.045,.438)],s),ivory)
            blade('Lower ridge',mirror([(1.12,.267),(1.52,.913),(2.57,-.53),(2.25,-1.11),(1.55,-.179),(1.42,-.357)],s),fill)
            blade('Cloud',mirror([(.07,-2.183),(.94,-2.183),(.643,-2.451),(.07,-2.451)],s),gold)
        for k in [-1,1]:
            for j in range(3):bar('Strata',k*(1.071+.121*j),-1.456,.078,.29,.773,.058,gold,.011,25*k)
        facet('Dawn',0,2.079,.796,.688,.606,.197,gold)
        blade('Bedrock',[(-.702,-1.713),(0,-.107),(.702,-1.713)],fill)
        facet('Flare',0,-1.238,.376,.574,.742,.058,ivory,.01)
    elif i==2:
        # Castle and a spear pointing up
        blade('Merlons',[(-2.09,1.319),(-1.398,1.319),(-1.398,.742),(-.81,.742),(-.81,1.94),(.81,1.94),(.81,.742),(1.398,.742),(1.398,1.319),(2.09,1.319),(2.09,.111),(-2.09,.111)],ivory)
        for s in [-1,1]:
            blade('Bastion',mirror([(.95,-.105),(1.76,-.105),(1.76,-1.105),(.113,-2.369),(.113,-1.593),(.95,-.863)],s),ivory)
        for k in [-1,1]:bar('Spy hole',k*1.364,-.442,.167,.439,.774,.094,bronze,.026)
        blade('Spear',[(-.64,-.59),(0,.353),(.64,-.59),(.218,-.59),(.218,-1.103),(0,-1.32),(-.218,-1.103),(-.218,-.59)],fill,1)
        gem('Pennant',0,1.193,.769,.879,.774,.131,fill)
    elif i==3:
        # Beacon with cut rays
        blade('Lantern cap',[(-1.05,1.31),(0,2.348),(1.05,1.31)],gold)
        bar('Glazed room',0,.72,1.195,.822,.592,.187,fill,.055)
        for k in [-1,1]:bar('Lantern cage',k*.368,.748,.088,.719,.754,.123,gold,.022)
        bar('Balustrade',0,.099,1.97,.371,.599,.182,ivory,.042)
        blade('Lighthouse',[(-.55,-.208),(.55,-.208),(1.159,-1.986),(-1.159,-1.986)],ivory)
        blade('Stripe',[(-.861,-1.289),(.642,-.592),(.823,-1.135),(-1.032,-1.94)],fill,1)
        for s in [-1,1]:
            blade('Sweep',mirror([(.811,.884),(2.12,1.474),(2.568,.564),(.811,.432)],s),ivory)
            blade('Chop',mirror([(1.217,-.461),(2.509,-.461),(2.193,-1.11),(1.533,-1.11)],s),fill)
    elif i==4:
        # Winged trail markers and a gap through a saddle
        for s in [-1,1]:
            blade('Swallow',mirror([(.326,.64),(2.154,1.368),(2.4,.666),(.326,-.161)],s),ivory)
            blade('Feather',mirror([(.326,-.473),(2.365,.35),(1.906,-.643),(.326,-1.25)],s),gold)
            blade('Track',mirror([(.108,-1.512),(1.41,-1.03),(1.106,-1.991),(.108,-2.485)],s),fill)
        blade('Polestar',[(-1.008,1.269),(0,2.561),(1.008,1.269),(.28,1.018),(0,.12),(-.28,1.018)],fill)
        facet('Center stone',0,1.632,.465,.649,.774,.097,ivory)
    elif i==5:
        # Opera mask, parted curtains at the brow
        for s in [-1,1]:
            blade('Mask',mirror([(.033,.821),(2.351,1.452),(2.096,-.361),(1.469,-1.202),(.033,-2.133)],s),ivory)
            blade('Eye cut',mirror([(.294,.215),(1.711,.679),(1.56,.035),(.869,-.341),(.513,-.295)],s),black,1)
            blade('Brow',mirror([(.63,1.179),(1.216,2.169),(1.761,1.663)],s),gold)
            blade('Rouge',mirror([(.918,-.663),(1.674,-.351),(1.312,-.89),(.848,-1.214)],s),fill,1)
        gem('Brow pearl',0,1.719,1.248,1.69,.594,.21,fill)
        facet('Bridge',0,.136,.504,1.751,.715,.173,gold)
        blade('Smile',[(-.643,-.978),(0,-1.203),(.643,-.978),(0,-1.634)],black,1)
    elif i==6:
        # Tide lily and two ripples
        for s in [-1,1]:
            blade('Leaf',mirror([(.269,-.926),(.918,.502),(2.565,1.056),(2.079,-.218),(1.19,-.926)],s),ivory)
            blade('Blade',mirror([(.925,1.069),(1.23,1.974),(1.729,1.371)],s),gold)
            blade('Rill',mirror([(.24,-1.286),(2.077,-1.286),(1.604,-1.741),(.71,-1.741)],s),fill)
        blade('Leaf',[(0,-.689),(-.743,.774),(0,2.5),(.743,.774)],fill)
        gem('Dew',0,.786,.57,1.18,.774,.113,ivory)
        gem('Deepwater',0,-1.986,1.197,1.233, .621,.159,gold)
def pennants(on):
    for s in [-1,1]:
        # Feathered swallowtails. The upper rim stays concealed by the round die.
        plate=gold if on else blue
        color=((cool if s<0 else hot) if on else black)
        blade('Braid',mirror([(.032,-2.842),(1.917,-2.32),(2.879,-5.215),(1.953,-4.979),(1.094,-5.521)],s),plate)
        blade('Enamel',mirror([(.213,-2.913),(1.802,-2.451),(2.644,-5.001),(1.894,-4.78),(1.188,-5.252)],s),color,1)
        for h in ([0.] if s<0 else [-.145,.145]):
            x=1.672-h*.32;y=-4.213+h
            q=[(x+a,y+b) for a,b in [(-.52,.27),(.018,-.061),(.497,-.044),(.57,-.206),(.032,-.257),(-.451,.03)]]
            poly('Stamp',mirror(q,s),.948,.118,ivory if on else iron,.031)
def build(i):
    global COL
    COL=bpy.data.collections.new('%02d - '%i+NAMES[i])
    COL['Die index']=i
    if i<7:backing(i);emblem(i)
    elif i<9:
        pennants(i==7)
        for o in COL.objects:o.location.z=-1.15
    else:index(True)
    return COL
def assemble(groups):
    for i,g in groups.items():
        sc.collection.children.link(g)
        # The individual renders use the same recess. Raise the insert
        # when stacked in the editable master, clearing the dormant glass.
        if i==9:
            for o in g.objects:o.location.z+=.14
        g.hide_render=i!=0 and i not in (7,9)
        g.hide_viewport=g.hide_render
    sc['Instructions']='Show one die collection 00-06 with either 07 (worn) or 08 (empty). Isolate 09 for the overlay.'
    for a in bpy.context.screen.areas:
        if a.type=='VIEW_3D':
            a.spaces.active.region_3d.view_perspective='CAMERA'
            a.spaces.active.overlay.show_overlays=False
            a.spaces.active.shading.color_type='MATERIAL'
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'FestivalMint.blend'),compress=True)
groups={}
if args.master_only:args.master=True
ids=[] if args.master_only else (args.ids or list(range(10)))
for i in range(10):
    if args.master or i in ids:groups[i]=build(i)
    if i not in ids:continue
    sc.collection.children.link(groups[i])
    sc.render.filepath=str(QA/(('Draft' if args.draft else 'Mint')+str(i)+'.png'))
    bpy.ops.render.render(write_still=True)
    sc.collection.children.unlink(groups[i])
if args.master:assemble(groups)
