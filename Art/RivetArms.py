"""Signal Works. Authored held instruments for regular Fluxfall foot troops.
Run in background Blender. --validate uses ordinary Python without Blender.
Grip axes are local, muzzle forward X. Coordinates are unscaled centimeters.
"""
from pathlib import Path
import sys,math
from math import sin,cos,pi
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
import PursuitForge as p
from PursuitForge import X,Y,Z,side,face,plate,band,hub,beam,rim,stack,spine,box,octo,skew,spin_euler,add,sub,mul
out=here.parent/'Content'/'Models'
roles=(0,1,2,4,7,9,10,15,16,18,19)
names=('vanguard','lancer','bulwark','reaper','sentinel','harvester','mender','bastion','scorpion','sapper','monk')
tools=('Lockbreaker','Longglass','Rivet press','Turnstile','Flywheel','Sheaf','Lifeline','Redoubt','Catch hook','Stovepipe','Tuning fork')
colors=('E74C1C','A85CFF','FFB332','EB4F8A','BC382C','6751B7','32A080','244D83','B5BB31','E36B28','8F3054')
lamps=('FF355C','31EEFF','FF390D','FF355C','FF3C15','FF35AA','46FFE1','54CBFF','FF352F','FF2B18','6AD1FF')
tips=(31,64,34,52,32,49,39,47,39,46,43)
shoot=(1,9,10,15,18,19)
pair=(1,9,18)
sides=(-1,1)
palette={'carbon':'222A3E','steel':'59637A','bright':'99ACC8','glove':'303948','bone':'E2CFAC','bolt':'D69248',
         'black':'101629','chalk':'F5EBCF','ink':'351D30','role':'7AB193','glow':'FC6A5B','blue':'42859B','tape':'EFD14E'}
parts={}
def shape(t):
    return ('heavy' if t in (2,7,15) else 'slim' if t in (1,10,19) else 'standard')
def wrist(style):
    # Elbow at local origin. The distal 34 cm socket meets a curled palm.
    h=style=='heavy';s=style=='slim'
    w=11 if h else 7 if s else 9
    hub('steel',(0,0,-1),6.5 if h else 5.6,w*1.55,10,Y,'Paired elbow drum')
    for q in sides:
        hub('black',(0,q*w*.79,-1),4.25,1.52,9,Y,'Sealed axle')
        hub('bolt',(0,q*w*.92,-1),2.29,1.2,6,Y,'Through pin')
    stack('black',[(-30,0,0,9,10,2),(-7,0,0,12,11,2),(-1,0,0,10,11,2)],'Radius')
    stack('role',[(-24,1,0,w*1.34,w*1.41,2.5),(-16,1,0,w*1.92,w*1.94,3.5),
                  (-7,1,0,w*1.7,w*1.81,3)],'Elbow armor')
    stack('steel',[(-34,0,0,8,8,2),(-30,0,0,10,11,2),(-24,0,0,11,10,2)],'Piston')
    for q in sides:
        beam('bright',(-2,q*4,-28),(-3,q*5.5,-19),1.56,n=6,label='Coupler')
        side('carbon',-.22,q*w*.85,-13,w,.86,8,1,'Hydraulic manifold')
        box('glow',-.3,q*w*.91,-13,1.93,.8,5,'Actuator charge')
    box('bone',w*.86,0,-13.15,2.2,6.2,4.6,'Unit tag')
    hub('black',(0,0,-32),5.42,4.5,8,Z,'Glove seal')
def grip(t):
    # Palm attached to implement. Four separate knuckles bend around a
    # riveted grip, with a diagonal thumb folding over the trigger guard.
    beam('steel',(1,0,-10.4),(0,0,9),3.04,n=8,label='Grip axle')
    hub('bolt',(1,0,-10.6),3.69,1.69,8,Z,'Heel screw')
    side('glove',-2.72,.8,0,10.2,8.8,14.8,1.8,'Palm')
    side('steel',-2.7,4.47,.3,8.6,2.91,12.3,2,'Dorsal plate')
    for i in range(4):
        z=-5+i*3.45
        x=1.82+.28*(i in (1,2))
        box('carbon',x,2.2,z,6.71,4.73,3.03,'Finger')
        box('bright' if i==3 else 'steel',x+.5,3.95,z,4.5,1.96,2.37,'Knuckle')
        box('glove',x+1.76,-.91,z,3.37,3.6,2.95,'Fold')
    beam('carbon',(-5,-2,4),(2,-3,-1),2,n=6,label='Thumb hinge')
    beam('bright',(-5,-3,4),(.7,-4,.55),1.13,n=5,label='Thumb plate')
    if t in pair:
        # Off hand on an offset support, 15 forward and 10 toward the left.
        beam('steel',(15,-2,8),(15,-10,0),2.48,n=7,label='Angled grip')
        side('glove',15,-10,.5,10.5,10,9,2,'Support palm')
        for i in range(4):
            x=10.7+2.76*i
            box('carbon',x,-8.5,3.81,2.54,6.6,5,'Wrapped support digit')
            box('steel',x,-10.84,6.08,1.91,4,2.01,'Gusset')
        box('role',15,-14.5,0,9.3,2.4,6.24,'Serial')
def vent(x,y,z,count,spacing,span,col='black'):
    for q in sides:
        for i in range(count):
            a=x+spacing*i
            band(col,q*y,.6,[(a,z-span*.5),(a+1.4,z-span*.5),(a+2.7,z+span*.5),(a+1.3,z+span*.5)],'Deep vent')
def rivets(y,pairs):
    for q in sides:
        for x,z in pairs:
            hub('bright',(x,q*y,z),.91,.94,6,Y,'Lock bolt')
def stripe(x,y,z,count,span=5):
    for q in sides:
        for i in range(count):
            a=x+2.88*i
            band('tape',y*q,.79,[(a,z-span*.5),(a+1.4,z-span*.5),(a+3.3,z+span*.5),(a+1.9,z+span*.5)],'Stripe')
def tube(a,b,r,q=0,z=11):
    hub('steel',((a+b)*.5,q,z),r,b-a,10,X,'Pressure barrel')
    hub('black',(b-2,q,z),r*1.36,4,10,X,'Muzzle brake')
    hub('bright',(b-.66,q,z),r*1.38,.94,10,X,'Concentric lip')
    hub('black',(b-.21,q,z),r*.97,.4,10,X,'Muzzle recess')
    hub('glow',(b-.08,q,z),r*.58,.22,8,X,'Discharge port')
def body(x0,x1,w=10,z=11):
    spine('carbon',[(x0,w*.4,z-3,z+5,1,1),(x0+5,w*.5,z-5,z+6,2,1.42),
                   (x1,w*.5,z-5,z+5,1.5,1.5)],'Receiver')
    for q in sides:
        side('role',.35*x0+.65*x1,q*w*.484,z,(x1-x0)*.65,1.35,8.7,1.7,'Breech')
        side('steel',x0+6,q*w*.478,z+1,8,1.28,7,1.2,'Inspection lock')
        box('glow',x0+5,q*(w*.5+.37),z+1,4.1,1.24,2.34,'Charge window')
    rivets(w*.5+.52,[(x1-3,z-1)])
def rifle():
    body(-12,24)
    side('black',-17,0,11,17,6.1,5.4,1.44,'Stock brace')
    band('steel',0,8,[(-26,4),(-23,5),(-12,10),(-12,15),(-26,15)],'Butt')
    side('carbon',-26,0,9,3.3,8.8,14,1.38,'Butt pad')
    band('steel',0,5.91,[(8,8),(14,7),(17,-7),(10,-9)],'Magazine')
    box('black',14,0,-8,9,7,3)
    face('bone',30,0,11,19,9.67,9,1.92,'Upper body')
    tube(37,64,2.48)
    for q in (-1,1):
        side('carbon',34,q*4.45,12,26,2.5,5,1.49,'Linear rail')
        box('glow',36,q*5.8,12,15,.58,1.15)
    hub('role',(48,0,11),4.9,7,9,X,'Collar')
    vent(6,5.51,11,4,3,5)
    box('steel',1,0,17,13,4,4)
    hub('black',(0,0,21),3.82,17,10,X,'Optic')
    hub('bolt',(7,0,21),4.52,3.02,9,X,'Objective')
    hub('glow',(8.53,0,21),2.81,.53,8,X,'Sight')
    for i in range(4):box('steel',19+i*3.46,0,16.2,2.5,3.4,2.43)
def scatter():
    body(-9,25,13)
    face('black',28,0,11,16,21,14,2.55,'Choke block')
    for q in sides:
        side('role',29,q*10.1,11,19,2.32,12,2,'Feed panel')
        hub('role',(8,q*6,4),7.33,3.52,9,Y,'Feed drum')
        hub('black',(8,q*7.2,4),5.1,2.12,8,Y,'Drum lock')
        hub('bolt',(8,q*8.2,4),2.5,.91,7,Y,'Shaft')
    tube(30,49,2.9)
    for q in sides:tube(30,46,2.75,q*7)
    stripe(22,11.25,11,4)
    box('black',-1,0,18,8,5.87,4)
    face('glow',3.8,0,18,1.9,4,2)
def heal():
    body(-7,18)
    tube(15,39,2.17)
    for q in sides:
        beam('bone',(12,3*q,10),(28,7*q,11),2.16,n=6,label='Conduit arm')
        beam('glow',(19,5*q,7),(32,7*q,8),1.2,n=6,label='Fluid line')
    for x in (24,34):
        rim('role',(x,0,11),10.85,2.15,3.45,12,label='Sync ring')
        rim('glow',(x+2,0,11),9.67,.88,.94,10,label='Contact light')
    hub('steel',(6,0,20),3.92,8,8,Z,'Reservoir')
    hub('glow',(6,0,21),4.03,4.25,8,Z,'Serum')
def shield():
    body(-9,25,15)
    tube(16,47,4.82)
    face('role',26,0,11,6,25,29,4.5,'Mantlet')
    face('black',29,0,11,2,21,25,4,'Backing')
    for q in sides:
        face('steel',31,q*8,11,2.9,5.6,23,2.24,'Shutter')
        face('glow',32.52,q*8,11,.7,1.5,14)
        hub('bolt',(32.8,8*q,2),1,1,6)
    vent(3,7.8,11,5,3,5)
    hub('bolt',(35,0,11),5.76,4,10)
def mortar():
    body(-12,15,11)
    tube(9,46,8.2)
    for x,col in [(10,'black'),(16,'role'),(22,'bone'),(38,'role')]:
        hub(col,(x,0,11),9.43,4.13,10)
    for q in sides:
        side('carbon',24,9*q,11,29,2.42,6.27,2,'Guide')
        box('glow',21,10*q,11,14,1.31,2.02)
    face('black',-4,0,11,8,14,18,2.5)
    hub('role',(-3,0,12),8,7,10,X)
    box('steel',4,0,18,3.1,4,12)
    rim('bolt',(5,0,25),4.81,1.47,2,10)
def fork():
    body(-7,14)
    tube(10,43,1.84)
    for q in sides:
        beam('steel',(11,0,11),(19,q*9,11),2.94,n=7)
        beam('bone',(19,q*9,11),(39,q*7,11),2.62,1.12,n=7)
        beam('glow',(19,q*7,11),(38,q*5.8,11),1.22,n=5)
    rim('bolt',(24,0,11),11.89,1.81,2.8,13,label='Flywheel')
    rim('glow',(29,0,11),7.89,1.27,2.1,12,label='Energizer')
    hub('carbon',(34,0,11),3.76,5,8)
    hub('glow',(35,0,11),3.93,2.21,8)
def ram():
    # Pneumatic knuckleduster with its blade below the wrist.
    for q in sides:
        side('role',8,q*7.1,0,19,3.57,16,3,'Closed guard')
        hub('black',(10,q*8.81,0),6.2,1.6,10,Y,'Keeper')
        hub('bolt',(10,q*9.53,0),4.21,1.4,8,Y,'Turn wheel')
        hub('glow',(10,q*10.3,0),1.66,.54,6,Y,'Push signal')
    face('carbon',15,0,0,7,20,18,3.71,'Piston seat')
    hub('steel',(21,0,0),8.11,12,10)
    hub('glow',(20,0,0),8.46,3.42,10)
    face('black',27,0,0,6,22,23,3.49,'Ram head')
    for y in (-5.6,0,5.6):
        face('bright',30,y,0,2,4.74,17,1.85,'Impact rib')
        for q in sides:hub('bolt',(31.28,y,q*5.92),.97,.65,6)
    face('role',29,0,0,3,25,6,1.4,'Cross brace')
    for q in sides:
        face('glow',30.93,9.23*q,0,1,4.8,3.24,1.2)
def hammer():
    beam('black',(-6,0,0),(23,0,0),6.82,5.32,n=8,label='Shaft')
    for q in sides:
        side('steel',4,q*6,0,23,4.8,8,2,'Handle')
        beam('bolt',(0,q*4,-4),(17,q*6,-7),1.8,n=6)
    hub('glow',(12,0,0),6.91,4,9)
    face('role',23,0,0,14,30,30,4.81,'Piledriver')
    face('carbon',29,0,0,5,34,34,6.24,'Plate')
    face('steel',32,0,0,4,31,31,5,'Drop face')
    for q in sides:
        hub('black',(22,14.22*q,0),10.62,5,11,Y)
        hub('bright',(22,16.31*q,0),8.2,3.37,10,Y)
        hub('glow',(22,18.13*q,0),5.5,.8,9,Y)
        for r in sides:hub('black',(34.36,9*q,9*r),2.28,1.5,7)
        box('black',34.32,0,q*4.5,1.29,22,4.9)
        box('glow',34.97,0,q*4.5,.55,18,2.26)
def blade():
    # Crescent trench sabre. Offset channel and tip catch the moving light.
    side('black',6.5,0,0,15,8.7,13,2.75,'Knuckle guard')
    face('bolt',13,0,0,5.3,12,26,3,'Guard')
    for q in sides:
        band('steel',q*2.3,3.62,[(12,-5),(26,-6),(38,-1),(52,14),(24,5),(12,4)],'Saber cheek')
        band('ink',q*4.18,.87,[(12,-2),(23,-4),(44,8),(22,2)],'Hollow')
        band('glow',q*4.7,.44,[(14,-2),(23,-2.6),(43,7.8),(22,0)],'Charge line')
        hub('role',(8,q*4,0),6,3.55,10,Y)
        hub('glow',(8,q*6,0),3.3,1.11,8,Y)
    band('bright',0,4.91,[(14,-5),(29,-8),(38,-2),(52,14),(38,0),(28,-5)],'Swept bevel')
    band('chalk',0,2.91,[(14,6),(28,7),(52,14),(28,4)],'Back cut')
    for q in sides:beam('role',(6,q*3,0),(15,q*6,-11),2,n=7)
def wheel():
    face('carbon',10,0,0,10,13,13,2,'Flywheel seat')
    for q in sides:
        side('role',13,q*6,0,25,4.44,11,2,'Crook')
        hub('steel',(20,q*8,0),7.5,3.42,9,Y)
        hub('glow',(20,q*10,0),4,1.7,9,Y)
    hub('black',(20,0,0),12,11,12,Y)
    rim('bright',(20,0,0),12.35,2.47,11,12,axis=1,label='Impact race')
    for i in range(8):
        a=pi*i*.25
        x,z=20+cos(a)*10.9,sin(a)*10.9
        q=[(x+dx*cos(a)-dz*sin(a),z+dz*cos(a)+dx*sin(a))
            for dx,dz in [(-1,-3),(2,-2),(2,2.1),(-1,3)]]
        band('bolt' if i%2 else 'role',0,12.5,q,'Blunt tooth')
    beam('steel',(0,0,-6),(13,0,-4),3.11,n=7)
def hook():
    side('black',7,0,0,14,8.7,15,2.5,'Pivot')
    for q in sides:
        band('role',q*4.08,3.8,[(8,6*q),(26,10*q),(39,2*q),(34,0),(19,3*q),(10,0)],'Hook')
        band('bright',q*4.08,2.61,[(16,4*q),(33,-2*q),(39,2*q),(26,6*q)],'Tooth')
        hub('carbon',(10,5.23*q,0),5.85,4.33,9,Y)
        hub('glow',(10,7.55*q,0),3.2,.72,8,Y)
        beam('glow',(17,5.33*q,5*q),(25,5.33*q,7*q),1.21,n=6,label='Charged spine')
    face('bolt',13,0,0,4.13,16.5,4.85,1.27,'Bridge')
def compact(t,tier):
    # Rigid, single-shoulder stock. Pitch the barrel downward relative to the
    # neutral shoulder. The locomotion adapter brings it level on commitment.
    y=0
    base=(31,0,-38)
    role=roles.index(t)
    sparse=tier==2
    if sparse:
        box('role',0,0,-13,15,18,35,'Shoulder')
        if t in shoot:
            band('carbon',0,12,[(-6,-20),(34,-34),(34,-43),(-6,-32)],'Coupler')
        else:box('carbon',0,0,-40,14,14,26,'Gauntlet')
    else:
        face('role',1,0,-6,22,22,26,4.31,'Shoulder')
        beam('carbon',(0,0,-7),(0,0,-29),7,n=7)
        hub('steel',(0,0,-27),7.5,18,7,Y)
        if t in shoot:beam('role',(0,0,-29),base,8,6,n=6)
        else:beam('role',(0,0,-29),(0,0,-52),8,6,n=6)
    start=len(p.current)
    if t in shoot:
        length=tips[role]
        w=17 if t in (9,15,18) else 10
        h=17 if t in (15,18) else 11
        box('black',11,y,10,38,w,h)
        box('steel',(24+length)*.5,y,11,length-24,9 if t!=9 else 17,8.5)
        if not sparse:
            box('role',9,0,14,25,w+1,5)
            if t==1:box('steel',0,0,21,18,6,6)
            if t==19:box('bone',25,0,11,7,24,16)
            if t==10:face('bone',29,0,11,4,19,19,3)
            if t==15:face('role',22,0,11,6,29,25,3)
        if t in (9,15,18):box('role',25,0,11,18,w+2,15)
        box('glow' if not sparse else 'bolt',length,0,11,1,7,6)
        p.current[start:]=p.posed(p.current[start:],base,(-12,0,0))
    else:
        end=tips[role]
        box('steel',8,0,0,18,11,12)
        if t in (4,16):
            band('bright',0,7,[(12,-5),(24,-6),(end,10),(20,4),(12,7)],'Blade')
            if t==16:band('role',0,7,[(11,4),(end,-9),(25,-4),(11,-4)],'Tooth')
        else:box('role',end-9,0,0,19,20 if t==0 else 25,24)
        if not sparse or t in (0,4):
            box('glow',13,0,0,5,15,16)
        p.current[start:]=p.posed(p.current[start:],(0,0,-57),(-90,0,0))
def build():
    parts.clear()
    def record(key,emit,*args):
        p.part('rivearm_'+key);emit(*args)
        parts[key]=p.current
    for style in ('heavy','standard','slim'):record(style,wrist,style)
    cast=(ram,rifle,hammer,blade,wheel,scatter,heal,shield,hook,mortar,fork)
    for i,(t,name) in enumerate(zip(roles,names)):
        record(name,grip,t)
        cast[i]()
        for tier in (1,2):record(name+('_mid' if tier==1 else '_far'),compact,t,tier)
def render_tri(seg):
    def fmt(v):return '0' if abs(v)<.0005 else f'{v:.3f}'.rstrip('0').rstrip('.')
    for mat,a,b,c in p.tris(seg):
        color=' '.join(map(str,bytes.fromhex(palette[mat])))
        yield f'{color} '+ ' '.join(map(fmt,a+b+c))+'\n'
def manifest(validate):
    rows=[]
    for k,pieces in parts.items():
        faces=list(render_tri(pieces))
        lamp=any(mat=='glow' for _,mat,_,_ in pieces)
        path=out/('rivearm_'+k+'.tri')
        data=''.join(faces).encode('ascii')
        if validate:assert path.read_bytes()==data,path
        else:path.write_bytes(data)
        print(path.name,len(faces),lamp)
        rows.append('    {TEXT("'+path.stem+'"),'+str(len(faces))+','+('true' if lamp else 'false')+'},')
    src='// Generated via Art/RivetArms.py. Actor-local coordinates in cm.\n'+\
        'static constexpr FBase Designs[]={\n'+'\n'.join(rows)+'\n};\n'+\
        'static constexpr uint32 PaintCodes[]={'+','.join('0x'+c for c in colors)+'};\n'
    return src

def studio():
    import bpy
    from mathutils import Vector
    from math import radians
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    scene=bpy.context.scene
    scene.world=bpy.data.worlds.new('Signal Works')
    scene.world.color=(.031,.042,.099)
    image=bpy.data.images.load(str(here/'T_Galleria.tga'))
    image.colorspace_settings.name='Non-Color';image.alpha_mode='CHANNEL_PACKED'
    mats={}
    def material(ink,i):
        c=colors[i] if ink=='role' else lamps[i] if ink=='glow' else palette[ink]
        if c in mats:return mats[c]
        def linear(x):
            s=x/255.
            return s/12.92 if s<=.04045 else ((s+.055)/1.055)**2.4
        color=tuple(map(linear,bytes.fromhex(c)))+(1.,)
        m=bpy.data.materials.new(ink+' '+c);mats[c]=m
        m.diffuse_color=color;m.use_nodes=True
        graph=m.node_tree
        b=graph.nodes.get('Principled BSDF')
        b.inputs['Base Color'].default_value=color
        b.inputs['Metallic'].default_value=.41 if ink in ('bright','steel','bolt') else .16
        b.inputs['Roughness'].default_value=.36
        if ink=='glow':
            b.inputs['Emission Color'].default_value=color
            b.inputs['Emission Strength'].default_value=3.3
        else:
            t=graph.nodes.new('ShaderNodeTexImage')
            t.image=image;t.location=-744,145
            w=graph.nodes.new('ShaderNodeMath')
            w.operation='MULTIPLY_ADD'
            w.inputs[1].default_value=.74;w.inputs[2].default_value=.61;w.location=-430,146
            graph.links.new(t.outputs['Alpha'],w.inputs[0])
            colorMix=graph.nodes.new('ShaderNodeVectorMath')
            colorMix.operation='SCALE';colorMix.inputs[0].default_value=color[:3]
            colorMix.location=-177,222
            graph.links.new(w.outputs[0],colorMix.inputs['Scale']);graph.links.new(colorMix.outputs[0],b.inputs['Base Color'])
            sep=graph.nodes.new('ShaderNodeSeparateColor');sep.location=-390,-76
            graph.links.new(t.outputs['Color'],sep.inputs[0]);graph.links.new(sep.outputs[2],b.inputs['Roughness'])
        return m
    def object_for(name,model,index,group):
        vertices=[];polys=[];dyes=[]
        for _,ink,verts,faces in model:
            j=len(vertices);vertices.extend(verts)
            for f in faces:
                for k in range(1,len(f)-1):
                    polys.append((j+f[0],j+f[k],j+f[k+1]));dyes.append(material(ink,index))
        mesh=bpy.data.meshes.new(name)
        mesh.from_pydata(vertices,[],polys)
        assert not mesh.validate(), name
        mesh.update()
        for m in dict.fromkeys(dyes):mesh.materials.append(m)
        indices={m:k for k,m in enumerate(mesh.materials)}
        uv=mesh.uv_layers.new(name='Galleria').data
        for tri,ink in zip(mesh.polygons,dyes):
            tri.material_index=indices[ink]
            n=tri.normal
            u=Vector((1,0,0) if abs(n.z)>.97 else (0,0,1)).cross(n).normalized()
            v=n.cross(u)
            for j in tri.loop_indices:
                pt=mesh.vertices[mesh.loops[j].vertex_index].co
                uv[j].uv=pt.dot(u)/32,pt.dot(v)/32
        ob=bpy.data.objects.new(name,mesh);group.objects.link(ob)
        return ob
    near=bpy.data.collections.new('Held instruments');scene.collection.children.link(near)
    stock=bpy.data.collections.new('Shoulder lods');scene.collection.children.link(stock)
    stock.hide_render=stock.hide_viewport=True
    for i,(t,n) in enumerate(zip(roles,names)):
        for k,lod in enumerate(('_mid','_far')):
            q=object_for(n+lod,parts[n+lod],i,stock)
            q.location=(70*(i%4),77*k,90*(2-i//4))
        obj=object_for(n+' / '+tools[i],parts[n],i,near)
        obj.location=(101*(i%3)-(20 if t==1 else 12),0,69*(3-i//3))
        obj.rotation_euler=(radians(-10),radians(-7),radians(-21))
        obj['Muzzle local']=tuple((tips[i],0,11 if t in shoot else 0))
        obj['Two hands']=t in pair
    for j,s in enumerate(('heavy','standard','slim')):
        q=object_for('Piston '+s,parts[s],j,near)
        q.location=173+27*j,0,20
        q.rotation_euler=(radians(-9),0,radians(-121))
    target=Vector((100,0,111))
    bpy.ops.object.camera_add(location=(125,-900,236))
    camera=bpy.context.object;scene.camera=camera
    camera.data.type='ORTHO';camera.data.ortho_scale=334;camera.data.clip_end=2000
    camera.rotation_euler=(target-camera.location).to_track_quat('-Z','Y').to_euler()
    for pos,rgb,energy,size in [((55,-251,410),(.93,.98,1),1250000,220),
                                  ((274,125,290),(.62,.83,1),1540000,171),
                                  ((-97,-221,83),(1,.81,.65),870000,244)]:
        bpy.ops.object.light_add(type='AREA',location=pos)
        ob=bpy.context.object;ob.data.color=rgb;ob.data.energy=energy;ob.data.size=size
        ob.rotation_euler=(target-ob.location).to_track_quat('-Z','Y').to_euler()
    scene.render.engine='CYCLES';scene.cycles.samples=4;scene.cycles.use_denoising=True
    scene.render.resolution_x=1312;scene.render.resolution_y=1120;scene.render.resolution_percentage=100
    bpy.ops.wm.save_as_mainfile(filepath=str(here/'RivetArms.blend'),compress=True)
    if '--render' in sys.argv:
        scene.render.filepath=str(here.parent/'Saved/Release13'/'RivetArms.png')
        bpy.ops.render.render(write_still=True)
if __name__=='__main__':
    build()
    validate='--validate' in sys.argv
    src=manifest(validate)
    inc=here.parent/'Source/Flux/RivetArmsParts.inl'
    if validate:assert inc.read_text()==src
    elif '--staged' in sys.argv:
        (here.parent/'Saved/Release13/RivetArmsParts.inl').write_text(src)
    else:inc.write_text(src)
    if not validate:studio()

