"""Evaluate sleeve sockets against native assets with Blender's BVH."""
import sys,re
from pathlib import Path
from functools import lru_cache
from math import atan2,hypot,degrees,tan
import bpy
from mathutils import Vector as V,Matrix as M
from mathutils.bvhtree import BVHTree as Tree
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Triptych import *
STAGE=HERE.parent
ROOT=next(x for x in HERE.parents if (x/'Content/Models/hand_cast.tri').exists())
SOURCE=STAGE/'Source/Flux'
ASSETS=[OUT,ROOT/'Content/Models']
def source(n):return (SOURCE/n).read_text()
@lru_cache(maxsize=30)
def mesh(n):
    path=next((p/(n+'.tri')for p in ASSETS if (p/(n+'.tri')).exists()),None)
    assert path,n
    pts=[];cols=[]
    for line in path.read_text().splitlines():
        v=list(map(float,line.split()))
        pts.extend([V(v[i:i+3]) for i in (3,9,6)])
        cols.append(tuple(int(x)for x in v[:3]))
    return pts,cols
def polys(n):return [(i,i+1,i+2)for i in range(0,n,3)]
def tree(pts):return Tree.FromPolygons(pts,polys(len(pts)),all_triangles=True)
@lru_cache(maxsize=45)
def body(n):return tree(mesh(n)[0])
def tr(p=(0,0,0),r=(0,0,0),s=1):
    return M.Translation(V(p))@M(tuple(spin(a,r)for a in(X,Y,Z))).transposed().to_4x4()@M.Diagonal(V((s,1,1,1)))
ORIGIN=V((-3.6,-1.76,7.95))
TILT=(18,0,24)
def anchor(scale):return tr((ORIGIN.x*scale,ORIGIN.y,ORIGIN.z),TILT)
def safety():
    arms=['sleeve_left']+[p+'_'+k+'_sleeve_left'for p in ['argent','lens'] for k in 'gma']
    for s in (.91,1,1.22,1.42,1.55):
        inv=tr(s=1/s)@anchor(s)
        pts=[inv@p for i in range(3,6)for p in mesh(name(i,'base'))[0]]
        # Twelve radial prisms enclosing the height sweep are approximated by a cylinder.
        hull=[inv@V((1.64*cos(t*tau/20),1.64*sin(t*tau/20),z)) for z in (.32,1.7)for t in range(20)]
        wheel=Tree.FromPolygons(hull,[tuple(range(20)),tuple(range(20,40))]+[(i,(i+1)%20,20+(i+1)%20,20+i)for i in range(20)])
        hub=tree(pts)
        for n in ['focus'+str(i+1)for i in range(8)]+arms:
            B=body(n)
            assert not wheel.overlap(B),(n,s,'DIAL')
            cuts=hub.overlap(B)
            if n.startswith('focus'):assert not cuts,(s,n,'concho');continue
            assert cuts,(s,n,'floating')
            zmax=max(max((inv.inverted()@p).z for p in pts[3*j:3*j+3]) for j,_ in cuts)
            assert not any(min((inv.inverted()@p).z for p in pts[3*j:3*j+3])>-.36 for j,_ in cuts),(s,n,'frame',zmax)
def data(line):
    vals=[V(tuple(map(float,x.split(','))))for x in re.findall(r'F(?:Vector|Rotator)\(([^)]*)\)',line)]
    return [line.split('Rig::')[1].split(',')[0].lower(),*vals[:2],line.split('Rig::')[2].split(',')[0].lower(),*vals[2:]]
H=source('HandRig.cpp')
rows=[x for x in H.splitlines() if 'Rig::' in x and 'FVector('in x and re.search(r'// \d+ ',x)]
A=[data(x)for x in rows]
files=[x.split()[-1].lower() for x in rows]
assert len(A)==57
for i in range(3):A[i+2]=data(H.split('ServiceHands[] = {')[1].splitlines()[i+1])
A[1][4:]=[V((-9.5,0,-21.6)),V((10,0,-90))]
files[:5]=['kestrel','courier','reed','ox','kite']
gestures=[('cast',(38,-12,-11),(49,-31,39)),('cup',(34,-14,-13),(23,7,-63)),('point',(39,-13,-11),(23,8,29))]
def clamp(x):return max(0,min(1,x))
def ramp(a,b,x):
    t=clamp((x-a)/(b-a));return t*t*(3-2*t)
def feed(i,t,d):
    if i not in (0,1,4,5,6,13,20,22,24,33,39,41,43,47,48,49,50,52,53,54,55,56):
        h=sin(pi*d)
        return tr((-4*d-4*h,2*d+(3 if t<.43 else -4)*h+14*d**3,-32*d),(-20*d,(16 if t<.43 else -19)*h,5*d-14*h))
    p=i in (1,52,54)
    c=V((-4.4524 if p else {22:-14.3,13:10,24:11,33:10.5,4:10.7,39:10.7,41:10.7}.get(i,10.6 if i in (43,47,48,49,50,53,55,56) else 11.2),0,-12.437 if p else 0))
    f=ramp(.13 if p else .25,1,d);u=4*f*(1-f)
    off=V(((3.17388565*d if p else 0)-(6.8 if p else 9.8)*f-2.4*u,(26*f if p else 31.5)*f+(1.4 if t<.43 else -1.2)*u,-(18 if p else 27)*d-(6 if p else 5)*f))
    return tr(c+off,(-14*f-4*u,12*(1 if t<.43 else -1)*u,4*f-9*u))@tr(-c)
def pose(i,t=0,cast=-1,u=.4):
    dip=ramp(0,.2,t)*(1-ramp(.7,1,t))
    drop=ramp(.16,.4,t)*(1-ramp(.46,.7,t))
    route=(70,2,-23,9.5)
    if 2<=i<=4 or 39<=i<=46:route=(56,-4,-13,3)if i==2 else (65,-5,-14,3.2)
    if i>=47:route=[(52,-9,-24,9),(65,-7,-14,7.6),(65,-7,-14,7.6),(68,-5,-14,7.6),(65,-7,-14,3.2),(68,-5,-14,9),(63,-6,-16,7.7),(68,-5,-14,9),(68,-5,-14,7.6),(65,-7,-14,7.6)][i-47]
    r,p,y,z=route
    f=1-u if cast>=0 else 0.
    rack=sin(pi*clamp((t-.7)*5))
    offset={26:(2,-2.15,-1.1),29:(1.2,-1.3,-.7)}.get(i,(0,0,0))
    roll={26:.65,29:-2.1}.get(i,0)
    gun=tr(add(offset,(38-2*rack+11*drop+(18 if i==22 else 7)*dip,16,(-20 if i in (5,9,13,20) else -16)+z*dip-10*f)),(p*dip,-4+y*dip,r*dip+18*f+5*rack+roll))
    slot,pos,rot,l,off,angles=A[i]
    mag=feed(i,t,drop)
    wrist=gun@tr(pos,rot)
    if cast>=0:
        reach=ramp(0,.23,u)*(1-ramp(.6,1,u))
        dest,pos,rot=gestures[cast]
        if i==35:
            wrist=tr((27,-20,-32),(27,-8,28))
            reach=ramp(.08,.26,u)*(1-ramp(.69,.93,u))
            xyz=wrist.translation.lerp(V(pos),reach)
        else:xyz=wrist.translation.lerp(V(pos),reach)+V((0,-9,-3))*sin(pi*reach)
        if reach>=.5:slot=dest
        elif reach>.19 or i==35:slot='ready'
        wrist=M.Translation(xyz)@wrist.to_quaternion().slerp(tr(pos,rot).to_quaternion(),reach).to_matrix().to_4x4()
    elif t>0:
        weight=ramp(.01 if i==22 else .03,.16,t)*(1-ramp(.70,.94,t))
        arc=sin(pi*weight)
        target=mag@tr(off,angles)
        ramping=(3,-12.8,-10)if i in(4,39)else(-1.6,-4,-16.5)if i in(2,3)or i>=39 else(-1.6,-12.8,-5)
        xyz=pos.lerp(target.translation,weight)+V(ramping)*arc
        turn=weight
        if i==1:
            a=weight;b=1-a
            xyz=pos*(b**3)+V((-6,-20,-7.93))*(3*a*b*b)+(target.translation+V((2.084,0,-11.818)))*(3*a*a*b)+target.translation*(a**3)
            turn=ramp(.06,.75,a);arc*=1-ramp(.42,.76,a)
        q=tr(pos,rot).to_quaternion().slerp(target.to_quaternion(),turn)
        wrist=gun@tr(xyz,(0,-9*arc,0))@q.to_matrix().to_4x4()@tr(r=(0,0,-7*arc))
        if weight>=.48:slot=l
    d=wrist.translation-V((6,-25,-42))
    s=max(.91,min(1.55,d.length/32))
    sleeve=tr(wrist.translation,(degrees(atan2(d.z,hypot(d.x,d.y))),degrees(atan2(d.y,d.x)),0))
    mark=sleeve@anchor(s)
    return mark,wrist,slot,gun,sleeve@tr(s=s),mag
def project(p,width=1280,h=720):
    m=width*.5/tan(radians(47))
    return (round(width/2+p.y*m/p.x),round(h/2-p.z*m/p.x))
def initial():
    safety()
    for u in [pose(0,cast=x)for x in range(3)]+[pose(0,x) for x in (0,.16,.2,.23,.26,.3,.34,.4,.51,.6,.7)]:
        at=u[0].translation
        print(project(at),[round(x,2)for x in at],[(f'{i:.1f}')for i in u[3].inverted()@at])


def validate():
    safety()
    count=0
    for k in range(6):
        for role in ('base','dial'):
            n=name(k,role);pts,rgb=mesh(n)
            assert [c for c in set(rgb) if (c[0]>225 and c[1]<65)or(c[2]>220 and c[1]>180 and c[0]<140)]==[(84,239,255)]
            assert len(set(rgb))<=6
            for j in range(0,len(pts),3):
                a,b,c=pts[j:j+3];assert (b-a).cross(c-a).length>1e-6
            if role=='dial':
                assert max(hypot(p.x,p.y) for p in pts)<1.57
                assert min(p.z for p in pts)>-.11
            count+=len(rgb)
        outer=tree([p for j in range(0,len(mesh(name(k,'base'))[0]),3)
                    for tri in [mesh(name(k,'base'))[0][j:j+3]] if max(hypot(q.x,q.y)for q in tri)>.38 for p in tri])
        rotor=mesh(name(k,'dial'))[0]
        for u in range(24):
            turned=tree([tr((0,0,.45),(0,15*u,0))@p for p in rotor])
            assert not outer.overlap(turned),(k,u,'binding')
    print(count,'triangles, all seats and rotors clear')
def cylinder(mat,z0,z1,r):
    n=20
    pts=[mat@V((r*cos(i*tau/n),r*sin(i*tau/n),z))for i in range(n)for z in (z0,z1)]
    return Tree.FromPolygons(pts,[tuple(range(0,2*n,2)),tuple(range(1,2*n,2))]+[(2*j,2*j+1,(2*j+3)%(2*n),(2*j+2)%(2*n))for j in range(n)])
def verify():
    misses={};blocked={};visible=0;frames=0;rangeviews=[];alerts={}
    def report(tag,i):
        misses.setdefault(tag,set()).add(i)
    hands=['']+[p+'_'+k+'_'for p in ['argent','lens'] for k in 'gma']
    actual=mesh(name(0,'base'))[0]
    for i,n in enumerate(files):
        gun=body(n+'_preview')
        for c in range(-2,3):
            for j in (range(97)if c==-2 else (0,)if c==-1 else range(21)):
                t=j/100 if c==-2 else 0
                u=j/20
                if i==35 and c<0:continue
                mount,wrist,slot,frame,sleeve,mag=pose(i,t,c,u)
                frames+=1
                if slot in ('pair','ready'):continue
                if slot in ('load','box')and i in(1,38):continue
                if i==35 and not .3<=u<=.65:continue
                if slot in ('vertical','cradle')and i==29:continue
                p=mount.translation
                if p.x<15 or hypot(p.y,p.z)<=3.35+p.x*.081:
                    blocked.setdefault(c,set()).add(i)
                    continue
                visible+=1
                # Four overlapping spheres bound the canted face and swept rotor,
                # then the ends of the recessed ferrule. Report near misses too.
                def near(m,n):
                    q=m.inverted()@mount
                    if n.find_nearest(q.translation)[3]>4.59:return False
                    for h,r in ((0,2.49),(1,1.79),(-1.7,1.85),(-3.6,1.64)):
                        v=V((0,0,h))if h>=0 else tr(r=TILT).inverted()@V((0,0,h))
                        if n.find_nearest(q@v)[3]<r:return True
                    return False
                if near(frame,gun):report('frame '+str(c),i)
                if t and near(frame@mag,gun):report('mag',i)
                if slot in ('cast','cup','point')and u==.4:
                    rangeviews.append(project(p))
                for prefix in hands:
                    paw=body(prefix+'hand_'+slot)
                    if near(wrist,paw):
                        rel=wrist.inverted()@mount
                        for label,shape in [('shoe',cylinder(rel@tr(r=TILT).inverted(),-4.32,-1,1.74)),('rim',cylinder(rel,-.58,.5,2.46)),('dial',cylinder(rel,.3,1.56,1.60))]:
                            if paw.overlap(shape):
                                if label!='shoe'or tree([rel@v for v in actual[:396]]).overlap(paw):
                                    alerts.setdefault((i,c,label,slot),set()).add(j)
                    if near(frame@tr((-7.15 if i==21 else -6,4,-9)),body(prefix+'hand_right')):report('right '+str(c),i)
    for a,frameset in sorted(alerts.items()):print(a,min(frameset),max(frameset))
    assert not misses and not alerts,(misses,alerts)
    assert len(rangeviews)==57*3
    assert all(0<=x<1280 and 0<=y<720 for x,y in rangeviews)
    print('Motion tests',frames,'shown',visible,'aim exclusions',blocked,'clearance flags',misses,'cast projections',set(rangeviews))
if __name__=='__main__':
    if '--seat' in sys.argv:initial()
    else:validate();verify()
