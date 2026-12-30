"""Fluxfall • clockwork fauna. Blender 5.3 background authoring source.
Run the standalone WildsignalProbe with Saved/Release13/Insignia/Wildsignal.tsv
as a single argument first. Its 90 frame cyclic take is applied to the same
rig pivots used in combat. +X forward, +Y right, +Z up, centimetres.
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
styles=('','Dart • orchard needle','Skitter • slag beetle','Kite • swallowtail')
# Mask pigments are resolved before the local vertex-weathering pass in UE.
# The swatches below are also the default Blender preview and in-game livery.
livery=((),
 ('197f83','45d4bc','123e55','315978','f4ad53','ff7556'),
 ('ab321e','ea6632','56203b','7f526b','fce693','ffd558'),
 ('5244a4','9a87e8','342a62','534482','f4ad54','8fffea'))
def colors(i):
    swatches=dict(ink='111928',dark='252637',steel='65788a',nickel='a4b9bf',
       enamel='995bc0',edge='995bc1',under='995bc2',glass='995bc3',trim='995bc4',
       milk='e5d5b7',lamp='ff355c',star='fff0ff',brass='9d6234',cable='423444')
    result=[]
    for name,rgb in swatches.items():
        m=bpy.data.materials.new(styles[i]+' · '+name)
        m['rgb']=list(bytes.fromhex(rgb))
        if rgb.startswith('995bc'):rgb=livery[i][int(rgb[-1])]
        raw=bytes.fromhex(livery[i][-1] if name=='lamp' else 'fff8d1' if name=='star' else rgb)
        m.diffuse_color=[(c/255.)**2.2 for c in raw]+[1.]
        m.metallic=.69 if name in ('nickel','steel','brass','trim') else .29
        m.roughness=.31 if name in ('edge','glass','enamel') else .44
        if name in ('lamp','star'):
            if not m.node_tree:m.use_nodes=True
            p=m.node_tree.nodes.get('Principled BSDF')
            p.inputs['Emission Color'].default_value=m.diffuse_color
            p.inputs['Emission Strength'].default_value=1.8
        result.append(m)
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
    key='wildsignal_%d_%02d%s'%(variant,len(joints),'_lo' if low else '')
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

def shell(c,stations,y=0,n=10,detail=False):
    # Closed hand-shaped axial lathe. Each section has a different camber,
    # width and depth to reproduce overlapping curved exoskeleton plates.
    if detail and low:return
    segments=max(5,n//2) if low else n
    bm=bmesh.new()
    rings=[]
    for x,z,ry,rz in stations:
        row=[bm.verts.new((x,y+ry*sin(j*2*pi/segments),z+rz*cos(j*2*pi/segments))) for j in range(segments)]
        if rings:
            prev=rings[-1]
            for j,v in enumerate(row):
                k=(j+1)%segments
                bm.faces.new((v,row[k],prev[k],prev[j]))
        rings.append(row)
    bm.faces.new(rings[0]);bm.faces.new(rings[-1])
    add(bm,c,(0,0,0))

def fin(c,points,s,depth=1.35,camber=1,detail=False):
    if detail and low:return
    bm=bmesh.new()
    a=[bm.verts.new((x,y*s,z+depth/2)) for x,y,z in points]
    b=[bm.verts.new((x,y*s,z-depth/2)) for x,y,z in points]
    for ring in (a,b):
        peak=sum((v.co for v in ring),Vector())/len(ring)
        peak.z+=camber
        tip=bm.verts.new(peak)
        for j,v in enumerate(ring):bm.faces.new((v,ring[(j+1)%len(ring)],tip))
    for j,v in enumerate(a):
        k=(j+1)%len(a)
        bm.faces.new((v,a[k],b[k],b[j]))
    add(bm,c,(0,0,0))

def spar(c,a,b,s,r,r2=None,detail=False):
    rod(c,(a[0],s*a[1],a[2]),(b[0],s*b[1],b[2]),r,r2,7,detail)
def bearing(x,y,z,s,r,accent='trim',detail=False):
    if detail and low:return
    spindle('ink',(x,y*s,z),r,r*.98,'Y',n=10)
    spindle(accent,(x,(y+.51*r)*s,z),r*.78,r*.24,'Y',n=9)
    spindle('dark',(x,(y+.67*r)*s,z),r*.52,r*.21,'Y',n=7,detail=True)
    spindle('nickel',(x,(y+.84*r)*s,z),r*.23,r*.16,'Y',n=6,detail=True)
def eye(x,y,z,s,r):
    # Compound goggles with tessellated satellite lenses and lashes.
    orb('ink',(x,y*s,z),(r*1.15,r,r*1.08))
    orb('trim',(x+r*.17,(y+.12*r)*s,z),(r*1.04,r*.94,r*.97),True)
    orb('lamp',(x+.32*r,(y+.29*r)*s,z),(r,.87*r,.89*r))
    if not low:
        orb('star',(x+r*1.17,(y+.59*r)*s,z+r*.32),(r*.15,r*.16,r*.18))
        for k in (-1,0,1):
            p=(x+r*1.22,(y+.55*r+k*.23*r)*s,z-r*.17)
            spindle('under',p,.08*r,.19*r,'X',n=6)
def sting(heavy):
    dim=57 if heavy else 46
    rad=8 if heavy else 4.9
    part('Ventral sting • recoil carriage',0,(24 if heavy else 18,0,-19 if heavy else -11))
    shell('ink',[(-13,0,rad*.6,rad*.6),(-6,0,rad*1.4,rad*1.42),(13,0,rad*1.2,rad*1.2),(dim-6,0,rad*.66,rad*.66)])
    shell('enamel',[(-5,1,rad*1.28,rad*1.46),(8,1,rad*1.4,rad*1.52),(21,1,rad*1.12,rad*1.05)],n=8)
    spindle('brass',(dim-16,0,0),rad*.92,17,'X',rad*.56,n=10)
    for j in range(3):
        spindle('steel',(dim-22+4*j,0,0),rad*(1.1-.09*j),1.2,'X',n=8,detail=True)
    spindle('lamp',(dim-9,0,0),rad*.86,3,'X',n=8)
    spindle('ink',(dim-4.7,0,0),rad*.99,5.8,'X',rad*.83,n=10)
    spindle('trim',(dim-1.4,0,0),rad*.87,1.3,'X',n=10)
    spindle('dark',(dim-.66,0,0),rad*.72,1,'X',n=10)
    spindle('lamp',(dim-.14,0,0),rad*.47,.47,'X',n=9)
    for s in (-1,1):
        spar('nickel',(7,rad*1.22,-2),(dim-7,rad*.8,0),s,.88,.36,True)
        blade('under',[(9,4),(dim-6,2),(dim-13,-2),(16,-6)],rad*s,.9,True)
        if heavy:
            spindle('dark',(20,s*8,-9),3.8,34,'X',3,n=8)
            spindle('trim',(35,s*8,-9),3.4,3,'X',n=8)
            spindle('lamp',(37,s*8,-9),1.92,1.8,'X',n=8)
    end()

def wing(heavy,s):
    # Pivot stations measured along each radius, not the body axis. The
    # overlapping root sleeve masks the hinge while the outer vane folds.
    a,b=(62,-16) if heavy else (42,-4)
    part(('Port' if s<0 else 'Starboard')+' • radius',0,(6,s*(19 if heavy else 13),11 if heavy else 7))
    orb('dark',(0,0,0),(8,8,7))
    if heavy:
        fin('under',[(17,0,0),(23,25,4),(10,58,4),(-28,66,3),(-50,29,1),(-23,0,0)],s,3.6,3)
        fin('enamel',[(11,0,2),(21,26,6),(10,56,6),(-16,60,6),(-32,33,6),(-20,3,3)],s,2.2,3)
        fin('edge',[(13,3,3.7),(22,23,7),(9,54,8),(4,52,9),(9,25,10)],s,1.1,1)
        fin('trim',[(8,45,8),(10,51,8),(-12,60,7),(-20,55,7)],s,1,.6,True)
        fin('glass',[(-17,5,4),(-15,39,10),(-41,40,6),(-44,23,3)],s,1.4,1,True)
        spar('steel',(-36,38,5),(-7,60,8),s,1.6,.77,True)
        for j in range(3):
            spar('milk',(-28+j*4,23,9),(-24+j*4,37,11),s,1.3,.52,True)
    else:
        fin('glass',[(1,0,0),(11,13,2),(7,41,4),(-12,45,4),(-22,25,1),(-13,5,0)],s,2,1.5)
        fin('enamel',[(2,0,1.5),(12,13,3.3),(7,42,5.6),(-3,43,6),(-7,18,4)],s,1.1,1.3)
        spar('edge',(7,2,2),(8,38,6),s,2.2,.88)
        spar('trim',(-1,4,2),(-13,43,5),s,1.4,.56,True)
        spar('nickel',(-6,17,4),(-19,23,3),s,.6,.33,True)
        spar('milk',(-1,31,6),(8,25,5),s,1.2,.81,True)
    spar('ink',(0,0,-1),(b,a,3),s,3.6,2.3)
    spindle('trim',(b,s*a,4),4,5,'Z',n=8)
    spindle('ink',(b,s*a,6.7),2,1.4,'Z',n=7,detail=True)
    end()

    part(('Port' if s<0 else 'Starboard')+' • folded vane',len(joints)-1,(b,a*s,4))
    if heavy:
        fin('glass',[(24,-7,0),(26,16,2),(6,47,1),(-47,78,-4),(-64,44,-3),(-50,13,-1),(-17,-5,1)],s,2.5,2.6)
        fin('enamel',[(22,-4,1.7),(26,15,3.6),(6,46,4),(-47,78,-2),(-31,43,4),(-9,12,4)],s,1.7,1.8)
        fin('edge',[(23,0,3),(26,15,5),(6,47,5),(-43,75,-1),(-1,39,6)],s,1.25,.8)
        fin('under',[(-20,4,4),(-28,39,5),(-51,67,1),(-60,44,1),(-46,15,2)],s,1.1,1,True)
        fin('trim',[(5,42,5),(-4,53,4),(-33,53,4),(-35,43,5)],s,1.1,.3,True)
        for j in range(4):
            spar('brass',(-12,11,3),(-46-j*4,72-j*10,1-j*.26),s,1.05,.48,True)
        # False eyes discourage the player from mistaking the heavy bomber
        # for the much thinner Dart at long range. Repeat below the wing.
        for sign in (-1,1):
            z=sign*2.6+2.9
            spindle('trim',(-8,25*s,z),14,1.9,'Z',12,n=14)
            spindle('ink',(-8,25*s,z+1.16*sign),11,1.3,'Z',n=12)
            spindle('edge',(-7,24*s,z+1.96*sign),6.8,.95,'Z',n=10)
            spindle('star',(-4,25*s,z+2.57*sign),2.6,.62,'Z',n=8,detail=True)
        spar('milk',(16,24,5),(11,33,6),s,1.1,.72,True)
    else:
        fin('under',[(10,-2,0),(12,22,2),(3,40,2),(-18,55,-1),(-14,22,1),(-10,-4,0)],s,1.8,1.1)
        fin('edge',[(10,-2,1.1),(12,22,3),(3,40,3),(-18,55,.2),(-4,24,3.9),(2,0,2)],s,1.1,.9)
        fin('glass',[(0,1,2),(-4,25,4),(-18,55,0),(-15,18,3),(-12,-1,2)],s,1,.5)
        fin('trim',[(10,26,4),(5,36,4),(-10,38,3),(-8,30,4)],s,1.25,.7)
        spar('nickel',(10,1,1),(11,21,4),s,.8,.42,True)
        spar('milk',(-6,2,3),(-16,46,2),s,.62,.32,True)
        spar('steel',(-12,4,2),(-4,22,4),s,.55,.33,True)
    end()


def aft(heavy,s):
    part(('Port' if s<0 else 'Starboard')+' • balancing wing',0,(-21 if heavy else -10,s*(19 if heavy else 11),-2))
    if heavy:
        fin('glass',[(8,0,0),(3,55,-2),(-24,95,-6),(-58,75,-5),(-90,25,-4),(-53,1,-1)],s,2,1.5)
        fin('enamel',[(-3,3,2),(-12,43,1),(-30,76,-2),(-54,66,-2),(-78,26,-1),(-48,12,1)],s,1,1)
        fin('trim',[(-54,55,-1),(-46,72,-1),(-66,62,-2),(-81,30,-2)],s,1,.5)
        fin('edge',[(-33,66,-1),(-53,74,-2),(-88,75,-3),(-71,55,-2)],s,1.4,.52)
        fin('trim',[(-66,68,-1),(-113,82,-3),(-81,63,-1)],s,1,.44)
        spar('ink',(-5,3,1),(-72,63,0),s,2.4,.77)
        for j in range(3):
            spar('nickel',(-26,18,2),(-55+j*15,76+j*3,-1),s,.8,.3,True)
            spar('milk',(-75+j*15,42+j*5,0),(-65+j*15,53+j*5,0),s,1.22,.57,True)
    else:
        fin('glass',[(6,-3,0),(4,21,-2),(-6,39,-4),(-39,51,-8),(-28,21,-5),(-7,0,0)],s,1.55,1)
        fin('enamel',[(4,1,1.6),(2,17,0),(-24,39,-4),(-39,51,-7),(-11,9,0)],s,1,.6)
        fin('trim',[(-16,37,-4),(-25,43,-4),(-32,39,-4),(-26,33,-3)],s,1,.5)
        spar('steel',(3,0,1),(-38,50,-6),s,.95,.33,True)
    end()

def dart():
    part('Dart • turbine thorax',-1,(0,0,0))
    shell('ink',[(-24,0,4,5),(-14,0,13,12),(0,0,16,15),(18,0,11,12),(25,0,6,7)],n=12)
    shell('enamel',[(-19,5,5,4),(-5,6,16,11),(7,6,16,12),(18,6,8,6)],n=12)
    blade('edge',[(-28,20),(-10,12),(13,14),(8,18),(-9,21)],0,4)
    blade('trim',[(-24,20),(-4,20),(9,17),(-9,19)],0,4.4,True)
    for s in (-1,1):
        blade('under',[(-20,3),(-6,9),(9,3),(3,-9),(-13,-5)],s*12,4)
        orb('dark',(3,s*12,8),(7,6,6))
        bearing(5,13,7,s,5)
        spar('trim',(-13,11,4),(4,15,4),s,1.7,.67,True)
        for j in (-1,0,1):
            a=(j*8,10,-5)
            b=(j*11-6,17,-15)
            c=(j*12-16,15,-21)
            spar('steel',a,b,s,1.38,1.1)
            spar('dark',b,c,s,1.26,.42)
            spar('brass',c,(c[0]-4,14,-20),s,.84,.12,True)
            orb('trim',(b[0],b[1]*s,b[2]),(1.47,1.4,1.45),True)
    end()

    part('Dart • binocular helm',0,(17,0,1))
    shell('under',[(-5,0,7,7),(7,1,13,12),(16,1,11,10),(24,-2,4,5)],n=12)
    blade('enamel',[(-5,8),(9,15),(23,11),(27,1),(13,4)],0,9)
    blade('trim',[(2,15),(10,17),(23,11),(10,13)],0,3,True)
    for s in (-1,1):
        eye(13,9,3,s,7.5)
        blade('steel',[(12,-2),(22,-4),(30,-10),(20,-9),(17,-6)],s*7,3)
        spar('ink',(15,4,11),(27,13,20),s,1.5,.83)
        spar('brass',(27,13,20),(34,21,24),s,.92,.32,True)
        orb('star',(27,13*s,20),(1.4,1.5,1.4),True)
    end()
    sting(False)

    part('Dart • articulated waist',0,(-15,0,1))
    shell('ink',[(-30,0,4,4),(-21,0,8,8),(-8,0,10,10),(4,0,8,8)],n=10)
    for j in range(3):
        x=-7.7*(j+1)
        r=10.7-j
        shell('edge' if j==1 else 'enamel',[(x-6,1,r*.81,r*.9),(x,1,r,r),(x+2,1,.84*r,r*.9)],n=8)
        spindle('brass',(x+2,0,1),r*.98,1,'X',n=10,detail=True)
    end()
    part('Dart • pointed tail rudder',3,(-26,0,0))
    shell('under',[(-32,-1,.4,.8),(-20,0,5,6),(-8,0,7.5,8),(2,0,4,4)])
    spindle('trim',(-8,0,0),8,3,'X',n=10)
    blade('edge',[(-32,14),(-20,1),(-10,4),(-16,10)],0,2.7)
    for s in (-1,1):
        fin('enamel',[(-12,4,1),(-30,20,2),(-24,3,1)],s,1.5,.7)
        spar('milk',(-24,5,1),(-30,20,2),s,.92,.24,True)
    end()
    for s in (-1,1):wing(False,s)
    for s in (-1,1):aft(False,s)

def skitter():
    part('Skitter • pressure shell',-1,(0,0,-49))
    shell('dark',[(-63,0,4,6),(-53,1,16,14),(-33,1,24,20),(-10,0,25,21),(23,0,21,19),(39,1,10,11)],n=12)
    # Armored segments overlap a continuous dark belly. The raised center
    # keel and stepped side skirts give a small, grounded enemy a frontal read.
    for j,(x,z,r) in enumerate(((-46,5,20),(-31,8,24),(-15,8,25),(2,7,25),(18,6,22))):
        shell('enamel' if j%2==0 else 'under',[(x-19,z-1,r*.54,r*.37),(x-8,z+1,r,r*.63),(x+6,z,r*.97,r*.72),(x+10,z-1,r*.83,r*.6)],n=10)
        shell('edge',[(x+4,z,.99*r,r*.71),(x+7,z,.98*r,r*.71)],n=10,detail=True)
        blade('brass' if j<4 else 'trim',[(x-9,z+13),(x+7,z+10),(x+7,z+19),(x-14,z+24)],0,5)
        for s in (-1,1):
            blade('under',[(x-14,6),(x+5,15),(x+9,-3),(x-11,-9)],s*(r-2),5,True)
            spar('nickel',(x-5,r-4,14),(x+3,r-1,10),s,1.1,.54,True)
    for s in (-1,1):
        for j in (-1,0,1):bearing(27*j,17 if j else 19,-3,s,7)
        spar('trim',(18,13,19),(3,17,33),s,3,.45)
        spar('steel',(-33,14,13),(-54,18,23),s,3.2,.18)
        spar('edge',(-51,10,5),(-67,16,11),s,3.1,.33)
        blade('trim',[(27,16),(33,12),(30,7),(23,8)],s*18,2,True)
    spindle('steel',(0,0,-19),12,5,'Z',n=10,detail=True)
    end()

    part('Skitter • split mandibles',0,(29,0,1))
    shell('ink',[(-9,-1,10,12),(7,-1,20,16),(17,-3,17,15),(29,-3,9,8)],n=10)
    shell('enamel',[(-4,6,16,12),(10,9,20,13),(20,7,17,11),(32,4,4,5)],n=10)
    blade('edge',[(-5,17),(11,33),(16,22),(34,10),(24,11)],0,7)
    blade('trim',[(10,32),(13,32),(31,10),(17,19)],0,4,True)
    for s in (-1,1):
        eye(19,13,5,s,6.3)
        orb('lamp',(13,18*s,-3),(3.1,3.2,3.3),True)
        spar('ink',(12,14,15),(23,25,26),s,1.96,.77)
        spar('brass',(23,25,26),(39,29,24),s,.88,.27)
        spar('dark',(13,15,-9),(32,22,-10),s,6,4)
        spar('trim',(32,22,-10),(46,14,-5),s,4.8,2.5)
        spar('milk',(46,14,-5),(47,5,2),s,2.7,.1)
        bearing(20,15,-9,s,5,'steel',True)
        spar('milk',(21,9,-12),(30,6,-18),s,3.4,.3,True)
    # Acid gland visible between the opened mandibles.
    spindle('steel',(26,0,-2),6.5,9,'X',5,n=9)
    spindle('trim',(32,0,-2),5.3,4,'X',4.4,n=9,detail=True)
    orb('lamp',(34,0,-2),(6,4,4))
    end()

    for s in (-1,1):
        for j in (-1,0,1):
            tag=('Port' if s<0 else 'Starboard')+' '+('hind','mid','fore')[j+1]
            part(tag+' • femur',-1,(27*j,17*s,-52))
            orb('dark',(0,0,0),(6.8,6.6,6.5))
            shell('under',[(-1,0,5,5),(10,1,6.4,6),(24,0,5,5),(27,0,4,4)],n=7)
            blade('enamel',[(3,3),(8,9),(20,10),(28,2),(14,2)],0,9)
            blade('edge',[(13,9),(21,11),(26,6),(18,8)],0,7,True)
            spindle('brass',(8,0,0),6,2,'X',n=8,detail=True)
            spar('steel',(3,4,-2),(23,4,-2),s,1.25,.93,True)
            end()
            part(tag+' • hooked shin',-1,(45*j,37*s,-41))
            orb('ink',(0,0,0),(6.2,6.32,6.22))
            spindle('trim',(0,0,0),4.5,13,'Y',n=8)
            spindle('dark',(0,0,0),2.3,14,'Y',n=7,detail=True)
            shell('under',[(0,0,4,4),(7,1,5.4,6.2),(21,1,4,3.8),(33,0,2.8,2.7)],n=7)
            blade('enamel',[(-3,5),(5,12),(22,7),(31,1),(14,1)],0,6)
            blade('edge',[(5,9),(7,12),(21,7),(14,7)],0,6.4,True)
            spindle('brass',(25,0,.7),4,3,'X',n=7,detail=True)
            rod('trim',(29,0,0),(38,0,0),3.2,.23,n=7)
            end()


def kite():
    part('Kite • keel and engine bay',-1,(0,0,0))
    shell('ink',[(-38,0,12,12),(-26,0,23,18),(-9,-2,26,25),(18,-2,25,24),(33,2,20,18),(39,4,12,13)],n=12)
    shell('enamel',[(-36,10,8,7),(-20,10,23,15),(3,13,24,19),(18,10,19,16),(30,11,11,10)],n=12)
    blade('edge',[(-30,30),(-23,35),(5,36),(26,19),(-20,20)],0,9)
    blade('under',[(-51,47),(-16,23),(4,27),(-9,39)],0,5)
    blade('trim',[(-55,47),(-27,42),(-11,39),(-15,44)],0,5)
    for s in (-1,1):
        spar('brass',(-17,17,16),(16,15,15),s,6,5)
        spar('trim',(-17,17,16),(-11,17,16),s,7,6,True)
        bearing(6,20,11,s,8)
        bearing(-22,21,-3,s,7,'steel')
        # Tabby plate vents overlap on a dark backing.
        blade('under',[(-27,2),(-15,11),(23,9),(17,-12),(-18,-13)],s*22,4)
        for j in range(4):
            x=j*8-18
            blade('trim' if j==3 else 'glass',[(x,9),(x+8,10),(x+3,-7),(x-1,-8)],s*25,3,True)
            spar('nickel',(x+2,27,6),(x-1,27,-6),s,.76,.42,True)
    end()
    part('Kite • moth helm',0,(29,0,1))
    shell('dark',[(-11,0,13,12),(3,2,21,21),(17,1,20,19),(34,0,10,12)],n=12)
    shell('enamel',[(-3,10,11,12),(8,12,19,14),(25,10,15,11),(39,7,5,6)],n=10)
    blade('edge',[(-1,22),(11,29),(24,23),(44,9),(31,9)],0,6)
    blade('trim',[(15,27),(25,24),(45,8),(30,15)],0,6.5,True)
    for s in (-1,1):
        eye(23,15,3,s,10.5)
        blade('trim',[(11,-1),(27,-9),(41,-21),(31,-18),(15,-13)],s*12,5)
        blade('milk',[(23,-7),(36,-8),(48,-15),(34,-13)],s*10,2.3,True)
        spar('ink',(15,8,21),(12,26,42),s,2.1,1.4)
        spar('trim',(12,26,42),(-7,46,55),s,1.72,.33)
        for j in range(5):
            a=(15-4*j,24+4*j,39+3*j)
            spar('edge',a,(a[0]+12,a[1]+4,a[2]+8),s,1.5,.32,True)
    spindle('brass',(33,0,-4),6,12,'X',4,n=8)
    spindle('lamp',(39,0,-4),3.6,1,'X',n=8)
    end()
    sting(True)
    part('Kite • counterweight',0,(-27,0,1))
    shell('ink',[(-59,1,5,7),(-43,2,14,14),(-22,0,21,21),(4,1,18,17)],n=10)
    for j in range(3):
        x=-16*(j+1);r=19.9-j*2.4
        shell('enamel' if j!=1 else 'glass',[(x-10,1,.76*r,.83*r),(x,2,r,1.04*r),(x+9,1,r,.91*r)],n=10)
        spindle('trim',(x+7,0,1),r*1.03,3,'X',r*1.04,n=10)
        blade('edge',[(x-18,24),(x-10,14),(x+8,10),(x+7,20)],0,3.7,True)
    end()

    part('Kite • forked rudder',3,(-48,0,0))
    shell('dark',[(-43,3,3,4),(-23,1,10,12),(-7,0,12,11),(3,0,8,9)],n=10)
    for s in (-1,1):
        fin('enamel',[(-2,5,4),(-15,23,13),(-42,38,18),(-37,12,3),(-20,4,3)],s,3,2)
        fin('trim',[(-25,33,17),(-46,40,18),(-39,24,12)],s,1.3,1)
        spar('brass',(-1,6,-1),(-32,20,-12),s,2.9,1.36,True)
        spar('edge',(-16,13,11),(-38,25,16),s,1.9,.63,True)
    spindle('steel',(-33,0,1),8,12,'X',9,n=8)
    spindle('star',(-40,0,1),5,3,'X',n=8)
    end()
    for s in (-1,1):wing(True,s)
    for s in (-1,1):aft(True,s)
    for s in (-1,1):
        part(('Port' if s<0 else 'Starboard')+' • ventral clutch',0,(-2,s*29,-14))
        shell('ink',[(-32,0,5,6),(-16,0,12,11),(22,0,10,12),(33,0,7,7)],n=10)
        shell('enamel',[(-25,5,6,5),(-12,6,13,10),(17,6,11,8),(27,5,7,4)],n=10)
        spindle('trim',(23,0,1),11.5,3,'X',11,n=10)
        spindle('dark',(30,0,0),8.7,8,'X',n=10)
        spindle('lamp',(34,0,0),6,2,'X',n=10)
        spindle('ink',(35,0,0),2,2,'X',n=8,detail=True)
        for j in (-1,0,1):
            x=j*15
            spindle('steel',(x,0,-9),6.6,9,'Z',n=9)
            orb('under',(x,0,-17),(8,8,11))
            spindle('trim',(x,0,-21),8.25,3,'Z',n=9)
            orb('lamp',(x,0,-26),(6,6,6))
            spindle('brass',(x,0,-28),3.9,6,'Z',n=7,detail=True)
        spar('nickel',(-27,9,-2),(17,12,-3),s,1.7,1,True)
        blade('edge',[(-26,13),(-18,5),(19,3),(10,11)],s*10,4,True)
        end()

take={}
for line in (QA/'Wildsignal.tsv').read_text(encoding='ascii').splitlines():
    v,frame,i,parent,*floats=line.split()
    take[int(v),int(frame),int(i)]=(int(parent),tuple(map(float,floats)))
for variant,builder in enumerate((dart,skitter,kite),1):
    for low in (False,True):
        keys,mats=colors(variant)
        coll=bpy.data.collections.new(styles[variant]+(' | far' if low else ' | near'))
        scene.collection.children.link(coll)
        coll.hide_viewport=coll.hide_render=low
        rig=bpy.data.objects.new(styles[variant],None)
        coll.objects.link(rig)
        rig.empty_display_type='CIRCLE'
        rig.empty_display_size=5
        rig.location=((0,-180,55),(0,-180,-35),(0,110,-10))[variant-1]
        rig.rotation_euler.z=(.59,.64,.49)[variant-1]
        rig['notes']='Frames 18–38 prime, 39 fire, 40–56 dive/pounce, 57–69 land, 70–82 react, 83–90 fold.'
        joints=[]
        builder()
        assert len(joints)==(11,14,13)[variant-1]
        for j,ob in enumerate(joints):
            for frame in range(90):
                parent,(x,y,z,pitch,yaw,roll)=take[variant,frame,j]
                assert ob['owner_link']==parent,(ob.name,parent)
                ob.location=x,y,z
                ob.rotation_euler=tuple(math.radians(k) for k in (-roll,-pitch,yaw))
                ob.keyframe_insert('location',frame=frame+1)
                ob.keyframe_insert('rotation_euler',frame=frame+1)
        records=[r for r in catalog if r['actor']==variant and r['lod']==int(low)]
        print('Rig',variant,'low' if low else 'full',len(records),'joints',sum(r['triangles'] for r in records),'triangles',flush=True)
(QA/'Wildsignal.json').write_text(json.dumps(catalog,indent=1),encoding='utf-8')
scene.frame_start=1
scene.frame_end=90
scene.frame_set(1)
for title,t in [('Prime',18),('Discharge',39),('Arrival',57),('Hit',70),('Fold',83)]:
    scene.timeline_markers.new(title,frame=t)

scene.render.fps=30
scene.render.engine='BLENDER_WORKBENCH'
scene.render.resolution_x=1728
scene.render.resolution_y=972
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
scene.view_settings.exposure=.82
cam=bpy.data.objects.new('Wildsignal',bpy.data.cameras.new('Wildsignal'))
scene.collection.objects.link(cam)
scene.camera=cam
cam.location=(900,0,378)
cam.rotation_euler=(Vector((0,-18,-15))-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.type='ORTHO'
cam.data.ortho_scale=635
cam.data.clip_end=3000
scene.render.filepath='//../Saved/Release13/Insignia/Wildsignal.png'
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            view=area.spaces.active
            view.clip_end=3300
            view.region_3d.view_perspective='CAMERA'
            view.shading.color_type='MATERIAL'
            view.overlay.show_overlays=False
bpy.context.view_layer.update()
bpy.ops.wm.save_as_mainfile(filepath=str(ART/'Wildsignal.blend'),compress=True)
bpy.ops.render.render(write_still=True)

