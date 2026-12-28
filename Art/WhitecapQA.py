"""Disk roundtrip, clearance and budget checks for the Whitecap geometry kits."""
import sys
sys.dont_write_bytecode=True
from Whitecap import *
import math
from collections import Counter
def read(key):
    for line in (OUT/(key+'.tri')).read_text().splitlines():
        row=line.split()
        assert len(row)==12
        yield (bytes(map(int,row[:3])).hex(),*(tuple(map(float,row[p:p+3])) for p in (3,6,9)))
def clear(p,dim,threshold,sign):
    # Clip entire faces, including narrow beams whose vertices lie outside the doorway.
    v=[]
    for i,b in enumerate(p):
        a=p[i-1];d=sign*(a[dim]-threshold);e=sign*(b[dim]-threshold)
        if d*e<0:v.append(add(a,mul(sub(b,a),d/(d-e))))
        if e>=0:v.append(b)
    return v
def validate(key,parts):
    colors_=colors(themeof(key))
    rows=list(read(key));source=list(tris(parts))
    assert len(rows)==len(source)
    points=set();seen=set();edges=Counter();palette=set()
    for a,b in zip(rows,source):
        assert a[0]==colors_[b[0]],(key,a,b)
        palette.add(a[0])
        for i in [1,2,3]:
            points.add(a[i])
            assert math.dist(a[i],b[i])<.001
        c,p,r,q=a
        for edge in ((p,r),(r,q),(q,p)):edges[edge]+=1
        v=cross(sub(r,p),sub(q,p))
        assert dot(v,v)>1e-8,(key,p,q,r)
        facekey=tuple(sorted([p,r,q]))
        assert facekey not in seen,(key,facekey)
        seen.add(facekey)
        if key=='white_rib':
            assert not clear(clear(clear([p,r,q],1,-250,1),1,250,-1),2,290,-1),(key,p,r,q)
        if key.endswith('portal'):
            assert not clear(clear(clear([p,r,q],1,-245,1),1,245,-1),2,315,-1),(key,p,r,q)
    assert all(edges[v,u]==n for (u,v),n in edges.items())
    assert all(not c.startswith('ff') or c in ('fffaff','ffb84a') for c in palette)
    assert ('ffb84a' in palette)==key.endswith('console')
    x,y,z=zip(*points)
    radius=max(hypot(a,b) for a,b in zip(x,y))
    if '_base' in key or '_rotor' in key:
        assert radius<=350 and len(palette)<=8
        if '_rotor' in key:assert min(z)>=2 and max(z)<=450
        else:assert min(z)==0 and max(z)<=469.5
    elif key=='white_rib':
        assert min(x)>=-18 and max(x)<=18 and max(map(abs,y))<=310 and min(z)==0 and max(z)<=360
        assert len(rows)<=900 and len(palette)<=6
    elif key.endswith('console'):
        assert radius<=48 and min(z)==0 and max(z)<=144
        assert len(rows)<=1500 and len(palette)<=6
        bulb=[p for c,*tri in rows if c=='ffb84a' for p in tri if p[0]>0]
        assert all(hypot(u,v-110)<=21.01 for _,u,v in bulb)
    else:
        dx,dy,dz=(90,335,410) if key.endswith('portal') else (110,320,570) if key.endswith('facade') else (88,230,300)
        assert min(x)==0 and max(x)<=dx and min(y)>=-dy and max(y)<=dy and min(z)>=0 and max(z)<=dz
        assert len(rows)<=2200 and len(palette)<=6
    return len(rows),len(palette)
def validate_all():
    build()
    assert len(models)==45
    counts={n:validate(n,p) for n,p in models.items()}
    for i in range(4):
        for low in (False,True):
            total=sum(counts[filename(i,k,low)][0] for k in ('base','rotor'))
            assert total<=(1600 if low else 9000)
            print(names[i],'far' if low else 'near',total)
    print('PASS',len(counts),'meshes,',sum(n for n,m in counts.values()),'triangles')
if __name__=='__main__':validate_all()

