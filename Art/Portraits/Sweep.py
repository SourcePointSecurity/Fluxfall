import os,sys,json
from pathlib import Path
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here));sys.dont_write_bytecode=True
from Gear import *
def build(v,f,mat):
 return BVHTree.FromPolygons([mat@p for p in v],f,all_triangles=True,epsilon=.025)
def mesh(data):
 pts=[];fs=[]
 for label,p,t in data:
  b=len(pts);pts.extend(map(Vector,p));fs.extend((x+b,y+b,z+b) for _,x,y,z in t)
 return pts,fs
def step(lines):
 transforms=[]
 for i in range(6):
  p,y,r,z=map(float,lines[i*4:i*4+4]);pivot=Vector(PIVOTS[i])
  rot=Matrix.Rotation(radians(y),4,'Z')@Matrix.Rotation(-radians(p),4,'Y')@Matrix.Rotation(-radians(r),4,'X')
  m=Matrix.Translation(pivot+Vector((0,0,z)))@rot@Matrix.Translation(-pivot)
  transforms.append(transforms[[0,0,1,1,1,2][i]]@m if i else m)
 return transforms
samples=open(here/'takes.txt').readlines()
for k,h in enumerate(names):
 g,l=make(k,json.load(open(here/(h+'.json'))))
 shapeList=[mesh(data) for data in g]
 stats={pair:[] for pair in [(1,0),(1,2),(1,3),(1,4),(5,2),(5,1),(5,3),(5,4),(2,3),(2,4)]}
 for frame in [0,3,6,9,12,15,18,21,24,27,30,33,36,42,48,54,60,72,84,96,128,160,192,224,256,288,320,360]:
  t=step(samples[k*722+frame].split()[3:]);b=[build(p,f,mat) for (p,f),mat in zip(shapeList,t)]
  for pair in stats:
   a,c=pair;stats[pair].append(len(b[a].overlap(b[c])))
 assert all(max(v)==0 if a==5 and b!=2 or a==2 and b in (3,4) else min(v)>0 for (a,b),v in stats.items()),h
 print(h,' '.join('%d%d=%d-%d'%(a,b,min(vals),max(vals)) for (a,b),vals in stats.items() if min(vals)==0 or (a==5 and b!=2)))


