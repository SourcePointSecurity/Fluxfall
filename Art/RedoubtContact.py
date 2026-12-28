"""Report mechanically isolated solids in the exported triangle stream."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from RedoubtPose import *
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
        if group==matches[0]:continue
        biggest=max(group,key=lambda x:len(parts[x][4]))
        j,key,title,mat,t,*_=parts[biggest]
        span=np.ptp(np.concatenate([parts[k][4]for k in group]).reshape((-1,3)),axis=0).max()
        floating.add((key.split('_',1)[1],title,mat,len(group),int(np.ceil(span)),j))
    return floating,sorted(map(len,matches),reverse=True)[:8]
def main():
    build()
    for i in range(6):
        found={}
        for f in [0,51,180,217,231,293]:
            s,m=audit(i,f)
            print(CAST[i],f,'connected groups',m)
            if '--strict'in sys.argv:
                # Levitated groups are deliberate. Each has to stay one joined rigid piece.
                rank=samples()[i,f][0]
                allow=({2,3},set(),({6} if rank>=2 else set())|({7,8,9} if rank>=3 else set()),set(),{2},{5})[i]
                assert len(m)==1+len(allow) and {detail[-1] for detail in s}==allow,(CAST[i],f,m,s,allow)
                for _,_,_,n,_,j in s:
                    assert n==len(models[KEYS[i][j]]),(CAST[i],f,j,n)
            for k in s:found.setdefault(k,[]).append(f)
        for detail,frames in sorted(found.items()):
            print(detail,frames)
if __name__=='__main__':main()
