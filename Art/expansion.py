"""Fluxfall Blender expansion. Invoke with Blender 5.3 --background -P Art/expansion.py -- 6 (or 7)."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import build as kit
from build import *
from math import sqrt,sin,cos,pi
cobalt=paint('Cobalt','2252ce')
copper=paint('Copper','db7741')
laser=paint('Magenta beam','ff20bc')
violet=paint('Amethyst','8c42df')
amethyst=paint('Crystal core','cdb8ff')
jade=paint('Jade','2ccd80')
moss=paint('Juniper','0b7355')
ash=paint('Charcoal','252635')
sand=paint('Sandstone','ddbe7b')
sky=paint('Solar blue','278ed8')
ink=paint('Ink','0c1020')
flame=paint('Ember','bd230f')
sides=(-1,1)

def beam(c,a,b,r,tip=None,n=8):
    a,b=Vector(a),Vector(b)
    v=b-a
    obj=solid(c,(a+b)*.5,(2*r,2*r,v.length),0,sides=n)
    if tip is not None:
        for vert in obj.data.vertices:
            if vert.co.z>0:
                vert.co.x*=tip/r
                vert.co.y*=tip/r
    obj.rotation_euler=v.to_track_quat('Z','Y').to_euler()
    return obj
def skin(c,rings,n=10):
    """Loft elliptical sections in ascending local Z to form a faceted, tapered shell."""
    verts=[]
    for x,y,z,rx,ry in rings:
        for i in range(n):
            a=(i+.5)*2*pi/n
            verts.append((x+rx*cos(a),y+ry*sin(a),z))
    faces=[list(reversed(range(n))),list(range(len(verts)-n,len(verts)))]
    for j in range(0,len(verts)-n,n):
        for i in range(n):
            k=(i+1)%n
            faces += [(j+i,j+k,j+n+k,j+n+i)]
    mesh=bpy.data.meshes.new(c.name)
    mesh.from_pydata(verts,[],faces)
    mesh.materials.append(c)
    ob=bpy.data.objects.new(c.name,mesh)
    kit.col.objects.link(ob)
    ob.parent=kit.root
    return ob
def shield(c,x,y,z,outline,depth):
    """Planar YZ silhouette. Outward faces corrected before export."""
    verts=[(x+d,y+u,z+v) for d in (-depth/2,depth/2) for u,v in outline]
    n=len(outline)
    faces=[list(reversed(range(n))),list(range(n,2*n))]
    for i in range(n):
        j=(i+1)%n
        faces.append([i,j,n+j,n+i])
    mesh=bpy.data.meshes.new(c.name)
    mesh.from_pydata(verts,[],faces)
    bm=bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bm.to_mesh(mesh)
    bm.free()
    mesh.materials.append(c)
    ob=bpy.data.objects.new(c.name,mesh)
    kit.col.objects.link(ob)
    ob.parent=kit.root
    return ob

def hoop(c,x,y,z,r,w,d,n=20):
    for i in range(n):
        a=2*pi*i/n
        solid(c,(x,y+r*cos(a),z+r*sin(a)),(d,w,2*r*math.tan(pi/n)*1.016),0,(360*i/n,0,0))
def front(x,y,z,r,c):
    tube(ink,x,y,z,r*.53,r*1.18,'x',10)
    tube(c,x+.31*r,y,z,r*.34,r,'x',10)
    tube(ink,x+.52*r,y,z,r*.16,r*.48,'x',10)
def diamond(x,y,z,r,c):
    shield(c,x,y,z,[(0,r),(-r*.7,0),(0,-r),(r*.7,0)],2)
def frame(title,look,eye,extent,pixels):
    cam=bpy.data.objects.new(title,bpy.data.cameras.new(title))
    scene.collection.objects.link(cam)
    scene.camera=cam
    cam.location=eye
    cam.rotation_euler=(Vector(look)-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.type='ORTHO'
    cam.data.ortho_scale=extent
    cam.data.clip_end=5000
    scene.render.engine='BLENDER_WORKBENCH'
    scene.display.shading.light='STUDIO'
    scene.display.shading.color_type='MATERIAL'
    scene.display.shading.show_cavity=True
    scene.display.shading.cavity_type='WORLD'
    scene.display.shading.show_specular_highlight=True
    scene.display.shading.background_type='WORLD'
    scene.world=bpy.data.worlds.new('Studio')
    scene.world.color=(.023,.035,.052)
    scene.view_settings.view_transform='Standard'
    scene.view_settings.exposure=.85
    scene.render.resolution_x,scene.render.resolution_y=pixels
    scene.render.resolution_percentage=100
    scene.render.filepath='//'+title+'.png'
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            space=area.spaces.active
            space.clip_end=5000
            space.region_3d.view_perspective='CAMERA'
            space.overlay.show_overlays=False
            space.shading.color_type='MATERIAL'
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/(title+'.blend')))
    bpy.ops.render.render(write_still=True)

class Rig:
    pivots={'body':(0,0,85),'arm':(0,-36,138),'leg':(0,-17,85),'core':(30,0,130)}
    def __init__(self,name,y,lift):
        self.name=name
        self.root=bpy.data.objects.new(name,None)
        scene.collection.objects.link(self.root)
        self.root.location=(0,y,lift)
        self.parts={}
    def part(self,tag):
        group(self.name+'_'+tag,self.pivots[tag])
        kit.root.parent=self.root
        self.parts[tag]=kit.root
        self.tag=tag
    def end(self):
        export()
        if self.tag in ('arm','leg'):
            obj=kit.root.copy()
            kit.col.objects.link(obj)
            obj.location.y*=-1
            obj.name=kit.root.name+'_right'
            self.parts[self.tag+'_right']=obj
            for item in list(kit.root.children):
                clone=item.copy()
                kit.col.objects.link(clone)
                clone.parent=obj
    def animate(self):
        # Keep the exported pivots local. Only their parents are animated.
        flying=self.name in ('hornet','oracle','specter','wasp')
        amplitudes={'bastion':19,'scorpion':31,'specter':32,'sapper':27,'monk':24,'wasp':43,'hydra':23,'regent':32,'warden':15,'hornet':27,'reaper':42,'medic':25,
                    'kraken':27,'pharaoh':16,'forge':43,'oracle':37}
        baked={}
        for tag,parent in self.parts.items():
            if tag.startswith('leg') and not flying:
                baked[tag]=[child.matrix_local@v.co for child in parent.children for v in child.data.vertices]
        for frame_num in range(1,50,3):
            t=(frame_num-1)/48
            phase=2*pi*t
            stride=sin(phase)
            attack=sin(pi*t)**4
            core=self.parts['core']
            core.rotation_euler.x=phase
            core.keyframe_insert('rotation_euler',frame=frame_num)
            for sign,tail in [(-1,''),(1,'_right')]:
                arm=self.parts['arm'+tail]
                leg=self.parts['leg'+tail]
                if flying:
                    arm.rotation_euler.x=sign*radians(amplitudes[self.name])*sin(phase*3)
                    leg.rotation_euler.y=radians(14*stride)
                    leg.rotation_euler.x=sign*radians(9*attack)
                else:
                    angle=radians(16)*sign*stride
                    leg.rotation_euler.y=angle
                    # Lift the returning shoe, keep the other sole level with the ground.
                    low=min((leg.rotation_euler.to_matrix()@v).z for v in baked['leg'+tail])
                    leg.location.z=-low+5*max(0,sign*cos(phase))*sin(phase)**2
                    leg.keyframe_insert('location',frame=frame_num)
                    arm.rotation_euler.y=-angle*.73-radians(amplitudes[self.name])*attack
                    arm.rotation_euler.x=sign*radians(12*attack)
                arm.keyframe_insert('rotation_euler',frame=frame_num)
                leg.keyframe_insert('rotation_euler',frame=frame_num)
            if flying:
                self.root.location.z=15+8*stride
                self.root.keyframe_insert('location',frame=frame_num)
        scene.frame_start=1
        scene.frame_end=48
        scene.render.fps=24
    def core(self,boss):
        self.part('core')
        r=15 if boss else 9
        tube(ink,-3,0,0,8,r*1.08,'x',12)
        tube(gold,-.2,0,0,3,r,'x',12)
        tube(ink,1.4,0,0,2,r*.87,'x',12)
        tube(red,2.8,0,0,3,r*.7,'x',12)
        tube(orange,4.5,0,0,1,r*.43,'x',10)
        tube(red,5.5,0,0,2,r*.3,'x',10)
        for j in range(3):
            a=2*pi*j/3
            solid(white,(2.5,r*.97*cos(a),r*.97*sin(a)),(3,r*.27,r*.42),.32,(j*120,0,0))
        self.end()
    def spine(self,c,bulky=False):
        box(ash,0,0,2,24,39,18,4)
        tube(gray,0,0,20,34,12,'z')
        for i in range(3):
            tube(ink,0,0,10+i*6,4,15,'z')
            box(c,15,0,10+i*6,3,10+i*3,2)
        for s in sides:
            beam(gray,(0,s*11,2),(-10,s*21,41),4)
            tube(ink,0,s*30,53,22,10,'y',10)
        skin(c,[(0,0,21,15,17),(0,0,34,21,26),(0,0,55,24,35 if bulky else 30),(0,0,66,14,22)],12)
        tube(ink,20,0,45,12,18 if bulky else 12,'x',12)
        tube(gun,0,0,68,16,11,'z')
    def shin(self,c,big=False):
        self.part('leg')
        w=13 if big else 9
        tube(black,0,0,0,w*2,10,'y',8)
        skin(gun,[(8,0,-36,8,w*.7),(2,0,-12,12,w),(0,0,-3,10,w*.8)])
        segment(c,(10,0,-6),(16,0,-28),w*.85,1.7*w)
        tube(ink,8,0,-37,2*w+1,10,'y',8)
        tube(gray,8,0,-37,2*w+3,6,'y',8)
        skin(c,[(-5,0,-76,9,w*.7),(0,0,-56,14,w),(8,0,-43,13,w*1.03),(10,0,-34,10,w*.75)])
        for s in sides:
            beam(black,(-2,s*w*.8,-32),(-14,s*w*.8,-67),3)
            beam(steel,(-6,s*w*.8,-41),(-10,s*w*.8,-56),3.25)
        box(ink,18,0,-37,7,w*1.4,9,1)
        box(blue if c!=ash else laser,22,0,-37,1,w,2)
        for i in range(3):
            box(black,14-2*i,0,-49-5*i,4,w*1.4,2,0,19)
        box(ink,3,0,-80,38,w*2+3,10,2)
        box(gun,13,0,-76,24,2*w+3,12,2,8)
        box(steel,21,0,-77,9,2*w+3,9,1.5)
        self.end()

def warden(r):
    r.part('body')
    r.spine(cobalt)
    for s in sides:
        segment(ink,(19,12*s,35),(12,28*s,60),9)
        segment(gold,(21,12*s,35),(15,28*s,60),5)
        box(black,-16,20*s,51,14,14,48,3)
        box(cobalt,-16,20*s,71,15,15,13,2)
    box(ink,6,0,81,36,36,27,5)
    box(cobalt,3,0,91,38,38,14,4)
    box(steel,22,0,86,9,38,3,1)
    box(blue,24,0,82,3,31,5)
    box(gray,23,0,71,10,31,12,2)
    for i in range(-3,4): box(black,28,i*4,71,2,2,8)
    tube(gold,0,0,84,39,7,'y')
    r.end()
    r.shin(cobalt,True)
    r.part('arm')
    tube(ink,0,0,0,25,12,'y')
    segment(gun,(0,0,0),(-5,0,-25),17)
    segment(black,(-5,0,-25),(28,0,-19),17)
    tube(gray,-5,0,-25,22,9,'y')
    outline=[(-17,32),(-9,42),(9,42),(17,32),(17,-28),(8,-43),(-8,-43),(-17,-28)]
    shield(black,29,0,-19,outline,11)
    shield(cobalt,35,0,-19,[(y*.92,z*.96) for y,z in outline],4)
    box(ink,37.5,0,5,3,29,15,1)
    box(blue,39,0,5,1,23,5)
    for z in (-17,-28):
        for s in sides: segment(gold,(38,0,z),(38,14*s,z+8),4)
    for s in sides: box(steel,37,15*s,-22,4,3,46,1)
    for y in (-11,11):
        for z in (8,-44):
            tube(gray,39,y,z,2,1.6,'x',6)
    box(gun,37,0,-50,4,17,6,1)
    r.end()

def hornet(r):
    r.part('body')
    skin(ink,[(-9,0,-22,6,8),(-9,0,6,17,21),(0,0,39,27,29),(0,0,66,19,23),(0,0,73,9,14)])
    for i in range(3):tube(gold,-8,0,-11+i*11,6,12+i*4,'z')
    beam(gray,(-8,0,-14),(-22,0,-39),6,.4)
    tube(ash,19,0,45,18,14)
    for s in sides:
        segment(gold,(5,6*s,62),(-2,37*s,53),12)
        beam(ink,(2,s*14,66),(-7,s*34,87),2)
        beam(gold,(-7,s*34,87),(-8,s*35,92),3)
        tube(gold,7,s*13,63,22,12,'x',8)
        front(19,13*s,63,9,red)
        beam(steel,(11,17*s,34),(24,11*s,17),6,.5,5)
    r.end()
    r.part('arm')
    tube(gray,0,0,0,13,8,'x')
    for s in sides:
        shield(gold,-3,0,0,[(0,0),(s*18,22),(s*49,30),(s*53,21),(s*22,4)],4)
        shield(ink,0,0,0,[(s*11,7),(s*20,19),(s*47,27),(s*48,22),(s*25,9)],3)
        segment(blue,(2,s*17,11),(2,s*43,23),2)
    front(3,0,0,6,blue)
    r.end()
    r.part('leg')
    segment(gun,(0,0,0),(8,13,-8),9)
    box(ash,8,0,-6,34,17,25,3)
    box(gold,6,0,-6,21,19,26,3)
    for s in sides:
        front(25,0,-6+6*s,5,red)
    r.end()

def reaper(r):
    r.part('body')
    r.spine(ash)
    for s in sides:
        for i in range(3):
            segment(gray,(15,6*s,26+i*8),(13,21*s,35+i*8),3.7)
        beam(violet,(0,s*24,60),(-17,s*43,88),11,.5,5)
        beam(ink,(0,s*17,6),(-27,s*27,-46),14,.5,5)
    skin(violet,[(4,0,63,18,19),(5,0,85,19,22),(-3,0,100,16,12),(-17,0,109,2,2)],10)
    shield(ink,23,0,82,[(-17,8),(0,15),(17,8),(11,-8),(0,-18),(-11,-8)],7)
    for s in sides:
        segment(laser,(27,2*s,80),(27,13*s,85),3)
        beam(steel,(25,10*s,76),(27,5*s,64),4,.3,4)
    r.end()
    r.shin(ash)
    r.part('arm')
    tube(black,0,0,0,16,9,'y')
    segment(ash,(0,0,0),(-6,0,-29),12)
    segment(violet,(-6,0,-29),(18,0,-44),13)
    for z in (-14,-20):
        tube(violet,-3,0,z,3,9,'z')
    for y in (-6,6):
        beam(gun,(-4,y,-24),(15,y,-43),2.3)
    diamond(41,0,21,5,gold)
    box(black,19,0,-45,15,12,14,3)
    beam(gun,(10,0,-90),(37,0,18),4)
    beam(violet,(18,0,-56),(23,0,-35),5)
    outline=[(-42,-20),(-29,5),(-15,12),(3,15),(19,10),(34,-2),(43,-26),(26,-11),(13,-4),(-5,1),(-24,-4)]
    shield(violet,36,0,14,[(u*.61,v) for u,v in outline],6)
    edge=[(-41,-19),(-24,-2),(-5,3),(13,0),(26,-8),(41,-23),(25,-13),(13,-6),(-5,-1),(-23,-6)]
    shield(laser,40,0,14,[(u*.61,v) for u,v in edge],2)
    r.end()

def medic(r):
    r.part('body')
    r.spine(white)
    for s in sides:
        segment(moss,(17,s*10,32),(13,s*26,59),10)
        tube(gun,-19,18*s,49,64,10,'z')
        tube(jade,-19,18*s,57,28,11,'z')
        tube(steel,-19,18*s,76,6,12,'z')
        beam(black,(-19,18*s,78),(-8,18*s,95),3)
    box(moss,0,0,82,32,36,30,6)
    box(ink,14,0,78,11,35,13,3)
    box(white,0,0,94,36,39,13,4)
    box(moss,19,0,94,3,12,4)
    box(moss,19,0,94,3,4,12)
    for s in sides:box(blue,20,s*8,78,2,6,6,1)
    r.end()
    r.shin(moss)
    r.part('arm')
    tube(gun,0,0,0,21,11,'y')
    box(white,0,0,3,25,22,19,4)
    segment(black,(0,0,-3),(-7,0,-30),13)
    tube(white,12,0,-33,44,13,'x',10)
    tube(moss,21,0,-33,18,14,'x',10)
    front(34,0,-33,11,blue)
    for y in (-8,8):
        box(jade,34,y,-26,20,4,5,1)
    tube(ink,7,0,-33,6,13.4)
    for s in sides:
        segment(steel,(-4,6*s,-19),(12,6*s,-22),2)
    box(jade,13,0,-18,12,4,3)
    tube(ink,7,0,-33,6,13.4)
    for s in sides:
        segment(steel,(-4,6*s,-19),(12,6*s,-22),2)
    box(jade,13,0,-18,4,12,3)
    r.end()

def run_wave(title,functions,ys,lifts,extent,height):
    rigs=[]
    for f,y,lift in zip(functions,ys,lifts):
        r=Rig(f.__name__,y,lift)
        f(r)
        r.core(title=='Sovereigns')
        rigs.append(r)
    for r in rigs:r.animate()
    for f in [1,13,25,37,49]:
        scene.frame_set(f)
        bpy.context.view_layer.update()
        for r in rigs:
            core=r.parts['core']
            assert (core.location-Vector((30,0,130))).length<1e-4
            assert abs(core.rotation_euler.x-2*pi*(f-1)/48)<.001
            if r.name not in ('hornet','oracle','specter','wasp'):
                feet=[]
                for key in ('leg','leg_right'):
                    feet.append(min((o.matrix_world@v.co).z for o in r.parts[key].children for v in o.data.vertices))
                assert abs(min(feet))<.1, (r.name,f,feet)
            if f==13:assert all(x.rotation_euler.to_matrix().is_identity==False for key,x in r.parts.items() if key!='body')
    print('Verified five poses across all four rigs')
    scene.frame_set(1)
    frame(title,(0,0,height),(1570,-251,height+108),extent,(2100,900))
    scene.frame_set(19)
    scene.render.filepath='//'+title+'-pose.png'
    bpy.ops.render.render(write_still=True)
if __name__=='__main__' and sys.argv[-1]=='6':
    run_wave('Vanguard',[warden,hornet,reaper,medic],[-257,-80,116,278],[0,15,0,0],685,96)

def tentacle(points,base=10):
    n=len(points)-1
    for i,(a,b) in enumerate(zip(points,points[1:])):
        w=base*(1-i/n)
        beam(teal if i%2==0 else moss,a,b,w,max(.25,w-base/n),8)
        if i<n-1:
            tube(ink,*a,w*1.77,w*.78,'x',10)
            tube(blue,a[0]+w*.91,a[1],a[2],w*.35,w*.58,'x',10)
            tube(teal,a[0]+w*1.13,a[1],a[2],w*.18,w*.31,'x',10)
def kraken(r):
    r.part('body')
    r.spine(teal,True)
    skin(moss,[(-3,0,58,20,21),(-8,0,78,27,36),(-11,0,108,30,38),(-13,0,123,22,27),(-14,0,131,9,12)],12)
    for s in sides:
        tentacle([(-11,y*s,z) for y,z in [(24,75),(48,86),(65,114),(88,120),(102,104),(91,89),(78,100)]],12)
        tentacle([(-18,y*s,z) for y,z in [(25,48),(64,44),(87,73),(110,68),(117,47),(104,37),(96,53)]],11)
        tentacle([(11,21*s,82),(23,31*s,68),(20,24*s,52),(29,36*s,42),(35,41*s,61)],8)
        front(20,s*15,90,11,blue)
        segment(ink,(22,3*s,97),(16,29*s,107),7)
        beam(teal,(11,23*s,108),(-7,31*s,136),7,.4,5)
        for i in range(3):
            beam(steel,(20,(6+i*6)*s,78),(24,(7+i*5)*s,64-i),4,.5,5)
    for j in range(3):
        beam(gun,(-4,0,124+j*3),(-22-j*6,0,133+j*4),7-j*1.4,.4,5)
    diamond(18,0,111,10,blue)
    r.end()
    r.shin(teal,True)
    r.part('arm')
    tube(ink,0,0,0,24,13,'y')
    tentacle([(0,0,0),(-6,0,-26),(15,0,-51),(30,0,-55)],14)
    shield(teal,31,0,-54,[(-9,16),(-23,6),(-26,-12),(-16,-21),(-12,-31),(0,-23),(12,-31),(16,-21),(26,-12),(23,6),(9,16)],12)
    for s in sides:
        beam(steel,(34,21*s,-63),(42,4*s,-89),6,.4,6)
        beam(teal,(9,7*s,-11),(22,16*s,17),7,.5)
    front(38,0,-58,9,blue)
    r.end()

def pharaoh(r):
    r.part('body')
    r.spine(ink,True)
    # Striped nemes, sun disk and tapered black ears.
    tube(gold,-31,0,93,5,45,'x',32)
    tube(copper,-27,0,93,5,40,'x',32)
    hoop(ink,-22,0,93,33,3,4,24)
    for s in sides:
        shield(cobalt,-8,0,68,[(10*s,36),(33*s,33),(53*s,7),(59*s,-34),(25*s,-22),(15*s,1)],20)
        for j in range(6):
            segment(gold,(4,s*(25+j*2),92-10*j),(4,s*(40+j*3),83-10*j),4)
        beam(ink,(7,s*15,92),(4,s*34,148),14,.4,5)
        beam(gold,(13,s*17,99),(6,s*32,138),6,.5,4)
        beam(gold,(17,s*11,84),(34,s*7,76),4,1,5)
        segment(blue,(26,4*s,86),(21,16*s,91),3.5)
        segment(gold,(17,s*14,27),(18,s*32,54),7)
        beam(cobalt,(7,s*14,6),(0,s*31,-43),15,.6,5)
        beam(gold,(14,s*14,6),(0,s*30,-41),6,.4,4)
    skin(ink,[(19,0,69,11,8),(16,0,80,18,15),(5,0,95,17,20),(1,0,104,14,15)])
    box(ink,31,0,76,24,16,13,4)
    box(gold,42,0,75,5,12,4,1)
    diamond(22,0,99,12,gold)
    diamond(24,0,99,7,blue)
    for i in range(3):box(gold,17,0,9+i*6,5,23,3)
    r.end()
    r.shin(cobalt)
    r.part('arm')
    tube(gold,0,0,0,18,14,'y')
    segment(ink,(0,0,0),(-10,0,-26),16)
    segment(cobalt,(-10,0,-26),(18,0,-43),16)
    for i in range(3):
        beam(gold,(-7+i*7,0,-28-4*i),(-4+i*7,0,-30-4*i),11)
    box(ink,21,0,-44,15,14,16,3)
    tube(gold,25,0,-18,123,3,'z',8)
    beam(gold,(25,0,-75),(25,0,-102),5,.4)
    hoop(gold,25,0,38,15,4.5,5)
    box(gold,25,0,21,5,35,5)
    diamond(26,0,38,10,blue)
    for z in (-75,-65,-55,-37,-27,-17,-7,3):
        tube(cobalt,25,0,z,3.4,3.35,'z',8)
    beam(gold,(25,0,51),(25,0,74),5,.4)
    r.end()

def forge(r):
    r.part('body')
    r.spine(ash,True)
    for s in sides:
        for i in range(3):
            y=(23+i*16)*s
            top=125-i*14
            beam(ink,(-26,y,28),(-26,y,top),11,9,8)
            tube(flame,-26,y,top-5,11,12,'z',8)
            tube(orange,-26,y,top+1,3,9,'z',8)
            beam(red,(-26,y,top+1),(-29,y+3*s,top+17),6,.4,6)
            beam(gold,(-26,y,top+1),(-25,y,top+11),4,.6,6)
        shield(flame,6,0,49,[(20*s,20),(40*s,29),(65*s,19),(60*s,2),(30*s,-20)],26)
        segment(gold,(21,s*25,44),(21,s*58,62),4)
        segment(orange,(21,s*25,38),(21,s*47,49),3)
        beam(ash,(4,s*13,4),(0,s*34,-28),17,7,5)
        segment(red,(21,s*3,80),(20,s*16,86),4)
    skin(ink,[(5,0,64,12,11),(5,0,75,18,20),(0,0,93,23,27),(0,0,101,24,30)],8)
    box(gun,0,0,99,47,61,11,2)
    box(orange,0,0,94,45,58,3)
    box(flame,19,0,70,12,33,13,2)
    for i in range(-2,3):
        box(ink,25,i*6,70,3,4,9)
        box(red,27,i*6,70,1,2,6)
    r.end()
    r.shin(flame,True)
    r.part('arm')
    tube(ink,0,0,0,25,14,'y')
    segment(gun,(0,0,-1),(-14,0,-31),24)
    tube(gray,-14,0,-31,29,12,'y')
    segment(black,(-14,0,-31),(20,0,-58),23)
    box(ash,26,0,-55,52,31,41,4)
    for i in range(4):
        box(orange,4+i*10,0,-55,4,32,42,1)
    tube(ink,47,0,-55,19,25,'x',12)
    tube(flame,56,0,-55,7,22,'x',12)
    for j in range(8):
        a=j*2*pi/8
        beam(steel,(57,17*cos(a),-55+17*sin(a)),(77,22*cos(a+.25),-55+22*sin(a+.25)),7,.4,5)
    beam(orange,(59,0,-55),(90,0,-55),15,.4,10)
    for i in range(4):
        tube(ink,62+6*i,0,-55,3,14-2.5*i,'x',10)
    r.end()

def oracle(r):
    r.part('body')
    # Orbital astrolabe with three quartered crescents.
    for x,rad in [(-24,80),(-15,63),(0,47)]:
        hoop(gold if rad!=63 else violet,x,0,45,rad,3,5,32)
    for j in range(12):
        a=j*pi/6
        y,z=80*sin(a),45+80*cos(a)
        solid(violet,(-21,y,z),(8,13,13),1,(45-j*30,0,0))
        solid(amethyst,(-16,y,z),(3,7,7),.4,(45-j*30,0,0))
        beam(gold,(-24,y,z),(-24,106*sin(a),45+106*cos(a)),6,.3,4)
    skin(ink,[(-1,0,1,9,12),(-2,0,32,20,33),(-2,0,62,22,36),(0,0,87,15,17),(0,0,98,3,3)],12)
    for s in sides:
        segment(violet,(15,s*8,30),(0,s*36,53),13)
        beam(gold,(18,s*14,54),(4,s*55,74),10,.3,4)
        beam(gold,(15,s*16,34),(0,s*51,15),8,.4,4)
        segment(amethyst,(23,s*13,56),(9,s*34,65),4)
    tube(black,18,0,45,20,19)
    hoop(violet,25,0,45,20,5,9,16)
    diamond(16,0,81,16,gold)
    diamond(18,0,81,11,amethyst)
    r.end()
    r.part('leg')
    for z in (0,-12,-24):
        tube(ink,0,0,z,3,12+.20*z,'z',8)
        tube(amethyst,0,0,z-2,1,11+.20*z,'z',8)
    beam(violet,(0,0,13),(0,0,-36),11,1,5)
    beam(gold,(0,0,-20),(0,0,-48),7,.4,5)
    diamond(8,0,-6,9,amethyst)
    r.end()
    r.part('arm')
    beam(ink,(0,0,0),(14,0,-27),9,7)
    hoop(gold,21,0,-31,19,4,6,16)
    front(21,0,-31,11,amethyst)
    for j in range(5):
        a=j*2*pi/5
        beam(violet,(21,18*cos(a),-31+18*sin(a)),(32,32*cos(a),-31+32*sin(a)),6,.35,4)
    r.end()

if __name__=='__main__' and sys.argv[-1]=='7':
    run_wave('Sovereigns',[kraken,pharaoh,forge,oracle],[-321,-88,98,323],[0,0,0,14],930,108)
