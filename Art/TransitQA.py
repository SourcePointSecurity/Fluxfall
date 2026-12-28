"""Portable, dependency-free reimport and pose checks. Always reads exported triangle files."""
from pathlib import Path
from collections import Counter
import sys,math,struct,zlib
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Transit as sg
from Transit import HERE,OUT,add,sub,mul,dot,cross,rot,unit,X,Y,Z,sides,pi,tau,radians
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

from TransitStage import position,path,PITCH,CARS
LIMITS={'engine':(725,205,425,6240,1720),'wagon':(450,196,380,3200,990),'stop':(90,65,285,1450,360)}
def geometry():
    sg.build()
    for low in (False,True):
        for name,(mx,my,mz,hi,lo) in LIMITS.items():
            key='relay_'+name+('_lo' if low else '')
            mesh=read(key)
            verts={p for c,*face in mesh for p in face}
            assert all(abs(x)<=mx and abs(y)<=my and 0<=z<=mz for x,y,z in verts)
            assert min(z for x,y,z in verts)==0 and max(z for x,y,z in verts)==mz
            assert min(x for x,y,z in verts)==-mx and max(x for x,y,z in verts)==mx
            if not low:assert max(abs(y) for x,y,z in verts)==my
            assert len(mesh)<=(lo if low else hi)
            colors={c for c,*_ in mesh}
            assert {255,254,253}<={c[0] for c in colors} and len(colors)<=9
            if name!='stop':
                for s in sides:
                    assert any(max(z for x,y,z in face)==0 and
                        min(y for x,y,z in face)<130*s<max(y for x,y,z in face)
                        for c,*face in mesh)
            if 'bpy' not in sys.modules:continue
            import bpy
            m=bpy.data.meshes[key]
            assert len(mesh)==len(m.polygons)
            for (c,a,b,d),poly in zip(mesh,m.polygons):
                assert c==tuple(m.materials[poly.material_index]['rgb'])
                for v,p in zip(poly.vertices,(a,b,d)):
                    assert math.dist(p,m.vertices[v].co)<.001,(key,v,p,m.vertices[v].co)
def clearance():
    def corner(p,r,d,b):
        return [add(p,rot((d*u,b*v,0),2,r)) for u in sides for v in sides]
    def gap(a,b,axis):
        return min(dot(v,axis) for v in a)-max(dot(v,axis) for v in b)
    gap_rail=10000;gap_train=10000;gap_platform=10000
    for f in range(180*4+1):
        x=position(1+f*.25)
        prev=None
        for k,t in enumerate(PITCH):
            p,r=path(x-t)
            d,b=(725,205) if not k else (450,196)
            box=corner(p,r,d,b)
            if prev:
                axis=unit(sub(p0,p))
                gap_train=min(gap_train,gap(prev,box,axis))
                assert abs(r-r0)<=radians(25)
            if min(v[0] for v in box)<745 and max(v[0] for v in box)>-745:
                gap_platform=min(gap_platform,min(v[1]+240 for v in box))
            prev,p0,r0=box,p,r
    # Deliberately adversarial: full 25 degree mismatch, all curvature on
    # either side of the center chord. Arc length is converted to chord length.
    for k,(d,e) in enumerate(((725,205),(450,196))):
        t=radians(25)
        chord=(PITCH[k+1]-PITCH[k])*2*math.sin(t*.5)/t
        for j in range(101):
            a=t*j/100
            fwd=corner((chord,0,0),a,d,e)
            aft=corner((0,0,0),a-t,450,196)
            gap_rail=min(gap_rail,gap(fwd,aft,X))
    print('Bounding separation, route / platform / 25 deg',*(round(v,2) for v in (gap_train,gap_platform,gap_rail)))
    assert min(gap_train,gap_rail)>90 and gap_platform>0
    assert all(position(f)==82 for f in range(76,107))
def rig():
    import bpy
    s=bpy.context.scene
    assert s.render.threads==1 and s.render.fps==30
    for i,l in enumerate(sg.lines):
        for k in range(CARS[i]):
            ob=bpy.data.objects[l+' '+str(k)]
            assert len(ob.vertex_groups)>9
            for mat,slot in zip(ob.data.materials,ob.material_slots):
                m=next(n for n,c in sg.palette.items() if c==bytes(list(mat['rgb'])).hex())
                assert slot.material['swatch']==sg.colors(l)[m]
    for f in range(1,182):
        s.frame_set(f)
        for i,l in enumerate(sg.lines):
            for k in range(CARS[i]):
                ob=bpy.data.objects[l+' '+str(k)]
                p,r=path(position(f)-PITCH[k])
                assert math.dist(ob.matrix_world.translation,add(p,(0,i*2950,0)))<.002
                assert abs(ob.rotation_euler[2]-r)<.00001
                if f==91 and not k:
                    assert abs(ob.location.x-82)<.0001
    print('Blender topology, color masks and 1,448 sampled vehicle transforms verified.')
if __name__=='__main__':
    geometry()
    clearance()
    if 'bpy' in sys.modules:rig()
