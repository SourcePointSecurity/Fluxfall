"""Strict export readback, shell closure, pose and seat assessment in game units."""
from AuroraFit import *
def axis(v):return (v[2],v[0],v[1])
def vertical(parts):
    return Solid([(m,axis(a),axis(b),axis(c))for m,a,b,c in parts])
def grip_test(i):
    n=RIGS[i]
    # Evaluate the contact patch in the slider's local frame, independent of root motion.
    for j in range(3):
        t=.5*j
        parts=list(assembled(i,t,pump=t,turn=t,rare=i in RARE))
        obj=Solid(parts)
        right=obj.ratio(points('hand_right',RIGHT))
        index=obj.ratio(points('hand_trigger',add(RIGHT,TRIGGER),(0,-10*t,0)))
        k,p,r=grip(i,0,t,t)
        support=vertical(parts).ratio([axis(v) for v in points('hand_'+k,p,r)])
        print(n,t,'right / pad / support',right,index,support,flush=True)
        if '--test' in sys.argv:assert all(n>0 and pct<2.5 for pct,n,_ in [right,index,support]),(right,index,support)
    k,p=LOADS[i]
    ratio=vertical(read(n+'_mag')).ratio([axis(v)for v in points('hand_'+k,p)])
    for j in range(16,71):
        t=j/100;part,u,r=grip(i,t);loc,r2,show=magazine(t,i)
        assert part==k and math.dist(u,add(loc,spin(p,r2)))<1.e-6
    print('loading grip',ratio,flush=True)
    if '--test'in sys.argv:assert ratio[1]>0 and ratio[0]<3
def verify(i):
    n=RIGS[i];lamps={PALETTE[k] for k in LAMP}
    for k in (k for k in library if k.startswith(n+'_')):
        rows=read(k)
        edge=Counter();seen=set();vol=0
        for c,a,b,d in rows:
            normal=cross(sub(b,a),sub(d,a))
            assert dot(normal,normal)>1.e-11,(k,a,b,d)
            vol+=dot(normal,a)
            t=tuple(sorted([a,b,d]))
            assert t not in seen,(k,t)
            seen.add(t)
            edge.update([(a,b),(b,d),(d,a)])
        assert vol>0 and all(v==edge[b,a] for (a,b),v in edge.items()),k
        assert len(rows)==len(list(triangles(library[k])))
        swatches={c for c,*_ in rows}
        assert len(swatches)<=10 and (lamps&swatches)<={PALETTE[LAMP[i]]},(k,len(swatches))
        if k.endswith('_frame'):
            assert PALETTE[LAMP[i]]in swatches and PALETTE[COAT[i]]in swatches
            assert all(PALETTE[k]in swatches for k in ('brass','steel','gun','black'))
    for rare in ([False,True] if i in RARE else [False]):
        key=n+('_'+RARE[i]if rare else '')+'_preview'
        full=list(assembled(i,rare=rare));sections=sum(len({m for m,*_ in read(k)})for k,*_ in locations(i,rare=rare))
        assert list(serialized(full))==[v.decode()+'\n' for v in data(key,OUT)]
        assert len(full)<=26000 and sections<=46 and abs(max(v[0] for v in verts(full))-TIPS[i][0])<.24
        print(key,len(full),sections,bounds(full))
        muzzle=Solid(full)
        worst=99
        for j in range(120):
            for d in (.1,.31,(.85,1.71,1.04,.62,1.01,.54)[i]):
                x,y,z=polar(TIPS[i],d,3*j)
                last=max((q for q,_ in muzzle.crossings(y,z)),default=-500)
                worst=min(worst,x-last)
        print('Clear muzzle depth cm',round(worst,3))
        if '--test' in sys.argv:assert worst>=3.4
if __name__=='__main__':
    build()
    for i in range(6):
        if '--grip'not in sys.argv:verify(i)
        if '--mesh'not in sys.argv:grip_test(i)
