"""Arcanum models. Blender 5.3 background from the project root."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from expansion import *
from mathutils import Matrix

# Keep palette slots shared for the runtime material cache.
fur=paint('Midnight pelt','283069')
frost=paint('Starlight','8daff2')
mist=paint('Periwinkle','6477cb')
glow=paint('Wisp','55ecff')
night=paint('Undercoat','121336')
arc=paint('Aether','2ba8e4')
honey=paint('Molten gold','fcba43')
ember=paint('Core fire','ff3319')
blaze=paint('Flame','ff7725')
bone=paint('Ivory','fff2be')
vellum=paint('Papyrus','daa871')
binding=paint('Leather','572054')
seal=paint('Sigil','ff2cd2')

def cross_loft(c,rings,n=8,offset=0):
    """X, Y, Z, width radius and height radius. End-to-end contours along local +X."""
    verts=[]
    faces=[]
    for x,y,z,w,h in rings:
        for j in range(n):
            a=2*pi*(j+offset)/n
            verts.append((x,y+w*cos(a),z+h*sin(a)))
    faces.extend([tuple(reversed(range(n))),tuple(range(len(verts)-n,len(verts)))])
    for i in range(0,len(verts)-n,n):
        for j in range(n):
            k=(j+1)%n
            faces.append((i+j,i+k,i+k+n,i+j+n))
    mesh=bpy.data.meshes.new(c.name)
    mesh.from_pydata(verts,[],faces)
    mesh.materials.append(c)
    ob=bpy.data.objects.new(c.name,mesh)
    kit.col.objects.link(ob)
    ob.parent=kit.root
    return ob

def tuft(c,base,tip,r,tipr=.18,n=4):
    return beam(c,base,tip,r,tipr,n)

def chain(c,pts,r=.9,n=5):
    for a,b in zip(pts,pts[1:]):beam(c,a,b,r,None,n)

def wolf_body():
    # Haunch, tucked flank, deep chest and rising neck.
    cross_loft(fur,[(-54,0,-3,6,8),(-47,0,-1,14,14),(-33,0,-2,18,18),
        (-13,0,1,13.6,13),(6,0,-3,16,19),(23,0,-4,19,25),(36,0,0,18,23),
        (45,0,8,14,18),(49,0,10,10,13)],10,.5)
    cross_loft(frost,[(7,0,-14,7,4),(21,0,-18,12,11),(34,0,-12,13,14),(45,0,1,12,14),(48,0,8,10,11)],8)
    cross_loft(mist,[(-49,0,3,8,8),(-34,0,6,15,11),(-10,0,8,12,7),(15,0,10,18,13),
                     (30,0,12,20,15),(44,0,15,14,12)],10,.5)
    # Swept dorsal plumes and an inset line marking the backbone.
    for j in range(5):
        x=37-j*12
        z=25-j*2.55
        tuft(mist if j%2 else arc,(x,0,z-7),(x-25,0,z+7),8,.21,5)
    chain(glow,[(-42,0,15),(-21,0,15),(-5,0,17),(12,0,23),(26,0,28)],1.15)
    for s in sides:
        for j in range(4):
            x=31-j*6
            y=s*(14+j*.7)
            z=15-j*6
            tuft(frost if j%2==0 else arc,(x,y,z),(x-23,y*1.42,z+7-j*2.4),8,.25,5)
            tuft(glow,(x,y*1.3,z+1),(x-21,y*1.4,z+7-j*2.4),1.54)
        for j in range(3):
            tuft(mist,(-26,s*(13+j),5-j*5),(-52,s*(18+j),10-j*4),6)
        chain(glow,[(-43,s*15,7),(-30,s*18,5),(-16,s*14,-2),(-5,s*15.3,2),(7,s*17,1)],1.15)
        # Shoulder medallion and crystalline ribs.
        tube(night,31,s*18,3,8,10,'y',8)
        tube(honey,31,s*22,3,2,8,'y',8)
        tube(fur,31,s*23.1,3,1.5,6.8,'y',8)
        tube(glow,31,s*24,3,1.6,4.1,'y',4)
        for j in range(3):
            tuft(frost,(40,s*(4+j*3),5-j*3),(32-j*3,s*(8+j*3),-27-j*3),6)
    tuft(glow,(43,0,2),(41,0,-23),4)

def wolf_head():
    cross_loft(fur,[(-10,0,3,11,13),(2,0,7,17,17),(13,0,6,19,17),(22,0,3,14,13),
                    (27,0,0,10,9),(41,0,-3,7,5)],10,.5)
    # Tapered muzzle, lower jaw, black nose.
    cross_loft(night,[(13,0,-4,11,7),(29,0,-9,10,4),(41,0,-9,7,2)])
    cross_loft(frost,[(12,0,-6,11,7),(24,0,-12,9,4),(39,0,-12,6,1.8)])
    cross_loft(mist,[(16,0,9,13,9),(26,0,4,10,7),(36,0,0,8,5),(43,0,-2,6.5,3.5)])
    cross_loft(night,[(39,0,-3,7,4),(43,0,-3,7.7,5),(47,0,-3,5.2,3)])
    for s in sides:
        # Tall outward ears with inlaid ear panel.
        skin(fur,[(-1,s*11,12,9,10),(-3,14*s,22,6,8),(-10,s*18,36,.6,.62)],6)
        tuft(arc,(5,s*14,18),(-8,s*18,34),5,.2,4)
        tuft(glow,(7,s*14,17),(-7,s*19,32),2.1)
        tuft(mist,(9,s*14,6),(-13,s*25,11),8,.3,5)
        tuft(frost,(14,s*14,1),(-8,s*23,-11),8,.3,5)
        tuft(arc,(14,s*12,-4),(-3,s*19,-20),6,.25,5)
        tuft(glow,(13,s*18,1),(-7,s*23,-9),1.45)
        # Angled orbital mask and glowing eye.
        tuft(night,(24,s*10,6),(8,s*21,15),5,.8,5)
        beam(glow,(26.5,s*11.7,6.6),(14,s*20.2,12),2.55,1.15,5)
        tuft(mist,(23,s*9,12),(3,s*20,22),4.3)
        tuft(frost,(25,s*8,-1),(11,s*22,-7),4.2)
        tuft(bone,(36,s*8.3,-5),(35,s*8.6,-13),1.68,.1,5)
        tuft(bone,(30,s*9.4,-5),(29,s*9.4,-10),1.27)
        for j in range(2):tuft(arc,(28,s*9,-3-j*2),(14,s*(22+j),-4-j*4),.82)
    tuft(glow,(14,0,21),(31,0,6),2.5)
    diamond(22,0,15,5.4,honey)
    diamond(23.1,0,15,3.4,glow)

def paw(hind):
    if hind:
        skin(fur,[(-10,0,-46,5,4),(-12,0,-39,6,5),(6,0,-24,9,7),(3,0,-12,13,9),(-2,0,0,12,8),(-2,0,8,7,5)],8)
        skin(mist,[(-4,0,-61,4,5),(-11,0,-42,6,5),(-12,0,-36,4,4)],7)
        x=-4
    else:
        skin(fur,[(1,0,-49,4,4),(-5,0,-30,6,5),(-4,0,-16,9,7),(0,0,0,10,8),(1,0,8,7,5)],8)
        skin(mist,[(2,0,-62,5,5),(-1,0,-44,5,5),(-3,0,-28,5,5)],7)
        x=2
    for side in sides:
        tuft(arc,(3,side*6,-9),(-16,side*9,-28),4)
        tuft(glow,(3,side*8,-9),(-9,side*9,-21),1.35)
    tube(night,x-2,0,-51,7,6.33,'z',8)
    tube(glow,x-2,0,-51,2.8,6.56,'z',8)
    skin(frost,[(x+3,0,-66,10,6.5),(x+3,0,-62,10.5,7),(x,0,-56,5,4.9)],8)
    for j in (-1,0,1):
        xx=x+10-abs(j)*2
        skin(arc,[(xx,j*4,-66,4.5,2.3),(xx,j*4,-63,5,2.5),(xx-1,j*4,-60,3,2)],6)
        tuft(glow,(xx+2,j*4,-63),(xx+7,j*4,-65.66),1.5)

def wolf_tail():
    cross_loft(mist,[(-60,0,-36,1,1),(-46,0,-37,8,9),(-33,0,-30,11,11),(-21,0,-17,10,12),
                     (-9,0,-3,8,9),(3,0,0,7,7)],8)
    for s in sides:
        for j in range(3):
            x=-13-j*11
            z=-9-j*10
            tuft(arc if j<2 else frost,(x,5*s,z),(x-27,s*(11-j*3),z-4-j*3),6)
        chain(glow,[(-8,s*8,-1),(-21,s*11,-17),(-33,s*11,-28),(-45,s*8,-36),(-60,0,-36)],1.12)
    tuft(frost,(-41,0,-36),(-65,0,-34),9)
    tuft(glow,(-43,0,-30),(-68,0,-32),3)

def tome():
    # Split spellbook open across X. The central spine lies on local Y.
    box(night,0,0,1.75,5,37,3.5,.65)
    for s in sides:
        assembly=set(kit.col.objects)
        box(binding,12*s,0,1.8,24,37,3.3,.9)
        for y in (-16,16):
            box(honey,21*s,y,2.2,7,5,4)
            box(fur,21*s,y,4.22,4,2,.58)
        box(vellum,11.75*s,0,5,22,33,4.6)
        for j in range(3):box(bone,11.75*s,0,4.1+j*1.2,22.3,33.2,.42)
        box(bone,11.75*s,0,7.56,22.45,33.26,.68)
        for x in (2.7,20.5):box(honey,x*s,0,8,.49,30,.36)
        for y in (-14.5,14.5):box(honey,11.5*s,y,8,18,.49,.36)
        for j in range(6):
            box(binding,10*s,-11.6+j*2.14,8.03,11.8-j%3*1.36,.58,.3)
            box(mist,17*s,-11.6+j*2.14,8.04,2.3,.58,.31)
        for j in range(4):
            a=pi*j/2
            def q(b):return (s*(11+5*cos(b)),7+5*sin(b),8.18)
            beam(fur,q(a),q(a+pi/2),.57,None,4)
        tube(honey,11*s,7,8.27,.64,2.7,'z',8)
        tube(seal,11*s,7,8.64,.52,1.88,'z',4)
        mat=Matrix.Translation((0,0,.27))@Matrix.Rotation(radians(-17*s),4,'Y')
        bpy.context.view_layer.update()
        for o in set(kit.col.objects)-assembly:o.matrix_basis=mat@o.matrix_basis
    tube(honey,0,0,4,38,2.6,'y',8)
    tube(seal,0,0,4,39,1.92,'y',8)
    for y in (-14,0,14):tube(fur,0,y,4,3,3,'y',8)

def tome_rune():
    for s in sides:
        chain(honey,[(0,0,-11),(0,8*s,0),(0,0,11)],1.14)
        chain(seal,[(0,s*9,-4),(0,s*12,0),(0,s*9,4)],1)
    skin(seal,[(0,0,-7,.26,.26),(0,0,0,4,4),(0,0,7,.26,.26)],5)
    tube(glow,0,0,0,8.3,1.65,'x',4)
    for s in sides:
        chain(honey,[(0,0,-10),(s*7,0,0),(0,0,10)],.82,4)

def fireball():
    cross_loft(ember,[(14.85*cos(pi*j/6),0,0,max(.08,14.14*sin(pi*j/6)),max(.08,14.14*sin(pi*j/6))) for j in range(6,-1,-1)],12)
    # Raised molten seams laid into the facets of the ball.
    for j in range(6):
        a=pi*j/3
        pts=[]
        for k in range(1,6):
            x=14.21*cos(pi*k/6)
            r=14.21*sin(pi*k/6)
            t=a+(.3 if k%2 else 0)
            pts.append((x,r*cos(t),r*sin(t)))
        chain(honey,pts,.72,3)
    tube(honey,14.21,0,0,.74,3.42,'x',8)

def fireball_mantle():
    # Tapering ribbons describe a 22 cm envelope and trail behind the local origin.
    for j in range(6):
        a=pi*j/3
        # Contours overlap the central fireball, then flare and thin toward the tail.
        rings=[(-44+(j%3)*6,8,.5,.1),(-29,14,.3,2.0),(-17,17,.12,3.8),
               (-4,17.7,-.13,4.25),(7,13,-.41,3.1),(13,6,-.58,.32)]
        cross_loft(blaze if j%2 else honey,[(x,r*cos(a+t),r*sin(a+t),w,w) for x,r,t,w in rings],5)
        cross_loft(ember,[(-37,16*cos(a),16*sin(a),.12,.12),(-19,19*cos(a),19*sin(a),2.2,2.2),
                          (-13,16*cos(a),16*sin(a),1,1)],4)

def ice_shard():
    # The storm instantiates many copies. Each ridge needs only eight triangles.
    def splinter(c,start,middle,tip,w):
        x,y,z=middle
        points=[start,(x,y+w,z),(x,y,z+w),(x,y-w,z),(x,y,z-w),tip]
        faces=[]
        for i in range(4):
            a,b=i+1,(i+1)%4+1
            faces.extend([(0,b,a),(5,a,b)])
        mesh=bpy.data.meshes.new(c.name)
        mesh.from_pydata(points,[],faces)
        mesh.materials.append(c)
        obj=bpy.data.objects.new(c.name,mesh)
        kit.col.objects.link(obj)
        obj.parent=kit.root
    # Eight triangular sectors let each refracting face keep its assigned color
    # after conversion to a single-color section in the runtime.
    for j in range(8):
        a=pi*j/4
        def edge(t):return (-9,7*cos(t),7*sin(t))
        verts=[(-28,0,0),(-9,0,0),edge(a),edge(a+pi/4),(28,0,0)]
        mesh=bpy.data.meshes.new('Refraction')
        mesh.from_pydata(verts,[],[(0,2,1),(0,3,2),(0,1,3),(4,1,2),(4,2,3),(4,3,1)])
        mesh.materials.append((glow,arc,frost,arc)[j%4])
        obj=bpy.data.objects.new('Ridge',mesh)
        kit.col.objects.link(obj)
        obj.parent=kit.root
    for j in range(6):
        a=pi*j/3
        def p(x,r):return (x,r*cos(a),r*sin(a))

        splinter(frost,p(-25,6.61),p(-15,5.45),p(-9,4.12),1.49)

pivots={'body':(0,0,66),'head':(41,0,12),'fore':(33,-14,0),'hind':(-34,-14,0),'tail':(-46,0,7)}
wolf_build={'body':wolf_body,'head':wolf_head,'fore':lambda:paw(False),'hind':lambda:paw(True),'tail':wolf_tail}
spells={'tome':(tome,(146,0,0)),'tome_rune':(tome_rune,(146,0,29)),'fireball':(fireball,(149,0,102)),
        'fireball_mantle':(fireball_mantle,(149,0,102)),'ice_shard':(ice_shard,(146,0,60))}
def animate(parts):
    # Keep all source meshes rigid. The exported triangles retain neutral transforms.
    legs=[key for key in parts if key.startswith(('fore','hind'))]
    sole={key:[ob.matrix_local@v.co for ob in parts[key].children for v in ob.data.vertices] for key in legs}
    for f in range(49):
        phase=2*pi*f/24
        t=f+1
        stride=sin(phase)
        bob=1.4*stride*stride
        parts['body'].location.z=66+bob
        parts['body'].keyframe_insert('location',frame=t)
        for key in legs:
            leg=parts[key]
            diag=1 if key in ('fore','hind_right') else -1
            leg.rotation_euler.y=diag*radians(22)*stride
            lowest=min((leg.rotation_euler.to_matrix()@v).z for v in sole[key])
            lift=4*max(0,-diag*cos(phase))**2
            leg.location.z=-lowest-66-bob+lift
            leg.keyframe_insert('location',frame=t)
            leg.keyframe_insert('rotation_euler',frame=t)
        parts['head'].rotation_euler.y=radians(4*stride-12*sin(phase*.25)**8)
        parts['tail'].rotation_euler.z=radians(20*sin(phase*.5))
        parts['tail'].rotation_euler.y=radians(6*sin(phase))
        parts['fireball_mantle'].rotation_euler.x=phase
        parts['ice_shard'].rotation_euler.x=-phase
        parts['tome_rune'].rotation_euler.z=phase*.5
        parts['tome_rune'].location.z=29+2*sin(phase)
        parts['tome_rune'].keyframe_insert('location',frame=t)
        for k in ('head','tail','fireball_mantle','ice_shard','tome_rune'):
            parts[k].keyframe_insert('rotation_euler',frame=t)
    scene.frame_start=1;scene.frame_end=48;scene.render.fps=24
    scene.frame_set(1)

if __name__=='__main__':
    parts={}
    for key,make in wolf_build.items():
        group('wolf_'+key,pivots[key])
        parts[key]=kit.root
        if key!='body':kit.root.parent=parts['body']
        make()
        export()
        if key in ('fore','hind'):
            other=kit.root.copy()
            kit.col.objects.link(other)
            other.location.y=14
            other.name='wolf_'+key+'_right'
            parts[key+'_right']=other
            for o in list(kit.root.children):
                clone=o.copy()
                kit.col.objects.link(clone)
                clone.parent=other
    for tag,(make,offset) in spells.items():
        group(tag,offset)
        make()
        export()
        parts[tag]=kit.root
    bpy.context.view_layer.update()
    animate(parts)
    frame('Arcanum',(34,0,60),(277,-662,265),322,(1550,825))
