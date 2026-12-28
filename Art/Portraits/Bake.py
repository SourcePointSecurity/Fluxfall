"""Bake the actual portable motion samples onto Blender's rigid joints."""
from math import radians
from mathutils import Euler,Vector
def bake(scene,here,k,joints):
 scene.frame_start=1;scene.frame_end=181;scene.render.fps=30
 raw=(here/'takes.txt').read_text().splitlines()
 for i,bone in enumerate(joints):
  if i==0:continue
  start=bone.location.copy();bone.rotation_mode='XYZ'
  for f in range(1,182,2):
   p,y,r,z=map(float,raw[k*722+f-1].split()[3+4*i:7+4*i])
   bone.rotation_euler=Euler((-radians(r),-radians(p),radians(y)),'XYZ')
   bone.location=start+Vector((0.,0.,z))
   bone.keyframe_insert(data_path='rotation_euler',frame=f)
   bone.keyframe_insert(data_path='location',frame=f)
  bone.animation_data.action.name=bone.name+' | On deck'

