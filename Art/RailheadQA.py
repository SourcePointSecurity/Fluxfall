"""Independent QA of game files. Use plain python. Blender re-opens and parity checks are optional."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
from Railhead import *
from collections import Counter
from math import isfinite,dist
def cut(q,j,h,k):
    g=[]
    for i,p in enumerate(q):
        a=q[i-1]
        u,v=k*(a[j]-h),k*(p[j]-h)
        if u*v<0:g.append(add(a,mul(sub(p,a),u/(u-v))))
        if v>=0:g.append(p)
    return g
def amin(q):
    if not q:return 999.
    m=999.;sign=[]
    for i,v in enumerate(q):
        u=q[i-1]
        x,y=u[:2];a,b=v[0]-x,v[1]-y
        t=min(1,max(0,-(x*a+y*b)/max(1e-10,a*a+b*b)))
        m=min(m,hypot(x+t*a,y+t*b))
        s=x*b-y*a
        if abs(s)>1e-6:sign.append(s)
    return 0 if len(sign)>2 and (max(sign)<0 or min(sign)>0)else m
def read(name):
    p=OUT/(name+'.tri')
    assert 0<p.stat().st_size<1024**2
    edges=Counter();seen=set();vol=0
    for row in p.read_bytes().splitlines():
        a=row.split()
        assert len(a)==12
        rgb=bytes(map(int,a[:3])).hex()
        q=[tuple(map(float,a[i:i+3]))for i in (3,9,6)]
        assert all(isfinite(v)and abs(v)<1024 for pt in q for v in pt)
        assert rgb in colors(themeof(name)).values()and(not rgb.startswith('ff') or rgb in ('fff0ff','ff355c'))
        key=tuple(sorted(q))
        assert key not in seen,(name,key)
        seen.add(key)
        n=cross(sub(q[1],q[0]),sub(q[2],q[0]))
        assert dot(n,n)>1e-7,(name,q)
        vol+=dot(q[0],cross(q[1],q[2]))
        edges.update((q[i-1],v)for i,v in enumerate(q))
        yield rgb,q
    assert vol>0 and all(c==edges[b,a]for (a,b),c in edges.items())
def inspect():
    totals=Counter()
    for i in range(4):
        for kind in ['car','car_lo','rotor','landing','beacon','beacon_lo','portal','facade']+['story'+str(u)for u in range(6)]:
            name=filename(i,kind)
            rows=list(read(name));size=len(rows)
            tags={rgb for rgb,q in rows}
            assert len(tags)<=10
            cue=kind in ('car','car_lo','landing','rotor')
            assert ('ff355c' in tags)==cue,name
            assert size<={'car':9000,'car_lo':1600,'rotor':2000,'beacon':7000,'beacon_lo':1400}.get(kind,2000)
            budget=2 if cue else 1
            totals.update(dict(meshes=1,triangles=size,sections=budget,fallback=len(tags)))
            nodes=[v for _,vs in rows for v in vs]
            x,y,z=[max(abs(c)for c in col)for col in zip(*nodes)]
            r=max(hypot(*v[:2])for v in nodes)
            assert min(v[2]for v in nodes)>=0,name
            if kind.startswith('car'):
                assert x<=655 and y<=210 and z<=455,(name,x,y,z)
                if kind=='car':
                    gap=min(amin(cut(q,2,310.05,1))for _,q in rows)
                    print(name,'rotor inner limit at Z310+',round(gap,2))
                    assert gap>208,(name,gap)
            elif kind=='rotor':assert r<=208 and z<=180,(name,r,z)
            elif kind=='landing':assert r<=74 and z<=182,(name,r,z)
            elif kind.startswith('beacon'):
                assert r<=330 and z<=895,(name,r,z)
                # The pedestal is the first foundation primitive. Verify pedestal rings via the authored mesh and parity.
                pedestal=models[name][0]
                assert pedestal[0]=='Cistern'
                byheight={}
                for v in pedestal[2]:byheight.setdefault(v[2],[]).append(v)
                assert min(byheight)==0 and max(byheight)>295
                assert min(amin([q[i-1],v]) for q in byheight.values()for i,v in enumerate(q))>127
            else:
                a,b,c=(72,334,395)if kind=='portal'else (100,300,550)if kind=='facade'else (87,220,298)
                assert x<=a and y<=b and z<=c and min(v[0]for v in nodes)>=0,(name,x,y,z)
                if kind=='portal':
                    for rgb,q in rows:
                        gate=cut(cut(cut(q,2,305,-1),1,241,-1),1,-241,1)
                        assert not gate,(name,q)
            expected=colors(i)
            pts=[(expected[m],(a,c,b))for m,a,b,c in tris(models[name])]
            assert len(pts)==size
            for (col,q),(want,p)in zip(rows,pts):
                assert col==want and max(dist(a,b) for a,b in zip(p,q))<.001
            if 'bpy' in sys.modules:
                import bpy
                mesh=bpy.data.meshes[name]
                assert len(mesh.polygons)==size
                for (col,q),poly in zip(rows,mesh.polygons):
                    assert bytes(list(mesh.materials[poly.material_index]['export_rgb'])).hex()==col
                    assert max(dist(mesh.vertices[a].co,b) for a,b in zip(poly.vertices,q))<.001
    print(totals)
if __name__=='__main__':build();inspect()
