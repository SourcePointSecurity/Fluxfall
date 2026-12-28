"""Shooting lane sweep over 756 independent samples at 3 target stations."""
import MeasureSite as m
from MeasureSite import *
goals=[v for k,v in marks if k=='goal'][6:]
samples=np.loadtxt(root/'Art/Estuary/Route'/'Aim.csv',delimiter=',')
counts=[]
def sight(l,r):
    aft=m.issues
    check(l,r,0.,0.,label="lane")
    blocked=m.issues>aft
    m.issues=aft
    if blocked:return False
    return not hit(l,r)
m.issues=20
for i,goal in enumerate(goals):
    print('coil',i,goal)
    ctr=goal+[0,0,170]
    m.selection=((maxs>=ctr-[2480,2480,90])&(mins<=ctr+[2480,2480,90])).all(1)
    stats={}
    for n,r,j,x,y,ok in samples[samples[:,0]==i]:
        seen=stats.setdefault(int(r),[0,0])
        if not ok:continue
        seen[0]+=1
        if sight(np.array([x,y,1184]),ctr):seen[1]+=1
    print('radius cm, clear / legal:',', '.join(f'{d} {t[1]}/{t[0]}' for d,t in stats.items()))
    assert stats[240][1]>=20 and stats[800][1]>=6 and stats[1200][1]>=3
    counts.append([sum(c[i] for c in stats.values()) for i in range(2)])
print('Legal origins, lines without solid or authored triangles',np.sum(counts,axis=0))

