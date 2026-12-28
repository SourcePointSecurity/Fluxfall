"""Coplanar-overlap and winding checks on the quantised shipping triangles."""
from collections import defaultdict
import math,sys
sys.dont_write_bytecode=True
from Airworks import *

def cut(triangle,p0,p1):
    d=sub(p1,p0)
    def side(p):return (p[1]-p0[1])*d[0]-(p[0]-p0[0])*d[1]
    def clip(v,w):
        a,b=side(v),side(w)
        if (a>=0)!=(b>=0):yield add(v,mul(sub(w,v),a/(a-b)))
        if b>=0:yield w
    return [p for a,b in zip(triangle,triangle[1:]+triangle[:1]) for p in clip(a,b)]
def check(parts):
    tally=defaultdict(float)
    spans=defaultdict(list)
    for i,(tag,m,verts,quads) in enumerate(parts):
        name='%s/%s'%(tag,m)
        for c,*q in faces([(tag,m,verts,quads)]):
            a,b,d=[tuple(round(t,3) for t in p) for p in q]
            n=unit(cross(sub(d,a),sub(b,a)))
            axis=max(range(3),key=lambda k:abs(n[k]))
            p,q=(axis+2)%3,(axis+1)%3
            if n[axis]<0:p,q=q,p
            tri=[(t[p],t[q]) for t in [a,b,d]]
            key=tuple(round(t,5) for t in n)+(round(dot(a,n),3),)
            lo=list(map(min,zip(*tri)));hi=list(map(max,zip(*tri)))
            for j,peer,second,mins,maxs in spans[key]:
                if j==i or peer==name:continue
                if any(b<=c or d<=a for a,b,c,d in zip(lo,hi,mins,maxs)):continue
                poly=tri
                for u,v in zip(second,second[1:]+second[:1]):
                    poly=cut(poly,u,v)
                area=.5*abs(sum(x*u-y*v for (x,y),(v,u) in zip(poly,poly[1:]+poly[:1])))
                if area>.0001:tally[str(j)+' '+peer+' vs '+str(i)+' '+name]+=area
            spans[key].append((i,name,tri,lo,hi))
    return tally
if __name__=='__main__':
    build()
    for name in families:
        t=check(models[name]+models[name+'_trunk'])
        t.update(check(models[name+'_rotor']))
        print(name, {a:round(b,3) for a,b in t.items() if b>.01})
        if '--strict' in sys.argv:assert max(t.values(),default=0)<.01
