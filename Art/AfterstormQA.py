"""Independent ASCII serialization, surface topology, bore, muzzle and socket checks.
Runs with ordinary Python and Fluxfall's original Art scripts, no Blender or GPU.
"""
from pathlib import Path
import sys,math
from collections import Counter
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from AfterstormReplay import *
from HighlineCheck import Solid
def verify(i):
    key=NAMES[i]
    canonical=b''
    seen=set()
    sections=0
    failures=[]
    duplicate=Counter()
    for k in suffixes(i):
        expected=''.join(serialized((PALETTE[m],a,b,c) for m,a,b,c in triangles(library[k]))).encode('ascii')
        raw=(OUT/(k+'.tri')).read_bytes()
        assert raw==expected,(k,'serialized mesh differs')
        assert raw.endswith(b'\n') and raw.count(b'\r')==0,k
        canonical+=raw
        rows=list(deserialize(raw.splitlines()))
        edges=Counter();vol=0;swatches=set()
        for color,a,b,c in rows:
            swatches.add(color)
            normal=cross(sub(b,a),sub(c,a))
            assert dot(normal,normal)>1.e-11,(k,a,b,c)
            vol+=dot(normal,a)
            t=tuple(sorted([a,b,c]))
            if t in seen:duplicate[k]+=1
            seen.add(t)
            edges.update([(a,b),(b,c),(c,a)])
        assert vol>0 and all(v==edges[b,a] for (a,b),v in edges.items()),k
        sections+=len(swatches)
        assert len(swatches)<=9,k
        if k.endswith('_frame'):
            assert {PALETTE[q]for q in (CAST[i],MARK[i],LIGHT[i],'brass','steel','gun','black')}<=swatches
    full=list(deserialize(canonical.splitlines()))
    assert canonical==(OUT/(key+'_preview.tri')).read_bytes()
    assert len(full)<24000 and sections<=43
    assert abs(max(v[0]for c,*p in full for v in p)-B[i])<.01
    bore=Solid(full);depth=999
    for off in ([-3.117,0,3.117] if i==3 else [0]):
        for j in range(120):
            for d in (.07,.27,.54):
                x,y,z=polar((B[i],off,2.5),d,3*j)
                last=max((q for q,_ in bore.crossings(y,z)),default=-500)
                depth=min(depth,x-last)
    print(key,len(full),'tri',sections,'sections, nearest bore obstruction',round(depth,3),'cm',dict(duplicate),flush=True)
    if duplicate:failures.append('duplicate faces')
    if not 3.4<depth<11:failures.append('bore')
    return failures
if __name__=='__main__':
    build()
    issues=[verify(i)for i in range(4)]
    assert not any(issues),issues
