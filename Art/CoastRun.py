"""Wildcoast crossings. Original painted kinetic sculptures, cm, +Z up.

Run in Blender 5.3 with --background --factory-startup --disable-autoexec
-t 1 --python-exit-code 1 -P Art/CoastRun.py. Running the same file in
CPython exports the ten deterministic triangle files without a scene.
"""
from pathlib import Path
from math import cos, sin, pi
import random
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Zephyr as g
from Zephyr import beam,pipe,band,cube,ball,leaf,polar,spokes,add,tr,D,M,A,I,C,G,L,F,B,S

tones={
    'stripe':'192539 305573 477885 f9ecba ce683f e8ad55 0c4851 42c1a6 193a49',
    'geyser':'2a1a32 604056 a54543 fce093 e44a26 fba534 58303a f47824 d23321',
    'paddle':'172738 384e61 378c83 f6edc8 c45234 dbb164 166765 7ad3ca 1c4260',
    'ray':'0e2034 173754 247790 fae6b1 f46e42 edbd63 19667b 54d9c7 76458b',
    'kite':'281e36 4d3749 9d5c3b fce2a9 d94735 efaf45 1d595e 319993 96314b',
    'cheer':'12213b 343852 2d529d fbecbb db4035 efb43c 203656 62c2bb 168897',
    'seed':'10242d 3e4632 79553a fbe7ac d76b3f e5a447 19624e 8fc651 479578'
}

def chains(points,r,color,n=6):
    for a,b in zip(points,points[1:]):beam(a,b,r,color,n)

def panel(stations,col):
    # The two skins of a folded sail must share the same diagonal even on
    # steep twisting panels. Match its back face split to its front face.
    start=len(g.pts)
    first=len(g.faces)
    g.panel(stations,col)
    for i in range(len(stations)-1):
        q=start+i*4
        a=first+2+8*i+4
        assert g.faces[a:a+2]==[(q+2,q+3,q+7),(q+2,q+7,q+6)]
        g.faces[a:a+2]=[(q+2,q+3,q+6),(q+3,q+7,q+6)]

def stripe():
    # The local +X edge faces the other stripe. The arrowheads leave the
    # play area unobstructed. All the moving lamps are separate instances.
    cube((0,0,6.25),(56,706,2.8),D)
    cube((0,0,7.87),(44,689,.93),A)
    for x in (-23,23):
        cube((x,0,8.04),(3.38,701,1.42),G)
    for j in range(-5,6):
        y=j*58.
        cube((0,y,8.41),(36,53,1.05),B if j%2 else M)
        for side in (-1,1):
            cube((1,y+side*10.,9.06),(7.7,27.3,.89),I if j%3 else S,side*.71)
    for side in (-1,1):
        y=side*348
        cube((19,y,6.8),(143,70,2.7),D)
        cube((18,y,8.25),(127,62,1.5),G)
        cube((20,y,9.07),(112,54,.84),L)
        for i in range(3):
            cube((17+(i-1)*29.,y,9.65),(14,39,.74),F if i==0 else I,side*.34)
        for i in (-1,1):
            pipe((20+i*50.,y,9.58),4.3,1.2,M,6)
        for j in range(4):
            cube((119+j*93.,y,6.9),(65,13,1.9),D)
            cube((119+j*93.,y,8.11),(54,7,.96),I)

def geyser():
    # Six tapering tongues share a narrow dark foot. The braided shape has
    # a hot, broken core. The game stretches the whole mass from below.
    for j,t in enumerate(spokes(6,.24)):
        height=(346,196,243,377,263,154)[j]
        points=[]
        for k in range(7):
            a=k/6
            center=polar((46.-24.*a)+(75. if j%2 else 16.)*a*a,t+a*1.17,height*a)
            r=(32.-a*27.)*(.94+.21*sin(6.*a+j))
            points.extend(add(center,polar(r*(1.+.17*sin(j+theta*3)),theta+.42*a)) for theta in spokes(7))
        g.extrusion(points,7,7,(F,C,G,B,F,C)[j])
        path=[add(g.pts[len(g.pts)-49+k*7+j],polar(1.,t)) for k in range(7)]
        chains(path,3.4,S if j%2 else G,4)
        if j%2:
            for k in range(2):
                p=polar(117.+20.*k,t+1.2,height+13.+k*26.)
                ball(p,(6.+j,7.+j,14.+k*2),S if k else G,6,2)
    center=[(12.*sin(i),15.*cos(i),69.*i) for i in range(7)]
    for j,(p,q) in enumerate(zip(center,center[1:])):
        beam(p,q,51.-7.8*j,G if j%2 else S,7,51.-7.8*(j+1))
    ball((1,2,441),(10,9,15),I,7,3)

def paddle():
    # The old mill has fixed structural beams at |x|=171. The two brass
    # impellers rotate on the protruding 226 cm ends of the existing axle.
    for side in (-1,1):
        x=side*245.
        beam((side*207.,0,0),(x,0,0),36.,G,12,55)
        beam((x,0,0),(side*279.,0,0),56.,C,12,41)
        beam((side*278.,0,0),(side*288.,0,0),36.,S,9,24)
        band((x,0,0),211.,0,2*pi,14.,17.,G,28)
        band((x,0,0),162.,0,2*pi,12.,19.,A,28)
        for j,t in enumerate(spokes(8,.09)):
            def at(r,yaw,off=0):return x+off*side,r*cos(yaw),r*sin(yaw)
            beam(at(34,t),at(215,t+.34),11.,I if j%2 else B,5,8)
            panel([(at(r,t+n),at(r,t+n+.36)) for r,n in ((77,.18),(123,.34),(163,.39),(211,.29))],F if j%2 else A)
            beam(at(156,t+.39,9),at(217,t+.29,9),5.,G,5)
            beam(at(202,t+.32,9),at(202,t+.58,9),5.,S if j%2 else I,5)
            beam(at(173,t+.46,7),at(173,t+.46,26),7.7,M,6,6.)

def ray():
    # Body, sensory lobes and asymmetrical markings. The two independently
    # posed fins are exported around hinges on y=+/-64.
    ball((9,0,1),(158,87,45),M,15,7)
    ball((22,0,-10),(143,82,38),I,13,5)
    ball((6,0,16),(117,68,34),A,12,5)
    for side in (-1,1):
        a=(102.,side*51.,0.)
        b=(154.,side*76.,-7.)
        c=(194.,side*68.,12.)
        beam(a,b,20.,L,8,16.)
        beam(b,c,17.,F,8,5.)
        ball((95,side*69.,12),(17.,15.,14.),D,9,4)
        ball((100,side*78.,14.),(10.,7.,9.),S,8,3)
        for j in range(6):
            y=side*(17+9.*sin(j*2.2))
            x=55.-j*25.
            z=48.-.00153*x*x-.002*y*y
            ball((x,y,z),(6.,6.,3.8),I if j%2 else F,6,2)
            beam((92.-16.*j,side*45.,-39.),(110.-16.*j,side*25.,-41.),2.5,M,5)
    spine=[(-94.-i*41.,7.*sin(i*.65),10.*cos(i*.7)-i*4.) for i in range(8)]
    for j,(p,q) in enumerate(zip(spine,spine[1:])):
        beam(p,q,29.*(.64**j),A if j%2 else L,7,26.*(.64**(j+1)))
    leaf(spine[-2],pi,75,9,-6,2,C)
    for x in (18,-52):
        panel([((x+30.,0,34.),(x-46.,0,28.)),((x-4.,0,56.),(x-39.,0,48.)),
               ((x-33.,0,67.),(x-42.,0,64.))],G)

def fin(side):
    spans=[(-32,98,-109,0),(21,94,-153,-2),(97,69,-144,6),(177,18,-115,24),
           (252,-39,-99,33),(314,-85,-92,40)]
    def node(i,a,dz=0):
        y,lead,trail,h=spans[i]
        return lead+(trail-lead)*a,y*side,h+dz+18.*sin(pi*a)*(1.-(y/336.)**2)
    for j,tone in enumerate((F,A,L,M,A,B)):
        panel([(node(i,j/6),node(i,(j+1)/6)) for i in range(len(spans))],tone)
    for a in (0,.34,.66,1):
        path=[node(i,a) for i in range(6)]
        for j,(p,q) in enumerate(zip(path,path[1:])):
            beam(p,q,7.-j,A if a==1 else G if a==0 else F,5,6.-j)
    for i in (1,2,3):
        for j in range(3):
            x,y,z=node(i,.26+j*.23)
            for d in (-1,1):
                ball((x,y,z+2.*d),(7.-i,10.-i,3.7),S if j==0 else I,6,2)
    chains([node(i,.16,-2) for i in range(1,6)],3.8,I,5)

def kite():
    # Golden truss with two rows of painted canvas feathers. Hinged tails
    # have a permanent twist so the wind reads well from ground level.
    for side in (-1,1):
        def at(i,t):
            x,y,h=((221.,5.,-40.),(68.,259.,0.),(-108.,131.,-4.),(-182.,55.,-19.))[i]
            return x,side*(y*t+2.),h+39.*t*t
        for j,tone in enumerate((C,I,F,L,G)):
            panel([(at(i,j*.2),at(i,(j+1)*.2)) for i in range(4)],tone)
        for t in (0,.4,.8,1):
            chains([at(i,t) for i in range(4)],4.7 if t==1 else 3.2,G,5)
        for i in (1,2):
            beam(at(i,0),at(i,1),4.,D,5,3.)
        for j in range(5):
            beam(at(1,.11+j*.19),at(1,.07+j*.19),7.,I if j%2 else S,6)
        ribbon=[]
        for i in range(10):
            h=24.*sin(i*.96)*side
            y=side*(49.+26.*sin(i*.69))
            ribbon.append(((-182.-38.*i,y-15.,-19.+h-4.*i),(-182.-38.*i,y+15.,-19.-h-4.*i)))
        for j in range(3):
            panel(ribbon[j*3:j*3+4],(B,G,C)[j])
        chains([p[0] for p in ribbon],1.86,I,4)
        ball(at(1,1),10,G,7,3)
    beam((226,0,-38),(-188.,0,-21.),7.,D,6,4.)
    for x,h in ((170,-35),(68,-16),(-90,-6)):
        pipe((x,0,h),15.,19.,G,6,19.)
        pipe((x,0,h-10.),12.,8.,S,6,11.)

def standard():
    # Spectator flag folds are baked into a two-sided closed silk section.
    pipe((0,0,112),12.,325.,M,9,9.)
    ball((0,0,279),17.,G,7,3)
    def at(i,v):
        d=i/11.
        return (46.*sin(d*8.)+29.*v*d,6.+d*499.,53.+v*210.+d*19.*cos(5.*d+v*2.)-d*34.*sin(v*pi))
    for j,tone in enumerate((G,B,A,I,C,C,A,B,G)):
        panel([(at(i,j/9),at(i,(j+1)/9)) for i in range(12)],tone)
    for j in (0,3,6,9):chains([at(i,j/9) for i in range(12)],3.2,I if j in (0,9) else G,4)
    for k in (2,6,9):
        chains([at(k,j/9) for j in range(10)],3.,A,4)
    for i in range(3):
        beam((0,0,57.+98.*i),(0,0,71.+98.*i),16.,G,8)

def terrace():
    # Eight spectators per module. Their pennants stay visible in silhouette
    # even with detail disabled. No facial sprites or transparency sorting.
    rng=random.Random(1947)
    for j in range(8):
        y=(j-3.5)*248.
        h=rng.uniform(106.,124.)
        col=(A,C,B,M,C,I,A,B)[j]
        pipe((0,y,h/2.),28.,h,col,4,48.)
        pipe((-3.,y,h-5.),51.,14.,I if j%2 else G,4,44.)
        pipe((-9.,y,h+23.),26.,45.,G if j%3 else M,6,20.)
        pipe((-9.,y,h+46.),27.,15.,D if j%2 else C,5,20.)
        for hand in (-1,1):
            aim=(-32.,y+hand*(69.+12.*sin(j)),h+rng.uniform(26.,69.))
            beam((-4.,y+hand*35.,h-29.),aim,14.,col,4,10.)
            beam(aim,add(aim,(0,hand*5.,14.)),11.,G if j%2 else I,4,9.)

def seed():
    # A dispersal pod with a braided brass keel and three hollow samaras.
    pod=[(26,-74),(37,-44),(35,-17),(19,0),(12,21)]
    g.extrusion([polar(r,t+.006*h,h) for r,h in pod for t in spokes(9)],len(pod),9,A)
    for t in spokes(9):
        chains([polar(r,t+.006*h,h) for r,h in pod],2.3,G,4)
    pipe((0,0,19),18.,21.,S,8,22.)
    for j,t in enumerate(spokes(3)):
        def at(i,a):
            length,width,h=((9.,8.,26.),(79.,29.,44.),(151.,51.,58.),(207.,58.,81.),(263.,37.,133.),(281.,6.,151.))[i]
            return tr((length,width*a+.0015*length*length,h+width*(.24*a-.27*a*a)),t)
        for k,tone in enumerate((L,B,F,G,I,F)):
            panel([(at(i,k/3.-1.),at(i,(k+1)/3.-1.)) for i in range(6)],tone)
        for a in (-1.,0.,1.):chains([at(i,a) for i in range(6)],3.3,I if a==0 else G,5)
        for i in range(1,5):
            beam(at(i,0.),at(i+1,-1),2.5,I,5,1.8)
            beam(at(i,0.),at(i+1,1),2.5,I,5,1.8)
        leaf(polar(22,t,-43),t-.6,63,11,53,21,F,False)
        ball(at(5,0.),(9.,9.,11.),S,6,3)

parts=(
    ('stripe','stripe',stripe,(-975,-970,7),8),
    ('geyser','geyser',geyser,(0,-1120,0),1),
    ('paddle','paddle',paddle,(930,-1050,302),1),
    ('ray','ray',ray,(-890,0,126),1),
    ('port','ray',lambda:fin(-1),(-890,-64,126),1),
    ('starboard','ray',lambda:fin(1),(-890,64,126),1),
    ('kite','kite',kite,(305,0,190),1),
    ('standard','cheer',standard,(965,-250,56),1),
    ('terrace','cheer',terrace,(-817,1516,0),32),
    ('seed','seed',seed,(382,1160,146),1),
)

def export():
    for name,paint,draw,where,limit in parts:
        g.setup(0,name)
        g.stem='coastrun_'+name
        g.colors=(tones[paint]+' fff0ff').split()
        draw()
        assert len(g.faces)*limit<=32768,(name,len(g.faces),limit)
        g.write(where)
    print('CoastRun',g.totals,'triangles',sum(g.totals.values()))
    if g.bpy:
        g.scene.render.filepath='//Renders/CoastRun.png'
        g.scene['island_hinges_cm']='port 0,-64,0 and starboard 0,64,0'
        g.scene['source']='Wildcoast crossings | cm | 10 local meshes'
        if hasattr(g.bpy.context.preferences.filepaths,'file_preview_type'):
            g.bpy.context.preferences.filepaths.file_preview_type='NONE'
        scene=g.root/'Art/CoastRun.blend'
        g.bpy.ops.wm.save_as_mainfile(filepath=str(scene),compress=True)
        sys.path.insert(0,str(g.root/'Rounds'))
        from PortableScenes import portable_scene
        copy=portable_scene(scene)
        if copy!=scene.read_bytes():scene.write_bytes(copy)

if __name__=='__main__':export()
