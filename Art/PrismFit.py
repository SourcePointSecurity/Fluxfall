"""Geometry samples on six real, assembled receiver families. Highline glove assets required."""
from PrismQA import *
ROOT=next(q for q in HERE.parents if (q/'Art/HighlineCheck.py').is_file())
sys.path.insert(0,str(ROOT/'Art'))
from HighlineCheck import Sheet,write_png,Solid
S={'kestrel':(16,1,12,-4,2.7,1),'recurve':(-8,1,-.4,-4.52,2,.88),'duet':(13,.78,10,-3.6,1.9,.81),'hailstone':(5,1,11,-6.54,3.62,1),'shiver':(-8,1,8,-3.96,2.4,1),'diadem':(6,1,6,-4.45,2.6,1)}
FOLDERS=dict(zip(S,('Proofroom/Receiver','Vector/Runtime','Nightglass/Arms','Nightglass/Arms','Nightglass/Firearms','Nightglass/Firearms')))
REST={
 'kestrel':('vertical',(15.4,-5.22,-6.14),(-2,0,0)),
 'recurve':('vertical',(15.67,-5.31,-6.87),(-2,0,0)),
 'duet':None,
 'hailstone':('cradle',(31.75,-8.69,-10.2),A),
 'shiver':('vertical',(16.43,-6.16,-7.91),(-2,0,0)),
 'diadem':('pair',(-5.88,-7.18,-7.93),A)}
@lru_cache(None)
def item(k):
    name=k+'.tri'
    paths=[OUT/name,ROOT/'Content/Models'/name,ROOT/'Saved/Nightglass/Runtime/Content/Models'/name]
    if k.split('_')[0] in S:paths.insert(1,ROOT/'Saved'/FOLDERS[k.split('_')[0]]/'Content/Models'/name)
    for f in paths:
        if f.exists():return [(tuple(bytes.fromhex(m)),a,b,c) for m,a,b,c in rows(f)]
    raise FileNotFoundError(k)
def posed(tris,p=A,r=A,s=1,mirror=False):
    def point(q):
        x,y,z=mul(q,s)
        return add(p,spin((x,-y if mirror else y,z),r))
    for m,a,b,c in tris:yield m,point(a),point(c if mirror else b),point(b if mirror else c)
def module(i,p,s):
    tints={bytes.fromhex(colors(i)[k]):tuple(bytes.fromhex(c)) for k,c in colors(i,True).items()}
    for m,*tri in posed(item(asset(i)),p,A,s):yield tints[bytes(m)],*tri
@lru_cache(None)
def gloves(n):
    right=(-6,4,-9)
    t=list(posed(item('hand_right'),right))
    t.extend(posed(item('hand_trigger'),add(right,(7,-.55,3.2))))
    if REST[n]:
        k,p,r=REST[n];t.extend(posed(item('hand_'+k),p,r))
    return t
def attachments(n,i,j):
    a,s,x,y,z,h=S[n]
    yield from module(i,(a,0,11),s)
    yield from module(j,(x,y,z),h)
def sight(n,i,j,ads=1):
    full=item(n+'_preview')+list(attachments(n,i,j))+gloves(n)+bridges(n)
    p=(38,16*(1-ads),-16+5*ads);r=(0,-4*(1-ads),0)
    yield from posed(full,p,r)
    if n=='duet':
        yield from posed(full,(38-2*ads,-16-3*ads,-16-.5*ads),(-2*ads,4+ads,-14*ads),1,True)
def clip(t,axis,value,positive):
    q=[]
    for i,b in enumerate(t):
        a=t[i-1]
        d,e=(a[axis]-value)*positive,(b[axis]-value)*positive
        if d*e<0:q.append(mix(a,b,d/(d-e)))
        if e>=0:q.append(b)
    return q
def port(tris,axis,ranges):
    span=[]
    for m,*t in tris:
        for j,lo,hi in ranges:
            t=clip(clip(t,j,lo,1),j,hi,-1)
            if not t:break
        if t:span.extend(v[axis] for v in t)
    return span
def surfaces(n):
    a,s,x,y,z,h=S[n]
    gun=item(n+'_preview')
    # Axis-aligned conservative fit against loaded geometry, including existing optical sights.
    for tris in (gun,gloves(n)):
        rs=port(tris,2,[(0,a-4*s,a+4*s),(1,-2.65*s,2.65*s)])
        ss=port(tris,1,[(0,x-4.1*h,x+4.1*h),(2,z-2.45*h,z+2.45*h)])
        if rs:assert max(rs)<11-2.9*s,(n,'rail',max(rs))
        if ss:assert min(ss)>y,(n,'side',min(ss))
    top=max(port(gun,2,[(0,a-.55,a+.55),(1,-.8,.8)]))
    side=min(port(gun,1,[(0,x-.7,x+.7),(2,z-.65,z+.65)]))
    return top,side
@lru_cache(None)
def bridges(n):
    a,s,x,y,z,h=S[n]
    top,side=surfaces(n)
    top-=.32;side+=.31
    b=11-2.9*s
    start('fit')
    box('steel',a,0,(b+top)/2,2.7*s,2.06*s,b-top+.04,.081)
    box('ink',x,(y+side)/2,z,3.64*h,side-y+.04,1.87*h,.079)
    return [(tuple(bytes.fromhex(TONE[m])),a,b,c) for m,a,b,c in triangles(library['fit'])]
def pictures():
    ads=Sheet(2,3,622,357)
    action=Sheet(2,3,622,357)
    case=Sheet(2,3,622,357)
    field=Sheet(2,6,490,276)
    for k,n in enumerate(S):
        i,j=[(1,5),(2,6),(3,7),(4,8),(3,6),(1,7)][k]
        field.view(2*k,sight(n,i,j,0),(1,0,0),94)
        field.view(2*k+1,sight(n,i,j),(1,0,0),76)
        ads.view(k,sight(n,i,j),(1,0,-.034),44)
        action.view(k,sight(n,i,j,0),(1,.24,-.245) if n!='duet' else (1,0,-.196),57 if n!='duet' else 85)
        case.view(k,item(n+'_preview')+list(attachments(n,i,j))+bridges(n),(.69,1,-.427),origin=(5,0,4),scale=13)
    for sheet,title in [(ads,'PrismAim'),(action,'PrismHip'),(case,'PrismBench'),(field,'PrismField')]:
        write_png(HERE/(title+'.png'),sheet.width,sheet.height,sheet.pixels)
if __name__=='__main__':
    for n in S:
        print(n,S[n],surfaces(n))
        # Four disjoint pairings exhaust all eight parts. The side and top mounts occupy disjoint boxes.
        for j in range(1,5):
            t=Solid(list(attachments(n,j,j+4))+bridges(n))
            assert all(not list(t.crossings(y,11+z)) for y,z in [(0,0),(.15,0),(-.15,0),(0,.15),(0,-.15)])
    if '--render' in sys.argv:pictures()

