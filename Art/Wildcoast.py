"""Wildcoast geography and 3D set dressing, in centimetres.
Blender --background --factory-startup --threads 1 --python Art/Wildcoast.py
Field landmarks use the same pedestals as the collision primitives.
"""
from math import sin,cos,pi,sqrt
from pathlib import Path
import sys,random
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Zephyr as geo
from Zephyr import cube,pipe,spokes,beam,ball,leaf,arc,band,polar,add,tr,mul,D,M,A,I,C,G,L,F,B,S

regions=('lava','tide','island','dune','team','hill')
# Each region carries a dark, metal, architecture, porcelain, accent, trim,
# canopy, leaf light and secondary shell tint. S is remapped by the field.
colors=(
 '251d2b 433345 675061 dca278 bd3826 f08435 524155 8c6a63 8d3443',
 '122738 2b4753 357f81 f5ecce d15630 d6b462 1d686a 69c4b6 24466f',
 '173e49 426574 946034 fce4b2 cb5830 ecc05f 14574d 6ead48 1f805b',
 '35203b 613741 ae5933 f9d198 1d7675 eaad52 415444 8c954c b47742',
 '132238 354459 254a88 f4e5c0 df4e35 efb84c 39604c 599458 1397ac',
 '192935 3e4e49 774e35 e1d6ac ae4d31 d89739 174a3a 95a944 396b52',
)
def begin(n,key):
    geo.setup(0,key)
    geo.stem=f'wildcoast_{regions[n]}_{key}'
    geo.colors=(colors[n]+' fff0ff').split()
    random.seed(12733+n*174+len(key)*3)
def finish(n,kind):
    capacity=(6,12,14)[kind]
    assert len(geo.faces)*capacity<=32768,(geo.stem,len(geo.faces))
    geo.write((float(n%3-1)*2350.,float(n//3)*4900.+kind*1370.,0.))
def slab(c,r,depth,h,col,n=7,lean=0,top=.72):
    q=[]
    for k,(f,s) in enumerate(((0,1),(.33,1.04),(.88,top+.18),(1,top))):
        for i,t in enumerate(spokes(n,.17)):
            wobble=.87+.13*sin(1.8*i+1.19*k)+.05*cos(i*3.2)
            q.append(add(c,(s*r*cos(t)*wobble+lean*f,s*depth*sin(t)*wobble,h*f*(1+.047*sin(i+f)))))
    geo.extrusion(q,4,n,col)
def base(n,high):
    # A slightly proud skin around the stable 442 cm shield, with an upper
    # platform for the landmark itself. The legs remain inside this footprint.
    cap=367 if n==4 else 325
    facets={0:9,1:12,2:9,3:8,4:12,5:7}
    if n in (0,2,3,5):
        for side in range(4):
            a=side*pi/2
            p=polar(208,a,148)
            for i in range(3):
                k=tr((216,-146+i*146,0),a)
                cnt=len(geo.pts)
                slab(k,50,98,cap*(.77+.15*sin(i*2.1+side)),(A,M,B,F)[(i+side)%4] if n!=0 else (M,D,A,L)[(i+side)%4],6,-21,.61)
                geo.pts[cnt:]=[add(k,tr(geo.sub(pt,k),a)) for pt in geo.pts[cnt:]]
        pipe((0,0,cap-11),247,54,M if n==0 else A,facets[n],218)
    else:
        for angle in spokes(4):
            cube(polar(222,angle,123),(28,423,246),A,angle)
            cube(polar(239,angle,108),(15,353,130),D,angle)
            for j in range(3 if high else 1):
                cube(polar(251,angle,71+39*j),(14,311,11),G,angle)
            for sign in (-1,1):
                cube(tr((236,199*sign,141),angle),(46,47,282),I,angle)
            cube(polar(226,angle,cap-33),(28,390,44),C,angle)
        pipe((0,0,cap+4),302,38,M,facets[n],271)
        pipe((0,0,cap+24),263,11,I,facets[n])
    if n in (2,5):
        for j,t in enumerate(spokes(14)):
            leaf(polar(143,t,322),t,87+17*(j%3),28,14*(j%2),37,L if j%3 else B,False)
def caldera(high):
    if high:
        for i,t in enumerate(spokes(11)):
            r=145.+31.*sin(i*1.28)
            size=106+24*sin(t*3)
            foot=polar(r,t,296)
            tip=polar(202+44*sin(i),t,614+86*cos(i*1.78))
            beam(foot,tip,size,D if i%3 else L,6,53)
            p=polar(220,t,398)
            beam(p,add(tip,polar(46,t,-14)),11,S,4,6)
            beam(add(tip,(0,0,-8)),add(tip,(0,0,4)),54,A,6,59)
        pipe((0,0,601),133,11,S,18,142)
        pipe((0,0,611),81,11,G,17,62)
        for i,t in enumerate(spokes(7)):
            out=polar(99,t,608)
            beam(out,polar(123,t,669+52*sin(i)),26,C if i%2 else S,5,7)
    else:
        for i,t in enumerate(spokes(7)):
            top=polar(141,t,489+113*sin(t*4))
            beam(polar(124,t,288),top,91,A if i%2 else L,6,43)
            beam(polar(198,t,307),add(top,polar(43,t,-23)),9,S,4,4)
        slab((0,0,306),138,117,361,D,8,23,.31)
def wheel(high):
    if not high:
        for z,r,h,col in ((353,184,33,G),(427,153,117,A),(479,178,23,I),(536,119,94,C),(612,76,79,M),(667,103,36,G)):
            pipe((0,0,z),r,h,col,12)
        for t in spokes(6):
            beam(polar(139,t,494),polar(82,t,655),9,G,5)
        pipe((0,0,695),86,24,S,9,56)
        return
    # Paired vertical mill rims, radial braces and angled bucket slats.
    hub=(0,0,632)
    for x in (-101,101):
        band((x,0,632),259,0,2*pi,22,35,M,24)
        band((x*1.18,0,632),259,0,2*pi,14,9,G,24)
    beam((-207,0,632),(207,0,632),61,G,12)
    for side in (-1,1):
        beam((side*207,0,632),(side*226,0,632),48,S,12,37)
        for k in (-1,1):
            beam((side*171,k*129,350),(side*171,0,632),39,A,5,29)
    for i,t in enumerate(spokes(14)):
        rim=(0,257*cos(t),632+257*sin(t))
        beam(hub,rim,16,A,6)
        a=len(geo.pts)
        cube((0,0,0),(232,104,18),I if i%2 else C)
        geo.pts[a:]=[(x,rim[1]+y*cos(t+.82)-z*sin(t+.82),rim[2]+y*sin(t+.82)+z*cos(t+.82)) for x,y,z in geo.pts[a:]]
    for angle in spokes(4,.78):
        beam(polar(155,angle,347),polar(207,angle,652),18,B,8)
        beam(polar(207,angle,647),polar(236,angle,701),21,I,8)
        beam(polar(236,angle,707),polar(239,angle,619),16,S,6,5)
def palm(c,h,facing,full):
    n=9 if full else 5
    def trunk(k):
        t=k/n
        return add(c,polar((.31*t-.18*t*t)*h,facing,t*h))
    for k in range(n):
        a,b=trunk(k),trunk(k+1)
        r=h*(.079-.039*k/n)
        beam(a,b,r,A,7,r*.84)
        if full:beam(a,add(a,(0,0,h*.021)),r*1.04,G,7,r)
    head=trunk(n)
    for k,t in enumerate(spokes(10 if full else 7,facing)):
        sz=h*(.59+.074*(k%3))
        leaf(head,t,sz,sz*.15,h*(-.27+.11*(k%4)),h*(.18+.05*(k%2)),(B,L,F)[k%3],full)
        if full:
            leaf(head,t+.24,sz*.72,sz*.107,h*(.19-.07*(k%3)),.16*h,L if k%2 else F,False)
    for k,t in enumerate(spokes(4)):
        ball(add(head,polar(.06*h,t,-.034*h)),h*.039,G if k%2 else C,6,2)
def island(high):
    palm((0,0,325),447 if high else 302,.67,high)
    if high:
        palm((78,-142,339),284,-.64,False)
        palm((-119,85,342),259,2.5,False)
        for i,t in enumerate(spokes(7)):
            leaf(polar(86,t,332),t,148,26,114,46,F if i%2 else B)
def sundial(high):
    pipe((0,0,367),189,71,G,8,127)
    beam((0,0,388),(0,0,824 if high else 639),154,A,4,61)
    beam((0,0,824 if high else 639),(0,0,963 if high else 726),79,G,4,4)
    for t in spokes(4,pi/4):
        beam(polar(118,t,397),polar(59,t,819 if high else 621),11,I,5,7)
        if high:
            for k in range(5):
                cube(polar(108-k*11,t,455+53*k),(15,102-8*k,16),S if k%2 else C,t)
        else:
            cube(polar(95,t,486),(21,72,44),C,t)
    if high:
        for side in (-1,1):
            band((0,0,664),286,side*.27+(.3 if side==1 else 3.9),side*.27+(2.18 if side==1 else 5.96),46,92,C,13)
            for k in range(8):
                a=.56+.212*k+(3.14 if side<0 else 0)
                cube((0,290*cos(a),664+290*sin(a)),(104,32,28),G)
    for k,t in enumerate(spokes(8)):
        leaf(polar(129,t,353),t,.88*(124+23*(k%2)),27,71,51,L if k%2 else F,False)
def trophy(high):
    for height,r,h,top,col in ((415,164,54,164,A),(450,178,26,163,G),(539,131,152,62,M),
                                (618,83,29,83,I),(646,107,42,102,C),(728,101,125,222,G)):
        pipe((0,0,height),r,h,col,14,top)
    for side in (-1,1):
        band((0,side*176,714),116,-1.57 if side>0 else 1.57,1.58 if side>0 else 4.72,38,51,G,12)
    pipe((0,0,797),232,29,I,14)
    pipe((0,0,825),216,28,M,14)
    if high:
        ball((0,0,858),104,S,12,5)
        for t in spokes(8):
            beam(polar(126,t,411),polar(134,t,553),8,B,6)
            beam(polar(134,t,553),polar(92,t,643),8,B,6)
            beam(polar(114,t,681),polar(220,t,781),17,I,6)
        for t in spokes(12):
            cube(polar(222,t,822),(14,57,13),S,t)
def pine(c,h,turn,full):
    beam(c,add(c,(0,0,h*.91)),h*.052,A,7,h*.016)
    layers=7 if full else 4
    for j in range(layers):
        t=j/(layers-1)
        p=add(c,(0,0,h*(.17+t*.54)))
        rr=h*(.32-t*.16)
        pipe(add(p,(0,0,h*.121)),rr,h*.25,L if j%2 else B,8,rr*.22)
        if full:
            for k,a in enumerate(spokes(9,j*.62+turn)):
                leaf(add(p,(0,0,h*.123)),a,rr*1.13,rr*.34,-h*.133,h*.037,F if k%5==0 else B if k%3 else L,False)
def hills(high):
    pine((0,0,320),612 if high else 428,.1,high)
    for k,t in enumerate(spokes(5)):
        slab(polar(122,t,324),95,89,69+33*(k%2),M,7,37,.56)
    if high:
        for k,t in enumerate(spokes(2,.54)):
            pine(polar(178,t,312),357-31*k,t,False)


def horizon(n):
    # Horizon profiles span roughly 50 to 90 metres at runtime. Preserve
    # a readable skyline from a 90-degree field of view.
    if n==0:
        rings=[]
        for h,r in ((0,734),(172,574),(463,373),(639,223),(672,184),(638,151),(561,133)):
            for i,t in enumerate(spokes(19)):
                rr=r*(1+.11*sin(6*t+.01*h)+.16*cos(3*t))
                rings.append(polar(rr,t,h*(1+.036*sin(t*5)+.05*cos(t*3))))
        geo.extrusion(rings,7,19,M)
        pipe((0,0,634),124,22,S,17)
        for i,t in enumerate(spokes(6)):
            course=[polar(r, t+.093*sin(i+z),z) for r,z in [(109,643),(164,682),(212,697),(308,607),(435,480),(556,292),(639,151)]]
            for j,(p,q) in enumerate(zip(course,course[1:])):
                beam(p,q,16 if j<5 else 19,S if j%3 else C,5)
            slab(polar(554,t+.54,-29),196,175,246+127*cos(t*4),D if i%2 else L,7,71,.41)
    if n==1:
        for x in (-289,289):
            slab((x,0,-50),303,378,487,D,9,72,.84)
            slab((x,0,321),223,246,249,B,8,26,.66)
            for k in range(5):
                c=(x+(k-2)*48,-226,507)
                beam(c,add(c,(0,-146,-446)),42,F if k%2 else I,5,47)
            for k in range(4):
                ball((x+104*k-102,-357,42),(114,71,51),F,6,3)
            pipe((x,0,618),115,159,I,9,64)
            pipe((x,0,706),86,44,C,9,112)
            pipe((x,0,762),52,69,S,7,52)
            pipe((x,0,814),98,47,D,9,34)
    if n==2:
        slab((0,0,-27),696,631,107,G,15,9,.77)
        slab((-43,0,26),461,399,133,B,14,62,.83)
        for k,t in enumerate(spokes(3)):
            palm(polar(232,t,108),288+k*74,t,False)
        for i,t in enumerate(spokes(9)):
            slab(polar(468,t,23),97,102,136+87*cos(t*2),M,6,39,.43)
    if n==3:
        # Wind-carved broad face and steeper slip face.
        for rise,rz,c in ((514,0,B),(238,-234,A)):
            rows=[]
            for j in range(14):
                x=(j/13.-.5)*1441
                y=117*cos(j*.67)+rz
                h=(.64+.31*sin(j*.37+.41))*rise
                profile=((-462,-16),(-247,h*.38),(-118,h*.83),(0,h),(68,h*.56),(179,-13))
                for p,z in profile:rows.append((x,y+p,z))
            # The cross section runs clockwise around +X. Reverse the
            # shell so the crest receives light on the visible side.
            # Join the two concave toes before closing the peak. A
            # simple fan would extend beyond the slope at either end.
            cap=((0,1,5),(1,4,5),(1,2,4),(2,3,4))
            geo.extrusion(rows,14,6,c,flip=True,cap=cap)
        for i,t in enumerate(spokes(6)):
            slab(polar(323,t,-9),89,127,231+153*cos(t*4),A if i%3 else M,5,72,.47)
    if n==4:
        cube((0,0,337),(165,1418,672),M)
        for k in (-1,1):
            cube((0,689*k,466),(182,111,918),G)
            cube((0,0,633),(196,1330,64),C)
        for k in range(21):
            cube((87,k*57-570,371),(21,42,132+(k%7)*47),S if k%3 else I)
    if n==5:
        slab((0,0,-31),676,553,477,M,14,117,.63)
        slab((0,0,321),552,445,226,B,14,-21,.71)
        for i,t in enumerate(spokes(8)):
            slab(polar(462,t,-47),185,208,302+58*sin(t*3),D if i%2 else M,6,-51,.66)
        for i,t in enumerate(spokes(7)):
            pine(polar(276,t,491),304+144*sin(t*3),t,False)

def main():
    for n,landmark in enumerate((caldera,wheel,island,sundial,trophy,hills)):
        for kind in range(2):
            begin(n,('landmark','grove')[kind])
            base(n,kind==0)
            landmark(kind==0)
            finish(n,kind)
        if n!=4:
            begin(n,'coast');horizon(n);finish(n,2)
    print(geo.totals,sum(geo.totals.values()))
    if geo.bpy:
        geo.bpy.ops.wm.save_as_mainfile(filepath=str(geo.root/'Art/Wildcoast.blend'))
if __name__=='__main__':main()

