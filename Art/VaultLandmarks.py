"""Aperture. Kinetic architecture. Blender 5.3, centimetres, 1 worker. Run in background with --factory-startup --python.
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
    '142842 2a4761 6d98a0 f2efc5 b07146 f2c75e 156772 42c1bb c2efd3',
    '201828 443241 8b5150 f8d7a9 af4a28 f79946 632027 e65622 fecc60',
    '102545 265377 438598 f4ecce bd5132 fcb95a 12555a 0ca999 70eacf']
sets=['spire','bore','locks']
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
def extrusion(points,rings,n,col,flip=False):
    p=len(pts);pts.extend(points)
    def side(i,k):
        return i*n+(k%n)
    poly(p,list(reversed(range(n))),col)
    for i in range(rings-1):
        for k in range(n):
            a,b,c,d=side(i,k),side(i,k+1),side(i+1,k+1),side(i+1,k)
            poly(p,[a,b,c,d],col)
    poly(p,list(range((rings-1)*n,rings*n)),col)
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

def clock(c,r,w,h,col,n=18):
    hoop(c,r,w,h,col,n,(0,1,0),(0,0,1))

# All architectural parts use exactly one sRGB vertex palette draw.
# Room-local cm become engine draw scales below. No negative transforms.
features=[]
def save(at=(0,0,0),scale=1):
    global pts
    pts=[mul(a,1/scale) for a in pts]
    write(at)
    features.append((idx,stem,at,scale))
    if bpy:
        obj=bpy.data.objects[stem];obj.scale=(scale,)*3;obj['draw_scale']=scale
def crescent(c,r,lo,hi,w,d,col,n=16):
    arr=[]
    for i in range(n+1):
        a=lo+i*(hi-lo)/n
        for sign,side in [(1,1),(1,-1),(-1,-1),(-1,1)]:
            arr.append(add(c,radial(r+sign*w*.5,a,d*side*.5)))
    extrusion(arr,n+1,4,col)
def thorn(origin,tip,width,thick,col):
    axis=unit(sub(tip,origin));u=unit(cross((1,0,0),axis));v=cross(axis,u)
    pts_=[]
    for t,w in [(0,.63),(.37,1.),(.76,.51),(1,.04)]:
        for a,b in ((1,0),(0,1),(-1,0),(0,-1)):
            pts_.append(add(add(origin,mul(axis,t*dot(axis,sub(tip,origin)))),add(mul(u,a*w*width),mul(v,b*w*thick))))
    extrusion(pts_,4,4,col)
def bolt(c,r,col):
    beam(c,add(c,(r*.82,0,0)),r,col,6)
def pad(x,y,z,r,dx,col,n=16):
    beam((x-dx/2,y,z),(x+dx/2,y,z),r,col,n)
def rotate(c,t):
    x,y,z=c
    return (x,y*cos(t)-z*sin(t),y*sin(t)+z*cos(t))
def clockwork(c,r,x,n,col,glow=False):
    clock(c,r,r*.09,x,col,36)
    if glow:clock(add(c,(x/2,0,0)),r*.96,r*.029,4,S,36)
    for t in spokes(n):
        a=add(c,radial(.25*r,t))
        b=add(c,radial(.97*r,t+.31))
        beam(a,b,.067*r,col,5,r*.036)
        bolt(add(c,radial(r,t+.31,x*.44)),r*.049,G)

# I. The open sun. Sculptural plinth, split crescent, radial mirror kites
# and the nested retrograde escapement move without changing the room.
setup(0,'solarium')
for z,r,w,matl in [(21,160,50,D),(53,176,18,G),(67,158,11,S),(87,147,24,M),(119,120,45,L)]:
    pipe((0,0,z),r,w,matl,24)
beam((0,0,118),(-99,0,324),110,M,12,76)
beam((-104,0,258),(-104,0,1250),65,D,12,45)
for z in (296,401,707,925,1092):pipe((-104,0,z),70,22,C,12)
O=(0,0,1240)
for s in (-1,1):
    # Diverging side knees and sockets
    curve=[(-55,s*55,82),(-72,s*256,227),(-102,s*468,401),(-123,s*551,695),(-99,s*659,888),(-84,s*801,966)]
    stroke(curve,31,G)
    stroke([(-120,s*37,262),(-120,s*606,924),(-121,s*877,1240)],47,M)
    stroke([(-94,s*18,674),(-93,s*518,1118),(-94,s*919,1240)],27,L)
    for p in curve[1:-1]:pad(*p,45,60,C,8);bolt(add(p,(22,0,0)),25,G)
    if s==1:pad(-74,0,1240,139,138,C)
    # Prongs at zenith, long lead-in strokes towards the sun
    p=(0,s*933,1240)
    pad(*p,90,148,M,12)
    pad(83,s*933,1240,67,34,G,12)
    clock((98,s*933,1240),41,16,10,L)
    bolt((100,s*933,1240),23,S)
for radius,w,d,col,shift in [(901,69,90,L,-8),(940,23,96,G,0),(881,12,12,S,43)]:
    crescent(add(O,(shift,0,0)),radius,radians(111),radians(429),w,d,col,54)
for side in (-1,1):
    t=radians(90+side*21)
    end=radians(90+side*5)
    thorn(add(O,radial(901,t)),add(O,radial(1160,end)),69,35,I)
    bolt(add(O,radial(898,t,37)),44,G)
    for j in range(6):
        a=radians(120+10*j) if side>0 else radians(60-10*j)
        thorn(add(O,radial(944,a)),add(O,radial(1190-22*j,a-.055*side)),48,27,I if j%2==0 else F)
for j in range(19):
    t=radians(135+15*j)
    bolt(add(O,radial(918,t,42)),17,G)
    if j%3==1:thorn(add(O,radial(962,t)),add(O,radial(1040,t)),31,21,C)
save(scale=2.5)

setup(0,'meridian')
# Tapered, sweated brass mirrors, index notches and a toothed split halo
clock((0,0,0),781,32,52,M,56)
clock((35,0,0),780,14,23,G,48)
clock((0,0,0),365,33,64,C,36)
for i,t in enumerate(spokes(12)):
    inner=radial(368,t,-3)
    tip=radial(781,t+.22)
    beam(inner,tip,19,L,6,12)
    thorn(inner,tip,95,42,I if i%3==0 else F if i%3==1 else A)
    thorn(add(inner,(32,0,0)),add(tip,(21,0,0)),19,18,G)
    beam(tip,radial(818,t+.22),22,G,5,13)
    bolt(radial(781,t+.22,32),21,S)
    if i%3==0:crescent((12,0,0),822,t-.13,t+.26,18,25,I,7)
    beam(radial(382,t+.085,-30),radial(555,t+.42,-30),13,M,5,7)
save(O)
setup(0,'glint')
pad(0,0,0,157,69,D,22);clock((32,0,0),151,23,45,G,24)
pad(55,0,0,125,62,A,12);pad(89,0,0,97,18,L,12)
ball((93,0,0),(38,74,74),S,12,5)
clock((27,0,0),297,28,32,L,32)
clock((-15,0,0),331,14,22,G,32)
for i,t in enumerate(spokes(8)):
    tip=radial(308,t)
    beam(radial(133,t-.31),tip,23,C,5,17)
    thorn(radial(159,t-.31,14),radial(308,t,14),41,22,I)
    bolt(radial(308,t,25),21,G)
    beam(radial(305,t,-5),radial(337,t,-19),8,F,5)
save(O)

# II. Cinder Bore. The twin eccentric rollers are mounted on opposite
# sides of the anvil. Only visual changes to the press follow charge state.
setup(1,'press')
for z,r,w,shade in [(20,191,48,D),(57,183,30,G),(86,175,30,C),(105,174,11,S),(147,147,79,L),(211,176,55,M)]:
    pipe((0,0,z),r,w,shade,16)
pipe((0,0,242),200,36,A,8,246)
cube((0,0,276),(394,458,38),D)
cube((0,0,294),(241,314,12),S)
for i,t in enumerate(spokes(8,pi/8)):
    beam(polar(174,t,53),polar(151,t,223),14,C,6)
    beam(polar(183,t,75),polar(165,t,211),8,I,6)
# Crown truss seats against the pair of existing 16.6 m girders.
cube((0,0,1485),(1692,164,80),M)
cube((0,0,1420),(395,2240,93),D)
cube((173,0,1443),(58,2178,44),C)
cube((206,0,1420),(23,2167,22),G)
for x in (-1,1):
    beam((x*769,0,1454),(x*128,0,1190),45,L,6)
    cube((x*270,0,1428),(96,206,141),A)
for s in (-1,1):
    # Breadth is seen from the central floor between the shoulders.
    cube((0,s*1071,1324),(380,120,204),A)
    cube((0,s*1063,1280),(400,142,55),G)
    stroke([(-170,s*155,186),(-170,s*632,360),(-170,s*1055,665),(-170,s*1055,1410)],45,L)
    stroke([(-167,s*91,253),(-167,s*692,822),(-167,s*691,1399)],67,M)
    beam((-161,s*1044,841),(-161,s*434,806),58,C,6)
    beam((-168,s*1021,621),(-168,s*646,1267),46,C,6)
    pad(-135,s*699,842,153,100,M,16)
    pad(-33,s*699,842,88,218,L,12)
    # Opposed slide rails beside the die. Heated rails taper, the bright
    # metal is recessed on the sides so the target glyph remains dominant.
    for sign in (-1,1):
        v=(sign*116,s*249,0)
        for lo,hi,r,col in ((240,645,40,C),(645,1180,27,A),(1180,1395,43,M)):
            pipe(add(v,(0,0,(lo+hi)/2)),r,hi-lo,col,10)
        for z in (360,412,464,516,568,620):pipe(add(v,(0,0,z)),46,17,M,10)
    for j in range(6):
        y=(422+j*113)*s
        cube((198,y,1394),(32,44,52),D)
        cube((217,y,1394),(12,20,35),I)
    # Counterweighted pressure pipes leading to both pistons.
    stroke([(-160,s*288,552),(-160,s*376,470),(-160,s*773,533),(-160,s*949,1026),(-160,s*928,1399)],21,G)
    beam((142,s*288,491),(142,s*288,892),16,F,6)
    beam((121,s*216,605),(121,s*298,477),18,C,5)
for z,r,w,shade in [(920,155,65,C),(1085,189,280,M),(1321,216,119,C),(1279,211,60,A)]:
    pipe((0,0,z),r,w,shade,12)
for z in range(982,1240,58):pipe((0,0,z),203,21,L,12)
pad(191,0,1106,115,66,C,12)
clock((228,0,1106),93,13,8,G,16)
for j in (-1,0,1):
    cube((227,j*39,1106),(11,26,61 if j else 116),S)
save(scale=2)

setup(1,'eccentric')
clockwork((0,0,0),262,92,8,C,True)
clock((0,0,0),296,22,78,D,32)
for j,t in enumerate(spokes(20)):
    beam(radial(255,t),radial(332,t),29,M if j%5 else G,5,33)
    bolt(radial(306,t,18),16,C)
    if j%5==0:bolt(radial(278,t,27),13,S)
pad(9,0,0,89,149,D,16)
pad(78,0,0,66,30,A,8)
bolt((89,0,0),48,L)
crescent((63,0,0),191,-.62,.62,101,50,M,8)
crescent((88,0,0),192,-.6,.6,24,10,G,8)
for t in (-.49,.49):bolt(radial(190,t,90),23,C)
save((21,-699,842))
setup(1,'ram')
cube((0,0,38),(253,345,76),M)
cube((0,0,17),(265,355,22),G)
pipe((0,0,87),142,59,C,12,114)
pipe((0,0,401),83,617,A,10)
for h in (120,168,216,264):
    pipe((0,0,h),120,27,D,12)
    pipe((0,0,h+20),105,13,F,12)
for s in (-1,1):
    cube((0,s*135,139),(129,48,173),L)
    beam((69,s*127,172),(126,s*177,69),11,G,5)
    for j in range(4):cube((65,s*135,97+j*32),(12,25,18),I)
pad(115,0,50,47,53,C,6)
bolt((138,0,50),24,G)
save((0,0,343))

# III. Dawn Locks. A drydock-built flying fish carries the tide gauge
# behind its lantern eyes. Sails pivot from cam drums on either flank.
setup(2,'aqueduct')
for s in (-1,1):
    # Bracketed stanchions meet the original twin crane run at y +/- 4400.
    # The north rail stands 322 cm above the south rail.
    h=-1650 if s>0 else -1328
    y=s*4410
    beam((-1160,y,h),(-710,y,-365),86,M,8)
    stroke([(-1160,y,h),(-1160,y,-131),(-890,y,0),(160,y,0)],74,L)
    beam((-1120,y,-208),(-54,y,0),28,G,6)
    beam((-686,y,-350),(-276,y,-11),47,C,6)
    for z in (h+80,h+160,h+322):pipe((-1160,y,z),113,39,C,8)
    for r,z in ((144,-128),(176,-72),(98,135),(52,281)):pipe((-1150,y,z),r,178,G if r==98 else L,10)
    ball((-1150,y,377),75,S)
    cube((0,y,-68),(385,145,319),M)
    cube((0,y,-137),(406,213,61),G)
    beam((0,y,-126),(0,y-s*855,0),32,M,6)
for z in (0,215):cube((0,0,z),(151,8990,86),A if not z else L)
for s in (-1,1):
    cube((80*s,0,-27),(17,8729,23),G)
    for j in range(13):
        u=-4355+670*j
        for a in (-1,1):beam((s*55,u+338,215),(s*55,u+338+a*330,0),15,M,5)
        if j%2==0:beam((s*69,u+500,-21),(s*69,u+223,-21),11,S,5)
for j in (-1,0,1):
    pipe((0,j*2680,249),72,293,L,8,29)
    pipe((0,j*2680,375),65,58,G,8)
save(scale=5)
setup(2,'glassfin')
# Bilateral clinker hull, cross-section rings with swept profile.
def hull(limits,col,n=14):
    data=[]
    for x,y,z,b in limits:
        data.extend((x,cos(t)*y,b+sin(t)*z) for t in spokes(n))
    extrusion(data,len(limits),n,col)
stations=[(-774,82,109,11),(-576,154,179,2),(-274,237,262,0),(110,268,302,16),(431,243,281,28),(684,161,177,28),(810,68,55,64)]
hull(stations,L)
for i,(x,yr,zr,h) in enumerate(stations):
    hull([(x-19,yr+13,zr+13,h),(x+19,yr+13,zr+13,h)],M if i%2 else G)
for s in (-1,1):
    # Cream sheer strake and copper guard rail with teal light marks.
    path=[(x,s*y,h) for x,y,z,h in stations]
    stroke(path,22,C)
    stroke([(x,s*y,h-35) for x,y,z,h in stations],12,I)
    for x,y,z,h in stations[1:-2]:
        beam((x,s*(y-25),h+94),(x,s*(y+14),h+94),36,D,10)
        beam((x,s*(y+11),h+94),(x,s*(y+23),h+94),24,B,8)
    # Raised snout and swept fin roots
    beam((400,s*147,16),(571,s*242,62),109,M,10,76)
    beam((552,s*215,62),(591,s*264,69),88,G,12,72)
    ball((587,s*264,69),(54,39,51),S)
    stroke([(815,s*22,90),(653,s*94,213),(330,s*141,278)],18,I)
    beam((802,s*59,64),(891,s*68,125),14,C,6,5)
    beam((12,s*144,24),(12,s*346,24),72,M,10,52)
    beam((12,s*293,24),(12,s*343,24),69,G,12)
    for j in range(4):
        x=-418+j*190
        beam((x,0,-166),(x,s*118,-280),26,A,6)
    cube((-116,s*100,-283),(733,64,70),M)
    cube((-94,s*104,-302),(761,71,22),G)
    # Raised sweeps over gills and tail tang.
    for j in range(3):
        x=320+69*j
        stroke([(x,s*(245-10*j),23),(x-106,s*(261-9*j),-80),(x-213,s*(225-6*j),-143)],16,F)
    for j in range(3):
        x=-380-110*j
        stroke([(x,s*(217-34*j),33),(x+87,s*(217-34*j),-68),(x+120,s*(210-30*j),-134)],12,C)
for x in (-280,27,254):
    cube((x,0,-325),(97,244,77),L)
    cube((x,0,-357),(141,208,34),I)
cube((-45,0,-375),(683,145,35),M)
for i in range(6):cube((-290+92*i,0,-392),(53,89,16),S)
# Upper tram wheel housing on the track underside. Two load straps.
for x in (-363,319):
    for s in (-1,1):
        beam((x,s*147,93),(x,s*43,720),23,C)
        beam((x+97,s*136,93),(x+14,s*55,632),19,I,6)
    cube((x,0,693),(189,240,97),M)
    cube((x,0,652),(214,261,26),G)
    for j in (-1,1):
        beam((x+j*57,-127,718),(x+j*57,127,718),44,L,10)
        beam((x+j*57,-142,718),(x+j*57,142,718),27,C,8)
cube((-22,0,586),(806,82,57),D)
beam((-795,0,11),(-729,0,11),106,M,12)
pipe((-778,0,11),59,254,G,10)
save((0,0,-805),1.25)
def wing(s,name):
    setup(2,name)
    beam((-112,0,0),(112,0,0),27,C,8)
    # Prism-section, shallow-camber kitecloth. All faces are closed.
    for i in range(4):
        dx=238-i*200
        dy=628-87*i
        p0=(59-i*33,0,0)
        tip=(dx,s*dy,41-i*14)
        beam(p0,tip,15,G,5,4)
        a=add(p0,(-7,s*4,3))
        b=add(tip,(-151,-s*103,-8))
        path=[]
        for f,w in ((0,.10),(.44,1.),(.76,.66),(1,.02)):
            q=add(a,mul(sub(b,a),f))
            q=add(q,(0,0,27*sin(pi*f)))
            for side,h in [(1,0),(0,-s),(-1,0),(0,s)]:
                path.append(add(q,(side*75*w,0,16*h*w)))
        extrusion(path,4,4,I if i%2==0 else F)
        beam(add(p0,(0,0,7)),b,7,L,5,2)
    save((12,s*325,24-805))
wing(1,"reef")
wing(-1,"tack")
setup(2,'rudder')
beam((12,0,0),(-314,0,0),65,M,10,9)
for s in (-1,1):
    tip=(-553,0,s*324)
    beam((-84,0,0),tip,26,C,8,7)
    stroke([(-459,0,s*271),(-412,0,s*132),(-330,0,s*28),(-100,0,s*13)],24,L)
    for j in range(3):beam((-141-70*j,0,s*19),(-307-55*j,0,s*(111+j*46)),14,G if j==0 else A,6,9)
    beam((-310,0,s*135),(-493,0,s*267),14,I,7)
save((-778,0,11-805))

# The casting line runs beneath a ceiling girder on a second axis. A pair
# of counterbalanced pots cross behind the press, never above combat floor.
setup(1,'ladle')
pipe((0,0,-588),180,297,M,12,248)
pipe((0,0,-461),252,44,D,12)
pipe((0,0,-434),238,27,F,12)
pipe((0,0,-418),188,13,S,16)
for t in spokes(8,pi/8):
    beam(polar(184,t,-714),polar(248,t,-474),17,C,5)
    beam(polar(201,t,-648),polar(233,t,-532),14,G,5)
for z,r in ((-729,180),(-668,196),(-467,254)):hoop((0,0,z),r,26,32,L,16)
for side in (-1,1):
    pad(side*226,0,-517,73,94,C,8)
    pad(side*265,0,-517,44,47,G,10)
    stroke([(side*274,0,-517),(side*281,0,-328),(side*183,0,-201),(side*65,0,-157)],20,M)
    beam((side*63,0,-147),(side*61,0,-60),19,C,6)
cube((0,0,-147),(195,86,59),G)
cube((0,0,-48),(189,411,74),L)
for s in (-1,1):beam((-132,130*s,-60),(132,130*s,-60),60,M,10)
save((0,1840,1447))

# Each airlock carries a maker's crest wired into the gate. Separate reliefs
# leave the original glyph strip, door leaf movement and sill completely clear.
for theme in range(3):
    setup(theme,'pediment')
    cube((0,0,23),(163,1175,63),M)
    cube((53,0,61),(80,1235,22),G)
    for s in (-1,1):
        cube((0,s*519,93),(143,94,89),C)
        beam((-20,0,0),(-20,s*392,201),29,M,6)
        beam((-20,s*585,60),(-20,s*385,218),35,L,6)
        if theme==0:
            for j in range(4):
                start=(0,s*(190+j*70),86)
                end=(0,s*(354+j*86),583-j*67)
                thorn(start,end,57,27,I if j%2 else F)
                beam(start,add(end,(9,0,-41)),10,G,5)
            thorn((0,s*53,391),(0,s*122,669),34,22,G)
        elif theme==1:
            for j in range(3):
                x=s*(261+j*107);top=522-j*91
                pipe((0,x,top/2+35),43,top-70,L,10)
                pipe((0,x,top),55,45,M,10)
                for z in (111,top-45,top-84):pipe((0,x,z),51,17,G,10)
                pipe((0,x,top+24),38,9,S,10)
                cube((46,x,top*.53),(13,38,top*.33),F)
            stroke([(0,s*517,43),(0,s*603,206),(0,s*628,398)],24,C)
        else:
            beam((0,s*530,52),(0,s*530,464),18,G)
            ball((0,s*530,456),29,S)
            beam((0,s*530,420),(0,s*175,229),8,C,5)
            for j in range(4):
                x=s*(268+62*j)
                z=229.+(abs(x)-175)*.526
                thorn((0,x,z),(0,x-25*s,z-93-j*13),30,16,I if j%2 else F)
            for j in (-1,1):
                stroke([(0,s*177,100+j*14),(0,s*381,147+j*14),(0,s*543,63+j*14)],9,A)
    cube((-24,0,163),(105,158,211),L)
    clock((0,0,271),171,36,72,M,26)
    clock((45,0,271),175,17,26,G,26)
    pad(0,0,271,67,140,A,10)
    save((0,2420,0))
    setup(theme,'seal')
    pad(0,0,0,51,43,C,12)
    bolt((19,0,0),34,S)
    clock((0,0,0),132,11,19,L,20)
    for j,t in enumerate(spokes([8,6,4][theme])):
        tip=radial(131,t)
        beam(radial(41,t),tip,10,G,5)
        if theme==0:thorn(radial(47,t,5),radial(133,t+.25,7),22,16,I)
        elif theme==1:beam(radial(87,t),radial(144,t),25,C,6,30)
        else:thorn(radial(56,t),radial(135,t-.65),32,17,F)
        bolt(add(tip,(11,0,0)),10,S)
    save((91,2420,271))

# Long-distance silhouettes designed as an asymmetric skyline through the
# entrance frames. The only repeated sector-scale geometry, one vertex batch.
setup(0,'horizon')
pipe((0,0,2010),611,4040,M,8,338)
pipe((0,0,4170),488,404,C,8)
pipe((0,0,4353),523,193,I,8)
pipe((0,0,5001),358,1180,L,8,102)
pipe((0,0,5690),116,605,G,6,25)
clock((0,0,5220),721,81,87,G,21)
clock((0,0,5220),576,43,153,F,18)
for s in (-1,1):
    beam((0,s*237,2600),(0,s*894,4792),168,L,5,64)
    beam((0,s*677,3938),(0,s*622,5337),67,I,5,33)
    thorn((0,s*358,4000),(0,s*701,5553),183,83,C)
    beam((0,s*396,4303),(0,s*955,4643),74,G,5)
save((0,7500,0),6)
setup(1,'horizon')
# Vent pipes attach just below the long horizontal wall courses.
cube((0,0,574),(178,1727,918),M)
for s in (-1,1):
    y=s*756
    stroke([(120,0,971),(207,y,948),(221,y,272),(64,y,104)],99,C,6)
    for z in (331,755):pipe((221,y,z),143,87,G,8)
for i in range(-2,3):
    y=i*236
    cube((107,y,565),(76,173,616),L)
    cube((148,y,559),(26,93,519),F if i%2==0 else G)
    cube((165,y,539),(9,22,441),S)
for z in (192,437,685,908):
    cube((179,0,z),(47,1278,61),D)
for s in (-1,1):
    cube((148,515*s,1000),(225,381,92),A)
save((0,7500,0),1.25)
setup(2,'horizon')
cube((0,0,215),(447,2421,354),M)
beam((0,0,210),(0,0,4308),111,M,7,45)
for y in (-1,1):
    beam((0,0,4120),(0,1490*y,1523),22,C,5)
    beam((0,0,2637),(0,1190*y,2117),55,G,5)
    beam((0,0,1334),(0,1490*y,1523),53,A,6)
    beam((0,791*y,321),(0,1392*y,1600),47,L,6)
    for i in range(3):
        # A ballooning stacked kite sail. Wedge ribs replace fabric alpha.
        peak=3958-801*i
        shade=(I if y>0 else F) if i!=1 else (L if y>0 else I)
        cloth=[]
        for t in [0,.22,.58,1.]:
            w=1081-195*(2-i)+319*t
            for x,d in ((-17,0),(-17,y*w),(17,y*w),(17,0)):
                cloth.append((x+216*sin(t*pi)+102*abs(d)/w,d+y*90,peak-t*749-abs(d)*.5))
        if y<0:
            cloth=[p for j in range(0,16,4) for p in reversed(cloth[j:j+4])]
        extrusion(cloth,4,4,shade)
    thorn((0,0,4115),(0,y*567,4470),81,74,G)
save((0,7500,0),5)

print('Exported',len(features),'assets',sum(totals.values()),totals)
if bpy:
    from mathutils import Vector
    # In-file preview rigs. Positive component scale and UE-compatible pivots.
    def motion(o,keys):
        for frame,z,yaw,pitch,roll in keys:
            o.location.z=z
            o.rotation_euler=(radians(-roll),radians(-pitch),radians(yaw))
            for kind in ('location','rotation_euler'):o.keyframe_insert(data_path=kind,frame=frame)
    for theme,stem,at,scale in features:
        o=bpy.data.objects[stem]
        o.location.x+=theme*5120
        name=stem.split('_')[-1]
        if name=='eccentric':
            copy=o.copy();copy.location.y=699;scene.collection.objects.link(copy)
            motion(copy,[(1,842,0,0,0),(180,842,0,0,-90)])
        frames=range(1,242,20)
        amp=1 if name!='tack' else -1
        def pose(t):
            z=at[2]
            if name=='meridian':return z,0,0,56*t
            if name=='glint':return z,0,0,-122*t
            if name=='seal':return z,0,0,120*t
            if name=='eccentric':return z,0,0,160*t
            if name=='ram':return 440-98*cos(t*4*pi),0,0,0
            if name in ('reef','tack'):return z,0,0,amp*(4-11*sin(t*2*pi))
            if name=='rudder':return z,18*cos(t*2*pi),0,0
            return z,0,0,0
        if name in ('meridian','glint','seal','eccentric','ram','reef','tack','rudder'):
            motion(o,[(k,*pose((k-1)/240)) for k in frames])
    scene.frame_end=240;scene.frame_set(41)
    bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/VaultLandmarks.blend'))

