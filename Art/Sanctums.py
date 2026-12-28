"""Summit. Blender 5.3, centimetres, 1 worker. Run in background with --factory-startup --python.
Local +X faces outward, +Y right, Z up. UE exported winding is reversed once.
"""
from math import pi,cos,sin,sqrt,radians
from pathlib import Path
import os,sys
root=Path(__file__).resolve().parents[1]
out=root/'Content/Models'
out.mkdir(exist_ok=True,parents=True)
try:import bpy
except ImportError:bpy=None
if bpy:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=.01
    scene.render.threads_mode='FIXED'
    scene.render.threads=1
    bpy.context.preferences.filepaths.save_version=0
palette=[
    '152f40 2a5264 6a989d eeebd3 c38d5a f7d378 197e87 44adb0 9dd9cd',
    '262330 403746 785249 ebc9a5 bb673c fab554 196268 49ad9e a7d5bd',
    '181937 373663 595489 f4eacc c98253 eac477 394ba8 6d8fd4 d59bc6']
sets=['pearl','ohm','weft']
D,M,A,I,C,G,L,F,B,S,Q=range(11)
mat={}
totals={}
catalog=[]
def add(a,b):return tuple(u+v for u,v in zip(a,b))
def sub(a,b):return tuple(u-v for u,v in zip(a,b))
def mul(a,k):return tuple(u*k for u in a)
def dot(a,b):return sum(u*v for u,v in zip(a,b))
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def unit(a):return mul(a,1/max(1e-12,sqrt(dot(a,a))))
def polar(r,t,z=0):return (r*cos(t),r*sin(t),z)
def tr(p,t):return (p[0]*cos(t)-p[1]*sin(t),p[0]*sin(t)+p[1]*cos(t),p[2])
def spokes(n,phase=0):return [phase+i*2*pi/n for i in range(n)]
def setup(index,name):
    global idx,stem,colors,pts,faces,groups
    idx=index
    stem='cis_'+(sets[index] if index>=0 else 'apex')+'_'+name
    colors=(palette[max(idx,0)]+' fff0ff ff355c').split()
    pts=[];faces=[];groups=[]
def tri(x,y,z,col):
    v=cross(sub(pts[y],pts[x]),sub(pts[z],pts[x]))
    if dot(v,v)<.000002:raise ValueError((stem,'degenerate',pts[x],pts[y],pts[z]))
    faces.append((x,y,z));groups.append(col)
def poly(base,list_,col):
    for j in range(1,len(list_)-1):tri(base+list_[0],base+list_[j],base+list_[j+1],col)
def extrusion(points,rings,n,col):
    # Check each connected solid before exporting. A folded strip can
    # march along -Z while most of the rest of the mechanism points up.
    begin=len(faces)
    p=len(pts);pts.extend(points)
    def side(i,k):
        return i*n+(k%n)
    poly(p,list(reversed(range(n))),col)
    for i in range(rings-1):
        for k in range(n):
            a,b,c,d=side(i,k),side(i,k+1),side(i+1,k+1),side(i+1,k)
            poly(p,[a,b,c,d],col)
    poly(p,list(range((rings-1)*n,rings*n)),col)
    work=faces[begin:]
    volume6=sum(dot(pts[i],cross(pts[j],pts[k])) for i,j,k in work)
    assert abs(volume6)>1.e-6,(stem,p,rings,n)
    if volume6<0:
        corrected[stem]=corrected.get(stem,0)+1
        faces[begin:]=[(i,k,j) for i,j,k in work]
corrected={}
def beam(a,b,r,col,n=7,r2=None):
    axis=unit(sub(b,a))
    x=unit(cross((1,0,0) if abs(axis[2])>.93 else (0,0,1),axis));y=cross(axis,x)
    extrusion([add(p,add(mul(x,radius*cos(t)),mul(y,radius*sin(t)))) for p,radius in ((a,r),(b,r if r2 is None else r2)) for t in spokes(n)],2,n,col)
def pipe(c,r,h,col,n=16,top=None):
    beam(add(c,(0,0,-h/2)),add(c,(0,0,h/2)),r,col,n,top)
def cube(c,d,col,yaw=0):
    extrusion([add(c,tr((i*d[0]/2,j*d[1]/2,k*d[2]/2),yaw)) for k in (-1,1) for i,j in ((-1,-1),(1,-1),(1,1),(-1,1))],2,4,col)
def ball(c,r,col,n=8,m=4):
    rr=r if isinstance(r,tuple) else (r,r,r)
    a=[]
    for i in range(m+1):
        t=-1.35+i*2.7/m
        for yaw in spokes(n):a.append(add(c,(rr[0]*cos(t)*cos(yaw),rr[1]*cos(t)*sin(yaw),rr[2]*sin(t))))
    extrusion(a,m+1,n,col)
def arc(c,r,start,end,w,h,col,n=12):
    p=[]
    for i in range(n+1):
        a=start+(end-start)*i/n
        # outward-cross-section normal points along increasing angle
        for side,z in ((1,1),(1,-1),(-1,-1),(-1,1)):
            p.append(add(c,polar(r+side*w/2,a,h/2*z)))
    extrusion(p,n+1,4,col)
def leaf(c,t,r,w,z,d,col,detail=True):
    # Slotted, diamond-section closed fronds, opening through a smooth arc.
    path=[]
    for a,k in ((0,.18),(.35,.84),(.6,1.),(.84,.61),(1,.048)) if detail else ((0,.21),(.54,1.),(1,.055)):
        x=r*a;rise=z*a+d*4.*a*(1.-a)
        path.extend(add(c,tr((x,y,rise+h),t)) for y,h in [(w*k,0),(0,.31*w*k),(-w*k,0),(0,-.19*w*k)])
    extrusion(path,len(path)//4,4,col)
def write(position):
    assert len(faces)<=9300 and len(set(groups))<=10,(stem,len(faces),len(set(groups)))
    assert max(abs(x) for q in pts for x in q)<1024
    stream=[]
    for face,co in zip(faces,groups):
        col=colors[co]
        rgb=[str(int(col[k:k+2],16)) for k in (0,2,4)]
        stream.append(' '.join(rgb+[(f'{value:.3f}'.rstrip('0').rstrip('.') if value else '0') for v in face[::-1] for value in pts[v]]))
    data='\n'.join(stream)+'\n'
    assert len(data)<1024*1024
    (out/(stem+'.tri')).write_text(data,encoding='ascii',newline='\n')
    totals[stem]=len(faces)
    catalog.append((stem,position))
    if not bpy:return
    mesh=bpy.data.meshes.new(stem)
    mesh.from_pydata(pts,[],faces);mesh.update()
    assert not mesh.validate(),stem
    chosen=sorted(set(groups))
    for co in chosen:
        key=colors[co]
        if key not in mat:
            color=tuple((int(key[i:i+2],16)/255)**2.2 for i in (0,2,4))+(1,)
            x=bpy.data.materials.new('Enamel '+key.upper());x.diffuse_color=color
            x.use_nodes=True
            p=x.node_tree.nodes.get('Principled BSDF')
            p.inputs['Base Color'].default_value=color;p.inputs['Roughness'].default_value=.34
            if co in (Q,S):
                p.inputs['Emission Color'].default_value=color;p.inputs['Emission Strength'].default_value=1.5
            else:p.inputs['Metallic'].default_value=.38 if co in (M,A,C,G) else .06
            mat[key]=x
        mesh.materials.append(mat[key])
    for f,co in zip(mesh.polygons,groups):f.material_index=chosen.index(co)
    obj=bpy.data.objects.new(stem,mesh);scene.collection.objects.link(obj)
    obj.location=position
    if '_lo' in stem:
        obj.hide_render=True
        obj.hide_set(True)
    obj['local_cm']=True
    obj['palette_lamp']='FFF0FF'
# The mechanical rose and chart faces are in YZ with +X approaching the eye.
def hoop(c,r,w,h,col,n=32,u=(1,0,0),v=(0,1,0)):
    x,y=unit(u),unit(v);normal=cross(x,y)
    base=len(pts)
    for a in spokes(n):
        side=add(mul(x,cos(a)),mul(y,sin(a)))
        pts.extend(add(c,add(mul(side,r+w*i*.5),mul(normal,h*j*.5))) for i,j in [(1,1),(1,-1),(-1,-1),(-1,1)])
    for i in range(n):
        for j in range(4):
            poly(base,[4*i+j,4*i+(j+1)%4,4*((i+1)%n)+(j+1)%4,4*((i+1)%n)+j],col)
def radial(r,t,x=0):return (x,r*cos(t),r*sin(t))
def wheel(x,r,w,h,col,n=36):
    hoop((x,0,0),r,w,h,col,n,(0,1,0),(0,0,1))
def stroke(path,r,col,n=5):
    for a,b in zip(path,path[1:]):beam(a,b,r,col,n)
def ribpath(path,w,d,col):
    # Closed extruded ribbon sweeping in +Y, above the walking plane.
    v=[]
    for i,p in enumerate(path):
        u=unit(sub(path[min(len(path)-1,i+1)],path[max(0,i-1)]))
        z=unit((0,-u[2],u[1]))
        for a,b in [(1,1),(1,-1),(-1,-1),(-1,1)]:
            v.append(add(p,add((a*w*.5,0,0),mul(z,b*d*.5))))
    extrusion(v,len(path),4,col)
def shaft(k):
    setup(k,'post')
    # 8.03 m buttress. Its dark internal carrier is a solid engine cylinder.
    for z,r,h,b in [(12,130,24,M),(29,124,10,G),(79,114,90,A),(128,117,8,C),(154,108,44,I),
                     (182,111,12,G),(637,121,24,I),(663,131,26,C),(680,136,9,S),(705,142,37,G),(755,118,65,M)]:
        pipe((0,0,z),r,h,b,16)
    if k==0:
        # Fluted nacre cusps, each terminating in a coloured shell valve.
        for i,t in enumerate(spokes(14)):
            beam(polar(105,t,165),polar(110,t,629),14,I if i%2==0 else B,8,19)
            beam(polar(118,t,166),polar(121,t,610),3.6,G,5)
            for n in (-1,1):
                beam(polar(107,t,405),polar(139,t+n*.175,702),7.6,C,6,11)
            ball(polar(128,t,628),18,G,6,3)
            leaf(polar(108,t,667),t,84,28,167,58,I if i%2==0 else A)
        for i,t in enumerate(spokes(7)):
            beam(polar(120,t,228),polar(126,t,327),12,A,7,20)
            ball(polar(130,t,324),18,S,7,4)
    elif k==1:
        for i in range(10):
            h=203+41*i
            hoop((0,0,h),124,29,24,C,24)
            hoop((0,0,h+13),128,15,5,G,24)
        for t in spokes(6):
            beam(polar(153,t,90),polar(153,t,696),13,D,7,14)
            for z in (103,330,575,671):
                beam(polar(102,t,z),polar(157,t,z),16,G,7)
            beam(polar(166,t,203),polar(166,t,626),4,S,4)
            ball(polar(131,t,729),31,C,7,3)
        for t in spokes(6,pi/6):
            beam(polar(138,t,84),polar(137,t,210),12,L,6)
            beam(polar(110,t,83),polar(149,t,83),15,F,6)
    else:
        for j,t in enumerate(spokes(12)):
            path=[polar(121,t+sin(pi*u)*.53,173+468*u) for u in (0,.24,.49,.76,1)]
            stroke(path,13,F if j%2 else L,6)
            stroke([polar(141,t-sin(pi*u)*.5,174+468*u) for u in (0,.24,.49,.76,1)],6,G,5)
            ball(polar(140,t-.5,402),16,S if j%2 else I,6,3)
            beam(polar(132,t,690),polar(130,t,888 if j%2 else 822),21,G,6,4)
            leaf(polar(115,t,736),t,59,22,80,27,B,False)
        for z in (226,375,442,594):
            hoop((0,0,z),136,20,8,A,16)
    write((k*1610,0,0))
def vault(k):
    setup(k,'vault')
    # Each arch spans two posts. The scale along local Y sets the bay width.
    samples=24
    def limb(x,s,h):
        return [(x,s*(500-498*u),22+h*(1-(1-u)**(2.1 if k==0 else 3.4 if k==1 else 1.65))**.62)
            for u in (i/samples for i in range(samples+1))]
    for s in (-1,1):
        cap=(312,191,254)[k]
        ribs=(1,2,3)[k]
        for j in range(ribs):
            x=(j-(ribs-1)*.5)*58.
            path=limb(x,s,cap+28*j)
            if s==1:path.reverse()
            ribpath(path,61 if k==0 else 31,23,[I,M,L][k])
            for direction in (-1,1):
                rim=[add(q,(direction*(31 if not k else 16),0,0)) for q in path]
                ribpath(rim,5,11,G if j%2==0 else F)
                ribpath([add(q,(0,0,-6)) for q in rim],4,3.5,S if k!=1 else C)
        if k==0:
            for i,q in enumerate(limb(0,s,cap)[3:23:3]):
                size=27+i*7
                leaf(add(q,(8,0,0)),s*pi*.5,size,29,82,17,B if i%2 else I)
                ball(add(q,(33,0,0)),13,G,7,3)
        elif k==1:
            for a,b in zip(limb(-38,s,cap)[:-1:4],limb(38,s,cap+28)[:-1:4]):beam(a,b,12,C,6)
            for j in range(7):
                h=83+21*cos(.45*j)
                beam((27,s*(140+j*32),212),(27,s*(140+j*32),h),6,C,5)
                beam((27,s*(140+j*32),h),(27,s*(140+j*32),h+20),9,S,5)
        else:
            for i,q in enumerate(limb(0,s,cap)[5:23:4]):
                beam(q,add(q,(0,0,-64+4*i)),2.7,G,4)
                ball(add(q,(0,0,-64+4*i)),(12,6,24),S if i%2 else I,5,3)
    beam((-64,0,cap+11),(64,0,cap+11),22,C,10)
    write((k*1610,-1450,0))

def greatwheel(k):
    # Forward face projects from +X. The rotating half carries its own
    # lantern glass, independent of the stationary architectural frame.
    setup(k,'ring')
    wheel(0,551,73,83,M,48)
    wheel(43,569,19,17,G,48)
    wheel(46,520,8,16,S,48)
    wheel(9,604,23,23,C,48)
    for i,t in enumerate(spokes(24)):
        beam(radial(535,t,40),radial(607,t,27),13,A if i%2 else G,6)
        ball(radial(555,t,61),18,S if i%3==0 else C,7,3)
        if k==0:
            # Venus comb. Fluted shells open radially from the glasswork.
            path=[]
            for q,spread,swell in ((0,.018,0),(.6,.071,32),(.92,.112,62),(1,.09,65)):
                r=550+q*(207 if i%2 else 135)
                for y,x in ((1,0),(0,16),(-1,0),(0,-17)):
                    path.append(radial(r,t+y*spread,swell+x))
            extrusion(path,4,4,I if i%2 else B)
        elif k==1:
            beam(radial(575,t),radial(684,t),45,C,7,30)
            beam(radial(642,t,27),radial(687,t,27),12,G,5)
            for w in (-1,1):beam(radial(645,t),radial(614,t+w*.083),14,M,4)
        else:
            beam(radial(575,t),radial(784 if i%3==0 else 690,t),16,G,6,2)
            beam(radial(597,t),radial(705,t+.126),7,I,5)
            beam(radial(705,t+.126),radial(597,t+pi/12),7,I,5)
            ball(radial(705,t+.126),13,B,6,3)
    # Four rear radial spider arms and hub bearing support the driven dial.
    beam((-8,0,0),(-109,0,0),81,C,12)
    for t in spokes(4,pi/4):
        beam(radial(39,t,-65),radial(574,t,-24),16,M,6)
    # Open behind the rose to retain backlight against the sky.
    write((k*1610,-2920,900))
    setup(k,'dial')
    wheel(0,472,16,19,G,48)
    wheel(3,485,7,8,S,48)
    wheel(0,103,34,29,C,24)
    beam((-139,0,0),(32,0,0),86,M,24)
    ball((27,0,0),(51,89,89),[B,C,L][k],16,6)
    ball((71,0,0),(22,48,48),S,14,5)
    if k==0:
        for j,t in enumerate(spokes(10)):
            stempath=[radial(r,t+q,16) for r,q in ((100,0),(248,.18),(390,.21),(472,0))]
            stroke(stempath,12,G,6)
            for side in (-1,1):
                xy=[radial(r,t+q*side,5) for r,q in ((109,0),(258,.163),(344,.13),(426,0))]
                stroke(xy,8.5,I,6)
            for n in range(3):
                c=radial(226+55*n,t,11)
                ball(c,(24,21,21),[A,S,L][n],7,3)
            # A stained-glass lancet behind the shell tracery.
            fan=[]
            for r,w in ((124,.01),(256,.145),(335,.135),(426,.01)):
                fan.extend(radial(r,t+e*w,x) for e,x in ((1,-6),(0,-2),(-1,-6),(0,-13)))
            extrusion(fan,4,4,F if j%2 else L)
        wheel(-20,377,8,11,A)
    elif k==1:
        for j,t in enumerate(spokes(12)):
            coil=[radial(r,t+q,x) for r,q,x in ((105,0,4),(180,-.019,8),(375,.201,38),(443,.236,10),(473,.215,1))]
            stroke(coil,27,M,7)
            for s in range(7):
                u=s/7.
                a=add(coil[1],mul(sub(coil[2],coil[1]),u))
                b=add(coil[1],mul(sub(coil[2],coil[1]),u+.103))
                beam(a,b,38,C if s%2 else G,7)
            beam(radial(158,t+.128,60),radial(382,t+.354,60),8,S,6)
            for r in (158,382):beam(radial(r,t+.19,0),radial(r,t+(.128 if r==158 else .354),60),12,C,6)
        wheel(-22,198,27,18,G,24)
    else:
        for i,r in enumerate([170,262,371]):
            wheel(-3*i,r,11,9,G if i%2 else F,48)
        for i,t in enumerate(spokes(9)):
            beam(radial(74,t,0),radial(469,t+.104,4),5.5,I,6)
            a=radial(371,t,22);b=radial(262,t+.33,19);c=radial(170,t+.23,17)
            stroke([a,b,c,radial(260,t-.36,19)],3.4,G,5)
            for s,q in enumerate([a,b,c]):
                ball(q,28 if s==0 else 15,S if s==0 else I,7,4)
        for i,t in enumerate(spokes(48)):beam(radial(468,t),radial(430 if i%3 else 408,t),4,S if i%3==0 else C,4)
    write((k*1610+108,-2920,900))

def sails(k):
    setup(k,'flag')
    beam((0,-128,-16),(0,128,-16),15,G,8)
    # Pitch hinge at the crossbeam. Each gore changes depth toward its tip.
    for n in range(7):
        y=(n-3)*30
        l=[912-abs(n-3)*111,763-(n%2)*147,648+46*n][k]
        def point(t,v,x=0):
            drift=sin(pi*t)*35+k*23*sin(pi*t*2)
            return (drift+x+(sin(n*1.42)*12)*t,y+v,-16-(l-16)*t)
        p=[]
        for s in range(13):
            for y1,x in ((15.2,2),(15.2,-2),(-15.2,-2),(-15.2,2)):
                p.append(point(s/12.,y1,x))
        extrusion(p,13,4,[I if n%2 else B,C if n in (0,6) else M,L if n%2 else A][k])
        for t in (.12,.84):
            beam(point(t,-14,4),point(t,14,4),3.4,G,5)
        stroke([point(t/12.,-13,4) for t in range(13)],2.9,G if n in (0,6) else C,4)
        # Linked constellation, lightning step or scalloped pearl.
        t=(.36+.17*sin(.91*n) if k!=1 else .34+.075*(n%3))
        ball(point(t,0,8),(6,11,16),S if n in (0,3,6) else G,6,3)
        beam(point(.9,0,6),point(1,0,6),4.2,G,5)
        beam(point(1,0,0),point(1.055,0,0),9,G,6,2)
    write((k*1610,-4040,1160))

def skyline(k):
    # One repeated opening in the distant parapet. Deliberately coarse profiles.
    setup(k,'choir')
    cube((0,0,33),(71,1040,66),M)
    for s in [-1,1]:
        beam((0,s*498,36),(0,s*498,513),38,A,6,21)
        beam((6,s*498,516),(6,s*498,701),37,C,6,4)
        if k==0:
            for i in range(6):
                beam((-14,s*(i*69+57),55),(0,s*478,633-(i*11)),19,I if i%2 else G,5,8)
        elif k==1:
            for i in range(4):
                pipe((0,s*(i*93+53),234),37,412-i*35,C if i%2 else D,6)
                pipe((0,s*(i*93+53),441-i*17.5),38,29,S,6)
            beam((33,s*475,127),(33,s*54,552),12,A,6)
        else:
            beam((0,s*443,78),(0,0,571),11,G,5)
            beam((0,s*422,372),(0,0,85),8,F,4)
            ball((0,s*168,359),22,S,6,3)
    if k==0:beam((0,-485,509),(0,485,509),11,A,6)
    if k==2:beam((0,0,45),(0,0,646),18,I,5,4)
    write((k*1610,-4920,0))
    # Chamber wall relief. Above the sightline, 40 cm maximum relief.
    setup(k,'frieze')
    cube((6,0,106),(12,811,204),M)
    for i in range(-5,6):
        y=i*71
        cube((14,y,106),(6,67,173),A if i%2 else D)
        for z in (20,192):cube((18,y,z),(10,63,7),G)
        if k==0:
            beam((25,y,54),(25,y,163-abs(i)*12),7,I,6)
            ball((26,y,163-abs(i)*12),12,S if i%3==0 else B,6,3)
        if k==1:
            for z in (66,116,163):cube((21,y,z),(11,39,24),C if z==116 else G)
            cube((27,y,116),(2,23,7),S)
        if k==2:
            h=105+sin(i*1.5)*54
            ball((28,y,h),9+2*(i%2),S if i%2 else G,6,3)
            if i<5:beam((29,y,h),(29,y+71,105+sin((i+1)*1.5)*54),2,I,5)
    write((k*1610,-5140,0))
    setup(k,'dish')
    pipe((0,0,46),194,90,M,12,170)
    hoop((0,0,88),166,22,27,G,12)
    hoop((0,0,102),175,10,6,S,12)
    if k==0:
        for t in spokes(12):
            leaf(polar(36,t,78),t,153,34,194,95,I)
            beam(polar(134,t,104),polar(180,t,259),6,G,5)
        pipe((0,0,162),63,170,C,12)
        ball((0,0,245),90,B,9,4)
    elif k==1:
        pipe((0,0,126),159,62,A,12)
        for t in spokes(6):
            pipe(polar(97,t,222),35,148,C,6,49)
            pipe(polar(97,t,308),50,25,G,6)
            pipe(polar(97,t,324),34,17,D,6)
        for z in (193,233,287):hoop((0,0,z),158,18,14,M,14)
    else:
        beam((0,0,80),(0,0,499),34,F,6,7)
        hoop((0,0,276),154,21,15,G,24,(0,1,0),(0,0,1))
        hoop((0,0,276),127,12,12,I,20,(1,0,0),(0,1,.25))
        hoop((0,0,276),125,12,11,A,20,(1,0,0),(0,-1,2))
        ball((0,0,276),49,S)
        ball((0,0,487),22,I)
    write((k*1610,-5830,0))
def court(k):
    # Engraved floor pieces are under 6cm tall at the playable scale.
    setup(k,'rug')
    for i,r in enumerate((84,120,349,378,524,799)):
        hoop((0,0,0),r,9 if i%2 else 4,.14,[C,I,A,G,M,C][i],40)
    for i,t in enumerate(spokes(16)):
        # A split compass, heat sink, or constellation with crosslinks.
        points=[polar(164,t,0),polar(344,t+.098,.07),polar(517,t+.076,.08),polar(786,t,.08)]
        if k==0:
            for sign in (-1,1):
                beam(polar(164,t),polar(368,t+.13*sign),3.7,A,4)
                beam(polar(368,t+.13*sign),polar(725,t),4,C,4)
        elif k==1:
            cube(polar(610,t),(420,33,1.6),M,t)
            for j in range(3):cube(polar(437+67*j,t,1.12),(19,24,.58),G,t)
        else:
            stroke(points,2.5,G,4)
            beam(points[2],polar(349,t+.33),2,A,4)
            for j,p in enumerate(points):pipe(add(p,(0,0,1)),9+i%3,1.8,I if j%2 else G,6)
    # Scale the engraving, including inset rods, into a thin inlay at Z=1.5.
    for i,p in enumerate(pts):pts[i]=(p[0],p[1],p[2]*.11)
    write((k*1730,-7130,0))
    setup(k,'key')
    for s in (-1,1):
        path=[(0,0,-40),(0,42*s,0),(0,0,43)]
        stroke(path,8,M,5)
        stroke([add(q,(7,0,0)) for q in path],3.7,G,5)
        beam((4,0,-56),(4,s*22,-32),4.5,S,4)
    for j in range(k+1):beam((9,17*j-8.5*k,-10),(9,17*j-8.5*k,11),4,S,4)
    write((k*1610,-8430,238))
    setup(k,'console')
    pipe((0,0,.38),209,.76,M,36)
    hoop((0,0,1),201,13,.9,C,32)
    hoop((0,0,1),184,12,.9,Q,32)
    hoop((0,0,1),118,8,.92,A,24)
    pipe((0,0,1.18),40,.84,Q,8)
    for i,t in enumerate(spokes(12)):
        cube(polar(154,t,1.5),(34,14,.84),G if i%3 else Q,t)
        cube(polar(93,t,1.4),(40,9,.84),A,t+(-.36 if k==0 else .18 if k==1 else .62))
    write((k*1610,-8430,0))
    setup(k,'iris')
    hoop((0,0,.33),131,8,.63,I,24)
    for i,t in enumerate(spokes(3)):
        # Engaging the keyed collar lines the white bolts up at the datum.
        cube(polar(136,t,.8),(22,25,1.39),G,t)
        for s in (-1,1):
            beam(polar(165,t,.9),polar(133,t+s*.198,.9),1.84,I,4)
            beam(polar(150,t,.8),polar(92,t+s*.28,.81),1.44,C,4)
        pipe(polar(132,t,1.7),9,1.54,S,6)
    write((k*1610,-8430,3))
if __name__=='__main__':
    for k in range(3):
        shaft(k);vault(k);greatwheel(k);sails(k);skyline(k);court(k)
    if bpy:
        source=bpy.data.texts.load(str(Path(__file__).resolve()))
        source.filepath="//Sanctums.py"
        bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Sanctums.blend'),compress=True)
    print('Outward adjustments',corrected)
    print(len(totals),sum(totals.values()),totals)

