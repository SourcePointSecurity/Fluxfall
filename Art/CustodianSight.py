"""Blender CPU BVH. Check sight lines against the actual emitted game triangles."""
from pathlib import Path
import sys,bpy
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CustodianPose import *
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from collections import Counter

def run(i):
    tests=0
    minima=[(1000,0,0,0,0)]*3
    hidden=[];sealed=[];touched=Counter()
    for f in (0,19,21,35,51,69,72,74,84,94,112,120,152,188,194,224,244,273,291,297,311,312,313,318,329,341,357,359):
        geo=list(posed(i,f))
        pts=np.concatenate([q for _,_,q in geo]).reshape((-1,3))
        bvh=BVHTree.FromPolygons(pts.tolist(),[(j,j+1,j+2)for j in range(0,len(pts),3)],all_triangles=True)
        signal=np.concatenate([np.where((c[:,0]==255)&(c[:,1]==53),k,-1)for k,c,_ in geo])
        ids=np.concatenate([np.full(len(c),k)for k,c,_ in geo])
        data,rig=samples()[i,f]
        for slot in range(3):
            k=slot+1
            p,r,s,_=rig[k]
            m=matrix(r,s)
            origin=Vector(p)
            center=origin+Vector(m[0])*(26 if not slot else 24)
            y,z=Vector(m[1]),Vector(m[2])
            taps=[center+y*u+z*v for u in range(-15,16,3) for v in range(-15,16,3) if u*u+v*v<=15**2]
            closed= slot==0 and data[7]<=0
            for scale in (1,):
                for d in (485,640,1300,3000,4200,6499):
                    for yaw in (-27,-12,0,12,27):
                        a=radians(yaw)
                        eye=Vector((d*cos(a),d*sin(a),166))/scale
                        def ray(q):return bvh.ray_cast(eye,(q-eye).normalized())[2]
                        centerhit=ray(origin)
                        if closed:
                            if abs(yaw)<=12 and (centerhit is None or ids[centerhit] not in (4,5)):
                                sealed.append((f,d,yaw,scale,ids[centerhit] if centerhit is not None else -1))
                            continue
                        score=0
                        for tap in taps:
                            j=ray(tap)
                            score+=int(j is not None and signal[j]==k)
                        tests+=1
                        if not slot or (int(data[4])&slot):minima[slot]=min(minima[slot],(score,f,d,yaw,scale))
                        if score<16 and (not slot or (int(data[4])&slot)):
                            hidden.append((slot,score,f,d,yaw,scale))
                            touched[int(ids[centerhit]) if centerhit is not None else -1]+=1
    print(CAST[i],tests,'views. Signal hits / 81, minimum (core,left,right)',minima,
        'unreadable',len(hidden),hidden[:2],touched,'centre visible when dim',len(sealed),sealed[:2])
    return len(hidden)+len(sealed)
if __name__=='__main__':
    bad=sum(run(i)for i in range(3))
    if '--strict'in sys.argv:assert not bad
