"""Eight working receiver miniatures. All dimensions in centimetres.
python -B Art/Trinkets.py --export
blender -b -t 2 --factory-startup --python-exit-code 1 -P Art/Trinkets.py -- --render
"""
from pathlib import Path
import sys,math,collections
sys.dont_write_bytecode=True
ART=Path(__file__).resolve().parent
sys.path.insert(0,str(ART))
import AuroraForge as g
from AuroraForge import arc,tube,box,beam,wire,extrusion,polar,shape
from math import radians,sin,cos,pi
OUT=ART.parent/'Content'/'Models'
NAMES=['Nightwick','Fresnel','Iron Talon','Snake Eyes','Redline','Storm Jar','True North','Last Bell']
GLOW='ff993c 8bf4ff f36e4d 62e3a4 ff5953 84b6ff ffda74 ffb960'.split()
COLOR={k:tuple(bytes.fromhex(h))for k,h in dict(
    core='1b2539',steel='9eaec3',brass='de9b46',rim='e6c98a',red='c4352f',
    ivory='dfebed',signal='59eaff',blue='365277',teal='218574',wood='8b4b2c').items()}
def key(i,k):
    return 'trinket_%d_%d'%(i,k)if k else 'trinket_pin'
def pivot(i,k):
    if k<=1:return(0.,0.,0.)
    d=-1 if k==2 else 1
    if i==4:return(.78*d,0,-2.45)
    if i==3:return(.37*d,0,-1.65)
    if i==8:return(0,0,-1.27)
    return(0,0,-2.68)
def start(i,k):
    g.start(key(i,k))
def ring(m,z,r,r0,w,n=12,p=(0,0)):
    arc(m,(p[0],p[1],z),r,r0,w,n,2)
def plate(m,x,y,z,w,h,d,n=8):
    g.panel('Stamp',m,(x,y,z),g.X,g.Z,w,h,d,min(.14,w*.16,h*.16),.89)
def lathe(m,zr,n=12):
    shape('Casting',m,[[(r*cos(2*pi*j/n),r*sin(2*pi*j/n),z)for j in range(n)]for z,r in zr])
def link(m,z=-.363):
    arc(m,(0,0,z),.43,.255,.181,12,1,0,360,.04)
def pin():
    start(0,0)
    tube('core',(0,-.28,0),.47,.86,1,8)
    tube('steel',(0,-.72,0),.52,.17,1,8)
    tube('core',(0,-1.87,0),.218,2.57,1,8)
    tube('steel',(0,-2.84,0),.36,.258,1,8)
    tube('core',(0,-3.08,0),.249,.31,1,8)
    tube('steel',(0,-3.25,0),.15,.13,1,6)
def wick():
    start(1,1)
    link('brass')
    lathe('brass',[(-1.77,1.11),(-1.56,1.11),(-1.09,.57),(-.85,.54),(-.64,.31)],10)
    tube('core',(0,0,-1.52),1.08,.16,2,10)
    lathe('core',[(-4.32,.62),(-4.08,1.03),(-3.82,1.12),(-3.65,.98)],10)
    for z in (-1.82,-3.79):
        ring('brass',z,1.17,.73,.156,10)
    for t in (-25,25,155,205):
        a=polar((0,0,-2.78),.997,t,0,2)
        tube('brass',a,.126,2.08,2,6)
    for j in range(8):
        t=radians(45*j)
        beam('Chimney','core',(.47*cos(t),.47*sin(t),-1.11),(.81*cos(t),.81*sin(t),-1.351),.073,None,6)
    start(1,2)
    shape('Flame','signal',[
      [(x+r*cos(j*pi/4),r*sin(j*pi/4),z)for j in range(8)]
      for z,r,x in [(-.83,.204,0),(-.48,.48,0),(-.11,.52,0),(.43,.29,.16),(.78,.038,-.08)]])
    start(1,3)
    ring('brass',-.62,.81,.595,.201)
    for j in range(5):
        arc('rim',(0,0,-.34),.79,.61,.32,3,2,j*72,j*72+21,.035)
def lighthouse():
    start(2,1)
    link('brass')
    lathe('red',[(-1.85,1.03),(-1.69,1.03),(-.99,.39),(-.69,.255)],10)
    ring('brass',-1.9,1.04,.67,.187)
    for t in [15,165]:
        tube('brass',polar((0,0,-2.56),.72,t,0,2),.119,1.44,2,6)
    tube('core',(0,0,-3.17),1.18,.22,2,12)
    ring('brass',-3.22,1.21,.83,.123)
    lathe('ivory',[(-4.51,.965),(-3.14,.72)],12)
    lathe('red',[(-4.27,.981),(-3.87,.877)],12)
    tube('core',(0,0,-4.47),1.076,.19,2,12)
    plate('core',0,-.92,-4.15,.41,.63,.184)
    for s in (-1,1):plate('core',s*.411,-.68,-3.52,.176,.22,.20)
    start(2,2)
    tube('signal',(0,0,.169),.498,1.01,2,12)
    for t in (0,180):
        p=polar((0,0,.16),.52,t,0,2)
        tube('signal',p,.28,.116,0,10)
    start(2,3)
    for t in (-.28,.16,.6):ring('steel',t,.586,.45,.091)
    for t in (45,225):
        arc('core',(0,0,.16),.649,.51,.93,4,2,t,t+31,.036)
def talon():
    start(3,1)
    link('steel')
    plate('core',0,0,-1.254,1.83,1.14,.95)
    plate('steel',0,-.404,-1.25,1.54,.82,.29)
    plate('signal',0,-.58,-1.21,.73,.19,.09)
    for s in (-1,1):
        tube('core',(.38*s,-.53,-1.62),.277,.41,1,10)
        tube('steel',(.38*s,-.746,-1.62),.147,.11,1,6)
    for k,d in [(2,-1),(3,1)]:
        start(3,k)
        # Curved opposed jaws with independent hinge origins.
        profile=[(-.19,.02,.33),(.27,-.23,.39),(.71,-.72,.36),(.88,-1.31,.31),(.73,-1.97,.26),(.45,-2.34,.165),(.046,-2.68,.019)]
        for m,y in [('steel',.19),('core',.236)]:
            rows=[]
            for x,z,w in profile:
                if m=='core':w*=.39
                rows.append([(d*(x-w),-y,z),(d*(x+w),-y,z),(d*(x+w),y,z),(d*(x-w),y,z)])
            shape('Talon spine',m,rows)
        for j in range(3):
            x=.52+.194*sin(j*pi/2)
            z=-.75-.49*j
            extrusion('core',[(d*x,z+.21),(d*x,z-.17),(d*(x-.41),z-.175)],0,.244)
        tube('signal',(.79*d,-.246,-1.28),.12,.101,1,7)
def dice():
    start(4,1)
    link('brass')
    for s in (-1,1):
        beam('Link','brass',(0,0,-.64),(.78*s,0,-1.65),.102,None,8)
        tube('core',(.78*s,0,-1.715),.24,.368,2,9)
        tube('brass',(.78*s,0,-1.64),.294,.164,2,9)
    for k in (2,3):
        start(4,k)
        m='teal'if k==2 else 'ivory'
        symbol='ivory'if k==2 else 'core'
        box(m,0,0,0,1.148,1.148,1.148,.163)
        # Opposite sides sum to seven. The fronts carry one pip on each die.
        for axis,sign,n in [(0,1,2),(0,-1,5),(1,-1,1),(1,1,6),(2,-1,3),(2,1,4)]:
            for a,b in {1:[(0,0)],2:[(-1,-1),(1,1)],3:[(-1,-1),(1,1),(0,0)],
                4:[(-1,-1),(1,1),(-1,1),(1,-1)],5:[(-1,-1),(1,1),(-1,1),(1,-1),(0,0)],
                6:[(i,j)for i in (-1,1)for j in (-1,0,1)]}[n]:
                p=[a*.229,b*.229];p.insert(axis,.551*sign)
                tube('signal'if n==1 and k==2 else symbol,tuple(p),.139 if n==1 else .079,.106,axis,7)
def meter():
    start(5,1)
    link('steel')
    c=(0,0,-2.68)
    plate('steel',0,0,-1.014,.83,.86,.51)
    tube('core',c,1.66,.668,1,20)
    arc('steel',(0,-.31,c[2]),1.735,1.41,.391,20,1,0,360,.069)
    arc('signal',(0,-.51,c[2]),1.42,1.21,.083,6,1,-26,41)
    for n in range(16):
        t=-28+n*15.71
        m='signal' if n<=4 else 'steel'
        beam('Scale',m,polar(c,1.27,t,-.44,1),polar(c,.88 if n%3==0 else 1.044,t,-.44,1),.049,None,6)
    plate('steel',0,-.351,-3.51,.89,.26,.14)
    start(5,2)
    extrusion('red',[(-.14,-.44),(.14,-.44),(.069,1.11),(0,1.36),(-.069,1.11)],-.534,.126)
    tube('signal',(0,-.58,.92),.069,.16,1,8)
    start(5,3)
    tube('steel',(0,-.679,0),.42,.265,1,12)
    tube('core',(0,-.811,0),.315,.172,1,8)
    plate('steel',0,-.935,0,.48,.081,.104)

def storm():
    start(6,1)
    link('steel')
    for top in (-1.37,-4.02):
        tube('core',(0,0,top),1.17,.374,2,8)
        tube('steel',(0,0,top),1.26,.169,2,8)
    lathe('steel',[(-1.33,.948),(-1.11,.66),(-.64,.286)],8)
    lathe('core',[(-4.39,.65),(-4.11,.959)],8)
    for n in range(4):
        a=45+n*90
        pts=[polar((0,0,z),r,a,0,2)for z,r in [(-4.06,1.05),(-3.36,1.33),(-1.99,1.33),(-1.31,1.05)]]
        wire('steel',pts,.119,8)
    start(6,2)
    bolt=[(-.08,0,1.34),(-.31,.08,.61),(.33,-.1,.47),(-.27,0,-.15),
          (.13,.11,-.34),(-.14,0,-.87),(.05,0,-1.27)]
    wire('signal',bolt,.16,8)
    start(6,3)
    for n in range(3):
        a=120*n
        arc('signal',(0,0,.36*n-.42),.93,.81,.111,5,2,a,a+71)
        beam('Spark','signal',polar((0,0,-.46),.43,a,0,2),polar((0,0,-.76),.72,a,0,2),.077,.038)
def compass():
    start(7,1)
    link('brass')
    plate('brass',0,0,-1.08,.65,.961,.49)
    c=(0,0,-2.68)
    tube('wood',c,1.62,.736,1,16)
    arc('brass',(0,-.31,c[2]),1.68,1.27,.44,16,1,0,360,.086)
    tube('core',(0,-.396,c[2]),1.25,.073,1,16)
    for j in range(8):
        t=45*j
        tube('core',polar(c,1.495,t,-.489,1),.115,.147,1,6)
        plate('wood',*polar(c,1.644,t,0,1),.31,.34,.496)
        r=1.168 if j%2==0 else .83
        extrusion('brass',[(v[0],v[2])for v in [
          polar(c,.23,t-24,0,1),polar(c,r,t,0,1),polar(c,.23,t+24,0,1)]],-.45,.081)
    start(7,2)
    extrusion('red',[(-.218,-.163),(.218,-.163),(0,1.236)],-.579,.123)
    extrusion('ivory',[(-.218,.034),(.218,.034),(0,-1.22)],-.581,.124)
    tube('brass',(0,-.713,0),.206,.231,1,10)
    start(7,3)
    arc('brass',(0,-.49,0),1.314,1.192,.127,16,1)
    for t in (0,90,180,270):
        tube('signal',polar((0,-.588,0),1.247,t,0,1),.104,.13,1,8)
def bell():
    start(8,1)
    link('brass')
    # Cast yoke anchored above the bowl. The clapper is independently hinged.
    plate('core',0,0,-.98,2.17,.611,.75)
    for d in (-1,1):
        box('brass',.87*d,0,-1.23,.322,.88,.937,.11)
        tube('core',(.867*d,-.47,-1.18),.139,.116,1,6)
    start(8,2)
    lathe('brass',[(-2.34,1.402),(-2.19,1.44),(-1.98,1.17),(-1.42,.92),
                  (-.73,.864),(-.49,.713),(-.31,.369),(-.014,.243)],20)
    for z,r in [(-.72,.904),(-1.68,1.10),(-2.259,1.46)]:
        ring('rim',z,r,r-.17,.125,18)
    for t in range(0,360,45):
        p=polar((0,0,-1.213),.904,t,0,2)
        tube('signal',p,.098,.349,2,7)
    start(8,3)
    tube('core',(0,0,-1.79),.113,2.084,2,8)
    lathe('rim',[(-3.23,.167),(-3.04,.368),(-2.74,.358),(-2.58,.183)],10)
def assemble():
    pin()
    for fn in (wick,lighthouse,talon,dice,meter,storm,compass,bell):fn()
def encode(i,p):
    return ''.join(g.serialized((COLOR[m],a,b,c) for m,a,b,c in g.triangles(g.library[key(i,p)]))).encode('ascii')
def validate(i,p,write):
    raw=encode(i,p)
    pairs=collections.Counter();vol=0.;swatches=set()
    rows=list(g.deserialize(raw.splitlines()))
    for ink,a,b,c in rows:
        n=g.cross(g.sub(b,a),g.sub(c,a))
        assert g.dot(n,n)>1e-10,(key(i,p),a,b,c)
        vol+=g.dot(n,a)
        pairs.update([(a,b),(b,c),(c,a)])
        swatches.add(ink)
    assert vol>0 and all(pairs[v,u]==n for(u,v),n in pairs.items()),(i,p,'open edge')
    dest=OUT/(key(i,p)+'.tri')
    if write:dest.write_bytes(raw)
    assert dest.read_bytes()==raw
    return len(rows),len(swatches),len(raw),int(COLOR['signal']in swatches)
def check(write):
    count=validate(0,0,write)
    total=0
    for i,name in enumerate(NAMES,1):
        parts=[validate(i,p,write)for p in (1,2,3)]
        triangles,materials,size,bulbs=map(sum,zip(count,*parts))
        assert triangles<3600 and materials<=15 and size<280000 and bulbs>0,(name,triangles,materials,size,bulbs)
        print(name,triangles,'triangles',materials,'sections',size,'bytes')
        total+=size-count[2]
    print('25 physical parts',total+count[2],'bytes')

def studio():
    import bpy
    from mathutils import Vector,Quaternion
    from WorkshopStudio import light,linear
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    scene=bpy.context.scene;scene.name='Eight tide marks'
    scene.render.resolution_x=2400;scene.render.resolution_y=160;scene.render.resolution_percentage=100
    scene.render.engine='CYCLES';scene.cycles.device='CPU';scene.cycles.samples=18
    scene.cycles.max_bounces=2;scene.cycles.use_denoising=True
    scene.render.film_transparent=True
    scene.render.image_settings.file_format='PNG'
    scene.render.image_settings.color_mode='RGBA'
    scene.view_settings.view_transform='AgX';scene.view_settings.look='AgX - Medium High Contrast'
    scene.world=bpy.data.worlds.new('Haze');scene.world.color=(.48,.54,.64)
    data=bpy.data.cameras.new('Jeweler')
    data.type='ORTHO';data.ortho_scale=24.
    cam=bpy.data.objects.new('Jeweler',data)
    scene.collection.objects.link(cam);scene.camera=cam
    cam.location=(0,-42,0)
    rot=cam.location.to_track_quat('Z','Y')
    cam.rotation_mode='QUATERNION';cam.rotation_quaternion=rot
    light(scene,'Upper',(-.41,-.7,.87),(1,.94,.84),16.1,1.2)
    light(scene,'Lower',(.71,-.54,-.38),(.61,.82,1),8.2,.8)
    light(scene,'Rim',(.18,.36,.43),(.73,.89,1),13.9,.89)
    light(scene,'Gold',(-.24,.29,-.33),(1,.74,.46),5.9,.71)
    def material(m,i):
        tag='Insignia '+(NAMES[i-1] if m=='signal' else m)
        if tag in bpy.data.materials:return bpy.data.materials.get(tag)
        color=bytes.fromhex(GLOW[i-1]) if m=='signal' else COLOR[m]
        dye=tuple(linear(v)for v in color)+(1.,)
        mat=bpy.data.materials.new(tag);mat.use_nodes=True
        mat.diffuse_color=dye
        n=mat.node_tree.nodes.get('Principled BSDF')
        n.inputs['Base Color'].default_value=dye
        n.inputs['Metallic'].default_value=.734 if m in ('brass','rim','steel') else .16
        n.inputs['Roughness'].default_value=.283 if m in ('brass','rim','steel') else .42
        if m=='signal':
            n.inputs['Emission Color'].default_value=dye
            n.inputs['Emission Strength'].default_value=1.83
        return mat
    def model(i,p):
        base=key(i,p);mesh=bpy.data.meshes.new(base)
        verts=[];faces=[];inks=[];labels=[]
        for title,m,pts,polys in g.library[base]:
            off=len(verts);verts.extend(pts)
            if m not in labels:labels.append(m)
            for tri in polys:
                faces.append([v+off for v in tri]);inks.append(labels.index(m))
        mesh.from_pydata(verts,[],faces)
        for m in labels:mesh.materials.append(material(m,i))
        for face,ink in zip(mesh.polygons,inks):face.material_index=ink
        mesh.update()
        obj=bpy.data.objects.new(NAMES[i-1]+' '+str(p),mesh)
        obj['asset']=base
        scene.collection.objects.link(obj)
        return obj
    lug=model(1,0);lug.hide_render=True;lug.hide_set(True)
    scene.frame_start=1;scene.frame_end=65
    for i,name in enumerate(NAMES,1):
        root=bpy.data.objects.new(name,None)
        scene.collection.objects.link(root)
        objects=[model(i,p)for p in (1,2,3)]
        for p,obj in enumerate(objects,1):
            obj.parent=root;obj.location=pivot(i,p);obj.rotation_mode='XYZ'
            if p==1:continue
            for frame in range(1,66,4):
                a=(frame-1)*pi/32
                d=-1 if p==2 else 1
                turn=(a*d if i in (2,4,6) else 0)
                swing=0.
                if i==3:swing=d*(.089+.113*(1-cos(a)))
                elif i==5:swing=-.55*sin(a)+.46 if p==2 else a
                elif i==7:swing=-.69+.91*sin(a) if p==2 else .17*cos(a)
                elif i==8:swing=sin(2*a)*(.13 if p==2 else -.24)
                elif i==1:
                    if p==2:
                        obj.location.z=pivot(i,p)[2]+.097*sin(a*2)
                        obj.keyframe_insert(data_path='location',index=2,frame=frame)
                    else:turn=a
                obj.rotation_euler=(0,swing,turn)
                obj.keyframe_insert(data_path='rotation_euler',frame=frame)
        scene.frame_set(1)
        eye=Vector((.21 if i not in (3,4) else -.24,-1,.15)).normalized()
        q=rot@(eye.to_track_quat('Z','Y')@Quaternion((0,0,1),radians(-12 if i!=7 else 12))).inverted()
        root.rotation_mode='QUATERNION';root.rotation_quaternion=q
        pts=[q@(obj.location+obj.rotation_euler.to_quaternion()@v.co)for obj in objects for v in obj.data.vertices]
        lo=Vector(tuple(min(p[d]for p in pts)for d in range(3)))
        hi=Vector(tuple(max(p[d]for p in pts)for d in range(3)))
        center=(lo+hi)*.5
        factor=min(2.65/(hi.x-lo.x),1.41/(hi.z-lo.z))
        root.scale=(factor,)*3
        root.location=Vector(((i-4.5)*3,0,0))-factor*center
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            area.spaces.active.region_3d.view_perspective='CAMERA'
            area.spaces.active.overlay.show_overlays=False
            area.spaces.active.shading.color_type='MATERIAL'
    scene.render.filepath=str(ART.parent/'Content'/'Portraits'/'Trinkets.png')
    if '--render' in sys.argv:bpy.ops.render.render(write_still=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(ART/'Trinkets.blend'),compress=True)
if __name__=='__main__':
    assemble()
    check('--export'in sys.argv)
    if '--studio'in sys.argv or '--render'in sys.argv:studio()
