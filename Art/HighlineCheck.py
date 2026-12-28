"""Deployment QA. Analyze closed solids by signed ray intersections, validate source split and motion bounds."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from HighlineReview import *
from collections import defaultdict
class Solid:
    def __init__(self,triangles):
        cache=self.cache=defaultdict(list)
        for _,(x,y,z),(x1,y1,z1),(x2,y2,z2) in triangles:
            u,v=y1-y,z1-z
            m,n=y2-y,z2-z
            den=u*n-v*m
            if abs(den)<1e-8:continue
            fact=(x,y,z,x1-x,x2-x,n/den,-m/den,-v/den,u/den,1 if den>0 else -1)
            for a in range(math.floor(min(y,y1,y2)),math.floor(max(y,y1,y2))+1):
                for b in range(math.floor(min(z,z1,z2)),math.floor(max(z,z1,z2))+1):
                    cache[a,b].append(fact)
    def crossings(self,y,z):
        y+=.00001631;z+=.000020734
        for x,y0,z0,u,v,g,h,j,k,d in self.cache.get((math.floor(y),math.floor(z)),[]):
            t=(y-y0)*g+(z-z0)*h
            if t<0 or t>1:continue
            s=(y-y0)*j+(z-z0)*k
            if s>=0 and s+t<=1:yield x+t*u+s*v,d
    def depth(self,p):
        x,y,z=p
        events=list(self.crossings(y,z))
        if not events:return 999
        inside=sum(d for a,d in events if a>=x)
        return min(abs(x-a) for a,d in events)*(-1 if inside else 1)
    def ratio(self,points):
        d=[self.depth(p) for p in points]
        return round(sum(x<-.1 for x in d)*100/len(d),1),sum(x<.36 for x in d),round(min(d),3)
def vertices(name,p=A,r=A):
    return {v for _,*tri in transform(name,p,r) for v in tri}
def audit():
    rows=[]

    for i,n in enumerate(NAMES):
        right=vertices('hand_right',firing(i))
        rightmesh=Solid(list(transform('hand_right',firing(i))))
        held=Counter(map(key,data(n)))
        frame=Counter(map(key,data(n+'_frame',OUT)))
        assert not frame-held and frame+Counter(map(key,data(n+'_mag')+data(n+'_action')))==Counter(map(key,data(n+'_preview')))
        frame_data=read(n+'_frame')
        gun=Solid(frame_data+read(n+'_mag')+read(n+'_action'))
        g,p,r=GRIPS[i];l,q,v,k=reload_socket(i)
        support=vertices('hand_'+g,p,r)
        loadhand=vertices('hand_'+l,q,v)
        load_data=read(n+'_mag')
        mag=Solid(load_data)
        grip,contacts,deep=gun.ratio(support)
        if i in (1,7):grip,contacts,deep=rightmesh.ratio(support)
        fire_ratio=gun.ratio(right)
        loader=mag.ratio(loadhand)
        emit=Solid(list(transform('hand_'+g,p,r))+list(transform('hand_right',firing(i)))+list(transform('hand_trigger',add(firing(i),TRIGGER))))
        high=18 if i in [5,9,13,20] else 11
        assert all(not list(emit.crossings(y,high+z)) for y,z in [(0,0),(-1,0),(1,0),(0,1),(0,-1)])
        # Track the wrist center in front of the camera through the reload.
        lo=1000;motion=[]
        for j in range(101):
            t=j/100
            wp,wr=receiver(i,reload=t)
            hand,hp,hr=reload_wrist(i,t)
            wrist=add(wp,spin(hp,wr))
            motion.append(wrist)
            lo=min(lo,wrist[0])
            grab=.16<=t<=.7 and i not in [1,2]
            if grab:
                mp,mr,vis=magazine(t)
                assert math.dist(hp,add(mp,spin(q,mr)))<.001
        assert lo>15,(n,lo)
        assert math.dist(motion[0],motion[-1])<.001
        step=max(math.dist(a,b) for a,b in zip(motion,motion[1:]))
        assert grip<10 and fire_ratio[0]<10 and contacts>0,(n,grip,fire_ratio[0],contacts)
        assert not load_data or (loader[1] and loader[0]<5),(n,loader)
        results=[n,grip,contacts,deep,fire_ratio[0],*loader,round(lo,2),round(step,2)]
        rows.append(results)
        print(*results)
    with (HERE/'HighlineAudit.csv').open('w',newline='') as f:
        w=csv.writer(f)
        w.writerow(['model','gripInsidePct','gripNear','gripRayMin','rightInsidePct','magInsidePct','magNear','magRayMin','minWristX','stepCm1pct'])
        w.writerows(rows)
def verify():
    generate()
    for name,parts in library.items():
        rows=read(name)
        assert list(triangles(parts))
        edges=Counter();faces=set();vol=0
        for (rgb,a,b,c),(material,u,v,w) in zip(rows,triangles(parts),strict=True):
            assert rgb==PALETTE[material]
            assert all(math.dist(m,n)<.00089 for m,n in ((a,u),(b,v),(c,w)))
            normal=cross(sub(b,a),sub(c,a))
            assert dot(normal,normal)>1e-12
            vol+=dot(normal,a)
            face=tuple(sorted((a,b,c)))
            assert face not in faces,(name,face)
            faces.add(face)
            edges.update(((a,b),(b,c),(c,a)))
        assert vol>0 and all(n==edges[b,a] for (a,b),n in edges.items())
    for name in library:
        if name.startswith('hand_') and name not in ('hand_right','hand_trigger'):
            assert [v[0] for v in read(name)]==[v[0] for v in read('hand_vertical')]
    for pose in ('cast','point','cup','ready'):
        p,r=cast_wrist(pose)
        pts=vertices('hand_'+pose,p,r)
        print(pose,'nearest camera X',min(x for x,y,z in pts),'screen center Y clearance',-max(y for x,y,z in pts))
        assert max(v[1] for v in pts)<-1
if __name__=='__main__':
    verify()
    audit()


