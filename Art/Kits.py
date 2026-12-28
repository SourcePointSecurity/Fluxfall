"""Author eight original hard-surface and organic room kits in Blender.
Coordinates in centimetres. Triangles have the reversed Unreal runtime winding.
"""
import bpy, math, random
from mathutils import Vector
from pathlib import Path
from math import sin,cos,pi,tau
out=Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.scene.unit_settings.system='METRIC'
bpy.context.scene.unit_settings.scale_length=.01
bpy.context.preferences.filepaths.save_version=0
class Kit:
 def __init__(self,name,palette):
  self.name=name
  self.rgb=[tuple(bytes.fromhex(h)) for h in palette.split()]
  self.v=[];self.f=[];self.cm=[]
 def face(self,pts,c):
  i=len(self.v)
  self.v.extend(Vector(t) for t in pts)
  self.f.append(list(range(i,i+len(pts))));self.cm.append(c)
 def skin(self,rings,c,caps=True):
  n=len(rings[0])
  for i,(a,b) in enumerate(zip(rings,rings[1:])):
   for j in range(n):
    k=(j+1)%n
    self.face([a[j],a[k],b[k],b[j]],c[i] if type(c)==list else c)
  if caps:
   self.face(rings[0][::-1],c[0] if type(c)==list else c)
   self.face(rings[-1],c[-1] if type(c)==list else c)
 def tube(self,p,q,r,c,n=8,top=None):
  p,q=Vector(p),Vector(q);w=(q-p).normalized()
  u=w.orthogonal().normalized();v=w.cross(u)
  self.skin([[a+(u*cos(t*tau/n)+v*sin(t*tau/n))*b for t in range(n)] for a,b in [(p,r),(q,top or r)]],c)
 def lathe(self,p,profile,c,n=10):
  self.skin([[Vector(p)+Vector((r*cos(t*tau/n),r*sin(t*tau/n),z)) for t in range(n)] for z,r in profile],c)
 def box(self,p,dim,c,bevel=0):
  x,y,z=[a/2 for a in dim]
  b=bevel
  pts=[(-x,-y),(x,-y),(x,y),(-x,y)] if not b else [(-x+b,-y),(x-b,-y),(x,-y+b),(x,y-b),(x-b,y),(-x+b,y),(-x,y-b),(-x,-y+b)]
  self.skin([[Vector(p)+Vector((a,b,h)) for a,b in pts] for h in (-z,z)],c)
 def band(self,p,q,r,c,n=12,w=6):
  a,b=Vector(p),Vector(q);z=(b-a).normalized();x=z.orthogonal().normalized();y=z.cross(x)
  self.skin([[at+(x*cos(i*tau/n)+y*sin(i*tau/n))*rad for i in range(n)] for at,rad in [(a,r),(b,r),(b,r-w),(a,r-w),(a,r)]],c,False)
 def export(self):
  me=bpy.data.meshes.new(self.name)
  me.from_pydata(self.v,[],self.f);me.update()
  for idx,rgb in enumerate(self.rgb):
   m=bpy.data.materials.new(self.name+' %02d'%idx)
   m.diffuse_color=[(n/255)**2.2 for n in rgb]+[1]
   if rgb[0]==255:
    m.use_nodes=True
    bs=m.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Emission Color'].default_value=m.diffuse_color
    bs.inputs['Emission Strength'].default_value=2.7
   me.materials.append(m)
  for f,c in zip(me.polygons,self.cm):f.material_index=c
  o=bpy.data.objects.new(self.name,me)
  bpy.context.collection.objects.link(o)
  o.location=(0,1340*(len(bpy.context.collection.objects)-1),0)
  me.calc_loop_triangles()
  lines=[]
  for t in me.loop_triangles:
   pts=[me.vertices[i].co for i in t.vertices]
   assert (pts[1]-pts[0]).cross(pts[2]-pts[0]).length>.0001
   lines.append(' '.join(map(str,self.rgb[t.material_index]))+' '+' '.join(('%.2f'%x).rstrip('0').rstrip('.') for i in (0,2,1) for x in pts[i]))
  path=out/'Content'/'Models'/('vector_'+self.name+'.tri')
  path.write_bytes(('\n'.join(lines)+'\n').encode())
  print(self.name,len(lines))
# 0. Trade barge ceramic wares. Brass cuffs, flared glaze and flat-sealed jars.
k=Kit('market','4D2637 C65B35 E9B25C 237E79 9E3150 FFE194')
k.box((0,0,5),(452,114,10),0,11)
for j in range(5):
 x=-162+j*81;y=(-1)**j*17
 h=[59,89,48,96,78,55][j]
 m=[1,3,4][j%3]
 k.lathe((x,y,10),[(0,18),(.25*h,29),(.52*h,31),(.66*h,30),(.82*h,16),(.91*h,15),(.93*h,21),(h,21)],
  [m,m,2,m,m,2,2],6)
 k.tube((x,y,h+10),(x,y,h+14),14,0,6)
 k.tube((x,y,h+14),(x,y,h+18),6,5,6)
k.export()
# 1. A duplex pressure regulator facing -Y with spoked red handwheel,
# an enamel dial and exposed pipe runs. Gauge needles clear the bezel.
k=Kit('pump','173346 5C96A3 D59F49 CE3E27 EEE1B8 FFC66A')
k.box((0,-2,0),(294,8,279),0,23)
for s in (-1,1):
 x=s*114
 k.tube((x,-13,-127),(x,-13,127),13,1)
 for z in (-102,-19,92):k.tube((x,-10,z),(x,-10,z+12),17,2,8)
k.tube((0,-5,-37),(0,-22,-37),84,1,12)
k.tube((0,-10,-37),(0,-36,-37),19,2,8)
k.band((0,-26,-37),(0,-36,-37),73,3,18,11)
for j in range(6):
 a=j*tau/6
 k.tube((0,-30,-37),(65*cos(a),-30,-37+65*sin(a)),5,3,5)
k.tube((0,-6,82),(0,-20,82),51,2,16)
k.tube((0,-20,82),(0,-21,82),42,4,16)
for j in range(9):
 a=j*pi/8;k.tube((32*cos(a),-23,82+32*sin(a)),(39*cos(a),-23,82+39*sin(a)),2.7,0,4)
k.tube((0,-24,82),(21,-24,108),3,3,5)
for x in (-73,73):k.box((x,-11,77),(11,11,66),5)
k.export()
# 2. Gullwing salvage tender. Wraps around the pre-existing physical
# keel and has a raised prow, radial jet bells, dorsal vents and stabilizers.
k=Kit('dock','192536 426486 B8CED1 D28334 7A3336 FFC977')
# Plane y-z face normals +X
rings=[]
for x,y,z,b in [(-1470,95,81,47),(-1310,314,135,4),(-710,359,163,0),(740,352,166,0),(1310,314,157,9),(1450,224,114,25)]:
 rings.append([(x,y*u,b+z*v) for u,v in [(-.52,-.09),(.52,-.09),(1,.35),(1,.8),(.71,1),(-.71,1),(-1,.8),(-1,.35)]])
k.skin(rings,[2,1,0,1,3])
for s in (-1,1):
 y=s*355
 k.tube((-1060,y,81),(852,y,81),98,2,10,83)
 k.tube((-1280,y,81),(-1057,y,81),27,3,10,98)
 for j in range(3):
  x=300+j*214;k.tube((x,y,81),(x+32,y,81),91,1,10)
 k.tube((853,y,81),(1050,y,81),80,0,12,106)
 k.band((1024,y,81),(1058,y,81),114,3,12,15)
 k.tube((1052,y,81),(1059,y,81),79,5,12)
 for j in range(7):
  x=(j-3)*298
  k.box((x,s*152,-15),(218,28,11),3 if j%2 else 5)
k.box((0,0,-14),(1860,118,24),0,26)
for j in range(-6,7):k.box((j*130,0,-26),(42,84,8),1 if j%3 else 5)
k.export()
# 3. Molecular research hall. Braided specimen showing two complete
# turns, an asymmetric sequence and endcaps held by ceiling suspension.
k=Kit('helix','3F3658 809FC5 32BCAA C580DA F7E4BA FFD287')
for i in range(23):
 a=i*tau/11;x=(i-11)*103
 y,z=68*cos(a),68*sin(a)
 if i<22:
  for s in (-1,1):
   b=a+tau/11
   k.tube((x,s*y,s*z),(x+103,s*68*cos(b),s*68*sin(b)),10,2 if s==1 else 3,5)
 if i%2==0:k.tube((x,y,z),(x,-y,-z),5,5 if i%4 else 4,5)
for s in (-1,1):
 k.tube((s*1131,0,0),(s*1187,0,0),84,0,12)
 k.band((s*1160,0,0),(s*1178,0,0),94,4,12,12)
k.export()
# 4. Four heights of bound data volumes with stamped labels on the
# spine. Faces sit on the solid backing. The rear is never exposed.
k=Kit('archive','5F375B 78452B 368586 C27937 EAC47C FFCB79')
r=random.Random(410)
for row in range(4):
 y=-362;z=35+row*68
 while y<330:
  w=min(361-y,r.randint(52,97));h=r.randint(44,55);x=-r.randint(4,10)
  def plate(px,y0,y1,z0,z1,c):
   k.face([(px,y0,z0),(px,y0,z1),(px,y1,z1),(px,y1,z0)],c)
  plate(x,y,y+w-3,z,z+h,r.randint(0,3))
  plate(x-1,y+3,y+w-6,z+h-13,z+h-7,4)
  if w>84:plate(x-1,y+7,y+19,z+7,z+20,4)
  k.face([(x,y,z+h),(0,y,z+h),(0,y+w-3,z+h),(x,y+w-3,z+h)],1)
  y+=w
k.export()
# 5. Five-stage crucible exhaust hanging from overhead press housings.
k=Kit('furnace','221F31 6C5758 A65230 E6A04A F25D24 FF8630')
for j in range(5):
 x=(j-2)*166
 k.lathe((x,0,0),[(0,41),(11,53),(28,49),(62,70),(77,64),(115,57)], [3,1,2,3,1],8)
 k.tube((x,0,-6),(x,0,1),35,5)
 for s in (-1,1):
  k.tube((x,s*51,83),(x,s*114,106),16,4,6)
  k.tube((x,s*114,106),(x,s*114,161),16,2,6)
k.export()
# 6. Crown of folded botanical leaves. Each leaf has a deliberately
# different silhouette, a raised midrib and two-sided faceted shading.
k=Kit('nursery','194A43 1F7855 65A74B B3D867 D96669 FFE693')
for layer in range(3):
 for j in range(10):
  a=tau*j/10+.29*layer;r=306-layer*65+9*cos(3*a)
  f=Vector((cos(a),sin(a),0));t=Vector((-sin(a),cos(a),0));u=Vector((0,0,1))
  z=34+layer*38
  b=u*z;crest=f*(r*.47)+u*(z+51);tip=f*r+u*(z-35+44*layer+15*cos(j))
  for s in (-1,1):
   edge=f*(r*.52)+t*(r*.215*s)+u*(z+19)
   for tri in [(b,crest,edge),(crest,tip,edge)]:
    if s<0:tri=tri[::-1]
    k.face(tri,1+layer if j%3 else layer);k.face([v-u*1.6 for v in tri[::-1]],layer)
for j in range(6):
 a=tau*j/6
 k.lathe((202*cos(a),202*sin(a),0),[(-35,7),(-9,28),(12,16),(35,4)],[4,5,4],6)
k.lathe((0,0,0),[(0,58),(90,31),(170,16)],1,8)
k.export()
# 7. Dual recessed monitoring consoles, signal dials, toggle switches
# and block-wave telemetry. The frame fits on each upright blast shield.
k=Kit('uplink','1C2E45 486580 88AAA8 DDB96A 43B9A7 FFDA8A')
for s in (-1,1):
 y=s*163
 k.box((-5,y,24),(14,304,192),1,5)
 k.box((-14,y,24),(8,280,163),0)
 for i in range(17):
  h=18+103*abs(sin(1.1*i)*cos(.27*i))
  k.box((-20,y+(i-8)*14,18),(4,8,h),4 if i%5 else 5)
 k.box((-17,y,-92),(29,301,37),2,6)
 for i in range(6):
  k.tube((-34,y+(i-3)*42,-92),(-44,y+(i-3)*42,-92),11,0 if i%2 else 3,6)
k.export()
bpy.ops.wm.save_as_mainfile(filepath=str(out/'VectorInteriors.blend'),compress=True)
