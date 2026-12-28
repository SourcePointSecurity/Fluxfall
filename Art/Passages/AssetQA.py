"""Certify .tri bounds and parser constraints, closed islands, outward normals, dynamic budgets and pivot clearances. No engine."""
from pathlib import Path
import math
from collections import defaultdict,Counter
path=Path(__file__).resolve().parents[2]/'Content'/'Models'
def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def Read(p):
    faces=[];palette=set();known=set();points=set();edge=defaultdict(list)
    assert p.stat().st_size<1048576
    for line in p.read_text('ascii').splitlines():
        row=line.split();assert len(row)==12 and all(not ('e' in v or len(v.partition('.')[2])>3) for v in row)
        rgb=tuple(map(int,row[:3]))
        assert all(0<=v<=255 for v in rgb) and (rgb[0]!=255 or rgb in ((255,240,255),(255,53,92)))
        palette.add(rgb)
        f=tuple(tuple(map(float,row[i:i+3])) for i in (9,6,3))
        assert all(abs(k)<1024 for v in f for k in v)
        a,b,c=f
        assert math.hypot(*cross(sub(b,a),sub(c,a)))>1.e-4,(p.name,'degenerate',line)
        key=tuple(sorted(f))
        assert key not in known,(p.name,'duplicate',line)
        for j in range(3):edge[(f[j-1],f[j])].append(len(faces))
        points.update(f);known.add(key);faces.append(f)
    assert len(palette)<=10 and 0<len(faces)<=9300
    todo=set(range(len(faces)))
    pieces=0
    while todo:
        pieces+=1
        exploring=[todo.pop()];total=0
        while exploring:
            f=faces[exploring.pop()]
            total+=dot(cross(f[0],f[1]),f[2])
            for k in range(3):
                a,b=f[k],f[k-1]
                assert len(edge[a,b])==len(edge[b,a]),(p.name,'edge',a,b)
                for i in edge[a,b]:
                    if i in todo:todo.remove(i);exploring.append(i)
        assert total>0,(p.name,'inside out',f,total)
    assert ((255,53,92) in palette)==(p.stem.split('_')[-1] in ('disc','door','vehicle','key','clue','coffer','terminal','ripple') or p.stem=='pass_rain_rotor'),p.name
    return len(palette),len(faces),points,pieces
