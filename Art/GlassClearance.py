"""Detect planar color conflicts above 0.001 square centimeters after assembly."""
from GlassFit import *
def polyclip(p,a,b):
    def side(v):return (b[0]-a[0])*(v[1]-a[1])-(b[1]-a[1])*(v[0]-a[0])
    q=[]
    for k,u in enumerate(p):
        v=p[k-1];s,t=side(v),side(u)
        if s*t<0:
            q.append(add(v,mul(sub(u,v),s/(s-t))))
        if t>=0:q.append(u)
    return q
def planes(parts):
    groups=defaultdict(list)
    for prim in parts:
        for m,a,b,c in triangles([prim]):
            n=unit(cross(sub(b,a),sub(c,a)))
            plane=tuple(round(v,6) for v in n)+(round(dot(n,a),3),)
            groups[plane].append((m,prim[0],a,b,c))
    flags=Counter()
    for plane,items in groups.items():
        if len(set(m for m,*_ in items))<2:continue
        j=max(range(3),key=lambda i:abs(plane[i]))
        swap=(j%2==1) != (plane[j]<0)
        pool=[]
        for m,label,*triangle in items:
            t=[v[:j]+v[j+1:] for v in triangle]
            if swap:t.reverse()
            bounds=[(min(s),max(s)) for s in zip(*t)]
            for old,k,r,rect in pool:
                if old==m or any(a>=d or b<=c for (a,b),(c,d) in zip(bounds,rect)):continue
                q=t
                for h,v in enumerate(r):
                    q=polyclip(q,r[h-1],v)
                    if not q:break
                area=sum(v[1]*q[h-1][0]-v[0]*q[h-1][1] for h,v in enumerate(q))*.5
                if area>.001:flags[(str(plane),label,m,k,old)]+=area
            pool.append((m,label,t,bounds))
    return flags


def allparts(i,f=0):
    for k,p,r,s in locations(i,f):
        if s:
            for j,(label,m,v,fs) in enumerate(library[k]):
                yield label+'#'+str(j),m,[add(p,spin(mul(x,s),r)) for x in v],fs
if __name__=='__main__':
    build()
    for i in range(2):
        for f in (0,.25,.5,.75,1):
            clashes=planes(allparts(i,f))
            assert not clashes,(RIGS[i],f,len(clashes),clashes.most_common(10))
        print(RIGS[i],'five poses clear')
