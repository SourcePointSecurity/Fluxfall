"""Follow the 17 C++ trial marks with bounded acceleration and lag.
Designed to catch corner-cutting and missing end conditions. This sensitivity
test is not a substitute for the real CharacterMovement gamepad course.
"""
import MeasureSite as m
import math,csv
course=[tuple(map(float,r[1:4])) for r in csv.reader((m.root/'Art/Estuary/Route/Site.csv').open()) if r[0]=='route']
assert len(course)==17
def height(i,x,y):
    clip=lambda z:min(512.,max(0.,z*.25))
    if i==3:return clip(y)
    if i==7:return 512.+clip(-512.-x)
    if i==10:return 512.+clip(y)
    if i==11:return clip(y+3072.)
    return course[min(i,16)][2]
def lap(hz,velocity,delay):
    x,y=u,v=0.,0.
    i=0;age=0;start=0;step=1./hz;queue=[(0.,0.)]*delay
    last=m.np.array([0.,0.,14.])
    while i<len(course):
        tx,ty,tz=course[i]
        d=math.hypot(tx-x,ty-y)
        if d<85:
            assert abs(height(i,x,y)-tz)<65.
            i+=1;start=age
            queue.append((0.,0.))
        else:
            assert age-start<18.,(i,x,y,age)
            f=velocity*min(1.,max(.41,d/304.))/d
            queue.append((f*(tx-x),f*(ty-y)))
        ax,ay=queue.pop(0);a,b=ax-u,ay-v
        ratio=min(1.,step*2048/max(math.hypot(a,b),.001))
        u+=ratio*a;v+=ratio*b
        x+=u*step;y+=v*step;z=height(i,x,y)
        if i==17 or math.hypot(x-last[0],y-last[1])>=68.:
            here=m.np.array([x,y,z+14.]);m.check(last,here,42.,192.,f'walk {hz}/{velocity}/{delay} leg {i}')
            last=here
        age+=step
    assert math.hypot(x+500.,y-620.)<137 and age<111.,(hz,velocity,delay,x,y,age)
    return age
times=[lap(h,v,d) for h in [20,30,60,120,240] for v in [380,560,760,890] for d in [0,1,2]]
print(len(times),'timed laps',round(min(times),1),'to',round(max(times),1),'seconds',m.total-3665,'additional sweeps',m.issues,'hits')
assert not m.issues
