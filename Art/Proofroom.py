"""Pressure hall training targets and waterworks. Run Python for export or single-thread Blender to save editable rigs."""
from pathlib import Path
from math import sin,cos,pi,tau,sqrt,radians,exp
import sys
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
palette=dict(ink='11192e',iron='546681',blue='17448b',teal='197979',cream='f6e9ca',amber='f9a842',
    gold='f4c97a',copper='b86b3d',steel='afbccc',fire='ff3915',ice='47e9ff',lamp='ffda91',red='bf3023')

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

def tube(m,sections,title='Spun housing',n=12,closed=False):
    loft(title,m,[[(x+r*cos(tau*j/n),y+r*sin(tau*j/n),z) for j in range(n)] for x,y,z,r in sections],closed)
def lathe(m,rings,n=12,closed=False,label='Circular collar'):
    tube(m,[(0,0,z,r) for z,r in rings],label,n,closed)
def band(m,y,d,coords,title='Inset',shrink=1):
    x0,z0=map(lambda a:sum(a)/len(a),zip(*coords))
    loft(title,m,[[(x0+(x-x0)*s,k,z0+(z-z0)*s) for x,z in coords] for s,k in [(1,y-d/2),(shrink,y+d/2)]])
def box(m,x,y,z,l,w,h,title='Inset'):
    band(m,y,w,[(x-l/2,z-h/2),(x+l/2,z-h/2),(x+l/2,z+h/2),(x-l/2,z+h/2)],title)
def ship(m,profile,label='Waterline'):
    # Octagonal chamfered stations, forward +X.
    loft(label,m,[[(x,y+w*j,z+h*k) for j,k in [(-1,.5),(-.73,1),(.73,1),(1,.5),(1,-.46),(.59,-1),(-.59,-1),(-1,-.46)]] for x,y,z,w,h in profile])
def at(a,r,z):return (r*cos(a),r*sin(a),z)

def section(m,x,d,points,label='Gold leaf',draft=.89):
    plate(m,x,d,points,label,draft)
def polar(a,r,y=0):
    return r*cos(a)-y*sin(a),r*sin(a)+y*cos(a)
def plaque(m,x,d,a,coords,tag='Dial index',shrink=.86):
    section(m,x,d,[polar(a,r,t) for r,t in coords],tag,shrink)
def arc(m,x,r,w,d,a,b,n=8,label='Radial bead'):
    rim(m,(x,0,0),r,w,d,n,0,(a,b),label)
def jeweled(m,x,y,z,r,h,n=10):
    loft('Cut cabochon',m,[[(xx,y+q*r*cos(tau*i/n),z+q*r*sin(tau*i/n)) for i in range(n)] for xx,q in [(x-h*.5,.72),(x,1),(x+h*.68,.72),(x+h,.32)]])

def stand():
    part('proof_base')
    # Floor skids and hydraulic pedestal. The upper spring pin sits at z=67 cm.
    keel('ink',[(0,0,0,27,39),(0,0,8,28,40),(0,0,14,22,33)],'Steel foot',8)
    keel('amber',[(0,0,9,27,39),(0,0,12,25,37)],'Marker band',8)
    for s in sides:
        band('iron',s*29,15,[(-28,0),(25,0),(29,8),(20,15),(-21,15),(-29,7)],'Sled')
        for x in (-16,16):hub('ink',(x,s*29,15),3.4,5,6,Z,'Bolt')
        beam('ink',(-12,s*24,13),(-5,s*14,61),6,4,6)
        beam('iron',(-12,s*24,15),(-7,s*18,37),8,6,6)
        beam('amber',(-9,s*20,32),(-8,s*19,36),7,n=6)
    for z,r,d,m in [(19,22,11,'ink'),(24,18,7,'iron'),(38,12,28,'ink'),(56,16,11,'iron')]:
        hub(m,(0,0,z),r,d,10,Z,'Hydraulic column')
    for i in range(4):hub('iron',(0,0,29+i*6),14,2.6,10,Z,'Return spring')
    section('ink',14,8,[(-14,22),(14,22),(16,39),(10,50),(-10,50),(-16,39)],'Serial plate')
    for i in range(3):box('amber',18,0,27+i*6,4,19,2.8,'Pressure bars')
    hub('ink',(0,0,66),14,35,10,Y,'Gimbal')
    for s in sides:hub('amber',(0,s*18,66),10,4,8,Y)
def target():
    part('proof_chest')
    # Cream armor frames a quiet center target with four clear interrupted arcs.
    section('ink',-3,20,[(-14,-3),(-29,25),(-33,59),(-22,71),(22,71),(33,59),(29,25),(14,-3)],'Trainer body')
    section('teal',6,7,[(-16,9),(-29,31),(-30,58),(-22,68),(22,68),(30,58),(29,31),(16,9)],'Training vest')
    for s in sides:
        def f(m,x,d,coords):section(m,x,d,[(s*y,z) for y,z in coords])
        f('cream',9,7,[(8,67),(19,71),(33,60),(29,46),(19,57)])
        f('cream',10,5,[(22,38),(28,42),(25,23),(9,9),(8,17)])
        f('ink',14,3,[(22,33),(25,37),(23,26),(14,19)])
        for i in range(3):beam('ink',(9,s*8,6+i*4),(7,s*19,10+i*4),1.45,n=5)
        hub('ink',(-3,32*s,56),10,20,8,Y,'Trunnion')
        hub('cream',(-3,34*s,56),10.5,4,8,Y,'Bushing')
    hub('ink',(0,0,72),10,22,8,Z)
    for x,r,d,m in [(10,23,9,'ink'),(15,20,3,'cream'),(17,17,3,'ink'),(18,12,4,'teal'),(20,9,3,'ink'),(22,6,3,'ice')]:
        eye(m,x,0,44,r,d,16)
    for i in range(4):
        a=tau*i/4
        section('cream',20,3,[(u,v+44) for u,v in (polar(a,r,q) for r,q in [(12,-1.3),(24,-1.3),(24,1.3),(12,1.3)])],'Score tick')
    # Reverse pressure gauge guard and contrasting plate.
    for s in sides:
        beam('teal',(-15,s*13,21),(-15,s*19,61),4,n=6)
    for i in range(4):
        box('cream',-15,0,29+i*7,4,19,2.9)
def head():
    part('proof_head')
    # The thick hunter-orange disk is the only red signal in the silhouette.
    for x,r,d,m,n in [(-7,20,16,'ink',12),(0,24,10,'amber',16),(5,23,8,'ink',16),
                         (9,20,4,'cream',24),(11,17.5,3,'red',24),(13,15,3,'ink',20),
                         (14.8,12.2,3,'cream',20),(16,9,3.5,'ink',16),(18,6.8,3,'fire',16)]:
        eye(m,x,0,0,r,d,n)
    for i in range(4):
        a=tau*i/4
        arc('fire',12.4,22.2,1.8,2.5,a+.19,a+1.38,5)
        plaque('ink',11,6,a,[(17,0),(24,-6),(27,0),(24,6)],'Fiducial')
        plaque('amber',15,4,a,[(18,0),(25,-4),(25,4)])
        arc('red',-16.5,16,3,4,a+.11,a+1.48,4)
    eye('red',-17,0,0,8,5,12)
def arm():
    part('proof_arm')
    hub('ink',(0,0,0),11,15,8,Y,'Ratchet')
    hub('amber',(0,0,0),8,19,8,Y,'Axis bolt')
    beam('ink',(0,0,-4),(0,0,-46),7,5,6)
    section('teal',3,18,[(-7,7),(7,7),(10,0),(7,-25),(0,-31),(-8,-25),(-10,0)],'Shoulder guard')
    section('cream',13,4,[(-6,1),(6,1),(4,-20),(0,-24),(-4,-20)],'Insert')
    for i in range(2):box('ink',15,0,-5-i*6,3,11,2)
    hub('ink',(0,0,-33),9,13,8,Y)
    section('amber',2,16,[(-8,-37),(8,-37),(8,-49),(5,-59),(-6,-59)],'End stop')
    section('ink',10,4,[(-6,-41),(6,-41),(4,-55),(-4,-55)])
    for i in range(3):box('cream',12.1,0,-44-4*i,2,7,1.8)
def pose(t):
    # Seconds after impact. Rapid impact, damped overshoot, settle.
    u=min(1,max(0,t/.13))
    kick=sin(pi*u)*(1-u)**.52*1.36
    bounce=sin(tau*u)*(1-u)*1.71
    yield 'base',(0,0,0),(0,0,0),-1
    yield 'chest',(0,0,67),(4.6*kick,0,1.5*bounce),-1
    yield 'head',(0,0,97),(9.5*kick,0,18*bounce),1
    for s in sides:yield 'arm',(-3,s*40,56),(4+22*kick,0,-s*(6+26*kick)),1


def wheel():
    part('proof_wheel')
    def p(a,r,y=0,q=0):
        x,z=polar(a,r,q)
        return x,y,z
    def rail(m,y,r,w,d,n=32):
        rim(m,(0,y,0),r,w,d,n,axis=1,label='Wheel rim')
    def spoke(m,y,d,a,outline,tag='Runner'):
        band(m,y,d,[polar(a,r,t) for r,t in outline],tag)
    # Buckets use a shared bent profile along the entire width of the rotor.
    # Partial side plates leave the water exits open.
    for i in range(16):
        a=tau*i/16
        spoke('teal',0,177,a,[(449,-11),(567,1),(620,59),(579,49),(530,19),(449,14)],'Bucket')
        spoke('copper',0,192,a,[(562,-1),(581,-4),(621,53),(613,66)],'Catch lip')
        for s in sides:
            spoke('blue',s*90,18,a,[(476,-12),(527,-28),(607,34),(580,61),(505,27)],'Bucket end')
        # One cap and a reflector at the exposed edge.
        hub('gold',p(a,540,104),12,16,6,Y,'Shear pin')
        spoke('cream',106,7,a,[(536,23),(548,26),(577,50),(560,47)],'Index')
    for s in sides:
        rail('ink',s*78,523,71,44)
        rail('copper',s*99,534,24,11)
        rail('copper',s*96,473,19,14)
    rail('gold',106,511,8,9)
    rail('ink',0,177,48,142,24)
    for i in range(8):
        a=tau*i/8
        spoke('blue',0,129,a,[(112,-69),(464,-44),(496,26),(191,53),(105,26)],'Forged spoke')
        spoke('teal',67,17,a,[(191,-34),(456,-26),(472,16),(211,30)],'Rib')
        spoke('ink',79,13,a,[(212,-21),(411,-14),(445,5),(231,16)],'Leaf')
        for s in sides:
            beam('copper',p(a,197,68,s*37),p(a,474,70,s*30),8,n=5,label='Rib guard')
        beam('copper',p(a,204,-36,37),p(a+pi/4,463,-36,-54),12,15,6,label='Brace')
        spoke('amber',88,13,a,[(240,-15),(264,-12),(292,15),(271,15)],'Registry')
        spoke('amber',88,13,a,[(280,-15),(304,-12),(332,15),(311,15)],'Registry')
        for r in (188,449):
            hub('gold',p(a,r,86),15,24,6,Y,'Clevis')
        spoke('lamp',109,8,a,[(472,-58),(500,-58),(500,-19),(472,-19)],'Position lamp')
    for y,r,d,m,n in [(0,129,206,'ink',20),(77,182,40,'teal',16),(-76,158,29,'copper',16),
                       (99,161,14,'copper',16),(106,142,10,'ink',16),(112,115,12,'teal',16),(116,85,10,'gold',16)]:
        hub(m,(0,y,0),r,d,n,Y,'Axle')
    rail('lamp',119,107,10,5,16)
    for j in range(8):
        a=tau*j/8
        hub('gold',p(a,131,113),12,12,6,Y,'Drain bolt')
    spoke('ink',118,7,0,[(-53,-19),(-26,-50),(26,-50),(53,-19),(0,68)],'Turbine stamp')
    spoke('lamp',121,2,0,[(-37,-17),(0,-39),(37,-17),(0,47)],'Flood mark')

def gauge():
    part('proof_gauge')
    for x,r,d,m,n in [(6,96,12,'ink',16),(16,94,11,'copper',16),(21,83,8,'ink',16),(26,77,5,'cream',20)]:
        eye(m,x,0,0,r,d,n)
    rim('gold',(25,0,0),91,6,10,20)
    rim('teal',(29,0,0),79,4,6,20)
    # Recessed enamel dial. Leave the bottom 90 degrees for the pressure symbol.
    start=-pi/4
    for i in range(25):
        a=start+i*pi/16
        r=51 if i%3==0 else 60
        plaque('ink',30,4,a,[(r,-1.8),(68,-2.5),(68,2.5),(r,1.8)])
        if i%6==0:eye('ink',31,*polar(a,44),2.7,4,5)
    arc('red',31,74,7,4,start,start+pi*.425,8)
    arc('teal',31,74,6,4,start+pi*.445,pi*1.25,16)
    for i in range(4):
        a=tau*i/4+pi/4
        eye('ink',31,*polar(a,86),4.7,5,6)
        p=polar(a,86)
        beam('gold',(34,p[0]-2,p[1]-2),(34,p[0]+2,p[1]+2),.9,n=4)
    for s in sides:
        section('ink',30,3,[(s*3,-46),(s*27,-46),(s*22,-54),(s*3,-54)])
    section('teal',31,5,[(0,-18),(-11,-35),(0,-44),(11,-35)],'Water drop')
    a=pi*.24
    plaque('ink',34,5,a,[(-28,-7),(66,-2),(66,2),(-28,7)],'Needle')
    plaque('red',38,6,a,[(-24,-5),(68,0),(-24,5)],'Needle')
    eye('ink',38,0,0,14,8,10)
    eye('gold',43,0,0,10,6,10)
    eye('lamp',46,0,0,5,4,8)

def design():
    models.clear()
    stand();target();head();arm();wheel();gauge()


def blender():
    import bpy
    from mathutils import Vector
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    s=bpy.context.scene
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.render.engine='BLENDER_WORKBENCH'
    s.render.threads_mode='FIXED';s.render.threads=1
    s.display.shading.color_type='MATERIAL'
    s.display.shading.show_cavity=True
    s.view_settings.view_transform='Standard'
    s.render.resolution_x=1460;s.render.resolution_y=1150
    s.render.fps=60;s.frame_end=181
    root=bpy.data.objects.new('Range test',None)
    root.empty_display_size=3
    s.collection.objects.link(root)
    pool={}
    mats={}
    for m,h in palette.items():
        mat=bpy.data.materials.new(m)
        rgb=bytes.fromhex(h);mat['rgb']=list(rgb)
        mat.diffuse_color=tuple(((q/255+.055)/1.055)**2.4 for q in rgb)+(1,)
        mats[m]=mat
    pivots=[]
    for name,pos,rotation,idx in list(pose(1))+[('wheel',(0,900,630),(0,-90,0),-1),('gauge',(0,-210,100),(0,0,0),-1)]:
        key='proof_'+name
        group=bpy.data.collections.new(key);s.collection.children.link(group)
        axis=bpy.data.objects.new(key,None)
        group.objects.link(axis)
        axis.parent=root if idx<0 else pivots[idx]
        axis.empty_display_size=3
        axis['file']=key+'.tri'
        axis['slot']=len(pivots)
        axis.location=pos
        axis.rotation_euler=(0,0,radians(rotation[1]))
        pivots.append(axis)
        if key not in pool:
            pool[key]=[]
            for l,m,vs,fs in models[key]:
                mesh=bpy.data.meshes.new(l)
                mesh.from_pydata(vs,[],[(f[0],f[j],f[j+1]) for f in fs for j in range(1,len(f)-1)])
                assert not mesh.validate(verbose=True)
                mesh.update();mesh.materials.append(mats[m])
                pool[key].append(mesh)
        for mesh in pool[key]:
            ob=bpy.data.objects.new(mesh.name,mesh)
            group.objects.link(ob);ob.parent=axis
    for frame in range(1,182):
        dt=(frame-1)/60
        for ob,(key,p,(pitch,yaw,roll),_) in zip(pivots,pose((dt+.55)%1)):
            if key=='base':continue
            ob.rotation_euler=(-radians(roll),-radians(pitch),radians(yaw))
            ob.keyframe_insert(data_path='rotation_euler',frame=frame)
        pivots[5].rotation_euler=(0,-dt*pi/6,-pi/2)
        pivots[5].keyframe_insert(data_path='rotation_euler',frame=frame)
    for i in range(3):s.timeline_markers.new('Impact',frame=28+60*i)
    s.frame_set(1)
    for title,center,size in [('Target',(0,0,94),272),('Wheel',(0,900,630),1710),('Gauge',(0,-210,100),283)]:
        cam=bpy.data.cameras.new(title)
        cam.type='ORTHO';cam.ortho_scale=size;cam.clip_end=7500
        ob=bpy.data.objects.new(title,cam)
        ob.location=Vector(center)+Vector((size*1.71,-size*.24,size*.14))
        ob.rotation_euler=(Vector(center)-ob.location).to_track_quat('-Z','Y').to_euler()
        s.collection.objects.link(ob)
        if title=='Target':s.camera=ob
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            v=area.spaces.active
            v.region_3d.view_perspective='CAMERA';v.overlay.show_overlays=False;v.shading.color_type='MATERIAL'
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Proofroom.blend'),compress=True)
if __name__=='__main__':
    design()
    OUT.mkdir(exist_ok=True,parents=True)
    write()
    if 'bpy' in sys.modules:blender()

