"""The Last Signal / Guide Light. Centimetre assets and animated study.
+Z vertical, +X projecting nose, +Y right. yaw=pi makes the lens face the ship.
"""
from pathlib import Path
exec(compile(Path(__file__).with_name('Builder.py').read_text('utf8'),'Builder.py','exec'))
palette[0]='112438 244459 759d9e f1e4c6 ab542f f1b64f 117774 69ccaf d74526'
palette[1]='211c2c 392633 975840 f5dcac b5542c efb356 176874 43aa9e 902b22'
palette[2]='072d39 105760 377981 f5decb c47052 efbd4a 238758 a5d076 e85039'
def begin(name,t=0):
    global stem
    setup(t,name)
    stem='beacon_'+name
def cast(x,y,z,r,w,c,n=16,top=None):
    beam((x-w*.5,y,z),(x+w*.5,y,z),r,c,n,top)
def pct(x,y,z,d,h,c):
    cube((x,y,z),(d,d,h),c,pi/4)
def column():
    begin('gallery')
    # Lighthouse footing and keeping quarters. Radius 342 is the solid core.
    for z,r,h,c in [(-476,363,60,M),(-440,373,17,C),(-419,359,25,I),(-330,354,118,L),(-263,363,17,G),(-150,353,190,I),(-27,357,51,M),(7,366,31,C),(29,373,15,G),(66,358,56,L),(194,349,203,I),(316,367,44,M),(368,401,68,I),(413,429,34,M),(441,436,22,G)]:
        hoop((0,0,z),r,max(43,2*(r-336)),h,c,36)
    for i,a in enumerate(spokes(16)):
        pt=lambda r,z:polar(r,a,z)
        cube(pt(348,-132),(26,72,143),M,a)
        cube(pt(365,-132),(15,54,118),F if i%3 else S,a)
        for h in (-62,-201):
            cube(pt(352,h),(55,94,16),C,a)
        cube(pt(376,-130),(10,7,135),G,a)
        cube(pt(376,-130),(10,85,7),G,a)
        cube(pt(349,183),(40,82,166),I,a)
        cube(pt(372,185),(19,52,148),L,a)
        cube(pt(388,185),(18,17,156),C,a)
        beam(pt(367,105),pt(432,406),14,M,6,27)
        beam(pt(378,259),pt(416,363),18,G,8)
        beam(pt(423,451),pt(423,536),6,C,6)
        ball(pt(423,538),9,S if i%4==0 else G,6,2)
    hoop((0,0,527),423,12,9,G,32)
    hoop((0,0,489),423,6,7,C,32)
    write((0,0,-789))
def machine():
    begin('fresnel')
    # Curved collimator. The emission aperture faces local +X. The lateral
    # cheeks carry a rack, porcelain rivets and an amber sighting ring.
    for x,r,w,c,n in [(-111,82,64,M,20),(-83,131,18,I,24),(-66,147,28,G,32),(-15,173,85,L,30),(31,186,22,D,32),(43,184,12,G,32),(55,176,19,M,32),(72,163,16,C,32)]:
        cast(x,0,0,r,w,c,n)
    for i in range(7):
        x=87+i*12;r=151-i*18
        cast(x,0,0,r,15,Q if i%2==0 else S,36,r-11)
        wheel(x+6,r-7,6.6,6,G if i%2 else I,36)
    ball((167,0,0),(43,56,56),Q,24,7)
    wheel(99,177,12,13,G,40)
    wheel(27,204,9,16,C,40)
    for i,t in enumerate(spokes(24)):
        p=radial(178,t,59)
        beam(radial(187,t,-3),radial(177,t,104),4.8 if i%3 else 9,G,7)
        if i%3==0:
            beam(radial(95,t,-124),radial(205,t,28),9,D,8,15)
            beam(radial(204,t,32),radial(177,t,98),6.7,I,7)
        ball(radial(177,t,109),7.2,Q if i%4==0 else I,6,3)
    for j in (-1,1):
        beam((-4,142*j,0),(-4,244*j,0),34,I,16)
        beam((-4,203*j,0),(-4,251*j,0),27,C,16,29)
        ball((-4,252*j,0),19,G,10,4)
        stroke([(-2,235*j,0),(-1,210*j,-152),(-12,128*j,-243),(-12,90*j,-275)],14,M,7)
        beam((-45,133*j,-60),(-47,190*j,-179),14,C,9,8)
    pipe((0,0,-278),207,49,M,30)
    hoop((0,0,-246),205,17,16,G,36)
    write((0,0,0))
    begin('cap')
    pipe((0,0,-329),361,55,M,36)
    hoop((0,0,-302),359,19,13,G,36)
    for z,r,h,c in [(252,329,31,M),(277,370,14,G),(295,352,18,I),(316,319,29,L)]:
        pipe((0,0,z),r,h,c,32)
    path=[polar(r,ang,z) for r,z in [(328,318),(286,377),(197,456),(112,485),(72,543),(16,598)] for ang in spokes(24)]
    extrusion(path,6,24,L)
    for i,a in enumerate(spokes(12,pi/12)):
        step=lambda r,z:polar(r,a,z)
        beam(step(326,-318),step(326,261),8,M,8,8)
        for z in (-281,227):pipe(step(326,z),17,46,C,10)
        stroke([step(329,311),step(286,381),step(199,460),step(111,495),step(72,542),step(16,602)],6,G,6)
        ball(step(357,288),16,S if i%3==0 else C,6,3)
    hoop((0,0,547),70,22,24,G,22)
    pipe((0,0,650),14,193,C,10,6)
    ball((0,0,592),47,G,12,5)
    beam((-142,0,717),(173,0,717),10,G,7)
    ball((175,0,717),14,S,8,3)
    for u in (-1,1):
        beam((-75,0,717),(-166,0,717+u*56),5,C,7,15)
        beam((174,0,717),(100,0,717+u*46),4,G,6,9)
    write((0,0,0))
    begin('cog')
    hoop((0,0,0),221,49,32,C,48)
    for i,t in enumerate(spokes(48)):
        cube(polar(249,t,0),(33,16,29),M if i%3 else I,t)
    hoop((0,0,22),222,14,12,G,36)
    write((0,0,-283))
def arch():
    begin('arch')
    # Profile stays above head height under the lower arcade.
    def curve(r,crest,x=0):
        return [(x,-r*cos(pi*i/20),252+crest*sin(pi*i/20)) for i in range(21)]
    ribpath(curve(463,221),108,51,I)
    ribpath(curve(445,202),118,12,M)
    for s in (-1,1):
        ribpath(curve(470,224,s*57.),12,17,C)
        for j in range(1,16):
            theta=pi*j/16
            spot=(s*60,-464*cos(theta),252+223*sin(theta))
            beam((s*64,spot[1],spot[2]),(s*52,spot[1],spot[2]),16,G if j%4==0 else L,6)
        for z in (31,202,248,266):
            cube((0,s*482,z),(156,146,22),L if z<201 else C)
        beam((-89,s*438,263),(89,s*438,263),34,M,8)
        for a in (-1,1):
            ball((89*a,438*s,263),17,S,6,3)
    for q in (-1,1):
        cube((q*58,0,455),(32,100,87),M,0)
        cast(q*81,0,457,38,25,G,12)
        cast(q*106,0,457,22,28,S,9)
    write((-2240,0,-1420))
def garden():
    begin('garden',2)
    hoop((0,0,19),235,36,32,I,22)
    hoop((0,0,34),228,12,8,C,22)
    pipe((0,0,18),221,17,M,20)
    for i,t in enumerate(spokes(12)):
        c=polar(53+(i%2)*51,t,21)
        leaf(c,t,95+i%2*31,19,102+i%4*11,21,L if i%3 else F,False)
        leaf(c,t-.22,76,20,53,31,F if i%4 else G,False)
        if i%2==0:
            p=polar(149,t,112);beam(c,p,3,L,5)
            ball(p,(14,14,27),B if i%3 else G,6,3)
    for i,t in enumerate(spokes(7)):
        leaf((0,0,23),t,77,23,174,0,L if i%2 else F)
    write((-1380,0,-1420))
def sail(p,span,rise,tone):
    # Oriented along +X. A rolled selvage sewn to a convex, double-sided cloth.
    path=[]
    for i in range(11):
        t=i/10
        x=span*t
        y=.16*span*sin(t*pi)
        center=rise*(.56+.14*t-.13*t*t)
        half=rise*(.46-.17*t)
        for dy,dz in [(-1,-1),(1,-1),(1,1),(-1,1)]:
            path.append(add(p,(x,y+dy*2.2,center+dz*half)))
    extrusion(path,11,4,tone)
    for k in (0,3):
        stroke([path[j*4+k] for j in range(11)],3.3,I,5)
def harbour():
    begin('wreck',1)
    # Split brig barque, open at the waist. The collision boxes follow the
    # painted timber and paired mast steps, leaving a real inspection bay.
    for s in (-1,1):
        cube((s*873,0,135),(143,573,270),M)
        for j in range(10):
            cube((s*868,0,j*25.+17),(161,582+j*21,19),A if j%3 else C)
        for j in (-1,1):
            cube((s*617,j*356,103),(658,144,204),M)
            for k in range(8):
                cube((s*(615+k%2*10),j*(426+k),k*30+15),(651,19,26),A if k%3 else C)
            for k in range(5):
                x=s*(323+140*k)
                beam((x,j*410,15),(x,j*462,273.-(4-k)*12),18,M,6,21)
                if k>0:
                    a=j*452
                    beam((x,j*444,162),(x,a+j*14,162),34,G,12)
                    beam((x,a,162),(x,a+j*22,162),25,L,12)
            cube((s*618,j*370,239),(663,173,28),G)
            cube((s*618,j*300,197),(632,35,17),I)
            anchor=(s*554,0,739 if s>0 else 501)
            for k in range(4):
                beam((s*(346+167*k),j*396,246),anchor,3.7,C,4)
        beam((s*552,0,0),(s*552,0,754 if s>0 else 522),49,A,12,14)
        beam((s*552,-349,457),(s*552,349,457),11,C,9)
        for z in (72,222,448,495):pipe((s*552,0,z),36,35,I if z>400 else C,10)
    stroke([(-553,0,501),(-381,0,469),(-118,0,487),(175,0,557),(553,0,739)],5,C)
    for x in (-202,-80,42,164):
        z=510+.17*x
        beam((x,0,z-74),(x,0,z+28),4,I)
        ball((x,0,z-81),(12,12,22),S,8,4)
    figure()
    write((-1150,-3510,-1420))
    begin('cloth',1)
    sail((0,0,0),704,238,B)
    beam((-16,0,247),(720,0,247),6,G,7)
    for i in range(6):
        p=(112.*i+57.,109.*sin(pi*(i+.5)/6),140.)
        beam(p,(p[0],p[1],115.),8,I,5)
    write((-600,-3510,-936))
    begin('flag')
    beam((0,0,-46),(0,0,311),8,C,8)
    ball((0,0,310),11,G,6,3)
    sail((0,0,153),252,134,B)
    for i in range(3):beam((0,0,15.*i+97),(61,0,15.*i+97),4,G,7)
    write((-1640,-1540,-1420))
    begin('chime')
    beam((0,0,-12),(0,0,408),19,L,9,8)
    beam((-135,0,318),(135,0,318),11,I,9,7)
    for i in range(7):
        x=(i-3)*39.
        beam((x,0,289),(x,0,318),2,M,5)
        pipe((x,0,240.-i*11),12,98+i*22,C if i%2 else G,8)
        pipe((x,0,279.),14,11,S,8)
    ball((0,0,411),25,G,8,3)
    write((-1210,-1430,-1420))
def markers():
    for q in (0,1):
        begin('locker' if q else 'key')
        if q:
            cube((0,0,19),(99,65,38),M)
            cube((0,0,40),(106,69,8),G)
            for x in (-41.,41.):
                cube((x,0,24),(8,74,47),C)
            for y in (-1,1):cube((0,y*38,18),(32,8,17),Q)
        else:
            pipe((0,0,6),84,12,M,20)
            hoop((0,0,12),80,9,6,G,24)
            for t in spokes(12):
                cube(polar(67,t,13),(16,4,4),I,t)
        for i,t in enumerate(spokes(6)):
            cube(polar(23 if q else 42,t,49 if q else 15),(19 if q else 33,9,5),Q if i%2 else G,t)
        pipe((0,0,51 if q else 17),12 if q else 24,8,Q,16)
        write((-1720.+q*314,820,-1420))
    begin('sextant')
    wheel(0,34,6,7,G,20)
    for j in range(3):
        a=j*pi*2/3
        beam((0,0,0),radial(33,a),3,I,6,2)
    cast(0,0,0,13,11,Q,12)
    beam((0,0,-40),(0,0,40),3,M,5)
    ball((0,0,39),6,Q,6,3)
    write((-1750,820,-1316))
def distant():
    begin('cutter',1)
    beam((-605,0,36),(606,0,36),126,A,7,46)
    for i in (-1,1):
        beam((i*280,0,73),(i*280,0,650 if i<0 else 749),12,C,6)
        sail((i*280,0,181),283,405 if i<0 else 510,I if i<0 else B)
    write((-1740,2700,-1420))
    begin('isle')
    for i,a in enumerate(spokes(9)):
        h=198+(i*103)%290
        pipe(polar(540,a,h*.5),315,h,M if i%2==0 else A,6,185)
    pipe((0,0,231),569,462,M,9,425)
    for i,a in enumerate(spokes(6)):
        h=133+(i%3)*92
        cube(polar(251,a,421+h*.5),(186,226,h),I,a)
        pipe(polar(251,a,417+h+34),161,91,L,6,36)
    write((880,3920,-1420))
exec(compile(Path(__file__).with_name('Ornaments.py').read_text('utf8'),'Ornaments.py','exec'))
column();machine();arch();garden();harbour();markers();distant();pools();cliff()
print('Beacon assets',totals,sum(totals.values()))
if bpy:
    scene.frame_start=1;scene.frame_end=240;scene.render.fps=24
    for stem in ('fresnel','cog','flag','cloth','sextant'):
        o=bpy.data.objects['beacon_'+stem]
        for f in range(1,242,4):
            p=2*pi*(f-1)/240.
            if stem=='fresnel':t=-47.*sin(p)
            elif stem=='cog':t=144.*cos(p)
            elif stem=='flag':t=7.*sin(7.*p)
            elif stem=='cloth':t=180.+8.*sin(3*p)
            else:t=360*(f-1)/240.
            o.rotation_euler.z=radians(t);o.keyframe_insert(data_path='rotation_euler',frame=f)
    scene.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art'/'Breakwater.blend'))

