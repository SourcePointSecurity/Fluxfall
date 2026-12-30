"""Detail kit for the spring machines. Attach every mark to its moving piece.
Triangles are wound in Blender space. Zephyr reverses them once for Unreal."""
from math import cos,sin,pi
import random
import Zephyr as z
from Zephyr import add,sub,mul,dot,cross,unit,beam,cube,arc,spokes,pipe,polar,D,M,A,I,C,G,L,F,Q
def shape(points,normal,mat):
    if dot(cross(sub(points[1],points[0]),sub(points[2],points[0])),normal)<0:
        points=list(reversed(points))
    start=len(z.pts)
    z.pts.extend(points)
    z.poly(start,list(range(len(points))),mat)
def stamp(c,a,r,d,m,n=10):
    beam(sub(c,mul(a,d*.5)),add(c,mul(a,d*.5)),r,m,n)
def dial(c,s):
    # Brass measure. Glass rim, face, coloured redline, calibrated strokes and pointer.
    axis=(0,s,0)
    def pos(t,r,y):return add(c,(r*cos(t),s*y,r*sin(t)))
    stamp(c,axis,9.8,4.5,D,12)
    stamp(add(c,(0,2.32*s,0)),axis,9.3,1.6,G,12)
    stamp(add(c,(0,3.14*s,0)),axis,7.9,1.12,I,12)
    for k in range(11):
        a=k*pi*.134-pi*.17
        shape([pos(a-.04,5.45,3.85),pos(a+.04,5.45,3.85),pos(a+.04,7.3,3.85),
               pos(a-.04,7.3,3.85)],axis,L if k<3 else D)
    a=.26*pi
    shape([pos(a+1.57,1.31,3.96),pos(a-1.57,1.31,3.96),pos(a,6.42,3.96)],axis,D)
    stamp(add(c,(0,4.02*s,0)),axis,1.65,1.27,L,7)
def jack(j):
    if j==1:
        for s in (-1,1):
            cube((-14,36.45*s,5.8),(18.9,4.64,19.5),M)
            dial((-14,39.5*s,5.8),s)
            # Braided return from the gauge to the fork.
            path=[(-15,39*s,-3),(-12,39*s,-11),(9,39*s,-11),(16,35*s,3)]
            for a,b in zip(path,path[1:]):beam(a,b,1.37,C,6)
            for c in path[1:3]:stamp(c,(0,s,0),2.25,4.6,G,7)
        for s in (-1,1):
            cube((-32.8,s*22,7),(4,5,34),C)
            for a in (-7,20):stamp((-34.6,s*22,a),(1,0,0),2.05,2.22,G,6)
    elif j==2:
        for a in spokes(8,pi/8):
            def p(t,r,x):return (x,r*cos(t),r*sin(t))
            # Overlapping serrated warning brush and a pair of impact nicks.
            shape([p(a-.17,19,44.18),p(a,24,44.18),p(a+.17,19,44.18)],(1,0,0),D)
            shape([p(a-.07,19,44.31),p(a,21.5,44.31),p(a+.07,19,44.31)],(1,0,0),I)
            stamp(p(a,28,40.52),(1,0,0),1.48,1.46,C,6)
        for a in spokes(4):
            y=10.2*cos(a);h=10.2*sin(a)
            beam((46.4,y,h),(49.5,y,h),1.2,M,6)
    elif j==3:
        for s in (-1,1):
            beam((8,s*16,15),(12,s*15,20),1.4,G,5)
            beam((12,s*15,20),(18,s*15,14),1.37,I,5)
            beam((18,s*15,14),(12,s*15,14),1.31,D,5)
def bell(j):
    if j==0:
        for a in spokes(6,pi/6):
            pipe(polar(33,a,10),3.65,3.02,C,6)
            pipe(polar(33,a,12),2.33,2.32,I,6)
    elif j==1:
        for s in (-1,1):
            cube((0,43*s,10),(11,5.52,20),L)
            c=(0,47*s,10)
            stamp(c,(0,s,0),7.08,2.4,G,8)
            stamp(add(c,(0,1.33*s,0)),(0,s,0),6.1,1.57,D,8)
            for sign in (-1,1):
                shape([add(c,(x,2.3*s,h)) for x,h in [(0,0),(2.5,1.46*sign),(0,5.13*sign),(-2.5,1.46*sign)]],(0,s,0),I)
    elif j==2:
        # The inward marks leave the cyan bands unobscured.
        for a in spokes(8):
            u=polar(1,a,0)
            axis=polar(1,a+pi*.5,0)
            c=polar(23.1,a,-11)
            stamp(c,u,3.75,3.7,C,6)
            stamp(add(c,mul(u,2.15)),u,2.78,1.16,D,6)
            def v(x,z0):
                return add(c,add(mul(u,2.81),add(mul(axis,x),(0,0,z0))))
            shape([v(-1.96,.73),v(1.96,.73),v(0,-1.62)],u,I)
def reel(j):
    if j==1:
        for s in (-1,1):
            cube((0,35*s,-21),(21,4.5,12),D)
            for k in (-1,1):
                shape([(x*k,37.42*s,h) for x,h in [(2,-25),(9,-21),(2,-17)]],(0,s,0),I)
            cube((0,37.62*s,-21),(2,1,9),G)
    elif j==2:
        for s in (-1,1):
            for a in spokes(8,pi/8):
                def pos(w,r,dy):return (cos(w)*r,dy*s,sin(w)*r)
                shape([pos(a-.08,37,24.2),pos(a+.01,33,24.2),pos(a+.09,37,24.2)],(0,s,0),I)
                shape([pos(a,31.4,24.23),pos(a+.11,36.4,24.23),pos(a+.07,31.4,24.23)],(0,s,0),D)
    elif j==3:
        for s in (-1,1):
            for x in (-1,1):
                beam((10*x,24*s,-3),(11*x,24*s,5),2.14,C,6)
                pipe((11*x,24*s,6),2.58,2.6,G,6)
def wear(k,j):
    # Paired primer and bare-metal strips offset along the local surface normal.
    rng=random.Random(311*k+j*197)
    surface=[]
    for face,col in zip(z.faces,z.groups):
        if col not in (A,C,M,G,L):continue
        a,b,c=[z.pts[t] for t in face]
        norm=cross(sub(b,a),sub(c,a));area=dot(norm,norm)
        if area<14:continue
        n=unit(norm)
        if n[2]<-.65:continue
        priority=area**.25*(.62+.38*n[2])*rng.uniform(.4,1.5)
        surface.append((priority,a,b,c,n))
    for _,a,b,c,n in sorted(surface,reverse=True)[:(23,14,10)[k]]:
        def v(x,y,d):return add(a,add(mul(n,d),add(mul(sub(b,a),x),mul(sub(c,a),y))))
        cut=rng.uniform(.11,.31)
        shape([v(.09,cut,.1),v(.72,.06,.1),v(.19,cut+.09,.1)],n,D)
        shape([v(.12,cut+.05,.15),v(.61,.091,.15),v(.18,cut+.129,.15)],n,I)
        shape([v(.13,cut+.175,.13),v(.29,cut+.141,.13),v(.18,cut+.229,.13)],n,I)
def finish(k,j):
    (jack,bell,reel)[k](j)
    wear(k,j)

