from IronFit import *
def search(i,load):
    name=RIGS[i]
    k,p=(LOADS if load else SUPPORT)[i]
    pts=sorted(points('hand_'+k,A,A if load else ANGLES[i]))
    axis=lambda v:(v[2],v[0],v[1]) if k!='vertical' else v
    rows=read(name+'_mag') if load else list(assembled(i))
    model=Solid([(m,axis(a),axis(b),axis(d)) for m,a,b,d in rows])
    def measure(q):
        v=[model.depth(axis((pt[0]+q[0],pt[1]+q[1],pt[2]+q[2]))) for pt in pts]
        score=sum(min(0,d+.11)**2*3+max(0,-.10-d)*5-.27*int(d<.27) for d in v)
        return score,q,sum(d<.27 for d in v),sum(d<-.1 for d in v),min(v)
    if k=='vertical':dirs=X,Y
    else:dirs=Y,Z
    first=measure(p)
    if k=='vertical':p=add(p,(0,-.2,-.6))
    if k=='box':p=add(p,(0,-1.25,-1.55))
    if k=='cradle':p=add(p,(0,0,1.7))
    for d in [.42,.15,.045]:
        res=[measure(add(p,add(mul(dirs[0],d*u),mul(dirs[1],d*v)))) for u in range(-2,3) for v in range(-2,3)]
        p=min(res)[1]
    print(k,first,min(res),flush=True)
for i in range(3):
    for load in [False,True]:search(i,load)

