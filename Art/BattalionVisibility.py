"""CPU readback from the 91 game models, per-stance arm sweep and lamp visibility audit."""
import bpy,sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from BattalionPose import *
from mathutils import Vector,Euler,Matrix
from mathutils.bvhtree import BVHTree
@lru_cache(None)
def read(name):
    pts=[];lit=[]
    for i,line in enumerate((OUT/(name+'.tri')).read_text().splitlines()):
        parts=line.split()
        r,g,b=map(int,parts[:3]);glow=(r>225 and g<65)or(b>220 and g>180 and r<140)
        lit.append(glow)
        pts.extend(Vector(tuple(map(float,parts[j:j+3])))for j in (3,9,6))
    return pts,lit
def tree(p):return BVHTree.FromPolygons(p,[(i,i+1,i+2)for i in range(0,len(p),3)],all_triangles=True)
def conj(t,n,f):
    total=[];light=[];hands=[]
    for k,(p,(pitch,yaw,roll),sz,power)in enumerate(poses()[t,n,f]):
        pts,lit=read(asset(t,n,mapping[k]))
        m=Matrix.Translation(p)@Euler((-radians(roll),-radians(pitch),radians(yaw))).to_matrix().to_4x4()@Matrix.Diagonal(Vector((*sz,1)))
        q=[m@v for v in pts]
        if k in ((2,3)if n else (10,11)):hands.append(q)
        total.extend(q);light.extend(lit)
        if k==(4 if n else 5):
            signals=[m@Vector((18+j,i,(79 if n else 12)+l)) for i in range(-10,11,2)for j,l in [(1,-1),(1,1),(1,3)]]
    return tree(total),light,hands,signals
def sample(t,n):
    failures=[];low=1000;views=0;touch=[];gap=999
    for f in (1,23,57,95,106,109,111,115,118,124,133,141):
        mesh,light,hands,targets=conj(t,n,f)
        g=min(q.y for q in hands[1])-max(q.y for q in hands[0]);gap=min(gap,g)
        if g<=0 and tree(hands[0]).overlap(tree(hands[1])):touch.append(f)
        for dist in (320,900,2350):
            for a in (-35,-17,0,17,35):
                eye=Vector((cos(radians(a))*dist/SCALE[t],sin(radians(a))*dist/SCALE[t],166/SCALE[t]-85))
                hits=0;views+=1
                for p in targets:
                    q,normal,j,d=mesh.ray_cast(eye,(p-eye).normalized())
                    if q is not None and light[j] and (q-p).length<8:hits+=1
                low=min(low,hits)
                if hits==0:failures.append((f,dist,a))
    print(t,n,'views',views,'min visible',low,'occluded',len(failures),failures[:2],'gap',round(gap,1),'touch',touch)
    return views,len(failures),len(touch)
result=[sample(t,n)for t in TYPES for n in range(3)]
print('Totals',tuple(map(sum,zip(*result))))
if '--strict' in sys.argv:assert not any(v or h for _,v,h in result)
