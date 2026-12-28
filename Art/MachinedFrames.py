"""Machined. Sculpted receiver kits preserving the original contact islands."""
from pathlib import Path
import sys,math,os
sys.dont_write_bytecode=True
os.environ['OPENBLAS_NUM_THREADS']='1'
HERE=Path(__file__).resolve().parent
ROOT=next(p for p in HERE.parents if(p/'Content/Models/rifle_mag.tri').exists())
RIVET=next(p for p in (HERE,ROOT/'Art') if(p/'RivetFit.py').exists())
sys.path.insert(0,str(RIVET))
import RivetFit as fit
import RivetFoundry as riv
g=riv.g
from AuroraForge import X,Y,Z,A,arc,box,panel,extrusion,beam,line,wire,bolt,polar,add,spin,mul,station,tube,sides
OUT=HERE.parent/'Content/Models'
DATA={5:('cobalt','red',90,1.9),6:('clay','ice',65,1.9),7:('honey','torch',36,3),8:('scarlet','torch',59,3.2),9:('ivory','ice',88,3.36),12:('iris','petal',65,2.0)}
g.PALETTE.update({k:tuple(bytes.fromhex(v))for k,v in dict(cobalt='395391',clay='a54b2d',honey='db7741',scarlet='b7311c',iris='8c42df',petal='ff20bc',torch='ff3813').items()})
def start(i,part='jacket'):g.start(fit.NAMES[i]+'_machined_'+part)
def slot(x,y,z,w,h,mat,angle=0):
    box('void',x,y,z,w,.18,h,.057,(angle,0,0),'Gasket')
    box(mat,x,y+math.copysign(.12,y),z,w*.67,.104,h*.78,0,(angle,0,0),'Insert')
def grille(a,b,y,z,h,n,angle,mat):
    for j in range(n):
        x=a+(b-a)*(j+.5)/n
        slot(x,y,z,(b-a)*.61/n,h,mat if j%3==1 else 'gun',angle)
def ring(x,r,d,m='brass',inner=None,z=2.5,n=16):
    arc(m,(x,0,z),r,inner if inner else r-.43,d,n,lip=min(d*.21,.12))
def pilot(x,y,z,c,id):
    # Raised index plaque, enamel number and shutter pins.
    g.faceplate(x,y,z,3.82,1.81,c,id,.53)
    for s in sides:
        box('brass',x-.2,y+s*1.39,z-.61,.27,.72,.18)
def scallop(m,profile,y,s,depth=.49):
    extrusion(m,profile,s*y,depth,1,.95,'Pressure casting')
def cap(i):
    mat,light,tip,r=DATA[i]
    b=tip-2.22
    if i==5:r-=.21
    ring(b,r+.57,2.26,'gun',r-.27)
    ring(b+1.06,r+.7,.37,'steel',r-.18)
    ring(b-.96,r+.76,.57,mat,r+.02)
    ring(b+1.69,r+.28,.94,'black',r-.25)
    ring(b+2.07,r+.38,.23,'brass',r-.08)
    n={5:6,6:4,7:8,8:10,9:6,12:6}[i]
    for j in range(n):
        a=(j+.5)*360/n
        u=polar((b,0,2.5),r+.58,a)
        box('black',*u,1.56,.15,.66,.044,(0,0,-a),'Gas port')
        box(light,*polar((b,0,2.5),r+.67,a),.92,.092,.21,rot=(0,0,-a))
def rear(i):
    mat,light,_,_=DATA[i]
    # Tallest parts of the cheek remain below the stowed aperture at all times.
    x=-22 if i in (5,6)else -21.2
    right=i in (9,12)
    h=4.6 if i in (5,6)else 5.25
    d=2.42 if i in (5,6)else 3.06 if i==8 else 1.47
    station(mat,[(x-5,0,h-1,2*d+1.66,3.37,.49),(x-3,0,h-.64,2*d+1.84,4.1,.71),
        (x+4,0,h-.49,2*d+1.62,3.93,.49),(x+8.53,0,h-.47,2*d+.64,2.67,.49)],'Comb')
    for s in sides:
        y=d*s
        wire('brass',[(x-3.8,y+s*.56,h+.1),(x-.7,y+s*.87,h+.38),(x+5.74,y+s*.66,h+.23),(x+7.4,y+s*.19,h-1.25)],.135)
        panel('Escutcheon','black',(x+.47,y+s*.85,h-1.38),X,Z,8.84,2.27,.42,.31)
        grille(x-2.6,x+3.64,y+s*1.09,h-1.31,1.58,5,18,light)
        for j in (-3.42,4.36):bolt((x+j,y+s*1.08,h-1.49),(0,s,0),.3)
        if right:
            line('gun',(x-3,y,2.6),(x-5.57,y,-4.52),.65,8)
            line(mat,(x-4.92,y,-3.92),(x+6.62,y,-2.05),.53,8)
            line('brass',(x-3,y,-4.13),(x+7.63,y,-1.99),.14)
        else:
            panel('Lower stock','gun',(x+.64,y,-1.04),X,Z,10.62,4.6,.81,.72)
            scallop(mat,[(x-4,0),(x+5.27,.2),(x+2.28,-2.54),(x-4.58,-3.07)],d+.46,s,.39)
            for j in range(4):
                box('steel',x-3.76+j*1.16,y+s*.68,-1.45,.46,.16,1.65,rot=(27,0,0))
    for j in range(6):
        box('black',x-1.7+j*.95,0,h+1.39,.51,d*1.56,.32,.091)
def marksman():
    start(5)
    rear(5);cap(5)
    # Hinged monopod shoulders, segmented heat shroud and axial range card.
    for s in sides:
        wire('steel',[(-19,s*2.34,3.08),(-13.27,s*3.07,2.77),(-9.26,s*2.63,3.6),(-9.15,s*1.68,3.7)],.38,8)
        panel('Riser','cobalt',(-11.92,2.64*s,3.56),X,Z,5.96,4.4,1.58,.57)
        slot(-11.51,3.46*s,3.68,4.19,1.2,'brass')
        panel('Barrel rib','cobalt',(53.43,s*1.61,4.2),X,Z,19.24,2.6,1.47,.5)
        grille(44.71,61.91,2.38*s,4.25,1.73,11,24,'steel')
        for x in [44.65,61.81]:bolt((x,2.54*s,4.27),(0,s,0),.38)
        line('black',(45,3.41*s,-.26),(64.73,s*3.69,-3.72),.86,10)
        for a in [46.41,49,51.43,62.66]:
            beam('Leg clasp','brass',(a,s*3.51,-.2-(a-45)*.175),(a+.67,s*3.51,-.31-(a-45)*.175),1.05,None,10)
        box('gun',66,s*3.74,-3.94,3.78,2.46,1.64,.41,(9,0,0),'Foot')
    for j in range(4):
        x=69.5+3.94*j
        ring(x,2.64,2.78,'cobalt',1.08)
        ring(x+.78,2.89,.62,'gun')
        ring(x-.71,2.74,.26,'steel')
    tube('black',(-10.28,-2.36,4.41),2.08,2.33,0,16)
    arc('brass',(-11.62,-2.36,4.41),2.15,1.47,.72,20,lip=.12)
    for j in range(12):
        a=j*30
        box('ivory',*polar((-12,-2.36,4.41),1.79,a),.11,.32,.12,rot=(0,0,-a))
    start(5,'dial')
    tube('gun',A,1.43,.63,0,16)
    box('red',-.34,.22,0,.12,1.67,.21,.03)
    tube('brass',(-.43,0,0),.42,.31,0,12)
    tube('black',(-.62,0,0),.16,.16,0,8)
def rifle():
    start(6)
    rear(6);cap(6)
    for s in sides:
        panel('Sling seat','clay',(-11.95,2.22*s,3.68),X,Z,5.87,3.35,1.43,.45)
        slot(-11.94,2.97*s,3.79,4.63,2,'gun')
        wire('brass',[(-13.79,s*3.09,4.75),(-12.81,s*3.29,3.19),(-10.67,s*3.36,3.21),(-9.86,s*3.09,4.68)],.21)
        # Gas block furniture stays above the support fingers.
        panel('Front cheek','clay',(39.74,2.95*s,3.81),X,Z,9.23,4.24,1.12,.39)
        grille(36.26,43.13,s*3.55,4.11,2.17,4,-23,'black')
        line('brass',(35.84,3.56*s,5.59),(43.27,3.56*s,5.59),.113)
        for x in [35.83,43.39]:bolt((x,3.5*s,2.5),(0,s,0),.36)
        beam('Guard','black',(42.77,s*1.35,4.38),(56.78,1.35*s,4.38),.91,None,10)
        for j in range(7):
            tube('clay',(44.27+j*1.72,s*1.35,4.38),1.11,.81,0,10)
        line('steel',(44.11,1.41*s,5.34),(56.23,1.41*s,5.34),.29)
    pilot(-10.22,0,4.67,'ice','06')
    # A reciprocating piston inside a clear open ladder.
    for x in [42.55,55.9]:
        box('gun',x,0,4.79,1.78,5.42,3.68,.36)
        tube('brass',(x,0,6.25),1.08,1.7,0,12)
    tube('black',(49.21,0,6.24),.52,14.32,0,10)
    start(6,'dial')
    tube('steel',A,.89,6.84,0,12)
    for j in range(5):tube('clay',(-2.62+1.27*j,0,0),1.09,.57,0,10)
    tube('ice',(2.19,0,0),1,.31,0,10)
def wheel():
    start(7);cap(7)
    # Open six-pocket muzzle counter and over-barrel tension spine.
    for s in sides:
        panel('Torsion spine','honey',(24.74,2.46*s,4.28),X,Z,10.53,5.18,1.24,.65)
        slot(24.62,3.15*s,4.42,7.81,3.71,'gun')
        for j in range(4):
            x=21.97+1.71*j
            box('brass',x,3.31*s,4.47,.77,.32,2.46,.095,rot=(19,0,0))
            box('black',x,3.49*s,4.48,.34,.13,1.88,rot=(19,0,0))
        for x in [20.43,28.79]:bolt((x,3.26*s,4.53),(0,s,0),.35)
        wire('steel',[(20,1.44*s,-.25),(24,1.63*s,-1.39),(28.2,1.58*s,-1.24),(30,1.28*s,.25)],.39,8)
        panel('Sear guard','honey',(-4.08,2.44*s,5.43),X,Z,3.17,2.57,1.27,.38)
        bolt((-4.42,3.13*s,5.52),(0,s,0),.74)
        panel('Rebound slide','gun',(10.33,2.72*s,6.75),X,Z,12.14,1.53,.41,.24)
        line('brass',(4.73,s*2.94,7.14),(15.85,s*2.94,7.14),.11)
        for j in range(6):
            box('torch' if j==5 else 'steel',6.43+1.39*j,s*2.97,6.57,.61,.17,.68,.04,(20,0,0))
        bolt((5.13,2.93*s,6.55),(0,s,0),.35)
        bolt((14.73,2.93*s,6.55),(0,s,0),.35)
    pilot(-6.86,0,6.96,'torch','07')
    box('gun',-5.67,0,6.86,1.9,5.61,1.94,.31)
    for j in range(3):
        box('brass',-5.4+j*.66,0,7.92,.37,3.38,.31)
    for x in [29.58,32.84]:ring(x,3.72,.76,'brass',2.45)
    start(7,'dial')
    ring(0,3.81,2.17,'black',3.11,0,18)
    for j in range(6):
        a=j*60+30
        box('honey',*polar(A,3.84,a),2.29,.71,2.71,.13,(0,0,-a))
        box('void',*polar(A,4.24,a),1.67,.16,1.62,.042,(0,0,-a))
        box('torch' if j==0 else 'brass',*polar(A,4.35,a),.89,.14,1.12,rot=(0,0,-a))
def drum():
    start(8);rear(8);cap(8)
    for s in sides:
        panel('Retrofit','scarlet',(-12.07,s*2.99,3.12),X,Z,5.93,5.33,1.3,.68)
        grille(-14.32,-9.65,s*3.69,3.51,3.44,4,22,'black')
        beam('Rail','gun',(40.17,s*2.67,.42),(50.36,s*2.67,.42),1.22,None,10)
        for x in [41.13,42.78,47.26,48.92]:
            tube('brass',(x,s*2.67,.42),1.36,.72,0,10)
        scallop('scarlet',[(39.84,2.7),(44.21,4.72),(51.3,4.41),(50.32,.34),(41.04,-.42)],3.49,s,1.57)
        grille(42.73,49.82,s*4.26,2.69,2.14,5,24,'gun')
        line('steel',(42.16,4.2*s,1.31),(50,4.11*s,1.57),.22)
    panel('Cylinder release','scarlet',(23.13,-3.94,4.73),X,Z,8.11,2.51,.73,.61)
    panel('Lower bezel','black',(23.13,-4.32,4.73),X,Z,7.49,1.93,.23,.37)
    for j in range(4):
        box('brass',20.23+j*1.12,-4.51,4.76,.58,.26,1.49,.09,(-29,0,0))
    tube('scarlet',(25.51,-4.49,4.74),.94,.45,1,10)
    bolt((25.51,-4.79,4.74),(0,-1,0),.61)
    pilot(-12.24,0,5.39,'torch','08')
    for x in [50.47,51.49]:ring(x,3.87,.86,'gun',2)
    # The scalloped choke recedes between the side plates after firing.
    start(8,'dial')
    ring(0,3.89,2.71,'scarlet',3.26,0)
    ring(1.13,4.07,.46,'steel',3.62,0)
    for j in range(8):
        a=j*45
        box('gun',*polar(A,3.98,a),2.14,.78,1.68,.17,(0,0,-a))
        box('torch' if j%2==0 else 'brass',*polar(A,4.4,a),1.24,.15,.57,rot=(0,0,-a))
def coil():
    start(9);rear(9);cap(9)
    for s in sides:
        beam('Conduit','black',(-18,1.78*s,2.16),(-9.88,s*1.31,3.19),.89,None,10)
        panel('Load bridge','ivory',(-12.55,s*2.33,3.56),X,Z,6.88,3.91,1.21,.48)
        slot(-12.65,3*s,3.72,6.21,2.85,'gun')
        for j in range(3):
            tube('brass',(-14.61+j*2.11,s*3.07,3.52),.89,.53,1,12)
            tube('ice',(-14.61+j*2.11,s*3.38,3.52),.56,.13,1,10)
        beam('Spine','ivory',(41.87,4.56*s,4.46),(71.31,4.56*s,4.46),.88,None,10)
        beam('Spine','brass',(41.87,4.56*s,.36),(71.31,4.56*s,.36),.49,None,10)
        for j in range(10):
            x=42.94+2.96*j
            box('gun',x,5.18*s,2.42,1.73,1.16,5.35,.26,rot=(14,0,0))
            slot(x,s*5.8,2.39,1.08,4.02,'ice' if j%2==0 else 'brass',14)
        for j in range(4):
            x=56.45+j*3.86
            tube('brass',(x,0,6.25),.91,2.37,0,10)
    for x in [43.31,70.51]:
        ring(x,5.66,1.74,'ivory',3.3)
        ring(x-.51,5.88,.39,'brass')
    pilot(-12.45,0,4.86,'ice','09')
    start(9,'dial')
    for x in [-4.12,0,4.12]:
        ring(x,6.77,1.06,'brass',6.27,0,20)
        for j in range(3):
            a=j*120+60
            arc('ivory',(x,0,0),7.39,6.59,1.9,6,a=a,b=a+71,lip=.16)
            arc('ice',(x,0,0),7.51,7.35,.46,6,a=a+6,b=a+65)
    for j in range(3):tube('brass',polar(A,6.91,j*120+91),.29,8.56,0,7)
def pulse():
    start(12);rear(12);cap(12)
    for s in sides:
        wire('steel',[(-19.6,s*2.4,1.18),(-15.19,2.84*s,3.61),(-9.54,1.64*s,3.89)],.73,8)
        panel('Shoulder','iris',(-12.11,s*2.65,3.78),X,Z,6.01,3.44,1.18,.42)
        slot(-12.13,3.33*s,3.72,5.38,1.93,'gun')
        for j in range(3):
            box('petal',-13.81+j*1.71,3.47*s,3.71,1.12,.15,.77,rot=(25,0,0))
        line('brass',(28.19,s*3.88,5.31),(59.86,s*4.18,4.57),.36)
        scallop('iris',[(28.18,3.67),(33.01,5.83),(46.8,6.74),(42.71,.31),(32.84,.6)],3.93,s,1.41)
        grille(33.65,42.83,4.65*s,3.17,3.41,6,-29,'steel')
        panel('Deflector','gun',(53.53,s*4.59,3.04),X,Z,17.02,5.98,2.41,.81)
        for j in range(4):
            x=47.53+j*3.94
            box('iris',x,s*5.71,3.04,2.86,.84,4.97,.21,rot=(17,0,0))
            slot(x,6.16*s,3.16,1.67,4.1,'black',17)
        for j in range(3):
            x=46.49+j*5.85
            box('brass',x,s*4.45,-.11,2.33,.92,1.34,.13)
    axis=(52.26,-6.41,3.11)
    tube('gun',axis,4.48,1.63,1,20)
    arc('steel',(axis[0],-7.14,axis[2]),4.65,3.89,.81,24,1,lip=.12)
    tube('brass',(axis[0],-7.57,axis[2]),.71,1.73,1,12)
    pilot(-11.55,0,4.71,'petal','12')
    start(12,'dial')
    arc('brass',A,3.83,3.46,.57,20,1)
    for j in range(5):
        a=j*72
        box('iris',*polar(A,1.88,a,0,1),3.51,.92,1.37,.13,rot=(a-18,0,0))
        box('petal',*polar(A,2.15,a,-.52,1),2.12,.23,.41,.072,rot=(a-18,0,0))
    tube('black',A,1.34,1.51,1,16)
    tube('petal',(0,-.81,0),.86,.15,1,10)
RIG={5:(-11.82,-2.36,4.41),6:(50.62,0,6.24),7:(31.22,0,2.5),8:(54.18,0,2.5),9:(47.41,0,2.5),12:(52.26,-7.92,3.11)}
def build():
    g.library.clear()
    for f in (marksman,rifle,wheel,drum,coil,pulse):f()
def bake():
    OUT.mkdir(parents=True,exist_ok=True)
    build()
    for n,p in g.library.items():
        rows=''.join(g.serialized((g.PALETTE[m],a,b,c)for m,a,b,c in g.triangles(p))).encode('ascii')
        (OUT/(n+'.tri')).write_bytes(rows)
        print(n,len(rows.splitlines()))
if __name__=='__main__':bake()

def trace():
    for row in (HERE/'MachinedTrace.txt').read_text().splitlines():
        i,f,*d=map(float,row.split());yield int(i),int(f),tuple(d[:3]),tuple(d[3:])
def active():
    for row in (RIVET/'RivetTrace.txt').read_text().splitlines():
        i,f,*d=map(float,row.split());yield int(i),int(f),tuple(d[:3]),(d[3],0.,0.)
def vent(i):
    line=next(q for q in (RIVET.parent/'Source/Flux/RivetPorts.inl').read_text().splitlines()if q.endswith(' %d %s'%(i,fit.NAMES[i])))
    p=tuple(float(x.strip('f')) for x in line.strip().lstrip('{').split(',')[:3])
    return p,(0.,0.,-22.)
def placement(i):
    n=fit.NAMES[i]
    yield n+'_frame',g.A,g.A
    yield n+'_mag',g.A,g.A
    yield n+'_machined_jacket',g.A,g.A
    yield n+'_machined_dial',*next((p,r)for j,f,p,r in trace()if i==j and f==0)
    yield 'rivet_%d_rail'%i,g.A,g.A
    yield 'rivet_%d_drive'%i,*next((p,r)for j,f,p,r in active() if j==i and f==0)
    if i in (9,12):yield 'rivet_valve',*vent(i)
def read(n):
    path=(OUT/(n+'.tri'))if '_machined'in n else (riv.OUT/(n+'.tri')) if n.startswith('rivet_')else fit.locate(n)
    return g.deserialize(path.read_bytes().splitlines())
def transform(n,p,r):
    for c,*tri in read(n):yield c,*(add(p,spin(t,r))for t in tri)
def preview():
    for i in DATA:
        rows=[]
        for n,p,r in placement(i):
            rows.extend(g.serialized(transform(n,p,r)))
        buf=''.join(rows).encode('ascii')
        out=OUT/(fit.NAMES[i]+'_machined_preview.tri')
        out.write_bytes(buf)
        print(out.stem,len(rows),'tris',len(buf),'bytes')
if __name__=='__main__':preview()
