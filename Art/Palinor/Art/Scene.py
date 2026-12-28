"""Blender assembly and inspection scene generated from the actual runtime triangle files and MSVC native poses."""
import bpy,csv,re
from pathlib import Path
from math import radians
from mathutils import Vector
H=Path(__file__).resolve().parents[1]
names=re.findall('"(keeper_[^"]+)"',(H/'Source/Flux/KeeperParts.h').read_text())
bpy.ops.wm.read_factory_settings(use_empty=True)
s=bpy.context.scene
s.name='Palinor  •  deck light study'
s.unit_settings.system='METRIC'
s.unit_settings.scale_length=.01
s.world=bpy.data.worlds.new('Overcast')
s.world.use_nodes=True
s.world.node_tree.nodes.get('Background').inputs[0].default_value=(.036,.08,.117,1.)
s.world.node_tree.nodes.get('Background').inputs[1].default_value=.65
mats={}
def material(c):
 if c not in mats:
  m=bpy.data.materials.new(''.join(f'{k:02X}' for k in c));m.use_nodes=True
  p=m.node_tree.nodes.get('Principled BSDF')
  val=tuple((k/255.)**2.2 for k in c)+(1.,)
  p.inputs['Base Color'].default_value=val
  p.inputs['Metallic'].default_value=.68
  p.inputs['Roughness'].default_value=.4
  m.diffuse_color=val
  if c[0]==255:
   p.inputs['Emission Color'].default_value=((1.,.23,.045,1.) if c[1]==53 else (.13,.94,1.,1.))
   p.inputs['Emission Strength'].default_value=4.
  mats[c]=m
 return mats[c]
meshes={}
objs=[]
for i,k in enumerate(names):
 if k not in meshes:
  v={};f=[];c=[];cs={}
  for line in (H/f'Content/Models/{k}.tri').read_text().splitlines():
   ns=line.split()
   col=tuple(map(int,ns[:3]))
   c.append(cs.setdefault(col,len(cs)))
   f.append(tuple(v.setdefault(tuple(map(float,ns[j:j+3])),len(v)) for j in (3,9,6)))
  m=bpy.data.meshes.new(k);m.from_pydata(list(v),[],f)
  for color in cs:m.materials.append(material(color))
  m.polygons.foreach_set('material_index',c)
  m.update();meshes[k]=m
 o=bpy.data.objects.new(f'{i:02d} {k}',meshes[k]);s.collection.objects.link(o);objs.append(o)
s.frame_end=241;s.render.fps=30
for row in csv.reader((H/'Native/pose.csv').open()):
 i,n=map(int,row[:2]);x,y,z,p,w,r,a,b,c=map(float,row[2:])
 o=objs[n];o.location=x,y,z;o.rotation_euler=tuple(map(radians,(-r,-p,w)))
 o.scale=a,b,c
 for prop in ('location','rotation_euler','scale'):o.keyframe_insert(data_path=prop,frame=i+1)
for k,f in (("Wind",1),("Bells",60),("Impact",68),("Core",110),("Rest",180),("Sever",219)):s.timeline_markers.new(k,frame=f)
def point(o,p):
 o.rotation_euler=(Vector(p)-o.location).to_track_quat('-Z','Y').to_euler()
def lamp(pos,col,w,size):
 bpy.ops.object.light_add(type='AREA',location=pos)
 o=bpy.context.object;o.data.energy=w;o.data.color=col;o.data.shape='DISK';o.data.size=size;point(o,(0,0,222))
lamp((610,-500,761),(1.,.76,.51),15500000,410.)
lamp((505,314,310),(.47,.78,1.),6400000,340.)
lamp((-380,164,655),(.42,.79,1.),19000000,290.)
bpy.ops.mesh.primitive_plane_add(size=32000,location=(0,0,-1))
bpy.context.object.data.materials.append(material((38,61,70)))
bpy.ops.object.camera_add(location=(917,-247,224))
s.camera=bpy.context.object;s.camera.data.clip_end=4000;s.camera.data.lens=53;point(s.camera,(0,0,228))
s.frame_set(56)
s.render.resolution_x=660;s.render.resolution_y=570;s.render.resolution_percentage=100
s.render.engine='CYCLES';s.cycles.device='CPU';s.cycles.samples=5;s.cycles.max_bounces=3;s.cycles.use_denoising=True
s.render.threads_mode='FIXED';s.render.threads=1
s.render.filepath='//Keeper.png'
s.render.image_settings.file_format='PNG'
s.render.use_persistent_data=False
for a in bpy.context.screen.areas:
 if a.type=='VIEW_3D':
  a.spaces.active.region_3d.view_perspective='CAMERA'
  a.spaces.active.overlay.show_overlays=False
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(H/'Art/Palinor.blend'),compress=True)
bpy.ops.render.render(write_still=True)
s.frame_set(114)
s.camera.location=(805,0,184)
point(s.camera,(0,0,226))
s.camera.data.lens=46
s.render.filepath='//Exposed.png'
bpy.ops.render.render(write_still=True)
