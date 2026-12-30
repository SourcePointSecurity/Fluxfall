"""Three shootable machines. Unreal format in centimetres, 30 fps motion proof.
Blender --background --factory-startup --threads 1 --python Art/Pressureworks.py
The jack and reel point along +X. The pivot of each fractured piece is local.
"""
from math import cos,sin,pi,radians,exp
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Zephyr as z
import PressurePatina
from Zephyr import beam,pipe,ball,arc,cube,polar,spokes,add,sub,tr,leaf,D,M,A,I,C,G,L,F,B,S,Q
names=['jack','bell','reel']
pieces=[['foot','fork','head','catch'],['foot','yoke','bell','tongue'],['foot','bow','flywheel','cap']]
palette=[
    '181924 414955 e36421 f5eac5 d29353 f9c556 772f24 e73518 725a68 fff0ff ff355c',
    '102037 28556b 129caa dcf8e8 73899b e3ba6d 172950 84e1f2 8c78bd fff0ff ff355c',
    '141626 312d51 8d42cd f5f2ea be775a faac59 43276d 46b4ed e7abde fff0ff ff355c',
]
origin=[
    [(0,0,11),(0,0,56),(0,0,61),(-11,0,95)],
    [(0,0,8),(0,0,59),(0,0,73),(0,0,35)],
    [(0,0,13),(0,0,75),(0,0,84),(0,0,142)],
]
def key(i,j):return 'springworks_'+names[i]+'_'+pieces[i][j]
def start(i,j):
    z.setup(i,pieces[i][j]);z.stem=key(i,j)
    z.colors=palette[i].split()
def end():
    kind=z.idx
    piece=next(j for j in range(4) if z.stem==key(kind,j))
    PressurePatina.finish(kind,piece)
    z.write((0,0,0))
def horizontal(c,r,a,b,t,d,m,n=16):
    # Rib around the lateral axle.
    k=len(z.pts)
    arc((0,0,0),r,a,b,t,d,m,n)
    z.pts[k:]=[add(c,(x,-h,y)) for x,y,h in z.pts[k:]]
def disc(c,r,d,m,n=14):
    beam(add(c,(0,-d*.5,0)),add(c,(0,d*.5,0)),r,m,n)
def stamp(c,r,d,m,n=14):
    beam(add(c,(-d*.5,0,0)),add(c,(d*.5,0,0)),r,m,n)
def coil(a,b,r,t,col,turns):
    # Machine spring with square wire and continuous normals at bends.
    pts=[];count=turns*11
    for i in range(count+1):
        k=i/count;phi=k*turns*2.*pi
        p=add(a,tuple(x*k for x in sub(b,a)))
        for x,w in ((1,1),(-1,1),(-1,-1),(1,-1)):
            d=r+w*t
            pts.append(add(p,(x*t,cos(phi)*d,sin(phi)*d)))
    z.extrusion(pts,count+1,4,col)
def base(i):
    start(i,0)
    h=origin[i][0][-1]
    if i==1:
        pipe((0,0,-3),38,8,D,12,43);pipe((0,0,2),43,4,G,12)
        pipe((0,0,6),43,5,A,12,37)
        pipe((0,0,10),25,4,M,12)
        for a in spokes(6):
            arc((0,0,3),42,a-.36,a+.36,4,3,Q,4)
            pipe(polar(35,a,9),2.5,3,I,6)
            beam(polar(22,a,12),polar(10,a,19),2,G,6)
    else:
        for s in [-1,1]:
            cube((0,25*s,-h+4),(77,18,7),D)
            cube((0,25*s,-h+9),(75,18,3),C)
            beam((-35,25*s,-h+10),(-22,25*s,h-2),8,M,7)
            beam((35,25*s,-h+10),(22,25*s,h-2),8,M,7)
            cube((0,25*s,h-2),(51,17,6),A)
            for side in [-1,1]:
                pipe((side*19,25*s,h+2),3,3,G,6)
                beam((side*38,25*s,-h+5),(side*25,25*s,h),2.2,I,5)
        for x in [-18,0,18]:
            cube((x,0,-h+8),(10,48,7),M)
            cube((x,0,-h+12),(5,37,2),D)
        for side in [-1,1]:
            cube((37*side,0,-h+5),(5,42,7),L)
            cube((40*side,0,-h+5),(2,38,4),Q)
    end()
def jack():
    base(0)
    start(0,1)
    # Spring rails and diagonal enamel bands on the split frame.
    for s in (-1,1):
        for x in (-24,24):
            beam((x,s*25,-34),(x,s*29,8),6.5,M,8)
            beam((x,s*25,-23),(x,s*28,1),7.2,A,8)
            beam((x,s*27,-13),(x,s*29,-7),7.5,I,8)
        cube((0,28*s,-22),(52,9,12),D)
        cube((0,34*s,-22),(43,3,8),G)
        for x in (-12,1,14):
            beam((x-3,36*s,-26),(x+2,36*s,-18),2,D,4)
        for x in (-26,23):
            cube((x,27*s,15),(7,15,35),L)
            cube((x,27*s,24),(8,17,9),C)
            disc((x,36*s,15),4,4,I,8)
        beam((-27,27*s,11),(24,27*s,11),6,D,9)
        coil((-22,27*s,11),(20,27*s,11),9,1.68,C,6)
        beam((-29,23*s,30),(17,23*s,30),2,G,6)
    cube((-27,0,6),(12,59,38),M)
    stamp((-35,0,6),20,8,A,8);stamp((-40,0,6),16,6,D,8)
    for j in range(2):
        x=-44-j;y=6-11*j
        for s in (-1,1):beam((x,y-5,s*10+6),(x,y+3,6),2,Q,6)
    end()
    start(0,2)
    # The bronze piston leaves the fork as a single heavy projectile.
    for x,r,length,col in [(-13,15,35,M),(-4,17,9,C),(2,15,3,Q),(11,17,12,A),(21,22,10,D),(30,31,12,L),(37,32,7,A),(42,27,4,G)]:
        stamp((x,0,0),r,length,col,10)
    for a in spokes(8):
        y=24*cos(a);h=24*sin(a)
        stamp((44,y,h),2.5,4,M,6)
    stamp((44,0,0),18,5,D,6)
    stamp((47,0,0),13,3,Q,6)
    stamp((49,0,0),7,3,G,6)
    for s in (-1,1):
        cube((38,29*s,0),(12,7,25),C)
        cube((38,33*s,0),(4,2,17),Q)
    end()
    start(0,3)
    for s in (-1,1):
        beam((-7,22*s,-10),(10,24*s,14),4,A,6)
        beam((10,24*s,14),(29,23*s,-10),4,L,6)
        beam((10,22*s,14),(10,25*s,14),5,G,8)
        cube((8,26*s,4),(22,3,9),D)
        for x in (4,12):
            for h in (-1,1):beam((x-2,28*s,h*4+4),(x+2,28*s,4),1.5,Q,5)
    disc((10,0,14),4,48,C,10);disc((10,0,14),5,28,D,10)
    for y in (-13,13):disc((10,y,14),5,3,Q,10)
    end()

def bell():
    base(1)
    start(1,1)
    for s in (-1,1):
        p=[(0,35*s,-43),(0,42*s,-29),(0,42*s,13),(0,32*s,31),(0,18*s,41),(0,0,45)]
        for a,b in zip(p,p[1:]):
            beam(a,b,4.6,M,8)
            for x in (-3,3):beam(add(a,(x,0,0)),add(b,(x,0,0)),2,G,6)
        for a in p[:-1]:
            ball(a,5.3,L,8,3)
            stamp(a,3,13,C,7)
            stamp(a,2,14,Q,8)
        for x in (-1,1):
            leaf((x*6,37*s,-19),pi*.5 if s>0 else -pi*.5,8,5,27,4,F)
            beam((x*7,42*s,4),(x*7,42*s,-15),2,Q,6)
    pipe((0,0,42),11,10,D,10)
    pipe((0,0,46),10,4,A,10)
    pipe((0,0,50),6,6,G,8)
    pipe((0,0,54),4,4,Q,8)
    end()
    start(1,2)
    # Tapered bell and fluted skirt, with three hanging chimes on each side.
    for h,r,w,t,c in [(-26,34,32,6,G),(-21,35,28,6,A),(-16,28,23,6,M),(-10,24,19,8,A),
                      (1,19,19,15,L),(10,21,17,5,G),(15,16,11,7,A),(21,11,7,6,I)]:
        pipe((0,0,h),r,t,c,16,w)
    for a in spokes(8,pi/8):
        arc((0,0,-24),34.5,a-.31,a+.31,3,3,Q,3)
        beam(polar(32,a,-21),polar(20,a,-10),2.1,I,6)
        beam(polar(20,a,-10),polar(20,a,8),2.1,G,6)
        beam(polar(21,a,-6),polar(21,a,6),1.65,Q,5)
        ball(polar(22,a,8),2.5,C,6,3)
        p=polar(30,a,-25);beam(p,add(p,(0,0,-10)),.85,G,5)
        beam(add(p,(0,0,-9)),add(p,(0,0,-13)),.8,F,5,3.35)
        beam(add(p,(0,0,-13)),add(p,(0,0,-19)),3.35,F,5,.4)
    pipe((0,0,25),7,8,M,10)
    end()
    start(1,3)
    for z0,z1,r,t,m in [(-17,-3,1.2,12,F),(-3,3,13,10,Q),(3,10,12,4,F),(9,21,4,3,G)]:
        pipe((0,0,(z0+z1)/2),r,z1-z0,m,7,t)
    for a in spokes(5):
        beam(polar(12,a,0),polar(15,a,-7),2,G,5)
        beam(polar(15,a,-7),polar(2,a,-16),1.7,I,5)
    end()

def reel():
    base(2)
    start(2,1)
    for s in (-1,1):
        for j in (-1,1):
            beam((j*26,s*27,-49),(0,s*31,9),6,M,8)
            beam((j*26,s*31,-46),(0,s*35,8),2,C,6)
            beam((j*26,s*27,-49),(j*12,s*34,-19),3,G,6)
            beam((j*18,s*29,-32),(j*10,s*29,-14),6,L,6)
            beam((j*18,s*35,-32),(j*10,s*35,-14),2,Q,6)
        disc((0,s*31,9),12,15,L,10)
        disc((0,s*39,9),11,5,M,10)
        disc((0,s*42,9),8,3,G,10)
        disc((0,s*44,9),6.5,3,D,10)
        disc((0,s*46,9),4,3,Q,8)
    end()
    start(2,2)
    disc((0,0,0),34,37,M,18)
    for y in range(-14,15,4):disc((0,y,0),36,2,C,18)
    for s in (-1,1):
        disc((0,19*s,0),43,6,L,18)
        disc((0,22*s,0),38,4,A,18)
        disc((0,24*s,0),30,3,D,18)
        for a in spokes(8):
            p=(cos(a),0,sin(a))
            beam((8*p[0],s*25,8*p[2]),(32*p[0],s*25,32*p[2]),3,I,6,5)
            beam((13*p[0],s*29,13*p[2]),(28*p[0],s*29,28*p[2]),1.7,Q,5)
            horizontal((0,19*s,0),44,a-.30,a+.30,3.4,8,G,4)
            horizontal((0,25*s,0),40,a-.30,a+.30,3,3,Q,4)
        for r,d,mat in [(13,4,A),(8,7,G),(5,9,D)]:
            disc((0,25*s,0),r,d,mat,9)
    for a in spokes(8):
        for s in (-1,1):
            beam((cos(a)*37,s*15,sin(a)*37),(cos(a+.25)*37,0,sin(a+.25)*37),2.4,F,6)
    end()
    start(2,3)
    for s in (-1,1):
        horizontal((0,30*s,-58),57,.26,pi-.26,5,7,M,16)
        for t in spokes(6):
            a=.46+t*.39
            horizontal((0,34*s,-58),57,a-.121,a+.121,5,2,Q,3)
        for j in [-1,1]:
            beam((53*j,s*29,-44),(32*j,s*29,-29),4,G,6)
            beam((32*j,s*29,-29),(0,s*32,-49),3,C,6)
            disc((j*32,s*29,-29),6,9,L,9)
    cube((0,0,-2),(26,62,11),A)
    cube((0,0,5),(22,59,6),L)
    for y in range(-18,19,9):
        cube((0,y,8),(15,5,5),F)
    pipe((0,0,10),6,12,D,10);pipe((0,0,14),5,8,Q,10)
    end()

def motion(k):
    bpy=z.bpy
    parent=bpy.data.objects.new(names[k]+'_stand',None)
    z.scene.collection.objects.link(parent)
    parent.location=(0,(k-1)*186,0)
    parts=[bpy.data.objects[key(k,i)] for i in range(4)]
    # Keep the export control swatch, then match the runtime lamp in the
    # edit scene so the artist can judge each family in its intended hue.
    tint=((2.23,.63,.035),(.10,1.65,1.94),(1.01,.22,2.47))[k]
    lamp=z.mat['ff355c'].copy()
    lamp.name=names[k]+' moving enamel'
    col=tuple(v/max(tint) for v in tint)+(1.,)
    lamp.diffuse_color=col
    shader=lamp.node_tree.nodes.get('Principled BSDF')
    shader.inputs['Base Color'].default_value=col
    shader.inputs['Emission Color'].default_value=tint+(1.,)
    shader.inputs['Emission Strength'].default_value=.66
    for ob in parts:
        ob.parent=parent
        for j,m in enumerate(ob.data.materials):
            if m==z.mat['ff355c']:ob.data.materials[j]=lamp
    for f in range(1,123):
        t=(f-1)/30;phase=2*pi*(f-1)/60.
        for j,ob in enumerate(parts):
            x,y,h=origin[k][j]
            v=(0,0,0)
            if f<61:
                if not k:
                    if j==2:x+=2.4*sin(phase+.69*sin(phase))
                    if j==3:v=(0,-radians(4.3*sin(phase-.4+.55*sin(phase))),0)
                elif k==1:
                    if j==2:v=(-radians(5.2*sin(phase-.17*sin(phase))),0,0)
                    if j==3:
                        y-=6.64*sin(phase-.51)
                        v=(radians(11.3*sin(phase-.37)),0,0)
                else:
                    if j==2:v=(0,phase+radians(9.5*sin(phase)),0)
                    if j==3:
                        h+=1.82*sin(2*phase+.3)
                        v=(0,-radians(1.38*cos(2*phase)),0)
            elif j:
                dt=t-2
                if j==2 and k!=1:
                    if k==0:
                        x=min(850,2110*dt)
                        h=max(35,h-220*dt*dt)
                    else:
                        x=950*dt
                        h=max(45.,h-540*dt*dt)
                        v=(0,x/45.,0)
                else:
                    x+=(-1 if j&1 else 1)*dt*(130+j*27);y+=dt*(j-2)*75
                    minimum=[8,24,20,12][j]
                    # Analytic parabolic segments with inelastic deck bounces.
                    z0=h;speed=210+j*74;t0=dt
                    for _ in range(6):
                        hit=(speed+(speed**2+1960*max(0,z0-minimum))**.5)/980
                        if t0<hit:
                            h=z0+speed*t0-490*t0*t0
                            break
                        speed=(980*hit-speed)*.39;t0-=hit;z0=h=minimum
                    v=(dt*(j-2)*1.7,dt*(4+j),1.8*dt)
            ob.location=(x,y,h)
            ob.rotation_euler=v
            for name in ('location','rotation_euler'):ob.keyframe_insert(data_path=name,frame=f)
def main():
    jack();bell();reel()
    print('Pressureworks meshes',z.totals)
    if z.bpy:
        for k in range(3):motion(k)
        scene=z.scene;scene.frame_start=1;scene.frame_end=121;scene.render.fps=30
        scene.frame_set(16)
        path=str(z.root/'Art'/'Pressureworks.blend')
        z.bpy.ops.wm.save_as_mainfile(filepath=path)
        print("PASS 12 pressurework meshes")
if __name__=='__main__':main()
