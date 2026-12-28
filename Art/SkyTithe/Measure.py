from AssetQA import *
import os
for name in ('OMP_NUM_THREADS','OPENBLAS_NUM_THREADS','MKL_NUM_THREADS'):os.environ[name]='1'
import numpy as np
total=0
sets={}
for p in sorted(path.glob('tithe_*.tri')):
    n,m,v,k=Read(p)
    total+=m
    print(p.name,n,'swatches',m,'triangles',k,'closed solids')
    sets[p.stem[6:]]=np.asarray(list(v))
assert len(sets)==9 and total<7600
def R(t,z=False):
    c,s=math.cos(t),math.sin(t)
    if z:return np.array([[c,-s,0],[s,c,0],[0,0,1]])
    return np.array([[1,0,0],[0,c,-s],[0,s,c]])
bounds=np.zeros(3)
radial=0
for i in range(721):
    a=i*math.pi/360
    pts=[sets['body'],sets['tail']@R(math.radians(11)*math.sin(a+.49),True).T+[-72,0,0],sets['vane']@R(a,True).T+[-33,0,32]]
    for j,s in enumerate((1,-1)):
        rot=R(s*math.radians(12)*math.sin(a))
        off=np.array([-7,s*36,0])
        pts.append(sets[('sail_l','sail_r')[j]]@rot.T+off)
        pts.append((sets[('fork','cannon')[j]]+[37,s*69,6])@rot.T+off)
    full=np.vstack(pts)
    radial=max(radial,np.linalg.norm(full[:,:2],axis=1).max())
    v=np.abs(full).max(0)
    bounds=np.maximum(bounds,v)
assert all(bounds<[178,164,57]) and radial<180,(bounds,radial)
print('PASS all yaw radius',radial)
print('PASS 721 pose extrema',bounds,total,'triangles')

