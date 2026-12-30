"""Read-only animation and mesh check. With Blender 5.3, open
Art/FieldSuit.blend in background and run --python Art/FieldSuitReopen.py.
Supply -- --samples for extra local render angles in Saved/Release13.
"""
from pathlib import Path
from mathutils import Matrix,Vector,Quaternion
import bpy,sys,zlib

here=Path(__file__).resolve().parent
scene=bpy.context.scene
rig=bpy.data.objects['Atelier | live fitting']
assert rig.type=='ARMATURE' and len(rig.pose.bones)==39 and rig.animation_data.action
assert scene.frame_start==1 and scene.frame_end==241 and scene.render.fps==30
assert abs(scene.unit_settings.scale_length-.01)<1.e-6
assert Path(bpy.path.abspath(bpy.data.images['T_Galleria.tga'].filepath)).resolve()==(here/'T_Galleria.tga').resolve()
assert (here/'T_Galleria.tga').is_file()
labels='Pelvis Spine Chest Neck Helmet Upper.L Fore.L Palm.L Upper.R Fore.R Palm.R Thigh.L Calf.L Foot.L Thigh.R Calf.R Foot.R Veil Pendant'.split()
for side in ('L','R'):
    for finger in ('Thumb','Index','Middle','Ring','Little'):
        labels.extend((finger+'.'+side,finger+'Tip.'+side))
joints=[rig.pose.bones[name] for name in labels]
mounts=[4,4,3,8,1,2,9,10,0,14,15,16,17,18]
pairs={3:5,6:6,7:7,9:11,10:12,11:13}
source=set()
locations=set()
worn=set()
bound=set()
faces=set()
identities=set()
all_parts=[o for o in scene.objects if o.type=='MESH']
assert len(all_parts)==433
shown=0
for o in all_parts:
    assert o.data.uv_layers.active and len(o.data.materials) and len(o.data.polygons)>0,o.name
    assert o['source'] and o.hide_render==o.hide_get(),o.name
    source.add(o['source'])
    if not o.hide_render:shown+=1
    if o['source']=='suit_stage':
        assert not o.hide_render and not o.modifiers
        continue
    j=o['joint']
    assert o.parent==rig and len(o.vertex_groups)==1 and o.vertex_groups[0].name==labels[j],o.name
    assert len(o.modifiers)==1 and o.modifiers[0].type=='ARMATURE' and o.modifiers[0].object==rig,o.name
    for v in o.data.vertices:
        assert len(v.groups)==1 and v.groups[0].group==0 and v.groups[0].weight==1.,o.name
    bound.add(j)
    slot,cut,pilot=o['slot'],o['cut'],o['pilot']
    if slot>=0:
        item=128*(cut//8)+slot*8+cut%8 if slot<14 else 128*(cut//16)+112+cut%16
        assert o['source']==f'suit_gear_{item:03d}',o.name
        if slot<14:assert j in (mounts[slot],pairs.get(slot,-1)),o.name
        else:assert j==19+2*(slot-14),o.name
        assert (item,j) not in locations,o.name
        locations.add((item,j))
        if not o.hide_render:worn.add(slot)
    if pilot>=0:
        if o['source'].endswith('_head'):
            assert j==4
            faces.add(pilot)
        else:
            assert j==2 and o['source']==f'suit_pilot_{pilot:02d}'
            identities.add(pilot)
assert len(source)==313 and len(bound)==39 and len(locations)==352 and shown==69
assert worn==set(range(24)) and faces==identities==set(range(22))
# Reconstruct world matrices from the native animation sample and compare
# the reopened armature and deformed vertices, independent of the baker.
max_pos=max_orient=max_surface=0.
parents={}
pose={}
for line in zlib.decompress((here/'FieldSuitCycle.z').read_bytes()).decode().splitlines():
    kind,x,y,*values=line.split()
    i,j=int(x),int(y)
    v=list(map(float,values))
    if kind=='parent':
        parents[i]=j
        assert joints[i].parent==(joints[j] if j>=0 else None)
        assert (Vector(v)-joints[i].bone.head_local).length<.0001
        continue
    pose[i,j]=Vector(v[:3]),Quaternion(v[3:]).to_matrix()
frames=[1,11,29,44,57,69,88,105,127,141,159,184,199,218,233,241]
for frame in frames:
    scene.frame_set(frame)
    matrix=[]
    for j,b in enumerate(joints):
        position,rotation=pose[frame,j]
        transform=b.matrix@b.bone.matrix_local.inverted()
        correction=transform.to_3x3()-rotation
        max_orient=max(max_orient,max(row.length for row in correction))
        max_pos=max(max_pos,(b.matrix.to_translation()-position).length)
        transform=Matrix.Translation(position)@rotation.to_4x4()@Matrix.Translation(-b.bone.head_local)
        matrix.append(transform)
    if frame in (1,69,141,218,241):
        graph=bpy.context.evaluated_depsgraph_get()
        for o in all_parts:
            if o.hide_render or 'joint' not in o:continue
            projected=o.evaluated_get(graph).data
            for vertex in [0,len(o.data.vertices)//2,len(o.data.vertices)-1]:
                v=matrix[o['joint']]@o.data.vertices[vertex].co
                max_surface=max(max_surface,(v-projected.vertices[vertex].co).length)
assert max_pos<.002 and max_orient<.0001 and max_surface<.002,(max_pos,max_orient,max_surface)
print('FieldSuitReopen PASS objects=%d joints=%d visible=%d locations=%d frames=%d position=%.6f rotation=%.7f surface=%.6f'%(len(all_parts),len(joints),shown,len(locations),len(frames),max_pos,max_orient,max_surface))

if '--samples' in sys.argv:
    out=here.parent/'Saved/Release13'
    out.mkdir(parents=True,exist_ok=True)
    samples=[
       ('Clasp',69,20,5,(0,0,91),(-310,97,128),218),
       ('Pilot',141,19,-1,(0,0,94),(341,106,115),214),
       ('Daybreak',105,11,1,(1,0,92),(298,129,117),218),
       ('Gauntlet',57,10,4,None,(.5,-97,0),24.5),
       ('Wrist',57,0,-1,None,(.5,-97,0),26.5),
       ('Thumb',163,21,3,None,(82,-57,0),23.8),
       ('Charm',107,3,2,(9,0,134),(121,-203,124),50.)]
    scene.cycles.samples=5
    scene.render.resolution_x=500
    scene.render.resolution_y=610
    scene.render.threads=1
    for title,frame,pilot,line,center,origin,extent in samples:
        if "--only" in sys.argv and title!=sys.argv[sys.argv.index("--only")+1]:continue
        scene.frame_set(frame)
        for o in all_parts:
            o.hide_render=False
            o.location.x=0.
            if o['pilot']>=0:o.hide_render=o['pilot']!=pilot
            if o['slot']>=0:o.hide_render=(line<0 or o['cut']!=line) if o['slot']<14 else line<0 or o['cut']>=10
            if title=='Wrist' and o['slot']==15 and o['cut']==1:o.hide_render=False
            if center is None:o.hide_render=o.hide_render or o.get('joint',-1) not in [6,7,*range(19,29)]
            # The runtime draws the tag and pendant closer to the chest
            # when the hard outer cuirass is not equipped.
            if line<0 or title=='Charm':
                if o['source'].startswith('suit_pilot_'):o.location.x=-3.21
                if title=='Charm':
                    if o['slot'] in (3,5):o.hide_render=True
                    if o['slot']==13:o.location.x=-7.
        if center is None:
            center=pose[frame,7][0]+Vector((4.,0,-7.) if title=='Thumb' else (1,0,-10))
            origin=center+Vector(origin)
        cam=scene.camera
        cam.location=origin
        cam.rotation_euler=(Vector(center)-cam.location).to_track_quat('-Z','Y').to_euler()
        cam.data.ortho_scale=extent
        scene.render.filepath=str(out/('FieldSuit'+title+'.png'))
        bpy.ops.render.render(write_still=True)

