"""Author and export the folding Glasswing and Bellwing rigs for Fluxfall.
Blender -b --factory-startup -t 1 --disable-autoexec --python-exit-code 1 --python Art/Glasswing.py
Lengths in cm, Unreal +X forward. The mesh winding is reversed once by Zephyr.
"""
import math,sys
from pathlib import Path
from math import cos,sin,radians,pi,sqrt
sys.path.insert(0,str(Path(__file__).resolve().parent))
import Zephyr as z
from Zephyr import add,sub,mul,dot,cross,unit,beam,ball,cube,leaf,spokes,pipe,band,arc,polar,strip
from Zephyr import D,M,A,I,C,G,L,F,B,S,Q

KINDS=('glasswing','bellwing')
PAINTS=(
    '121c34 234661 307b9b f8f5c7 b54154 f9b658 433188 70eada 91bcf7 fff0ff ff355c',
    '200e2d 563157 872860 fcedc9 d85b53 eca53d 693a87 f7b69c ce94ee fff0ff ff355c')
UNIQUE=('hull','iris','blade','lace','horn','tail','keel','femur','tibia')
LAYOUT=('hull','iris','blade','blade','lace','lace','horn','horn','tail','keel')+('femur','tibia')*6
BONES=('Carapace','Aperture','Blade.L','Blade.R','Lace.L','Lace.R','Fork.L','Fork.R','Abdomen','Clapper')+tuple(
    f'{joint}.{i//2+1}.{"R" if i%2 else "L"}' for i in range(6) for joint in ('Coxa','Claw'))
PARENTS=(-1,0,0,0,0,0,0,0,0,8)+tuple(x for i in range(6) for x in (0,10+2*i))
LENGTH=(31,29,103,103,74,74,36,36,42,27)+(49,67)*6
def start(k,title):
    z.setup(k,title)
    z.stem=KINDS[k]+'_'+title
    z.colors=PAINTS[k].split()
def save():
    z.write((0,0,0))
def rod(x,y,h,L,r,c,n=9,end=None):
    beam((x-L*.5,y,h),(x+L*.5,y,h),r,c,n,end)
def foil(stations,c):
    """Longitudinal convex hull sampled in elliptical rings."""
    pts=[]
    for x,y,h,r,d in stations:
        pts.extend((x,y+r*cos(t),h+d*sin(t)) for t in spokes(14))
    z.extrusion(pts,len(stations),14,c)
def hull(k):
    start(k,'hull')
    foil([(-48,0,1,12,11),(-33,0,3,29,23),(-4,0,2,35,27),(21,0,1,31,24),(38,0,1,17,18)],D)
    for i in range(5):
        X=-34+14*i
        R=(20,26,28,27,23)[i]
        fol=(C if k else A,G,M,I,A)[i]
        foil([(X-9,0,10,R-2,12),(X-1,0,11,R+2,18),(X+5,0,13,R,13)],fol)
        rod(X-6,0,5,3,R+2,M,12)
        # Three part shoulder yokes. The screws follow the sockets, not the limb motion.
        if i in (0,2,4):
            for s in [-1,1]:
                x=(i-2)*11.5
                beam((x,s*16,-4),(x,s*33,-8),9.5,G,10,11)
                beam((x,s*30,-8),(x,s*36,-8),8.8,M,9,6.4)
        for s in [-1,1]:
            leaf((X+3,s*6,21),s*(2.11+.08*i),20.,5.1,6+k*4,4,G if i%2 else I)
    for s in [-1,1]:
        leaf((33,s*9,-9),s*2.82,65,9,25,5,C)
        leaf((31,s*9,-8),s*2.82,55,4,26,6,G)
        beam((-16,s*25,13),(18,s*31,21),5,M)
        beam((18,s*31,21),(33,s*18,15),4,G)
        # Lateral gill arches and two raised wing bearings.
        for a in range(6):
            x=-25+a*9
            o=(x,s*(31-abs(x)*.12),6)
            beam(o,add(o,(-9,2*s,7)),2.65,F,6,1.3)
        for x in [-20,15]:
            beam((x,s*12,18),(x,s*32,20),10.7,D,10,9)
            beam((x,s*25,20),(x,s*34,20),8,G,10)
            beam((x,s*32,20),(x,s*36,20),5.5,M,9)
            beam((x,s*35,20),(x,s*37,20),3.1,F,6)
    if k:
        # A raised comb and a loop of pearl barbules.
        for x in [-34,-19,-4,11]:
            leaf((x,0,23),pi,18,5,19-(x+34)*.29,6,C)
            ball((x-9,0,37-(x+34)*.23),3,I,7,4)
    else:
        for y in (-6,6):
            beam((30,y,20),(-39,y,29),3.1,I,8,1.2)
    rod(25,0,1,22,22,M,14,26)
    rod(34,0,2,6,24,I,14)
    rod(37,0,2,3,21,D,14)
    save()
def iris(k):
    start(k,'iris')
    for x,r,w,t in [(-11,19,21,M),(-6,23,4,D),(-3,24,3,G),(1,23,6,M),(5,19,4,I),(8,17,3,D)]:
        rod(x,0,0,w,r,t,24)
    count=6 if k else 3
    for j,t in enumerate(spokes(count,pi/2)):
        span=pi/count*.81
        band((4,0,0),22,t-span,t+span,6.6,6,C if k else A,6)
        band((8,0,0),21.7,t-span*.71,t+span*.71,3.2,2,G,5)
        y,v=cos(t),sin(t)
        rod(10,22*y,22*v,4,1.9,I,7)
        beam((8,16*y,16*v),(9,23*y,23*v),1.3,D,6)
    ball((10,0,0),(10,16,16),Q,16,7)
    if k:
        # Negative space is a split lozenge, readable without hue.
        for s in (-1,1):
            beam((16,0,13*s),(21,3.2*s,0),1.9,D,6)
            beam((21,3.2*s,0),(16,0,-13*s),1.9,D,6)
    else:
        for t in spokes(3,pi/2):
            beam((20,5*cos(t),5*sin(t)),(16,14*cos(t),14*sin(t)),1.8,D,6)
    save()
def plate(a,b,c,t):
    # Pitched facets. The narrow perimeter light catches sunlight when the
    # vanes are folded. The seams remain dark when viewed from the underside.
    normal=unit(cross(sub(b,a),sub(c,a)))
    center=mul(add(a,add(b,c)),1/3.)
    rim=[add(center,mul(sub(q,center),.947)) for q in (a,b,c)]
    z.extrusion([add(p,mul(normal,j)) for j in (-1.24,1.24) for p in rim],2,3,t)
    for p,q in [(a,b),(b,c),(c,a)]:
        beam(p,q,.81,D,5)
def spot(x,y,h,r,k):
    # Compound eye on each distal vane. Rings on both surfaces.
    for side in (-1,1):
        for j,(w,col) in enumerate(((1,D),(.83,G),(.69,L),(.42,I),(.26,C if k else F))):
            beam((x,y+side*(1.1+j*.53),h),(x,y+side*(1.9+j*.53),h),r*w,col,12)
        for t in spokes(6 if k else 3,pi/2):
            u=x+r*.91*cos(t)
            v=h+r*.91*sin(t)
            beam((u,y+side*1.1,v),(u,y+side*3.2,v),1.17,I,5)
def wing(k,lower):
    start(k,'lace' if lower else 'blade')
    # Site of each rib along the bowed leading edge, its lower cut and
    # upper cut, in cm. The bell form has three clefts, not a recolor.
    if not lower:
        stations=([(0,-4,5),(17,-10,16),(34,-15,31),(51,-19,39),(62,-21,33),(73,-26,44),
                   (89,-26,34),(103,-18,40),(117,1,22),(122,8,11)] if k else
                  [(0,-3,4),(19,-12,13),(32,-15,24),(45,-17,23),(62,-18,34),
                   (83,-14,34),(96,-8,23),(109,-1,23),(121,10,13)])
    else:
        stations=([(0,-4,4),(13,-16,12),(29,-24,17),(46,-29,17),(59,-17,16),
                   (72,-23,13),(86,4,8)] if k else
                  [(0,-5,4),(14,-10,14),(31,-21,15),(43,-19,12),(56,-21,14),
                   (69,-14,9),(86,-19,-15)])
    rows=[]
    for j,(x,a,b) in enumerate(stations):
        depth=(2.6 if k else 4.6)*sin(x*.029)*(-1 if lower else 1)
        ridge=.35+.28*(.5+.5*cos(j*1.28))
        rows.append(((x,depth,a),(x,depth+2.,a+(b-a)*ridge),(x,depth,b)))
    colors=[F,A,L,B,C,I] if k else [A,L,B,F,I,A]
    seen=set()
    for j,(prev,nxt) in enumerate(zip(rows,rows[1:])):
        for i in (0,1):
            a,b,c,d=prev[i],nxt[i],nxt[i+1],prev[i+1]
            aidx=(j+2*i+int(lower))%6
            plate(a,b,c,colors[aidx]);plate(a,c,d,colors[(aidx+(1 if j%2 else 2))%6])
        for i in (0,1,2):
            beam(prev[i],nxt[i],1.72 if i!=1 else 1.27, G if i!=1 else D,7)
        if j in (1,4,6):
            beam(prev[0],nxt[1],1.3,G,6)
            beam(nxt[1],nxt[2],1.25,G,6)
    base=rows[0][1]
    ball(base,(8,6,6),M,10,4)
    beam(base,rows[2][1],4.9,M,9,2.27)
    beam(base,rows[3][2],2.82,G,8,1.2)
    # A glowing line sweeps into the distal marking. It follows the actual wing.
    for j in range(1,min(5,len(rows)-1)):
        for side in [-1,1]:
            beam(add(rows[j][1],(0,side*1.55,0)),add(rows[j+1][1],(0,side*1.55,0)),.96,Q,5)
    n=4 if lower else 5
    x,y,h=rows[n][1]
    spot(x,y,h,10.8 if lower else (17.6 if k else 13.3),k)
    if lower:
        point=rows[-1][0]
        beam(point,add(point,(14,-1,-9 if k else -16)),2.78,G,8,.81)
        ball(add(point,(14,-1,-9 if k else -16)),3.15 if k else 1.96,Q,8,4)
    else:
        for j in (2,4,6):
            point=rows[j][2]
            beam(point,add(point,(5,1,9 if k else 5)),2.65,I,7,.65)
    save()
def horn(k):
    start(k,'horn')
    ball((0,0,0),(11,9,9),M,10,4)
    if k:
        # The ports of the ground caster are flared bell mouths.
        for x,r,w,end,c in [(7,6,11,8,C),(16,8,9,10,M),(24,10,10,14,G),(31,14,5,15,I),(34,12,3,12,D),(36,6,2,6,Q)]:
            rod(x,0,0,w,r,c,12,end)
        for t in spokes(6):
            beam((10,7*cos(t),7*sin(t)),(32,14*cos(t),14*sin(t)),1.37,C,6)
    else:
        rod(16,0,0,29,7.8,M,10,4.35)
        for i in range(3):
            rod(10+8*i,0,0,3.4,10-1.3*i,G,9)
        for t in spokes(3):
            beam((9,7*cos(t),7*sin(t)),(40,5*cos(t),5*sin(t)),2.93,I,7,.66)
        rod(32,0,0,11,3.93,Q,9)
    save()
def tail(k):
    start(k,'tail')
    for x,r,w,c,tip in ((3,12,11,D,16),(15,18,14,M,21),(24,22,6,G,21),(31,20,12,A,13),(39,14,5,I,10)):
        rod(x,0,0,w,r,c,14,tip)
    for t in spokes(8):
        beam((8,13*cos(t),13*sin(t)),(23,21*cos(t),21*sin(t)),1.87,C,6)
        beam((23,21*cos(t),21*sin(t)),(41,10*cos(t),10*sin(t)),1.38,G,6)
    for s in [-1,1]:
        leaf((16,s*11,5),s*.42,33,5.2,17,4,I if k else C)
    save()
    start(k,'keel')
    if k:
        rod(9,0,0,18,4.5,G,9,8.5)
        ball((17,0,0),(12.,9.,9.),D,9,6)
        for t in spokes(4):
            beam((17,8*cos(t),8*sin(t)),(26,13*cos(t),13*sin(t)),3,G,7,1.6)
        rod(24,0,0,7,9,Q,10,5)
        rod(29,0,0,5,6,M)
    else:
        for s in (-1,1):
            beam((0,0,0),(17,s*8,0),5,G,7,2.9)
            beam((17,s*8,0),(32,s*11,6),3.6,F,7,.92)
            beam((14,s*7,-2),(26,s*10,-12),2,I,6,.45)
    save()
def legs(k):
    start(k,'femur')
    ball((0,0,0),8.4,M,9,4)
    rod(22,0,0,39,7.1,A if k else C,8,5.6)
    rod(16,0,0,6.2,8.8,G,8)
    rod(35,0,0,10.8,6.7,M,8)
    rod(43,0,0,4,7.2,I,8)
    for s in (-1,1):
        beam((3,5*s,4),(42,5*s,4),1.3,G,6)
    ball((49,0,0),7,D,8,4)
    save()
    start(k,'tibia')
    for x,w,r,col,tip in [(7,14,7.35,M,6),(20,16,6.,C if k else A,5),(36,16,5.,M,4.4),
                           (47,11,5.32,I,4.6),(59,15,4.8,D,2.1),(65,3.4,3.9,G,3.7)]:
        rod(x,0,0,w,r,col,8,tip)
    beam((5,0,4),(23,0,17 if k else 12),2.92,G,6,.55)
    ball((66,0,0),3,M,7,4)
    save()
def build(k):
    hull(k);iris(k);wing(k,False);wing(k,True);horn(k);tail(k);legs(k)
    print(KINDS[k],'full articulated triangle count',sum(z.totals[KINDS[k]+'_'+part] for part in LAYOUT))

def slow(q):
    u=min(1.,max(0.,q))
    return u*u*(3.-2.*u)
def pose(k,frame):
    """Mirror the six-axis runtime solve at full clearance for the animation study."""
    from mathutils import Vector,Euler,Matrix
    f=frame-1
    a=2*pi*f/60.
    gait=a*2
    first=slow((f-23)/22.)*(1-slow((f-85)/26.))
    second=slow((f-118)/23.)*(1-slow((f-148)/14.))
    show=first+second
    flight=slow((f-32)/28.)*(1-slow((f-89)/20.))+slow((f-132)/13.)*(1-slow((f-148)/11.))
    fired=sin(pi*min(1.,max(0.,(f-85)/13.)))
    shock=slow((f-148)/7.)*(1-slow((f-166)/12.))
    stride=(1-show)*(1-shock)
    cant=sin(gait)*stride
    sway=sin(2*a)
    idle=sin(a)
    ripple=sin(4*a)
    flap=sin(7*a)*show
    legfold=slow(flight*1.4)
    target=[None]*22
    rise=(108 if k else 123)*flight
    center=Vector((-7*fired,3*cant,74+rise+1.7*idle+5*flight*ripple-20*shock))
    def put(i,p,pitch=0.,yaw=0.,roll=0.,scale=1.):
        r=Euler((-radians(roll),-radians(pitch),radians(yaw)),'XYZ')
        target[i]=(Matrix.Translation(p)@r.to_matrix().to_4x4(),scale)
    def link(i,u,v,d):
        delta=v-u
        put(i,u,math.degrees(math.atan2(delta.z,math.hypot(delta.x,delta.y))),
            math.degrees(math.atan2(delta.y,delta.x)),0.,delta.length/d)
    put(0,center,3*cant+8*fired-9*shock,1.5*idle,4*cant+6*flight*sway+17*shock)
    put(1,center+Vector((39+10*show+13*shock,-2*sway,5+16*show-3*shock)),0,0,11*idle+145*show+72*shock)
    for j,s in enumerate((-1,1)):
        put(2+j,center+Vector((15,30*s,16)),3.+show*(24+7*flap+4*k)-6*shock,
            s*(165.-69.*show+6.*fired),s*(58.-53.*show+4.*sway))
        put(4+j,center+Vector((-17,27*s,11)),1.-show*(23+3*flap)+7*shock,
            s*(166.-68.*show+7*fired),s*(47.-54.*show-3.*sway))
        put(6+j,center+Vector((22+7*show-9*fired,s*(26+24*show),-5+11*show)),
            -24.+17*show-21*k*show+18*fired,s*(18-22*show),0.)
    base=center+Vector((-34,0,-4))
    put(8,base,-12-23*show+6*sway,180+9*cant)
    tip=target[8][0]@Vector((39,0,0))
    put(9,tip,-10-(33 if k else 18)*show+6*ripple,180+7*sway)
    for i in range(6):
        j=i//2;s=(i%2)*2-1;ax=j-1
        hip=center+Vector((ax*23,s*28,-7))
        w=gait+pi*((i+j)%2)
        foot=Vector((ax*61+17*stride*cos(w),s*(62+7*(1-abs(ax))),3+19*stride*max(0.,sin(w))))
        foot=foot.lerp(center+Vector((ax*26-54,s*(31+9*ax),-36+5*idle+3*ax)),legfold)
        d=foot-hip
        u=d.normalized()
        v=Vector((ax*.27,s,0))
        v=(v-u*v.dot(u)).normalized()
        t=(49**2-67**2+d.length_squared)/(2*max(1.,d.length))
        knee=hip+u*t+v*sqrt(max(0.,49**2-t*t))
        link(10+i*2,hip,knee,49.)
        link(11+i*2,knee,foot,67.)
    return target
def bake(k):
    """Rigid bind with proper local pivots. Keys are editable on a single action per species."""
    from mathutils import Matrix,Vector
    bpy=z.bpy
    base=KINDS[k]
    arm=bpy.data.armatures.new(base+' folding skeleton')
    rig=bpy.data.objects.new(base.title(),arm)
    z.scene.collection.objects.link(rig)
    arm.display_type='OCTAHEDRAL'
    bpy.context.view_layer.objects.active=rig
    rig.select_set(True)
    rig['flight_clearance_cm']=108 if k else 123
    rig['study']='Walk, unfurl, release, recover, second windup interrupted, settle.'
    bind=pose(k,1)
    bpy.ops.object.mode_set(mode='EDIT')
    for i,n in enumerate(BONES):
        mat=bind[i][0]
        bone=arm.edit_bones.new(n)
        bone.head=mat.translation
        bone.tail=mat@Vector((LENGTH[i],0,0))
        bone.align_roll(mat.to_3x3()@Vector((0,0,1)))
        if i:
            bone.parent=arm.edit_bones[BONES[PARENTS[i]]]
            bone.use_connect=False
    bpy.ops.object.mode_set(mode='OBJECT')
    rest=[arm.bones[n].matrix_local.copy() for n in BONES]
    local=[bind[i][0].inverted()@rest[i] for i in range(22)]
    pieces=[];last={}
    cues=[]
    for i,p in enumerate(LAYOUT):
        item=bpy.data.objects[base+'_'+p]
        if p in LAYOUT[:i]:
            item=item.copy()
            z.scene.collection.objects.link(item)
        item.parent=rig
        item.parent_type='BONE';item.parent_bone=BONES[i]
        item.matrix_parent_inverse=Matrix.Translation((0,-arm.bones[BONES[i]].length,0))@local[i].inverted()
        item.matrix_basis=Matrix.Identity(4)
        item['socket_index']=i
        item['role']=p
        pieces.append(item)
        # Separate the live aperture from the dimmer witness lamps.
        if i in (1,2,4,6,9):
            for slot in item.material_slots:
                if 'FF355C' not in slot.material.name:continue
                mat=slot.material.copy()
                mat.name=base+' / '+p+' pulse'
                slot.material=mat
                cues.append((mat,i==1))
    for mat,lens in cues:
        node=mat.node_tree.nodes.get('Principled BSDF')
        for frame,mode in ((1,0),(22,0),(45,1),(81,1),(85,2),(93,0),(118,0),
                           (141,1),(149,2),(151,3),(167,3),(180,0),(181,0)):
            color=((.99,.13,.056) if k else (.11,.71,1.), (1.,.41,.025),(1.,.82,.21),(.13,1.,.51))[mode]
            glow=node.inputs['Emission Color'];q=node.inputs['Emission Strength']
            glow.default_value=(*color,1.)
            q.default_value=(2.38 if lens else .61)*((.66,1.,1.7,.92)[mode])
            glow.keyframe_insert(data_path='default_value',frame=frame)
            q.keyframe_insert(data_path='default_value',frame=frame)
    for frame in range(1,182,2):
        key=pose(k,frame)
        final=[m@b for (m,_),b in zip(key,local)]
        for i,(n,tgt) in enumerate(zip(BONES,final)):
            pb=rig.pose.bones[n]
            p=PARENTS[i]
            v=rest[i].inverted()@rest[p]@final[p].inverted()@tgt if i else rest[0].inverted()@tgt
            q=v.to_quaternion()
            if n in last and last[n].dot(q)<0:q.negate()
            last[n]=q
            pb.location=v.translation;pb.rotation_mode='QUATERNION';pb.rotation_quaternion=q
            pb.keyframe_insert(data_path='location',frame=frame,group=n)
            pb.keyframe_insert(data_path='rotation_quaternion',frame=frame,group=n)
            if i>=10:
                pieces[i].scale=(key[i][1],1.,1.)
                pieces[i].keyframe_insert(data_path='scale',frame=frame)
    rig.animation_data.action.name=base.title()+' / Emergence & fracture'
    rig.location=(0,-181 if not k else 181,0)
    rig.select_set(False)
    for frame in [1,35,73,91,161,181]:
        z.scene.frame_set(frame)
        delta=pose(k,frame)
        for i,p in enumerate(pieces):
            goal=delta[i][0]@Matrix.Diagonal((delta[i][1],1.,1.,1.))
            actual=rig.matrix_world.inverted()@p.matrix_world
            error=max(abs(actual[r][c]-goal[r][c]) for r in range(4) for c in range(4))
            assert error<.006,(p.name,frame,error)
    print(base,'PASS 22 bone pivots and local transforms')
def studio():
    from mathutils import Vector
    bpy=z.bpy
    scene=z.scene
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU';scene.cycles.samples=6;scene.cycles.use_denoising=True
    scene.render.resolution_x=1224;scene.render.resolution_y=570
    scene.render.resolution_percentage=100;scene.render.image_settings.file_format='PNG'
    scene.render.use_stamp=False
    for name in dir(scene.render):
        if name.startswith('use_stamp_'):setattr(scene.render,name,False)
    scene.world=bpy.data.worlds.new('Glassworks')
    scene.world.color=(.094,.113,.164)
    bpy.ops.mesh.primitive_plane_add(size=5600,location=(0,0,-.7))
    floor=bpy.context.object;floor.name='Inspection plinth'
    mat=bpy.data.materials.new('Oil blue')
    mat.diffuse_color=(.018,.029,.064,1.)
    floor.data.materials.append(mat)
    for pos,color,power,size in [((280,-196,551),(1,.88,.76),4200000,350),
                                 ((-195,210,370),(.34,.76,1),5540000,250),
                                 ((72,-470,250),(.98,.5,.28),1680000,220)]:
        bpy.ops.object.light_add(type='AREA',location=pos)
        light=bpy.context.object
        light.data.color=color;light.data.energy=power;light.data.size=size
        light.rotation_euler=(Vector((0,0,140))-light.location).to_track_quat('-Z','Y').to_euler()
    bpy.ops.object.camera_add(location=(940,-252,340))
    cam=bpy.context.object;scene.camera=cam
    cam.data.type='ORTHO';cam.data.ortho_scale=704;cam.data.clip_end=4300
    cam.rotation_euler=(Vector((0,0,155))-cam.location).to_track_quat('-Z','Y').to_euler()
    return cam
def main():
    for k in range(2):build(k)
    if not z.bpy:return
    for k in range(2):bake(k)
    s=z.scene;s.frame_start=1;s.frame_end=180;s.render.fps=30
    for name,startframe in (('Skitter',1),('Unfold',24),('High guard',61),('Release',86),
                            ('Fold',94),('Reprise',119),('Interrupted',149),('Grounded',162)):
        s.timeline_markers.new(name,frame=startframe)
    cam=studio()
    s.frame_set(73)
    path=z.root/'Art'/'Glasswing.blend'
    z.bpy.ops.wm.save_as_mainfile(filepath=str(path))
    z.bpy.ops.wm.open_mainfile(filepath=str(path))
    for k,name in enumerate(KINDS):
        rig=z.bpy.data.objects[name.title()]
        assert rig.type=='ARMATURE' and len(rig.pose.bones)==22
        assert rig.animation_data and rig.animation_data.action
        assert len(rig.children)==22
    print('PASS two folding armatures')
    if '--inspect' in sys.argv:
        from mathutils import Vector
        s=z.bpy.context.scene;cam=s.camera
        folder=z.root/'Saved'/'Release13'
        for f,n,r,h in [(73,'Soar',704,170),(9,'Fold',610,80),(163,'Down',610,54)]:
            s.frame_set(f);cam.data.ortho_scale=r
            cam.rotation_euler=(Vector((0,0,h))-cam.location).to_track_quat('-Z','Y').to_euler()
            s.render.filepath=str(folder/f'Glasswing{n}.png')
            z.bpy.ops.render.render(write_still=True)
if __name__=='__main__':main()
