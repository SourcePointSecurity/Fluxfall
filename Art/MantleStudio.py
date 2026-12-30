"""Blender 5.3. Build VictoryMantles.blend on the same 39-joint animated rig.

blender -b --factory-startup -t 1 --disable-autoexec --python-exit-code 1
    --python Art/MantleStudio.py -- --render
The ordinary FieldSuit.blend is read only. No agent scripts or external assets
are executed from a .blend. CPU Cycles generates the optional gallery plate.
"""
from pathlib import Path
from math import cos, sin, pi, radians
import sys
import bpy
from mathutils import Matrix,Vector

here=Path(__file__).resolve().parent
root=here.parent
sys.path.insert(0,str(here))
from MantleForge import NAMES,TINT,STONES,SURFACE
out=here/'VictoryMantles.blend'

def set_cpu(scene):
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU'
    scene.cycles.samples=8
    scene.render.threads_mode='FIXED';scene.render.threads=1
    scene.render.use_stamp=False;scene.render.use_file_extension=True
    scene.render.image_settings.file_format='PNG'
    scene.render.image_settings.color_mode='RGB'
    scene.cycles.use_denoising=True;scene.cycles.denoiser='OPENIMAGEDENOISE'
    scene.cycles.denoising_use_gpu=False

def linear(code):
    def channel(v):
        t=v/255.
        return t/12.92 if t<.04045 else ((t+.055)/1.055)**2.4
    return tuple(channel(c) for c in bytes.fromhex(code))+(1.,)

def finish(code,index):
    # Clone the original Galleria pitted-metal/cloth shader. Retain the
    # physical roughness, tangent bump and weathering scales of the live shop.
    colors={'1655dd':TINT[index],'ff355c':STONES[index],
            'e61933':'56daba','21ef4a':'c39cff','bd25eb':'f0a554'}
    tint=colors.get(code,code)
    hot=code=='ff355c'
    weave=code in SURFACE[index].split()[::2] and code!='1655dd'
    key=('Jewel ' if hot else 'Weave ' if weave else 'Enamel ')+tint.upper()
    if key in bpy.data.materials:return bpy.data.materials[key]
    kind='Jewel ' if hot else 'Weave ' if weave else 'Enamel '
    old=next(m for m in bpy.data.materials if m.name.startswith(kind))
    m=old.copy();m.name=key
    c=linear(tint);m.diffuse_color=c
    bsdf=m.node_tree.nodes['Principled BSDF']
    bsdf.inputs['Base Color'].default_value=c
    if hot:
        bsdf.inputs['Emission Color'].default_value=c
        bsdf.inputs['Emission Strength'].default_value=1.95
    else:
        node=bsdf.inputs['Base Color'].links[0].from_node
        assert node.type=='VECT_MATH'
        node.inputs[0].default_value=c[:3]
    return m

def mesh_for(index,name,label,left):
    mesh=bpy.data.meshes.new(label)
    vertices=[];numbers={};faces=[];stamps=[];materials={}
    for row in (root/'Content/Models'/(name+'.tri')).read_text(encoding='ascii').splitlines():
        r,g,b,*q=row.split()
        stamp='%02x%02x%02x'%(int(r),int(g),int(b))
        if stamp not in materials:
            materials[stamp]=len(materials)
            mesh.materials.append(finish(stamp,index))
        ids=[]
        for j in (0,3,6):
            v=(float(q[j]),float(q[j+1])*(-1 if left else 1),float(q[j+2]))
            if v not in numbers:
                numbers[v]=len(vertices)
                vertices.append(v)
            ids.append(numbers[v])
        faces.append(ids if left else ids[::-1]);stamps.append(materials[stamp])
    mesh.from_pydata(vertices,[],faces);mesh.update()
    assert len(mesh.polygons)==len(stamps) and not mesh.validate(),name
    uv=mesh.uv_layers.new(name='Galleria | local')
    for poly,material in zip(mesh.polygons,stamps):
        poly.material_index=material
        n=poly.normal
        ref=Vector((1,0,0) if abs(n.z)>.97 else (0,0,1))
        u=ref.cross(n).normalized()/74.;v=n.cross(u)
        for i in poly.loop_indices:
            p=Vector(vertices[mesh.loops[i].vertex_index])
            uv.data[i].uv=(u.dot(p),v.dot(p))
    return mesh

def mount(index,part,label,joint,slot,offset=(0,0,0),left=False):
    full=NAMES[index]+' | '+label
    stem=f'victor_{index+1:02}_{part}'
    mesh=mesh_for(index,stem,full,left)
    ob=bpy.data.objects.new(full,mesh)
    rack[index].objects.link(ob)
    bone=rig.data.bones[joint]
    ob.parent=rig;ob.parent_type='BONE';ob.parent_bone=joint
    frame=bone.matrix_local@Matrix.Translation((0,bone.length,0))
    ob.matrix_parent_inverse=frame.inverted()@Matrix.Translation(bone.head_local+Vector(offset))
    ob['source']=stem;ob['slot']=slot;ob['pilot']=-1;ob['style']=index+1
    ob['mount']=joint
    if part in ('crown','fin','dial'):
        sign=-1. if left else 1.
        ob.rotation_mode='XYZ'
        for tick in range(0,241,4):
            phase=pi*tick/120
            # Counterweighted hinge phases also used by MantleBook::Pose.
            r=0.;h=0.;yaw=0.
            if part=='crown':
                h=.42*(1.+sin(phase*2+.69*index))
                yaw=3.1*sin(phase*2+.62*index)
            if part=='fin':
                r=sign*((6.+1.3*index)*sin(phase*3+.93*index)+1.95*sin(phase*6+.43*index))
                yaw=sign*3.2*cos(phase*3+.84*index)
            if part=='dial':
                r=phase*180/pi*(1 if index%2==0 else -1)+12.*sin(phase*5)
            ob.location=(0.,0.,h)
            ob.rotation_euler=(radians(r),0,radians(yaw))
            ob.keyframe_insert(data_path='rotation_euler',frame=tick+1)
            ob.keyframe_insert(data_path='location',frame=tick+1)
        ob.animation_data.action.name=full+' | 8s hinge'
    ob.hide_render=index!=0
    ob.hide_set(index!=0)
    return ob

if '--check' not in sys.argv:
    bpy.ops.wm.open_mainfile(filepath=str(here/'FieldSuit.blend'),load_ui=False,use_scripts=False)
    bpy.context.preferences.filepaths.save_version=0
    scene=bpy.context.scene
    set_cpu(scene)
    scene.camera.data.ortho_scale=232
    scene.camera.location=(370,-132,144)
    scene.camera.rotation_euler=(Vector((0,0,98))-scene.camera.location).to_track_quat('-Z','Y').to_euler()
    scene.render.filepath='//../Previews/MantleStudy.png'
    rig=bpy.data.objects['Atelier | live fitting']
    assert len(rig.pose.bones)==39 and len([x for x in scene.objects if x.type=='MESH'])==257
    for ob in list(scene.objects):
        if ob.type=='MESH' and (0<=ob['slot']<14 or (ob['slot']>=14 and ob['cut']>=10)):
            bpy.data.objects.remove(ob,do_unlink=True)
    for group in list(bpy.data.collections):
        if not len(group.objects) and not len(group.children):
            bpy.data.collections.remove(group)
    rack=[]
    pairs={3:'Upper.L',6:'Fore.L',7:'Palm.L',9:'Thigh.L',10:'Calf.L',11:'Foot.L'}
    mounts='Helmet Helmet Neck Upper.R Spine Chest Fore.R Palm.R Pelvis Thigh.R Calf.R Foot.R Veil Pendant'.split()
    names='Helmet Visor Gorget Pauldrons Mail Cuirass Bracers Gauntlets Belt Legplates Greaves Boots Cloak Amulet'.split()
    for index,line in enumerate(NAMES):
        col=bpy.data.collections.new(f'{3+index:02}  '+line)
        scene.collection.children.link(col)
        rack.append(col)
        for slot,joint in enumerate(mounts):
            mount(index,f'{slot:02}',names[slot]+('.R' if slot in pairs else ''),joint,slot)
            if slot in pairs:mount(index,f'{slot:02}',names[slot]+'.L',pairs[slot],slot,left=True)
        mount(index,'crown','Crest','Helmet',0,(-.7,0,26.7))
        for left in (True,False):
            mount(index,'fin','Back vane'+('.L' if left else '.R'),'Chest',5,(-18.7,-14. if left else 14.,15.),left)
        mount(index,'dial','Dial','Pelvis',8,(19.94,0,1.69))
    scene['display']='Show one trophy style and one head pair. Preview at 30 fps, frames 1 through 241.'
    rig['guide']='39 joints, posed and weighted base. Fitted parts pivot at authored sockets. Four additional keyed hinges per style.'
    scene.frame_set(47)
    bpy.ops.wm.save_as_mainfile(filepath=str(out),compress=True)

# Prove parent choices, action loops, saved materials and moving parts after
# reopening the actual file. Only this in-memory copy becomes a gallery.
bpy.ops.wm.open_mainfile(filepath=str(out),load_ui=False,use_scripts=False)
scene=bpy.context.scene
set_cpu(scene)
rig=bpy.data.objects['Atelier | live fitting']
objects=[o for o in scene.objects if o.type=='MESH']
parts=[o for o in objects if 'style' in o]
assert len(objects)==211 and len(parts)==120,(len(objects),len(parts))
assert len({o['source'] for o in parts})==85
assert len(rig.pose.bones)==39
for ob in objects:ob.hide_set(False)
hinges=[o for o in parts if o.animation_data]
assert len(hinges)==20
for ob in parts:
    assert ob.parent==rig and ob.parent_bone==ob['mount'] and len(ob.data.materials)>=3
for index in range(5):
    assert {o['slot'] for o in parts if o['style']==index+1}==set(range(14))
scene.frame_set(1)
start={o.name:o.matrix_basis.copy() for o in hinges}
for frame in (13,53,87,139,181,241):
    scene.frame_set(frame)
    for ob in hinges:
        delta=max(abs(a-b) for u,v in zip(start[ob.name],ob.matrix_basis) for a,b in zip(u,v))
        if frame==241:assert delta<.001,(ob.name,delta)
        if frame==53:assert delta>.0005,(ob.name,delta)
print('Victory Mantles rig PASS 39 bones, 22 operators, 120 fitted pieces, 20 looped hinges')

def gallery():
    hero_ids=[3,11,16,7,9]
    turns=[-27,21,11,-23,29]
    display=[(n-2)*128 for n in range(5)]
    cam=scene.camera
    cam.location=(1210,0,149)
    cam.rotation_euler=(Vector((0,0,92))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.ortho_scale=649
    cam.data.clip_end=3540
    scene.render.resolution_x=2250
    scene.render.resolution_y=966
    scene.render.resolution_percentage=100
    scene.world.color=(.004,.009,.022)
    if scene.world.node_tree:
        bg=next((n for n in scene.world.node_tree.nodes if n.type=='BACKGROUND'),None)
        if bg:
            bg.inputs['Color'].default_value=(.004,.011,.022,1.)
            bg.inputs['Strength'].default_value=.78
    scene.view_settings.view_transform='AgX'
    col=bpy.data.collections.new('Victory Mantles | evaluation only')
    scene.collection.children.link(col)
    for ob in scene.objects:
        if ob.type=='LIGHT':ob.hide_render=True
    def ink(title,color,strength=1.25):
        m=bpy.data.materials.new(title)
        m.diffuse_color=(*color,1.)
        if not m.node_tree:m.use_nodes=True
        sh=m.node_tree.nodes['Principled BSDF']
        sh.inputs['Base Color'].default_value=(0,0,0,1)
        sh.inputs['Roughness'].default_value=1.
        sh.inputs['Specular IOR Level'].default_value=0.
        sh.inputs['Emission Color'].default_value=(*color,1.)
        sh.inputs['Emission Strength'].default_value=strength
        return m
    light=ink('Letterpress',(.94,.98,1.))
    dim=ink('Blue type',(.43,.66,.85))
    def label(text,y,height,size,m):
        d=bpy.data.curves.new(text,'FONT')
        d.body=text;d.align_x='CENTER';d.align_y='CENTER';d.size=size
        d.materials.append(m)
        o=bpy.data.objects.new(text,d);col.objects.link(o)
        o.location=(54.,y,height);o.rotation_euler=cam.rotation_euler
    def rect(name,y,z,w,h,m):
        data=bpy.data.meshes.new(name)
        data.from_pydata([(0,p*w/2,q*h/2) for p,q in ((-1,-1),(1,-1),(1,1),(-1,1))],[],[(0,1,2,3)])
        data.materials.append(m)
        o=bpy.data.objects.new(name,data);col.objects.link(o);o.location=(53.,y,z)
    def lamp(at,target,tone,power,size):
        d=bpy.data.lights.new('Gallery | area','AREA');d.energy=power;d.color=tone;d.size=size
        o=bpy.data.objects.new('Gallery | area',d)
        col.objects.link(o);o.location=at
        o.rotation_euler=(Vector(target)-o.location).to_track_quat('-Z','Y').to_euler()
    for y in (-211,0,211):
        lamp((238,y-112,237),(0,y,86),(1.,.88,.75),660000,156)
        lamp((-143,y+76,191),(0,y,91),(.5,.75,1.),790000,146)
        lamp((213,y+61,46),(0,y,68),(.59,.77,1.),335000,140)
    signatures=['IGNITION','GREEN STEP','BRINEWELL','SLIPSTREAM','STAR CLOCK']
    for i,(hero,y,turn,name) in enumerate(zip(hero_ids,display,turns,NAMES)):
        scene.frame_set(7+44*i)
        picked=[o for o in objects if (o['pilot']<0 or o['pilot']==hero) and ('style' not in o or o['style']==i+1)]
        assert len(picked)==73,len(picked)
        graph=bpy.context.evaluated_depsgraph_get()
        transform=Matrix.Translation((0,y,0))@Matrix.Rotation(radians(turn),4,'Z')
        for o in picked:
            mesh=bpy.data.meshes.new_from_object(o.evaluated_get(graph))
            copy=bpy.data.objects.new(o.name,mesh)
            col.objects.link(copy);copy.matrix_world=transform@o.matrix_world
        accent=ink(name+' | accent',linear(STONES[i])[:3],1.65)
        label(name.upper(),y,-16.5,9.65,light)
        label(signatures[i].replace('',' ').strip(),y,-28.,6.25,accent)
        rect('House color',y,-6.97,76.,.88,accent)
    label('F L U X F A L L     /     V I C T O R Y    M A N T L E S',0,221.,8.44,dim)
    for y in (-215.,215.):rect('Divider',y,221.,163.,.58,dim)
    for o in objects:o.hide_render=True
    rig.hide_render=True
    scene.render.filepath=str(root/'Previews/Mantles.png')
    bpy.ops.render.render(write_still=True)
    print('Victory Mantles gallery PASS 365 evaluated surfaces')

if '--render' in sys.argv:gallery()
