"""Reference solid silhouettes and component contacts for the insertion kit.
Translated from Arena.cpp Signature, Gateway, Floor and Runway. No gameplay data writes."""
import math
from Horizon import *
def ice_heights(seed=757,wave=1):
    # Two initial parcel draws and two sets of random shard heights.
    s=(seed+wave*7919)&0xffffffff
    v=[]
    for j in range(12):
        s=(s*196314165+907633515)&0xffffffff
        v.append(131+((s>>9)*144>>23))
    return v[2:7],v[7:]
def aligned(i,H=715,heights=None,slant=1,fitted=True):
    part('_body')
    if i==0:
        hub(iron,(0,0,202),114,404,32,Z)
        for z in [26.,104.,349.,403.]:hub(steel,(0,0,z),129,37,32,Z)
        for z in [139.,315.]:hub(lamp,(0,0,z),115,13,32,Z)
        for s in sides:
            box(enamel,s*107,0,203,23,87,274)
            box(gold,0,s*102,203,86,23,307)
            box(iron,0,s*102,421,138,39,76)
            tilt_last((0,s*102,421),s*24,0,0)
        hub(pulse,(0,0,425),57.5,24,24,Z)
    elif i==1:
        hub(tar,(0,0,133),103,266,32,Z)
        for k in range(7):
            hub(steel,(0,0,46+k*28),107.5,23,32,Z)
            hub(lamp,(0,0,35+k*28),105,9,32,Z)
        for x in sides:
            for y in sides: box(iron,x*74,y*74,134,29,29,260)
        for z in [14.,247.]:hub(iron,(0,0,z),118,31,32,Z)
        hub(lamp,(0,0,263),82.5,9,32,Z)
        hub(steel,(0,0,270),49,28,20,Z)
    elif i==2:
        box(steel,0,0,65,158,313,130)
        if not heights:heights=ice_heights()[int(slant>0)]
        for k in range(-2,3):
            h=heights[k+2]
            ice=((k*3,h*.44,2.5,9,3,enamel,62,76),(-22,h*.32,-3,6,2.5,edge,62,54)) if fitted else ((k*8,h*.44,5,15,7,enamel,78,130),(-48,h*.32,-6,-9,6,edge,72,83))
            for x,z,p,y,r,m,w,d in ice:
                c=x,k*(46 if fitted else 55)*slant,z
                box(m,*c,d,w,h if x not in (-48,-22) else h*.67)
                tilt_ice(c,p*k*slant,r*k,-y*k*slant)
    else:
        box(iron,0,0,151,136,218,302)
        box(tar,0,0,280,159,248,52)
        box(lamp,0,0,277,162,251,9)
        for s in sides:
            box(ink,s*69,0,172,9,184,130)
            for k in range(4):box(lamp if k else pulse,s*75,-18*slant,129+25*k,5,80,5)
            box(trim,0,s*112,174,64,9,161)
            box(lamp,0,s*118,174,12,6,134)
        box(iron,0,0,24,146,234,41)
    part('_gate')
    box(ink,0,0,H*.5,171,165,H)
    box(steel,0,0,77,190,182,154)
    box(steel,0,0,H-72,192,202,118)
    box(trim,0,0,H-19,204,213,24)
    box(iron,105,159,H-74,39,321,29)
    for j in range(3):box(trim,105,210,H-98-j*48,7,176,50)
    for k in sides:
        box(tar,k*91,0,H*.51,15,111,H*.59)
        box(lamp,k*103,0,H*.51,11,23,H*.48)
        for j in range(3):
            a=k*98,-43+j*39,87
            box(trim,*a,17,16,64);tilt_last(a,0,-18*slant,0)
    box(steel,0,-56,H+92,152,406,71);tilt_last((0,-56,H+92),-29,0,0)
    box(pulse,86,-56,H+92,12,313,18);tilt_last((86,-56,H+92),-29,0,0)
    part('_hearth')
    box(iron,0,0,54,159,156,108)
    box(steel,0,0,104,166,167,13)
    box(trim,0,0,65,162,159,14)
    return [models[k]for k in ('_body','_gate','_hearth')]
def tilt_ice(c,rx,ry,rz):
    label,m,vv,ff=list(models.values())[-1][-1]
    for j,v in enumerate(vv):
        p=sub(v,c)
        for n,t in ((1,ry),(0,rx),(2,rz)):p=rot(p,n,radians(t))
        vv[j]=add(p,c)
def tilt_last(c,rx,ry,rz):
    label,m,vv,ff=list(models.values())[-1][-1]
    for j,v in enumerate(vv):
        p=sub(v,c)
        for n,t in enumerate((rx,ry,rz)):p=rot(p,n,radians(t))
        vv[j]=add(p,c)
def donor(i,p):
    # Permanent opaque structural volumes only. Keep the full faces of
    # rotating, slanted, luminous or seed-dependent detail in the export.
    if p=='shoe':
        if i in (0,1):
            r,h=[(113.,404.),(102.,266.)][i]
            return lambda x,y,z:x*x+y*y<=r*r and 0<=z<=h
        w,d,h=[(79,156.5,130),(68,109,302)][i-2]
        return lambda x,y,z:abs(x)<w and abs(y)<d and 0<=z<=h
    if p=='gate':return lambda x,y,z:abs(x)<85.5 and abs(y)<82.5 and 0<=z<=715
    if p=='hearth':return lambda x,y,z:abs(x)<79.5 and abs(y)<78 and 0<=z<=108
    return lambda x,y,z:False
def convex(src):
    # Use only verified convex volumes. A torus, blade ring or crown with
    # a cutout must not erase geometry the player could still see through it.
    blockers=[]
    for _,__,v,faces in src:
        if len(faces)<5:continue
        planes=[]
        for f in faces:
            a,b,c=[v[i]for i in f[:3]]
            n=unit(cross(sub(b,a),sub(c,a)))
            e=dot(a,n)
            if any(dot(z,n)>e+1.e-5 for z in v):break
            if not any(abs(d-e)<.0001 and dot(m,n)>.9999 for m,d in planes):
                planes.append((n,e))
        else:
            blockers.append((tuple((min(u),max(u))for u in zip(*v)),planes))
    return blockers
def exposed(i,p):
    hidden=donor(i,p)
    prims=models[index(i,p)]
    blockers=convex(prims)
    for m,a,b,c in gameparts(prims):
        if all(hidden(*v) for v in (a,b,c)):continue
        (x,y,z)=zip(a,b,c)
        mi,mx=min(x),max(x);mj,nj=min(y),max(y);mk,nk=min(z),max(z)
        for ((x0,x1),(y0,y1),(z0,z1)),planes in blockers:
            if x0>=mi or x1<=mx or y0>=mj or y1<=nj or z0>=mk or z1<=nk:continue
            if all(max(dot(n,a),dot(n,b),dot(n,c))<d-.0001 for n,d in planes):break
        else:yield m,a,b,c
