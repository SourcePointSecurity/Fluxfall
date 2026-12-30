"""Original walking shell-beasts, centimetres. Blender 5.3 with --background --factory-startup --threads 1 --python Art/ShellBeasts.py.
+X forward, +Y port in the Blender study. The Unreal importer handles face winding.
"""
import sys, math
from pathlib import Path
from math import sin,cos,pi,radians
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Zephyr as z
from Zephyr import beam,ball,pipe,add,sub,mul,cube,spokes,polar,arc,leaf,D,M,A,I,C,G,L,F,B,S,Q

names=['kilncrab','needletail']
colors=[
    '18192a 474258 ce4931 f6e3b7 952330 f5b845 411925 f97031 122843 fff0ff ff355c',
    '0b1a31 234357 267889 d6f9dd 513582 5aefdc 191041 31939a 732962 fff0ff ff355c']
def start(k,title):
    z.setup(k,title)
    z.colors=colors[k].split()
    z.stem='shell_'+names[k]+'_'+title

def write():
    z.write((0,0,0))
def sleeve(x,y,h,r,len_,t,n=12,top=None):
    beam((x-len_*.5,y,h),(x+len_*.5,y,h),r,t,n,top)
def stripes(a,b,t,c=I,n=5):
    for j in range(n):
        p=add(a,mul(sub(b,a),j/(n-1)))
        cube(p,(t,2*t,1.5*t),c,.24)
def gem(at,size,base,tip,dim=9):
    x,y,h=at
    beam((x,y,h-size*.85),(x,y,h+.14*size),size*.6,base,dim,size)
    beam((x,y,h+.14*size),(x,y,h+1.17*size),size,tip,dim,.16*size)
def face(c,r,a,b,w,h,col,n=12):
    q=len(z.pts);arc((0,0,0),r,a,b,w,h,col,n)
    z.pts[q:]=[add(c,(k,i,j)) for i,j,k in z.pts[q:]]
def boiler():
    start(0,'hull')
    # Two spaced rows of roped armour with a firing slit.
    ball((-4,0,-5),(49,51,32),D,16,8)
    for x,r,h,mat in [(-6,46,16,M),(-5,48,7,C),(-8,39,3,G)]:
        pipe((x,0,h),r,8,mat,16,r*.96)
    for t in spokes(12,pi/12):
        arc((-6,0,10),45,t-.231,t+.231,8,17,A,3)
        arc((-6,0,2),47,t-.207,t+.207,6,3,G,3)
        pipe(add((-6,0,18),polar(44,t)),2.3,2.6,I,6)
    ball((-9,0,14),(39,39,18),A,20,6)
    pipe((-9,0,29),17,6,D);pipe((-9,0,32),14,4,M)
    pipe((-9,0,34),11,1,G);pipe((-9,0,35),7,1,Q)
    for y in (-1,1):
        for i in range(3):
            x=i*26-31
            ball((x,32*y,-9),(17,12,17),C,10,4)
            beam((x,37*y,-9),(x,46*y,-9),10,M,10,7.2)
            beam((x,45*y,-9),(x,48*y,-9),5.5,G,9)
            beam((x,48*y,-9),(x,49*y,-9),2.6,S,7)
        for t in [1.24,1.71,2.19,2.61]:
            a=add((-10,0,14),polar(33,t*y))
            leaf(a,y*t,22,8,16,3,I)
            leaf(add(a,(0,0,2)),y*t,11,4,8,2,G)
        # Crown and service hydraulics.
        beam((-31,y*27,17),(-18,y*39,28),4.2,M,8)
        beam((-18,y*39,28),(16,y*41,22),4.2,G,8)
        for j in range(4):
            x=24-j*4.5
            cube((x,y*(30+j),23-j),(2,7,3),I,.3*y)
        ball((27,y*23,-10),(15,17,11),D,10,4)
        sleeve(37,y*23,-8,7,7,I)
        sleeve(41,y*23,-8,4,3,Q)
        beam((15,y*8,-28),(47,y*12,-20),4,G,7)
        cube((46,y*11,-20),(8,8,12),M)
        # idler pipes.
        for j in range(5):
            px=-48+j*3
            pipe((px,16*y,10+j*2.15),2,16,M,7)
            pipe((px,16*y,18+j*2.15),2,2,I,7)
    # Counterweight grille.
    sleeve(-43,0,-9,18,19,C,12)
    for j in range(-2,3):cube((-53,j*5,-9),(3,2,20),M)
    write()
    start(0,'heart')
    sleeve(-9,0,0,16,28,M,14,22)
    for x,r,thick,t in [(-1,23,3,D),(2,21,5,G),(6,17,3,D),(9,16,3,I),(11,14,2,L)]:
        sleeve(x,0,0,r,thick,t,18)
    for t in spokes(8):
        face((5,0,0),20,t-.33,t+.33,5,3,A,3)
        sleeve(8,20*cos(t),20*sin(t),1.4,3,G,7)
    ball((12,0,0),(9,13,13),Q,16,6)
    # A dark split disk keeps the incandescent boiler readable against snow.
    for j,t in enumerate(spokes(3,pi*.5)):
        beam((20,3*cos(t),3*sin(t)),(13,14*cos(t),14*sin(t)),1.5,D,7)
    write()
    start(0,'arm')
    ball((1,0,0),10,M,9,5)
    for x,r,d,c in [(12,8,15,D),(10,10,5,C),(24,5,20,I),(31,8,8,M),(35,9,3,G)]:
        sleeve(x,0,0,r,d,c,9)
    for y in [-1,1]:
        beam((0,4*y,6),(34,8*y,5),2.2,G)
        cube((12,8*y,0),(12,2,3),S)
    write()
    start(0,'claw')
    ball((15,0,1),(24,18,21),A,12,5)
    for y in [-1,1]:
        beam((8,13*y,-3),(8,21*y,-3),10,D,12)
        beam((8,20*y,-3),(8,22*y,-3),7.5,G,8)
        beam((8,22*y,-3),(8,24*y,-3),4,I,7)
        for k in range(3):
            p=(23-k*5,10*y,11+k*1.5)
            beam(p,add(p,(1,4*y,5)),2,G,6)
    for x,r,h,c in [(24,14,2.9,C),(30,13,9,M),(36,11,7,D),(41,9,4,G),(43,6,3,Q)]:
        sleeve(x,0,8,r,h,c)
    beam((2,0,13),(32,0,23),8,C,8,5)
    beam((30,0,23),(51,0,20),6,I,7,1)
    for j in range(3):
        x=j*8+23
        beam((x,0,22),(x,0,15),3,I,5,.7)
    write()
    start(0,'jaw')
    beam((0,0,0),(21,0,-8),6.5,C,8,7)
    beam((20,0,-8),(36,0,-7),7,A,8,4.2)
    beam((34,0,-7),(48,0,7),5,I,8,.7)
    for j in range(3):
        x=14+7*j
        beam((x,0,-5),(x,0,2),3,I,5,.5)
    cube((26,0,-13),(14,4,2),G)
    write()
    start(0,'stack')
    for h,r,d,c in [(0,9,7,D),(9,8,12,M),(14,9,1.9,G),(17,7,6,D),(23,8,6,C),(28,9,3,I),(30,7,2,D),(30.4,5,2,Q)]:
        pipe((0,0,h),r,d,c,10)
    for t in spokes(6):cube(polar(8,t,8),(1.4,2.,6),Q,t)
    write()

def mantis():
    start(1,'hull')
    # A split crest with translucent-looking enamel fins.
    ball((0,0,0),(39,27,21),D,14,6)
    for x,r,d,t in [(-31,16,12,C),(-20,19,9,M),(-15,20,4,G),(6,22,21,C),(16,24,3,I)]:
        sleeve(x,0,0,r,d,t,12)
    sleeve(27,0,-1,19,23,A,12,13)
    sleeve(39,0,0,9,4,I,12)
    sleeve(42,0,0,6,4,Q,9)
    for y in [-1,1]:
        leaf((31,2*y,6),y*(pi-.4),61,10,31,9,I)
        leaf((28,4*y,9),y*(pi-.4),53,7,31,8,A)
        leaf((24,6*y,11),y*(pi-.4),38,4,26,7,G)
        leaf((20,15*y,-8),y*(pi-.7),45,7,20,7,F)
        beam((6,19*y,1),(38,21*y,-9),4,M)
        beam((37,21*y,-9),(51,11*y,-11),3,C,6,.35)
        for x in [-21,21]:
            beam((x,8*y,-4),(x,30*y,-8),11,M,9,8)
            beam((x,26*y,-8),(x,31*y,-8),7,I,9,6)
            beam((x,31*y,-8),(x,32*y,-8),4,G,7,3)
    # Paired coolant canisters.
    for j in [-1,1]:
        sleeve(-16,j*17,12,6,35,D,8,8)
        sleeve(-30,j*17,12,7,3,I)
        for i in range(4):sleeve(-23+i*4,j*17,12,6.8,1.7,C,7)
    write()
    start(1,'heart')
    gem((0,0,0),16,D,I,8)
    gem((4,0,2),16,C,Q,8)
    sleeve(9,0,0,14,9,I,12)
    sleeve(14,0,0,11,3,D,12)
    sleeve(17,0,0,8.4,6,Q,8,2)
    for a in spokes(3):
        face((11,0,0),17,a-.86,a+.86,2.6,4,G,6)
    for y in [-1,1]:
        leaf((-2,10*y,0),.83*y,16,3,25,6,C)
        leaf((1,10*y,1),.83*y,13,1.5,24,5,I)
    write()
    start(1,'spine')
    for k in range(6):
        x=4+k*8
        sleeve(x,0,0,10-k*.63,7.6,C if k%2 else M,8,8-k*.54)
        sleeve(x+3.4,0,0,9-k*.56,1.4,I if k%2 else G,8)
        if k<4:leaf((x,0,4),pi,9,3,15-k,4,F)
    ball((0,0,0),10,C)
    ball((48,0,0),7,I)
    for y in [-1,1]:beam((0,5*y,-7),(48,4*y,-4),1.55,S,6)
    write()
    start(1,'gun')
    sleeve(0,0,0,7.3,12,M,9)
    sleeve(11,0,0,6.5,14,I,9,5)
    sleeve(21,0,0,4.4,9,C,9,2)
    sleeve(27,0,0,2.2,9,Q,7,.3)
    for y in [-1,1]:
        leaf((1,4*y,0),y*.33,21,2.75,6,2,A)
        beam((1,5*y,-4),(17,6*y,-4),1.7,G,6)
    write()
    start(1,'wing')
    beam((0,0,0),(35,0,6),4,M,7,2)
    for k in range(4):
        leaf((9*k,0,0),.018*k,31-k*2,5,33-6*k,4,I)
        leaf((9*k,0,4),.018*k,24-k*2,3.8,29-6*k,4,A)
        beam((8*k,0,2),(8*k+18,0,29-k*5),1.26,Q if k==0 else G,6)
    write()
    start(1,'tine')
    ball((0,0,0),(7,6,6),D)
    beam((0,0,0),(22,0,-16),6,M,7,4)
    beam((22,0,-16),(44,0,7),6.1,I,7,1)
    beam((21,0,-12),(40,0,8),3.7,C,6,1)
    beam((17,0,-7),(29,0,13),3.8,F,6,.5)
    write()

def leg(k):
    start(k,'thigh')
    ball((1,0,0),9.2,D,10,4)
    sleeve(21,0,0,8.4,37,C if k==0 else A,8,6.3)
    sleeve(40,0,0,6.4,18,M,7)
    for x,r,t in [(8,9,M),(13,9,G),(32,8,I),(45,7,G),(51,8,M)]:
        sleeve(x,0,0,r,3,t,8)
    for y in [-1,1]:beam((3,y*7,5),(48,y*5,4),1.4,I,6)
    ball((53,0,0),8.3,M,9,4)
    write()
    start(k,'shin')
    sleeve(22,0,0,7,36,A if k==0 else C,8,4.4)
    sleeve(48,0,0,4,35,M,8,3.2)
    sleeve(45,0,0,5.2,19,I,9,4.9)
    for x,r,t in [(4,8,G),(15,7,D),(38,6,G),(57,6,C)]:
        sleeve(x,0,0,r,2.4,t)
    beam((62,0,0),(77,0,0),6,D,7,2.8)
    sleeve(65,0,0,6.8,3,F if k else A,8)
    ball((76,0,0),3.6,M,7,3)
    write()


def layout(k):
    if k==0:listing=['hull','heart','arm','arm','claw','claw','jaw','jaw','stack','stack']
    else:listing=['hull','heart','spine','spine','gun','gun','wing','wing','tine','tine']
    return listing+['thigh','shin']*(4 if k else 6)
def rig(k):
    from mathutils import Vector,Euler
    bpy=z.bpy; parts=[]; seen=set()
    root=bpy.data.objects.new(names[k],None);z.scene.collection.objects.link(root)
    root.location=(0,300*k-150,85)
    for n in layout(k):
        o=bpy.data.objects['shell_'+names[k]+'_'+n]
        if n in seen:
            o=o.copy();z.scene.collection.objects.link(o)
        seen.add(n);o.parent=root;parts.append(o)
    def place(index,pos,rot=(0,0,0)):
        p=parts[index];p.location=pos;p.rotation_euler=rot;p.scale=(1,1,1)
    def aim(index,a,b,x):
        u=Vector(b)-Vector(a);angle=u.to_track_quat('X','Z').to_euler()
        place(index,a,angle);parts[index].scale=(u.length/x,1,1)
    for frame in range(1,182,2):
        cycle=2*pi*(frame-1)/60
        tell=max(0.,-cos(cycle/3))**2
        pulse=sin(cycle*2.)
        body=Vector((0,0,(-12 if k==0 else -9)+2*pulse+tell*(0 if k else -4)))
        place(0,body,(.05*sin(cycle),-.04*pulse,0))
        if k:
            base=body+Vector((-30,0,10))
            knuckle=base+Vector((-17+20*tell,5*sin(cycle),53))
            port=knuckle+Vector((44+16*tell,7*sin(cycle),16-16*tell))
            place(1,port)
            aim(2,base,knuckle,48);aim(3,knuckle,port,48)
            for j,s in enumerate((-1,1)):
                place(4+j,port+Vector((0,s*(16+4*tell),0)),(0,.32+.22*tell,-s*.04))
                place(6+j,body+Vector((-6,17*s,6)),(s*.36,0,s*(2.73-.64*tell)))
                place(8+j,body+Vector((20,s*14,-5)),(0,.48+.13*sin(cycle),s*.73))
        else:
            place(1,body+Vector((36+8*tell,0,10+17*tell)))
            for j,s in enumerate((-1,1)):
                a=body+Vector((19,41*s,-3))
                b=body+Vector((39+6*tell,s*(60-12*tell),7+21*tell))
                aim(2+j,a,b,36);place(4+j,b,(0,-.1+.26*tell,s*.14))
                place(6+j,b+Vector((8,0,-7)),(0,.14+.56*tell,s*.14))
                place(8+j,body+Vector((-23,s*25,19)),(s*.28,-.23,0))
        for idx in range(4 if k else 6):
            j=idx//2;s=(idx%2)*2-1
            ax=j*(2 if k else 1)-1
            hip=body+Vector((ax*(21 if k else 26),s*(26 if k else 37),-8))
            phase=cycle+pi*((idx+j)%2)
            foot=Vector((ax*(54 if k else 59)+11*cos(phase),s*(62 if k else 75),-81+13*max(0,sin(phase))))
            diff=foot-hip;axis=diff.normalized()
            across=Vector((ax*.33,s,0)).normalized()
            kneeDir=(across-axis*across.dot(axis)).normalized()
            run=(53**2-77**2+diff.length_squared)/(2*diff.length)
            knee=hip+axis*run+kneeDir*math.sqrt(max(0.,53**2-run**2))
            aim(10+idx*2,hip,knee,53);aim(11+idx*2,knee,foot,77)
        for o in parts:
            for tag in ('location','rotation_euler','scale'):o.keyframe_insert(tag,frame=frame)
def main():
    boiler();mantis()
    for k in range(2):leg(k)
    print('Shell-beast bindings',z.totals)
    print('Visible triangles',*[sum(z.totals['shell_'+names[k]+'_'+n] for n in layout(k)) for k in range(2)])
    if z.bpy:
        for k in range(2):rig(k)
        scene=z.scene;scene.frame_start=1;scene.frame_end=180;scene.render.fps=30
        scene.frame_set(89)
        z.bpy.ops.wm.save_as_mainfile(filepath=str(z.root/'Art/ShellBeasts.blend'))
        z.bpy.ops.wm.open_mainfile(filepath=str(z.root/'Art/ShellBeasts.blend'))
        pieces=[o for o in z.bpy.data.objects if o.type=='MESH']
        assert len(pieces)==40 and all(o.animation_data and o.animation_data.action for o in pieces)
        print('PASS 40 moving parts')
if __name__=='__main__':main()

