"""Portable, dependency-free reimport and pose checks. Always reads exported triangle files."""
from pathlib import Path
from collections import Counter
import sys,math,struct,zlib
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Undertow as sg
from Undertow import HERE,OUT,add,sub,mul,dot,cross,rot,unit,X,Y,Z,sides,pi,tau,radians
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
        assert bytes(c).hex() in sg.colors(sg.themeof(name)).values()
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

def trim(verts,i,sign,limit):
    out=[]
    for k,u in enumerate(verts):
        v=verts[k-1]
        a=sign*u[i]-limit;b=sign*v[i]-limit
        if a*b<0:out.append(add(v,mul(sub(u,v),b/(b-a))))
        if a<=0:out.append(u)
    return out
def validate(name):
    mesh=read(name)
    vertices={v for _,*vs in mesh for v in vs}
    rgb={c for c,*_ in mesh}
    lamp=(255,184,74) if name=='undertow_vent' else (255,250,255)
    assert len(rgb)<=8 and {c for c in rgb if c[0]==255}<= {lamp}
    if 'portal' in name:
        assert all(0<=x<=80 and abs(y)<=310 and 0<=z<=340 for x,y,z in vertices)
        assert lamp in rgb and len(mesh)<=2500
        for c,*tri in mesh:
            residual=trim(trim(trim(tri,2,1,285),1,1,235),1,-1,235)
            assert not residual,(name,tri,residual)
    elif 'vent' in name:
        assert all(math.hypot(x,y)<=42 and 0<=z<=128 for x,y,z in vertices)
        assert lamp in rgb and len(mesh)<=650
    else:
        assert all(math.hypot(x,y)<=300 for x,y,z in vertices)
        if 'rotor' in name:
            # Invariant under any yaw around +Z, including asymmetric off-axis masses.
            assert all(4.24<=v[2]<=270 for v in vertices)
            assert lamp in rgb
        else:
            assert all(0<=v[2]<=384 for v in vertices)
            assert min(v[2] for v in vertices)==0
            for c,*tri in mesh:
                assert all(math.hypot(x,y)<=226 for x,y,z in trim(tri,2,1,84)),(name,tri)
    return len(mesh)
def run():
    sg.build()
    assert len(sg.models)==21
    stats={k:validate(k) for k in sg.models}
    for i,n in enumerate(sg.names):
        for lo in (False,True):
            total=sum(stats[sg.filename(i,slot,lo)] for slot in ('base','rotor'))
            assert (850<=total<=1250 if lo else 6000<=total<=8000),(n,lo,total)
            print(n,'far' if lo else 'near',total)
    print('PASS | closed parts, no duplicates, budgets, passage, envelopes, swept cap/stand clearance')
if __name__=='__main__':run()
