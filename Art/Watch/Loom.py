"""Distinct heraldry. Thread, chips, and sheltering wings repeat at three scales."""
from Builder import *

def emblem(d,c,r,front=S):
    def xy(y,z,k=0.):return add(c,(k*r,y*r,z*r))
    def path(points,w,co,h=0.):stroke([xy(y,z,h)for y,z in points],w*r,co)
    if d==0:
        # Three curling blades on a turquoise enamel millstone.
        for a in spokes(3,.15):
            p=[add(c,radial(r*q,a+t,.04*r))for q,t in ((.13,-.35),(.48,-.19),(.82,.12),(.52,.91),(.42,.28))]
            stroke(p,.056*r,front)
            beam(p[1],p[3],.094*r,F,5,.014*r)
        beam(xy(0,0,-.08),xy(0,0,.075),.19*r,G,8)
        beam(xy(0,0,0),xy(0,0,.117),.11*r,front,7)
    elif d==1:
        path([(-.63,-.24),(-.45,-.03),(-.32,.48),(0,.67),(.32,.48),(.45,-.03),(.63,-.24),(-.63,-.24)],.054,front)
        path([(-.3,-.48),(0,-.69),(.3,-.48)],.065,G)
        path([(0,.33),(.15,.1),(0,-.09),(-.15,.1),(0,.33)],.056,F,.09)
    else:
        path([(0,-.69),(-.14,.22),(0,.7),(.14,.22),(0,-.69)],.056,front)
        for i in [-1,1]:
            path([(.24*i,-.47),(.66*i,-.16),(.8*i,.48),(.32*i,.19)],.054,G)
            path([(.28*i,-.18),(.48*i,-.07),(.55*i,.11)],.048,front)
def gong(c,r,width,col,n=24):
    hoop(c,r,width,width*.8,col,n,(0,1,0),(0,0,1))
def cabochon(c,r,depth,co,n=12):
    beam(add(c,(-depth*.5,0,0)),add(c,(depth*.5,0,0)),r,co,n)
def shape(points,low,high,col):
    # closed CCW plan
    area=sum(x*p[1]-p[0]*y for (x,y),p in zip(points,points[1:]+points[:1]))
    if area<0:points=list(reversed(points))
    extrusion([(x,y,z) for z in (low,high)for x,y in points],2,len(points),col)
def brassbox(x,y,z,w,l,h,b,col):
    q=[]
    for i,j in [(1,1),(-1,1),(-1,-1),(1,-1)]:
        if i*j>0:q.extend([(x+i*w*.5,y+j*(l*.5-b)),(x+i*(w*.5-b),y+j*l*.5)])
        else:q.extend([(x+i*(w*.5-b),y+j*l*.5),(x+i*w*.5,y+j*(l*.5-b))])
    shape(q,z-h*.5,z+h*.5,col)
def band(c,x,y,z,col):
    for s in (-1,1):
        cube(add(c,(s*(x*.5+1),0,0)),(4.5,y,z),col)
def halo(y,z,x=0.):
    return (x,y,z)
def lozenge(c,l,w,h,co,yaw=0.):
    shape([add2(c,tr(x,yaw))for x in [(l*.5,0,0),(0,w*.5,0),(-l*.5,0,0),(0,-w*.5,0)]],c[2]-h*.5,c[2]+h*.5,co)
def add2(a,b):return (a[0]+b[0],a[1]+b[1])
def rung(x,y,z,d):
    if d==0:
        beam((x-29,y,z),(x+29,y,z),7,A,6)
        cube((x,y,z+14),(30,27,18),I)
    elif d==1:
        ball((x,y,z),(21,22,18),F,6,3)
    else:
        brassbox(x,y,z,54,38,17,8,G)

