"""Inspect the actual exported solids and their connectivity across both hinge travel limits."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
from TallyFigures import build,tris,models,paint
from TallyPose import *
from mathutils.bvhtree import BVHTree
from mathutils import Vector
from collections import defaultdict,Counter
def inspect(k,i,state,angle,charge):
    names=[];trees=[];boxes=[];tags=[];points=[]
    for item in ferrules(i,state,k,angle,charge):
        name=item.name[13:]
        raw=project(item)
        at=0
        for j,(label,m,v,f) in enumerate(models[name]):
            n=sum(len(p)-2 for p in f)
            t=raw[at:at+n];at+=n
            pts=t.reshape(-1,3);tags.append(name)
            names.append(name+':'+str(j)+' '+label)
            trees.append(BVHTree.FromPolygons(pts.tolist(),np.arange(len(pts)).reshape(-1,3).tolist(),all_triangles=True))
            boxes.append((pts.min(0),pts.max(0)));points.append(Vector(pts[0]))
        assert at==len(raw)
    links=defaultdict(set)
    lo,hi=map(np.array,zip(*boxes))
    for j,tree in enumerate(trees):
        for h in np.flatnonzero(((lo[:j]<=hi[j])&(hi[:j]>=lo[j])).all(1)):
            if tree.overlap(trees[h]):linked=True
            else:
                linked=False
                for a,b in [(j,h),(h,j)]:
                    v,n,id,d=trees[a].find_nearest(points[b])
                    if v is not None and (points[b]-v).dot(n)>-1.e-5:linked=True
            if linked:
                links[j].add(h);links[h].add(j)
    # This one rotating sleeve surrounds its axle with intentional running
    # clearance. Prove concentricity, axial capture and radial tolerance.
    a=names.index('hinge:2 Shoulder axle')
    b=names.index(('kiln' if k==1 else 'storm')+':0 Axle sleeve')
    parts=list(ferrules(i,state,k,angle,charge))
    bearing=parts[1]
    p=(project(bearing).reshape(-1,3)-bearing.at)@bearing.R.T
    q=(project(parts[2]).reshape(-1,3)-bearing.at)@bearing.R.T
    q=q[:16*8*3]
    bore=np.linalg.norm(q[:,1:],axis=1)
    assert .13<bore.min()<.135 and .263<bore.max()<.265
    assert abs(q[:,0].min()+.151)<.001 and abs(q[:,0].max()-.151)<.001
    assert np.linalg.norm(p[:,1:],axis=1)[np.abs(p[:,0])<.26].max()>.19
    assert np.count_nonzero((np.linalg.norm(p[:,1:],axis=1)<.118)&(np.abs(p[:,0])>.256))>16
    links[a].add(b);links[b].add(a)
    checked=set()
    stray=set()
    for r in range(len(trees)):
        if r in checked:continue
        pending={r};group=set()
        while pending:
            a=pending.pop()
            if a in group:continue
            group.add(a);pending|=links[a]
        if '--debug' in sys.argv:print('group',len(group),names[r])
        checked|=group
        if r: stray.update(names[t] for t in group)
    return stray
def check():
    build()
    for name,parts in models.items():
        arr=read('beacon_tally_'+name)
        assert np.isfinite(arr).all()
        swatches=np.unique(arr[:,:3],axis=0)
        assert len(swatches)<=5
        signal=swatches[swatches[:,0]==255]
        if name=='arm':
            linear=((signal[:,1]/255.+.055)/1.055)**2.4*4
            assert np.digitize(linear,[.25,2]).tolist()==[0,1,2]
        elif name=='hinge':assert not len(signal)
        else:assert signal.tolist()==[[255.,53.,92.]]
        assert len(arr)==sum(1 for _ in tris(parts))
        used=0;minimum=1.e6
        for j,(label,m,v,f)in enumerate(parts):
            n=sum(len(p)-2 for p in f)
            lines=arr[used:used+n];used+=n
            assert (lines[:,:3]==paint(m)).all()
            t=lines[:,3:].reshape(-1,3,3)
            assert np.max(np.abs(t-np.array([p[1:]for p in tris([(label,m,v,f)])])))<.000501
            E=Counter((tuple(x[a]),tuple(x[(a+1)%3]))for x in t for a in range(3))
            assert all(E[(b,a)]==E[(a,b)]==1 for a,b in E)
            norms=np.cross(t[:,2]-t[:,0],t[:,1]-t[:,0])
            minimum=min(minimum,np.linalg.norm(norms,axis=1).min())
            assert minimum>.0001
            assert (norms*t[:,0]).sum()>0
        print(name,len(parts),'closed solids',used,'faces',round(float(minimum),6),'min double area')
    if '--debug'in sys.argv:
        for k in [1,2]:inspect(k,25,0,0,1)
        return
    problems=Counter()
    for k in (1,2):
        for i,s in ((25,0),(3,3)):
            for angle in [-20,-8,0,6,12]:
                for charge in [0,.35,.7,1]:
                    bad=inspect(k,i,s,angle,charge)
                    for item in bad:problems[item]+=1
    print('80 hinge sweeps. Disjoint solids',dict(problems))
    if '--strict'in sys.argv:assert not problems
if __name__=='__main__':check()
