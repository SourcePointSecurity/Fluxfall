"""Four purpose-built, wearable rigs. Blender 5.3, 1 cm units.
Use -- --out <project> to author the master, models and Cycles portraits.
Use -- --check to rebuild geometry in private scratch and compare all faces.
"""
from pathlib import Path
import bpy,sys,math,hashlib,tempfile
from mathutils import Vector
from math import radians,sin,cos,pi
HERE=Path(__file__).resolve().parent
sys.dont_write_bytecode=True
sys.path.insert(0,str(HERE))
import Tailor as rig
from Tailor import steel,ink,silver,carbon,blue,side,lens,disk,rivet,bar,facet,block
args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
check='--check' in args
temp=tempfile.TemporaryDirectory(prefix='flux-curator-') if check else None
out=Path(temp.name) if temp else Path(args[args.index('--out')+1]).resolve()
models=out/'Content'/'Models'
portraits=out/'Content'/'Portraits'
art=out/'Art'
for folder in (models,portraits,art):folder.mkdir(parents=True,exist_ok=True)
rig.TRI=models
scene=rig.scene
def loop(m,x,y,z,r,start,stop,w,N,label,offset=0):
    for i in range(N):
        a,b=[radians(start+(stop-start)*k/N) for k in (i,i+1)]
        bar(m,(x+offset*cos(a),y+r*cos(a),z+r*sin(a)),
              (x+offset*cos(b),y+r*cos(b),z+r*sin(b)),w,None,7,label,.053)
def harrier():
    # Fastened pinions with a central rangefinder. White nickel over graphite.
    for h in side:
        facet(stain,35,3,[(.6,15),(8,13),(21.8,25),(19.1,42),(3,34)],.42,h,.235,'Wing root')
        for i in range(4):
            y=5.+i*3.65
            z=14.9+i*2.12
            tip=33+i*3.3
            facet([edge,body,body,bright][i],36+i*.17,3.2,[(y,z),(y+2,z+1),(y+7.4,tip),(y+4,tip-2),(y-1.9,z+7.4)],.37,h,.26,'Feather')
            bar(silver if i%2 else glow,(36.25-.255*y,h*y,z+3),(35.7-.21*y,h*(y+4),tip-3.9),.56,.24,6,'Quill')
            rivet(36-.22*y,h*(y+.47),z+4,.65)
        block(ink,(28.5,19.5*h,40),(7.3,5.1,7.2),.61,'Spotter',-h*21)
        for i in range(3):
            block(glow if i==0 else bright,(32.3,19.5*h,38.35+i*1.7),(1.1,3.8,.66),.13,'Feather gauge')
        bar(bright,(27,h*22,30),(18,h*24.,15),1.1,.72,9,'Wing brace')
    facet(ink,38.1,6,[(-5,23),(-3,17),(0,13),(3,17),(5,23),(6,32),(0,35),(-6,32)],.45,1,0,'Camera plinth')
    lens(0,27,39,5.32,8)
    block(bright,(38.1,0,17),(2,3.3,5),.38,'Beak')
    block(glow,(39.25,0,17),(.75,1.1,3),.18,'Focus')
    for a in range(4):
        angle=a*pi/2
        y,z=cos(angle),sin(angle)
        bar(edge,(40,y*6,27+z*6),(40,y*7.4,27+z*7.4),.63,.45,5,'Bearing')
def accord():
    # Paired asymmetric flywheels on a braided support. One receiver per bond.
    for h in side:
        facet(body,34.3,3.9,[(0,13),(10,13),(23,22),(23,35),(16,41),(1,35)],.61,h,.24,'Clutch housing')
        for j in range(3):block(edge,(31,19*h,24+3*j),(4,4,1.42),.26,'Intake',h*14)
        y,z=h*7.15,26.+h*2.25
        disk(stain,33.8,y,z,6.4,8.33,18,7.7,'Oil seal')
        disk(ink,36.75,y,z,1.9,7.53,18,7.2,'Thrust bearing')
        loop(bright if h<0 else silver,37.95,y,z,6.41,-27,267,1.,15,'Companion rail')
        loop(glow,38.3,y,z,6.3,268,329,.64,5,'Pulse rail')
        lens(y,z,38.,3.5,10)
        for k in range(6):
            t=pi*(k/3+.13)
            disk(edge,38.4,y+5*cos(t),z+5*sin(t),1,.48,6,.37,'Keeper',.055)
        bar(stain,(33,h*10,17),(34,h*20,35),1.85,1.37,9,'Flexible cable')
        bar(glow,(34.6,h*10.5,18),(33.9,h*19.8,34),.57,.4,7,'Return signal')
        block(bright,(27.5,17*h,39),(6.1,7.6,5.1),.54,'Bond clasp',h*-22)
        for j in range(2):rivet(30.64,h*(15+3*j),39.3,.86)
    for k in range(4):
        block(glow if k%2 else silver,(38.,0.,15+k*1.53),(2.3,4.+k,.76),.1,'Bridge')
    loop(edge,35.5,0,29,14.,205,346,.97,12,'Resonator')
def cinder():
    # An armored heat sink. Chevron shutters uncover the heart behind them.
    for h in side:
        facet(body,35.8,6,[(.5,22),(5,13),(14,17),(22,29),(21,38),(17,42),(6,38)],.55,h,.24,'Firebrick')
        facet(bright,35.9,2,[(10,22),(19,32),(20,37),(17,38),(9,28)],.34,h,.24,'Cinder spike')
        block(ink,(32,17*h,35),(3,7,7),.32,'Charge bank',28*h)
        for i in range(3):
            block(glow,(34,17*h,33+i*1.78),(1.45,5,.86),.14,'Radiator',28*h)
        bar(stain,(31,12*h,16),(28,22*h,30),2.14,2.8,8,'Pressure rail')
        for j in range(4):
            x,y,z=31.6-j,12.+j*2.45,16.+j*3.5
            bar(steel,(x,y*h,z),(x-.2,(y+.69)*h,z+1.2),2.61,2.87,9,'Thermal collar')
        for j in range(4):
            z=14.8+j*4.5
            facet(stain,38.8,5.4,[(1,z),(12,z+4),(13,z+10),(1,z+5)],.43,h,.24,'Sintered ceramic')
            facet(edge,39.,1.,[(.8,z+1.4),(11.44,z+5.7),(11,z+7.2),(1,z+3)],.08,h,.24,'Copper tracer')
            rivet(36.5,10.9*h,z+5.7,.67)
        facet(edge,29.1,4.5,[(17,36),(24,40),(25,47),(22,48),(16,41)],.45,h,.22,'Firebreak')
    block(ink,(36.6,0,24),(7,6.1,24),.81,'Kiln')
    block(glow,(40.1,0,24),(1.12,3.2,21),.29,'Blaze')
    for i in range(6):
        z=15.3+i*3.45
        block(bright if i in (0,5) else steel,(40.65,0,z),(1.07,5.9,1.17),.16,'Furnace bridge')
def orbit():
    # Magazine sentinel. Amber arc travels from the collar to the last round.
    for h in side:
        facet(stain,35.1,4,[(0,15),(16,15),(23.4,32),(19,40),(7,38),(0,32)],.54,h,.23,'Float')
        facet(body,35.8,3,[(8,21),(21,24),(22,40),(14,37)],.36,h,.25,'Gorget')
        block(bright,(30,20*h,33),(4,3.4,13),.58,'Arch',17*h)
        for k in range(3):
            z=24.+4.1*k
            disk(ink,33.,h*(15+k*.54),z,2.,2.1,10,1.97,'Primer')
            disk(edge if k==2 else steel,34.,h*(15+k*.54),z,1.6,1.41,8,1.2,'Fuse')
        bar(silver,(29,16*h,42.5),(19,22*h,41.2),1,.93,8,'Floating bridge')
    disk(blue,34,0,25,6.3,12.47,20,12.19,'Reservoir')
    disk(body,37.2,0,25,1.56,11.8,24,11.2,'Cap')
    disk(ink,38.,0,25,1.53,9.89,24,9.5,'Dash')
    loop(silver,38.2,0,25,11.,-58.,255.,.99,23,'Race')
    loop(glow,39.2,0,25,8.,80.,344.,.72,19,'Live rounds')
    loop(bright,39.5,0,25,8.,-15.,71.,.8,6,'Reserve')
    for i in range(12):
        a=radians(30*i)
        disk(glow if i==1 else edge,39.,10.83*cos(a),25+10.83*sin(a),1.2,.93 if i%3==0 else .62,7,None,'Notch')
    lens(0,25,39.3,5.5,6)
    bar(glow,(40.4,-9.2,20.),(40.4,9.2,30.),.4,.18,6,'Velocity indicator')
def author():
    groups=[]
    for i,(name,palette,build) in enumerate([
        ('Harrier',('d8e2e4','283148','7383a8','d6a05c','ff9026'),harrier),
        ('Accord',('35b8a2','105663','62ede4','eb9531','ffd04d'),accord),
        ('Cinder',('a41d2f','4a1320','e76828','ebc985','ff5211'),cinder),
        ('Orbit',('3445ac','1b2459','9fcefe','ffa440','39beff'),orbit)],7):
        global body,stain,edge,bright,glow
        coll=bpy.data.collections.new(name)
        scene.collection.children.link(coll)
        root=bpy.data.objects.new(name+' station',None)
        root['stable_id']=i-1
        coll.objects.link(root)
        rig.coll=coll
        rig.pivot=root
        body,stain,edge,bright,glow=[rig.mat(name+' '+label,rgb,.65 if j==3 else .39,.26,2.9 if j==4 else 0) for j,(label,rgb) in enumerate(zip(['Plate','Carbon','Trim','Foil','Heat'],palette))]
        rig.body,rig.stain,rig.edge,rig.bright,rig.glow=body,stain,edge,bright,glow
        rig.shell();build()
        bpy.context.view_layer.update()
        key='plate%d'%i
        rig.export(key,root,coll)
        assert 120<len(coll.objects)<460, (name,len(coll.objects))
        shapes=tuple(o for o in coll.objects if o.type=='MESH')
        assert all(o.parent==root for o in shapes)
        groups.append((i,coll,root))
        print(name,len(shapes),'solids',flush=True)
    return groups
def studio(groups):
    cam=bpy.data.objects.new('Cuirass catalog',bpy.data.cameras.new('Plates'))
    scene.collection.objects.link(cam)
    scene.camera=cam
    cam.location=(500,0,108)
    cam.rotation_euler=(Vector((0,0,24))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.type='ORTHO'
    cam.data.clip_end=2000
    cam.data.ortho_scale=158
    def lamp(name,pos,power,color,size):
        d=bpy.data.lights.new(name,'AREA')
        d.energy=power;d.color=color;d.shape='DISK';d.size=size
        o=bpy.data.objects.new(name,d)
        scene.collection.objects.link(o)
        o.location=pos
        o.rotation_euler=(Vector((0,0,24))-o.location).to_track_quat('-Z','Y').to_euler()
    lamp('Key',(140,-68,120),563000,(1,.93,.86),97)
    lamp('Blue',(72,142,40),399000,(.52,.75,1),92)
    lamp('Back',(-62,0,124),640000,(.23,.64,1),90)
    for i,coll,root in groups:
        root.location=(0.,37.5 if i%2==0 else -37.5,34. if i<9 else -34.)
        for f in [1,46,91,136,181]:
            root.rotation_euler.z=radians(-18+2*(f-1))
            root.keyframe_insert(data_path='rotation_euler',index=2,frame=f)
    scene.frame_set(1)
    scene.render.resolution_x=1456
    scene.render.resolution_y=1312
    scene.render.resolution_percentage=100
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU'
    scene.cycles.samples=12
    scene.cycles.max_bounces=3
    scene.cycles.use_denoising=True
    scene.cycles.seed=886
    scene.render.film_transparent=False
    scene.render.image_settings.file_format='PNG'
    scene.render.image_settings.color_mode='RGBA'
    scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.view_settings.exposure=.52
    scene.render.filepath='//Armorer.png'
    for screen in bpy.data.screens:
        for a in screen.areas:
            if a.type=='VIEW_3D':
                v=a.spaces.active
                v.clip_end=2000
                v.region_3d.view_perspective='CAMERA'
                v.shading.color_type='MATERIAL'
                v.overlay.show_overlays=False
    bpy.context.view_layer.update()
    bpy.ops.wm.save_as_mainfile(filepath=str(art/'Armorer.blend'))
    scene.render.film_transparent=True
    scene.render.resolution_x=640
    scene.render.resolution_y=640
    cam.data.ortho_scale=74
    cam.rotation_euler=(Vector((0,-4,23))-cam.location).to_track_quat('-Z','Y').to_euler()
    for i,show,root in groups:
        for _,coll,_ in groups:coll.hide_render=coll!=show
        root.location=(0,0,0)
        scene.render.filepath=str(portraits/('Plate%d.png'%i))
        bpy.ops.render.render(write_still=True)
def verify(groups):
    for i,_,_ in groups:
        file='plate%d.tri'%i
        assert (models/file).read_bytes()==(HERE.parent/'Content/Models'/file).read_bytes(),file
    bpy.ops.wm.open_mainfile(filepath=str(HERE/'Armorer.blend'))
    scene=bpy.context.scene
    for i,name in enumerate(['Harrier','Accord','Cinder','Orbit'],7):
        root=bpy.data.objects[name+' station']
        assert root['stable_id']==i-1
        for f in (1,46,91,136,181):
            scene.frame_set(f)
            assert abs(root.rotation_euler.z-radians(-18+(f-1)*2))<.0001
        assert 120<len(bpy.data.collections[name].objects)<460
        photo=HERE.parent/'Content/Portraits'/('Plate%d.png'%i)
        data=photo.read_bytes()
        assert len(data)>50000 and data[16:24]==bytes.fromhex('0000028000000280') and data[25]==6
    print("PASS four armor models, all original faces, 20 rig keys and 640 px transparent portraits")
if __name__=='__main__':
    groups=author()
    if check:verify(groups)
    else:studio(groups)
