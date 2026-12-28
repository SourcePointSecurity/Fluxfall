from AssetQA import *
for name in ('OMP_NUM_THREADS','OPENBLAS_NUM_THREADS','MKL_NUM_THREADS'):
    import os
    os.environ[name]='1'
import numpy as np
points={}
total=0;islands=0
for p in sorted(path.glob('beacon_*.tri')):
    colors,tris,v,k=Read(p);total+=tris;islands+=k
    print(p.name,colors,tris,k)
    points[p.stem[7:]]=np.asarray(list(v))
assert len(points)==19 and total<46000
for item,n in [('garden',10),('arch',10),('chime',8),('cutter',10),('isle',9),('stack',9),('basin',8),('tablet',12),('rose',1)]:
    assert sum(1 for _ in (path/('beacon_'+item+'.tri')).open())*n<32768
def radial(name):
    v=points[name];return np.linalg.norm(v[:,:2],axis=1)
def clipped(name,axis,low,high,cut):
    p=path/('beacon_'+name+'.tri')
    # Clip triangles rather than relying on vertex samples near openings.
    def slab(poly,axis,lo,sign):
        out=[]
        for i,a in enumerate(poly):
            b=poly[i-1];da=sign*(a[axis]-lo);db=sign*(b[axis]-lo)
            if db*da<0:out.append(b+(a-b)*(db/(db-da)))
            if da>=0:out.append(a)
        return out
    for row in p.read_text().splitlines():
        f=np.array(row.split()[3:],float).reshape(3,3)
        poly=slab(slab(list(f),axis,low,1),axis,high,-1)
        assert not any(cut(v) for v in poly),(name,poly)
clipped('wreck',0,-228,228,lambda p:p[2]<238)
clipped('arch',1,-350,350,lambda p:p[2]<289)
# The sight barrel rides on the cog. The bottom ring rests on the stationary
# shelf. Cap columns occupy the high-radius zone and must clear the full sweep.
lens=points['fresnel'];rad=radial('fresnel')
cap=points['cap'];cr=radial('cap')
print('Barrel z',lens[:,2].min(),lens[:,2].max(),'radius',rad.max())
assert lens[:,2].max()<226 and lens[:,2].min()>-303 and rad.max()<278
assert cr[(cap[:,2]>-299)&(cap[:,2]<224)].min()>296
assert radial('cog').max()<270
for step in range(721):
    a=math.radians(step*94/720.-47.)
    x=math.cos(a)*lens[:,0]-math.sin(a)*lens[:,1]
    y=math.sin(a)*lens[:,0]+math.cos(a)*lens[:,1]
    assert np.max(np.hypot(x,y))<278
print('PASS 721 poses, 2 clipped corridors, 19 meshes,',total,'triangles,',islands,'closed solids')
