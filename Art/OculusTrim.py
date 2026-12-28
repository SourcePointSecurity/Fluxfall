"""Connected shells read from original weapon meshes. Remove only complete fixed
sights, never a partial plate or a component of the user's actual ownership data.
No input asset is edited. The source is also used to prepare the geometric studies.
"""
from OculusData import *
import os
for k in ('OMP_NUM_THREADS','OPENBLAS_NUM_THREADS','MKL_NUM_THREADS','NUMEXPR_NUM_THREADS'):os.environ[k]='1'
import numpy as np
from functools import lru_cache
# Per-socket clipping volumes for complete islands in the original local space.
# X bounds, min Z and trigger height of each superseded piece.
cuts={
 0:(1,10.5,6.45,7.3),
 2:(-6.2,-1,6.7,7.78),3:(-7,-2,6.7,7.84),4:(-5,.3,6.7,7.74),
 5:(-8.1,23,5.5,7.85),9:(-8.2,26,5.5,7.9),13:(-8.4,25,5.6,7.99),
 15:(6,10,6.4,7.9),17:(4,8,6.4,7.96),18:(6,10,6.4,7.91),
 20:(-8.4,29,5.5,8.01),22:(-9.4,.4,6.,7.84),23:(-.8,5,5.9,7.94),
 24:(-4,2,5.41,7.5),25:(-4.1,2,5.58,7.63),
 26:(-1,4.7,6.45,7.5),27:(-8.6,-1,5.9,7.63),28:(-8,3,5.8,7.63),
 29:(-4,3.5,5.6,7.72),30:(-5.4,0,6.7,7.9),31:(2.5,8,6.8,7.99),
 32:(-1.6,3.6,6.9,7.94),33:(-2,20,6.6,7.81),34:(-2.3,10.25,6.40,8.31),
 35:(-9.4,3,7.1,8.7),36:(-7.6,-1.4,6.7,7.77),37:(-2,2,6.5,7.9),
 39:(3,11,6.5,8),42:(3,11,6.5,8),43:(3,11,6.5,8),
 44:(-6.9,-1,6.21,8),45:(-6.9,-1,6.21,8),46:(-6.9,-1,6.21,8),47:(-6.9,-1,6.21,8),
 48:(-8.3,-.7,6.7,8),49:(-5.4,.3,6.7,8),50:(-8.3,-2.6,6.65,8.01),51:(-5.6,-.6,6.98,8.05)
}
# Tall iron front posts which would otherwise push the entire sightline
# needlessly high on long bows. These are assembly coordinates, not barrel cuts.
post={3:(62.8,64.8,7.72),26:(48.1,49.8,4.51),33:(51.2,52.8,3.59),48:(60.7,62.8,6.28)}
def clusters(t):
    # Union vertices by coincident position. Shared edges must never be split.
    parent={}
    def find(x):
        p=parent.setdefault(x,x)
        while p!=parent[p]:
            p=parent[p]
        return p
    keys=[tuple(v)for v in t.reshape((-1,3)).tolist()]
    for k in range(0,len(keys),3):
        i,j,u=[find(v)for v in keys[k:k+3]]
        parent[u]=parent[j]=i
    D={}
    for j,x in enumerate(keys[::3]):D.setdefault(find(x),[]).append(j)
    return D.values()
def comp(s):return 'action' if s in (30,35) else 'frame'
def codes(t):
    q=np.asarray(t,dtype=np.float32)
    q[q==0]=0.
    return q.reshape(-1,9).view('V36').ravel()
@lru_cache(4)
def select(j):
    name=rows[j][0]
    src=asset(name+'_'+comp(j))
    a=np.fromstring(src.read_bytes(),sep=' ').reshape(-1,12)
    t=a[:,3:].reshape(-1,3,3)
    chosen=np.zeros(len(t),dtype=bool)
    if j in cuts:
        L,R,Z,H=cuts[j]
        islands=list(clusters(t))
        boxes=[]
        for ids in islands:
            p=t[ids].reshape(-1,3)
            b=p.min(axis=0);u=p.max(axis=0)
            boxes.append((b,u))
            side=6.64 if j in (0,5,13,20,24,29,33) else 5
            if b[0]>=L and u[0]<=R and b[2]>=Z and u[2]>=H and u[1]<side and b[1]>-side:
                chosen[ids]=True
            if j in post:
                left,right,low=post[j]
                if left<=b[0] and u[0]<=right and b[2]>=low and u[2]>=8.75 and u[1]<4 and b[1]>-4:
                    chosen[ids]=True
        # Keep old decals which still touch the body. Retire any rivets and
        # logos that were attached only to a removed bracket.
        lows,highs=(np.array(x)for x in zip(*boxes))
        gone=np.array([chosen[ids[0]]for ids in islands])
        resting=(lows[:,2]<6.6)&~gone
        fringe=set(np.flatnonzero(~gone&~resting))
        while fringe:
            chunk=[fringe.pop()]
            fixed=orphan=False
            for i in chunk:
                near=((lows<=highs[i]+.09)&(highs>=lows[i]-.09)).all(axis=1)
                fixed|=(near&resting).any()
                orphan|=(near&gone).any()
                around=fringe.intersection(np.flatnonzero(near))
                fringe.difference_update(around)
                chunk.extend(around)
            if orphan and not fixed:
                assert min(lows[chunk,2])>6.6 and max(highs[chunk,2])<8.13,(j,chunk)
                for i in chunk:chosen[islands[i]]=True
    return a,chosen,codes(t[chosen])
byname={r[0]:k for k,r in enumerate(rows)}
def omit(key,t):
    n,_,part=key.partition('_')
    i=byname.get(n)
    if i not in cuts or part not in (comp(i),'preview'):return np.zeros(len(t),dtype=bool)
    d,m,c=select(i)
    if part==comp(i):
        assert len(m)==len(t)
        return m
    return np.isin(codes(t),c)
def signature(points,h=2166136261):
    a=np.float32(points).ravel()
    a[a==0]=0.
    for n in a.view(np.uint32).tolist():h=((h^n)*16777619)&0xffffffff
    return h
def bake():
    plans=[];runs=[]
    for j,seat in enumerate(rows):
        if j not in cuts:
            # Aurora iron sights are independent objects. No cut from the frame.
            empty='    {0,0u,0,0,false}, // '+str(j)+' ' if j>=52 else '    {}, // '
            plans.append(empty+seat[0]);continue
        a,m,c=select(j)
        name=seat[0]
        pre=np.fromstring(asset(name+'_preview').read_bytes(),sep=' ').reshape(-1,12)[:,3:].reshape(-1,3,3)
        q=omit(name+'_preview',pre)
        remaining=pre[~q]
        l,r,z,h=cuts[j]
        test=(remaining[:,:,0].min(1)>=l)&(remaining[:,:,0].max(1)<=r)
        peak=remaining[test,:,2].max()if test.any()else -1.
        print(j,name,'lifted',int(m.sum()),'preview',int(q.sum()),'left',round(peak,3), 'peak',round(remaining[:,:,2].max(),3))
        # The game groups materials by their first occurrence.
        ids=np.int64(a[:,:3])@[65536,256,1]
        groups=[np.flatnonzero(ids==v)for v in dict.fromkeys(ids.tolist())]
        order=np.concatenate(groups)
        key=2166136261
        for members in groups:
            key=signature(a[members,3:],((key^(3*len(members)))*16777619)&0xffffffff)
        first=len(runs)
        for k0,k1 in np.where(np.diff(np.r_[False,m[order],False]))[0].reshape(-1,2):
            runs.append('    {%d,%d},'%(k0,k1))
        plans.append('    {%d,0x%08xu,%d,%d,%s}, // %d %s'%(len(a),key,first,len(runs)-first,'true'if comp(j)=='action'else 'false',j,name))
    text='// Generated by Art/OculusTrim.py. The source assets stay intact.\nstatic constexpr FCut Runs[]={\n'+'\n'.join(runs)+'\n};\nstatic constexpr FSignature CutList[]={\n'+'\n'.join(plans)+'\n};\n'
    path=seatpath.parent/'OpticCuts.inl'
    if '--emit'in sys.argv:path.write_bytes(text.encode('ascii'))
    else:assert text==path.read_text()
if __name__=='__main__':bake()

