"""Portable, dependency-free reimport and pose checks. Always reads exported triangle files."""
from pathlib import Path
from collections import Counter
import sys,math,struct,zlib
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Fathom as sg
from FathomPose import *
from Fathom import HERE,OUT,add,sub,mul,dot,cross,rot,unit,X,Y,Z,sides,pi,tau,radians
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
    assert all(edges[a,b]==edges[b,a] for a,b in edges),name
    assert len(colors)<=5
    assert [bytes(c).hex() for c in colors if (c[0]>225 and c[1]<65 or c[0]<140 and c[2]>220 and c[1]>180)]==[palette['source']],name
    return data
def check():
    build()
    for s in range(4):
        tint(s)
        verts=[]
        for k in range(4):
            name=key(s,k)
            data=read(name)
            verts.append(set(v for _,*vs in data for v in vs))
            print(name,len(data))
        nearest=10000
        for (school,k,focus,n,fov),state in samples().items():
            if school!=s or k>=2 or not state[0]:continue
            _,p,r,h,_=state
            radius=max(math.sqrt(dot(v,v)) for v in verts[k])*h[0]
            nearest=min(nearest,(-p[1]-radius)/(p[0]+radius)*960/math.tan(radians(fov*.5)))
        print('center clearance at 1920 px',round(nearest,1))
        assert nearest>70
if __name__=='__main__':check()
