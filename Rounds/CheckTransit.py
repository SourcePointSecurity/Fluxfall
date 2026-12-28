"""Analytic sweep of each track, envelope separation and shield timing. No UE needed."""
from math import pi, sqrt, sin, cos, hypot, atan2
from pathlib import Path

base = Path(__file__).resolve().parent
kits = base.parent / 'Transit' / 'Content' / 'Models'
if not kits.is_dir():
    kits = base.parents[0] / 'Content' / 'Models'
for name, extents in (('engine',(725,205,425)),('wagon',(450,196,380)),('stop',(90,65,285))):
    lines = (kits / ('relay_'+name+'.tri')).read_text().splitlines()
    high = [0,0,0]
    for line in lines:
        data = list(map(float, line.split()))
        for j in range(3,12,3):
            assert data[j+2]>=-.1
            for k in range(3):
                high[k] = max(high[k],abs(data[j+k]))
    assert all(x<=y+.1 for x,y in zip(high,extents))
    print(name,len(lines),high)

def point(s):
    d = s % length
    mult = 1 if d<length*.5 else -1
    t = d if mult==1 else d-length*.5
    x,y = 4000,t
    if run<=t<=run+4000*pi:
        a = (t-run)/4000
        x,y = 4000*cos(a),run+4000*sin(a)
    else:
        if t>run:
            y,x = length*.5-t,-4000
        if line==0:
            x += (1 if x>0 else -1)*590*sin(pi*y/run)**3
    x,y = mult*x,mult*y
    z = (1180,1060,1390,2120)[line]
    if line==2:
        a = 2*pi*d/length
        x,y,z = 4000*cos(a),7920*sin(a),1390+1290*sin(a)**2
    if line==3:
        z += .17*y+.0000055*y*y
    return x,y*sign,z

def pose(s):
    x,y,z = point(s)
    a,b,c = point(s-135)
    e,f,g = point(s+135)
    return x,y,z+29,atan2(f-b,e-a),atan2(g-c,hypot(e-a,f-b))

def obb(p,car):
    # Engine and wagon may pitch on the gradient. Project the complete box
    # to the ground, including the roof offset.
    x,y,z,yaw,pitch = p
    l,w,h = ((725,205,425),(450,196,380))[int(bool(car))]
    dx,dy = cos(yaw),sin(yaw)
    shift = -sin(pitch)*h*.5
    return (x+dx*shift,y+dy*shift),((dx,dy),(-dy,dx)),(l*cos(pitch)+abs(shift),w)

def dot(u,v):
    return u[0]*v[0]+u[1]*v[1]

def gap(a,b):
    delta = (a[0][0]-b[0][0],a[0][1]-b[0][1])
    return max(abs(dot(delta,v))-sum(abs(dot(v,u))*r for c in (a,b) for u,r in zip(c[1],c[2]))
               for v in a[1]+b[1])

def speed(p,q):
    return sqrt(sum((p[i]-q[i])**2 for i in range(3)))

for line in range(4):
    period = (20.,18.,24.,22.)[line]
    run = (4400,3870,4180,4180)[line]
    length = 4*run+8000*pi
    counts = (3,2,1,2)
    spacing = (0,1370,2460)
    min_gap,min_speed,min_height,min_lip,max_speed,min_wall = 10000,10000,10000,10000,0,10000
    for sign in (-1,1):
        for step in range(1800):
            s = step*length/1800.
            loc = pose(s)
            ds = speed(loc,pose(s+.016*length/period))
            min_speed = min(min_speed,ds)
            max_speed = max(max_speed,ds)
            min_height = min(min_height,loc[2])
            cars = [obb(pose(s-t),i) for i,t in enumerate(spacing[:counts[line]])]
            for a,b in zip(cars,cars[1:]):
                min_gap = min(min_gap,gap(a,b))
            if line==0:
                # Curvature check at catenary supports. Project both car ends to the track normal.
                for center,axes,radii in cars[:1]:
                    for end in (-1,1):
                        ux,uy = axes[0]
                        extent = radii[0]*end
                        x,y = center[0]+extent*ux,center[1]+extent*uy
                        near = min(hypot(x-p[0],y-p[1]) for p in (point(s+t*end) for t in range(465,846,14)))
                        min_lip = min(min_lip,508-near-radii[1]-18)
            if line==1:
                # Glass threshold and split platform in the straight covered station.
                for (x,y),_,(r,w) in cars:
                    if abs(y)-r<2750:
                        min_wall = min(min_wall,704-abs(abs(x)-4000)-w)
        for stop in [0,1]:
            at = 5.2+stop*period*.5
            x,y,z = point(length*(at-5.2)/period)
            assert hypot(x-(4000 if stop==0 else -4000),y)<.001
            for hz in [20,30,60,90,120,240]:
                ticks = sum((i/hz-at+1)%period<4.4 for i in range(int(hz*period)))
                assert abs(ticks-4.4*hz)<=1.01
    def report(value):
        return 'n/a' if value==10000 else round(value,2)
    print('line',40+line,'min gap',report(min_gap),'min height',round(min_height,2),
          'step range',round(min_speed,2),round(max_speed,2),'catenary bound',report(min_lip),
          'wall bound',report(min_wall))
    assert min_gap>20 and min_height>970 and min_speed>10 and max_speed<75 and min_lip>8 and min_wall>110
print('PASS 14,400 sampled poses, both directions, all four services')
