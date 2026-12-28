"""Source project test. Pure Python, no Unreal, Blender or third-party modules."""
import sys,math,re
from collections import Counter
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from HighCourt import *
from HighCourtPlanes import check
def read(i,p):
    t=OUT/(filename(i,p)+'.tri')
    assert 0<t.stat().st_size<=786432
    for e in t.read_text(encoding='ascii').splitlines():
        a=e.split()
        assert len(a)==12
        c=bytes(map(int,a[:3])).hex()
        yield c,*(tuple(map(float,a[j:j+3]))for j in (3,6,9))
def counts():
    src=HERE.parent/'Source/Flux/RegaliaCounts.inl'
    lines=src.read_text(encoding='utf8').splitlines()
    return [list(map(int,re.findall(r'\d+',r)))for r in lines if r.startswith('    {')]
def bounds(k,p):
    x,y,z=p
    if k=='body':return -55<=x<=50 and abs(y)<=110 and -64<=z<=154
    if k=='leg':return -32<=x<=38 and abs(y)<=23 and -86<=z<=16
    if k in ('arm','off'):return -59<=x<=93 and abs(y)<=50 and -109<=z<=26
    if k=='core':return -7<=x<=8 and abs(y)<=18 and abs(z)<=18
    raise KeyError(k)
def run():
    build()
    totals=counts()
    assert len(models)==15 and len(totals)==3
    grand=0
    for i in range(3):
        info={}
        for j,k in enumerate(roles):
            name=filename(i,k)
            game=list(read(i,k))
            master=list(exported(i,k))
            assert len(game)==len(master)==totals[i][j],(name,len(game))
            planes=check(models[name])
            assert not planes,(name,planes.most_common(3))
            stamps=set()
            draw=Counter()
            zmin=1000
            for (rgb,a,b,c),(m,u,v,w) in zip(game,master):
                assert hexof(i,m)==rgb
                h=tuple(sorted([a,b,c]));assert h not in stamps,(name,h);stamps.add(h)
                for x,y in zip((a,b,c),(u,v,w)):
                    assert bounds(k,x),(name,x)
                    zmin=min(zmin,x[2])
                    assert all(math.isfinite(a1)and abs(a1-b1)<=.000501 for a1,b1 in zip(x,y))
                p=cross(sub(c,a),sub(b,a));q=cross(sub(w,u),sub(v,u))
                assert dot(p,p)>1e-9 and dot(unit(p),unit(q))>.999
                assert (m in ('light','ember','dynamic'))==rgb.startswith('ff')
                draw['lamp'if m=='dynamic'else 'enamel' if m=='dye'else 'alloy'if m==('gold','steel','gilt')[i]else 'base']+=1
            assert 'base'in draw
            assert ('lamp' in draw)==(k in ('arm','off','core'))
            if k=='leg' and i!=2:assert abs(zmin+85)<.001
            info[k]=(len(game),len(draw),draw['lamp'])
            grand+=len(game)
        stat=[sum(info[k][j]for k in parts)for j in range(3)]
        assert stat[0]<=19000 and stat[1]<=21
        print(titles[i],*stat,'faces / sections / animated luminous faces')
    print('PASS',grand,'triangles and all masks, placement envelopes, winding and paint planes')
if __name__=='__main__':run()

