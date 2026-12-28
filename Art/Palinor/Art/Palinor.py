"""Build the articulated Bell Keeper from indexed, flanged brasswork and corroded armor.
Run in Python 3.10+ or Blender's Python before importing the preview scene."""
from pathlib import Path
from math import *
import re,collections,json,hashlib
H=Path(__file__).resolve().parents[1]
out=H/'Content/Models';out.mkdir(exist_ok=True,parents=True)
names=re.findall('"keeper_([^"]+)"',(H/'Source/Flux/KeeperParts.h').read_text())
mesh={}
mid,lit='ff355c','fff0ff'
iron,deep,patina,turq,brass,gold,pale,rust,wine='13232d 183b41 276261 47a698 ad6938 e5ab59 f3dd9b 753e31 752731'.split()
P=(0,0,0)
def add(a,b):return tuple(x+y for x,y in zip(a,b))
def mul(a,t):return tuple(x*t for x in a)
def sub(a,b):return add(a,mul(b,-1))
def cross(a,b):return tuple(a[i]*b[j]-a[j]*b[i] for i,j in [(1,2),(2,0),(0,1)])
def length(a):return hypot(*a)
def unit(a):return mul(a,1/length(a))
def pick(k):
 global faces
 assert k not in mesh
 faces=mesh[k]=[]
def tri(c,a,b,d):
 v=[tuple(round(x,3) for x in t) for t in (a,b,d)]
 assert length(cross(sub(v[1],v[0]),sub(v[2],v[0])))>.001
 faces.append((c,*v))
def quad(c,a,b,d,e):
 tri(c,a,b,d);tri(c,d,e,a)
def lathe(p,profile,col,n=16,x=False,sc=(1,1,1),phase=0):
 def pt(r,h,j):
  a=phase+tau*j/n
  pos=(h,r*cos(a),r*sin(a)) if x else (r*cos(a),r*sin(a),h)
  return add(p,tuple(v*s for v,s in zip(pos,sc)))
 for k,((r,h),(t,g)) in enumerate(zip(profile,profile[1:])):
  c=col[k%len(col)] if type(col)!=str else col
  for j in range(n):
   a,b,d,e=pt(r,h,j),pt(r,h,j+1),pt(t,g,j+1),pt(t,g,j)
   if r:tri(c,a,b,d)
   if t:tri(c,d,e,a)
def band(p,r,h,c,x=False,n=16,t=1):
 lathe(p,[(r-t,-h/2),(r,-h/2),(r,h/2),(r-t,h/2),(r-t,-h/2)],c,n,x)
def bolt(p,r,c,x=False,n=6,sz=1):
 lathe(p,[(0,-r),(r,-r*.34),(r,.48*r),(.62*r,.87*r),(0,.87*r)],c,n,x,(sz,1,1) if x else (1,1,sz))
def bar(a,b,w,h,c,guide=(0,0,1)):
 d=unit(sub(b,a))
 u=unit(cross(d,guide) if length(cross(d,guide))>.02 else cross(d,(0,1,0)))
 v=cross(d,u)
 A,B=[[add(p,add(mul(u,x*w/2),mul(v,y*h/2))) for x,y in ((1,1),(-1,1),(-1,-1),(1,-1))] for p in (a,b)]
 quad(c,*A[::-1]);quad(c,*B)
 for i in range(4):quad(c,A[i-1],A[i],B[i],B[i-1])
def circle(r,h,a,x=False):return (h,r*cos(a),r*sin(a)) if x else (r*cos(a),r*sin(a),h)
def rays(n,a=0):
 for j in range(n):yield j,a+j*tau/n
def rim(r,h,w,c,x=False,n=20):
 for j,a in rays(n):bar(circle(r,h,a,x),circle(r,h,a+tau/n,x),w,w,c,(1,0,0) if x else (0,0,1))
def ball(p,r,c,x=False,sc=(1,1,1),n=12):
 lathe(p,[(0,-r),*( (r*cos(a*pi/6),r*sin(a*pi/6))for a in (-2,-1,0,1,2)),(0,r)],c,n,x,sc)

pick('hull')
lathe(P,[(0,-119),(67,-119),(91,-113),(97,-100),(95,-91),(88,-87),(77,-62),(74,-22),(83,30),(80,67),(64,86),(59,94),(0,94)],
 [iron,rust,brass,gold,iron,patina,deep,patina,deep,patina,gold,iron],24)
for r,h,w,c in [(94,-109,4,brass),(96,-93,4,pale),(78,-61,6,brass),(76,-28,4,gold),(84,27,4,brass),(82,63,6,brass),(67,84,5,gold)]:band((0,0,h),r,w,c,False,24,4)
for j,a in rays(16,pi/16):
 for r,h,s,z in [(95,-94,76,-50),(76,-50,75,-15),(75,-15,83,30),(83,30,80,68),(80,68,60,87)]:
  bar(circle(r,h,a),circle(s,z,a),6,4,brass if j%2 else turq)
 bolt(circle(95,-103,a),3.8,gold)
 bolt(circle(82,49,a),4,brass)
 bar(circle(84,-69,a),circle(92,-88,a),9,4,iron)
for j,a in rays(12):bar(circle(70,-117,a),circle(84,-133,a),20,7,deep)

pick('sun')
ball(P,35,mid,True,(1,1,1),20)
for r,h,w,c in [(43,-5,10,iron),(45,1,5,gold),(38,17,5,brass),(31,21,3,deep),(24,28,2,pale),(14,34,2,gold)]:band((h,0,0),r,w,c,True,24,3)
for j,a in rays(12):
 bar(circle(40,10,a,True),circle(27,26,a+.11,True),4,5,gold)
 bolt(circle(38,17,a,True),2.6,pale,True)
bolt((34,0,0),9,pale,True,10,.44)
for side,sign in [('l',-1),('r',1)]:
 pick('shutter_'+side)
 # Recessed radial leaves fold around the glass emitter.
 def leaf(deg,r,h):
  a=radians(deg*sign)
  return h,abs(sin(a))*r*sign,cos(a)*r
 for j in range(12):
  a=j*15;b=a+15
  face=[leaf(a,8,35),leaf(a,52,14),leaf(b,52,14),leaf(b,8,35)]
  quad(patina if j%2 else deep,*(face if sign==-1 else face[::-1]))
  bar(leaf(a,10,35),leaf(a,51,17),3,3,brass,(1,0,0))
  bar(leaf(a,53,15),leaf(b,53,15),8,8,gold,(1,0,0))
  bar(leaf(a,44,21),leaf(b,44,21),3,4,turq,(1,0,0))
  if j%2==0:bolt(leaf(a+7.5,49,19),3,pale,True)
 bar((35,0,-52),(35,0,52),5,5,gold)
 for k in range(4):
  bar((15,sign*46,12-8*k),(-31,sign*65,18-11*k),7,7,brass if k%2 else deep)

pick('weight')
ball(P,33,mid,True,n=20)
lathe(P,[(0,-58),(9,-51),(10,-35),(35,-31),(39,-25),(37,-21),(31,-20)],[gold,iron,deep,gold,brass,iron],16)
lathe(P,[(32,20),(36,21),(35,27),(27,35),(18,45),(11,47),(10,54),(0,54)],[iron,gold,deep,patina,gold,brass,iron])
for j,a in rays(10):
 if cos(a)<.7:bar(circle(33,23,a),circle(36,-24,a),4,4,brass)
 bolt(circle(32,30,a),3.4,gold)
band((0,0,41),23,3,brass,n=16,t=5)
band((30,0,0),19,6,pale,True,n=16,t=4)
bolt((34,0,0),10,lit,True,12,.36)
pick('toll')
band((18,0,0),43,7,iron,True,32,5)
band((22,0,0),42,2,gold,True,32,3)
for j,a in rays(16):
 bar(circle(40,20,a,True),circle(53 if j%4==0 else 46,23,a,True),6,5,brass,(1,0,0))
 bolt(circle(42,25,a,True),3 if j%2 else 4,mid,True,5,.6)

pick('halo')
for r,h,w,c in [(149,0,7,brass),(155,3,3,gold),(143,-4,5,iron),(135,2,2,turq)]:rim(r,h,w,c,True,48)
for j,a in rays(48):
 bar(circle(137,4,a,True),circle(161+(20 if j%4==0 else 1),6,a,True),7 if j%4==0 else 3,6,gold if j%4==0 else patina,(1,0,0))
 if j%4==0:
  bolt(circle(150,10,a,True),7,mid,True,8,.65)
  for s in (-1,1):
   bar(circle(150,1,a+s*.095,True),circle(179,1,a,True),3,4,brass,(1,0,0))
for j,a in rays(4,.785):bar(circle(35,-8,a,True),circle(146,-8,a,True),6,7,iron,(1,0,0))
for k,r in [('equator',126),('ecliptic',111)]:
 pick(k)
 rim(r,0,4,gold if k=='equator' else turq,True,48)
 rim(r-7,0,2,brass,True,48)
 for j,a in rays(20):
  bar(circle(r-10,2,a,True),circle(r+5,2,a,True),3,5,brass,(1,0,0))
  if not j%5:ball(circle(r,1,a,True),8,pale,n=8)

pick('plinth')
lathe(P,[(0,-9),(106,-9),(119,-5),(119,1),(110,6),(98,7),(0,7)],[iron,deep,brass,gold,deep,patina],48)
for r,h,w,c in [(114,4,2,gold),(95,7,3,brass),(72,7,4,deep)]:rim(r,h,w,c,n=48)
for j,a in rays(36):
 bar(circle(88,8,a),circle(108,8,a),9 if not j%3 else 4,2,pale if j%3==0 else iron)
 if j%6==0:bolt(circle(115,5,a),5,lit)

pick('boot')
lathe((13,0,0),[(0,0),(33,0),(37,9),(36,20),(28,32),(19,43),(0,43)],[iron,rust,brass,patina,deep,iron],12,sc=(1.5,1,1))
for x in (-14,0,14,28,42):
 bar((x,-28,25),(x,28,25),6,6,gold)
for sign in (-1,1):
 bolt((19,sign*31,19),7,brass)
pick('piston')
lathe(P,[(0,0),(23,0),(27,4),(27,16),(21,18),(21,48),(24,52),(24,62),(15,65),(15,93),(25,96),(25,100),(0,100)],
 [iron,brass,gold,iron,patina,gold,deep,brass,pale,iron,brass,iron],12,True)
for x in range(22,48,6):band((x,0,0),24,3,brass,True,12,4)
pick('stay')
lathe(P,[(0,0),(8,0),(8,37),(10,39),(10,46),(6,47),(6,91),(8,94),(8,100),(0,100)],[iron,deep,gold,brass,iron,pale,deep,brass,iron],8,True)
pick('epaulette')
lathe(P,[(0,-38),(45,-34),(48,-29),(48,-22),(43,-18),(43,7),(40,23),(29,33),(18,42),(0,42)],
 [iron,deep,brass,gold,deep,patina,turq,brass,gold],12)
for j,a in rays(12):
 bar(circle(45,-20,a),circle(41,25,a),5,5,brass)
 bar(circle(41,25,a),circle(19,42,a),4,4,gold)
 bolt(circle(44,4,a),5,gold)
for r,x,c in [(27,38,iron),(23,42,brass),(17,47,turq)]:band((x,0,0),r,8,c,True,12,7)
bolt((48,0,0),13,lit,True,8,.32)
pick('davit')
for h in (-12,12):
 bar((0,0,h),(98,0,h),14,8,brass)
 bar((4,-3,h-3),(97,-3,h-3),6,6,pale)
for i in range(5):
 bar((i*18,0,12),(i*18+18,0,-12),8,7,deep)
bolt((100,0,0),18,deep,False,10)
band((100,0,0),19,7,gold,n=12,t=3)
pick('chain')
bar(P,(100,0,0),3,4,iron)
for k in range(8):
 def link(a):
  return (6+k*12.5+9*cos(a),5*sin(a) if k%2 else 0,5*sin(a) if not k%2 else 0)
 for j,a in rays(8):
  bar(link(a),link(a+tau/8),3.4,3.4,brass if k%2 else gold,(0,0,1) if k%2 else (0,1,0))

pick('helm')
lathe(P,[(0,-50),(48,-50),(55,-44),(54,-39),(47,-36),(58,-19),(60,7),(50,30),(37,42),(19,49),(0,49)],
 [iron,brass,gold,iron,deep,patina,patina,turq,deep,gold],18)
for j,a in rays(12):
 bar(circle(60,-3,a),circle(49,32,a),5,5,brass)
 bar(circle(49,32,a),circle(17,49,a),5,4,gold)
 bolt(circle(56,16,a),4,gold)
for x,r,c in [(48,40,iron),(54,39,brass),(59,34,gold),(64,31,deep)]:
 band((x,0,0),r,7,c,True,24,6)
ball((64,0,0),29,iron,True,(.25,1,1))
ball((71,0,2),22,lit,True,(.24,1,.37))
for h in (-13,14):bar((74,-23,h),(74,23,h),4,5,brass)
for y in (-18,-8,8,18):bar((76,y,-15),(76,y,17),3,3,gold)
for sign in (-1,1):
 ball((1,sign*55,0),21,brass,n=10)
 bar((21,sign*45,4),(8,sign*65,37),11,12,gold)
 bolt((8,sign*65,38),7,pale)
pick('beard')
for i in range(-5,6):
 p=(12,6*i,-5-abs(i))
 q=(25-abs(i)*2,8*i,-31)
 r=(28-abs(i)*2,8*i,-56+abs(i)*4)
 bar(p,q,5,6,brass)
 bar(q,r,5,5,pale if i%2 else gold)
 bolt(r,3.4,turq,True)
pick('crown')
lathe(P,[(0,-7),(22,-7),(23,8),(18,12),(12,15),(0,40)],[iron,brass,gold,deep,brass],12)
for j,a in rays(8):
 bar(circle(19,6,a),circle(31,37-9*(j%2),a),6,5,gold)
 bolt(circle(31,37-9*(j%2),a),5,lit)
pick('mantle')
for i in range(-4,5):
 p=(0,i*6,0)
 q=(-22+(i%2)*5,i*7,-80)
 r=(-26+(i%2)*5,i*8,-198+abs(i)*9)
 bar(p,q,9,6,wine if i%2 else rust)
 bar(q,r,9,6,wine if i%2 else rust)
 bar(add(r,(0,0,13)),r,10,7,gold)
 bolt(r,5,brass)

assert set(names)==set(mesh)
def fmt(v):return str(int(v)) if int(v)==v else str(v)
counts={}
for k,faces in mesh.items():
 assert (mid in {t[0] for t in faces})==(k in ('sun','weight','toll','halo')),k
 assert len(set(t[0] for t in faces))<=10 and len(faces)<9300
 path=out/f'keeper_{k}.tri'
 def row(t):
  c,a,b,d=t
  return ' '.join(fmt(x) for x in (*bytes.fromhex(c),*a,*d,*b))
 payload=('\n'.join(map(row,faces))+'\n').encode('ascii')
 assert len(payload)<=1024**2
 path.write_bytes(payload)
 counts[path.name]=[len(faces),names.count(k),hashlib.sha256(payload).hexdigest()]
(H/'Art/Manifest.json').write_text(json.dumps(counts,indent=1)+'\n')
print(len(mesh),'files',len(names),'joints',sum(len(mesh[k]) for k in names),'faces')
