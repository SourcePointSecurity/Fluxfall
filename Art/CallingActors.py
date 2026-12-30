"""Fluxfall 1.2.1 • spectral fireteam, sentry, lynx, medic, marionette and kestrel.
Blender 5.3 background script. Centimetres, +X forward, +Y right, +Z up.
All shapes are authored here. The low and full rigs use matching moving
light marks and the same pivots. Build steps in Rounds/CallingArt121.md.
"""
import bpy,bmesh,math,json,sys
from mathutils import Vector, Matrix
from pathlib import Path
from math import sin,cos,pi
sys.dont_write_bytecode=True
ART=Path(__file__).resolve().parent
QA=ART.parent/'Saved/Release13/Insignia'
OUT=ART.parent/'Content/Models'
QA.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
bpy.context.preferences.filepaths.file_preview_type='NONE'
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.unit_settings.length_unit='CENTIMETERS'
catalog=[]
proof={}
names=('Wake watch','Lantern guard','Old salt','Tide dial','Amber lynx','Rescue flight','Puppet theatre','Kestrel chase')
inks=('69ffcb','72e6ff','94ffde','ffc855','ffc374','80ffea','dd9aff','ade881')
body=('156561','304880','284e57','ce5724','b45c21','208585','522880','155f54')
facet=('40baa2','579fba','4b8393','eb9342','de922e','66c7bf','bb6fe3','55a766')
styles=('Hooded outrider','Fin guard','Helm captain','Survey turret','Dusk runner','Mercy unit','Porcelain magician','Copper kestrel')
all_mats={}
def colors(i):
    swatches=dict(ink='171e31',dark='263349',steel='647f93',nickel='9eb2bf',
                  enamel=body[i],edge=facet[i],trim='e9bc72',milk='e6e3c9',
                  lamp='ff355c',star='fff0ff',fur='573429',white='c3ecdf')
    result=[]
    for name,rgb in swatches.items():
        key=(name,rgb,inks[i] if name=='lamp' else '')
        if key not in all_mats:
            m=bpy.data.materials.new(styles[i]+' · '+name)
            m['rgb']=list(bytes.fromhex(rgb))
            raw=bytes.fromhex(inks[i] if name=='lamp' else 'ffffdc' if name=='star' else rgb)
            m.diffuse_color=[(c/255.)**2.2 for c in raw]+[1.]
            m.metallic=.6 if name in ('nickel','steel','trim') else .27
            m.roughness=.36
            all_mats[key]=m
        result.append(all_mats[key])
    return list(swatches),result
def part(fn,parent,pos,angles=(0,0,0)):
    global joints,label,pivot,verts,faces,paints
    label=fn
    pivot=(parent,pos,angles)
    verts=[];faces=[];paints=[]
def add(bm,color,pos,rot=None,detail=False):
    if detail and low:
        bm.free()
        return
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bmesh.ops.triangulate(bm,faces=list(bm.faces))
    bm.verts.index_update()
    base=len(verts)
    for p in bm.verts:
        q=(rot@p.co if rot else p.co)+Vector(pos)
        verts.append(tuple(q))
    for f in bm.faces:
        ids=[base+v.index for v in f.verts]
        if len(ids)==3 and f.calc_area()>.00015:
            faces.append(ids)
            paints.append(keys.index(color))
    bm.free()
def box(c,p,d,b=.45,angle=0,detail=False):
    if detail and low:return
    bm=bmesh.new();bmesh.ops.create_cube(bm,size=1.)
    for v in bm.verts:
        for j,r in enumerate(d):v.co[j]*=r
    if b and not low:
        bmesh.ops.bevel(bm,geom=list(bm.edges),offset=min(min(d)*.39,b),segments=1,affect='EDGES')
    add(bm,c,p,Matrix.Rotation(angle,3,'Y') if angle else None)
def orb(c,p,d,detail=False):
    if detail and low:return
    bm=bmesh.new()
    bmesh.ops.create_icosphere(bm,subdivisions=1 if low else 2,radius=1)
    for v in bm.verts:
        for j,r in enumerate(d):v.co[j]*=r
    add(bm,c,p)
def rod(c,a,b,r,r2=None,n=12,detail=False):
    if detail and low:return
    a,b=Vector(a),Vector(b)
    if (b-a).length<.02:return
    bm=bmesh.new()
    bmesh.ops.create_cone(bm,cap_ends=True,cap_tris=False,
       segments=max(5,n//2) if low else n,radius1=r,radius2=r if r2 is None else r2,depth=(b-a).length)
    add(bm,c,(a+b)*.5,(b-a).to_track_quat('Z','Y').to_matrix())
def spindle(c,p,r,l,axis='Z',r2=None,n=12,detail=False):
    d={'X':(l/2,0,0),'Y':(0,l/2,0),'Z':(0,0,l/2)}[axis]
    rod(c,Vector(p)-Vector(d),Vector(p)+Vector(d),r,r2,n,detail)
def hoop(c,p,r,w,axis='X',n=18,detail=False):
    if detail and low:return
    steps=n if not low else max(6,n//2)
    pts=[]
    for i in range(steps):
        a=i*2*pi/steps
        q={'X':(0,r*cos(a),r*sin(a)),'Y':(r*cos(a),0,r*sin(a)),'Z':(r*cos(a),r*sin(a),0)}[axis]
        pts.append(Vector(p)+Vector(q))
    for a,b in zip(pts,pts[1:]+pts[:1]):rod(c,a,b,w,n=6)
def blade(c,profile,y,depth,detail=False):
    # Chiseled plate in XZ with its center crest raised on both faces.
    if detail and low:return
    bm=bmesh.new()
    a=[bm.verts.new((u,y-depth/2,v)) for u,v in profile]
    b=[bm.verts.new((u,y+depth/2,v)) for u,v in profile]
    for ring in (a,b):
        peak=sum((p.co for p in ring),Vector())/len(ring)
        peak.y+=(-.21 if ring is a else .21)*depth
        tip=bm.verts.new(peak)
        for j,v in enumerate(ring):
            bm.faces.new((v,ring[(j+1)%len(ring)],tip))
    for j,v in enumerate(a):
        k=(j+1)%len(a)
        bm.faces.new((v,a[k],b[k],b[j]))
    add(bm,c,(0,0,0))
def end():
    mesh=bpy.data.meshes.new(label)
    mesh.from_pydata(verts,[],faces)
    o=bpy.data.objects.new(label,mesh)
    coll.objects.link(o)
    par,position,rotation=pivot
    o.parent=rig if par<0 else joints[par]
    o.location=position
    o.rotation_euler=rotation
    o['socket']=len(joints)
    o['owner_link']=par
    for m in mats:mesh.materials.append(m)
    for f,p in zip(mesh.polygons,paints):f.material_index=p
    mesh.validate(verbose=False);mesh.update();mesh.calc_loop_triangles()
    key='calling_actor_%d_%02d%s'%(variant,len(joints),'_lo' if low else '')
    lines=[]
    for f in mesh.loop_triangles:
        rgb=tuple(mesh.materials[f.material_index]['rgb'])
        a,b,c=[mesh.vertices[j].co for j in f.vertices]
        if (b-a).cross(c-a).length<.0002:continue
        lines.append('%d %d %d '%rgb+' '.join('%.3f'%q for v in (a,c,b) for q in v))
    assert 0<len(lines)<9300 and max(abs(k) for xyz in verts for k in xyz)<160,key
    payload=('\n'.join(lines)+'\n').encode('ascii')
    path=OUT/(key+'.tri')
    if not path.exists() or path.read_bytes()!=payload:path.write_bytes(payload)
    catalog.append(dict(file=key,name=label,actor=variant,lod=int(low),index=len(joints),parent=par,
                        triangles=len(lines),lamp=any(t.startswith('255 53 92 ') for t in lines)))
    joints.append(o)
def shade(i):
    # The three spirits share mounting geometry and carry different weapons,
    # crests and apparition silhouettes.
    part('Floating rib cage',-1,(0,0,47))
    spindle('ink',(0,0,0),9,23,'Z',13)
    spindle('enamel',(0,0,2),10,17,'Z',14)
    spindle('trim',(0,0,11.2),13.7,1.4,'Z',13.4)
    spindle('dark',(0,0,12.3),8,4,'Z')
    spindle('edge',(0,0,-7.5),9,2.5)
    spindle('ink',(0,0,-10.3),9.6,3.2,'Z',10.7)
    spindle('steel',(0,0,-12),9,1.4)
    box('dark',(-9.5,0,3),(6,18,19),1.8)
    for side in (-1,1):
        # Three articulated-looking ribs bridge the cuirass and the spirit core.
        for j in range(3):
            rod('white' if i!=2 else 'nickel',(11,0,6-j*4.4),(8,side*(10-j),9-j*4.3),1.2,.9,n=7,detail=j==1)
        box('ink',(-10,side*7,2),(5,5,17),.8)
        spindle('edge',(-10,side*7,3),2.25,13)
        spindle('lamp',(-10,side*7,10),1.85,2.2)
        if i==1:blade('edge',[(-8,9),(-15,27),(-11,31),(-4,12)],side*11,3.5)
        if i==2:box('nickel',(-2,side*12,9),(14,7.5,7),1.)
    spindle('ink',(11.8,0,2),5.4,3,'X')
    spindle('trim',(13.6,0,2),4.2,1.1,'X')
    spindle('lamp',(14.4,0,2),3.4,1.5,'X',1.6)
    for j in range(4):
        a=j*pi/2
        spindle('star',(14.1,cos(a)*4.65,2+sin(a)*4.65),.46,1.1,'X',n=6,detail=True)
    end()

    part('Watcher helm',0,(0,0,18))
    orb('enamel',(-1,0,1),(10,10,10))
    box('ink',(4,0,0),(11,16,13),2.5)
    box('white',(8.5,0,-3),(5.2,10.9,7),1.7)
    box('dark',(10.8,0,-4.5),(1.4,7.9,4),.52)
    for y in (-2.6,0,2.6):
        box('milk',(11.7,y,-4.6),(1.1,1.35,4.1),.18,detail=True)
    for s in (-1,1):
        rod('lamp',(9.7,s*1.2,1.25),(9.6,s*7.2,3.2),1.25,1.63,n=8)
        spindle('ink',(1,s*9.2,.5),4.5,3.4,'Y')
        spindle('trim',(1,s*10.9,.5),3.6,.9,'Y')
        spindle('lamp',(1,s*11.6,.5),1.9,.7,'Y')
        if i==0:
            blade('edge',[(3,6),(-7,15),(-9,11),(-10,-3),(-4,-9),(1,-4)],s*7.5,5.7)
            blade('trim',[(-3,12),(-8,14),(-7,6)],s*9.7,1.25,True)
        elif i==1:
            rod('trim',(-4,s*6,6),(-5,s*13,11),2.6,1.8,n=7)
            rod('white',(-5,s*13,11),(-11,s*14,19),1.9,.14,n=7)
        else:
            box('steel',(2,s*7.7,5.4),(13,5.2,7),1.1)
            spindle('lamp',(8.9,s*7.7,5),1.12,1.2,'X')
    if i==0:
        blade('enamel',[(-13,7),(-5,13),(8,11),(13,5),(3,5),(-8,-3)],0,11)
        spindle('trim',(2,0,6),9.3,1.3,'Z',8.6)
    elif i==1:
        blade('edge',[(-7,6),(-12,17),(0,10),(9,6)],0,5)
        spindle('trim',(0,0,7),8.5,1.3,'Z',7.7)
    else:
        spindle('dark',(0,0,7),11,4,'Z',10)
        spindle('trim',(0,0,9),10.4,1.1)
        spindle('enamel',(0,0,10.5),8.6,2.6,'Z',6.3)
    end()

    part('Echo rifle' if i==0 else 'Needle carbine' if i==1 else 'Rotary cannon',0,(10,5,0))
    barrel=(31,40,34)[i]
    box('ink',(7,0,0),(19,9 if i!=2 else 12,8),1.4)
    box('edge',(7,0,2.5),(14,9.7,4),.9)
    box('trim',(11,0,-5),(6,5,5.5),.45,angle=-.16)
    spindle('steel',((16+barrel)/2,0,0),2.05,barrel-16,'X')
    spindle('trim',(15.7,0,0),4.2,2.8,'X')
    if i==2:
        for n in range(5):
            a=2*pi*n/5
            spindle('nickel',(24,3.7*sin(a),3.7*cos(a)),1.15,17,'X',n=7)
        for x in (20,29):spindle('enamel',(x,0,0),5.4,1.6,'X')
    elif i==1:
        spindle('ink',(6,0,6),2.5,10,'X')
        spindle('lamp',(11.2,0,6),1.78,.65,'X')
        spindle('enamel',(24,0,0),3.2,12,'X')
    else:
        box('enamel',(20,0,0),(10,6.8,6),.6)
        for dy in (-3.45,3.45):
            for j in range(4):box('ink',(17+j*2,dy,0),(1.1,.6,2.5),.06,detail=True)
    spindle('ink',(barrel-1.4,0,0),3.72,3.9,'X')
    spindle('trim',(barrel+.1,0,0),3.8,.98,'X')
    spindle('lamp',(barrel+.7,0,0),2.42,.8,'X')
    end()
    for s in (-1,1):
        part('Left vambrace' if s<0 else 'Right vambrace',0,(0,s*12,7))
        orb('ink',(0,0,0),(6.6,6.1,6.2))
        box('enamel',(0,s*2,2),(14,8,9),1.8)
        box('trim',(0,s*2,5.9),(14.3,8.3,1.3),.4)
        spindle('steel',(1,s*5,2),3.5,2.7,'Y')
        spindle('white',(1,s*6.5,2),1.53,1.2,'Y')
        rod('dark',(0,s*1,-1),(3,s*2,-11),3.54,3.12)
        rod('edge',(3,s*2,-11),(11,-s*1,-10),3.89,3.3)
        rod('trim',(10,-s,-10),(12,-s*2,-10),3.64)
        orb('white',(13,-s*2,-10),(3.3,3.6,3.4))
        if i==2:blade('steel',[(-6,-2),(-11,7),(-2,10),(7,5),(8,0)],s*5,3.5)
        end()
    part('Spirit trail',0,(0,0,-12))
    spindle('edge',(0,0,-6),6.1,14,'Z',9.7)
    spindle('dark',(0,0,-12),3.4,12,'Z',6.3)
    for n in range(6):
        a=n*pi/3
        ax,ay=cos(a)*7,sin(a)*7
        h=21+((n*3+i)%7)
        rod('enamel',(ax,ay,-2),(ax-6,ay*.63,-h),3.5,.12,n=6)
        rod('lamp',(ax*.72,ay*.72,-7),(ax-7.5,ay*.61,-h-2),1.3,.12,n=6)
    end()
    part('Orbit crown',1,(-5,0,4))
    hoop('trim',(0,0,0),15.2,.8,'X',16)
    for j in range(4+i):
        a=2*pi*j/(4+i)
        p=(0,15.2*cos(a),15.2*sin(a))
        orb('lamp',p,(1.26,1.46,1.46))
    end()


def turret():
    part('Folding carriage',-1,(0,0,0))
    spindle('dark',(0,0,20),12,13,'Z',15)
    spindle('steel',(0,0,27),15.2,3.1)
    spindle('trim',(0,0,29),14.9,1.4)
    for j in range(4):
        a=pi/4+j*pi/2
        x,y=cos(a),sin(a)
        spindle('ink',(25*x,25*y,2.1),6.3,4.2,'Z',5.4)
        spindle('steel',(25*x,25*y,4.8),5.7,1.45)
        rod('enamel',(7*x,7*y,23),(25*x,25*y,6),4.9,3.7,n=8)
        rod('ink',(11*x,11*y,22),(24*x,24*y,10),2.25,n=7)
        rod('nickel',(12*x,12*y,24),(26*x,26*y,10),1.21,n=7,detail=True)
        rod('trim',(22*x,22*y,11),(24*x,24*y,9),4.3,3.75,n=8)
        spindle('star',(26*x,26*y,6.7),1.34,1.98,n=8,detail=True)
    end()
    part('Driven yoke',0,(0,0,28))
    spindle('ink',(0,0,7),10,15)
    spindle('edge',(0,0,5),11.1,6)
    spindle('lamp',(0,0,9.5),10.4,1.6)
    box('steel',(0,0,15),(21,37,6),1.55)
    for s in (-1,1):
        box('enamel',(0,s*15.7,20),(13,6.9,18),1.55)
        spindle('ink',(0,s*18.9,26),6.2,3,'Y')
        spindle('trim',(0,s*20.6,26),4.8,1.4,'Y')
        spindle('lamp',(0,s*21.6,26),2.6,.95,'Y')
        box('dark',(-11,s*10,12),(7,6,11),.86)
        for k in range(4):box('nickel',(-14.5,s*10,8.5+k*2),(1,5.7,.7),.13,detail=True)
    end()
    part('Rangefinder housing',1,(0,0,26))
    box('ink',(-1,0,0),(29,24,19),2.55)
    box('enamel',(-3,0,5),(26,25.2,13),2.35)
    box('edge',(4,0,10.4),(17,23,3.3),.79)
    for s in (-1,1):
        box('dark',(-1,s*8.7,12.7),(15,3.8,2.4),.6)
        box('trim',(10.6,s*8,4.6),(2.7,5,10),.7)
        for j in range(3):
            rod('steel',(-15.8,s*7.7,5-j*3.9),(-15.8,s*1.,5-j*3.9),.76,n=6,detail=True)
    box('ink',(9.2,0,11),(9,12,5),.85)
    box('lamp',(13.9,0,11),(1.4,9.3,2.25),.32)
    spindle('steel',(12.8,0,-1),9,4,'X')
    spindle('ink',(15.5,0,-1),8,.95,'X')
    end()
    part('Axial volley assembly',2,(15,0,-1))
    spindle('steel',(11,0,0),3.1,22,'X')
    spindle('ink',(2.4,0,0),7.3,4.,'X')
    spindle('trim',(3.8,0,0),7.5,1.2,'X')
    for j in range(5):
        y,z=4.65*cos(j*2*pi/5),4.65*sin(j*2*pi/5)
        spindle('nickel',(13,y,z),1.97,20,'X',n=8)
        spindle('dark',(22.9,y,z),2.12,3,'X',n=8)
        spindle('lamp',(24.6,y,z),1.26,.72,'X',n=8)
    spindle('enamel',(18.3,0,0),7.35,4.1,'X')
    spindle('trim',(19.9,0,0),7.47,1.34,'X')
    end()
    part('Acquisition drum',2,(-5,0,12))
    spindle('steel',(0,0,2),5.77,4)
    spindle('ink',(0,0,6),4,6.2)
    box('edge',(0,0,9),(9,15,7),1.24)
    box('dark',(4.1,0,9),(2,12,6),.4)
    for side in (-1,1):
        spindle('lamp',(5.5,side*3.4,9),1.93,1.2,'X',1.7,n=9)
        spindle('trim',(0,side*6.2,8.8),3.4,4,'Y')
    rod('ink',(0,5.3,10),(0,7.8,19.2),.79,n=7)
    orb('star',(0,7.8,19.2),(1.1,1.1,1.1))
    end()

def cat():
    part('Spring chassis',-1,(0,0,35))
    orb('dark',(-2,0,.6),(24,10.7,11))
    orb('enamel',(11,0,1.7),(14,12.2,13.8))
    orb('enamel',(-15,0,.9),(11.7,10.7,11.7))
    orb('milk',(16,0,-1),(9.8,9.1,10.8))
    for j in range(4):
        x=8-7.2*j
        box('edge',(x,0,11.7-.37*j),(8.6,13.8,3.3),.96,angle=.16)
        box('trim',(x-3.2,0,13.17-.37*j),(1.29,11.4,.97),.17,angle=.16,detail=True)
    for s in (-1,1):
        for j in range(3):
            rod('fur',(5-j*6,s*10.5,4.),(1-j*6,s*10,-3.3),1.04,.5,n=6)
        spindle('ink',(13,s*11.5,5),5.5,2.9,'Y')
        spindle('trim',(13,s*13,5),3.98,.84,'Y')
        spindle('lamp',(13,s*13.73,5),2.63,.9,'Y')
    spindle('ink',(18,0,7),11.3,7.3,'X')
    spindle('trim',(19,0,7),11.76,2.1,'X')
    spindle('lamp',(20.9,0,7),11.49,1.1,'X')
    end()
    part('Tufted mask',0,(21,0,12))
    orb('enamel',(3.2,0,3.9),(10.5,11.7,11.9))
    orb('edge',(7,0,3.1),(8.1,11.1,8.4))
    orb('milk',(11.2,0,.7),(6.4,6.6,4.7))
    box('ink',(16.6,0,1.4),(3.1,5.3,3.26),.82)
    for s in (-1,1):
        blade('fur',[(-8,8),(-8,22),(3,17),(10,8)],s*7.9,6.15)
        blade('edge',[(-7.7,12),(-6.5,21),(5,11)],s*10.7,1.9)
        rod('ink',(-7,s*8.7,19),(-12,s*10.1,26),1.14,.13,n=6)
        rod('ink',(13.1,s*3.2,5.8),(9.8,s*10.4,8.4),2.32,2.8,n=8)
        rod('lamp',(14.75,s*3.5,6.2),(11.65,s*10.4,8.51),1.11,1.49,n=8)
        blade('milk',[(10,3),(-6,5),(-8,-7),(7,-2)],s*9.6,4.6)
        rod('milk',(13.9,s*3.95,-1.32),(14.6,s*4.1,-7),1.13,.2,n=7)
        for j in range(2):
            rod('trim',(13.3,s*5.6,1-j*.85),(9,s*(15+j),4-j*3.76),.34,.11,n=5,detail=True)
        for j in range(3):
            rod('fur',(4.2-j*2,s*9.9,9.6),(3.-j*2,s*11.7,4.5),.81,.4,n=6,detail=j==1)
    blade('trim',[(3,15),(10,12),(13,7),(7,8)],0,3.7)
    end()
    part('Lower jaw',1,(7,0,-2.8))
    orb('fur',(3.2,0,0),(5.76,6.5,2.41))
    orb('milk',(4.7,0,-1.17),(5.5,5.,2.1))
    box('ink',(6,0,.82),(5.7,7.3,.9),.16)
    for s in (-1,1):rod('white',(8.4,s*2,.7),(8.65,s*2,2.7),.74,.1,n=6)
    end()
    part('Bobtail drive',0,(-20,0,5),(0,.37,0))
    spindle('dark',(-1,0,0),4.9,4,'X')
    rod('enamel',(-.6,0,0),(-12,0,1.2),4.1,2.88)
    spindle('trim',(-8,0,.66),3.78,1.39,'X')
    spindle('ink',(-11.2,0,1.2),3.2,2.3,'X')
    end()
    part('Beacon tuft',3,(-11.7,0,1.2),(0,.25,0))
    rod('edge',(0,0,0),(-8,0,2),3.21,4.56,n=8)
    rod('fur',(-8,0,2),(-14.1,0,4),4.62,.2,n=8)
    spindle('lamp',(-6.52,0,1.6),4.5,1.28,'X')
    end()
    for j in range(4):
        front=j<2
        side=-1 if j%2==0 else 1
        initial=len(joints)
        # Equal-length links for the in-game two-link IK solver. The contact
        # paws remain level during stance even as the spine bounces.
        x=(14.1 if front else -15.)
        bend=1 if front else -1
        root=math.acos(30/37.)
        part('Shoulder' if front else 'Haunch',0,(x,side*8.8,0),(0,pi/2+root*bend,0))
        orb('enamel',(4.7,0,0),(9.8,5.87 if front else 6.5,5.91))
        rod('dark',(3.1,0,0),(18.5,0,0),4.3,3.1,n=9)
        blade('edge',[(-1,0),(5,4.1),(14,2.3),(17,-.1),(6,-3.82)],side*4.8,2.1)
        spindle('ink',(18.5,0,0),3.87,7.3,'Y')
        spindle('trim',(18.5,side*3.71,0),3.13,1.16,'Y',n=9)
        end()
        part('Forearm' if front else 'Hock',initial,(18.5,0,0),(0,-2*root*bend,0))
        rod('steel',(0,0,0),(18.5,0,0),3.16,2.3,n=8)
        rod('enamel',(3,0,0),(12,0,0),3.65,3.3,n=8)
        rod('trim',(11.5,0,0),(13,0,0),3.53,n=8)
        spindle('nickel',(0,side*4.4,0),1.57,.75,'Y',n=7,detail=True)
        end()
        part('Clawed paw',initial+1,(18.5,0,0),(0,-pi/2+root*bend,0))
        orb('ink',(1.26,0,-1.24),(5.8,4.51,3.4))
        box('fur',(1.54,0,-3.24),(10.72,8.8,3.51),.8)
        box('enamel',(2.3,0,-.92),(8.9,8.23,3.6),1.2)
        for dy in (-2.69,0,2.69):
            rod('milk',(5,dy,-1.63),(8.9,dy,-3.53),1.56,.47,n=6)
        end()


def quill(c,start,tip,width,thickness=1.32,detail=False):
    # Hammered metal feather, ridge displaced toward its leading edge.
    # Closed through the sides even on a banked or climbing wing.
    if detail and low:return
    a=Vector(start);b=Vector(tip);span=b-a
    across=Vector((-span.y,span.x,0.)).normalized()*width
    profile=[a-across*.38,a+span*.42-across*.57,b,a+span*.71+across*.26,a+span*.18+across*.58,a+across*.35]
    bm=bmesh.new()
    z=Vector((0,0,thickness*.39))
    rows=[[bm.verts.new(q+s*z)for q in profile]for s in (-1,1)]
    for s,row in zip((-1,1),rows):
        top=bm.verts.new(a+.43*span-.15*across+s*z*2)
        for j,v in enumerate(row):bm.faces.new((v,row[(j+1)%len(row)],top))
    for j,v in enumerate(rows[0]):
        k=(j+1)%len(profile)
        bm.faces.new((v,rows[0][k],rows[1][k],rows[1][j]))
    add(bm,c,(0,0,0))

def wings(avian):
    for side,s in enumerate((-1,1)):
        part('Leading spar',0,(5,s*9,4),(s*(.21 if avian else .62),0,0))
        orb('dark',(0,0,0),(4.7,4.6,4.5))
        spindle('trim',(3.5,0,0),3.1,2.5,'X',n=10)
        spindle('lamp',(4.84,0,0),1.7,.56,'X',n=8)
        rod('enamel',(0,0,0),(1,s*20,2),4.08,2.95,n=9)
        rod('trim',(3,0,.2),(3.38,s*17,2.1),1.25,.81,n=7,detail=True)
        rod('lamp',(3.8,0,.6),(3.87,s*17,2.85),.61,.4,n=6,detail=True)
        for j in range(4):
            y=3+j*4.48
            shade=('enamel','edge','enamel','milk')[j] if avian else ('milk','white','milk','edge')[j]
            tip=(-22.2+j*1.68,s*(y+6.8),-1.9+j*.29) if avian else (-13.9+j,s*(y+2.),-9.+j*1.9)
            quill(shade,(.7,s*y,j*.34),tip,7.08)
            quill('trim',(-.2,s*y,.72+j*.34),(.68*tip[0],s*(y+2.1),.59*tip[2]+1.08),1.3,.62,True)
        end()
        part('Primary fan',2+2*side,(1,s*20,2),(-s*(.4 if avian else .16),0,0))
        spindle('ink',(0,0,0),3.76,5.5,'X',n=9)
        spindle('trim',(2.75,0,0),2.81,1.43,'X',n=9)
        spindle('lamp',(3.5,0,0),1.38,.54,'X',n=8)
        tip=(-3.5,s*26,1) if avian else (-8.,s*18,2)
        rod('edge',(0,0,0),tip,3.12,1.31,n=8)
        rod('trim',(2.53,0,.9),(tip[0]+1.1,tip[1],tip[2]+1.),1.15,.47,n=6,detail=True)
        for j in range(5):
            p=(-.4-j*.69,s*(1.+j*4.74),j*.27)
            dest=(-19.6+j*2.06,s*(8+j*6.36),-2.8+j*.9) if avian else (-12.+j*1.22,s*(3.+j*5.18),-10.2+j*3.7)
            shade=(('milk','edge','enamel','dark','edge')if avian else ('edge','milk','white','milk','trim'))[j]
            quill(shade,p,dest,7.7)
            shaft=Vector(p);delta=Vector(dest)-shaft
            rod('trim',shaft+Vector((0,0,.96)),shaft+delta*.79+Vector((0,0,.98)),.58,.19,n=6,detail=True)
            rod('trim',shaft+Vector((1,0,-.64)),shaft+delta*.68+Vector((0,0,-.87)),.51,.19,n=6,detail=True)
        end()

def paramedic():
    part('Rescue pod',-1,(0,0,46))
    orb('enamel',(0,0,1),(10.4,12.2,13))
    spindle('dark',(0,0,-8.4),7.6,9,'Z',10.4)
    spindle('trim',(0,0,-12.9),7.4,1.7,'Z',n=12)
    spindle('lamp',(0,0,-14.5),5.1,2.14,'Z',7.1)
    for s in (-1,1):
        blade('milk',[(7,11),(-9,9),(-13,0),(-4,-11),(8,-6)],s*8.77,6.36)
        blade('trim',[(8,11),(-8,10),(-9,7),(5,7)],s*10.56,4.51,True)
        box('edge',(8.3,s*7.81,1.83),(6.5,4.6,12),1.28)
        box('lamp',(11.45,s*7.81,2.15),(.68,2.9,5.4),.15)
    spindle('ink',(9.92,0,0),8.44,2.22,'X',n=8)
    spindle('trim',(11.52,0,0),7.81,1.32,'X',n=8)
    spindle('dark',(12.34,0,0),6.96,1.25,'X',n=8)
    box('lamp',(13.5,0,0),(1.4,4.18,11.2),.38)
    box('lamp',(13.5,0,0),(1.52,11.2,4.18),.38)
    end()
    part('Flight mask',0,(2,0,18))
    orb('milk',(0,0,0),(9.4,11.3,9.9))
    box('ink',(6.7,0,.14),(6.97,20.3,9.02),2.85)
    for s in (-1,1):
        box('lamp',(10.2,s*4.42,.45),(1.18,5.,1.93),.4)
        spindle('trim',(.5,s*10.15,0),5.13,3.34,'Y',n=10)
        spindle('enamel',(.5,s*12,0),3.44,.89,'Y',n=10)
        spindle('lamp',(.5,s*12.5,0),1.46,.78,'Y',n=8,detail=True)
        rod('trim',(0,s*10,2),(-7,s*12,10),1.43,.48,n=6)
        orb('star',(-7,s*12,10),(.99,.99,.99),True)
    box('enamel',(6.2,0,-5.18),(3.2,8.2,3.47),.61)
    end()
    wings(False)
    part('Reserve crown',1,(0,0,12.6))
    hoop('trim',(0,0,0),10.51,.95,'Z',16)
    hoop('lamp',(0,0,.38),9.65,.66,'Z',16,True)
    for j in range(4):
        a=pi*j/2
        spindle('enamel',(10.51*cos(a),10.51*sin(a),0),1.84,2.35,n=6)
        spindle('lamp',(10.51*cos(a),10.51*sin(a),1.44),1.11,.61,n=6)
    end()
    part('Triage thruster',0,(0,0,-15.5))
    spindle('dark',(0,0,-2),3.,4.48,'Z',5.3,n=8)
    spindle('lamp',(0,0,-6.46),.35,8.2,'Z',3.18,n=8)
    for j in range(3):
        a=2*pi*j/3
        rod('edge',(6*cos(a),6*sin(a),0),(4*cos(a-.5),4*sin(a-.5),-8),1.71,.54,n=6)
        rod('trim',(6*cos(a),6*sin(a),0),(6.8*cos(a),6.8*sin(a),-3.),.94,.67,n=6,detail=True)
    end()

def puppet():
    part('Suspension cross',-1,(0,0,84))
    box('dark',(0,0,0),(5,59,4.8),.94)
    box('trim',(0,0,0),(25,4.16,3.26),.62)
    spindle('enamel',(0,0,1.2),6.23,5.6,'Z',4.3,n=8)
    spindle('lamp',(0,0,5.4),3.31,4.2,'Z',.23,n=6)
    for s in (-1,1):
        spindle('trim',(0,s*23.3,0),4.1,6.22,'X',n=8)
        spindle('lamp',(3.51,s*23.3,0),2.13,.91,'X',n=8)
        rod('nickel',(s*9,0,0),(s*7,0,-28),.32,n=6)
        rod('lamp',(0,s*5.,0),(0,s*20.5,0),.68,n=7,detail=True)
        box('edge',(2.44,s*13.4,-.14),(.66,10,1.31),.13)
    end()
    part('Velvet jacket',0,(0,0,-37))
    spindle('dark',(0,0,-6),10,16,'Z',8.3,n=8)
    spindle('enamel',(0,0,3),9.51,12,'Z',14.61,n=8)
    spindle('edge',(0,0,8.65),14.6,2,'Z',14.2,n=8)
    spindle('trim',(0,0,-6.15),10,2.8,'Z',10.1,n=8)
    box('ink',(10.17,0,-5.8),(2.96,7.1,5.31),.9)
    box('lamp',(11.9,0,-5.6),(1.,4.,2.),.25)
    for s in (-1,1):
        orb('edge',(8.66,s*4.1,5.61),(4.8,6.41,4.2))
        orb('enamel',(0,s*11.5,5.15),(5.2,5.2,5.87))
        rod('trim',(4.6,s*11.7,5.),(6.3,s*11.7,5.),2.16,n=8,detail=True)
        blade('enamel',[(-7,-7),(2,-9),(1,-21),(-11,-16)],s*7,6.)
    orb('trim',(12,0,5.5),(2.97,2.97,3.51))
    orb('lamp',(14,0,5.6),(1.58,1.98,2.09))
    end()
    part('Theatre mask',1,(1,0,19.87))
    orb('ink',(0,0,.7),(11.1,12.5,11.3))
    orb('milk',(4.55,0,0),(9.52,11.6,11.03))
    for s in (-1,1):
        orb('dark',(12.25,s*4.46,2.11),(2.6,3.48,3.79))
        orb('lamp',(14.51,s*4.46,2.13),(1.46,1.41,2.19))
        rod('enamel',(-1.,s*8.8,4),(-5,s*18.6,10),5.18,2.77,n=8)
        rod('edge',(-5,s*18.6,10),(-6,s*21.83,4),2.88,.38,n=8)
        orb('trim',(-6,s*21.83,4),(2.23,2.23,2.23))
        rod('dark',(12.9,0,-4.8),(13.21,s*5.54,-2.44),.69,.55,n=7)
        rod('enamel',(11.4,s*6.7,-2),(11.9,s*5.8,-5.5),1.07,.24,n=6,detail=True)
    for k in range(3):
        y=(k-1)*2.2
        rod('dark',(12.41,y,-5.62),(13.49,y,-3.32),.31,n=6,detail=True)
    end()
    for s in (-1,1):
        part('Silver string',0,(0,s*23.3,-1.4))
        rod('nickel',(0,0,0),(0,0,-36),.39,n=6)
        spindle('trim',(0,0,-29),1.57,2.11,n=7)
        spindle('lamp',(0,0,-30.66),1.04,1.76,n=7)
        end()
    for side,s in enumerate((-1,1)):
        part('Spell glove',3+side,(0,0,-36))
        orb('enamel',(0,0,0),(6.,5.6,5.6))
        spindle('trim',(2,0,0),5.31,2.,'X',n=8)
        spindle('milk',(4.2,0,0),4.39,3.29,'X',n=8)
        orb('lamp',(6.3,0,0),(3.34,3.34,3.34))
        for j in range(3):
            a=2*pi*j/3
            rod('dark',(4,3.98*sin(a),3.98*cos(a)),(9.,3.67*sin(a),3.67*cos(a)),1.24,.74,n=6,detail=True)
        end()
    for side,s in enumerate((-1,1)):
        part('Wooden boot',1,(0,s*5.51,-10.7))
        spindle('dark',(0,0,-8.),3.8,16.,'Z',3.1,n=8)
        for k in range(3):
            spindle('edge',(0,0,-2.2-k*4.6),3.9,1.84,n=7,detail=True)
        box('enamel',(2,0,-16.1),(13.42,8.2,7.44),2.1)
        rod('trim',(5,0,-16),(11,0,-13),3.,.51,n=7)
        box('ink',(2,0,-19.3),(14.,8.6,1.7),.39)
        end()

def kestrel():
    part('Flight keel',-1,(0,0,53))
    orb('dark',(-2,0,0),(20.2,11.72,10.63))
    orb('milk',(3,0,-2.1),(14.75,10.93,10.04))
    orb('enamel',(-5.7,0,4.16),(17.61,10.64,8.13))
    for j in range(4):
        x=6-j*5.7
        quill('edge' if j%2==0 else 'enamel',(x,0,11.18-j*.5),(x-12,0,10-j*.64),14,2.73)
        quill('trim',(x,0,12.38-j*.5),(x-8,0,12.65-j*.73),4,1.1,True)
    for s in (-1,1):
        rod('enamel',(14,s*6,1),(1,s*7,-8.81),2.11,1.63,n=7)
        rod('edge',(9,s*9,-3),(-7,s*8,-9.56),2.74,1.45,n=7)
    orb('trim',(15.7,0,-4.9),(3.77,4.1,4.15))
    orb('lamp',(18.61,0,-4.9),(1.73,2.87,2.87))
    end()
    part('Hooked bill',0,(14.6,0,6.4))
    orb('milk',(0,0,0),(10.35,10.63,10.69))
    orb('enamel',(-2.8,0,4.45),(10.48,10.95,7.44))
    for s in (-1,1):
        orb('dark',(6.81,s*6.81,1.62),(4.84,4.2,4.1))
        orb('lamp',(9.19,s*8.1,2.36),(2.72,2.74,2.83))
        spindle('ink',(11.44,s*8.89,2.56),1.12,1.03,'X',n=7,detail=True)
        rod('trim',(10.15,s*3.3,4),(4.58,s*11.71,7.46),1.56,1.88,n=7)
        blade('edge',[(5,7),(-9.5,11),(-13,6),(-6,4)],s*8.33,5.41)
        blade('dark',[(5,3),(-3,3),(2,-7)],s*9.2,2.2)
        blade('milk',[(1,1),(-9,0),(-13,-6),(-2,-4)],s*8.33,3.06)
    blade('trim',[(7,4),(13.4,2.31),(18,-2.6),(17.84,-7.38),(11,-4.24),(7,-4.1)],0,6.21)
    blade('fur',[(7,-4.62),(13.6,-4.1),(16.2,-6.1),(8,-6.21)],0,5.44)
    end()
    wings(True)
    part('Tail rudder',0,(-16,0,.75),(0,.14,0))
    spindle('steel',(-1,0,0),4.,16.,'Y',n=8)
    for j in range(5):
        s=j-2
        start=(-1,s*3.44,0)
        tip=(-27.+abs(s)*2.32,s*6.46,-1+abs(s)*.73)
        quill(('edge','enamel','dark','enamel','edge')[j],start,tip,7.32)
        quill('trim',(-4,s*3.6,1.16),(-17,s*5.1,1.57),1.28,.54,True)
    end()
    for s in (-1,1):
        part('Folding talon',0,(-2.21,s*5.77,-8.3),(0,.19,0))
        orb('white',(1,0,-1.77),(5.37,4.38,4.94))
        rod('trim',(2,0,0),(-1,0,-10.21),2.21,1.82,n=7)
        spindle('dark',(-1,0,-8.47),2.46,2.13,n=7)
        spindle('lamp',(-1,0,-9.48),2.24,.82,n=7,detail=False)
        for j in range(3):
            y=(j-1)*3.12
            q=(6.4-abs(y)*.37,y,-11.24)
            rod('trim',(-1,0,-10.21),q,1.51,1.03,n=6)
            rod('ink',q,(q[0]+1.09,y,-14.69),1.17,.18,n=6)
        rod('ink',(-1,0,-10.21),(-4.14,0,-12.62),1.35,.21,n=6,detail=True)
        end()


for variant in range(8):
    for low in (False,True):
        keys,mats=colors(variant)
        coll=bpy.data.collections.new(names[variant]+(' | far' if low else ' | near'))
        scene.collection.children.link(coll)
        rig=bpy.data.objects.new(styles[variant],None)
        coll.objects.link(rig)
        rig.empty_display_size=3.5
        rig.empty_display_type='CIRCLE'
        rig.location=(0,(variant%4-1.5)*139,64 if variant<4 else -64)
        rig.rotation_euler.z=.57
        joints=[]
        if variant<3:shade(variant)
        elif variant==3:turret()
        elif variant==4:cat()
        elif variant==5:paramedic()
        elif variant==6:puppet()
        else:kestrel()
        if low:
            coll.hide_render=True
            coll.hide_viewport=True
        else:
            # Independent preview loops, with the same mechanical pivots
            # available to artists as the runtime parts.
            for n,ob in enumerate(joints):
                r=ob.rotation_euler.copy()
                p=ob.location.copy()
                for frame in (1,16,31,46,61):
                    a=2*pi*(frame-1)/60
                    ob.rotation_euler=r
                    ob.location=p
                    if variant<3:
                        if n==0:ob.location.z+=1.5*sin(a)
                        if n==1:ob.rotation_euler.z+=.14*sin(a)
                        if n==2:ob.location.x-=1.4*(1-cos(2*a))
                        if n==5:ob.rotation_euler.y+=.18*sin(a)
                        if n==6:ob.rotation_euler.x+=a
                    elif variant==3:
                        if n==1:ob.rotation_euler.z+=.23*sin(a)
                        if n==2:ob.rotation_euler.y+=.13*cos(a)
                        if n==3:ob.rotation_euler.x+=a
                        if n==4:ob.rotation_euler.z-=a
                    elif variant==4:
                        if n==1:ob.rotation_euler.z+=.21*sin(a)
                        if n==2:ob.rotation_euler.y+=.15*(1-cos(a))
                        if n in (3,4):ob.rotation_euler.z+=.41*sin(a)
                    elif variant in (5,7):
                        if n==0:ob.location.z+=2.33*sin(a)
                        if n==1:ob.rotation_euler.z+=.18*sin(a)
                        if n in (2,4):ob.rotation_euler.x+=(-1 if n==2 else 1)*.51*sin(a)
                        if n in (3,5):ob.rotation_euler.x+=(-1 if n==3 else 1)*.42*sin(a-.8)
                        if n==6:ob.rotation_euler.z+=a if variant==5 else .21*sin(a)
                        if n==7 and variant==5:ob.rotation_euler.z-=a
                        if n>=7 and variant==7:ob.rotation_euler.y+=.25*sin(a)
                    else:
                        if n==0:ob.location.z+=1.81*sin(a)
                        if n==1:ob.rotation_euler.x+=.14*sin(a)
                        if n==2:ob.rotation_euler.z+=.28*sin(a-.35)
                        if n in (3,4):ob.rotation_euler.y-=.41*sin(a+.5+(n-3)*pi)
                        if n in (7,8):ob.rotation_euler.y+=.34*sin(a+(n-7)*pi)
                    ob.keyframe_insert('location',frame=frame)
                    ob.keyframe_insert('rotation_euler',frame=frame)
        records=[r for r in catalog if r['actor']==variant and r['lod']==int(low)]
        print('Rig',variant,'low' if low else 'full',len(records),'joints',sum(r['triangles'] for r in records),'triangles',flush=True)
(QA/'CallingActors.json').write_text(json.dumps(catalog,indent=1),encoding='utf-8')
scene.frame_start=1
scene.frame_end=60
scene.frame_set(1)
scene.render.fps=30
scene.render.engine='BLENDER_WORKBENCH'
scene.render.resolution_x=1740
scene.render.resolution_y=834
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG'
scene.render.film_transparent=False
scene.world=bpy.data.worlds.new('Dusk')
scene.world.color=(.004,.009,.018)
sh=scene.display.shading
sh.light='STUDIO'
sh.studio_light='paint.sl'
sh.color_type='MATERIAL'
sh.show_cavity=True
sh.cavity_type='BOTH'
sh.show_shadows=True
sh.show_object_outline=False
sh.show_specular_highlight=True
sh.background_type='WORLD'
scene.view_settings.view_transform='Standard'
scene.view_settings.exposure=1.1
cam=bpy.data.objects.new('Eight allies',bpy.data.cameras.new('Eight allies'))
scene.collection.objects.link(cam)
scene.camera=cam
cam.location=(900,0,242)
cam.rotation_euler=(Vector((0,0,41))-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.type='ORTHO'
cam.data.ortho_scale=564
cam.data.clip_end=3000
scene.render.filepath='//../Saved/Release13/Insignia/CallingActors.png'
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            view=area.spaces.active
            view.clip_end=3300
            view.region_3d.view_perspective='CAMERA'
            view.shading.color_type='MATERIAL'
            view.overlay.show_overlays=False
bpy.context.view_layer.update()
bpy.ops.wm.save_as_mainfile(filepath=str(ART/'CallingActors.blend'),compress=True)
bpy.ops.render.render(write_still=True)

