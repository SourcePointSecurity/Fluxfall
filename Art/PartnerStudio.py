"""Partner Works. Generate, render and verify the Blender 5.3 assembly book."""
import os,sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from PartnerMotion import *
from PartnerWorks import *
from PartnerPigments import master,uv
from PartnerForge import build
import bpy
from mathutils import Matrix,Vector

FILE=ART/'PartnerWorks.blend'
QA=BASE/'QA'/'Partner'
QUICK='--quick' in sys.argv
PORTRAIT={6:(54,36,17),7:(43,44,24),8:(16,26,28),9:(47,48,22),10:(5,-29,31)}
STUDY=[(5,-34,17),(54,26,21),(150,-81,9),(232,143,27),(352,35,12),(366,-62,11),(421,-31,15),(564,-11,8)]
NAMES={0:'Idle',29:'Call',102:'Step',169:'Run',228:'Clear a ledge',288:'Turn',340:'Ready',360:'Strike',397:'Delight',451:'Link',484:'Reply',533:'Bond Art',561:'Release'}

def linear(value):
    return tuple(x/3294.6 if x<=10 else ((x/255+.055)/1.055)**2.4 for x in bytes.fromhex(value))+(1,)

def curves(ob,matrices):
    ob.rotation_mode='QUATERNION'
    if QUICK:
        ob.matrix_basis=Matrix(matrices[0])
        return
    at=[];rotation=[];scale=[]
    prev=None
    for m in matrices:
        p,r,s=Matrix(m).decompose()
        if prev is not None and prev.dot(r)<0:r.negate()
        prev=r
        at.append(tuple(p));rotation.append(tuple(r));scale.append(tuple(s))
    action=bpy.data.actions.new('Rig   '+ob.name)
    slot=action.slots.new('OBJECT',ob.name)
    track=action.layers.new('Mechanical motion')
    strip=track.strips.new(type='KEYFRAME')
    bag=strip.channelbag(slot,ensure=True)
    anim=ob.animation_data_create()
    anim.action=action;anim.action_slot=slot
    frames=np.arange(FRAMES,dtype=np.float32)+1
    for path,keys in (('location',at),('rotation_quaternion',rotation),('scale',scale)):
        for i,values in enumerate(np.array(keys,dtype=np.float32).T):
            f=bag.fcurves.new(data_path=path,index=i)
            f.keyframe_points.add(FRAMES)
            f.keyframe_points.foreach_set('co',np.stack((frames,values),axis=1).ravel())
            for k in f.keyframe_points:k.interpolation='LINEAR'
            f.update()

def glaze(a,j,role):
    signal=channel(a,j)
    name=f'{LABELS[a]}   {role}'+(str(signal) if role=='cue' else '')
    if name in bpy.data.materials:return bpy.data.materials[name]
    m=bpy.data.materials.new(name)
    if not m.node_tree:m.use_nodes=True
    key=colors(a)[role]
    m['Source pigment']=key
    m['Mapped plane']=role if role in DYE else ''
    metal=role in ('steel','joint','brass','ore','trim','gold','edge')
    islight=role in ('lamp','cue')
    hue=colors(a)['main'] if role in DYE else 'c77945' if role=='trim' else key
    base=linear(hue)
    m.metallic=.71 if metal else .12 if role in DYE else .2
    m.roughness=.265 if metal else .32 if role in DYE else .36
    m.diffuse_color=base
    nodes=m.node_tree.nodes;connect=m.node_tree.links.new
    bsdf=nodes.get('Principled BSDF')
    for k,v in (('Base Color',base),('Metallic',m.metallic),('Roughness',m.roughness)):
        bsdf.inputs[k].default_value=v
    if role=='trim':
        tone=bsdf.inputs['Base Color']
        for t,k in ((0,0),(239,0),(240,1),(419,1),(420,2)):
            tone.default_value=linear(('c77945','fcca55','c7eaff')[k])
            if not QUICK:tone.keyframe_insert(data_path='default_value',frame=t+1)
        if QUICK:tone.default_value=base
    if islight:
        bsdf.inputs['Base Color'].default_value=linear('142438')
        bsdf.inputs['Emission Color'].default_value=linear('ffefc5' if role=='lamp' else LAMP[a][signal])
        gain=bsdf.inputs['Emission Strength'];gain.default_value=1.82
        if role=='cue':
            gain.default_value=1.4
            if not QUICK:
                for n,q in enumerate(summary(a)[:,1+signal]):
                    gain.default_value=q*1.76
                    gain.keyframe_insert(data_path='default_value',frame=n+1)
        return m
    bump=nodes.new('ShaderNodeBump')
    bump.location=(-331,-256)
    bump.inputs['Strength'].default_value=.114 if role in DYE else .065
    bump.inputs['Distance'].default_value=.058 if role in DYE else .031
    connect(bump.outputs['Normal'],bsdf.inputs['Normal'])
    if role in DYE:
        image=bpy.data.images.load(str(master(a)),check_existing=True)
        image.alpha_mode='CHANNEL_PACKED'
        image.colorspace_settings.name='sRGB'
        if not image.packed_file:image.pack()
        tex=nodes.new('ShaderNodeTexImage');tex.location=(-724,48)
        tex.image=image;tex.extension='EXTEND'
        connect(tex.outputs['Color'],bsdf.inputs['Base Color'])
        connect(tex.outputs['Alpha'],bump.inputs['Height'])
        bsdf.inputs['Coat Weight'].default_value=.26
        bsdf.inputs['Coat Roughness'].default_value=.27
    else:
        detail=nodes.new('ShaderNodeTexNoise');detail.location=(-736,-124)
        detail.inputs['Scale'].default_value=2.15 if metal else 1.49
        detail.inputs['Detail'].default_value=2.8
        local=nodes.new('ShaderNodeTexCoord');local.location=(-991,-114)
        connect(local.outputs['Object'],detail.inputs['Vector'])
        connect(detail.outputs['Fac'],bump.inputs['Height'])
    return m

def geometry(a,j,name):
    if name in bpy.data.meshes:return bpy.data.meshes[name]
    m=bpy.data.meshes.new(name)
    roles=list(dict.fromkeys(role for _,role,_,_ in d.models[name]))
    points=[];faces=[];slots=[];coords=[]
    for _,role,vertices,polys in d.models[name]:
        start=len(points);points.extend(vertices)
        coords.extend(uv(role,name,vertices) if role in DYE else np.zeros((len(vertices),2)))
        for poly in polys:
            for k in range(1,len(poly)-1):
                faces.append(tuple(start+poly[i] for i in (0,k,k+1)))
                slots.append(roles.index(role))
    m.from_pydata(points,[],faces)
    assert not m.validate(),name
    for role in roles:m.materials.append(glaze(a,j,role))
    m.polygons.foreach_set('material_index',slots)
    if any(role in DYE for role in roles):
        uvlayer=m.uv_layers.new(name='Local enamel')
        uvvalues=np.asarray(coords,dtype=np.float32)[np.asarray(faces).ravel()]
        uvlayer.data.foreach_set('uv',uvvalues.ravel())
    m.update()
    return m

def cast(s,a):
    top=bpy.data.collections.new(LABELS[a]);s.collection.children.link(top)
    root=bpy.data.objects.new(LABELS[a]+'   •   body attitude',None)
    root.empty_display_type='ARROWS';root.empty_display_size=3
    top.objects.link(root);root['owner']=a
    curves(root,tree(a)[0])
    masters=[]
    for far in (False,True):
        if far and QUICK:break
        rack=bpy.data.collections.new(LABELS[a]+('   Distance' if far else '   Close'))
        top.children.link(rack)
        chain=[]
        for j in range(len(joints(a))):
            name=tag(a,j,far)
            ob=bpy.data.objects.new('%02d   '%j+name,geometry(a,j,name))
            ob['species']=a;ob['slot']=j;ob['far']=far;ob['file']=name+'.tri'
            rack.objects.link(ob);chain.append(ob)
            k=0
            for label,role,vertices,faces in d.models[name]:
                group=ob.vertex_groups.get(label) or ob.vertex_groups.new(name=label)
                group.add(list(range(k,k+len(vertices))),1.,'REPLACE')
                k+=len(vertices)
            parent=SKY_BONES[a][j][1] if a in AIR else -1
            ob.parent=root if parent<0 else chain[parent]
            ob.rotation_mode='QUATERNION'
            if far:
                dst=ob.animation_data_create()
                dst.action=masters[j].animation_data.action
                dst.action_slot=masters[j].animation_data.action_slot
            else:
                curves(ob,motion(joint(a,j)))
                masters.append(ob)
        rack.hide_render=rack.hide_viewport=far
    top.hide_render=top.hide_viewport=True

def fit(s,a,t,angle,elevation,fill=.826):
    for coll in s.collection.children:
        coll.hide_render=coll.hide_viewport=coll.name not in ('Stage',LABELS[a])
    if QUICK:
        for ob in s.objects:
            if ob.get('owner')==a:ob.matrix_basis=Matrix(tree(a)[0][t])
            if ob.get('species')==a:ob.matrix_basis=Matrix(motion(joint(a,ob['slot']))[t])
    s.frame_set(t+1);bpy.context.view_layer.update()
    az,el=map(radians,(angle,elevation))
    optical=Vector((cos(az)*cos(el),sin(az)*cos(el),sin(el)))
    orientation=optical.to_track_quat('Z','Y')
    basis=np.array(orientation.to_matrix())
    p=shape(a,t)@basis
    center=Vector(basis@((p.min(axis=0)+p.max(axis=0))*.5))
    s.camera.location=center+optical*490
    s.camera.rotation_euler=orientation.to_euler()
    s.camera.data.ortho_scale=float(max(np.ptp(p[:,:2],axis=0)))/fill

def stage(s):
    s.name='Partner Works'
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.world=bpy.data.worlds.new('Canopy');s.world.color=(.21,.25,.41)
    r=s.render;r.engine='CYCLES';s.cycles.device='CPU';s.cycles.samples=32
    s.cycles.max_bounces=3;s.cycles.use_denoising=True
    r.threads_mode='FIXED';r.threads=2;r.fps=60
    r.resolution_x=r.resolution_y=768;r.resolution_percentage=100
    r.film_transparent=True;r.image_settings.file_format='PNG';r.image_settings.color_mode='RGBA'
    s.view_settings.view_transform='AgX';s.view_settings.look='AgX - Medium High Contrast'
    # Blender and UE have opposite Y conventions for a forward-facing animal.
    graph=s.compositing_node_group=bpy.data.node_groups.new('Game camera','CompositorNodeTree')
    graph.interface.new_socket(name='Image',in_out='OUTPUT',socket_type='NodeSocketColor')
    raw=graph.nodes.new('CompositorNodeRLayers');raw.location=(-348,0)
    flip=graph.nodes.new('CompositorNodeFlip')
    flip.inputs['Flip X'].default_value=True;flip.inputs['Flip Y'].default_value=False
    out=graph.nodes.new('NodeGroupOutput');out.location=(212,0)
    graph.links.new(raw.outputs['Image'],flip.inputs['Image'])
    graph.links.new(flip.outputs['Image'],out.inputs['Image'])
    s.frame_start=1;s.frame_end=FRAMES
    for t,name in NAMES.items():s.timeline_markers.new(name,frame=t+1)
    case=bpy.data.collections.new('Stage');s.collection.children.link(case)
    def light(name,p,size,power,tone):
        source=bpy.data.lights.new(name,'AREA')
        source.energy=power;source.color=tone;source.size=size
        o=bpy.data.objects.new(name,source);case.objects.link(o)
        o.location=p
        o.rotation_euler=(Vector((0,0,24))-Vector(p)).to_track_quat('-Z','Y').to_euler()
    light('Key',(125,-83,146),89,228000,(1,.87,.76))
    light('Apron',(121,91,67),90,108400,(.64,.78,1))
    light('Silhouette',(-90,72,133),79,269000,(.53,.77,1.0))
    light('Brass bounce',(-89,-102,42),54,104000,(1,.45,.22))
    light('Floor bounce',(84,-31,-36),73,48200,(.71,.87,1.))
    camera=bpy.data.cameras.new('Inspection lens')
    s.camera=bpy.data.objects.new('Portrait stage',camera);case.objects.link(s.camera)
    camera.type='ORTHO';camera.clip_end=2000
    r.filepath='//../QA/Partner/Studio.png'

def check(s):
    parts=[o for o in s.objects if o.type=='MESH']
    for c in bpy.data.collections:c.hide_viewport=False
    assert len(parts)==sum(len(joints(a))*2 for a in LABELS)
    for a in LABELS:
        image=bpy.data.images.get(master(a).name)
        assert image and image.packed_file and tuple(image.size)==(2048,2048),a
    for ob in parts:
        m=ob.data
        p=np.empty((len(m.vertices),3),dtype=np.float32);m.vertices.foreach_get('co',p.ravel())
        faces=np.array([f.vertices[:] for f in m.polygons])
        pigments=np.array([list(bytes.fromhex(m.materials[f.material_index]['Source pigment'])) for f in m.polygons])
        expected,col=mesh(tag(ob['species'],ob['slot'],ob['far']))
        assert np.max(abs(p[faces]-expected))<.000508 and np.array_equal(col,pigments),ob.name
    tested=0;worst=0
    for t in range(FRAMES):
        s.frame_set(t+1);bpy.context.view_layer.update()
        for ob in parts:
            a=ob['species'];j=ob['slot']
            drift=np.abs(np.array(ob.matrix_world)-tree(a)[1][j][t])
            error=np.max(drift[:3,3])+np.max(drift[:3,:3])*85
            tested+=1;worst=max(worst,error)
            assert error<.002,(t,ob.name,error)
    print('PASS packed masters, slot pigments, rigid hierarchy and',tested,'transforms, max drift',worst,'cm',flush=True)

def render(s,a,shot,path,samples,percent):
    fit(s,a,*shot)
    s.cycles.samples=samples;s.render.resolution_percentage=percent
    s.render.filepath=str(path)
    bpy.ops.render.render(write_still=True)

def run():
    if '--check' in sys.argv:
        check(bpy.context.scene);return
    QA.mkdir(exist_ok=True,parents=True)
    which=[int(arg) for arg in sys.argv[sys.argv.index('--')+1:] if arg.isdigit()] if '--' in sys.argv else []
    which=which or list(LABELS)
    if '--existing' not in sys.argv:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.context.preferences.filepaths.save_version=0
        s=bpy.context.scene
        build(which);stage(s)
        for a in which:cast(s,a)
        fit(s,which[0],*PORTRAIT[which[0]])
        if not QUICK:
            assert len(which)==5
            bpy.ops.wm.save_as_mainfile(filepath=str(FILE),compress=True)
    s=bpy.context.scene
    if QUICK:
        for a in which:render(s,a,PORTRAIT[a],QA/f'Quick{a}.png',6,77)
    if '--study' in sys.argv:
        for a in which:
            for i,shot in enumerate(STUDY):render(s,a,shot,QA/f'Study{a}-{i}.png',6,51)
    if '--render' in sys.argv:
        for a in which:render(s,a,PORTRAIT[a],PORTRAITS/f'Pet{a}.png',32,100)

if __name__=='__main__':run()
