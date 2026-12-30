"""Blender 5.3 character studio for operators 22 to 47. Run the portable study first.
python -B Art/OperatorRigCheck.py --pose
blender --background --factory-startup --python-exit-code 1 --python Art/Operators48Foundry.py -- --board
For draft images use --test and a list of name arguments. Final portraits are
rendered from the saved animated file by Art/OperatorPortrait.py.
"""
from pathlib import Path
import sys,math,json,bpy,bmesh
from mathutils import Vector,Matrix,Quaternion
from math import sin,cos,pi
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from OperatorRoster import HERE,ROOT,PROJECT,PROOF,ROSTER
QA=PROOF
OUT=ROOT/'Content/Models'
args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
DRAFT='--test' in args
PILOTS=[p for p in ROSTER if p.name in args] or ROSTER
if DRAFT:OUT=QA/'test'
OUT.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
bpy.context.preferences.filepaths.file_preview_type='NONE'
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.unit_settings.length_unit='CENTIMETERS'
tile=bpy.data.images.load(str(HERE/'T_OpWeave.tga'))
tile.colorspace_settings.name='Non-Color'
tile.alpha_mode='CHANNEL_PACKED'
def pack_tiles():
    # The lacquer is in use on the studio cast. Keep the six alternate
    # outfit foils available for material studies in the same source file.
    tiles=[tile]
    for motif in ('Cerulean','Gilt','Mangrove','Arcadia','Kintsugi','Ember'):
        foil=bpy.data.images.load(str(HERE/f'T_Op{motif}.tga'),check_existing=True)
        foil.colorspace_settings.name='Non-Color'
        foil.alpha_mode='CHANNEL_PACKED'
        foil.use_fake_user=True
        tiles.append(foil)
    for k,texture in enumerate(tiles):
        assert tuple(texture.size)==((4096,4096) if k==0 else (2048,2048))
        if not texture.packed_file:texture.pack()
        assert texture.packed_file
        texture.filepath_raw='//'+texture.name
records=[]
take={}
for row in (QA/'Operators48.tsv').read_text('ascii').splitlines():
    k,t,j,parent,*v=row.split()
    take[int(k),int(t),int(j)]=int(parent),tuple(map(float,v))
far=False
cache={}
def material(k,label,hexcode):
    if (label,hexcode) in cache:return cache[label,hexcode]
    m=bpy.data.materials.new(k.name+' / '+label)
    cache[label,hexcode]=m
    m['sRGB']=hexcode
    skin=label in k.skin
    steel=label in ('chrome','iron','bronze','trim')
    glass=label in ('glass',)
    rgb=[(c/255.)**2.2 for c in bytes.fromhex(hexcode)]
    m.diffuse_color=(*rgb,1)
    m.roughness=.53 if skin else .18 if glass else .31 if steel else .39
    m.metallic=0 if skin else .8 if steel else .24 if glass else .28
    if not m.node_tree:m.use_nodes=True
    tree=m.node_tree;p=tree.nodes.get('Principled BSDF')
    p.inputs['Metallic'].default_value=m.metallic
    p.inputs['Roughness'].default_value=m.roughness
    p.inputs['Base Color'].default_value=m.diffuse_color
    if glass or label in ('ridge','shell','trim'):
        p.inputs['Coat Weight'].default_value=.47 if glass else .28
        p.inputs['Coat Roughness'].default_value=.14 if glass else .24
    if label in ('lamp','star'):
        p.inputs['Emission Color'].default_value=m.diffuse_color
        p.inputs['Emission Strength'].default_value=2.27 if label=='lamp' else 2.7
    elif not skin and not glass:
        # Same 4K tangent and enamel packing as the Unreal instance.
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
        normal.inputs['Strength'].default_value=.31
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
        wear.operation='MULTIPLY';wear.inputs[1].default_value=.48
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
    tag=hero.parts[index]
    mesh=bpy.data.meshes.new(tag)
    mesh.from_pydata(verts,[],faces)
    if index==1:
        # The armory helmet, visor and gorget share an invariant head socket.
        # Clamp elongated antennae gently, leave the face centered and readable.
        for v in mesh.vertices:
            pt=v.co
            for axis,limit in enumerate((20.6,18.3,33.5)):
                a=pt[axis]
                if abs(a)>limit:pt[axis]=math.copysign(limit+min(abs(a)-limit,13.)*.28,a)
            if pt.z<-2.:pt.z=-2.+max(-3.,pt.z+2.)*.28
    for mat in mats:mesh.materials.append(mat)
    for f,i in zip(mesh.polygons,inks):f.material_index=i
    bm=bmesh.new();bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bmesh.ops.triangulate(bm,faces=list(bm.faces))
    bm.to_mesh(mesh);bm.free()
    mesh.validate(verbose=False);mesh.update()
    uv=mesh.uv_layers.new(name='Operator_25cm')
    for f in mesh.polygons:
        nx,ny,nz=map(abs,f.normal)
        axes=(0,1) if nz>max(nx,ny) else (1,2) if nx>ny else (0,2)
        for j in f.loop_indices:
            p=mesh.vertices[mesh.loops[j].vertex_index].co
            uv.data[j].uv=p[axes[0]]/25.,-p[axes[1]]/25.
    obj=bpy.data.objects.new(f'{kind:02}.{index:02} / {title}',mesh)
    coll.objects.link(obj)
    parent=take[kind,0,index][0] if index<18 else -1
    obj.parent=rig if parent<0 else links[parent]
    obj['joint']=index;obj['parent_joint']=parent;obj['asset']=tag
    obj['name']=hero.name;obj['power']=hero.power
    if index>=18:
        obj.hide_render=True
        obj.hide_set(True)
    lines=[];pigment=tuple(swatch.values())
    if index==20:
        # Match the remappable armor materials of FieldSuitGeometry.
        table={'joint':'141c29','iron':'647b93','lamp':'ff355c','trim':'d3a264','shell':'1655dd',
               'chrome':'dce5e4','star':'ff355c','ridge':'dce5e4','shade':'141c29'}
        pigment=tuple(table.get(label,'647b93') for label in swatch)
    for f in mesh.polygons:
        a,b,c=[Vector(round(v,3) for v in mesh.vertices[j].co) for j in f.vertices]
        if (c-a).cross(b-a).length<.0005:continue
        rgb=tuple(bytes.fromhex(pigment[f.material_index]))
        lines.append('%d %d %d '%rgb+' '.join('%.3f'%v for pt in (a,c,b) for v in pt))
    assert 0<len(lines)<20000 and max(abs(x) for xyz in verts for x in xyz)<160,(tag,len(lines))
    data=('\n'.join(lines)+'\n').encode('ascii')
    path=OUT/(tag+'.tri')
    if not path.exists() or path.read_bytes()!=data:path.write_bytes(data)
    records.append(dict(file=tag,name=title,k=kind,j=index,parent=parent,triangles=len(lines)))
    links.append(obj)
def loft(c,stations,axis='X',n=12,sq=1.,detail=False,phase=0):
    # Curved sections described by (x,y,z,width,depth), with a controllable
    # superellipse exponent for the armor's broad crowned metal sheets.
    if far and detail:return
    n=max(5,n//2) if far else n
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
    n=max(5,n//2) if far else n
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
    n=max(4,n//2) if far else n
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


def band(c,stations,n=16,sq=.9):
    loft(c,[(x,0,z,r,s) for z,x,r,s in stations],axis='Z',n=n,sq=sq)

def pearl(c,p,r,ry=None,rz=None,n=12,k=6):
    x,y,z=p
    if ry is None:ry=r
    if rz is None:rz=r
    a=[(i/k-.5)*3.06 for i in range(k+1)]
    loft(c,[(x,y,z+rz*sin(v),r*cos(v),ry*cos(v)) for v in a],axis='Z',n=n)
def curve(c,path,w,end=None,n=7):
    pts=[]
    for j in range(9):
        t=j/8.;v=1-t
        pts.append(Vector(path[0])*v*v*v+Vector(path[1])*3*v*v*t+Vector(path[2])*3*v*t*t+Vector(path[3])*t*t*t)
    tube(c,pts,[w+(w if end is None else end-w)*j/8 if end is not None else w for j in range(9)],n=n)
def half(c,profile,x,d,side,edge=None):
    mask(c,[(y*side,z) for y,z in profile],x,d,edge)
def loop(c,p,r,width,depth,axis='X',n=28):
    arc(c,p,r,width,depth,0,360,axis,n)
def dial(p,r,spokes=4):
    x,y,z=p
    pin('hollow',p,1.07*r,.73*r,n=16)
    loop('trim',(x+.36*r,y,z),.9*r,.2*r,.23*r,n=22)
    pin('joint',(x+.44*r,y,z),.74*r,.32*r,n=16)
    pin('lamp',(x+.59*r,y,z),.51*r,.22*r,end=.42*r,n=22)
    pin('star',(x+.69*r,y,z),.21*r,.13*r,n=12)
    for i in range(spokes):
        a=2*pi*i/spokes+.45
        pin('chrome',(x+.63*r,y+.66*r*sin(a),z+.66*r*cos(a)),.087*r,.1*r,n=6)
def yhub(y,z,r,s,x=0,light=True):
    pin('joint',(x,y,z),r,r*.57,'Y',n=16)
    loop('trim',(x,y+s*.286*r,z),r*.81,r*.27,r*.16,'Y',n=18)
    pin('iron',(x,y+s*.37*r,z),r*.6,r*.23,'Y',n=9)
    pin('lamp' if light else 'chrome',(x,y+s*.506*r,z),r*.38,r*.13,'Y',n=8)
def sides():
    return (-1,1)


def signature(c,x,y,z,r,shape,axis='X'):
    # Polygonal heraldry. Every operator has a different arrangement of
    # ribbons and an identifying rim, repeated at the weapon decal scale.
    def line(path,w,material=c):
        for u,v in zip(path,path[1:]):
            coords=[(x,y+a*r,z+b*r) if axis=='X' else (y+a*r,x,z+b*r) for a,b in [u,v]]
            rod(material,*coords,w*r,n=6)
    def hoop(cx,cy,rad,a,b,material=c,w=.13):
        arc(material,(x,y+cx*r,z+cy*r) if axis=='X' else (y+cx*r,x,z+cy*r),
            rad*r,w*r,.115*r,a,b,axis,n=max(5,int(abs(a-b)/22)))
    def star(n,length,inner,angle=0,flatten=1.):
        t=[pi*i/n+angle for i in range(n*2+1)]
        line([(sin(a)*(length if i%2==0 else inner),flatten*cos(a)*(length if i%2==0 else inner)) for i,a in enumerate(t)],.063)
    if shape=='shears':
        for s in sides():line([(.84*s,.71),(-.38*s,-.19),(-.64*s,-.79),(.63*s,-.14)],.087)
    elif shape=='hammer':
        line([(-.68,.31),(-.58,.72),(.63,.72),(.74,.31),(-.68,.31)],.09)
        line([(0,.29),(0,-.88)],.14)
    elif shape=='spring':
        for k in (-.28,.12,.54):line([(-.7,k),(-.33,k-.21),(.36,k+.03),(.7,k-.12)],.079)
    elif shape=='hive':
        for a,b in [(-.35,.2),(.35,.2),(0,-.4)]:
            line([(a+.34*sin(i*pi/3),b+.34*cos(i*pi/3)) for i in range(7)],.065)
    elif shape=='anchor':
        hoop(0,.62,.22,0,360)
        line([(-.39,.23),(.39,.23)],.071);line([(0,.43),(0,-.8)],.09)
        line([(-.65,-.12),(-.48,-.52),(0,-.8),(.48,-.52),(.65,-.12)],.097)
    elif shape=='wind':
        for z0,w in [(-.4,.52),(0,.96),(.4,.56)]:
            line([(-.85*w,z0),(.35*w,z0),(.71*w,z0+.19)],.076)
    elif shape=='fang':
        for s in sides():line([(.53*s,-.73),(.79*s,.52),(.12*s,.38),(.53*s,-.73)],.095)
    elif shape=='shot':
        line([(-.38,-.71),(-.38,.19),(0,.86),(.38,.19),(.38,-.71),(-.38,-.71)],.072)
        line([(-.45,-.35),(.45,-.35)],.1)
    elif shape=='spiral':
        line([(sin(a/2)*(.1+a*.033),cos(a/2)*(.1+a*.033)) for a in range(24)],.064)
    elif shape=='anvil':
        line([(-.87,.42),(.87,.42),(.42,.02),(.21,-.07),(.51,-.55),(-.51,-.55),(-.21,-.07),(-.87,.42)],.095)
    elif shape=='coil':
        line([(.19,.9),(-.45,-.06),(.16,-.06),(-.12,-.9),(.52,.28),(-.04,.28)],.087)
    elif shape=='saber':
        for s in sides():
            line([(-s*.73,-.74),(.68*s,.66),(.72*s,.85)],.084)
            line([(-s*.68,-.19),(-s*.19,-.68)],.084)
    elif shape=='gem':
        line([(-.73,.12),(-.4,.56),(.4,.56),(.73,.12),(0,-.81),(-.73,.12),(.73,.12)],.073)
        for s in sides():line([(s*.17,.56),(.29*s,.12),(0,-.81)],.056)
    elif shape=='fly':
        for s in sides():
            line([(0,.07),(.69*s,.57),(.87*s,.03),(.12*s,-.23)],.08)
        line([(0,.67),(0,-.72)],.095)
    elif shape=='sight':
        hoop(0,0,.56,0,360,w=.17)
        for s in sides():
            line([(.4*s,0),(.93*s,0)],.08);line([(0,.4*s),(0,.93*s)],.08)
    elif shape=='comet':
        hoop(-.28,-.27,.41,0,360,w=.17)
        for s in (-1,0,1):line([(-.05+s*.24,.01-s*.21),(.66+s*.09,.76-s*.13)],.064)
    elif shape=='mine':star(8,.86,.38,.2)
    elif shape=='claw':
        for j in (-1,0,1):line([(-.36+j*.41,-.62),(.12+j*.41,.42),(.33+j*.41,.62)],.108)
    elif shape=='sun':star(6,.88,.51);hoop(0,0,.24,0,360)
    elif shape=='lance':
        line([(0,-.9),(0,.68)],.095)
        for s in sides():line([(0,.8),(.43*s,.19),(0,.32)],.077)
    elif shape=='sleet':
        for i in range(6):
            a=i*pi/3
            line([(0,0),(.86*sin(a),.86*cos(a))],.066)
            for s in sides():line([(.44*sin(a),.44*cos(a)),(.67*sin(a+s*.29),.67*cos(a+s*.29))],.053)
    elif shape=='drill':
        line([(-.7,.64),(.7,.64),(0,-.85),(-.7,.64)],.079)
        for t,q in [(.28,.49),(-.16,.29)]:line([(-q,t-.17),(q,t+.09)],.081)
    elif shape=='wave':
        hoop(0,0,.61,-134,182,w=.17);hoop(.17,.15,.35,-18,260,w=.14);line([(-.75,-.52),(.44,-.52)],.092)
    elif shape=='kite':
        line([(0,.79),(.52,.24),(0,-.85),(-.52,.24),(0,.79),(0,-.85)],.078)
        line([(-.52,.24),(.52,.24)],.079)
    elif shape=='split':
        line([(-.81,-.49),(0,.21),(.81,-.49)],.093)
        for s in sides():line([(.37*s,-.59),(.81*s,-.49),(.81*s,-.08)],.085)
        line([(0,.78),(0,.04)],.096)
    elif shape=='bloom':
        for i in range(5):
            a=i*2*pi/5
            hoop(.46*sin(a),.46*cos(a),.28,0,360)
    else:raise AssertionError(shape)

def torso():
    part('Thorax / '+hero.power)
    n=24
    w=hero.size
    # Broad ribs, flexible abdomen, gasket, collar and neck.
    band('joint',[(-54,0,12*w,15*w),(-49,-1,16*w,18*w),(-32,-3,17*w,19*w),(-23,-3,18*w,24*w),(-14,-4,21*w,26*w),(-7,-4,15*w,23*w),(-3,0,12*w,15*w)],n,.74)
    band('iron',[(-8,0,12,12),(-2,0,10,11),(3,0,8.6,9.6)],n)
    for k in range(3):
        loop('chrome' if k==2 else 'cable',(0,0,-3.+k*2.),10.05-k*.25,.91,1.26,'Z')
    band('shade',[(-13,-3,17.6*w,24*w),(-8,-4,20*w,25*w),(-3,-3,18*w,21*w),(-1,-2,15.8*w,17.8*w)],n,.82)
    band('ridge',[(-4,-3.5,17.6*w,20.9*w),(-2.6,-2.9,18*w,20*w),(-1.3,-2.5,16.4*w,18.9*w)],n,.89)
    band('trim',[(-2.,-2,15.3*w,17*w),(-.6,-2,15.7*w,17.3*w),(-.19,-2,15.3*w,16.8*w)],n)
    # Segmented stomach plates with a second spine at the rear.
    for i in range(4):
        z=-51+i*5.1;r=(15.2+i*.68)*w
        band('iron' if i%2 else 'shade',[(z,-2,r-.3,r+2.1),(z+2,-1.2,r+1.35,r+2),(z+4.7,-1.6,r+.7,r+1.9)],16,.64)
        mask('shell' if i%2 else 'ridge',[(-10,z+3.9),(-7,z+1.4),(0,z-.85),(7,z+1.4),(10,z+3.9),(7,z+5.7),(-7,z+5.7)],r-.21,2.2,'trim')
        fin('iron',[(-r-.4,z),(-r-5,z+2),(-r-5,z+5),(-r,z+6)],0,10,'chrome')
    # Paired, curved breastplates. The central core sits clear of both plates.
    for s in sides():
        loft('shell',[(2*w,s*11.8*w,-19,12.2*w,13.2),(9*w,s*11.6*w,-18.8,14.3*w,14.5),
            (15*w,s*11.7*w,-18.4,13.4*w,13.8),(19*w,s*10.6*w,-18.2,11.9*w,11.7),
            (21*w,s*10.1*w,-18.4,9.3*w,8.7)],n=18,sq=.64)
        half('ridge',[(4,-7),(15,-5),(24,-9),(22,-15),(12,-18),(4,-16)],20.4*w,2.53,s,'trim')
        half('shade',[(4,-24),(13,-22),(22,-18),(20,-26),(13,-30),(4,-31)],19.4*w,2.4,s,'ridge')
        if hero.helm in (1,4,7,9):
            for j in range(3):
                hi=-10.-j*2
                rod('hollow',(22*w,s*(12.4+j),hi),(21.9*w,s*(19.4+j*.35),hi+.7),.48,n=6)
        else:
            rod('trim',(22*w,s*8.9,-15.7),(22*w,s*22.,-9.8),.51,n=7)
            rod('lamp',(22.6*w,s*12.8,-13.9),(22.4*w,s*18.,-11.5),.34,n=7)
        for i in range(3):
            x=-13.5+i*3.
            rod('iron',(x,21*s*w,-24.),(x+2.,16*s*w,-44.),1.67,n=8)
        fin('shade',[(-24,-4),(-11,-9),(-14,-32),(-24,-35),(-29,-27)],14.2*s*w,9.7,'iron')
        pin('chrome',(-25,s*14.7*w,-12.7),6.5,4.1)
        rod('lamp',(-27.7,s*15.*w,-19.),(-27.7,s*15.*w,-27.),.68,n=8)
        if hero.arms in (2,5,6):
            # A weighted sash crosses the outer ribs.
            tube('flare',[(16,s*16,-5),(18,s*20,-16),(12,s*23,-26),(4,s*21,-36),(-2,s*19,-43)],[2.,3.,3.,2.45,1.2],n=10)
    mantle(w)
    # Neck seal floats above the articulated core socket.
    pin('joint',(20.5*w,0,-20),10.2,5.,n=18)
    pin('trim',(22.9*w,0,-20),9.,1.45,n=hero.helm%4+6)
    pin('hollow',(23.7*w,0,-20),7.8,1.31,n=24)
    arc('ridge',(24.34*w,0,-20),7.8,.8,.81,-68,218,n=26)
    arc('lamp',(24.42*w,0,-20),7.04,.61,.63,201,338,n=14)
    signature('lamp',25.2*w,0,-20,6.1,hero.rune)
    # Clavicle lights and fasteners are geometric next to the 4K weave.
    for s in sides():
        pin('trim',(21.1*w,16*s,-23.6),1.32,.87,n=8)
        pin('iron',(21.6*w,16*s,-23.6),.88,.86,n=6)
        pin('lamp',(21.9*w,16*s,-23.6),.39,.81,n=6)
    finish()

def arm(s):
    w=hero.size
    a=hero.arms
    part('Shoulder / '+('L' if s<0 else 'R'))
    y=1.7*s
    pin('joint',(0,0,0),7.8,15*w,'Y',n=14)
    loft('iron',[(0,y,-.5,8.6*w,8.*w),(0,0,-16.,6.8*w,6.2*w),(0,0,-23.5,6.4*w,5.7*w)],'Z',14,.79)
    loft('shell',[(0,0,-9,10.*w,8.*w),(0,s*1.2,-4,12.8*w,11.5*w),(-1,s*1.84,2.,13.4*w,11.8*w),(-2,s*1.7,7.,11.2*w,9.8*w),(-3,s*1.2,9.2,7.*w,6.8*w)],'Z',18,.79)
    loft('ridge',[(0,0,-8.2,10.72*w,9.6*w),(0,s*.28,-6.9,11.57*w,10.14*w),(0,s*.8,-5.8,11.84*w,10.9*w)],'Z',16,.73)
    loft('shade',[(.68,0,-20.1,7.*w,6.57*w),(1,s*.2,-14.2,8.46*w,7.6*w),(.6,s*.7,-8.3,9.68*w,8.28*w)],'Z',14,.79)
    for j in range(3):
        z=-18.+j*2.4
        rod('chrome' if j!=1 else 'lamp',(6.9*w,-s*3.,z),(8.23*w,s*4.,z+.5),.41,n=6)
    accel=1. if s==1 else .75
    if a in (1,4,7):
        # Heavy pauldron with an inlaid circular turbine cover.
        fin('ridge',[(-13,2),(-7,9),(4,9.4),(11,5),(13,-4),(5,-9),(-8,-7)],s*11.6*w,4.2,'trim')
        yhub(s*14.2*w,0,5.8,s)
        for j in range(3):
            z=1+j*2.7
            x=10.94*w-j*.73
            rod('flare',(x,-6*s,z),(x,7*s,z+.58),.73,n=6)
    elif a in (2,5):
        # Shingled, featherlike wings.
        for j in range(3):
            y0=s*w*(11.8-1.29*j)
            z=1.2+2.17*j
            fin('ridge' if j==0 else 'flare',[(-18-j*2,z+4+j*1.6),(-1,z+3.3),(9,z-.5),(7,z-4),(-8,z-3)],y0,2.1,'trim')
        rod('lamp',(8.9,-s*4.7,5.1),(6.,s*5.3,6.7),.52,n=7)
    elif a in (0,3):
        yhub(12.*s*w,.2,6.,s)
        for j in range(2):
            z=7.7+1.8*j
            fin('flare' if j==0 else 'ridge',[(-10,z-6),(-8,z+3),(1,z+5*accel),(5,z-.3),(-1,z-4)],s*w*(7.8-2*j),1.56,'trim')
        arc('lamp',(10.51*w,0,.6),6.3,.73,1.28,-79,74,n=13)
    else:
        fin('flare',[(-20,7.7),(-6,12),(10,6),(13,-2),(4,-7),(-9,-9)],s*11.4*w,3.1,'trim')
        for j in range(3):rod('lamp',(6.-4.*j,13.58*s*w,-3.),(4.-4.*j,13.58*s*w,3.6),.53,n=6)
    # The protective cuff overlaps the elbow hinge.
    pin('joint',(0,0,-23.7),5.9,10.4*w,'Y',n=12)
    yhub(s*5.28*w,-23.7,4.39,s,light=False)
    finish()
    part('Vambrace')
    band('joint',[(0,0,5.71*w,5.75*w),(-12,.23,5.2*w,4.7*w),(-22.5,0,4.41*w,4.8*w)],14)
    band('shell',[(-4,.5,7.1*w,6.8*w),(-6,.87,8.5*w,8.24*w),(-15,.46,7.38*w,6.9*w),(-19,.1,5.9*w,5.8*w)],16,.72)
    for k in range(2):
        z=-18.2-2.37*k
        pin('trim' if k==0 else 'iron',(0,0,z),6.48*w-k*.48,1.7,'Z',n=14)
    y1=s*7.8*w
    fin('ridge',[(-7,-3),(-3,1),(5,-2),(6,-6),(2,-19),(-3,-17)],y1,2.34,'trim')
    if a in (0,2,5):
        arc('lamp',(0,s*9.4*w,-9),3.4,.68,.73,-140,171,'Y',n=18)
        pin('trim',(0,s*9.5*w,-9),1.13,1.6,'Y',n=8)
    elif a in (4,7):
        for j in range(2):
            x=1.67-4.*j
            pin('iron',(x,y1,-10.5),1.9,19.,'Z',n=8)
            pin('lamp',(x,y1,-20.1),1.4,1.4,'Z',n=8)
    else:
        for j in range(3):
            z=-4.1-3.23*j
            rod('lamp',(-2.5,s*9.4*w,z),(2.58,s*9.4*w,z-1.7),.57,n=6)
    mask('shade',[(-4.5,-4),(3.6,-5),(4.9,-8),(2.3,-16),(-3.5,-15.7)],8.6*w,1.84,'flare')
    pin('joint',(0,0,-22.74),4.72,4.8,'Z',n=12)
    finish()
    part('Gauntlet')
    band('iron',[(-1,0,4.2*w,4.2*w),(-3.3,0,5.7*w,4.4*w),(-8,0,5.85*w,3.8*w)],12,.7)
    fin('shell',[(-5.5,-2),(4.6,-2),(5.8,-6),(3.9,-9.4),(-4.9,-8.4)],s*3.52*w,2.18,'ridge')
    # Four knuckle joints, two phalanges and an opposing thumb.
    for j in range(4):
        x=(-4.16+2.75*j)*w;l=(5.6,6.2,6.4,5.61)[j]
        bend=.94 if s>0 else .28
        p=(x,s*1.28,-7.33)
        mid=(x,s*(1.5-bend*1.28),-7.-l*.74)
        tip=(x-.33,-s*(.72+2.6*bend),-7.-l*.91)
        rod('joint',p,mid,1.51*w,1.29*w,n=8)
        rod('chrome',mid,tip,1.28*w,.96*w,n=8)
        pin('trim',(x,s*2.82,-8.),1.08,1.6,'Y',n=8)
    tube('joint',[(4.38*w,-s*1.41,-2.),(6.75*w,-s*2.18,-5.6),(6.08*w,-s*4.6,-7.3),(3.9*w,-s*4.78,-9.35)],[1.82,1.89,1.54,1.21])
    pin('trim',(6.27*w,-s*2.4,-5.2),1.55,1.9,'Y',n=8)
    rod('lamp',(-3.3,s*4.92*w,-5.2),(2.7,s*4.92*w,-5.2),.41,n=6)
    finish()

def belt():
    part('Hip chassis')
    w=hero.size
    band('joint',[(3,0,13*w,15*w),(-4,-1,14*w,21.6*w),(-11,-2,12.3*w,19.6*w),(-16,-1,7.4*w,10.8*w)],18,.73)
    band('iron',[(.6,0,15.5*w,18.1*w),(-3,0,16.*w,20.6*w),(-6.4,0,15.9*w,21.1*w)],20,.73)
    for s in sides():
        half('shell',[(4,0),(15,0),(20,-6),(17,-13),(8,-17),(4,-12)],12.41*w,4.9,s,'ridge')
        for k in range(2):
            mask('flare' if k==0 else 'shade',[(s*(9+k*5),-.5),(s*(13+k*5),-1.2),(s*(13+k*5),-7.4),(s*(9+k*5),-6.5)],15.94*w,2.,'trim')
        x=-11 if s>0 else -9
        fin('shade',[(x-6,0),(x+8,0),(x+6,-13),(x-6,-11)],s*19.4*w,6.39,'trim')
    tasset(w)
    dial((16.5*w,0,-4.3),5.9*w,5)
    if hero.arms in (2,6,5):
        # Twin tail plates protect the backs of the legs.
        for s in sides():
            half('flare',[(0,-3),(18,-5),(16,-23),(12,-34),(2,-25)],-17.*w,2.75,s,'trim')
    finish()

def leg(s):
    w=hero.size
    part('Thigh carrier')
    band('iron',[(4,0,9.4*w,8.98*w),(-10,0,10.8*w,9.2*w),(-34,0,7.7*w,6.3*w)],14)
    band('shell',[(-6,0,9.95*w,9.8*w),(-9,0,11.64*w,10.7*w),(-21,1.,10.6*w,9.34*w),
        (-29,.41,8.94*w,7.2*w)],16,.71)
    fin('ridge',[(-7,-11),(5,-5),(9,-11),(6,-25),(2,-31),(-6,-23)],9.67*s*w,3.48,'trim')
    for i in range(3):
        z=-14.-i*3.58
        rod('lamp' if i==0 else 'iron',(-3,s*11.8*w,z),(4.5,s*11.8*w,z+2.8),.71,n=6)
    mask('flare',[(-8,-10),(4,-7),(7,-12),(4,-23),(-3,-26),(-7,-19)],10.84*w,2.87,'ridge')
    pin('joint',(0,0,-31.33),8.33*w,4.,'Z',n=12)
    pin('iron',(0,0,-36.3),6.95*w,7.8,'Z',n=14)
    pin('joint',(0,0,-39.),7.26*w,13.8*w,'Y',n=12)
    yhub(6.89*s*w,-39.,5.74*w,s,light=False)
    finish()
    part('Greave')
    band('shade',[(0,0,5.55*w,6.1*w),(-10,-1.5,9.6*w,7.8*w),(-19,-1.8,8.4*w,7.3*w),(-31,0,6.28*w,5.44*w)],12,.74)
    band('shell',[(-4,.61,9.4*w,7.5*w),(-9.,-.31,11.21*w,9.46*w),(-21,-1.,9.84*w,7.9*w),(-28,-1.,8.2*w,7.05*w)],14,.82)
    mask('ridge',[(-7,-6),(7,-6),(6.34,-13),(3.3,-25),(0,-30),(-4,-25),(-6.9,-13)],8.5*w,3.84,'trim')
    mask('shell',[(-7,2),(-4,7),(4,7),(7,2),(6,-4),(0,-8),(-6,-4)],8.37*w,6.28,'trim')
    rod('lamp',(11.36*w,0,-20.),(11.36*w,0,-10.63),.71,n=6)
    rod('iron',(-8.3,-s*5.4,-4.1),(-6.67,-s*4.39,-29.),2.01,n=8)
    rod('chrome',(-7.14,s*4.,-13.),(-6.3,s*5.,-33.),1.41,n=8)
    pin('trim',(0,0,-29.),7.1*w,1.8,'Z',n=12)
    pin('joint',(0,0,-33.),6.65*w,7.8,'Z',n=12)
    finish()
    part('Magnetic boot')
    band('iron',[(2.,0,7.3*w,7.4*w),(-2.,2.,10.1*w,8.1*w),(-8.1,4.,13.8*w,8.4*w)],16,.61)
    band('joint',[(-7.5,4.,14.*w,8.36*w),(-10.5,4.1,14.15*w,8.21*w)],16,.56)
    shell('shell',[(2,-4,7.4*w,5.),(9,-4,8.1*w,5.45),(16*w,-4.67,7.42*w,3.86),(18*w,-5.18,5.4*w,2.1)],n=14,sq=.66)
    for k in range(4):
        x=3.+k*3.
        rod('trim' if k==0 else 'iron',(x,-5.4,.83-k*.32),(x,5.4,.83-k*.32),.67,n=6)
    yhub(7.39*w*s,-.63,4.17,s,-1.3,light=True)
    finish()

def instrument():
    part(hero.power+' / suspended mechanism')
    w=hero.size
    n=5+(kind%6)
    if hero.arms in (1,4,7):
        pin('iron',(-1.7,0,0),7.7*w,4.6,n=n)
        pin('trim',(.33,0,0),7.4*w,1.7,n=n)
        pin('hollow',(1.38,0,0),6.73*w,1.6,n=18)
    else:
        pearl('glass',(0,0,0),3.4,7.1*w,7.1*w,n=18)
        loop('trim',(1.3,0,0),7.28*w,.81,1.4,n=23)
    arc('lamp',(2.,0,0),8.23*w,.71,1.14,8,156,n=13)
    arc('ridge',(1.7,0,0),8.37*w,1.82,1.8,176,326,n=14)
    for i in range(n):
        a=2*pi*i/n
        u,v=sin(a),cos(a)
        rod('trim' if i%2 else 'flare',(0,u*7*w,v*7*w),(-3.8,u*9.24*w,v*9.24*w),1.2,.59,n=7)
        pin('lamp',(0.,u*8.*w,v*8.*w),.52,2.7,n=6)
    signature('lamp',3.6,0,0,6.9*w,hero.rune)
    finish()

def dais():
    part('Display ring')
    band('iron',[(-59.5,0,28.8,30.1),(-58.4,0,31.6,32.6),(-54.8,0,31.6,32.6),(-51.,0,29.5,30.2)],28,.91)
    band('joint',[(-52.,0,28.,29.),(-49.,0,25.,26.)],30)
    loop('trim',(0,0,-57.),32.58,1.2,.91,'Z',n=48)
    loop('ridge',(0,0,-52.5),31.17,1.24,1.1,'Z',n=48)
    for i in range(12):
        a=3.+i*30.
        arc('lamp' if i%3==kind%3 else 'chrome',(0,0,-54.6),32.21,1.5,.8,a,a+17.,'Z',n=5)
    pin('hollow',(31.51,0,-53.7),4.84,1.48,n=14)
    finish()
    part('Personal weapon pin')
    loop('trim',(-7.08,-4.,3.13),2.18,.61,.73,'Y',n=18)
    pin('shade',(-7.08,-4.,3.13),1.91,.91,'Y',n=18)
    signature('lamp',-4.63,-7.08,3.13,1.94,hero.rune,'Y')
    # Keep the low-profile enamel pin inside the same rail envelope.
    for j,(x,y,z) in enumerate(verts):verts[j]=(-7.09+(x+7.08)*.465,-4.02+(y+4.0)*3.8,3.15+(z-3.13)*.93)
    finish()
    part('Unarmored collar crest')
    mask('shell',[(8.15,17.),(8.85,18.37),(13.26,17.8),(13.51,13.55),(11.13,11.16),(8.43,13.05)],10.3,1.46,'trim')
    signature('lamp',11.4,11.,15.39,1.82,hero.rune)
    for j in range(1+(kind%3)):
        rod('chrome',(11.81,10.1+j*.86,12.8),(11.81,10.1+j*.86,13.8),.25,n=6)
    for j in range(1+(kind%3)):
        a=(-10.5,10.62-j*1.47,9.)
        b=(-10.5,8.17-j*1.47,24+kind%7)
        rod('iron',a,b,.66,n=7)
        pin('lamp',b,.89,1.61,'Z',n=8)
    finish()

def wing(s):
    name=hero.panels
    part(name.title()+' / '+('port' if s<0 else 'starboard'))
    w=hero.size
    pin('joint',(0,0,0),6.41,8.,n=16)
    loop('chrome',(3.96,0,0),5.73,1.32,1.34,n=17)
    rod('iron',(-2,0,0),(-7,s*7,8),3.1,n=12)
    if name=='wheel':
        center=(-4,-s*15.,2.51 if hero.mask=='sun' else 6.6)
        for i,r in enumerate((31.,33.,35.41)):
            arc(('ridge','lamp','trim')[i],center,r,(2.31,1.1,1.52)[i],2.44,s*6,s*125,n=31)
        for j in range(4):
            a=.43+j*.37
            x,y,z=center
            rod('flare',(x,y+s*30.*sin(a),z+30*cos(a)),(x-.4,y+s*39*sin(a),z+39*cos(a)),1.92,.72,n=7)
    elif name=='kiln':
        for j in range(2):
            y=s*(j*11.2+4.68);z=(17.+6*j)*(1. if hero.mask=='smith' else .81)
            rod('iron',(-8,y,-12),(-9,y,z),5.7,4.6,n=12)
            pin('shade',(-8.8,y,z-.73),5.2,3.2,'Z',n=12)
            pin('trim',(-8.8,y,z+.86),4.7,1.7,'Z',n=12)
            pin('lamp',(-8.8,y,z+1.7),2.94,.58,'Z',n=12)
            for k in range(3):pin('flare',(-8.5,y,5.+3*k),5.7,1.16,'Z',n=10)
        half('shell',[(0,-12),(3,17),(19,19),(23,11),(19,-14)],-3.1,5.63,s,'ridge')
        for j in range(3):rod('lamp',(.23,s*8.,2.+j*4),(.23,s*17.,2+j*4),.65,n=7)
    elif name=='fins':
        for j in range(3):
            a=3.+j*5.
            x=-5.23+j*1.4
            peak=(38.2-j*9.14)*(1. if hero.mask=='siren' else .77)
            half('ridge' if j%2==0 else 'flare',[(a,-3.),(a+2.,14.),(a+13.,peak),(a+13.5,12.),(a+9.,-6.)],x,1.94,s,'trim')
            rod('lamp',(x+1.3,s*(a+6.82),8.),(x+1.3,s*(a+12.13),peak-3.4),.51,.13,n=7)
        curve('trim',[(-1,s*2,0),(-1,s*29,13),(-9,s*17,28),(-8,s*18,31)],.89,.3)
    elif name=='prism':
        for j in range(3):
            x,y,z=-6.+j*1.89,s*(9+j*7.6),18.+sin(j*pi/2)*9.-4.*j
            if hero.mask=='beehive':
                pin('shade',(x,y,z),7.72,5.8,n=6)
                pin('ridge',(x+2.92,y,z),6.67,1.7,n=6)
                pin('lamp',(x+3.89,y,z),4.41,1.1,n=6)
            else:
                half('ridge' if j%2 else 'flare',[(abs(y)-5.2,z-1.),(abs(y)+4.7,z+13.64-j),(abs(y)+7.2,z+4.3),(abs(y)+2.,z-11.)],x,3.11,s,'trim')
                rod('lamp',(x+1.87,y,z-6.1),(x+1.87,y+s*4.6,z+10.),.73,.16,n=6)
            rod('trim',(-6,s*7.,1.),(x,y,z),1.61,1.13,n=7)
    elif name=='pressure':
        y=s*9.2
        pearl('flare',(-11,y,3.),8.61,8.61,24.,n=16,k=10)
        for j in (-1,1):
            pin('joint',(-11,y,3.+j*8.),9.6,4.6,'Z')
            pin('trim',(-11,y,3.+j*8.),9.8,1.3,'Z')
        pin('chrome',(-11,y,25.),5.,6.,'Z')
        arc('trim',(-11,y,28.),6.3,1.52,2.46,-90,90,n=12)
        curve('joint',[(-11,s*12.,19.),(-9,s*34.,25.),(-6,s*28.,-5.),(-3,s*4.,-9.)],2.23,1.73)
        curve('lamp',[(-10,s*12.,21.),(-8,s*34.,27.),(-5,s*30.,-3.),(-1,s*6.,-7.)],.44,.39)
    elif name=='feather':
        count=5 if hero.mask!='beak' else 4
        for j in range(count):
            x=-8.+1.6*j
            reach=(38.5-j*2.)*(1. if hero.mask=='angel' else .89)
            peak=(39.-j*11.36)*(1. if hero.mask!='beak' else .84)
            half('ridge' if j%2==0 else 'flare',[(3,-6.),(6,9.),(reach-6.,peak-1.),(reach,peak+1.),(reach-7.1,peak-11.),(19.,-2.-j*2.)],x,2.48,s,'trim')
            rod('lamp',(x+1.91,12*s,1.-j*.79),(x+1.91,(reach-4.1)*s,peak-2.1),.64,.11,n=7)
        rod('trim',(-2,0,0),(-5,s*13.,8.),2.,n=10)
    elif name=='blades':
        for j in range(2+int(hero.mask=='queen')):
            x=-7.81+2.*j;y=s*(9.+j*7.)
            z=(40.-j*7.)*(1. if hero.mask!='jackal' else .87)
            y2=y+s*(8.+3.*j)
            rod('iron',(-7,s*4.,-4.),(x,y,z*.42),2.,n=9)
            half('shell' if j!=1 else 'flare',[(abs(y)-4.,z*.27),(abs(y2)-5.3,z-3.4),(abs(y2),z),(abs(y2)-1.,z*.46),(abs(y)+3.,2.)],x,2.61,s,'trim')
            rod('lamp',(x+1.48,y,7.),(x+1.48,y2-.84*s,z-1.61),.88,.2,n=6)
    elif name=='rifle':
        ys=s*12.3
        if s<0 or hero.mask=='scope':
            top=35.+(3 if hero.mask=='veteran' else 0)
            rod('iron',(-6,s*4.,-11.),(-9,ys,top),4.73,2.84,n=10)
            for j in range(3):pin('trim',(-8.8,ys,top-2.4*j),3.62,1.1,'Z',n=10)
            pin('lamp',(-8.9,ys,top+.68),2.74,.8,'Z',n=10)
            fin('ridge',[(-11,-6),(-13,16),(-6,22),(-4,19),(-3,-12)],ys,9.1,'chrome')
        else:
            for j in range(3):
                y=s*(6.+j*5.)
                rod('chrome',(-6,0,0),(-8,y,31.-j*5.),1.48,.68,n=8)
                pin('lamp',(-8,y,31.-j*5.),1.4,3.,'Z',n=8)
            half('ridge',[(1,-9),(3,11),(16,14),(22,4),(16,-9)],-4.,8.4,s,'trim')
    elif name=='shell':
        x,y,z=-7.,s*12.,13.4
        pin('shade',(x,y,z),12.,5.7,n=22)
        for j in range(3):
            arc(('trim','ridge','lamp')[j],(x+3.73,y,z),12.3-j*3.46,(1.71,2.41,1.58)[j],2.71,0,290+20.*j,n=31)
        for i in range(3):
            curve('flare',[(-7,y,10.),(-8,s*(15.+9.*i),6.),(-3,s*34.,-19.),(-14,s*(22.+i*2.),-28.+i*3.)],1.54,.34)
    elif name=='fork':
        y=12*s
        for j in range(2):
            q=y+j*s*7.5
            rod('chrome',(-6,0,0),(-6,q,6.),2.3,n=8)
            rod('ridge',(-6,q,4.),(-6,q,34.-j*4.),3.1,1.57,n=7)
            rod('lamp',(-3.35,q,5.),(-4.36,q,35.-j*4.),.82,.53,n=7)
        for j in range(3):rod('flare',(-6,y,10.+j*6.),(-6,y+7.5*s,13.+j*6.),1.,n=6)
    elif name=='jet':
        pin('joint',(-4,9*s,0),8.76,28.,'Z')
        pin('flare',(-4,9*s,-8.),9.47,7.,'Z')
        pin('lamp',(-4,9*s,-14.61),7.47,1.57,'Z')
        half('ridge',[(2,-9),(3,11),(19,31),(22,13),(17,-4)],-.41,5.,s,'trim')
        for j in range(3):rod('lamp',(2.84,s*9.,8.+j*3.),(2.84,s*17.,7.+j*3.),.56,n=7)
    else:raise AssertionError(name)
    finish()

def lens(y,z,x,r,iris='lamp',pupil=True):
    pin('hollow',(x,y,z),r*1.22,r*.76,n=18)
    loop('trim',(x+.44*r,y,z),r, .21*r,.22*r,n=18)
    pin(iris,(x+.46*r,y,z),r*.8,r*.41,end=.66*r,n=16)
    if pupil:pin('hollow',(x+.72*r,y,z),.37*r,.34*r,n=12)
    pin('star',(x+.92*r,y-.18*r,z+.22*r),r*.157,.21*r,n=8)

def wrap(c,lo,hi,x,radius,extent=.98,angle=0,n=22):
    # A double wall lens with a softly bevelled outer edge.
    old=None
    for i in range(n+1):
        a=extent*(2*i/n-1)
        u=sin(a);v=cos(a)
        y=radius*u
        a0=lo+2.25*u*u+y*angle
        a1=hi-.8*u*u+y*angle
        q=[(x+radius*(v-1)+dx*v,y+dx*u,z) for dx,z in [
          (-.6,a0+.15),(-.15,a0),(.16,a0+.33),(.16,a1-.33),(-.15,a1),(-.6,a1-.15)]]
        here=layer(q)
        if old is not None:close(old,here,c)
        else:face(c,*here)
        old=here
    face(c,*here)

def pod(s,tall=False):
    x=-2.31;y=s*13.83
    yhub(y,15.13,6.47,s,x)
    fin('shell',[(-11,9),(-8,24),(-2,25),(3.1,22),(5,10),(1,6)],s*12.43,3.7,'trim')
    if tall:
        rod('iron',(-3,s*15.7,17),(-8,s*17.9,31.),1.36,.64,n=7)
        pin('lamp',(-8,s*17.9,31.17),.87,1.41,'Z',n=8)

def chute(s,shape):
    # Hair packets follow the crest. A helmet shell protects the rear.
    if shape in ('braid','racer','lotus'):
        for j in range(3 if shape=='braid' else 2):
            y0=s*(9.45+j*2.09)
            for k in range(8):
                a=k/7.
                x=-6.-8.*a+1.42*sin(k*1.67+j)
                y=y0+2.6*s*sin(a*pi)-1.72*cos(k*1.58)
                z=23.-19.2*a
                pearl('hair' if k%2 else 'lock',(x,y,z),2.9-.89*a,2.64-.6*a,2.92,n=9,k=4)
                if k in (2,6):pin('trim',(x,y,z),2.83-.52*a,1.18,'Z',n=9)
    elif shape in ('ice','sun','flare'):
        for j in range(3):
            curve('hair' if j%2==0 else 'lock',[(7,s*(5.3+j*2.8),26.),(8,s*(13.4+j*1.7),29.),(-10,s*(11.+j*2.14),15.),(-9.,s*(12.3+j*1.72),3.+2.*j)],2.48,1.21)
    else:
        for j in range(3):
            curve('hair' if j!=1 else 'lock',[(4.,s*(6.4+j*1.27),24.),(10.,s*(8.+j*1.6),28.),(7.,s*(12.4+j),22.),(3.,s*(12.+j),11.)],1.64,.64)

def face_human(shape):
    male=shape in ('mechanic','diver','veteran')
    broad=1.065 if male else .97
    # Mandible, mouth plane, cheekbones and crown share an unbroken surface.
    loft('skin',[(x,0,z,rx,ry*broad) for z,x,rx,ry in [
      (3.41,6.18,5.92,5.21),(4.26,5.38,8.06,7.3),(6.21,3.92,9.93,9.18),
      (8.94,2.48,11.34,10.49),(12.33,1.47,12.91,12.07),(14.63,1.,13.31,12.36),
      (18.6,.31,14.14,12.78),(22.23,-.28,14.41,12.96),(25.7,-.67,13.39,12.63),
      (29.13,-1.46,10.19,9.51),(30.27,-2.43,6.18,6.91)]],'Z',32,.89)
    # Rear pressure shell and visor pivots.
    shell('shade',[(-18.,17,6.8,7.31),(-16.6,16.9,10.32,11.72),(-11.2,18.,13.8,13.77),(-6.8,18.,15.,13.95),(-3.,18.,13.85,12.32)],n=24,sq=.92)
    pin('iron',(-17.7,0.,17),6.68,2.34,n=16)
    for s in sides():
        pod(s,tall=shape in ('mechanic','diver','racer') and s<0)
        # Cheek signal tabs below the outer corner of the visor.
        half('shade',[(10.,9.),(12.,14.),(13.2,14.6),(13.,8.1),(9.1,5.38)],9.28,2.7,s,'trim')
        rod('lamp',(11.3,s*10.,9.8),(11.,s*11.83,12.18),.31,n=6)
        chute(s,shape)
    # Nose with a narrow bevel and flared nostrils.
    loft('nose',[(14.2,0,16.8,.5,.91),(14.33,0,13.41,1.12,1.09),
        (14.77,0,11.38,1.59,1.51),(14.42,0,10.53,1.42,1.46)],'Z',12,.89)
    for s in sides():
        pearl('skin',(14.3,s*1.29,11.1),1.08,.98,.72,n=10,k=4)
        pearl('line',(14.87,s*1.17,10.69),.56,.42,.27,n=8,k=3)
        # A dark curved eyelid surrounds a narrow warm eye. Exposed under
        # targeting goggles on the pilots without a full pressure lens.
        pearl('line',(13.68,s*5.03,15.93),.82,3.01,1.52,n=14,k=6)
        pearl('ivory',(14.03,s*5.,15.83),.78,2.71,1.12,n=14,k=6)
        pearl('iris',(14.74,s*4.89,15.79),.31,1.11,1.13,n=12,k=5)
        pearl('hollow',(14.99,s*4.89,15.82),.23,.61,.83,n=10,k=5)
        pearl('ivory',(15.28,s*4.63,16.21),.21,.23,.24,n=8,k=4)
        curve('hair',[(14.38,s*2.61,16.24),(15.21,s*3.51,17.38),(14.61,s*6.41,17.41),(13.56,s*8.17,16.08)],.37,.19)
        curve('hair',[(14.57,s*2.43,18.25),(14.71,s*4.13,18.94),(14.31,s*6.41,19.38),(12.1,s*8.78,18.31)],.63 if male else .46,.23)
        if shape in ('sun','lotus','ice'):
            for y,z in [(7.4,12.77),(6.7,12.25),(8.1,12.01),(8.63,12.68),(5.9,12.9)]:
                x=14.74-.043*y*y
                pearl('line',(x,s*y,z),.28,.31,.26,n=6,k=3)
        if shape in ('mechanic','diver','veteran'):
            curve('hair',[(13.57,s*1.18,4.61),(14.3,s*5.,3.8),(10.6,s*10.,6.87),(5.18,s*12.71,13.41)],1.48,1.12)
            curve('lock',[(14.46,s*.71,5.04),(14.31,s*4.3,4.6),(10.46,s*10.,8.14),(7.39,s*11.61,11.43)],.68,.53)
            curve('hair',[(14.22,s*.43,9.46),(14.92,s*2.29,10.01),(13.71,s*4.15,9.66),(13.37,s*5.22,7.63)],.83,.52)
    # Slightly raised mouth. The opaque seal beneath gives it depth.
    curve('blush',[(13.62,-3.88,8.12),(14.58,-2.19,7.23),(14.28,2.,7.56),(13.81,3.82,8.34)],.46,.29)
    curve('line',[(13.67,-3.83,8.25),(14.82,-2.31,8.32),(14.54,2.11,8.08),(13.71,3.91,8.41)],.23,.18)
    if male:pearl('hair',(11.72,0,4.21),2.88,5.,1.99,n=14,k=6)
    # A ring of swept locks with differently parted and tapered hairlines.
    if shape in ('braid','lotus','racer'):
        count=10 if shape=='braid' else 8
        for k in range(count):
            s=2*k/(count-1)-1.
            curve('lock' if k%3==1 else 'hair',[(13.-4.4*s*s,10.*s,22.+3.*abs(s)),(14.,14.*s,30.-2.*s*s),(-4.,18.*s,36.2),(-14.,11.*s,24.-5.*s*s)],2.64,2.1)
        if shape=='lotus':
            pearl('hair',(-12.,0,29.),8.31,9.17,7.19,n=18,k=8)
            loop('trim',(-11.83,0,28.4),8.97,1.13,1.73,'Z',n=24)
        if shape=='racer':
            mask('flare',[(-12.61,22.),(-8.,25.),(8.,25.),(12.61,22.),(8.91,20.),(-8.91,20.)],10.7,3.8,'trim')
            wrap('flare',20.7,24.5,15.07,15.1,1.21)
    else:
        for k in range(9):
            t=(k-4)/4.
            x=14.24-4.88*t*t
            z=22.74+3.31*t*t+(3. if shape=='veteran' else 0.)
            sweep=4. if shape in ('sun','ice') else -3.
            curve('hair' if k%3 else 'lock',[(x,t*10.,z),(17.-5.*t*t,t*12.+sweep,29.4),(-4.,t*16.+sweep,35.6-1.17*t*t),(-11.,t*12.,25.-4.*t*t)],2.77,2.14)
    if shape in ('diver','sun','flare','ice','mechanic'):
        # Sealed, deeply curved flight visor and a narrow optical readout.
        wrap('trim',12.05,21.22,16.18,16.12,1.25,.011)
        wrap('glass',12.66,20.57,16.61,16.11,1.22,.011)
        wrap('lamp',15.36,16.61,16.87,16.21,1.,.017)
        for j in range(3):
            y=7.3+j*1.24
            rod('lamp',(17.48-y*y*.032,-y,17.34),(17.46-y*y*.032,-y,18.99),.24,n=6)
        if shape=='mechanic':
            lens(5.,16.38,16.32,4.57,iris='lamp')
            pin('trim',(-1,13.41,15.),5.48,7.4,'Y',n=15)
        if shape=='diver':
            arc('chrome',(1.7,0.,16.),17.36,2.63,7.,-92,92,n=29)
            for s in sides():
                pin('iron',(10.37,s*10.86,6.11),3.84,5.64,n=14)
                pin('trim',(13.57,s*10.86,6.11),3.4,1.28,n=14)
                for n in range(3):rod('hollow',(14.21,s*9.02,4.86+n*1.27),(14.21,s*12.74,4.86+n*1.27),.36,n=6)
        if shape=='ice':
            for s in sides():fin('ridge',[(-13,24),(-6,35),(6,28),(4,25)],s*10.92,1.75,'trim')
        if shape=='flare':
            for s in sides():
                rod('flare',(1.,s*15.,18.),(-10.,s*18.,32.),2.34,.17,n=7)
    elif shape=='veteran':
        lens(-5.,16.31,15.26,4.01,'lamp')
        rod('iron',(15.32,-8.21,17.74),(4.48,-15.48,18.38),1.01,n=7)
        rod('line',(13.61,7.92,14.91),(12.72,8.29,11.17),.26,n=6)
    elif shape=='braid':
        arc('trim',(1.,0.,17.),15.47,1.53,5.,-72,72,n=27)
        wrap('glass',19.97,22.74,15.03,15.2,.96)
        wrap('lamp',20.51,21.62,15.31,15.2,.83)
    elif shape=='lotus':
        for s in sides():half('trim',[(0,22),(8,26),(11,25),(8,22),(0,20)],13.,2.,s,'ridge')
        lens(0.,23.61,14.78,1.91,pupil=False)
    elif shape=='racer':
        for s in sides():arc('trim',(14.,s*5.2,16.08),3.7,.67,.96,-168,160,n=18)
        rod('chrome',(14.52,-1.62,16.9),(14.52,1.62,16.9),.5,n=6)
    # Boom mic and amber transmitter, bolted to the helmet shell.
    if shape in ('sun','racer','veteran','braid'):
        curve('joint',[(1.,14.,12.),(6.42,17.,4.42),(13.41,10.,5.2),(16.,6.2,6.81)],.8,.67)
        pin('iron',(16.,5.1,6.83),1.37,4.2,'Y',n=9)
        pin('lamp',(16.24,4.7,6.84),.71,4.62,'Y',n=8)

def face_robot(shape):
    heavy=shape in ('bull','smith','mole','dredge')
    w=1.04 if heavy else .95
    # Armored synthetic skull with a sealed jaw and exposed cheek rails.
    band('shade',[(2.,1.,7.8,7.43*w),(6.2,1.,12.84,11.83*w),(12.6,-.47,15.12,13.6*w),
          (21.,-1.2,15.72,14.77*w),(27.7,-2.1,12.76,12.38*w),(29.91,-2.71,8.47,8.91*w)],22,.74)
    band('shell',[(19.01,-2.34,15.93,15.*w),(24.53,-2.11,16.18,15.27*w),
         (28.61,-2.38,13.6,12.72*w),(31.42,-3.8,8.71,8.84*w)],22,.79)
    for s in sides():
        pod(s,tall=shape in ('beehive','scope','angel') and s>0)
        rod('chrome',(1,s*12.,19.),(7.61,s*9.3,4.2),1.09,n=8)
        rod('iron',(-3,s*12.2,16.),(4.24,s*8.1,2.73),1.44,n=8)
        half('shell',[(6,6),(10,4),(13.8,9.6),(13.53,15.7),(9.8,17.)],10.8,4.31,s,'ridge')
        pin('trim',(12.96,s*10.74,11.2),1.06,1.48,n=7)
    if shape in ('smith','bull'):
        # A furnace throat on the smith. The bull wears cheek tusks.
        wrap('trim',12.7,22.91,15.76,16.41,1.17)
        wrap('hollow',13.48,22.18,16.27,16.32,1.13)
        for s in sides():
            half('lamp',[(1.72,17.04),(10.13,19.67),(8.74,16.31),(3.08,15.06)],16.87,1.23,s)
            half('ridge',[(1.,18.87),(3.61,23.31),(11.,26.),(14.08,20.),(11.,20.),(3.49,18.7)],14.12,3.52,s,'trim')
            if shape=='smith':
                tube('trim',[(-2.,s*13.9,23.),(3.,s*17.,24.6),(6.,s*20.,29.62),(9.,s*17.9,35.)],[3.68,3.41,2.14,.19],n=11)
                fin('ridge',[(-6,20),(-2,28),(8,28),(4,21)],s*14.8,3.23,'chrome')
            else:
                tube('ivory',[(1.,s*14.,19.),(5.1,s*18.,18.91),(11.,s*22.,21.),(16.,s*21.,25.4),(17.4,s*18.4,31.)],[4.71,4.29,3.88,2.19,.18],n=13)
                tube('trim',[(12.,s*8.4,6.),(17.2,s*8.74,6.91),(20.,s*7.5,11.21)],[2.8,2.13,.14],n=10)
        mask('iron',[(-8.,12.77),(-5.71,15.),(5.71,15.),(8.,12.77),(7.6,4.61),(0,1.92),(-7.6,4.61)],14.,4.41,'trim')
        if shape=='smith':
            for j in range(-3,4):
                y=1.71*j
                rod('hollow',(16.91,y,5.41+.27*abs(j)),(16.91,y,12.67),.79,n=7)
                rod('lamp',(17.49,y,6.+.27*abs(j)),(17.49,y,11.87),.36,n=6)
            fin('flare',[(-18,27),(-12,34),(3,36),(10,29),(4,28)],0,4.72,'trim')
        else:
            for s in sides():pin('hollow',(17.74,s*3.32,10.02),1.48,2.41,n=9)
            arc('trim',(18.38,0,6.77),3.68,1.08,1.02,29.,331.,n=22)
            mask('ridge',[(-4.18,27.),(0,33.),(4.18,27.),(2.26,17.),(0,14.),(-2.26,17.)],14.76,4.41,'trim')
    elif shape=='beehive':
        pin('trim',(9.1,0.,16.32),14.74,8.27,n=6)
        pin('iron',(13.8,0.,16.32),13.52,3.18,n=6)
        for i in range(7):
            a=i*pi/3.
            r=0 if i==0 else 7.71
            y,z=r*sin(a),16.32+r*cos(a)
            pin('hollow',(15.82,y,z),4.27,2.47,n=6)
            pin('ridge' if i else 'trim',(17.18,y,z),3.81,1.42,n=6)
            pin('lamp',(18.18,y,z),2.77,1.27,n=6)
            if i==0:pin('star',(18.94,y,z),1.42,.93,n=6)
        for s in sides():
            fin('ridge',[(-14,23),(-10,33),(-4,34),(4,25),(0,20)],12*s,4.,'trim')
    elif shape=='jackal':
        # Elevated ears, split jaws and a slotted snout.
        for s in sides():
            half('shell',[(5.,23.),(7.,31.),(15.6,38.21),(16.1,25.),(13.8,21.)],-3.,5.8,s,'trim')
            half('flare',[(8.,25.),(14.11,35.),(14.1,25.)],.7,1.6,s,'ridge')
            half('ridge',[(1.,15.),(1.9,22.),(10.1,28.),(13.7,24.),(10.,19.)],12.38,5.8,s,'chrome')
            half('hollow',[(1.,16.),(10.,20.),(11.32,17.),(3.81,12.)],14.42,2.28,s)
            half('lamp',[(2.6,16.),(10.61,18.92),(7.71,15.6),(3.6,14.34)],15.77,1.63,s)
            tube('trim',[(12.,s*7.,9.),(17.8,s*6.,8.81),(20.,s*4.6,3.87)],[1.87,1.41,.11],n=8)
        shell('iron',[(8,10.,9.34,7.31),(14,10.13,8.01,6.48),(20.,9.42,6.13,4.1),(22.,9.71,4.8,3.41)],n=15)
        pin('hollow',(21.42,0,11.43),3.13,2.92,n=6)
        for s in sides():
            rod('lamp',(17.11,s*5.94,8.1),(22.11,s*3.92,7.23),.44,n=6)
    elif shape=='shogun':
        # Lacquered fan, keeper knot and the swept fins of a ceremonial hat.
        wrap('hollow',12.,22.,15.61,16.21,1.08)
        for s in sides():
            half('lamp',[(1.11,16.),(10.32,19.),(8.72,15.92),(3.,14.29)],15.9,1.31,s)
            half('flare',[(3.,15.),(11.,12.),(12.,6.),(7.3,2.),(2.,4.)],13.,4.,s,'trim')
            for j in range(3):
                z=4.1+j*4.3
                fin('shell',[(-17,z+6.),(4,z+7.),(8.,z),(-10.,z-2.01)],s*(15.94-j*.94),2.93,'trim')
            tube('trim',[(15.21,s*1.42,21.),(15.88,s*7.71,23.),(14.2,s*14.7,28.1),(13.28,s*19.1,35.)],[1.86,2.39,1.46,.12],n=9)
        band('shell',[(21.,-2.,19.,18.),(22.,-2.,20.,18.71),(25.61,-2.,15.,15.),(31.61,-2.,9.,8.)],24,.91)
        lens(0.,23.41,17.6,2.62,pupil=False)
        for i in range(3):
            rod('iron',(14.6,-6.14,7.6+i*1.9),(14.6,6.14,7.6+i*1.9),.61,n=6)
    elif shape in ('beak','angel'):
        winged=shape=='angel'
        for s in sides():
            half('ridge',[(0.,14.),(8.31,12.),(13.,18.),(12.,24.),(2.,28.)],13.21,4.36,s,'trim')
            half('hollow',[(2.,17.34),(10.,21.17),(10.4,17.12),(3.,14.61)],15.41,1.34,s)
            half('lamp',[(3.,17.25),(9.83,20.08),(8.18,17.41),(3.,15.92)],16.36,1.,s)
            for j in range(3):
                fin('flare' if j==1 else 'ridge',[(-18.-j*2,29.-j*4.1),(6.,22.-j*3.1),(3.,17.-j*3.81),(-12.,20.-j*4.)],s*(13.41+j*1.13),1.87,'trim')
        if winged:
            mask('ivory',[(-6.,14.),(0.,11.),(6.,14.),(5.6,8.),(0.,2.),(-5.6,8.)],13.71,4.81,'trim')
            rod('lamp',(17.12,0.,6.51),(17.12,0.,14.12),.48,n=7)
            loop('trim',(-10.,0.,21.),17.1,1.67,1.48,n=36)
            arc('lamp',(-8.74,0.,21.),17.02,.86,.67,-94.,94.,n=24)
        else:
            shell('trim',[(11.,11.,7.62,6.34),(16.,10.,5.7,5.1),(22.,7.41,2.81,2.63),(27.,4.67,.41,.37)],n=12,sq=.76)
            mask('ridge',[(-2.,27.),(0.,33.),(2.,27.),(0.,15.)],16.2,2.7,'trim')
    elif shape=='dredge':
        pin('trim',(10.,0,15.42),14.7,11.4,n=22)
        pearl('glass',(15.61,0,15.42),4.37,13.41,13.41,n=22,k=9)
        for i in range(8):
            a=i*pi/4.
            pin('iron',(16.1,14.*sin(a),15.42+14.*cos(a)),1.07,2.14,n=7)
        for z in (10.,15.,20.):rod('chrome',(19.8,-12.1,z),(19.8,12.1,z),.71,n=7)
        for s in sides():pin('lamp',(19.91,s*5.1,17.4),2.,1.01,n=16)
        arc('trim',(0,0,17.),17.4,2.36,5.74,-94.,94.,n=24)
    elif shape=='mole':
        pin('joint',(10.3,0.,15.),13.11,10.,n=10)
        for s in sides():
            lens(s*6.3,17.62,15.6,5.82)
            pin('trim',(14.,s*9.36,8.38),3.92,5.2,n=8)
            pin('iron',(16.6,s*9.36,8.38),2.71,2.44,n=8)
        shell('chrome',[(11.,9.8,6.62,6.16),(16.,9.6,5.86,5.01),(21.,9.3,2.93,2.46),(25.,8.8,.51,.46)],n=10,sq=.84)
        for j in range(3):loop('trim',(17.+2.*j,0,9.5),5.01-j,.79,.89,n=16)
        band('ridge',[(22.,-1.,18.5,17.),(23.,-1.,20.,17.68),(24.,-1.,18.41,16.),(31.,-2.,8.,7.)],22,.77)
        lens(0.,26.1,16.,3.63,pupil=False)
    elif shape=='scope':
        # One long range optic and a short depth sensor.
        pin('iron',(12.,0.,18.42),12.94,10.,n=8)
        lens(-3.87,18.62,16.87,7.31)
        lens(8.,19.17,15.34,2.93,pupil=False)
        lens(7.,12.31,15.74,1.9,pupil=False)
        mask('shell',[(-10.,9.),(9.,9.),(6.,4.),(0.,1.4),(-7.,4.)],13.21,4.91,'trim')
        for j in range(-2,3):
            pin('hollow',(16.2,2.08*j,6.37),.93,1.31,n=7)
        for s in sides():
            fin('flare',[(-15.,27.),(-8.,34.),(0.,33.),(7.,27.),(-1.,24.)],11.4*s,2.8,'trim')
    else:raise AssertionError(shape)

def face_alien(shape):
    # Broad forehead and high cheekbones for the reef and sky species.
    band('skin',[(2.4,3.6,5.1,5.44),(4.31,4.87,7.38,7.18),(10.,2.16,11.38,10.83),
        (16.,.38,14.31,13.96),(22.,-1.8,15.91,15.17),(28.,-3.16,12.31,12.91),(31.1,-5.,7.76,7.21)],28,.94)
    shell('hair',[(-18.,17.,5.1,6.21),(-14.,17.,10.4,11.1),(-8.,18.,13.4,13.3),(-3.,18.,11.,12.)],n=18)
    for s in sides():
        # Almond shaped eyes, dark irises read clearly at deck scale.
        pearl('line',(12.,s*6.73,16.),3.91,5.14,4.57,n=16,k=8)
        pearl('hollow',(13.,s*6.81,16.),3.53,4.67,4.09,n=16,k=8)
        pearl('lamp',(15.3,s*6.71,16.),1.73,3.31,2.81,n=16,k=6)
        rp=.71 if shape in ('gecko','falcon') else 1.46
        pearl('hollow',(16.96,s*6.6,16.),.68,rp,2.08,n=12,k=6)
        pearl('star',(17.63,s*6.61-.71,16.83),.34,.48,.51,n=8,k=4)
        curve('hair',[(14.1,s*2.11,17.2),(17.6,s*4.6,21.1),(13.,s*10.,20.6),(10.4,s*13.,18.02)],1.18,.39)
        half('trim',[(10.3,9.),(13.31,16.),(14.92,18.),(14.46,8.),(9.,5.)],8.7,2.37,s,'shell')
        yhub(s*13.,13.61,4.97,s,x=-1.38)
        for j in range(3):
            y=s*(4.41+1.98*j)
            x=13.51-.029*y*y
            pearl('lamp',(x,y,11.38-.51*j),.44,.49,.47,n=7,k=3)
    if shape in ('siren','crystal','nautilus','queen'):
        pearl('nose',(13.67,0.,12.),1.13,1.27,1.51,n=12,k=5)
        curve('blush',[(12.57,-3.17,8.44),(14.48,-1.28,7.16),(14.12,1.84,7.46),(12.38,3.42,8.44)],.52,.31)
        curve('line',[(12.71,-3.31,8.63),(14.4,-1.21,8.16),(14.42,1.42,8.17),(12.78,3.37,8.68)],.29,.23)
    if shape=='siren':
        for s in sides():
            for j in range(3):
                curve('lock' if j%2 else 'hair',[(3.,s*(8.+2*j),27.),(-4.,s*(20.+j),29.+j*2.),(-19.,s*(18.+j),11.),(-14.,s*(12.+j),-.1+j)],2.77,1.13)
                fin('flare' if j%2 else 'ridge',[(-20.,21.+j*4.),(-15.,20.+j*4.),(2.61,16.+j*4.),(-10.,13.+j*4.)],s*(14.26+.91*j),1.72,'trim')
            tube('ridge',[(10.,s*5.,21.),(6.71,s*11.,26.),(1.,s*5.,33.),(-11.,s*5.,36.61)],[3.4,3.6,2.16,.18],n=10)
        fin('flare',[(-16.,34.),(-3.,36.),(6.,33.),(11.,25.),(5.,25.),(-4.,31.)],0,5.7,'trim')
        lens(0.,22.03,13.78,2.34,pupil=False)
    elif shape=='falcon':
        shell('trim',[(10.,11.,6.,5.),(16.,11.44,5.74,5.28),(21.,9.11,3.57,3.77),(23.1,5.8,1.73,2.1),(22.8,3.21,.43,.41)],n=14,sq=.82)
        for s in sides():
            for j in range(4):
                fin('ridge' if j%2 else 'flare',[(-20.-j,32.-j*2.41),(-13.,32.5-j*2.65),(9.2,21.-j*3.41),(7.4,18.-j*3.61),(-11.,24.-j*3.02)],s*(11.+j*1.76),2.61,'trim')
            rod('line',(16.3,s*4.71,9.1),(21.14,s*2.61,6.53),.41,n=7)
        for j in range(-2,3):
            fin('hair' if j%2 else 'ridge',[(-22.,35.-abs(j)*2.),(-8.,35.6),(10.,26.),(7.,23.),(-8.,30.)],j*4.,2.74,'trim')
    elif shape=='nautilus':
        for s in sides():
            y=14.7*s
            pin('hair',(-1.,y,20.),10.14,5.62,'Y',n=20)
            # Smooth curled cones form a chambered mantle on each temple.
            path=[];rad=[]
            for j in range(34):
                a=2*pi*j/18
                r=12.8-11.1*j/33
                path.append((-2.+r*sin(a),y+2.21*s,20.+r*cos(a)))
                rad.append(2.61-1.38*j/33)
            tube('nose',path,rad,n=9)
            for j in range(1,32,3):
                x,y0,z=path[j]
                pin('trim',(x,y0+s*rad[j],z),.72,1.64,'Y',n=8)
            curve('skin',[(-4.,s*9.,25.),(9.,s*15.,33.),(6.41,s*5.,38.),(-11.,s*11.,33.)],3.36,.42)
        arc('trim',(0,0,18.),14.07,1.6,4.39,-85.,85.,n=23)
    elif shape in ('crystal','queen'):
        crystal=shape=='crystal'
        for j in range(-3,4):
            x=10.1-abs(j)*2.1
            y=4.57*j
            hi=37.-abs(j)*2.81 if crystal else 34.6+2.43*(j%2)
            mask('flare' if j%2 else 'ridge',[(y-3.52,24.),(y-.81,hi-3.),(y*1.19,hi),(y+3.07,25.),(y,20.8)],x,4.64,'trim')
            rod('lamp',(x+2.84,y,24.),(x+2.31,y*1.09,hi-2.94),.54,.19,n=6)
        for s in sides():
            half('trim',[(0,22.),(5.66,26.),(11.,23.),(13.,20.),(5.46,21.),(0,19.)],12.57,2.86,s,'ridge')
            for j in range(3):
                curve('hair' if j%2 else 'lock',[(-3.,s*11.,26.),(2.,s*(17.+j),19.),(-14.,s*(14.+j),13.),(-8.,s*(15.+j),2.4+j*1.9)],2.74,1.26)
            if crystal:
                half('ridge',[(12.,15.),(19.,24.),(18.,13.),(13.,7.)],4.,3.1,s,'trim')
                rod('lamp',(6.,s*13.,11.),(6.,s*18.,21.),.6,.2,n=6)
            else:
                curve('trim',[(8.,s*10.,19.),(21.,s*24.,27.),(6.,s*20.,-1.),(2.,s*14.,8.)],1.12,.57)
                pearl('lamp',(10.,s*16.,7.2),1.56,1.54,2.68,n=10,k=6)
        lens(0.,22.24,14.61,2.37,pupil=False)
    elif shape=='gecko':
        shell('skin',[(7.,10.1,8.,6.2),(13.,9.93,9.04,5.62),(18.,9.01,7.64,4.18),(21.,8.7,5.26,2.91)],n=18,sq=.87)
        for s in sides():
            rod('line',(12.,s*9.12,8.43),(21.27,s*4.67,7.72),.43,n=7)
            pin('line',(20.82,s*3.74,10.11),.88,1.1,n=8)
            for j in range(3):
                x=13.6+j*2.63
                y=s*(8.1-j*1.29)
                rod('ivory',(x,y,8.66),(x+.62,y,6.11+j*.34),.84,.16,n=7)
            for j in range(4):
                rod('ridge',(-3.,s*10.13,22.-j*3.),(-16.,s*(20.-j*.82),25.-j*2.74),2.3,.14,n=8)
        for j in range(6):
            x=9.34-j*4.73
            z=24.7+5.11*sin(j*.6)
            fin('flare' if j%2 else 'trim',[(x,z-3.),(x+3.,z),(x-2.,z+7.),(x-4.,z-1.)],0,4.31,'trim')
    elif shape=='squid':
        pearl('skin',(-6.2,0.,23.),11.92,14.38,12.61,n=21,k=10)
        for s in sides():
            for j in range(4):
                path=[(11.,s*(1.7+1.77*j),10.),(19.,s*(3.1+2.5*j),7.71),(18.-1.2*j,s*(7.+1.9*j),-4.),(7.-1.74*j,s*(8.+1.52*j),2.37)]
                curve('nose' if j%2 else 'skin',path,2.48,.71)
                pin('trim',(14.97-j*.41,s*(4.7+2.04*j),5.4),2.48,1.61,'Z',n=9)
                pearl('lamp',(18.-1.21*j,s*(6.7+1.89*j),2.1),.51,n=7,k=3)
        wrap('shell',21.84,25.67,15.13,16.11,1.04)
        wrap('trim',23.,24.11,15.36,16.13,1.06)
        lens(0.,25.86,14.71,2.91,pupil=False)
    else:raise AssertionError(shape)

def face_assembly():
    part(hero.name+' / '+hero.mask)
    pin('joint',(0,0,2.91),8.61,7.81,'Z',n=18)
    pin('trim',(0,0,2.14),9.24,1.32,'Z',n=18)
    if hero.kind=='pilot':face_human(hero.mask)
    elif hero.kind=='robot':face_robot(hero.mask)
    else:face_alien(hero.mask)
    finish()

def mantle(w):
    # Silhouettes overlap the standard chassis. The asymmetry lives on the
    # thorax or pelvis so the arms remain free through all combat gestures.
    name=hero.panels
    shape=hero.mask
    if name in ('wheel','feather','fork'):
        # Flight jacket with a ribbed scarf and overlapping tails.
        accent='ivory' if shape in ('angel','ice','lotus') else 'flare'
        band(accent,[(-12,1.,18.*w,22.41*w),(-8,1.1,22.3*w,24.*w),
          (-4.,0.,21.9*w,20.1*w),(.31,-1.,17.7*w,16.4*w),(1.94,-.5,15.*w,15.1*w)],20,.86)
        arc('trim',(0,0,-2.1),21.21*w,.86,.74,42,131,'Z',n=20)
        s=-1 if shape in ('angel','sun','braid') else 1
        pearl('shade',(18.*w,11.*s,-7.7),5.91,6.11,5.,n=14,k=6)
        dial((22.*w,11.1*s,-7.4),3.61,3)
        half(accent,[(10.,-9.),(18.,-7.),(19.,-18.),(17.,-31.),(12.,-38.),(11.,-21.)],22.1*w,2.94,s,'trim')
        half(accent,[(13.,-8.),(19.,-11.),(26.,-31.),(21.,-26.),(17.,-21.)],20.3*w,2.44,s,'ridge')
        for j in range(3):rod('trim',(23.9*w,14.*s,-20.-j*3.),(23.6*w,17.6*s,-18.6-j*3.),.36,n=6)
        if name=='feather':
            for j in range(3):
                half('ridge' if j!=1 else accent,[(7.,-21.+j*3.),(23.,-12.+j*3.),(19.,-21.+j*3.),(8.,-26.+j*3.)],
                     (21.6+j*.81)*w,2.7,-s,'trim')
        if name=='fork':
            for s in sides():
                rod('iron',(14.*w,s*15.,-42.),(20.*w,s*17.,-25.),2.33,n=9)
                loop('trim',(15.5*w,s*15.,-38.),2.8,.8,1.1,'Z',n=11)
                pin('lamp',(18.8*w,s*16.,-32.),1.37,1.67,n=8)
    elif name=='kiln':
        # Heavy apron and traveling piston braces.
        mask('ridge',[(-16.,-23.),(16.,-23.),(14.,-38.),(9.,-49.),(-9.,-49.),(-14.,-38.)],18.72*w,5.86,'trim')
        for s in sides():
            half('shade',[(8.,-11.),(20.,-5.),(25.,-17.),(23.,-27.),(14.,-33.),(8.,-28.)],21.*w,5.,s,'trim')
            for k in range(4):
                z=-15.-k*3.19
                rod('ridge',(23.96*w,s*11.,z),(24.12*w,s*22.,z+4.),1.06,n=7)
                rod('lamp',(24.73*w,s*12.,z-1.36),(24.73*w,s*20.1,z+1.91),.39,n=6)
            tube('iron',[(21.*w,s*21.,-18.),(20.*w,s*24.,-27.),(18.*w,s*20.,-38.),(12.*w,s*12.,-48.)],[2.8,3.61,3.,1.6])
            for k in range(3):pin('trim',((19.6-k*.81)*w,s*(23.1-k*1.87),-31.-k*3.),3.68,1.18,'Z',n=10)
        for i in range(-2,3):rod('hollow',(22.3*w,i*3.04,-43.),(22.3*w,i*3.04,-31.),.8,n=8)
        if shape=='bull':
            for s in sides():tube('ivory',[(6.,s*19.,-5.),(9.,s*28.,1.),(7.,s*30.,8.),(4.,s*27.,14.)],[3.4,2.42,1.64,.21],n=10)
        else:
            pin('trim',(22.1*w,0.,-38.),5.44,2.61,n=6)
            dial((23.1*w,0.,-38.),3.42,4)
    elif name=='pressure':
        # Diver clamps and paired pressure hoses.
        band('iron',[(-13.,0.,21.96*w,23.11*w),(-7.,0.,23.41*w,23.9*w),(-4.,0.,22.32*w,21.96*w)],22)
        loop('trim',(0.,0.,-3.33),22.87*w,2.,1.81,'Z',n=28)
        for s in sides():
            curve('joint',[(0.,s*24.*w,-5.),(22.*w,s*30.15,-37.),(27.5*w,s*10.,-42.),(21.71*w,s*12.,-22.41)],2.84,2.17)
            curve('trim',[(0.,s*22.8*w,-5.),(21.4*w,s*28.,-34.),(24.6*w,s*10.,-40.),(20.91*w,s*11.81,-22.41)],1.28,.81)
            dial((23.31*w,s*13.5,-22.),4.13,4)
            for j in range(3):
                x=(23.1-j*.68)*w
                pin('chrome',(x,s*(5.+j*3.71),-7.44),1.1,1.28,n=8)
        if shape=='dredge':
            mask('flare',[(-9.,-31.),(9.,-31.),(8.,-44.),(-8.,-44.)],18.92*w,3.17,'trim')
            for j in range(3):pin('lamp',(21.13*w,(j-1)*4.31,-37.41),1.33,1.38,n=9)
    elif name=='rifle':
        # Molded magazines over the right breast, sight brush, range dial.
        s=-1 if shape=='scope' else 1
        half('shade',[(8.,-4.),(17.,-3.),(23.,-26.),(17.,-41.),(9.,-38.),(14.,-23.)],20.4*w,5.01,s,'iron')
        for j in range(5):
            z=-11.9-4.67*j
            x=24.*w
            rod('trim' if j%2==0 else 'chrome',(x,s*11.,z),(x,s*19.52,z-.8),1.41,n=9)
            rod('flare',(x,s*19.52,z-.8),(x,s*22.41,z-1.01),1.36,.39,n=8)
        half('flare',[(8.,-5.),(18.,-3.),(24.,-13.),(17.,-23.),(8.,-15.)],21.1*w,3.2,-s,'trim')
        dial((23.46*w,-s*15.41,-12.),4.36,3)
        curve('cable',[(23.*w,-s*15.,-13.),(22.*w,-s*25.,-23.),(21.6*w,-s*12.,-37.),(15.*w,-s*4.,-46.)],1.23,1.74)
    elif name in ('fins','shell'):
        # A scalloped neckpiece protects the soft throat of the reef species.
        for s in sides():
            for j in range(3):
                z=-21.+5.8*j
                half('ridge' if j==1 else 'flare',[(6.,z+3.),(22.,z+16.),(23.,z+4.),(15.,z-6.),(8.,z-8.)],(20.+j*1.12)*w,3.1,s,'trim')
                rod('trim',((21.3+j*1.14)*w,s*10.,z-4.),((21.6+j*1.14)*w,s*20.,z+7.),.56,n=7)
            if name=='shell':
                curve('trim',[(20.*w,18.*s,-14.),(24.*w,23.*s,-37.),(21.*w,5.*s,-44.),(8.*w,s*17.,-48.)],1.64,.74)
                for j in range(4):
                    pearl('lamp' if j==1 else 'ivory',((21.4-j*.79)*w,s*(18.-j*1.97),-26.-j*3.39),1.33,n=8,k=4)
            else:
                half('shade',[(3.,-31.),(20.,-22.),(13.,-39.),(0.,-47.)],15.61*w,4.,s,'trim')
    elif name=='prism':
        for s in sides():
            for j in range(5):
                a=-.95+j*.39
                y=14.3*sin(a+1.28)+2.8;z=-17.+14.41*sin(a)
                if shape=='beehive':
                    pin('trim',(22.1*w,s*y,z),3.94,2.63,n=6)
                    pin('shade',(23.57*w,s*y,z),3.4,1.11,n=6)
                    pin('lamp' if j%2 else 'ridge',(24.17*w,s*y,z),2.27,.67,n=6)
                else:
                    half('ridge' if j%2 else 'flare',[(y-3.,z-2.),(y-1.,z+4.),(y+5.1,z+8.3),(y+2.4,z-3.),(y,z-7.)],
                        (21.72+j*.63)*w,3.2,s,'trim')
            rod('trim',(16.21*w,s*8.,-34.),(18.46*w,0.,-44.),1.01,n=7)
    elif name=='blades':
        # Ceremonial lames and diagonal sash. The queen gets a train.
        for s in sides():
            for j in range(4):
                z=-28.+5.92*j
                half('flare' if j==3 else 'shell',[(6.,z+2.),(24.,z+8.),(21.,z-1.),(11.,z-4.)],
                   (21.+j*.83)*w,2.7,s,'trim')
                for h in range(2):pin('trim',((22.8+j*.83)*w,s*(12.+5.21*h),z+1.4),.63,.79,n=7)
        if shape=='queen':
            for s in sides():
                half('flare',[(4.,2.),(18.,2.),(33.,-14.),(36.,-41.),(16.,-53.),(11.,-49.)],-28.,4.,s,'trim')
                rod('trim',(-25.,s*29.,-19.),(-25.,s*32.,-41.),1.41,n=8)
        elif shape=='jackal':
            for s in sides():
                for j in range(3):
                    rod('ivory',(21.4*w,11.1*s,-32.),(18.*w,s*(11.+2.*j),-42.+j*2.),1.51,.21,n=8)
    elif name=='jet':
        for s in sides():
            half('ridge',[(3.,-7.),(16.,-1.),(24.,-11.),(14.,-21.),(6.,-14.)],21.6*w,3.01,s,'trim')
            for k in range(3):
                z=-9.81-2.3*k
                rod('lamp',(23.9*w,s*11.,z),(23.9*w,s*19.,z+3.62),.4,n=6)
            half('flare',[(8.,-24.),(21.,-19.),(16.,-37.),(11.,-44.)],17.84*w,4.14,s,'iron')
            if shape=='mole':
                pin('iron',(22.7*w,15.61*s,-25.4),5.64,4.64,n=12)
                pin('trim',(25.1*w,15.61*s,-25.4),4.73,1.47,n=12)
                for j in range(3):rod('shade',(26.*w,12.42*s,-27.6+j*2.12),(26.*w,18.81*s,-27.6+j*2.12),.62,n=7)
        if shape=='racer':
            curve('shade',[(15.,-21.,-6.),(17.,-17.,11.),(-10.,-26.,23.),(-32.,-14.,-18.)],2.71,2.11)

def tasset(w):
    a=hero.arms
    if hero.mask=='queen':
        for s in sides():
            half('flare',[(12.,3.),(34.,14.),(39.,-31.),(28.,-56.),(15.,-28.)],-28.,4.,s,'trim')
            rod('trim',(-25.,s*32.,11.),(-25.,s*34.,-32.),1.41,n=8)
    if a in (1,4,7):
        for s in sides():
            fin('shell',[(-13,-1.),(9.,2.),(14.,-8.),(8.,-25.),(-8.,-24.),(-13.,-14.)],s*22.*w,5.87,'trim')
            for j in range(3):
                z=-7.41-4.48*j
                rod('flare',(5.,s*25.61*w,z),(-7.,s*25.61*w,z-1.),1.12,n=7)
        if a==7:
            for j in range(5):
                y=12.11-j*6.1
                pin('iron',(16.2*w,y,-11.1),2.77,10.,'Z',n=8)
                pin('trim',(16.2*w,y,-8.1),2.86,1.19,'Z',n=8)
    elif a in (2,5,6):
        # An open split down the center preserves stride.
        for s in sides():
            length=43. if hero.mask in ('queen','shogun','angel') else 28.
            half('flare' if s>0 else 'shade',[(3.,-3.),(18.,-3.),(24.,-length*.72),(11.,-length),(5.,-length*.79)],
                 16.11*w,3.44,s,'trim')
            rod('trim',(18.4*w,6.7*s,-8.),(18.4*w,11.73*s,-length*.86),.71,n=7)
            dial((18.4*w,13.42*s,-16.),3.81,3)
    else:
        s=1 if hero.helm%2 else -1
        half('shade',[(0.,-2.),(18.,0.),(26.,-21.),(13.,-26.),(4.,-14.)],13.1*w,4.,s,'ridge')
        for j in range(3):
            y=(10.51+j*4.41)*s
            pin('trim',(16.14*w,y,-12.1),1.96,11.91,'Z',n=8)
            pin('flare',(16.14*w,y,-13.4),2.14,5.84,'Z',n=8)
def animate():
    for index,obj in enumerate(links[:18]):
        obj.rotation_mode='QUATERNION'
        frames=range(144) if not DRAFT else (0,1,15,38,80,84,104,119)
        previous=None
        for frame in frames:
            parent,(x,y,z,qx,qy,qz,qw)=take[kind,frame,index]
            assert obj['parent_joint']==parent
            if frame<80:z+=138.08 if index==0 else 0.
            q=Quaternion((qw,qx,qy,qz)).normalized()
            if previous is not None and previous.dot(q)<0:q.negate()
            previous=q
            obj.location=x,y,z
            obj.rotation_quaternion=q
            obj.keyframe_insert('location',frame=frame+1)
            obj.keyframe_insert('rotation_quaternion',frame=frame+1)
        if obj.animation_data and obj.animation_data.action:
            obj.animation_data.action.name=f'{kind:02} / {hero.name} / {index:02}'

rows=math.ceil(len(PILOTS)/min(6,len(PILOTS)))
cols=min(6,len(PILOTS))
groups=[]
for serial,hero in enumerate(PILOTS):
    kind=hero.i
    swatch=hero.colors
    mats=[material(hero,label,v) for label,v in swatch.items()]
    coll=bpy.data.collections.new(f'{kind:02} / {hero.name} / {hero.power}')
    scene.collection.children.link(coll)
    rig=bpy.data.objects.new(f'{hero.name} • root',None)
    coll.objects.link(rig)
    rig.empty_display_type='CIRCLE';rig.empty_display_size=12
    rig.location=(0.,((serial%cols)-(cols-1)*.5)*147.,(rows-1-serial//cols)*205.)
    rig.rotation_euler.z=.14 if serial%2==0 else -.18
    rig['pilot_id']=kind;rig['movement']='1..80 deck, 81..104 pursuit, 105..144 discharge'
    links=[]
    torso()
    face_assembly()
    arm(-1);arm(1)
    wing(-1);wing(1)
    instrument();belt();leg(-1);leg(1)
    dais()
    assert len(links)==21
    animate()
    groups.append((hero,coll,rig))
    print('Operator',kind,hero.name,hero.power,len(links),'assets',
        sum(r['triangles'] for r in records if r['k']==kind),'triangles',flush=True)
(QA/('Test.json' if DRAFT else 'Operators48.json')).write_text(json.dumps(records,indent=1),encoding='utf-8')
scene.frame_start=1
scene.frame_end=144
scene.frame_set(16)
for label,t in [('Flight deck',1),('Pursuit',81),('Discharge',105),('Apex',120),('Recover',135)]:
    scene.timeline_markers.new(label,frame=t)
scene.render.fps=24
scene.render.engine='BLENDER_WORKBENCH'
scene.render.resolution_x=2376
scene.render.resolution_y=round(2376.*rows*205./(cols*147.))
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG'
scene.render.film_transparent=False
scene.world=bpy.data.worlds.new('Night hangar')
scene.world.color=(.007,.013,.028)
sh=scene.display.shading
sh.light='STUDIO';sh.studio_light='paint.sl'
sh.color_type='MATERIAL'
sh.show_cavity=True;sh.cavity_type='BOTH'
sh.show_shadows=True
sh.show_object_outline=False
sh.show_specular_highlight=True;sh.background_type='WORLD'
scene.view_settings.view_transform='Standard';scene.view_settings.exposure=.65
cam=bpy.data.objects.new('Operator gallery',bpy.data.cameras.new('Operator gallery'))
scene.collection.objects.link(cam)
scene.camera=cam
def frame_camera(target,span,angle=.21,side=0.):
    cam.location=Vector(target)+Vector((1325.,1325*side,1325*angle))
    cam.rotation_euler=(Vector(target)-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.type='ORTHO';cam.data.ortho_scale=span;cam.data.clip_end=3300.
frame_camera((0,0,(rows-1)*102.5+92.),max(cols*147.,rows*205.),0.)
scene.render.filepath='//../Saved/Release13/Operators48Proof/Gallery.png'
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            view=area.spaces.active
            view.clip_end=3300;view.region_3d.view_perspective='CAMERA'
            view.shading.color_type='MATERIAL';view.overlay.show_overlays=False
bpy.context.view_layer.update()
if not DRAFT:
    assert len(PILOTS)==26
    pack_tiles()
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Operators48.blend'),compress=True,relative_remap=False)
if '--board' in args:
    scene.render.filepath=str(QA/('Study.png' if DRAFT else 'Gallery.png'))
    bpy.ops.render.render(write_still=True)
if '--heads' in args:
    scene.render.resolution_x=scene.render.resolution_y=588
    for p,coll,root in groups:
        for _,other,_ in groups:other.hide_render=(other!=coll)
        center=Vector(root.location)+Vector((0.,0.,146.))
        frame_camera(center,68.,.05,.17 if p.i%2==0 else -.17)
        scene.render.filepath=str(QA/(p.name+'.png'))
        bpy.ops.render.render(write_still=True)


