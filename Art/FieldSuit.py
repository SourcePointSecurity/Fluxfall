"""Fluxfall armor atelier. Blender 5.3, scripted full-body fitting rig.
Prerequisites: FieldSuitGeometry.py and the native Rounds/FieldSuitProbe.cpp
with --refresh to update the compressed armature motion cache. The operator
heads are actual portrait meshes. --render writes a full-body sample under Saved.
"""
from pathlib import Path
from math import pi,cos,sin
from collections import defaultdict
import sys,zlib,re
import bpy
from mathutils import Matrix,Vector,Quaternion
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
root=here.parent
src=root/'Source/Flux'
art=root/'Content/Models'
work=root/'Saved/Release13'
cache=here/'FieldSuitCycle.z'
if '--refresh' in sys.argv:
    cache.write_bytes(zlib.compress((work/'FieldSuitRig.txt').read_bytes().replace(b'\r\n',b'\n'),9))
parents={}
rest={}
pose=defaultdict(dict)
for line in zlib.decompress(cache.read_bytes()).decode().splitlines():
    kind,a,b,*values=line.split()
    data=list(map(float,values));j=int(b)
    if kind=='parent':
        parents[int(a)]=j;rest[int(a)]=Vector(data)
    else:
        pose[int(a)][j]=Matrix.Translation(Vector(data[:3]))@Quaternion(data[3:]).to_matrix().to_4x4()@Matrix.Translation(-rest[j])
assert len(parents)==39 and len(pose)==241
labels='Pelvis Spine Chest Neck Helmet Upper.L Fore.L Palm.L Upper.R Fore.R Palm.R Thigh.L Calf.L Foot.L Thigh.R Calf.R Foot.R Veil Pendant'.split()
for side in ('L','R'):
    for finger in ('Thumb','Index','Middle','Ring','Little'):
        labels.extend((finger+'.'+side,finger+'Tip.'+side))
assert len(labels)==len(parents)
pilots='vega moss lux flint nyx sol rook iris tern briar lyra beryl echo ferris kora vale juno cairn rill orris suri kest'.split()
sets='Breakwater Heartroot Starweave Firewatch Quickdraw Hourglass Deepwell Highcall Ashcoil Rimeshell Sparkline Seabound Sunforge Nightjar Thornjaw Moonglass'.split()
slots='Helmet Visor Gorget Pauldrons Mail Cuirass Bracers Gauntlets Belt Legplates Greaves Boots Cloak Amulet'.split()
tints='267592 338769 7262ac bc4633 aa6b3c bc8b36 16717f 65799c 963833 4c8dad 544b9c 157775 8b6327 405b7a 426842 744776'.split()
tier='bacada 6fea94 54beff c78afa ffb453 ff6980'.split()
head_data=(src/'FieldSuit.cpp').read_text().split('static const FVector Ratios[]={',1)[1].split('};',1)[0]
head_scales=[list(map(float,row.split(','))) for row in re.findall(r'\{([^{}]+)\}',head_data)]
assert len(head_scales)==22
base_parts='hips spine chest neck head upper fore palm upper fore palm thigh calf foot thigh calf foot'.split()
mounts=[4,4,3,8,1,2,9,10,0,14,15,16,17,18]
pairs={3:5,6:6,7:7,9:11,10:12,11:13}
titles=['Seawall','Briarheart','Twin suns','Matchlock','Rook','Daybreak','Wellstone','Beacon',
        "Breaker's oath",'Scarlet seal','Eclipse','Dragon tooth','Slipknot','Last light','Night pool','Resonance',
        'Smolder','Hoarfrost','Fulcrum','Salt pearl','Lion sun','Echo vane','Bramble','Dark star',
        'Ash signet','Glacier','Relay pin','Undertow','Morning','Wind song','Hook tooth','Twilight']

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
if hasattr(bpy.context.preferences.filepaths,'file_preview_type'):
    bpy.context.preferences.filepaths.file_preview_type='NONE'
scene=bpy.context.scene
scene.render.engine='CYCLES';scene.cycles.samples=10;scene.cycles.use_denoising=True
scene.cycles.device='CPU';scene.render.threads_mode='FIXED';scene.render.threads=1
scene.world=bpy.data.worlds.new('Shipyard blue')
scene.world.color=(.042,.065,.103)
scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=.01
scene.frame_start=1;scene.frame_end=241;scene.render.fps=30
scene.render.resolution_x=750;scene.render.resolution_y=910;scene.render.resolution_percentage=100
for title,num in [('Neutral',1),('Draw breath',29),('Brace',68),('Scan port',103),('Exhale',141),('Weight shift',185),('Release',220),('Loop seam',241)]:
    scene.timeline_markers.new(title,frame=num)
def group(name):
    col=bpy.data.collections.new(name)
    scene.collection.children.link(col)
    return col
body=group('01  Pilot | 39 joints')
heads=group('02  Original character heads')
rack=[group('%02d  %s'%(i+3,x)) for i,x in enumerate(sets)]
rings=group('11  Jewelry | paired fingers')
dock=group('12  Presentation stage')
data=bpy.data.armatures.new('Field suit skeleton')
rig=bpy.data.objects.new('Atelier | live fitting',data)
body.objects.link(rig)
rig.show_in_front=False
data.display_type='OCTAHEDRAL'
bpy.context.view_layer.objects.active=rig;rig.select_set(True)
bpy.ops.object.mode_set(mode='EDIT')
for j,name in enumerate(labels):
    b=data.edit_bones.new(name)
    b.head=rest[j]
    child=next((n for n in range(j+1,len(labels)) if parents[n]==j),None)
    if j in (7,10):b.tail=rest[j]+Vector((1.5,0,-8))
    elif j in (13,16):b.tail=rest[j]+Vector((14,0,-3))
    elif j==4:b.tail=rest[j]+Vector((0,0,24))
    elif j==17:b.tail=rest[j]+Vector((-8,0,-96))
    elif j==18:b.tail=rest[j]+Vector((7,0,-14))
    elif child is None:b.tail=rest[j]+Vector((0,0,-4))
    else:b.tail=rest[child]
    if parents[j]>=0:
        b.parent=data.edit_bones[labels[parents[j]]]
        b.use_connect=False
bpy.ops.object.mode_set(mode='OBJECT')
bind=[b.matrix_local.copy() for b in (data.bones[n] for n in labels)]
pivots=[rig.pose.bones[n] for n in labels]
for p in pivots:p.rotation_mode='QUATERNION'
# Bake each local matrix from the parent pose and the armature's true
# edit-bone orientation. No Euler interpolation and no parent-space drift.
prev={}
for frame in range(1,242):
    world=[pose[frame][j]@bind[j] for j in range(len(labels))]
    for j,p in enumerate(pivots):
        parent=parents[j]
        basis=bind[j].inverted()@world[j] if parent<0 else bind[j].inverted()@bind[parent]@world[parent].inverted()@world[j]
        pos=basis.to_translation()
        q=basis.to_quaternion()
        if j in prev and q.dot(prev[j])<0:q.negate()
        prev[j]=q.copy()
        p.location=pos
        p.rotation_quaternion=q
        p.keyframe_insert('location',frame=frame,group=p.name)
        p.keyframe_insert('rotation_quaternion',frame=frame,group=p.name)
rig.animation_data.action.name='Breathe | settle | scan | reset'
rig['Sample rate']=30;rig['Duration']=8
rig['Playback']='Bone-local transforms from FieldSuitRig::Sample, 30 Hz, feet locked on the deck'
image=bpy.data.images.load(str(here/'T_Galleria.tga'))
image.colorspace_settings.name='Non-Color';image.alpha_mode='CHANNEL_PACKED'
image.filepath='//T_Galleria.tga'
mats={}
def linear(code):
    def channel(v):
        t=v/255.
        return t/12.92 if t<.04045 else ((t+.055)/1.055)**2.4
    return tuple(channel(c) for c in bytes.fromhex(code))+(1.,)
def material(key,dye,light):
    raw=key
    hot=key=='ff355c'
    if hot:key=light
    elif key=='1655dd':key=dye
    elif key=='e61933':key='56daba'
    elif key=='21ef4a':key='c39cff'
    elif key=='bd25eb':key='f0a554'
    cloth=raw in ('141c29','293544','664335')
    mark=(key,hot,cloth)
    if mark in mats:return mats[mark]
    c=linear(key)
    mat=bpy.data.materials.new(('Jewel ' if hot else 'Weave ' if cloth else 'Enamel ')+key.upper())
    mat.diffuse_color=c;mat.use_nodes=True
    n=mat.node_tree.nodes;links=mat.node_tree.links
    base=n.get('Principled BSDF')
    base.inputs['Base Color'].default_value=c
    base.inputs['Metallic'].default_value=.08 if cloth else .49
    base.inputs['Roughness'].default_value=.33
    if hot:
        base.inputs['Emission Color'].default_value=c;base.inputs['Emission Strength'].default_value=2.15
    else:
        tex=n.new('ShaderNodeTexImage');tex.image=image;tex.location=(-895,122)
        scale=n.new('ShaderNodeMath');scale.operation='MULTIPLY_ADD';scale.location=(-601,332)
        scale.inputs[1].default_value=.53;scale.inputs[2].default_value=.75
        links.new(tex.outputs['Alpha'],scale.inputs[0])
        mix=n.new('ShaderNodeVectorMath');mix.operation='SCALE';mix.location=(-322,373)
        mix.inputs[0].default_value=c[:3]
        links.new(scale.outputs[0],mix.inputs['Scale'])
        links.new(mix.outputs[0],base.inputs['Base Color'])
        sep=n.new('ShaderNodeSeparateColor');sep.location=(-602,85)
        links.new(tex.outputs['Color'],sep.inputs[0])
        rough=n.new('ShaderNodeMath');rough.operation='MULTIPLY_ADD';rough.location=(-339,121)
        rough.inputs[1].default_value=.18;rough.inputs[2].default_value=.58 if cloth else .21
        links.new(sep.outputs['Blue'],rough.inputs[0])
        links.new(rough.outputs[0],base.inputs['Roughness'])
        bump=n.new('ShaderNodeBump');bump.location=(-291,-168)
        bump.inputs['Strength'].default_value=.24 if cloth else .17
        bump.inputs['Distance'].default_value=.082 if cloth else .039
        links.new(tex.outputs['Alpha'],bump.inputs['Height'])
        links.new(bump.outputs['Normal'],base.inputs['Normal'])
    mats[mark]=mat
    return mat

items=[]
def fit(name,key,joint,collection,*,offset=(0,0,0),scale=(1,1,1),visible=True,swatch='317a96',hue='8cf0dc',left=False,slot=-1,cut=-1,hero=-1):
    vertices=[];faces=[];colors=[];numbers={};used={}
    base=rest[joint] if joint>=0 else Vector()
    delta=Vector(offset)
    x,y,h=scale
    thumb=Matrix.Rotation((54 if left else -54)*pi/180,3,'Z') if slot in (14,19) else None
    for row in (art/(key+'.tri')).read_text('ascii').splitlines():
        r,g,b,*pos=row.split()
        color='%02x%02x%02x'%(int(r),int(g),int(b))
        if color not in used:used[color]=len(used)
        indices=[]
        for i in [0,3,6]:
            p=tuple(float(v) for v in pos[i:i+3])
            if p not in numbers:
                numbers[p]=len(vertices)
                v=Vector((p[0]*x,p[1]*y*(-1 if left else 1),p[2]*h))
                vertices.append((thumb@v if thumb else v)+base+delta)
            indices.append(numbers[p])
        if len(set(indices))<3:continue
        faces.append(indices if left else list(reversed(indices)));colors.append(used[color])
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(vertices,[],faces);mesh.update()
    for code in used:mesh.materials.append(material(code,swatch,hue))
    uv=mesh.uv_layers.new(name='Pitted metal | local')
    for polygon,index in zip(mesh.polygons,colors):
        polygon.material_index=index
        n=polygon.normal
        size=74. if joint<19 else 24.
        ref=Vector((1,0,0) if abs(n.z)>.97 else (0,0,1))
        u=ref.cross(n).normalized()/size;v=n.cross(u)
        for a in polygon.loop_indices:
            p=vertices[mesh.loops[a].vertex_index]-base
            uv.data[a].uv=(u.dot(p),v.dot(p))
    obj=bpy.data.objects.new(name,mesh);collection.objects.link(obj)
    if joint>=0:
        obj.parent=rig
        group=obj.vertex_groups.new(name=labels[joint]);group.add(list(range(len(vertices))),1.,'REPLACE')
        mod=obj.modifiers.new(name='Bind to fitted joint',type='ARMATURE');mod.object=rig
        obj['joint']=joint
    obj['source']=key;obj['slot']=slot;obj['cut']=cut;obj['pilot']=hero
    obj.hide_render=not visible;obj.hide_set(not visible)
    items.append(obj)
    return obj
for j,key in enumerate(base_parts):
    if j==4:continue
    fit(key.title()+' | '+labels[j],'suit_'+key,j,body,left=j in (5,6,7,11,12,13),swatch='af622e')
fit('Docking plate','suit_stage',-1,dock)
for j,label in enumerate(pilots):
    key=('deck_' if j<12 else '')+label+'_head'
    fit(label.title()+' | face',key,4,heads,scale=head_scales[j],visible=j==0,hero=j)
    fit(label.title()+' | patch',f'suit_pilot_{j:02d}',2,heads,visible=j==0,swatch='de7735',offset=(6.41,0,0),hero=j)
for k in range(10):
    d=k%5
    lengths=[6.2,7.9,8.8,8.,6.95]
    width=1.08 if d==0 else .88 if d==4 else 1.
    for s in range(2):
        j=19+k*2+s
        fit(labels[j],'suit_tip' if s else 'suit_digit',j,body,scale=(width,width,lengths[d]/8.),left=k<5)
for i,label in enumerate(slots):
    for k,line in enumerate(sets):
        code=f'suit_gear_{128*(k//8)+i*8+k%8:03d}'
        name=line+' | '+label
        fit(name+('.R' if i in pairs else ''),code,mounts[i],rack[k],visible=k==0,swatch=tints[k],hue=tier[(k+i)%6],slot=i,cut=k)
        if i in pairs:
            fit(name+'.L',code,pairs[i],rack[k],left=True,visible=k==0,swatch=tints[k],hue=tier[(k+i)%6],slot=i,cut=k)
for k,title in enumerate(titles):
    d=k%10
    width=1.08 if d%5==0 else .88 if d%5==4 else 1.
    fit(title+f' | band {k+1:02d}',f'suit_gear_{128*(k//16)+112+k%16:03d}',19+2*d,rings,scale=(width,)*3,left=d<5,
        visible=k<10,swatch=tints[8*(k//16)+k%8],hue=tier[k%6],slot=14+d,cut=k)

def point_camera(center,origin,extent):
    cam=scene.camera
    cam.location=origin
    cam.rotation_euler=(Vector(center)-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.ortho_scale=extent
camera=bpy.data.cameras.new('Armor studio')
scene.camera=bpy.data.objects.new('Armor studio',camera);dock.objects.link(scene.camera)
camera.type='ORTHO';camera.clip_end=3100
point_camera((0,0,91),(370,-130,133),213)
for name,at,col,energy,size in [
        ('Amber key',(207,-158,246),(1,.89,.79),1130000,187),
        ('Cool rim',(-116,164,235),(.49,.77,1.),1250000,152),
        ('Broad fill',(187,184,71),(.63,.83,1.),763000,180),
        ('Copper edge',(-122,-124,112),(1.,.49,.23),594000,84)]:
    light=bpy.data.lights.new(name,'AREA');light.energy=energy;light.color=col;light.size=size
    actor=bpy.data.objects.new(name,light);dock.objects.link(actor)
    actor.location=at;actor.rotation_euler=(Vector((0,0,96))-actor.location).to_track_quat('-Z','Y').to_euler()
scene.frame_set(57)
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            space=area.spaces.active
            space.region_3d.view_distance=232
            space.region_3d.view_location=(0,0,91)
            space.region_3d.view_rotation=scene.camera.rotation_euler.to_quaternion()
            space.region_3d.view_perspective='ORTHO'
            space.shading.color_type='MATERIAL'
            space.overlay.show_overlays=False
rig.select_set(False)
bpy.ops.wm.save_as_mainfile(filepath=str(here/'FieldSuit.blend'),compress=True)
print('FieldSuit studio saved',len(items),'objects',len(parents),'joints',len(pose),'frames')
if '--render' in sys.argv:
    scene.render.filepath=str(work/'FieldSuitStudio.png')
    bpy.ops.render.render(write_still=True)

