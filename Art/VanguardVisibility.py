"""Check unobstructed interrupt face from multiple combat cameras with Blender's CPU BVH."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent));sys.dont_write_bytecode=True
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from VanguardStudy import *
N=0
for i in range(1,5):
    for l in (False,True):
        minhead=1.;minface=1.;minlight=1.;minmid=1.;at=()
        for f in (1,17,31,53,74,91,106,111,113,119,128,136,168,175,188):
            tris0=[];parts=[];marks=[]
            for k,c,v in pose(i,f,l):
                tris0.append(v)
                parts.extend([k]*len(c))
                marks.extend((c==[255,53,92]).all(axis=1))
            verts=np.concatenate(tris0,axis=0).reshape((-1,3)).tolist()
            bvh=BVHTree.FromPolygons(verts,list(zip(*[iter(range(len(verts)))]*3)),all_triangles=True)
            lift=samples()[i,f][0][-1][0]
            for dist in ((1700,2050,3000) if l else (330,800,1900)):
                for yaw in (-32,-16,0,16,32):
                    a=radians(yaw)
                    origin=Vector((dist*cos(a),dist*sin(a),166-lift))
                    head=hits=total=lit=0
                    for y in range(-12,13,3):
                        for z in range(-12,13,3):
                            if y*y+z*z>144:continue
                            d=Vector((20,y,164+z))-origin
                            p,n,k,depth=bvh.ray_cast(origin,d.normalized(),d.length+12)
                            ok=k is not None and parts[k]==(2 if l else 3)
                            head+=int(k is not None and parts[k] in (2,3));hits+=ok;lit+=int(ok and marks[k]);total+=1;N+=1
                            if y==z==0:minmid=min(minmid,int(ok))
                    if lit/total<minlight:at=(f,dist,yaw)
                    minhead=min(minhead,head/total);minface=min(minface,hits/total);minlight=min(minlight,lit/total)
        print(names[i-1],l,'axis',minmid,'head',minhead,'worst face',round(minface,3),'dynamic',round(minlight,3),'at',at)
        assert minhead>.95 and minface>.64 and minlight>.24 and minmid
print('PASS',N,'aperture rays')
