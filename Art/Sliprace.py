"""Sliprace hydraulic course. Blender 5.3, cm. -- --study renders the active machine."""
import bpy,math,sys,os,csv
from math import cos,sin,pi,radians
from pathlib import Path
from mathutils import Vector as V,Matrix as M
sys.dont_write_bytecode=True
bpy.context.preferences.filepaths.save_version=0
a=Path(__file__).resolve().parent
root=a.parent
qa=root.parent/'QA' if root.name=='Runtime' else root/'Saved/Verification/Spillway'
dest=root/'Content/Models'
qa.mkdir(exist_ok=True,parents=True)
dest.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.render.threads_mode='FIXED'
scene.render.threads=1

AA='ff355c';BB='fff0ff'
iron='272638'; carbon='121d32';gold='fcd279';brass='c77538';jade='14a7a3';navy='14516b';shell='f1e5b4';scarlet='b23627';ink=carbon;soft=iron; K=1;low=False
pal={1:('','','63e5ed','8dfff0')}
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

# Positive X faces the starting plate. The bearing sits 93 cm above grade.
def annulus(c,at,dx,r0,r1,a0=0,a1=2*pi,n=48,axis=X):
 start=len(verts);closed=abs(a1-a0-2*pi)<1.e-6
 A=V(axis);B=V(Y if tuple(axis)==X else X)
 C=A.cross(B)
 for i in range(n+1-int(closed)):
  t=a0+(a1-a0)*i/n
  D=B*cos(t)+C*sin(t)
  for r,d in [(r0,-1),(r1,-1),(r1,1),(r0,1)]:verts.append(V(at)+A*dx*d+D*r)
 for i in range(n):
  j=0 if closed and i==n-1 else i+1
  for k in range(4):
   l=(k+1)%4
   face(c,start+4*i+k,start+4*j+k,start+4*j+l,start+4*i+l)
 if not closed:
  face(c,*[start+k for k in range(4)])
  face(c,*[start+4*n+k for k in (3,2,1,0)])
def sluice():
 # The beveled bronze sill is also the drain channel. Paired siphons
 # carry pressure into the two curved pipes that frame the spray wheel.
 plate(iron,[(0,0,.3,94,39),(0,0,5,101,44),(0,0,15,94,32)],Y,brass)
 plate(navy,[(0,0,12,79,33),(-6,0,25,62,26),(-9,0,51,32,21)],Y,gold)
 for side in (-1,1):
  s=side
  loft(iron,[(-5,s*68,5,24,26),(-6,s*69,15,30,27),(-7,s*72,27,21,20),(-8,s*78,103,12,16),(-10,s*67,127,9,8)],Y,8,edge=gold)
  tube=[(6,89*s,18),(2,96*s,37),(-3,96*s,93),(-5,88*s,124),(-4,69*s,141),(-4,52*s,156),(-4,31*s,161)]
  line(brass,tube,5.6,n=9)
  for p in tube[1:-1]: orb(gold,*p,6.65,n=8)
  for z in (38,85):
   disc(iron,-1,s*96,z,8,8,10,Z)
   disc(jade,-1,s*96,z+1,8.8,3,10,Z)
  loft(navy,[(14,s*79,26,17,11),(11,s*82,47,12,9),(8,s*79,98,8,7),(6,s*83,118,4,5)],X,7,edge=shell)
  spark(BB,19,s*81,74,4,23)
  disc(iron,17,s*72,22,16,20,12)
  disc(brass,28,s*72,22,13,6,12)
  disc(navy,32,s*72,22,10,5,12)
  for k in range(4):
   t=k*pi*.5
   shaft(gold,(34,72*s,22),(37,72*s+10*cos(t),22+10*sin(t)),1.42,n=6)
  disc(AA,36,s*72,22,4.5,3,8)
  line(brass,[(-8,s*52,21),(-21,s*64,66),(-23,s*55,123),(-15,s*30,165)],4)
 # Deep ring with open sectors to retain sightlines.
 annulus(iron,(-4,0,93),11,48,64,n=36)
 annulus(jade,(5,0,93),4,53,61,n=36)
 annulus(gold,(-14,0,93),1.7,52,61,n=36)
 for k in range(8):
  theta=pi*k/4
  shaft(navy,(-3,12*cos(theta),93+12*sin(theta)),(-3,50*cos(theta),93+50*sin(theta)),4,n=6)
  disc(brass,-17,57*cos(theta),93+57*sin(theta),4.2,4,8)
 disc(iron,-7,0,93,19,34,16)
 disc(brass,18,0,93,7.7,21,14)
 disc(AA,-25,0,93,13,5,12)
 # Score housings, left to right. An empty cup has an open collar.
 shaft(iron,(-8,-54,159),(-8,54,159),5)
 for k in [-1,0,1]:
  z=171 if k else 182;y=39*k
  shaft(brass,(-7,y,155),(-7,y,z),4)
  disc(iron,-8,y,z,17.8,12,12)
  disc(brass,0,y,z,16,6,12)
  disc(navy,3,y,z,13,5,12)
  for j in range(2-k):
   shaft(gold,(7.4,y+(j-(1-k)*.5)*5,z+11),(8,y+(j-(1-k)*.5)*5,z+15),1.32,n=5)
def coin():
 # A separate score lamp. The jewel darkens inside its brass housing on a miss.
 disc(iron,0,0,0,10.5,5,12)
 disc(gold,2,0,0,10,3,12)
 disc(AA,4,0,0,8.25,4,12)
 spark(shell,7,0,0,2,6,1.4)

def rotor():
 annulus(brass,(0,0,0),4,50.5,54,n=40)
 annulus(iron,(2,0,0),4,31,37,n=40)
 for k in range(10):
  t=2*pi*k/10;v=V((0,cos(t),sin(t)));u=V((0,-sin(t),cos(t)))
  def p(x,r,a):return tuple(V(X)*x+v*r+u*a)
  loft(navy,[(*p(-2,12,-2),6,4),(*p(-1,27,3),8,4),(*p(3,45,12),10,5),(*p(9,56,11),12,3)],X,6,edge=brass)
  loft(jade,[(*p(2,22,0),4,4),(*p(9,41,4),5,8),(*p(13,53,1),3,10),(*p(13,60,-3),1,8)],X,6,edge=shell)
  line(gold,[p(6,19,0),p(13,42,6),p(15,56,8)],1.37)
  disc(brass,*p(15,52,6),3.36,4,8)
  annulus(AA,(7,0,0),1,32,34,t+.30,t+.58,4)
 annulus(gold,(10,0,0),1.55,15,22,n=24)
 disc(iron,2,0,0,18,22,16)
 disc(brass,12,0,0,15,7,16)
 disc(navy,16,0,0,12,4,16)
 disc(AA,19,0,0,10.8,5,16)
 spark(shell,22,0,0,5.1,9.1,1.2)
 for k in range(8):
  a=k*pi/4
  disc(navy,13,18*cos(a),18*sin(a),2,4.1,6)


def grate():
 # The view from the wheel looks toward +X. The standing player looks back
 # along -X, hence all the inset barrel chevrons point in the -X direction.
 for c,x,y,z,w,r0,r1 in [(iron,0,0,2,1.88,101,145),(brass,0,0,4,1.2,139,145),(jade,0,0,4,1.2,102,110)]:
  annulus(c,(x,y,z),w,r0,r1,n=48,axis=Z)
 for i in range(24):
  t=i*pi/12
  annulus(navy,(0,0,5),1.2,111,137,t+.025,t+.241,3,Z)
  annulus(AA,(0,0,7),.7,114,124,t+.041,t+.20,3,Z)
  x=132*cos(t+.12);y=132*sin(t+.12)
  shaft(gold,(x,y,6),(x,y,8),2.2,n=6)
 for i in range(-4,5):
  y=i*20;h=(109**2-y*y)**.5
  shaft(iron,(-h,y,2.4),(h,y,2.4),2.3,n=6)
 for s in (-1,1):
  for i in (-1,0,1):
   shaft(navy,(i*31-18,0,5),(i*31+10,s*39,5),7,n=4)
   shaft(AA,(i*31-18,0,10),(i*31+10,s*39,10),3.8,n=4)
  for i in (-1,1):
   x=i*63;y=s*111
   disc(iron,x,y,7,10,6,8,Z)
   disc(brass,x,y,9,8.5,5,8,Z)

def tide():
 # Width 268 cm, height 42 cm. Foaming slats leave negative space when
 # scaled up into the divided second wall. Front faces the player (+X).
 for Layer,c in enumerate((navy,jade,AA)):
  strip=[]
  for i in range(33):
   y=-134+i*8.375;f=i*.69
   strip.append((-4+Layer*3+2*cos(f),y,8+Layer*13+(1+Layer)*sin(f),4.-Layer*.65,5-Layer))
  loft(c,strip,X,6)
 for j in range(-6,7):
  y=j*20
  leaf(jade,[(2,y-2,6,3,4),(6,y+1,17,4,4),(4,y+4,32,2,4)],X)
  u=3*sin(j*.9)
  leaf(shell,[(0,y-3,29+u,4,3),(6,y,34+u,5,6),(11,y+2,37+u,3,4)],X)
  if j%3==0:
   line(BB,[(11,y-8,18),(11,y,28),(11,y+8,18)],2.1,n=5)
def spray():
 # Separate crest of salt droplets moves up and out along the leading edge.
 for k in range(-7,8):
  y=k*17.;z=3.6+sin(k*.76)*2.
  leaf(AA if k%3==0 else shell,[(0,y,0,1.4,1.7),(1,y,z,2.2,2.),(3,y+1,z+3,.5,.6)],X)
  shaft(BB,(2,y+3,z-1),(3,y+5,z),.88,n=5)

def fmt(v):
 s=('%.3f'%v).rstrip('0').rstrip('.')
 return s if s!='-0' else '0'
def bake(name):
 global faces,verts
 verts=[];faces=[]
 globals()[name]()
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
 key='sliprace_'+name
 data=('\n'.join(lines)+'\n').encode()
 assert len(lines)<=9300 and len(data)<1024**2
 if '--verify' in sys.argv:assert (dest/(key+'.tri')).read_bytes()==data,key
 else:(dest/(key+'.tri')).write_bytes(data)
 mesh=bpy.data.meshes.new(key)
 mesh.from_pydata(verts,[],[idx for c,idx in faces])
 assert not mesh.validate()
 for c in labels:mesh.materials.append(material(c))
 for f,(c,idx) in zip(mesh.polygons,faces):f.material_index=labels.index(c)
 mesh.update()
 pieces[key]=(mesh,labels)
 assert AA in labels and len(labels)<=10,(name,labels)
 print(key,len(faces),len(labels))

for name in ("sluice","rotor","coin","grate","tide","spray"):bake(name)

from mathutils.bvhtree import BVHTree
from collections import Counter
# Reread all exported triangles to check winding, precision, ranges and
# the two dynamic material mask codes against the Slate geometry reader.
trees={}
for key,(m,tags) in pieces.items():
 records=(dest/(key+'.tri')).read_text().splitlines()
 winding=Counter()
 assert len(records)==len(m.polygons)
 for i,p in enumerate(m.polygons):
  row=list(map(float,records[i].split()))
  assert len(row)==12
  assert row[:3]==list(swatch(tags[p.material_index]))
  a0,b,c0=tuple(p.vertices)
  for j,k in enumerate((a0,c0,b)):
   assert (m.vertices[k].co-V(row[3+j*3:6+j*3])).length<.000905
   winding[p.vertices[j],p.vertices[(j+1)%3]]+=1
  assert (V(row[6:9])-V(row[3:6])).cross(V(row[9:])-V(row[3:6])).length_squared>1.e-9
  if row[0]==255:assert tags[p.material_index] in (AA,BB)
 assert all(winding[a,b]==winding[b,a]==1 for a,b in winding)
 assert max(abs(q) for v in m.vertices for q in v.co)<(201. if key=="sliprace_sluice" else 154.)
 trees[key]=BVHTree.FromPolygons([v.co for v in m.vertices],[p.vertices[:] for p in m.polygons],all_triangles=True)
def emit(key,pos):
 mesh,tags=pieces['sliprace_'+key]
 part=bpy.data.objects.new(key,mesh)
 scene.collection.objects.link(part);part.location=pos
 return part
origin=V((28,0,93))
emit('sluice',(0,0,0))
rot=emit('rotor',origin)
for i in (-1,0,1):emit('coin',(9,-i*39,171 if i else 182))
emit('grate',(1310,0,0))
# Check through the full spin. The bore is deliberately nested on
# its shaft. Blades may never pass through the housing or three lamps.
shellTree=trees['sliprace_sluice']
rotMesh=rot.data
radial=[i for i,v in enumerate(rotMesh.vertices) if math.hypot(v.co.y,v.co.z)>22]
bladeFaces=[p.vertices[:] for p in rotMesh.polygons if max(math.hypot(rotMesh.vertices[j].co.y,rotMesh.vertices[j].co.z) for j in p.vertices)>24]
assert min(rotMesh.vertices[j].co.x+28 for j in radial)>12.
assert max(rotMesh.vertices[j].co.z+93 for j in radial)<158
for frame in range(0,360,5):
 pose=M.Translation(origin)@M.Rotation(radians(frame),4,'X')
 ob=BVHTree.FromPolygons([pose@v.co for v in rotMesh.vertices],bladeFaces,all_triangles=True)
 bad=shellTree.overlap(ob)
 if bad:
  aMesh=pieces["sliprace_sluice"][0]
  print("Overlap",frame,len(bad),[(tuple(round(k,1) for k in aMesh.polygons[i].center),tuple(round(k,1) for k in pose@rotMesh.vertices[bladeFaces[j][0]].co))for i,j in bad[:4]])
  raise AssertionError(frame)
 for center in ((9,-39,171),(9,0,182),(9,39,171)):
  assert not ob.find_nearest(V(center),11)[0]
print("72 bearing rotations clear")
scene.frame_start=1;scene.frame_end=270;scene.render.fps=30
scene.timeline_markers.new("Prime",frame=1)
scene.timeline_markers.new("Leap",frame=32)
scene.timeline_markers.new("Split",frame=122)
scene.timeline_markers.new("Rush",frame=212)
def keyframe(part,frame,loc,scale):
 part.location=loc;part.scale=scale
 part.keyframe_insert(data_path='location',frame=frame)
 part.keyframe_insert(data_path='scale',frame=frame)
for i in range(2):
 tide=emit('tide',(0,0,0));spray=emit('spray',(0,0,0))
 for frame in range(1,271):
  beat=(frame-1)//90;age=((frame-1)%90)/30.
  speed=1207./(1.62,1.83,1.26)[beat]
  x=103.+speed*(age-1.02)
  lo,hi=((-268.,-251.) if not i else (-45.,268.)) if beat==1 else ((-268.,0.) if not i else (0.,268.))
  width=(hi-lo)/268.;mid=(hi+lo)/2
  h=124./42 if beat==1 else 1.
  wave=.0001 if x<103 or x>1565 else 1
  if wave<1:x=-400;z=-150
  else:z=1
  angle=(age*3.4+.5*i)%1.;rise=4*angle*(1-angle)
  keyframe(tide,frame,(x,mid,z),(wave,wave*width,wave*h))
  keyframe(spray,frame,(x+speed*.028*angle,mid,z+33*h+13*rise),(wave,wave*width,wave*(.12+rise)))
  if i==0:
   rot.rotation_euler.x=radians(-frame*3.9)
   rot.keyframe_insert(data_path='rotation_euler',frame=frame)
scene.frame_set(43)
if '--verify' in sys.argv:
 assert len(pieces)==6
 print('Sliprace PASS meshes=6 frames=270')
elif '--study' not in sys.argv and '--preview' not in sys.argv:
 bpy.context.preferences.filepaths.save_version=0
 bpy.ops.wm.save_as_mainfile(filepath=str(a/'Sliprace.blend'),compress=True)
else:
 small='--preview' in sys.argv
 scene.render.engine='CYCLES'
 scene.cycles.device='CPU'
 scene.cycles.samples=5 if small else 18
 scene.cycles.use_denoising=True
 scene.cycles.max_bounces=4
 scene.render.resolution_percentage=100
 scene.render.resolution_x=840 if small else 1400
 scene.render.resolution_y=552 if small else 920
 scene.view_settings.view_transform='AgX'
 scene.view_settings.look='AgX - Medium High Contrast'
 sc=bpy.data.worlds.new('Coastal drift');sc.color=(.47,.62,.9);scene.world=sc
 bpy.ops.mesh.primitive_plane_add(size=18000)
 bpy.context.object.data.materials.append(material('192538'))
 def area(pt,at,color,flux,size):
  bpy.ops.object.light_add(type='AREA',location=pt)
  o=bpy.context.object;o.rotation_euler=(V(at)-V(pt)).to_track_quat('-Z','Y').to_euler()
  o.data.color=color;o.data.energy=flux;o.data.size=size
 bpy.ops.object.camera_add(location=(354,-165,180))
 cam=bpy.context.object;cam.rotation_euler=(V((3,0,96))-cam.location).to_track_quat('-Z','Y').to_euler();cam.data.lens=43
 scene.camera=cam
 area((180,-200,380),(5,-42,90),(1.,.85,.7),1750000,255)
 area((214,201,160),(18,29,100),(.7,.85,1.),1290000,216)
 area((-155,103,263),(10,32,86),(.37,.83,1.),2300000,235)
 scene.render.filepath=str(qa/'Sluice.png' if small else a/'Sliprace.png')
 bpy.ops.render.render(write_still=True)
