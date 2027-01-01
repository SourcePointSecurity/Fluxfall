"""Author and export Signal Crew.

blender --background --factory-startup --threads 3 --python-exit-code 1 \
    --python Art/Operators60Foundry.py -- --portraits
Supply --resume to retain finished portrait files. With --portrait-only,
load the previously saved scene. Select specific pilots by name as needed.
"""
from pathlib import Path
from math import cos, pi, sin
import ast
import math
import sys

import bpy
import bmesh
from mathutils import Matrix, Quaternion, Vector

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from Operators60 import ROOT, HERE, ROSTER
from Operators60Motion import pose

args = sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
OUT = ROOT/'Content/Models'
STUDIO = HERE/'Operators60.blend'
FACES = ROOT/'Content/Portraits'
records, take, cache = [], {}, {}
far = False


def fittings():
    """Share the suit pattern, human face topology and Unreal export contract.

    The first foundry is a Blender entry script with scene-reset and QA I/O
    at module level. Read just these named modeling functions, preserving
    the frozen project's paths and startup behavior.
    """
    library = HERE/'Operators48Foundry.py'
    use = set(('material part face layer close finish loft shell rod pin conduit tube plate '
               'fin mask arc band pearl curve half loop dial yhub sides torso arm belt leg '
               'dais lens pod chute wrap face_human mantle tasset').split())
    tree = ast.parse(library.read_text(encoding='utf-8-sig'), filename=str(library))
    tree.body = [f for f in tree.body if isinstance(f, ast.FunctionDef) and f.name in use]
    assert use == {f.name for f in tree.body}
    exec(compile(tree, str(library), 'exec'), globals())


# Short strokes form silhouettes that stay recognizable on a tiny pin.
# The same tooling stamps the collar crest, tactical pack and brass dial.
def signature(c, x, y, z, r, shape, axis='X'):
    def line(*points, width=.088):
        for a, b in zip(points, points[1:]):
            path = [(x,y+u*r,z+v*r) if axis=='X' else (y+u*r,x,z+v*r) for u,v in (a,b)]
            rod(c, *path, width*r, n=7)

    def ring(radius, a=0, b=360, x0=0., y0=0.):
        center = (x,y+x0*r,z+y0*r) if axis=='X' else (y+x0*r,x,z+y0*r)
        arc(c,center,radius*r,.126*r,.108*r,a,b,axis,n=max(5,int((b-a)/20)))

    if shape == 'aris':
        for j in range(5):
            a = (j-2)*.56
            line((0,-.46), (.91*sin(a),.92*cos(a)-.09))
        ring(.24,90,270,0,-.45)
    elif shape == 'beck':
        line((-.63,-.36),(-.42,.24),(-.28,.55),(.28,.55),(.42,.24),(.63,-.36),(-.63,-.36))
        ring(.16,80,280,0,-.46)
        ring(.85,285,435)
    elif shape == 'ceto':
        for j in range(3):
            a = j*2*pi/3
            ring(.28,0,360,.53*sin(a),.53*cos(a))
            line((0,0),(.22*sin(a),.22*cos(a)))
    elif shape == 'dian':
        for s in (-1,1):
            line((.73*s,.65),(-.72*s,-.7))
            line((.77*s,.21),(.77*s,.69),(.29*s,.69))
    elif shape == 'enzo':
        ring(.82,30,150)
        ring(.82,210,330)
        line((0,.87),(.45,0),(0,-.87),(-.45,0),(0,.87))
        line((-.8,0),(.8,0))
    elif shape == 'faye':
        for s in (-1,1):
            line((.08*s,.06),(.74*s,.71),(.6*s,-.17),(.15*s,-.72),(.08*s,.06))
    elif shape == 'goro':
        line((0,.79),(.72,.53),(.57,-.24),(0,-.84),(-.57,-.24),(-.72,.53),(0,.79))
        line((-.37,.17),(0,-.18),(.37,.17))
    elif shape == 'hali':
        for radius in (.25,.54,.83):
            ring(radius,-90,90)
        line((-.73,-.34),(0,-.58),(.73,-.34))
    elif shape == 'ivar':
        for k in (-1,0,1):
            u = k*.47
            line((u,.84-abs(k)*.28),(u,-.85+abs(k)*.28))
            line((u-.14,.42-abs(k)*.28),(u,.84-abs(k)*.28),(u+.14,.42-abs(k)*.28))
    elif shape == 'lumi':
        ring(.82,35,323)
        line((0,.58),(0,-.5),width=.13)
        line((-.44,0),(.44,0),width=.13)
    elif shape == 'pax':
        for j in (-.34,.34):
            line((-.69,j-.18),(0,j+.26),(.69,j-.18),width=.12)
        line((-.23,-.72),(.23,-.72))
    elif shape == 'yara':
        aa = [i*.32 for i in range(32)]
        line(*[((.12+.073*t)*sin(t),(.12+.073*t)*cos(t)) for t in aa],width=.062)
    else:
        raise ValueError(shape)


def face_worker():
    tall = hero.key in ('beck','ivar')
    band('joint',[(-1.5,0,8,9),(4,0,11,11),(16,-2,13,14),(23,-2,8,10)],18,.7)
    for s in sides():
        pod(s,tall and s<0)
    if hero.key=='beck':
        # Counterweighted clapper and polished flared brass bell.
        band('shell',[(2.,.5,11,12),(6,1,15,15),(18,0,15,16),(26,-2,11,13),(28,-2,6,8)],24)
        band('ridge',[(19,0,18,18),(20,0,19,19),(22,0,15,16),(29,-2,10,11),(32,-2,5,6)],24)
        loop('trim',(0,0,19.7),18.5,1.72,1.72,'Z')
        pin('trim',(-2,0,33),3.85,3.1,'Z')
        wrap('glass',7.4,18.1,17.3,17,1.1)
        for s in sides():
            lens(s*6,12.7,16.5,2.68)
            fin('trim',[(12,6),(16,2),(19,3),(18,8)],s*5.5,2.5,'iron')
        pearl('flare',(17,0,4),3.1)
    elif hero.key=='enzo':
        # Double-gimbal deep diving helmet with central pressure gauge.
        pearl('shell',(-2,0,16),16,17,16.8,n=24,k=15)
        pin('trim',(9.,0,15),14.7,7.,n=20)
        pin('hollow',(13.,0,15),13.6,3.,n=24)
        pearl('glass',(14,0,15),5.2,12.8,12.8,n=24,k=12)
        loop('chrome',(14.7,0,15),12.8,1.1,1.27)
        for j in range(12):
            a=j*pi/6
            pin('joint',(14,13.52*sin(a),15+13.52*cos(a)),.74,2,n=6)
        lens(-3.9,16.3,18.3,4.41)
        for j in range(3):
            lens(5.,11.8+4.3*j,18.68,1.41,'lamp',False)
        for s in sides():
            curve('flare',[(-11,6*s,29),(-18,15*s,35),(-17,20*s,12),(-3,16*s,12)],1.66)
    elif hero.key=='goro':
        # Thick interlocking sluice doors shelter a single vertical lens.
        band('shell',[(1.,2,11,11),(5,1,16,15),(20,-1,18,17),(26,-2,17,17),(29,-5,11,12)],12,.53)
        for s in sides():
            half('ridge',[(3,3),(11,6),(17,18),(15,28),(5,31),(2,24)],16.6,4.,s,'trim')
            for j in range(3):
                rod('shade',(20.,s*5.,12+4*j),(20.,s*11.,14+4*j),.81)
            fin('flare',[(-14,23),(-6,35),(11,30),(15,25)],s*8.,3.4,'trim')
        mask('glass',[(-3.,7),(0,3),(3.,7),(3,25),(0,29),(-3,25)],18.,2.)
        for j in range(4):
            pin('lamp',(19.6,0,9.5+j*4.46),1.53,1.48,n=8)
    elif hero.key=='ivar':
        # Semaphore hood. The folded flags double as antenna grounds.
        band('shade',[(1,4,8,8),(11,1.,14,11),(24,-2,14,13),(30,-6.,8.,9.)],12,.68)
        for s in sides():
            half('ridge',[(0,3),(13.,15.),(11.5,23),(4.,15),(0,12)],13.4,3.,s,'trim')
            half('shell',[(0,21),(9,19),(16,24),(12,31),(6,33),(0,29)],9.5,6.,s,'trim')
            lens(s*6.2,17.18,15.,3.23)
            rod('chrome',(-4,14*s,18),(-8.,17*s,35),.96,.59)
            fin('flare',[(-8,35),(-19,34),(-15,31),(-18,28),(-6,29)],s*17,1.54,'trim')
        fin('trim',[(11.,19),(20,16),(23.,8),(11.,9)],0,4.4,'shade')
        arc('lamp',(15.3,0,21.1),4.6,1.02,1.2,-64.,64.)


def face_rayfolk():
    # Large dark eyes over a soft shell. The space behind the frontal plane
    # carries the species' most visible silhouette, including in shoulder view.
    key=hero.key
    wide=key in ('faye','lumi')
    band('skin',[(-1,0,7,8),(4.,3.,10,12),(8.,2,12,14),(16.,0.,14,16 if wide else 14),
                 (23,-1,13,13),(27,-2,8.,9.)],24,.84)
    band('shade',[(0.,0,10.,10.),(2.,0,12.,12.),(4.,0,11.,11.)],22)
    loop('trim',(0,0,2.6),11.55,.87,1.74,'Z')
    for s in sides():
        a=7.4*s
        pearl('line',(10.5,a,16),4.69,5.28,5.52,n=16,k=10)
        pearl('glass',(12.,a,16.5),4.32,4.87,4.87,n=16,k=10)
        lens(a,16.,15.9,2.91 if wide else 2.64)
        curve('hair',[(13,2*s,20),(12,7*s,24),(9,13*s,22),(5,17*s,18)],.86,.26)
        for j in range(3):
            pearl('lamp',(13.-j*.7,(5.6+j*2.)*s,10.5-j*.32),.65-.09*j,n=8,k=4)
        curve('line',[(14,0,7.4),(14.2,1.91*s,7.1),(13.,4.85*s,7.89),(12.,6.3*s,8.8)],.29,.11)
        pearl('nose',(13.6,1.31*s,11.),1.,1.23,1.62)
        pin('line',(14.63,1.4*s,10.6),.38,.4,n=8)
    if key=='ceto':
        for j in range(-4,5):
            u=j/4
            top=33.2-abs(j)*1.46
            x=-5+7*cos(u*pi)
            curve('hair',[(6.,u*9,22),(11,u*11,29),(-7.,u*24,35),(x,u*20.,top)],2.21,1.02)
            pearl('flare' if j%2 else 'ridge',(x,u*20.,top),2.7,n=10,k=6)
            pearl('lamp',(x+1.57,u*20,top+1.96),.72,n=8,k=4)
        for s in sides():
            half('flare',[(12,10),(19,14),(22.,13),(19.,6),(12.,5)],0.,4.,s,'trim')
    elif key=='faye':
        for s in sides():
            half('flare',[(2,21),(7,29),(24,31),(18,20),(23,10),(13,11)],-3.,6.,s,'trim')
            half('ridge',[(8,23),(20.,32),(14,36),(4,31)],3.1,3.61,s,'lamp')
            for j in range(4):
                curve('hair',[(0,11*s,21+j),(-13.,21*s,25+j),(-24.,17.*s,24-j),(-20.,12*s,11.-j*3)],1.2,.54)
                pearl('lamp',(-20.,12*s,11.-j*3),1.11,n=8,k=4)
        mask('trim',[(0,19),(-3.5,24),(0,29),(3.5,24)],12.,1.74)
        lens(0,24,13.1,1.5,'lamp',False)
    elif key=='lumi':
        band('hair',[(22,-5,12.,15),(26,-3.,18,20.),(32.,-3.,14,16.),(35.,-3.,7.,9.)],24)
        loop('ridge',(-3.,0,26),18.14,2.11,2.51,'Z')
        for j in range(12):
            a=j*pi/6
            pearl('lamp',(-3.+15*cos(a),15*sin(a),29.3),1.27,n=9,k=4)
        for s in sides():
            for j in range(3):
                y=(16.+j*1.89)*s
                curve('flare',[(0.,y,26.),(-7.,y,16),(5.,y,9),(-4.-4*j,y,1.34+2*j)],1.5,.33)
                pearl('lamp',(-4.-4*j,y,1.34+2*j),1.24,n=10,k=5)
        arc('lamp',(14,0,22),3.34,.7,.73,-87,87)
    elif key=='yara':
        for s in sides():
            y=15.32*s
            pin('shade',(-5.,y,20.),12.,3.31,'Y')
            loop('trim',(-5,y+s*1.8,20),11.56,.84,.84,'Y')
            for j in range(3):
                arc(('ridge','flare','lamp')[j],(-5.,y+s*2.,20+j),10.-j*3.29,1.78,1.92,
                    -60+j*72.,236+j*72.,'Y',n=28)
            curve('hair',[(2,5*s,24),(-3,12*s,43),(-18,7*s,34),(-18,11*s,27)],3.72,1.1)
            half('ridge',[(0,24),(9,23),(13,28),(8.,33),(0,30)],7,4,s,'trim')
        signature('lamp',11.8,0,26.,4.3,key)


def profile():
    part(hero.name+' / '+hero.mask)
    if hero.kind=='pilot':
        face_human(hero.mask)
        if hero.key=='aris':
            # Segmented golden sunrise over the braid.
            for j in range(-3,4):
                a=j*.37
                rod('trim',(-5,11*sin(a),19+11*cos(a)),(-11,21*sin(a),19+17*cos(a)),1.23,.8)
                pearl('lamp',(-11,21*sin(a),19+17*cos(a)),1.52,n=8,k=5)
            for s in sides():
                half('flare',[(10.,11),(16.,20),(21.,27),(19.,13)],-4.,3.7,s,'trim')
        elif hero.key=='dian':
            # Red signaling sash with a rangefinder over the left temple.
            band('shell',[(20.7,-1.,16.,15.5),(24.4,-1.,17.,16.35),(26.1,-1.,16.5,16.)],20)
            rod('trim',(8,-13.,20.),(15,-7.,17.1),1.43)
            lens(-6.7,15.61,15.6,4.26,'lamp',False)
            for j in range(2):
                curve('flare',[(-5.,12.,23.),(-18,19.,23.),(-24.,16.,8),(-21,19.,5.-j*4.)],1.42,.64)
        elif hero.key=='hali':
            for s in sides():
                y=16.81*s
                for j in range(2):
                    loop('trim' if j else 'flare',(-1.,y+j*s*1.4,15.),8.4-j*2.3,1.64,1.42,'Y')
                signature('lamp',y+2.49*s,-1.,15.,5.6,hero.key,'Y')
                arc('trim',(-1,0,15.),17.,1.14,4.,-80,80)
        elif hero.key=='pax':
            # Extend the insulated collar through the workshop head pivot.
            band('joint',[(-1.21,0.,8.64,9.21),(3.48,0.,9.13,9.67),(5.4,0.,8.24,8.82)],18,.88)
            loop('trim',(0.,0.,2.3),9.32,.88,.62,'Z')
            wrap('flare',19.9,24.15,17.1,17.2,1.21)
            for s in sides():
                lens(6.36*s,23.,16.5,4.65,'lamp',False)
                half('trim',[(3,8),(10,9),(14,12),(11,4),(5,4)],13.7,1.6,s,'shade')
    elif hero.kind=='robot':
        face_worker()
    else:
        face_rayfolk()
    finish()


def pack(s):
    part(hero.power+' / vanes '+('port' if s<0 else 'starboard'))
    band('shade',[(-24.,0,3.,4.),(-18.,0,6.,6.),(6.,0,7.,6.),(11.,0,5.,3.)],12,.68)
    yhub(5.*s,-6.,6.81,s)
    key=hero.key
    if key in ('aris','dian','ivar'):
        for j in range({'aris':5,'dian':2,'ivar':3}[key]):
            a={'aris':.32*j,'dian':.37+.82*j,'ivar':.13*j}[key]
            y=3.5+(j*5.6 if key=='ivar' else 0)
            length={'aris':33,'dian':36,'ivar':30-j*5}[key]
            end=y+length*sin(a)
            high=length*cos(a)-4.
            half('ridge' if j%2 else 'shell',[(y,-3.),(end-3.,high-6.),(end,high),
                 (end+4.,high-7.),(y+4.,-8.)],-2*j,2.,s,'trim')
            rod('lamp',(-2*j+1.63,(y+2.3)*s,0),(-2*j+1.63,end*s,high-5),.62,.31)
    elif key in ('beck','goro','pax'):
        # Folding block, shield and truck grille.
        width={'beck':14.,'goro':20.,'pax':11.2}[key]
        for j in range(3):
            z=16.-j*12.
            half('ridge' if j==0 else 'shell',[(0.,z-11.),(0.,z+4.),(width,z+8.),
                 (width+1,z-3.),(width*.5,z-9.)],-3.+2*j,8.,s,'trim')
            rod('lamp',(2.+2*j,2.*s,z),(2.+2*j,width*.85*s,z+3.),.86)
        if key=='beck':
            for j in range(2):
                pin('flare',(-4.,s*(3.+j*7),17.),2.61,18.+j*4,'Z')
                loop('chrome',(-4.,s*(3.+j*7),26.+2*j),2.67,.91,1.,'Z')
    elif key in ('ceto','enzo','lumi'):
        count={'ceto':3,'enzo':1,'lumi':2}[key]
        for j in range(count):
            r={'ceto':7.,'enzo':15.,'lumi':10.}[key]
            center=(-4.,(7.+(j%2)*10)*s,14.-j*12)
            pin('shell',center,r,6.,n=20)
            loop('trim',(-.91,*center[1:]),r,1.37,1.5)
            loop('lamp',(-.64,*center[1:]),r*.76,.81,.97)
            lens(center[1],center[2],0.,r*.4,'lamp',False)
            if key=='enzo':
                for k in range(5):
                    a=k*pi/4
                    pin('flare',(-4.,(7.+14.*sin(a))*s,14+14.*cos(a)),1.82,7.38,n=9)
    else:
        for j in range(3):
            y=(6.+j*4)*s
            z=30.-j*11
            if key=='hali':
                arc('ridge',(-3.,y,4.),19.-j*3,3.2,4.,-150,125,'Y')
                arc('lamp',(-3.,y+s*2.1,4.),19.-j*3,1.,.9,-91,60,'Y')
            else:
                reach=34-j*4 if key=='faye' else 23.+j*2.
                half('flare' if j==1 else 'ridge',[(0,-12.),(5.,z-4.),(reach,z+4.),(reach-7.,z-8.),(4.,-15.)],
                     -5.+j*2.4,3.,s,'trim')
                rod('lamp',(-3.+j*2.4,6.*s,z-6),(-3.+j*2.4,(reach-5)*s,z),.53)
    finish()


def gadget():
    part(hero.power+' / control')
    count=5+hero.i%6
    pin('shade',(-1.,0.,0.),7.76,3.42,n=count)
    pin('glass',(1.1,0.,0.),6.45,2.38,n=18)
    loop('trim',(2.24,0.,0.),6.58,.81,.91)
    signature('lamp',2.92,0.,0.,5.88,hero.rune)
    for j in range(count):
        u=2*pi*j/count
        v=u+(0.19 if hero.i%2 else -.22)
        r=10.+.72*sin(j+hero.i)
        a=(0.,7.22*sin(u),7.22*cos(u))
        b=(-1.-2.7*cos(j),r*sin(v),r*cos(v))
        rod('ridge',a,b,1.42,.53,n=7)
        pin('lamp',b,.73,1.68,n=9)
        a0=j*360/count
        arc('trim' if j%2 else 'flare',(0.,0.,0.),10.15,1.26,1.73,a0,a0+251/count,n=7)
    finish()


def animate():
    previous = {}
    for frame in range(144):
        for j,(parent,location,q) in pose(hero, frame).items():
            body=links[j]
            assert parent==body['parent_joint']
            body.rotation_mode='QUATERNION'
            if j in previous and q.dot(previous[j])<0:
                q.negate()
            previous[j]=q
            body.location=location
            body.rotation_quaternion=q
            body.keyframe_insert('location',frame=frame+1)
            body.keyframe_insert('rotation_quaternion',frame=frame+1)
    for j,o in enumerate(links[:18]):
        o.animation_data.action.name=f'{kind:02} / {hero.name} / {j:02}'


def author():
    global scene, hero, kind, swatch, mats, coll, links, rig, tile
    fittings()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=.01
    scene.unit_settings.length_unit='CENTIMETERS'
    with bpy.data.libraries.load(str(HERE/'Operators48.blend'),link=False) as (source,target):
        target.images=[n for n in source.images if n.startswith('T_OpWeave')]
    tile=target.images[0]
    assert tile.packed_file and tuple(tile.size)==(4096,4096)
    tile.colorspace_settings.name='Non-Color'
    tile.alpha_mode='CHANNEL_PACKED'
    for index,hero in enumerate(ROSTER):
        kind=hero.i
        swatch=hero.colors
        mats=[material(hero,label,v) for label,v in swatch.items()]
        coll=bpy.data.collections.new(f'{kind:02} / {hero.name} / {hero.power}')
        scene.collection.children.link(coll)
        rig=bpy.data.objects.new(hero.name+' / root',None)
        coll.objects.link(rig)
        rig.location=(0.,(index%4-1.5)*155.,(1-index//4)*212.)
        rig.rotation_euler.z=.13 if index%2==0 else -.15
        rig.empty_display_size=12.
        rig.empty_display_type='CIRCLE'
        rig['pilot_id']=kind
        rig['performance']='1..80 deck    81..104 pursuit    105..144 cast'
        for j,(parent,loc,rot) in pose(hero,0).items():
            take[kind,0,j]=parent,None
        links=[]
        torso()
        profile()
        arm(-1)
        arm(1)
        pack(-1)
        pack(1)
        gadget()
        belt()
        leg(-1)
        leg(1)
        dais()
        assert len(links)==21
        animate()
        print('Authored',kind,hero.name,sum(r['triangles'] for r in records if r['k']==kind),
              'triangles',flush=True)
    scene.frame_start=1
    scene.frame_end=144
    for n,t in [('Flight deck',1),('Pursuit',81),('Discharge',105),('Apex',120),('Recover',135)]:
        scene.timeline_markers.new(n,frame=t)
    scene.frame_set(16)
    scene.render.fps=24
    scene.render.engine='BLENDER_WORKBENCH'
    scene.render.resolution_x=2160
    scene.render.resolution_y=2160
    scene.render.resolution_percentage=100
    scene.render.filepath='//Operators60.png'
    scene.display.shading.color_type='MATERIAL'
    scene.display.shading.light='STUDIO'
    scene.display.shading.studio_light='paint.sl'
    scene.display.shading.show_cavity=True
    scene.display.shading.cavity_type='BOTH'
    scene.display.shading.show_shadows=True
    scene.world=bpy.data.worlds.new('Drydock')
    scene.world.color=(.012,.023,.041)
    camera=bpy.data.objects.new('Signal Crew',bpy.data.cameras.new('Gallery'))
    scene.collection.objects.link(camera)
    scene.camera=camera
    camera.data.type='ORTHO'
    camera.data.ortho_scale=661.
    camera.location=(840.,52.,128.)
    camera.rotation_euler=(Vector((0.,0.,89.))-camera.location).to_track_quat('-Z','Y').to_euler()
    scene.render.threads_mode='FIXED'
    scene.render.threads=3
    scene.cycles.device='CPU'
    bpy.ops.wm.save_as_mainfile(filepath=str(STUDIO),compress=True,relative_remap=False)


def portraits():
    # Five broad sources keep enamel highlights clear on a dark HUD.
    scene=bpy.context.scene
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU'
    scene.render.threads_mode='FIXED'
    scene.render.threads=3
    scene.cycles.use_denoising=True
    scene.cycles.samples=12
    scene.cycles.max_bounces=4
    scene.cycles.diffuse_bounces=2
    scene.cycles.glossy_bounces=2
    scene.cycles.use_adaptive_sampling=True
    scene.cycles.adaptive_threshold=.075
    scene.render.image_settings.file_format='PNG'
    scene.render.image_settings.color_mode='RGBA'
    scene.render.film_transparent=True
    scene.render.resolution_x=1120
    scene.render.resolution_y=1280
    scene.render.resolution_percentage=100
    scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.view_settings.exposure=.36
    scene.world.color=(.31,.35,.48)
    cam=scene.camera
    fixtures=[]
    for label,pos,power,tint,radius in [
      ('Dawn',(145,-88,161),593000,(1.,.89,.74),161),
      ('Fill',(93,168,84),367000,(.52,.79,1.),144),
      ('Edge',(-118,39,146),731000,(.21,.82,.95),95),
      ('Low',(-77,-138,43),534000,(1.,.51,.24),65),
      ('Bounce',(122,18,-95),137000,(.59,.64,.87),124)]:
        light=bpy.data.lights.new(label,'AREA')
        light.energy=power
        light.color=tint
        light.shape='DISK'
        light.size=radius
        item=bpy.data.objects.new(label,light)
        scene.collection.objects.link(item)
        fixtures.append((item,Vector(pos)))
    use=[p for p in ROSTER if p.name in args] or ROSTER
    for p in use:
        path=FACES/(p.name+'.png')
        if '--resume' in args and path.is_file() and path.stat().st_size>50000:
            continue
        for group in scene.collection.children:
            group.hide_render=not group.name.startswith(str(p.i)+' /')
            if group.hide_render:
                continue
            for obj in group.objects:
                if obj.type=='EMPTY':
                    root=obj
                    continue
                j=obj['joint']
                obj.hide_render=11<=j<=17 or j>=19
                if j==18:
                    obj.hide_set(False)
                    obj.location=(0.,0.,138.08)
        frame=7+(p.i*17)%70
        scene.frame_set(frame)
        focus=Vector(root.location)+Vector((0.,-1.3,129.))
        side=.43 if p.helm in (0,2,5,7,9) else -.06
        cam.location=focus+Vector((730.,730*side,43.))
        cam.rotation_euler=(focus-cam.location).to_track_quat('-Z','Y').to_euler()
        bpy.context.view_layer.update()
        view=cam.matrix_world.inverted()
        points=[]
        for obj in root.users_collection[0].objects:
            if obj.type!='MESH' or obj.hide_render:
                continue
            mat=view@obj.matrix_world
            points.extend(mat@v.co for v in obj.data.vertices)
        x,y=[(min(q[axis] for q in points),max(q[axis] for q in points)) for axis in (0,1)]
        cam.location+=cam.rotation_euler.to_matrix()@Vector((sum(x)*.5,sum(y)*.5,0.))
        cam.data.ortho_scale=max((x[1]-x[0])*8./7.,y[1]-y[0])*1.125
        for obj,offset in fixtures:
            obj.location=focus+offset
            obj.rotation_euler=(focus-obj.location).to_track_quat('-Z','Y').to_euler()
        print('Capturing',p.name,p.power,frame,flush=True)
        scene.render.filepath=str(path)
        bpy.ops.render.render(write_still=True)


if '--portrait-only' in args:
    bpy.ops.wm.open_mainfile(filepath=str(STUDIO))
else:
    author()
if '--portraits' in args or '--portrait-only' in args:
    portraits()
