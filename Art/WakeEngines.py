"""Chainwright and Cinder Heron. +X is the muzzle line, dimensions in cm.
The paired action study is independent of the field and contains no imported assets.
"""
import sys
from pathlib import Path
from math import pi,cos,sin,exp,atan2
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Zephyr as z
from Zephyr import cube,arc,ball,pipe,beam,polar,spokes,leaf,tr,add,mul,sub,D,M,A,I,C,G,L,F,B,S,Q
crane='shuttle ring cab derrick pulley drum anchor buckle track track'.split()
crane+=['roller']*6+['rod','rod','guard','guard','fly','vent','vent']+['chain']*10+['rope','trace']
bird='keel crop spine face bill jaw plume plume caudal torch'.split()
bird+=['sail','sail']+['flight']*10+['upper','hock','foot']*2+['seed']*3+['rudder','rudder','comb','bead']
assert len(crane)==len(bird)==35
names=[crane,bird]
palettes=['101526 283e50 476972 f8e5ac 984121 ed9235 074c60 32bfbe a4b1a7',
          '1f0e27 401e39 723844 f8dfb6 c35b38 f5a947 245356 4edbbb c73448']
def start(key):
    z.setup(0,key);z.stem='lastwatch_'+key;z.colors=(palettes[int(key in bird)]+' fff0ff ff355c').split()
def end():z.write((0,0,0))
def hub(x,y,t,rad,width,col,n=12):
    beam((x,y-width*.5,t),(x,y+width*.5,t),rad,col,n)
def wheel(x,y,t,r,col):
    hub(x,y,t,r,12,col,16)
    for s in [-1,1]:
        hub(x,y+s*7,t,r*.77,5,D,10)
        hub(x,y+s*10,t,r*.53,5,C,10)
        hub(x,y+s*12,t,r*.25,6,I,6)
        for a in spokes(5):
            hub(x+r*.66*cos(a),y+s*10,t+r*.66*sin(a),r*.08,3,B,5)
def disc(x,y,t,r,wide,col,n=12):
    beam((x-wide*.5,y,t),(x+wide*.5,y,t),r,col,n)
def band(origin,r,w,t,offset,col,n=9):
    i=len(z.pts)
    arc((0,0,0),r,-.43*pi,.43*pi,w,t,col,n)
    z.pts[i:]=[add(origin,(h,x*cos(offset)-y*sin(offset),x*sin(offset)+y*cos(offset))) for x,y,h in z.pts[i:]]
def plate(x,y,t,width,height,tint):
    cube((x,y,t),(7,width,height),D)
    cube((x+4,y,t),(4,width-6,height-6),tint)
    for side in [-1,1]:
        for end in [-1,1]:
            disc(x+6,y+side*(.5*width-5),t+end*(.5*height-5),1.85,3,I,5)
def track():
    start('shuttle')
    for h,dx,dy,dz,c in [(-23,188,134,15,D),(-9,226,151,20,M),(3,238,154,7,G),
                         (12,217,148,12,D),(20,213,134,7,F)]:
        cube((0,0,h),(dx,dy,dz),c)
    for s in [-1,1]:
        for j in range(-3,4):
            cube((j*31,s*78,-3),(27,16,30),A)
            cube((j*31,s*87,-7),(23,4,6),D)
            cube((j*31,s*89,3),(21,4,5),G)
            for i in [-1,1]:hub(j*31+i*10,s*88,-14,2,5,I,5)
        beam((75,s*62,15),(111,s*72,25),8,M,8)
        beam((100,s*70,24),(127,s*62,15),5,G,7)
        disc(124,s*62,13,10,12,D,10);disc(131,s*62,13,7,5,Q,8)
    for j in range(-1,2):plate(117,j*43,-6,40,34,A if j else C)
    for j in range(-5,6):
        beam((124,10*j,-17),(136,10*j+4,-37),5,C,5,2)
    end()
    start('track')
    # Machined shoes follow the straight and curved portions of a tank belt.
    for s in [-1,1]:
        for i in range(-4,5):
            cube((i*17,0,s*30),(16,38,6),M)
            cube((i*17,0,s*33),(6,41,3),D)
        for j in range(-3,4):
            a=j*.45
            p=(76*s+30*s*cos(a),0,30*sin(a))
            beam(add(p,(-7*s*sin(a),0,7*cos(a))),add(p,(7*s*sin(a),0,-7*cos(a))),6,D,6)
            hub(*p,7,38,M,5)
            hub(*p,2,41,C,5)
    cube((0,0,0),(158,13,52),D)
    cube((0,0,0),(195,16,26),M)
    end()
    start('roller');wheel(0,0,0,26,G);end()
    start('ring')
    pipe((0,0,0),72,12,M,18);pipe((0,0,7),64,10,D,16)
    for i,t in enumerate(spokes(20)):
        cube(polar(72,t,1),(7,14,8),A if i%2 else G,t)
        cube(polar(68,t,8),(5,15,5),F,t)
    end()
def cranehouse():
    start('cab')
    cube((-20,0,1),(154,119,65),M)
    cube((-26,0,31),(145,121,10),A)
    cube((-29,0,38),(132,118,5),G)
    cube((-44,0,62),(83,100,45),D)
    cube((-44,0,85),(87,110,10),M)
    for i in [-1,0,1]:
        plate(-2,32*i,63,32,40,L)
        cube((7,i*32,62),(4,19,7),Q)
    for s in [-1,1]:
        for i in range(-3,4):
            x=i*19-23
            cube((x,s*62,-4),(17,7,48),A)
            for y in [-12,0,12]:cube((x,s*66,y),(10,4,4),D)
            hub(x,s*66,20,3,6,I,5)
        for j in [-1,0,1]:
            x=-45+j*24
            cube((x,52*s,61),(18,5,29),L)
            cube((x,56*s,62),(13,2,8),F)
        beam((30,48*s,4),(55,49*s,34),19,C,8,22)
        wheel(52,51*s,35,21,G)
        plate(56,s*25,-5,45,42,G)
    for j in range(-3,4):cube((65,j*11,-5),(7,6,23),D,.09)
    end()
    start('derrick')
    # Girder axis is +X. The shoulder and head axes are +Y.
    for s in [-1,1]:
        for a in [-1,1]:
            beam((0,s*32,a*19),(176,s*22,a*11),4.7,C if a<0 else G,7)
        for j in range(6):
            x=j/6;y=(j+1)/6
            def p(q,t):return (176*q,s*(32-10*q),t*(19-8*q))
            a=1-2*(j%2)
            beam(p(x,a),p(y,-a),3.6,A,6)
            beam(p(x,-a),p(x,a),2.7,M,6)
            ball(p(x,a),4.7,I,6,3)
        for k in range(3):beam((158+k*5,s*23,-10),(158+k*5,s*23,10),2,F,6)
    for j in [0,1,3,5]:
        a=j/6
        beam((176*a,-32+10*a,18-8*a),(176*a,32-10*a,18-8*a),5,M,6)
    hub(0,0,0,17,83,M);hub(176,0,0,14,57,A)
    end()
    start('pulley')
    wheel(0,0,0,31,A)
    for s in (-1,1):
        hub(0,18*s,0,32,6,C,12);hub(0,22*s,0,23,4,G)
        hub(0,27*s,0,14,9,D,8);hub(0,32*s,0,10,3,Q,8)
    for a in spokes(9):hub(26*cos(a),0,26*sin(a),5,33,M,6)
    end()
    start('rod')
    beam((0,0,0),(44,0,0),6,A,7)
    beam((40,0,0),(47,0,0),8,D,7)
    beam((46,0,0),(72,0,0),4,B,6)
    hub(1,0,0,7,15,M,7);hub(72,0,0,6,11,G,7)
    end()
    start('guard')
    plate(0,0,0,47,93,M)
    for i in range(-2,3):
        z0=i*14
        for s in (-1,1):beam((8,0,z0+4),(8,s*18,z0-5),3.7,G if i%2 else I,5)
    for h in [-40,40]:hub(-3,0,h,6,54,A,7)
    end()
    start('drum')
    hub(0,0,0,27,66,D)
    for j in range(-4,5):hub(0,j*7,0,29,5,B,14)
    for s in [-1,1]:
        hub(0,s*36,0,36,7,C)
        hub(0,s*41,0,29,5,M)
        for a in spokes(8):
            beam((11*cos(a),s*44,11*sin(a)),(26*cos(a),s*44,26*sin(a)),3,G,5)
    end()
    start('vent')
    for h,r,d,c in [(14,12,32,C),(51,10,55,M),(73,14,7,G),(87,12,20,L),(98,15,8,D)]:
        pipe((0,0,h),r,d,c,9)
    for t in spokes(7):beam(polar(11,t,74),polar(11,t,95),2.6,Q,5)
    for h in range(31,72,8):pipe((0,0,h),13,4,A,9)
    end()
    start('fly')
    for x,r,w,c in [(0,35,19,M),(10,29,9,C),(17,22,6,D),(22,11,10,Q)]:disc(x,0,0,r,w,c)
    for t in spokes(9):
        cube((0,35*cos(t),35*sin(t)),(17,11,11),G)
        beam((17,6*cos(t),6*sin(t)),(17,26*cos(t),26*sin(t)),2.6,I,6)
    end()
def anchor():
    start('anchor')
    ball((0,0,0),(25,30,30),D,10,5)
    # The arming lamp is ringed in outward-facing barbs.
    for t in spokes(6,pi/6):
        def p(x,r):return (x,r*cos(t),r*sin(t))
        beam(p(23,19),p(6,39),7.8,G,7)
        beam(p(6,39),p(-16,48),8,C,6,2)
        beam(p(-17,17),p(6,39),5,A,6)
        beam(p(28,9),p(19,22),3.1,Q,7)
    disc(15,0,0,28,13,C);disc(23,0,0,24,8,D)
    disc(29,0,0,19,5,Q);disc(33,0,0,13,6,I,7)
    band((-14,0,0),23,6,8,0,G);band((-14,0,0),23,6,8,pi,G)
    end()
    start('buckle')
    for t in spokes(4):
        band((0,0,0),31,7,12,t,C,8)
        cube((0,28*cos(t),28*sin(t)),(10,10,10),A)
    disc(0,0,0,18,12,F)
    end()
    start('chain')
    for s in (-1,1):beam((13,0,8*s),(59,0,8*s),3.8,M,5)
    for s in (-1,1):
        for k in (-1,1):beam((36+23*s,0,k*8),(36+34*s,0,0),3.8,A,5)
    cube((36,0,8),(12,8,8),I)
    end()
    start('rope')
    beam((0,0,0),(72,0,0),3,Q,6)
    end()
    start('trace')
    for s in (-1,1):
        beam((0,41*s,1),(72,41*s,1),1.8,Q,5)
        for i in range(2):beam((36*i,10*s,1),(36*i+12,34*s,1),1.5,Q,5)
    end()

def feathers():
    start('keel')
    # Overlapping gilded armor and long dark counterfeathers.
    ball((0,0,0),(82,51,48),M,12,7)
    for s in (-1,1):
        for j in range(-2,3):
            i=j+2
            leaf((41-4*i,29*s,14*j),s*2.80,103-8*abs(j),11,-22-4*j,5+3*i,C if i%2 else A)
            leaf((44-4*i,32*s,14*j),s*2.80,86-8*abs(j),6,-16-4*j,5+3*i,G)
            leaf((-19-3*i,36*s,16*j+3),s*2.98,94-7*abs(j),11,-5*i,-7,A)
            ball((20-4*i,47*s,12*j),(6,5,5),I,6,3)
        hub(0,51*s,13,25,21,C,10);hub(0,60*s,13,22,8,D)
        for i,t in enumerate(spokes(9)):
            beam((8*cos(t),65*s,13+8*sin(t)),(19*cos(t),65*s,13+19*sin(t)),2.8,G if i%2 else F,5)
        hub(0,68*s,13,9,7,Q,9)
    for i in range(-3,4):leaf((39,9*i,33),pi-.03*i,111-abs(i)*6,6,-5,18-2*abs(i),C if i%2 else G)
    end()
    start('crop')
    ball((0,0,0),(44,35,48),B,11,7)
    for j in range(7):
        x=-5+6*j;y=33-j*3;h=-28+10*j
        for s in [-1,1]:
            beam((x,y*s,h+11),(32,0,h-5),5,G if j%2 else C,6)
            beam((x,y*s,h+15),(34,0,h),2,Q if j%3==0 else I,5)
    for s in [-1,1]:
        leaf((18,s*21,24),s*2.43,78,12,32,-9,I)
        leaf((10,s*19,24),s*2.67,97,11,41,-4,C)
    end()
    start('spine')
    beam((0,0,0),(72,0,0),13,M,12,11)
    for j in range(7):
        x=j*10.
        disc(x,0,0,17-j*.45,6,G if j%2 else C,9)
        beam((x,0,12),(x-7,0,26),4.5,I,5,1)
    for s in (-1,1):beam((0,13*s,-2),(72,11*s,-2),3,Q,6)
    end()
    start('face')
    ball((0,0,1),(38,24,27),A,12,6)
    for s in (-1,1):
        hub(6,22*s,6,15,8,M);hub(6,27*s,6,13,4,G)
        hub(8,30*s,5,8,4,Q,10);hub(8,32*s,5,4,3,D,8)
        beam((19,28*s,14),(-23,27*s,23),5,G,6,2.5)
        leaf((-3,20*s,13),s*2.76,98,10,35,-9,B)
        for j in range(3):
            leaf((-12,17*s,11-9*j),s*(2.80+.03*j),87-11*j,6,15-16*j,-6,G if j==2 else C)
        beam((24,13*s,-4),(35,6*s,-4),8,G,6)
    disc(27,0,10,12,6,D,8);disc(32,0,10,8,5,Q,7)
    end()
    start('bill')
    beam((0,0,0),(75,0,-7),14,G,7,4)
    beam((0,0,5),(81,0,-7),10,I,7,2)
    beam((75,0,-7),(84,0,-16),4,G,6,1)
    for s in [-1,1]:beam((5,s*12,0),(55,s*5,-5),3,C,6,1)
    end()
    start('jaw')
    beam((0,0,0),(76,0,3),10,A,6,2)
    beam((11,0,5),(68,0,7),5,Q,6,2)
    for j in range(4):beam((j*11,0,-3),(j*11-4,0,-17+2*j),3,I,6,1)
    end()
    start('plume')
    for j in range(3):
        leaf((-4*j,3*j,0),pi-.13*j,100-14*j,10-j,35-10*j,19,G if j==1 else B)
        leaf((-4*j,3*j,1.7),pi-.13*j,88-12*j,4,34-10*j,18,I)
    end()
    start('caudal')
    for i in range(-4,5):
        leaf((0,5*i,0),pi-i*.148,117-6*abs(i),16,-32+3*abs(i),9,M if i%2 else A)
        leaf((-3,5*i,4),pi-i*.148,104-6*abs(i),8,-29+3*abs(i),8,B if i%2 else G)
        leaf((-3,5*i,6),pi-i*.148,98-7*abs(i),3,-24+3*abs(i),8,I)
    end()
    start('torch')
    pipe((0,0,0),18,29,M,9,23)
    for j,a in enumerate(spokes(10)):
        def pt(r,h):return polar(r,a,h)
        beam(pt(18,12),pt(24,-19),4,C,6,3)
        beam(pt(21,1),pt(15,-27),3,Q,5,1.5)
        beam(pt(24,-19),pt(12,-59),4,B if j%2 else G,6,1)
    ball((0,0,-28),(13,13,20),Q,8,4)
    end()
def pinions():
    start('sail')
    # Local X follows the leading edge. Hinged quills have a separate axis.
    beam((0,0,0),(118,0,0),12,C,8,6)
    beam((13,0,8),(112,0,14),4,G,6)
    for j in range(8):
        x=j*13;h=16*sin(pi*j/8)
        leaf((x,0,4),.08*j,52,13,h+9,4,B if j%2 else I)
        beam((x,0,0),(x+21,5,h+8),3,G,6)
        cube((x+7,-8,0),(7,18,24),C if j%2 else M)
    for j in range(4):
        p=(j*25+19,0,-12);ball(p,(7,8,8),G,7,4)
        ball(add(p,(0,0,-5)),4,Q,7,4)
    end()
    start('flight')
    leaf((0,0,0),0,124,14,-20,12,A)
    leaf((3,0,3),0,111,12,-18,14,B)
    leaf((3,0,5),0,105,5,-14,13,G)
    leaf((46,0,7),0,37,6,-5,1,I)
    leaf((51,0,9),0,20,4,-4,1,Q)
    beam((0,0,0),(51,0,7),2.7,I,6,1.1)
    for s in [-1,1]:
        leaf((12,0,3),.27*s,69,5,-8,6,C)
    end()
    start('rudder')
    for j in range(4):
        leaf((0,0,6*j),pi+.06*j,114-13*j,13,-49-3*j,7,A if j%2 else C)
        leaf((0,0,4+6*j),pi+.06*j,99-12*j,5,-42-3*j,6,I if j%2 else B)
    end()
    start('comb')
    for i in range(-3,4):
        leaf((0,i*5,0),pi-.20*i,40,8,66-8*abs(i),-16,B if i%2 else G)
        leaf((3,i*5,0),pi-.20*i,38,4,65-8*abs(i),-15,I)
    end()
    start('bead')
    ball((0,0,0),(14,14,20),Q,9,6)
    pipe((0,0,0),16,5,C,10)
    for s in [-1,1]:
        pipe((0,0,16*s),9,6,I,8);pipe((0,0,20*s),5,12,G,8)
    end()
def perch():
    start('upper')
    beam((0,0,0),(72,0,0),9,C,7,5)
    hub(0,0,0,12,24,G);hub(72,0,0,9,19,B)
    for s in [-1,1]:
        beam((4,6*s,3),(67,3*s,3),3,I,6)
        hub(2,12*s,0,7,6,D);hub(2,s*16,0,4,4,Q,7)
    for j in range(3):disc(19+j*10,0,0,10,4,G,7)
    end()
    start('hock')
    for s in [-1,1]:beam((0,4*s,0),(72,3*s,0),4,C if s==1 else G,6)
    hub(0,0,0,10,25,M);hub(72,0,0,7,18,G)
    for t in [8,56,63]:disc(t,0,0,9,4,I,8)
    end()
    start('foot')
    hub(0,0,15,12,25,M);ball((12,0,9),(21,11,8),G,8,4)
    for a in [-.52,0,.52,pi]:
        v=polar(35,a,9);w=polar(54,a,1)
        beam((0,0,12),v,6,C,6,5);beam(v,w,5,I,7,1)
        ball(v,6,G,6,4)
    end()
    start('seed')
    ball((0,0,0),(22,22,30),Q,10,6)
    for i,t in enumerate(spokes(7)):
        def pt(r,h):return polar(r,t,h)
        beam(pt(10,-26),pt(27,-5),3.8,C,6)
        beam(pt(27,-5),pt(16,22),3,G,6)
        beam(pt(16,22),pt(7,39),4.3,I,5,1.)
        beam(pt(27,-7),pt(35,17),3.,B,5,.9)
    pipe((0,0,-24),12,9,G,9)
    pipe((0,0,-33),7,12,M,8,14)
    pipe((0,0,-38),8,5,Q,9)
    end()


def action():
    from mathutils import Vector as V,Euler
    bpy=z.bpy
    # Each object has a single material slot used as its live lamp in game.
    for key in sorted(set(crane+bird)):
        ob=bpy.data.objects['lastwatch_'+key]
        for i,mat in enumerate(ob.data.materials):
            if mat!=z.mat['ff355c']:continue
            rgb=(.33,1.73,2.8) if key in crane else (3.82,.55,.08)
            if key=='anchor':rgb=(3.4,1.96,.18)
            lamp=mat.copy();lamp.name='Ember '+key
            lamp.diffuse_color=tuple(x/max(rgb) for x in rgb)+(1.,)
            shader=lamp.node_tree.nodes.get('Principled BSDF')
            shader.inputs['Base Color'].default_value=lamp.diffuse_color
            shader.inputs['Emission Color'].default_value=rgb+(1.,)
            shader.inputs['Emission Strength'].default_value=.74
            ob.data.materials[i]=lamp
    for j,layout in enumerate(names):
        root=bpy.data.objects.new(('Chainwright','Cinder Heron')[j],None)
        z.scene.collection.objects.link(root)
        root.location=(0.,-265.+j*515.,0.)
        record=[];done=set()
        for key in layout:
            ob=bpy.data.objects['lastwatch_'+key]
            if key in done:
                ob=ob.copy();ob.animation_data_clear();z.scene.collection.objects.link(ob)
            ob.parent=root;done.add(key);record.append(ob)
            if key=='trace':ob.hide_render=True;ob.hide_set(True)
        def put(k,p,r=(0,0,0),sx=1.):
            obj=record[k]
            obj.location=p;obj.rotation_euler=r;obj.scale=(sx,1,1)
        def link(k,a,b,roll=0):
            d=b-a
            r=d.to_track_quat('X','Z').to_euler()
            r.x=roll
            put(k,a,r,d.length/72.)
        for f in range(1,242,3):
            t=(f-1)*pi/120.
            hot=(.5-.5*cos(t))**2
            out=(.5-.5*cos(t))**6
            stow=exp(-((f-194)/21)**2)*min(1.,64.*hot)
            if j==0:
                yaw=.22*sin(2*t)-.11*hot
                frame=Euler((0,0,yaw)).to_matrix()
                def deck(x,y,h):return frame@V((x,y,h))
                put(0,(0,0,54));put(1,(0,0,81),(0,0,yaw))
                put(2,deck(0,0,122),(0,0,yaw))
                hinge=deck(52,0,158)
                pitch=1.28-.19*hot-.31*stow
                arm=V((cos(pitch),0,sin(pitch)))
                tip=hinge+frame@(arm*176)
                put(3,hinge,(0,-pitch,yaw))
                put(4,tip,(0,-2*t,yaw));put(5,deck(-72,0,237),(0,2*t,yaw))
                weight=deck(153+245*out,34*sin(2*t),160+57*hot-114*out)
                put(6,weight,(t,.14*sin(4*t),yaw))
                put(7,weight+deck(-14,0,5),(.17*cos(t),0,yaw))
                for i,s in enumerate([-1,1]):
                    put(8+i,(0,s*90,35))
                    for k in range(3):put(10+3*i+k,((k-1)*63,s*105,34),(0,2*t,0))
                    link(16+i,deck(-28,s*44,150),hinge+frame@(arm*107)+deck(0,s*29,0))
                    put(18+i,deck(76,s*(52+28*hot),123),(0,-.25+.41*stow,yaw+.25*s))
                    put(21+i,deck(-82,48*s,194),(0,0,yaw))
                put(20,deck(70,0,117),(2*t,0,yaw))
                def knot(k):
                    v=k/10
                    return tip.lerp(weight,v)+V((0,0,-35.*4*v*(1-v)))
                for i in range(10):link(23+i,knot(i),knot(i+1),i%2*pi*.5)
                link(33,deck(-72,0,259),tip+V((0,0,25)))
                link(34,deck(81,0,3),deck(437,0,3))
            else:
                beat=sin(5*t)
                core=V((-5+8*sin(2*t),0,183+5*sin(4*t)+20*hot-28*stow))
                crop=core+V((44,0,6))
                head=core+V((81.+23*hot,7.*sin(2*t),114-24*hot+8*beat-17*stow))
                put(0,core,(0,-.04*beat,0));put(1,crop,(0,.04*sin(t),0))
                link(2,crop,head)
                put(3,head,(0,.16*hot,0));put(4,head+V((25,0,0)),(0,.14*hot,0))
                put(5,head+V((25,0,-12)),(0,.05+.34*hot,0))
                for i,s in enumerate([-1,1]):
                    put(6+i,head+V((-24,9*s,23)),(0,.32*hot,.14*s))
                    shoulder=core+V((0,s*59,9))
                    angle=(.83-.42*hot)+.27*beat
                    yaw=s*(2.3-.48*hot)
                    rotation=Euler((0,-angle,yaw)).to_matrix()
                    put(10+i,shoulder,(0,-angle,yaw))
                    for k in range(5):
                        root=shoulder+rotation@V((28+21*k,0,0))
                        put(12+i*5+k,root,(s*.3,-.11*k+.42-.5*hot,s*(2.99-.27*k-.17*hot)))
                    hip=core+V((-8,s*32,-23))
                    knee=V((-47-8*hot+9*beat*s,s*42,95+5*sin(4*t)))
                    ankle=V((11+22*s*beat,45*s,13+23*max(0.,s*cos(5*t))))
                    link(22+3*i,hip,knee);link(23+3*i,knee,ankle)
                    put(24+3*i,ankle-V((0,0,13)),(0,0,.23*s))
                    put(31+i,core+V((-34,s*43,0)),(0,-.23,.41*s))
                put(8,core+V((-58,0,2)),(0,-.09+.14*hot,0))
                put(9,core+V((13,0,-39)),(0,.1*beat,0))
                for i in range(3):
                    a=i*2*pi/3+t
                    put(28+i,V((44+122*out,(78+24*out)*sin(a),102+29*cos(a)+23*hot)),(.05*beat,.14*sin(a),-2*t))
                put(33,head+V((-9,0,20)),(0,.11*hot,0))
                put(34,head+V((27,0,-32)),(0,.16*beat,0))
            for part in record:
                for prop in ['location','rotation_euler','scale']:part.keyframe_insert(data_path=prop,frame=f)
    s=z.scene;s.frame_start=1;s.frame_end=240;s.render.fps=30
    s.frame_set(85)
    bpy.ops.wm.save_as_mainfile(filepath=str(z.root/'Art'/'WakeEngines.blend'))

def main():
    track();cranehouse();anchor();feathers();pinions();perch()
    print('Wake Engines',len(z.totals),'meshes')
    for layout in names:
        print('Assembled',len(layout),'parts',sum(z.totals['lastwatch_'+k] for k in layout),'triangles')
    if z.bpy:action()
if __name__=='__main__':main()
