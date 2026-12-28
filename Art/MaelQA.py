from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
from MaelPose import *
from collections import Counter
from math import dist
def geometry():
    build()
    for i in (0,1):
        total=0;sections=0;fallback=0
        for name in sorted(set(layout[i])):
            key=filename(i,name)
            p=OUT/(key+'.tri')
            c,v=source(key)
            assert len(c)<9300 and p.stat().st_size<1024**2
            assert np.isfinite(v).all() and np.abs(v).max()<=1024
            expected=[(m,[a,d,b])for m,a,b,d in tris(models[key])]
            assert len(expected)==len(c)
            assert np.abs(v-np.array([x[1]for x in expected])).max()<.000501
            assert np.array_equal(c,np.array([list(bytes.fromhex(colors(i)[m]))for m,q in expected]))
            base={bytes(q).hex()for q in c}
            assert ('ff355c'in base)==(name in ('skull','heart','pilot','turbine','siphon'))
            assert len(base)<=10
            assert all(not h.startswith('ff')or h in ('ff355c','fff0ff')for h in base)
            a,b,d=np.moveaxis(v,1,0)
            n=np.cross(b-a,d-a)
            assert np.linalg.norm(n,axis=1).min()>.0001
            assert (a*n).sum()>0
            edges=Counter();seen=set()
            for q in v.tolist():
                f=tuple(map(tuple,q));e=tuple(sorted(f));assert e not in seen,(name,e)
                seen.add(e);edges.update((f[j-1],w)for j,w in enumerate(f))
            assert all(k==edges[v,u]for(u,v),k in edges.items())
            count=layout[i].count(name)
            total+=len(c)*count;sections+=count*(1+int('ff355c'in base));fallback+=count*len(base)
            if 'bpy'in sys.modules:
                import bpy
                mesh=bpy.data.meshes[key]
                assert len(mesh.polygons)==len(c)
                for q,m,f in zip(v,c,mesh.polygons):
                    assert bytes(m)==bytes(list(mesh.materials[f.material_index]['export_rgb']))
                    assert max(dist(mesh.vertices[j].co,x)for j,x in zip(f.vertices,q))<.001
        print(names[i],total,sections,fallback)
        assert total<=34000 and sections<=44 and fallback<=300
def keys():
    import bpy
    from mathutils import Vector
    peak=0;num=0
    for f in range(1,241):
        bpy.context.scene.frame_set(f)
        for i in (0,1):
            for k,(p,a,size) in enumerate(frames()[i,f]):
                ob=bpy.data.objects['%d_%02d_%s'%(i,k,layout[i][k])]
                test=(19.5,4.9,-8)
                q=(np.asarray(test)@matrix(a,size))+np.asarray(p)
                error=dist(q,ob.matrix_local@Vector(test))
                peak=max(peak,error);num+=1
                assert error<.001,(i,k,f,error)
    print(num,'transforms, worst',peak)
if __name__=='__main__':
    geometry()
    if 'bpy'in sys.modules:keys()

