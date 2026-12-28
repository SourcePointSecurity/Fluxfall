"""Aurora vaults. Blender 5.3, centimetres, 1 worker. Run in background with --factory-startup --python.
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
    '182b33 365553 77ab9b eaf5d0 ba7a41 ebce6b 0d797f 29ae9c acffdc',
    '241f29 4c3641 953542 f2d3a4 b35832 f4af5a 643023 da5b26 fda740',
    '142942 29526a 477ca1 e9eee0 c74e21 f0a342 146966 3ac696 8cf2ce']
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
def seal(c,r,k):
    # Three house marks. Sun over a broken halo, white-hot chevron,
    # pinioned dragonfly. Repeated in relief and on the coffer.
    X,Y,Z=c
    def spot(y,z,x=0):return (X+r*x,Y+r*y,Z+r*z)
    if k==0:
        clock(c,r*.84,.085*r,r*.145,G,18)
        clock(spot(0,0,.05),.52*r,.14*r,.12*r,I,12)
        ball(spot(0,0,.08),(.11*r,.31*r,.31*r),F,8,3)
        for t in spokes(8):beam(add(c,radial(.40*r,t,.08*r)),add(c,radial(.93*r,t,.08*r)),.081*r,C,4,.02*r)
    elif k==1:
        for side in (-1,1):
            for i in range(3):
                t=-.96+.45*i
                beam(spot(0,t),spot(side*(.91-i*.18),t+.75),r*.094,[G,C,S][i],5,.053*r)
        beam(spot(0,.07),spot(0,1.03),.24*r,F,6,.022*r)
    else:
        beam(spot(0,-.96),spot(0,.36),.024*r,G,6,.13*r)
        ball(spot(0,.49),.178*r,S)
        for side in (-1,1):
            for i in range(2):
                a=spot(.025*side,.33-.13*i)
                b=spot((1.-.13*i)*side,.89-i*1.19)
                beam(a,b,.051*r,I,4,.025*r)
                m=mul(add(a,b),.5)
                beam(a,m,.05*r,L,6,.18*r)
                beam(m,b,.181*r,F,6,.029*r)
def building(k):
    u=2400*k
    setup(k,'stack')
    for z,a,b in [(41,140,119),(742,119,141)]:
        pipe((0,0,z),a,76,M,16,b)
    for i,t in enumerate(spokes([8,6,7][k])):
        if k==0:
            beam(polar(109,t,78),polar(119,t,692),16,A,6,9)
            beam(polar(116,t,518),polar(142,t,709),7,G,4,19)
            beam(polar(123,t,208),polar(128,t,495),4,I,4)
        elif k==1:
            pipe(polar(111,t,391),22,652,C,9)
            for h in (151,462,685):pipe(polar(112,t,h),27,41,D,8)
        else:
            cube(polar(118,t,390),(22,13,690),A,t)
            beam(polar(128,t,218),polar(127,t-.47,393),6,C,5)
            beam(polar(129,t-.47,393),polar(128,t,580),6,C,5)
    for h in ([88,536,683] if k==0 else [92,257,461,655]):
        hoop((0,0,h),121,34,24,M,14)
        hoop((0,0,h+1),138,3,8,G if h<500 else S,14)
    write((u,0,0))
    setup(k,'niche')
    cube((6,0,98),(13,796,193),M)
    for y in (-223.,223.):
        for z in (42,101,159):
            cube((17,y,z),(17,277,49),D)
            cube((28,y,z),(6,232,5),G)
        cube((21,y,91),(15,39,181),C)
    seal((19,0,96),90,k)
    write((u,1000,0))
    setup(k,'branch')
    for s in (-1,1):
        path=[(0,s*y,z) for y,z in [(0,-31),(117,-105 if k!=1 else -85),(343,-82),(498,-155)]]
        ribpath(path,67,16,A if k!=1 else C)
        for a,b in zip(path,path[1:]):
            beam(add(a,(31,0,1)),add(b,(31,0,1)),6,G,5)
        for j in range(5):
            y=s*(108+82*j)
            beam((0,y,11),(0,y,-98 if j<3 else -122),8,M,5)
            cube((0,y,-101 if j<3 else -124),(58,14,19),C)
        if k==2:
            ribpath([(0,s*y,z) for y,z in [(12,29),(77,133),(269,130),(421,53)]],14,41,F)
        if k==0:
            for j in (124,285,412):
                clock((0,s*j,76),49,8,44,G,12)
                beam((0,s*j,29),(0,s*j,125),7,A)
        if k==1:
            cube((0,s*190,74),(51,268,61),M)
            for j in range(5):cube((26,s*(93+j*50),74),(12,22,37),F)
    pipe((0,0,-78),57,141,D,10)
    pipe((0,0,-143),52,21,S,10)
    write((u,2180,470))
    setup(k,'header')
    for s in (-1,1):
        y=s*489
        cube((19,y,380),(39,174,760),M)
        for j in (-1,1):
            cube((44,y+67*j,360),(36,29,686),C if k==1 else I)
        for h in (65,340,690):
            cube((41,y,h),(56,189,56),D)
            cube((69,y,h),(9,145,12),G)
        if k==1:
            for t in range(6):
                cube((45,y,390+49*t),(30,76,29),F)
        else:
            beam((46,y,359),(46,y,661),39,A,7,12)
            beam((68,y,419),(68,y,622),16,F,7,4)
        for x in (22.,49.):
            path=[(x,s*382,343),(x,s*378,512),(x,s*248,700),(x,0,754)]
            ribpath(path,23,27,M if x==22 else G)
    cube((22,0,701),(42,806,249),A)
    cube((44,0,695),(13,736,198),D)
    for s in (-1,1):
        for j in range(3):cube((56,s*(178+j*64),697),(19,39,172-j*34),S if j==0 else C)
    seal((60,0,693),112,k)
    write((u,3530,0))
    for m in (0,1):
        setup(k,'mural' if m else 'relief')
        h=217 if m else 151
        cube((3,0,h),(12,945,2*h),M)
        for s in (-1,1):
            cube((11,0,h+s*(h-17)),(16,969,29),C)
            for j in range(3):
                y=s*(238+89*j)
                cube((11,y,h),(11,66,2*h-91),D)
                beam((14,y,h*.45),(14,y,h*1.55),25,F if j==0 else A,5,8)
                cube((20,y,h),(5,79,12),G)
        seal((12,0,h),h*.777,k)
        write((u,5020+1360*m,0))

def drive(k):
    u=2400*k
    setup(k,'machine')
    # Dark steel below the moving rings obscures the gameplay shaft.
    for t in spokes(10):
        cube(polar(241,t,82),(40,131,119),M,t)
        for j in (-1,1):
            cube(polar(260,t+.154*j,80),(8,22,79),C,t+.154*j)
        cube(polar(265,t,79),(9,39,32),F,t)
        beam(polar(229,t,141),polar(162,t,242),31,C,7,13)
    for z in (220,444,666,881):
        pipe((0,0,z),206,37,M,24)
        hoop((0,0,z),201,21,14,G,24)
    for a,t in enumerate(spokes(12)):
        beam(polar(161,t,212),polar(161,t,904),12,A,8,14)
        cube(polar(174,t,559),(7,7,652),F,t)
        if k==1:
            beam(polar(157,t,871),polar(188,t,958),17,C,6,39)
            pipe(polar(186,t,988),32,53,D,9)
            pipe(polar(186,t,1015),23,5,S,9)
        elif k==0:
            beam(polar(161,t,844),polar(219,t,943),29,G,6,8)
            beam(polar(166,t,842),polar(220,t,941),17,I,6,6)
            ball(polar(209,t,932),17,F,6,3)
        else:
            beam(polar(161,t,880),polar(211,t,1010),17,G,4,7)
            beam(polar(165,t,900),polar(210,t+.313,951),9,C,6)
    pipe((0,0,989),202,39,M,22,112)
    pipe((0,0,1009),111,18,G,24,94)
    write((u,-1210,0))
    setup(k,'arm')
    # The individual annular clutch pivots about world up. Height <164,
    # inner clearance >175. A silhouette specific to each operation.
    hoop((0,0,0),201,36,112,D,28)
    for s in (-1,1):
        hoop((0,0,61*s),208,43,12,C,28)
        hoop((0,0,53*s),212,23,6,G,28)
    for i,t in enumerate(spokes([7,9,6][k])):
        def pt(x,y,z):return tr((x,y,z),t)
        if k==0:
            a=(0,0,1); b=(-sin(t),cos(t),0)
            hoop(pt(224,0,0),57,10,27,G,14,b,a)
            hoop(pt(232,0,0),43,8,8,I,14,b,a)
            beam(pt(201,0,0),pt(237,0,0),44,L,14)
            beam(pt(237,0,0),pt(243,0,0),43,F,14,32)
            beam(pt(243,0,0),pt(254,0,0),32,B,14,13)
            beam(pt(251,0,0),pt(256,0,0),13,S,9)
            for s in (-1,1):
                beam(pt(230,45*s,-45),pt(232,80*s,59),5,I,6,11)
        if k==1:
            cube(pt(225,3,0),(20,123,115),A,t)
            for j in range(4):
                y=j*27-38
                beam(pt(242,y,-46),pt(243,y-9,46),10,F if j%2 else G,5)
            for s in (-1,1):
                cube(pt(251,52*s,0),(37,9,134),M,t)
                beam(pt(269,52*s,0),pt(272,52*s,0),12,C,6)
            cube(pt(255,-4,0),(5,80,13),S,t)
        if k==2:
            for s in (-1,1):
                a=pt(226,0,5);b=pt(233,s*96,53);m=pt(262,s*53,32)
                beam(a,m,8,G,5,27)
                beam(m,b,26,F,5,7)
                beam(a,b,6,B,6)
                beam(pt(227,0,-4),pt(252,s*69,-46),14,L,5,8)
            beam(pt(231,0,56),pt(262,0,-56),21,C,7,7)
            ball(pt(240,0,44),17,S,8,3)
    write((u,-1210,333))
def gear(k):
    u=k*2400
    setup(k,'console')
    pipe((0,0,1.1),199,1.16,D,36)
    for r,w,c in ((193,13,C),(171,12,Q),(160,5,I),(96,8,G)):
        hoop((0,0,1.95),r,w,.84,c,36)
    for j,t in enumerate(spokes([16,12,18][k])):
        cube(polar(131,t,2.26),(41,12,1.1),Q if j%2 else A,t+(.47 if k else -.23))
    pipe((0,0,2.12),71,1.24,Q,4+k)
    write((u,-2360,0))
    for index,name in enumerate(('one','two','three')):
        setup(k,name)
        # Counted jewels with a broad ink backer; identical from both sides.
        for j in range(index+1):
            y=78*(j-index*.5)
            beam((-6,y,0),(6,y,0),43,D,4)
            beam((-7,y,0),(7,y,0),37,G,4)
            beam((-8,y,0),(8,y,0),30,M,4)
            for s in (-1.,1.):
                beam((s*8,y,0),(s*18,y,0),23,S,4,7)
        cube((0,0,-46),(11,45+78*index,9),C)
        write((u,-2360,219+index*117))
    setup(k,'chest')
    cube((0,0,31),(84,138,62),D)
    cube((0,0,39),(85,139,40),A)
    for s in (-1,1):
        for z in (9,57):cube((0,s*62,z),(92,20,12),M)
        for j in (-1,1):
            cube((j*39,s*59,34),(13,18,64),C)
            cube((j*46,s*59,29),(4,14,19),G)
        cube((0,s*69,39),(53,9,8),G)
        cube((43,s*34,21),(4,29,10),L)
        for i in range(3):
            cube((45,s*(21+i*12),38),(6,6,7),C)
    for s in (-1,1):
        cube((0,s*59,64),(85,19,5),C)
        cube((s*35,0,64),(12,100,5),C)
    for i in (-1,0,1):
        cube((4,i*28,63),(39,25,3),G)
        pipe((9,i*28,65),10,3,S,8)
    cube((43,0,45),(12,19,37),D)
    pipe((49,0,48),6,16,S,6)
    write((u,-2940,0))
    setup(k,'lid')
    cube((42,0,4),(89,145,8),M)
    cube((42,0,13),(72,132,16),A)
    for s in (-1,1):
        cube((42,s*58,12),(77,16,25),C)
        cube((43,s*58,24),(60,8,5),G)
        beam((0,48*s,1),(0,71*s,1),6,C,8)
        cube((87,s*32,4),(4,37,6),S)
    cube((87,0,-5),(8,22,22),C)
    seal((89,0,0),16,k)
    write((u-42,-2940,67))
    setup(k,'leaf')
    cube((0,0,0),(21,359,191),D)
    for j in range(-3,4):
        cube((0,47*j,0),(26,40,177),A)
        cube((0,47*j,-26),(32,22,103),C)
        cube((0,47*j,59),(29,25,21),F)
    for s in (-1,1):
        cube((0,s*176,0),(37,12,196),G)
        cube((0,0,s*94),(42,367,19),M)
    write((u,-3770,426))
    setup(k,'exit_console')
    cube((0,0,0),(38,296,111),D)
    for j in (-1,0,1):
        for s in (-1,1):
            beam((18,94*j+34*s,-23),(18,94*j,24),10,Q,6)
        cube((16,94*j,-43),(13,79,6),C)
    write((u,-3770,713))
if __name__=='__main__':
    for k in range(3):
        building(k);drive(k);gear(k)
    if bpy:
        source=bpy.data.texts.load(str(Path(__file__).resolve()))
        source.filepath="//Vaults.py"
        bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Vaults.blend'),compress=True)
    print(len(totals),sum(totals.values()),totals)

