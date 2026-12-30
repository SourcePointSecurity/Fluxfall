"""Zephyr. Blender 5.3, centimetres, 1 worker. Run in background with --factory-startup --python.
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
'143249 275570 43999a f7f8dc db8052 efc371 188597 a1f5d6 e8a7b7',
'291b37 713343 aa5035 fbf0cf e15633 f5be46 26477a 449dc6 c43151',
'13293a 2a5868 708585 feeaba c9673f efb166 116f69 59c3ad 85b4bd']
sets=['nacre','silk','vane']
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
def extrusion(points,rings,n,col,flip=False,cap=None):
    first=len(faces)
    p=len(pts);pts.extend(points)
    def side(i,k):
        return i*n+(k%n)
    # A concave outline needs a non-overlapping triangulation. Its
    # supplied triangles wind in the same direction as the ring.
    if cap is None:
        poly(p,list(reversed(range(n))),col)
    else:
        assert len(cap)==n-2 and all(0<=v<n for t in cap for v in t)
        for a,b,c in cap:tri(p+a,p+c,p+b,col)
    for i in range(rings-1):
        for k in range(n):
            a,b,c,d=side(i,k),side(i,k+1),side(i+1,k+1),side(i+1,k)
            poly(p,[a,b,c,d],col)
    if cap is None:
        poly(p,list(range((rings-1)*n,rings*n)),col)
    else:
        q=p+(rings-1)*n
        for a,b,c in cap:tri(q+a,q+b,q+c,col)
    if flip:
        # Reverse each triangle in the shell after triangulating to
        # preserve the diagonals and the original silhouette.
        faces[first:]=[(i,k,j) for i,j,k in faces[first:]]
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
# Closed extrusions. Sail stations track a bowed edge with an inset rib.
def band(c,r,t1,t2,w,d,col,n=10):
    k=len(pts);arc((0,0,0),r,t1,t2,w,d,col,n)
    pts[k:]=[add(c,(z,x,y)) for x,y,z in pts[k:]]
def strip(points,width,depth,col,along=(1,0,0)):
    q=[]
    for i,p in enumerate(points):
        a=unit(sub(points[min(i+1,len(points)-1)],points[max(i-1,0)]))
        b=unit(cross(a,along));normal=cross(b,a)
        q.extend(add(p,add(mul(normal,depth*u),mul(b,width*v))) for u,v in ((1,1),(-1,1),(-1,-1),(1,-1)))
    extrusion(q,len(points),4,col)
def panel(stations,col):
    # Stations in order. Two attachment edges and a small symmetric skin.
    q=[]
    for i,(a,b) in enumerate(stations):
        u,v=stations[max(i-1,0)],stations[min(i+1,len(stations)-1)]
        v=unit(cross(sub(b,a),sub(add(*v),add(*u))))
        q.extend((add(a,v),add(b,v),sub(b,v),sub(a,v)))
    extrusion(q,len(stations),4,col)
def hero(f,lo):
    suffix='_lo' if lo else ''
    setup(f,'base'+suffix)
    n=10 if lo else 24
    def drum(z,z2,r,r2,col):pipe((0,0,(z+z2)*.5),r,z2-z,col,n,r2)
    drum(32,99,312,284,M)
    drum(95,137,292,255,I if f!=2 else C)
    drum(136,405,246,222,D)
    drum(370,437,249,272,I if f==0 else C)
    drum(432,468,284,264,G)
    if not lo:
        for z,r,h,m in [(58,312,13,G),(133,271,15,D),(149,254,8,S),(350,243,24,A),(371,254,7,S),(418,276,13,D),(443,284,6,I)]:
            pipe((0,0,z),r,h,m,28)
    if f==0:
        # Turquoise enamel spillway, pearled lancets and a shoal of flying fish.
        for t in spokes(10):
            def v(x,y,z):return tr((x,y,z),t)
            def panelpoint(w,z):return v(249-(z-142)*.1,w,z)
            beam(v(287,0,112),v(255,0,362),19,I,5,12)
            if lo:continue
            for side in (-1,1):
                beam(v(285,side*10,137),v(244,side*59,336),5,G,6)
                beam(v(245,side*26,166),v(229,side*55,329),13,L,7,20)
            beam(v(237,0,188),v(224,0,329),48,F,7,24)
            ball(v(279,0,242),(17,17,31),S)
            for j in range(3):leaf(v(267,0,140),t+(j-1)*1.12,49,14,34+24*(j%2),21,B)
            cube(v(255,0,400),(24,47,25),M,t)
            ball(v(271,0,401),11,G,6,3)
    if f==1:
        # Silk hawsers braided around a pulley bobbin; load-bearing fork supports.
        for i,t in enumerate(spokes(12)):
            v=lambda r,h,z:tr((r,h,z),t)
            beam(v(284,0,109),v(255,0,393),16,G,5)
            if lo:continue
            cube(v(268,0,151),(42,58,81),M,t)
            for side in (-1,1):
                beam(v(302,0,87),v(259,side*102,363),7,C if side==1 else I,6)
                beam(v(255,side*102,363),v(254,side*95,414),15,D,5)
            cube(v(292,0,156),(12,26,35),S,t)
            for j in range(6):
                arc((0,0,185+28*j),250-j,t+.018,t+.52,23,22,L if j%3 else B,4)
            cube(v(264,0,403),(18,53,66),I,t)
            cube(v(276,0,416),(11,36,16),D,t)
    if f==2:
        for i,t in enumerate(spokes(10,pi/10)):
            v=lambda r,h,z:tr((r,h,z),t)
            beam(v(275,0,103),v(246,0,385),28,L,6)
            if lo:continue
            for j in (-1,1):
                beam(v(276,46*j,120),v(253,46*j,373),12,C,7)
                for z in (183,285,341):
                    pipe(v(277-.1*(z-120),j*46,z),16,11,G,8)
            for j in range(7):
                cube(v(276,0,174+j*22),(18,57,16),A,t)
            cube(v(293,0,310),(21,63,18),S,t)
            cube(v(266,0,409),(34,79,61),M,t)
        drum(452,805,165,106,L)
        drum(746,779,132,120,G)
        beam((-156,0,800),(183,0,800),86,D,n)
        beam((150,0,800),(199,0,800),84,C,n)
        beam((-124,0,800),(-229,0,800),109,A,n,38)
        if not lo:
            for i in range(4):beam((-88+i*42,0,800),(-68+i*42,0,800),101,L,17)
            for i in (-1,1):
                beam((-55,i*206,454),(-55,i*68,787),21,C,8)
                beam((81,i*201,457),(76,i*69,610),21,C,8)
                ball((-32,i*192,464),28,G)
                cube((-21,i*196,491),(46,38,22),S)
    write((f*1650,0,0))
    setup(f,'rotor'+suffix)
    if f==0:
        pipe((0,0,-1),110,8,M,10)
        drum(0,43,245,256,L)
        drum(38,67,253,206,I)
        pipe((0,0,107),73,165,G,n,40)
        ball((0,0,202),(126,126,153),F,n,3 if lo else 7)
        for i,t in enumerate(spokes(9)):
            v=lambda r,h,z:tr((r,h,z),t)
            stem=[v(r,y,z) for r,y,z in ((197,0,49),(256,15,162),(282,36,258),(242,52,329),(183,46,350))]
            strip(stem[::2] if lo else stem,11,10,I,polar(1,t+pi/2))
            if lo:continue
            for side in (-1,1):
                edge=[v(r,y+side*w,z) for (r,y,z,w) in ((199,0,53,7),(229,15,167,54),(247,36,246,68),(227,52,286,39),(183,46,353,4))]
                panel(list(zip(stem,edge)),B if side<0 else I)
                strip(edge,5,4,G,polar(1,t+pi/2))
            ball(stem[-1],(15,15,23),S)
            ball(v(274,40,229),13,G)
            for j in range(2):
                leaf(v(220,0,47),t+.46+j*.74,75,31,45+20*j,46,A)
            beam(v(240,0,44),v(255,10,132),9,G)
        ball((0,0,368),31,S,n,3)
        if not lo:
            for i in range(3):
                arc((0,0,219),149,i*2*pi/3+.04,(i+1)*2*pi/3,13,11,G)
                beam((0,0,163),polar(148,i*2*pi/3,219),7,D)
            pipe((0,0,402),13,68,G,8,1)
    if f==1:
        pipe((0,0,-1),110,8,M,10)
        drum(0,41,222,244,D)
        drum(36,72,238,150,I)
        drum(52,319,67,33,M)
        drum(292,329,82,62,G)
        drum(325,421,49,5,B)
        for i,t in enumerate(spokes(5)):
            v=lambda r,h,z:tr((r,h,z),t)
            foot=v(139,0,58);peak=v(207,8,406)
            beam(foot,peak,9,I,5,4)
            keel=[foot,v(210,0,163),v(264,5,267),peak]
            for side in (-1,1):
                wing=[v(151,side*4,71),v(184,side*66,184),v(183,side*139,252+side*33),v(206,side*4,401)]
                panel(list(zip(keel,wing)),C if side>0 else B)
                if lo:continue
                strip(wing,4,3,G,polar(1,t))
                a=v(213,side*20,258)
                beam(keel[2],wing[2],5,I,5)
                beam(wing[2],v(90,0,156),3,I,5)
                beam(wing[2],v(73,0,303),3,I,5)
                strip([wing[2],v(151,side*166,213),v(164,side*141,178),v(143,side*159,140)],9,2,F,polar(1,t))
                for j in range(1,4):
                    ball(add(mul(keel[2],1-j*.22),mul(wing[2],j*.22)),6,S,5,2)
            if not lo:
                strip(keel,5,4,G,polar(1,t+pi/2))
                beam(peak,v(0,0,314),5,I,5)
                ball(peak,10,S)
                leaf(foot,t,111,42,16,12,L)
        if not lo:
            for j in range(6):pipe((0,0,99+j*31),72-j*7,15,S if j%2 else G)
    if f==2:
        beam((-24,0,0),(-8,0,0),43,D,10)
        beam((-11,0,0),(32,0,0),74,L,n,57)
        beam((28,0,0),(65,0,0),50,G,n,29)
        beam((63,0,0),(71,0,0),26,S,n)
        for i,t in enumerate(spokes(7)):
            def v(x,r,h):return (x,r*cos(t)-h*sin(t),r*sin(t)+h*cos(t))
            blade=[(v(x,r,h),v(x2,r2,h2)) for x,r,h,x2,r2,h2 in ((9,54,-9,15,58,9),(2,131,-29,10,127,25),(-4,233,-87,21,211,19),(-12,281,-132,31,306,-14))]
            panel(blade,F if i%2==0 else A)
            beam(v(9,50,7),v(32,310,-14),7,C,5,5)
            if lo:continue
            strip([p[0] for p in blade],5,5,G)
            panel([(v(-11,280,-131),v(8,256,-99)),(v(15,298,-55),v(21,270,-46)),(v(33,306,-14),v(33,279,-9))],I)
            band((4,0,0),127,t,t+2*pi/7,13,18,G,8)
            band((31,0,0),301,t-.20,t-.048,11,9,S,5)
            for j in range(3):
                beam(v(2,147+29*j,-48-j*12),v(18,151+29*j,8),4,M,5)
            ball(v(53,47,0),6,D,6,3)
    write((1650*f+(219 if f==2 else 0),0,800 if f==2 else 470))

def doors(f):
    # The shared central bay is 493 x 318 cm. The trim systems have different structures.
    x=f*1650
    setup(f,'portal')
    beamcol=[I,M,L][f]
    for s in (-1,1):
        cube((23,s*333,275),(43,138,550),beamcol)
        for k in (-1,1):
            cube((43,s*(327+60*k),249),(25,18,485),G if k<0 else D)
            cube((60,s*(327+60*k),127),(11,7,128),S)
        cube((30,s*341,36),(60,186,72),A)
        cube((33,s*341,89),(65,168,36),G)
    if f==0:
        band((29,0,322),290,0,pi,79,50,I,24)
        band((55,0,322),272,0,pi,8,13,G,24)
        for a in spokes(36)[:19]:
            beam((57,259*cos(a),322+259*sin(a)),(57,321*cos(a),322+321*sin(a)),8,A,5,3)
            if .25<a<2.88:
                ball((60,302*cos(a),322+302*sin(a)),12,S,6,3)
        for s in (-1,1):
            for j in range(3):
                y=s*(436+j*92)
                cube((19,y,228),(32,77,239+j*50),L)
                ball((36,y,228+119+j*25),(29,37,63),F,8,3)
                cube((36,y,215),(16,19,131),I)
            q=[(35,s*353,537),(35,s*461,510),(35,s*547,491),(35,s*692,580)]
            strip(q,16,12,I)
            for j in range(4):
                beam((35,s*(412+j*62),499),(35,s*(402+j*62),539+j*15),6,C,5,3)
    elif f==1:
        for s in (-1,1):
            for j in range(2):
                beam((31,s*(259+j*54),323),(31,0,544+j*76),13,I if j else G,6)
            beam((29,s*330,506),(29,s*692,602),18,G)
            for j in range(5):
                y=s*(403+j*57)
                h=483+j*14
                beam((31,y,h),(31,y,h+46),5,D)
                cube((29,y,h-127+15*j),(23,51,244-28*j),C if j%2 else B)
                cube((42,y,h-178+28*j),(7,47,18),G)
                cube((43,y,h-221+28*j),(7,47,7),I)
        cube((37,0,509),(46,942,34),M)
        for j in range(-3,4):
            cube((53,j*127,480),(29,34,110),L)
            cube((65,j*127,431),(12,37,39),S)
        for s in (-1,1):
            beam((36,s*249,404),(36,0,630),14,D)
    else:
        cube((27,0,499),(51,796,241),L)
        cube((39,0,366),(46,781,42),C)
        cube((59,0,364),(13,622,11),S)
        for j in range(-2,3):
            y=j*149
            beam((42,y,494),(57,y,494),68,D,14)
            band((60,y,494),58,0,2*pi,10,9,G,14)
            for k in spokes(6):
                beam((61,y+8*cos(k),494+8*sin(k)),(61,y+55*cos(k),494+55*sin(k)),11,A,4,6)
            beam((52,y,494),(70,y,494),12,I)
        for s in (-1,1):
            for j in range(4):
                y=s*(433+j*68)
                h=557-72*j
                pipe((35,y,h*.5+37),25,h,C)
                for z in (127,h+24):pipe((35,y,z),33,22,M,8)
    write((x,-1220,0))
    setup(f,'facade')
    cube((9,0,301),(16,1254,592),M)
    for j in range(-2,3):
        y=239*j
        cube((21,y,308),(24,212,467),D)
        if f==0:
            cube((35,y,220),(14,174,203),L)
            band((37,y,318),93,0,pi,18,32,I,12)
            for k in range(-2,3):
                cube((45,y+k*38,250),(12,11,235-24*abs(k)),A)
                cube((51,y+k*38,207),(13,8,87),F if k else S)
            ball((44,y,485),(27,50,66),F,9,4)
            for k in (-1,1):
                strip([(38,y+k*94,384),(38,y+k*62,455),(38,y+k*45,529),(38,y,580)],8,7,G)
        elif f==1:
            for s in (-1,1):
                beam((45,y,133),(45,y+s*93,376),10,I)
                beam((45,y+s*93,376),(45,y,496),10,G)
                panel([((55,y,164),(46,y+s*8,162)),((52,y,376),(38,y+s*71,376)),((48,y,459),(39,y+s*8,456))],B if s<0 else C)
            beam((55,y,376),(70,y,376),14,S,8)
            for k in range(3):cube((44,y,85+19*k),(62,211,12),G if k==1 else C)
        else:
            for k in range(8):
                cube((40,y,165+k*38),(47,179,27),A)
                cube((61,y,162+k*38),(12,124,7),F)
            cube((36,y,488),(28,183,66),L)
            cube((44,y,493),(37,110,16),S)
            for s in (-1,1):pipe((46,y+s*101,320),14,478,C,6)
        cube((28,y+111,322),(47,24,552),G)
    for z in (69,570):cube((34,0,z),(65,1264,24),I if f==0 else G)
    write((x,-1410,0))
    setup(f,'plate')
    cube((7,0,154),(14,1160,294),M)
    if f==0:
        # Pearl nursery. Eight tanks in different stages of cultivation.
        for j in range(9):
            y=(j-4)*126
            cube((33,y,143),(46,106,239),D)
            for k in range(1+j%3):
                ball((48,y,87+57*k),(31,27,28),[B,F,S][k],9,4)
            for s in (-1,1):
                pipe((51,y+s*38,143),10,187,A,6)
                cube((63,y+s*38,104),(9,9,86),I)
            cube((41,y,252),(79,109,29),I)
            cube((38,y,33),(66,98,27),G)
    elif f==1:
        # Patternmaker's sample wall, staves and hand-painted pennants.
        for j in range(-3,4):
            y=j*157
            for s in (-1,1):
                strip([(26,y+s*6,18),(55,y+s*48,127),(61,y+s*66,217),(26,y+s*8,271)],5,6,G)
                for k in range(4):
                    cube((24,y+s*35,70+48*k),(12,63,44),[I,C,L,F,B][(j+k+(s+1))%5])
                    cube((43,y+s*32,73+48*k),(8,24,10),S if k==1 else I)
            pipe((43,y,135),6,249,I,7)
            cube((48,y,209),(32,139,19),D)
    else:
        # Machinist's mixing desk. Offset governors and linked counterweights.
        for j in range(-2,3):
            y=j*209
            beam((24,y,194),(45,y,194),92,L,20)
            band((57,y,194),81,0,pi*2,11,16,C,18)
            for t in spokes(10):
                beam((59,y+11*cos(t),194+11*sin(t)),(59,y+81*cos(t),194+81*sin(t)),11,G,4,4)
            beam((48,y,194),(75,y,194),27,M,10)
            beam((78,y,194),(77,y+72*cos(j),194+72*sin(j)),7,I,5)
            for k in range(-2,3):
                cube((40,y+k*36,60),(42,28,58),D)
                cube((64,y+k*36,47+7*((j+k)%5)),(19,22,12),S)
    for z in (16,301):cube((44,0,z),(83,1194,18),G)
    write((x,-1610,0))

def rooftops(f):
    x=f*1650
    setup(f,'eave')
    cube((0,0,496),(983,983,16),[I,C,L][f])
    for t in spokes(4):
        cube(polar(469,t,466),(54,973,47),G,t)
        cube(polar(475,t,426),(41,967,37),D,t)
        cube(polar(489,t,430),(17,355,9),S,t)
        for j in (-2,-1,0,1,2):
            cube(tr((472,180*j,483),t),(50,63,94),I if f==0 else A,t)
    if f==0:
        pipe((0,0,526),398,60,M,16,365)
        ball((0,0,539),(336,336,139),L,16,6)
        for t in spokes(12):
            leaf(polar(8,t,696),t,417,81,-170,47,I)
            beam(polar(332,t,555),polar(366,t,511),16,G)
            ball(polar(367,t,533),24,F,6,3)
        pipe((0,0,728),83,44,G,8,52)
        ball((0,0,756),39,S)
    elif f==1:
        beam((-459,0,721),(459,0,721),23,M,8)
        for i in (-1,1):
            beam((432*i,0,515),(432*i,0,783),19,D,7,12)
            for j in range(9):
                x0=-454+j*101
                edge=[((x0,y*i,z),(x0+98,y*i,z)) for y,z in ((0,728),(173,599),(366,533),(473,559))]
                panel(edge,(C,B,I)[(j+2)%3])
                if j%2==0:strip([p[0] for p in edge],7,7,G)
            for j in range(4):
                y=113+j*113
                beam((456,i*y,478),(456,i*y,720-y*.49),12,A,5)
            ball((432*i,0,778),19,S)
    else:
        for j in (-1,0,1):
            y=293*j
            cube((0,y,557),(849,243,117),M)
            for i in range(-3,4):
                cube((102*i,y,624),(72,221,61),L)
                cube((102*i+18,y,647),(27,173,13),F)
            for s in (-1,1):
                beam((416*s,y,550),(416*s,y,687),61,A,8)
                pipe((416*s,y,599),72,43,C,12)
                pipe((416*s,y,677),77,30,D,12)
                pipe((416*s,y,702),65,27,G,12)
        beam((-407,0,645),(407,0,645),46,C,12)
    write((x,1320,0))
    setup(f,'shrine')
    for j in range(-2,3):
        y=j*154
        h=199-abs(j)*44
        if f==0:
            strip([(22,y-70,-4),(41,y-42,-h*.59),(44,y,-h),(41,y+42,-h*.59),(22,y+70,-4)],7,6,I)
            ball((40,y,-h*.49),(22,24,39),F)
            beam((39,y,23),(39,y,-h*.49),6,G)
        elif f==1:
            for s in (-1,1):
                panel([((8,y,69),(7,y+68*s,69)),((49,y,-44),(51,y+64*s,-44)),((26,y,-h),(25,y+7*s,-h+2))],(C,B)[s>0])
                beam((53,y+s*65,-46),(28,y,-h+13),4,G,5)
            cube((48,y,-28),(14,34,30),I)
        else:
            beam((41,y,1),(41,y,-h+25),32,L,7)
            pipe((41,y,-h+23),39,29,C,8)
            pipe((41,y,-h+51),39,13,G,8)
            beam((36,y,-92),(71,y,-92),32,M,9,21)
    cube((22,0,42),(36,791,18),M)
    cube((12,0,3),(20,792,14),A)
    cube((23,0,69),(23,799,22),G)
    for y in (-318,0,318):
        cube((17,y,35),(32,32,80),D)
        cube((32,y,70),(25,43,21),S)
    write((x,727,300))
    setup(f,'stall')
    cube((0,0,4),(263,871,10),M)
    for i in range(-2,3):
        y=i*164
        if f==0:
            pipe((0,y,11),71,11,I,10)
            pipe((0,y,13),56,12,L,9)
            for t in spokes(6,i*.5):leaf(add((0,y,15),polar(4,t)),t,64,17,9,8,F if t<pi else B,False)
            ball((0,y,21),16,S,7,3)
        elif f==1:
            cube((0,y,19),(190,121,24),C if i%2 else L)
            for s in (-1,1):
                beam((-91,y+61*s,22),(91,y+61*s,22),15,I,7)
                cube((s*67,y,33),(12,125,5),G)
            cube((0,y,31),(45,49,5),I,.77)
        else:
            pipe((0,y,18),63,19,C,12)
            pipe((0,y,21),54,19,D,10)
            for j in range(-2,3):cube((0,y+j*17,26),(95-9*abs(j),12,15),A)
        for j in (-1,1):
            cube((j*119,y,15),(17,164,15),G)
            cube((j*119,y,22),(11,69,8),S if i==0 else I)
    write((x,605,0))
def horizon(f):
    x=f*1650
    setup(f,'sky')
    if f==0:
        ball((0,0,502),(328,751,285),I,10,5)
        beam((0,-720,510),(0,720,510),207,A,7)
        cube((0,0,131),(211,569,131),M)
        cube((0,0,186),(171,676,86),G)
        for s in (-1,1):
            for i in range(3):
                beam((s*93,(i-1)*280,126),(s*268,(i-1)*424,440),12,D,4)
            cube((114*s,0,119),(13,414,25),S)
            beam((0,s*673,520),(0,s*786,913),106,L,5,7)
            beam((0,s*633,441),(0,s*782,241),62,C,5,6)
        pipe((0,0,809),87,140,G,8,19)
    elif f==1:
        for z,w in [(47,467),(305,269),(545,182)]:
            cube((0,0,z),(w,w,165),M,.48)
            cube((0,0,z+102),(w*1.32,w*1.32,79),C,.48)
        pipe((0,0,465),56,916,D,6,32)
        for s in (-1,1):
            beam((0,0,794),(0,s*646,637),22,G,6)
            for j in range(4):
                y=s*(144+j*145)
                z=745-j*33
                panel([((3,y-61,z),(-3,y+61,z)),((34,y-55,z-187),(29,y+52,z-171)),((81,y-7,z-334),(81,y+7,z-331))],I if j==1 else B)
        ball((0,0,908),41,S,8,3)
    else:
        pipe((0,0,268),181,550,L,9,89)
        pipe((0,0,201),229,91,C,10)
        beam((-220,0,468),(262,0,468),114,M,8,86)
        band((-151,0,473),332,0,2*pi,60,61,A,16)
        for t in spokes(6):
            beam((-151,44*cos(t),473+44*sin(t)),(-151,356*cos(t),473+356*sin(t)),18,C,4,39)
            beam((-151,259*cos(t),473+259*sin(t)),(-151,458*cos(t-.19),473+458*sin(t-.19)),64,I,4,31)
        beam((-255,0,468),(-238,0,468),74,S,8)
    write((x,2510,0))
    setup(f,'sail')
    if f==0:
        # A pair of free-swimming gilded lantern fish.
        beam((-245,0,0),(18,0,0),31,A,11,86)
        ball((27,0,0),(149,82,93),I,12,6)
        beam((-215,0,0),(-303,0,0),45,G,8,19)
        for s in (-1,1):
            leaf((-278,0,3+s*4),pi,128,38,133*s,13*s,L)
            leaf((28,68*s,26),s*2.42,182,49,48,53,L)
            leaf((72,52*s,36),s*2.74,108,23,52,43,F)
            ball((107,56*s,22),21,D,9,4)
            ball((116,65*s,27),11,S)
            for j in range(4):
                beam((16-j*48,(75-10*j)*s,0),(5-j*48,(65-10*j)*s,51-j*7),7,G,5)
        leaf((22,0,74),pi,160,51,61,30,B)
    elif f==1:
        # Long forked tails and asymmetric painted wings.
        for s in (-1,1):
            edge=[((201,0,0),(185,9*s,-9)),((76,0,41),(37,178*s,24)),((-33,0,22),(-77,284*s,118)),((-214,0,-42),(-174,33*s,-57))]
            panel(edge,C if s==1 else B)
            strip([p[1] for p in edge],7,5,I,(0,1,0))
            beam((37,178*s,24),(0,0,36),7,S)
            beam((37,178*s,24),(-214,0,-42),4,G)
            beam((210,0,0),(-77,284*s,118),4,I)
            strip([(-153,s*59,-43),(-247,s*42,-26),(-346,s*97,-116),(-468,s*132,-59),(-580,s*125,-67)],14,3,I,(0,0,1))
            for i in range(4):
                beam((30-i*23,(173-i*17)*s,36-i*11),(87-i*25,(139-i*17)*s,35-i*11),4,G,5)
        beam((201,0,0),(-230,0,-40),14,D)
        ball((174,0,0),34,G)
    else:
        # Pressure tug with outriggers and compact twin turbines.
        beam((-191,0,0),(91,0,0),47,L,11,64)
        beam((81,0,0),(171,0,0),68,C,11,22)
        ball((91,0,31),(79,42,48),B,8,4)
        for s in (-1,1):
            beam((43,0,12),(-31,168*s,13),18,I)
            beam((-122,0,6),(-67,174*s,12),18,I)
            beam((-146,s*175,20),(81,s*175,20),32,M,9,49)
            for u in (-114,53):
                beam((u-16,s*175,20),(u+16,s*175,20),51,C,10)
            beam((-162,s*175,20),(-143,s*175,20),29,S,9)
            band((81,s*175,20),58,0,2*pi,13,39,G)
            beam((-182,0,13),(-208,44*s,147),34,L,4,14)
        cube((-177,0,66),(71,129,21),C)
    write((x,900,1080))
    setup(f,'seal')
    for t in spokes(3):
        band((0,0,0),43,t+.08,t+2*pi/3-.08,9,10,G,11)
        band((0,0,0),34,t+.09,t+2*pi/3-.09,4,12,S,9)
        ball((0,43*cos(t),43*sin(t)),7,I,6,3)
        panel([((2,24*cos(t),24*sin(t)),(1,21*cos(t+.3),21*sin(t+.3))),( (1,14*cos(t+.38),14*sin(t+.38)),(-3,14*cos(t+.81),14*sin(t+.81)) ),((1,6*cos(t+.71),6*sin(t+.71)),(-1,7*cos(t+1),7*sin(t+1)))],[F,I,C][f])
    ball((0,0,0),8,S)
    write((x,-700,306))
    setup(f,'gust')
    for i in range(3):
        y=(i-1)*23
        strip([(-94,y,0),(-43,y,9+i*7),(25,y,11+i*6),(83,y,-7),(146,y,21+i*4)],2,1.4,S if i==1 else [F,I,G][f],(0,1,0))
    write((x,-700,148))
# Called from Zephyr.py after it creates the shared material library.
def foyer(f):
    setup(f,'foyer')
    # Inlaid walkway, no fake door or target silhouettes. Every light is over the head.
    for side in (-1,1):
        cube((0,side*161,2.35),(1830,25,.58),D)
        cube((0,side*163,2.8),(1830,7,.49),G)
        for j in range(-4,5):
            x=j*194
            cube((x,side*222,2.85),(105,20,.53),[I,C,L][f],side*.52)
            cube((x,side*103,2.89),(22,22,.47),G,pi/4)
    if f==0:
        # Scallop fan ribs, pearl dew and solarium ribs above a spiral mosaic.
        for t in spokes(8):
            arc((0,0,3.1),83,t+.02,t+.75,18,1,I,4)
            beam(polar(22,t,3.33),polar(76,t+.3,3.32),1.08,G,4)
        for j in range(-3,4):
            x=j*207
            for side in (-1,1):
                path=[(x,side*y,z) for y,z in ((680,418),(570,445),(461,544),(233,602),(0,652))]
                strip(path,19,19,I)
                strip([(x+19,y,z) for u,y,z in path],9,8,G)
                if j%2:continue
                ball((x,side*521,467),21,F,8,3)
                beam((x,side*521,473),(x,side*521,391),4,G)
                ball((x,side*521,384),15,S)
        ball((0,0,646),(222,176,106),L,13,4)
        for t in spokes(9):
            leaf((0,0,537),t,221,46,68,-16,I)
            ball(polar(144,t,548),13,F,7,3)
        ball((0,0,524),39,S,11,4)
    elif f==1:
        # Painted cloth folded across the rafters, a hanging flight display.
        for j in range(-3,4):
            x=j*201
            for t in (-1,1):
                cube((x,t*35,2.9),(83,5,.85),I,-t*.65)
                cube((x+33,t*35,2.9),(83,5,.79),G,-t*.65)
            beam((x,-660,606),(x,660,606),15,D,7)
            for side in (-1,1):
                panel([((x-97,y*side,z),(x+94,y*side,z)) for y,z in ((0,626),(223,554),(453,576),(614,642))],(I,B,C,L)[(j+2+side)%4])
                y=462*side
                beam((x,y,602),(x,y,441),4,G,5)
                pipe((x,y,472),33,103,S if j%2 else C,7)
                for z in (420,522):pipe((x,y,z),41,16,M,7)
                beam((x,y,417),(x,y,367),8,G,5,3)
        for s in (-1,1):
            panel([((264,0,444),(260,9*s,447)),((30,0,475),(-64,s*272,433)),((-245,0,494),(-240,s*11,495))],C if s==1 else F)
            beam((-65,s*272,432),(272,0,443),7,G)
            beam((-65,s*272,432),(0,221*s,581),4,G)
        beam((-244,0,493),(272,0,444),13,I)
    else:
        # Suspended coaxial transmission and pressure vessels.
        for x in (-709,0,709):
            for r in (44,104):arc((x,0,3),r,0,2*pi,5,.6,G,18)
            for t in spokes(7):beam(add((x,0,0),polar(46,t,3.3)),add((x,0,0),polar(99,t+.42,3.3)),1,I,5)
        for s in (-1,1):
            for y in (227,347,504,606):
                beam((-902,y*s,559),(902,y*s,559),33,C if y!=347 else L,9)
            for i in (-1,0,1):
                x=568*i
                beam((x,181*s,557),(x,646*s,557),61,L,9)
                for y in (191,363,596):
                    beam((x-32,y*s,559),(x+32,y*s,559),68,A,9)
                    if y==191:continue
                    pipe((x,y*s,456),28,151,C,8)
                    pipe((x,y*s,395),39,24,M,8)
                    pipe((x,y*s,374),27,18,S,8)
        beam((-906,0,602),(906,0,602),54,D)
        for i in range(-3,4):
            x=i*233
            band((x,0,539),101,pi,2*pi,21,66,G,12)
            beam((x,-171,534),(x,171,534),29,D,9)
            beam((x,0,507),(x,0,451),29,I)
    write((f*1650,-2890,0))


# Inlaid machine courts. The bore stays clear of the surrounding street.
def apron(f):
    setup(f,'apron')
    for j,t in enumerate(spokes(8,pi/8)):
        for r,w,z,c in ((356,18,2.1,M),(456,116,1.1,D),(548,12,1.6,G),(771,9,1.4,M)):
            arc((0,0,z),r,t-.376,t+.376,w,.84,c,6)
        for k in range(5):
            a=t+(.142*(k-2))
            cube(polar(453,a,2.3),(103,46,1.1),A if k%2 else L,a)
            cube(polar(467,a,3.12),(21,28,.48),C if k%2 else G,a)
        for k in (-1,1):
            a=t+k*.35
            cube(polar(637,a,2.1),(175,17,2),M,a)
            cube(polar(746,a,2.3),(24,17,2.1),G,a)
        if f==0:
            for k in (-1,0,1):
                p=polar(586,t,2.5)
                eye=polar(696,t+k*.13,2.8)
                beam(p,eye,2.,I,5,1.)
                arc(eye,16,0,2*pi,8,1.3,B if k else F,9)
            arc(polar(609,t,1.8),121,t-.58,t+.58,6,1.,I,8)
        elif f==1:
            for s in (-1,1):
                p=polar(643,t+.15*s,3.2)
                beam(polar(584,t,3.2),p,1.9,I,5)
                beam(p,polar(722,t,3.2),1.9,I,5)
            cube(polar(652,t,2.8),(61,61,1.1),B if j%2 else C,t+.785)
        else:
            p=polar(649,t,1.86)
            for r in (47,87):
                arc(p,r,0,2*pi,8,.65,G,17)
            for u in spokes(8,t):cube(add(p,polar(65,u,.4)),(33,17,.68),A,u)
            pipe(p,36,.65,L,11)
    write((f*1650,0,0))


if __name__=='__main__':
    for f in range(3):
        hero(f,False);hero(f,True);doors(f);rooftops(f);horizon(f);foyer(f);apron(f)
    print(totals,sum(totals.values()))
    if bpy:
        scene.frame_start=1;scene.frame_end=240;scene.render.fps=30
        for i,f in enumerate(sets):
            part=bpy.data.objects['cis_'+f+'_rotor']
            for frame,val in [(1,0),(61,.5*pi),(121,pi),(181,1.5*pi),(241,2*pi)]:
                part.rotation_euler[0 if i==2 else 2]=val
                part.keyframe_insert('rotation_euler',frame=frame)
        scene.frame_set(1)
        bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Zephyr.blend'))

