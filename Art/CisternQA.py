"""Portable disk audit using Python 3.11+ and Pillow. Run after exporting the .tri set."""
import sys,re
sys.dont_write_bytecode=True
from Cistern import *
from PIL import Image
def doorway(tri,y=245,z=315):
    # Clip projected face to the forbidden passage one boundary at a time.
    v=list(tri)
    for axis,s,d in ((1,1,y),(1,-1,y),(2,1,z)):
        w=[]
        for a,b in zip(v,v[1:]+v[:1]):
            da=d-s*a[axis];db=d-s*b[axis]
            if da>=0:w.append(a)
            if (da>=0)!=(db>=0):w.append(add(a,mul(sub(b,a),da/(da-db))))
        v=w
    return not v
def audit():
    build()
    variants=['base','rotor','base_lo','rotor_lo','console','valve','portal','facade','rib','rail','endpost']+['story'+str(j) for j in range(5)]
    assert set(models)=={filename(i,k)for i in range(2)for k in variants}
    count={};total=0
    for n,prims in models.items():
        path=OUT/(n+'.tri')
        i=themeof(n)
        k=n.split('_')[2]
        size=path.stat().st_size;total+=size
        assert 0<size<=1024*1024
        disk=path.read_text('ascii').splitlines()
        assert 0<len(disk)<=9300 and len(disk)<= dict(base=9300,rotor=9300,console=2000,valve=680,rail=240,rib=1550,endpost=280,portal=2600,facade=2750).get(k,1900),n
        count[n]=len(disk)
        used=set();cue=[]
        for t,(m,a,b,c) in zip(disk,tris(prims),strict=True):
            assert re.fullmatch(r'(?:\d{1,3} ){3}(?:-?\d{1,4}(?:\.\d{1,3})? ){8}-?\d{1,4}(?:\.\d{1,3})?',t)
            col=t.split()
            assert bytes(map(int,col[:3])).hex()==colors(i)[m]
            assert int(col[0])<255 or m in ('key','lit')
            used.add(m)
            v=tuple(map(float,col[3:]))
            assert max(abs(p-q) for p,q in zip(v,a+b+c))<.000501
            pts=v[:3],v[3:6],v[6:]
            q=cross(sub(pts[2],pts[0]),sub(pts[1],pts[0]))
            assert dot(q,q)>1e-9
            if k=='portal':assert doorway(pts),(n,t)
            if k=='rib':assert doorway(pts,449.999,290) and doorway(pts,245,349.999),(n,t)
            if m=='key':cue+=list(pts)
            for x,y,z in pts:
                if k=='valve':
                    assert -6<=x<=25 and hypot(y,z)<=28.0006,(n,t)
                    continue
                assert z>=0,(n,t)
                if k in ('base','rotor'):
                    assert hypot(x,y)<=340 and z<=dict(base=469,rotor=470)[k],(n,t)
                else:
                    dx,dy,dz={'facade':(95,320,540),'portal':(85,340,410),'console':(50,50,135),'rail':(8,128,88),'rib':(44,512,448),'endpost':(18,18,127)}.get(k,(86,255,300))
                    assert abs(x)<=dx and abs(y)<=dy and z<=dz,(n,t)
                    if k not in ('console','rail','rib','endpost'):assert x>=0
        assert len(used)<=9
        assert bool(cue)==(k=='console')
        if cue:assert min(p[1]for p in cue)<-30 and max(p[1]for p in cue)>30
    for i in range(2):
        near,far=(sum(count[filename(i,k,t)] for k in ('base','rotor'))for t in (False,True))
        assert near<=14000 and far<=1700
        print(names[i],near,far,*(count[filename(i,k)] for k in variants[4:]))
    print(len(models),'files',sum(count.values()),'triangles',total,'bytes')
if __name__=='__main__':audit()

