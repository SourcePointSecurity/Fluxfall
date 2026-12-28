"""Closed islands, dynamic lamp masks, rotor and deployment budgets."""
from AssetQA import *
from math import cos,sin,pi
WA=[]
values={}
for p in sorted(path.glob('estuary_*.tri')):
    colors,faces,pts,pieces=Read(p)
    values[p.stem[8:]]=(pts,faces)
    print(f'{p.stem:24s} {colors} swatches, {faces} faces, {pieces} shells')
    WA.append(pieces)
assert len(values)==68
for b,r in [('weir','ladle'),('hive','reel'),('turbine','vane')]:
    assert max(x[2] for x in values[b][0])<=468.1
    lo=min(x[2]+470 for x in values[r][0])
    assert lo>469,(r,lo)
    assert max(math.hypot(*p[:2]) for p in values[r][0])<451
p=values['packet'][0]
q=values['sail'][0]
assert max(v[2] for v in p)<min(251+v[2] for v in q)
for j in range(721):
    t=2*pi*j/720
    a=.086*sin(t*3);b=.057*sin(t*2)
    for i in values['grove'][0]:
        z=413+sin(b)*i[0]-sin(a)*cos(b)*i[1]+cos(a)*cos(b)*i[2]
        assert z>219.
    a=1.45*j/720
    for x,y,z in values['lid'][0]:
        Z=61+x*sin(a)+z*cos(a)
        assert Z>=53
assert max(math.hypot(*q) for q in values['armature'][0])<65.
for i in range(241):
    a=math.radians(-9.-i/240*32.)
    closest=min(math.hypot(x*math.cos(a)-z*math.sin(a)+57,y,z*math.cos(a)+x*math.sin(a)-31) for x,y,z in values['finlet'][0])
    assert closest>56.,closest
print('PASS', len(values),'meshes,',sum(WA),'closed solids,',sum(v[1] for v in values.values()),'triangles; sampled 721 sway and opening poses')

