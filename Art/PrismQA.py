"""Portable Prismforge geometry and icon QA."""
from Prismforge import *
from pathlib import Path
from functools import lru_cache
@lru_cache(None)
def rows(path):
    ret=[]
    for row in path.read_text().splitlines():
        f=row.split()
        assert len(f)==12
        ret.append((bytes(map(int,f[:3])).hex(),*(tuple(map(float,f[p:p+3])) for p in (3,9,6))))
    return ret
def opticradius(tri):
    # Exact distance to the projected triangular surface in YZ.
    pts=[(y,z) for x,y,z in tri]
    low=1e9;signs=[]
    for j,b in enumerate(pts):
        a=pts[j-1]
        signs.append(a[0]*b[1]-a[1]*b[0])
        d=sub(b,a)
        t=max(0,min(1,-dot(a,d)/max(1e-15,dot(d,d))))
        low=min(low,math.hypot(*add(a,mul(d,t))))
    if max(signs)>1e-10 and min(signs)>=-1e-10:return 0
    if min(signs)<-1e-10 and max(signs)<=1e-10:return 0
    return low
def shapecheck():
    build()
    for i in range(1,9):
        path=OUT/(asset(i)+'.tri')
        assert path.read_bytes()==''.join(serialized(i)).encode()
        tris=rows(path);inks={m for m,*_ in tris}
        assert 'b7a074' in inks and 'ff2945' in inks and len(inks)<=6 and len(tris)<=3000
        assert [m for m in inks if m.startswith('ff')]==['ff2945']
        for m in inks:
            r,g,b=tuple(bytes.fromhex(m))
            assert ((r>225 and g<65) or (r<140 and g>180 and b>220))==(m=='ff2945')
        ps={p for _,*t in tris for p in t}
        h=[(min(a),max(a)) for a in zip(*ps)]
        if i<=4:
            assert all(abs(x)<=4 and abs(y)<=2.65 and -2.9<=z<=2.60 for x,y,z in ps)
            foot=[(x,y) for x,y,z in ps if z==-2.9]
            assert set(foot)=={(a*1.84,b*1.61) for a in sides for b in sides}
            clear=min(opticradius(t) for m,*t in tris)
            assert clear>=1.58,(i,clear)
        else:
            assert all(abs(x)<=4.1 and -3.15<=y<=0 and abs(z)<=2.45 for x,y,z in ps)
            assert len([(x,z) for x,y,z in ps if y==0])==8
            clear=0
        edges=Counter();seen=set()
        for m,a,b,c in tris:
            n=cross(sub(b,a),sub(c,a));assert dot(n,n)>1e-12
            f=tuple(sorted((a,b,c)));assert f not in seen,(i,f)
            seen.add(f)
            edges.update([(a,b),(b,c),(c,a)])
        assert all(v==edges[b,a] for (a,b),v in edges.items())
        for p in library[asset(i)]:
            vol=sum(dot(a,cross(b,c)) for m,a,b,c in triangles([p]))
            assert vol>1.e-9,(p[0],vol)
        print(NAMES[i-1],len(tris),round(clear,4))
def icons():
    from PIL import Image
    sheet=Image.new('RGB',(1120,560),'#1c2b3d')
    for i in range(1,9):
        icon=Image.open(ICONS/('Prism'+str(i)+'.png'))
        assert icon.size==(512,512) and icon.mode=='RGBA'
        alpha=icon.getchannel('A');x,y,w,h=alpha.getbbox()
        assert min(x,y,512-w,512-h)>10
        assert sum(alpha.histogram()[128:])/512**2>.20
        small=icon.resize((280,280),Image.Resampling.LANCZOS)
        sheet.paste(small,(280*((i-1)%4),280*((i-1)//4)),small)
    sheet.save(HERE/'Prismforge.png')
if __name__=='__main__':
    shapecheck()
    if '--icons' in sys.argv:icons()

