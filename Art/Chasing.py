"""Fluxfall 1.2.1 Chasing. Genuine beveled receiver rebuilds with no factory overwrites.
Build using blender -b -t 2 --factory-startup --python-exit-code 1 -P Art/Chasing.py -- --export
Validate with python -B Art/ChasingCheck.py
"""
from pathlib import Path
import sys, math, re, collections
from math import sin,cos,radians
ART=Path(__file__).resolve().parent
sys.path.insert(0,str(ART))
sys.dont_write_bytecode=True
import AuroraForge as g
from AuroraForge import box,arc,tube,beam,wire,polar,extrusion
OUT=ART.parent/'Content'/'Models'
NAMES=re.findall(r'TEXT\("([^"]+)"\)',(ART.parent/'Source/Flux/Finish.h').read_text().split('Models[]={')[1].split('};')[0])
JACKET={5,6,7,8,9,12}
USE=range(5,22)
# Machined jacket receivers already have breech levers and a live rotating dial.
# Additional hardware goes on their underlying frame, butt and removable feed.
FIXTURES={
 10:(23,-7.35,2.48,'Governor'), 11:(16.47,-3.32,2.36,'Toggle'),
 13:(24.8,-3.82,2.64,'Arc meter'),14:(22.7,-5.45,2.28,'Hull clamp'),
 15:(13.44,-3.32,2.86,'Ratchet'),16:(19.25,-5.55,2.33,'Breech latch'),
 17:(18.60,-4.19,2.57,'Crystal bridge'),18:(20.9,-4.48,2.42,'Orbit'),
 19:(20.8,-6.25,2.15,'Three way'),20:(24.31,-3.35,2.61,'Vernier'),
 21:(20.15,-10.07,2.39,'Chain')}
FEEDS={
 5:(11.76,-2.23,-8.9),6:(13.25,-2.24,-8.89),7:(6.42,-3.61,2.46),
 8:(13.92,-6.73,-5.6),9:(11.64,-2.63,-8.45),10:(10.6,-9.39,-6.9),
 11:(7.45,-2.52,-8.95),12:(11.52,-2.59,-8.12),13:(10,-3.02,-8.36),
 14:(12,-6.34,-6.62),15:(12.98,-2.32,-10.82),16:(10.63,-7.74,-6.51),
 17:(11,-3.68,-7.62),18:(13.37,-2.28,-8.66),19:(9.64,-6.18,-8.82),
 20:(11,-3.34,-7.81),21:(9.12,-10.96,-6.34)}
# Bind by the emissive swatch, independent of a gun's original signal colours.
SWATCH={'matte':(12,16,32),'black':(23,31,42),'grip':(40,44,52),'shell':(55,70,88),
    'steel':(96,113,131),'rim':(169,183,191),'copper':(196,130,67),'signal':(80,242,237)}

def cap(x,y,z,r=.43,mark=True):
    tube('black',(x,y,z),r,.23,1,10)
    tube('steel',(x,y-.137,z),r*.83,.126,1,10)
    tube('matte',(x,y-.198,z),r*.44,.049,1,6)
    if mark:box('rim',x+r*.572,y-.204,z,r*.4,.058,r*.25)
def bed(x,y,z,w,h):
    # Rear mounting boss extends into the measured casting. Wider foot than
    # the front bezel allows for rounded and stepped receiver cross sections.
    g.panel('Foot','black',(x,y+.43,z),g.X,g.Z,w+.42,h+.24,1.28,.49,.94)
    g.panel('Bezel','steel',(x,y-.22,z),g.X,g.Z,w,h,.28,.36,.975)
    g.panel('Recess','matte',(x,y-.362,z),g.X,g.Z,w-.32,h-.34,.15,.26,.98)
def ribs(x,y,z,n,w=4,h=1,tilt=-22,ink='shell'):
    for j in range(n):
        box(ink,x+w*((j+.5)/n-.5),y,z,w*.55/n,.24,h,.071,(0,tilt,0),'Grip tooth')
def dash(x,y,z,n,w,h):
    for j in range(n):
        box('rim',x+w*((j+.5)/n-.5),y,z,.076,.09,h if j%4==0 else h*.53)
def face(i):
    x,y,z=-4.82,-2.79,2.67
    if i in (5,6):y=-2.64
    # A safety flag on the near shoulder. Directly visible during a reload,
    # shielded by the rail in ADS, recessed behind side-mounted gear.
    g.panel('Safety pad','black',(x,y+.108,z),g.X,g.Z,3.21,2.70,.58,.44,.93)
    g.panel('Receiver line','steel',(x,y-.225,z),g.X,g.Z,2.86,2.39,.16,.41,.96)
    g.panel('Inset','matte',(x,y-.336,z),g.X,g.Z,2.54,2.13,.114,.31,.92)
    if i in (5,13,20):
        for k in range(3):
            box('signal',x-.57+k*.53,y-.436,z,.26,.18,.54+.30*k,.063,(0,-18,0))
    elif i in (8,14,19):
        for v in (-1,1):
            box('signal',x,y-.41,z+.33*v,1.45,.126,.33,.061)
    elif i in (7,9,17,18):
        arc('signal',(x,y-.42,z),.67,.34,.121,12,1,0,360,.036)
        tube('copper',(x,y-.44,z),.24,.16,1,8)
    else:
        for v in (-1,1):
            box('signal',x+.18,y-.45,z+.29*v,1.31,.158,.31,.046,(0,-28*v,0))
    for s in (-1,1):cap(x+s*1.035,y-.35,z+s*.56,.197,False)
    if i in (7,15):return
    # Textured cheek rest and two rows of compression bolts.
    x,y,z=(-16.1,-2.20,.45) if i in (5,6) else (-15.94,-2.37,.50)
    for d in (-1,1):
        j=y*d
        g.panel('Stock insert','grip',(x,j,z),g.X,g.Z,10.4,3.43,1.68,.67,.92)
        g.panel('Grip bed','matte',(x,j-.87*d,z),g.X,g.Z,8.38,2.32,.28,.4,.96)
        ribs(x,j-.99*d,z,8,6.84,1.83,-23,'grip')
        for t in (-1,1):
            tube('steel',(x+t*4.51,j-.92*d,z),.37,.41,1,8)
            tube('black',(x+t*4.51,j-1.13*d,z),.19,.12,1,6)

def mechanism(i):
    if i not in FIXTURES:return
    x,y,z,name=FIXTURES[i]
    Y=y-.46
    if i in (10,18):
        # Open three-spoke flywheel vs paired arcs around a central core.
        bed(x,y,z,6.5,4.91 if i==10 else 4.33)
        r=2.08 if i==10 else 1.78
        tube('black',(x,Y-.15,z),r,.43,1,18)
        arc('steel',(x,Y-.36,z),r,r-.36,.34,20,1,0,360,.061)
        for t in range(0,360,120 if i==10 else 180):
            arc('copper',(x,Y-.51,z),r-.07,r-.24,.23,6,1,t+5,t+(68 if i==10 else 126),.03)
            if i==10:
                beam('Governor','shell',(x,Y-.43,z),polar((x,Y-.43,z),r-.17,t,0,1),.17,None,6)
            else:
                arc('signal',(x,Y-.41,z),r-.54,r-.76,.19,9,1,t,t+121,.03)
        for s in (-1,1):
            cap(x+s*2.62,Y,z,.44)
            for j in (-1,1):
                wire('steel',[(x+1.35*s,Y-.19,z+.79*j),(x+2.05*s,Y-.17,z+1.23*j),(x+2.66*s,Y-.17,z+1.23*j)],.116)
        cap(x,Y-.58,z,.66)
        tube('signal',(x,Y-.808,z),.156,.13,1,8)
    elif i==11:
        bed(x,y,z,6.04,3.41)
        for d in (-1,1):
            tube('steel',(x,Y-.29,z+.91*d),.221,5.43,0,10)
            box('shell',x+2.33*d,Y-.26,z,.66,.78,2.77,.19)
            cap(x+2.33*d,Y-.68,z,.33)
        box('copper',x-.6,Y-.4,z,1.94,1.02,2.45,.17)
        ribs(x-.6,Y-.98,z,4,1.64,1.84,-11,'black')
        box('signal',x+1.09,Y-.159,z,1.2,.23,.21,.075)
    elif i in (13,20):
        bed(x,y,z,9,2.92)
        for d in (-1,1):cap(x+3.88*d,Y,z,.34)
        # Witness scale with a knurled elevation adjuster.
        dash(x,Y-.01,z+.29,17,6.64,.65)
        box('steel',x,Y-.086,z-.38,6.32,.27,.31,.065)
        for j in range(4 if i==13 else 2):
            box('signal',x-2.44+j*.76,Y-.215,z-.38,.53,.127,.136,.031)
        p=x+(1.41 if i==13 else -.84)
        tube('copper',(p,Y-.21,z),.95,.52,1,16)
        for t in range(0,360,30):
            q=polar((p,Y-.235,z),.933,t,0,1)
            tube('steel',q,.113,.4,1,6)
        cap(p,Y-.52,z,.69)
        box('rim',p+.07,Y-.803,z+.165,.16,.124,.68,.038,(0,-11,0))
    elif i==14:
        bed(x,y,z,7.04,3.86)
        # Shell lock cage and nested retaining jaws.
        for d in (-1,1):
            tube('copper',(x,Y-.31,z+.71*d),.53,5.17,0,12)
            tube('steel',(x-2.49,Y-.31,z+.71*d),.62,.5,0,12)
            for w in (-1,1):
                box('shell',x+1.61*w,Y-.57,z+.85*d,.68,.95,1.65,.21)
                cap(x+1.61*w,Y-1.035,z+.86*d,.29)
        box('black',x,Y-.94,z,1.95,.65,2.76,.2)
        ribs(x,Y-1.29,z,3,1.65,2.3,0,'steel')
    elif i==15:
        bed(x,y,z,7.68,3.07)
        # Fine ratchet teeth disappear behind the finger tab.
        for k in range(8):
            a=x-2.85+k*.76
            extrusion('rim',[(a-.4,z+.82),(a+.3,z+.83),(a+.46,z+.11)],Y-.06,.32)
        box('black',x-.91,Y-.36,z-.19,2.87,.91,1.79,.17,(0,-21,0))
        ribs(x-.91,Y-.88,z-.13,5,2.08,1.31,-21,'copper')
        for d in (-1,1):cap(x+d*3.17,Y-.15,z-.44,.31)
    elif i==16:
        bed(x,y,z,9.11,4.57)
        box('shell',x-.03,Y-.28,z,7.3,.67,1.91,.19,(0,8,0))
        for j in range(3):
            tube('copper' if j==1 else 'steel',(x-2.88,Y-.62,z-1.22+j*1.22),.76,1.18,2,12)
        arc('steel',(x+2.79,Y-.93,z-.17),1.28,.83,.59,14,1,0,360,.105)
        ribs(x,Y-.71,z,5,3.09,1.19,23,'grip')
        for d in (-1,1):cap(x+d*3.67,Y,z-1.55*d,.31)
    elif i==17:
        bed(x,y,z,8.47,3.37)
        for j in range(3):
            a=x+(j-1)*2.29
            for r,mat,w in ((1.19,'steel',.54),(.87,'black',.61),(.54,'copper' if j==1 else 'signal',.72)):
                extrusion(mat,[(a-r,z),(a,z+r),(a+r,z),(a,z-r)],Y-w*.5,w,1,.83)
        for d in (-1,1):cap(x+d*3.74,Y,z,.29)
    elif i==19:
        bed(x,y,z,7.74,4.47)
        for d in (-1,0,1):
            b=z+1.14*d
            box('shell',x,Y-.12,b,6.49,.4,.91,.13)
            box('matte',x,Y-.32,b,5.42,.24,.44,.073)
            box('copper',x+d*1.5,Y-.44,b,1.05,.32,.82,.117)
            box('signal',x+d*1.5,Y-.625,b,.19,.13,.56,.038)
        for t in (-1,1):cap(x+t*3.38,Y-.19,z-.66*t,.36)
    elif i==21:
        bed(x,y,z,8.47,4.33)
        # Interlocked feed links, staggered witness rings.
        for j in range(5):
            a=x+(j-2)*1.44
            tube('copper',(a,Y-.44,z-.09),.54,3.43,2,10)
            tube('rim',(a,Y-.44,z+1.54),.58,.21,2,10)
            for t in (-1,1):
                box('shell',a+.22*t,Y-.67,z+.738*t,1.34,.71,.49,.132)
                tube('black',(a+.22*t,Y-1.058,z+.738*t),.19,.12,1,6)
        for t in (-1,1):cap(x+t*3.71,Y-.29,z,.29)

def feed(i):
    x,y,z=FEEDS[i]
    if i==7:
        # The revolver feed rotates around X. Keep the chamber unmistakably
        # round by repeating the retention marks around its rim.
        for j in range(0,360,60):
            r=3.31
            tube('steel',polar((x+.21,.0,z),r,j),.293,4.12,0,8)
            tube('copper',polar((x-1.55,0,z),r,j),.313,.84,0,8)
        return
    if i==10:
        # Locking cleats on the case flanks leave the loose belt clear.
        for x in (4.54,17.45):
            g.panel('Locking tab','grip',(x,-6.11,-9.14),g.X,g.Z,2.58,8.99,.91,.48,.86)
            for z in (-5.83,-12.4):cap(x,-6.6,z,.52)
            for j in range(5):
                box('steel',x,-6.64,-7.48-j*.79,1.64,.31,.43,.11)
        return
    if i==21:
        # Small spring catches sit directly on the six links of the belt.
        for j,pos in enumerate((-6,-7.59,-8.93,-9.77,-9.99,-9.55)):
            h=1.77-2.22*j
            box('steel',7.58,pos-1.06,h,1.29,.5,1.04,.13)
            cap(7.58,pos-1.37,h,.26)
            tube('copper',(12.96,pos,h),1.05,.41,0,10)
        return
    if i==19:
        for h in (-3.31,-5.95,-8.59,-11.23):
            box('shell',11,-6.31,h,2.19,.53,1.57,.13)
            for d in (-1,1):cap(11+.64*d,-6.66,h,.28)
        return
    drum=i in (8,14,16)
    if drum:
        y-=.11
        tube('black',(x,y+.55,z),2.31,1.61,1,18)
        arc('steel',(x,y-.29,z),2.24,1.84,.38,16,1,0,360,.083)
        tube('matte',(x,y-.25,z),1.91,.31,1,16)
        n={8:5,14:4,16:6}[i]
        for j in range(n):
            p=polar((x,y-.418,z),1.32,j*360/n,0,1)
            tube('copper',p,.33,.23,1,8)
            tube('black',(p[0],p[1]-.148,p[2]),.164,.095,1,6)
        cap(x,y-.57,z,.74)
    elif i in (17,18):
        # Nested energy cells with a protective longitudinal rib.
        g.panel('Collector','black',(x,y+.19,z),g.X,g.Z,1.81,5.71,.94,.39,.89)
        tube('steel',(x,y-.34,z),.46,4.63,2,10)
        for j in range(4):
            tube('copper',(x,y-.36,z-1.75+j*1.18),.57,.49,2,10)
        for d in (-1,1):
            box('shell',x+.64*d,y-.43,z,.3,.49,5.22,.09)
    else:
        # Round-count window, reinforcing seam and twin countersunk rivets.
        r=1.26 if i in (6,15) else 1.62
        for d in (-1,1):
            x0=x+d*r
            g.panel('Rib','shell',(x0,y+.37,z),g.X,g.Z,.42,5.91,1.10,.084,.84)
            for u in (-1,1):
                cap(x0,y-.23,z+u*2.44,.192,False)
        g.panel('Window','black',(x,y+.19,z),g.X,g.Z,1.77,5.37,.92,.33,.86)
        g.panel('Feed','matte',(x,y-.34,z),g.X,g.Z,1.39,4.83,.19,.28,.94)
        n={5:4,6:6,9:5,11:7,12:5,13:4,15:6,20:4}[i]
        for j in range(n):
            h=z+3.93*((j+.5)/n-.5)
            tube('copper' if j%3!=2 else 'rim',(x,y-.419,h),.149,1.03,0,8)
            box('shell',x-.92,y-.31,h,.37,.11,.097)
def extra(i,part):
    key=NAMES[i]+'_'+part
    g.start(key)
    if part=='frame':face(i);mechanism(i)
    if part=='mag':feed(i)
    return [(SWATCH[m],a,b,c)for m,a,b,c in g.triangles(g.library[key])]
def source(name):
    return list(g.deserialize((OUT/(name+'.tri')).read_bytes().splitlines()))
def islands(data):
    # Split by edge connectivity. The original kit contains independent
    # castings. An edge cut on a screw must never alter the adjacent housing.
    parents={}
    def find(a):
        while parents[a]!=a:
            parents[a]=parents[parents[a]]
            a=parents[a]
        return a
    for _,a,b,c in data:
        for p in (a,b,c):parents.setdefault(p,p)
        for p in (b,c):parents[find(p)]=find(a)
    out=collections.defaultdict(list)
    for t in data:out[find(t[1])].append(t)
    return list(out.values())
def recut(original,slot,key):
    # Cut the longest supported islands first. If a sliver would cross
    # Unreal's safe-normal threshold, preserve the original authored solid.
    def extent(group):
        bounds=g.bounds(group)
        return max(b-a for a,b in bounds)
    budget=420 if slot=='frame' else 172
    total=0;out=[]
    for group in sorted(islands(original),key=extent,reverse=True):
        # Keep factory iron sight triangles exact for the calibrated lens cuts.
        protect=slot=='frame' and g.bounds(group)[2][0]>=5.39
        if not protect and total<budget and extent(group)>.65:
            modified,n=edgecut(group,slot)
            if n:
                try:
                    validate(pack(modified),key,True)
                except AssertionError:
                    pass
                else:
                    out.extend(modified);total+=n;continue
        out.extend(group)
    return out,total
def edgecut(original,slot):
    import bmesh
    bm=bmesh.new()
    vs={}
    colors=[]
    for ink,*pts in original:
        v=[]
        for p in pts:
            if p not in vs:vs[p]=bm.verts.new(p)
            v.append(vs[p])
        if ink not in colors:colors.append(ink)
        bm.faces.new(v).material_index=colors.index(ink)
    bm.normal_update()
    edges=[e for e in bm.edges if e.is_manifold and e.calc_length()>.67]
    # Retain the original bevels and dynamic contact surfaces. The secondary
    # cut is restricted to supported, sharp edges, with a quarter-millimetre
    # radius on moving pieces. Ignore end caps and tiny fasteners.
    limit=1.13 if slot=='frame' else 1.26
    rim=[e for e in edges if e.calc_face_angle()>limit and
        all(min(t.calc_length()for t in v.link_edges)>.20 for v in e.verts)]
    rim.sort(key=lambda e:(-e.calc_length(),tuple(e.verts[0].co)))
    budget=410 if slot=='frame' else 136
    count=min(len(rim),budget)
    # Coplanar triangles give unwanted diagonal chamfers. Retain material
    # joins while removing triangulation edges exactly within planar faces.
    if count:
        bmesh.ops.dissolve_limit(bm,angle_limit=.0005,verts=[],edges=list(bm.edges),delimit={'MATERIAL'})
        rim=[e for e in rim[:count] if e.is_valid and e.is_manifold]
        bmesh.ops.bevel(bm,geom=rim,offset=.062 if slot=='frame' else .025,offset_type='OFFSET',
                        segments=1,profile=.5,affect='EDGES',clamp_overlap=True)
    bmesh.ops.triangulate(bm,faces=list(bm.faces),quad_method='BEAUTY',ngon_method='BEAUTY')
    bm.normal_update()
    rows=[(colors[f.material_index],*(tuple(v.co) for v in f.verts)) for f in bm.faces]
    bm.free()
    return rows,count
def pack(rows):
    return ''.join(g.serialized(rows)).encode('ascii')
def validate(raw,name,island=False):
    mesh=list(g.deserialize(raw.splitlines()))
    assert (20 if island else 9000)<=len(raw)<8*1024*1024 and len(mesh)<100000,(name,len(raw))
    edges=collections.Counter()
    volume=0.
    for ink,a,b,c in mesh:
        n=g.cross(g.sub(b,a),g.sub(c,a))
        assert g.dot(n,n)>1.001e-8,(name,'degenerate triangle',a,b,c)
        volume+=g.dot(n,a)
        edges.update([(a,b),(b,c),(c,a)])
    assert volume>0 and all(edges[b,a]==n for(a,b),n in edges.items()),(name,volume,'winding')
    return len(mesh)
def material(ink):
    import bpy
    name='Ink %02x%02x%02x'%ink
    m=bpy.data.materials.get(name)
    if m:return m
    m=bpy.data.materials.new(name)
    m.use_nodes=True
    col=tuple((q/255)**2.2 for q in ink)+(1,)
    m.diffuse_color=col
    n=m.node_tree.nodes.get('Principled BSDF')
    n.inputs['Base Color'].default_value=col
    if ink in [SWATCH[q]for q in ('steel','rim','copper')]:
        n.inputs['Metallic'].default_value=.74
        n.inputs['Roughness'].default_value=.309
    elif ink==SWATCH['signal']or (ink[0]>225 and ink[1]<65)or(ink[2]>220 and ink[1]>180 and ink[0]<140):
        n.inputs['Emission Color'].default_value=col
        n.inputs['Emission Strength'].default_value=1.42
    elif ink[0]>43:
        n.inputs['Coat Weight'].default_value=.42
        n.inputs['Roughness'].default_value=.379
    return m
def object3d(scene,rows,key):
    import bpy
    mesh=bpy.data.meshes.new(key)
    slots=[];inks=[];idx={};faces=[]
    for ink,*pts in rows:
        f=[]
        for p in pts:
            if p not in idx:idx[p]=len(idx)
            f.append(idx[p])
        faces.append(f)
        if ink not in slots:slots.append(ink)
        inks.append(slots.index(ink))
    mesh.from_pydata(list(idx),[],faces)
    for s in slots:mesh.materials.append(material(s))
    for p,i in zip(mesh.polygons,inks):p.material_index=i
    mesh.update()
    item=bpy.data.objects.new(key,mesh)
    scene.collection.objects.link(item)
    return item
def display(i,parts,clothes):
    import bpy
    if i==5 or any(s.startswith('--id=') for s in sys.argv):scene=bpy.context.scene
    else:scene=bpy.data.scenes.new(NAMES[i])
    scene.name='%02d  %s'%(i,NAMES[i].title())
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=.01
    scene.frame_start=1;scene.frame_end=60
    for slot,rows in parts.items():
        obj=object3d(scene,rows,NAMES[i]+' '+slot)
        if slot=='mag':
            for f,d in [(1,0),(11,0),(23,-17),(34,-24),(48,-8),(52,0),(60,0)]:
                obj.location=(d*.74 if i==7 else 0,d*.78 if i==7 else 0,d*.04 if i==7 else d)
                obj.keyframe_insert(data_path='location',frame=f)
        if slot=='action':
            for f,d in [(1,0),(4,-1.21),(10,0),(52,0),(56,-1.36),(60,0)]:
                obj.location[0]=d
                obj.keyframe_insert(data_path='location',index=0,frame=f)
    if clothes:object3d(scene,clothes,NAMES[i]+' stationary trial assembly')
    scene.frame_set(1)
    # Separate studio scenes retain true size, editable materials and a
    # three-quarter camera angle showing the left mechanism and removable feed.
    from mathutils import Vector
    center=Vector((21,0,-1))
    for key,p,size,power,tint in [('Key',(2,-38,48),40,47000,(1,.91,.84)),
      ('Rim',(41,24,26),45,69000,(.58,.8,1)),('Fill',(-35,-34,-17),40,26500,(.64,.79,1))]:
        lamp=bpy.data.lights.new(key,'AREA');lamp.energy=power;lamp.size=size;lamp.color=tint
        o=bpy.data.objects.new(key,lamp);scene.collection.objects.link(o)
        o.location=p;o.rotation_euler=(center-o.location).to_track_quat('-Z','Y').to_euler()
    cam=bpy.data.cameras.new('Left inspection')
    cam.type='ORTHO';cam.ortho_scale={5:128,7:59,15:73,20:137}.get(i,122)
    eye=bpy.data.objects.new('Left inspection',cam);scene.collection.objects.link(eye)
    eye.location=(-8,-122,35)
    eye.rotation_euler=(center-eye.location).to_track_quat('-Z','Y').to_euler()
    scene.camera=eye
    scene.render.resolution_x=1280;scene.render.resolution_y=560;scene.render.resolution_percentage=100
    scene.render.engine='CYCLES';scene.cycles.samples=3;scene.cycles.use_denoising=True
    world=bpy.data.worlds.new('Gunmetal');world.color=(.035,.058,.092);scene.world=world
    if '--sample' in sys.argv:
        target=ART.parent/'Saved'/'Chasing'
        target.mkdir(parents=True,exist_ok=True)
        scene.render.filepath=str(target/(NAMES[i]+'.png'))
        bpy.ops.render.render(scene=scene.name,write_still=True)
def build(i,export=False):
    base=NAMES[i];fmt='chased_'+base+'_'
    out={};parts={};count=0;orig=0
    for s in (['frame','mag','action']if i>=13 else ['frame','mag']):
        src=source(base+'_'+s);orig+=len(src)
        edited,n=recut(src,s,base)
        count+=n
        rows=edited+extra(i,s)
        out[s]=pack(rows)
        validate(out[s],base+' '+s)
        parts[s]=rows
    out['preview']=b''.join(out.values())
    coat=[]
    if i in JACKET:
        kit=source(base+'_machined_preview')
        assert kit[:orig]==source(base+'_frame')+source(base+'_mag')
        coat=kit[orig:]
        out['machined_preview']=out['preview']+pack(coat)
    for slot,raw in out.items():
        validate(raw,fmt+slot)
    print('Chasing',i,base,'cuts',count,'stock',orig,'rebuild',len(out['preview'].splitlines()),'bytes',sum(map(len,out.values())),flush=True)
    display(i,parts,coat)
    if export:
        for slot,raw in out.items():(OUT/(fmt+slot+'.tri')).write_bytes(raw)
    return count,sum(map(len,out.values()))
if __name__=='__main__':
    import bpy,bmesh
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    preview=next((int(x.split('=')[1])for x in sys.argv if x.startswith('--id=')),-1)
    total=size=0
    for i in USE:
        if preview>0 and i!=preview:continue
        n,bytes_=build(i,'--export' in sys.argv)
        total+=n;size+=bytes_
    if '--export' in sys.argv and preview<0:
        # Courier's factory preview predates the detachable magazine. Include it
        # only in the optional replacement preview, preserving save-era sources.
        complete=(OUT/'courier_preview.tri').read_bytes().rstrip()+b'\n'+(OUT/'courier_mag.tri').read_bytes()
        validate(complete,'Courier preview')
        (OUT/'chased_courier_preview.tri').write_bytes(complete)
        size+=len(complete)
        bpy.ops.wm.save_as_mainfile(filepath=str(ART/'Chasing.blend'),compress=True)
    print('Chasing done. Selected edges:',total,'export bytes',size)
