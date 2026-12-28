"""Check unrelated moving parts using actual Blender BVH and the target's exposed upper body."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from RedoubtPose import *
from mathutils import Vector
from mathutils.bvhtree import BVHTree
def soup(t):
    return BVHTree.FromPolygons(t.reshape((-1,3)).tolist(),np.arange(t.size//3).reshape((-1,3)).tolist(),all_triangles=True)
def mask(i,f,stress=False):
    return [(j,soup(t)) for j,c,t in posed(i,f,stress)]
def collision(i):
    hits={}
    tests=0
    step=11 if '--strict' in sys.argv else 50
    for stress,n in [(False,300),(True,640)]:
        for f in sorted(set(range((199 if not stress and i in (1,2,3) else 0),n,step))|({0,15,64,79,220,246,253,270,279,297} if stress else {72,86,103,195,212,279,287,290,297})):
            parts=mask(i,f,stress)
            for k,(a,v) in enumerate(parts):
                for b,w in parts[k+1:]:
                    tests+=1
                    x=v.overlap(w)
                    if x:hits.setdefault((a,b),[]).append((len(x),f,stress))
    print(CAST[i],tests,'clearance probes')
    print(', '.join('%d-%d %d@%d%s (%d)'%(a,b,max(h)[0],max(h)[1],'!' if max(h)[2]else'',len(h)) for (a,b),h in sorted(hits.items())))
    # Only contact at the following seats is intentional. The engine's thin
    # optical leaders refract through the bottom of its rotating petal hinges.
    allowed=[[(0,1),(0,4),(0,5),(0,6),(0,7),(1,4),(1,5),(1,6)],
             [(0,1),(1,2),(2,3)]+[(3,k)for k in range(4,10)],
             [(0,1),(1,2),(2,3),(2,4),(2,5)],
             [(0,1),(1,2),(2,3),(2,4),(2,5),(2,6),(3,7),(3,8)],
             [(0,1),(0,3),(0,4)],
             [(0,1),(0,2),(0,3),(0,4),(1,2),(1,3)]][i]
    bad=set(hits)-set(allowed)
    if '--strict'in sys.argv:assert not bad,(CAST[i],{k:hits[k][:4]for k in bad})
    return hits
def visibility():
    # Player and a distant attacker stand exactly opposite each other.
    # Sample across a 56x72 cm rectangle on the attacker's head and upper torso.
    worst=(1,None)
    total=seen=0
    for frame in (1,68,173,207,293):
        shell=soup(np.concatenate([t for _,_,t in posed(0,frame)]))
        for a in range(36):
            ang=a*tau/36
            x,y=cos(ang),sin(ang)
            for d in [700,1050,1400,2500]:
                for z in [103,166]:
                    p=Vector((x*d,y*d,z))
                    picked=tries=0
                    for sx in range(-28,29,7):
                        for sz in range(102,175,9):
                            to=Vector((-x*340-sx*y,-y*340+sx*x,sz))-p
                            tries+=1
                            if shell.ray_cast(p,to.normalized(),to.length)[0] is None:picked+=1
                    if picked/tries<worst[0]:worst=(picked/tries,(frame,a,d,z))
                    total+=tries;seen+=picked
    print('Torso sight rays:',seen,'/',total,'minimum',worst)
    assert worst[0]>=.6 and seen>=.9*total
if __name__=='__main__'and '--pairs'not in sys.argv:
    visibility()
    for i in range(6):collision(i)

def details(i,a,b):
    build()
    counts={}
    for f in range(0,640,7):
        parts=dict((j,t)for j,c,t in posed(i,f,True))
        q=soup(parts[a]).overlap(soup(parts[b]))
        if not q:continue
        def names(j):
            seq=[]
            for label,m,v,faces in models[KEYS[i][j]]:
                seq.extend([label+' '+m]*sum(len(face)-2 for face in faces))
            return seq
        la,lb=names(a),names(b)
        for z,y in q:
            pair=(la[z],lb[y])
            counts[pair]=counts.get(pair,0)+1
    print(i,a,b,sorted(counts.items(),key=lambda q:-q[1])[:7])
if __name__=='__main__' and '--pairs'in sys.argv:
    for a,b,c in [(1,2,9),(1,2,4),(1,2,5),(1,2,7),(2,4,6),(3,3,6),(5,1,4),(5,0,5)]:details(a,b,c)
