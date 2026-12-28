"""Portable rig and manifest checks. Original gallery uses camera projections of the deployed assets."""
from MoonStudy import *
from GalleriaPlanes import check
from PIL import Image,ImageDraw,ImageFont
import re
def inspect():
    build()
    ui=(HERE.parent/'Source/Flux/MoonParts.inl').read_text()
    for t in range(3):
        c=colors(t)
        for tier in (False,True):
            count=0;signals=0
            for k in folded if tier else range(21):
                name=filename(t,k,tier)
                p=OUT/(name+'.tri')
                assert p.stat().st_size<=1024*1024
                rows=data(name)
                assert '{TEXT("'+name+'"),'+str(len(rows))+'}' in ui
                assert 0<len(rows)<9300 and len(rows)==len(list(tris(models[name])))
                assert not check(models[name])
                seen=set();tags=set()
                for rgb,a,b,d in rows:
                    q=bytes(rgb).hex();tags.add(q);assert q in c.values()
                    assert all(abs(v)<=100 for v in a+b+d)
                    assert rgb[0]!=255 or q in ('fff0ff','ff355c')
                    sig=tuple(sorted([a,b,d]))
                    assert sig not in seen,(name,sig)
                    seen.add(sig)
                    n=cross(sub(b,a),sub(d,a))
                    assert dot(n,n)>1.e-9
                    n=unit(n);u=unit(cross(X if abs(n[2])>.97 else Z,n));w=cross(n,u)
                    assert abs(dot(n,u))+abs(dot(w,n))+abs(dot(u,w))<1.e-7
                    for p0 in (a,b,d):assert max(abs(dot(p0,w)),abs(dot(p0,u)))/150<1
                assert ('ff355c' in tags)==(k==3)
                if k==1:assert 'fff0ff' in tags
                count+=len(rows);signals+=int('ff355c' in tags)
            assert signals==1 and count<(2200 if tier else 10500)
            print(names[t],'far' if tier else 'near',count,'triangles')
        pic=Image.open(OUT.parent/'Portraits'/('Moonwell%d.png'%t))
        assert pic.size==(512,512) and pic.mode=='RGBA'
        x,y,r,h=pic.getbbox();print('RGBA',x,y,r,h)
        assert min(x,y,512-r,512-h)>10
    assert len(samples())==540
    error=0
    for pose in samples().values():
        assert len(pose)==21
        for j in pose:error=max(error,max(map(abs,sub(apply(j,(1,2,3)),j[3]))))
    assert error<.0001
    print('PASS orthogonal tangent checks and Python witness drift',error)
def compare():
    sys.path.insert(0,str(root/'Art'))
    import HighlineReview as hr
    hr.HERE=HERE
    s=hr.Sheet(3,3,328,224)
    for i in range(3):
        for j,(d,l) in enumerate(((680,False),(1550,False),(1550,True))):
            eye=(d*.6,-d*.8,166)
            angle=math.degrees(2*math.atan(328/1920*math.tan(math.radians(47))))
            s.view(i*3+j,view(i,47,l),look=sub((0,0,74),eye),origin=eye,fov=angle)
    s.save('MoonDistance')
if __name__=='__main__':inspect();compare()
