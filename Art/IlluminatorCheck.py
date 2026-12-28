"""Portable readback of shipped geometry. python -B Art/IlluminatorCheck.py"""
from collections import Counter
from pathlib import Path
from math import sqrt
from hashlib import sha256
import re

root=Path(__file__).resolve().parent.parent/'Content/Models'
def diff(a,b):return tuple(x-y for x,y in zip(a,b))
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def unit(a):return tuple(x/sqrt(dot(a,a))for x in a)
def read(name):
    file=root/('cis_illuminator_'+name+'.tri')
    data=file.read_bytes()
    assert data and len(data)<1048576 and data[-1]==10 and 13 not in data
    rows=data.decode('ascii').splitlines()
    assert 0<len(rows)<=9300
    vertices=0;previous=None;edges=Counter();colors=set();seen=set()
    volume=0;mesh=[];small=1e9
    for i,row in enumerate(rows):
        v=row.split()
        assert len(v)==12 and all(re.fullmatch(r'-?\d+(?:\.\d{1,3})?',x)for x in v),(file,i,row)
        c=tuple(map(int,v[:3]));colors.add(c)
        assert all(0<=x<=255 for x in c)and(c[0]!=255 or c in [(255,240,255),(255,53,92)])
        values=list(map(float,v[3:]));assert max(map(abs,values))<=1024
        a,b,d=tuple(zip(*[iter(values)]*3))
        n=cross(diff(d,a),diff(b,a))
        signed=dot(n,n)
        assert signed>=1.e-9
        small=min(small,sqrt(signed)*.5)
        n=unit(n)
        volume+=dot(a,cross(d,b))/6.
        key=tuple(sorted((a,b,d)))
        assert key not in seen,(name,i,key)
        seen.add(key)
        for edge in ((a,b),(b,d),(d,a)):edges[edge]+=1
        mesh.append((a,b,d))
        fan=previous and previous[:3]==(a,d,c) and max(map(abs,diff(n,previous[-1])))<1e-6
        vertices+=1 if fan else 3
        previous=(a,b,c,n)
    assert all(edges[(b,a)]==m for (a,b),m in edges.items()) and volume>1
    assert len(colors)<=10 and ((255,53,92) in colors)==name.endswith('_console')
    if name.endswith('_console'):assert len(colors)==1
    print(f'{name:15s} {len(rows):4d} tris {vertices:4d} est vertices {len(colors)} colors min area {small:.4f} {sha256(data).hexdigest()[:16]}')
    return len(rows),vertices
parts=('foot','guide','bridge','lens_console','reed','swallow','corona','idle_lo')
if __name__=='__main__':
    info=[read(k)for k in parts]
    for k in range(4,7):
        count,verts=(3*(sum(p[j]for p in info[:4])+2*info[k][j])for j in (0,1))
        assert count<10000 and info[-1][0]*3<850
        print(f'{parts[k]}: {count} nearby / 12 sections, {3*info[-1][0]} distant / 1 section, {verts} estimated nearby vertices')
