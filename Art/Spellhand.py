"""Three casting instruments, each built from closed solids in centimetres.
-X is the side seen by the player. The moving leaves use independent real
right and left meshes, never a negative scale transform.
"""
import sys,math
from math import pi,cos,sin,tau,sqrt,radians
from pathlib import Path
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
DEST=HERE.parent/'Content'/'Models'
SOURCE=HERE.parent/'Source'/'Flux'
SPEC=['brake','bud','quill']
PART=['heart','left','right','line']
def key(s,i):return 'spellhand_line'if i==3 else 'spellhand_'+SPEC[s]+'_'+PART[i]
def color(s,k):
    return tuple(bytes.fromhex(['1A2537','E89B47','FF355C','163746','F6F1DD','FF355C','321E50','C283FF','FF355C'][s*3+k]))
def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def add(a,b):return tuple(x+y for x,y in zip(a,b))
def mul(a,f):return tuple(x*f for x in a)
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def cross(a,b):
    x,y,z=a;u,v,w=b
    return y*w-z*v,z*u-x*w,x*v-y*u
def unit(a):return mul(a,1./sqrt(dot(a,a)))
X=(1.,0.,0.);Y=(0.,1.,0.);Z=(0.,0.,1.)
def spin(v,angle):
    x,y,z=v;c=cos(angle);s=sin(angle)
    return x,y*c-z*s,z*c+y*s
shapes={}
def choose(s,i):
    global out
    out=shapes[key(s,i)]=[]
def cast(id,label,v,f):
    signed=sum(dot(v[face[0]],cross(v[face[k]],v[face[k+1]])) for face in f for k in range(1,len(face)-1))
    assert abs(signed)>.000001,(label,signed)
    out.append((label,id,v,f if signed>0 else [p[::-1]for p in f]))
def loft(k,label,seq,rim=False):
    m,n=len(seq),len(seq[0])
    faces=[]if rim else [tuple(reversed(range(n))),tuple(range((m-1)*n,m*n))]
    for h in range(m if rim else m-1):
        a=h*n;b=((h+1)%m)*n
        faces.extend((a+i,a+(i+1)%n,b+(i+1)%n,b+i)for i in range(n))
    cast(k,label,[a for v in seq for a in v],faces)
def plate(k,label,coords,x=-.03,d=.22,bevel=.085,ang=0):
    y,z=map(lambda t:sum(t)/len(t),zip(*coords))
    edges=[(x+d/2,1),(x-d/2+d*.24,1),(x-d/2,1-bevel)]if bevel else[(x+d/2,1),(x-d/2,1)]
    loft(k,label,[[spin((u,y+(a-y)*s,z+(b-z)*s),ang)for a,b in coords]for u,s in edges])
def tile(k,label,y,z,w,h,x=-.16,d=.11,corner=.0,ang=0,b=0):
    Y,Z=w/2,h/2
    points=[(-Y,-Z),(Y,-Z),(Y,Z),(-Y,Z)]if not corner else[
        (-Y,-Z+corner),(-Y+corner,-Z),(Y-corner,-Z),(Y,-Z+corner),(Y,Z-corner),(Y-corner,Z),(-Y+corner,Z),(-Y,Z-corner)]
    plate(k,label,[(y+i,z+j)for i,j in points],x,d,b,ang)
def axle(k,label,p,r,depth,n=10,off=0):
    x,y,z=p
    plate(k,label,[(y+r*cos(j*tau/n+off),z+r*sin(j*tau/n+off))for j in range(n)],x,depth,.125 if depth>.20 else 0.)
def peg(y,z,x,r):
    axle(1,'Ferrule',(x,y,z),r,.075,6)
    axle(0,'Drill',(x-.033,y,z),r*.61,.066,6)
def hoop(k,label,x,y,z,r,w,h,n=14,arc=None):
    a,b=arc or (0,tau)
    loft(k,label,[[(x+d,y+rad*cos(a+(b-a)*i/n),z+rad*sin(a+(b-a)*i/n)) for d,rad in [
        (h/2,r-w),(h/2,r),(-h/2,r),(-h/2,r-w)]]for i in range(n+int(arc is not None))],arc is None)
def eye():
    for sign in (-1,1):
        axle(0,'Hinge receiver',(.14,sign*1.01,-.33),.298,.32,8)
        axle(1,'Bushing',(-.265,sign*1.01,-.33),.251,.18,8)
        axle(0,'Fastener',(-.356,sign*1.01,-.33),.19,.104,8)
        axle(2,'Pulse',(-.413,sign*1.01,-.33),.103,.061,6)
def brake():
    choose(0,0)
    plate(0,'Pressure casting',[(-1.09,-.59),(-1.07,.52),(-.56,.97),(.56,.97),(1.07,.52),(1.09,-.59),(.57,-1.04),(-.57,-1.04)],.15,.77,.115)
    tile(1,'Breech',0,.059,1.86,1.48,-.251,.305,.30,b=.12)
    tile(0,'Drain',0,.054,1.48,1.14,-.41,.11,.19)
    for j in (-1,0,1):
        h=.91-.22*abs(j)
        tile(2,'Charge stack',.411*j,.059,.22,h,-.47,.1,.07)
    for s in (-1,1):
        plate(1,'Claw',[(s*.31,-1.18),(s*.72,-1.06),(s*1.13,-.52),(s*.95,-.41),(s*.39,-.83)],-.093,.272,.11)
    tile(1,'Ridge',0,.93,.92,.30,-.035,.453,.09)
    tile(2,'Pilot notch',0,.958,.436,.085,-.27,.068)
    eye()
    choose(0,2)
    plate(0,'Rail web',[(-.252,-.17),(-.287,1.39),(.22,2.49),(.46,2.62),(.74,2.43),(.83,1.23),(.26,-.25)],-.016,.264,.117)
    plate(1,'Copper split-jaw',[(-.17,.35),(-.14,1.45),(.27,2.52),(.44,2.65),(.592,2.5),(.53,1.25),(.15,.35)],-.155,.19,.1)
    plate(0,'Cooling vent',[(-.08,.79),(-.04,1.48),(.33,2.38),(.42,1.36),(.11,.79)],-.25,.105,.0)
    for j in range(4):
        a=.047+j*.083;t=.984+j*.244
        plate(2 if j in (1,3) else 1,'Vent fins',[(a-.05,t),(a+.23,t+.05),(a+.235,t+.172),(a-.057,t+.118)],-.303,.057,.025)
    plate(1,'Clipped spur',[(.34,.49),(.64,1.56),(.83,1.83),(.895,1.36),(.67,.66)],-.02,.389,.12)
    peg(.14,.54,-.262,.112)
    tile(2,'Witness mark',.74,1.34,.197,.14,-.21,.07)
def bud():
    choose(1,0)
    axle(0,'Turquoise cup',(.08,0,0),1.023,.681,12)
    hoop(1,'Porcelain race',-.229,0,0,1.016,.156,.22,16)
    for i in range(4):
        t=tau*i/4
        tile(1,'Porcelain stem',0,.367,.501,.812,-.353,.17,.092,t,.09)
        tile(2,'Open cross',0,.371,.27,.611,-.44,.105,.04,t)
    axle(2,'Medic seal',(-.442,0,0),.217,.126,8)
    hoop(2,'Socket',-.267,0,0,.832,.073,.092,12)
    tile(1,'Tail',0,-.97,.458,.488,-.158,.349,.141,b=.19)
    eye()
    choose(1,2)
    plate(0,'Leaf hinge',[(-.185,-.16),(-.325,.96),(.18,1.93),(.53,1.21),(.38,.28),(.195,-.14)],.001,.28,.166)
    plate(1,'Enamel calyx',[(-.22,.43),(-.408,1.43),(-.307,1.991),(.015,2.39),(.376,1.81),(.417,1.23),(.18,.45)],-.147,.235,.176)
    plate(0,'Vein',[(-.116,.53),(-.226,1.47),(-.038,1.913),(.105,1.51),(.134,.91)],-.249,.077,0)
    plate(2,'Pistil',[(-.064,.679),(-.147,1.414),(-.044,1.71),(.041,1.429),(.038,.95)],-.299,.068,.067)
    plate(0,'Secondary petal',[(.175,.22),(.17,.821),(.46,1.433),(.831,1.86),(.994,1.31),(.841,.795)],.064,.251,.116)
    plate(1,'Pollen shield',[(.323,.45),(.399,1.07),(.814,1.75),(.913,1.27),(.767,.817)],-.071,.172,.132)
    axle(2,'Throat',(-.173,.667,1.134),.118,.071,8)
    peg(.023,.36,-.252,.097)
    for j in range(2):
        tile(0,'Pearl setting',.798-j*.08,1.53-j*.55,.162,.143,-.106,.11,.035)
        axle(2,'Pearl',(-.163,.798-j*.08,1.53-j*.55),.057,.034,6)
def quill():
    choose(2,0)
    plate(0,'Cloisonne spine',[(0,-1.32),(.879,-.551),(1.025,.174),(0,1.216),(-1.025,.174),(-.879,-.551)],.151,.72,.122)
    for j in range(4):
        t=j*pi/2
        tile(1,'Cut seat',0,.672,.973,.201,-.283,.295,ang=t+pi/4,b=.082)
        tile(2,'Metal inlay',0,.671,.581,.071,-.446,.077,ang=t+pi/4)
    plate(2,'Iolite key',[(0,-.84),(.474,0),(0,.839),(-.474,0)],-.31,.36,.52)
    plate(0,'Table',[(0,-.49),(.198,0),(0,.48),(-.198,0)],-.501,.083,.16)
    plate(1,'Gleam',[(0,-.34),(.105,0),(0,.332),(-.105,0)],-.546,.056,0)
    eye()
    choose(2,2)
    plate(0,'Grip',[(-.173,-.17),(-.312,.933),(.094,1.348),(.433,.55),(.187,-.14)],.061,.362,.111)
    plate(1,'Crystal nib',[(-.232,.698),(-.251,1.73),(.11,2.876),(.421,1.286),(.214,.68)],-.156,.269,.29)
    plate(0,'Cut tine',[(-.098,.812),(-.128,1.637),(.087,2.588),(.227,1.24),(.14,.804)],-.282,.084,.24)
    plate(2,'Lightning',[(-.036,.871),(-.013,1.597),(.092,2.244),(.151,1.273),(.084,.842)],-.351,.084,.072)
    plate(0,'Stem guard',[(.159,.224),(.738,.759),(1.126,1.931),(.65,1.523),(.237,.902)],.121,.224,.101)
    plate(1,'Nib echo',[(.252,.331),(.73,.874),(1.133,2.022),(.58,1.42)],-.016,.16,.174)
    plate(2,'Crossguard',[(-.267,.412),(.06,.242),(.499,.552),(-.109,.639)],-.12,.165,.1)
    peg(.049,.112,-.26,.139)
def thread():
    choose(0,3)
    def section(x,y,z,r):
        return [(x,y+r*cos(j*tau/5),z+r*sin(j*tau/5))for j in range(5)]
    for side in (1,-1):
        rings=[section(t,side*.48*sin(t*pi),side*.321*sin(t*tau),.062+.039*sin(t*pi))for t in (0,.18,.41,.62,.8,1)]
        loft(2,'Paired current',rings)
    for t in (.26,.56,.81):
        loft(2,'Mote',[section(t-.034,0,0,.05),section(t,0,0,.203),section(t+.031,0,0,.048)])
def build():
    shapes.clear()
    for s,fn in enumerate([brake,bud,quill]):
        fn()
        shapes[key(s,1)]=[(label,k,[(x,-y,z)for x,y,z in v],[f[::-1]for f in fs])for label,k,v,fs in shapes[key(s,2)]]
    thread()
def tris(part):
    for title,k,v,fs in part:
        for f in fs:
            for i in range(1,len(f)-1):yield k,v[f[0]],v[f[i+1]],v[f[i]]
def emit():
    DEST.mkdir(parents=True,exist_ok=True)
    for s in range(3):
        total=sections=0
        for i in range(4):
            n=key(s,i)
            q=list(tris(shapes[n]))
            total+=len(q);sections+=len(set(t[0]for t in q))
            f=lambda a:'0'if abs(a)<.00005 else f'{a:.5f}'.rstrip('0').rstrip('.')
            payload=''.join(' '.join(map(str,color(s,k)))+' '+' '.join(map(f,a+b+c))+'\n'for k,a,b,c in q)
            (DEST/(n+'.tri')).write_bytes(payload.encode('ascii'))
        print(SPEC[s],total,'triangles',sections,'sections')
        assert total<=1900 and sections<=10
if __name__=='__main__':build();emit()
