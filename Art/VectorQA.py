"""Portable grip-fit and sightline checks. Optional CPU renders with --render."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Vector import *
from HighlineCheck import vertices,transform,Solid,Sheet,write_png
from HighlinePose import RIGHT,TRIGGER,receiver,sleeve,magazine
GRIPS=[('vertical',(15.67,-5.31,-6.87),(-2,0,0)),('cradle',(34.7,-8.83,-6.39),ZERO),
       ('vertical',(15.68,-5.33,-6.87),(-2,0,0)),('cradle',(32,-9,-8.68),ZERO)]
LOADS=[('load',(6.97,-5.72,-11.03),ZERO),('box',(12,-13.91,-18.55),ZERO),
       ('load',(7.04,-6.32,-12.28),ZERO),('box',(13,-14,-17.15),ZERO)]
def pose(i,ads=0,cycle=0,stroke=0,t=0):
    wp=receiver(0,ads,reload=t)
    for c,a,b,d in (reloaded(i,t) if t else assembled(i,cycle,stroke,ads)):
        yield (c,*(add(wp[0],spin(v,wp[1])) for v in (a,b,d)))
    yield from transform('hand_right',RIGHT,parent=wp)
    yield from transform('hand_trigger',add(RIGHT,TRIGGER),(0,-10*stroke,0),parent=wp)
    yield from transform('rook_pin',*wp)
    k,p,r=reloadpose(i,t) if t else GRIPS[i]
    if i==1 and not t:p=add(p,(-STROKES[i]*stroke,0,0))
    yield from transform('hand_'+k,p,r,parent=wp)
    for side,anchor,elbow in [('left',p,(6,-25,-42)),('right',RIGHT,(6,28,-42))]:
        w=add(wp[0],spin(anchor,wp[1]))
        sr,ss=sleeve(w,elbow)
        yield from transform('sleeve_'+side,w,sr,ss)
def reloaded(i,t):
    stage=sin(pi*max(0,min(1,(t-.65)*4)))
    for key,p,r,sign in locations(i,0,stage,0):
        if key.endswith('_mag'):
            p,r,show=magazine(t)
            if not show:continue
        for c,a,b,d in deserialize(data(key,DEST)):
            if sign<0:b,d=d,b
            yield c,*(add(p,spin((v[0],v[1]*sign,v[2]),r)) for v in (a,b,d))
def review():
    sheet=Sheet(2,4,635,337)
    shape=Sheet(2,2,690,395)
    for i in range(4):
        sheet.view(i*2,pose(i),(1,.21,-.23),56)
        sheet.view(i*2+1,pose(i,1,.66,.15),(1,0,-.115),53)
        shape.view(i,assembled(i),(.39,1,-.61),origin=(18,0,0),scale=5.8 if i==0 else 6.47)
    motion=Sheet(2,4,490,276)
    for i in range(4):
        motion.view(i*2,pose(i,0,.36,1),(1,.18,-.19),71)
        motion.view(i*2+1,pose(i,t=.214),(1,.22,-.44),72)
    for pic,title in [(sheet,'VectorAim'),(shape,'Vector'),(motion,'VectorMotion')]:
        write_png(ROOT/(title+'.png'),pic.width,pic.height,pic.pixels)
def audit():
    for i,n in enumerate(RIGS):
        print(n)
        full=list(assembled(i))
        assert list(serialized(full))==[v.decode()+'\n' for v in data(n+'_preview',DEST)]
        for part,*_ in locations(i):
            rows=list(deserialize(data(part,DEST)))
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
        assert abs(max_x-TIPS[i])<.001 and 15000<=len(full)<=24000
        print('Maximum x',max_x)
        mag=Solid(list(deserialize(data(n+'_mag',DEST))))
        l,p,r=LOADS[i]
        fit=mag.ratio(vertices('hand_'+l,p,r))
        assert fit[0]<5 and fit[1]>0
        print('Loader',fit)
        for t in [0,.5,1]:
            solid=Solid(full if t==0 else list(assembled(i,t,t,t)))
            k,p,r=GRIPS[i]
            if i==1:p=add(p,(-STROKES[i]*t,0,0))
            left=solid.ratio(vertices('hand_'+k,p,r));right=solid.ratio(vertices('hand_right',RIGHT))
            assert left[1] and right[1] and max(left[0],right[0])<6
            print(t,'left',left,'right',right)
            assert all(not list(solid.crossings(y,z+11)) for y,z in [(0,0),(-.13,0),(.13,0),(0,.13),(0,-.13)]),(n,t)


def table():
    def fmt(q):return '('+','.join(str(float(v)) for v in q)+')'
    lines=['// Append inside HandAnchors and raise the array-count assertion to 30.']
    for i,n in enumerate(RIGS):
        k,p,r=GRIPS[i];l,q,w=LOADS[i]
        lines.append(' {TEXT("hand_'+k+'"),FVector'+fmt(p)+',FRotator'+fmt(r)+',TEXT("hand_'+l+'"),FVector'+fmt(q)+',FRotator'+fmt(w)+'}, // '+str(i+26)+' '+n)
    (ROOT/'VectorAnchors.inl').write_text('\n'.join(lines)+'\n')
def reloadpose(i,t):
    k,p,r=GRIPS[i];l,q,w=LOADS[i]
    mp,mr,visible=magazine(t)
    a=smooth(.03,.16,t)*(1-smooth(.7,.94,t))
    arc=sin(pi*a)
    if i==1:
        pump=sin(pi*max(0,min(1,(t-.65)*4)))
        p=add(p,(-STROKES[i]*pump,0,0))
    target=add(mp,spin(q,mr))
    wrist=add(mix(p,target,a),(-1.6*arc,-12.8*arc,-5*arc))
    wr=add(mix(r,mr,a),(0,-9*arc,-7*arc))
    return l if a>=.48 else k,wrist,wr
def reloadcheck():
    for i in range(4):
        wrists=[]
        for j in range(101):
            t=j/100
            k,w,wr=reloadpose(i,t)
            p,r=receiver(0,reload=t)
            wrists.append(add(p,spin(w,r)))
            if .16<=t<=.7:
                mp,mr,_=magazine(t)
                assert math.dist(w,add(mp,spin(LOADS[i][1],mr)))<.001
                assert math.dist(wr,mr)<.001
        assert min(v[0] for v in wrists)>20 and math.dist(wrists[0],wrists[-1])<.001
        print(RIGS[i],'minimum reload wrist depth',round(min(v[0] for v in wrists),2))
if __name__=='__main__':
    if '--render' in sys.argv:review()
    audit()
    reloadcheck()
    if '--export-anchors' in sys.argv:table()

