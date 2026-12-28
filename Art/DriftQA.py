"""Portable, dependency-free reimport and pose checks. Always reads exported triangle files."""
from pathlib import Path
from collections import Counter
import sys,math,struct,zlib
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Drift as sg
from Drift import HERE,OUT,add,sub,mul,dot,cross,rot,unit,X,Y,Z,sides,pi,tau,radians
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

if __name__=='__main__':
    limits={'skiff':(1000,280,-113,113),'robot':(235,175,0,345),'bell':(168,168,-310,0),'chart':(220,132,0,292)}
    for name,(mx,my,low,high) in limits.items():
        key='drift_'+name
        mesh=read(key)
        points=[v for c,*tri in mesh for v in tri]
        print([(round(min(k),1),round(max(k),1)) for k in zip(*points)])
        assert all(abs(x)<=mx and abs(y)<=my and low<=z<=high for x,y,z in points)
        if name=='bell':assert max(math.hypot(x,y) for x,y,z in points)<=168
        assert any(c[0]==255 for c,*_ in mesh)
        assert len(set(c for c,*_ in mesh))<=9
        assert 1200<=len(mesh)<=2100
        if 'bpy' in sys.modules:
            import bpy
            base=bpy.data.objects[key]
            assert sum(sum(len(p.vertices)-2 for p in child.data.polygons) for child in base.children)==len(mesh)
            assert all(tuple(child.location)==(0,0,0) for child in base.children)
            assert bpy.context.scene.render.threads==1
            obs=Counter()
            for child in base.children:
                color=tuple(child.data.materials[0]['rgb'])
                for face in child.data.polygons:obs[color]+=len(face.vertices)-2
            assert obs==Counter(c for c,*tri in mesh)
            print('Scene pivots and per-material geometry match',key)

