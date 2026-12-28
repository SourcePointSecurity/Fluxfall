"""Build a contact sheet from game geometry, using proxy host benches and pillars.
blender -b -t 1 --factory-startup -P Art/CartoucheStudy.py -- /abs/proof.png
"""
import bpy,sys,math
from pathlib import Path
from mathutils import Vector,Matrix
home=Path(__file__).resolve().parent
sys.path.insert(0,str(home));sys.dont_write_bytecode=True
import Cartouche as c
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.engine='CYCLES';scene.cycles.device='CPU';scene.cycles.samples=6;scene.cycles.use_denoising=True
scene.render.threads_mode='FIXED';scene.render.threads=1
scene.world=bpy.data.worlds.new('Paper');scene.world.color=(.42,.53,.74)
scene.render.resolution_x=1584;scene.render.resolution_y=1116;scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGB'
scene.view_settings.view_transform='AgX';scene.view_settings.look='AgX - Medium High Contrast'
def new(name,data):
 o=bpy.data.objects.new(name,data);scene.collection.objects.link(o);return o
def sun(vec,power,co):
 l=bpy.data.lights.new('Key','SUN');l.energy=power;l.color=co;l.angle=.24;o=new('Light',l);o.rotation_euler=Vector(vec).to_track_quat('Z','Y').to_euler()
sun((-1,-.65,1.65),2.15,(1,.85,.71))
sun((.8,.75,1.1),3.0,(.75,.9,1))
sun((1,-.6,.2),1.4,(1,.95,.87))
camera=new('Study',bpy.data.cameras.new('Glass'));scene.camera=camera
camera.data.type='ORTHO';camera.data.ortho_scale=2040;camera.data.clip_end=20000
eye=Vector((1.22,-1,.38)).normalized()
camera.rotation_euler=eye.to_track_quat('Z','Y').to_euler();camera.location=eye*9500
r=camera.rotation_euler.to_matrix()
def plate(name,coords,faces,colors,mat):
 m=bpy.data.meshes.new(name);m.from_pydata(coords,[],faces)
 for p in colors:m.materials.append(p)
 for i,t in enumerate(m.polygons):t.material_index=mat[i]
 return new(name,m)
def cube(x,y,z,w,l,h,m):
 a=[(x+u*w/2,y+v*l/2,z+b*h/2) for b in (-1,1) for u,v in [(-1,-1),(1,-1),(1,1),(-1,1)]]
 return plate('Support',a,[(0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)],[m],[0]*6)
def game(key,item,end=False):
 coords=[];faces=[];idx=[]
 for line in (home.parent/'Content/Models'/f'cartouche_{key}_{item}.tri').read_text().splitlines():
  vals=line.split();n=len(coords)
  if end and float(vals[3])<396:continue
  idx.append(colors.index(tuple(int(q)for q in vals[:3])))
  for j in (3,6,9):coords.append(tuple(float(q)for q in vals[j:j+3]))
  faces.append((n+2,n+1,n))
 return plate(item,coords,faces,mats,idx)
matte=c.paint((39,51,66),'Slate')
stone=c.paint((99,119,131),'Grey')
for k,key in enumerate(c.sets):
 colors=[c.color(p)for p in c.palettes[k].split()]
 mats=[c.paint(p,key+' '+str(j))for j,p in enumerate(colors)]
 # Position the 3-dimensional detail and the unmodified stock geometry separately.
 left=k%2==0
 offset=r@Vector(((-1 if left else 1)*510,(1-k//2)*478,0))
 before=list(scene.objects)
 V=k<3
 L,H,W=696,198,153 if V else 172
 core=game(key,'shield');core.scale=(L/800,W/160,H/160)
 cube(0,0,H*.5,L,W,H,stone)
 cube(0,0,H-9,L+6,W+7,20,mats[2])
 cube(0,0,14,L+5,W+10,30,matte)
 for s in [-1,1]:
  cube(0,s*(77 if V else 86.5),H*(.47 if V else .43),L*(.79 if V else .81),4,H*(.21 if V else .41),matte)
  cube(0,s*(77 if V else 89.),H*(.68 if V else .6),L*(.88 if V else .72),4,9,mats[4])
  if not V:
   for a in [-1,1]:cube(a*(L*.5-26),s*88.,H*.5,24,7,H*.73,matte)
 for item in list(scene.objects):
  if item not in before:item.location+=offset+r@Vector((-145,-85,0))
 before=list(scene.objects)
 scale=.75 if V else .63
 L,H=(318,88) if V else (382,140)
 game(key,'boot')
 cube(0,0,H/2,L,L,H,stone)
 cube(0,0,H+4,L+3,L+3,9,mats[2])
 if not V:
  cube(0,0,53,398,398,8,matte)
  cube(0,0,82,388,388,20,matte)
 cube(0,0,H+19,L*.74,L*.74,24,matte)
 for item in list(scene.objects):
  if item not in before:item.scale*=scale;item.location=offset+r@Vector((292,50,0))+item.location*scale
 # Close-up of the outer end.
 cap=game(key,'shield',True)
 for v in cap.data.vertices:v.co.x-=400
 cap.rotation_euler=(r@Matrix(((0,1,0),(0,0,1),(1,0,0)))).to_euler()
 cap.scale=(1.62,)*3;cap.location=offset+r@Vector((-359,-14,1250))
for row in range(2):
 o=cube(0,0,0,2040,3,1,matte);o.location=r@Vector((0,(row-.5)*478,10));o.rotation_euler=camera.rotation_euler
o=cube(0,0,0,3,1500,1,matte);o.location=r@Vector((0,0,10));o.rotation_euler=camera.rotation_euler
o=cube(0,0,0,2100,1600,1,matte);o.location=r@Vector((0,0,-1250));o.rotation_euler=camera.rotation_euler
scene.render.filepath=str(Path(sys.argv[-1]).resolve())
bpy.ops.render.render(write_still=True)
