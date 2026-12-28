"""Find initial grip offsets using the closed-solid CPU hand proxy."""
from KilnQA import *
def fit(i,grip):
    n=RIGS[i]
    k,p,r=(GRIPS if grip else LOADS)[i]
    hand=list(sorted(vertices('hand_'+k,A,r)))
    full=list(assembled(i)) if grip else read(n+'_mag')
    solid=Solid(full)
    results=[]
    def test(q,step):
        pts=[add(a,q) for a in hand[::step]]
        ds=[solid.depth(a) for a in pts]
        near=sum(-.17<=d<.54 for d in ds)/len(ds)
        pain=sum(min(2,max(0,-d-.07)) for d in ds)/len(ds)
        outlier=max(0,-min(ds)-.12)
        return pain*50+.16*outlier-2.3*near+.031*math.dist(q,p)
    for y in range(-5,3):
        for z in range(-7 if not grip else -4,3):
            q=add(p,(0,y*.52,z*.63))
            results.append((test(q,9),q))
    q=min(results)[1];best=[]
    for x in (-.75,0,.75):
        for y in range(-2,3):
            for z in range(-2,3):
                v=add(q,(x,y*.21,z*.22))
                best.append((test(v,3),v))
    for score,q in sorted(best)[:2]:
        print(n,k,tuple(round(j,3) for j in q),solid.ratio([add(a,q) for a in hand]))
if __name__=='__main__':
    for i in range(5):
        fit(i,False)
        if i:fit(i,True)
