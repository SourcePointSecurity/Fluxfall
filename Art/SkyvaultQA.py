"""Portable disk audit using Python 3.11+ and Pillow. Run after exporting the .tri set."""
import sys,re
sys.dont_write_bytecode=True
from Skyvault import *
from PIL import Image
def doorway(tri):
    # Clip projected face to the forbidden passage one boundary at a time.
    v=list(tri)
    for axis,s,d in ((1,1,245),(1,-1,245),(2,1,315)):
        w=[]
        for a,b in zip(v,v[1:]+v[:1]):
            da=d-s*a[axis];db=d-s*b[axis]
            if da>=0:w.append(a)
            if (da>=0)!=(db>=0):w.append(add(a,mul(sub(b,a),da/(da-db))))
        v=w
    return not v
def audit():
    build()
    variants=['base','rotor','base_lo','rotor_lo','console','portal','facade','awning']+['story'+str(j) for j in range(6)]
    assert set(models)=={filename(i,k)for i in range(4)for k in variants}
    count={};total=0
    for n,prims in models.items():
        path=OUT/(n+'.tri')
        i=themeof(n)
        k=n.split('_')[2]
        size=path.stat().st_size;total+=size
        assert 0<size<=1024*1024
        disk=path.read_text('ascii').splitlines()
        assert 0<len(disk)<=9300 and len(disk)<= (9300 if k in ('base','rotor') else 2000),n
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
            if m=='key':cue+=list(pts)
            for x,y,z in pts:
                assert z>=0
                if k in ('base','rotor','console'):
                    assert hypot(x,y)<= (55 if k=='console' else 350) and z<=dict(base=469,rotor=470,console=160)[k],(n,t)
                else:
                    dx,dy,dz={'facade':(95,320,540),'portal':(85,340,410),'awning':(240,340,180)}.get(k,(85,225,295))
                    assert 0<=x<=dx and abs(y)<=dy and z<=dz,(n,t)
        assert len(used)<=9
        assert bool(cue)==(k=='console')
        if cue:
            cue=[p for p in cue if p[2]>90 and p[0]>0]
            assert max(abs((max(q)+min(q))*.5-d) for q,d in zip(zip(*cue),(35,0,123)))<=1
    for i in range(4):
        im=Image.open(OUT.parent/'Portraits'/('Skyvault%d.png'%i))
        assert im.mode=='RGBA' and im.size==(512,512) and im.getchannel('A').getextrema()==(0,255)
        near,far=(sum(count[filename(i,k,t)] for k in ('base','rotor'))for t in (False,True))
        assert near<=10000 and far<=1600
        print(names[i],near,far,*(count[filename(i,k)] for k in variants[4:]))
    print(len(models),'files',sum(count.values()),'triangles',total,'bytes')
if __name__=='__main__':audit()
