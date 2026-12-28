"""Read back and compare the native Blender models and animation tracks."""
import bpy, math, sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
import GardenArt as G
sc=bpy.context.scene
def require(x,why):
    if not x:raise ValueError(why)
require(sc.render.fps==60 and abs(sc.unit_settings.scale_length-.01)<1e-6,'centimeter scale')
kit=G.build()
require(len(kit)==9 and len([o for o in sc.objects if 'export' in o])==9,'missing equipment')
tally=0
error=0
moving=[]
for k,parts in kit.items():
    o=sc.objects[k];m=o.data
    require(o['export']==k+'.tri',k)
    j=q=0
    for label,paint,verts,faces in parts:
        for i,v in enumerate(verts):
            error=max(error,max(abs(a-b) for a,b in zip(m.vertices[j+i].co,v)))
        for ix in faces:
            poly=m.polygons[q]
            require(list(poly.vertices)==[j+i for i in ix],k+' polygon winding')
            require(m.materials[poly.material_index].name.endswith(G.palette(k)[paint]),k+' material')
            tally+=len(ix)-2
            q+=1
        j+=len(verts)
    require(len(m.vertices)==j and len(m.polygons)==q,k+' dangling geometry')
    if o.animation_data and o.animation_data.action:moving.append(o)
require(error<.00002 and tally==14444,'unexpected vertices')
require(len(moving)==7,'missing animation')
for o in moving:
    mats=set()
    for t in range(1,131):
        sc.frame_set(t)
        mat=o.matrix_world
        key=tuple(n for row in mat for n in row)
        require(all(math.isfinite(n) for n in key) and mat.determinant()>0 and min(o.scale)>0,o.name+' inverted pose')
        mats.add(key)
    require(len(mats)>24,o.name+' stalled animation')
require(len([o for o in sc.objects if 'portrait' in o])==2,'portrait rig')
print('Garden source PASS',len(kit),'meshes',tally,'triangles',len(moving)*130,'poses  max error',error,'cm')
