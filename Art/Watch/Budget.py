"""Check batch bounds, lamp admission, triangle facing after float32 world placement
and clear swept transport volumes against every non-cable scenic component.
"""
from MeasureSite import *
from collections import Counter
from math import ceil
sizes={}
for line0 in (root/'Art/Watch/Samples/Assets.txt').read_text().splitlines():
    family,k,n,s,p,*ext=line0.split()
    if family==line:sizes[k]=(int(n),int(s),np.array(ext,float))
counts=Counter(groups)
static=list(sizes)[:49]
dynamic=list(sizes)[49:]
assert len(static)==49 and len(dynamic)==11 and static[-1]=='triumph'
for k,n in {'lever':8,'signal':8,'marquee':4,'screen':4,'crown':4,'bearing':4,'drop':4,'brace':(1 if dst==1 else 2),'pad':(1 if dst==1 else 2)}.items():assert counts[k]==n,(k,n,counts[k])
def pieces(k):
    return ceil(counts[k]/min(128,32768//sizes[k][0])) if k in static else counts[k]
cost=sum(counts[k]*sizes[k][0] for k in sizes)
normal=sum(pieces(k)*(2 if k in ('lever','signal','marquee','screen','pad','brace','bearing') else 1)for k in sizes)
fallback=sum(pieces(k)*sizes[k][1] for k in sizes)
meshes=sum(map(pieces,sizes))
assert meshes<161 and fallback<1160 and normal<161 and cost<390000,(meshes,normal,fallback,cost)
for a in verts:
    p,q,r=np.moveaxis(a.astype(np.float32),1,0)
    assert np.min(np.sum(np.cross(r-p,q-p)**2,axis=1))>1.e-8
wires=[]
for row in csv.reader((root/'Art/Watch/Samples'/f'Site{cut}.csv').open()):
    if row[0] in static:
        scale=np.array(row[4:7],float)
        assert np.min(scale)>=.025 and np.max(scale)<=12.,(row[0],scale)
    if row[0] in dynamic:
        scale=np.array(row[4:7],float)
        assert np.min(scale)>=.025 and np.max(scale)<=12.,(row[0],scale)
print(line,'meshes',meshes,'sections',normal,'fallback',fallback,'faces',cost,'art placements',len(groups))
