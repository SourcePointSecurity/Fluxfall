"""Compare cast metal to its game contact solids and to adjacent paint."""
from HorizonPlanes import *
from HorizonCompanions import aligned
from math import dist,fabs
def boxbounds(parts):
    q=[]
    for label,mat,verts,faces in parts:
        axes=list(zip(*verts))
        q.append(tuple((min(a),max(a))for a in axes))
    return q
def gap(a,b):
    return max(max(x,z)-min(y,w)for (x,y),(z,w)in zip(a,b))
def supports(parts,old,maximum):
    # A broadphase only. A bound alone does not establish contact with
    # concave gears, round shafts or windows.
    available=boxbounds(old)
    q=boxbounds(parts);missing=set(range(len(q)))
    while True:
        good=[j for j in missing if q[j][2][0]<=0 or any(gap(q[j],x)<=maximum for x in available)]
        if not good:return [(parts[j][:2],q[j],min(gap(q[j],x)for x in available)) for j in sorted(missing)]
        for j in good:
            available.append(q[j]);missing.remove(j)
def local(parts,h,kind):
    result=[]
    for lab,m,v,f in parts:
        vv=[]
        for x,y,z in v:
            if kind=='gate':z+=(h-715)*min(1,max(0,(z-154)/430))
            if kind=='finial':z+=h
            vv.append((x,y,z))
        result.append((lab,m,vv,f))
    return result
def contacts(limit=.001):
    errors=[]
    for i in range(4):
        for h in (715,788,861):
            b,g,k=aligned(i,h)
            for p,l in [('shoe',b),('gate',g),('hearth',k)]:
                if p!='gate'and h!=715:continue
                parts=local(models[index(i,p)],h,p)
                if p=='gate':parts+=local(models[index(i,'finial')],h,'finial')
                altered=[('old '+t[0],t[1],t[2],t[3])for t in l]
                flaws=check(parts+altered)
                for t,a in flaws.items():
                    if 'old ' not in t[1]or 'old 'not in t[3]:errors.append((p,i,h,'plane',t,round(a,2)))
                for tag,box,d in supports(parts,l,limit):
                    c=tuple(round((a+b)*.5,1)for a,b in box)
                    errors.append((p,i,h,'gap',tag,c,round(d,2)))
    return errors
if __name__=='__main__':
    build()
    result=contacts()
    for v in result[:55]:print(v)
    print('Findings',len(result))
