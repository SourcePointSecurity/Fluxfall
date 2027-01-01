"""Build, reopen and evaluate Blender 5.3 hand-weapon assemblies.

Build after ArmatureProbe.cmd and ArmatureForge.py --write. Each scene has
an isolated profile, the fitted glove, a freely following wrist and four
native strikes. --existing --cards renders the actual inventory portraits.
"""
from pathlib import Path
import sys,math
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from ArmatureDesign import *
from ArmatureForge import build,parts,inspection,motion
from AuroraForge import library
import AtelierStudio as craft
import TackleForge
import bpy,numpy as np
from mathutils import Vector,Matrix
TIDE='--tide' in sys.argv
BOOK=HERE/('ArmatureTide.blend' if TIDE else 'ArmatureWorks.blend')
INDICES=list(range(144,COUNT) if TIDE else range(144))
DATA=motion()
FRAMES=DATA.shape[1]
SAMPLES=12
HANDS={}

def matrix(d,j,t):
    if j==0:
        a=craft.receiver(DATA[d.ID,t,0])
        b=craft.receiver(DATA[d.ID,t,10])
        loc=a.translation+b.translation
        m=b@a
        m.translation=loc
        return m
    return craft.receiver(DATA[d.ID,t,j])

def scale_map(m,s):
    return m@Matrix.Diagonal((s,s,s,1.))

def cuff(d,t):
    grip=matrix(d,0,t)
    joint=scale_map(grip,d.Scale)@Vector((-.42,6.27,-2.42))
    arm=Vector((12.,24.,-39.))-joint
    yaw=math.degrees(math.atan2(arm.y,arm.x))
    pitch=math.degrees(math.atan2(arm.z,math.hypot(arm.x,arm.y)))
    base=craft.receiver([0.,0.,0.,pitch,yaw,0.,0.,0.,0.])
    up=base.to_3x3().transposed()@grip.to_3x3()@Vector((0.,0.,1.))
    roll=float(DATA[d.ID,t,11,8])*.44*math.degrees(math.atan2(up.y,max(.36,up.z)))
    return craft.receiver([*joint,pitch,yaw,roll,0.,0.,0.]),(arm.length/42.,d.Scale,d.Scale)
def keyed(o,prop,index,values):
    data=o.animation_data
    group=data.action.layers[0].strips[0].channelbag(data.action_slot)
    f=group.fcurves.new(data_path=prop,index=index)
    f.keyframe_points.add(len(values))
    f.keyframe_points.foreach_set('co',np.stack((np.arange(1,len(values)+1),values),axis=1).astype(np.float32).ravel())
    for k in f.keyframe_points:k.interpolation='LINEAR'
    f.update()
def color(d):
    table=pigments(d.ID)
    def material(k):
        tag='seal' if k in ('matt','strap') else 'light' if k=='signal' else 'anodized' if k in ('shell','shade') else 'inlay'
        m=craft.alloy(d.Die,tag,table[k])
        if 'Swatch' in m:assert k==m['Swatch']
        m['Swatch']=k
        m['Source pigment']=bytes(CODE[k]).hex()
        m['Enamel']=bytes(table[k]).hex()
        return m
    return material
def gauntlet(d,kind,material):
    key=TackleForge.gauntlet(d.finish,kind)
    if key not in library:TackleForge.hand(d.finish)
    name=f'{FIRST+d.ID:03d}  '+('Sleeve' if kind else 'Fingers')
    if key not in HANDS:
        part=craft.textured_mesh(name,library[key],material,8.15+.54*d.finish)
        HANDS[key]=part.data
    else:
        part=bpy.data.objects.new(name,HANDS[key])
        for link in part.material_slots:
            src=link.material['Swatch']
            link.link='OBJECT'
            link.material=material(src)
    part['file']=key+'.tri'
    part['Hand']=1+int(kind)
    return part
def frame(d,scene,p):
    direction=[(.26,-1.,.27),(.33,-1.,.2),(.24,-1.,.392),(.25,-1.,.27),
               (.29,-1.,.68),(.27,-1.,.35),(.17,-1.,.24),(.31,-1.,1.31),
               (.342,-1.,.394),(.264,-1.,.23),(.35,-1.,.344),(.24,-1.,.29),
               (.42,-1.,.31),(.24,-1.,.42),(.23,-1.,.20),(.29,-1.,.36),(.61,-1.,.55),(.18,-1.,.26)][d.Family]
    rot=(-Vector(direction)).to_track_quat('-Z','Y').to_matrix()
    q=p@np.asarray(rot)*d.Scale
    a,b=q.min(0),q.max(0)
    center=rot@Vector((a+b)*.5)
    span=float(max((b[0]-a[0])*1.127,(b[1]-a[1])*2.244))
    label=str(d.ID+FIRST)
    craft.lights(scene,label,center,span,direction,samples=SAMPLES)
    if TIDE:scene.render.threads=1
    profile=scene.camera
    scene.timeline_markers.new('Assembly',frame=1).camera=profile
    lens=bpy.data.cameras.new(label+'   Strike lens')
    lens.type='ORTHO';lens.ortho_scale=212.;lens.clip_end=1700.
    wide=bpy.data.objects.new(label+'   Strike path',lens)
    scene.collection.objects.link(wide)
    target=Vector((58.,0.,-9.))
    wide.location=target+Vector((82.,-226.,78.))
    wide.rotation_euler=(target-wide.location).to_track_quat('-Z','Y').to_euler()
    scene.timeline_markers.new('Lead hand',frame=2).camera=wide
    for t,text in ((27,'Contact'),(62,'Return'),(87,'Unopposed'),(122,'Overhand'),(156,'Weight'),
                   (182,'Technique'),(216,'Art contact')):
        scene.timeline_markers.new(text,frame=t)
    scene.render.resolution_x=1440
    scene.render.resolution_y=720
    scene.camera=profile
    scene['Inspection']=profile.name
    scene['Study']=wide.name
    scene.render.filepath='//../Saved/ArmatureChecks/Plate'+label+'.png'

def studio(d,scene):
    number=d.ID+FIRST;label=f'{number:03d}    {d.name}'
    scene.name=label
    scene['Index']=d.ID
    scene['Weapon']=number
    scene['Family']=FAMILIES[d.Family][1]
    scene['Contact']=FAMILIES[d.Family][3]
    scene['Plate']=craft.DIES[d.Die]
    scene['First person scale']=d.Scale
    scene['Links']=d.Links
    scene.frame_start=1;scene.frame_end=FRAMES;scene.render.fps=60
    group=bpy.data.collections.new(f'{label}  /  Assembly')
    scene.collection.children.link(group)
    root=bpy.data.objects.new(f'{label}  /  Palm',None)
    group.objects.link(root)
    root.empty_display_type='ARROWS';root.empty_display_size=1.72
    root.scale=(d.Scale,)*3
    root['joint']=0
    craft.curves(root,(matrix(d,0,t) for t in range(FRAMES)))
    material=color(d)
    meshes=build(d)
    for j,key in enumerate(parts(d)):
        o=craft.textured_mesh(key,meshes[key],material,8.15+.54*d.finish)
        o.parent=root;group.objects.link(o)
        o['file']=key+'.tri'
        if j:
            o['joint']=j
            craft.curves(o,(matrix(d,j,t) for t in range(FRAMES)))
    hand=bpy.data.collections.new(label+'  /  Glove fit')
    scene.collection.children.link(hand)
    for kind in (False,True):
        o=gauntlet(d,kind,material)
        hand.objects.link(o)
        if kind:
            poses=[cuff(d,t) for t in range(FRAMES)]
            craft.curves(o,(p[0] for p in poses))
            o.scale=(1.,d.Scale,d.Scale)
            keyed(o,'scale',0,[p[1][0] for p in poses])
        else:o.parent=root
        for t in (1,2):
            o.hide_render=t==1
            o.keyframe_insert(data_path='hide_render',frame=t)
    pointcloud=np.vstack([np.asarray(p) for _,_,p,_ in inspection(d,meshes)])
    frame(d,scene,pointcloud)
    scene.frame_set(1)
    print('Mounted',label,d.Links,'acting joints',flush=True)

def check(which):
    checked=triangles=shared=0
    worst=0.
    assert len(bpy.data.scenes)==len(INDICES)
    for die in craft.DIES[5:]:
        im=bpy.data.images.get('T_Atelier_'+die+'.tga')
        assert im and im.packed_file and tuple(im.size)==(2048,2048)
    for scene in bpy.data.scenes:
        if scene['Index'] not in which:continue
        d=SPECS[scene['Index']]
        bpy.context.window.scene=scene
        scene.view_layers[0].update()
        pieces={o['joint']:o for o in scene.objects if 'joint' in o}
        assert set(pieces)==set(range(d.Links+1)),scene.name
        palm=next(o for o in scene.objects if o.get('Hand')==1)
        wrist=next(o for o in scene.objects if o.get('Hand')==2)
        for o in scene.objects:
            if 'file' not in o:continue
            if 'Hand' in o:shared+=craft.geometry_test(o,LIVE/'Content'/'Models'/o['file'])
            else:triangles+=craft.geometry_test(o,MODELS/o['file'])
            assert o.data.uv_layers.active.name=='Die 2K'
            for slot in o.material_slots:
                m=slot.material
                assert m['Enamel']==bytes(pigments(d.ID)[m['Swatch']]).hex(),m.name
        for t in range(FRAMES):
            scene.frame_set(t+1)
            grip=scale_map(matrix(d,0,t),d.Scale)
            sleeve,scale=cuff(d,t)
            target=[(palm,grip),(wrist,sleeve@Matrix.Diagonal((*scale,1.)))]
            target.extend((o,grip@matrix(d,j,t) if j else grip) for j,o in pieces.items())
            for o,desired in target:
                delta=np.abs(np.asarray(o.matrix_world)-np.asarray(desired)).max()
                worst=max(worst,delta)
                assert delta<.002,(o.name,t,delta)
                checked+=1
            assert bool(palm.hide_render)==bool(wrist.hide_render)==(t==0)
        print('Verified',scene.name,'peak',round(worst,6),flush=True)
    print('PASS',len(which),'scenes,',triangles,'source faces,',shared,'glove face instances,',checked,'transforms. Largest error',worst,'cm.',flush=True)
def render(scene,frames,stills,quality):
    i=scene['Index'];d=SPECS[i]
    r=scene.render
    if stills:
        r.film_transparent=True;r.image_settings.color_mode='RGBA'
        CARDS.mkdir(parents=True,exist_ok=True)
        scene.frame_set(1)
        scene.camera=bpy.data.objects[scene['Inspection']]
        craft.tray(scene,CARDS/card(i),samples=quality,frame=1,percent=50)
        return
    for t in frames:
        r.film_transparent=False;r.image_settings.color_mode='RGB'
        scene.frame_set(t)
        scene.camera=bpy.data.objects[scene['Inspection' if t==1 else 'Study']]
        craft.tray(scene,CHECK/f'Still-{i+FIRST}-{t}.png',samples=quality,frame=t,percent=60)

def main():
    args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
    which=[int(n)-FIRST for n in args if n.isdigit()] or INDICES
    if '--check' in args:check(which);return
    if '--existing' not in args:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.context.preferences.filepaths.save_version=0
        for j,i in enumerate(which):
            studio(SPECS[i],bpy.context.scene if not j else bpy.data.scenes.new('Armature'))
        if '--quick' not in args:
            assert which==INDICES
            bpy.ops.wm.save_as_mainfile(filepath=str(BOOK),compress=True)
    if '--render' in args or '--cards' in args:
        quality=next((int(a[6:]) for a in args if a.startswith('--spp=')),SAMPLES)
        frames=[int(a[4:]) for a in args if a.startswith('--f=')] or [1]
        for scene in bpy.data.scenes:
            if scene['Index'] in which:render(scene,frames,'--cards' in args,quality)
if __name__=='__main__':main()
