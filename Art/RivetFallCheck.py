"""Check unmodified exported razor parts against the game fall solver."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
from PursuitPose import *
records=HERE.parent/'Saved'/'Release13'/'RivetFall.csv'
by=defaultdict(list)
for row in records.read_text().splitlines():
    i=row.split()
    n,c,s,f,k=map(int,i[:5]);p,r=matrix(tuple(map(float,i[5:])))
    v=load(1,n,PART[k],False)[1].reshape((-1,3))
    by[n,c,s,f].append((v@r[:,2]).min()+p[2]+85)
assert len(by)==492
for n in range(3):
    for c in (0,1):
        for s in (-1,1):
            d=by[n,c,s,40]
            keys=[by[n,c,s,j]for j in range(41)]
            assert -.05<np.min(keys) and min(d)<.05, (n,c,s,d)
            if not n:assert .05<min(d[-2:])<.5 and max(d[-2:])<.55,(n,c,s,d)
            if not c:assert 0<d[4]<.74, (n,c,s,d)
print(f'Razor falls passed on {len(by)} captured poses across three tiers, both falls and either lead arm.')
