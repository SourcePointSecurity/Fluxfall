"""Check exported UE triangles and pose samples with the deployed Highline solid test."""
from ReceiverPose import *
sys.path.append(str(ROOT/'Art'))
from HighlineCheck import Solid
def vertices(name):
    return {x for _,*f in read(name) for x in f}
def closed(key):
    rows=read(key)
    edges=Counter()
    volume=0
    seen=set()
    for c,a,b,d in rows:
        assert c in PALETTE.values()
        crossprod=cross(sub(b,a),sub(d,a))
        assert dot(crossprod,crossprod)>1e-12,(key,a,b,d)
        volume+=dot(a,cross(b,d))
        face=tuple(sorted((a,b,d)))
        assert face not in seen,(key,face)
        seen.add(face)
        edges.update(((a,b),(b,d),(d,a)))
    assert volume>0 and all(edges[b,a]==n for (a,b),n in edges.items())
    print(key,len(rows),'triangles',len({r[0] for r in rows}),'surfaces')
def audit(i,name):
    base=('rifle','pistol')[i]
    parts=[name+'_frame',name+'_action']+([] if i else [name+'_mag'])
    for key in parts:closed(key)
    def blob(n):return (OUT/(n+'.tri')).read_bytes()
    assert blob(name+'_preview')==b''.join(blob(p) for p in parts)
    assert bounds(read(name+'_frame'))[0][1]==AXIS[i]
    assert len(read(name+'_preview'))<20000
    body=Solid(read(name+'_frame'))
    action=Solid(read(name+'_action'))
    for j in range(61):
        y,z=sin(j*tau/60),11+cos(j*tau/60)
        for obj in (body,action):
            assert not list(obj.crossings(y,z)),(name,y,z)
            assert not list(obj.crossings(0,11))
    # The full slide sweep may touch guides. Test all surface samples
    # against the fixed casting in expressed shot/reload locations.
    moving=vertices(name+'_action')
    overlaps=[]
    for j in range(21):
        overlaps.append(body.ratio([add(p,(-SLIDES[i]*j/20,0,0)) for p in moving]))
    print('action sweep max interior %',max(x[0] for x in overlaps))
    assert all(x[0]==0 for x in overlaps)
    first=Solid(read(base+'_frame'))
    hands=[('hand_right',RIGHT,A),('hand_trigger',add(RIGHT,TRIGGER),A),('hand_'+GRIPS[i][0],*GRIPS[i][1:])]
    for tag,pos,rot in hands:
        pts=[add(pos,spin(v,rot)) for v in vertices(tag)]
        a,b=first.ratio(pts),body.ratio(pts)
        print(tag,'in material % before / after',a[0],b[0])
        assert b[0]<max(a[0]+3,4)
    # Sample the new reload rather than the previous low-screen position.
    worst=0
    for j in range(101):
        pairs=list(motion(i,t=j*.01))
        assert all(math.isfinite(v) for _,p,r,s,_ in pairs for v in (*p,*r,*s))
        for part,p,r,s,parent in pairs:
            if part!='hand_load':continue
            pts=sorted(vertices(part))[::29]
            worst=max(worst,body.ratio([add(p,spin(v,r)) for v in pts])[0])
            if i==0 and 16<=j<=70:
                m,mr,_=magazine(j*.01)
                assert math.dist(p,add(m,spin((8.421,-4.945,-11.815),mr)))<1e-4
    print('reload hand % inside casting (max, sparse)',worst)
    print('ADS center & 1 cm circle clear, 101 reload samples')
for i,name in enumerate(MODELS):audit(i,name)
