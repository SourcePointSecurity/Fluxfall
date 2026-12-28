"""The Hanging Estuary. Common construction tools from our Summit architecture. Blender 5.3, centimetres, 1 worker. Run in background with --factory-startup --python.
Local +X faces outward, +Y right, Z up. UE exported winding is reversed once.
"""
from math import pi,cos,sin,sqrt,radians
from pathlib import Path
import os,sys
root=Path(__file__).resolve().parents[2]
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
# dark pond, malachite, blue leaf, linen, tangerine, honey, jade, apple, poppy
'132d37 1a5450 479986 f7e8c0 d27238 f8c83d 47892f a4cf46 ef6272',
# river iron, steel, brass, old ivory, copper, saffron, tile, glaze, oxidised
'122638 334b5a af7751 f7e4b1 c75b32 f8bb44 167374 46c3ab 679da1',
# midnight, plum, pewter, linen, orange, lemon, violet, periwinkle, lilac
'1d1834 372953 81617c f8dcae e3674c f9c858 485998 94a8ed c587f3',
# horizon haze
'20384f 405468 7b8a99 e3e9de e3af83 f7c579 327c75 91c7b9 9face1',
'142737 236171 337d77 f9e3af eb6c52 f7c62a 26897f 82dba4 ec6a90',
'282433 63472a 846044 f3dbaa d97e1b f2af36 687d39 a8c851 d0a856',
'151f36 233958 405e7b e6dfcc c37554 ecc774 4d64ae 88c7cd 8e72c2']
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
    stem='estuary_'+name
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
    c=add(c,polar(.173,t,.13*cos(2.*t)))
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
