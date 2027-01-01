"""Build or check the shore wildlife as twelve independent joint meshes.

Blender 5.3 --background --factory-startup --python-exit-code 1 --python
Art/Tidepool.py -- --write . Omit --write for a byte comparison.
Coordinates in cm. The first piece is the parent for the two sides and tail.
"""
from math import pi,tau,sin,cos
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Lagoon import V,W,X,Y,O,panel,paint,drum,stone,ray,save,RECORDS,WRITE,bpy,scene,HOME

brass="ECA843"
ink="11202C"
dark="153448"
cream="FFE8B6"
chalk="FFF5DA"
cyan="7DEBEF"
fire="F55E3B"
berry="852649"
storm="204764"
jade="168177"
ice="15AEB5"
cobalt="203C7E"
sky="60C4C7"

def tube(a,b,r,R,dye,n=7):
    axis=(b-a).normalized()
    u=axis.cross(Y if abs(axis.y)<.87 else X).normalized()
    v=axis.cross(u)
    for j in range(n):
        def p(i):
            t=i*tau/n
            return u*cos(t)+v*sin(t)
        panel(dye,a+r*p(j),a+r*p(j+1),b+R*p(j+1),b+R*p(j))
        paint(dye,a,a+r*p(j+1),a+r*p(j))
        paint(dye,b,b+R*p(j),b+R*p(j+1))

def chine(items,colors,n=12):
    """Continuous elliptical sections along X. Colors may change across the keel."""
    before=None
    for j,(x,width,depth,z) in enumerate(items):
        ring=[V((x,width*cos(k*tau/n),z+depth*sin(k*tau/n))) for k in range(n)]
        m=V((x,0,z))
        if not j or j==len(items)-1:
            for k in range(n):
                a,b=ring[k-1],ring[k]
                paint(colors[j][0],m,a if j else b,b if j else a)
        if before:
            for k in range(n):
                dye=colors[j][int(k>n//2 or k==0)]
                panel(dye,before[k-1],before[k],ring[k],ring[k-1])
        before=ring

def optics(p,s,r=1.):
    tube(p,p+Y*(s*1.37*r),2.32*r,2.18*r,brass,9)
    tube(p+Y*(s*1.37*r),p+Y*(s*1.73*r),1.82*r,1.71*r,ink,9)
    tube(p+Y*(s*1.76*r),p+Y*(s*2.02*r),1.05*r,.73*r,cyan,8)

def pin(p,s):
    tube(p,p+Y*s*3.2,1.71,1.88,ink)
    tube(p+Y*s*3.18,p+Y*s*3.6,1.49,1.38,brass)

def wing(tips,origin,inks,camber=.15):
    # Segmented leaves meet along a common leading spar.
    for i,(a,b) in enumerate(zip(tips,tips[1:])):
        seam=origin+(a-origin)*.57+W*camber
        next_seam=origin+(b-origin)*.57+W*camber
        paint(inks[i%len(inks)],origin,seam,next_seam,True)
        panel(inks[(i+1)%len(inks)],a,b,next_seam,seam,True)
    tube(origin,tips[0],.81,.21,brass,5)

def body(kind):
    if kind==0:
        chine([(-16,1.61,2.21,0),(-12,2.8,3.42,0),(-8,4.14,6.3,0),(-4,5.71,6.5,0),
             (2,5.72,7.36,0),(4.2,5.93,7.12,0),(5,5.85,6.7,0),(9,5.45,6.28,0),
             (15,3.25,3.43,0),(17.6,1.08,.82,.21)],
            [(ink,ink),(brass,brass),(jade,sky),(ice,cyan),(cobalt,cream),(ink,ink),
             (brass,brass),(dark,cream),(ice,cream),(brass,fire)])
        wing([V((4,0,7)),V((.2,0,14)),V((-10,0,11)),V((-7,0,5))],V((1,0,5)),
             [ink,brass,fire],1.1)
        for s in (-1,1):
            optics(V((10.3,s*4.28,1.98)),s,.84)
            pin(V((-.2,4.2*s,.4)),s)
            for i in range(3):
                p=V((-8.+2.6*i,(4.36+i*.7)*s,2.))
                tube(p,p-X*.95-W*3,.42,.28,cyan if i==1 else brass,5)
    if kind==1:
        drum(O,[(-3.6,6,9,O,dark),(-1,9.,11.8,O,ink),(.81,9.1,11.,O,brass),(3.,8.,9.,O,fire)],12)
        # A fluted shell grows around the back of the courier.
        for i in range(28):
            def arc(j,k):
                t=j/28.;a=1.24+9.46*t;b=tau*k/9.
                center=V((-1.-4*t,-4+7*t,6))
                normal=X*cos(a)+W*sin(a)
                return center+normal*(1.+5.13*t)+(.62+t*3.75)*(normal*cos(b)+Y*sin(b))
            for k in range(9):
                stripe=[fire,fire,berry,brass,cream,fire,fire][i%7]
                panel(stripe,arc(i,k),arc(i+1,k),arc(i+1,k+1),arc(i,k+1),True)
        for s in (-1,1):
            p=V((7.1,s*5.,.3));b=p+V((3.5,s*1.,6.1))
            tube(p,b,1.23,.72,ink,5)
            optics(b,s,.88)
            pin(V((4.1,s*7,.4)),s)
    if kind==2:
        chine([(-12.,1.,1.52,0),(-8.,3.2,3.3,.2),(-1,4.45,5.,1.),(4.,4.7,5.45,1.7),
           (7.8,2.7,4.8,2.8),(10.,1.8,1.4,3.2)],
           [(ink,ink),(cobalt,cream),(ice,fire),(storm,fire),(jade,chalk),(brass,brass)])
        drum(V((7,0,6.8)),[(-3.7,4.8,4.5,O,cream),(-2.1,6.25,5.2,O,cream),
             (.88,6.,5.53,O,ink),(3.1,5.1,4.4,-X,ice),(4.81,3.54,3.3,-X*2,cobalt)],10)
        tube(V((10,0,6.41)),V((24,0,5.1)),2.4,.19,brass)
        tube(V((11,0,7.1)),V((25,0,5.4)),1.65,.1,ink)
        for s in (-1,1):
            optics(V((9,s*4.5,6.7)),s,.61)
            pin(V((2.,s*3.,1.9)),s)
            for j in range(3):
                p=V((2.,s*j*1.34,9.27))
                tube(p,p-X*(9.-2*j)+W*2.4,1.22,.11,[cyan,ice,cobalt][j],5)

def arm(kind,s):
    if kind==0:
        p=V((0,s*6,.4))
        wing([p+V((2.,s*14,1.5)),p+V((-3.,s*20,2.1)),p+V((-8.,s*18,2.1)),
            p+V((-11.,s*16.,1.2)),p+V((-14.,s*13,1.)),p+V((-14.,s*6.,1.))],p,
             [dark,ice,cream,brass,ice],2.)
    if kind==1:
        p=V((4.,s*9.,.4));q=V((10.,s*16.,-1.72));r=V((14.,s*15.,1.32))
        tube(p,q,1.7,2.35,berry)
        tube(q,r,1.91,2.81,brass)
        tube(r,r+X*5,3.95,2.,fire,8)
        for k in (-1,1):
            tube(r+X*1.1+Y*(s*k*2.67),r+X*8.8+Y*(s*k*2.12),1.7,.28,cream)
    if kind==2:
        p=V((1.,s*4.,2.2))
        seam=V((-4.,s*17.,4.6))
        tube(p,seam,1.76,1.38,storm)
        wing([seam,p-X*14.+Y*11*s,p-X*14.+Y*8*s,p-X*13.+Y*4*s,p-X*6.],p,
             [cobalt,storm,ice,brass],1.6)
        for j in range(7):
            h=V((-4.-j*1.14,(15.-.46*j)*s,4.3))
            tip=V((-8.-j*2.,(36.-j*2.1)*s,1.34+j*.3))
            wing([tip+X*1.1,tip-X*.96,tip-X*1.2-Y*s*3],h,
                 [dark,ice,cream] if j==1 else [storm,cobalt,ice],.84)

def aft(kind):
    if kind==0:
        p=V((-14.,0,0))
        for s in (-1,1):
            wing([p-X*11+W*s*11,p-X*11.6+W*s*7,p-X*10+W*s*3,p-X*7],p,[fire,brass,cream],.3)
        tube(p+X,p-X*4,1.8,1.66,ink)
    if kind==1:
        for s in (-1,1):
            for i in range(4):
                p=V((4.-3.4*i,s*7.,-1.))
                k=V((3.-5.*i,s*(13.8-i*.27),1.21))
                toe=k+V((1.2-1.4*i,s*3.51,-6.8))
                tube(p,k,1.03,.96,fire,5)
                tube(k,toe,.9,.23,ink,5)
    if kind==2:
        p=V((-9.,0,0))
        for i in range(-2,3):
            tip=V((-25+1.45*abs(i),i*3.2,1.81))
            wing([tip+Y*1.7,tip-Y*1.7,tip+X*2.-Y*2.1],p,[ink,cobalt,brass if i==0 else ice])

def exhibit(label,kind,part,root):
    where=V(((kind-1)*69.,0.,0.))
    save(label,where,prefix='pool_')
    obj=bpy.data.objects["pool_"+label]
    if not part:return obj
    hinge=V((0.,(-1 if part==1 else 1)*[6.,9.,4.][kind],0.4))
    if kind==2:hinge+=X+W*1.8
    if kind==1:hinge+=X*4
    if part==3:hinge=-X*[14.,0.,9.][kind]
    # Keep exported vertices in parent space and animate the matching pivots.
    obj.parent=root
    obj.location=hinge
    for v in obj.data.vertices:v.co-=hinge
    obj['Runtime pivot']=list(hinge)
    for frame in range(1,182,4):
        t=tau*(frame-1)/180
        sign=1 if part==2 else -1
        swing=[.32,.24,.74][kind]*sin(6*t)
        obj.rotation_euler=(sign*swing if part!=3 and kind!=1 else 0,
             (.19*sin(6*t) if kind==2 else 0) if part==3 else 0,
             (.52 if kind==0 else .123)*sin(6*t+.6) if part==3 else sign*.24*sin(6*t+.3) if kind==1 else 0)
        obj.keyframe_insert('rotation_euler',frame=frame)
    return obj
scene.name="Gilded shallows"
scene.frame_end=180
scene.render.fps=30
for kind,label in enumerate(['sailfish','courier','kingfisher']):
    body(kind)
    parent=exhibit(label,kind,0,None)
    arm(kind,-1);exhibit(label+'_port',kind,1,parent)
    arm(kind,1);exhibit(label+'_star',kind,2,parent)
    aft(kind);exhibit(label+'_stern',kind,3,parent)
    for frame in range(1,182,4):
        t=tau*(frame-1)/180
        parent.location=(kind*69.-69.,0.,2.1*sin(3*t+kind))
        parent.rotation_euler=(0,.18*sin(3*t),.26*cos(2*t)-1.2)
        parent.keyframe_insert('location',frame=frame)
        parent.keyframe_insert('rotation_euler',frame=frame)
assert len(RECORDS)==12
if WRITE:
    scene.world=bpy.data.worlds.new("Harbor morning")
    scene.world.color=(.098,.206,.313)
    scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.view_settings.exposure=.47
    for name,strength,rot in [("Day",3.6,(.56,-.54,-.19)),("Rim",2.,(-1.04,.41,0))]:
        lamp=bpy.data.lights.new(name,'SUN');lamp.energy=strength;lamp.angle=.25
        obj=bpy.data.objects.new(name,lamp)
        scene.collection.objects.link(obj)
        obj.rotation_euler=rot
    camera=bpy.data.cameras.new("Observer")
    obj=bpy.data.objects.new("Tide pool",camera)
    scene.collection.objects.link(obj)
    obj.location=(46,-133,99)
    obj.rotation_euler=(V((0,0,1))-obj.location).to_track_quat('-Z','Y').to_euler()
    camera.type='ORTHO';camera.ortho_scale=254
    camera.clip_end=1000;scene.camera=obj
    bpy.context.preferences.filepaths.save_version=0
    scene.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(HOME/"Tidepool.blend"),compress=True)
print("TIDEPOOL ART PASS",len(RECORDS),"pieces",sum(n for _,n,_ in RECORDS),"triangles",RECORDS)
