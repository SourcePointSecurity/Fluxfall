"""Connected seam analysis for assembly review. Report even small intentional relief gaps."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from MachinedQA import *
def floating(i,key,array,reference):
    tags=island(array,key)
    obstacles=c.bvh(reference)
    bounds=np.array([[points.reshape(-1,3).min(axis=0),points.reshape(-1,3).max(axis=0)]for _,points in tags])
    mesh=[c.bvh(q)for _,q in tags]
    size=len(mesh)
    group=[j for j,m in enumerate(mesh)if m.overlap(obstacles)]
    visited=set(group)
    def walk(queue):
        for idx in queue:
            lo,hi=bounds[idx]
            idxs=np.nonzero(((bounds[:,0]<=hi+.01)&(bounds[:,1]>=lo-.01)).all(axis=-1))[0]
            for j in idxs:
                if j in visited:continue
                if mesh[idx].overlap(mesh[j]):queue.append(j);visited.add(j)
    walk(group)
    for j in range(size):
        if j in visited:continue
        visited.add(j);q=[j];walk(q)
        print(i,key.split('_')[-1],tags[j][0],len(q),np.round(bounds[j].mean(axis=0),1).tolist())
if __name__=='__main__':
    m.build()
    for i,j,p,r in trace():
        if j:continue
        n=fit.NAMES[i]
        a=n+'_machined_jacket';b=n+'_machined_dial'
        body=fit.geom(n+'_frame')
        plate=triangles(a)
        rotor=world(triangles(b),p,r)
        floating(i,a,plate,np.concatenate([body,rotor]))
        floating(i,b,rotor,np.concatenate([body,plate]))
