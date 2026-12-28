from Kiln import *
sys.path.insert(0,str(ROOT/'Art'))
from HighlineCheck import vertices,transform,Solid,Sheet,write_png
from HighlinePose import sleeve

# Sightline baseline, omit breathing and strafe bob for repeatable comparisons.
def receiver(i,ads=0,reload=0):
    dip=smooth(0,.2,reload)*(1-smooth(.7,1,reload))
    rack=sin(pi*max(0,min(1,(reload-.7)*5)))
    return (38-2*rack,16-16*ads,-16+5*ads-3*dip),(-7*dip,-4*(1-ads)-9*dip,-46*dip+5*rack)
def magazine(t):
    d=smooth(.16,.4,t)*(1-smooth(.46,.7,t));h=sin(pi*d)
    return ((-4*d-4*h,2*d+(3 if t<.43 else -4)*h+14*d*d*d,-32*d),(-20*d,(16 if t<.43 else -19)*h,5*d-14*h),d<.96)
def reloadpose(i,t):
    k,g,r=GRIPS[i]
    mp,mr,_=magazine(t);l,a,b=LOADS[i]
    grip=smooth(.03,.16,t)*(1-smooth(.7,.94,t))
    arc=sin(pi*grip)
    p=add(mix(g,add(mp,spin(a,mr)),grip),mul((-1.6,-12.8,-5),arc))
    return l if grip>=.48 else k,p,add(mix(r,mr,grip),(0,-9*arc,-7*arc))
def pose(i,ads=0,cycle=0,stroke=0,t=0):
    wp=receiver(0,ads,reload=t)
    for c,a,b,d in (reloaded(i,t) if t else assembled(i,cycle,stroke,ads)):
        yield (c,*(add(wp[0],spin(v,wp[1])) for v in (a,b,d)))
    yield from transform('hand_right',RIGHT,parent=wp)
    yield from transform('hand_trigger',add(RIGHT,TRIGGER),(0,-10*stroke,0),parent=wp)
    yield from transform('rook_pin',(0,-(2,2.5,3.3,1.95,2.35)[i],0),parent=wp)
    k,p,r=reloadpose(i,t) if t else GRIPS[i]

    yield from transform('hand_'+k,p,r,parent=wp)
    for side,anchor,elbow in [('left',p,(6,-25,-42)),('right',RIGHT,(6,28,-42))]:
        w=add(wp[0],spin(anchor,wp[1]))
        sr,ss=sleeve(w,elbow)
        yield from transform('sleeve_'+side,w,sr,ss)
def reloaded(i,t):
    stage=sin(pi*max(0,min(1,(t-.65)*4)))
    for key,p,r in locations(i,0,stage,0):
        if key.endswith('_mag'):
            p,r,show=magazine(t)
            if not show:continue
        for c,a,b,d in deserialize(data(key,OUT)):

            yield c,*(add(p,spin((v[0],v[1],v[2]),r)) for v in (a,b,d))
def review():
    sheet=Sheet(2,5,635,337)
    shape=Sheet(1,5,780,320)
    for i in range(5):
        sheet.view(i*2,pose(i),(1,.21,-.23),56)
        sheet.view(i*2+1,pose(i,1,.66,.15),(1,0,-.115),53)
        shape.view(i,assembled(i),(.39,1,-.61),origin=(9 if i==0 else 23,0,0),scale=11.25 if i==0 else 7.51)
    motion=Sheet(2,5,490,276)
    for i in range(5):
        motion.view(i*2,pose(i,0,.36,1),(1,.18,-.19),71)
        motion.view(i*2+1,pose(i,t=.214),(1,.22,-.44),72)
    for pic,title in [(sheet,'KilnAim'),(shape,'Kiln'),(motion,'KilnMotion')]:
        write_png(HERE/(title+'.png'),pic.width,pic.height,pic.pixels)
def audit():
    for i,n in enumerate(RIGS):
        print(n)
        full=list(assembled(i))
        assert list(serialized(full))==[v.decode()+'\n' for v in data(n+'_preview',OUT)]
        for part,*_ in locations(i):
            rows=list(deserialize(data(part,OUT)))
            edges=Counter();seen=set();vol=0
            for c,a,b,d in rows:
                normal=cross(sub(b,a),sub(d,a))
                assert dot(normal,normal)>1e-10,(part,a,b,d)
                vol+=dot(normal,a)
                key=tuple(sorted([a,b,d]))
                assert key not in seen,(part,key)
                seen.add(key)
                edges.update([(a,b),(b,d),(d,a)])
            assert vol>0 and all(v==edges[b,a] for (a,b),v in edges.items())
        max_x=max(v[0] for _,*tri in full for v in tri)
        assert abs(max_x-TIPS[i])<.001 and 9000<=len(full)<=18000
        print('Maximum x',max_x)
        mag=Solid(list(deserialize(data(n+'_mag',OUT))))
        l,p,r=LOADS[i]
        fit=mag.ratio(vertices('hand_'+l,p,r))
        
        assert fit[0]<3 and fit[1]>0
        print('Loader',fit)
        for t in [0,.5,1]:
            solid=Solid(full if t==0 else list(assembled(i,t,t,t)))
            k,p,r=GRIPS[i]

            left=solid.ratio(vertices('hand_'+k,p,r));right=solid.ratio(vertices('hand_right',RIGHT))
            
            assert left[1] and right[1] and max(left[0],right[0])<3
            print(t,'left',left,'right',right)
            assert all(not list(solid.crossings(y,z+11)) for y,z in [(0,0),(-.13,0),(.13,0),(0,.13),(0,-.13)]),(n,t)


if __name__=='__main__':
    if '--render' in sys.argv:review()
    else:audit()
