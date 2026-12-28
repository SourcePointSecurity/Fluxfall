"""Report individual moving primitive intersections to guide bushing and recess placement."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from AuroraClear import *
def label(k):
    out=[]
    for tag,c,p,fs in library[k]:
        m=tuple(round(sum(q)/len(q),1) for q in zip(*p))
        out.extend([(tag,c,m)]*sum(len(f)-2 for f in fs))
    return out
def review(i):
    n=RIGS[i];key=n+'_frame';frame=bvh(solid(key))
    index=label(key);all_hits=defaultdict(Counter)
    for f in range(5):
        v=f/4
        for k,p,r,s in locations(i,v,pump=v,turn=v,charge=v,heat=v,signal=v,rare=True):
            if k.endswith(('_frame','_action','_trigger','_mag','_iron')):continue
            hits=frame.overlap(bvh(solid(k,p,r)))
            all_hits[k].update(index[a] for a,b in hits)
    for k,d in all_hits.items():
        print(k,len(d),'components')
        print(' '.join('%s:%s%s'%(t,c,p) for (t,c,p),cnt in d.most_common(10)))
if __name__=='__main__':
    build()
    for i in range(6):review(i)
