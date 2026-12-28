"""Additional reimport QA. Coordinates in cm, pose time as fraction of reload."""
from KilnQA import *
PINS=('vega_pin','moss_pin','lux_pin','flint_pin','nyx_pin','sol_pin','rook_pin','iris_pin','tern','briar')
def detail(i):
    n=RIGS[i]
    frame=Solid(read(n+'_frame')+read(n+'_action'))
    for key in PINS:
        pts={v for _,*tri in deserialize(data(key)) for v in tri}
        assert pts,key
        surface=[(v,frame.depth(add(v,(0,-(2,2.5,3.3,1.95,2.35)[i],0)))) for v in pts]
        assert any(d<.25 for v,d in surface),(n,key,'anchor detached')
        assert sum(d<-.05 for v,d in surface if v[0]<-7.8)<=5,(n,key,'face hidden')
    mag={v for _,*tri in read(n+'_mag') for v in tri}
    l,q,r=LOADS[i]
    grip=vertices('hand_'+l)
    errors=[];contact=[];collision=[]
    for j in range(16,71):
        t=j/100
        mp,mr,show=magazine(t)
        k,p,r=reloadpose(i,t)
        assert k==l
        errors.append(math.dist(p,add(mp,spin(q,mr))))
        if show:contact.append(frame.ratio([add(p,spin(v,r)) for v in grip])[0])
        if t>.21 and t<.65:collision.append(frame.ratio([add(mp,spin(v,mr)) for v in mag])[0])
    assert max(errors)<.00001
    assert max(contact)<1 and max(collision)<1.5,(n,max(contact),max(collision))
    full=list(assembled(i))
    shell=Solid(full)
    for y in ((-2.72,2.72) if i==2 else (0,)):
        for j in range(8):
            a=pi*j/4
            tip=sorted(x for x,_ in shell.crossings(y+.29*sin(a),2.5+.29*cos(a)))
            assert tip and max(tip)<=TIPS[i]-2.5,(n,y,j,tip)
        rim=[v for _,*tri in full for v in tri if v[0]==TIPS[i] and abs(v[1]-y)<2.7]
        assert len(rim)>12 and abs(min(v[2] for v in rim)+max(v[2] for v in rim)-5)<.01
    for k,p,r in locations(i):
        if not k.endswith(('_rotor','_cam')):continue
        colors={c for c,*_ in read(k)}
        assert sum(1 for R,G,B in colors if R>225 and G<65 or B>220 and G>180 and R<140)==1
    for j in range(121):
        t=j/120
        for key,p,r in locations(i,t,t,t):
            if not key.endswith(('_rotor','_cam')):continue
            y=(2.72 if key.endswith('_cam') else -2.72) if i==2 else 0
            z=(3.68,2.5,2.5,3.71,2.5)[i]
            axis=(0,y,z)
            q=add(spin(axis,r),p)
            assert math.dist(q,(3.61*t if i==2 else 0,y,z))<1e-5
    print(n,'10 badges, muzzle, rotor pivot, lamp and 55 reload positions passed. Peak hand overlap (%)',max(contact),'peak unseated mag overlap (%)',max(collision))
if __name__=='__main__':
    for i in range(5):detail(i)
