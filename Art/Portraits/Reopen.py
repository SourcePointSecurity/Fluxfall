from pathlib import Path
import bpy,sys,json
here=Path(__file__).resolve().parent;sys.path.insert(0,str(here));sys.dont_write_bytecode=True
from Assign import *
from mathutils import Vector
bpy.ops.wm.open_mainfile(filepath=str(here/'Portraits.blend'),load_ui=False,use_scripts=False)
scene=bpy.context.scene
stats=json.loads((here/'counts.json').read_text())
assert len(bpy.data.actions)==60 and len(bpy.data.meshes)==72
worst=0
for k,h in enumerate(names):
 for n,s in enumerate(parts):
  label='deck_'+h+'_'+s;ob=bpy.data.objects[label]
  assert len(ob.data.polygons)==stats[h][n][1]
  assert ob.parent.name==h+'.'+s+'.pivot'
  with open(here.parents[1]/'Content/Models'/(label+'.tri')) as file:
   for face,row in zip(ob.data.polygons,file,strict=True):
    line=row.split()
    assert tuple(map(int,line[:3]))==tuple(ob.data.materials[face.material_index]['rgb'])
    for i,j in enumerate((0,2,1)):
     dist=(ob.data.vertices[face.vertices[j]].co-Vector(list(map(float,line[3+i*3:6+i*3])))).length
     worst=max(worst,dist)
     assert dist<.0001,(h,n,i,dist)
for frame in range(1,182,6):
 scene.frame_set(frame)
 for k,h in enumerate(names):
  for i,s in enumerate(parts):
   ob=bpy.data.objects['deck_'+h+'_'+s]
   assert abs(ob.matrix_world.to_3x3().determinant()-1)<.00001
print('PASS Blender 72 parts / 60 actions. Max triangle vertex deviation in cm',worst)
