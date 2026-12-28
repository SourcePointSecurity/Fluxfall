from Moonwell import *
import zlib
from functools import lru_cache
root=next(d for d in HERE.parents if (d/'Content/Models/wolf_head.tri').exists())
@lru_cache(None)
def samples():
    clip={}
    for row in zlib.decompress((HERE/'MoonSamples.z').read_bytes()).splitlines():
        t,f,k,*d=map(float,row.split())
        pose=clip.setdefault((int(t),int(f)),[])
        assert len(pose)==int(k)
        pose.append((tuple(d[:3]),tuple(d[3:6]),d[6],tuple(d[7:])))
    return clip
def apply(j,p):
    xyz,(pitch,yaw,roll),sz,witness=j
    q=(p[0],p[1],p[2]*sz)
    return add(xyz,rot(rot(rot(q,0,-radians(roll)),1,-radians(pitch)),2,radians(yaw)))
@lru_cache(48)
def data(n):
    source=OUT if n.startswith('moon_') else root/'Content/Models'
    rows=[]
    for line in (source/(n+'.tri')).read_text().splitlines():
        fields=line.split()
        c=tuple(map(int,fields[:3]))
        rows.append((c,*(tuple(map(float,fields[k:k+3])) for k in [3,9,6])))
    return rows
def view(t,frame=1,low=False):
    if t<0:
        for n,p in zip(('body','head','fore','fore','hind','hind','tail'),[(0,0,66),(41,0,78),(33,-14,66),(33,14,66),(-34,-14,66),(-34,14,66),(-46,0,73)]):
            for c,a,b,d in data('wolf_'+n):yield c,add(a,p),add(b,p),add(d,p)
        return
    paint=colors(t,True)
    lamp={tuple(bytes.fromhex(colors(t)[v])):tuple(bytes.fromhex(paint[v])) for v in ('eye','rune')}
    for k in folded if low else range(21):
        j=samples()[t,frame][k]
        for c,a,b,d in data(filename(t,k,low)):yield lamp.get(c,c),apply(j,a),apply(j,b),apply(j,d)
if __name__=='__main__':
    sys.path.insert(0,str(root/'Art'))
    import HighlineReview as hr
    hr.HERE=HERE
    s=hr.Sheet(3,4,376,308)
    for i in range(-1,3):
        for j,(f,v) in enumerate([(1,(-.54,1,-.18)),(110,(-1,.27,-.08)),(57,(.39,1,-.19))]):
            s.view(3*(i+1)+j,view(i,f),look=v,origin=(0,0,71),scale=1.82)
    s.save('MoonStudy')
