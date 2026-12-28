"""Find orphaned embossed pieces. Run in Blender with --strict for failures."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from MoonsailContact import *
def report(n):
    group=models[n]
    def geometry(g):
        return np.array([(a,b,c) for m,a,b,c in tris([g])])
    q=[geometry(g)for g in group]
    boxes=np.array([(v.min(axis=(0,1)),v.max(axis=(0,1))) for v in q])
    largest=np.argmax(np.prod(boxes[:,1]-boxes[:,0],axis=-1))
    bvhs=[tree(x) for x in q]
    links={j:set()for j in range(len(group))}
    for j,v in enumerate(boxes):
        mask=np.all((v[0]-boxes[:,1]<=.081)&(boxes[:,0]-v[1]<=.081),axis=1)
        for b in np.nonzero(mask[:j])[0]:
            if bvhs[j].overlap(bvhs[b]):
                links[j].add(b);links[b].add(j)
    clusters=[]
    remaining=set(links)
    while remaining:
        group0=set()
        stack=[largest if largest in remaining else next(iter(remaining))]
        while stack:
            k=stack.pop()
            if k not in group0:
                group0.add(k);remaining.remove(k)
                stack.extend(links[k]-group0)
        clusters.append(group0)
    if len(clusters)==1:return []
    full=tree(np.concatenate([q[j]for j in clusters[0]]))
    detached=[]
    for cl in clusters[1:]:
        dist=1e6
        for j in cl:
            pts=np.array(group[j][2])
            for p in pts:
                pt,no,idx,d=full.find_nearest(p)
                if np.dot(p-pt,no)<-.02:dist=0;break # likely enclosed
                dist=min(dist,d)
            if not dist:break
        if dist>.24:
            k0=min(cl)
            detached.append((group[k0][0],k0,len(cl),np.round(boxes[k0].mean(axis=0),1).tolist(),round(dist,2)))
    return detached
if __name__=='__main__':
    build()
    total=0
    for n in models:
        bad=report(n)
        if bad:
            total+=len(bad)
            print(n,bad)
    print('Review seams',total)
    if '--strict' in sys.argv:assert not total
