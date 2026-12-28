"""Compare the actual quantized bed and surface across all channels."""
import json
import numpy as np
from scipy.spatial import cKDTree
from Geometry import controls,runtime,here
c=controls()[1]
beds,swatches=c['parts'][0]
liquid=c['air'][c['kind']==2]
assert len(liquid)==504
# Use all three corners for correspondence, as protruding clinker can
# intentionally share a centre with the sheet immediately behind it.
idx=cKDTree(beds.mean(1)).query(liquid.mean(1),k=6)[1]
q=liquid[:,None,:,None,:]-beds[idx][:,:,None,:,:]
cost=np.linalg.norm(q,axis=4).min(axis=3).max(axis=2)
row=np.arange(len(liquid))
which=idx[row,np.argmin(cost,axis=1)]
assert np.max(cost.min(axis=1))<.46
assert len(set(which))==len(which)
assert np.min(swatches[which,0])>149
targets=beds[which]
axis=np.cross(targets[:,1]-targets[:,0],targets[:,2]-targets[:,0])
axis/=np.linalg.norm(axis,axis=1)[:,None]
offset=np.einsum('ij,ikj->ik',axis,liquid-targets[:,:1])*1.48
assert np.min(offset)>.12 and np.max(offset)<.7
header=(runtime/'Source/Flux/AtlasCatalog.h').read_text('utf8')
def table(label):
    return json.loads('['+header.split(label+'[]={\n')[1].split('\n};')[0].replace('{','[').replace('}',']').rstrip(',')+']')
edges=np.asarray(table('Edges'))
lines=[]
for start,count,cols,kind,phase,*etc in table('HearthriftAir'):
    if kind!=2:continue
    x=np.linspace(-1.,1.,cols+1)[:,None,None]
    mid,span,bow=edges[start:start+count].transpose(1,0,2)
    p=mid+span*x+bow*(1.-x*x)
    slope=np.diff(p,axis=1)*1.48
    assert slope[:,:,2].max() < -5.
    length=np.sum(np.linalg.norm(slope,axis=2),axis=1)
    lines.append(f'Centreline {length[cols//2]:.2f} m, fall {-np.sum(slope[cols//2,:,2]):.2f} m, samples {count} x {cols+1}')
assert len(lines)==3
notes=[f'PASS {len(liquid)} quantized stream faces match unique lava beds. Perpendicular separation {offset.min():.3f}..{offset.max():.3f} m.']+lines
(here/'Rivers.txt').write_bytes(('\n'.join(notes)+'\n').encode('ascii'))
print('\n'.join(notes))
