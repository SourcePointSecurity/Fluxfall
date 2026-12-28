"""Offline readback, assembly and projection. The whole shirt sleeve uses the production Lens socket."""
from pathlib import Path
from functools import lru_cache
import sys,math
sys.dont_write_bytecode=True
from Crown import *
root=next(k for k in HERE.parents if (k/'Art/LensFit.py').exists())
sys.path.insert(0,str(root/'Art'))
import LensFit as L
samples={}
import zlib
raw=HERE/'CrownSamples.txt'
cache=HERE/'CrownSamples.z'
if raw.exists() or cache.exists():
    if raw.exists() and (not cache.exists() or raw.stat().st_mtime>cache.stat().st_mtime):
        cache.write_bytes(zlib.compress(raw.read_bytes(),9))
    for row in zlib.decompress(cache.read_bytes()).decode().splitlines():
        p=row.split()
        if int(p[0])>=4:samples[tuple(map(int,p[:5]))]=tuple(map(float,p[5:]))
@lru_cache(None)
def rows(name):
    data=[]
    for l in (OUT/(name+'.tri')).read_text().splitlines():
        f=list(map(float,l.split()))
        c=tuple(map(int,f[:3]))
        if c==(255,53,92):c=(185,120,255) if themeof(name) else (86,243,237)
        data.append((c,*(tuple(f[i:i+3])for i in [3,9,6])))
    return data
def palmname(s,k):
    return 'crown_'+('moon' if s==5 else 'tide')+('_orbit' if k else '_heart')
def palmposes(s,f=19,FOV=94,focused=1):
    for k in range(2):
        v=samples[s,k,focused,f,FOV]
        if v[6]>0:yield palmname(s,k),v[:3],v[3:6],(v[6],)*3
def draw():
    original=L.readpart
    L.readpart=lambda n:rows(n) if n.startswith('focus') else original(n)
    from PIL import Image
    grid=L.Sheet(4,3,548,308)
    def inspect(i,s):
        for n,p in [('sleeve_left',L.A),('meter',L.METER)]:
            yield from L.world(L.readpart(L.key(i,n)),p,(0,28,0) if n=='meter' else L.A)
        yield from rows('focus'+str(s+1))
    def gesture(i,s):
        yield from L.pose(i,spell='cast' if s==4 else 'cup',charge=.73,focus=s+1,pull=.31)
        for name,p,r,k in palmposes(s):yield from L.world(rows(name),p,r,k)
    for i in range(3):
        for j,s in enumerate([4,5]):
            grid.view(i*4+2*j,inspect(i,s),(.05,.33,-.94),origin=(-12,1,5),scale=31)
            grid.view(i*4+2*j+1,gesture(i,s),(1,0,0),94)
    im=Image.frombytes('RGB',(grid.width,grid.height),bytes(grid.pixels))
    im.thumbnail((1536,905));im.save(HERE/'CrownWrist.png')
    L.readpart=original
def projection():
    from PIL import Image
    import numpy as np
    from collections import Counter
    build()
    for n,m in models.items():
        counts=Counter()
        for l,(tag,a,b,c) in zip((OUT/(n+'.tri')).read_text().splitlines(),tris(m),strict=True):
            f=list(map(float,l.split()))
            assert bytes(map(int,f[:3])).hex()==colors(themeof(n))[tag]
            assert max(abs(q-r)for q,r in zip(f[3:],a+b+c,strict=True))<.000051
            for i,j in ((a,b),(b,c),(c,a)):counts[i,j]+=1
        assert all(v==counts[b,a]for (a,b),v in counts.items())
    for j in (5,6):
        im=Image.open(OUT.parent/'Portraits'/('Focus%d.png'%j))
        assert im.mode=='RGBA' and im.size==(512,512)
        x,y,u,v=im.getchannel('A').point(lambda a:255 if a>=128 else 0).getbbox()
        assert min(x,y,512-u,512-v)>20
    assert len(samples)==2744
    @lru_cache(None)
    def geom(n):return np.array(list({v for c,*tri in rows(n) for v in tri}))
    def transform(g,p,r,s):return (g*s)@np.array([L.spin(v,r)for v in [X,Y,Z]])+p
    safe=[999,999]
    for (s,k,focus,f,fov),v in samples.items():
        if v[6]<=0:continue
        projected=transform(geom(palmname(s,k)),v[:3],v[3:6],v[6])
        gap=-640*(projected[:,1]/projected[:,0]).max()/math.tan(math.radians(.5*fov))
        safe[s-4]=min(safe[s-4],gap)
    assert min(safe)>50,safe
    print('Palm horizontal min clear pixels at 1280',safe)
    worst=1e9
    for i in range(3):
        for j in range(3):
            for ads in [0,.25,.5,.75,1]:
                sleeve=next(x for x in L.rig(i,ads=ads,suit=j)if x[0].endswith('_sleeve_left'))
                for n in ('focus5','focus6'):
                    pts=transform(geom(n),*sleeve[2:])
                    assert pts[:,0].min()>2
                    a=640*np.linalg.norm(pts[:,1:]/pts[:,:1],axis=1).min()/math.tan(math.radians(47-ads*9))
                    worst=min(worst,a)
    print('Focus ADS clearance, pixels to closest vertex',worst)
    assert worst>45
if __name__=='__main__':projection();draw()

