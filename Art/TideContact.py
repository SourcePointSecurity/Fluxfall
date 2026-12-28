"""Report mechanically isolated solids in the exported triangle stream."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from TidePose import *
from mathutils.bvhtree import BVHTree
from collections import Counter
def audit(i,frame):
    def soup(t):
        return BVHTree.FromPolygons(t.reshape((-1,3)).tolist(),np.arange(t.size//3).reshape((-1,3)).tolist(),all_triangles=True)
    parts=[]
    for j,c,t in posed(i,frame):
        offset=0
        key=KEYS[i][j]
        for label,m,v,faces in models[key]:
            count=sum(len(face)-2 for face in faces)
            q=t[offset:offset+count];offset+=count
            lo=q.min(axis=(0,1));hi=q.max(axis=(0,1))
            parts.append((j,key,label,m,q,soup(q),lo,hi))
    lo=np.array([p[6]for p in parts]);hi=np.array([p[7]for p in parts])
    visited=set()
    def fill(root):
        queue=[root];visited.add(root)
        for n in queue:
            for k in np.nonzero(((lo<=hi[n])&(hi>=lo[n])).all(axis=1))[0]:
                if k in visited:continue
                if parts[n][5].overlap(parts[k][5]):
                    visited.add(k);queue.append(k)
        return queue
    matches=[fill(x)for x in range(len(parts)) if x not in visited]
    matches.sort(key=len,reverse=True)
    floating=set()
    for group in matches:
        if len(group)>300:continue
        biggest=max(group,key=lambda x:len(parts[x][4]))
        j,key,title,mat,t,*_=parts[biggest]
        span=np.ptp(np.concatenate([parts[k][4]for k in group]).reshape((-1,3)),axis=0).max()
        floating.add((key.split('_',2)[2],title,mat,len(group),int(np.ceil(span)),j))
    return floating,sorted(map(len,matches),reverse=True)[:8]
def main():
    build()
    for i in range(3):
        found={}
        for f in [0,290,330]:
            s,m=audit(i,f)
            print(CAST[i],f,'connected groups',m)
            if '--strict'in sys.argv:
                assert (len(m)==1 if i!=1 else len(m)==3 and m[1:]==[10,10]),(CAST[i],f,m,s)
            for k in s:found.setdefault(k,[]).append(f)
        for detail,frames in sorted(found.items()):
            print(detail,frames)
if __name__=='__main__':main()
