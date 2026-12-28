"""Glasshouse. Blender 5.3, centimetres, 1 worker. Run in background with --factory-startup --python.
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
'182c3d 355259 598578 e9e3ae b86d37 f3bf56 17765e 66bf81 a6d7cc',
'302032 583540 88503a f4dcb0 c86730 e9ba69 166374 52beb6 9acacc',
'142744 274566 3c729a eee7ce ce6230 f4ba55 158489 62ccbd a7dce6',
'233133 475439 859355 fde3ac d65912 fab220 20623a 77b651 8bcebc']
sets=['palm','copper','ceramic','citrus']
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
    stem='cis_'+(sets[index] if index>=0 else 'bed')+'_'+name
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
def hero(family,small):
    cx=family*920
    setup(family,'base'+('_lo' if small else ''))
    seg=12 if small else 30
    def layer(z,h,r,a,col):pipe((0,0,z),r,h,col,seg,a)
    layer(60,26,282,263,M)
    layer(103,60,241,213,A)
    layer(217,174,211,188,D)
    layer(341,106,189,170,I if family in (0,2) else M)
    layer(419,69,170,113,C)
    layer(454,32,104,102,G)
    if not small:
        for z,h,r,col in [(81,12,274,C),(134,12,224,G),(149,4,222,S),(272,18,207,C),
                          (292,12,197,G),(395,21,182,M),(437,8,151,G),(460,9,111,D)]:layer(z,h,r,r,col)
        for a in spokes(20):
            cube(polar(260,a,70),(46,34,39),G,a)
            cube(polar(209,a,207),(23,40,111),C if family==1 else L,a)
            cube(polar(222,a,212),(8,7,75),S,a)
            beam(polar(244,a,110),polar(193,a+.09,287),6,A,6)
            pipe(polar(177,a,342),13,91,G,7)
    if family==0:
        for a in spokes(6):
            beam(polar(253,a,65),polar(250,a,300),26,M,5 if small else 10,19)
            beam(polar(250,a,295),polar(147,a,420),20,A,5 if small else 10,14)
            if not small:
                pipe(polar(250,a,280),32,13,G,12)
                beam(polar(221,a,122),polar(222,a,278),6,G)
                ball(polar(249,a,324),22,S,8,3)
                for t in (-1,1):
                    leaf(polar(182,a,228),a+t*.64,122,35,146,51,L)
                    leaf(polar(171,a,330),a+t*.39,102,44,115,23,F)
    if family==1:
        for a in spokes(8,pi/8):
            beam(polar(241,a,91),polar(244,a,345),35,C,5 if small else 12,26)
            beam(polar(244,a,342),polar(130,a+.31,425),27,M,5 if small else 10,22)
            if not small:
                for z in (121,164,298,344):pipe(polar(244,a,z),37,13,G,10)
                cube(polar(275,a,234),(11,28,112),D,a)
                cube(polar(282,a,237),(4,9,84),S,a)
                beam(polar(209,a+.33,140),polar(238,a+.44,350),12,A)
                beam(polar(237,a+.44,350),polar(135,a+.5,423),11,G)
                for s in (-1,1):beam(polar(220,a,119),polar(196,a+s*.21,277),6,M)
    if family==2:
        for a in spokes(6):
            pipe(polar(216,a,236),53,291,I,6 if small else 14,34)
            pipe(polar(216,a,398),42,44,L,6 if small else 16,12)
            if not small:
                for z,r in [(137,56),(176,52),(267,45),(329,43),(365,39)]:
                    pipe(polar(216,a,z),r,11,G if z==267 else A,16)
                for j in range(5):
                    cube(polar(264-j*2,a,198+j*24),(6,22,11),G if j%2 else M,a)
                beam(polar(226,a+.47,336),polar(236,a+.51,132),13,C)
                ball(polar(248,a+.49,333),22,S,8,3)
    if family==3:
        for a in spokes(5):
            beam(polar(222,a,82),polar(275,a,370),27,C,5 if small else 9,18)
            beam(polar(275,a,365),polar(147,a+.25,411),19,I,5 if small else 8)
            if not small:
                for i in range(3):
                    c=polar(228,a+.41,158+i*88)
                    ball(c,(40,40,48),G if i==2 else C,11,5)
                    leaf(add(c,(0,0,37)),a+.45,48,21,20,9,F)
                beam(polar(225,a+.41,113),polar(234,a+.41,380),8,D,6)
                for t in (-1,1):beam(polar(219,a,114),polar(241,a+.55*t,266),8,I,6)
                cube(polar(271,a,341),(48,65,48),M,a)
                cube(polar(299,a,341),(11,29,28),S,a)
    if not small:
        for i in range(12):
            a=i*pi/6
            arc((0,0,417),131,a+.012,a+.50,24,50,G if i%2 else A,3)
    write((cx,0,0))
    setup(family,'rotor'+('_lo' if small else ''))
    seg=10 if small else 25
    pipe((0,0,16),94,26,G,seg)
    pipe((0,0,58),105,58,M,seg,119)
    if not small:
        for z,r in ((7,108),(40,109),(79,133)):
            pipe((0,0,z),r,8,C if z==40 else I,seg)
        for t in spokes(28):cube(polar(111,t,53),(20,11,36),S if int(t*4)%3==0 else G,t)
    if family==0:
        pipe((0,0,167),84,168,D,seg,53)
        ball((0,0,301),(63,63,137),G,7 if small else 16,4 if small else 7)
        for j,(n,r,z,tip,arch) in enumerate([(10,300,141,-56,108),(8,245,194,40,93),(7,192,218,147,29)]):
            for a in spokes(n,j*.27):
                p=polar(12,a,z)
                leaf(p,a,r,52 if j==2 else 62,tip,arch,L if j!=1 else F,not small)
                if not small:
                    tip1=add(p,polar(r*.35,a,.35*tip+arch*.91+13))
                    tip2=add(p,polar(r*.60,a,.60*tip+arch*.96+16))
                    end=add(p,polar(r,a,tip))
                    for aa,bb in ((p,tip1),(tip1,tip2),(tip2,end)):beam(aa,bb,4,G,5)
        if not small:
            for a in spokes(7):
                leaf(polar(42,a,278),a,47,25,139,23,I)
                ball(polar(46,a,379),(10,10,23),S)
    if family==1:
        pipe((0,0,164),84,158,L,seg,48)
        ball((0,0,232),(93,93,105),G,8 if small else 17,4 if small else 8)
        for h,n,r,up,col in [(123,11,260,91,C),(167,9,209,192,G),(208,7,145,215,I)]:
            for a in spokes(n,h*.01):
                p=polar(43,a,h)
                leaf(p,a,r,68,up,-up*.18,col,not small)
                if not small:
                    beam(p,add(p,polar(r*.56,a,up*.41+18)),7,M)
                    beam(add(p,polar(r*.56,a,up*.41+18)),add(p,polar(r,a,up)),5,S)
                    ball(add(p,polar(r,a,up)),(9,9,14),S,6,3)
        if not small:
            for a in spokes(6):pipe(polar(50,a,318),9,118,D,6)
    if family==2:
        pipe((0,0,112),142,71,I,seg,223)
        pipe((0,0,163),235,36,A,seg)
        pipe((0,0,278),87,230,C,seg,56)
        pipe((0,0,395),68,33,I,seg)
        pipe((0,0,429),58,37,L,seg,20)
        for a in spokes(6):
            pipe(polar(177,a,259),46,164,I,6 if small else 12,27)
            pipe(polar(177,a,348),43,32,G,6 if small else 15,21)
            if not small:
                for z,r in [(190,53),(253,46),(306,36),(329,35)]:
                    pipe(polar(177,a,z),r,9,A,12)
                for t in (-1,1):
                    p=polar(117,a+pi/6,151)
                    leaf(p,a+pi/6+t*.23,145,37,184,21,L)
                beam(polar(169,a,246),polar(73,a,233),16,G,6)
                ball(polar(177,a,378),(13,13,23),S,8,4)
        if not small:
            for i,a in enumerate(spokes(24)):
                arc((0,0,142),229,a,a+.23,15,49,G if i%2 else L,3)
                cube(polar(236,a,145),(12,18,23),S,a)
    if family==3:
        pipe((0,0,235),58,305,D,seg,35)
        pipe((0,0,383),116,33,M,seg)
        pipe((0,0,424),102,53,G,seg,21)
        for j,a in enumerate(spokes(8)):
            h=147+72*(j%2)
            end=polar(245,a,318)
            beam(polar(55,a,357),end,15,I,5 if small else 9,10)
            beam(end,polar(245,a,h),5,D,4 if small else 7)
            ball(polar(245,a,h),(66,66,75),G if j%2 else C,6 if small else 13,3 if small else 6)
            leaf(polar(241,a,h+56),a+1.5,99,42,17,29,F,not small)
            if not small:
                leaf(polar(248,a,h+59),a-1.95,82,43,8,35,L)
                beam(polar(245,a,310),polar(56,a,130),5,A)
                for k in (-1,1):leaf(polar(110,a,325),a+.3*k,155,39,35,21,F if k==1 else L)
                ball(end,19,S)
                cube(polar(246,a,h+56),(27,27,34),M,a)
    write((cx,0,470))
def interior(j):
    cx=j*920
    setup(j,'portal')
    for k in (-1,1):
        cube((19,291*k,161),(38,84,322),D)
        cube((36,290*k,26),(70,84,52),A)
        cube((39,291*k,169),(41,56,245),I if j in (0,2) else M)
        for y in (-1,1):pipe((55,k*291+22*y,168),9,252,G,8)
        for z in (56,256,292):
            cube((36,k*290,z),(63,77,18),G)
        cube((61,291*k,162),(8,14,128),S)
        for i in range(4):
            cube((63,k*289,97+i*42),(12,31,10),A)
        beam((55,k*290,270),(55,k*240,363),9,I,6)
        ball((56,k*291,328),21,G)
    cube((21,0,354),(42,666,68),M)
    cube((22,0,324),(44,593,11),G)
    cube((28,0,387),(52,670,15),I)
    for i in range(-5,6):
        cube((49,46*i,359),(19,33,40),A if i%2 else C)
        if i%2:cube((60,46*i,359),(8,12,27),S)
    for s in (-1,1):
        beam((31,0,407),(32,s*304,389),9,G,6)
    beam((47,0,358),(72,0,358),39,M,10)
    beam((70,0,358),(77,0,358),30,G,10)
    beam((76,0,358),(80,0,358),21,S,5+j)
    write((cx,-930,0))
    setup(j,'facade')
    cube((19,0,271),(38,598,528),D)
    for s in (-1,1):
        cube((48,269*s,270),(52,56,526),M)
        for z in (54,478):cube((48,269*s,z),(73,71,36),I)
    for y in (-160,0,160):
        cube((38,y,255),(26,146,409),A)
        cube((54,y,268),(17,123,360),B if j in (0,3) else M)
        for z in range(149,420,56):cube((67,y,z),(8,109,7),I)
        pipe((69,y,278),6,368,G,6)
        if j in (0,3):
            for side in (1,-1):
                beam((64,y,80),(64,y+side*74,174),5,G,5)
                beam((64,y,450),(64,y+side*74,396),5,G,5)
        else:
            for s in (-1,1):
                pipe((65,y+39*s,249),17,337,C,9)
                for z in (133,352):pipe((65,y+39*s,z),24,28,G,9)
    for z in (39,455,530):
        cube((47,0,z),(72,610,28),I)
    for y in range(-180,181,60):cube((50,y,493),(29,38,31),G if y else S)
    write((cx,-1670,0))
    for k in range(3):
        setup(j,'story'+str(k))
        cube((13,0,140),(26,432,271),M)
        cube((28,0,142),(19,408,240),D)
        for sign in (-1,1):
            cube((36,sign*199,140),(34,17,252),G)
            cube((39,0,140+sign*119),(45,411,18),I)
        # Tallies of the local guild. A cut stem, copper agitator, clay
        # vessel or orange crate against a glazed tile workbench.
        beam((27,0,141),(45,0,141),102,A,20)
        for h in (-1,1):
            cube((39,h*140,140),(23,51,195),L)
            for z in (62,209):cube((54,h*141,z),(13,46,17),I)
            for z in range(88,133+k*24,25):cube((58,h*141,z),(19,21,13),S)
        if j==0:
            pipe((48,0,144),5,152,G)
            for a in range(5+k):
                s=(-1)**a;z=81+a*19
                beam((51,0,z),(55,s*(81-a*6),z+34),18,F if s==1 else L,7,3)
            ball((51,0,205),(17,24,26),S,9)
        elif j==1:
            for a in spokes(6+k):
                beam((51,cos(a)*24,141+sin(a)*24),(56,cos(a)*83,141+sin(a)*83),11,C,7,20)
            beam((42,0,141),(68,0,141),32,G,13)
            beam((68,0,141),(72,0,141),18,S,8)
        elif j==2:
            ball((52,0,133),(23,53+k*9,67),I,12,7)
            for h in (93,118,143,168):
                cube((74,0,h),(6,65+k*11,10),G if h==118 else L)
            cube((52,0,201),(38,84,34),I)
            cube((52,0,220),(51,91,12),G)
        else:
            for t in range(4+k):
                y=-57+(t%3)*56;z=110+(t//3)*53
                ball((54,y,z),(22,27,27),G if t%3 else C,8)
                beam((53,y,z+15),(51,y+24,z+34),10,F,6,3)
            cube((71,0,85),(13,160,15),I)
        write((cx,-2290-k*480,0))
    setup(j,'bough')
    cube((17,0,267),(34,560,519),M)
    for z in (40,403,512):
        cube((43,0,z),(76,635,38),I)
    for s in (-1,1):
        pipe((46,255*s,226),31,361,D,10)
        for z in (96,352):pipe((46,255*s,z),41,31,G,10)
    if j in (0,3):
        for m in range(-3,4):
            y=m*63
            cube((37,y,241),(36,52,346),L)
            ztop=382-(m%3)*35
            beam((63,y,125),(68,y,ztop),8,C,6)
            for n in range(5):
                yy=y+(-1)**n*38;z=128+(ztop-128)/5*n
                beam((63,y,z),(62,yy,z+56),17,F if n%2 else L,6,2)
            if j==3:ball((65,y,ztop),(20,25,31),G if m%2 else C,8)
            else:ball((66,y,ztop),(16,22,29),I,6)
    else:
        for m in range(-2,3):
            y=m*86
            pipe((52,y,223),37,309,C if j==1 else I,12,24)
            for z in (83,126,327,362):pipe((52,y,z),39,20,G if j==1 else L,11)
            cube((87,y,217),(11,11,111),S)
    for t in range(9):cube((35,t*56-224,456),(42,41,49),S if t%3==1 else G)
    write((cx,-3800,0))
    if j not in (0,3):return
    setup(j,'arch')
    # Hung below the cast-iron header. Outer roof slopes double as a light
    # shelf and collect condensate in two channels above the player.
    for s in (-1,1):
        cube((0,s*385,425),(961,62,49),M)
        cube((0,s*389,407),(952,65,9),G)
    for u in (-1,1):
        for s in (-1,1):
            cube((385*u,385*s,230),(71,71,457),M)
            cube((385*u,385*s,54),(85,85,107),G)
            cube((385*u,385*s,390),(84,84,52),I)
            beam((385*u,385*s,334),(385*u,255*s,434),13,G,7)
    for k in (-2,-1,0,1,2):
        x=k*223
        for s in (-1,1):
            beam((x,384*s,441),(x,0,629),16,G,8)
            beam((x,355*s,432),(x,0,509),8,I,7)
            if s==1:beam((x,0,507),(x,0,620),10,M,6)
            for q in (0,1):
                if k==2:continue
                y=(102+201*q)*s;z=619-abs(y)*.48
                # Faceted smoked glass inserts separated by a clerestory gap.
                if q==0 and k%2==0:continue
                def pane(off):
                    return (x+111,y+off*s,z-off*.48)
                extrusion([add(pane(b*s),(106*u,0,h)) for b in (-89,89) for u,h in
                          ((1,6),(1,-6),(-1,-6),(-1,6))],2,4,B if j==0 else G)
                beam(add(pane(-91),(-106,0,0)),add(pane(-91),(106,0,0)),8,M,6)
                beam(add(pane(91),(-106,0,0)),add(pane(91),(106,0,0)),8,M,6)
                beam(add(pane(-77),(-89,0,7)),add(pane(77),(33,0,7)),4,I,5)
            if j==0:
                for angle in (-1,1):
                    leaf((x*.95,330*s,411),-pi*s/2+angle*.5,124,24,-41,25,L)
                    leaf((x*.95,336*s,431),-pi*s/2+angle*.8,97,31,-27,39,F)
        if k%2:
            pipe((x,0,440),5,143,M,7)
            ball((x,0,368),(24,24,46),S,7)
        if j==3:
            for s in (-1,1):
                ball((x,s*328,379),(29,29,37),C if k%2 else G)
    cube((0,0,629),(969,60,35),I)
    write((cx,-4670,0))

def hanging(j):
    # A rail-mounted nursery. Origin projects outwards from the balcony face.
    setup(j,'garland')
    cube((32,0,39),(51,406,44),M)
    cube((65,0,45),(23,425,24),G)
    for s in (-1,1):
        cube((27,195*s,23),(78,20,80),A)
        beam((42,191*s,25),(41,148*s,-38),7,G,6)
    if j==0:
        for q in range(7):
            x,y=55,-153+51*q
            leaf((x,y,45),(-1)**q*.55,62,24,-82-q%3*18,45,L,False)
            leaf((x,y,41),(-1)**q*.13,58,25,-75+q%3*18,32,F,False)
    if j==1:
        for q in range(-3,4):
            x,y=52,48*q
            beam((x,y,31),(x+8,y,-91+21*abs(q)),16,C,7,13)
            pipe((61,y,-88+21*abs(q)),19,14,G,7)
            pipe((61,y,-99+21*abs(q)),11,13,S,7)
    if j==2:
        for q in range(-2,3):
            x,y=46,74*q
            pipe((x,y,-8),27,75,I,7,36)
            pipe((x,y,15),39,13,L,9)
            pipe((x,y,-27),35,12,C,7)
            pipe((x,y,-54),19,20,S,8)
    if j==3:
        for q in range(5):
            y=-156+78*q
            leaf((50,y,45),(-1)**q*.4,56,27,-37,19,L,False)
            beam((47,y,24),(57,y,-24),5,A,5)
            ball((57,y,-43),(28,28,33),G if q%2 else C,7,3)
    write((j*920,-5650,0))
    setup(j,'carrier')
    cube((0,0,-38),(394,82,59),M)
    for s in (-1,1):
        for x in (-135,135):
            beam((x,s*36,0),(x,s*57,0),33,G,10)
            beam((x,s*54,0),(x,s*61,0),14,S,10)
            beam((x,s*24,-55),(1.26*x,s*123,-248),7,I,6)
            cube((x,s*37,-41),(97,20,26),C)
        beam((0,0,-50),(0,s*98,-236),8,A,7)
        for z in (-235,-376):cube((0,s*130,z),(378,26,33),G)
        for x in (-170,170):cube((x,s*130,-303),(21,31,171),M)
        cube((180*s,0,-281),(17,237,118),L)
        for x in range(-125,126,50):cube((x,s*131,-310),(21,13,123),A)
    cube((0,0,-385),(349,229,19),D)
    if j==0:
        for a in spokes(9):
            leaf((0,0,-311),a,182,46,124,75,L)
            leaf((0,0,-292),a+.32,137,55,187,54,F)
        ball((0,0,-139),(38,38,54),I,9,5)
    elif j==1:
        for x in (-92,0,92):
            pipe((x,0,-241),46,225,C,13,22)
            for z in (-315,-165,-124):pipe((x,0,z),42,17,G)
            pipe((x,0,-192),45,25,S)
    elif j==2:
        for x in (-111,0,111):
            ball((x,0,-256),(59,58,83),I,11,5)
            pipe((x,0,-174),36,56,L,11)
            pipe((x,0,-146),49,17,G,11)
    elif j==3:
        for q in range(3):
            for t in range(3):
                for z in (-327,-243):
                    x=(t-1)*93;y=(q-1)*82
                    ball((x,y,z),48,G if (q+t)%2 else C,7,3)
                    if z==-243:leaf((x,y,-202),t+q,66,27,28,23,F,False)
    for s in (-1,1):
        cube((0,s*57,-399),(201,24,13),S)
    write((j*920,-6290,407))

def bed():
    setup(-1,'console')
    pipe((0,0,1),167,2,D,36)
    for i,t in enumerate(spokes(12)):
        arc((0,0,4),150,t+.03,t+.49,28,4,G,4)
        arc((0,0,7),150,t+.084,t+.44,14,3,Q,4)
        arc((0,0,4),88,t+.029,t+.44,8,5,A,4)
        cube(polar(111,t,3),(40,10,4),M,t)
    pipe((0,0,3.5),63,5,C,15)
    pipe((0,0,6),46,4,L,10)
    for t in spokes(5):cube(polar(29,t,9),(26,11,3),Q,t)
    write((-900,0,0))
    setup(-1,'wheel')
    for k,t in enumerate(spokes(6)):
        arc((0,0,11),122,t+.03,t+.88,6,4,I,5)
        cube(polar(95,t,11),(67,13,5),A,t)
        cube(polar(96,t,14),(43,6,2),G,t)
        for s in (-1,1):
            cube(polar(130,t+s*.08,12),(31,8,4),G,t-s*.73)
    write((-900,0,0))
    setup(-1,'seed')
    beam((-10,0,0),(13,0,0),9,G,7,4)
    beam((-6,0,0),(3,0,0),10,S,7)
    for t in spokes(4):
        beam((1,0,0),(-14,cos(t)*10,sin(t)*10),3,C,5,1.2)
    write((-900,-520,0))
    setup(-1,'alert')
    for a in spokes(18):
        arc((0,0,5),350,a+.04,a+.305,16,7,C,3)
        arc((0,0,10),350,a+.07,a+.28,9,4,S,3)
        for t in (-1,1):cube(polar(306,a+t*.032,8),(44,10,8),G,a-t*.55)
    write((-900,-1100,0))
for family in range(4):
    hero(family,False);hero(family,True)
    interior(family);hanging(family)
bed()
print('Canopy',len(totals),'files',sum(totals.values()),'triangles')
for k,n in totals.items():print(k,n)
if bpy:
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU';scene.cycles.samples=4
    scene.world=bpy.data.worlds.new('Winter garden')
    scene.world.color=(.22,.27,.32)
    scene.frame_end=240
    for o in bpy.data.objects:
        if '_rotor' in o.name:
            o.rotation_euler.z=0;o.keyframe_insert('rotation_euler',frame=1)
            o.rotation_euler.z=2*pi;o.keyframe_insert('rotation_euler',frame=241)
    scene.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Glasshouse.blend'))

