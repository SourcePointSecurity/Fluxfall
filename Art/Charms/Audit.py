"""Offline validation of the actual text files and every sampled Blender pose."""
import json,csv,hashlib,math
from pathlib import Path
from collections import Counter
root=Path(__file__).resolve().parent
models=root.parents[1]/'Content/Models'
qa=root/'Checks'
manifest=json.loads((qa/'Manifest.json').read_text())
assert len(manifest)==29 and len(list(models.glob('beacon_foxfire_*.tri')))+len(list(models.glob('beacon_peal_*.tri')))==29
points={}
def sub(a,b):return (a[0]-b[0],a[1]-b[1],a[2]-b[2])
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def dot(a,b):return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]
def describe(name,rows):
    n=sum(m['triangles'] for m in rows)
    b=sum(m['bytes'] for m in rows)
    print(f'{name}   {len(rows)} parts, {n:,} triangles, {sum(m["sections"] for m in rows)} sections, {b:,} bytes')
for key in ('foxfire','peal'):
    describe(key,[m for m in manifest if m['name'].startswith(key)])
for part in manifest:
    name=part['name']
    data=(models/('beacon_'+name+'.tri')).read_bytes()
    assert len(data)<8*1024**2 and hashlib.sha256(data).hexdigest()==part['sha256']
    assert len(data.splitlines())==part['triangles']<100000 and b'\r' not in data
    pts=set();colours=set();edge=Counter();volume=0
    for line in data.splitlines():
        row=line.split()
        assert len(row)==12
        rgb=tuple(map(int,row[:3]))
        assert all(0<=i<=255 for i in rgb)
        colours.add(rgb)
        a,c,b=[tuple(map(float,row[i:i+3])) for i in (3,6,9)]
        assert all(math.isfinite(x) and abs(x)<128 for p in (a,b,c) for x in p)
        n=cross(sub(b,a),sub(c,a))
        assert dot(n,n)>1.e-8,(name,line)
        volume+=dot(a,n)/6
        pts.update((a,b,c))
        for x,y in [(a,b),(b,c),(c,a)]:
            edge[min(x,y),max(x,y)]+=1 if x<y else -1
    assert volume>0 and not any(edge.values()),(name,volume)
    assert len(colours)==part['sections']
    points[name]=pts
def ext(a=1.e12):return [a,a,a,-a,-a,-a,0]
def bounds(label,row):
    print(label, ' '.join(f'{a:.3f}' for a in row))
def merge(b,lo,hi,r):
    for i in range(3):
        b[i]=min(b[i],lo[i]);b[i+3]=max(b[i+3],hi[i])
    b[6]=max(b[6],math.sqrt(r))
box={p:ext() for p in ('foxfire','peal')}
start={p:ext() for p in ('foxfire','peal')}
seen=set()
gap=float('inf')
# Upper envelope of the turned bell and raised settings at each height.
# Include 0.1 cm for the raised rim. Test the articulated chimes in cup space.
shell=[(.48,1.74),(-.5,2.83),(-1.3,3.42),(-2.2,3.75),(-2.8,3.88),
       (-3.54,3.76),(-5.31,4.09),(-6.92,4.53),(-8.46,4.99),
       (-9.85,5.42),(-10.3,5.82),(-11.3,5.82)]
def profile(z):
    for (a,u),(b,v) in zip(shell,shell[1:]):
        if b<=z<=a:return u+(v-u)*(z-a)/(b-a)
    return 0
with (qa/'Poses.csv').open(newline='') as f:
    for row in csv.DictReader(f):
        k=int(row['frame']);name=row['part'];key=name.split('_')[0];seen.add((k,name))
        u,v,w,rx,ry,rz,s=(float(row[a]) for a in ('x','y','z','rx','ry','rz','scale'))
        a,b,c,d,e,f=math.cos(rx),math.sin(rx),math.cos(ry),math.sin(ry),math.cos(rz),math.sin(rz)
        m1,m2,m3=s*e*c,s*(e*d*b-f*a),s*(e*d*a+f*b)
        n1,n2,n3=s*f*c,s*(f*d*b+e*a),s*(f*d*a-e*b)
        p1,p2,p3=-s*d,s*c*b,s*c*a
        pts=[(m1*x+m2*y+m3*z+u,n1*x+n2*y+n3*z+v,p1*x+p2*y+p3*z+w) for x,y,z in points[name]]
        if name=='peal_cup':
            cup=k,u,v,w,a,b,e,f
            assert ry==0
        if name.startswith('peal_note'):
            frame,ux,uy,uz,co,si,cz,sz=cup
            assert frame==k
            for px,py,pz in pts:
                px-=ux;py-=uy;pz-=uz
                qx=cz*px+sz*py
                qy=-sz*px+cz*py
                qz=-si*qy+co*pz
                qy=co*qy+si*pz
                gap=min(gap,math.hypot(qx,qy)-profile(qz))
        lo=tuple(map(min,zip(*pts)));hi=tuple(map(max,zip(*pts)))
        r=max(x*x+y*y for x,y,z in pts) if key=='peal' else 0
        merge(box[key],lo,hi,r)
        if k==1:merge(start[key],lo,hi,r)
assert len(seen)==29*253
print('Bounds in cm   min X Y Z   max X Y Z   horizontal radius for bell only')
for p in box:
    bounds(p+' rest ',start[p]);bounds(p+' cycle',box[p])
f=box['foxfire'];b=box['peal']
assert f[2]>=-.001 and f[1]>-30 and f[4]<30 and f[5]<93 and f[0]>-91 and f[3]<66
assert -7.5<b[0] and b[3]<7.5 and -14<b[2] and b[5]<14 and b[6]<=11
print(f'Minimum sampled chime-to-cup clearance {gap:.3f} cm')
assert gap>.04
print('PASS   Bounds matched gameplay sockets. All text sections, signed normals, closed edges, hashes and poses verified.')
