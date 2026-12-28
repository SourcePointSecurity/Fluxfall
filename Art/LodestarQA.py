from LodestarFit import *
def opticradius(tri):
    # Exact distance to the projected triangular surface in YZ.
    pts=[(y,z) for x,y,z in tri]
    low=1e9;signs=[]
    for j,b in enumerate(pts):
        a=pts[j-1]
        signs.append(a[0]*b[1]-a[1]*b[0])
        d=sub(b,a)
        t=max(0,min(1,-dot(a,d)/max(1e-15,dot(d,d))))
        low=min(low,math.hypot(*add(a,mul(d,t))))
    if max(signs)>1e-10 and min(signs)>=-1e-10:return 0
    if min(signs)<-1e-10 and max(signs)<=1e-10:return 0
    return low
def validate(i):
    n=RIGS[i]
    full=list(assembled(i))
    for k in (k for k in library if k.startswith(n+'_')):
        rows=read(k)
        edges=Counter();seen=set();vol=0
        for c,a,b,d in rows:
            normal=cross(sub(b,a),sub(d,a))
            assert dot(normal,normal)>1e-10,(k,a,b,d)
            vol+=dot(normal,a)
            key=tuple(sorted([a,b,d]))
            assert key not in seen,(k,key)
            seen.add(key)
            edges.update([(a,b),(b,d),(d,a)])
        assert vol>0 and all(v==edges[b,a] for (a,b),v in edges.items()),k
    assert list(serialized(full))==[v.decode()+'\n' for v in data(n+'_preview',OUT)]
    print(n,len(full),bounds(full))

    assert max(v[0] for v in verts(full))==TIPS[i][0]
    for key,parts in library.items():
        if not key.startswith(n+'_'):continue
        swatches={c for c,*_ in read(key)}
        lamps=[c for c in swatches if c[0]>225 and c[1]<65 or c[2]>220 and c[1]>180 and c[0]<140]
        if key.endswith(('_shard','_seed')):assert lamps==[PALETTE['pulse']]
        else:assert set(lamps).issubset({PALETTE[LAMP[i]]}),(key,lamps)
        if key.endswith('_frame'):
            assert lamps and PALETTE['brass'] in swatches and PALETTE[COAT[i]] in swatches
            assert PALETTE['black'] in swatches and PALETTE['steel'] in swatches
    clear=min(opticradius([sub(p,(0,0,11)) for p in tri]) for c,*tri in full if max(v[2] for v in tri)>9.4)
    assert clear>.19,clear
    frame=Solid(read(n+'_frame'))
    for u in range(21):
        v=u/20
        for k,p,r,s in locations(i,v,pump=v,turn=v):
            if k.endswith(('_frame','_mag','_action')):continue
            for c,*tri in world(read(k),p,r,(s,s,s)):
                if max(q[2] for q in tri)>9.4:
                    assert opticradius([sub(q,(0,0,11)) for q in tri])>.21,(k,v)
    barrel=Solid(list(assembled(i,full=False)))
    for j in range(120):
        for d in (.1,.4,(.91,.86,1.4,1.4)[i]):
            x,y,z=polar(TIPS[i],d,3*j)
            for dy in ((-2.25,2.25) if i==1 else (0,)):
                back=max((q for q,_ in barrel.crossings(y+dy,z)),default=-500)
                assert back<TIPS[i][0]-6.6,(n,j,d,back)
    print('Sight radius',clear,'clear muzzle rays 360')
    vals=[]
    for j in range(3):
        t=j*.5;parts=list(assembled(i,t,pump=t,turn=t))
        obj=Solid(parts)
        right=obj.ratio(points('hand_right',RIGHT))
        trigger=obj.ratio(points('hand_trigger',add(RIGHT,TRIGGER),(0,-10*t,0)))
        k,p,r=grip(i,0,t,t)
        ax=lambda v:(v[2],v[0],v[1]) if i!=0 else v
        support=Solid([(m,ax(a),ax(b),ax(c)) for m,a,b,c in parts]).ratio([ax(v) for v in points('hand_'+k,p,r)])
        assert all(n>0 and pct<2 for pct,n,d in [right,trigger,support]),(right,trigger,support)
        vals.append((right,trigger,support))
    k,p=LOADS[i]
    ax=lambda v:(v[2],v[0],v[1])
    mag=Solid([(m,ax(a),ax(b),ax(c)) for m,a,b,c in read(n+'_mag')])
    ratio=mag.ratio([ax(v) for v in points('hand_'+k,p)])
    assert ratio[1]>0 and ratio[0]<3,ratio
    for j in range(16,71):
        t=j/100;part,u,r=grip(i,t);loc,r2,show=magazine(t)
        assert part==k and math.dist(u,add(loc,spin(p,r2)))<1.e-6
    print('Contact right, trigger, support',vals,'load',ratio)
    for key in PINS:
        d=[(v,frame.depth(v)) for v in points(key,PIN[i])]
        assert min(d for v,d in d)<.25
        assert sum(v[0]<-7.8 and x<-.05 for v,x in d)<=5
if __name__=='__main__':
    build()
    for i in range(4):validate(i)

