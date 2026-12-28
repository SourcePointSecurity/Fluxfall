"""Offline motion rig for paired sidearms and Hailstone. Uses the live Highline glove source."""
from Glassmakers import *
sys.path.insert(0,str(ROOT/'Art'))
from HighlineCheck import Solid,Sheet,write_png
from HighlinePose import sleeve
def props(k):
    for f in (GLOVE,ROOT/'Saved/Starfall/Models/Content/Models'):
        if (f/(k+'.tri')).is_file():return list(deserialize(data(k,f)))
    raise FileNotFoundError(k)
def world(tris,p,r=A,s=(1,1,1)):
    for c,a,b,d in tris:
        yield c,*(add(p,spin(tuple(x*y for x,y in zip(v,s)),r)) for v in ((a,b,d) if s[1]>0 else (a,d,b)))
def verts(tris):return {v for _,*tri in tris for v in tri}
def points(k,p=A,r=A):return verts(world(props(k),p,r))
def mirror(tris):
    for c,a,b,d in tris:yield c,*((x,-y,z) for x,y,z in (a,d,b))
def grip(i,t=0):
    k,g=SUPPORT[i];l,load=LOADS[i]
    mp,mr,_=magazine(t)
    f=smooth(.03,.16,t)*(1-smooth(.70,.94,t))
    a=sin(pi*f)
    return (l if f>=.48 else k,add(mix(g,add(mp,spin(load,mr)),f),mul((-1.6,-12.8,-5),a)),add(mul(mr,f),(0,-9*a,-7*a)))
def receiver(i,ads=0,kick=0,t=0,hand=1):
    dip=smooth(0,.2,t)*(1-smooth(.7,1,t));rack=sin(pi*max(0,min(1,(t-.7)*5)))
    if i==0:
        drop=smooth(.16,.4,t)*(1-smooth(.46,.7,t))
        pos=mix((38,16*hand,-16),(38,0,-11) if hand>0 else (36,-18,-16.5),ads)
        ang=mix((0,-4*hand,0),A if hand>0 else (-2,5,-14),ads)
        return add(pos,(11*drop+7*dip-4*kick,-3*dip*hand,6*dip)),add(ang,(2*dip+(5-2*ads)*kick,-10*dip*hand,45*dip*hand))
    return (38-5*kick-2*rack,16-16*ads,-16+5*ads-3*dip),((1.6 if ads>.6 else 4)*kick-7*dip,-4*(1-ads)-9*dip,-46*dip+5*rack)
def pose(i,ads=0,kick=0,t=0,other=0):
    for hand in ([1] if i else [1,-1]):
        j=kick if hand==1 else other
        u=t if i else max(0,min(1,(t-(.12 if hand<0 else 0))/.88))
        gun=receiver(i,ads,j,u,hand)
        def part():
            yield from assembled(i,j,u)
            yield from world(props('hand_right'),RIGHT)
            yield from world(props('hand_trigger'),add(RIGHT,TRIGGER),(0,-10*j,0))
            yield from world(props('lyra'),PIN[i])
        yield from world(part(),*gun,s=(1,hand,1))
        w=add(gun[0],spin((RIGHT[0],hand*RIGHT[1],RIGHT[2]),gun[1]))
        yield from world(props('sleeve_right'),w,*sleeve(w,(6,28*hand,-42))) if hand==1 else world(props('sleeve_left'),w,*sleeve(w,(6,28*hand,-42)))
        if i:
            k,p,r=grip(i,t)
            yield from world(world(props('hand_'+k),p,r),*gun)
            w=add(gun[0],spin(p,gun[1]))
            yield from world(props('sleeve_left'),w,*sleeve(w,(6,-25,-42)))
def draw():
    gun=Sheet(1,2,990,507);profile=Sheet(1,2,800,360)
    motion=Sheet(2,3,655,364)
    for i in range(2):
        profile.view(i,assembled(i),(0,-1,0),origin=(8 if not i else 27,0,-3),scale=11 if not i else 9)
        gun.view(i,assembled(i),(.44,1,-.47),origin=(9 if i==0 else 26,0,-1),scale=13.9 if i==0 else 9.92)
        motion.view(i*2,pose(i),(1,0,0),94)
        motion.view(i*2+1,pose(i,1),(1,0,0),76)
        motion.view(i+4,pose(i,t=.255),(1,0,0),94)
    for sheet,k in [(gun,'Glassworks'),(motion,'GlassMotion'),(profile,'GlassProfile')]:
        write_png(HERE/(k+'.png'),sheet.width,sheet.height,sheet.pixels)
def validate(i):
    n=RIGS[i]
    full=list(assembled(i))
    for k,*_ in locations(i):
        rows=read(k)
        edges=Counter();seen=set();vol=0
        for c,a,b,d in rows:
            normal=cross(sub(b,a),sub(d,a))
            assert dot(normal,normal)>1e-10,(k,a,b,d)
            vol+=dot(normal,a)
            key=tuple(sorted([a,b,d]))
            assert key not in seen,(k,key)
            seen.add(key)
            edges.update([(a,b),(b,d),(d,a)])
        assert vol>0 and all(v==edges[b,a] for (a,b),v in edges.items()),k
    assert list(serialized(full))==[v.decode()+'\n' for v in data(n+'_preview',OUT)]
    print(n,len(full),bounds(full))
    mag=Solid(read(n+'_mag'))
    k,p=LOADS[i]
    # Contact along the actual loading axis. The drum touches the palm on its underside.
    axis=lambda v:(v[2],v[0],v[1])
    vertical=Solid([(m,axis(a),axis(b),axis(d)) for m,a,b,d in read(n+'_mag')])
    load=vertical.ratio([axis(v) for v in points('hand_'+k,p)])
    assert load[0]<3 and load[1],(k,load)
    print('load',load)
    for j in range(3):
        kick=.5*j
        gun=Solid(list(assembled(i,kick)))
        main=gun.ratio(points('hand_right',RIGHT))
        trigger=gun.ratio(points('hand_trigger',add(RIGHT,TRIGGER),(0,-10*kick,0)))
        assert main[1] and main[0]<1 and trigger[1] and trigger[0]<2
        print('right',main,'trigger',trigger)
        if i:
            k,p=SUPPORT[i];left=gun.ratio(points('hand_'+k,p))
            assert left[1] and left[0]<1
            print('left',left)
        assert all(not list(gun.crossings(y,z+11)) for y,z in [(0,0),(-.13,0),(.13,0),(0,.13),(0,-.13)])
    frame=Solid(read(n+'_frame'))
    for pin in ('vega_pin','moss_pin','lux_pin','flint_pin','nyx_pin','sol_pin','rook_pin','iris_pin','tern','briar','lyra','beryl'):
        l=[(v,frame.depth(v)) for v in points(pin,PIN[i])]
        assert any(d<.25 for v,d in l),(pin,'detached')
        hidden=sum(d<-.05 for v,d in l if v[0]<-7.8)
        assert hidden<=5,(pin,hidden)
if __name__=='__main__':
    if '--render' in sys.argv:draw()
    else:
        for i in range(2):validate(i)

