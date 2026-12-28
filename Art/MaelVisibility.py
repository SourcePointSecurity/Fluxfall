"""Projected active slot test using actor-local BVH geometry for each clip pose."""
from pathlib import Path
import sys,bpy
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from MaelPose import *
from mathutils.bvhtree import BVHTree
from mathutils import Vector
def run(i):
    ids=((21,27,1),(12,18,24))[i]
    count=0
    minima=[(1000,0,0,0)]*3
    blocked=[]
    for f in (1,25,47,61,74,80,83,85,89,123,139,149,155,159,172,202,207,213,221,226,235):
        geo=list(posed(i,f))
        v=np.concatenate([q for _,_,q in geo]).reshape((-1,3))
        bvh=BVHTree.FromPolygons(v.tolist(),[(j,j+1,j+2)for j in range(0,len(v),3)],all_triangles=True)
        signal=[]
        for k,colors0,pts in geo:
            signal.extend([k if a==255 and b==53 else -1 for a,b,c in colors0])
        for n,k in enumerate(ids):
            p,r,s=frames()[i,f][k]
            axis=matrix(r,s)
            offset=(15 if n<2 else 21)if i==0 else 22
            center=Vector(p)+Vector(axis[0])*offset
            y,z=Vector(axis[1]),Vector(axis[2])
            samples=[center+y*u+z*w for u in range(-12,13,3)for w in range(-12,13,3)if u*u+w*w<=144]
            for d in (550,975,1960,3220):
                for yaw in (-27,-15,0,15,27):
                    a=radians(yaw)
                    eye=Vector((d*cos(a),d*sin(a),166))/scales[i]
                    score=0
                    for pt in samples:
                        q,_,j,_=bvh.ray_cast(eye,(pt-eye).normalized())
                        if j is not None and signal[j]==k:score+=1
                    count+=1
                    minima[n]=min(minima[n],(score,f,d,yaw))
                    if score<3:blocked.append((n,f,d,yaw))
    print(i,'views',count,'lowest scores & frames',minima,'low visibility',len(blocked),blocked[:8])
    return len(blocked)
if __name__=='__main__':
    bad=sum(run(i)for i in (0,1))
    if '--strict'in sys.argv:assert not bad

