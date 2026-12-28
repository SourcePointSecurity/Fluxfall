"""Check batch bounds, lamp admission, triangle facing after float32 world placement
and clear swept transport volumes against every non-cable scenic component.
"""
from MeasureSite import *
from collections import Counter
from math import ceil
sizes={}
for line0 in (root/'Art/Passages/Samples/Assets.txt').read_text().splitlines():
    family,k,n,s,p,*ext=line0.split()
    if family==line:sizes[k]=(int(n),int(s),np.array(ext,float))
counts=Counter(groups)
static=list(sizes)[:39]
dynamic=list(sizes)[39:]
assert len(static)==39 and len(dynamic)==13 and static[-1]=='horizon'
for k,n in {'disc':3,'clue':3,'key':1,'coffer':1,'lid':1,'terminal':1,'door':2,'ripple':12}.items():counts[k]+=n
def pieces(k):
    return ceil(counts[k]/min(128,32768//sizes[k][0])) if k in static else counts[k]
cost=sum(counts[k]*sizes[k][0] for k in sizes)
normal=sum(pieces(k)*(2 if k in ('disc','clue','vehicle','door','coffer','terminal','key') or k=='rotor' and dst==2 else 1)for k in sizes)
fallback=sum(pieces(k)*sizes[k][1] for k in sizes)
meshes=sum(map(pieces,sizes))
assert meshes<210 and fallback<1400 and normal<181 and cost<490000,(meshes,normal,fallback,cost)
for a in verts:
    p,q,r=np.moveaxis(a.astype(np.float32),1,0)
    assert np.min(np.sum(np.cross(r-p,q-p)**2,axis=1))>1.e-8
wires=[]
for row in csv.reader((root/'Art/Passages/Samples'/f'Site{cut}.csv').open()):
    if row[0] in static:
        scale=np.array(row[4:7],float)
        assert np.min(scale)>=.025 and np.max(scale)<=12.,(row[0],scale)
    if row[0]=='wire':wires.append(np.array(row[1:4],float))
assert len(wires)==2
at,tip=wires;dv=tip-at
grade=np.linalg.norm(dv[:2])
sign=np.array((0.,1.,0.)) if dst==0 else np.array((-1.,0.,0.))
sag=[186.,143.,0.][dst]
probe={k: (v.min(axis=(0,1)),v.max(axis=(0,1))) for k,v in enumerate(verts) if groups[k]!='vehicle'}
allmin,allmax=(np.vstack(q)for q in zip(*probe.values()))
labels2=np.array([groups[k] for k in probe]);nsteps=400
extent=sizes['vehicle'][2].reshape(3,2)
# Dispatch a conservative box along route, plus half-step reach. Exempt
# only the haul rope and its own suspension. Clear all actual buildings.
marks=[]
minimum=5000.
for i in range(nsteps+1):
    u=.056+i*.888/nsteps
    a=math.degrees(math.atan2(dv[2]-4.*sag*(1.-2.*u),grade))
    for j in [0,1]:
        p=at+dv*u+sign*(-352 if j==0 else 352)-[0,0,sag*4*u*(1-u)]
        for lean in ([0] if dst==2 else [-2,0,2]):
            rot=mat((a if j==0 else -a,(90 if dst else 0)+180*j,lean))
            mid=p+extent.mean(1)@rot
            hw=(extent[:,1]-extent[:,0])*.5@np.abs(rot)+27.
            minimum=min(minimum,mid[2]-hw[2])
            hits=np.where(((mid+hw>allmin)&(mid-hw<allmax)).all(1))[0]
            if len(hits):
                marks.extend((labels2[k],tuple(np.round(allmin[k],0)),tuple(np.round(allmax[k],0))) for k in hits)
print('cut',cut,'meshes',meshes,'sections',normal,'fallback',fallback,'faces',cost,'minimum car above base',round(minimum),'sweep envelopes',2*(nsteps+1)*(1 if dst==2 else 3))
for k,c in Counter(marks).most_common(6):print('possible clip',k,c)
assert not marks

