"""Dead Letter postal scout. Blender 5.3, centimetres, 1 worker. Run in background with --factory-startup --python.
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
palette=['152135 36415b 88abaf ffe9c3 b35426 ffc14d 13747e 43b5a6 ec7251']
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
    stem='letter_'+name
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
    obj['palette_lamp']='FF355C'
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

# Rolled sheet-metal satchel with clamped spine and return address on either end
setup(0,"body")
cube((0,0,-4),(63,38,24),D)
cube((0,0,2),(59,42,18),L)
cube((0,0,10),(59,39,5),M)
for x in (-24,24):
    beam((x,-20,11),(x,20,11),3,C,8)
    cube((x,0,-15),(5,38,4),C)
for sign in (-1,1):
    for x in (-21,0,21):
        beam((x,sign*13,-6),(x,sign*22,-6),7.3,D,8)
        beam((x,sign*20,-6),(x,sign*23,-6),5.7,G,8)
    cube((0,sign*21,5),(49,2,7),I)
    cube((0,sign*22,5),(37,2,4),L)
    for x in range(-14,15,7):cube((x,sign*23,5),(3,1.6,2),G)
    def face(x,y,z):return sign*x,y,z
    cube(face(31.2,0,-1),(4,36,23),C)
    cube(face(33.5,0,-1),(1.4,32,19),I)
    stroke([face(34.2,-15,7),face(34.2,0,-4),face(34.2,15,7)],1.1,D,5)
    for side in (-1,1):
        beam(face(34.2,side*15,-9),face(34.2,side*7,.9),.78,M,5)
        beam(face(33,side*12,11),face(36,side*12,11),3.1,D,8)
        beam(face(35,side*12,11),face(36.4,side*12,11),2.2,Q,8)
    beam(face(33.8,0,-4),face(36,0,-4),4,C,10)
    beam(face(35,0,-4),face(36.4,0,-4),2.7,Q,6)
    beam((-12,sign*13,10),(-12,sign*13,25),2.1,G)
    cube((-12,sign*13,24),(10,3,6),C)
# perforated paper guide
pipe((13,0,14),10,4,C)
pipe((13,0,17),6,5,D)
for y in (-11,11):beam((13,y,15),(13,y,19),2,G)
write((0,0,37))
setup(0,'foot')
beam((-3,0,0),(8,0,-6),4.4,M,6)
beam((8,0,-6),(14,0,-20),3.6,C,5,2.4)
beam((14,0,-19),(13,0,-29),2,D,6)
cube((13,0,-29),(11,10,4),D)
cube((13,0,-26.5),(9,8,3),L)
beam((8,-4,-6),(8,4,-6),2.4,G,6)
write((-21,-19,31))
setup(0,'drum')
beam((0,-12,0),(0,12,0),8.1,I,16)
for y in (-1,1):
    beam((0,y*9,0),(0,y*11,0),11,L,16)
    hoop((0,y*11,0),9.6,1.2,.7,G,16,(1,0,0),(0,0,1))
    beam((0,y*10,0),(0,y*16,0),3.2,G,8)
for t in spokes(9):
    for y in (-4,4):cube((8*cos(t),y,8*sin(t)),(1.15,2.6,1.2),D)
write((-12,0,61))
# Tilting post with dished reflector facing the operator
setup(0,'dish')
ball((0,0,0),4.4,M)
beam((0,0,0),(0,0,21),2.5,G)
ball((0,0,19),5,C)
for r in (6,10):
    hoop((-r*.45,0,20),r,3.5,2.6,L,18,(0,1,0),(0,0,1))
clock((-5.9,0,20),12,1.55,1.6,G)
for t in spokes(6):
    beam((-1,0,20),(-6,12*cos(t),20+12*sin(t)),.68,G,5)
beam((0,0,20),(-10,0,20),1.15,M,6)
ball((-10,0,20),2.5,Q)
write((13,0,55))
# Folding delivery pennants hinged along X
setup(0,'flag')
beam((-23,0,0),(23,0,0),2.2,C,7)
cube((0,8,0),(39,15,2),L)
cube((-6,9,0),(19,11,2.8),I)
for x in (8,13):cube((x,8,0),(2,15,2.7),G)
beam((-21,15,0),(21,15,0),1.4,G)
write((0,20,47))
print('mesh costs',totals)
if bpy:
    for key in ('foot','flag'):
        model=bpy.data.objects['letter_'+key]
        for i,(s,x) in enumerate(((s,x) for s in (-1,1) for x in ((-21,0,21) if key=='foot' else (0,)))):
            obj=model if not i else model.copy()
            if i:scene.collection.objects.link(obj)
            if key=='foot':obj.location=(x,s*19,31);obj.rotation_euler=(0,0,s*pi/2)
            else:
                obj.location=(0,s*20,47)
                for k,a in [(1,5),(30,45),(100,45),(130,5)]:
                    obj.rotation_euler=(radians(a),0,pi if s<0 else 0)
                    obj.keyframe_insert(data_path='rotation_euler',frame=k)
    for k,a in [(1,44),(30,0),(100,0),(130,44)]:
        obj=bpy.data.objects['letter_dish'];obj.rotation_euler=(0,radians(a),0)
        obj.keyframe_insert(data_path='rotation_euler',frame=k)
        obj=bpy.data.objects['letter_drum'];obj.rotation_euler=(0,radians(5*k),0)
        obj.keyframe_insert(data_path='rotation_euler',frame=k)
    scene.frame_end=130;scene.frame_set(45)
    bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/SalvageScout.blend'))

