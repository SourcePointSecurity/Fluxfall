"""Generate the Wildhunt strike team. Procedural geometry helpers adapted from StormGuard."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE if HERE.name!='Art' else HERE.parent/'Content'/'Models'
palette=dict(ink='0c1020',iron='344d5a',steel='b7c4cc',ochre='a6611a',sun='ffad20',coal='6b1430',copper='cd492b',
             hot='ff3c0c',sky='4bcdf9',crystal='cdb8ff',plum='602c80',lapis='2252ce',violet='8c42df',pink='ff20bc')
def add(a,b):return tuple(i+j for i,j in zip(a,b))
def sub(a,b):return tuple(i-j for i,j in zip(a,b))
def mul(a,s):return tuple(i*s for i in a)
def dot(a,b):return sum(i*j for i,j in zip(a,b))
def unit(v):return mul(v,1/sqrt(dot(v,v)))
def cross(a,b):
    x,y,z=a;u,v,w=b
    return y*w-z*v,z*u-x*w,x*v-y*u
def rot(v,axis,t):
    a,b,c=v
    if axis==0:return a,b*cos(t)-c*sin(t),b*sin(t)+c*cos(t)
    if axis==1:return a*cos(t)+c*sin(t),b,c*cos(t)-a*sin(t)
    return a*cos(t)-b*sin(t),a*sin(t)+b*cos(t),c
X,Y,Z=(1,0,0),(0,1,0),(0,0,1)
sides=(-1,1)
models={}
def part(name,pivot=(0,0,0)):
    global current,offset,spin
    current=models[name]=[]
    offset=pivot;spin=0
def solid(label,mat,verts,faces):
    pts=[sub(rot(p,0,spin),offset) for p in verts]
    # Orient each closed primitive by signed volume. Caps and sides use matching edge winding.
    vol=sum(dot(pts[f[0]],cross(pts[f[i]],pts[f[i+1]])) for f in faces for i in range(1,len(f)-1))
    assert abs(vol)>1e-6,(label,mat,vol)
    current.append((label,mat,pts,faces if vol>0 else [f[::-1] for f in faces]))
def loft(label,mat,rings,closed=False):
    n=len(rings[0]);m=len(rings)
    assert all(len(r)==n for r in rings)
    faces=[]
    if not closed:faces=[tuple(reversed(range(n))),tuple(range(n*(m-1),m*n))]
    for k in range(m if closed else m-1):
        a,b=n*k,n*((k+1)%m)
        faces.extend((a+i,a+(i+1)%n,b+(i+1)%n,b+i) for i in range(n))
    solid(label,mat,[v for r in rings for v in r],faces)
def beam(mat,a,b,r,end=None,n=8,label='Strut',twist=0):
    d=unit(sub(b,a));u=unit(cross(d,Z if abs(d[2])<.9 else X));v=cross(d,u)
    def loop(p,r):
        return [add(p,add(mul(u,r*cos(k*tau/n+twist)),mul(v,r*sin(k*tau/n+twist)))) for k in range(n)]
    loft(label,mat,[loop(a,r),loop(b,r if end is None else end)])
def hub(mat,p,r,l,n=12,axis=X,label='Bearing'):
    d=mul(axis,l/2);beam(mat,sub(p,d),add(p,d),r,n=n,label=label)
def rim(mat,p,r,w,depth,n=20,axis=0,arc=(0,tau),label='Race'):
    sealed=arc==(0,tau)
    def v(a,t,rad):
        q=(t,rad*cos(a),rad*sin(a))
        return add(p,q if axis==0 else (q[1],q[0],q[2]))
    loft(label,mat,[[v(arc[0]+(arc[1]-arc[0])*i/n,t,rad) for t,rad in
        [(-depth/2,r-w),(depth/2,r-w),(depth/2,r),(-depth/2,r)]] for i in range(n+int(not sealed))],sealed)
def plate(mat,x,depth,coords,label='Inlay',shrink=1):
    # Convex outlines in the YZ plane, cast with a slight draft towards the front.
    y0,z0=map(lambda a:sum(a)/len(a),zip(*coords))
    loft(label,mat,[[(x+dx,y0+(y-y0)*s,z0+(z-z0)*s) for y,z in coords] for dx,s in [(-depth/2,1),(depth/2,shrink)]])
def keel(mat,sections,label='Hull',n=12):
    loft(label,mat,[[(x+rx*cos(i*tau/n),y+ry*sin(i*tau/n),z) for i in range(n)] for x,y,z,rx,ry in sections])
def eye(mat,x,y,z,r,l,n=12):hub(mat,(x,y,z),r,l,n)
def tris(prims):
    for label,m,verts,faces in prims:
        for face in faces:
            for j in range(1,len(face)-1):
                yield m,verts[face[0]],verts[face[j+1]],verts[face[j]]
def write():
    for key,prims in models.items():
        lines=[]
        for mat,a,b,c in tris(prims):
            color=' '.join(str(v) for v in bytes.fromhex(palette[mat]))
            coords=' '.join(f'{v:.3f}'.rstrip('0').rstrip('.') if abs(v)>=.0005 else '0' for v in a+b+c)
            lines.append(f'{color} {coords}\n')
        (OUT/(key+'.tri')).write_bytes(''.join(lines).encode('ascii'))
        print(key,len(lines),len(set(m for _,m,*_ in prims)))
def build_scene():
    import bpy
    from mathutils import Vector

    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=.01
    scene.render.fps=24
    scene.render.threads_mode='FIXED'
    scene.render.threads=2
    scene.frame_start=1
    scene.frame_end=97
    bpy.context.preferences.filepaths.save_version=0
    mats={}
    for key,hex_code in palette.items():
        m=bpy.data.materials.new(key)
        rgb=list(bytes.fromhex(hex_code))
        m['rgb']=rgb
        m.diffuse_color=tuple((u/255/12.92 if u<=10 else ((u/255+.055)/1.055)**2.4) for u in rgb)+(1,)
        mats[key]=m

    for name,shift in zip(NAMES,(-200,0,200)):
        collection=bpy.data.collections.new(name.title())
        scene.collection.children.link(collection)
        base=bpy.data.objects.new(name,None)
        collection.objects.link(base)
        base.location=(0,shift,0)
        base.empty_display_size=5
        meshsets={}
        pivots=[]
        for i,(key,pos,angles) in enumerate(pose(name,0)):
            fullname=name+'_'+key
            pivot=bpy.data.objects.new(fullname,None)
            collection.objects.link(pivot)
            pivot.parent=base
            pivot.empty_display_size=4
            pivot.location=pos
            pivot['file']=fullname+'.tri'
            pivot['slot']=i
            pivots.append(pivot)
            if key not in meshsets:
                meshsets[key]=[]
                for title,mat,pts,faces in models[fullname]:
                    mesh=bpy.data.meshes.new(title)
                    # Use the exact same diagonals on nonplanar quads as the deployed geometry.
                    triangles=[(f[0],f[j],f[j+1]) for f in faces for j in range(1,len(f)-1)]
                    mesh.from_pydata(pts,[],triangles)
                    assert not mesh.validate(verbose=True),title
                    mesh.update()
                    mesh.materials.append(mats[mat])
                    meshsets[key].append(mesh)
            for mesh in meshsets[key]:
                ob=bpy.data.objects.new(mesh.name,mesh)
                collection.objects.link(ob)
                ob.parent=pivot

        for f in range(1,98):
            for ob,(_,p,r) in zip(pivots,cycle(name,(f-1)/24)):
                ob.location=p
                pitch,yaw,roll=r
                ob.rotation_euler=(-radians(roll),-radians(pitch),radians(yaw))
                for prop in ('location','rotation_euler'):ob.keyframe_insert(data_path=prop,frame=f)
    scene.frame_set(61)
    cam=bpy.data.cameras.new('Strike team')
    obj=bpy.data.objects.new('Strike team',cam)
    scene.collection.objects.link(obj)
    obj.location=(720,0,201)
    obj.rotation_euler=(Vector((0,0,121))-obj.location).to_track_quat('-Z','Y').to_euler()
    cam.type='ORTHO'
    cam.ortho_scale=650
    cam.clip_end=1800
    scene.camera=obj
    scene.render.engine='BLENDER_WORKBENCH'
    scene.render.resolution_x=1400
    scene.render.resolution_y=850
    scene.render.resolution_percentage=100
    scene.display.shading.color_type='MATERIAL'
    scene.display.shading.show_cavity=True
    scene.display.shading.cavity_type='BOTH'
    scene.view_settings.view_transform='Standard'
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            area.spaces.active.region_3d.view_perspective='CAMERA'
            area.spaces.active.overlay.show_overlays=False
            area.spaces.active.shading.color_type='MATERIAL'
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Wildhunt.blend'),compress=True)
NAMES=('prism','weevil','sentry')
palette.update(ink='162135',iron='586481',steel='eceddf',lapis='2752c7',sky='47e4ff',lime='b4dc39',plum='9a4fd8',pink='ff36ad',amber='ffa125')
def flange(x,y,z,r,m='sky',n=8):
    eye('ink',x,y,z,r,3,n)
    eye(m,x+1.8,y,z,r*.8,1,n)
    eye('ink',x+2.4,y,z,r*.53,1,n)
def prism():
    part('prism_body')
    keel('ink',[(0,0,-32,15,20),(0,0,-28,19,31),(0,0,-17,20,26),(-3,0,21,25,36),(-5,0,27,20,26)],n=8)
    keel('lapis',[(-11,0,-15,16,24),(-15,0,10,18,30),(-15,0,29,12,22)],'Power backpack',8)
    plate('steel',20,11,[(-30,21),(-20,27),(20,27),(30,21),(22,5),(0,-5),(-22,5)],'Porcelain breastplate',.87)
    plate('lapis',26,3,[(-22,22),(22,22),(17,11),(0,2),(-17,11)],'Ranger piping')
    plate('ink',27.8,1,[(-15,18),(15,18),(0,5)])
    plate('sky',28.6,1,[(-8,16),(8,16),(0,10)])
    for s in sides:
        hub('ink',(0,s*30,15),14,22,10,Y)
        hub('steel',(0,s*30,15),15,6,10,Y)
        for i in range(3):
            beam('steel',(19,s*4,-9-i*4),(16,s*16,-5-i*4),1.4,n=5)
        for i in range(2):
            eye('sky',18,s*(14+5*i),-23,1.55,4,5)
    hub('ink',(0,0,29),14,14,8,Z)
    plate('lapis',21,4,[(-10,-19),(10,-19),(7,-30),(-7,-30)],shrink=.88)
    plate('steel',23,3,[(-6,-20),(6,-20),(0,-27)])
    for s in sides:
        beam('steel',(-15,21*s,11),(-21,21*s,32),5,4,6)
        eye('sky',-17,s*21,28,2,4,6)
    part('prism_core')
    keel('ink',[(-3,0,-15,10,11),(-4,0,-8,18,16),(-5,0,10,17,15),(-7,0,14,12,13)],n=8)
    keel('steel',[(-5,0,6,20,18),(-6,0,13,17,17),(-7,0,16,11,13)],'Helmet',8)
    plate('ink',14,8,[(-17,7),(17,7),(12,-6),(0,-12),(-12,-6)],shrink=.82)
    plate('hot',18.5,2,[(-13,4),(13,4),(6,-2),(0,-5),(-6,-2)],'Command visor')
    plate('ink',15.4,2,[(-12,9),(12,9),(8,12),(-8,12)])
    plate('steel',16.6,1,[(-2,11),(2,11),(0,8)])
    for s in sides:
        beam('steel',(9,14*s,2),(15,8*s,-11),2.2,1.3,5)
        hub('ink',(-2,s*16,0),8,6,8,Y)
        hub('steel',(-2,s*19,0),6,2,6,Y)
        beam('ink',(-5,s*17,2),(-9,s*18,19+(s+1)*6),1.8,1,5)
    part('prism_leg')
    hub('ink',(0,0,0),13,21,8,Y)
    beam('ink',(0,0,-3),(7,0,-39),12,10,8)
    plate('lapis',11,12,[(-10,-8),(9,-8),(11,-22),(2,-29),(-9,-24)],'Thigh slab',.84)
    for i in range(3):
        beam('steel',(17,-6,-12-4*i),(17,6,-14-4*i),.95,n=5)
    hub('ink',(7,0,-35),13,25,8,Y)
    for s in sides:hub('steel',(7,s*13,-35),8,4,6,Y)
    keel('steel',[(0,0,-68,10,10),(4,0,-45,12,13),(6,0,-39,9,11)],n=6)
    plate('ink',15,7,[(-11,-30),(11,-30),(9,-45),(0,-51),(-9,-45)],shrink=.84)
    plate('lapis',19,3,[(-8,-32),(8,-32),(6,-42),(0,-46),(-6,-42)])
    for i in range(2):
        beam('steel',(21,-4,-35-4*i),(21,4,-35-4*i),.9,n=5)
    beam('ink',(-8,0,-41),(-8,0,-70),4,n=6)
    keel('ink',[(5,0,-79,21,15),(5,0,-73,22,15),(0,0,-63,12,12)],n=8)
    plate('steel',19,12,[(-9,-76),(9,-76),(8,-70),(0,-67),(-8,-70)],shrink=.9)
    part('prism_shield')
    hub('ink',(0,0,0),16,22,10,Y)
    beam('ink',(0,0,-3),(3,-5,-27),11,n=8)
    beam('ink',(3,-5,-27),(25,-6,-18),10,n=8)
    # Kite with recessed nested glazing and independent outrigger corner guards.
    def kite(x,d,s,m):
        plate(m,x,d,[(y*s-6,z*s-6) for y,z in [(0,56),(32,34),(28,-19),(0,-56),(-28,-19),(-32,34)]],'Kite shield',.98)
    kite(25,9,1,'ink')
    kite(30,3,.97,'sky')
    kite(32,3,.91,'lapis')
    kite(33.8,2,.75,'ink')
    for s in sides:
        def vane(c,d,points,m):plate(m,c,d,[(s*y-6,z-6) for y,z in points],shrink=.90)
        vane(35,7,[(2,54),(33,33),(31,23),(7,36)],'steel')
        vane(35,7,[(27,2),(30,-19),(4,-51),(4,-40)],'steel')
        vane(36,3,[(5,30),(19,23),(17,18),(5,23)],'sky')
        for i in range(3):
            vane(35,2,[(22,18-i*6),(26,20-i*6),(26,17-i*6),(22,15-i*6)],'sky')
    flange(36,-6,0,19,'sky',6)
    eye('sky',40,-6,0,8,5,6)
    for i in range(2):
        plate('sky',36,3,[(-15+i*3,-22-8*i),(3-i*3,-22-8*i),(-6,-29-7*i)])
    part('prism_cannon')
    hub('ink',(0,0,0),16,19,10,Y)
    keel('steel',[(0,0,-3,18,16),(-3,0,15,22,18),(-4,0,22,15,14)],n=8)
    hub('lapis',(0,17,3),13,4,8,Y)
    hub('ink',(0,19,3),10,3,8,Y)
    hub('sky',(0,21,3),6,2,6,Y)
    for x,r,l,m in [(18,14,28,'ink'),(24,15,12,'lapis'),(32,13,4,'steel'),(41,11,14,'ink')]:
        eye(m,x,0,0,r,l,8)
    for i in range(3):beam('lapis',(13+i,-7,19-i*2),(13+i,7,19-i*2),.8,n=5)
    flange(48,0,0,12,'sky')
    for i in range(4):
        a=i*pi/2+pi/4
        beam('sky',(34,10*cos(a),10*sin(a)),(45,10*cos(a),10*sin(a)),1.5,n=5)

def weevil():
    part('weevil_body')
    keel('ink',[(0,0,-18,21,15),(0,0,-6,37,24),(0,0,11,34,24),(0,0,18,20,13)],n=10)
    for x in (-15,0,15):
        keel('lime',[(x,0,4,11,26),(x+2,0,13,10,23),(x-3,0,20,7,14),(x-4,0,21,4,9)],'Chitin',8)
        for s in sides:
            eye('ink',x+5,s*17,15,3,5,6)
            hub('ink',(x*1.6,s*16,0),10,14,8,Y)
    for s in sides:
        # Pincer pair with a negative-space notch under the eye.
        for a,b,r,t in [((22,19,-1),(40,26,-8),9,6),((40,26,-8),(49,18,-20),6,4),((49,18,-20),(52,8,-24),4,.75)]:
            beam('lime' if a[0]!=40 else 'ink',(a[0],a[1]*s,a[2]),(b[0],b[1]*s,b[2]),r,t,6)
        beam('ink',(21,s*12,8),(40,s*25,28),2,1,5)
        beam('hot',(40,s*25,28),(47,s*30,28),1.9,1,5)
        beam('lime',(44,s*24,-10),(51,s*15,-21),2,1,5)
        beam('hot',(49,s*18,-20),(52,s*12,-23),1.35,.9,5)
    part('weevil_core')
    eye('ink',1,0,0,17,17,8)
    for s in sides:
        for i in range(2):
            eye('ink',8,s*(13+i*5),4-i*7,6,10,6)
            eye('hot',13,s*(13+i*5),4-i*7,3.5,3,6)
    eye('lime',10,0,0,12,4,8)
    eye('ink',12,0,0,10,4,8)
    eye('hot',14,0,0,8,4,8)
    for s in sides:beam('lime',(8,s*7,-10),(18,s*5,-17),3,.6,5)
    part('weevil_leg')
    # Low draw-cost, two-color linkage repeated on six identical pivots.
    beam('ink',(0,0,0),(27,0,21),7,6,5)
    beam('lime',(9,0,8),(29,0,22),7.5,6,5)
    hub('ink',(28,0,21),8,11,6,Y)
    beam('ink',(28,0,23),(46,0,-19),6,4,5)
    beam('lime',(27,0,26),(41,0,-2),7.5,4.5,5)
    beam('lime',(42,0,-12),(49,0,-33),4,2,5)
    beam('ink',(47,0,-26),(47,0,-42),4,1,5)
    beam('lime',(47,0,-32),(47,0,-38),3.6,2.5,5)
    beam('ink',(25,0,16),(36,0,-8),2,n=4)
    part('weevil_pod')
    hub('ink',(0,0,0),13,38,10,Y)
    for s in sides:
        hub('lime',(0,s*19,0),9,3,8,Y)
        hub('ink',(0,s*21,0),5,3,6,Y)
    keel('ink',[(-18,0,-16,17,14),(-22,0,-6,27,23),(-24,0,12,29,26),(-24,0,27,21,21)],n=10)
    for i in range(6):
        def node(r,z):return (-24+r*cos(i*pi/3),r*sin(i*pi/3),z)
        beam('lime',node(18,-11),node(26,6),6,9,6)
        beam('lime',node(26,6),node(22,21),9,5,6)
        beam('pink',node(23,18),node(25,29),4.5,1,5)
    for z,r,h,m in [(23,20,8,'ink'),(27,21,4,'pink'),(31,20,5,'ink'),(34,17,4,'lime'),(36,14,3,'ink'),(37,11,3,'pink')]:
        hub(m,(-26,0,z),r,h,12,Z)
    keel('pink',[(-26,0,36,10,10),(-26,0,42,8,8),(-26,0,45,3,3)],'Venom',8)
    for s in sides:
        beam('ink',(-26,s*11,33),(-43,s*17,51),4,1.5,5)
        beam('pink',(-43,s*17,51),(-46,s*18,56),2,1,5)
def sentry():
    part('sentry_body')
    for x,r,d,c in [(-25,17,16,'ink'),(-15,22,8,'steel'),(-1,25,24,'ink'),(10,24,10,'plum'),(16,22,5,'steel'),(19,18,5,'ink')]:
        eye(c,x,0,0,r,d,10)
    for s in sides:
        hub('ink',(0,s*24,0),14,11,8,Y)
        for i in range(3):
            beam('sky',(-16,s*(14-i*3),15+i*2),(8,s*(14-i*3),15+i*2),1.4,n=5)
        beam('plum',(-9,s*10,14),(-37,s*14,39),6,1.2,5)
        beam('ink',(-5,s*7,-18),(12,s*10,-33),5,2,6)
        eye('sky',12,s*10,-33,2.4,4,6)
    part('sentry_core')
    # Glowing reticle deliberately sits inside a large clear axial aperture.
    for x,r,d,m in [(0,14,31,'ink'),(10,15,8,'sky'),(17,16,8,'ink'),(26,17,11,'steel'),(34,17,7,'ink'),(38,14,3,'pink'),(40,11,4,'ink'),(42,9,3,'pink')]:
        eye(m,x,0,0,r,d,12)
    for s in sides:
        # Sapphire sight rails extend past the glass, leaving an unobstructed center.
        beam('ink',(10,s*13,0),(67,s*9,0),6,3,6)
        beam('steel',(37,s*15,2),(68,s*9,2),4,2,6)
        beam('pink',(44,s*12,0),(72,s*9,0),2.1,1,5)
    rim('ink',(67,0,0),12,3,4,12)
    rim('pink',(69.4,0,0),11.5,1.6,1.6,12)
    part('sentry_tail')
    beam('ink',(0,0,0),(-30,0,-13),12,9,8)
    keel('plum',[(-42,0,-51,3,3),(-20,0,-21,15,9),(-14,0,-6,18,11)],n=6)
    for s in sides:
        beam('sky',(-17,5*s,-20),(-37,5*s,-47),2.7,.7,5)
        beam('sky',(-10,0,-17),(-27,s*3,-42),1.4,.8,5)
        beam('ink',(-16,5*s,-8),(-27,11*s,-31),3,1,5)
    for s,key in zip(sides,['left','right']):
        part('sentry_'+key)
        hub('ink',(0,0,0),10,15,8,Y)
        def panel(m,x,d,pts):plate(m,x,d,[(s*y,z) for y,z in pts],shrink=.88)
        panel('ink',-1,15,[(1,7),(24,26),(58,35),(44,10),(20,-10),(4,-9)])
        panel('steel',8,6,[(4,7),(28,28),(62,37),(45,17),(14,0)])
        panel('plum',12,4,[(15,10),(29,26),(56,33),(38,19)])
        panel('sky',14,2,[(26,17),(30,23),(46,28),(40,23)])
        panel('ink',-3,9,[(8,-4),(26,2),(43,-28),(38,-54),(25,-27)])
        panel('plum',3,5,[(14,-7),(26,-3),(40,-28),(38,-49),(31,-26)])
        panel('sky',6,3,[(26,-13),(37,-28),(37,-38),(33,-28)])
        for y,z in [(4,0),(25,7)]:
            flange(12,y*s,z,9,'sky',8)
        for j in range(3):
            beam('steel',(1,s*(39+4*j),7+4*j),(1,s*(41+4*j),2+4*j),1.4,n=5)
        for i in range(3):
            a=15+6*i
            beam('ink',(-7,s*a,8),(-26-i*7,s*(a+9),10+i*5),4,2,5)
            beam('sky',(-27-i*7,s*(a+9),10+i*5),(-33-i*7,s*(a+12),12+i*5),2,1,5)

def smooth(t):
    t=max(0,min(t,1));return t*t*(3-2*t)
def pose(name,charge,phase=0,speed=0,recoil=0,aim=0):
    c=smooth(charge);k=recoil;w=phase
    h={'prism':106,'weevil':42,'sentry':162}[name]
    if name=='prism':
        h+=1.6*speed*sin(2*w)
        yield 'body',(0,0,h),(-5*k,3*speed*sin(w),0)
        yield 'core',(13,0,h+44),(aim*.5,-3*speed*sin(w),0)
        yield 'shield',(0,-40,h+15),(-5+25*c,-10+10*c,4*(1-c))
        yield 'cannon',(-6*k,40,h+15),(aim-24*(1-c)+10*k,0,0)
        for s in sides:
            pitch=s*16*speed*sin(w)
            # Re-seat sole each frame by solving the octagonal toe/heel contact minimum.
            r=radians(pitch)
            top=(5-21*(1 if pitch>0 else -1))*sin(r)-79*cos(r)
            yield 'leg',(0,s*19,-top+7*max(0,s*cos(w))*speed),(pitch,0,0)
    if name=='weevil':
        h+=1.5*speed*sin(2*w)
        yield 'body',(0,0,h),(2*speed*sin(w),0,-3*speed*cos(w))
        yield 'core',(31,0,h+4),(aim*.33,0,4*speed*sin(w))
        yield 'pod',(-22,0,h+6),(13-33*c+18*k,0,0)
        for i in range(3):
            for s in sides:
                a=w+(0 if s*(-1)**i>0 else pi)
                lift=speed*max(0,cos(a))
                yield 'leg',(24-i*24,s*16,42+3*lift),(6*lift,s*((48+42*i)-14*speed*sin(a)),0)
    if name=='sentry':
        h+=18*sin(w)*(1-c)
        yield 'body',(0,0,h),(aim*.4,0,6*sin(2*w)*(1-c))
        yield 'core',(17+12*c-9*k,0,h),(aim,0,0)
        yield 'tail',(-18,0,h-7),(-5+15*c+6*sin(2*w),0,0)
        for s,key in zip(sides,['left','right']):
            yield key,(0,s*27,h),(aim*.25,s*(-9-13*c),s*(8+12*sin(w)-27*c+11*k))
def cycle(n,t):
    d=dict(prism=.7,weevil=.78,sentry=1.15)[n]
    fire=2.65
    elapsed=t-fire
    steep=.75 if n=='sentry' else d
    c=smooth((elapsed+d)/steep)*(1-smooth(elapsed/.4))
    k=0 if elapsed<0 else min(1,elapsed/.07)*(1-smooth((elapsed-.07)/.24))
    walk=1-smooth((t-1)/.45)+smooth((t-3.2)/.5)
    return pose(n,c,t*tau*dict(prism=1.25,weevil=2.75,sentry=.5)[n],walk,k)
if __name__=='__main__':
    prism()
    weevil()
    sentry()
    write()
    if 'bpy' in sys.modules:build_scene()
