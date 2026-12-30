"""Build the 36 portable Blender rigs and their per-character stages.

Run Art/HighcourtArtCheck.py --keys before this script. Build from a
factory startup with automatic execution disabled. No startup handlers,
Python drivers, networked resources or external texture links are needed
to inspect the saved poses. Use --test ID for a small preview scene.
"""
import sys,math
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
import bpy
from mathutils import Matrix,Vector,Euler
from HighcourtTimeline import *
import HighcourtEnamel as surface

args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
draft='--test' in args
order=[int(x) for x in args if x.isdigit()] or ([0] if draft else list(range(36)))
assert all(0<=i<36 for i in order)
assert draft or order==list(range(36))
assert len(order)==len(set(order))
PROOF.mkdir(parents=True,exist_ok=True)
BOOK=(PROOF/'Study.blend' if draft else ART/'HighcourtArt.blend')
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
bpy.context.preferences.filepaths.file_preview_type='NONE'
UNITS=.01
def curves(obj,rows):
    # Each row represents a relative transform. Match quaternion signs
    # before interpolation, including roots with a mirrored Y mounting.
    samples=[]
    previous=None
    for p,b in rows:
        m=Matrix(b.tolist()).to_4x4()
        _,rot,scale=m.decompose()
        if previous is not None and previous.dot(rot)<0:rot.negate()
        previous=rot
        samples.append([*np.multiply(p,UNITS),*rot,*scale])
    assert len(samples)==FRAMES
    data=np.array(samples,'f')
    assert np.isfinite(data).all() and np.abs(data[:,7:]).min()>.001
    obj.rotation_mode='QUATERNION'
    obj.location=tuple(data[0,:3])
    obj.rotation_quaternion=tuple(data[0,3:7])
    obj.scale=tuple(data[0,7:10])
    channels=[]
    for field,start,end in [('location',0,3),('rotation_quaternion',3,7),('scale',7,10)]:
        for axis,column in enumerate(data[:,start:end].T):
            if np.ptp(column)>1.e-7:channels.append((field,axis,column))
    if not channels:return
    action=bpy.data.actions.new(obj.name+'  •  Five seconds')
    slot=action.slots.new('OBJECT',obj.name)
    track=action.layers.new('Actuator')
    strip=track.strips.new(type='KEYFRAME')
    curves=strip.channelbag(slot,ensure=True).fcurves
    motion=obj.animation_data_create()
    motion.action=action
    motion.action_slot=slot
    frames=np.arange(FRAMES,dtype='f')+1
    for field,axis,column in channels:
        mask=np.ones(len(data),bool)
        mask[1:-1]=(column[:-2]!=column[1:-1])|(column[1:-1]!=column[2:])
        f=curves.new(data_path=field,index=axis)
        f.keyframe_points.add(int(mask.sum()))
        f.keyframe_points.foreach_set('co',np.stack((frames[mask],column[mask]),axis=1).ravel())
        for key in f.keyframe_points:key.interpolation='LINEAR'
        f.update()
def collection(c,name):
    q=bpy.data.collections.new(name)
    c.children.link(q)
    return q
def add(c,name,data=None,parent=None):
    obj=bpy.data.objects.new(name,data)
    c.objects.link(obj)
    if parent is not None:obj.parent=parent
    return obj
def assemble(scene,i):
    t=KINDS[i]
    num=f'{i:02}  '
    card=look(i)
    skin=collection(scene.collection,num+NAMES[i])
    body=collection(skin,num+'Foundation')
    outer=collection(skin,num+'Highcourt')
    actor=add(skin,num+NAMES[i]+'  •  Stage root')
    actor.empty_display_type='CIRCLE'
    actor.empty_display_size=.31
    actor['Chassis']=t
    actor['Edition']=i
    actor['Design']=DESIGN[i][3]
    actor['Element']=card['element']
    actor['Patterns']=' / '.join(DESIGN[i][4:7])
    actor['Guard']=DESIGN[i][7]
    keys=timeline(t)
    size=SIZES[t]
    curves(actor,[(pose.p*size,pose.rot*size) for pose in keys])
    mounts={0:actor}
    clouds=[]
    for k,h in enumerate(keys[0].parts):
        part=surface.base(t,k,h)
        ob=add(body,num+f'{k:02}  '+h.model,part,actor)
        ob['Host joint']=k
        ob['Socket']=h.socket
        if h.socket>=0:
            assert h.socket not in mounts
            mounts[h.socket]=ob
        curves(ob,[(pose.parts[k].p,pose.parts[k].rot) for pose in keys])
        clouds.append(hostcloud(h.model))
    items=[]
    source=tracks()[i]
    armor=[]
    for j,p in enumerate(card['parts']):
        m=surface.overlay(i,j)
        dad=p['parent']
        parent=items[dad] if dad>=0 else mounts[p['socket']]
        link=add(outer,num+f'A{j:02}  '+p['name'],m,parent)
        link['Armor joint']=j
        link['Socket']=p['socket']
        link['Clearance bits']=p['guard']
        link['Source TRI']=file(i,j)
        rows=[(v[3:],M(*v[:3])) for v in source[:,j]]
        curves(link,rows)
        items.append(link)
        vs=np.empty((len(m.vertices),3),'f')
        m.vertices.foreach_get('co',vs.ravel())
        armor.append(vs/UNITS)
    assert len(items)==len(card['parts'])
    # Include actual surface samples, avoiding the exaggerated negative
    # space that can be introduced by projecting rotated bounding boxes.
    poses=[]
    for n in sorted(set(range(0,FRAMES,4))|{23,40,43,47,62,93,98,100,123,150}):
        body=keys[n]
        host=[]
        for h,v in zip(body.parts,clouds):
            host.append(v@(body.rot@h.rot).T+body.p+body.rot@h.p)
        world=attached(i,n,card['parts'])
        layers=[v@b.T+p for (p,b),v in zip(world,armor)]
        poses.append(np.vstack(host+layers)*(UNITS*size))
    return skin,poses
@lru_cache(None)
def hostcloud(name):
    return np.unique(mesh(name)[1].reshape(-1,3),axis=0)
def title(i):return f'{i+1:02}   {NAMES[i]}   /   {DESIGN[i][2]}'
def stages(scene):
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=1.
    scene.frame_start=1
    scene.frame_end=FRAMES
    scene.frame_preview_start=1
    scene.frame_preview_end=FRAMES
    scene.render.fps=RATE
    scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='PNG'
    scene.render.image_settings.color_mode='RGB'
    scene.render.image_settings.color_depth='8'
    for name,f in [('Watch',1),('Gather',12),('Danger',41),('Impact',48),
        ('Counter',63),('Fury',78),('Overload',96),('Break',100),('Open',124),('Settle',149)]:
        scene.timeline_markers.new(name,frame=f)
    scene.display.shading.light='STUDIO'
    scene.display.shading.studio_light='paint.sl'
    scene.display.shading.color_type='MATERIAL'
    scene.display.shading.show_cavity=True
    scene.display.shading.cavity_type='BOTH'
    scene.display.shading.show_shadows=True
    scene.display.shading.show_object_outline=False
    scene.display.shading.show_specular_highlight=True
    scene.display.shading.background_type='WORLD'
    scene.display.render_aa='16'
def camera(c,name,focus,position,span):
    cam=bpy.data.cameras.new(name)
    cam.type='ORTHO'
    cam.ortho_scale=span
    cam.clip_start=.02
    cam.clip_end=302.
    cam.passepartout_alpha=1.
    cam.lens=78.
    ob=add(c,name,cam)
    ob.location=Vector(position)
    ob.rotation_euler=(Vector(focus)-ob.location).to_track_quat('-Z','Y').to_euler()
    return ob
def bounds(clouds,tilt,angle):
    basis=M(tilt,angle)
    low=np.full(3,1.e6)
    high=-low
    for v in clouds:
        points=v@basis
        low=np.minimum(low,points.min(0))
        high=np.maximum(high,points.max(0))
    center=(low+high)*.5
    focus=basis@center
    return high-low,focus,basis[:,0]
TINT={
 'Cinder':(1.,.27,.093),'Brine':(.041,.91,.75),'Arc':(.08,.79,.95),
 'Sun':(1.,.62,.21),'Rime':(.28,.59,1.),'Void':(.72,.24,1.)}
def area(c,name,where,direction,energy,size,color,bar=1.):
    lamp=bpy.data.lights.new(name,'AREA')
    lamp.shape='DISK' if bar==1 else 'RECTANGLE'
    lamp.size=size
    if bar!=1:lamp.size_y=size*bar
    lamp.energy=energy
    lamp.color=color
    ob=add(c,name,lamp)
    ob.location=Vector(where)
    ob.rotation_euler=(Vector(direction)-ob.location).to_track_quat('-Z','Y').to_euler()
    return ob
@lru_cache(None)
def metal(name,base,reflection,rough,shine=0.):
    m=bpy.data.materials.new(name)
    m.diffuse_color=(*base,1.)
    m.roughness=rough
    m.metallic=reflection
    if not m.node_tree:m.use_nodes=True
    p=m.node_tree.nodes.get('Principled BSDF')
    p.inputs['Base Color'].default_value=m.diffuse_color
    p.inputs['Metallic'].default_value=reflection
    p.inputs['Roughness'].default_value=rough
    if shine:
        p.inputs['Emission Color'].default_value=m.diffuse_color
        p.inputs['Emission Strength'].default_value=shine
    return m
def floor(c,scale,element):
    # A coved stage is independent of the boss. Contact shadows, metal
    # reflections and the scale of the measuring ring are physical.
    def part(name,pts,fs,material):
        m=bpy.data.meshes.new(name)
        m.from_pydata(pts,[],fs)
        m.materials.append(material)
        m.polygons.foreach_set('use_smooth',np.ones(len(fs),dtype='?'))
        m.update()
        ob=add(c,name,m)
        ob.scale=(scale,)*3
        return ob
    profile=[(2.1,-.004),(-.71,-.004)]
    for a in np.linspace(0.,pi*.5,44)[1:]:
        profile.append((-.71-.64*sin(a),-.004+.64*(1.-cos(a))))
    profile.append((-1.35,3.71))
    v=[(x,y,z) for x,z in profile for y in (-3.2,3.2)]
    fs=[(k,k+1,k+3,k+2) for k in range(0,len(v)-2,2)]
    part('Cove',v,fs,metal('Slate',(.008,.016,.031),.24,.56))
    def arc(r,width,z,lo,hi,n,points,faces):
        start=len(points)
        for a in np.linspace(lo,hi,n+1):
            s,h=sin(a),cos(a)
            points.extend([(r*h,r*s,z),((r+width)*h,(r+width)*s,z)])
        for k in range(start,start+n*2,2):faces.append((k,k+1,k+3,k+2))
    v=[];fs=[]
    for r,w in ((.303,.004),(.345,.0018),(.352,.0026)):
        arc(r,w,-.0031,0.,2*pi,128,v,fs)
    for k in range(96):
        r=.335-(.011 if k%8==0 else 0.)
        a=k*pi/48
        arc(r,.341-r,-.0027,a-.002,a+.002,1,v,fs)
    part('Escapement',v,fs,metal('Antique pewter',(.126,.155,.192),.82,.29))
    v=[];fs=[]
    for k in range(8):
        a=2*pi*k/8
        arc(.359,.003,-.0026,a-.13,a+.13,11,v,fs)
    part('Tell ring',v,fs,metal('Ring / '+element,TINT[element],.44,.28,.43))
def studio(s,i,poses):
    stages(s)
    s['Identity']=i
    s['Chassis']=KINDS[i]
    s['Authoring']='Highcourt'
    s.render.engine='CYCLES'
    s.cycles.device='CPU'
    s.cycles.use_adaptive_sampling=True
    s.cycles.adaptive_threshold=.031
    s.cycles.samples=36
    s.cycles.max_bounces=5
    s.cycles.diffuse_bounces=2
    s.cycles.glossy_bounces=2
    s.cycles.use_denoising=True
    s.view_settings.view_transform='AgX'
    s.view_settings.look='AgX - Medium High Contrast'
    s.view_settings.exposure=.0
    s.render.resolution_x=s.render.resolution_y=1920
    s.render.film_transparent=False
    s.render.filepath=f'//../Saved/Release13/HighcourtArtProof/Studio{i:02d}.png'
    group=collection(s.collection,f'{i:02}  Studio')
    element=DESIGN[i][2]
    ink=np.array(TINT[element])
    s.world=bpy.data.worlds.new('Blue nickel '+str(i))
    s.world.color=(.041,.079,.132)
    # Two camera views are fitted against the entire rehearsal. A closer
    # inspection camera stays fixed at the upper third of the cast.
    side=(-1.,1.)[(i//3+i)%2]
    angle=side*(25,20,22,22,25,23,17,23,16,25,27,25,20,22,14,26,17,23,
                19,27,22,16,22,18,24,26,22,19,17,16,20,26,20,19,26,28)[i]
    height=7. if i in (13,28) else 10. if i in (0,3,4,11,15,25,26,31,34) else 8.
    span,center,direction=bounds(poses,height,angle)
    size=max(span[1:])*1.145
    s.camera=camera(group,'Portrait  /  '+NAMES[i],center,center+direction*size*2,size)
    s.camera['Lens']='Full action'
    size2,world,normal=bounds(poses,9.,180.+side*24.)
    rear=camera(group,'Reverse  /  '+NAMES[i],world,world+normal*size*2,max(size2[1:])*1.145)
    rear['Lens']='Armor back'
    crop=center+np.array((size*.07,0.,span[2]*.17))
    close=camera(group,'Engraving  /  '+NAMES[i],crop,crop+M(4.,-side*22.)[:,0]*size*2,size*.54)
    close['Lens']='Detail'
    floor(group,size,element)
    for name,where,target,power,color,width,h in [
       ('Silk',(.63,-.76,.97),(.03,0.,.19),20.3,(1.,.87,.73),.555,.73),
       ('Sky',(.69,.84,.41),(0.,0.,-.11),6.,(.32,.67,1.),.82,1.2),
       ('Blade',(-.62,.44,.68),(0.,0.,0.),36.,(.37,.86,1.),.23,2.9),
       ('Foil',(-.69,-.56,.31),(0.,0.,.04),22.6,tuple(.21+ink*.79),.19,3.45),
       ('Strip',(.57,.083,-.08),(0.,0.,-.13),.65,(.86,.89,1.),.43,.11),
       ('Cyclorama',(-.68,.1,.23),(-1.35,0.,.21),4.6,tuple(.19+ink*.61),.83,1.)]:
        area(group,name,center+np.array(where)*size,center+np.array(target)*size,
           power*size*size,width*size,color,h)
    s.frame_set(30)
    return angle
def gallery(s,sources):
    stages(s)
    s.name='00   Highcourt   /   Collection'
    s['Authoring']='Highcourt overview'
    s.world=bpy.data.worlds.new('Gallery')
    s.world.color=(.012,.019,.035)
    s.render.engine='BLENDER_WORKBENCH'
    s.render.filepath='//../Saved/Release13/HighcourtArtProof/Cast.png'
    s.render.resolution_x=3840
    s.render.resolution_y=4224
    s.view_settings.view_transform='Standard'
    s.view_settings.exposure=.62
    cols=min(6,len(sources))
    rows=math.ceil(len(sources)/cols)
    stage=collection(s.collection,'Names and shared models')
    for j,(i,skin,span,focus,angle) in enumerate(sources):
        x,y=j%cols,j//cols
        pos=Vector((0.,float(x)-(cols-1)*.5,(rows*.5-y-.5)*1.1))
        instance=add(stage,f'{i:02}  '+NAMES[i]+'  Instance')
        instance.instance_type='COLLECTION'
        instance.instance_collection=skin
        size=.835/max(span[1:])
        instance.scale=(size,)*3
        instance.rotation_euler.z=radians(-angle)
        offset=instance.rotation_euler.to_matrix()@Vector(focus)
        instance.location=pos-offset*size+Vector((0.,0.,.045))
        label=bpy.data.curves.new(f'Name   {i:02}','FONT')
        label.body=f'{i+1:02}   /   '+NAMES[i].upper()
        label.align_x='CENTER';label.align_y='CENTER'
        label.size=.049
        label.space_character=1.09
        label.materials.append(metal('Lettering',(.75,.81,.89),.03,.9))
        line=add(stage,'Title  /  '+NAMES[i],label)
        line.location=pos+Vector((1.,0.,-.415))
        line.rotation_euler=(pi/2,0.,pi/2)
    s.camera=camera(stage,'Cast',(0.,0.,0.),(11.,0.,0.),max(cols*1.1,rows*1.1)*1.023)
    s.frame_set(30)
def write_notes():
    info=bpy.data.texts.new('Start here')
    info.write('Highcourt    |    Fluxfall\n\n')
    info.write('Choose a scene by name in the scene selector. The opening scene is an index of linked models. ')
    info.write('Each character scene has an editable host, fitted armor, a stage, and three cameras.\n\n')
    info.write('Play frames 1 through 151 at 30 fps. The two attacks crest near frames 48 and 100. ')
    info.write('The duel shows a charge, recoil, opening, second charge, and recovery. ')
    info.write('Armor curves use the game sampler. The five Mael and Summit stages use native host solves. ')
    info.write('Other stage poses are representative socket rehearsals. No damage or navigation logic runs here.\n\n')
    info.write('All seven source maps are packed. Each material records the pigment in sRGB hex. ')
    info.write('Press and Die are local projected UVs. Use Cycles in the individual scenes to inspect the finish.\n\n')
    for i in order:info.write(f'{i+1:02}   {NAMES[i]}    /    {DESIGN[i][2]}    /    {DESIGN[i][3]}\n')
def build():
    board=bpy.context.scene
    sources=[]
    for i in order:
        s=bpy.data.scenes.new(title(i))
        s.use_fake_user=True
        skin,poses=assemble(s,i)
        angle=studio(s,i,poses)
        span,focus,_=bounds(poses,0.,angle)
        sources.append((i,skin,span,focus,angle))
        print('Highcourt scene',title(i),len(skin.all_objects),'objects',flush=True)
        del poses
    gallery(board,sources)
    write_notes()
    if not draft:surface.pack_stock()
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type=='VIEW_3D':
                view=area.spaces.active
                view.clip_end=520
                view.region_3d.view_perspective='CAMERA'
                view.shading.type='SOLID'
                view.shading.color_type='MATERIAL'
                view.shading.light='STUDIO'
                view.shading.studio_light='paint.sl'
                view.overlay.show_overlays=False
    bpy.context.view_layer.update()
    bpy.ops.wm.save_as_mainfile(filepath=str(BOOK),compress=True,relative_remap=False)
    print('Highcourt studio PASS',BOOK,len(order),'stages',len(bpy.data.actions),'actions',flush=True)
if __name__=='__main__':build()
