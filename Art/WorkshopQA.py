"""Portable CPU-only QA. The default samples each family. --full traverses all faces."""
from pathlib import Path
from math import sqrt
from itertools import product,islice
import ast,re,sys
HERE=Path(__file__).resolve().parent
ROOT=HERE.parent
from WorkshopTile import verify,TARGET

def sub(a,b):return tuple(i-j for i,j in zip(a,b))
def dot(a,b):return sum(i*j for i,j in zip(a,b))
def cross(a,b):
    x,y,z=a
    i,j,k=b
    return y*k-z*j,z*i-x*k,x*j-y*i
def unit(v):
    m=sqrt(dot(v,v))
    return tuple(i/m for i in v)
def neg(v):return tuple(-i for i in v)
X,Y,Z=(1,0,0),(0,1,0),(0,0,1)
def tangent(n):
    ax,ay,az=map(abs,n)
    u,v=(X,Y) if az>max(ax,ay) else (Y,Z) if ax>ay else (X,Z)
    t=unit(cross(v,n))
    if dot(t,u)<0:t=neg(t)
    b=cross(n,t)
    flip=dot(b,v)<0
    if flip:b=neg(b)
    assert abs(dot(t,n))<1e-8 and abs(dot(t,v))<1e-8
    assert dot(t,u)>.577 and dot(b,v)>.577
    return u,v,t,b,flip

def face(a,b,c):
    e,f=sub(b,a),sub(c,a)
    normal=cross(f,e)
    if dot(normal,normal)<1e-8:return False
    n=unit(normal)
    u,v,t,bit,flip=tangent(n)
    du,dv=dot(e,u),dot(e,v)
    eu,ev=dot(f,u),dot(f,v)
    # Independent inverse-UV Jacobian for reference.
    det=du*ev-eu*dv
    ref=unit(tuple((i*ev-j*dv)/det for i,j in zip(e,f)))
    across=unit(tuple((j*du-i*eu)/det for i,j in zip(e,f)))
    assert dot(ref,t)>.999999 and dot(across,bit)>0
    return True

def check():
    for f in HERE.glob('*.py'):ast.parse(f.read_text('utf-8-sig'))
    src=(ROOT/'Source/Flux/SurfaceFinish.h').read_text(encoding='utf-8-sig')
    names=re.findall(r'TEXT\("(\w+)"\)',(ROOT/'Source/Flux/Finish.h').read_text().split('Models[]={')[1].split('};')[0])
    families=re.findall(r'\{[\d.f]+,-?[\d.f]+,-?\d+\}',src)
    assert len(families)==len(names)==35
    verify(TARGET.read_bytes())
    counts=[0,0]
    for direction in product(range(-2,3),repeat=3):
        if any(direction):counts[int(tangent(unit(direction))[-1])]+=1
    assert counts==[62,62]
    assert not face(X,X,Y)
    frames=0
    rejected=0
    for id_,name in enumerate(names):
        models=ROOT/'Content'/'Models'
        path=models/(name+'_frame.tri')
        with path.open() as stream:
            count=0
            for line in (stream if '--full' in sys.argv else islice(stream,32)):
                coords=tuple(map(float,line.split()[3:]))
                a,b,c=coords[:3],coords[3:6],coords[6:]
                if face(a,b,c):
                    count+=1
                    if '--full' not in sys.argv:
                        mirrored=[(x,-y,z) for x,y,z in (a,b,c)]
                        assert face(*mirrored)
                else:rejected+=1
            assert count>0
            frames+=count
    print(len(names),'families',frames,'nondegenerate triangle frames,',rejected,'fallbacks.')
    print(sum(counts),'signed axes including ties passed. Tile and tangents OK.')
if __name__=='__main__':check()

