"""Passages, original modular sockets for EKit in PassageWorks.h.
All dimensions cm, X outward (or moving direction), Y across, Z up.
"""
from Builder import *
import random
import Builder
def offset(p,x=0,y=0,z=0):return (p[0]+x,p[1]+y,p[2]+z)
def open_set(d,name,sub=0):
    setup(2*d+sub,('rise','dig','rain')[d]+'_'+name)
def done():
    i=len(catalog)
    write(((i%8-3.5)*2240.,(i//8-8.5)*2300.,0.))
def disc(p,r,d,col,n=12):
    beam(offset(p,-.5*d),offset(p,.5*d),r,col,n)
def bezel(p,r,w,d,col,n=24):
    hoop(p,r,w,d,col,n,(0,1,0),(0,0,1))
def contour(p,rows,n,col,turn=0.,yaw=0.):
    v=[]
    for i,(x,y,z,w,l) in enumerate(rows):
        for t in spokes(n,yaw+turn*i):v.append(offset(p,x+w*cos(t),y+l*sin(t),z))
    extrusion(v,len(rows),n,col)
def cornice(p,w,l,z,h,a,b,col):
    # Slab with canted trapezoid edges.
    vals=[offset(p,i*W,j*L,k) for W,L,k in [(w*.5,l*.5,z),(a*.5,b*.5,z+h)] for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]]
    extrusion(vals,2,4,col)
def eave(p,dx,dy,dz,cap,co,rise=0.):
    # Ridge along X with sprung corners, useful for carved rooftops.
    x,y,z=p
    for s in [-1,1]:
        row=[]
        for i in range(10):
            a=-1.+2*i/9
            for v,k in [(s,1),(-s,1),(-s,-1),(s,-1)]:
                t=(v+1.)*.5
                row.append((x+dx*a,y+s*dy*(.035+.965*t),
                            z+rise*abs(a)**3*t+dz*(1.-t)+cap*k))
        extrusion(row,10,4,co)
def triangular(points,thickness,col):
    beam1,beam2,beam3=points
    n=unit(cross(sub(beam2,beam1),sub(beam3,beam1)))
    extrusion([add(v,mul(n,sg*thickness*.5))for sg in [-1,1]for v in points],2,3,col)
def radial_rays(c,r,n,co,u=.3,depth=8.,t=.0):
    for a in spokes(n,t):
        s=add(c,radial(r*u,a))
        e=add(c,radial(r,a))
        beam(s,e,depth,co,5)
def stroke2(c,line,w,col,n=5):
    stroke([offset(c,0,y,z)for y,z in line],w,col,n)
def jewel(p,h,y,z,col):
    ring=[offset(p,x*h,w*y*cos(a),w*z*sin(a))
        for x,w in [(-.4,.4),(0.,1.),(.45,.79),(1.,.13)] for a in spokes(6)]
    extrusion(ring,4,6,col)
def logo(d,c,r,color,trim=G):
    # Alpine crocus / folded eclipse / crane fish.
    def path(points,width,col=color):stroke2(c,[(x*r,z*r) for x,z in points],width*r,col,6)
    move=lambda x,y,z:offset(c,x*r,y*r,z*r)
    if d==0:
        for a in spokes(6,pi/6):
            points=[(h*cos(a+k),h*sin(a+k))for h,k in [(.15,0),(.54,.31),(.95,0),(.54,-.31),(.15,0)]]
            path(points,.052)
        disc(move(.04,0,0),.19*r,.15*r,trim,9)
    if d==1:
        path([(-1,-.5),(0,.89),(1,-.5),(-1,-.5)],.06)
        path([(-.62,.38),(0,-.89),(.62,.38)],.034)
        disc(move(.02,0,.03),.24*r,.18*r,trim,12)
    if d==2:
        path([(-.94,.03),(-.56,.4),(-.071,.47),(.34,.16),(.74,-.29),(.94,-.58),(.41,-.45),(.33,-.13),(.63,.24),(.93,.54),(.37,.36),(.31,.06),(-.13,-.41),(-.57,-.34),(-.94,.03)],.049)
        disc(move(.13,-.5,.1),.083*r,.125*r,trim,10)
        path([(-.36,-.09),(-.1,.22)],.042,trim)
def gridframe(p,w,h,border,col,x=8.):
    for i in (-1,1):
        cube(offset(p,0,i*w*.5,0),(x,border,h+border),col)
        cube(offset(p,0,0,i*h*.5),(x,w-border,border),col)
def rail_set(d):
    peak=d==0;dig=d==1
    open_set(d,'rail')
    if peak:
        cube((0,0,18),(255,44,35),M)
        for x in [-100,-50,0,50,100]:
            beam((x,-2,16),(x,0,101),8,M,5,12)
        cube((0,0,106),(255,47,16),I)
    elif dig:
        cornice((0,0,0),254,66,0,85,242,43,A)
        cube((0,0,88),(255,58,19),I)
        for i in [-1,0,1]:
            cube((68*i,0,42),(33,63,26),L)
    else:
        cube((0,0,12),(254,52,23),D)
        for x in [-112,31,112]:cube((x,0,57),(10,24,83),M)
        for z in [53,94,105]:cube((0,0,z),(255,27,9),F if z==94 else D)
    done()
    open_set(d,'post')
    if dig:
        cornice((0,0,0),65,65,0,131,48,48,A)
        cube((0,0,123),(75,75,21),G)
        cube((0,0,149),(45,45,38),L,pi/4)
    else:
        pipe((0,0,64),26,128,M,7,17)
        for z,r,h,co in [(17,29,24,D),(94,22,12,G),(124,26,16,C),(136,17,13,S)]:pipe((0,0,z),r,h,co,7)
    done()
    open_set(d,'tread')
    for y in (-376,-332,332,376):
        cube((0,y,0),(243,17,2.2),A if dig else M)
    for t in [-86,0,86]:
        cube((t,0,.28),(9,812,2.1),A if not peak else I)
    done()
    open_set(d,'arrow')
    for i in (-1,1):
        beam((-74,201*i,0),(63,0,0),6,S,4)
        beam((-108,162*i,0),(9,0,0),7,F if not dig else G,4)
    done()
    open_set(d,'tile')
    # A few very thin battens, grout lines or drainage joints.
    for i in range(4):
        At=-485+i*250.
        if peak:cube((At,0,0),(9,973,1.3),A if i%2 else M)
        elif dig:cube((0,At,0),(968,5,1.2),A if i==0 else M)
        else:cube((At,424,0),(14,133,1.4),D)
    if d==2:
        cube((0,397,.3),(1018,8,1.),M)
        cube((0,-384,.37),(1017,7,1.1),A)
    if dig:cube((380,0,.39),(6,1021,1.34),M)
    done()
    open_set(d,'runner')
    if peak:
        for i in range(8):
            cube((i*99-347,0,.06*cos(i)),(97,690,1.64),A if i%3 else M)
        for s in [-1,1]:
            for x in [-290,0,290]:pipe((x,s*310,1.2),7,1.6,G,6)
    elif dig:
        cube((0,0,0),(791,684,1),C)
        for j in [-1,1]:
            cube((0,j*303,1),(788,17,1.1),G)
            for i in range(6):cube((136*i-338,j*226,1.3),(59,59,1.2),I if i%2 else L,pi/4)
        cube((0,0,1),(198,198,1.3),A,pi/4)
        cube((0,0,2),(149,149,1.4),L,pi/4)
        pipe((0,0,2.8),44,1.3,G,10)
    else:
        for i in (-1,1):
            cube((0,i*262,0),(790,126,1.4),D)
            for j in range(5):cube((j*155-303,i*269,1),(92,18,1.4),F if j%3 else B)
        cube((0,0,.4),(424,15,1.8),I)
    done()
    open_set(d,'trace')
    cube((0,0,0),(739,18,1.54),G if d!=2 else F)
    for i in [-1,1]:
        cube((311*i,0,.67),(82,49,1.34),D)
        cube((295*i,0,1.41),(22,32,1.17),I)
    done()
    open_set(d,'edge')
    n=[14,6,12][d]
    hoop((0,0,0),205,13,2,A,n)
    hoop((0,0,.14),189,11,2.1,G,n)
    for a in spokes(n):
        cube(polar(174,a,.3),(13,19,2.1),F if d==2 else I,a)
    done()
