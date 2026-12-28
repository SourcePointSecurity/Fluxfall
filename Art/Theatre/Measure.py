"""Mesh budgets, collision and lamp masks, readable machine clearances."""
from AssetQA import *
import re
root=path.parents[1]
works=(root/'Source/Flux/TheatreWorks.h').read_text()
names=re.findall('[A-Za-z]+',works.split('enum EKit')[1].split('DecorCount')[0])
keys=[k.lower() for k in names]
dynamic="banner drum door lock badge irispoint mandala crown clapper basket drawer lid surf echo goblet lunette vellum".split()
assert len(keys)==72 and len(dynamic)==17
members={k:Read(path/f'opera_{k}.tri') for k in keys+dynamic}
assert len(list(path.glob('opera_*.tri')))==len(members)
for k,(col,tr,v,solid) in members.items():
    print(k,col,tr,solid)
    if k in ('entrance','marquee','portal'):
        half={'entrance':394,'marquee':514,'portal':412}[k]
        height={'entrance':303,'marquee':332,'portal':380}[k]
        assert not any(abs(y)<half and z<height for x,y,z in v)
    if k=='door':
        assert min(z for x,y,z in v)>=0 and max(z for x,y,z in v)<680
    if k=='basket':
        assert min(z for x,y,z in v)>-203
    if k=='mandala':
        assert min(z for x,y,z in v)>-550 and max(math.hypot(x,y)for x,y,z in v)<744
    if k=='banner':
        for i in range(151):
            a=math.radians(i/10-7.5)
            assert max(abs(x*math.cos(a)+z*math.sin(a)) for x,y,z in v)<150
print('PASS',len(members),'meshes',sum(r[3] for r in members.values()),'closed solids',sum(r[1]for r in members.values()),'triangles')

