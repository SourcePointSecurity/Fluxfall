"""Replay every traced 21cm stride from FFluxNav against actual worldspace art.
Find authored corners that touch a moving conservative radial body sample.
Ground decal/plant tips below 46 cm are intentionally excluded.
"""
from MeasureSite import *
from collections import Counter
trace=np.loadtxt(root/'Art/Theatre/Samples'/("Feet"+os.getenv("CUT","0")+".csv"),delimiter=',')
# Include the actual controller course plus a lateral allowance.
trial=[]
prev=sites['cp'][0]
for i,t in enumerate(sites['course']):
    n=int(np.linalg.norm(t-prev)/21)+1
    direction=(t-prev)/n
    for s in range(n):
        pos=prev+direction*s
        if i==1:pos[2]=np.clip(.25*(pos[0]+2048.),0,512)
        if i==7:pos[2]=512.+np.clip(.25*(pos[1]+2048.),0,512)
        d=np.array([-direction[1],direction[0],0.]);d/=np.linalg.norm(d)
        for off in [-88.,0.,88.]:trial.append([-1.,*(pos+d*off)])
    prev=t
trace=np.vstack((trace,trial))
grid={}
seen=set()
for path,x,y,z in trace:
    key=int(x/13),int(y/13),int(z/13)
    if key in seen:continue
    seen.add(key)
    grid.setdefault((int(x//384),int(y//384)),[]).append((x,y,z))
grid={k:np.array(v) for k,v in grid.items()}
clashes=Counter()
pieces=Counter()
checked=0
for k,points in zip(groups,verts):
    triangles=points
    q=points.reshape(-1,3);lo=q.min(0);hi=q.max(0)
    if hi[2]<48 or lo[2]>1218 or min(hi[0],hi[1])<-10800 or max(lo[0],lo[1])>10800:continue
    low,high=(lo-[42,42,184])//384,(hi+[42,42,-48])//384
    choices=[grid[(x,y)] for x in range(int(low[0]),int(high[0]+1)) for y in range(int(low[1]),int(high[1]+1)) if (x,y) in grid]
    if not choices:continue
    choices=np.vstack(choices)
    choices=choices[((choices>=lo-[42,42,184])&(choices<=hi+[42,42,-48])).all(1)]
    if not len(choices):continue
    # Include all vertices, edge midpoints and centroids; placement and
    # triangle count are independent of actor gameplay collision.
    t=np.unique(np.vstack([q,(q+np.roll(triangles,1,axis=1).reshape(-1,3))*.5,triangles.mean(1)]),axis=0)
    checked+=len(choices)
    for start in range(0,len(choices),32):
        where=choices[start:start+32]
        dif=t[:,None,:]-where[None,:,:]
        hit=(dif[...,0]**2+dif[...,1]**2<42.**2)&(dif[...,2]>48)&(dif[...,2]<186.)
        if hit.any():
            clashes[k]+=int(hit.any(0).sum())
            pieces[k,tuple(np.around((lo+hi)*.5,1))]+=int(hit.any(0).sum())
print(len(trace),'recorded samples,',len(seen),'distinct 13 cm bins,',checked,'narrow pairs.')
print('Contact counts',clashes)
for (k,pos),count in pieces.most_common(18):print(k,list(map(float,pos)),count)
if clashes:raise SystemExit(1)
