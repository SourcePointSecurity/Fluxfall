"""Post-impact support check. Uses the native code and real exported vertices."""
import sys
sys.dont_write_bytecode=True
from PursuitPose import *
file=HERE.parent/'QA'/'PursuitDown.txt'
by=defaultdict(list)
for ln in file.read_text().splitlines():
    i=ln.split()
    n,c,s,f,k=map(int,i[:5]);p,r=matrix(tuple(map(float,i[5:])))
    v=load(0,n,PART[k],False)[1].reshape((-1,3))
    by[n,c,s,f].append((v@r[:,2]).min()+p[2]+85)
assert len(by)==492
for n in range(3):
    for c in (0,1):
        for s in (-1,1):
            d=by[n,c,s,40]
            keys=[by[n,c,s,j]for j in range(41)]
            assert -0.05<np.min(keys) and max(np.min(i) for i in keys)<.7
            assert min(d[-2:] if not n else d[2:4])<.74
            print(n,c,s,'end',np.round(d,1),'min',round(float(np.min(keys)),2))
