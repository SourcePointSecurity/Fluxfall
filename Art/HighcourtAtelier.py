"""Blender mesh authoring tools for Highcourt. Each call to joint()
starts a separate skin, in the same coordinates as its chassis socket.
X forward, Y starboard, Z up. Distances in centimetres, angles in degrees.
"""
import sys,math,json
from math import sin,cos,radians,pi,tau,atan2,degrees,sqrt
import bpy,bmesh
from mathutils import Matrix,Vector
from HighcourtHost import mounts
from HighcourtRoster import *
X=Vector((1,0,0))
Y=Vector((0,1,0))
Z=Vector((0,0,1))
O=Vector((0,0,0))
LR=(-1,1)
SWATCH=tuple(SURFACE)
def lateral(s):return ' L' if s<0 else ' R'
def slot(s,n=3):return n+int(s>0)
def axis(v):return {'X':X,'Y':Y,'Z':Z}[v] if isinstance(v,str) else Vector(v).normalized()
def v(x):return Vector(x)
def lerp(a,b,t):return Vector(a).lerp(Vector(b),t)
def arcpoint(p,r,t,n='X'):
    s,c=sin(radians(t))*r,cos(radians(t))*r
    return Vector(p)+{'X':Vector((0,s,c)),'Y':Vector((s,0,c)),'Z':Vector((s,c,0))}[n]
def cubic(a,b,c,d,n=10):
    a,b,c,d=map(Vector,(a,b,c,d))
    points=[]
    for i in range(n+1):
        t=i/n;s=1-t
        points.append(a*s*s*s+b*(3*s*s*t)+c*(3*s*t*t)+d*t*t*t)
    return points
def pathval(values,n):
    if isinstance(values,(int,float)):return [values]*n
    if len(values)==n:return list(values)
    src=list(values)
    out=[]
    for i in range(n):
        u=i*(len(src)-1)/(n-1)
        j=min(len(src)-2,int(u))
        out.append(src[j]+(u-j)*(src[j+1]-src[j]))
    return out
def along(points,i):
    tangent=Vector(points[min(len(points)-1,i+1)])-Vector(points[max(0,i-1)])
    assert tangent.length>.0001
    return tangent.normalized()
def basis(normal):
    # Pick a stable cross-section direction. Parallel transport in tube()
    # then preserves orientation through a bend without euler flips.
    u=(Y if abs(normal.y)<.86 else Z).cross(normal).normalized()
    return u,normal.cross(u).normalized()
def new_ring(points):
    j=len(mesh['verts'])
    mesh['verts'].extend([tuple(p) for p in points])
    return tuple(range(j,len(mesh['verts'])))
def face(c,*q):
    assert c in SURFACE,c
    mesh['facets'].append(tuple(q))
    mesh['color'].append(SWATCH.index(c))
def stitch(a,b,c):
    assert len(a)==len(b)
    for i in range(len(a)):
        j=(i+1)%len(a)
        face(c if isinstance(c,str) else c[i],a[i],a[j],b[j],b[i])
def joint(name,p=(0,0,0),socket=1,parent=-1,*,idle=(),tell=(),strike=(),opened=(),
          surge=(),phase=(),fold=(),spin=(),guard=0,delay=0,rate=2.33):
    """Key channels are Pitch,Yaw,Roll,Tx,Ty,Tz. Child pivots use the
    same neutral coordinates as the parent. Spin uses degrees per second.
    """
    global mesh
    i=len(parts)
    if parent>=0:
        assert parent<i
        socket=parts[parent]['socket']
        offset=Vector(p)-Vector(parts[parent]['pivot'])
    else:offset=Vector(p)
    assert socket in sockets,(boss,i,name,socket)
    assert all(name!=m['name'] for m in parts),(boss,name)
    assert (0<guard<16)==bool(fold),(name,guard,fold)
    assert len(spin) in (0,3)
    assert 0<=delay<1. and 0<rate<20
    mesh=dict(name=name,pivot=list(p),at=list(offset),socket=socket,parent=parent,
            guard=guard,rate=rate,delay=delay,spin=tuple(spin) or (0.,0.,0.),
            keys=[joint_key(q) for q in (idle,tell,strike,opened,surge,phase,fold)],
            verts=[],facets=[],color=[])
    parts.append(mesh)
    return i
def loft(c,stations,orient='Z',n=12,sq=1.,phase=0.,bands=None):
    """Variable superellipse sections. Station = center x,y,z and two
    cross-section radii. Bands may override the color of successive bays.
    """
    def shape(a):return math.copysign(abs(a)**sq,a)
    assert n>2 and len(stations)>1
    prev=None
    for i,(x,y,z,w,h) in enumerate(stations):
        assert min(abs(w),abs(h))>.008,(boss,mesh['name'],w,h)
        pts=[]
        for j in range(n):
            theta=tau*j/n+phase
            u=w*shape(sin(theta));v=h*shape(cos(theta))
            pts.append((x,y+u,z+v) if orient=='X' else (x+u,y,z+v) if orient=='Y' else (x+u,y+v,z))
        ring=new_ring(pts)
        if prev is None:face(c,*ring)
        else:stitch(prev,ring,bands[i-1] if bands else c)
        prev=ring
    face(c,*prev)
def pearl(c,p,r,ry=None,rz=None,n=12,k=7):
    x,y,z=p
    ry=ry if ry is not None else r
    rz=rz if rz is not None else r
    a=[(i/k-.5)*3.03 for i in range(k+1)]
    loft(c,[(x,y,z+rz*sin(v),r*cos(v),ry*cos(v)) for v in a],n=n)
def tube(c,path,r,n=9,*,bands=None,cap=None,closed=False):
    points=list(map(Vector,path))
    radii=pathval(r,len(points))
    prev=None
    for i,(p,w) in enumerate(zip(points,radii)):
        assert w>.008,(boss,mesh['name'],w)
        z=(points[(i+1)%len(points)]-points[i-1]).normalized() if closed else along(points,i)
        if prev is None:u,v=basis(z)
        else:
            u=last.rotation_difference(z)@u
            v=z.cross(u).normalized()
            u=v.cross(z).normalized()
        last=z
        row=new_ring([p+w*(u*cos(j*tau/n)+v*sin(j*tau/n)) for j in range(n)])
        if prev is None:
            first=row
            if not closed:face(c,*row)
        else:stitch(prev,row,bands[i-1] if bands else c)
        prev=row
    if closed:stitch(prev,first,c)
    else:face(cap or c,*prev)
def rod(c,a,b,r,end=None,n=9):
    assert (Vector(a)-Vector(b)).length>.005,(a,b)
    tube(c,[a,b],[r,r if end is None else end],n)
def pin(c,p,r,d,normal='X',end=None,n=12):
    z=axis(normal)*(.5*d)
    rod(c,Vector(p)-z,Vector(p)+z,r,end,n=n)
def curve(c,a,b,g,d,r,end=None,n=8,count=10):
    tube(c,cubic(a,b,g,d,count),r if end is None else [r,end],n)
def horn(c,path,r,n=16,wall=.21,lip='trim',inside='ink'):
    """Flared mouth with continuous inside and outside walls, open end,
    recessed throat and a rolled, separately finished bell lip.
    """
    q=list(map(Vector,path))
    radii=pathval(r,len(q))
    last=None
    for i,(p,w) in enumerate(zip(q,radii)):
        z=along(q,i)
        if last is None:u,v=basis(z)
        else:
            u=last.rotation_difference(z)@u
            v=z.cross(u).normalized()
            u=v.cross(z).normalized()
        last=z
        def ring(radius):return new_ring([p+radius*(u*cos(j*tau/n)+v*sin(j*tau/n)) for j in range(n)])
        out,inn=ring(w),ring(w*(1-wall))
        if i==0:stitch(out,inn,inside)
        else:
            stitch(outer,out,c if i<len(q)-1 else lip)
            stitch(inner,inn,inside)
        outer,inner=out,inn
    stitch(outer,inner,lip)
def blade(c,path,width,depth,normal='X',edge='trim',stripe=None):
    """Crowned tapered foils, vanes, talons, jaw plates and quills.
    The supplied path is a neutral spine. Width and depth are half spans.
    """
    q=list(map(Vector,path))
    spans=pathval(width,len(q));heights=pathval(depth,len(q))
    direction=axis(normal)
    prev=None
    line=[]
    for i,(p,w,h) in enumerate(zip(q,spans,heights)):
        t=along(q,i)
        side=t.cross(direction).normalized()
        assert side.length>.96,(boss,mesh['name'],t,direction)
        n=side.cross(t).normalized()
        row=new_ring([p+side*(x*w)+n*(y*h) for x,y in
          ((-1.,-.06),(-.86,-.52),(.86,-.52),(1.,-.06),(.81,.39),(0,1.),(-.81,.39))])
        if prev is None:face(c,*row)
        else:stitch(prev,row,(edge,c,edge,edge,c,c,edge))
        prev=row
        line.append(p+n*h)
    face(edge,*prev)
    if stripe:tube(stripe,line,[max(.22,min(.24*h,.15*w)) for h,w in zip(heights,spans)],6)
def quill(c,a,b,g,d,width,depth,normal='X',edge='trim',stripe=None,n=9):
    blade(c,cubic(a,b,g,d,n),width,depth,normal,edge,stripe)
def plate(c,points,d,normal='X',edge='trim',crest=.13):
    """Bevelled convex armor stamp. d is the thickness at the outer lip."""
    v=list(map(Vector,points))
    p=sum(v,O.copy())/len(v);a=axis(normal)
    rows=[]
    for height,scale in ((-.5,.89),(-.21,1.),(.19,1.),(.5,.89)):
        row=new_ring([p+(q-p)*scale+a*d*height for q in v])
        if rows:stitch(rows[-1],row,edge if abs(height)>.23 else c)
        rows.append(row)
    for sign,row in [(-1,rows[0]),(1,rows[-1])]:
        peak=new_ring([p+a*d*sign*(.5+crest)])[0]
        for j,k in enumerate(row):face(c,peak,k,row[(j+1)%len(row)])
def mask(c,yz,x,d,edge='trim',crest=.13):
    plate(c,[(x,y,z) for y,z in yz],d,'X',edge,crest)
def fin(c,xz,y,d,edge='trim',crest=.13):
    plate(c,[(x,y,z) for x,z in xz],d,'Y',edge,crest)
def tab(c,xy,z,d,edge='trim',crest=.13):
    plate(c,[(x,y,z) for x,y in xy],d,'Z',edge,crest)
def sail(c,top,foot,depth,normal='X',tension=0.,edge='trim',rib=None):
    """A double skinned curved panel stretched between matching seams."""
    a=axis(normal)
    assert len(top)==len(foot)
    past=None
    for i,(p,q) in enumerate(zip(top,foot)):
        row=new_ring([lerp(p,q,t)+a*(d*depth+tension*sin(t*pi)) for t,d in
            [(0,-.5),(.32,-.5),(.68,-.5),(1,-.5),(1,.5),(.68,.5),(.32,.5),(0,.5)]])
        if past is None:face(edge,*row)
        else:stitch(past,row,(c,c,c,edge,c,c,c,edge))
        past=row
    face(edge,*past)
    if rib:
        for line in (top,foot):tube(rib,line,.74*depth,n=7)
def halo(c,p,r,width,depth,normal='X',lo=0.,hi=360.,n=32,edge=None):
    """A continuous closed ring or capped cutaway. Axial depth is absolute."""
    center=Vector(p)
    full=abs(hi-lo)>=359.999
    ax=axis(normal)
    previous=None
    if isinstance(normal,str):u,v={'X':(Y,Z),'Y':(X,Z),'Z':(X,Y)}[normal]
    else:u,v=basis(ax)
    if edge:
        shape=((-.41,-.5),(.41,-.5),(.5,-.34),(.5,.34),(.41,.5),(-.41,.5),(-.5,.34),(-.5,-.34))
        color=(c,edge,c,edge,c,edge,c,edge)
    else:
        shape=((- .5,-.5),(.5,-.5),(.5,.5),(-.5,.5))
        color=c
    for i in range(n+int(not full)):
        theta=radians(lo+(hi-lo)*i/n)
        direction=u*sin(theta)+v*cos(theta)
        row=new_ring([center+direction*(r+x*width)+ax*(y*depth) for x,y in shape])
        if previous is None:
            first=row
            if not full:face(edge or c,*row)
        else:stitch(previous,row,color)
        previous=row
    if full:stitch(previous,first,color)
    else:face(edge or c,*previous)
def bezel(p,r,c='glass',normal='X',lit='eye',n=20,teeth=0):
    """A nested iris with a gilded bezel and independently lit pupil."""
    d=axis(normal)
    p=Vector(p)
    pin('joint',p,r,r*.77,d,end=r*.95,n=n)
    halo('trim',p+d*.31*r,r*.83,r*.24,.21*r,d,n=n)
    pin('ink',p+d*.4*r,r*.73,.18*r,d,n=n)
    pin(c,p+d*.5*r,.59*r,.22*r,d,end=.51*r,n=n)
    pin(lit,p+d*.61*r,.31*r,.136*r,d,end=.27*r,n=max(8,n-4))
    if teeth:
        u,v=basis(d)
        for j in range(teeth):
            a=tau*j/teeth
            pin('bright',p+d*.44*r+(u*sin(a)+v*cos(a))*.81*r,r*.059,r*.106,d,n=6)
def collar(a,b,r,c='shade',rim='trim',n=12):
    pts=[lerp(a,b,t) for t in (0.,.06,.16,.21,.73,.81,.94,1.)]
    tube(c,pts,[.84*r,r,r,.87*r,.87*r,r,r,.84*r],n,
        bands=[rim,c,rim,c,rim,c,rim])
def stud(p,r=1.6,normal='X',glow=False):
    pin('joint',p,r,.81*r,normal,n=7)
    pin('light' if glow else 'bright',Vector(p)+axis(normal)*r*.36,r*.67,.33*r,normal,n=6)
def beadline(points,r=1.5,normal='X',glow=False):
    for p in points:stud(p,r,normal,glow)
def fang(a,b,g,d,r,c='tusk',n=8):
    q=cubic(a,b,g,d,10)
    tube(c,q,[r,r*.94,r*.64,r*.23,max(.094,r*.027)],n,
        bands=['trim','trim','steel',c,c,c,c,c,c,c])
def truss(a,b,r,c='steel'):
    collar(a,b,r,c,'trim',n=9)
    for i in (.24,.76):pin('ink',lerp(a,b,i),r*.91,r*.22,Vector(b)-Vector(a),n=9)
def bake(piece,number,directory):
    name=piece['name']
    pigment=colors
    points=piece.pop('verts')
    faces=piece.pop('facets')
    ids=piece.pop('color')
    assert points and len(faces)==len(ids),(boss,name)
    origin=Vector(piece['pivot'])
    data=bpy.data.meshes.new(f'{boss:02d} {name}')
    data.from_pydata([Vector(p)-origin for p in points],[],faces)
    for label in SWATCH:
        data.materials.append(bpy.data.materials.get(label) or bpy.data.materials.new(label))
    for facet,index in zip(data.polygons,ids):facet.material_index=index
    # Separate closed islands retain hard edges and distinct material
    # boundaries. Recalculate winding in Blender before reversing it for UE.
    bm=bmesh.new()
    bm.from_mesh(data)
    bmesh.ops.triangulate(bm,faces=list(bm.faces),quad_method='BEAUTY',ngon_method='EAR_CLIP')
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    assert all(edge.is_manifold for edge in bm.edges),(boss,name,'open islands')
    # The 'outside' heuristic can select the wrong side of a concave
    # shell. Check the signed volume of each connected island separately.
    for first in bm.faces:
        if first.tag:continue
        first.tag=True
        island=[first]
        volume=0.
        origin=first.verts[0].co.copy()
        for f in island:
            a,b,c=[q.co-origin for q in f.verts]
            volume+=a.dot(b.cross(c))
            for edge in f.edges:
                for ng in edge.link_faces:
                    if ng.tag:continue
                    ng.tag=True
                    island.append(ng)
        assert abs(volume)>1.e-5,(boss,name,'collapsed',len(island))
        if volume<0:bmesh.ops.reverse_faces(bm,faces=island)
    assert bm.calc_volume(signed=True)>0,(boss,name,'winding')
    bm.to_mesh(data)
    bm.free()
    data.update()
    xyz=[]
    for vtx in data.vertices:
        xyz.append(tuple(round(a,3) for a in vtx.co))
    def fmt(x):return f'{x:.3f}'.rstrip('0').rstrip('.') if x else '0'
    pts=[' '.join(fmt(x) for x in p) for p in xyz]
    swatches=[' '.join(str(ch) for ch in bytes.fromhex(pigment[label])) for label in SWATCH]
    used=set()
    rows=[]
    for f in data.polygons:
        a,b,c=f.vertices
        area=(Vector(xyz[b])-Vector(xyz[a])).cross(Vector(xyz[c])-Vector(xyz[a])).length
        assert area>.00012,(boss,name,area,xyz[a],xyz[b],xyz[c])
        index=f.material_index
        used.add(index)
        rows.append(' '.join([swatches[index],pts[a],pts[c],pts[b]]))
    bpy.data.meshes.remove(data)
    assert 12<=len(rows)<19500,(boss,name,len(rows))
    kinds=sorted(set(SURFACE[SWATCH[i]] for i in used))
    assert min(kinds)<8,(boss,name,kinds)
    piece['count']=len(rows)
    piece['sections']=1+int(8 in kinds)+int(9 in kinds)
    piece['hot']=sorted(k for k in kinds if k>=8)
    piece['dimensions']=[list(f(coord) for coord in zip(*xyz)) for f in (min,max)]
    raw=('\n'.join(rows)+'\n').encode('ascii')
    (directory/file(boss,number)).write_bytes(raw)
def forge(i,artist,directory=OUT):
    global colors,parts,sockets,boss
    directory.mkdir(exist_ok=True,parents=True)
    PROOF.mkdir(exist_ok=True,parents=True)
    boss=i
    colors=palette(i)
    parts=[]
    sockets=mounts(KINDS[i])
    artist()
    assert 8<=len(parts)<=40,(boss,len(parts))
    for j,piece in enumerate(parts):bake(piece,j,directory)
    total=sum(p['count'] for p in parts)
    sections=sum(p['sections'] for p in parts)
    assert set(v for item in parts for v in item['hot'])=={8,9},(i,NAMES[i],'missing signals')
    assert any(p['guard']&4 for p in parts),NAMES[i]
    assert all(any(p['guard']&s for p in parts) for s in (1,2)),NAMES[i]
    record=dict(id=i,name=NAMES[i],kind=KINDS[i],element=DESIGN[i][2],
                parts=parts,triangles=total,sections=sections,colors=colors)
    target=project(i) if directory==OUT else directory/project(i).name
    target.write_text(json.dumps(record,indent=1),encoding='utf-8')
    print(f'HIGHCOURT {i:2} {NAMES[i]:18} parts {len(parts):2} sections {sections:3} tris {total:6}',flush=True)
    return record
