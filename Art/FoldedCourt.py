"""Procedural master and mesh export for four original animated enemies.
Run Rounds/VerifyCourt.py --poses first. Then use Blender 5.3 with
--background --factory-startup -t 1 --python-exit-code 1 --python Art/FoldedCourt.py
Optional -- --study, -- --preview or -- --audit. No external art dependencies.
"""
import bpy,math,sys,os,csv
from math import cos,sin,pi,radians
from pathlib import Path
from mathutils import Vector as V,Matrix as M
sys.dont_write_bytecode=True
bpy.context.preferences.filepaths.save_version=0
a=Path(__file__).resolve().parent
root=a.parent
qa=root.parent/'QA' if root.name=='Runtime' else root/'Saved/Verification/Court'
dest=root/'Content/Models'
assert (qa/'CourtSamples.csv').exists()
dest.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.render.threads_mode='FIXED'
scene.render.threads=1

# Palette swatches. Reserved channels use only AA and BB.
AA='ff355c'; BB='fe355c'
iron='222636'; carbon='101323'; soft='4d5264'; rim='838296'; bone='f3e2bf'; cream='f7f1e2'; ash='c28660'; brass='df984c'; gold='fed580'; umber='83442d'; night='192548'
pal={1:('8e182f','d1283b','fc6745','feac74'),
     2:('075357','118884','42d8bc','bffef2'),
     3:('3f2868','8251ac','de89e9','e7d5fe'),
     4:('172a56','304d8c','f7a63b','fedb8d')}
tags=['','red','teal','veil','gold']
def swatch(tag):return tuple(bytes.fromhex(tag))
def rgb(tag):
 return tuple((v/255/12.92 if v/255<=.04045 else ((v/255+.055)/1.055)**2.4) for v in swatch(tag))
pieces={}
mats={}
def material(tag):
 label=('%d'%K+tag) if tag in (AA,BB) else tag
 if label in mats:return mats[label]
 color=rgb((pal[K][3] if tag==AA else pal[K][2]) if tag in (AA,BB) else tag)
 mat=bpy.data.materials.new(label)
 mat.diffuse_color=(*color,1)
 mat.use_nodes=True
 p=mat.node_tree.nodes.get('Principled BSDF')
 p.inputs['Base Color'].default_value=(*color,1)
 p.inputs['Roughness'].default_value=.31 if tag not in (brass,gold,iron,soft,carbon) else .39
 p.inputs['Metallic'].default_value=.63 if tag in (brass,gold,iron,soft,carbon) else .15
 if tag in (AA,BB):
  p.inputs['Emission Color'].default_value=(*color,1)
  p.inputs['Emission Strength'].default_value=2.1 if tag==AA else 1.1
 mats[label]=mat
 return mat
X=(1,0,0);Y=(0,1,0);Z=(0,0,1)
def face(c,*indices):
 if len(indices)==3:faces.append((c,indices))
 else:
  for i in range(1,len(indices)-1):face(c,indices[0],indices[i],indices[i+1])
def loft(c,rows,wide=Y,n=8,angle=0,edge=None):
 # Closed bevelled laminate. Every loft shares indexed vertices around its seams.
 assert len(rows)>1
 n=max(4,min(6,n//2)) if low else n
 base=len(verts)
 axis=(V(rows[-1][:3])-V(rows[0][:3])).normalized()
 across=V(wide)
 if abs(across.normalized().dot(axis))>.99:across=V(X if abs(axis.x)<.7 else Z)
 tall=axis.cross(across).normalized()
 broad=tall.cross(axis)
 for j,row in enumerate(rows):
  path=V(row[:3]);w=row[3];h=row[4] if len(row)>4 else w
  for i in range(n):
   theta=2*pi*i/n+angle
   verts.append(path+broad*(w*cos(theta))+tall*(h*sin(theta)))
  if j>0:
   b=base+(j-1)*n
   for i in range(n):
    k=(i+1)%n
    face(edge if edge and j==len(rows)-1 else c,b+i,b+k,b+k+n,b+i+n)
 end=base+(len(rows)-1)*n
 face(c,*reversed(range(base,base+n)))
 face(edge or c,*range(end,end+n))
def orb(c,x,y,z,w,h=None,d=None,n=10):
 h=w if h is None else h;d=w if d is None else d
 loft(c,[(x,y,z+d*t,w*(1-t*t)**.5,h*(1-t*t)**.5) for t in ((-.82,0,.82) if low else (-.955,-.64,-.14,.4,.83,.979))],X,n)
def shaft(c,A,B,r,q=None,n=8):
 loft(c,[(*A,r),(*B,r if q is None else q)],Y,n)
def disc(c,x,y,z,r,d,n=12,side=X):
 axis=V(side);at=V((x,y,z))
 if low:shaft(c,at-axis*(d*.5),at+axis*(d*.5),r,n=n)
 else:loft(c,[(*(at+axis*(d*t)),w*r) for t,w in ((-.5,.9),(-.31,1),(.33,1),(.5,.91))],Y,n)
def line(c,pts,r=1.0,n=6):
 for a0,b0 in zip(pts,pts[1:]):shaft(c,a0,b0,r,n=n)
def spark(c,x,y,z,w,h,depth=2.2):
 loft(c,[(x,y,z-h,w*.12,.55*depth),(x,y,z,w,depth),(x,y,z+h,w*.12,.44*depth)],Y,4)
def rose(x,y,z,r,lamp=BB,axis=X):
 axis=V(axis)
 def d(c,s,t,l,n):
  disc(c,*(V((x,y,z))+axis*r*t),r*s,r*l,n,axis)
 d(iron,1,0,.46,12)
 d(brass,.85,.24,.19,12)
 d(ink,.70,.36,.16,12)
 d(lamp,.43,.46,.20,8)
 if not low:
  d(gold,.21,.59,.13,8)
  for i in range(6):
   v=V((x,y,z))+axis*(r*.345)+(V(Y)*cos(i*pi/3)+V(Z)*sin(i*pi/3))*(r*.787)
   if axis.x>.8:shaft(umber,v-axis*r*.037,v+axis*r*.014,r*.045,n=5)
def plate(c,rows,wide=Y,edge=None):loft(c,rows,wide,6,0,edge)
def leaf(c,rows,wide=Y,edge=None):loft(c,rows,wide,4,0,edge)
def pin(x,y,z,s):
 disc(iron,x,y,z,1.87,2.4,8,(0,s,0))
 disc(gold,x,y+s*1.1,z,1.22,1.28,6,(0,s,0))
def core():
 # Stack of ceramic shells around a buoyant floating breastbone.
 w=(0,21,19,17,29)[K];d=(0,17,15,14,19)[K]
 loft(iron,[(0,0,-30,w*.71,d*.67),(-2,0,-16,w*.67,d*.77),(0,0,12,w,d),(0,0,26,.77*w,d*.81)],Y,10)
 loft(ink,[(0,0,-35,w*.74,d*.68),(0,0,-28,w*.92,d*.85),(1,0,-20,.76*w,d*.71)],Y,10,edge=brass)
 shaft(soft,(-1,0,19),(0,0,48),11,9)
 shaft(gold,(0,0,29),(0,0,34),12.5)
 plate(paint,[(7,0,-14,4,3),(8,0,-3,w*.94,d*.78),(4,0,17,w*1.15,d*.95),(2,0,25,w,d*.78)],Y,brass)
 for s in (-1,1):
  plate(cream,[(d*.74,s*3,-3,2.7,3),(d*.74,s*w*.35,6,w*.43,8),(d*.58,s*w*.58,18,w*.54,8),(d*.53,s*w*.89,26,5,4)],edge=bone)
  plate(ink,[(3,s*11,-23,6,7),(1,s*w*.86,-28,7,7),(-4,s*w*1.11,-42,7,2)],wide=X,edge=brass)
  if not low:
   for i in range(3):
    h=-17+4*i
    shaft(soft,(d*.64,0,h),(d*.4,s*w*.66,h+2),1.7,n=6)
   line(brass,[(d*.75+4,s*3,1),(d*.79+7,s*w*.41,9),(d*.68+5,s*w*.86,21)],1.25)
   shaft(gold,(7,s*w*.98,-33),(8,s*w*.98,-30),1.4)
 if K==4:
  rose(d+1,0,9,14)
  if not low:
   for s in (-1,1):
    for j in range(3):leaf(brass,[(7,s*(w-2),-13+j*9,4,4),(15,s*(w+4),-8+j*9,5,3),(9,s*(w+5),-5+j*9,2,1)])
 else:
  rose(d+2,0,8,8.9)
  spark(brass,d*.84,0,-16,5,7)
  if not low:spark(ink,d*.84+1.5,0,-16,2.4,4)
 if not low:
  for s in (-1,1):
   line(umber,[(8,s*4,-19),(6,s*16,-21),(3,s*w*.8,-12)],1.45)
   for i in range(2):pin(6+i*5,s*15,-21,s)
def mask():
 # Front origin marks the lens, shared crit target and tracking joint.
 w=(0,17,15,17,21)[K]
 orb(iron,-17,0,-2,16,w,19,12)
 loft(ink,[(-29,0,-9,6,6),(-23,0,2,w,21),(-12,0,3,w+3,20),(-5,0,7,w*.94,11)],Y,10,edge=brass)
 for s in (-1,1):
  plate(bone,[(-14,s*11,-20,2,2),(-7,s*13,-6,5,6),(-8,s*15,9,7,7),(-13,s*20,13,3,3)])
  if not low:
   disc(umber,-14,s*(w+.7),1,6,2.4,10,(0,s,0))
   disc(gold,-14,s*(w+2),1,3.2,2,10,(0,s,0))
   disc(iron,-14,s*(w+3),1,1.46,.81,8,(0,s,0))
   line(iron,[(-5,s*10,-8),(-4,s*12,-10),(-9,s*12,-16)],1.6)
 spark(brass,-4,0,-13,6.8,9.8,4.1)
 disc(iron,-6,0,.5,16,7,16)
 disc(brass,-2.7,0,.5,14,4,16)
 disc(carbon,-.75,0,.5,12,3.6,16)
 # One unambiguous bright, approximately circular face on every class.
 orb(AA,1,0,.5,3.5,10.5,10.5,14)
 disc(ink,4.3,0,.5,4.8,.83,9)
 spark(AA,4.84,0,.5,(2.2 if K in (1,2) else 3.6),4.6,.85)
 if not low:
  for i in range(8):
   theta=i*pi/4
   shaft(gold,(-1,cos(theta)*12.9,.5+sin(theta)*12.9),(.1,cos(theta)*12.9,.5+sin(theta)*12.9),.61,n=5)
  spark(gold,-2.5,0,-15,3,4,3)
 if K==1:
  for s in (-1,1):
   plate(paint,[(-5,s*4,12,4,4),(-3,s*15,15,9,6),(-10,s*23,24,8,5),(-18,s*30,42,5,4),(-21,s*26,59,.8,.6)],X,brass)
   plate(cream,[(-9,s*15,-4,6,4),(-5,s*18,-15,4,3),(7,s*12,-30,.8,.9)],X)
   if not low:
    line(gold,[(-1,s*8,13),(3,s*16,16),(-4,s*24,26),(-14,s*29,44)],1.12)
    plate(ink,[(-15,s*23,24,4,3),(-16,s*33,28,3,4),(-18,s*42,38,.65,.72)],X)
  spark(cream,-4,0,19,7,10,5)
  spark(gold,0,0,19,3,5)
 if K==2:
  # Tapered reed-hat rim and a single enormous fletch.
  loft(ink,[(-16,0,10,28,25),(-18,0,14,29,28),(-20,0,21,16,17),(-21,0,29,6,7)],Y,12,edge=brass)
  shaft(gold,(-16,0,10),(-16,0,12.5),27.6,29.8,12)
  plate(mist,[(-14,0,22,5,4),(-27,0,37,7,6),(-41,2,46,4,4),(-55,7,49,.8,.7)],Y)
  if not low:
   line(gold,[(-12,0,21),(-23,0,37),(-39,2,47),(-55,7,49)],1)
   for s in (-1,1):
    plate(paint,[(-10,s*13,0,6,5),(-16,s*22,-16,5,5),(-24,s*24,-32,.6,1.5)],X,brass)
  spark(gold,10,0,15,4,6,2.4)
 if K==3:
  for s in (-1,1):
   plate(mist,[(-7,s*8,10,6,5),(-7,s*13,24,6,4),(-17,s*16,36,4,3),(-26,s*29,44,.9,.7)],X,cream)
   line(brass,[(-12,s*17,11),(-16,s*21,26),(-11,s*36,36),(-5,s*46,34)],1.2)
   orb(gold,-5,s*46,34,2.7,5,2.8,7)
   if not low:leaf(ink,[(-14,s*13,0,5,4),(-15,s*16,-14,5,4),(-21,s*25,-30,1,1)],X,brass)
  spark(paint,-2.5,0,19,6,10,4.5)
 if K==4:
  loft(brass,[(-16,0,8,26,23),(-17,0,14,24,22),(-17,0,19,18,17)],Y,10)
  loft(paint,[(-17,0,17,18,17),(-17,0,27,19,16),(-17,0,30,23,18)],Y,10,edge=gold)
  shaft(umber,(-12,-30,29),(-12,30,29),2.35)
  for s in (-1,1):
   plate(gold,[(-9,s*15,12,5,4),(-8,s*26,17,5,5),(-7,s*35,26,.7,.6)],X)
   orb(gold,-12,s*30,29,3.8,n=7)
  spark(gold,-1,0,27,7,16,4)
  if not low:spark(brass,2,0,26,4,8,2)

def back():
 # Rear-view identity stays visible even without the weapon.
 if K==1:
  for s in (-1,1):
   plate(ink,[(-3,s*4,12,6,6),(-21,s*15,15,12,10),(-35,s*19,5,8,7),(-42,s*9,-22,2,2)],Y,brass)
   plate(paint,[(-13,s*11,15,8,6),(-28,s*12,3,12,6),(-34,s*9,-29,8,5),(-47,s*5,-56,.95,1.8)],Y,mist)
   if not low:
    line(brass,[(-21,s*11,21),(-31,s*12,12),(-41,s*10,-2),(-45,s*6,-21)],1.45)
    for i in range(3):leaf(cream,[(-23,s*(10+i*3),11,3,2),(-35,s*(16+i*3),4,3,2),(-46,s*(21+i*3),-5,.6,.8)],Y)
 elif K==2:
  loft(ink,[(-4,-7,-47,8,8),(-10,6,-11,13,11),(-13,23,23,11,11)],X,8,edge=gold)
  for k in (-1,0,1):
   base=(-14+5*k,20,17);tip=(-23+7*k,37+4*k,59+k*8)
   shaft(brass,base,tip,1.35,1.1)
   leaf(mist if k else bone,[(-21+7*k,31+3*k,39+k*8,1.8,1),(-22+7*k,34+3*k,51+k*8,5,1.6),(*tip,4,1.2)],Y)
  if not low:
   for i in (-.5,0,.5):
    shaft(brass,(-12-i*6,9+i*13,-7+i*31),(-13-i*6,11+i*13,-3+i*31),12.8,12.7)
   for s in (-1,1):
    plate(paint,[(-4,s*6,-1,6,4),(-12,s*11,-28,10,3),(-15,s*16,-46,6,2),(-31,s*12,-61,2,1)],Y)
 elif K==3:
  plate(ink,[(-5,0,16,6,5),(-18,0,-4,11,11),(-19,0,-33,9,7),(-33,0,-75,.8,1.9)],Y,mist)
  for t in (-6,-19,-32):shaft(gold,(-19,0,t),(-20,0,t-2.4),10.6)
 else:
  for s in (-1,1):
   shaft(brass,(-12,s*24,-42),(-12,s*24,64),2.61)
   orb(gold,-12,s*24,64,4)
   plate(ink,[(-14,s*17,51,8,4),(-17,s*17,24,11,3),(-29,s*18,-13,10,4),(-27,s*16,-47,11,3),(-35,s*21,-71,4,2)],Y,gold)
   line(gold,[(-19,s*22,45),(-22,s*22,23),(-33,s*23,-12),(-31,s*21,-46),(-37,s*24,-69)],1.5)
  shaft(umber,(-11,-34,54),(-11,34,54),3.5)
  shaft(brass,(-11,-36,51),(-11,36,51),2.5)
  plate(paint,[(-7,0,59,5,4),(-11,0,54,24,10),(-12,0,48,34,11)],Y,brass)
  if not low:
   disc(brass,-26,0,-1,16,6,12)
   disc(ember,-30,0,-1,13,4,12)
   disc(gold,-33,0,-1,6,4,12)
def shoulder(s):
 orb(soft,0,0,-1,11,11,9,8)
 if K==1:
  plate(paint,[(-1,s*4,-8,10,7),(1,s*8,4,17,13),(-4,s*11,15,13,8),(-14,s*17,25,2,2)],X,brass)
  plate(cream,[(3,s*10,-15,5,3),(7,s*15,-3,11,6),(2,s*18,5,7,4)],X)
  if not low:line(brass,[(14,s*8,-2),(12,s*10,7),(5,s*15,14),(-11,s*17,23)],1.4)
 elif K==2:
  for i in range(2 if low else 3):
   plate([ink,paint,bone][i],[(-3,s*(i*5),-8+i*8,12,5),(0,s*(4+4*i),-1+i*7,13,6),(-4,s*(10+i*5),4+i*7,10,4)],X,brass)
  if not low:pin(3,s*21,13,s)
 elif K==3:
  plate(cream,[(8,s*2,-12,4,3),(7,s*3,0,10,7),(1,s*10,13,11,5),(-4,s*15,15,2,2)],X,brass)
 else:
  for i in range(2 if low else 3):
   plate((brass,paint,gold)[i],[(0,s*6,-9+9*i,16,11),(0,s*7,-6+9*i,19,13),(-2,s*8,5+8*i,14,9)],X,ink)
  if not low:
   rose(18,s*9,5,6,brass)
   for i in (-1,1):shaft(umber,(10*i,s*14,-11),(11*i,s*16,14),1.5)
def rod(j):
 # Axis X, 40 cm long in rest pose. The telescoping sleeves move with the strut.
 heft=(0,1.03,.87,.80,1.29)[K]
 arm=j<11
 wide=heft*(6 if arm else 8.0)
 turbo=j in (7,13)
 shaft(carbon,(0,0,0),(40,0,0),wide*.86,wide*.76)
 disc(iron,0,0,0,wide*1.24,wide*2.3,10,Y)
 for s in (-1,1):
  disc(brass,0,s*wide*1.16,0,wide*.76,1.8,8,Y)
  if not low:disc(ink,0,s*(wide*1.16+1),0,wide*.43,1.5,6,Y)
 if turbo:
  loft(paint,[(8,0,0,wide,wide),(14,0,0,wide*1.26,wide*1.36),(26,0,0,wide*1.11,wide*1.19),(34,0,0,wide*.77,wide*.8)],Y,8,pi/8,brass)
  plate(bone,[(7,0,wide*.87,wide*.61,2),(17,0,wide,wide,wide*.55),(29,0,wide*.85,wide*.79,3),(38,0,wide*.7,wide*.33,2)],Y)
  if not low:
   for s in (-1,1):shaft(gold,(13,s*wide*1.17,0),(31,s*wide*.85,0),1.23)
   shaft(gold,(26,0,wide),(29,0,wide),2.7,n=6)
 else:
  shaft(soft,(6,0,0),(32,0,0),wide,wide*.86)
  shaft(ink,(12,0,0),(25,0,0),wide*1.14,wide*1.2)
  if not low:
   shaft(brass,(24,0,0),(27,0,0),wide*1.2)
   for s in (-1,1):
    shaft(iron,(5,s*wide,0),(33,s*wide*.92,0),2)
    shaft(brass,(27,s*wide,0),(38,s*wide*.83,0),1.42)
def boot():
 d=1.18 if K==4 else .88 if K==2 else 1.0
 loft(iron,[(5,0,.4,10*d,19*d),(5,0,4,11*d,20*d),(5,0,9,10*d,16*d)],Y,8,edge=brass)
 disc(ink,0,0,11,8*d,18*d,10,Y)
 for s in (-1,1):
  plate(cream if K!=4 else brass,[(1,4*d*s,11,4*d,5),(9,6*d*s,9,5*d,6),(23*d,s*6*d,6,4*d,4),(27*d,s*6*d,4,2,2)],Y,ink)
  if not low:pin(0,s*9*d,11,s)
def scythe():
 orb(soft,0,0,0,9,8,8,9)
 plate(ink,[(-8,0,2,5,4),(9,0,3,11,8),(21,0,2,9,7),(32,0,6,6,5)],Y)
 plate(cream,[(11,0,8,5,6),(36,0,10,7,12),(58,0,8,5,8),(74,0,-4,.7,1)])
 leaf(paint,[(14,0,11,6,4),(33,0,17,6,7),(56,0,15,5,5),(67,0,7,1,1)],Y)
 line(BB,[(22,0,-1),(38,0,-3),(59,0,0),(73,0,-4)],1.38)
 if not low:
  for s in (-1,1):
   disc(brass,8,8*s,1,6,2.67,10,Y)
   for j in range(3):
    plate(brass,[(22+j*8,s*5,12,1,2),(27+j*8,s*5,20,1.6,2),(23+j*8,s*4,27,1,.63)],Y)
def claw():
 plate(brass,[(1,0,2,4,3),(12,0,20,6,5),(27,0,27,4,4),(47,0,21,.8,1)],Y)
 if not low:
  leaf(ink,[(4,0,6,4,3),(13,0,22,5,4),(26,0,29,4,4),(37,0,27,1,1)],Y)
def bow():
 disc(iron,0,0,0,10,15,10,Y)
 disc(gold,0,-8,0,6,3,8,Y)
 for s in (-1,1):
  plate(ink,[(1,0,s*3,5,5),(8,0,s*24,6,9),(4,0,s*45,5,7),(-12,0,s*64,4,4),(-10,0,s*74,2,2)],Y)
  plate(bone,[(8,0,s*12,5,4),(15,0,s*31,6,8),(9,0,s*49,4,5),(-8,0,s*63,2,2)],Y)
  line(BB,[(17,0,16*s),(23,0,32*s),(14,0,51*s),(-5,0,66*s)],1.44)
  if not low:
   disc(brass,9,0,29*s,8,14,12,Y)
   disc(mist,9,-7,29*s,5,3,9,Y)
   for j in range(3):
    plate(brass,[(7,1,(38+j*5)*s,2,3),(13,1,(41+j*6)*s,3.5,3),(17-j*2,1,(49+j*6)*s,.57,1)],Y)
def hand():
 orb(iron,0,0,0,8,8,9)
 disc(brass,0,-1,0,6,16,8,Y)
 if not low:
  for i in range(3):shaft(cream,(7,-5+i*4,4),(8,-5+i*4,-4),1.84,1.43)
def drum():
 disc(iron,0,0,0,34,11,16)
 disc(brass,4,0,0,31,9,16)
 disc(ink,8,0,0,27,5,16)
 disc(paint,11,0,0,22,3,16)
 disc(gold,12,0,0,17,5,16)
 disc(umber,14,0,0,14,4,16)
 orb(BB,16,0,0,4,10,10)
 if not low:
  for i in range(12):
   ang=pi*i/6
   v=V((11,27*cos(ang),27*sin(ang)))
   shaft(gold,v+V((0,-2*cos(ang),-2*sin(ang))),v+V((0,3*cos(ang),3*sin(ang))),1.5)
   shaft(brass,(13,20*cos(ang),20*sin(ang)),(14,22*cos(ang),22*sin(ang)),1.3)
def beater():
 hand()
 shaft(ink,(2,0,0),(37,0,0),3.5)
 disc(umber,36,0,0,8,19,10,Y)
 for s in (-1,1):disc(gold,36,9*s,0,8.6,3,9,Y)
def wand():
 hand()
 for s in (-1,1):
  plate(cream,[(4,s*3,0,4,4),(15,s*7,0,6,4),(26,s*5,0,3,3),(33,s*5,0,1,1)],Z)
  line(brass,[(4,s*2,0),(18,s*8,0),(33,s*4,0),(36,0,0)],1.54)
 orb(BB,29,0,0,8,6,6)
def wing(s,fore):
 # A double-layer fold in the fabric with a line of contrasting eyespots.
 span=1 if fore else .79
 factor=1 if fore else -1
 def v(y,z,x=0):return (x,s*y*span,z*factor*span)
 def quill(c,xy):
  leaf(c,[(*v(y,z,x),w,h) for x,y,z,w,h in xy],Z)
 quill(ink,[(0,0,0,8,5),(0,32,7,27,7),(2,64,17,29,6),(0,88,37,15,5),(-2,107,63,1,1)])
 quill(paint,[(5,4,0,6,4),(6,31,9,22,5),(7,64,21,25,4),(5,83,37,13,3),(0,104,61,1,1)])
 quill(mist,[(5,8,5,7,4),(5,30,29,11,4),(6,62,43,7,4),(1,96,50,.7,.9)])
 line(brass,[v(0,0,5),v(29,28,10),v(61,43,10),v(89,49,6),v(106,63,0)],1.68)
 quill(ink,[(1,8,-2,6,4),(2,46,-8,10,5),(1,69,-5,6,3),(0,95,10,.9,1)])
 line(gold,[v(8,0,7),v(47,-6,7),v(67,-3,4),v(93,10,1)],1.12)
 center=V(v(62,19,10))
 shaft(cream,center,center+V((3,0,0)),15*span,n=10)
 shaft(ink,center+V((2,0,0)),center+V((4,0,0)),12.6*span,n=10)
 shaft(BB,center+V((3,0,0)),center+V((5,0,0)),7.3*span,n=9)
 if not low:
  for ys,zs,yt,zt in [(11,6,51,21),(13,3,67,6),(72,30,91,39),(73,20,91,39),(43,15,59,41)]:
   line(gold,[v(ys,zs,11),v(yt,zt,10)],.79)
  for i in range(4):
   x=6-i*.38;y=32+i*9;z=-7+i*.35
   disc(bone,*v(y,z,x),2.6-i*.31,1.4,7)
def limb(j):
 s=-1 if j.endswith('_l') else 1
 if j.startswith('mantle'):return shoulder(s)
 if j in ('arm','wrist','thigh','shin'):return rod(dict(arm=5,wrist=7,thigh=11,shin=13)[j])
 if j in ('foot','heart','mask','back','talon','claw','bow','draw','drum','beater','wand'):
  return dict(foot=boot,heart=core,mask=mask,back=back,talon=scythe,claw=claw,bow=bow,draw=hand,drum=drum,beater=beater,wand=wand)[j]()
 if j=='string':return shaft(gold,(0,0,0),(40,0,0),.47,n=5)
 if j=='arrow':
  shaft(brass,(0,0,0),(37,0,0),1.15)
  leaf(BB,[(34,0,0,1,1),(35,0,0,4,4),(40,0,0,.7,.7)],Y)
  return
 if j=='tongue':
  shaft(gold,(0,0,4),(0,0,-13),2.6)
  orb(brass,0,0,-13,5,n=8)
  plate(paint,[(0,0,-17,4,3),(-3,0,-29,6,4),(-8,0,-39,5,2)])
  return
 if j.startswith(('crest','hind')):return wing(s,j.startswith('crest'))
 if j.startswith('silk'):
  plate(paint,[(0,0,0,7,6),(-2,s*3,-12,12,4),(-14,s*13,-27,10,3),(-20,s*10,-43,6,2)],Y,brass)
  line(gold,[(3,0,0),(3,s*3,-13),(-10,s*12,-29),(-18,s*10,-44)],1.1)
  return
 if j=='tassel':
  plate(mist,[(0,0,3,6,4),(-1,3,-19,8,3),(-7,0,-33,2,1)],Y,brass)
  shaft(gold,(0,0,2),(0,0,-4),6)
  if not low:line(brass,[(5,0,-1),(4,3,-19),(-5,0,-32)],1.25)
  return
 raise ValueError(j)

def fmt(v):
 s=('%.3f'%v).rstrip('0').rstrip('.')
 return s if s!='-0' else '0'
def bake(name):
 global faces,verts
 verts=[];faces=[]
 limb(name.split('_',2)[2])
 labels=list(dict.fromkeys(c for c,_ in faces))
 lines=[]
 keys=set()
 for c,ii in faces:
  p,q,r=(verts[i] for i in ii)
  assert (r-p).cross(q-p).length_squared>1.e-8,(name,p,q,r)
  key=tuple(sorted(tuple(fmt(v) for v in u) for u in (p,q,r)))
  assert key not in keys,(name,key)
  keys.add(key)
  lines.append(' '.join((*map(str,swatch(c)),*(fmt(v) for u in (p,r,q) for v in u))))
 key=name+('_lo' if low else '')
 data=('\n'.join(lines)+'\n').encode()
 assert len(lines)<=9300 and len(data)<1024**2
 (dest/(key+'.tri')).write_bytes(data)
 mesh=bpy.data.meshes.new(key)
 mesh.from_pydata(verts,[],[idx for c,idx in faces])
 assert not mesh.validate()
 for c in labels:mesh.materials.append(material(c))
 for f,(c,idx) in zip(mesh.polygons,faces):f.material_index=labels.index(c)
 mesh.update()
 pieces[key]=(mesh,labels)
 if low:assert set(labels).intersection([AA,BB])==set(pieces[name][1]).intersection([AA,BB])
frames={}
for row in csv.reader((qa/'CourtSamples.csv').open()):
 k,t,j=map(int,row[:3])
 frames.setdefault((k,t),[]).append((row[3],list(map(float,row[4:]))))
for K in range(1,5):
 ink,paint,mist,ember=pal[K]
 for low in [False,True]:
  total=0
  for name,trs in frames[K,0]:
   key=name+('_lo' if low else '')
   if key not in pieces:bake(name)
   total+=len(pieces[key][0].polygons)
  print(tags[K],low,total)
def xform(tr):
 x,y,z,ya,p,r,sc=tr
 return M.Translation((x,y,z))@M.Rotation(radians(ya),4,'Z')@M.Rotation(radians(-p),4,'Y')@M.Rotation(radians(-r),4,'X')@M.Diagonal((sc,1,1,1))
def place(k,t,near=True,animated=False):
 name=('Riftclaw','Quillwright','Veilmoth','Gongkeeper')[k-1]
 group=bpy.data.collections.new(name)
 scene.collection.children.link(group)
 base=bpy.data.objects.new(name,None)
 group.objects.link(base)
 parts=[]
 for i,(key,tr) in enumerate(frames[k,t]):
  m=pieces[key+('' if near else '_lo')][0]
  ob=bpy.data.objects.new(key,m)
  group.objects.link(ob)
  parts.append(ob)
  ob.parent=base
  ob.matrix_basis=xform(tr)
  if animated:
   ob.rotation_mode='QUATERNION'
   last=None
   for tick in range(136):
    u=xform(frames[k,tick][i][1])
    q=u.to_quaternion()
    if last and last.dot(q)<0:q.negate()
    ob.location=u.translation;ob.rotation_quaternion=q;ob.scale=u.to_scale()
    for path in ['location','rotation_quaternion','scale']:ob.keyframe_insert(data_path=path,frame=tick+1)
    last=q
 return base,parts
def stage():
 scene.frame_end=136
 scene.render.fps=30
 scene.timeline_markers.new("Walk",frame=2)
 scene.timeline_markers.new("Draw",frame=50)
 scene.timeline_markers.new("Strike",frame=98)
 scene.timeline_markers.new("Interrupted",frame=118)
 for k in range(1,5):
  obj,_=place(k,0,animated=True)
  obj.location=(0,(k-2.5)*275,85 if k==3 else 0)
 scene.frame_set(1)
 bpy.ops.wm.save_as_mainfile(filepath=str(a/'FoldedCourt.blend'),compress=True)
def study(small=False):
 scene.render.engine='CYCLES'
 scene.cycles.samples=5 if small else 20
 scene.cycles.use_denoising=True
 scene.cycles.device='CPU'
 scene.cycles.max_bounces=3
 scene.render.resolution_x=1200 if small else 2048
 scene.render.resolution_y=480 if small else 820
 scene.render.resolution_percentage=100
 scene.render.image_settings.file_format='PNG'
 scene.render.image_settings.color_mode='RGB'
 scene.view_settings.view_transform='AgX'
 scene.view_settings.look='AgX - Medium High Contrast'
 world=scene.world=bpy.data.worlds.new('Onyx')
 world.color=(.42,.49,.66)
 bpy.ops.mesh.primitive_plane_add(size=14000)
 bpy.context.object.data.materials.append(material('252d3f'))
 def light(pos,at,color,p,size):
  bpy.ops.object.light_add(type='AREA',location=pos)
  ob=bpy.context.object
  ob.rotation_euler=(V(at)-V(pos)).to_track_quat('-Z','Y').to_euler()
  ob.data.size=size;ob.data.energy=p;ob.data.color=color
 def cam():
  bpy.ops.object.camera_add(location=(1600,0,410))
  c=scene.camera=bpy.context.object
  c.rotation_euler=(V((0,0,135))-c.location).to_track_quat('-Z','Y').to_euler()
  c.data.type='ORTHO'
  c.data.clip_end=12000
  c.data.ortho_scale=1090
 cam()
 for k in range(1,5):
  y=[-392,-165,113,377][k-1]
  obj,_=place(k,(0,70,96,57,91)[k])
  obj.rotation_euler.z=radians((0,-14,-31,14,-23)[k])
  obj.location=(0,y,75 if k==3 else 0)
  light((-173,y+44,264),(0,y,105),rgb(pal[k][2]),870000,142)
 light((405,-297,540),(0,-193,100),(1,.82,.64),3400000,377)
 light((495,226,353),(0,187,100),(.79,.86,1),3200000,329)
 light((20,0,550),(0,0,58),(.65,.76,1),1150000,550)
 scene.render.filepath=str(qa/'Review.png' if small else a/'FoldedCourtStudy.png')
 bpy.ops.render.render(write_still=True)
if '--preview' in sys.argv or '--study' in sys.argv:study('--preview' in sys.argv)
elif '--audit' not in sys.argv:stage()

def audit():
 import numpy as np
 from mathutils.bvhtree import BVHTree
 from collections import Counter
 tables={}
 for name,(mesh,labels) in pieces.items():
  pts=np.empty((len(mesh.vertices),3),'f');mesh.vertices.foreach_get('co',pts.ravel())
  front=np.array([tuple(f.vertices) for f in mesh.polygons],'i')
  marks=[labels[f.material_index] for f in mesh.polygons]
  p=np.array([[float(x) for x in ln.split()] for ln in (dest/(name+'.tri')).read_text().splitlines()])
  assert p.shape==(len(front),12),name
  assert np.allclose(p[:,3:].reshape(-1,3,3),pts[front[:,[0,2,1]]],atol=.00051)
  assert np.all(np.linalg.norm(np.cross(p[:,6:9]-p[:,3:6],p[:,9:]-p[:,3:6]),axis=1)>.000032)
  assert np.all(p[:,:3]==[swatch(m) for m in marks])
  edges=Counter((int(f[i]),int(f[(i+1)%3])) for f in front for i in range(3))
  assert all(edges[a,b]==edges[b,a]==1 for a,b in edges)
  tables[name]=(np.concatenate((pts,np.ones((len(pts),1),dtype='f')),axis=1),BVHTree.FromPolygons(pts.tolist(),front.tolist(),all_triangles=True),marks)
 with (qa/'Coverage.txt').open('w') as log:
  for k in range(1,5):
   for lod in ('','_lo'):
    bad=Counter();n=0;limits={};miss=Counter();heel=0;steps=0
    for t in range(162):
     stuff=[];foot=[]
     for idx,(key,tr) in enumerate(frames[k,t]):
      p,tree,marks=tables[key+lod]
      m=xform(tr)
      b=p@np.asarray(m,dtype='f').T
      bottom,top,r=float(b[:,2].min()),float(b[:,2].max()),float(np.hypot(b[:,0],b[:,1]).max())
      if idx in (15,16):foot.append(bottom)
      L=limits.setdefault(key,[1000,-1000,0,None])
      if bottom<L[0]:L[0]=bottom;L[3]=t
      L[1]=max(top,L[1]);L[2]=max(r,L[2])
      stuff.append((m.inverted(),tree,marks,key,idx))
     if k!=3:
      steps+=1;heel+=int(abs(min(foot))<1)
     if not (49<=t<=96 or t==0 or t>=136):continue
     at=xform(frames[k,t][1][1])@V((5.25,0,.5))
     for dist in [275,550,1800]:
      for angle in [-45,-35,-20,0,20,35,45]:
       eye=V((cos(radians(angle))*dist,sin(radians(angle))*dist,162-(85 if k==3 else 0)))
       hits=[]
       for inv,tree,marks,key,idx in stuff:
        v=inv@eye
        pt,norm,f,d=tree.ray_cast(v,inv@at-v)
        if f is not None:hits.append(((pt-v).length/(inv@at-v).length,idx,marks[f],key))
       n+=1
       if hits:h,ix,col,key=min(hits)
       else:ix=-1;key='empty';col=''
       if ix!=1 or col!=AA:
        bad[key]+=1;miss[(angle,dist)]+=1
    print(k,lod or 'hi',n-sum(bad.values()),'/',n,bad,miss,'stance',heel,'/',steps,file=log)
    for key,(z,t,r,when) in limits.items():print('  %-28s Z %6.2f..%6.2f  R%6.2f t%d'%(key,z,t,r,when),file=log)
 print('Audit complete',qa/'Coverage.txt')
if '--audit' in sys.argv:audit()
