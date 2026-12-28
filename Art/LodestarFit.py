"""Hand and receiver tests. Uses the Highline glove assets."""
from Lodestar import *
sys.path.insert(0,str(ROOT/'Art'))
from HighlineCheck import Solid,Sheet,write_png
from HighlinePose import sleeve
@lru_cache(None)
def props(k):
    if k.startswith(('hand_','sleeve_')) and '--highline' not in sys.argv:
        k='lens_'+('m' if '--medic' in sys.argv else 'a' if '--arcane' in sys.argv else 'g')+'_'+k
    for f in (ROOT/'Saved/Lens/Gauntlets/Content/Models',GLOVE,ROOT/'Saved/Prismforge/Kit/Content/Models',ROOT/'Saved/Starfall/Models/Content/Models'):
        if (f/(k+'.tri')).is_file():return list(deserialize(data(k,f)))
    raise FileNotFoundError(k)
def world(tris,p,r=A,s=(1,1,1)):
    for c,a,b,d in tris:
        yield c,*(add(p,spin(tuple(x*y for x,y in zip(v,s)),r)) for v in ((a,b,d) if s[1]>0 else (a,d,b)))
def verts(tris):return {v for _,*tri in tris for v in tri}
def points(k,p=A,r=A):return verts(world(props(k),p,r))
def mirror(tris):
    for c,a,b,d in tris:yield c,*((x,-y,z) for x,y,z in (a,d,b))

PINS=('vega_pin','moss_pin','lux_pin','flint_pin','nyx_pin','sol_pin','rook_pin','iris_pin','tern','briar','lyra','beryl')
def grip(i,t=0,j=0,pump=0):
    k,g=SUPPORT[i];l,load=LOADS[i]
    ang=ANGLES[i]
    if i==1:g=add(g,(-6.4*pump,0,0))
    mp,mr,_=magazine(t)
    f=smooth(.03,.16,t)*(1-smooth(.70,.94,t))
    a=sin(pi*f)
    return (l if f>=.48 else k,add(mix(g,add(mp,spin(load,mr)),f),mul((-1.6,-12.8,-5),a)),add(mix(ang,mr,f),(0,-9*a,-7*a)))
RELOAD=[(56,-4,13,3),(56,-4,13,3),(65,-5,14,3.2),(65,-5,14,3.2)]
def receiver(i,ads=0,kick=0,t=0,hand=1,angle=None):
    if angle is None:angle=RELOAD[i]
    dip=smooth(0,.2,t)*(1-smooth(.7,1,t));rack=sin(pi*max(0,min(1,(t-.7)*5)))
    drop=smooth(.16,.4,t)*(1-smooth(.46,.7,t))
    if angle==-46:return (38-5*kick-2*rack,16-16*ads,-16+5*ads-3*dip),((1.6 if ads>.6 else 4)*kick-7*dip,-4*(1-ads)-9*dip,-46*dip+5*rack)
    pitch=2
    if isinstance(angle,tuple):angle,pitch,yaw,z=angle
    else:yaw,z={70:(23,9.5),65:(19,5.7),60:(19,4.7),61:(18,3.8),58:(15,4.)}[angle]
    return (38-5*kick-2*rack+11*drop+7*dip,16-16*ads,-16+5*ads+z*dip),((1.6 if ads>.6 else 4)*kick+pitch*dip,-4*(1-ads)-yaw*dip,angle*dip+5*rack)
def pose(i,ads=0,kick=0,t=0,pump=0,turn=0,eject=0,modules=0,angle=None):
    gun=receiver(i,ads,kick,t,angle=angle)
    def part():
        yield from assembled(i,kick,t,pump=pump,turn=turn,eject=eject)
        yield from world(props('hand_right'),RIGHT)
        yield from world(props('hand_trigger'),add(RIGHT,TRIGGER),(0,-10*kick,0))
        yield from world(props('lyra'),PIN[i])
        if modules:
            yield from world(props('prism'+str(modules)),(11,0,11))
            yield from world(props('prism'+str(4+modules)),(5,-4.7,2.55))
    yield from world(part(),*gun)
    w=add(gun[0],spin(RIGHT,gun[1]))
    yield from world(props('sleeve_right'),w,*sleeve(w,(6,28,-42)))
    k,p,r=grip(i,t,kick,pump)
    yield from world(world(props('hand_'+k),p,r),*gun)
    w=add(gun[0],spin(p,gun[1]))
    yield from world(props('sleeve_left'),w,*sleeve(w,(6,-25,-42)))
def draw():
    profile=Sheet(1,4,930,452)
    motion=Sheet(3,4,644,360)
    for i in range(4):
        profile.view(i,assembled(i),(0,-1,0),origin=((19,22,24,26)[i],0,-2),scale=(11,10,10,8.6)[i])
        for j,v in enumerate((pose(i),pose(i,1),pose(i,t=.245))):
            motion.view(i*3+j,v,(1,0,0),76 if j==1 else 94)
    for sheet,k in ((profile,'LodestarProfile'),(motion,'LodestarMotion')):
        write_png(HERE/(k+'.png'),sheet.width,sheet.height,sheet.pixels)
def check(i):
    n=RIGS[i]
    print(n,bounds(assembled(i)))
    frame=Solid(read(n+'_frame'))
    mag=Solid(read(n+'_mag'))
    k,p=LOADS[i]
    axis=lambda v:(v[2],v[0],v[1])
    vertical=Solid([(m,axis(a),axis(b),axis(d)) for m,a,b,d in read(n+'_mag')])
    print('load',vertical.ratio([axis(v) for v in points('hand_'+k,p)]))
    for j in [0.,.5,1.]:
        gun=Solid(list(assembled(i,j,pump=j,turn=j)))
        main=gun.ratio(points('hand_right',RIGHT))
        trigger=gun.ratio(points('hand_trigger',add(RIGHT,TRIGGER),(0,-10*j,0)))
        k,u,r=grip(i,0,j,j)
        left=gun.ratio(points('hand_'+k,u,r))
        print('kick',j,main,trigger,left)
    for pin in PINS:
        l=[(v,frame.depth(v)) for v in points(pin,PIN[i])]
        hidden=sum(d<-.05 for v,d in l if v[0]<-7.8)
        if hidden>5 or not any(d<.25 for v,d in l):print(pin,hidden,min(d for _,d in l))
if __name__=='__main__':
    if '--render' in sys.argv:draw()
    else:
        for i in range(4):check(i)

