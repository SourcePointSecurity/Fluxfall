"""Portable triangle budget, target visibility and projected LOD checks."""
import os,sys
os.environ['OPENBLAS_NUM_THREADS']='1'
sys.dont_write_bytecode=True
from SlipstreamPose import *
from collections import Counter
from functools import lru_cache
import numpy as np
from PIL import Image
@lru_cache(None)
def load(name):
    q=np.loadtxt(OUT/(name+'.tri'))
    assert q.shape[1]==12 and np.isfinite(q).all()
    p=q[:,3:].reshape(-1,3,3)[:,[0,2,1],:]
    r,g,b=q[:,:3].T
    glow=((r>225)&(g<65))|((b>220)&(g>180)&(r<140))
    return p,glow,len(set(map(tuple,q[:,:3])))
def assemble(t,n,f):
    sections=0;parts=[];eyes=[];signals=0
    for k,(p,(a,b,c),scale,power) in enumerate(poses()[t,n,f]):
        v,lit,sec=load(asset(t,n,mapping[k]))
        sections+=sec
        def basis(u):return rot(rot(rot(u,0,-radians(c)),1,-radians(a)),2,radians(b))
        parts.append((v*scale)@np.array([basis(u) for u in (X,Y,Z)])+p)
        eyes.append(lit if k==(4 if n else 5) else np.zeros_like(lit))
        signals+=sum(eyes[-1])
    assert signals>0 and sections<=[48,17,11][n]
    return np.concatenate(parts),np.concatenate(eyes),sections
def visible(mesh,eyes,yaw,pitch):
    a,p=map(radians,(yaw,pitch))
    camera=(cos(a)*cos(p),sin(a)*cos(p),sin(p))
    h=unit(cross(camera,Z));up=cross(h,camera)
    # Project thirty-two evenly distributed barycentric witnesses per eye.
    # Every witness must be nearer than the opaque geometry on that ray.
    pts=(mesh@np.array([h,up,camera]).T)
    A,B,C=pts.transpose(1,0,2);d1=B-A;d2=C-A
    nx=np.cross(d1,d2)[:,2]
    front=nx>1e-6
    # h = camera x Z. h x up = -camera, so visible faces have negative nx.
    front=nx<-1e-6
    good=front&eyes
    if not np.any(good):return 0
    area=0.
    targets=pts[good]
    lo,hi=np.min(targets,axis=(0,1)),np.max(targets,axis=(0,1))
    blockers=front&~eyes&(pts[:,:,2].max(1)>lo[2])
    for j in (0,1):
        blockers&=(pts[:,:,j].max(1)>lo[j])&(pts[:,:,j].min(1)<hi[j])
    for U,V in [(1/3,1/3),(.21,.21),(.58,.21),(.21,.58)]:
        probe=A[good]+d1[good]*U+d2[good]*V
        dx,dy,dz=(probe[:,None,:]-A[blockers][None,:,:]).transpose(2,0,1)
        x,y,z=d1[blockers].T;r,s,t=d2[blockers].T
        u=(dx*s-dy*r)/nx[blockers];v=(dy*x-dx*y)/nx[blockers]
        blocked=((u>=0)&(v>=0)&(u+v<=1)&(z*u+t*v>dz+.001)).any(1)
        area+=-nx[good][~blocked].sum()/8
    return area
def run():
    values=[];maxcost=np.zeros((3,2),int)
    for t in NAMES:
        dims=[]
        for n in (0,1,2):
            lit=[];height=[]
            for f in (1,17,55,104,111,124,132):
                v,e,s=assemble(t,n,f)
                assert len(v)<=(7500,2200,850)[n]
                for yaw,pitch in [(0,-9),(23,-15),(-23,-15),(0,12)]:
                    area=visible(v,e,yaw,pitch)
                    lit.append(area)
                    if area<5:print('Occluded',t,n,f,yaw,pitch,round(area,2))
                height.append(np.ptp(v[:,:,2]))
            maxcost[n]=np.maximum(maxcost[n],[len(v),s])
            values+=lit
            print(NAMES[t],n,len(v),s,'visible cm2',round(min(lit),2),'height cm',round(min(height)),round(max(height)))
            dims.append(np.mean(height))
        assert max(dims)/min(dims)<1.25,(t,dims)
    print('Visibility samples',len(values),'worst area',min(values))
    print('Mix independent upper bounds for 4/7/7 (triangles, sections)',np.array([4,7,7])@maxcost)
    assert min(values)>=5
if __name__=='__main__':run()
