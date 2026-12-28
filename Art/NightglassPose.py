from Nightglass import *
from functools import lru_cache
import zlib
@lru_cache(None)
def data():
    full=HERE/'NightglassSamples.txt'
    raw=full.read_bytes() if full.exists() else zlib.decompress((HERE/'NightglassSamples.z').read_bytes())
    output={}
    for line in raw.splitlines():
        cols=line.split()
        c,d,m,k=map(int,cols[:4])
        values=list(map(float,cols[4:]))
        output[c,d,m,k]=[tuple([v/100 for v in values[i:i+3]]+[radians(a) for a in values[i+3:i+5]]) for i in range(0,20,5)]
    return output
def apply(pts,p):
    x,y,z,a,r=p
    return [add((x,y,z),rot(rot(v,0,-r),2,a)) for v in pts]
def posed(parts,p):
    return [(l,m,apply(v,p),f) for l,m,v,f in parts]
def assembled(c,d=0,m=0,k=0,which=(0,1),absolute=False):
    joints=data()[c,d,m,k]
    x,y,z,a,r=joints[0]
    parts=[]
    for i in which:parts.extend(posed(models[asset(c,i)],joints[i]))
    if absolute:return parts
    return [(l,m,[rot(sub(v,(x,y,z)),2,-a) for v in pts],fs) for l,m,pts,fs in parts]
if __name__=='__main__':
    raw=(HERE/'NightglassSamples.txt').read_bytes()
    (HERE/'NightglassSamples.z').write_bytes(zlib.compress(raw,9))
    print('Motion samples',len(data()))
