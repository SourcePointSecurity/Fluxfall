"""District patrol armor. Cast plates, fibers, milled rings and simulated edge wear."""
from pathlib import Path
import sys,math
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
for home in [HERE,HERE.parents[2]/'Galleria'/'Architecture'/'Art']:
    if (home/'Galleria.py').is_file():sys.path.insert(0,str(home));break
import Galleria as g
from Galleria import part,models,box,side,face,hub,plate,rim,beam,tris,sides,cross,sub,add,dot,unit,rot,mul,loft,deck,band,line,X,Y,Z
from math import pi,tau,sin,cos,radians
OUT=HERE.parent/'Content'/'Models'
names=['loom','kiln','haven','zenith']
titles=['Loom','Kilnback','Haven','Zenith']
signal=['d099ff','ffad49','51f5b2','ff705c']
colors0=['100e23 27223c 4f447a 8060bd b88be0 664057 876048 d6ae73 d9c9ee',
         '170f13 3d3033 74242a b83b27 ed8037 634939 957247 e0a451 ddd5bb',
         '071d24 173945 176964 24a684 9bd9bc 334961 567783 b0bfbb e8f1e4',
         '101428 232944 502f54 953c51 e84a49 4d3755 ad7253 e5aa69 e4d7c6']
def colors(i,study=False):
    return dict(zip('black dark low shell rim joint metal gold white'.split(),colors0[i-1].split()),
                glow=signal[i-1] if study else 'fff0ff',cue='fff5c8' if study else 'ff355c')
joints='waist body face iris outlet thigh thigh shank shank step step link link arm arm focus focus wing_l wing_r shutter shutter'.split()
folded=(1,2,5,6,7,8,11,12,13,14,17,18)
def asset(i,k,l=False):return 'guild_'+names[i-1]+'_'+joints[k]+('_lo' if l else '')
def course(m,rows,n=10,label='Contour',axis=2):
    def loop(d,y,z,a,b):
        for q in range(n):
            u=y+cos(tau*q/n)*a;v=z+sin(tau*q/n)*b
            yield (u,v,d) if axis==2 else (d,u,v)
    loft(label,m,[list(loop(*r)) for r in rows])
def seal(mat,x,y,z,r,w,h,n=16,arc=(0,tau)):
    rim(mat,(x,y,z),r,w,h,n,0,arc,'Enamel ring')
def pipe(m,path,r,n=6,label='Hose'):
    loft(label,m,[[add(p,(cos(tau*j/n)*r,sin(tau*j/n)*r,0)) for j in range(n)] for p in path])
def scar(x,y,z,w=4):
    plate('metal',x,.11,[(y,z),(y+w,z-.55),(y+w*.41,z+.52)],'Chip')
def nozzle(a,r,length,n=10,pos=Z):
    hub('black',a,r,length,n,pos)
    hub('metal',add(a,mul(pos,length*.5)),r*.83,length*.17,n,pos)
    hub('low',add(a,mul(pos,length*.6)),r*.53,length*.12,n,pos)
def stripe(m,x,y,z,a,h,w=1.4):
    line(m,x,(y,z),(y+a,z+h),w,.85,'Etched stripe')
def body(i,l):
    w=(22,30,25,22)[i-1];h=(18,21,17,16)[i-1]
    course('dark',[(-32,-3,0,10,14),(-11,0,0,h,w-3),(12,1,0,h,w),(24,-3,0,12,w*.72)],6 if l else 12,'Cuirass')
    hub('black',(0,0,25),12,25,6 if l else 10,Z,'Neck socket')
    face('low',-17,0,2,16,w*1.6,47,5,'Power pack')
    for s in sides:
        if i==1:
            plate('shell',10,18,[(s*y,z)for y,z in [(2,15),(13,25),(29,16),(22,-4),(7,-28)]],'Interlaced collar',.9)
            if not l:
                for j in range(3):stripe('gold' if not j else 'rim',19.27+j*.15,s*(5+j*3),-15+j*3,s*14,27,2)
                for k in range(3):beam('glow' if k==1 else 'dark',(-25,12*s,1+k*6),(-21,37*s,27+k*3),1.5,n=5,label='Shuttle line')
        if i==2:
            face('shell',11,s*17,5,21,26,43,7,'Furnace guard')
            if not l:
                for j in range(4):
                    face('black',22,s*19,12-j*6,2,14,4,1,'Furnace slat')
                    box('glow',23.2,s*19,12-j*6,1,11,1.45,'Heat slit')
                box('gold',22,s*17,-11,2,20,3)
                for j in range(2):scar(23.14,s*17+j*4,-11,2.2)
        if i==3:
            face('white',11,s*14,4,18,23,46,8,'Porcelain bib')
            if not l:
                stripe('shell',20.32,s*16,17,s*1,-22,8)
                stripe('glow',20.93,s*16,13,s*.4,-13,2.3)
                for j in range(3):box('metal',20.2,s*15,-6-j*3.6,1.2,10,1.5)
                pipe('joint',[(-19,s*19,-21),(-16,s*32,-7),(-15,s*33,15),(-16,s*24,35)],3.1)
        if i==4:
            plate('rim',8,23,[(s*y,z)for y,z in [(0,16),(29,26),(24,-7),(9,-24)]],'Flight shell',.93)
            if not l:
                stripe('black',19.88,s*13,-10,s*9,25,5)
                stripe('glow',20.45,s*13,-8,s*7,21,2)
                for k in range(3):stripe('gold',20,s*(10+3*k),15-k*4,s*4,2,1.55)
        if not l:
            beam('metal',(-8,0,13),(0,s*39,15),7,n=8)
            beam('black',(0,s*11,-11),(0,s*35,14),4,n=7)
            hub('metal',(-26,s*9,12),7,5,9,X)
            hub('black',(-29,s*9,12),5.66,3,9,X)
            for v in range(3):box('gold' if v==1 else 'metal',-29,s*9,-1-v*4,6,13,2.2)
            pipe('metal',[(-19,s*17,-13),(-22,s*20,12),(-8,s*23,26)],2)
    hub('black',(21,0,11),14,14,8 if l else 16,X)
    if l:
        face('dark',0,0,-30,31,42,24,5,'Pelvis')
        hub('gold',(28.4,0,11),11.2,3,8,X)
        hub('cue',(30.7,0,11),7.6,3,8,X)
    else:
        seal('metal',28,0,11,13.1,2,3)
        hub('joint',(0,0,24),14,5.6,10,Z)
        hub('gold',(0,0,31),13,3,10,Z)
def waist(i):
    face('low',-2,0,0,30,44,23,7,'Pelvis')
    for s in sides:
        for q in range(2):
            x,y=(6,18) if q else (-10,15)
            face('shell',x,s*y,0,15,13,25,6,'Fold plate')
            stripe('gold',x+7.7,s*y,-5,s,11,3)
        hub('dark',(0,s*18,-2),11,14,10,Y)
        if i==1:
            plate('shell',-4,4,[(s*y,z)for y,z in [(13,4),(28,1),(35,-35),(22,-27)]],'Shuttle skirt')
            stripe('rim',-1.58,s*20,-3,s*11,-23,3)
    face('metal',14,0,2,6,21,15,4,'Clasp')
    face('black',17.5,0,2,2,18,11,3,'Blank')
    for k in range(i):box('glow',19,2+4*k-2*i,2,1,2,6)
def helmet(i,l):
    n=7 if l else 14
    w=25 if i==2 else 22
    course('dark',[(-21,0,-3,8,9),(-13,0,1,w-4,18),(0,0,1,w,22),(12,0,0,w-2,20)],n,'Cowl',0)
    hub('black',(13.25,0,0),21,9,n,X)
    if not l:
        seal('metal',16,0,0,21,2.8,4,20)
        seal('black',18,0,0,18.35,1.8,2.4,20)
        for s in sides:
            hub('joint',(-1,s*w,0),8,8,9,Y)
            hub('gold',(-1,s*(w+4),0),6,2,9,Y)
            hub('black',(-1,s*(w+5.28),0),3.5,2,9,Y)
    if i==1:
        for s in sides:
            plate('shell',1,21,[(s*y,z) for y,z in [(0,20),(1,34),(16,24),(27,-5),(16,2)]],'Spindle hood',.88)
            if not l:
                stripe('white',12.6,2*s,29,s*19,-20,2)
                beam('gold',(-9,21*s,0),(-24,30*s,20),3,1,7)
                beam('glow',(-21,29*s,16),(-30,31*s,28),1.6,.28,5)
        if not l:hub('glow',(13,0,23),3.5,3,6,X)
    if i==2:
        side('shell',-1,0,17,36,52,19,6,'Sallet')
        face('gold',15,0,20,8,49,10,2,'Brass ridge')
        if not l:
            for j in range(-2,3):
                box('black',19.5,j*8,20,2.1,5,5)
                box('glow',20.8,j*8,20,1,2,3)
            for s in sides:
                side('rim',-2,s*22,11,31,8.74,18,4,'Temples')
                for q in range(2):hub('metal',(q*11-7,s*26.5,12),2,2,6,Y)
    if i==3:
        for s in sides:
            plate('white',-1,27,[(s*y,z) for y,z in [(0,18),(10,25),(22,14),(24,-5),(15,-14)]],'Crescent',.89)
        seal('gold',-12,0,2,31,3,4,14 if l else 26,(.12,pi-.12))
        if not l:
            seal('glow',-9,0,2,30,1.3,2.3,18,(.16,pi-.16))
            face('shell',10,0,22,8,15,14,3,'Rescue flag')
            box('glow',14.7,0,22,2,10,3)
            box('glow',14.81,0,22,2.18,3,10)
    if i==4:
        for s in sides:
            plate('rim',2,22,[(s*y,z) for y,z in [(0,12),(28,24),(24,7),(9,3)]],'Swept brow')
            if not l:
                band('shell',13*s,6,[(9,13),(-29,25),(-34,17),(-6,6)],'Flight quill')
                stripe('white',13.46,s*7,12,s*16,7,2)
        if not l:
            plate('gold',13,13,[(-9,-9),(0,-21),(9,-9)],'Keel')
    if l:
        hub('cue',(20,0,0),15,6,10,X)
        hub('black',(23,0,0),5,2,6,X)
def optic(i):
    # Dark interrupted arcs, raised clear lens, stationary key glints over the eye.
    hub('black',(-1.8,0,0),17.4,4,18,X)
    seal('gold',1,0,0,16.8,2.1,2.7,20)
    for k in range(i+2):
        a=tau*k/(i+2)
        seal('glow',2,0,0,17.2,1.55,2.2,4,(a+.04,a+tau/(i+2)-.19))
    course('cue',[(0,0,0,14.4,14.4),(3.5,0,0,13.4,13.4),(5.1,0,0,7,7)],18,'Lens',0)
    hub('black',(5.32,0,0),5.5,1.1,8,X)
    hub('glow',(6.1,0,0),2.1,1,8,X)
    hub('white',(6,5,4),1.48,1.5,6,X)
    for a in [0,pi]:
        seal('joint',4,0,0,14.5,4.8,1.62,4,(a-.25,a+.23))
def outlet(i):
    hub('joint',(-3,0,0),10,6,12,X)
    seal('gold',0,0,0,10.2,2.2,2,12)
    hub('black',(1,0,0),7.5,2,9,X)
    hub('cue',(2,0,0),4.9,2.4,6,X)
    for k in range(6):
        a=tau*k/6
        hub('white',(1.33,9*cos(a),9*sin(a)),.72,1.8,5,X)
def shutter(i):
    face('black',0,0,0,9,22,9,2,'Shield louver')
    face('rim' if i!=3 else 'white',4.4,0,0,2,21,7,1.7,'Blade')
    for j in [-1,0,1]:stripe('metal',5.6,j*5-1,-2,2,4,1.55)
def limb(i,k,l):
    w=(8.5,11.5,9.5,8)[i-1];n=6 if l else 10
    if k==5:
        course('dark',[(4,0,0,9,w),(-9,0,0,w,w),(-29,0,0,7,7),(-35,0,0,6,6)],n,'Hip cylinder')
        face('shell',5,0,-14,14,2*w,27,5,'Coat')
        if not l:
            face('low',11,0,-15,5,1.4*w,23,3,'Recess')
            for s in sides:
                beam('metal',(-4,s*w*.77,1),(-5,s*6,-30),2,n=6,label='Pull rod')
                stripe('gold',14,s*w*.35,-19,0,6)
            hub('joint',(0,0,-32),8,17,10,Y)
    elif k==7:
        course('joint',[(4,0,0,7,6),(-8,0,0,6,6),(-28,-1,0,5,5),(-35,0,0,5,4)],n,'Tibia')
        plate('rim' if i!=3 else 'white',5,12,[(-w,2),(0,9),(w,2),(w*.64,-19),(0,-28),(-w*.64,-19)],'Greave',.92)
        if not l:
            face('dark',11.2,0,-7,2,8,21,3,'Abrasion strip')
            face('glow',12.5,0,-6,1,3,10,1,'Marker')
            for s in sides:
                hub('gold',(1,s*8,0),4.4,3,7,Y)
                beam('metal',(-1,s*6,-12),(0,s*4,-32),1.4,n=6)
            for j in range(2):hub('metal',(0,0,-25-j*4),7,1.8,8,Z)
        else:
            side('dark',2,0,-32,17,13,8,3,'Shoe')
    elif k==9:
        w=(9,12,9,8)[i-1]
        # Carrier and heel sit above the local contact plane. Zenith's curved talons
        # pull clear during hover and spread forward at the dive.
        deck('black',3,0,-6.8,25,2*w,6,3,'Heel')
        deck('low',1,0,-2.1,20,1.94*w,7,3,'Ankle')
        for s in sides:
            band('gold' if i==4 else 'metal',s*w*.51,w*.85,[(-3,-2),(11,3),(20,-4),(20,-9.56),(2,-9.56)],'Shoe')
            if i==4:
                band('rim',s*w*.75,5,[(4,1),(18,6),(26,-4),(18,-1)],'Talon')
            if i==2:box('shell',14,s*w*.54,1,9,9,5)
            hub('black',(0,s*w,0),4,2,7,Y)
            hub('metal',(0,s*(w+1.3),0),2.6,1.6,6,Y)
        box('glow',20.5,0,-6.8,1.7,7,2.1)
        box('metal',-9,0,-1,3,1.45*w,5)
    elif k==11:
        hub('black',(0,0,-14),8,31,n,Z)
        hub('joint',(0,0,-32),7.2,17,n,Y)
        r=(12,17,13,12)[i-1]
        face('shell' if i!=3 else 'white',1,0,-2,24,2*r,26,6,'Shoulder')
        if not l:
            face('dark',13,0,-1,2,1.5*r,19,4,'Shoulder patch')
            for j in range(i):
                stripe('gold',14.36,(j-(i-1)*.5)*4-1,-6,2,10,2.3)
            for s in sides:
                hub('low',(0,s*r,0),10,4,10,Y)
                hub('metal',(0,s*(r+2),0),6,2,9,Y)
                hub('glow',(0,s*(r+3),0),3,2,7,Y)
                beam('gold',(-3,7*s,-8),(1,6*s,-29),1.36,n=6)
            scar(14.51,5,5,3)
    else:
        r=(8,15,10,8)[i-1]
        course('joint',[(3,0,0,5,6),(-11,0,0,r,r),(-30,0,0,r*.8,r*.8)],n,'Sleeve')
        if i==1:
            for s in sides:beam('gold',(3,s*7,-3),(3,s*7,-33),1.9,n=6,label='Needle')
            if not l:
                for j in range(4):
                    hub('rim' if j%2 else 'metal',(0,0,-9-j*4),10,2.1,9,Z)
            if l:hub('cue',(0,0,-37),6,21,6,Z)
        if i==2:
            face('shell',0,0,-19,30,30,28,5,'Impact shield')
            if not l:
                face('rim',15,0,-18,4,27,23,4,'Scorched ceramic')
                for j in range(4):
                    stripe('black',17.26,j*5-10,-26,4,16,2.65)
                    scar(17.62,j*5-10,-12,3)
                for s in sides:
                    hub('dark',(1,s*15,-19),10,4,10,Y)
                    hub('gold',(1,s*17,-19),7,3,8,Y)
                    hub('black',(1,s*19,-19),4,3,6,Y)
            if l:hub('cue',(0,0,-34),12,9,7,Z)
        if i==3:
            for s in sides:
                face('white',0,s*8,-18,18,6,23,2,'Porcelain rail')
                if not l:beam('metal',(-8,6*s,-4),(-9,7*s,-25),1.92,n=6)
            hub('glow',(0,0,-22),11.4,4,6 if l else 12,Z,'Condenser')
            if l:hub('cue',(0,0,-34),8,13,6,Z)
        if i==4:
            side('rim',1,0,-18,15,16,24.6,3,'Winglet')
            for s in sides:band('gold',s*8,3,[(1,-3),(8,-10),(8,-20),(-5,-26)],'Intake')
            if not l:
                for j in range(3):stripe('black',8.8,-4,-22+4*j,8,1,1.9)
            if l:hub('cue',(0,0,-37),5,15,5,Z)
def tool(i):
    if i==1:
        hub('dark',(0,0,-2),9,12,10,Z)
        for j in range(4):
            a=tau*j/4;c,s=cos(a),sin(a)
            beam('gold',(c*8,s*8,2),(c*8,s*8,-9),2.5,n=5)
            beam('rim',(c*8,s*8,-9),(c*4,s*4,-21),2.1,.34,6)
        hub('cue',(0,0,-10),5,13,8,Z)
        beam('cue',(0,0,-15),(0,0,-26),3.7,.31,7,label='Loom spindle')
    if i==2:
        hub('metal',(0,0,1),11,16,12,Z)
        hub('black',(0,0,-7),15,8,12,Z)
        hub('cue',(0,0,-11),12,3.6,12,Z)
        hub('joint',(0,0,-13),8,5,10,Z)
        for j in range(8):
            g.basis=tau*j/8
            side('gold',13,0,-10,4.5,7,9,1.7,'Tooth')
        g.basis=0
    if i==3:
        hub('dark',(0,0,-1),10,9,12,Z)
        hub('cue',(0,0,-7),8.7,8,10,Z)
        for j in range(5):
            g.basis=tau*j/5
            band('white',0,6,[(8,-2),(13,-4),(14,-13),(11,-17),(8,-12)],'Petal')
            box('gold',13.25,0,-10,2,4,5)
        g.basis=0
    if i==4:
        hub('dark',(0,0,0),8,10,10,Z)
        hub('cue',(0,0,-4),9,4,9,Z)
        for s in sides:
            band('rim',s*5,6,[(6,1),(12,-6),(13,-13),(7,-20),(4,-11)],'Hook')
            band('white',s*5,5,[(7,-14),(11,-15),(4,-23),(2,-21)],'Cutting edge')
            beam('gold',(-4,s*4,-1),(-8,s*5,-17),2.7,1,6)
def wing(i,s,l):
    def p(x,y,z):return x,s*y,z
    def blade(m,x,d,points,label):
        plate(m,x,d,[(s*a,b)for a,b in points],label,.93)
    if i==1:
        # Wound silk spindles with paired bow limbs.
        course('low',[(-38,0,0,7,9),(-19,0,0,12,12),(37,0,0,12,12),(54,0,0,6,6)],7 if l else 13,'Spool')
        for j in [-1,1]:
            hub('gold',(0,0,8+j*31),14,5,7 if l else 12,Z,'Flange')
            if not l:
                hub('black',(0,0,8+j*26),12.9,2,12,Z)
                hub('rim',(0,0,8+j*34),10,2,10,Z)
        for j in range(3 if l else 10):
            hub('glow' if j%3==1 else 'rim',(0,0,-10+j*(17 if l else 4)),12.74,2.27,6 if l else 10,Z,'Thread')
        blade('shell',0,7,[(0,36),(8,40),(1,60),(-8,48)],'Point')
        if not l:
            blade('glow',4,2,[(-2,42),(5,42),(1,54)],'Shuttle point')
            beam('metal',p(0,0,-25),p(-11,16,-12),2.3,n=7)
            beam('metal',p(-11,16,-12),p(-11,14,44),2.2,n=7)
            beam('metal',p(-11,14,44),p(0,0,49),2.2,n=7)
    if i==2:
        side('dark',0,0,0,25,24,61,4,'Blast cowl')
        side('shell',1,0,11,31,28,29,5,'Crank keeper')
        hub('black',(0,0,33),11,24,8 if l else 12,Z)
        hub('gold',(0,0,44),13,9,8 if l else 12,Z)
        hub('glow',(0,0,49),10,4,7 if l else 12,Z)
        if not l:
            rim('black',(0,0,53),11,4,6,10,2)
            for y in range(-1,2):
                box('gold',-12,y*6,5,10,3,25)
                hub('dark',p(11,y*9,23),4,8,6,Z)
            for j in range(3):
                hub('metal',(0,0,-7-j*5),13,3,8,Z)
    if i==3:
        # Open lattice radiator. Keep true negative space between ribs.
        path=[(-6,-31),(16,-13),(20,38),(10,53),(-6,33),(-6,-31)]
        for a,b in zip(path,path[1:]):beam('white',p(0,*a),p(0,*b),3.1,n=4 if l else 6,label='Lattice')
        for k in range(3 if l else 6):
            t=(k+.25)/(3 if l else 6)
            beam('glow' if k%2==0 else 'shell',p(0,-5,30-55*t),p(0,16,40-53*t),1.9,n=4 if l else 6,label='Ligature')
        if not l:
            for j in [-1,1]:
                beam('gold',p(j*1.7,4,42),p(j*1.7,4,-18),1.17,n=6)
            blade('shell',3,8,[(5,44),(9,55),(15,49),(14,38)],'Cell')
            box('white',8,10*s,46,3,12,4)
            box('white',8.18,10*s,46,3,4,12)
            pipe('metal',[p(0,0,-22),p(-16,-10,-14),p(-14,-22,0)],2.5)
    if i==4:
        # Three diverging scythe vanes swept laterally during the wind.
        for j in range(3):
            a=j*10
            blade(('low','shell','rim')[j],-j*5,8,[(-5,-9-j*6),(8,-3-j*4),(27,35-a),(18,46-a),(3,27-a)],'Vane')
            if not l:
                stripe('white',4.25-j*5,s*9,8-a,s*11,23,3.1)
                stripe('black',4.41-j*5,s*13,8-a,s*9,19,1.4)
        hub('dark',(4,0,0),10,6,6 if l else 10,X)
        hub('glow',(9,0,0),6,6,7,X)
        if not l:
            for j in range(3):
                beam('joint',p(-9,3,-6),p(-7,7+j*4,-22-j*4),4,2,6)
                beam('glow',p(-7,7+j*4,-22-j*4),p(-7,7+j*5,-32-j*6),2,.21,5)
    if not l:
        # Support hinge into the torso.
        beam('joint',p(-4,-1,2),p(0,-16,-8),5,7,8)
        hub('gold',p(-7,0,0),7,7,8,X)
def insignia(i,k,l):
    if k==2:
        for s in sides:
            if i==1:
                # Swept temple vanes, loom threads crossed over a fixed broken diamond frame.
                plate('low',1,9,[(s*y,z)for y,z in [(15,7),(22,14),(34,32),(30,12),(22,-6)]],'Thread cutter')
                line('glow',6,(s*21,6),(s*31,24),1.8,2.1)
                if not l:
                    for t in sides:
                        line('gold',20,(s*16,t*6),(s*8,t*19),3.1,2.4)
                    for k2 in range(3):stripe('metal',13,s*(6+2*k2),21,s*4,3-k2)
                    beam('rim',(-2,s*21,-6),(-10,s*29,-20),2.2,.35,7)
            elif i==2:
                # Two molten viewing slots and a wide rectangular bolt mask.
                face('low',19.4,0,s*13,6,37,9.4,3,'Welders lip')
                if not l:
                    face('metal',17,s*19,-2,10,8,29,3,'Box cheek')
                    for t in range(3):
                        hub('black',(22.6,s*19,-10+t*8),2.4,2.7,7,X)
                        hub('gold',(24.1,s*19,-10+t*8),1.4,1,6,X)
                    for b in sides:
                        scar(22.5,s*9,b*14,3.2)
                        line('rim',22.65,(s*5,b*10),(s*14,b*10),1.7,1.2)
                    beam('dark',(-14,s*20,11),(-10,s*29,26),5.4,4.76,8)
                    hub('gold',(-10,s*29,24),5.4,3,8,Z)
            elif i==3:
                # Porcelain cheek assembly follows outside the central aperture.
                plate('white',15.35,6,[(s*y,z)for y,z in [(13,-20),(17,-12),(20,2),(29,-4),(24,-15)]],'Cheek fan')
                if not l:
                    for j in range(3):
                        line('joint',18.4,(s*(16+j),-15+j*4),(s*(22+j),-12+j*4),1.5,1)
                    hub('shell',(5,s*26,4),6,7,8,X)
                    hub('glow',(9,s*26,4),3,3,8,X)
            else:
                plate('gold',19.2,7,[(s*y,z)for y,z in [(0,10),(30,22),(16,9),(1,6)]],'Flight visor')
                plate('shell',10,7,[(s*y,z)for y,z in [(18,12),(34,28),(31,12),(19,0)]],'Steering ear')
                if not l:
                    line('glow',14,(s*22,11),(s*31,22),1.7,1.4)
                    for j in range(3):
                        stripe('metal',22.9,s*(6+j*3),10+j,s*4,3,1.2)
                    beam('dark',(8,14*s,-10),(-4,23*s,-17),4,3,8)
        if i==2:
            face('gold',15,0,-18,10,32,10,4,'Heat shield')
            for j in range(5):box('black',20.66,j*5-10,-18,2,3,7)
        if i==4:plate('rim',20.1,10,[(-12,-9.4),(0,-22),(12,-9.4)],'Vane')
    if k==3:
        if i==1:
            for s in sides:
                plate('black',5.9,1.8,[(0,0),(6,s*12),(-6,s*12)],'Shuttle')
            hub('glow',(7,0,0),1.6,1.2,4,X)
        if i==2:
            face('black',6,0,0,2.5,25,6,1.6,'Coal seam')
            box('glow',7.4,0,0,1.7,16,2.36)
        if i==3:
            for j in [0,1]:box('shell',6.3+j*.31,0,0,1.9,6 if j else 22,22 if j else 6)
            face('white',7.81,0,0,1.4,5,5,1.4,'Life light')
        if i==4:
            plate('black',6.32,2.1,[(-10,5),(0,-9),(10,5)],'Nictitating vane')
            plate('glow',7.72,1.4,[(-5,3),(0,-4),(5,3)],'Ember')
    if k==1 and not l:
        # Recessed roughened couplings, asymmetrical inspection marks, fuel hoses.
        for s in sides:
            hub('black',(-18,14*s,-13),7,10,8,X)
            seal('metal',-23,14*s,-13,6,2.6,2.5,10)
            hub('glow',(-24,14*s,-13),2.8,1.8,7,X)
            for j in range(2):
                pipe('joint' if j else 'metal',[(1,(14+2*j)*s,-18-.44*j),(7,(20+j*3)*s,-11),(6,(24+j*3)*s,7),(4,(31+2*j)*s,17+.42*j)],1.68)
        for j in range(3):
            stripe('metal',21.4,11+j*2.7,-5+j,1,2.4,1.15)
            stripe('white',-25.65,1+j*3,18,2,3,1.7)
    if k==11 and not l:
        for s in sides:
            for j in range(3):
                beam('black',(2,(8+j*1.2)*s,11),(7,(8+j*1.2)*s,12),1.1,n=5)
        if i==1:face('rim',-10,0,3,12,25,14,3,'Weaver shell')
        elif i==2:
            face('low',-3,0,12,25,31,10,3,'Anvil crest')
            for j in range(3):face('gold',-4,j*9-9,17,25,5,6,1.6,'Collar brace')
        elif i==3:
            for s in sides:
                hub('white',(1,s*16.68,1),8.2,4,8,Y)
                box('shell',1,s*19.3,1,11,1.5,4)
                box('shell',1,s*19.64,1,4,1.6,11)
        else:
            for s in sides:plate('rim',-10,10,[(s*y,z)for y,z in [(2,9),(16,20),(18,5),(9,-5)]],'Blade')
    if k in (7,13) and not l:
        for s in sides:
            for j in range(2):
                hub('dark',(-6,(j*4-2)*s,-12-j*4),2,6,6,X)
            beam('joint',(-7,3*s,-1),(-8,5*s,-27),2.45,n=6)
            beam('metal',(-9,4*s,-6),(-9,4*s,-22),1.6,n=6)
    if k==5 and not l:
        for s in sides:
            hub('dark',(0,9*s,-32),6,3,7,Y)
            hub('rim',(0,11*s,-32),4,3,6,Y)
            hub('metal',(0,12.7*s,-32),1.8,2,6,Y)
    if k==15 and i==2:
        for j in range(6):
            a=tau*j/6
            hub('black',(6*cos(a),6*sin(a),-15.65),1.47,1.83,6,Z)
    if k in (17,18) and i==4:
        s=-1 if k==17 else 1
        plate('white',-6,7,[(s*y,z)for y,z in [(-2,-3),(11,20),(20,51),(7,39)]],'Primary foil')
        if not l:
            line('glow',-1.5,(9*s,22),(15*s,41),2,3.8)
            for j in range(2):beam('gold',(-9,s*(15-j*8),24-j*9),(-28,s*(24-j*7),28-j*7),2.65,.29,7)


def build():
    for i in range(1,5):
        for l in (False,True):
            for k in folded if l else range(21):
                n=asset(i,k,l)
                if n in models:continue
                part(n)
                if k==0:waist(i)
                elif k==1:body(i,l)
                elif k==2:helmet(i,l)
                elif k==3:optic(i)
                elif k==4:outlet(i)
                elif k<15:limb(i,k if k%2 else k-1,l)
                elif k<17:tool(i)
                elif k<19:wing(i,-1 if k==17 else 1,l)
                else:shutter(i)
                insignia(i,k,l)
def export():
    OUT.mkdir(exist_ok=True,parents=True)
    for n,prims in models.items():
        c=colors(names.index(n.split('_')[1])+1)
        rows=[]
        for tag,a,b,d in tris(prims):
            rows.append(' '.join([*(str(q) for q in bytes.fromhex(c[tag])),*(f'{v:.3f}'.rstrip('0').rstrip('.') if abs(v)>=.0005 else '0' for v in a+b+d)]))
        (OUT/(n+'.tri')).write_bytes(('\n'.join(rows)+'\n').encode('ascii'))
    print(len(models),'meshes')
    for i in range(1,5):
        for l in (False,True):
            print(names[i-1],l,sum(len(list(tris(models[asset(i,k,l)])))for k in (folded if l else range(21))))
if __name__=='__main__':build();export()
