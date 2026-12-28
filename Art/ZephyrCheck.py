# Exact contact, palette, proxy and loader-budget audit. Run after Zephyr.py.
from pathlib import Path
from collections import Counter
from math import hypot,cos,sin,pi,isfinite
here=Path(__file__).resolve().parents[1]/'Content/Models'
def rows(n):
    file=here/('cis_'+n+'.tri')
    assert file.stat().st_size<1024*1024
    tris=[]
    palette=set()
    for line in file.read_text().splitlines():
        words=line.split()
        assert len(words)==12 and all('.' not in x or len(x.split('.')[1])<=3 for x in words)
        rgb=tuple(map(int,words[:3]))
        assert all(0<=i<256 for i in rgb)
        assert rgb[0]!=255 or rgb in [(255,53,92),(255,240,255)]
        palette.add(rgb)
        v=[tuple(float(x) for x in words[j:j+3]) for j in (3,6,9)]
        assert all(max(map(abs,p))<=1024 for p in v)
        a,b,c=v
        x,y,z=[i-j for i,j in zip(a,b)]
        u,vv,w=[i-j for i,j in zip(c,b)]
        assert hypot(y*w-z*vv,z*u-x*w,x*vv-y*u)>1.e-4
        tris.append(v)
    assert len(palette)<=10 and len(tris)<=9300 and ((255,53,92) in palette)==n.endswith('_console')
    return tris
def clipped(q,axis,value,inside):
    r=[]
    for a,b in zip(q,q[1:]+q[:1]):
        A,B=inside*(a[axis]-value)>=0,inside*(b[axis]-value)>=0
        if A:r.append(a)
        if A!=B:r.append(tuple(x+(y-x)*(value-a[axis])/(b[axis]-a[axis]) for x,y in zip(a,b)))
    return r
def check(n,part):
    tris=rows(n)
    extrema=[p for q in tris for p in q]
    h=max(p[2] for p in extrema)
    w=max(abs(p[1]) for p in extrema)
    r=max(hypot(x,y) for x,y,z in extrema)
    d=max(p[0] for p in extrema)
    low=min(x[2] for x in extrema)
    assert len({tuple(sorted(q)) for q in tris})==len(tris),('duplicate',n)
    xmin=min(p[0] for p in extrema)
    if part.startswith('rotor'):
        if 'vane' in n:
            assert max(hypot(y,z) for x,y,z in extrema)<320 and xmin>=-24 and d<=72
            assert 800-320>468 and all(219+x>199 or hypot(y,z)<45 for x,y,z in extrema)
        else:assert all(z>=0 or hypot(x,y)<112 for x,y,z in extrema) and r<329 and low>=-5 and h<=460,(n,r,low,h)
    if part.startswith('base'):
        assert r<=320 and low>=30 and h<=(929 if 'vane' in n else 469)
        if 'vane' in n:
            assert max(x for q in tris for x,y,z in clipped(q,2,477,1))<=199
    if part=='portal':
        assert d<=78 and w<=718 and h<=671 and xmin>=-.01,(n,xmin,d,h,w)
        for q in tris:
            p=clipped(clipped(clipped(q,1,246,-1),1,-246,1),2,318,-1)
            assert not p,(n,'intrusion',q)
    if part=='apron':assert r<802 and h<=7 and low>=0
    if part=='foyer':assert max(d,-xmin)<=925 and w<702 and all(z<=5. or z>=335. for x,y,z in extrema),(n,w,d)
    if part=='eave':assert max(w,d,-xmin)<=507 and h<=808 and low>=384,(n,w,d,h,low)
    if part=='shrine':assert w<=402 and d<=91 and low>=-208 and h<=121,(n,w,d,low,h)
    if part=='stall':assert w<440 and max(-xmin,d)<139 and h<=42
    if part=='facade':assert w<=640 and d<=78 and h<=620
    if part=='plate':assert w<=603 and d<=90 and h<=330
    if part=='seal':assert max(hypot(*p) for p in extrema)<=51
    if part=='sail':assert h<230 and low>-175 and w<309
    if part=='gust':assert d<155 and w<32 and h<44
    return len(tris)
total=0
for family in ('nacre','silk','vane'):
    parts='base rotor base_lo rotor_lo portal facade plate eave shrine stall sky sail seal gust foyer apron'.split()
    count={k:check(family+'_'+k,k) for k in parts}
    near,far=count['base']+count['rotor'],count['base_lo']+count['rotor_lo']
    assert near<12800 and far<2000
    for key,m in zip(parts[4:11],(4,4,4,5,12,8,5)):
        assert count[key]*m<32768
    total+=sum(count.values())
    print(family,near,far)
assert sum(len(list(here.glob('cis_'+family+'_*.tri'))) for family in ('nacre','silk','vane'))==48
print('PASS 48 meshes',total,'triangles, rotor sweep and exact portal bounds')

