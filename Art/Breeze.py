"""Aurora weather stations. Blender 5.3, centimetres, 1 worker. Run in background with --factory-startup --python.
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
 '19293c 3a5168 71799b ededd9 b46050 f2bb53 327988 76cba6 92c6bd',
 '231f34 403646 773038 ecddbc b64d2b e8a94c 773930 df6842 d98b50',
 '142341 2d4e5d 6c8191 f2e5ca ca603d f2bd69 255474 519ba8 80ccbd',
 '172b37 3a5967 496b78 eee5cc a55f3d eeaa53 207775 6acbb4 b7e4cb']
sets=['draft_iris','draft_kiln','draft_snow','draft_cup']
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
def mast(k):
    setup(k,'mast')
    # Long mounting sleeve passes through the cap course. The entire swept
    # volume clears fascia as high as 116 cm above the underlying slab.
    pipe((0,0,12),72,28,M,8,57)
    pipe((0,0,82),51,132,A,8,35)
    for j in (27,87,142):pipe((0,0,j),57-.08*j,14,D,10,50-.08*j)
    for a in spokes(6):
        beam(polar(53,a,22),polar(23,a,163),5,C,5,3)
    pipe((0,0,233),24,193,M,12,11)
    for j in range(4):pipe((0,0,158+21*j),29-j*2,11,I if j%2 else G,8)
    for s in (-1,1):
        # rearward yoke leaves both pendulums free to sweep
        beam((-28,s*9,150),(-30,65*s,306),10,A,5,7)
        beam((-27,s*66,316),(1,s*65,316),18,C,10,15)
        beam((-24,s*90,316),(-24,0,316),14,M,6)
        cube((-22,s*84,316),(31,12,28),G)
        cube((-28,s*86,339),(18,9,18),I)
    pipe((0,0,326),24,61,A,8,18)
    pipe((0,0,356),20,14,G,8,14)
    if k==0:
        clock((0,0,390),31,8,7,C,14)
        beam((0,0,363),(0,0,418),5,G,5)
        ball((0,0,391),13,F)
    elif k==1:
        for j in (0,1,2):pipe((0,0,362+j*14),19,14,M,8,26)
        pipe((0,0,399),11,14,C,10)
    elif k==2:
        beam((0,0,361),(0,0,421),10,I,5,4)
        cube((0,0,394),(7,54,9),G)
    else:
        pipe((0,0,381),18,44,L,9,8)
        pipe((0,0,402),12,17,I,9,17)
    write((k*355,0,0))
def vane(k):
    setup(k,'vane')
    beam((-6,0,0),(25,0,0),10,G,9)
    if k==0:
        # Flared intake, braided sleeve and pierced solar disk.
        beam((13,0,0),(44,0,0),15,L,9,27)
        beam((44,0,0),(68,0,0),27,F,9,33)
        wheel(34,24,4,7,C,12)
        wheel(67,34,6,9,G,12)
        wheel(73,28,6,7,I,12)
        beam((66,0,0),(76,0,0),15,C,9,9)
        for t in spokes(6):
            beam(radial(7,t,76),radial(30,t+.25,76),4,I,4,2)
            beam(radial(14,t,18),radial(33,t,64),2,G,4)
    if k==1:
        # Rectangular louver group with three toothed shutters.
        for s in (-1,1):
            beam((8,0,0),(51,s*29,-9),7,C,5)
            cube((54,s*29,-6),(14,9,115),M)
            cube((59,s*29,43),(10,12,18),G)
        for h in (-45,-16,13,42):
            cube((57,0,h),(11,60,23),A)
            cube((67,0,h-9),(22,65,5),C)
            cube((68,0,h),(9,51,6),G if h==13 else F)
        beam((17,0,0),(55,0,-45),7,D,6)
    if k==2:
        # A signal sail with staggered cut hem and weighted reefing bars.
        beam((16,-38,0),(16,38,0),7,C,6)
        for j in range(-2,3):
            r=130.-8.*abs(j)-11.*j
            col=[C,I,L,F,B][2+j]
            y=j*13.
            cube((18,y,-r*.5),(5,13.4,r),col)
            cube((21,y,-r+13),(7,14,7),G)
            cube((20,y,-r),(11,15,13),M)
        cube((24,0,-37),(6,65,8),I)
        cube((24,0,-56),(6,41,8),G)
    if k==3:
        # Glazed rain chain and a bronze collector.
        for j in range(3):
            z=-7.-j*47
            clock((15,0,z-9),15,6,6,G,10)
            pipe((15,0,z-28),8,26,L if j%2 else F,10,23)
            hoop((15,0,z-17),23,4,6,I,10)
            pipe((15,0,z-42),10,6,C,8)
        ball((15,0,-156),(8,8,15),B,8,3)
    write((k*355,-65,316))
    if bpy:
        o=bpy.data.objects[stem]
        other=o.copy();scene.collection.objects.link(other)
        other.location.y=65
        if k==0:o.rotation_euler.y=-.35
        if k==1:o.rotation_euler.y=-.24
        if k>1:
            o.rotation_euler.x=-.22;other.rotation_euler.x=.18
if __name__=='__main__':
    for k in range(4):
        mast(k);vane(k)
    if bpy:
        source=bpy.data.texts.load(str(Path(__file__).resolve()))
        source.filepath="//Breeze.py"
        bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Breeze.blend'),compress=True)
    print(len(totals),sum(totals.values()),totals)

