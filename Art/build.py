"""Blender factory for the relay arsenal. Run blender --background --factory-startup -P Art/build.py"""
import os, math, bpy, bmesh
from mathutils import Vector, Euler
from math import radians
from pathlib import Path
ROOT=Path(__file__).resolve().parent
OUT=ROOT.parent/'Content'/'Models'
OUT.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.unit_settings.length_unit='CENTIMETERS'
materials={}
def paint(name,color,metal=.5):
    m=bpy.data.materials.new(name)
    m['rgb']=tuple(bytes.fromhex(color))
    m.diffuse_color=[(c/255)**2.2 for c in m['rgb']]+[1]
    m.metallic=metal
    m.roughness=.38
    materials[name]=m
    return m
black=paint('Carbon','171f2a')
rubber=paint('Rubber','0b111a',.1)
steel=paint('Chrome','a9b7bf')
gun=paint('Phosphate','374658')
gray=paint('Alloy','607183')
white=paint('Ceramic','e4dfcb',.1)
orange=paint('Tangerine','ff6532',.2)
gold=paint('Sunflower','ffb739')
blue=paint('Coolant','37faff',0)
red=paint('Flare','ff252e',0)
wood=paint('Walnut','a54b2d',.1)
teal=paint('Marine','1a8386',.3)
olive=paint('Lichen','757e58',.3)
navy=paint('Ultramarine','395391',.3)
def group(name,location):
    global root,col
    col=bpy.data.collections.new(name)
    scene.collection.children.link(col)
    root=bpy.data.objects.new(name,None)
    col.objects.link(root)
    root.location=location
    root.empty_display_size=2

def solid(color,pos,size,bev=0,rot=(0,0,0),sides=0):
    bm=bmesh.new()
    if not sides: bmesh.ops.create_cube(bm,size=1)
    else: bmesh.ops.create_cone(bm,cap_ends=True,cap_tris=False,segments=sides,radius1=.5,radius2=.5,depth=1)
    bmesh.ops.scale(bm,vec=size,verts=list(bm.verts))
    if bev:
        bmesh.ops.bevel(bm,geom=list(bm.edges),offset=min(bev,min(size)*.4),segments=1,affect='EDGES',clamp_overlap=True)
    bm.normal_update()
    mesh=bpy.data.meshes.new(color.name)
    bm.to_mesh(mesh)
    bm.free()
    mesh.materials.append(color)
    ob=bpy.data.objects.new(color.name,mesh)
    col.objects.link(ob)
    ob.parent=root
    ob.location=pos
    ob.rotation_euler=Euler(tuple(map(radians,rot)))
    return ob
def box(c,x,y,z,w,d,h,b=0,a=0):
    return solid(c,(x,y,z),(w,d,h),b,(0,a,0))
def tube(c,x,y,z,l,r,axis='x',n=12):
    return solid(c,(x,y,z),(r*2,r*2,l),0,dict(x=(0,90,0),y=(90,0,0),z=(0,0,0))[axis],n)

def export(tag="",objects=None):
    bpy.context.view_layer.update()
    count=0
    with open(OUT/(root.name+tag+'.tri'),'w',newline='\n') as f:
        for o in col.objects if objects is None else objects:
            if o.type!='MESH':continue
            m=o.data
            m.calc_loop_triangles()
            prefix=' '.join(map(str,m.materials[0]['rgb']))
            for t in m.loop_triangles:
                vs=[o.matrix_local@m.vertices[i].co for i in reversed(t.vertices)]
                assert (vs[2]-vs[0]).cross(vs[1]-vs[0]).length>1e-6
                f.write(prefix+' '+' '.join(f'{a:.3f}'.rstrip('0').rstrip('.') for v in vs for a in v)+'\n')
                count+=1
    print(root.name+tag,count,'triangles')

def segment(c,a,b,r,d=None):
    a,b=Vector(a),Vector(b)
    ob=solid(c,(a+b)/2,(r,d or r,(b-a).length),min(.17*r,.2*(b-a).length))
    ob.rotation_euler=(b-a).to_track_quat('Z','Y').to_euler()
def sleeve(wrist,elbow):
    a,b=Vector(wrist),Vector(elbow)
    def p(t): return a.lerp(b,t)
    segment(black,p(-.08),p(.4),7.8)
    segment(gun,p(.25),b,11,12)
    segment(rubber,p(.12),p(.32),10)
    segment(teal,p(.18),p(.24),10.4)
    segment(gray,p(.34),p(.66),11.2,12.4)
    segment(black,p(.65),p(.72),11.6,12.6)
    segment(steel,p(.77),p(.8),11.5,12.5)
    box(black,*p(.21)+Vector((0,0,3.9)),5,5,2,.6)
    # Exposed armored wrist display with a four-segment power readout.
    u=p(.23)+Vector((0,0,4.73))
    tube(gray,*u,1.74,3.12,'z',12)
    tube(black,*(u+Vector((0,0,.93))),.47,2.66,'z',12)
    for j in range(4):
        box(blue if j<3 else teal,*(u+Vector((-1.5+j,0,1.21))),.6,2.8,.2)
    for j in range(3):
        segment(black,p(.41+j*.067),p(.434+j*.067),11.55,12.64)
    for side in (-1,1):
        segment(gray,p(.32)+Vector((0,side*4,2)),p(.68)+Vector((0,side*4,2)),1.3)
    segment(black,p(.62),p(.72),11.68,12.59)
def gloves(name):
    # Right firing hand
    sleeve((-6,4,-9),(-29,17,-24))
    box(black,-3,3,-6,8,5,9,1.2,-18)
    box(gray,-3,5,-6,6.5,2,6,.6,-18)
    for j in range(3):
        box(rubber,2-j*.6,0,-5.6-1.9*j,3.3,6.7,2,.61)
        box(gun,.5-j*.6,-2.9,-5.6-1.9*j,4,2,2,.46)
    segment(black,(0,3,-3),(3,0,-2.7),2.15)
    segment(black,(-6,1,-5),(-3,-3,-2.7),2.7)
    if name=='pistol':
        sleeve((-4,-6,-10),(-28,-20,-26))
        box(black,-2,-4.7,-7,9,4,8,1)
        box(gun,-2,-6.4,-7,6,1.3,5,.6)
        for j in range(3):box(black,3,-.9,-5.4-2*j,3,9,1.92,.55)
        segment(gray,(-5,-5,-3),(4,-4,-2),2.4)
        return
    x=dict(rifle=22,ak=27,lmg=28,shotgun=32,smg=22,sniper=33)[name]
    vertical=name in ('rifle','smg')
    sleeve((x-3,-8,-8),(-11,-25,-28))
    box(black,x,-4,-5,9,5,7,1.4)
    box(gun,x,-6,-5,6,2,5,.7)
    for j in range(4):
        box(gray,x+3-j*1.87,-6.91,-4.16,1.69,1.55,3,.43,8)
        box(black,x+3-j*1.87,-7.7,-4.16,.86,.33,1.97,.12,8)
    segment(teal,(x-3,-7.18,-6.83),(x+2,-7.18,-6.83),.55)
    segment(black,(x-3,-4,-4),(x+2,-4,.5),2.9)
    segment(gray,(x+2,-4,.5),(x+5,-4,1),2.4)
    for j in range(4):
        if vertical:
            box(black,x+2.85,0,-2.85-1.9*j,2.9,7,1.88,.6)
            box(gun,x+2.7,-3.25,-2.85-1.9*j,2.3,2,1.65,.4)
            box(black,x+1,2.7,-2.85-1.9*j,4.4,2.3,1.9,.5)
        else:
            box(black,x+3-j*2,-.2,-3.1,1.95,8,2.7,.55)
            box(black,x+3-j*2,3.7,-2.1,1.95,2.3,4.4,.55)
            box(gun,x+3-j*2,3.7,-1.3,1.76,2.4,2.3,.4)

def weapon(id,name,length,color):
    group(name,(-150,0,199-id*34))
    short=name=='pistol'
    ak=name=='ak'
    heavy=name=='lmg'
    pump=name=='shotgun'
    d=3.3 if heavy else 2.6
    end=dict(pistol=16,smg=28,rifle=44,ak=45,shotgun=54,sniper=51,lmg=48)[name]
    # Rear furniture and shock pad
    if not short:
        tube(gun,-15,0,2,19,1.9)
        box(wood if ak else gun,-21,0,.5,16,4.3,6,.6,-8)
        box(black,-28,0,-.7,2.2,5.5,10,.45,-7)
        box(rubber,-29,0,-1,1,5.6,9,.25,-7)
        box(wood if ak else black,-19,0,3.5,14,4.6,2,.42)
        for x in [-15,-17,-19]: box(gray,x,0,4.53,.6,3,.15)
    # Grip, guard and trigger
    box(rubber,-3,0,-6,4.5,3.8,12,.5,-16)
    box(color,-3,0,-6,3.4,4,8.5,.35,-16)
    for i in range(5): box(black,-2-i*.38,0,-3.3-i*1.35,2.6,4.1,.38,0,-10)
    box(gun,-4.6,0,-11.6,5.6,4.4,1.7,.3,-10)
    box(black,2.4,0,-4.5,7.8,1.3,.65,.15)
    box(black,6,0,-2.5,.8,1.3,4.9,.13,6)
    box(steel,2.1,0,-1.8,.8,.9,3,.15,20)
    # Receiver
    box(black,5,0,1,23,d*2,5,.45)
    box(color,5,0,3.1,23.8,d*2+.26,5.3,.65)
    box(gun,5,0,5.6,22,4.3,1.25,.25)
    for side in [-1,1]:
        y=side*(d+.16)
        box(black,5,y,3.7,11,.25,1.9,.1)
        box(gray,7,y*1.055,3.75,6,.17,1.2)
        box(steel,5,y*1.09,3.8,1,.25,.94)
        for x in [-4,14]:
            tube(black,x,y,2,.36,.65,'y',8)
            tube(steel,x,y*1.08,2,.23,.32,'y',6)
        for j in range(3): box(black,-2.8+j*.9,y,4,.46,.17,2.1,0,-20)
        box(gun,1.4,y,1.55,4,.45,1,.12,10)
        box(blue,.3,y*1.09,1.72,1.15,.2,.48)
    before_mag=set(col.objects)
    if heavy:
        tube(gun,12,0,-6,11,7,'y',16)
        tube(black,12,0,-6,11.6,5.8,'y',16)
        tube(color,12,0,-6,12,4.6,'y',16)
        tube(gray,12,0,-6,12.4,2,'y')
        for i in range(8):
            a=i*math.pi/4
            tube(steel,12+3.5*math.cos(a),0,-6+3.5*math.sin(a),12.4,.41,'y',6)
        for i in range(5):
            tube(gold,11,-4.3-i*.48,1-i*1.35,5,.62)
            tube(wood,14,-4.3-i*.48,1-i*1.35,1.4,.53)
            tube(black,10,-4.3-i*.48,1-i*1.35,.82,.68)
    elif not short and not pump:
        for j in range(3):
            x=11+j*(1.7 if ak else .65)
            z=-3-j*4.4
            tilt=5+j*(14 if ak else 4)
            box(black,x,0,z,7,4.25,5.8,.33,tilt)
            box(gun,x,0,z,5.7,4.45,3.6,.2,tilt)
            for xx in (-1.85,0,1.85):
                box(black,x+xx,0,z,1,4.64,3.35,.1,tilt)
                if not xx:
                    box(gold,x,0,z,.72,4.73,2.55,.1,tilt)
        box(color,x+1,0,z-2.2,7.6,4.55,1.5,.18,tilt)
    magazine=[o for o in col.objects if o not in before_mag]
    # Fore-end, rails, heat shield
    if not short:
        mid=(end+16)*.5
        box(black,mid,0,2.55,end-15,4.1,5.6,.36)
        if pump: tube(gray,35,0,-1.2,56,1.55)
        box(wood if ak or pump else color,mid,0,.4,end-17,d*2+.7,4.8,.55)
        for i in range(int((end-19)/3)):
            x=19+3*i
            if pump: box(black,x,0,-.5,1,6.35,4,.21)
            else:
                box(rubber,x,0,.7,1.9,d*2+.83,1.55,.13,15)
                box(steel,x,0,4,1,4.22,.65)
        if ak:
            tube(gun,35,0,5,37,1.4)
            tube(wood,28,0,4.8,18,2.2)
        elif not pump:
            for j in range(-3,int(end)-1,2):box(black,j,0,6.3,1.32,3.6,.8,.1)
        if name in ['rifle','smg']: box(black,22,0,-5.3,4,4.45,9,.5,12)
    tube(black,(length+end)/2,0,2.5,length-end+.1,1.54 if pump else 1.18)
    tube(gun,end,0,2.5,3.3,2.36)
    tube(gray,end+2,0,2.5,1,1.84)
    tube(gun,length-3,0,2.5,6,1.9)
    tube(rubber,length+.015,0,2.5,.08,1.24)
    for i in range(3): tube(black,length-1-i*1.65,0,2.5,.8,2.02)
    tube(color,length-6,0,2.5,1.3,1.57)
    # Sights
    if name=='sniper':
        box(black,7,0,7,13,4,3,.4)
        tube(black,8,0,11,28,3)
        for x in [-3,19]:
            tube(gun,x,0,11,6,4)
            tube(color,x,0,11,1.5,4.13)
        tube(rubber,-6,0,11,.5,3.7)
        tube(teal,-6.31,0,11,.35,3.1)
        tube(gray,8,0,14,3,2,'z')
        tube(black,8,0,15.5,2,2.6,'z')
    else:
        front=length-8 if ak else end
        tube(black,front,0,2.5,2.2,2.1)
        box(black,front,0,5.7,2,2,5,.15)
        box(blue,front,0,8.75,.67,.54,1.6)
        box(black,-3,0,6.85,3.2,5.8,1.7,.3)
        for s in (-1,1):
            box(gun,-3,s*2.28,8.2,2,1.2,2.8,.16)
            box(blue,-4.04,s*2.28,8.9,.16,.6,.47)
        if name in ['smg','rifle','lmg']:
            box(black,7,0,7.25,7,6,1.5,.23)
            for s in (-1,1):
                box(gray,7,3*s,9.75,3.5,.62,5,.19)
                tube(black,7,3*s,8.2,1.4,1,'y')
            box(gun,7,0,12.25,3.5,6.6,.6,.17)
            box(orange,4.8,0,8,1,2.2,.36)
    # Receiver machining, fire selector, strain relief and witness marks.
    for sign in (-1,1):
        yy=(d+.27)*sign
        for j in range(4):
            box(gray,-5.75+j*.65,yy,3.65,.23,.23,2.33,0,-12)
        box(black,10.8,yy,1.7,4.4,.19,1.38,.06)
        for j in range(1+id):
            box(steel,9.2+.5*j,yy+sign*.12,1.72,.24,.14,.72,0,-17)
        tube(black,-1.6,yy,.68,.56,.72,'y',8)
        box(gray,-1.2,yy+.3*sign,.87,1.75,.24,.44,.09,-23)
        tube(red,-2.2,yy,1.6,.31,.19,'y',8)
    # Rear face and spring-loaded charging levers visible from the player's camera.
    box(black,-6.83,0,3.24,.27,4.15,3.29,.1)
    box(gray,-7.04,0,4.18,.28,4.57,.78,.06)
    for j in range(3):
        box(blue,-7.07,j*.7-.7,4.2,.26,.43,.26)
    if not short:
        tube(black,-9,0,2,1.5,2.25)
        tube(gray,-10,0,2,.46,2.02)
        for sign in (-1,1):
            box(black,-15,sign*2.16,1,8,.52,1.88,.16,-9)
            for j in range(3):
                tube(steel,-17+j*2,sign*2.45,.63+j*.29,.26,.36,'y',6)
            box(black,-23,sign*2.2,-1.5,5,.32,2.2,.13)
            tube(gray,-24,sign*2.44,-1.5,.31,.59,'y',8)
    if name=='pistol':
        box(black,12,0,-1.31,9,4.78,3.37,.55)
        tube(gun,14,0,-1.41,7,1.86)
        tube(steel,17.62,0,-1.41,.5,1.36)
        tube(blue,18,0,-1.41,.4,1.08)
        tube(gun,20,0,2.5,6.4,2.46,'x',8)
        for j in range(3):
            box(black,18+j*1.6,0,3.8,.78,4.61,.8,0,20)
    elif pump:
        box(black,4,-3.06,2.68,16,.91,4.6,.26)
        for j in range(6):
            x=-2.35+j*2.48
            tube(wood,x,-4.22,2.68,5.67,1.04,'z',10)
            tube(gold,x,-4.22,5.43,1.16,1.11,'z',10)
            tube(steel,x,-4.22,6.04,.14,.55,'z',8)
            tube(black,x,-4.22,2.28,1.46,1.14,'z',10)
        for j in range(5):
            box(gun,22+j*5,0,5.68,4,5.19,.86,.19)
    elif name=='sniper':
        for sign in (-1,1):
            segment(gun,(43,sign*2.2,0),(64,sign*3.4,-3),1.7)
            segment(black,(61,sign*3.23,-2.5),(69,sign*3.65,-3.65),2.1)
            tube(gray,43,sign*3.4,0,2,1.6,'y',8)
            tube(gun,8,sign*3.54,11,3,2,'y')
            tube(gray,8,sign*5.08,11,.63,1.54,'y')
        for j in range(11):
            tube(black,70+j*1.45,0,2.5,.88,2.28)
        tube(gun,77,0,2.5,19,1.95)
        tube(steel,67,0,2.5,1.97,2.43)
        for j in range(8):
            a=math.pi*j/4
            tube(black,-6.1,3.43*math.cos(a),11+3.43*math.sin(a),.74,.36,'x',6)
        box(black,-6.55,0,11,.16,.14,5.85)
        box(black,-6.55,0,11,.16,5.85,.14)
        tube(red,-6.69,0,11,.13,.28,'x',6)
    elif heavy:
        for side in (-1,1):
            box(black,32,side*3.57,3.6,23,.81,3.69,.17)
            for j in range(8):
                box(gray,22+j*2.8,side*4.1,3.62,1.4,.44,2.89,.09,-22)
        for x in (22,37):
            box(black,x,-3.7,6.2,2.1,2.3,6,.37)
        box(gun,29.5,-3.7,8.76,17,2.66,2.58,.38)
        for j in range(6):box(black,24+j*2,-3.7,8.76,.92,2.84,2.74,.16)
    elif ak:
        tube(gun,5,0,4.65,22,2.55)
        for j in range(5):
            tube(black,1+j*3.3,0,4.65,.77,2.71)
        for sign in (-1,1):
            for j in range(5):
                segment(black,(19+j*3,sign*2.63,1.99),(21+j*3,sign*2.8,2.25),.44)
        for x in (20,35,43):
            box(gun,x,0,2.09,1.5,6.2,7.58,.28)
        tube(black,9,-4.2,4.4,4.34,.55,'y')
        box(gray,9,-6.3,4.4,3.1,1.22,1.29,.17)
    else:
        # Rail-mounted rangefinder and braided switch cable.
        xx=34 if name=='rifle' else 20
        box(black,xx,-3.6,3,11,3.7,3.97,.64)
        box(color,xx,-5.41,3,8.65,.64,2.7,.17)
        tube(gray,xx+5,-3.9,3,3,1.64)
        tube(blue,xx+6.6,-3.9,3,.44,1.28)
        for j in range(4):
            box(black,xx-3+j*1.66,-5.68,3,.8,.42,1.7,0,-17)
        points=[(xx-4,-4,3),(xx-8,-4.9,3.8),(xx-11,-4.65,5.28),(xx-14,-2.8,5.7),(xx-15,-1.5,5.7)]
        for a,b in zip(points,points[1:]):
            segment(black,a,b,.67)
        if name=='smg':
            tube(gun,35,0,2.5,13,2.62)
            for j in range(5):tube(black,30+j*2.2,0,2.5,.71,2.81)
            box(teal,-18,0,1.8,11,5.42,3.11,.48)
    export('_preview')
    previous=set(col.objects)
    gloves(name)
    if magazine:
        export('_mag',magazine)
    export(objects=[o for o in col.objects if o not in magazine])
    for part in set(col.objects)-previous:
        part.hide_render=True
        part.hide_set(True)
if __name__=='__main__':
    for index,item in enumerate([('rifle',61,white),('pistol',24,orange),('shotgun',72,gold),('lmg',68,olive),('smg',42,teal),('sniper',90,navy),('ak',65,gun)]):weapon(index,*item)
    
    # Sentinel: center of mass at waist, independent leg and shoulder pivots.
    group('body',(0,0,85))
    box(black,0,0,1,27,40,18,4)
    box(gun,6,0,2,28,32,16,4)
    tube(steel,0,0,21,33,12,'z')
    for z in (11,17,23):
        tube(black,0,0,z,4,15,'z')
        box(gray,13,0,z,9,26,4,1)
    box(black,-2,0,44,35,47,42,7)
    box(gun,-7,0,52,36,61,30,6)
    box(gray,-23,0,44,18,37,42,4)
    for s in [-1,1]:
        box(orange,10,s*16,51,25,28,31,5,-12)
        box(gun,16,s*19,33,16,19,14,3,-15)
        box(black,22,s*18,51,5,17,12,2,-12)
        for i in range(3): box(steel,23+i,s*18,47+4*i,4,14,1.6,0,-12)
        tube(black,-23,s*20,57,35,6,'z',8)
        tube(gray,-23,s*20,72,5,7,'z',8)
        tube(orange,-23,s*20,63,4,6.1,'z',8)
        tube(gray,0,s*29,53,19,11,'y',8)
    box(gun,19,0,45,13,17,31,3,-8)
    tube(black,25,0,47,5,10,'x',8)
    tube(orange,28,0,47,2,7,'x',8)
    tube(gold,29,0,47,2,4,'x',8)
    tube(black,4,0,69,15,11,'z')
    # Recessed visor, helmet and sensor vane
    box(gun,6,0,83,29,31,27,5)
    box(white,8,0,90,30,34,16,4)
    box(black,18,0,84,14,31,13,3)
    box(red,25,0,85,2.2,26,5,1)
    box(gold,26.3,0,85,1,11,2)
    box(gray,19,0,75,10,20,10,2,-10)
    for s in [-1,1]:
        tube(black,4,s*16,83,5,8,'y',8)
        tube(orange,4,s*19,83,2,6,'y',8)
        box(black,24,s*5,75,2,3,6,.5,-10)
    tube(gun,-1,17,96,19,1,'z',6)
    tube(red,-1,17,105,3,1.4,'z',6)
    export()
    
    group('arm',(0,-36,138))
    tube(black,0,0,0,19,12,'y',10)
    box(orange,1,0,3,30,23,24,4)
    box(white,1,0,10,31,24,7,2)
    tube(gun,0,0,0,25,8,'y',8)
    tube(black,0,0,0,26,5,'y',8)
    box(black,-3,0,-17,14,15,26,2,9)
    box(gray,2,0,-17,9,17,19,2,9)
    tube(black,-5,0,-31,18,9,'y',8)
    tube(steel,-5,0,-31,19,5,'y',8)
    box(gun,9,0,-37,31,17,18,3,16)
    box(orange,10,0,-31,22,18,9,2,16)
    for i in range(3): box(black,3+i*5,0,-35-i,2,19,7,0,16)
    box(black,25,0,-41,14,15,17,2)
    for z in (-37,-45):
        tube(gray,34,0,z,14,4,'x',8)
        tube(black,40,0,z,7,5,'x',8)
        tube(red,44,0,z,1,3,'x',8)
    export()
    group('leg',(0,-17,85))
    tube(black,0,0,0,23,10,'y',8)
    box(gun,4,0,-19,20,20,35,4,-12)
    box(white,11,0,-19,13,21,26,3,-12)
    tube(black,8,0,-38,21,11,'y',8)
    tube(gray,8,0,-38,23,7,'y',8)
    box(orange,17,0,-38,11,19,18,3)
    box(black,1,0,-55,17,15,36,3,22)
    box(gray,6,0,-56,17,18,28,3,22)
    box(orange,13,0,-53,6,17,16,1,22)
    for i in range(3): box(black,14-2*i,0,-55-5*i,7,19,2,0,22)
    tube(black,-5,0,-73,19,8,'y',8)
    box(gun,3,0,-78,35,22,12,3)
    box(rubber,3,0,-82,37,23,6,1)
    box(orange,16,0,-77,14,22,8,2,9)
    export()
    for limb,loc in [('arm',(0,36,138)),('leg',(0,17,85))]:
        duplicate=bpy.data.objects.new('preview_'+limb,None)
        duplicate.instance_type='COLLECTION'
        duplicate.instance_collection=bpy.data.collections[limb]
        duplicate.location=(0,loc[1]*2,0)
        scene.collection.objects.link(duplicate)
    camera=bpy.data.objects.new('Arsenal preview',bpy.data.cameras.new('Arsenal preview'))
    scene.collection.objects.link(camera)
    scene.camera=camera
    camera.location=(135,-460,190)
    camera.rotation_euler=(Vector((-65,0,90))-camera.location).to_track_quat('-Z','Y').to_euler()
    camera.data.type='ORTHO'
    camera.data.ortho_scale=358
    scene.render.engine='BLENDER_WORKBENCH'
    scene.display.shading.light='STUDIO'
    scene.display.shading.color_type='MATERIAL'
    scene.display.shading.show_cavity=True
    scene.display.shading.cavity_type='WORLD'
    scene.display.shading.show_specular_highlight=True
    scene.display.shading.background_type='WORLD'
    scene.world=bpy.data.worlds.new('Studio')
    scene.world.color=(.034,.047,.061)
    scene.view_settings.view_transform='Standard'
    scene.view_settings.exposure=.78
    scene.render.resolution_x=1792
    scene.render.resolution_y=1440
    scene.render.resolution_percentage=100
    scene.render.filepath='//Arsenal.png'
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            space=area.spaces.active
            space.region_3d.view_perspective='CAMERA'
            space.overlay.show_overlays=False
            space.shading.color_type='MATERIAL'
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'Arsenal.blend'))
    bpy.ops.render.render(write_still=True)
    

