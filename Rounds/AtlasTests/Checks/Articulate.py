"""Check contact seats and unexpected crossings throughout the native motion archive."""
from pathlib import Path
import csv,sys
from mathutils import Vector
from mathutils.geometry import intersect_ray_tri
import numpy as np
from mathutils.bvhtree import BVHTree
from mathutils import Matrix
from math import radians
here=Path(__file__).resolve().parent
root=here.parent
models=root/'Runtime/Content/Models'
if '--' in sys.argv:models=Path(sys.argv[sys.argv.index('--')+1])
def load(name):
    return np.loadtxt(models/(name+'.tri'))[:,3:].reshape(-1,3,3)[:,[0,2,1]]*.25
def tree(q):
    return BVHTree.FromPolygons(q.reshape(-1,3).tolist(),np.arange(q.shape[0]*3).reshape(-1,3).tolist(),all_triangles=True,epsilon=.001)
def act(row,q):
    get=lambda k:float(row[k])
    rot=lambda k,axis,sign:Matrix.Rotation(radians(sign*get(k)),3,axis)
    R=np.array(rot('yaw','Z',1)@rot('pitch','Y',-1)@rot('roll','X',-1))
    return q@R.T+np.array([get(k) for k in 'xyz'])
with (here/'Motion.csv').open() as f:poses=list(csv.DictReader(f))
miss={};wrong={};distance={};extremes={}
for c,root,parts in [(2,'frostharp',('west','summit','east','lift')),(3,'rainwright',('left','right'))]:
    main='atlas_'+root
    if not (models/(main+'.tri')).is_file():continue
    body=load(main);outer=tree(body)
    carriage=[load(main+'_'+n) for n in parts]
    count=0
    for row in poses:
        if int(row['c'])!=c:continue
        i=int(row['j'])-1
        if i<0:continue
        f=int(row['frame']);name=parts[i]
        if i==0:frame=[]
        q=act(row,carriage[i]);mesh=tree(q)
        frame.append(mesh)
        for j in range(i):
            if mesh.overlap(frame[j]):wrong.setdefault((name,parts[j]),set()).add(f)
        contact=mesh.overlap(outer)
        if not contact:miss.setdefault(name,set()).add(f)
        # Any contact on the lift has to be at the rolling top bracket.
        # A blade bearing may meet only the spindle centre of its tower.
        if contact:
            pairs=np.asarray(contact)
            home=act(row,np.array([[0.,0.,0.],[1.,0.,0.],[0.,1.,0.],[0.,0.,1.]]))
            shift=home[0];inv=home[1:]-shift
            A=carriage[i][pairs[:,0]]
            B=(body[pairs[:,1]]-shift)@inv.T
            lo=np.maximum(A.min(axis=1),B.min(axis=1))
            hi=np.minimum(A.max(axis=1),B.max(axis=1))
            bounds=np.maximum(np.abs(lo),np.abs(hi))
            if c==2:
                suspect=lo[:,2]<-2.2 if i==3 else np.sum(bounds[:,:2]**2,axis=1)>4.65**2
            else:suspect=bounds[:,1]>2.6
            for ix in np.flatnonzero(suspect):
                for l,r in [(A[ix],B[ix]),(B[ix],A[ix])]:
                    ends=list(map(Vector,l));target=list(map(Vector,r))
                    for j in range(3):
                        span=ends[j-2]-ends[j]
                        hit=intersect_ray_tri(*target,span,ends[j],True)
                        if hit is None or (hit-ends[j]).length>span.length+.001:continue
                        value=(-hit.z if i==3 else hit.xy.length) if c==2 else abs(hit.y)
                        cap=(2.2 if i==3 else 4.65) if c==2 else 2.6
                        if value>extremes.get(name,0.):extremes[name]=value
                        if value>cap:
                            wrong.setdefault((name,'core'),set()).add(f)
                            if name not in distance:distance[name]=(f,pairs[ix].tolist(),np.round(hit,2),np.round(r.mean(0),2))
        count+=1
    print(main,'poses',count,'missed',[(k,len(s)) for k,s in miss.items()],
          'crossings',[(k,len(s)) for k,s in wrong.items()],flush=True)
for k,v in distance.items():print('First',k,v,flush=True)
print('Suspect to actual maxima',extremes)
if wrong or miss:raise ValueError('Check mechanical clearances')
