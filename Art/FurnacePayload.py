"""Hardware only. Test the exact positions, joint travel and MID channel
from the four supplied files. Run in the Blender 5.3 Python interpreter.
"""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from FurnaceRig import *
from math import hypot
names=['furnace_'+p for p in ('disc','cart','turret','barrel')]
meshes={}
for name in names:
    file=OUT/(name+'.tri')
    assert file.stat().st_size<=1048576
    faces=[]
    signal=0
    for line in file.read_text('ascii').splitlines():
        fields=line.split()
        assert len(fields)==12 and all(len(k.partition('.')[2])<=3 for k in fields)
        values=list(map(float,fields));pixel=values[:3]
        assert all(-1024<=x<=1024 for x in values)
        assert all(0<=x<=255 and int(x)==x for x in pixel)
        if pixel[0]==255:
            assert pixel==[255,53,92];signal+=1
        a,b,c=tuple(Vector(values[j:j+3])for j in (3,9,6))
        assert ((b-a).cross(c-a)).length_squared>=1.e-9
        faces.append((a,b,c))
    assert signal>0 and 0<len(faces)<=9300
    meshes[name]=faces
    print(name,len(faces),'triangles',signal,'lamp faces')
def points(name):
    return [p for f in meshes[name]for p in f]
def place(name,t):
    p,q=t
    rot=Quaternion((q[3],*q[:3]))
    return [[Vector(p)+rot@v for v in face]for face in meshes[name]]
disc,cart,turret,tube=names
assert max(hypot(p.x,p.y)for p in points(disc))<=35 and max(abs(p.z)for p in points(disc))<=7
assert all(abs(p.x)<=59 and abs(p.y)<=45 and 0<=p.z<=54 for p in points(cart))
assert all(-48<=p.x<=31 and abs(p.y)<=37 and -3<=p.z<=44 for p in points(turret))
assert all(-10<=p.x<=71 and hypot(p.y,p.z)<=13.01 for p in points(tube))
assert max(p.x for p in points(tube))==71
# Bore envelope must remain above the track bed. Only overlaps with rotating
# axle hardware and the vertical center bearing are intended.
deck=bvh(meshes[cart])
case=bvh(meshes[turret])
flags=Counter()
for ph,kick in ((ph,kick) for ph in range(69) for kick in (0.,4.,8.)):
    barrel=place(tube,(sub((2,0,26),spin(quat(ph),(kick,0,0))),quat(ph)))
    minimum=min(p.z for f in barrel for p in f)
    assert minimum>5.91,(ph,minimum,kick)
    for j,k in case.overlap(bvh(barrel)):
        pair=meshes[turret][j]
        y0,y1=min(p.y for p in pair),max(p.y for p in pair)
        x0,x1=min(p.x for p in pair),max(p.x for p in pair)
        if not (x0>=-4.02 and x1<=8.02 and (y0>=9.88 or y1<=-9.88)):
            flags[tuple(round(x,1)for x in (x0,x1,y0,y1))]+=1
for yaw in range(0,360,10):
    actual=place(turret,((0,0,52),quat(0,yaw)))
    for j,k in deck.overlap(bvh(actual)):
        if max(hypot(p.x,p.y)for p in actual[k])>26.2:flags['turret-foot']+=1
print('Unexpected contacts',flags)
assert not flags
print('PASS 69 bore elevations, three recoil states and 36 turret orientations')

