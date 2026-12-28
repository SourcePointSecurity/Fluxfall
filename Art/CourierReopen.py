from pathlib import Path
import bpy,hashlib
here=Path(__file__).resolve().parent
asset=here.parent/'Content/Models/courier_mag.tri'
bpy.ops.wm.open_mainfile(filepath=str(here/'Courier.blend'),load_ui=False,use_scripts=False)
def srgb(c):return round(255*(12.92*c if c<.0031308 else 1.055*(c**(1/2.4))-.055))
lines=[]
for obj in bpy.data.objects:
 mesh=obj.data
 assert obj.type=='MESH' and obj.matrix_world.is_identity
 color=tuple(map(srgb,mesh.materials[0].diffuse_color[:3]))
 mesh.calc_loop_triangles()
 for tri in mesh.loop_triangles:
  i,k,j=tri.vertices
  lines.append('%d %d %d '%color+' '.join('%.4f'%c for p in (i,j,k) for c in mesh.vertices[p].co))
actual=asset.read_text().splitlines()
assert len(set(actual))==len(lines)==1452
assert sorted(lines)==sorted(actual)
unique=set()
for row in actual:
 pts=[tuple(map(float,row.split()[i:i+3])) for i in (3,6,9)]
 assert len(set(pts))==3
 key=tuple(sorted(pts));assert key not in unique;unique.add(key)
print('PASS saved Blender assembly matches all oriented faces',len(lines),hashlib.sha256(asset.read_bytes()).hexdigest()[:12])
