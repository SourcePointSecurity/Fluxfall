"""Breakline hard-surface workshop. Blender -b --factory-startup -P Art/Breakline.py"""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from expansion import *
from mathutils import Matrix

# RGB is the stable interface: the game assigns one material per unique swatch.
void=paint('Black oxide','0b1017')
graph=paint('Parkerized','273544')
zinc=paint('Bead blasted','748397')
rim=paint('Bright edge','c8d3dc')
ivory=paint('Porcelain','f0e7ce')
field=paint('Fern','507449')
chart=paint('Hazard yellow','ffc239')
clay=paint('Kiln enamel','dd522b')
bronze=paint('Brass','c48243')
opal=paint('Iridescent','7241de')
ice=paint('Signal cyan','4ce8ff')
heat=paint('Signal vermilion','ff3322')
lagoon=paint('Dockyard','168d94')
plum=paint('Infrared','ff30c7')
steelblue=paint('Blue steel','15354c')
new=[]
rx=Vector((1,0,0))
ry=Vector((0,1,0))
rz=Vector((0,0,1))

def geometry(c,title,vs,faces,bev=0):
    mesh=bpy.data.meshes.new(title)
    mesh.from_pydata(vs,[],faces)
    bm=bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    if bev:
        bmesh.ops.bevel(bm,geom=list(bm.edges),offset=bev,segments=1,affect='EDGES',clamp_overlap=True)
    bm.normal_update()
    bm.to_mesh(mesh);bm.free()
    mesh.materials.append(c)
    ob=bpy.data.objects.new(title,mesh)
    kit.col.objects.link(ob);ob.parent=kit.root
    return ob

def plate(c,outline,y,w,edge=0,title='Side plate'):
    n=len(outline)
    v=[(x,y+s*w/2,z) for s in sides for x,z in outline]
    faces=[tuple(range(n)),tuple(reversed(range(n,n*2)))]
    faces+=[(i,(i+1)%n,n+(i+1)%n,n+i) for i in range(n)]
    return geometry(c,title,v,faces,edge)

def rail(c,stations,title='Machined extrusion'):
    # Sliding octagonal stations produce a stepped chamfer along the full part.
    verts=[]
    for x,y,z,dy,dz,ch in stations:
        verts.extend([(x,y+u,z+v) for u,v in [(-dy+ch,-dz),(dy-ch,-dz),(dy,-dz+ch),(dy,dz-ch),
                     (dy-ch,dz),(-dy+ch,dz),(-dy,dz-ch),(-dy,-dz+ch)]])
    faces=[tuple(reversed(range(8))),tuple(range(len(verts)-8,len(verts)))]
    for i in range(0,len(verts)-8,8):
        for j in range(8):
            a,b=i+j,i+(j+1)%8
            faces.append((a,b,b+8,a+8))
    return geometry(c,title,verts,faces)

def collar(c,x,w,r,inner,y=0,z=2.5,n=12,start=0,end=360,edge=0):
    # Profile revolution for open apertures, axle races, split shrouds and real bores.
    lo=x-w/2; hi=x+w/2
    profile=[(lo,inner),(lo,r),(hi,r),(hi,inner)]
    if edge:profile=[(lo,inner),(lo,r-edge),(lo+edge,r),(hi-edge,r),(hi,r-edge),(hi,inner)]
    m=len(profile);full=end-start==360
    verts=[];faces=[]
    for i in range(n+int(not full)):
        angle=radians(start+(end-start)*i/n)
        verts.extend([(u,y+d*cos(angle),z+d*sin(angle)) for u,d in profile])
    for i in range(n):
        j=(i+1)%n if full else i+1
        for k in range(m):
            a,b=k,(k+1)%m
            faces.append((i*m+a,j*m+a,j*m+b,i*m+b))
    if not full:faces+=[tuple(range(m)),tuple(reversed(range(m*n,m*(n+1))))]
    return geometry(c,'Turned collar',verts,faces)

def spun(c,x,y,z,l,r,axis='x',n=10):
    return tube(c,x,y,z,l,r,axis,n)
def run(c,points,r=.24,n=6):
    for a,b in zip(points,points[1:]):beam(c,a,b,r,None,n)

def recessed(x,y,z,r=.49):
    s=1 if y>0 else -1
    spun(void,x,y,z,.28,r,'y',8)
    spun(zinc,x,y+.15*s,z,.16,r*.73,'y',6)
    box(void,x,y+.244*s,z,r*.84,.055,r*.25,0,-17)

def ribbed(x,x2,z,width=3.35):
    box(void,(x+x2)/2,0,z-.34,x2-x,width-.41,.61)
    for i in range(int((x2-x)/1.67)):
        box(graph,x+.65+1.67*i,0,z,1.04,width,.62)

def tick(c,x,y,z,w,h,angle=0):
    # Dial marks on the eye-facing (negative X) plane.
    solid(c,(x,y,z),(.065,w,h),0,(angle,0,0))

def dial(x,y,z,r,tint,needle):
    spun(void,x+.77,y,z,1.69,r*1.1,'x',16)
    collar(zinc,x,.59,r,r*.80,y,z,16,edge=.1)
    spun(graph,x-.05,y,z,.21,r*.83,'x',16)
    for j in range(13):
        a=radians(-124+j*20.66)
        tick(tint if j>9 else rim,x-.183,y+r*.67*sin(a),z+r*.67*cos(a),r*.048,r*(.21 if j%3==0 else .115),-math.degrees(a))
    a=radians(needle)
    tick(tint,x-.25,y+r*.27*sin(a),z+r*.27*cos(a),r*.09,r*.83,-needle)
    spun(rim,x-.29,y,z,.18,r*.12,'x',8)

def digits(x,y,z,text,c,r=.82):
    # Seven-segment codings, readable from the eye along local X.
    masks=[119,36,93,109,46,107,123,37,127,111]
    for j,num in enumerate(text):
        yc=y+(j-(len(text)-1)/2)*r*1.3
        for b,(h,v,wide) in enumerate([(0,1,1),(-.46,.5,0),(.46,.5,0),(0,0,1),(-.46,-.5,0),(.46,-.5,0),(0,-1,1)]):
            if masks[int(num)] & (1<<b):
                tick(c,x,yc+h*r,z+v*r,r*(.86 if wide else .16),r*(.16 if wide else .78))

def streaks(x,y,z,n,step,c,h=1.6):
    for i in range(n):box(c,x+i*step,y,z,.57*step,.12,h,0,-23)

def common(c,width,hand,vertical=False):
    # Polymer grip, curved guard, rear pivot, captive pins, articulated selector.
    plate(graph,[(-5.5,1.4),(1,1.3),(1,-2.4),(-1.8,-11.8),(-7,-11.4),(-4.7,-4.1)],0,4.1,.35,'Palm swell')
    for s in sides:
        plate(void,[(-4,-2),(-.6,-2),(-2.7,-10.6),(-5.7,-10)],2.05*s,.41,.12)
        for j in range(5):box(graph,-2.8-.32*j,s*2.31,-3.1-j*1.39,2.76,.21,.65,0,8)
        box(void,-1.6,s*(width-.45),1.1,5.2,1.19,3.1,.46)
        spun(zinc,-2.3,s*width,1.15,.83,1.17,'y')
        box(graph,-1.5,s*(width+.41),.8,3.1,.47,.81,.14,18)
        spun(c,.1,s*(width+.17),1.68,.41,.26,'y',6)
    plate(void,[(0,-3.7),(4.72,-3.7),(6.44,-2.5),(6.5,.2),(7.55,.2),(7.55,-3.2),(5.4,-4.77),(0,-4.77)],0,1.45,.14,'Guard')
    run(zinc,[(1.7,0,-.4),(1.21,0,-2),(2.4,0,-3.31)],.49)
    if vertical:
        plate(graph,[(hand-1,-.45),(hand+4,-.5),(hand+1,-10),(hand-3,-10)],0,4.3,.4)
        for j in range(4):box(void,hand+.9-.4*j,0,-3.1-j*1.7,4.5,4.6,.78)
    else:
        box(void,hand,0,-1.19,13.9,6.4,2.1,.43)

def backstop(c):
    plate(void,[(-26,4.5),(-21.5,4.5),(-23,-6),(-26.8,-6)],0,5.75,.53,'Elastomer heel')
    for i in range(6):box(graph,-26.11-i*.14,0,3.2-i*1.47,.8,5.19,.57)
    for s in sides:
        plate(c,[(-24,3.8),(-19,3.9),(-22,-4.3),(-24.2,-4.2)],s*2.86,.39,.11)
        recessed(-22.8,s*3.05,2,.64)

def arms(pose):
    # Use the same wrist reference as existing operator patches. Add webbing,
    # scale armor and a fluted crown to the left bracer.
    kit.gloves(pose)
    hand={'rifle':22,'shotgun':32,'lmg':28,'sniper':33}[pose]
    a=Vector((hand-3,-8,-8));b=Vector((-11,-25,-28))
    u=(b-a).normalized();v=u.cross(rz).normalized();w=v.cross(u).normalized()
    for i in range(4):
        p=a.lerp(b,.377+i*.065)+w*5.51
        beam(void,p-v*4.1,p+v*4.12,.76,None,6)
    for s in sides:
        p=a.lerp(b,.24)+v*s*5.18+w*1.65
        beam(graph,p-u*3,p+u*4,.93)
        beam(zinc,p-u*1,p+u*2,.98)
    # Individual tactile keys and raised catches on the wrist instrument.
    watch=a.lerp(b,.23)+Vector((0,0,4.73))
    for s in sides:
        for i in range(3):
            angle=radians(145+i*20)
            p=watch+Vector((2.89*cos(angle),s*2.89*sin(angle),.921))
            solid(gray,p,(.59,.49,.85),.08,(0,0,s*(i*20)))
    for j in range(4):
        x=hand+3-j*1.87
        box(rubber,x,-7.83,-4.32,.89,.3,.22)
        box(rubber,x,-7.83,-4.73,.89,.3,.22)

def bullpup():
    common(field,3.38,22,True)
    backstop(field)
    rail(field,[(-24,0,1.35,2.72,3.34,.52),(-18,0,1.52,3.56,4.1,.86),(-8,0,1.99,3.56,4,.87),
                (-3,0,2.71,3.2,3.41,.68),(13,0,2.71,3.2,3.41,.68),(18,0,2.76,2.94,2.91,.66)],'Monocoque')
    rail(void,[(-23,0,3.71,2.2,.44,.28),(-18,0,4.52,3.03,1.6,.43),(-8,0,4.85,2.94,1.46,.52),
               (-5,0,5.18,2.61,1.05,.44)],'Cheek riser')
    # Handguard is an open cage with a dark liner, behind the kinetic carriage.
    spun(void,27,0,2.5,27,2.69)
    box(graph,25,0,-.23,26,6.4,2.16,.4)
    ribbed(-4,14,6.32)
    for s in sides:
        plate(graph,[(-21,2.5),(-18,4.2),(-7,4.2),(-6,.5),(-10,-1.9),(-20,-1.7)],s*3.48,.61,.16)
        box(void,-13,s*3.83,1.47,11,.22,2.97)
        streaks(-16.92,s*3.98,1.41,6,1.53,field)
        box(chart,-13,s*3.99,2.7,10.54,.15,.38)
        plate(void,[(-4,.46),(-4,4.8),(12.1,4.8),(15.4,2.9),(12.3,1),(2.7,1)],s*3.2,.41,.13)
        box(zinc,6.43,s*3.47,3.19,9,.19,2.32)
        box(graph,6.71,s*3.6,3.14,7,.12,1.94)
        for j in range(3):box(chart,8+j*.83,s*3.72,3.14,.51,.14,1.41,0,16)
        recessed(-3,s*3.55,3.72)
        recessed(12.75,s*3.55,3.02)
        box(graph,26,s*3.21,2.54,23,.62,5,.33)
        for j in range(7):
            box(void,18+j*2.68,s*3.58,2.59,1.75,.23,3.1,0,-23)
            box(heat,18+j*2.68,s*3.74,2.59,.42,.16,2.33,0,-23)
        box(field,26,s*3.49,5.1,23,1.04,1.4,.22)
        plate(field,[(12.7,-.92),(33,-1.23),(37,.11),(36.6,.6),(16,1.22)],s*3.27,.98,.21)
        for x in (16,36):recessed(x,s*3.92,.03)
    # Narrow rear notch and indexed burst readout.
    plate(void,[(-6,4.75),(-4,6.8),(3,6.8),(4,5.8),(3,4.94)],0,7.84,.29)
    for s in sides:
        solid(field,(-2,s*2.21,8.31),(3.77,.98,4.09),.22,(-s*13,0,0))
        tick(ice,-3.91,s*2.5,9.74,.48,.92,-s*13)
        recessed(-2,2.87*s,7.46,.84)
    box(graph,-5.1,-4.34,7.36,1.91,4.23,2.54,.22)
    box(void,-6.1,-4.34,7.36,.2,3.61,2.09)
    digits(-6.24,-4.34,7.51,'03',ice,.69)
    for i in range(3):tick(chart,-6.18,1.33+i*.62,5.76,.31,1.16,-19)
    # Folded ears with contrasting post at the front.
    box(graph,35,0,6.6,3.33,4.38,2,.23)
    for s in sides:solid(void,(35,s*1.69,8.4),(2.7,.65,3.7),.13,(-s*21,0,0))
    box(void,35,0,8.96,1.29,.87,3.35)
    tick(ice,34.29,0,10.12,.48,.68)
    spun(zinc,40,0,2.5,10,1.88)
    collar(void,39,4,3.47,1.79,edge=.34)
    for j in range(4):collar(graph,42+j, .56,2.31,1.8,n=8)
    collar(void,48,8,2.41,1.44,n=10)
    for j in range(3):collar(zinc,45+j*2.33,1.18,2.75,2.17,n=10,edge=.18)
    def mag():
        # Magazine behind the grip is the defining bullpup silhouette.
        plate(void,[(-19,-1),(-10,-1),(-12,-11),(-16,-16),(-24,-14),(-20,-9)],0,5.92,.48,'Rear cassette')
        for s in sides:
            plate(graph,[(-18,-2),(-11,-2),(-13,-10),(-16,-14),(-22,-13),(-19,-9)],s*2.96,.46,.16)
            for j in range(3):
                x=-17.74+j*2.03
                run(field,[(x,s*3.21,-3),(x-1,s*3.21,-9),(x-3.3,s*3.21,-12)],.46,5)
        box(chart,-20,0,-14.65,9.61,6.13,1.34,.18,12)
        box(void,-20.34,0,-15.67,10.13,6.46,1.38,.2,12)
    def action():
        for s in sides:
            spun(zinc,23,s*3.77,5.65,21,.48)
            plate(field,[(15,3.2),(17,6.55),(30,6.55),(32,4.6),(30,3.2)],s*4.42,1.32,.29,'Kinetic lock')
            box(void,23.55,s*5.12,4.9,11.3,.23,2.1)
            streaks(19.12,s*5.29,4.84,6,1.58,chart,1.44)
            recessed(16.92,s*5.09,4.86)
            for j in range(5):solid(graph,(18+j*2.61,2.73*s,6.43),(1.43,3.38,.6),.12,(0,-21,0))
        box(void,24,0,5.63,16,4.22,.89)
    return mag,action

def breach():
    common(clay,4,32)
    backstop(clay)
    # Twin recoil buffers with lock collars and a large vented pressure vessel.
    for s in sides:
        run(graph,[(-24,2*s,.8),(-16,s*2.69,-1.55),(-1,2.8*s,1.72)],1.32,8)
        spun(zinc,-14,s*2.33,3.34,19,1.18)
        spun(void,-9,s*2.33,3.34,7,1.55)
        for i in range(3):spun(bronze,-11+i*1.88,s*2.33,3.34,.84,1.73)
    rail(graph,[(-6,0,2.3,3.72,2.86,1.25),(2,0,2.2,4.22,3.19,.78),
                (12,0,2.2,4.32,3.18,.87),(18,0,2.51,5.16,4.13,1.62)],'Accumulator')
    plate(void,[(5,-2),(6,3),(13,4),(19,1),(20,-3)],0,9.27,.52,'Break latch')
    spun(void,26,0,2.5,20,5.28,'x',16)
    # Chamber bands with real negative space inside the muzzle.
    collar(clay,23,11,6.51,5.14,n=16,edge=.55)
    collar(graph,17,2.68,6.25,4.92,n=16,edge=.33)
    collar(bronze,29,1.55,6.37,5.03,n=16)
    collar(void,46,34,5.55,4.8,n=16)
    for x in (32,50,60):
        collar(graph,x,2.6,6.21,5.35,n=16,edge=.34)
    collar(zinc,61.91,2.18,5.84,4.58,n=16,edge=.34)
    collar(heat,56,1.03,4.99,4.61,n=16)
    for j in range(6):
        a=j*60
        collar(clay,55,7.11,6.77,5.22,n=3,start=a+4,end=a+56,edge=.28)
        for x in (54,56):
            collar(void,x,.99,6.92,6.58,n=2,start=a+13,end=a+46)
    for s in sides:
        plate(clay,[(-5,1.47),(-4,5.22),(12,5.22),(14,3.73),(11,.29),(4,.56)],s*4.06,1.31,.29)
        box(void,4,s*4.71,3.13,10.5,.25,2.59)
        for j in range(6):box(zinc,.07+j*1.5,s*4.84,3.1,1,.16,1.61,0,-23)
        recessed(-2.32,s*4.76,3.55)
        spun(void,12.34,s*5.2,1.04,2.21,2.54,'y',12)
        spun(bronze,12.34,s*6.35,1.04,.68,1.94,'y',10)
        recessed(12.34,s*6.76,1.04,1.17)
        # External hook flowing into the break hinge.
        run(void,[(13,s*6.1,1.28),(17,s*6.64,4.65),(23,s*6.64,4.65)],.67,8)
        box(graph,22,s*6.17,3.15,8,1.3,5.32,.36)
        box(chart,22,s*6.89,2.57,7.69,.24,2.86)
        streaks(19.55,s*7.07,2.54,3,1.79,void,2.47)
        box(void,43,s*3.41,6,22,2.18,1.73,.29)
        box(zinc,44,s*3.41,6.86,18,1.38,.66)
    # Pressure gauge on an asymmetric rear boss, range ladder with open center.
    box(void,-1,-4.86,5.86,5.87,5.43,4.29,.52)
    dial(-4.1,-5.64,6.75,2.53,heat,53)
    box(zinc,4,0,5.72,9.21,6.87,1.25,.29)
    box(graph,2.4,0,6.87,3.36,8.91,1.41,.37)
    for s in sides:
        box(void,2.41,s*3.7,8.54,2.18,.91,4.35,.22)
        box(bronze,2.43,s*3.69,10.23,2.48,1.37,.88,.23)
        for j in range(3):
            span=1.05+.39*j
            box(graph,2.3,s*(3.58-span*.5),9.87-j*.96,1.56,span,.46)
            tick(ice,1.46,s*(3.45-span*.5),9.87-j*.96,span*.77,.24)
    box(void,58,0,8.94,2.82,1.54,2.63,.22)
    tick(heat,56.53,0,9.77,.62,1.05)
    def mag():
        # One fat, canister-shaped shell suspended from a framed loader.
        box(graph,12,0,-2.5,12,10.8,3.6,.56)
        spun(clay,12,0,-8,11.65,5.13,'z',16)
        spun(chart,12,0,-9.63,6.71,5.26,'z',16)
        for j in range(3):spun(void,12,0,-6.92-1.42*j,.65,5.46,'z',16)
        spun(bronze,12,0,-14,2.5,5.35,'z',16)
        spun(void,12,0,-15.14,1.14,5.68,'z',16)
        spun(zinc,12,0,-15.73,.61,2.32,'z',10)
        for s in sides:
            box(void,12,s*5.16,-8.42,3.78,1.39,11.59,.38)
            box(clay,12,s*5.83,-8.42,2.2,.4,8.53,.16)
            recessed(12,s*6,-5.39)
    def action():
        collar(graph,42,13.21,6.22,5.59,n=12,edge=.33)
        for i in range(4):collar(void,38+i*2.59,.94,6.58,6.11,n=12)
        for s in sides:
            box(clay,42,s*6.62,2.54,13.3,2.07,6.06,.5)
            box(graph,42,s*7.7,2.61,11.52,.38,4.84,.17)
            for i in range(5):box(void,38+i*2,s*7.97,2.56,1.14,.61,3.83,0,17)
            for x in (36.42,47.51):recessed(x,s*7.68,2.51,.61)
    return mag,action

def ion():
    common(opal,3.45,22,True)
    backstop(ivory)
    # Ceramic frame around a translucent-looking plasma induction cell.
    rail(steelblue,[(-22,0,1.1,2.44,2.7,.7),(-10,0,3.14,2.92,3.11,1.02),
                  (13,0,3.1,3.8,3.14,.96),(27,0,2.7,4.56,3.83,1.92)],'Flux spine')
    for s in sides:
        plate(ivory,[(-24,-2),(-18,3.4),(-7,4.54),(-4,3.01),(-14,2.32),(-20,-3.56)],2.71*s,.88,.22)
        plate(ivory,[(-6,2.14),(-2,5.94),(12,6.14),(17,4.39),(12,4.31),(7,2.79),(-4,1.75)],s*3.57,1,.19)
        plate(opal,[(.31,1.39),(8.3,1.89),(14.37,3.81),(21.31,2),(16,-.78),(4,-.97)],s*3.63,1.19,.24)
        run(ice,[(-5,s*3.96,2.19),(6.8,s*4.19,2.67),(15,s*4.29,4.47),(25,s*4.73,4.41)],.24)
        box(void,2.1,s*4.09,4.41,5.94,.24,2.04)
        streaks(.12,s*4.28,4.44,4,1.25,plum,1.33)
        recessed(8,s*4.14,4.58)
        plate(ivory,[(16,3.67),(23,7.21),(32,7.2),(37,4.9),(35,2),(26,-1),(20,.6)],s*4.23,1.76,.41)
        for j in range(4):box(steelblue,23+j*2.05,s*5.1,4.19,1.13,.22,3.91,0,24)
        spun(void,32,s*5,3.31,.65,1.34,'y',8)
        spun(ice,32,s*5.38,3.31,.34,.88,'y',6)
    collar(void,29,9,4.88,3.03,n=12,edge=.5)
    spun(ice,46,0,2.5,44,1.77,'x',10)
    for x in (31,34,64,67):
        collar(opal,x,1.77,4.77,1.54,n=10)
        collar(ice,x-.4,.33,4.86,4.69,n=10)
    # Open fork beyond the beam focus, with tapered ceramic ends.
    for s in sides:
        rail(steelblue,[(29,s*5.33,2.5,1.23,2.12,.31),(41,s*6.65,2.5,1.04,1.38,.33),
                        (57,s*6.49,2.5,1.08,1.43,.28),(69,s*4.9,2.5,1.78,2.39,.72),
                        (78,s*3.09,2.5,1.32,1.56,.29)],'Inductor')
        rail(ivory,[(54,s*6.88,2.5,.72,1.81,.27),(62,s*6.48,2.5,1.65,2.54,.65),
                    (71,s*5.18,2.5,1.76,2.69,.77),(80,s*3.28,2.5,1.27,1.54,.33)],'Ceramic fork')
        run(plum,[(29,s*6.8,2.5),(42,s*7.74,2.5),(56,s*7.5,2.5),(63,s*8.2,2.5),(71,s*6.98,2.5),(79,s*4.85,2.5)],.24)
        for i in range(4):box(opal,61+i*2.22,s*(7.4-.21*i),4.33,1.04,.95,1.43,0,17)
    # Crescent aperture. Its center coincides with the Z11 reticle.
    box(void,0,0,6.27,9.31,4.63,1.13,.36)
    collar(opal,-1.3,4,4.96,3.58,z=11,n=14,start=185,end=355,edge=.24)
    collar(ice,-3.38,.23,4.49,4.11,z=11,n=14,start=189,end=351)
    for s in sides:
        box(ivory,-1.2,s*4.43,9.99,4.41,1.57,1.64,.32)
        tick(plum,-3.48,s*4.38,10.16,.73,.45)
    box(steelblue,30,0,8.31,3.27,1.86,2.5,.27)
    tick(ice,28.3,0,9.22,.61,1.06)
    box(void,-6.52,0,5.87,3.93,4.67,1.66,.37)
    for j in range(7):tick(ice if j<5 else opal,-8.54,-1.47+j*.49,5.91,.25,.77,13)
    def mag():
        box(steelblue,11,0,-2,9.41,7.1,4,.47)
        spun(ice,11,0,-8.33,10,3.72,'z',10)
        for i in range(4):spun(opal,11,0,-5.26-i*2.22,1.27,4,'z',10)
        for s in sides:
            for x in (8,14):
                beam(ivory,(x,s*2.71,-2.57),(x,s*2.71,-13),.72,None,6)
        spun(void,11,0,-13.31,2.81,4.42,'z',10)
        spun(ivory,11,0,-14,.9,4.6,'z',10)
    def action():
        # Air gap between the shaft and rollable capacitor.
        for x in (42.4,48.1,53.8):
            collar(steelblue,x,3.28,5.21,2.28,n=10,edge=.31)
            collar(plum,x+.21,1.25,5.46,5.03,n=10)
            for j in range(4):
                a=j*90
                collar(ivory,x,3.8,5.41,4.56,n=2,start=a+4,end=a+54)
    return mag,action

def harpoon():
    common(lagoon,3.4,28)
    backstop(lagoon)
    # Tension frame, heavy winch drums and exposed brass cable.
    rail(steelblue,[(-6,0,2.41,3.26,2.84,.62),(18,0,2.61,3.98,3.54,.98),
                    (31,0,2.45,3.77,3.15,.63),(36,0,2.5,3.48,2.61,.54)],'Pressure hull')
    for s in sides:
        beam(zinc,(-24,s*2.39,3.54),(-4,s*2.63,4.5),1.05)
        beam(graph,(-24,s*2,-3),(-3,s*2,1),1.21)
        box(lagoon,-20,s*2.11,2.64,7.59,1.88,4.34,.56,7)
        box(bronze,-8,s*2.44,4.26,4.56,2.13,2.59,.33)
        plate(lagoon,[(-4,2.57),(1,5.52),(14,6),(17,4),(14,.82),(3,.17)],s*3.57,1.01,.28)
        spun(void,8,s*4.23,2.44,3.32,5.41,'y',14)
        spun(bronze,8,s*6.48,2.44,4.19,4.17,'y',14)
        for j in range(5):spun(graph,8,s*(5.3+j*.67),2.44,.28,4.29,'y',12)
        spun(lagoon,8,s*8.73,2.44,1.16,5.02,'y',14)
        spun(void,8,s*9.29,2.44,.56,3.75,'y',14)
        spun(zinc,8,s*9.71,2.44,.83,1.34,'y',8)
        for j in range(6):
            a=pi*j/3
            x,z=8+2.75*cos(a),2.44+2.75*sin(a)
            spun(chart,x,s*9.64,z,.44,.67,'y',6)
        box(graph,24,4.09*s,2.9,14.29,1.27,5.66,.39)
        box(chart,24,4.8*s,3,11.86,.32,3.19)
        streaks(19.22,5.02*s,3.01,6,1.66,void,3)
        run(bronze,[(7.74,s*6.1,6.29),(18,s*5.72,5.67),(33,s*5.13,5.37),(50,s*4.69,4.4),(63,s*4.28,4.29)],.52)
        recessed(17.83,s*4.82,3.45,.68)
        for k in range(2):spun(zinc,54,s*3.39,k*3.77+.61,42,.87)
        plate(lagoon,[(56,-1),(72,-1),(79,1.8),(72,2.7),(60,1.7)],s*3.41,2.23,.37)
        box(void,65,s*4.56,1.15,10,.26,1.21)
        for j in range(4):box(zinc,61+j*2.31,s*4.78,1.21,.64,.31,.93)
    rail(void,[(32,0,.19,3.46,1.51,.41),(65,0,.14,3.41,1.32,.42),(74,0,.46,2.83,.8,.38)],'Open channel')
    spun(zinc,56,0,2.5,51,1.37,'x',10)
    collar(graph,66,6,3.49,1.63,n=10,edge=.44)
    collar(chart,67,1.37,3.77,3.24,n=10)
    for i in range(4):
        a=pi*i/2
        def p(x,d):return (x,d*cos(a),2.5+d*sin(a))
        beam(zinc,p(79,.64),p(73,5.23),1.96,.18,4)
        beam(bronze,p(78,1.46),p(84,.76),1.61,.29,4)
    beam(rim,(79,0,2.5),(88,0,2.5),2.87,.06,6)
    # Brass open ring, forked forward sight, and a separate line tension gauge.
    collar(bronze,-.75,2.38,3.26,2.51,z=10.79,n=12,start=182,end=358,edge=.16)
    collar(graph,-.72,2.9,3.56,3.17,z=10.79,n=12,start=182,end=358)
    box(void,-1,0,6.13,4.8,6.4,2.95,.46)
    for s in sides:
        box(lagoon,-1,s*3.24,7.91,4.71,1.26,4.54,.36)
        tick(ice,-3.39,s*3.22,9.68,.58,1.05)
        solid(graph,(62,s*1.46,7.04),(2.71,.91,5.87),.18,(-s*24,0,0))
    box(void,62,0,6.72,2.48,1.02,7.72,.17)
    tick(heat,60.71,0,9.97,.57,1.06)
    box(void,-1.3,-6.22,5.48,5.13,4.92,4.55,.61)
    dial(-4.16,-6.31,5.52,2.12,ice,-48)
    digits(-3.51,0,6.39,'25',chart,.78)
    def mag():
        box(graph,13,0,-5.32,11.13,7.2,10.22,.53)
        for s in sides:
            for j in range(3):
                x=9.6+j*3.4
                spun(void,x,s*3.58,-8.6,13.21,1.54,'z',8)
                spun(bronze,x,s*3.58,-7.36,6.89,1.61,'z',8)
                spun(zinc,x,s*3.58,-11,1.12,1.63,'z',8)
            box(lagoon,13,s*4.79,-9.62,11.41,.93,2.19,.22)
            recessed(13,s*5.31,-9.72,.73)
        box(void,13,0,-14.61,12.21,10.22,3.27,.38)
        box(chart,13,0,-14.83,12.55,10.43,1.09)
    def action():
        for s in sides:
            box(steelblue,47,s*3.63,2.56,14.2,2.63,6.51,.61)
            box(lagoon,47,s*4.87,2.52,11.63,1.42,5.83,.4)
            for j in range(2):
                x=44.7+j*4.6
                spun(void,x,s*5.46,2.56,.89,2.14,'y',10)
                spun(bronze,x,s*5.91,2.56,.57,1.47,'y',8)
                recessed(x,s*6.3,2.56,.71)
        box(graph,47,0,5.92,9,9.3,2.22,.43)
        for j in range(4):box(zinc,44+j*2,0,7.06,1.23,6.8,.67)
    return mag,action

# Surface graphics are tiny, correctly wound islands on the panel itself. They
# retain sharp silhouettes under the runtime's flat material grouping.
alphabet={
'0':'7555557','1':'2622227','2':'7117447','3':'7117117','4':'5557111',
'5':'7447117','6':'7447557','7':'7111122','8':'7557557','9':'7557117',
'A':'2575555','B':'6556556','C':'7444447','D':'6555556','E':'7446447',
'F':'7446444','G':'7447557','H':'5557555','I':'7222227','J':'1111157',
'K':'5556555','L':'4444447','M':'5777555','N':'5577755','O':'7555557',
'P':'7557444','Q':'7555571','R':'7557655','S':'7447117','T':'7222222',
'U':'5555557','V':'5555552','W':'5555775','X':'5552555','Y':'5557222',
'Z':'7112447','-':'0007000',' ':'0000000','/':'1122244','.':'0000002'}
def applique(c,center,u,v,polys,name='Enamel inlay'):
    """U right and V up on the finished surface. Camera from -X."""
    verts=[];faces=[]
    for poly in polys:
        k=len(verts)
        verts.extend(Vector(center)+u*x+v*y for x,y in poly)
        face=tuple(range(k,len(verts)))
        if (verts[k+1]-verts[k]).cross(verts[k+2]-verts[k]).dot(u.cross(v))<0:face=face[::-1]
        # +Y across a rear-facing panel would point toward positive X.
        if u.cross(v).dot(-rx-ry+rz)<0:face=face[::-1]
        faces.append(face)
    if not faces:return
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(verts,[],faces);mesh.materials.append(c)
    ob=bpy.data.objects.new(name,mesh);kit.col.objects.link(ob);ob.parent=kit.root
    return ob
def patch(x,z,w,h):
    return [(x-w/2,z-h/2),(x+w/2,z-h/2),(x+w/2,z+h/2),(x-w/2,z+h/2)]
def label(c,center,text,h,face='rear'):
    u,v={'rear':(ry,rz),'top':(ry,rx),'side':(-rx,rz)}[face]
    px=h/7;data=[]
    for j,ch in enumerate(text):
        for row,mask in enumerate(alphabet[ch]):
            values=[(int(mask)>>(2-i))&1 for i in range(3)]
            i=0
            while i<3:
                if not values[i]:i+=1;continue
                end=i+1
                while end<3 and values[end]:end+=1
                x=(j-(len(text)-1)/2)*4.1-1.5+(i+end)/2
                data.append(patch(x*px,(3-row)*px,(end-i)*px,px))
                i=end
    applique(c,center,u,v,data,text)
def worn(center,w,h,face='rear',density=7):
    import random
    rng=random.Random(round(sum(abs(i) for i in center)*11))
    u,v={'rear':(ry,rz),'top':(ry,rx),'side':(-rx,rz)}[face]
    base=[];scratches=[]
    for i in range(density):
        side=-1 if i%2 else 1
        x=rng.uniform(-.4,.38)*w
        y=(.5-rng.uniform(.01,.12))*h*side
        d=rng.uniform(.04,.12)*w
        a=rng.uniform(.025,.16)
        base.append([(x,y),(x+d,y-.025*side),(x+d*.3,y-a*side),(x-d*.17,y-.04*side)])
        if i%3==0:scratches.append([(x,y-.13),(x+.043,y-.18),(x+.27,y-.42)])
    applique(zinc,center,u,v,base,'Exposed metal')
    applique(rim,center,u,v,scratches,'Glint')
def screw(x,y,z,r=.34):
    spun(void,x,y,z,.18,r,'x',10)
    spun(zinc,x-.09,y,z,.15,r*.82,'x',8)
    spun(void,x-.17,y,z,.056,r*.43,'x',6)

def latch(x,y,z,c,r=.65):
    collar(void,x,.62,r,.27*r,y,z,12,edge=.073)
    spun(c,x-.39,y,z,.29,r*.87,'x',10)
    for j in range(9):
        a=2*pi*j/9
        tick(void,x-.55,y+r*.73*cos(a),z+r*.73*sin(a),r*.22,r*.19,math.degrees(a))
    screw(x-.58,y,z,r*.46)

def dial_detail(x,y,z,r,c):
    # Knurled outer lock and a small bezel case with its own legible calibration.
    collar(graph,x+.21,.73,1.18*r,1.04*r,y,z,18,edge=.1)
    for j in range(24):
        a=pi*j/12
        solid(zinc,(x,y+1.17*r*cos(a),z+1.17*r*sin(a)),(.63,.12,.21),0,(j*15,0,0))
    collar(rim,x-.29,.086,.913*r,.855*r,y,z,20)
    for j in range(3):
        a=radians(-120+j*95)
        screw(x-.28,y+r*1.055*cos(a),z+r*1.055*sin(a),.11*r)
    label(rim,(x-.245,y,z-.38*r),'BAR' if c==heat else 'KN',r*.26)
    tick(c,x-.24,y,z-r*.59,r*.43,.051)
    spun(void,x-.4,y,z,.16,r*.076,'x',8)
    for j in range(6):
        a=radians(-100+j*17)
        tick(c,x-.212,y+r*.57*sin(a),z+r*.57*cos(a),.056,.1,-math.degrees(a))

def top_screw(x,y,z,r=.24):
    spun(void,x,y,z,.11,r,'z',8)
    spun(zinc,x,y,z+.06,.11,r*.7,'z',6)
    box(void,x,y,z+.133,r,.062,.058)
def braid(a,b,r,c,n=18):
    a,b=Vector(a),Vector(b)
    axis=(b-a).normalized()
    u=axis.cross(rz).normalized()
    v=axis.cross(u)
    for s in sides:
        run(c,[a.lerp(b,i/n)+r*(u*cos(pi*i/3)+v*sin(pi*i/3))*s for i in range(n+1)],r*.48,4)
def comb(x0,y,z,n,w,c):
    for j in range(n):
        x=x0+j*.73
        box(void,x,y,z,.62,w,.24)
        box(c,x+.07,y,z+.125,.21,w-.22,.1)

def micro_bullpup():
    # Separate latch housing over the cheek pad, sensor band and contrasting TDC.
    box(graph,-15.92,0,6.22,13.54,5.71,1.21,.41)
    box(void,-15.91,0,6.88,12.42,4.81,.51,.23)
    for s in sides:
        rail(field,[(-23,s*2.66,4.51,.34,1.27,.17),(-19,s*2.94,5.74,.47,1.48,.19),
                   (-10,s*2.93,5.92,.43,1.22,.19),(-7,s*2.73,5.41,.29,1,.13)],'Cheek rail')
        box(zinc,-14.61,s*2.99,7.12,7.41,.25,.15)
        for j in range(3):top_screw(-18.23+j*3.41,s*2.76,7.16,.22)
    box(graph,-21.72,0,6.71,2.37,5.4,1.73,.26)
    box(void,-22.96,0,6.71,.33,4.64,1.21,.12)
    label(rim,(-23.17,0,6.73),'B-03',.71)
    for s in sides:screw(-23.11,1.91*s,6.7,.17)
    # Diamond checkering along the polymer top face.
    data=[]
    for j in range(11):
        for k in range(5):
            y=(k-2)*.69+.12*(j%2)
            x=(j-5)*.82
            data.append([(y-.26,x),(y,x-.34),(y+.26,x),(y,x+.34)])
    applique(graph,(-15.6,0,7.155),ry,rx,data,'Grip checkering')
    worn((-15.91,0,7.16),4.43,10.18,'top',12)
    box(field,-6.32,3.51,7.03,3.33,4.21,2.53,.35)
    box(void,-8.06,3.51,7.29,.37,3.55,1.9,.16)
    latch(-8.39,3.54,7.61,chart,.74)
    for j in range(3):tick(rim,-8.32,4.68,6.94+j*.44,.46,.17)
    box(graph,-4.62,2.6,6.05,3.4,4.9,1.77,.31)
    for s in sides:
        # Hinged seam around the butt and a captive spring across each side.
        box(graph,-19.62,s*3.55,4.25,5.6,.94,1.71,.21)
        box(void,-19.61,s*4.04,4.25,4.37,.19,1.12)
        for j in range(4):box(zinc,-21.1+j*.87,s*4.19,4.25,.41,.16,.82)
        recessed(-16.07,s*3.92,4.13,.49)
        recessed(-10.67,s*3.92,4.13,.49)
        run(zinc,[(-23.15,s*3.13,3.57),(-18.87,s*3.6,5.03),(-9.38,s*3.59,5.03)],.109)
        box(field,-17.81,s*2.69,7.14,1.64,.78,.59,.16)
    box(void,-23.64,0,4.88,2.66,5.61,1.14,.21)
    for j in range(6):
        box(zinc,-24.63,-2.05+j*.82,4.97,1.12,.46,.61,.1)
    worn((-23.17,0,6.74),4.16,1.11,'rear',10)
    worn((-14.1,-4.04,2.66),7.52,.46,'side',12)
    # Burst display case with tension bolts and fixed three-mark selector.
    for s in sides:
        screw(-6.26,-4.34+s*1.51,7.94,.19)
        screw(-6.26,-4.34+s*1.51,6.69,.19)
        box(graph,-2.13,s*2.46,9.12,3.93,1.24,1.3,.23)
        tick(ice,-4.19,s*2.56,9.31,.54,.74)
        tick(rim,-4.16,s*2.49,8.61,.68,.097)
        screw(-4.14,s*2.28,8.31,.26)
        for i in range(3):box(void,-3.4+i,2.59*s,9.81,.43,.71,.23)
    worn((-6.23,-4.34,7.36),3.81,2.19)
    plate(void,[(-20,-1),(-20,1.93),(-16,2.18),(-16,-1)],-3.95,.42,.13)
    label(rim,(-17.93,-4.21,.39),'03',1.34,'side')
    recessed(-21,-3.42,2.6,.48)
    for s in sides:
        plate(zinc,[(1,1.65),(3,3.25),(10,3.25),(13,1.97)],4*s,.41,.13)
        box(void,6.7,4.28*s,2.55,6.45,.43,1.53,.14)
        for j in range(6):box(field,4.34+j*.97,4.53*s,2.55,.46,.17,1.21,0,-18)
        recessed(2.74,4.28*s,2.33,.44)
        spun(graph,10.44,s*3.22,5.07,6.48,.61)
        for j in range(5):spun(zinc,8.66+j*.81,s*3.22,5.07,.38,.7,'x',8)
    label(ivory,(7,-3.28,4.99),'B3',.74,'side')

def micro_breach():
    dial_detail(-4.1,-5.64,6.75,2.53,heat)
    box(graph,-4,1.86,5.91,3.21,5.71,3.11,.36)
    box(clay,-5.74,1.86,5.95,.47,5.46,2.85,.21)
    box(void,-6.08,1.86,5.95,.32,4.92,2.28,.14)
    label(ivory,(-6.31,1.87,6.46),'HE-1',.71)
    for j in range(4):tick(chart,-6.3,.6+j*.74,5.47,.37,.6,-26)
    for s in sides:screw(-6.27,1.86+2*s,5.83,.26)
    worn((-6,1.86,5.97),5.34,2.71)
    # Bar-bridged dampers. Alternating recoil springs flank the lock switch.
    for s in sides:
        for x in (-20.92,-14.35):
            collar(void,x,1.23,1.63,1.14,s*2.33,3.34,12,edge=.18)
            collar(zinc,x-.38,.39,1.74,1.31,s*2.33,3.34,12)
        pts=[]
        for j in range(39):
            a=j*.93
            pts.append((-20.43+j*.147,2.33*s+1.37*cos(a),3.34+1.37*sin(a)))
        run(graph,pts,.208,5)
        for j in range(3):spun(void,-11.66+j*1.88,s*2.33,3.34,.3,1.49,'x',10)
        box(graph,2.47,s*3.61,8.49,3.43,1.17,3.07,.28)
        screw(.63,s*3.59,7.99,.36)
        for j in range(3):tick(rim,.69,s*3.69,8.66+j*.42,.54,.12)
    box(graph,-17,0,2.52,5.87,3.4,2.23,.35)
    box(void,-17,0,3.91,6.33,2.94,1.07,.28)
    comb(-19.2,0,4.46,7,2.47,clay)
    box(clay,-22.98,0,3.05,3.51,8.34,4.71,.61)
    box(void,-24.55,0,3.07,.71,5.81,3.91,.32)
    box(void,-22.98,0,5.56,2.61,6.68,.55,.16)
    label(chart,(-23.05,0,5.88),'LOCK',1.16,'top')
    for s in sides:top_screw(-23,2.73*s,5.87,.32)
    # Heat-shield edge with sight-alignment diamonds.
    for j in range(5):collar(void,21+j*1.47,.69,6.66,6.28,n=6,start=38,end=142)
    for s in sides:
        box(zinc,6.48,s*3.28,6.4,6.79,.82,.68,.13)
        recessed(5.3,s*3.73,6.49,.41)
        solid(void,(57,s*2.45,8.44),(3,.86,3.54),.17,(-s*13,0,0))
        tick(ice,55.4,s*2.58,9.33,.61,.42)
    worn((23,-7.17,2.8),5.76,2.14,'side')
    worn((-23.06,0,5.89),5.47,2.33,'top',8)
    for s in sides:
        worn((-5.98,1.86+s*2.38,5.84),.49,2.22)
    label(ivory,(6.37,-4.85,4.81),'B-12',.54,'side')

def micro_ion():
    # Instrument spine with a ceramic split shell and glowing service rails.
    rail(graph,[(-23.7,0,3.4,2.37,1.26,.38),(-18,0,4.91,2.98,1.37,.49),(-10,0,5.66,2.58,1.22,.42),
                (-6.4,0,5.86,2.34,1.02,.45)],'Energy spine')
    for s in sides:
        rail(ivory,[(-23.8,2.27*s,3.38,.57,1.48,.31),(-17.82,2.89*s,4.84,.64,1.88,.29),
                    (-11.5,2.73*s,5.31,.67,1.59,.37),(-7.49,2.53*s,5.23,.51,1.89,.28)],'Shell')
        run(plum,[(-22.5,2.6*s,4.93),(-17.8,2.94*s,6.77),(-11.56,2.73*s,6.94),(-8,2.51*s,7.11)],.145)
        run(void,[(-20.3,3.17*s,1.66),(-11.6,3.51*s,2.72),(-6,3.62*s,4.61),(3.1,4.58*s,4.88)],.31)
        run(ice,[(-20.3,3.44*s,1.66),(-11.6,3.79*s,2.72),(-6,3.89*s,4.61),(3.1,4.86*s,4.88)],.136)
        # Serrated focusing shoes with six inset luminous divisions.
        box(steelblue,-.74,s*4.6,8.97,4.76,1.89,2.88,.43)
        for j in range(3):tick(ice,-3.24,s*4.73,8.33+j*.42,.74,.16,-s*12)
        screw(-3.29,s*4.48,7.98,.23)
        for j in range(3):box(opal,5.3+j*2,s*3.38,6.12,1.33,1.49,.79,.26)
    # The cell sits on a sloping spine, with one cutout window per luminous tap.
    for j in range(7):
        x=-19.6+j*1.29
        z=6.37+j*.097
        box(void,x,0,z,1.07,4.34,.69,.21)
        box(opal,x,0,z+.33,.8,3.3,.28,.11)
        box(ice,x,0,z+.47,.48,2.06-abs(3-j)*.24,.21)
    box(ivory,-8.2,0,7.41,3.68,6.02,2.76,.56)
    box(void,-10.07,0,7.82,.53,5.13,1.87,.21)
    for j in range(7):tick(ice if j<5 else opal,-10.4,-1.71+j*.57,7.86,.29,.93,15)
    for s in sides:
        screw(-10.04,s*2.61,7.17,.23)
        box(graph,-7.56,s*2.73,8.45,2.83,.84,.86,.2)
        top_screw(-7.55,s*2.73,8.91)
    label(steelblue,(-8.11,0,8.85),'ION',1.13,'top')
    worn((-8,0,8.84),4.67,1.77,'top',4)
    box(steelblue,-21.74,0,5.33,3.4,4.22,1.19,.28)
    box(ivory,-21.74,0,5.92,2.59,3.79,.44,.14)
    for s in sides:
        top_screw(-21.75,s*1.44,6.17,.23)
    for i in range(3):box(opal,-21.13-i*.54,0,6.21,.26,1.67,.19)
    # Quarter-ring charge scale, aligned in local YZ about the crosshair.
    collar(void,-2.76,.79,5.54,4.71,z=11,n=12,start=201,end=339,edge=.14)
    for j in range(19):
        a=radians(-65+j*130/18)
        tick(ivory if j%3 else ice,-3.23,5.12*sin(a),11-5.12*cos(a),.14,.51 if not j%3 else .27,math.degrees(a))
    for j in range(5):
        x=16.8+j*2.33
        box(graph,x,0,6.42,1.92,6.47,.9,.27)
        for s in sides:box(plum,x,1.91*s,6.94,1.22,1.6,.36)
    for s in sides:
        box(graph,30,3.59*s,7,4.37,1.79,1.2,.28)
        top_screw(30,3.61*s,7.73,.37)
        box(ivory,30,2.44*s,8.9,3.75,.88,2.97,.28)
        tick(plum,28.06,s*2.44,9.63,.54,.73)
    for x in (27,29):collar(zinc,x,.62,5.24,4.64,n=10)
    for s in sides:
        cable=[(34,s*5.56,1.23),(53,s*6.49,1.33)]
        braid(*cable,.42,ice,28)

def micro_harpoon():
    dial_detail(-4.16,-6.31,5.52,2.12,ice)
    for s in sides:
        screw(-13.84,s*1.81,4.76,.32)
    worn((-19,-3.91,2.62),6.55,1.98,'side',9)
    # Exposed hawser, reeved through the butt to a sprung fairlead.
    for s in sides:
        for x in (-20,-12,-5):
            collar(void,x,1.51,1.39,.94,s*2.49,3.93,10,edge=.21)
            collar(bronze,x-.2,.45,1.53,1.37,s*2.49,3.93,10)
        braid((-19.65,2.53*s,4.02),(-11.62,2.59*s,4.11),1.29,graph,32)
        box(steelblue,-2.47,2.68*s,7.03,2.41,1.22,2.75,.2)
        screw(-3.79,s*2.73,7.2,.51)
        for i in range(4):tick(chart,-3.81,s*3.19,7.97+i*.36,.61,.14)
        for i in range(4):box(graph,-2.68+i*1.11,3.57*s,9.28,.74,.88,1.41,.15)
        plate(bronze,[(3,.52),(4.71,2.41),(8,3.42),(9,2.12),(7.97,.97)],9.86*s,.52,.16)
        recessed(6.2,s*10.24,2.37,.56)
        # Bolt heads pass through the central drum locking plate.
        spun(graph,8,10.24*s,2.44,1.17,1.27,'y',10)
        recessed(8,11*s,2.44,.88)
    box(steelblue,-18,0,2.87,9.59,3.57,3.14,.51)
    box(void,-18,0,4.48,9.71,2.98,1.26,.28)
    box(lagoon,-18,0,5.2,8.58,2.79,.51,.14)
    label(ivory,(-17.96,0,5.5),'25',1.18,'top')
    for j in range(3):
        box(void,-21.41+j*.71,0,5.57,.36,2.11,.22)
        box(bronze,-15.74+j*.71,0,5.57,.36,2.11,.22)
    box(graph,-11.44,0,4.11,4.65,7.55,3.14,.57)
    box(bronze,-11.52,0,5.73,3.76,7.69,.99,.22)
    box(void,-11.54,0,6.21,2.36,6.54,.51,.13)
    label(chart,(-11.44,0,6.52),'WINCH',1.13,'top')
    worn((-11.54,0,6.53),6.43,1.94,'top',7)
    for s in sides:
        top_screw(-11.4,3.31*s,6.37,.39)
        screw(-13.78,s*3.07,4.46,.38)
        box(void,-19.35,s*3.27,2.61,7,1.12,2.41,.36)
    label(ivory,(-19,-3.89,2.61),'PULL',1.34,'side')
    # Port-side tension lever and a ring of eye-facing bearings.
    latch(-3.31,5.11,4.32,lagoon,1.44)
    beam(void,(-1.2,2.56,5.45),(-2.43,5.17,4.4),1.18)
    for j in range(9):
        a=radians(-61+j*15.25)
        tick(rim,-2.28,2.98*sin(a),10.79-2.98*cos(a),.17,.44,math.degrees(a))
    for j in range(6):
        box(graph,16+j*2.83,0,5.93,2.41,6.79,1.11,.28)
        box(zinc,16+j*2.83,0,6.52,1.41,4.48,.26)
    for s in sides:
        for j in range(3):
            top_screw(16+j*5.66,s*2.91,6.54)
        run(chart,[(15,4.46*s,5.16),(21,4.84*s,5.13),(28,4.82*s,5.21)],.17)
    for x in (70,71.4,72.8):collar(bronze,x,.81,2.17,1.14,n=8)

def micro(name):
    {'bullpup':micro_bullpup,'breach':micro_breach,'ion':micro_ion,'harpoon':micro_harpoon}[name]()

def pivot(tag,items,stroke):
    base=bpy.data.objects.new(tag,None)
    kit.col.objects.link(base)
    base.parent=kit.root
    for ob in items:ob.parent=base
    if stroke is None:return
    for i in range(49):
        kick=sin(pi*i/10)**2 if i<=10 else 0
        drop=sin(pi*(i-14)/30)**2 if 14<=i<=44 else 0
        if stroke:
            base.location.x=-stroke*kick
        else:
            base.location=(-4*drop,-3*drop,-23*drop)
            base.rotation_euler.y=radians(15*drop)
        base.keyframe_insert('location',frame=i+1)
        base.keyframe_insert('rotation_euler',frame=i+1)
    scene.frame_set(1)

def build_weapon(factory,pose,x,z,stroke):
    name=factory.__name__
    group(name,(x,0,z))
    magazine,action=factory()
    micro(name)
    body=list(kit.col.objects)
    magazine()
    mag=[o for o in kit.col.objects if o not in body]
    action()
    bare=list(kit.col.objects)
    moving=[o for o in bare if o not in body and o not in mag]
    export('_mag',mag)
    export('_action',moving)
    export('_preview')
    arms(pose)
    gloveset=[o for o in kit.col.objects if o not in bare]
    export(objects=body+gloveset)
    for o in gloveset:o.hide_set(True);o.hide_render=True
    pivot(name+'_action',moving,stroke)
    pivot(name+'_mag',mag,0)
    pivot(name+'_hands',gloveset,None)
    # Arm attachment stays fixed. Only the mag drops.
    holder=bpy.data.objects[name+'_hands']
    holder.animation_data_clear()
    holder.location=(0,0,0);holder.rotation_euler=(0,0,0)
    kit.root['stroke_cm']=stroke
    kit.root['model']=22+len(new)
    new.append(name)
    scene.frame_set(1)

if __name__=='__main__':
    jobs=[(bullpup,'rifle',17,60,4),(breach,'shotgun',12,20,6),(ion,'rifle',3,-20,5),(harpoon,'lmg',0,-60,8)]
    for job in jobs:build_weapon(*job)
    scene.frame_start=1;scene.frame_end=48;scene.render.fps=24
    frame('Breakline',(31,0,0),(155,-725,157),175,(1450,1670))

