"""Nightglass geometry QA. Uses authored casts, reload and aim planes and shipped triangle coordinates."""
from Regalia import *
import itertools, numpy as np
from collections import Counter,defaultdict
if not (ART/'GlassClearance.py').exists():sys.path.insert(0,str(ART.parents[1]/'Arms'/'Art'))
from GlassClearance import planes
def solidcheck(k):
    data_=list(deserialize(data(k,DEST)))
    assert data_,k
    winding=Counter()
    seen=set()
    vol=0.
    for c,a,b,d in data_:
        p=tuple(sorted((a,b,d)))
        assert p not in seen,(k,p)
        seen.add(p)
        vol+=dot(a,cross(b,d))
        v=cross(sub(b,a),sub(d,a))
        assert dot(v,v)>1e-14,(k,c,a,b,d)
        for i,j in ((a,b),(b,d),(d,a)):
            winding[i,j]+=1
    assert all(winding[j,i]==count for (i,j),count in winding.items())
    assert vol>0
    colors=set(c for c,*_ in data_)
    if k.endswith('_round'):
        assert len(colors)<=5 and len(data_)<=700 and sum(c[0]==255 for c in colors)==1
        a=np.asarray([v for _,*tri in data_ for v in tri])
        if k.startswith('shiver'):
            assert a[:,0].min()==-22. and a[:,0].max()==22. and np.linalg.norm(a[:,1:],axis=1).max()<=7.
        else:
            assert 12<=np.linalg.norm(a,axis=1).max()<=14
    if not k.endswith(('_round','_preview')):
        lamps=[(r,g,b) for r,g,b in colors if (r>225 and g<65) or (r<140 and g>180 and b>220)]
        assert len(lamps)<=1,(k,lamps)
    return len(data_),len(colors)

def parts(n,*args):
    for k,p,r in locations(n,*args):
        for j,(label,m,v,fs) in enumerate(library[k]):
            yield label+'#'+str(j),m,[add(p,spin(x,r)) for x in v],fs
def connectivity(items,show=False):
    bb=np.asarray([[[min(t),max(t)] for t in zip(*v)] for _,_,v,_ in items])
    lo=bb[:,:,0];hi=bb[:,:,1]
    reach=np.all((lo[None,:,:]<=hi[:,None,:]+.01)&(lo[:,None,:]<=hi[None,:,:]+.01),axis=2)
    group={0}
    while True:
        joined=set(np.where(np.any(reach[list(group),:],axis=0))[0].tolist())
        if joined==group:break
        group=joined
    loose=[(a,b,tuple(round(u,2) for u in vs[0])) for j,(a,b,vs,_) in enumerate(items) if j not in group]
    if show:print('loose',len(loose),loose[:32])
    return loose
def optics(n):
    # Reject any triangle whose projection gets inside the central two-centimeter sight box.
    data_={k:np.asarray([t for c,*t in deserialize(data(k,DEST))]) for k,*_ in locations(n)}
    checks=0
    for k,points in data_.items():
        step=range(121) if k.endswith(('_orbit','_blade','_action')) else (0,)
        for i in step:
            u=i/120
            for s,p,r in locations(n,1-u,u,3,u*360):
                if k!=s:continue
                checks+=1
                mat=np.asarray([spin(d,r) for d in (X,Y,Z)])
                v=(points@mat+np.asarray(p))[:,:,1:]-np.array([0,11])
                collision=np.all((v.min(axis=1)<1)&(v.max(axis=1)>-1),axis=1)
                assert not np.any(collision),(n,k,i,v[collision][:2])
    return checks
def inspect():
    build()
    counts={k:solidcheck(k) for k in library}
    for n in ('shiver','diadem'):
        items=list(parts(n));rendered=solidcheck(n+'_preview')
        stats=[sum(counts[k][i] for k,*_ in locations(n)) for i in (0,1)]
        assert stats[0]==rendered[0] and stats[1]<=36,stats
        print(n,*stats,'sights',optics(n))
        overlaps=planes(items)
        print('planes',len(overlaps),overlaps.most_common(18))
        assert not overlaps
        assert not connectivity(items,True)
if __name__=='__main__':inspect()

