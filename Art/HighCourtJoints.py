"""Connectivity audit for ground wires, optics, suspended ornaments and armor.
Run in background Blender. Also usable with live master once opened.
"""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
from HighCourt import *
from mathutils.bvhtree import BVHTree
from mathutils import Vector
def support(groups):
    n=len(groups)
    bvh=[BVHTree.FromPolygons(q[2],q[3],epsilon=.002)for q in groups]
    bounds=[[(min(v),max(v)) for v in zip(*q[2])] for q in groups]
    def meets(j,k):
        if any(a>d+.005 or c>b+.005 for (a,b),(c,d) in zip(bounds[j],bounds[k])):return False
        if bvh[j].overlap(bvh[k]):return True
        for a,b in ((j,k),(k,j)):
            if any(u<x or v>y for (x,y),(u,v) in zip(bounds[a],bounds[b])):continue
            x=Vector(groups[b][2][0])
            v,norm,id,d=bvh[a].find_nearest(x)
            if (x-v).dot(norm)<=.003:return True
        return False
    labels=list(range(n))
    def find(x):
        while labels[x]!=x:
            labels[x]=labels[labels[x]]
            x=labels[x]
        return x
    for j in range(n):
        for k in range(j):
            a=find(j);b=find(k)
            if a!=b and meets(j,k):labels[b]=a
    sets={}
    for j in range(n):sets.setdefault(find(j),[]).append(j)
    def span(q):return sum((v-u)**2 for j in q for u,v in bounds[j])
    def item(q):
        j=max(q,key=lambda j:span([j]))
        center=tuple(round((a+b)/2,1) for a,b in bounds[j])
        return (groups[j][0],groups[j][1],center,len(q),round(span(q)**.5,2))
    return [item(q) for q in sorted(sets.values(),key=span,reverse=True)]
def binding():
    # Mesh to mesh witness test. Check rigid interfaces at taps through a
    # complete deploy, sway, wind, cast and return, independent of the camera.
    from HighCourtPose import frame,sequence
    def mesh(vv,ff):return BVHTree.FromPolygons(vv,ff,epsilon=.002)
    def arrays(key):
        vv=[];ff=[]
        for _,__,v,f in models[key]:
            start=len(vv)
            vv.extend(v);ff.extend(tuple(q+start for q in a) for a in f)
        return vv,ff
    checked=0
    for i in range(3):
        anchor=mesh(*arrays(filename(i,'body')))
        items={p:arrays(filename(i,p))for p in roles}
        for n in (0,13,25,33,42,48,54,57,58,64,73,86,90):
            pose=frame(i,**sequence(n))
            for k,name in enumerate(parts):
                if name=='body':continue
                loc,(pitch,roll),size=pose[k+1]
                vv,ff=items[name]
                tv=[add(loc,rot(rot(mul(q,size),0,-radians(roll)),1,-radians(pitch))) for q in vv]
                current=mesh(tv,ff)
                assert current.overlap(anchor),(i,name,k,n)
                checked+=1
    print('PASS',checked,'articulated sockets have a contact witness on the hull')
def verify():
    build()
    for k,v in models.items():
        report=support(v)
        assert len(report)==1,(k,report[:4])
        print(k,'connected',len(v),'components')
    print('PASS all 15 closed master groups have continuous support')
    binding()
if __name__=='__main__':verify()

