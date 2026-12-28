"""Fluxfall | Six hard-shell cuirasses for the fitting room.
Run with Blender 5.3 in background mode. Every part stays selectable.
1 unit = 1cm. Local +X forward, +Z up. All exports use front clock winding.
"""
import bpy,bmesh
import math,sys
from pathlib import Path
from mathutils import Vector,Matrix
from math import cos,sin,pi,radians
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
TRI=HERE.parent/'Content'/'Models'
POR=HERE.parent/'Content'/'Portraits'
TRI.mkdir(parents=True,exist_ok=True)
POR.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.unit_settings.length_unit='CENTIMETERS'
scene.world=bpy.data.worlds.new('Shipyard')
scene.world.color=(.016,.025,.039)
scene.render.fps=30
scene.frame_end=180
roster=['Reef','Skiff','Lantern','Ballast','Tideslip','Foundry']
swatches=[
 ('159f94','113e4f','89ead6','f1bd65','41ecff'),
 ('eb6222','622a21','ffc377','ebe9cd','ff3418'),
 ('7d4fb8','342757','d4a5fd','daad5d','64f4ff'),
 ('db9d29','61421b','f9d983','e1d9b7','ff3e19'),
 ('56abd4','123864','d3f6ff','f5f5ed','55eeff'),
 ('d82d29','531c2a','f87a48','efb241','ff3514')]
def mat(name,key,metal=.55,rough=.29,glow=0):
    m=bpy.data.materials.new(name)
    srgb=list(bytes.fromhex(key));m['rgb']=srgb
    base=[(v/255)**2.2 for v in srgb]+[1]
    m.diffuse_color=base
    m.use_nodes=True
    n=m.node_tree.nodes.get('Principled BSDF')
    n.inputs['Base Color'].default_value=base
    n.inputs['Metallic'].default_value=metal
    n.inputs['Roughness'].default_value=rough
    if glow:
        n.inputs['Emission Color'].default_value=base
        n.inputs['Emission Strength'].default_value=glow
    return m
carbon=mat('Counterweave','101b2a',.18,.63)
ink=mat('Gasket','080e18',.05,.75)
steel=mat('Burnished steel','627e95',.79,.24)
silver=mat('Bead blast','bcd1d5',.65,.27)
blue=mat('Frame blue','263747')
side=(-1,1)
def close(g,label,m,b=.12,tip=None):
    bmesh.ops.recalc_face_normals(g,faces=list(g.faces))
    if b:
        bmesh.ops.bevel(g,geom=list(g.edges),offset=b,segments=1,affect='EDGES',clamp_overlap=True)
        bmesh.ops.recalc_face_normals(g,faces=list(g.faces))
    if tip:
        for v in g.verts:v.co=tip(v.co)
    shape=bpy.data.meshes.new(label)
    g.to_mesh(shape);g.free();shape.update()
    shape.materials.append(m)
    o=bpy.data.objects.new(label,shape)
    coll.objects.link(o);o.parent=pivot
    return o
def block(m,pos,size,b=.28,label='Retainer',rx=0):
    g=bmesh.new()
    bmesh.ops.create_cube(g,size=1.)
    R=Matrix.Rotation(radians(rx),3,'X')
    for v in g.verts:v.co=Vector(pos)+R@Vector([v.co[i]*size[i] for i in range(3)])
    return close(g,label,m,b)
def bar(m,a,b,r,r2=None,k=10,label='Torque pin',chamfer=.09):
    a,b=Vector(a),Vector(b)
    g=bmesh.new()
    bmesh.ops.create_cone(g,cap_ends=True,cap_tris=False,segments=k,depth=(b-a).length,radius1=r,radius2=r if r2 is None else r2)
    R=(b-a).normalized().to_track_quat('Z','Y')
    for v in g.verts:v.co=R@v.co+(a+b)*.5
    return close(g,label,m,chamfer)
def disk(m,x,y,z,depth,r,k=12,r2=None,tag='Socket',b=.1):
    return bar(m,(x-depth/2,y,z),(x+depth/2,y,z),r,r2,k,tag,b)
def facet(m,front,depth,contour,b=.3,hand=1,tilt=.23,tag='Scale'):
    # Roll each plate around the rib cage. Broad panels use a tapered plane
    # and a second stepped outer facet. Mirrored parts keep positive scales.
    g=bmesh.new()
    rings=[[g.verts.new((front-d-tilt*abs(y),y*hand,z)) for y,z in contour] for d in (0,depth)]
    g.faces.new(rings[0]);g.faces.new(rings[1])
    for j in range(len(contour)):
        g.faces.new((rings[0][j-1],rings[0][j],rings[1][j],rings[1][j-1]))
    return close(g,tag,m,b)
def rivet(x,y,z,size=1.):
    disk(ink,x,y,z,.51*size,1.06*size,10,None,'Washer',0)
    disk(silver,x+.37*size,y,z,.4*size,.73*size,6,None,'Captive bolt',0)
    disk(carbon,x+.596*size,y,z,.123*size,.33*size,6,None,'Drive',0)
def shell():
    # Collar, wraparound back support, rib latches and abdominal flaps.
    for h in side:
        facet(carbon,28.4,9.2,[(0,5),(16,5),(23,12),(23,25),(20,40),(12,45),(0,40)],.63,h,.39,'Ceramic underlay')
        block(ink,(1,h*17,39),(40,7.4,6),1.17,'Shoulder strap',-12*h)
        block(stain,(15.8,h*17,39.5),(16,8,6.6),1.3,'Clavicle guard',-12*h)
        block(body,(13.6,h*17,42),(7.5,8.3,3.2),.51,'Lining key',-12*h)
        block(steel,(8,h*17,42.2),(2.5,7.7,1.9),.24,'Ratchet',-12*h)
        block(ink,(-6,h*17,41),(13,7.9,4.5),.66,'Flex webbing',-12*h)
        for j in range(3):block(steel,(-10+j*3.5,h*17,43),(1.38,8,1.1),.12,'Web index',-12*h)
        for z in [14,21,28]:
            block(ink,(1,h*22,z),(38,5,5),1,'Gusset')
            block(stain,(9,h*23.2,z),(19,5,4.2),.6,'Rib strut')
            block(steel,(3,h*25.4,z),(3,1.5,4),.24,'Rib catch')
        block(blue,(-15,h*11,21),(8,24,33),1.4,'Back support',-7*h)
        block(steel,(-19,h*16,28),(3,5,19),.7,'Sling clip')
        block(stain,(-20,h*11,21),(3.5,7,22),.7,'Power spine')
        for z in range(14,30,4):block(body,(-22,h*11,z),(1.1,6.2,1.8),.19,'Rear baffle')
        for j in range(3):
            A=6+4.9*j
            facet(blue if j==0 else stain,31.2+.29*j,4,[(0,A-3),(12,A-1),(19,A+3),(18,A+7),(0,A+3)],.37,h,.35,'Belly louvre')
            facet(body if j==1 else steel,31.5+.32*j,1.15,[(1,A-1.9),(12,A),(17,A+2.6),(12,A+1.25),(1,A-.22)],.16,h,.35,'Louvre edge')
            rivet(28.1+.31*j,11*h,A+1.28,.63)
    block(blue,(-18,0,23),(6.8,11,37),1.15,'Spinal keeper')
    block(ink,(-21.75,0,23),(2.65,6.8,30),.77,'Insulation')
    for j in range(7):
        block(glow if j>=4 else silver,(-23.1,0,11+j*4.),(.72,5.6,1.62),.2,'Lining counter')
    # Centerline beneath each hero-specific facade.
    for h in side:
        facet(steel,31.5,5.4,[(0,13),(12,14),(24,24),(19,41),(14,44),(0,37)],.47,h,.27,'Throat')
        facet(stain,32.7,4.5,[(0,14),(11,15),(23,25),(19,39),(14,42),(0,35.9)],.54,h,.27,'Faceplate')
        bar(silver,(30.7,0,36.8),(27.6,14*h,43.6),.82,label='Neck lip')
        bar(ink,(30.,0,36.1),(27.,14*h,42.9),1.12,label='Neck gasket')
def lens(y,z,x,r,outer=12):
    for m,d,scale,k in [(ink,-1.7,1.16,outer),(bright,-.84,1.04,outer),(carbon,.05,.87,outer),(edge,.63,.67,outer),(ink,1.1,.57,outer),(glow,1.58,.44,outer)]:
        disk(m,x+d,y,z,1.45,r*scale,k,r*scale*.89,'Iris',.11)
    for j in range(4):
        ang=pi/4+j*pi/2
        rivet(x-.24,y+cos(ang)*r*.86,z+sin(ang)*r*.86,.52)
def gill(y,z,ang,h):
    block(ink,(32.2,h*y,z),(1.61,6.5,8.1),.4,'Breather',ang*h)
    for j in range(4):
        j-=1.5
        block(edge if abs(j)>1 else steel,(33,h*(y-1.72*j*sin(radians(ang))),z+1.72*j*cos(radians(ang))),(1.24,5.2,.69),.16,'Slat',ang*h)
def reef():
    # Two overlapping fans of ceramic shell plates direct hits away from the heart.
    for h in side:
        facet(body,34.8,6,[(1,19),(9,21),(22,17),(25,29),(21,43),(14,47),(5,36)],.65,h,.29,'Mantle')
        for j in range(3):
            y=7.8+6.2*j
            z=39+j*1.58
            facet(edge if j==1 else body,36-j*.66,4,[(y-4,z-5),(y-2,z+2),(y+1,z+4),(y+5,z+3),(y+6,z-6),(y+5,z-13),(y+2,z-15)],.48,h,.28,'Reef scale')
            facet(bright,36.72-j*.66,1.1,[(y-2,z+1.35),(y+1,z+3.6),(y+5,z+2.55),(y+5,z+1.22),(y+.85,z+2.14)],.19,h,.28,'Tidal lip')
            rivet(35.65-j*.66-.28*(y+.8),h*(y+.8),z-1,.96)
        for j in range(3):
            z=13+j*4.75
            facet(body,35+.73*j,3.7,[(1,z-4),(17,z+.7),(23,z+6),(20,z+7.1),(2,z+1.4)],.49,h,.26,'Lateral shell')
            facet(bright if j==2 else edge,35.53+.73*j,1,[(2,z-3),(17,z+1.5),(20.5,z+5),(17,z+3.2),(2,z-1.55)],.14,h,.26,'Parry rim')
    # Deep vertical shield, glowing inward-pointing anchor.
    for q,s,m in [(37.6,1,ink),(38.4,.9,bright),(39,.75,stain),(39.6,.58,glow)]:
        facet(m,q,2.4,[(0,22-13*s),(-9*s,22+1*s),(-8.2*s,22+9.1*s),(0,22+12*s),(8.2*s,22+9.1*s),(9*s,22+1*s)],.37,1,0,'Reef crest')
    facet(body,40,1.35,[(0,18),(-3.4,24),(-2.4,26),(0,23.5),(2.4,26),(3.4,24)],.19,1,0,'Inlay')
def skiff():
    # Swept shoulder vanes and two thrust chambers.
    for h in side:
        for j in range(3):
            z=35-j*7
            facet(ink,34.2+j*.6,5,[(2,z-8),(14,z-6),(30-j*2,z+13),(14,z+6),(6,z)],.29,h,.32,'Vane seal')
            facet(body,35.2+j*.6,4.8,[(3,z-6.7),(14,z-4),(30-j*2,z+11),(14,z+4),(6,z-1)],.34,h,.3,'Swept stabilizer')
            facet(edge if j<2 else bright,35.94+j*.6,1,[(9,z-2),(14,z-1.1),(27-j*2,z+8),(19,z+4.5),(13,z+1)],.13,h,.3,'Heat tile')
        facet(stain,36,6,[(7,20),(16,28),(24,29),(21,12),(12,8)],.7,h,.25,'Engine pod')
        bar(steel,(31.,h*12,10.),(29,h*19,22.),3.5,3.,10,'Intake')
        for j in range(3):
            p=Vector((31-j*.43,h*(12+j*1.7),10+j*3.))
            bar(body if j==1 else ink,p,p+Vector((-.28,h*.82,1.5)),3.96,3.65,10,'Vector baffle')
        gill(14.1,22.9,-28,h)
        facet(bright,38,4,[(1,14),(6,18),(10,35),(1,29)],.41,h,.23,'Brake fin')
        rivet(37.2,4*h,23,.91)
    for j in range(4):
        block(glow if j<3 else silver,(37.7,0,15+4.5*j),(3.5,3,2.41),.47,'Ladder')
def lantern():
    # Central energy vessel with an orbit of offset focus crystals.
    for h in side:
        facet(body,34,4,[(3,29),(19,45),(24,36),(20,27),(8,19)],.51,h,.25,'Aether mantle')
        for j in range(3):
            y=16+j*4
            a=(26.2,y*h,25.5-j*2)
            b=(24.1,(y+1)*h,49.5-j*3)
            bar(stain,a,b,2.15,.88,6,'Prism rail')
            bar(edge,(25,y*h,37-j*2),b,1.03,.67,6,'Cut prism')
            bar(bright,(25.4,y*h,37-j*2),(25.26,y*h,39-j*2),1.85,1.6,6,'Clasp')
        for j in (0,1):
            path=[(4,11),(7+j*4,16),(15+j*4,29),(17+j*4,38),(13+j*4,42)]
            for a,b in zip(path,path[1:]):
                p,q=[(35-.20*y,h*y,z) for y,z in (a,b)]
                bar(bright if j==0 else body,p,q,1.37,1,8,'Toroid')
        block(body,(30,14*h,15),(3.9,11,8),1.44,'Vector housing',22*h)
        rivet(32.1,15*h,15,1.34)
    lens(0,24,36.8,11.2,12)
    for j in range(12):
        a=pi/6*j
        block(glow if j%3==0 else edge,(36.72,13*cos(a),24+13*sin(a)),(2.3,3.62 if j%3==0 else 2.1,1.15),.22,'Gimbal',math.degrees(a))
    disk(bright,39,0,24,.66,3.89,4,3.46,'Alchemical anchor')
    disk(stain,39.6,0,24,1.12,2.52,4,1.62,'Cut lens')
def ballast():
    # Deep, square naval armor. Three locking dogs engage the central belt.
    for h in side:
        facet(stain,35.8,6,[(0,15),(1,34),(17,45),(22,43),(24,23),(20,13)],.72,h,.22,'Armored bay')
        facet(body,36.6,5.5,[(2,24),(2,32),(15,43),(23,43),(24,27),(17,24)],.56,h,.21,'Hull')
        facet(edge,37.1,1.3,[(6,32),(15,40),(22,40),(21,36),(16,36)],.19,h,.21,'Anti-skid')
        for j in range(4):
            block(ink,(31.7+(3-j)*.5,h*(11+j*3.45),30.9),(3.8,2.5,7),.37,'Deep vent',-15*h)
        for j in range(3):
            bar(blue,(27,h*(21+j*.2),11+4.6*j),(30,h*(16+j*.1),12+4.6*j),2.15,2,8,'Stopper')
            block(edge,(30.8,18*h,12+4*j),(3.5,7.1,2.7),.35,'Locking dog')
        block(bright,(32.3,13.11*h,18),(4,5,13),.76,'Hinge')
        for j in range(3):rivet(34.26,13*h,13.5+j*4.,1.05)
        rivet(32.6,20*h,39.1,1.25)
    block(ink,(35,0,23),(6,20,20),1.7,'Damper')
    block(bright,(37,0,23),(4.55,17,17),1.46,'Gilt keeper')
    block(stain,(39,0,23),(2.6,14,14),1.15,'Anchor bed')
    for h in side:
        block(edge,(40.93,3.5*h,21.7),(1.12,2.41,7.6),.27,'Anchor',-46*h)
        rivet(40.87,4.62*h,27,.82)
    block(glow,(40.97,0,24.7),(1.43,2.55,8.4),.29,'Anchor stem')
def tideslip():
    for h in side:
        # Long swept fins grow higher towards the outside of the shoulder.
        facet(body,35,6,[(1,18),(8,30),(25,47),(22,23),(14,17)],.4,h,.26,'Hydrofoil')
        for j in range(3):
            y=15+4.2*j
            facet(stain,33.1,5.5,[(y-8,23-j*3),(y+7,47-j*3.2),(y+4,31-j*3),(y-3,18-j*2)],.27,h,.31,'Fin bed')
            facet(edge if j!=1 else body,34.6,4.6,[(y-8,23-j*3),(y+6,47-j*3.2),(y+2,31-j*3),(y-3,19-j*2)],.3,h,.29,'Glass fin')
            facet(glow,35,.8,[(y-6,23-j*3),(y+3,40-j*3.2),(y,31-j*3)],.1,h,.28,'Ice edge')
        for j in range(3):
            z=11+6.65*j
            facet(stain if j==0 else body,36.2+.42*j,4,[(0,z-6),(13,z+1),(19,z+10),(8,z+5),(0,z+1)],.33,h,.22,'Cascade')
            facet(bright,36.87+.42*j,1.2,[(1,z-4),(12,z+2),(16,z+7),(9,z+3),(1,z-1)],.19,h,.22,'Spray')
        for j in range(3):
            rivet(34.11+j*.42,12*h,15+6.5*j,.9)
    for m,x,w,z in [(silver,37.5,6.55,29),(ink,38.3,5.16,29),(glow,39,3.72,29)]:
        facet(m,x,2,[(0,z+1.32*w),(-w,z),(0,z-2.48*w),(w,z)],.22,1,0,'Keel')
def foundry():
    # Pressure cylinders with exposed fuel lines and a mechanical dial.
    for h in side:
        facet(body,34,4.76,[(0,17),(1,35),(17,45),(22,42),(18,19),(13,12)],.58,h,.23,'Heat shield')
        for j in range(5):
            z=13+5.*j
            block(ink,(34.,8*h,z),(4.2,6.6,3.87),.46,'Exhaust')
            block(bright if j==3 else steel,(36.15,8*h,z),(2.31,6,1.51),.23,'Heatsink')
        y=18*h
        bar(ink,(29,y,10),(29,y,42),5.1,5.1,12,'Pressure bottle')
        bar(body,(29,y,13),(29,y,39),5.7,5.78,16,'Accumulator',.61)
        for j in [13,19,34,39]:
            bar(bright if j in (19,34) else steel,(29,y,j-1),(29,y,j+1),6.2,6.2,12,'Collar')
        block(stain,(34.3,y,27),(1.85,5.6,12),.67,'Sight glass')
        for j in range(4):block(glow if j<3 else carbon,(35.1,y,23+j*2.6),(1.9,3.37,1.44),.21,'Pressure level')
        path=[(30,y,42),(31,y,46),(34,h*12,46),(36,h*10,39),(36,h*7,34)]
        for a,b in zip(path,path[1:]):bar(bright,a,b,1.33,1.4,10,'Fuel line')
        block(steel,(35,h*5,12.7),(4,5.8,8),.8,'Lower lock')
        for j in range(2):rivet(37,h*5,11+j*3,1)
    lens(0,25,36.92,8.63,10)
    bar(silver,(39.6,-.43,24),(39.6,3.85,28.4),.61,.19,7,'Needle',.03)
    disk(ink,40.,0,25,.86,1.7,10)
def export(key,pivot,coll):
    rows=[]
    pts=[]
    cols=set()
    inv=pivot.matrix_world.inverted()
    for o in sorted(coll.objects,key=lambda o:o.name):
        if o.type!='MESH':continue
        mesh=o.data
        mesh.calc_loop_triangles()
        M=inv@o.matrix_world
        for tr in mesh.loop_triangles:
            c=tuple(mesh.materials[tr.material_index]['rgb']);cols.add(c)
            p=[M@mesh.vertices[i].co for i in tr.vertices]
            if (p[1]-p[0]).cross(p[2]-p[0]).length<1e-4:continue
            pts.extend(p)
            # Origin z24 at collar center, design facing +X.
            points=[(v.x,v.y,v.z-24) for v in (p[0],p[2],p[1])]
            rows.append('%d %d %d '%c+' '.join('%.4f'%q for pt in points for q in pt))
    ex=[(round(min(p[j] for p in pts),2),round(max(p[j] for p in pts),2)) for j in range(3)]
    assert len(rows)<27000,(key,len(rows))
    assert len(cols)<=10,(key,len(cols))
    print('Export',key,len(rows),len(cols),ex,flush=True)
    (TRI/(key+'.tri')).write_text('\n'.join(rows)+'\n',encoding='ascii',newline='\n')
# Keep the six original masters separately reproducible. Importers can reuse
# the unchanged metric base and export code without overwriting those files.
if __name__=="__main__":
    objects=[]
    for i,make in enumerate([reef,skiff,lantern,ballast,tideslip,foundry]):
        title=roster[i]
        coll=bpy.data.collections.new(title)
        scene.collection.children.link(coll)
        pivot=bpy.data.objects.new(title+' station',None)
        coll.objects.link(pivot)
        body,stain,edge,bright,glow=[mat(title+' '+n,v,.43 if j!=3 else .71,.26,2.6 if j==4 else 0) for j,(n,v) in enumerate(zip(['Enamel','Shadow','Rim','Trim','Signal'],swatches[i]))]
        shell();make()
        bpy.context.view_layer.update()
        export('plate%d'%(i+1),pivot,coll)
        objects.append((pivot,coll))
    for i,(p,c) in enumerate(objects):
        p.location=(0,86*(i%3-1),34 if i<3 else -34)
        for f,deg in [(1,-18),(46,72),(91,162),(136,252),(181,342)]:
            p.rotation_euler.z=radians(deg)
            p.keyframe_insert(data_path='rotation_euler',index=2,frame=f)
    scene.frame_set(1)
    scene.render.engine='BLENDER_WORKBENCH'
    scene.render.resolution_percentage=100
    scene.render.resolution_x=2010
    scene.render.resolution_y=1060
    scene.render.image_settings.file_format='PNG'
    scene.render.film_transparent=False
    sh=scene.display.shading
    sh.light='STUDIO'
    sh.color_type='MATERIAL'
    sh.show_cavity=True
    sh.cavity_type='BOTH'
    sh.show_shadows=True
    sh.show_object_outline=False
    sh.show_specular_highlight=True
    sh.background_type='WORLD'
    scene.view_settings.view_transform='Standard'
    cam=bpy.data.objects.new('Armor rotation',bpy.data.cameras.new('Fitting room'))
    scene.collection.objects.link(cam)
    scene.camera=cam
    cam.location=(742,0,90)
    cam.rotation_euler=(Vector((0,0,22))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.type='ORTHO'
    cam.data.ortho_scale=260
    cam.data.clip_end=2000
    scene.render.filepath='//Tailor.png'
    def light(name,pos,power,color,width):
        d=bpy.data.lights.new(name,'AREA')
        d.energy=power;d.color=color;d.shape='DISK';d.size=width
        o=bpy.data.objects.new(name,d)
        scene.collection.objects.link(o)
        o.location=pos
        o.rotation_euler=(Vector((0,0,24))-o.location).to_track_quat('-Z','Y').to_euler()
    light('Key',(140,-68,120),549000,(1,.91,.82),80)
    light('Fill',(72,142,40),370000,(.52,.75,1),94)
    light('Edge',(-62,0,124),640000,(.26,.64,1),90)
    for screen in bpy.data.screens:
        for a in screen.areas:
            if a.type=='VIEW_3D':
                sv=a.spaces.active
                sv.clip_end=2000
                sv.region_3d.view_perspective='CAMERA'
                sv.shading.color_type='MATERIAL'
                sv.overlay.show_overlays=False
    bpy.context.view_layer.update()
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Tailor.blend'))
    bpy.ops.render.render(write_still=True)
