"""Budget measure of mesh overlaps around moving hardware, in centimeters."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
from KilnContact import *
def probe():
    seen=defaultdict(list); items=Counter(); build()
    name=lambda i:[g[0] for g in models[tag(1,i)] for f in tris([g])]
    titles=[name(i)for i in range(33)]
    for t in range(0,601,8):
        rigs=pose(1,t)[3]
        for i,j in ((2,10),(2,11),(2,13),(5,12),(5,13),(5,17),(5,18),(6,20),(6,21),(6,12),(14,16),(13,15),(0,5),(1,2)):
            a=deform(matrix(rigs[i]),mesh(tag(1,i))[0])
            b=deform(matrix(rigs[j]),mesh(tag(1,j))[0])
            A=tree(a);B=tree(b)
            pairs=A.overlap(B)
            if not pairs:continue
            for u,v in pairs:items[i,j,titles[i][u],titles[j][v]]+=1
            m=0
            for n,q,x in ((a,B,0),(b,A,1)):
                for p in np.unique(n[np.unique([k[x] for k in pairs])].reshape(-1,3),axis=0):
                    at,no,idx,d=q.find_nearest(p)
                    if (p-at)@no<0:m=max(m,d)
            seen[i,j].append((round(m,2),t))
    for ij,c in seen.items():print(ij,len(c),max(c),[(a,b,n)for (i,j,a,b),n in items.most_common()if(i,j)==ij][:6])
if __name__=='__main__':probe()
