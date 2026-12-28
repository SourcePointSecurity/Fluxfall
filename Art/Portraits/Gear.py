"""Original studio props. Millimeters stay visible on the deck at 4k. Dimensions in cm."""
from math import pi,cos,sin,radians,atan2
from mathutils import Matrix,Vector
from mathutils.bvhtree import BVHTree
import bmesh
from functools import lru_cache
from Assign import *
PIVOTS=[(0,0,0),(0,0,-50),(0,0,1),(0,-24,-17),(0,24,-17),(16,34,26)]
WORK=['Forward rangefinder','Transfusion carousel','Gravity fork','Spark wheel','Slipstream vane','Sun azimuth','Relay mast','Time escapement','Vector foil','Canopy seed','Ephemeris','Casting hammer']
STEEL='abc3d2';LIP='ebdaaf';DARK='1b2d3b';BASE='375265';EDGE='ba874e';COLD='67e6ff';LIGHT='ff355c'
ACC='f78730 38d69a b297ff ef6339 4685ba f5bf4c 28d1c1 e475d2 41b5e9 90cc6a bda0ec ef8b47'.split()
@lru_cache(None)
def shape(size,bevel,n):
 bm=bmesh.new()
 if n:bmesh.ops.create_cone(bm,cap_ends=True,cap_tris=False,segments=n,radius1=.5,radius2=.5,depth=1)
 else:bmesh.ops.create_cube(bm,size=1)
 for v in bm.verts:v.co=Vector(a*b for a,b in zip(v.co,size))
 if bevel:bmesh.ops.bevel(bm,geom=list(bm.edges),offset=min(bevel,.38*min(size)),segments=1,affect='EDGES')
 bmesh.ops.triangulate(bm,faces=list(bm.faces))
 bm.verts.index_update()
 out=([v.co.copy() for v in bm.verts],[tuple(v.index for v in f.verts) for f in bm.faces]);bm.free()
 return out
def make(k,data):
 groups=[[] for _ in parts]
 # The original rigid renders nest shoulder hardware into the helmets.
 # Space the existing parts on their rails, retaining every original face.
 shifts={3:[('45-47 58-60',0,17)],5:[('44-46 52-54',6,3)],6:[('45-48 62-65',0,10),('49 66',0,17)],
 9:[('126-155',0,12)],11:[('369-371 384-385',0,7),('372-383',0,7)]}
 for j,(obj,i) in enumerate(zip(data,assign(k,data))):
  for sel,dx,dy in shifts.get(k,[]):
   if contains(sel,j):
    n,pts,tri=obj;sign=1 if sum(p[1] for p in pts)>0 else -1
    obj=(n,[(x+dx,y+sign*dy,z) for x,y,z in pts],tri)
  groups[i].append(obj)
 limits=list(map(len,groups))
 def model(label,color,center,size,bevel=.22,n=0,m=None):
  pts,faces=shape(tuple(size),bevel,n)
  if m is None:m=Matrix.Identity(3)
  rgb=tuple(bytes.fromhex(color))
  groups[g].append((label,[tuple(m@p+Vector(center)) for p in pts],[(rgb,*f) for f in faces]))
 def pipe(label,c,a,b,r,n=10,be=.08):
  d=Vector(b)-Vector(a)
  model(label,c,(Vector(a)+Vector(b))*.5,(r*2,r*2,d.length),be,n,Vector((0,0,1)).rotation_difference(d.normalized()).to_matrix())
 def z(c,x,y,z,l,r):pipe('Pressure sleeve',c,(x,y,z-l/2),(x,y,z+l/2),r,12)
 def y(c,x,y,z,l,r):pipe('Gimbal',c,(x,y-l/2,z),(x,y+l/2,z),r,16)
 def x(c,x,y,z,l,r):pipe('Lens',c,(x-l/2,y,z),(x+l/2,y,z),r,14)
 def box(c,pos,size,be=.18,ang=0):model('Shell',c,pos,size,be,0,Matrix.Rotation(-radians(ang),3,'Y'))
 def probe(pos,d):
  pts=[];f=[]
  for _,p,t in groups[g][:limits[g]]:
   b=len(pts);pts+=p;f.extend((u+b,v+b,w+b) for _,u,v,w in t)
  hit=BVHTree.FromPolygons(pts,f,all_triangles=True).ray_cast(Vector(pos),Vector(d))[0]
  assert hit,(k,g,pos)
  return hit
 a=ACC[k]
 # Index tabs keyed into the cradle. Binary identity ridges and centerpiece.
 g=0
 jet=probe((70,0,-57.4),(-1,0,0)).x
 box(BASE,(jet-1.4,0,-57.3),(3.44,16.4,3.50),.42)
 box(STEEL,(jet+.31,0,-57.3),(.72,15.1,3.05),.18)
 box(DARK,(jet+.69,0,-57.3),(.51,13.8,2.75))
 for j in range(4):
  box(a if ((k+1)>>j)&1 else LIP,(jet+1.04,(j-1.5)*3.05,-57.3),(.49,2.33,1.39))
 # Armored pressure coupling overlaps the neck seal under every nod.
 g=1
 z(DARK,0,0,-.8,9,11.35)
 for i in range(4):z(STEEL if i==1 else BASE,0,0,-3.7+1.7*i,1.25,12.2)
 # Bilateral field couplers with exposed piston rods and serial notches.
 for s in (-1,1):
  g=3 if s<0 else 4
  h=probe((75,s*34,-20),(-1,0,0)).x
  box(DARK,(h-.8,s*34,-20),(5.35,10,11),.92)
  box(STEEL,(h+1.77,s*34,-20),(1.64,8.74,9.67),.55)
  box(BASE,(h+2.65,s*34,-20),(1,7.56,8.5),.33)
  def badge(y,z,w,d,ang,c):
   model('Crest',c,(h+3.27,s*34+y,-20+z),(.69,w,d),.16,0,Matrix.Rotation(radians(ang),3,'X'))
  if s==-1 and k not in (1,9):
   for j in range(3):
    badge(0,-2.45+j*2.45,5.82,1.37,-6 if k%2 else 6,a if j!=1 else LIP)
  elif k in (0,4,8):
   for j in (-1,1):
    for side in (-1,1):badge(side*1.37,j*1.61,3.93,1.31,-side*(36 if k!=4 else -36),LIP if j==1 else a)
  elif k in (1,9):
   badge(0,0,2.24,6.64,0,a if s>0 else LIP)
   for j in (-1,1):badge(j*2,0,2,2.23,-j*(0 if k==1 else 34),a if s>0 else LIP)
  elif k in (2,5,7,10):
   for j in (0,90,180,270):badge(1.85*cos(radians(j)),1.85*sin(radians(j)),1.28,3.85,j+45,LIP)
   x(a,h+3.62,s*34,-20,1,1.2)
  else:
   for j in (-1,0,1):badge(j*2.15,0,1.28,5.8,9,a if j==0 else LIP)
  for j in (-1,1):
   z(DARK,h+.8,s*34+j*4.75,-20,8.4,1.05)
   z(EDGE,h+.8,s*34+j*4.75,-20,6,.94+0.24)
  # Machined quick-connect pad projecting from the outermost shell.
  l=probe((0,s*80,-21),(0,-s,0)).y
  for c,dl,r,w in [(DARK,-.7,5.8,3.7),(STEEL,1.25,4.8,1.15),(a,2,4.35,.88),(BASE,2.5,3.32,.7),(LIP,2.99,1.85,.68)]:y(c,0,l+s*dl,-21,w,r)
 # Primary silhouette, keyed by occupation. Secondary vertical cartridge on left.
 g=3
 h=probe((0,-36,80),(0,0,-1)).z
 if h<8:
  box(DARK,(0,-36,h-.2),(11,9,6.4),1.0)
  box(a,(0,-36,h+2.82),(10,8,2.1),.58)
  if k in (0,4,6,8):
   for j in [-1,1]:
    height=24+10*j if k in (0,6) else 12+5*j
    z(BASE,3*j,-36,h+5,4.5,1.72)
    z(STEEL,3*j,-36,h+6.55,1.4,1.85)
    z(DARK,3*j,-36,h+7+height*.5,height+.4,.78)
    z(a,3*j,-36,h+height+6.2,4.1,1.02)
    z(COLD,3*j,-36,h+height+8.28,1.22,.93)
  else:
   for j in (-1,1):
    top=h+11+2*j
    z(BASE,2.35*j,-36,h+6,5.4,2.02)
    z(STEEL,2.35*j,-36,h+7,1.24,2.2)
    z(a,2.35*j,-36,(h+7+top)*.5,top-h-6.6,1.83)
    z(LIP,2.35*j,-36,top,1.26,2.16)
    z(DARK,2.35*j,-36,top+1.2,1.48,1.63)
    z(COLD,2.35*j,-36,top+2,1.0,1.07)
 # Instrument at the right temple. The moving dial sweeps outside the cowl.
 g=2
 yy=probe((16,80,26),(0,-1,0)).y
 assert yy<30,(names[k],yy)
 y(DARK,16,(yy+28)/2,26,31-yy,5.1)
 y(a,16,29,26,3.4,5.57)
 y(STEEL,16,30.75,26,1.64,5.66)
 y(DARK,16,31.84,26,1.12,4.71)
 y(EDGE,16,32.38,26,1.32,2.66)
 # Telescoping sleeve and guard straps along the temple.
 for offset,rad,w,c in [(26.,5.66,1.2,BASE),(27.3,5.61,.61,STEEL),(28,5.57,.39,EDGE)]:
  if offset>yy:y(c,16,offset,26,w,rad)
 for j in range(3):
  box(DARK,(20.39,29,23.75+j*2.25),(2.6,2.72,1.21))
  box(LIP if j==0 else a,(21.76,29,23.75+j*2.25),(.69,1.86,.84))
 # Far-side shield, radio channel and index plate.
 yy=probe((13,-80,23),(0,1,0)).y
 y(BASE,13,yy+1.2,23,5.65,5.46)
 y(STEEL,13,yy-1.87,23,1.44,4.62)
 y(DARK,13,yy-2.67,23,1,3.77)
 for j in range(-1,2):box(a if j else LIP,(13,yy-3.23,23+j*1.88),(4.6,.6,1.12),.19)
 # Helmet top sight unit keyed into the brow. Inset triad with status glass.
 z0=probe((6,0,80),(0,0,-1)).z
 box(BASE,(6,0,z0-.5),(12,8,4.8),.77)
 box(a,(5,0,z0+1.66),(9.71,7.1,2.34),.65)
 for j in range(-1,2):
  box(STEEL,(4.8,j*1.95,z0+2.88),(6.2,1.12,.81))
  x(DARK,12.06,2.26*j,z0+.4,1.7,1.06)
  x(LIGHT if j==0 else COLD,13.,2.26*j,z0+.4,.61,.75)
 # Distinct housing profiles. The recessed electronics mount directly on the top plate.
 if k in (0,3,6,11):
  for s in (-1,1):
   box(EDGE,(6,s*4.3,z0+1.7),(10.7,1.51,2.36),.41)
   for j in range(3):box(STEEL,(3.1+j*2.69,s*4.44,z0+2.83),(1.26,1.81,.91))
 elif k in (1,5,9):
  for j in (-1,1):
   z(EDGE,5,j*3,z0+2.54,1.97,1.96)
   z(COLD,5,j*3,z0+3.77,1.21,1.31)
 elif k in (4,8):
  for j in (-1,1):
   box(a,(.5,j*3.69,z0+2.49),(11,1.38,2.85),.42,-22)
 # Rotating tool. Standard stem and bearing, distinct geometries in the XZ plane.
 g=5
 y(BASE,16,34.2,26,2.8,4.97)
 y(EDGE,16,35.9,26,1.57,4.61)
 y(DARK,16,36.8,26,1,3.68)
 y(a,16,37.35,26,.91,2.78)
 y(STEEL,16,38,26,.89,1.94)
 y(COLD,16,38.55,26,.64,1.23)
 def spoke(angle,r0,r1,width,c=a,thick=2.,depth=34.2):
  v=radians(angle);r=.5*(r0+r1)
  box(c,(16+r*cos(v),depth,26+r*sin(v)),(r1-r0,thick,width),min(.3,width*.22),angle)
 def hoop(rad,thick,c,start=0,end=360,N=24):
  for i in range(N):
   q=[radians(start+(end-start)*t/N) for t in (i,i+1)]
   pipe('Brace',c,*[(16+rad*cos(t),34.2,26+rad*sin(t)) for t in q],thick,7,0)
 if k==0:
  # Vega / hinged prism rangefinder with a telescoping optical stack.
  spoke(0,2,14,3.65,BASE,2.8);spoke(0,3,12,1.32,a,1,35.75)
  for dx,r,w,c in [(12,3.3,5,BASE),(13,3.62,1.32,STEEL),(15.6,3.2,3.72,a),(17.6,2.95,1.3,DARK),(18.3,2.44,.45,LIGHT)]:x(c,16+dx,34.2,26,w,r)
  spoke(172,3,9,2.8,a)
 elif k==1:
  for i in range(4):
   t=90*i;spoke(t,2,9,4,STEEL);spoke(t,4,10,2,a,1.2,35.52)
  hoop(8.8,.62,BASE)
 elif k==2:
  for s in (-1,1):
   spoke(90+19*s,2,17,3.04,a);spoke(90+19*s,10,19,1.52,COLD,1.14,35.55)
   spoke(270+30*s,3,8,2,STEEL)
  hoop(8,.88,LIP,70,110,6)
 elif k==3:
  for i in range(6):
   t=60*i;spoke(t,3,9,3.5,BASE);spoke(t,7,11,2.65,a,2.42);spoke(t,5,9,1.2,LIP,1,35.39)
  hoop(7,.8,EDGE)
 elif k in (4,8):
  for t,l in ([(145,18),(172,14),(200,10)] if k==4 else [(68,15),(96,21),(121,16)]):
   spoke(t,3,l,3,BASE);spoke(t,4,l-.36,1.8,a,1.2,35.5);spoke(t,l-4,l+.7,1.52,COLD)
  spoke(-24,3,8,3,LIP)
 elif k in (5,10):
  hoop(9,.86,EDGE);hoop(12,.64,LIP,36,232,16)
  for j in range(8):
   t=j*45;spoke(t,3,14 if j%2 else 10,1.24,a,1.66)
  spoke(35,2,16,1.6,COLD if k==10 else LIP,1.6,35.68)
 elif k==6:
  spoke(90,3,17,2.7,BASE)
  for z1,w in [(5,15),(10,11),(15,6)]:
   box(a,(16,34.2,26+z1),(w,2.4,2.21))
   box(COLD,(16,35.56,26+z1),(w-2,1,1))
  spoke(-90,3,9,3,EDGE)
 elif k==7:
  hoop(10,.68,a)
  for t in (45,135,225,315):spoke(t,3,11,1.47,LIP)
  for s in (-1,1):box(STEEL,(16,34.2,26+s*7),(13,2.54,2.22))
 elif k==9:
  for i in range(5):
   t=72*i+18;spoke(t,3,10,4,BASE);spoke(t,5,12,2,a,1.3,35.58);spoke(t,8,10,1.88,LIP,1.04,36.34)
 elif k==11:
  spoke(90,3,12,3.,EDGE)
  box(BASE,(16,34.2,37.5),(12,3.6,4.76),.7)
  for s in (-1,1):box(a,(16+s*5,34.2,37.5),(3,4,5.53),.6)
  spoke(-90,3,10,3.7,STEEL)
 return groups,limits

