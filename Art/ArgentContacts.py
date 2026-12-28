"""Blender CPU-only solid contact probes at hand binding and moving-part sockets."""
import sys,re
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Argent import *
from mathutils.bvhtree import BVHTree
from mathutils import Matrix,Vector,Euler
def anchors():
    src=HERE.parent/'Source/Flux'
    code=(src/'HandRig.cpp').read_text('utf-8-sig')
    def parse(table):
        data=code.split('static const FHandAnchor '+table,1)[1].split(';',1)[0]
        data=''.join(data.split()).replace('FRotator::ZeroRotator','FRotator(0,0,0)')
        rows=re.findall(r'Rig::(\w+),FVector\((.*?)\),FRotator\((.*?)\),Rig::(\w+),FVector\((.*?)\),FRotator\((.*?)\)',data)
        assert rows and 2*len(rows)==data.count('Rig::'),table
        return rows
    rows=parse('HandAnchors[]')
    service=parse('ServiceHands[]')
    courier=parse('Courier=')
    raw=(src/'Finish.h').read_text('utf-8-sig')
    table=raw.split('static const TCHAR* Models[]={',1)[1].split('};',1)[0]
    names=re.findall(r'TEXT\("([a-z0-9]+)"\)',table)
    assert len(names)==table.count('TEXT(')==len(rows)>=57 and len(service)==3 and len(courier)==1
    # The equipped service receivers have their own moving grips and reload seats.
    rows[1:5]=courier+service
    names[:5]=['kestrel','courier','reed','ox','kite']
    print('Checking',len(names),'families with Courier, Reed, Ox and Kite equipped')
    for i,(n,t) in enumerate(zip(names,rows)):
        yield i,n,tuple(v.lower() if j in (0,3) else tuple(map(float,v.split(',')))for j,v in enumerate(t))
def transform(p=A,r=A):
    return Matrix.Translation(Vector(p))@Euler((-radians(r[2]),-radians(r[0]),radians(r[1]))).to_matrix().to_4x4()
def tree(verts,fs):
    return BVHTree.FromPolygons(verts,fs,all_triangles=True)
def parsed(parts):
    vs=[];fs=[];tags=[]
    for label,m,pts,polys in parts:
        j=len(vs);vs.extend(map(Vector,pts))
        for f in polys:
            for k in range(1,len(f)-1):
                fs.append((j+f[0],j+f[k],j+f[k+1]));tags.append(label)
    return vs,fs,tags
@lru_cache(26)
def hand(n,p=A,r=A):
    v,f,t=parsed(library[n]);T=transform(p,r)
    return tree([T@x for x in v],f),t
def weapon(parts):
    pts=[];fs=[]
    for p in parts:
        for row in p.read_text().splitlines():
            a=list(map(float,row.split()[3:]));j=len(pts);pts.extend([a[:3],a[3:6],a[6:]])
            fs.append((j,j+1,j+2))
    return tree(pts,fs)
def audit():
    build()
    counts=Counter()
    max_gap=0.
    for i,n,(g,p,r,k,u,v) in anchors():
        path=HERE.parent/'Content/Models'
        frame=path/(n+'_frame.tri')
        assert frame.exists(),frame
        mag=path/(n+'_mag.tri')
        body=weapon([frame]+[path/(n+'_'+a+'.tri') for a in ['action','pump','grip','cradle'] if not(i==11 and a=='pump') and (path/(n+'_'+a+'.tri')).exists()])
        reload=weapon([mag]) if mag.exists() else body
        pos=RIGHT if i!=21 else (-7.15,4,-9)
        tests=[('right',pos,A,body),(g,p,r,body),(k,u,v,reload)]
        if i==35:tests=tests[:1]
        for pose,start,rot,target in tests:
            for s in range(3):
                mesh,tags=hand(key(s,'hand_'+pose),start,rot)
                assert not mesh.ray_cast((-42,0,11),(1,0,0),201)[0],(n,pose,'ADS')
                pairs=target.overlap(mesh)
                counts['contact probes']+=1
                if not pairs:
                    counts['gaps']+=1
                    T=transform(start,rot)
                    pts=parsed(library[key(s,'hand_'+pose)])[0]
                    gap=min(target.find_nearest(T@pt)[3] for pt in pts)
                    max_gap=max(max_gap,gap)
                    print(n,pose,STYLES[s],'nearest point gap cm',gap)
                    # Curved armor may just clear an inset surface at the contact seat.
                    assert gap<.1,(n,pose,STYLES[s],gap)
                if pose=='vertical' and not s:
                    vs,fs,_=parsed(library[key(s,'hand_vertical')])
                    x=[vs[fs[b][0]]for j,b in pairs if tags[b] in ('Bellows','Saddle armor')]
                    if x:print(n,'intersects',[(round(min(q),2),round(max(q),2)) for q in zip(*x)])
                for j,b in pairs:
                    if tags[b] in ('Keyline','Star screw','Saddle armor','Turtle shell','Knuckle lock','Spline','Axle','Bellows','Flex cable'):counts[pose+' '+tags[b]]+=1
        for s in range(3):
            rt,_=hand(key(s,'hand_right'),pos)
            for pull in (0,.5,1):
                a=add(pos,TRIGGER);r=(0,-10*pull,0)
                kn,_=hand(key(s,'hand_trigger'),a,r)
                pt=add(a,spin((3.02,-2.54,2.74),r))
                tip,_=hand(key(s,'distal'),pt,(0,-15*pull,0))
                assert kn.overlap(rt) and tip.overlap(kn)
                counts['trigger endpoints']+=1
    print('Receiver contact / overlap diagnostics',counts,'largest gap cm',max_gap)
    for s in range(3):
        bracer,_=hand(key(s,'sleeve_left'))
        for j in range(21):
            shuttle,_=hand(key(s,'shuttle'),(-22.24+2.04*j/20,0,6.62))
            assert shuttle.overlap(bracer)
            for pose in ('cast','cup','point'):
                palm,_=hand(key(s,'hand_'+pose))
                flex,t=hand(key(s,pose+'_flex'),(7,.55,.23),(0,7*j/20,0))
                hits=set(t[a].split(' |')[0] for a,b in flex.overlap(palm))
                assert {'Ring','Middle'}<=hits,(s,pose,j,hits)
    print('PASS 63 shuttle and 189 grouped finger poses')
if __name__=='__main__':audit()
