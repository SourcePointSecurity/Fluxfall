"""Blender readback test and independent swept-motion plate clearance."""
from math import sin,cos,radians
from pathlib import Path
import bpy
from mathutils import Vector,Matrix
from mathutils.bvhtree import BVHTree
root=Path(__file__).resolve().parents[2]
samples=0
for o in bpy.data.objects:
    if not o.type=='MESH':continue
    triangles=(root/'Content/Models'/(o.name+'.tri')).read_text('ascii').splitlines()
    assert len(triangles)==len(o.data.polygons),o.name
    for line,p in zip(triangles,o.data.polygons):
        trip=list(map(float,line.split()[3:]))
        close=max(abs(a-b)for a,b in zip(trip,(x for k in reversed(p.vertices) for x in o.data.vertices[k].co)))
        assert close<.00061,(o.name,close)
        samples+=1
assert len(bpy.data.objects)==180
print('Readback',len(bpy.data.objects),samples,'faces',flush=True)
def mesh(name):
    o=bpy.data.objects['watch_'+style+'_'+name];m=o.data
    return [v.co.copy()*o.scale.x for v in m.vertices], [tuple(p.vertices) for p in m.polygons]
def build(pair,rot=Matrix.Identity(3),shift=(0,0,0)):
    return BVHTree.FromPolygons([rot@v+Vector(shift)for v in pair[0]],pair[1],all_triangles=True)
errors=0
import math,collections
for d,style in enumerate(['mill','jade','brass']):
    pylon,axle,crown,drop,bearing,frame,lever,signal,banner,pad,brace=[mesh(k) for k in ('pylon','axle','crown','drop','bearing','frame','lever','signal','banner','pad','brace')]
    A=build(pylon); wheel=build(axle,shift=(428,0,1620))
    body=build(frame);light=build(signal,shift=(69,0,314))
    base=build(pad)
    alerts=collections.Counter()
    radii={}
    for i in range(180):
        a=math.tau*i/180
        w=.5-.5*math.cos(a)
        ease=w*w*(3-2*w)
        degrees=(i*2.,9*sin(a),-18+36*ease)[d]
        h=1178.-(152*w,882*ease,768*ease)[d]
        R=Matrix.Rotation(radians(degrees),3,'X')
        ring=build(crown,R,(580,0,1620))
        weight=build(drop,shift=(1003,0,h))
        pivot=build(bearing,Matrix.Rotation(-1.6*a,3,'X'),(672,0,1620))
        knob=build(lever,Matrix.Rotation(radians(76*sin(a)),3,'X'),(0,0,663))
        field=build(brace,shift=(0,0,4.7+w*3.7))
        for left,right,key,asset in [(A,ring,'hull/gear',crown),(A,weight,'runner/guide',drop),(A,pivot,'hull/pilot',bearing),(wheel,ring,'axle/gear',crown),(ring,pivot,'dial shaft',bearing),(ring,weight,'wheel/hoist',drop),(pivot,weight,'pilot/hoist',drop),(light,knob,'handle/lamp',lever),(body,knob,'semaphore/journal',lever),(base,field,'pad/brace',brace)]:
            hits=left.overlap(right)
            if not hits:continue
            lim=max(math.hypot(asset[0][v].y,asset[0][v].z)for a0,b0 in hits for v in asset[1][b0])
            radii[key]=max(round(lim,2),radii.get(key,0.))
            # Coaxial shafts and cable guides deliberately share their
            # receiving mount. No other penetrations should be present.
            if key in ('runner/guide','semaphore/journal','axle/gear','dial shaft'):continue
            alerts[key]+=1
    print(style,'180 poses',radii,alerts,flush=True)
    errors+=sum(alerts.values())
assert errors==0,errors
print('Watch Blender rig sweep PASS')

# Structural collision test at placement in each world in addition to local
# shaft testing. Check unrelated meshes and moving cabins for interpenetration.
import csv
from functools import lru_cache
def orient(p,y,r):
    return Matrix.Rotation(radians(y),3,'Z')@Matrix.Rotation(-radians(p),3,'Y')@Matrix.Rotation(-radians(r),3,'X')
@lru_cache(maxsize=None)
def get(key):
    m=bpy.data.objects[key].data
    return [v.co.copy()for v in m.vertices],[tuple(f.vertices)for f in m.polygons]
def bounds(p):
    return [(min(row),max(row))for row in zip(*p)]
def touches(a,b):
    return all(x0<=y1 and y0<=x1 for (x0,x1),(y0,y1)in zip(a,b))
def raised(a,b):
    return [(x+u,y+v)for (x,y),(u,v)in zip(a,b)]
class Slot:
    cache=None
    def __init__(self,tag,p,s,a):
        pts,self.faces=get('watch_'+style+'_'+tag)
        self.p=Vector(p)
        self.m=orient(*a)
        self.xyz=[Vector((v.x*s[0],v.y*s[1],v.z*s[2]))for v in pts]
        self.at=[self.m@v+self.p for v in self.xyz]
        self.bounds=bounds(self.at)
        self.tag=tag
    def bvh(self):
        if self.cache is None:self.cache=BVHTree.FromPolygons(self.at,self.faces,all_triangles=True)
        return self.cache
    def sample(self,t,index):
        a=math.tau*t
        w=.5-.5*cos(a)
        ease=w*w*(3-2*w)
        r=0.;y=0.
        dev=Vector((0,0,0))
        if self.tag=='crown':r=(a,math.radians(9*sin(a)),math.radians(36*ease-18))[d]
        if self.tag=='drop':
            scale=self.xyz[0].z
            # Infer authored tower scale from this exact socket instance.
            model,faces=get('watch_'+style+'_drop')
            scale=sum(v.length for v in self.xyz)/sum(v.length for v in model)*.5
            dev.z=-(152*w,882*ease,768*ease)[d]*scale
        if self.tag=='screen':dev.z=336*w
        if self.tag=='swarm':
            y=radians(22*sin(a));r=radians(9*cos(a))
            dev=self.m@Vector((0,(4450,707,5920)[d]*sin(a),171*cos(1.7*a)))
        if self.tag=='banner':r=radians((18,7,12)[d]*sin(a))
        if self.tag=='lever':r=radians(76*sin(a))
        m=self.m@orient(0,math.degrees(y),math.degrees(r))
        return [m@v+self.p+dev for v in self.xyz]
moving=('crown','drop','swarm','lever','banner','screen')
mates=dict(crown=('axle','bearing'),drop=('pylon',),lever=('frame',),banner=('building','attic','lamp','gallery'),screen=(),swarm=())
problems=collections.Counter()
examples={}
for d,style in enumerate(['mill','jade','brass']):
    pieces=[]
    for row in csv.reader((root/'Art/Watch/Samples'/f'Site{d}.csv').open()):
        if 'watch_'+style+'_'+row[0] not in bpy.data.objects:continue
        data=list(map(float,row[1:]))
        k=Slot(row[0],data[:3],data[3:6],data[6:9])
        pieces.append(k)
    n=0
    for j,obj in enumerate(pieces):
        if obj.tag not in moving:continue
        possible=[b for b in pieces if b!=obj and b.tag not in mates[obj.tag] and sum(max(0,x0-y1,y0-x1)**2 for (x0,x1),(y0,y1)in zip(obj.bounds,b.bounds))<((6400 if obj.tag=='swarm' else 2850)**2)]
        for i in range(72):
            pts=obj.sample(i/72,j)
            box=bounds(pts);act=None;n+=1
            for panel in possible:
                if not touches(box,panel.bounds):continue
                if act is None:act=BVHTree.FromPolygons(pts,obj.faces,all_triangles=True)
                overlap=act.overlap(panel.bvh())
                if overlap:
                    key=style,obj.tag,panel.tag
                    problems[key]+=1
                    examples[key]=(tuple(round(x)for x in obj.p),tuple(round(x)for x in panel.p))
    print('Motion',style,'placements',len(pieces),'samples',n,flush=True)
for key,num in problems.items():print(key,num,examples[key],flush=True)
assert not problems
print('World motion PASS')
