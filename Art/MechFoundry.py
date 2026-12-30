"""Five original mechanical enemies for Fluxfall. Blender 5.3, centimetres.

Run python -B Art/MechCheck.py --pose, then run this script in Blender
background mode. Both mesh levels and the animation in the .blend file
use the C++ combat skeleton. Add -- --proof for individual workbench poses.
"""
from pathlib import Path
import sys, math, json, bpy, bmesh
from mathutils import Vector, Matrix
from math import sin,cos,pi
sys.dont_write_bytecode=True
ART=Path(__file__).resolve().parent
ROOT=ART.parent
PROJECT=ROOT if (ROOT/'Rounds/VerifyMotion.py').exists() else ROOT.parents[2]
QA=PROJECT/'Saved/Release13/MechProof'
OUT=ROOT/'Content/Models'
OUT.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
bpy.context.preferences.filepaths.file_preview_type='NONE'
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.unit_settings.length_unit='CENTIMETERS'
names=['Raspjaw','Gravebell','Dreadwing','Blind Sun','Red Headsman']
counts=(18,22,16,18,22)
swatch={'shell':'995bc0','ridge':'995bc1','shade':'995bc2','flare':'995bc3','trim':'995bc4',
 'hollow':'0d1018','joint':'1c2332','iron':'434b57','cable':'232132','chrome':'a5b4bc',
 'teeth':'e1cfb4','bronze':'986338','lamp':'ff355c','star':'fff0ff'}
paints=[
 ('a82f23','ef6434','441a27','3a4851','cb9550','ffcf64'),
 ('2a525f','609a97','172936','8f412f','d7a050','ff563b'),
 ('4d428d','9075cd','221c47','297e9f','c2d6e4','5df6ff'),
 ('a0783e','deaf61','412633','622747','eed9a8','ff487f'),
 ('882234','e14841','38192b','39384c','d3994b','ff9346')]
tile=bpy.data.images.load(str(ART/'T_MechPlate.tga'))
tile.colorspace_settings.name='Non-Color'
tile.alpha_mode='CHANNEL_PACKED'
records=[]
take={}
for row in (QA/'Mech.tsv').read_text('ascii').splitlines():
    k,t,j,parent,*v=row.split()
    take[int(k),int(t),int(j)]=int(parent),tuple(map(float,v))
def material(k,label,hexcode):
    m=bpy.data.materials.new(names[k-1]+' · '+label)
    if label=='lamp':hexcode=paints[k-1][5]
    elif hexcode.startswith('995bc'):hexcode=paints[k-1][int(hexcode[-1])]
    elif label=='star':hexcode='fff4b7'
    rgb=[(c/255.)**2.2 for c in bytes.fromhex(hexcode)]
    m.diffuse_color=(*rgb,1)
    m.roughness=.3 if label in ('chrome','ridge','trim','flare') else .46
    m.metallic=.81 if label in ('chrome','iron','bronze','trim') else .49
    if not m.node_tree:m.use_nodes=True
    tree=m.node_tree;p=tree.nodes.get('Principled BSDF')
    p.inputs['Metallic'].default_value=m.metallic
    p.inputs['Roughness'].default_value=m.roughness
    p.inputs['Base Color'].default_value=m.diffuse_color
    if label in ('lamp','star'):
        p.inputs['Emission Color'].default_value=m.diffuse_color
        p.inputs['Emission Strength'].default_value=3.5 if label=='lamp' else 2.
    else:
        # The authoring model and M_MechPlate share the same 4K packed tile
        # and local centimeter projection. Layer the paint with steel chips.
        def node(name,x,y):
            obj=tree.nodes.new(name)
            obj.location=(x,y)
            return obj
        def wire(src,dst):tree.links.new(src,dst)
        tex=node('ShaderNodeTexImage',-1130,370)
        tex.image=tile
        packed=node('ShaderNodeSeparateColor',-836,441)
        wire(tex.outputs['Color'],packed.inputs['Color'])
        slopes=node('ShaderNodeCombineColor',-559,739)
        slopes.inputs['Blue'].default_value=1.
        wire(packed.outputs['Red'],slopes.inputs['Red'])
        wire(packed.outputs['Green'],slopes.inputs['Green'])
        normal=node('ShaderNodeNormalMap',-281,740)
        normal.inputs['Strength'].default_value=.49
        wire(slopes.outputs['Color'],normal.inputs['Color'])
        wire(normal.outputs['Normal'],p.inputs['Normal'])
        glaze=node('ShaderNodeValToRGB',-527,313)
        glaze.color_ramp.elements[0].color=(*[q*.74 for q in rgb],1)
        glaze.color_ramp.elements[1].color=(*[min(1.,q*1.29) for q in rgb],1)
        wire(packed.outputs['Blue'],glaze.inputs['Fac'])
        mix=node('ShaderNodeMixRGB',-185,316)
        mix.inputs[2].default_value=(.29,.36,.419,1)
        wire(glaze.outputs['Color'],mix.inputs[1])
        wear=node('ShaderNodeMath',-528,-13)
        wear.operation='MULTIPLY';wear.inputs[1].default_value=.63
        wire(tex.outputs['Alpha'],wear.inputs[0]);wire(wear.outputs[0],mix.inputs[0])
        wire(mix.outputs['Color'],p.inputs['Base Color'])
        rough=node('ShaderNodeMath',-193,-59)
        rough.operation='MULTIPLY_ADD'
        rough.inputs[1].default_value=-.24;rough.inputs[2].default_value=m.roughness+.12
        wire(packed.outputs['Blue'],rough.inputs[0]);wire(rough.outputs[0],p.inputs['Roughness'])
    return m

def part(name):
    global verts,faces,inks,title
    title=name
    verts=[];faces=[];inks=[]

def face(c,*indices):
    faces.append(indices);inks.append(tuple(swatch).index(c))

def layer(points):
    start=len(verts)
    verts.extend(tuple(p) for p in points)
    return list(range(start,len(verts)))

def close(a,b,c):
    n=len(a)
    for j in range(n):
        e=(j+1)%n
        face(c,a[j],a[e],b[e],b[j])

def finish():
    index=len(links)
    tag=f'mech_{kind}_{index:02}'+('_lo' if far else '')
    mesh=bpy.data.meshes.new(tag)
    mesh.from_pydata(verts,[],faces)
    for mat in mats:mesh.materials.append(mat)
    for f,i in zip(mesh.polygons,inks):f.material_index=i
    bm=bmesh.new();bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bmesh.ops.triangulate(bm,faces=list(bm.faces))
    bm.to_mesh(mesh);bm.free()
    mesh.validate(verbose=False);mesh.update()
    uv=mesh.uv_layers.new(name='Plate_96cm')
    up=Vector((0,0,1));forward=Vector((1,0,0))
    for f in mesh.polygons:
        normal=f.normal
        U=(forward if abs(normal.z)>.97 else up).cross(normal).normalized()
        V=normal.cross(U)
        for j in f.loop_indices:
            pt=mesh.vertices[mesh.loops[j].vertex_index].co
            uv.data[j].uv=pt.dot(U)/96.,-pt.dot(V)/96.
    obj=bpy.data.objects.new(f'{kind}.{index:02} · {title}',mesh)
    coll.objects.link(obj)
    parent,_=take[kind,0,index]
    obj.parent=rig if parent<0 else links[parent]
    obj['owner_link']=parent;obj['combat_joint']=index
    lines=[];pigment=tuple(swatch.values())
    for f in mesh.polygons:
        a,b,c=[mesh.vertices[j].co for j in f.vertices]
        if (c-a).cross(b-a).length<.00025:continue
        rgb=tuple(bytes.fromhex(pigment[f.material_index]))
        lines.append('%d %d %d '%rgb+' '.join('%.3f'%v for pt in (a,c,b) for v in pt))
    assert 0<len(lines)<9300 and max(abs(x) for xyz in verts for x in xyz)<160,(tag,len(lines))
    data=('\n'.join(lines)+'\n').encode('ascii')
    path=OUT/(tag+'.tri')
    if not path.exists() or path.read_bytes()!=data:path.write_bytes(data)
    records.append(dict(file=tag,name=title,k=kind,j=index,parent=parent,triangles=len(lines),far=far))
    links.append(obj)

def loft(c,stations,axis='X',n=12,sq=1.,detail=False,phase=0):
    # Curved sections described by (x,y,z,width,depth), with a controllable
    # superellipse exponent for the armor's broad crowned metal sheets.
    if far and detail:return
    n=max(5,n//2) if far else n+n//2
    def shape(v):return math.copysign(abs(v)**sq,v)
    old=None
    for x,y,z,w,h in stations:
        coords=[]
        for j in range(n):
            a=2*pi*j/n+phase
            u,v=w*shape(sin(a)),h*shape(cos(a))
            coords.append((x,y+u,z+v) if axis=='X' else (x+u,y,z+v) if axis=='Y' else (x+u,y+v,z))
        ring=layer(coords)
        if old is None:face(c,*ring)
        else:close(old,ring,c)
        old=ring
    face(c,*ring)

def shell(c,stations,y=0,n=12,sq=.83,detail=False):
    loft(c,[(x,y,z,w,h) for x,z,w,h in stations],n=n,sq=sq,detail=detail)

def rod(c,a,b,r,end=None,n=10,detail=False):
    if far and detail:return
    a,b=Vector(a),Vector(b)
    if (b-a).length<.0001:return
    m=(b-a).to_track_quat('Z','Y').to_matrix()
    n=max(5,n//2) if far else n+(4 if n>=11 else 0)
    def ring(at,size):
        return layer([at+m@Vector((size*cos(j*2*pi/n),size*sin(j*2*pi/n),0)) for j in range(n)])
    u=ring(a,r);v=ring(b,r if end is None else end)
    face(c,*u);face(c,*v);close(u,v,c)

def pin(c,p,r,l,axis='X',end=None,n=12,detail=False):
    offset=Vector({'X':(l/2,0,0),'Y':(0,l/2,0),'Z':(0,0,l/2)}[axis])
    rod(c,Vector(p)-offset,Vector(p)+offset,r,end,n,detail)

def conduit(c,path,r,detail=False):
    if far and detail:return
    for a,b in zip(path,path[1:]):rod(c,a,b,r,n=6)

def tube(c,path,width,n=8,detail=False):
    # A tapering curved horn or fluted cable with shared cross sections.
    if far and detail:return
    n=max(4,n//2) if far else n+max(2,n//3)
    old=None
    for i,(p,r) in enumerate(zip(path,width)):
        tail,head=Vector(path[max(0,i-1)]),Vector(path[min(len(path)-1,i+1)])
        m=(head-tail).to_track_quat('Z','Y').to_matrix()
        row=layer([Vector(p)+m@Vector((r*cos(j*2*pi/n),r*sin(j*2*pi/n),0)) for j in range(n)])
        if old is not None:close(old,row,c)
        else:face(c,*row)
        old=row
    face(c,*row)

def plate(c,points,d,axis='Y',edge=None,detail=False,crest=.18):
    # Folded bevel strips, raised ridgeline and a recessed back face.
    if far and detail:return
    v=[Vector(p) for p in points]
    center=sum(v,Vector())/len(v)
    a=Vector({'X':(1,0,0),'Y':(0,1,0),'Z':(0,0,1)}[axis])
    rings=[]
    if far:steps=[(-.5,1.),(.5,1.)]
    else:steps=[(-.5,.92),(-.22,1.),(.23,1.),(.5,.90)]
    for fraction,scale in steps:
        row=layer([center+(p-center)*scale+a*d*fraction for p in v])
        if rings:close(rings[-1],row,c if not edge or abs(fraction)<.3 else edge)
        rings.append(row)
    for side,row in ((-1,rings[0]),(1,rings[-1])):
        peak=layer([center+a*d*side*(.5+crest)])[0]
        for i,j in enumerate(row):face(c,peak,j,row[(i+1)%len(row)])

def fin(c,profile,y,d,edge=None,detail=False):
    plate(c,[(x,y,z) for x,z in profile],d,'Y',edge,detail)

def mask(c,profile,x,d,edge=None,detail=False):
    plate(c,[(x,y,z) for y,z in profile],d,'X',edge,detail)

def arc(c,center,r,w,depth,a,b,axis='X',n=20,detail=False):
    if far and detail:return
    x,y,z=center
    n=max(4,n//2) if far else n
    old=None
    for j in range(n+1):
        theta=math.radians(a+(b-a)*j/n);row=[]
        for dr,dd in ((-w/2,-depth/2),(-w/2,depth/2),(w/2,depth/2),(w/2,-depth/2)):
            u,v=(r+dr)*sin(theta),(r+dr)*cos(theta)
            row.append((x+dd,y+u,z+v) if axis=='X' else (x+u,y+dd,z+v) if axis=='Y' else (x+u,y+v,z+dd))
        ring=layer(row)
        if old is not None:close(old,ring,c)
        else:face(c,*ring)
        old=ring
    face(c,*ring)

def elbow(x,r,axis='Y'):
    pin('joint',(x,0,0),r,2.3*r,axis,n=12)
    for s in (-1,1):
        p=(x,s*1.19*r,0) if axis=='Y' else (x,0,s*1.19*r)
        pin('trim',p,.75*r,.21*r,axis,n=10,detail=True)
        pin('iron',p,.41*r,.31*r,axis,n=6,detail=True)

def lens(x,z,r):
    pin('hollow',(x-r*.39,0,z),r*1.53,r*.91,n=16)
    pin('trim',(x+.08*r,0,z),r*1.34,r*.22,n=16)
    pin('joint',(x+.21*r,0,z),r*1.08,r*.21,n=16,detail=True)
    pin('lamp',(x+.34*r,0,z),r,r*.39,end=r*.78,n=16)
    pin('lamp',(x+.52*r,0,z),r*.35,r*.08,n=10)
    pin('star',(x+.57*r,0,z),r*.34,r*.16,n=10,detail=True)
    for i in range(4):
        a=i*pi/2+.72
        pin('chrome',(x+.22*r,1.19*r*sin(a),z+1.19*r*cos(a)),r*.105,.73,n=6,detail=True)

def armored_leg(length,r,lower=False):
    elbow(0,r*1.04)
    pin('joint',(length*.53,0,0),r*.54,length*.97)
    shell('shade',[(.06*length,0,r*.79,r*.79),(.28*length,0,r,r),
        (.71*length,0,r*.77,r*.88),(.89*length,0,r*.66,r*.69)],n=8)
    shell('shell',[(.12*length,r*.54,r*.86,r*.48),(.37*length,r*.76,r*1.06,r*.61),
        (.67*length,r*.62,r*.93,r*.48),(.83*length,r*.45,r*.64,r*.34)],n=8)
    for s in (-1,1):
        rod('chrome',(.15*length,s*r*.68,-r*.5),(.94*length,s*r*.44,-r*.39),r*.14,n=7,detail=True)
        rod('cable',(.17*length,s*r*.75,-r*.62),(.56*length,s*r*.55,-r*.49),r*.24,n=7,detail=True)
    rod('ridge',(.22*length,0,r*1.26),(.62*length,0,r*1.15),r*.21,r*.14,n=6,detail=True)
    pin('trim',(length*.76,0,0),r*.87,1.9,n=10,detail=True)
    if lower:pin('iron',(length-2.,0,0),r*.53,4.,end=r*.35,n=9)

def boot(length=23):
    shell('joint',[(-15,-2,8,5),(-11,-2,12,6.6),(length*.63,-2,14,6.6),(length,-3,11,5.1)],n=10,sq=.48)
    pin('iron',(0,0,0),9.,23.,'Y')
    for s in (-1,1):
        shell('shell',[(2,2,4,4),(14,1,6,6),(length+3,-3,4.75,4.9)],s*7,n=8)
        fin('trim',[(10,5),(length+1,1),(length+5,-6),(14,-3)],s*9,2.8,detail=True)
    rod('chrome',(-15,0,-6),(length+1,0,-6),1.7,n=7,detail=True)

def stripe(c,pts,w,detail=True):
    conduit(c,pts,w,detail)

def rasp():
    part('Keeled carapace')
    shell('shade',[(-60,2,5,6),(-50,0,21,19),(-32,0,31,24),
                   (-11,1,34,25),(16,0,27,21),(34,3,18,14)],n=16)
    for row in range(4):
        x=-55+row*17
        z=(4,10,12,9)[row]
        w=(25,33,35,31)[row]
        shell('shell',[(x-7,z+7,w*.38,2.5),(x+3,z,w,12),(x+12,z-2,w,18),
            (x+18,z-3,w*.76,14)],n=12,sq=.73)
        shell('ridge',[(x-3,z+8,w*.24,3),(x+2,z+11,w*.42,4),(x+11,z+15,w*.28,3)],detail=True)
        for s in (-1,1):
            fin('flare',[(x-11,-2+z),(x+4,6+z),(x+15,1+z),(x+8,-12+z)],
                s*w*.93,5,'trim')
            pin('bronze',(x+6,s*w,-1+z),2.7,3.7,'Y',n=8,detail=True)
            pin('star',(x+6,s*(w+2),-1+z),1.4,.71,'Y',n=7,detail=True)
    for s in (-1,1):
        tube('iron',[(-54,14*s,-11),(-33,28*s,-14),(-14,30*s,-14),(28,14*s,-11)],[3,4,4,3])
        tube('trim',[(-52,13*s,-16),(-28,25*s,-17),(-8,27*s,-17),(28,11*s,-14)],[1,1.4,1.4,1],detail=True)
    finish()
    part('Furnace mask')
    shell('joint',[(-12,3,17,12),(0,2,24,22),(18,0,21,15),(25,2,10,8)],n=14)
    lens(27,4,8.35)
    for s in (-1,1):
        tube('shell',[(10,22*s,2),(21,16*s,9),(26,8*s,15),(27,1*s,13)],[9,8,5,3],n=10)
        tube('ridge',[(13,26*s,7),(14,21*s,16),(-5,22*s,28),(-22,25*s,28)],[6,6.5,4,.6],n=9)
        tube('teeth',[(22,11*s,-5),(26,11*s,-11),(29,9*s,-22)],[4,3,.35])
        for i in range(3):
            y=(2+i*3)*s
            rod('teeth',(24,y,-7),(26,y,-14-i),1.45,.43,n=6,detail=True)
        fin('flare',[(-3,9),(5,13),(23,-5),(11,-15),(-4,-11)],s*21,6,'trim')
        pin('trim',(6,s*24,-1),4,3,'Y',n=8,detail=True)
    fin('shell',[(-15,10),(-12,25),(9,24),(25,16),(17,8)],0,17,'ridge')
    finish()
    for s in (-1,1):
        part('Spring mandible')
        elbow(0,7,'Z')
        plate('shell',[(x,s*y,z) for x,y,z in [(-5,1,-4),(4,13,-4),(26,16,-3),
             (44,3,-5),(24,5,-5),(10,-2,-4)]],9,'Z','ridge')
        tube('teeth',[(17,s*9,-3),(33,s*8,-5),(43,s*3,-4),(51,-s*12,-1)],[4,4,2.7,.35])
        for i in range(3):
            x=17+6*i
            rod('chrome',(x,s*9,-4),(x+3,-s*(2+i),-5),2.4,.33,n=6,detail=True)
        stripe('trim',[(2,s*4,3),(20,s*12,2.5),(34,s*9,1.5)],1)
        finish()
    part('Tail vane')
    elbow(0,9)
    tube('flare',[(0,0,0),(-13,0,4),(-20,0,13)],[7,11,8],n=10)
    for s in (-1,1):
        fin('shell',[(2,-4),(-11,-9),(-28,8),(-21,22),(-9,13)],9*s,6,'ridge')
    finish()
    part('Curved stinger')
    elbow(0,7)
    tube('shell',[(2,0,0),(-12,0,11),(-8,0,23),(8,0,33),(23,0,31)],[7,10,9,7,4],n=10)
    tube('trim',[(14,0,32),(23,0,31),(33,0,24),(39,0,16)],[6,4.7,2.1,.35])
    for s in (-1,1):
        pin('hollow',(-7,s*8,18),5.8,4.1,'Y',n=10,detail=True)
        pin('lamp',(-7,s*10,18),3.4,3.3,'Y',n=10)
    finish()
    for row in range(3):
        for s in (-1,1):
            part('Chitin upper')
            armored_leg(40,7)
            fin('ridge',[(9,4),(23,8),(42,18),(36,5),(21,1)],0,6,'trim')
            finish()
            part('Ground spike')
            armored_leg(58,4.9,True)
            fin('shell',[(1,4),(2,12),(15,10),(46,3),(52,1),(14,1)],0,4.5,'ridge')
            rod('teeth',(41,0,0),(59,0,0),3.65,.97,n=8)
            finish()

def grave():
    part('Kiln housing')
    shell('shade',[(-66,5,17,22),(-50,0,43,36),(-19,1,52,44),
                   (26,1,52,39),(47,7,34,28),(57,8,18,21)],n=16,sq=.58)
    shell('shell',[(-66,19,22,8),(-49,22,41,19),(-18,23,50,27),
                   (20,23,41,23),(42,22,24,16)],n=16)
    for s in (-1,1):
        tube('iron',[(-54,s*31,-19),(-36,s*46,-18),(16,s*48,-17),(38,s*36,-18)],
             [8,6,7,8],n=10)
        tube('bronze',[(-63,22*s,-8),(-55,39*s,5),(-36,48*s,17),(11,47*s,17),(38,37*s,2)],
             [4.5,4.2,4,4,4.5],detail=True)
        for i in range(4):
            z=24-i*13
            w=43-abs(11-z)*.4
            fin('flare',[(19,z+9),(49,z+5),(59,z-8),(49,z-12),(31,z-6)],
                 s*w,13,'trim')
            pin('iron',(44,s*(w+6.3),z),3.15,4.2,'Y',n=8,detail=True)
        tube('trim',[(28,27*s,29),(40,30*s,17),(52,24*s,4),(53,18*s,-17),(44,12*s,-36)],
            [4,5,4,3,1],n=9)
    for i in range(5):
        x=-47+i*15
        fin('joint',[(x-6,41),(x-2,55),(x+2,57),(x+6,33)],0,19)
        fin('ridge',[(x-6,52),(x-2,59),(x+2,59),(x+7,43)],0,20,'trim',True)
    finish()
    part('Bell keeper')
    shell('joint',[(-16,0,24,21),(-3,0,33,28),(19,2,28,22),(23,1,20,18)],n=16)
    lens(24,3,14)
    for s in (-1,1):
        tube('shell',[(0,27*s,-8),(12,26*s,10),(21,19*s,22),(19,0,28)],[12,11,10,8],n=12)
        tube('ridge',[(8,22*s,17),(2,35*s,27),(-5,43*s,44),(-12,45*s,56)],
             [10,10,5,.35],n=10)
        pin('trim',(8,32*s,12),8,12,'Y')
        pin('iron',(8,38*s,12),4.8,3,'Y',n=8,detail=True)
        fin('shell',[(0,1),(10,10),(30,-14),(20,-44),(1,-28)],s*20,9,'ridge')
        for i in range(3):
            y=(4+6*i)*s
            rod('teeth',(22,y,-12),(26,y,-32-i*4),4.2,1.7,n=7)
    fin('trim',[(-4,21),(-2,37),(20,36),(27,24),(15,22)],0,11,'chrome')
    finish()
    for s in (-1,1):
        part('Mortar yoke')
        elbow(0,20)
        pin('iron',(21,0,0),18,38,n=14)
        for i in range(3):
            pin('flare' if i!=1 else 'shell',(9+i*9,0,0),21,7,n=14)
            pin('trim',(7+i*9,0,0),22,1.6,n=14,detail=True)
        for t in (-1,1):
            rod('chrome',(3,t*21,0),(43,t*21,0),3.5,n=7)
            rod('cable',(1,t*21,0),(24,t*21,0),4.8,n=7,detail=True)
        finish()
    for s in (-1,1):
        part('Bellmouth siege tube')
        shell('joint',[(-11,0,15,15),(26,0,19,19),(37,0,22,22),(47,0,24,24)],n=16,sq=1)
        pin('shell',(21,0,0),20.4,18,end=23,n=16)
        pin('ridge',(34,0,0),23,5.8,end=24,n=16)
        pin('trim',(45,0,0),23,9,end=26,n=16)
        pin('joint',(51,0,0),23,5.6,n=16)
        pin('lamp',(54,0,0),13,4.5,end=8,n=14)
        pin('star',(56.4,0,0),4.8,1,n=10,detail=True)
        for i in range(8):
            a=i*pi/4
            y,z=sin(a),cos(a)
            rod('iron',(5,20*y,20*z),(40,22*y,22*z),3.1,n=6,detail=True)
            rod('trim',(43,24*y,24*z),(56,20*y,20*z),4.2,2.6,n=7)
        finish()
    part('Counterweight')
    elbow(0,16)
    loft('shell',[(-12,0,-13,24,24),(-12,0,-6,25,25),(-12,0,4,18,18),(-12,0,22,14,14),
                  (-12,0,27,10,10)],'Z',16)
    pin('trim',(-12,0,-10),26,7,'Z',n=16)
    pin('iron',(-12,0,-16),19,5,'Z')
    pin('bronze',(-12,0,21),14,7,'Z')
    pin('flare',(-12,0,30),6,11,'Z')
    finish()
    part('Spinning pressure valve')
    pin('joint',(0,0,-4),29,22,'Z',n=16)
    pin('trim',(0,0,-12),28,6,'Z',n=16)
    pin('lamp',(0,0,-17),19,6,'Z')
    for i in range(8):
        a=i*pi/4
        rod('ridge',(25*sin(a),25*cos(a),1),(21*sin(a),21*cos(a),-19),6,4,n=7)
    finish()
    for row in range(2):
        for s in (-1,1):
            part('Siege thigh')
            armored_leg(61,15)
            fin('shell',[(10,10),(12,24),(39,26),(67,17),(48,10)],0,21,'ridge')
            finish()
            part('Driven piston')
            armored_leg(91,11.1,True)
            shell('flare',[(5,0,12,11),(19,2,15,13),(47,1,13,12),(61,0,12,10)],n=10)
            for i in range(4):
                pin('iron',(64+i*5,0,0),10.2-i*.54,3.5,n=9,detail=True)
            finish()
            part('Piledriver tread')
            boot(24)
            pin('flare',(0,0,7),15,11,'Z',n=9)
            finish()
    for s in (-1,1):
        part('Lifting side armor')
        fin('shade',[(-55,13),(-42,31),(20,28),(52,1),(17,-26),(-32,-20)],0,14,'trim')
        for i in range(3):
            x=-36+27*i
            fin('shell',[(x-15,12),(x-8,27),(x+10,24),(x+20,8),(x+5,-28),(x-8,-9)],s*9,10,'ridge')
            fin('flare',[(x-10,11),(x+3,19),(x+13,11),(x+4,-13)],s*15,4,'trim',True)
            pin('trim',(x+3,s*17,8),5,3,'Y',n=8,detail=True)
        finish()

def wing():
    part('Diving keel')
    shell('shade',[(-60,-1,5,3),(-39,-3,18,15),(-23,-4,22,18),
        (7,0,26,22),(30,1,20,17),(45,4,14,12)],n=14)
    shell('shell',[(-62,3,3,1),(-35,6,19,9),(-5,10,24,15),(21,8,24,13),(34,4,15,10)],n=14)
    fin('ridge',[(-49,11),(-20,27),(3,31),(23,14),(7,10)],0,10,'trim')
    for s in (-1,1):
        tube('flare',[(-40,13*s,-4),(-27,23*s,-8),(11,22*s,-11),(31,12*s,-4)],
             [3,5,7,4],n=9)
        pin('iron',(-39,11*s,-3),10,17,n=10)
        pin('trim',(-46,11*s,-3),10.5,5,n=10)
        pin('joint',(-49,11*s,-3),8,2.5,n=10,detail=True)
        pin('lamp',(-51,11*s,-3),5,3,n=10)
        for i in range(4):
            x=13-9*i
            fin('shell',[(x,2),(x+12,2),(x+2,-11),(x-12,-13)],s*(24-i),4,'ridge',True)
    finish()
    part('Hooked visor')
    shell('joint',[(-15,0,15,11),(-2,1,21,18),(17,3,18,13),(21,3,10,8)],n=14)
    lens(22,3,10)
    shell('shell',[(-18,7,15,6),(-4,13,22,12),(11,14,17,8),(23,14,12,3)],n=12)
    tube('trim',[(9,0,-8),(24,0,-11),(35,0,-16),(34,0,-27)],[10,8,5,.35],n=10)
    for s in (-1,1):
        tube('ridge',[(20,15*s,10),(8,19*s,14),(-18,24*s,23),(-37,26*s,25)],
             [5,6,4,.35])
        fin('flare',[(-12,10),(4,15),(23,-9),(8,-12),(-17,-4)],17*s,7,'trim')
        tube('teeth',[(9,12*s,-9),(17,11*s,-19),(30,8*s,-18)],[4,3,.32])
        pin('trim',(3,s*21,3),4.1,3.8,'Y',n=7,detail=True)
    finish()
    for s in (-1,1):
        part('Banking spar')
        elbow(0,12,'Z')
        rod('joint',(0,0,0),(-16,56*s,4),9,8)
        rod('chrome',(4,0,6),(-9,54*s,8),3.1,n=8,detail=True)
        plate('shell',[(x,s*y,z) for x,y,z in
            [(4,-5,2),(21,10,7),(18,29,8),(-3,58,6),(-25,63,5),(-37,38,3),(-28,13,1)]],12,'Z','ridge')
        tube('trim',[(12,4*s,7),(21,17*s,11),(16,31*s,11),(-8,58*s,8)],[2,3,3,1])
        for i in range(3):
            y=12+16*i
            x=-i*5
            plate('flare',[(a,s*b,c) for a,b,c in
                [(x,y-8,8),(x+9,y+2,9),(x-25,y+17,7),(x-55+i*5,y+13,1),(x-32,y-7,5)]],5,'Z','ridge')
            stripe('chrome',[(x-9,(y+1)*s,11),(x-41,(y+8)*s,5)],1.2)
        finish()
    for s in (-1,1):
        part('Folding pinion')
        elbow(0,9,'Z')
        plate('shade',[(x,s*y,z) for x,y,z in
            [(9,-8,1),(13,8,2),(1,38,2),(-21,69,4),(-43,84,7),(-31,38,0),(-26,14,-1)]],
            8,'Z','trim')
        plate('shell',[(x,s*y,z) for x,y,z in
            [(8,-7,4),(16,14,6),(6,37,6),(-29,83,10),(-17,26,6),(-11,5,4)]],7,'Z','ridge')
        tube('trim',[(12,-3*s,8),(16,12*s,9),(1,43*s,9),(-33,86*s,13)],[3,4,3,.4],n=8)
        for i in range(4):
            y=12+13*i
            x=-i*6
            pin('iron',(x,s*y,8),4.2,3.1,'Z',n=7,detail=True)
            pin('star',(x,s*y,10),2.25,2.8,'Z',n=7,detail=True)
        finish()
    for row in range(3):
        for s in (-1,1):
            part(('Razor primary','Middle pinion','Razor secondary')[row])
            length=61+row*14
            pin('joint',(0,0,0),7,10,'Z')
            plate('shell',[(x,s*y,z) for x,y,z in
                [(4,-7,0),(4,6,0),(-20,12,1),(-length,14+row*5,7),
                 (-length*.67,-1,2),(-22,-9,0)]],6.3,'Z','trim')
            plate('flare',[(x,s*y,z) for x,y,z in
                [(-9,-3,3),(-16,6,3),(-length*.87,12+row*4,8),(-length*.52,1,4)]],2.1,'Z','ridge')
            tube('chrome',[(-12,-5*s,3),(-length*.61,s*1,4),(-length,(14+row*5)*s,7)],
                 [2,1.7,.34],detail=True)
            finish()
    for s in (-1,1):
        part('Underwing repeater')
        pin('iron',(0,0,0),10,39,n=12)
        shell('shell',[(-27,1,4,6),(-14,1,12,11),(4,1,12,11),(14,0,9,8)])
        pin('trim',(18,0,0),9,8)
        pin('joint',(26,0,0),7,16)
        pin('ridge',(31,0,0),8,5)
        pin('lamp',(35,0,0),5.1,4)
        pin('star',(37.2,0,0),2.7,1,detail=True)
        for t in (-1,1):
            fin('flare',[(-26,1),(-11,6),(16,2),(2,-8),(-14,-6)],10*t,4,'trim',True)
        finish()
    for s in (-1,1):
        part('Forked rudder')
        elbow(0,6,'Z')
        plate('shell',[(x,s*y,z) for x,y,z in
            [(0,-6,0),(5,7,0),(-19,16,2),(-68,23,19),(-46,7,4),(-21,-6,1)]],6,'Z','ridge')
        fin('flare',[(1,0),(-10,17),(-47,28),(-36,9),(-21,-3)],12*s,6,'trim')
        tube('trim',[(-17,s*9,6),(-38,s*15,7),(-68,s*23,20)],[2,2,.36],detail=True)
        finish()

def sun():
    part('Reliquary')
    shell('shade',[(-39,0,9,10),(-31,0,25,25),(-13,0,36,36),
                   (10,0,35,35),(25,0,21,21)],n=18,sq=1)
    pin('flare',(-15,0,0),36,14,n=18)
    pin('trim',(-10,0,0),37,5,n=18)
    for i in range(8):
        a=i*pi/4
        y,z=sin(a),cos(a)
        rod('iron',(-19,y*31,z*31),(-31,y*16,z*16),6,4,n=8,detail=True)
        tube('shell',[(18,20*y,20*z),(12,32*y,32*z),(-1,36*y,36*z),(-18,42*y,42*z)],
             [6,7,5,.7],n=8)
        rod('trim',(17,22*y,22*z),(6,41*y,41*z),2.4,.7,n=7,detail=True)
    finish()
    part('Oracle eye')
    shell('joint',[(-14,0,22,22),(-1,0,29,29),(14,0,26,26),(20,0,17,17)],n=16,sq=1)
    lens(21,0,14)
    arc('trim',(15,0,0),25,5,12,-68,68,n=15)
    for s in (-1,1):
        mask('shell',[(1*s,18),(20*s,13),(36*s,23),(24*s,33),(9*s,29)],18,14,'ridge')
        mask('flare',[(13*s,-13),(22*s,-3),(25*s,-19),(6*s,-38),(7*s,-22)],16,11,'trim')
        tube('chrome',[(17,12*s,-18),(15,9*s,-27),(11,3*s,-38)],[3.7,2,.44])
        for i in range(3):
            a=math.radians(14+i*17)
            pin('star',(25,24*s*sin(a),24*cos(a)),1.6,2.2,detail=True)
    mask('ridge',[(0,51),(-9,35),(0,19),(9,35)],10,11,'trim')
    finish()
    for row in range(2):
        up=1 if row==0 else -1
        for s in (-1,1):
            part('Opening corona')
            A=(0 if up==1 else 180);D=s*up
            arc('shade',(0,0,0),74,23,13,A+D*5,A+D*87,n=17)
            arc('shell',(5,0,0),74,16,10,A+D*7,A+D*85,n=16)
            arc('trim',(11,0,0),77,3,4,A+D*8,A+D*84,n=15)
            arc('ridge',(7,0,0),65,4,7,A+D*11,A+D*83,n=13,detail=True)
            for j in range(4):
                q=math.radians(15+20*j)
                def radial(u,r):return (s*(sin(q)*r+cos(q)*u),up*(cos(q)*r-sin(q)*u))
                tip=(100,112,104,94)[j]
                mask('shell' if j%2==0 else 'flare',[radial(u,r) for u,r in
                    [(-11,78),(0,tip),(12,88),(7,69),(0,59)]],8,12,'trim')
                y,z=radial(0,80)
                pin('joint',(15,y,z),5.8,4,n=8,detail=True)
                pin('star',(17,y,z),3.3,4,n=7,detail=True)
            finish()
    for i in range(4):
        part('Scrying aperture')
        shell('shell',[(-18,0,4,4),(-8,0,12,13),(6,0,14,15),(15,0,11,10)],n=12)
        pin('trim',(14,0,0),11.3,5.4)
        pin('joint',(17,0,0),9,3.2)
        pin('lamp',(19,0,0),6.7,3.5)
        pin('star',(21,0,0),2.9,1,detail=True)
        for s in (-1,1):
            fin('flare',[(-15,1),(2,17),(11,7),(4,-8),(-8,-9)],s*10,4,'ridge',True)
        finish()
    for row in range(3):
        for s in (-1,1):
            part('Pendant link' if row<2 else 'Pendulum fang')
            elbow(0,5.3)
            if row<2:
                rod('cable',(0,0,0),(0,0,-23),4.2)
                mask('shell',[(-7,-9),(0,0),(7,-9),(0,-25)],0,10,'ridge')
                pin('trim',(0,0,-18),5.8,3.6,'Z',n=9,detail=True)
            else:
                tube('flare',[(0,0,0),(2,0,-10),(4,0,-22),(15,0,-32)],[6,8,5,.39])
                pin('trim',(0,0,-6),7,6,'Z')
                pin('star',(10,0,-13),3,3,n=7,detail=True)
            finish()
    for i in (0,1):
        part('Counterrotating crown')
        arc('flare',(-6,0,0),52,8,8,-74,74,n=18)
        arc('trim',(-4,0,0),54,3,10,-74,74,n=18,detail=True)
        mask('shell',[(-13,48),(-10,63),(0,85),(10,63),(13,48),(0,38)],-6,12,'trim')
        for s in (-1,1):
            tube('ridge',[(-6,s*49,16),(-4,s*56,20),(1,s*59,34)],[4,4,.38])
        finish()

def headsman():
    part('Ribbed cuirass')
    loft('shade',[(-4,0,-47,17,21),(-4,0,-33,23,26),(0,0,-20,21,27),
                  (0,0,6,31,41),(-1,0,23,27,43),(-4,0,34,20,26)],'Z',16,.76)
    pin('iron',(-4,0,32),16,22,'Z')
    pin('trim',(-4,0,36),16.5,4,'Z',detail=True)
    for s in (-1,1):
        mask('shell',[(s*2,7),(s*21,32),(s*42,26),(s*39,1),(s*10,-12)],16,21,'ridge')
        mask('flare',[(s*10,10),(s*22,25),(s*40,24),(s*24,5)],27,8,'trim')
        tube('trim',[(26,5*s,11),(30,15*s,22),(29,32*s,31),(15,43*s,28)],[2,3,3,1])
        tube('iron',[(-17,s*27,22),(-19,s*38,11),(-6,s*33,-11),(3,s*22,-32)],
             [7,6,6,4],n=10)
        for i in range(3):
            z=-12-i*9
            mask('shell',[(1*s,z+9),(s*(32-i*3),z+16),(s*(27-i*3),z+5),(s*2,z-5)],
                 16-i*2,11,'ridge')
        for i in range(4):
            rod('iron',(-21,18*s,15-i*10),(-21,25*s,18-i*10),3.9,n=8,detail=True)
    mask('trim',[(-13,12),(0,26),(13,12),(0,-16)],26,11,'chrome')
    mask('shade',[(-10,12),(0,22),(10,12),(0,-7)],32,5)
    mask('lamp',[(-5,11),(0,17),(5,11),(0,0)],35,3)
    finish()
    part('Crowned death mask')
    shell('joint',[(-24,0,8,16),(-11,3,21,23),(5,3,24,22),(20,2,20,16),(24,2,13,10)],n=14)
    shell('shell',[(-26,6,13,12),(-15,11,24,18),(4,14,24,14),(19,16,22,7),(27,17,15,3)],n=14)
    lens(24,3,11)
    for s in (-1,1):
        tube('trim',[(4,19*s,12),(2,30*s,17),(1,35*s,31),(10,31*s,48),(17,26*s,55)],
             [8,7,5.2,2,.24],n=10)
        tube('ridge',[(14,18*s,13),(20,16*s,15),(28,s*6,12),(30,1*s,10)],
             [6,5,3,2])
        fin('flare',[(-17,13),(6,15),(19,0),(16,-22),(5,-30),(-12,-16)],s*18,11,'trim')
        tube('shell',[(17,17*s,1),(24,16*s,-5),(21,14*s,-19),(14,9*s,-26)],[5,6,5,1])
        pin('iron',(1,s*24,4),7,5,'Y')
        pin('trim',(1,s*27,4),4.6,3,'Y',n=8,detail=True)
        for i in range(3):
            y=(2.4+4.5*i)*s
            rod('teeth',(24,y,-9),(19+i,y,-23-i*2),2.6,1.45,n=6)
    mask('trim',[(-6,28),(0,39),(6,28),(0,11)],19,7,'ridge')
    finish()
    part('Hip guard')
    pin('iron',(0,0,1),23,29,'Z',n=12)
    pin('joint',(0,0,8),28,13,'Z',n=12)
    pin('trim',(0,0,5),29,4,'Z')
    for s in (-1,1):
        fin('shell',[(-20,9),(14,11),(24,-11),(19,-34),(-13,-25),(-23,-11)],s*31,13,'ridge')
        fin('flare',[(-8,2),(9,5),(18,-10),(14,-23),(-2,-15)],s*38,5,'trim',True)
        pin('trim',(7,s*40,-7),3.1,5,'Y',n=7,detail=True)
    mask('flare',[(-12,7),(0,16),(12,7),(7,-16),(0,-27),(-7,-16)],23,11,'trim')
    pin('bronze',(30,0,4),6.1,5,n=8,detail=True)
    finish()
    part('Mantle hanger')
    pin('shade',(0,0,0),15,51,'Y')
    fin('shell',[(7,1),(-1,14),(-17,9),(-20,-11),(-5,-22)],0,39,'ridge')
    for s in (-1,1):
        pin('trim',(0,25*s,0),12,6,'Y')
        pin('iron',(0,28*s,0),7.1,4,'Y')
        pin('star',(0,31*s,0),3,3,'Y',detail=True)
    finish()
    for s in (-1,1):
        part('Vambrace upper')
        armored_leg(47,13)
        for i in range(3):
            pin('flare',(22+i*7,0,0),14-i,4.1,n=12,detail=True)
        finish()
    for s in (-1,1):
        part('Fist and forearm')
        armored_leg(43,12)
        fin('shell',[(-2,7),(6,21),(22,20),(41,10),(31,5)],0,18,'ridge')
        pin('trim',(33,0,0),14,5)
        pin('iron',(42,0,0),12,13,n=10)
        for i in range(4):
            z=i*4.5-6.75
            tube('joint',[(40,-9*s,z),(47,-11*s,z),(53,-6*s,z),(52,3*s,z)],
                 [2.35,2.45,2.45,2.36],n=7,detail=True)
        rod('iron',(42,11*s,6),(51,5*s,2),4.5,3.7,n=7,detail=True)
        finish()
    part('Crescent execution sword')
    pin('joint',(3,0,0),5,54)
    pin('trim',(-21,0,0),8,8,n=9)
    pin('flare',(19,0,0),8,9)
    for i in range(7):
        pin('iron',(-14+i*4,0,0),5.5,1.9,n=7,detail=True)
    for s in (-1,1):
        tube('trim',[(21,0,0),(21,0,s*12),(15,0,s*22),(11,0,s*28)],[6,5,2.7,.34])
    fin('shade',[(16,7),(42,15),(75,17),(102,13),(118,3),(96,-9),(55,-13),(19,-7)],0,11,'trim')
    fin('chrome',[(28,-4),(59,-7),(94,-6),(118,3),(98,-12),(58,-16),(34,-12)],0,6,'teeth')
    for s in (-1,1):
        fin('flare',[(21,4),(41,10),(80,13),(109,4),(60,3),(34,-4)],s*6,4,'ridge')
        tube('lamp',[(26,s*5.6,-4),(56,s*7,-5),(91,s*6,-2),(118,0,2)],
             [2,2.5,2.2,.63],n=7)
        for i in range(5):
            x=44+11*i
            rod('trim',(x,8.4*s,9),(x+3,8.4*s,6),1.1,n=6,detail=True)
    finish()
    part('Buckler')
    pin('joint',(0,0,0),23,13,n=14)
    pin('trim',(6,0,0),29,7,n=14)
    pin('shell',(10,0,0),28,7,end=23,n=14)
    for i in range(6):
        a=i*pi/3
        def ray(t,r):return (r*sin(a)+t*cos(a),r*cos(a)-t*sin(a))
        mask('shell',[ray(t,r) for t,r in [(-12,21),(-13,28),(0,41),(13,29),(8,11),(0,6)]],13,9,'ridge')
        x,y=ray(0,27)
        pin('trim',(18,x,y),3.3,4,n=7,detail=True)
    pin('flare',(17,0,0),17,7,n=12)
    pin('trim',(21,0,0),12,7,end=8,n=10)
    pin('star',(25,0,0),5,6,end=1,n=9,detail=True)
    finish()
    for s in (-1,1):
        part('Crested pauldron')
        shell('shade',[(-30,1,11,13),(-18,0,21,18),(6,2,24,22),(23,0,18,16),(34,-7,9,8)],n=12)
        shell('shell',[(-34,5,11,6),(-20,9,25,17),(6,8,27,19),(25,7,23,11),(36,-2,10,6)],n=12)
        for j in range(3):
            x=12-14*j
            tube('trim',[(x,s*11,14),(x-1,s*19,24),(x-9,s*26,38+j*4)],
                 [6,5,.41],n=9)
        for j in range(3):
            z=11-j*11
            fin('shell',[(25,z+2),(14,z+10),(-18,z+8),(-30,z-1),(-15,z-16),(15,z-14)],
                (27-j*2)*s,9,'ridge')
            pin('trim',(11,(32-j*2)*s,z-1),3.1,5,'Y',n=8,detail=True)
        tube('ridge',[(21,s*17,11),(18,s*13,21),(1,s*3,24),(-21,s*4,22)],
             [3,4,4,1],detail=True)
        finish()
    for s in (-1,1):
        part('Girded thigh')
        armored_leg(52,14)
        fin('shell',[(8,5),(5,15),(22,22),(39,14),(45,5)],0,21,'ridge')
        finish()
        part('Plated greave')
        armored_leg(55,12.4,True)
        shell('shell',[(-8,11,11,5),(2,15,15,12),(14,13,14,10),(42,8,10,8),(52,4,10,6)],n=10)
        fin('trim',[(-8,11),(-4,25),(4,31),(17,22),(38,12),(12,14)],0,5,'chrome')
        pin('trim',(43,0,0),13,4,n=10,detail=True)
        finish()
        part('Sabatons')
        boot(27)
        pin('shade',(0,0,6),14,12,'Z',n=9)
        fin('shell',[(0,3),(1,16),(14,12),(22,3)],0,20,'ridge')
        finish()
    for col in range(3):
        part('Segmented war cloak')
        last=89 if col==1 else 71
        fin('shade',[(1,3),(-11,2),(-21,-22),(-17,-last),(-6,-last+18),(-2,-32)],0,17,'flare')
        for j in range(4):
            z=-j*last*.21
            x=-6 if j==0 else -15
            fin('shell' if j%2 else 'flare',[(x+6,z+6),(x-4,z+6),(x-9,z-13),
                (x-4,z-26),(x+4,z-19)],0,18,'ridge')
            rod('trim',(x-6,-7,z-4),(x-6,7,z-4),1.4,n=6,detail=True)
        finish()
    part('Swept horsehair crest')
    pin('trim',(0,0,2),10,12,'Z')
    tube('shell',[(0,0,6),(-7,0,23),(-24,0,28),(-42,0,21),(-68,0,3)],
         [7,11,11,9,.67],n=10)
    for s in (-1,1):
        tube('ridge',[(1,s*6,8),(-9,s*8,23),(-21,s*10,31),(-39,s*9,26),(-61,s*11,2)],
             [3,4,5,4,.41])
    finish()

groups=[]
arrangement=[(46,-278,-83),(-8,266,-93),(-30,188,182),(-34,-164,191),(10,-12,-88)]
angles=(.56,-.51,-.51,.39,.38)
for kind,builder in enumerate((rasp,grave,wing,sun,headsman),1):
    mats=[material(kind,label,rgb) for label,rgb in swatch.items()]
    for far in (False,True):
        coll=bpy.data.collections.new(names[kind-1]+(' · distant' if far else ' · close'))
        scene.collection.children.link(coll)
        coll.hide_viewport=coll.hide_render=far
        rig=bpy.data.objects.new(names[kind-1],None)
        coll.objects.link(rig)
        rig.empty_display_type='CIRCLE'
        rig.empty_display_size=5
        rig.location=arrangement[kind-1]
        rig.rotation_euler.z=angles[kind-1]
        rig['capture']='Art/MechCheck.py --pose uses the same joints and movement as combat.'
        if not far:groups.append((coll,rig))
        links=[]
        builder()
        assert len(links)==counts[kind-1],(kind,len(links))
        for index,ob in enumerate(links):
            for frame in range(120):
                parent,(x,y,z,pitch,yaw,roll)=take[kind,frame,index]
                assert ob['owner_link']==parent
                ob.location=x,y,z
                ob.rotation_euler=tuple(math.radians(k) for k in (-roll,-pitch,yaw))
                ob.keyframe_insert('location',frame=frame+1)
                ob.keyframe_insert('rotation_euler',frame=frame+1)
        print('Frame',kind,'far' if far else 'near',len(links),'links',
              sum(r['triangles'] for r in records if r['k']==kind and r['far']==far),'triangles',flush=True)
(QA/'Mech.json').write_text(json.dumps(records,indent=1),encoding='utf-8')
scene.frame_start=1
scene.frame_end=120
scene.frame_set(1)
for title,t in [('Walk',1),('Prime',31),('Commit',58),('Discharge',66),('Reaction',80),('Rejoin',100)]:
    scene.timeline_markers.new(title,frame=t)
scene.render.fps=30
scene.render.engine='BLENDER_WORKBENCH'
scene.render.resolution_x=1920
scene.render.resolution_y=1216
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG'
scene.render.film_transparent=False
scene.world=bpy.data.worlds.new('Iron Vespers')
scene.world.color=(.009,.016,.032)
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
scene.view_settings.exposure=.85
cam=bpy.data.objects.new('Foundry',bpy.data.cameras.new('Foundry'))
scene.collection.objects.link(cam)
scene.camera=cam
def frame_camera(target,span,angle=.21):
    cam.location=Vector(target)+Vector((925.,0,925*angle))
    cam.rotation_euler=(Vector(target)-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.type='ORTHO'
    cam.data.ortho_scale=span
    cam.data.clip_end=3300
frame_camera((0,7,55),842,.24)
scene.render.filepath='//../Saved/Release13/MechProof/Foundry.png'
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            view=area.spaces.active
            view.clip_end=3300
            view.region_3d.view_perspective='CAMERA'
            view.shading.color_type='MATERIAL'
            view.overlay.show_overlays=False
bpy.context.view_layer.update()
tile.filepath_raw='//T_MechPlate.tga'
bpy.ops.wm.save_as_mainfile(filepath=str(ART/'MechFoundry.blend'),compress=True,relative_remap=False)
if '--proof' in sys.argv or '--board' in sys.argv:
    scene.render.filepath=str(QA/'Foundry.png')
    bpy.ops.render.render(write_still=True)
if '--proof' in sys.argv:
    scene.render.resolution_x=scene.render.resolution_y=862
    for j,(group,armature) in enumerate(groups):
        for other,_ in groups:other.hide_render=other!=group
        for frame in (1,58):
            scene.frame_set(frame)
            if frame!=1:armature.rotation_euler.z=-.66 if j==4 else -.21
            z=(-24,45,0,0,52)[j]
            span=(235,336,374,261,323 if frame==1 else 415)[j]
            if j==4 and frame==58:z+=44
            frame_camera(Vector(arrangement[j])+Vector((0,0,z)),span,.43 if j in (0,2) else .16)
            scene.render.filepath=str(QA/f'Rig{j+1}_{frame}.png')
            bpy.ops.render.render(write_still=True)

