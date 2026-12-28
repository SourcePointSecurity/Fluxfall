
"""Surface contact and visibility tests on the local articulated meshes."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from BeaconPose import *
from mathutils import Vector,Euler,Matrix
from mathutils.bvhtree import BVHTree
from collections import Counter
from functools import lru_cache
@lru_cache(None)
def geometry(n):
    v=[];poly=[];ids=[]
    for label,m,vs,fs in models['beacon_'+n]:
        base=len(v);v.extend(Vector(x)for x in vs)
        for f in fs:
            for k in range(1,len(f)-1):
                ids.append((label,m))
                poly.append(tuple(a+base for a in (f[0],f[k],f[k+1])))
    return v,poly,ids
def tree(n,pos,r):
    v,f,t=geometry(n)
    a=Euler(tuple(radians(k)for k in (-r[2],-r[0],r[1]))).to_matrix().to_4x4()
    a.translation=Vector(pos)
    return BVHTree.FromPolygons([a@u for u in v],f,all_triangles=True),t
def detect():
    errors=Counter()
    def test(a,b,left,right,required=False):
        hits=a[0].overlap(b[0])
        if required:
            if not hits:errors['gap',left,right]+=1
            return
        for k,j in hits:errors[left,a[1][k],right,b[1][j]]+=1
    body=tree('hull',P['hull'],O)
    for s in sides:
        lamps=[]
        for y in (-26,-20,0,20,26):
            for p in (-9,0,9):
                org=(5,68*s,183);r=(p,y,0)
                shell=tree('lamp',org,r)
                test(shell,body,'lamp','hull',True)
                lamps.append(shell)
                for a in (0,45,90):
                    glass=tree('lens',transformed(P['lens'],org,r),(p,y,a))
                    test(glass,shell,'lens','lamp',True)
                    test(glass,body,'lens','hull')
                    lamps.append(glass)
        for k,yaw in ((k,yaw)for k in range(-20,50)for yaw in (-4,0,4)):
            a=(k,yaw,0);q=(0,69*s,129)
            arm=tree('arm',q,a)
            test(arm,body,'arm','hull',True)
            for j,obj in enumerate(lamps):
                test(arm,obj,'arm','lamp'if j%4==0 else 'lens')
            for d in ((0,8,16)if -10<=k<=10 else (0,)):
                fid=transformed((36,0,-47-d),q,a)
                fist=tree('fist',fid,a)
                test(fist,arm,'fist','arm',True)
                for j,obj in enumerate(lamps):
                    test(fist,obj,'fist','lamp' if j%4==0 else 'lens')
                test(fist,body,'fist','hull')
                assert min(transformed(v,fid,a)[2]for v in geometry('fist')[0])>3
        for p in range(-17,18):
            for y in (-4,0,4):
                leg=tree('leg',(0,s*22,foot(p,y)),(p,y,0))
                test(leg,body,'leg','hull',True)
                other=tree('leg',(0,-s*22,foot(-p,-y)),(-p,-y,0))
                test(leg,other,'leg','leg')
    print('Sweep',errors.most_common(10))
    return not errors
def visibility():
    stats={}
    for t in (.0,.23,.445,.515,.605,.675,.88):
        parts=list(pose(t))
        allparts=[tree(n,p,r)for n,s,p,r in parts]
        for angle in (-35,-15,0,15,35):
            for distance in (220,400,850):
                cam=Vector(polar(distance,radians(angle),83))
                for j,(n,s,p,r)in enumerate(parts):
                    if n not in ('hull','lens'):continue
                    radius=12 if n=='hull'else 18
                    origin=Vector(add(p,(31,0,83)))if n=='hull'else Vector(transformed((11,0,0),p,r))
                    samples=0;hits=0
                    for y in range(-4,5):
                        for z in range(-4,5):
                            if y*y+z*z>16:continue
                            goal=origin+Vector(spinpoint((0,radius*y*.25,radius*z*.25),r))
                            ray=(goal-cam).normalized()
                            md=1e7;x=-1;mat=None
                            for idx,(bvh,tags) in enumerate(allparts):
                                _,_,k,d=bvh.ray_cast(cam,ray,md)
                                if k is not None:md=d;x=idx;mat=tags[k][1]
                            samples+=1;hits+=int(x==j and mat=='pulse')
                    key=(n,distance)
                    stats[key]=min((hits/samples,t,angle,s),stats.get(key,(100,)))
    print('Visible signal fractions',stats)
    return min(v[0]for v in stats.values())>.18
if __name__=='__main__':
    build();ok=detect();assert visibility() and ok

