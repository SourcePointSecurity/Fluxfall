"""Compare projected target visibility before and after Highcourt stock.
An orthographic sampler is advisory. It cannot assess game visibility,
particles, HUD reticles, hit registration or physics. The Unreal trial
covers the live hit and collision paths.
"""
from HighcourtReference import *
from HighcourtTimeline import tracks
POSES=((0,0),(25,1),(41,2),(47,3),(62,4),(94,5),(100,6),(112,7),(126,8))
def clips():
    yield from enumerate(tracks())
def lamps(t,j):
    links=chassis(t,j)
    for k,(c,v,label,mask) in enumerate(reference(t,j)):
        colors=mesh(links[k].model)[0]
        # Channel 255/53/92 changes with a boss's combat state. When
        # present, assess that lamp instead of the entire armor socket.
        moving=(colors==[255,53,92]).all(axis=1)
        if not moving.any() and t==31:moving=(colors==[255,188,82]).all(axis=1)
        if not moving.any() and t==30:moving=(colors==[255,64,13]).all(axis=1)
        if moving.any():label[~moving]=0
        yield c,v,label,mask
def visible(i,j,native,angle,tilt,side=280):
    t=KINDS[i]
    sockets={5:(14,15),6:(),11:(11,12,31,37),21:(11,22,28,34),
        31:(2,10,11,12),32:(2,10,11,12,13,14,15)}
    targets=sockets.get(t,(11,12,13) if t>=33 else (2,))
    source=list(lamps(t,j))
    before,fit=objectview(source,side,side,angle,tilt,stats=True)
    after,_=objectview([*source,*plates(i,j,native)],side,side,angle,tilt,stats=True,fit=fit)
    for k,h in enumerate(chassis(t,j)):
        if h.socket not in targets:continue
        pixels=before==k+1
        n=pixels.sum()
        if n<20:continue
        new=after[pixels]
        labels=np.bincount(new)
        same=np.count_nonzero(new==k+1)
        cover='none'
        if len(labels)>100:
            highest=labels[101:].argmax()
            cover=look(i)['parts'][highest]['name']
        yield h.socket,n,same,cover
def sightlines():
    total=0
    tests=0
    clear=0
    issues=[]
    report=[]
    for i,keys in clips():
        t=KINDS[i]
        floor=actor_floor(t)-(42 if hovering(t) else 0)
        info=look(i)
        results=[]
        signals={}
        for frame,j in POSES:
            for k,(_,v,_,_) in enumerate(plates(i,j,keys[frame])):
                results.append((v[:,:,2].min()-floor,j,k))
            for ang in (0,-14,14):
                tests+=1
                for slot,n,same,cover in visible(i,j,keys[frame],ang,-2):
                    data=signals.setdefault(slot,[0,0])
                    data[0]+=n
                    data[1]+=same
                    clear+=same
                    total+=n
        v,j,k=min(results)
        if v<0:issues.append((NAMES[i],"floor",v))
        if not signals and t!=6:issues.append((NAMES[i],"no target pixels"))
        for key,(n,same) in signals.items():
            if same/n<.8:issues.append((NAMES[i],key,same/n))
            report.append((i,NAMES[i],t,key,n,same,round(same/n,5),round(v,2)))
        print(f'{i:02} {NAMES[i]:17s} min {v:6.2f} j{j} {info["parts"][k]["name"]:18s} keep',
              *[f'{s}:{a/b:.2f}'for s,(b,a)in signals.items()],flush=True)
    with (PROOF/'HighcourtSightlines.tsv').open('w',encoding='utf8') as f:
        print('id','name','chassis','socket','bare','clothed','retained','floor_cm',file=f,sep='\t')
        for row in report:print(*row,file=f,sep='\t')
    print('Highcourt projected',tests,'pairs,',clear,'of',total,'target pixels preserved')
    assert not issues,issues
    assert tests==972 and clear>total*.94
if __name__=='__main__':sightlines()
