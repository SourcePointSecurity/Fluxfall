"""Background Blender check. Identify component gaps and clipped arm bores."""
from pathlib import Path
import sys
from mathutils import Vector
from mathutils.bvhtree import BVHTree
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Finery import model, trianglearea2
def check(i):
    m=model(i)
    trees=[];box=[];sets=[]
    invalid=[]
    for j,(group,ink,v,f) in enumerate(m.order):
        assert min(trianglearea2(v[u],v[w],v[z])for u,w,z in f)>1.e-8
        for p in v:
            x,y,z=(k+t for k,t in zip(p,m.origin))
            if m.piece and x*x+y*y< [0.,3.08,7.58,3.56][m.piece]**2:
                invalid.append((j,group,ink,round((x*x+y*y)**.5,2)))
        trees.append(BVHTree.FromPolygons(v,f,all_triangles=True,epsilon=.006))
        box.append([min(a) for a in zip(*v)]+[max(a) for a in zip(*v)])
        sets.append(j)
    def find(k):
        while sets[k]!=k:k=sets[k]
        return k
    for j,T in enumerate(trees):
        a=box[j]
        for k in range(j):
            b=box[k]
            if find(j)==find(k) or any(b[u+3]+.014<a[u] or a[u+3]+.014<b[u]for u in range(3)):continue
            if T.overlap(trees[k]):sets[find(k)]=find(j)
    groups={}
    for j in range(len(sets)):groups.setdefault(find(j),[]).append(j)
    comps=sorted(groups.values(),key=len,reverse=True)
    print(i,'islands',len(groups),'bore',len(invalid))
    if invalid:print('   inside',sorted(set(invalid),key=lambda s:s[-1])[:4])
    for c in comps[1:]:
        g,ink,v,f=m.order[c[0]]
        print('  ',len(c),c[:3],g,ink,tuple(round(z,2)for z in v[0]))
    return len(groups)-1+len(invalid)
errors=sum(check(i)for i in range(24))
print('Items pending',errors)
if '--strict'in sys.argv:assert errors==0
