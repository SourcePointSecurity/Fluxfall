"""Sky Tithe. A flying vault stitched from a manta, a water clock and a river lock.
Native cm, +X face, +Y right-hand fin, +Z dorsal. All pieces rigid, no UE mirrors.
"""
from pathlib import Path
exec(compile(Path(__file__).with_name('Builder.py').read_text(),'Builder.py','exec'))
palette[0]='0f1b2d 36496a 7699b1 f9eecd ac6132 f3bb5e 164886 189fc2 ed5924'
def begin(label):
    global stem
    setup(0,label)
    stem='tithe_'+label
def part(origin):
    write(origin)
    if bpy:bpy.data.objects[stem]['lamp_socket']='FF355C'
def disc(x,y,z,r,h,c,n=14):
    beam((x-h/2,y,z),(x+h/2,y,z),r,c,n)
def plate(outline,z,h,c):
    if sum(a[0]*b[1]-a[1]*b[0] for a,b in zip(outline,outline[1:]+outline[:1]))<0:outline=outline[::-1]
    extrusion([(x,y,k)for k in (z-h*.5,z+h*.5)for x,y in outline],2,len(outline),c)
def crossbar(path,tone,r):
    for a,b in zip(path,path[1:]):beam(a,b,r,tone,6)
def hull():
    begin('body')
    # Forged central cowl, lobster-tail stepped cheeks and porcelain prow.
    q=[(-78,7,10,1),(-63,22,16,3),(-27,35,25,1),(5,39,29,0),(30,34,24,.3),(48,21,18,-1),(54,15,15,-4)]
    extrusion([(x,ry*cos(t),z+rz*sin(t))for x,ry,rz,z in q for t in spokes(14)],len(q),14,L)
    for s in (-1,1):
        ball((3,s*32,-6),(38,10,12),C,10,4)
        beam((-27,s*39,0),(23,s*38,-1),6,M,8)
        for j in range(5):
            cube((-20+j*8,39*s,-8),(4,6,11),G)
        # Swept deflector horns are part of the nose, not the wing bearings.
        crossbar([(60,21*s,2),(40,34*s,10),(0,34*s,14),(-41,24*s,13),(-67,9*s,9)],I,3.6)
        beam((32,s*28,8),(61,s*36,1),4,G,8,1)
        beam((35,s*22,10),(52,s*25,10),7,D,8,4)
        ball((47,s*24,12),(8,5,4),S,7,3)
        beam((-7,31*s,0),(-7,45*s,0),10,G,10,9)
        crossbar([(-58,s*10,-8),(-5,s*22,-18),(25,s*20,-12)],A,2.5)
        for j in range(4):ball((-49+11*j,s*(18+j*2),9),(5,2.5,4),F,6,3)
    ball((13,0,18),(28,21,13),I,12,4)
    ball((13,0,25),(19,14,9),L,12,4)
    beam((31,0,27),(-4,0,32),2,G,6)
    for x,r,w,c in ((42,25,7,M),(46,27,5,C),(52,23,9,I),(57,25,4,G),(61,22,6,D),(65,18,5,Q)):
        disc(x,0,-7,r,w,c,16)
    ball((68,0,-7),(9,15,15),Q,14,5)
    for a in spokes(8,pi/8):disc(62,21*cos(a),-7+21*sin(a),2.1,6,S,5)
    # Carrier rail and the belly winch
    pipe((-33,0,22),22,12,M,14);pipe((-33,0,29),21,4,G,14)
    pipe((-7,0,-27),18,9,C,10);pipe((-7,0,-32),17,4,M,10)
    part((0,0,0))
def vane():
    begin('vane')
    pipe((0,0,1),20,5,M,16)
    for t in spokes(6):
        outline=[tr((x,y,0),t)[:2] for x,y in ((4,-1),(12,-6),(20,-5),(17,2),(6,4))]
        plate(outline,4,2,G)
        beam(polar(10,t,5),polar(17,t-.15,6),1.35,S,5)
    pipe((0,0,6),6,5,C,10)
    ball((0,0,8),(4,4,4),I,8,3)
    part((-33,0,32))
def fin(side):
    begin('sail_l' if side>0 else 'sail_r')
    # Y-stations. Sweep and the reflexed tips make a single arched flight plane.
    stations=[(0,-30,24,0,6),(18,-46,34,6,9),(47,-57,33,12,10),(73,-40,30,13,8),(91,-6,21,7,5),(109,14,20,1,1.4)]
    h=[]
    for y,a,b,z,size in stations:
        for t in spokes(8):
            h.append(((a+b)*.5+(b-a)*.5*cos(t),side*y,z-side*size*sin(t)))
    extrusion(h,len(stations),8,L)
    def line(row,clr,r):crossbar([(x,y*side,z)for x,y,z in row],clr,r)
    line([(b,y,z)for y,a,b,z,size in stations],C,2.1)
    line([(a,y,z)for y,a,b,z,size in stations],G,2.)
    # Split winglets, riveted trailing channels and a stripe under the wing.
    for i,(x,y,z,t) in enumerate([(-42,19,6,-69),(-54,39,11,-85),(-56,54,12,-79),(-41,70,12,-65),(-16,86,9,-46)]):
        u=y*side
        plate([(x+18,u-8*side),(x+13,u+8*side),(t+2,u+15*side),(t,u+5*side)],z,3.4,I if i%2 else F)
        beam((x+3,u,z-2),(t,u+9*side,z-2),1.9,C,6,.8)
        pipe((x,u,z-3),2.3,1.7,G,7)
    for direction in (1,-1):
        line([((a+b)*.5,y,z+size*direction) for y,a,b,z,size in stations],G,1.8)
        line([(b-(b-a)*.3,y,z+size*.77*direction) for y,a,b,z,size in stations[:-1]],I,2.)
    for y in [12,31,53,87]:
        h=(5 if y==12 else 12 if y<70 else 9)
        beam((24,side*y,h),(28,side*(y+7),h),2.4,S,5)
    # Universal command aperture bearing.
    disc(25,side*69,6,21,17,M,12);disc(34,side*69,6,20,7,G,12)
    part((-7,side*36,0))
def signal(blue):
    begin('fork' if blue else 'cannon')
    disc(1,0,0,21,5,F if blue else C,12)
    disc(6,0,0,19,7,D,12)
    if blue:
        # Silhouette and the luminous Y both identify the race.
        for s in (-1,1):
            beam((8,s*12,3),(8,s*19,29),5.4,I,6,2.8)
            beam((11,s*14,11),(11,s*18,25),2,Q,6)
            beam((11,0,0),(11,s*11,12),3.8,Q,6)
        beam((11,0,-14),(11,0,0),4,Q,6)
        disc(12,0,0,5,6,Q,8)
    else:
        # Dual artillery barrels with a characteristic stack rhythm.
        for s in (-1,1):
            for x,r,h,c in [(7,10,8,B),(14,8,8,M),(19,9,5,G),(22,8,3,D),(24,5,2,Q)]:disc(x,0,s*10,r,h,c,10)
            cube((9,s*13,0),(8,4,17),Q)
            cube((7,s*17,0),(7,6,23),B)
    part((30,105 if blue else -105,6))
def tail():
    begin('tail')
    beam((8,0,0),(-78,0,1),7,D,9,1.8)
    for j in range(5):disc(-8-j*12,0,0,7-j*.8,4,C,9)
    for s in (-1,1):
        plate([(-41,s*1),(-70,s*23),(-95,s*28),(-76,s*3)],2,4,L)
        beam((-41,s*1,2),(-82,s*25,2),3,G,6,1.3)
        beam((-61,s*10,-.4),(-81,s*20,-.5),2,F,6,.8)
    disc(-80,0,0,4,6,S,7)
    part((-72,0,0))
def cargo():
    begin('coffer')
    for z,r,sz,c in ((5,46,10,D),(12,47,5,G),(28,44,30,L),(43,47,6,C),(47,45,4,D)):
        pipe((0,0,z),r,sz,c,8)
    for t in spokes(8):
        cube(polar(43,t,27),(8,12,30),G,t)
        cube(polar(41,t+pi/8,27),(3,18,16),M,t+pi/8)
        cube(polar(43,t+pi/8,27),(3,12,7),Q,t+pi/8)
    part((-7,0,-93))
    begin('lid')
    for z,r,h,c in ((0,46,6,I),(5,41,5,C),(10,35,7,M),(15,31,6,G),(19,25,5,D),(22,19,5,Q)):
        pipe((0,0,z),r,h,c,8)
    for t in spokes(8):cube(polar(34,t,12),(16,5,9),G,t)
    ball((0,0,23),(15,15,6),Q,10,3)
    part((-7,0,-44))
hull();vane();fin(1);fin(-1);signal(True);signal(False);tail();cargo()
if bpy:
    # Review animation. World-contact motion uses exactly these roots, a
    # separate authorable state timeline drives the game.
    for n in range(0,121,5):
        t=n/30
        for j,s in enumerate((1,-1)):
            sname='sail_l' if j==0 else 'sail_r'
            wing=bpy.data.objects['tithe_'+sname]
            pod=bpy.data.objects['tithe_'+('fork' if j==0 else 'cannon')]
            a=s*radians(9*sin(t*2.65))
            wing.rotation_euler.x=a;wing.keyframe_insert(data_path='rotation_euler',frame=n)
            pod.rotation_euler.x=a;pod.keyframe_insert(data_path='rotation_euler',frame=n)
            pod.location=(-7+37,36*s+69*s*cos(a)-6*sin(a),69*s*sin(a)+6*cos(a))
            pod.keyframe_insert(data_path='location',frame=n)
        for name,angle in [('tail',.15*sin(t*2.65+.49)),('vane',-t*2.5)]:
            o=bpy.data.objects['tithe_'+name]
            o.rotation_euler.z=angle;o.keyframe_insert(data_path='rotation_euler',frame=n)
    scene.render.fps=30;scene.frame_end=120;scene.frame_set(9)
    bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Kite.blend'))
print(totals)

