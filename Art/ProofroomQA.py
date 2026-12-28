"""Portable, dependency-free reimport and pose checks. Always reads exported triangle files."""
from pathlib import Path
from collections import Counter
import sys,math,struct,zlib
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Proofroom as sg
from Proofroom import HERE,OUT,add,sub,mul,dot,cross,rot,unit,X,Y,Z,sides,pi,tau,radians
def read(name):
    data=[]
    edges=Counter()
    faces=set()
    volume=0
    colors=set()
    for i,line in enumerate((OUT/(name+'.tri')).read_text().splitlines(),1):
        parts=line.split()
        assert len(parts)==12,(name,i)
        c=tuple(map(int,parts[:3]))
        assert bytes(c).hex() in sg.palette.values()
        colors.add(c)
        a,b,d=[tuple(map(float,parts[j:j+3])) for j in (3,9,6)]
        assert all(math.isfinite(n) for n in a+b+d)
        n=cross(sub(b,a),sub(d,a))
        assert dot(n,n)>1e-9,(name,i,n)
        face=tuple(sorted((a,b,d)))
        assert face not in faces,(name,i,face)
        faces.add(face)
        edges.update([(a,b),(b,d),(d,a)])
        volume+=dot(n,a)
        data.append((c,a,b,d))
    assert volume>0
    assert all(edges[a,b]==edges[b,a] for a,b in edges)
    print(name,len(data),'triangles',len(colors),'sections')
    return data
def facing_x(a,b,d,y,z):
    # Barycentric intersection on the YZ plane measured from the front.
    u,v=sub(b,a),sub(d,a)
    den=u[1]*v[2]-v[1]*u[2]
    if abs(den)<1e-9:return -1000
    s=((y-a[1])*v[2]-(z-a[2])*v[1])/den
    t=((z-a[2])*u[1]-(y-a[1])*u[2])/den
    return a[0]+s*u[0]+t*v[0] if s>=-1e-6 and t>=-1e-6 and s+t<=1.000001 else -1000


if __name__=='__main__':
    keys=['base','chest','head','arm','arm','wheel','gauge']
    geom={k:read('proof_'+k) for k in sorted(set(keys))}
    for key in ('wheel','gauge'):
        coords=[v for c,*tri in geom[key] for v in tri]
        tags={c for c,*tri in geom[key]}
        assert len(tags)<=9 and len([c for c in tags if c[0]==255])==1
        if key=='wheel':
            assert 3800<=len(geom[key])<=5700
            r=max(math.hypot(x,z) for x,y,z in coords)
            d=max(abs(y) for x,y,z in coords)
            assert r<=630 and d<=122,(r,d)
        else:
            assert 800<=len(geom[key])<=1500
            r=max(math.hypot(y,z) for x,y,z in coords)
            d=max(x for x,y,z in coords)
            assert r<=97 and d<=48 and min(x for x,y,z in coords)>=0
        print(key,'radius',round(r,3),'depth limit',d)
    high=0
    for j in range(131):
        states=list(sg.pose(j/1000))
        for i,v,z in [(1,(0,0,11),78),(1,(23.5,0,44),121),(2,(19.5,0,0),164)]:
            n=i
            while n!=-1:
                key,p,(pitch,yaw,roll),n=states[n]
                v=add(p,rot(rot(v,0,-radians(roll)),1,-radians(pitch)))
            d=math.dist(v,(0,0,z))
            high=max(high,d)
            assert d<(28 if i==2 else 39)
    print('Maximum socket deviation',round(high,3))
    for part in ('head','chest'):
        _,color=max((facing_x(a,b,d,0,0 if part=='head' else 44),c) for c,a,b,d in geom[part])
        assert bytes(color).hex()==sg.palette['fire' if part=='head' else 'ice']
    if 'bpy' in sys.modules:
        import bpy
        s=bpy.context.scene
        pivots=sorted((ob for ob in s.objects if 'slot' in ob),key=lambda p:p['slot'])
        assert len(pivots)==7
        for k,p in zip(keys,pivots):
            assert p['file']=='proof_'+k+'.tri'
            totals=Counter()
            for child in p.children:
                if child.type=='MESH':totals[tuple(child.data.materials[0]['rgb'])]+=len(child.data.polygons)
            assert totals==Counter(c for c,*tri in geom[k])
        assert all(x.parent==pivots[1] for x in pivots[2:5])
        for f in [1,28,31,33,35,38,76,92,150,177,181]:
            s.frame_set(f)
            assert abs(pivots[5].rotation_euler.y+(f-1)*pi/360)<.001
            for ob,(key,p,(pitch,yaw,roll),_) in zip(pivots,sg.pose(((f-1)/60+.55)%1)):
                assert math.dist(ob.rotation_euler,(-radians(roll),-radians(pitch),radians(yaw)))<.0001
        print('Blender rig and wheel motion verified')

