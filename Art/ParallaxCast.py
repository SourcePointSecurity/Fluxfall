"""Validate winding, readback, aperture gaps and moving parts. CPU only."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from ParallaxPose import *
from mathutils.bvhtree import BVHTree
from collections import Counter,defaultdict

def casting():
    for c in range(4):
        for i in range(5):
            q,cols=read(c,i)
            k=0;shapes=[]
            for name,m,v,faces in models[key(c,i)]:
                signed=0;cnt=Counter()
                for f in faces:
                    for j,u in enumerate(f):
                        cnt[(u,f[(j+1)%len(f)])]+=1
                    n=[cross(sub(v[f[j]],v[f[0]]),sub(v[f[j+1]],v[f[0]])) for j in range(1,len(f)-1)]
                    assert min(dot(n[0],a) for a in n)>1.e-7,('Cap',c,i,name,m,f)
                assert all(cnt[b,a]==n==1 for (a,b),n in cnt.items())
                for mat,a,b,d in tris([(name,m,v,faces)]):
                    assert np.max(abs(q[k]-np.array((a,d,b))))<.000501
                    assert np.array_equal(cols[k],list(bytes.fromhex(palette(c)[mat])))
                    signed+=dot(a,cross(d,b))
                    k+=1
                assert signed>0
                shapes.append((name,m,np.array(v),BVHTree.FromPolygons(v,faces)))
            assert k==len(q)
            if '--fit' in sys.argv:
                group=list(range(len(shapes)))
                for j,(a,b,v,g) in enumerate(shapes):
                    for jj,(_,_,_,h)in enumerate(shapes[:j]):
                        if g.overlap(h):
                            m,n=group[j],group[jj]
                            group=[m if id==n else id for id in group]
                assert len(set(group))==(2 if i==4 else 1),(c,i,Counter(group))
                major=Counter(group).most_common()[0][0]
                for g in sorted(set(group)-{major}):
                    subset=[shapes[j]for j,k in enumerate(group)if k==g]
                    q=np.concatenate([s[2]for s in subset])
                    dist=min(h.find_nearest(tuple(v))[3] for j,(_,_,_,h)in enumerate(shapes)if group[j]==major for v in q)
                    assert i==4 and dist>30
def articulated():
    for c in range(4):
        detail=[]
        for i in range(4):
            labels=[(label,m)for label,m,v,faces in models[key(c,i)] for _ in tris([(label,m,v,faces)])]
            p,_=read(c,i)
            detail.append((p,labels))
        counts=Counter()
        for t in range(0,1321,6):
            joints=data()[c,0,0,round(t/12,6)]
            trees=[]
            for i,(p,labels) in enumerate(detail):
                center,r=matrix(joints[i])
                mesh=(p@r+center).reshape((-1,3))
                b=BVHTree.FromPolygons(mesh.tolist(),np.arange(len(mesh)).reshape(-1,3).tolist(),all_triangles=True)
                for j,h in enumerate(trees):
                    for a,d in set((labels[a][0],detail[j][1][d][0])for a,d in b.overlap(h)):
                        counts[i,j,a,d]+=1
                trees.append(b)
        for i,j,name,base in counts:
            assert j==0,(c,i,j)
            if c==0:assert name in ('Foot','Yard','Bearing') and (i==3 or base in ('Deep keel','Gilt gunwale','Clinker','Mast collar'))
            if c==1:assert name in ('Bearing','Torque core','Swivel','Shuttle rail')
            if c==2:assert base in ('Axle','Elevator rail')
            if c==3:assert i==3 and base=='Bearing'
        for i in range(1,4):
            if c==3 and i<3:continue
            assert max(t for (k,_,_,_),t in counts.items() if k==i)==221
        print(CLIMATES[c],'PASS. 221 snapshots, expected mounts only.')

build()
casting()
if '--articulation' in sys.argv:articulated()
print('20 rigid exports matched. Closed surfaces with consistently oriented triangles.')
