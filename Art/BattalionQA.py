"""Portable, dependency-free reimport and pose checks. Always reads exported triangle files."""
from pathlib import Path
from collections import Counter
import sys,math,struct,zlib
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Battalion as sg
from Battalion import HERE,OUT,add,sub,mul,dot,cross,rot,unit,X,Y,Z,sides,pi,tau,radians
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
    return data
from BattalionPose import poses,mapping,asset,spin_euler,SLOT,SCALE,NAMES,LABELS
def files():
    for t in sg.TYPES:
        sg.tint(t)
        for n in range(3):
            tri=sections=0
            for k in SLOT[:3 if n else 7]:
                name=asset(t,n,k)
                rows=read(name)
                c={col for col,*vs in rows}
                mult=1 if k in ('head','torso') else 2
                tri+=len(rows)*mult;sections+=len(c)*mult
                if k==('head' if not n else 'torso'):
                    lamps=[q for q in c if (q[0]>225 and q[1]<65) or(q[2]>220 and q[1]>180 and q[0]<140)]
                    assert len(lamps)==1
                if 'bpy' in sys.modules:
                    import bpy
                    mesh=bpy.data.meshes[name]
                    assert len(mesh.polygons)==len(rows)
                    for poly,(col,*vs) in zip(mesh.polygons,rows):
                        assert mesh.materials[poly.material_index]['srgb']==bytes(col).hex()
                        for j,v in zip(poly.vertices,vs):assert math.dist(v,mesh.vertices[j].co)<.001
            assert tri<=(8500,2600,900)[n] and sections<=(48,18,11)[n]
            print(NAMES[t],LABELS[n],tri,sections)
def rig():
    import bpy
    from BattalionStudio import rig_name
    from mathutils import Vector
    s=bpy.context.scene
    for coll in s.collection.children:coll.hide_viewport=False
    total=0
    for f in range(1,151):
        s.frame_set(f)
        for t in sg.TYPES:
            for n in range(3):
                for k,(p,r,scale,lamp) in enumerate(poses()[t,n,f]):
                    ob=bpy.data.objects[rig_name(t,n,k)]
                    u=Vector((2,7,-17))
                    v=add(p,spin_euler((2,7,-17*scale[2]),r))
                    w=add((-370*n,(sg.TYPES.index(t)-3)*238,85*SCALE[t]),mul(v,SCALE[t]))
                    assert math.dist(w,ob.matrix_world@u)<.001,(t,n,k,f,w,ob.matrix_world@u)
                    if k==(4 if n else 5):assert abs(ob['signal_power']-lamp)<.001
                    total+=1
    print(total,'transforms verified')
if __name__=='__main__':
    files()
    if 'bpy' in sys.modules:rig()
