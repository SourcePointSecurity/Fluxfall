"""Build or verify ten turntable scenes from the native Deckhands sampler.

Run Rounds/DeckhandsProbe.cmd --poses Saved/HighSeas/Deckhands/Deckhands.poses
first. Blender runs this script with --background --factory-startup --threads 2
and either -- --write or -- --check. Optional --contact evaluates mesh pairs.
"""
from pathlib import Path
from math import radians
from collections import Counter
import sys
import bpy
from mathutils import Matrix, Quaternion, Vector
from mathutils.bvhtree import BVHTree

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
ARGS = sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
sys.path.insert(0,str(HERE))
if '--library' in ARGS:
    sys.path.insert(1,str(Path(ARGS[ARGS.index('--library')+1]).resolve()))
import Deckhands as S

STUDIO=HERE/'Deckhands.blend'
FRAMES=313
SOURCE=Path(ARGS[ARGS.index('--poses')+1]).resolve() if '--poses' in ARGS else (
       S.ROOT/'Saved/HighSeas/Deckhands/Deckhands.poses')
PARENTS=(-1,0,0,2,3,0,5,6,0,0,4,0,11,12,13,11,15,16)
JOINTS=S.G.joints
assert len(PARENTS)==len(JOINTS)==18


def samples():
    result=[[] for _ in S.NAMES]
    for row in SOURCE.read_text('ascii').splitlines():
        tokens=row.split()
        i=int(tokens[0])-12
        assert len(tokens)==128 and 0<=i<10 and int(tokens[1])==len(result[i])+1
        values=list(map(float,tokens[2:]))
        clip=[]
        for n in range(0,126,7):
            a=Vector(values[n:n+3])
            q=Quaternion((values[n+6],*values[n+3:n+6]))
            assert abs(q.magnitude-1.)<.00001
            clip.append((a,q))
        result[i].append(clip)
    assert all(len(c)==FRAMES for c in result)
    return result


def global_pose(local):
    parts=[]
    for parent,(pos,rot) in zip(PARENTS,local):
        tr=Matrix.LocRotScale(pos,rot,None)
        parts.append(tr if parent<0 else parts[parent]@tr)
    return parts


def model(i,j):
    if j>=12:
        return S.OUT/(S.key(i,j)+'.tri')
    stem='deck_'+S.NAMES[i] if j==0 else S.NAMES[i]+'_'+JOINTS[j]
    return S.IN/(stem+'.tri')


def color(v):
    def linear(x):
        x=x/255.
        return x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4
    return (*map(linear,v),1.)


def paint(i,ink):
    name=S.NAMES[i]+' / '+bytes(ink).hex()
    if name in bpy.data.materials:
        return bpy.data.materials[name]
    palette=S.palette(i)
    label=next((k for k,v in palette.items() if bytes.fromhex(v)==bytes(ink)),'other')
    m=bpy.data.materials.new(name)
    m.use_nodes=True
    m.diffuse_color=color(ink)
    m['Surface']=label
    node=m.node_tree.nodes.get('Principled BSDF')
    node.inputs['Base Color'].default_value=m.diffuse_color
    metal=label in ('metal','gold','steel','silver')
    fabric=label in ('silk','dark','ink')
    node.inputs['Roughness'].default_value=.62 if fabric else (.29 if metal else .37)
    node.inputs['Metallic'].default_value=.71 if metal else .14
    if label=='lamp':
        node.inputs['Emission Color'].default_value=m.diffuse_color
        node.inputs['Emission Strength'].default_value=2.11
    return m


def mesh(i,j,scene):
    path=model(i,j)
    points={}
    tints={}
    faces=[]
    slots=[]
    for row in path.read_text('ascii').splitlines():
        if not row.strip():
            continue
        r=row.split()
        assert len(r)==12, path
        rgb=tuple(map(int,r[:3]))
        slots.append(tints.setdefault(rgb,len(tints)))
        ids=[]
        # The source files use the game's reverse winding.
        for a in (3,9,6):
            p=tuple(map(float,r[a:a+3]))
            ids.append(points.setdefault(p,len(points)))
        assert len(set(ids))==3, path
        faces.append(ids)
    m=bpy.data.meshes.new(path.stem)
    m.from_pydata(list(points),[],faces)
    m.update()
    for ink in tints:
        m.materials.append(paint(i,ink))
    m.polygons.foreach_set('material_index',slots)
    obj=bpy.data.objects.new(path.stem,m)
    scene.collection.objects.link(obj)
    obj['Joint']=j
    obj['Pilot']=i+12
    obj['Source']=path.name
    return obj


def rig(i,scene,frames):
    name=S.NAMES[i].title()+' / articulated suit'
    rest=global_pose(frames[0])
    skeleton=bpy.data.armatures.new(name)
    obj=bpy.data.objects.new(name,skeleton)
    scene.collection.objects.link(obj)
    obj['Pilot']=i+12
    bpy.context.view_layer.objects.active=obj
    obj.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    bones=skeleton.edit_bones
    local=[]
    for j,key in enumerate(JOINTS):
        parent=PARENTS[j]
        link=bones.new(key)
        head=rest[j].translation
        link.head=head
        link.tail=head+Vector((0.,5.,0.))
        link.roll=0.
        if parent>=0:
            link.parent=bones[JOINTS[parent]]
        local.append(head if parent<0 else head-rest[parent].translation)
    bpy.ops.object.mode_set(mode='OBJECT')
    obj.select_set(False)
    obj.data.display_type='STICK'
    last=[None]*len(JOINTS)
    for f,frame in enumerate(frames,1):
        for j,(pos,q) in enumerate(frame):
            bone=obj.pose.bones[JOINTS[j]]
            bone.rotation_mode='QUATERNION'
            if last[j] is not None and q.dot(last[j])<0:
                q=-q
            last[j]=q
            bone.location=pos-local[j]
            bone.rotation_quaternion=q
            bone.keyframe_insert('location',frame=f,group=JOINTS[j])
            bone.keyframe_insert('rotation_quaternion',frame=f,group=JOINTS[j])
    obj.animation_data.action.name=S.NAMES[i].title()+' / survey, signal, stride'
    for j in range(18):
        part=mesh(i,j,scene)
        part.parent=obj
        part.parent_type='BONE'
        part.parent_bone=JOINTS[j]
        part.location=(0.,-5.,0.)
    floor=mesh(i,18,scene)
    floor.location=(0.,0.,-89.)
    for name,f in [('Survey',1),('Charge',66),('Signal',88),('Stride',189),('Settle',271)]:
        scene.timeline_markers.new(name,frame=f)
    scene.frame_set(1)


def camera(scene,at,view,width):
    lens=bpy.data.cameras.new('Inspection')
    obj=bpy.data.objects.new(lens.name,lens)
    scene.collection.objects.link(obj)
    obj.location=at+Vector(view)
    obj.rotation_euler=(at-obj.location).to_track_quat('-Z','Y').to_euler()
    lens.type='ORTHO'
    lens.ortho_scale=width
    lens.clip_end=5000.
    scene.camera=obj


def light(scene,at,power=1.):
    for key,pos,watts,tint,size in [
        ('Silk box',(185,-86,177),635000,(1.,.91,.82),146),
        ('Soft return',(76,172,79),339000,(.5,.72,1.),126),
        ('Rim',(-151,14,118),752000,(.32,.66,1.),97),
        ('Bronze',(-91,-163,48),311000,(1.,.39,.15),88),
        ('Bounce',(142,5,-113),130000,(.62,.68,.82),136)]:
        lamp=bpy.data.lights.new(key,'AREA')
        lamp.energy=watts*power
        lamp.color=tint
        lamp.shape='DISK'
        lamp.size=size
        obj=bpy.data.objects.new(lamp.name,lamp)
        scene.collection.objects.link(obj)
        obj.location=at+Vector(pos)
        obj.rotation_euler=(at-obj.location).to_track_quat('-Z','Y').to_euler()


def title(i):
    return f'Deckhands / {i+12} / '+S.NAMES[i].title()


def setup(scene):
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU'
    scene.cycles.samples=12
    scene.cycles.use_denoising=True
    scene.render.threads_mode='FIXED'
    scene.render.threads=2
    scene.render.fps=24
    scene.render.image_settings.file_format='PNG'
    scene.render.image_settings.color_mode='RGBA'
    scene.render.film_transparent=True
    scene.render.resolution_x=864
    scene.render.resolution_y=1080
    scene.render.resolution_percentage=100
    scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.world=bpy.data.worlds.new('Blue fill')
    scene.world.color=(.11,.15,.24)
    scene.frame_end=FRAMES
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=.01


def author(clips):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    first=bpy.context.scene
    for i,clip in enumerate(clips):
        scene=first if not i else bpy.data.scenes.new(title(i))
        bpy.context.window.scene=scene
        scene.name=title(i)
        setup(scene)
        center=Vector((1.,0.,-48.))
        camera(scene,center,(517.,-286.,106.),241.)
        light(scene,center)
        rig(i,scene,clip)
        print('Built',scene.name,flush=True)
    bpy.context.window.scene=first
    bpy.ops.wm.save_as_mainfile(filepath=str(STUDIO),compress=True)


def inspect_scene(i,frames,contacts=False):
    scene=bpy.data.scenes[title(i)]
    bpy.context.window.scene=scene
    assert scene.render.fps==24 and scene.frame_end==FRAMES
    rigs=[o for o in scene.objects if o.type=='ARMATURE']
    assert len(rigs)==1
    rig=rigs[0]
    assert rig['Pilot']==12+i and len(rig.data.bones)==18
    parts=[scene.objects[model(i,j).stem] for j in range(19)]
    assert len([o for o in scene.objects if o.type=='MESH'])==len(parts)
    for j,part in enumerate(parts):
        assert part['Joint']==j and part['Pilot']==i+12
        assert len(part.data.materials)>1 and len(part.data.polygons)>10
        if j==18:
            assert not part.parent and part.location.z==-89.
            continue
        assert part.parent==rig and part.parent_type=='BONE' and part.parent_bone==JOINTS[j]
        parent=rig.data.bones[JOINTS[j]].parent
        assert (not parent if PARENTS[j]<0 else parent.name==JOINTS[PARENTS[j]])
    counters=Counter()
    if contacts:
        models=[([v.co.copy() for v in ob.data.vertices],
                 [tuple(f.vertices) for f in ob.data.polygons]) for ob in parts]
    def tree(j):
        pts,faces=models[j]
        tr=parts[j].matrix_world
        return BVHTree.FromPolygons([tr@p for p in pts],faces,all_triangles=True)
    stride=1 if '--full' in ARGS else 6
    keyframes=sorted(set(range(1,FRAMES+1,stride))|{1,67,75,84,87,89,107,189,195,209,226,236,239,260,FRAMES})
    for step in keyframes:
        scene.frame_set(step)
        expected=global_pose(frames[step-1])
        for j,part in enumerate(parts[:18]):
            found=part.matrix_world
            delta=found.translation-expected[j].translation
            assert delta.length<.001, (i,j,step,found.translation,expected[j].translation)
            assert abs(found.to_quaternion().dot(expected[j].to_quaternion()))>.99999, (i,j,step)
        if contacts:
            bvh=[tree(j) for j in range(18)]
            for j in range(18):
                if j!=10 and bvh[10].overlap(bvh[j]):
                    counters[('instrument',j)]+=1
                    if '--trace' in ARGS:
                        print('device',i+12,step,j,flush=True)
                if j>=12 and not bvh[j].overlap(bvh[PARENTS[j]]):
                    counters[('gap',j)]+=1
                if j>=12:
                    for h in (3,4,6,7):
                        common=bvh[j].overlap(bvh[h])
                        if common:
                            if '--trace' in ARGS:
                                print('contact',i+12,step,j,h,min(common),max(common),flush=True)
                            counters[('glove',j,h)]+=1
    scene.frame_set(1)
    tris=sum(len(p.data.polygons) for p in parts)
    print('Checked',scene.name,'keys',len(keyframes),'faces',tris,'contacts',dict(counters),flush=True)
    return len(keyframes)*18,tris,counters


def sheet():
    """Optional direct geometry render to inspect the suits together."""
    f=int(ARGS[ARGS.index('--sheet')+1])
    out=Path(ARGS[ARGS.index('--sheet')+2]).resolve()
    scene=bpy.data.scenes.new('Turntable alignment')
    setup(scene)
    scene.cycles.samples=6
    scene.render.resolution_x=1650
    scene.render.resolution_y=880
    scene.render.film_transparent=False
    scene.world.color=(.031,.044,.074)
    camera(scene,Vector((0.,0.,0.)),(1000.,0.,183.),867.)
    for i in range(10):
        original=bpy.data.scenes[title(i)]
        original.frame_set(f)
        at=Vector((0.,(i%5-2)*168.,(1-2*(i//5))*112.5))
        stage=Matrix.Translation(at+Vector((0.,0.,48.)))@Matrix.Rotation(radians(23),4,'Z')
        for src in original.objects:
            if src.type!='MESH':
                continue
            obj=bpy.data.objects.new(src.name,src.data)
            scene.collection.objects.link(obj)
            obj.matrix_world=stage@src.matrix_world
        light(scene,at,.42)
    bpy.context.window.scene=scene
    scene.render.filepath=str(out)
    bpy.ops.render.render(write_still=True,scene=scene.name)


def main():
    clips=samples()
    if '--write' in ARGS:
        author(clips)
    elif '--check' in ARGS or '--sheet' in ARGS:
        bpy.ops.wm.open_mainfile(filepath=str(STUDIO))
    else:
        raise SystemExit('Specify --write, --check or --sheet')
    if '--write' in ARGS or '--check' in ARGS:
        results=[inspect_scene(i,f,'--contact' in ARGS) for i,f in enumerate(clips)]
        keys,faces,counters=zip(*results)
        failed=[(i+12,c) for i,c in enumerate(counters) if c]
        if '--strict' in ARGS:
            assert not failed, failed
        print('Deckhands scenes=10 armatures=10 bones=180 objects=190',
              'poses='+str(sum(keys)),'faces='+str(sum(faces)),'flags='+str(len(failed)),flush=True)
    if '--sheet' in ARGS:
        sheet()


if __name__=='__main__':
    main()
