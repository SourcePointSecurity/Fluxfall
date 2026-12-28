"""Blender 5.3, single threaded. Generate the Courier's removable arc cassette.
+X toward muzzle, +Z up, receiver-relative centimeters. No real firearm internals.
"""
from pathlib import Path
import bpy,bmesh,math
from mathutils import Matrix,Vector
from mathutils.bvhtree import BVHTree
from itertools import combinations
here=Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
bpy.context.scene.unit_settings.system='METRIC'
bpy.context.scene.unit_settings.scale_length=.01
colors=dict(shadow='0B111A',shell='374658',gray='607183',steel='A9B7BF',warm='FFB739',ice='37FAFF',rubber='171F2A')
palette={k:tuple(bytes.fromhex(v)) for k,v in colors.items()}
materials={}
for tag,c in palette.items():
 m=bpy.data.materials.new(tag)
 m.diffuse_color=tuple(((v/255+.055)/1.055)**2.4 if v>10 else v/(255*12.92) for v in c)+(1.,)
 m.metallic=.1 if tag=='rubber' else .65
 m.roughness=.34
 materials[tag]=m
base=Matrix.Translation((-4.6,0,-11.6))@Matrix.Rotation(math.radians(-10),4,'Y')@Matrix.Translation((0,0,-.85))
tree=[]
out=[]
def part(label,tag,x,y,z,w,h,d,r):
 bm=bmesh.new()
 bmesh.ops.create_cube(bm,size=1.)
 for v in bm.verts:v.co=Vector((v.co.x*w,v.co.y*h,v.co.z*d))
 if r:bmesh.ops.bevel(bm,geom=list(bm.edges),offset=r,segments=1,affect='EDGES',profile=.5)
 bm.transform(base@Matrix.Translation((x,y,z)))
 bm.normal_update()
 mesh=bpy.data.meshes.new(label)
 bm.to_mesh(mesh);bm.free()
 assert not mesh.validate()
 obj=bpy.data.objects.new(label,mesh)
 bpy.context.collection.objects.link(obj);obj.data.materials.append(materials[tag])
 mesh.calc_loop_triangles()
 pts=[v.co for v in mesh.vertices]
 polys=[t.vertices[:] for t in mesh.loop_triangles]
 tree.append(BVHTree.FromPolygons(pts,polys,all_triangles=True))
 for i,j,k in polys:
  out.append('%d %d %d '%palette[tag]+' '.join('%.4f'%v for p in (i,k,j) for v in pts[p]))
part('Heel coupler','shadow',0,0,-.16,4.72,3.70,.68,.12)
part('Bus strip','steel',0,0,-.55,4.37,3.39,.36,.055)
part('Four-cell stack','shell',0,0,-2.56,4.87,3.74,3.90,.28)
part('Impact skirt','rubber',0,0,-4.76,5.00,4.01,.85,.16)
part('Collector','gray',0,0,-5.22,4.60,3.74,.34,.09)
part('Bar code recess','shadow',0,0,-5.42,3.66,2.48,.12,.03)
for j in range(5):
 part('Dispatch mark','warm' if j==0 else 'steel',-1.30+j*.61,0,-5.50,.18 if j else .49,1.71,.09,.02)
for side in (-1,1):
 part('Load track','shadow',0,side*1.87,-2.58,3.34,.19,2.93,.08)
 part('ID band','warm',-.93,side*1.985,-2.58,.59,.12,2.44,.05)
 for j in range(3):
  part('Charge well','ice' if j==0 else 'gray',.46,side*1.975,-1.90-.68*j,1.32,.11,.33,.04)
 part('Rear spine','shadow',2.45*side,0,-2.5,.22,2.78,2.89,.09)
 for j in range(4):
  part('Rib','gray',2.57*side,0,-1.52-.63*j,.16,2.37,.22,.045)
 part('Pull tab','warm',0,side*2.029,-4.763,2.82,.106,.28,.04)
seen={0}
while True:
 linked={j for j in range(len(tree)) if j not in seen and any(tree[j].overlap(tree[i]) for i in seen)}
 if not linked:break
 seen.update(linked)
assert len(seen)==len(tree),(len(seen),len(tree),[list(bpy.context.collection.objects)[i].name for i in range(len(tree)) if i not in seen])
dest=here.parent/'Content'/'Models'
dest.mkdir(parents=True,exist_ok=True)
(dest/'courier_mag.tri').write_bytes(('\n'.join(out)+'\n').encode())
bpy.ops.wm.save_as_mainfile(filepath=str(here/'Courier.blend'),compress=True)
print('Courier PASS linked components',len(seen),'triangles',len(out),'colors',len(palette))
