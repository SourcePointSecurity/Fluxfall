"""Build the twelve original Flight Deck chassis and their studio portraits.

blender -b --factory-startup --python-exit-code 9 --python Art/Keelworks.py -- --write
blender -b --factory-startup --python-exit-code 9 --python Art/Keelworks.py -- --portrait-only
In Blender open Keelworks.blend at the three timeline markers for the animated suits.
"""
from pathlib import Path
from math import cos, pi, sin
import ast
import math
import hashlib
import json
import sys

import bpy
import bmesh
from mathutils import Matrix, Quaternion, Vector

sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Founders import ROSTER, HERE, ROOT, headers
from Operators60Motion import pose

args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
OUT=ROOT/'Content/Models'
FACES=ROOT/'Content/Portraits'
STUDIO=HERE/'Keelworks.blend'
records,take,cache=[],{},{}
far=False

# Use the same body topology, exporter, projection, parental hierarchy, three
# motion clips and lens rig as the last 12 operators. No editing the old scenes.
def library():
    path=HERE/'Operators60Foundry.py'
    source=path.read_text('utf8')
    # The original crew includes single-digit IDs which use 00..09 prefixes in Blender.
    overrides={
        "path=FACES/(p.name+'.png')":"path=FACES/('Keel'+p.name+'.png')",
        "startswith(str(p.i)+' /')":"startswith(f'{p.i:02} /')",
        "scene.render.resolution_x=1120":"scene.render.resolution_x=1344",
        "scene.render.resolution_y=1280":"scene.render.resolution_y=1536",
        "scene.cycles.samples=12":"scene.cycles.samples=16",
        "scene.render.threads=3":"scene.render.threads=5",
        "'Signal Crew'":"'First Watch'",
        "'//Operators60.png'":"'//Keelworks.png'"
    }
    for before,after in overrides.items():
        assert before in source,before
        source=source.replace(before,after)
    names={'fittings','gadget','animate','author','portraits'}
    tree=ast.parse(source)
    tree.body=[f for f in tree.body if isinstance(f,ast.FunctionDef) and f.name in names]
    assert {f.name for f in tree.body}==names
    exec(compile(tree,str(path),'exec'),globals())


def signature(c,x,y,z,r,shape,axis='X'):
    # Each cast has a second representation in miniature on the chest,
    # the control rig, the collar and the weapon charm.
    def point(u,v):
        return (x,y+u*r,z+v*r) if axis=='X' else (y+u*r,x,z+v*r)
    def path(*points):
        for a,b in zip(points,points[1:]):
            rod(c,point(*a),point(*b),.085*r,n=7)
    def circle(rad=1.,a=0,b=360,start=(0,0)):
        arc(c,point(*start),rad*r,.142*r,.117*r,a,b,axis,n=max(8,int((b-a)/18)))
    if shape=='sight':
        path((-.87,.47),(0,-.66),(.87,.47))
        path((-.44,.54),(0,.04),(.44,.54))
    elif shape=='salve':
        path((-.79,0),(.79,0));path((0,-.79),(0,.79))
        circle(.91,18,72);circle(.91,198,252)
    elif shape=='gravity':
        circle(.81,-60,178);circle(.45,66,310)
        path((-.03,-.12),(.07,.05))
    elif shape=='flame':
        path((-.61,-.6),(-.67,-.04),(-.42,.56),(-.21,.1),(.23,.91),(.71,-.11),(.37,-.73),(-.61,-.6))
        path((-.22,-.52),(0,-.17),(.16,-.52))
    elif shape=='phase':
        for u in (-.46,.2):path((u-.16,.65),(u+.5,0),(u-.16,-.65))
    elif shape=='sun':
        circle(.44)
        for i in range(7):
            a=i*2*pi/7
            path((.61*sin(a),.61*cos(a)),(.91*sin(a),.91*cos(a)))
    elif shape=='shield':
        path((-.71,.63),(0,.8),(.71,.63),(.61,-.29),(0,-.86),(-.61,-.29),(-.71,.63))
        path((-.45,.17),(-.09,-.23),(.4,.34))
    elif shape=='well':
        circle(.83);circle(.41,22,277)
        path((-.84,-.33),(-.11,-.12),(.79,.33))
    elif shape=='flight':
        path((-.88,.56),(0,.01),(.88,.56),(.49,-.19),(0,-.58),(-.49,-.19),(-.88,.56))
    elif shape=='kite':
        path((0,.87),(.66,.18),(0,-.73),(-.66,.18),(0,.87))
        path((0,.88),(0,-.73))
    elif shape=='loom':
        for i in range(3):
            a=i*pi/3
            path((.8*sin(a),.8*cos(a)),(-.8*sin(a),-.8*cos(a)))
        circle(.44)
    else:
        assert shape=='bell'
        path((-.73,-.41),(-.52,-.05),(-.45,.52),(0,.76),(.45,.52),(.56,-.05),(.73,-.41),(-.73,-.41))
        path((-.2,-.7),(.2,-.7))


def profile():
    part(hero.name+' / '+hero.power+' faceplate')
    h=hero.i
    # A common bearing, recessed joints and double-wall optics
    # lock all helmets to the same neck seam at z=0.
    band('joint',[(-1.8,-1.,7.,8.),(2.1,0.,11.,10.),(7.8,-1.,12.,12.),(20.,-2.,11.,12.)],20,.83)
    band('shell',[(4.,-2.,10.,11.),(9.,-2.,13.,13.6),(22.,-2.,13.,13.9),(27.1,-3.,9.,11.),(28.5,-3.,6.,7.)],24,.76)
    for s in sides():
        pod(s,(h in (0,3,9,10) and s<0) or h in (2,6))
        for j in range(3):
            fin('iron',[(-8,5+j*2.5),(-6,7+j*2.5),(3,10+j*2.5),(2,8+j*2.5)],
                13.94*s,.75,'chrome')
        curve('cable',[(-11.,8.*s,17.),(-18.,17.*s,6.),(-9.,17.*s,2.),(-6.,8.*s,0.)],1.18,.84)
        pin('trim',(-10.,8.5*s,17.),1.93,3.21,'Y',n=9)
    # Distinct head outlines and lens counts carry through to the roster.
    if h==0:
        # Vega, a swept black gunner helmet with a central amber sight.
        band('shade',[(16.,1.,15.,14.),(23.,0.,15.,14.5),(29.,-3.,11.,12.),(31.,-3.,7.,7.)],18,.61)
        wrap('glass',6.,20.,16.9,16.5,1.04)
        wrap('ridge',17.6,21.1,17.8,17.5,1.08)
        wrap('lamp',11.25,15.8,17.42,17.45,1.03)
        for s in sides():
            half('shell',[(6,13),(9,18),(16,16),(15,11),(10,7),(7,7)],15.1,2.1,s,'trim')
            half('iron',[(3,7),(7,9),(13,8),(11,3),(5,1)],12.7,4.3,s,'chrome')
            rod('trim',(3,s*5,29),(13,s*4,22),.8)
        mask('hollow',[(-5,9),(5,9),(4,1),(-4,1)],15.,4.,'iron')
        for j in range(4):
            pin('chrome',(17.08,-2.7+1.8*j,5),.37,4.,'Z',n=6)
        lens(-10.,21.4,14.95,2.68)
        pin('iron',(-7,15.5,25),.79,16.,'Z')
        pin('lamp',(-7,15.5,33),.94,2.2,'Z')
    elif h==1:
        # Moss. Sterile ceramic cap, articulated mask and twin green lenses.
        band('ivory',[(17.,.8,15.8,15.),(21.,.6,16.,16.),(28.,-1.,12.,13.),(30.,-2.,9.,9.)],24,.63)
        wrap('glass',6.2,18.4,15.76,16.,1.23)
        for s in sides():
            lens(6.75*s,15.16,15.,4.69)
            rod('trim',(11.,10.*s,8.),(16.4,9.*s,4.1),1.26)
            pin('shade',(14.1,9.4*s,5.7),3.3,5.22,n=17)
            loop('chrome',(16.72,s*9.4,5.7),2.9,.81,1.)
        band('shell',[(1.,10.,4.2,5.1),(8.,12.8,5.3,7.),(10.,10.,3.4,3.5)],12,.82)
        for j in range(3):rod('joint',(18.,-3.,4.+j*1.7),(18.,3.,4.+j*1.7),.53)
        pin('shell',(15.4,0.,24.5),4.6,1.77,n=22)
        signature('lamp',16.6,0,24.5,4.12,hero.mask)
    elif h in (2,4,8):
        # Lux, Nyx and Tern are a family of narrow masks. Their distinctive
        # forks, slits and swept wing roots give each a different bearing.
        wrap('glass',4.1,24.,16.3,16.,1.22)
        for s in sides():
            high={2:38.,4:29.,8:35.}[h]
            u=20 if h==8 else 14.6 if h==4 else 17.9
            half('ridge',[(0.,12.),(3.,23.),(u,high),(13.,18.),(7.,10.)],14.,4.7,s,'trim')
            half('shade',[(1.,10.),(5.,6.),(13.,14.),(14.,7.),(8.,2.),(2.,0.)],14.7,3.4,s,'shell')
            half('lamp',[(1.,12.),(3.,15.9),(13.,19.5),(9.,15.7),(4.,12.6)],17.71,1.17,s)
            if h==2:
                rod('flare',(-3.,13.*s,18.),(-7.,24.*s,44.),2.95,.33)
                rod('lamp',(1.,13.*s,21.),(-5.,22.*s,40.),.88,.27)
                lens(11*s,10.,16.,1.64)
            if h==4:
                arc('lamp',(-2,18.*s,16),6.1,1.22,1.6,-121,84,'Y')
                half('flare',[(7.,18.),(11.,28.),(14.,33.),(11.,20.)],7.6,2.,s)
            if h==8:
                for j in range(3):
                    fin('ivory' if j==0 else 'flare',[(5,13+j*4),(-5,18+j*4),(-23,20+j*6),(-8,13+j*4)],
                        s*(14.+j*1.7),2.,'trim')
        mask('trim' if h==8 else 'shell',[(0.,0.),(-3.,14.),(0.,19.),(3.,14.)],17.9,4.12,'iron')
        if h==2:lens(0,24.5,16.97,3.15)
    elif h==3:
        # Flint. Copper exhaust rack, glowing intake and slotted heat shutters.
        band('iron',[(2.,5.,7.,10.),(8.,3.,14.,14.),(22.,2.,14.,14.),(27.,-3.,11.,12.)],16,.46)
        for s in sides():
            fin('flare',[(-10.,23.),(9.,21.),(11.,27.),(-9.,30.)],6.*s,10.,'chrome')
            for j in range(4):
                pin('shade',(-7.+j*4.,5.9*s,29.-j*.6),1.05,6.,'Y',n=7)
            pin('bronze',(14.,s*10.,5.),4.,6.,n=12)
            pin('joint',(17.1,s*10.,5.),3.,1.,n=12)
            loop('lamp',(17.7,s*10.,5.),1.77,.78,.53)
        wrap('hollow',9.,22.,17.2,18.,.86)
        wrap('lamp',12.,18.,17.8,18.1,.79)
        for y in (-9,-6,-3,0,3,6,9):
            rod('shade',(18.85-y*y*.027,y,10.),(18.85-y*y*.027,y,20.),.64)
        mask('shade',[(-8.,10.),(-6.,1.),(6.,1.),(8.,10.)],15.2,3.,'trim')
        for z in (3.,5.,7.):pin('flare',(16.98,0.,z),.49,9.8,'Y')
    elif h==5:
        # Sol. Sunburst crest and a polished red coronet.
        band('flare',[(1.,5.,7.,7.),(8.,4.,13.,12.),(17.,1.,12.,14.),(26.,0.,8.,9.)],22,.72)
        wrap('hollow',9.4,20.,17.08,18.,1.08)
        arc('ridge',(-7.,0.,16.),17.23,3.2,3.1,-90,90,n=35)
        for j in range(9):
            a=(j-4)*.38
            tip=(24.2 if j%2 else 22.9)
            rod('trim',(-7.,14.*sin(a),16+14.*cos(a)),(-8.,tip*sin(a),16+tip*cos(a)),3.06,.38)
            pearl('lamp',(-7.,18.*sin(a),16+18.*cos(a)),1.21)
        for s in sides():
            half('ridge',[(0.,13.),(2.,26.),(13.,32.),(11.,22.),(20.,26.),(12.,16.),(3.,12.)],14.7,3.45,s,'trim')
            half('lamp',[(1.,11.),(6.,16.),(14.,18.),(9.,13.),(4.,11.)],17.64,1.18,s)
            half('shell',[(3.,3.),(4.,9.),(13.,13.),(12.,7.)],13.76,3.05,s,'trim')
        mask('shell',[(0.,0.),(-3.,12.),(0.,17.),(3.,12.)],17.25,4.4,'trim')
        lens(0.,22.6,16.,3.16,'lamp',False)
    elif h==6:
        # Rook. An armored stereoscopic turret with spare optical barrels.
        band('shade',[(2.,1.,11.,10.),(7.,1.,14.,15.),(21.,1.,13.,15.),(25.,1.,10.,13.)],18,.49)
        for s in sides():
            pin('shell',(5.5,8.45*s,16.7),8.6,21.,n=12)
            loop('chrome',(10.,s*8.45,16.7),8.92,1.63,2.11)
            for j in range(3):loop('iron',(4.+j*2,8.45*s,16.7),8.81,.97,1.4)
            lens(8.45*s,16.7,15.,6.28)
            arc('flare',(17.,s*8.45,16.7),8.07,1.27,1.21,42,243)
        mask('shell',[(-9.,9.),(-8.,2.),(8.,2.),(9.,9.)],13.23,6.,'trim')
        for j in range(5):pin('shade',(16.4,-6+j*3.,5.),.87,4.,'Z',n=8)
        pin('trim',(-2.,0.,29.),3.1,4.3,'Z')
        pin('shell',(-3.,0.,31.8),5.2,4.1,'Z',n=16)
        signature('lamp',2.7,0.,31.5,2.67,hero.mask)
    elif h==7:
        # Iris. The aperture ring opens into a single gold iris.
        band('flare',[(0.,3.,6.,7.),(10.,5.,11.,14.),(21.,4.,11.,14.),(30.,0.,4.,8.)],23)
        pin('shell',(9.,0.,16.),14.6,12.,n=25)
        pin('hollow',(15.,0.,16.),12.34,2.26,n=23)
        for j in range(10):
            a=j*2*pi/10
            mask('ridge' if j%2 else 'shell',[(r*sin(a+b),16+r*cos(a+b)) for r,b in
                 ((6.,.24),(10.,-.12),(14.,.09),(13.,.36),(7.,.82))],16.7,1.2,'trim')
        lens(0,16.,16.73,5.87)
        for s in sides():
            fin('shell',[(-6.,12.),(-6.,19.),(-1.,31.),(0.,32.),(4.,19.),(1.,11.)],17.*s,4.,'trim')
            loop('lamp',(0,19*s,16.),4.35,.96,1.28,'Y')
    elif h==9:
        # Briar. Leaf ridges screen a pair of clear green targeting lamps.
        wrap('shade',4.1,22.,16.05,16.06,1.37)
        for s in sides():
            lens(6.8*s,14.7,15.6,3.92)
            half('shell',[(1,14),(1,28),(17,34),(12,24),(18,26),(14,20)],12.9,4.82,s,'trim')
            half('ridge',[(2,7),(9,9),(18,15),(12,5),(3,1)],14.97,2.,s,'trim')
            for j in range(3):
                rod('bronze',(-5.+j*4,11*s,22.),(-14.+j*3,(15.+j*2)*s,33.-j*2.),2.21,.26,n=7)
                pin('lamp',(-12.+j*3,(14.+j*2.)*s,31.-j*2),.77,1.66,'Z')
        mask('flare',[(-3,11),(0,17),(3,11),(0,1)],17.62,3.25,'trim')
        signature('lamp',15.5,0.,23.5,4.78,hero.mask)
    elif h==10:
        # Lyra. White observatory helm with a diamond lens and paired star forks.
        wrap('glass',4.,24.,16.12,16.64,1.17)
        for s in sides():
            half('ivory',[(1.,14.),(2.,30.),(8.,36.),(12.,26.),(18.,27.),(11.,20.)],13.7,4.89,s,'flare')
            half('flare',[(2.,8.),(12.,11.),(17.,18.),(14.,3.),(5.,-.5)],13.6,3.7,s,'trim')
            half('lamp',[(3.,13.),(9.,18.),(14.,18.),(7.,13.)],16.76,1.81,s)
            pearl('lamp',(-1.,19.*s,19.),1.94)
            for j in range(2):
                rod('trim',(-4.,12.*s,21.),(-15.+j*3,16.*s,34.+2*j),1.31,.57)
        mask('trim',[(-3.,13.),(0.,24.),(3.,13.),(0.,5.)],17.54,2.77,'flare')
        lens(0,17.3,19.14,2.85,'lamp',False)
        arc('trim',(-9.,0.,20.),16.32,1.67,1.58,-153,153,n=34)
    else:
        # Beryl. A fluted brass crown and a slatted teal acoustic mask.
        assert h==11
        band('flare',[(.4,0.,7.,9.),(7.,3.,13.,13.),(21.,0.,16.,16.),(29.,-1.,10.,11.)],24)
        band('shell',[(17.,0.,18.,18.),(20.,0.,18.7,18.7),(28.,-1.,11.,12.),(31.,-1.,8.,9.)],26)
        loop('trim',(0.,0.,18.67),18.7,1.35,1.78,'Z')
        wrap('glass',5.,17.,17.26,16.8,1.05)
        for s in sides():
            lens(6.13*s,12.2,16.52,3.74)
            for j in range(3):
                a=.26+j*.46
                rod('trim',(14.9*cos(a),15.9*s*sin(a),21.),(7.77*cos(a),9.68*s*sin(a),29.),.85)
            loop('trim',(1.,18*s,14),6.99,1.87,2.,'Y')
        pin('trim',(-1.,0.,31.),3.26,4.6,'Z')
        pearl('lamp',(-1.,0.,34.),2.48)
        mask('ridge',[(-6.,8.),(-4.,0.),(4.,0.),(6.,8.)],16.,2.96,'trim')
        for j in range(5):
            pin('glass',(17.75,-3.65+1.82*j,4.),.47,4.,'Z')
    finish()


def pack(s):
    part(hero.power+' / '+('port' if s<0 else 'starboard'))
    band('iron',[(-19.,0,3.,4.),(-14.,1,6.,6.),(5.,0,7.,6.),(12.,0,4.,4.)],14,.81)
    yhub(5.*s,-5.,6.72,s)
    k=hero.panels
    if k in ('gun','kiln','salve','net'):
        # Magazine tubes / fire bottles / medical cylinders / catchers.
        for j in range(3 if k=='kiln' else 2):
            x=-4.+j*2.15
            y=(4.+j*6.67)*s
            z=4.+(2-j)*3
            r=4.55 if k=='salve' else 3.88
            pin('shade',(x,y,-1),r+.72,33.,'Z',n=11)
            pin('shell',(x,y,z),r,16.,'Z',n=18)
            pin('ridge',(x,y,z+10.),r*.85,6.,'Z',n=14)
            for a in (-5.,6.,12.):
                loop('trim' if a!=6. else 'lamp',(x,y,z+a),r+.05,.91,1.1,'Z',n=16)
            if k=='gun':
                pin('iron',(x,y,z+16.),1.78,7.3,'Z')
                pin('flare',(x,y,z+20.),2.97,3.8,'Z',n=8)
            elif k=='salve':
                pearl('ivory',(x,y,z+13.),3.75,3.75,4.)
                signature('lamp',x+r+1.2,y,z,3.1,hero.mask)
            elif k=='net':
                for a in range(3):
                    rod('chrome',(x,y,z+12.),(x,(abs(y)+2.-2*a)*s,z+21.-a*2),1.21,.42)
            else:
                pin('bronze',(x,y,z+13.),r,3.52,'Z')
                pin('hollow',(x,y,z+15.),r*.8,1.22,'Z')
                loop('lamp',(x,y,z+15.6),2.64,.78,.84,'Z')
    elif k in ('vane','swarm','stars','bell'):
        r={'vane':13.,'swarm':15.,'stars':16.,'bell':10.}[k]
        y=s*8.
        center=(0.,y,8.)
        loop('shade',center,r+1.76,3.7,3.61)
        loop('trim',(1.,y,8.),r,.95,3.41)
        for j in range(6):
            a=j*pi/3
            arc('lamp',(2.78,y,8.),r+.82,.98,.78,j*60+4,j*60+44,n=8)
            v=(1.,y+r*sin(a),8.+r*cos(a))
            if k=='swarm':
                pearl('flare',v,2.42,2.33,3.1)
                pin('lamp',(3.,*v[1:]),1.32,1.88)
            elif k=='stars':
                rod('chrome',(0.,y,8.),v,.64)
                pearl('lamp',v,1.83)
            elif k=='bell':
                rod('trim',v,(v[0],v[1],v[2]-7-j),.65)
                pin('flare',(v[0],v[1],v[2]-8-j),1.85,4.3,'Z',end=1.11)
            else:
                rod('shell',v,(0.,y+6*sin(a+.6),8.+6*cos(a+.6)),2.33,1.28)
        pin('iron',center,6.8,7.1)
        signature('lamp',4.22,y,8.,5.1,hero.mask)
    else:
        for j in range(4 if k=='glider' else 3):
            high=dict(fork=32.,glider=31.,knife=24.,kite=26.)[k]
            spread=(high-j*3.9 if k=='glider' else 22.+j*2.3)
            end=(spread,high-j*10.6)
            width=6.+(j%2)*2
            half('ridge' if j==0 else 'shell',[(0.,-11.-3*j),(4.,10.-3*j),
                 (end[0]-width,end[1]-1.),end,(end[0]-1.,end[1]-width),(6.,-5.-j*4.)],
                 -5.+j*2.37,3.04,s,'trim')
            rod('lamp',(-3.+j*2.37,6.*s,3.-3*j),(-3.+j*2.37,(end[0]-3.)*s,end[1]-3.),.68,.37)
            if k=='kite':
                pearl('flare',(-2.+j*2.37,end[0]*s,end[1]),1.93)
    finish()


library()
headers()
if '--portrait-only' in args:
    bpy.ops.wm.open_mainfile(filepath=str(STUDIO))
elif '--write' in args:
    author()
    assert len(records)==252
    count=sum(r['triangles'] for r in records)
    assert len({r['file'] for r in records})==len(records)
    print('Keelworks PASS',len(records),'parts',count,'triangles',flush=True)
else:
    raise ValueError('Pass --write or --portrait-only')
if '--portraits' in args or '--portrait-only' in args:
    portraits()
