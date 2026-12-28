"""Drift landmarks. Run from Blender with -b -t 1 -P Drift.py, or regular Python for exports."""
import sys
from pathlib import Path
from math import pi,tau,sin,cos,sqrt,radians
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
OUT=HERE.parent/'Content'/'Models'
palette=dict(ink='132033',metal='50637a',silver='bacadc',cream='eee5c8',sea='178782',teal='11535a',
              amber='ff9d27',mint='ffebaa',port='d57b27',glass='193748',orange='ed5b19',red='a62927',
              fire='ff480f',brass='d29839',edge='f4d478',blue='1b4699',night='2d2960',ice='ffebfc',light='ffdded')

def add(a,b):return tuple(i+j for i,j in zip(a,b))
def sub(a,b):return tuple(i-j for i,j in zip(a,b))
def mul(a,s):return tuple(i*s for i in a)
def dot(a,b):return sum(i*j for i,j in zip(a,b))
def unit(v):return mul(v,1/sqrt(dot(v,v)))
def cross(a,b):
    x,y,z=a;u,v,w=b
    return y*w-z*v,z*u-x*w,x*v-y*u
def rot(v,axis,t):
    a,b,c=v
    if axis==0:return a,b*cos(t)-c*sin(t),b*sin(t)+c*cos(t)
    if axis==1:return a*cos(t)+c*sin(t),b,c*cos(t)-a*sin(t)
    return a*cos(t)-b*sin(t),a*sin(t)+b*cos(t),c
X,Y,Z=(1,0,0),(0,1,0),(0,0,1)
sides=(-1,1)
models={}
def part(name,pivot=(0,0,0)):
    global current,offset,spin
    current=models[name]=[]
    offset=pivot;spin=0
def solid(label,mat,verts,faces):
    pts=[sub(rot(p,0,spin),offset) for p in verts]
    # Orient each closed primitive by signed volume. Caps and sides use matching edge winding.
    vol=sum(dot(pts[f[0]],cross(pts[f[i]],pts[f[i+1]])) for f in faces for i in range(1,len(f)-1))
    assert abs(vol)>1e-6,(label,mat,vol)
    current.append((label,mat,pts,faces if vol>0 else [f[::-1] for f in faces]))
def loft(label,mat,rings,closed=False):
    n=len(rings[0]);m=len(rings)
    assert all(len(r)==n for r in rings)
    faces=[]
    if not closed:faces=[tuple(reversed(range(n))),tuple(range(n*(m-1),m*n))]
    for k in range(m if closed else m-1):
        a,b=n*k,n*((k+1)%m)
        faces.extend((a+i,a+(i+1)%n,b+(i+1)%n,b+i) for i in range(n))
    solid(label,mat,[v for r in rings for v in r],faces)
def beam(mat,a,b,r,end=None,n=8,label='Strut',twist=0):
    d=unit(sub(b,a));u=unit(cross(d,Z if abs(d[2])<.9 else X));v=cross(d,u)
    def loop(p,r):
        return [add(p,add(mul(u,r*cos(k*tau/n+twist)),mul(v,r*sin(k*tau/n+twist)))) for k in range(n)]
    loft(label,mat,[loop(a,r),loop(b,r if end is None else end)])
def hub(mat,p,r,l,n=12,axis=X,label='Bearing'):
    d=mul(axis,l/2);beam(mat,sub(p,d),add(p,d),r,n=n,label=label)
def rim(mat,p,r,w,depth,n=20,axis=0,arc=(0,tau),label='Race'):
    sealed=arc==(0,tau)
    def v(a,t,rad):
        q=(t,rad*cos(a),rad*sin(a))
        return add(p,q if axis==0 else (q[1],q[0],q[2]))
    loft(label,mat,[[v(arc[0]+(arc[1]-arc[0])*i/n,t,rad) for t,rad in
        [(-depth/2,r-w),(depth/2,r-w),(depth/2,r),(-depth/2,r)]] for i in range(n+int(not sealed))],sealed)
def plate(mat,x,depth,coords,label='Inlay',shrink=1):
    # Convex outlines in the YZ plane, cast with a slight draft towards the front.
    y0,z0=map(lambda a:sum(a)/len(a),zip(*coords))
    loft(label,mat,[[(x+dx,y0+(y-y0)*s,z0+(z-z0)*s) for y,z in coords] for dx,s in [(-depth/2,1),(depth/2,shrink)]])
def keel(mat,sections,label='Hull',n=12):
    loft(label,mat,[[(x+rx*cos(i*tau/n),y+ry*sin(i*tau/n),z) for i in range(n)] for x,y,z,rx,ry in sections])
def eye(mat,x,y,z,r,l,n=12):hub(mat,(x,y,z),r,l,n)
def tris(prims):
    for label,m,verts,faces in prims:
        for face in faces:
            for j in range(1,len(face)-1):
                yield m,verts[face[0]],verts[face[j+1]],verts[face[j]]
def write():
    for key,prims in models.items():
        lines=[]
        for mat,a,b,c in tris(prims):
            color=' '.join(str(v) for v in bytes.fromhex(palette[mat]))
            coords=' '.join(f'{v:.3f}'.rstrip('0').rstrip('.') if abs(v)>=.0005 else '0' for v in a+b+c)
            lines.append(f'{color} {coords}\n')
        (OUT/(key+'.tri')).write_bytes(''.join(lines).encode('ascii'))
        print(key,len(lines),len(set(m for _,m,*_ in prims)))

def tube(m,sections,title='Spun housing',n=12,closed=False):
    loft(title,m,[[(x+r*cos(tau*j/n),y+r*sin(tau*j/n),z) for j in range(n)] for x,y,z,r in sections],closed)
def lathe(m,rings,n=12,closed=False,label='Circular collar'):
    tube(m,[(0,0,z,r) for z,r in rings],label,n,closed)
def band(m,y,d,coords,title='Inset',shrink=1):
    x0,z0=map(lambda a:sum(a)/len(a),zip(*coords))
    loft(title,m,[[(x0+(x-x0)*s,k,z0+(z-z0)*s) for x,z in coords] for s,k in [(1,y-d/2),(shrink,y+d/2)]])
def box(m,x,y,z,l,w,h,title='Inset'):
    band(m,y,w,[(x-l/2,z-h/2),(x+l/2,z-h/2),(x+l/2,z+h/2),(x-l/2,z+h/2)],title)
def ship(m,profile,label='Waterline'):
    # Octagonal chamfered stations, forward +X.
    loft(label,m,[[(x,y+w*j,z+h*k) for j,k in [(-1,.5),(-.73,1),(.73,1),(1,.5),(1,-.46),(.59,-1),(-.59,-1),(-1,-.46)]] for x,y,z,w,h in profile])
def at(a,r,z):return (r*cos(a),r*sin(a),z)
def skiff():
    part('drift_skiff')
    ship('teal',[(-910,0,-2,94,38),(-812,0,-9,160,61),(-505,0,-15,173,73),(137,0,-17,174,77),(566,0,-7,148,59),(824,0,26,74,37),(990,0,48,6,11)],'Pressure hull')
    ship('sea',[(-835,0,23,110,21),(-604,0,24,168,39),(263,0,27,172,43),(570,0,32,133,28),(939,0,52,22,16)],'Upper deck')
    ship('ink',[(-743,0,-54,65,30),(269,0,-64,72,46),(585,0,-31,35,23),(834,0,23,14,20)],'Ballast spine')
    ship('cream',[(-564,0,67,54,11),(-405,0,63,118,29),(226,0,68,115,34),(481,0,51,52,18)],'Atrium')
    ship('glass',[(-495,0,80,64,11),(-330,0,85,124,24),(221,0,86,115,22),(406,0,70,74,12)],'Obsidian skylight')
    for i in range(6):
        x=-322+103*i
        box('cream',x,0,93,11,249,34,'Roof rib')
    for s in sides:
        y=s*215
        for x in (-668,104):
            band('ink',s*180,122,[(x-32,-54),(x+54,-61),(x+72,14),(x+42,36),(x-58,9)],'Vane bracket')
        ship('sea',[(-938,y,15,32,49),(-713,y,-4,54,73),(-267,y,-20,63,59),(174,y,-27,52,45),(499,y,-10,11,9)],'Foil float')
        ship('cream',[(-910,y,49,39,20),(-727,y,45,58,25),(-300,y,23,61,17),(180,y,7,52,14),(475,y,-7,14,5)],'Chine')
        # Raised dorsal stabilizer, aft engine rings and radiator teeth.
        band('teal',y,28,[(-917,49),(-857,112),(-738,98),(-648,55)],'Outrigger crest')
        band('amber',y+s*15,5,[(-887,75),(-857,102),(-766,93),(-783,84)])
        for x,r,l,m in [(-934,47,61,'ink'),(-962,43,14,'port'),(-971,37,9,'glass'),(-978,31,8,'amber'),(-983,19,8,'ink')]:
            hub(m,(x,y,11),r,l,10,X,'Waterjet')
        for j in range(4):
            x=-745+76*j
            band('ink',s*270,15,[(x,-42),(x+29,-46),(x+61,14),(x+20,20)],'Hydroplane louver')
        beam('amber',(-450,s*275,-36),(-258,s*276,-40),3,3,5)
        beam('amber',(-258,s*276,-40),(145,s*268,-49),4,3,5)
        beam('amber',(145,s*268,-49),(384,s*238,-27),3,2,5)
        for i in range(2):
            x=-48+i*82
            for k in sides:
                band('cream',s*271,9,[(x,-19+k),(x-47,-19+k*13),(x-47,-19+k*19),(x+23,-19+k)],'Service chevron')
        for j in range(4):
            box('amber',-250+137*j,s*173,32,85,8,16,'Passenger light')
        for x in (268,384,499):
            beam('port',(x,s*(171-.1*(x-268)),21),(x-28,s*(139-.13*(x-268)),68),8,n=5)
        beam('cream',(244,s*139,66),(593,s*99,69),6,n=6,label='Bow rail')
        beam('amber',(595,s*139,2),(817,s*76,27),7,5,5)
        beam('amber',(817,s*76,27),(960,s*18,52),5,3,5)
        beam('ink',(-825,s*43,-46),(-636,s*49,-78),18,14,6)
        beam('port',(-776,s*128,41),(-366,s*160,54),6,n=5)
    hub('ink',(-883,0,-7),66,96,12)
    hub('port',(-940,0,-7),51,24,10)
    hub('amber',(-956,0,-7),43,14,10)
    for j in range(4):
        box('ink',-566-j*57,0,72,19,124,18,'Intake')
    beam('port',(594,0,20),(984,0,61),11,6,6,label='Prow')


def robot():
    part('drift_robot')
    for m,rows in [('ink',[(0,104),(10,108),(24,98)]),('orange',[(20,96),(37,96),(54,76)]),
        ('metal',[(47,66),(73,69)]),('fire',[(57,71),(64,71)]),('ink',[(66,76),(81,78),(93,69)])]:
        lathe(m,rows,n=12)
    for i in range(8):
        a=tau*i/8
        hub('silver',at(a,93,24),6,12,5,Z,'Stud')
    # Crank, rotary base, upper casting and cable harness.
    band('red',0,102,[(-84,77),(-32,127),(12,128),(50,81)],'Rotary fork')
    band('orange',0,58,[(-161,222),(-77,253),(17,134),(-30,97),(-94,127)],'Casting')
    band('ink',0,52,[(-174,186),(-143,228),(-45,113),(-84,88)],'Return track')
    band('orange',0,92,[(-190,225),(-173,290),(-90,312),(-35,257),(-67,205)],'Counterweight')
    band('metal',0,58,[(-108,239),(-85,306),(110,254),(177,228),(134,192)],'Gantry')
    band('orange',0,74,[(-121,253),(-83,308),(88,273),(147,226),(140,209),(-28,215)],'Boom')
    for s in sides:
        for x,z,r in [(-35,116,39),(-106,250,49),(132,215,30)]:
            for m,y,l,ratio in [('ink',46,29,1),('metal',62,11,.77),('orange',69,8,.64),('ink',74,6,.37),('silver',78,6,.21)]:
                hub(m,(x,y*s,z),r*ratio,l,6,Y,'Bearing')
        for x,z in [(-14,133),(105,223)]:
            beam('red',(x,48*s,z),(x-61,48*s,z+16),9,n=6)
        beam('ink',(-29,55*s,158),(-119,55*s,304),9,n=5,label='Harness')
        beam('ink',(-119,55*s,304),(-68,55*s,325),9,n=5,label='Harness')
        beam('ink',(-68,55*s,325),(112,55*s,275),9,n=5,label='Harness')
        beam('ink',(112,55*s,275),(135,55*s,221),9,n=5,label='Harness')
        hub('metal',(-119,55*s,304),11,20,6,Y,'Harness ferrule')
        hub('metal',(-68,55*s,325),11,20,6,Y,'Harness ferrule')
        for i in range(4):
            x=-39+26*i
            band('ink',s*39,7,[(x,238-i*3),(x+14,236-i*3),(x+35,270-i*4),(x+14,275-i*4)],'Cooling louver')
        for i in range(2):
            x=58+i*17
            band('cream',s*40,6,[(x,221),(x+10,235),(x+20,235),(x+8,221)],'Service hash')
            band('cream',s*40,6,[(x+10,236),(x,250),(x+8,250),(x+20,236)],'Service hash')
        beam('silver',(13,s*25,90),(-34,s*25,227),10,n=7,label='Piston')
        beam('red',(13,s*25,90),(-11,s*25,164),16,n=7,label='Actuator')
        beam('metal',(-158,s*22,210),(-187,s*22,316),9,n=6)
        beam('fire',(-187,s*22,316),(-187,s*22,333),8,6,6)
    band('ink',0,48,[(97,200),(144,239),(181,179),(175,147),(134,149)],'Wrist')
    for z,r,d,m in [(165,38,27,'red'),(149,40,12,'ink'),(140,34,11,'fire'),(128,36,14,'metal'),(113,27,19,'orange'),(95,17,21,'fire')]:
        hub(m,(155,0,z),r,d,8,Z,'Hot sprue')
    for s in sides:
        band('ink',0,21,[(155+25*s,134),(155+43*s,143),(155+74*s,91),(155+53*s,88)],'Pincer')
        band('orange',0,24,[(155+74*s,96),(155+75*s,78),(155+39*s,44),(155+55*s,89)],'Jaw')
        hub('silver',(155+s*60,0,92),11,33,8,Y)
        beam('fire',(155+s*46,0,63),(155+s*39,0,44),6,3,5)
def bell():
    part('drift_bell')
    # One continuous lathe profile from exterior to open sound bow and inner cavity.
    lathe('night',[(-54,46),(-73,78),(-99,90),(-174,101),(-221,128),(-245,151),
          (-265,154),(-268,137),(-202,103),(-83,54)],16,True,'Resonator')
    for m,z,r,d in [('metal',-9,50,18),('brass',-22,59,9),('ink',-39,31,31),('brass',-51,54,15),('edge',-65,67,8)]:
        hub(m,(0,0,z),r,d,8,Z,'Gilded crown')
    for m,z,r,h,w in [('brass',-95,97,18,16),('edge',-107,95,5,9),('ice',-117,94,6,8),
                    ('brass',-199,123,14,19),('edge',-210,126,5,11),('brass',-253,161,19,24),('edge',-265,159,6,20)]:
        lathe(m,[(z+h/2,r-w),(z+h/2,r),(z-h/2,r),(z-h/2,r-w) ],12,True,'Tuning band')
    hub('metal',(0,0,-165),15,212,8,Z)
    lathe('brass',[(-244,17),(-274,39),(-295,33),(-309,13)],10,label='Clapper')
    hub('ice',(0,0,-282),41,6,10,Z)
    for i in range(8):
        a=tau*i/8
        beam('brass',at(a,32,-42),at(a,84,-91),9,12,5,label='Suspension')
        beam('brass',at(a,91,-105),at(a,117,-202),6,9,5,label='Pilaster')
        beam('edge',at(a,117,-205),at(a,143,-250),8,12,5)
        # Slender repeating diamond notes, each seated in a projecting boss.
        t=a+pi/8
        def inlay(m,r,w,h):
            ring=[]
            for k in [-6,3]:
                ring.append([add(at(t,r+k-.21*z,-155+z),(-sin(t)*y,cos(t)*y,0)) for y,z in [(0,h),(w,0),(0,-h),(-w,0)]])
            loft('Diamond score',m,ring)
        inlay('brass',104,22,34)
        inlay('ink',108,15,29)
        inlay('ice',111,7,22)
        for k in (-1,1):
            beam('edge',at(t+.14*k,137,-229),at(t,145,-240),3,n=3)


def chart():
    part('drift_chart')
    # Curved survey desk with scan keys and two inclinometer stations.
    def desk(m,z,h,x,y,b,t):
        coords=[(s*(x-i),r*(y-j)) for s,r,i,j in [(1,1,b,0),(1,1,0,b),(1,-1,0,b),(1,-1,b,0),(-1,-1,b,0),(-1,-1,0,b),(-1,1,0,b),(-1,1,b,0)]]
        loft('Keel deck',m,[[(u*k,v*k,w) for u,v in coords] for w,k in [(z,1),(z+h,t)]])
    desk('ink',0,18,199,107,32,.95)
    desk('blue',14,71,166,86,24,.84)
    desk('teal',67,18,150,82,23,1.24)
    desk('ink',82,19,213,127,36,1)
    desk('silver',100,8,218,131,36,.98)
    desk('blue',108,4,210,126,37,1)
    for s in sides:
        band('metal',0,136,[(156*s,12),(193*s,15),(164*s,90),(132*s,90)],'Inclined foot')
        for j in range(3):
            box('light',s*(128-21*j),-113,112,12,14,5,'Navigation key')
        for x,r in [(170,22),(130,12)]:
            hub('ink',(s*x,-39,114),r,9,10,Z,'Compass')
            hub('teal',(s*x,-39,119),r*.84,4,10,Z,'Compass dial')
            beam('light',(s*x-4,-46,122),(s*x+4,-32,122),2,n=5,label='Pointer')
        for i in range(2):
            x=(67+21*i)*s
            band('silver',-78,12,[(x,27),(x+s*14,27),(x,60),(x-s*12,60)])
        beam('teal',(s*128,74,111),(s*148,93,158),7,n=6)
        beam('silver',(s*148,93,158),(s*55,91,158),7,n=6)
        beam('light',(s*143,86,158),(s*65,86,158),3,n=5)
        for j in range(4):
            box('silver',s*159,12+11*j,113,47-7*j,5,5,'Ephemeris scale')
    box('metal',0,-121,114,94,19,9,'Call sign')
    for j in range(5):box('light',j*12-24,-123,119,6,11,4)
    lathe('ink',[(110,95),(120,87)],16)
    lathe('teal',[(119,84),(124,83)],16)
    lathe('silver',[(124,73),(124,68),(129,68),(129,73)],16,True)
    lathe('light',[(123,51),(129,38)],12)
    # Mechanical armillary with nested ascending and descending ecliptics.
    center=(0,0,205)
    def arc(m,r,tilt,axis,w,d):
        loft('Celestial band',m,[[add(center,rot(at(tau*i/20,r+rr,zz),axis,radians(tilt))) for rr,zz in [(-w,-d),(w,-d),(w,d),(-w,d)]] for i in range(20)],True)
    arc('silver',82,65,0,3,1.8)
    arc('teal',94,-36,1,3,2)
    arc('light',69,-26,0,2,1.7)
    for i in range(6):
        a=tau*i/6
        p=add(center,rot(at(a,94,0),1,radians(-36)))
        beam('light' if i%2 else 'blue',sub(p,(0,0,8)),add(p,(0,0,10)),9,3,6,label='Satellite')
    keel('ice',[(0,0,169,5,5),(0,0,189,30,30),(0,0,214,33,33),(0,0,240,9,9)],'Fixed star',8)
    arc('blue',41,68,1,3,4)
    beam('light',(0,0,123),(0,0,175),6,2,6,label='Light well')
def create():
    models.clear()
    skiff();robot();bell();chart()
def scene():
    import bpy
    from mathutils import Vector
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    s=bpy.context.scene
    s.unit_settings.system='METRIC'
    s.unit_settings.scale_length=.01
    s.render.threads_mode='FIXED';s.render.threads=1
    s.render.engine='BLENDER_WORKBENCH'
    s.render.resolution_x=1800;s.render.resolution_y=916
    s.display.shading.color_type='MATERIAL'
    s.display.shading.show_cavity=True
    s.view_settings.view_transform='Standard'
    labels=['Tideglass','Meridian','Choir','Parallax']
    mats={}
    for i,(name,parts) in enumerate(models.items()):
        collection=bpy.data.collections.new(labels[i])
        s.collection.children.link(collection)
        root=bpy.data.objects.new(name,None)
        root.empty_display_size=.24
        root['file']=name+'.tri'
        collection.objects.link(root)
        root.location=[(0,325,615),(-535,-120,0),(0,-120,335),(530,-120,0)][i]
        for title,m,verts,faces in parts:
            if m not in mats:
                mat=bpy.data.materials.new(m)
                raw=bytes.fromhex(palette[m])
                mat.diffuse_color=tuple(((q/255+.055)/1.055)**2.4 for q in raw)+(1,)
                mat['rgb']=list(raw)
                mats[m]=mat
            mesh=bpy.data.meshes.new(title)
            mesh.from_pydata(verts,[],faces)
            assert not mesh.validate(verbose=True)
            mesh.update()
            mesh.materials.append(mats[m])
            child=bpy.data.objects.new(title,mesh)
            collection.objects.link(child)
            child.parent=root
    camera=bpy.data.cameras.new('Landmarks')
    camera.type='ORTHO';camera.ortho_scale=2260; camera.clip_end=7000
    obj=bpy.data.objects.new('Landmarks',camera)
    obj.location=(1110,-4200,1790)
    obj.rotation_euler=(Vector((0,90,375))-Vector(obj.location)).to_track_quat('-Z','Y').to_euler()
    s.collection.objects.link(obj);s.camera=obj
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            a=area.spaces.active
            a.region_3d.view_perspective='CAMERA'
            a.overlay.show_overlays=False
            a.shading.color_type='MATERIAL'
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Drift.blend'),compress=True)
if __name__=='__main__':
    create()
    OUT.mkdir(parents=True,exist_ok=True)
    write()

    if 'bpy' in sys.modules:scene()
