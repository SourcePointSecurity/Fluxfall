import sys,json,math
from pathlib import Path
here=Path(__file__).resolve().parent;sys.path.insert(0,str(here));sys.dont_write_bytecode=True
from Gear import *
def hull(entries):
 pts=[];fs=[];owner=[]
 for i,(n,v,t) in enumerate(entries):
  b=len(pts);pts.extend(v)
  for c,x,y,z in t:
   fs.append((b+x,b+y,b+z));owner.append(i)
 return pts,fs,owner
def graph(entries,cut):
 pts,fs,ids=hull(entries)
 tree=BVHTree.FromPolygons(pts,fs,all_triangles=True,epsilon=.016)
 merges=[set() for _ in entries]
 for a,b in tree.overlap(tree):
  i,j=ids[a],ids[b];merges[i].add(j);merges[j].add(i)
 # QA accidental unseated added pieces, excluding inaccessible fully inset surfaces
 seen=set(range(cut));queue=list(seen)
 for i in queue:
  for j in merges[i]-seen:
   seen.add(j);queue.append(j)
 return [(entries[j][0],tuple(round(sum(p)/len(p),2) for p in zip(*entries[j][1]))) for j in range(cut,len(entries)) if j not in seen]
def test(k,h):
 g,l=make(k,json.load(open(here/(h+'.json'))))
 for b in range(5):
  a=graph(g[b]+(g[5] if b==2 else []),l[b])
  assert not a,(h,b,'isolated',len(a),a[:6])
 # Swept tool axis is Y through (16,34,26); enumerate contact with head shell, never the bearing body.
 e=g[2][:l[2]]
 d,v,ids=hull(e)
 tree=BVHTree.FromPolygons(d,v,all_triangles=True)
 d,v,jd=hull(g[5]);pivot=Vector(PIVOTS[5]);d=[Vector(pt)-pivot for pt in d]
 near=set()
 for a in range(0,360,5):
  rot=Matrix.Rotation(radians(-a),3,'Y')
  cloud=BVHTree.FromPolygons([rot@p+pivot for p in d],v,all_triangles=True)
  near.update((e[ids[t]][0],jd[u]) for t,u in tree.overlap(cloud))
 assert not near,(h,'contact',sorted(near)[:4])
for k,h in enumerate(names):test(k,h)
print('PASS tool sweep and component bonds')


