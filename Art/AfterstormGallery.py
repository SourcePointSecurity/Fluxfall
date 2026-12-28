"""Build the four service benches and four animated first-person scenes in Blender."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from AfterstormStudio import *
import AuroraStage as staging
import bpy
from mathutils import Vector
from AuroraStage import model,camera,create,anim,light
from AuroraFit import sleeve
staging.COAT=tuple(CAST+MARK)
staging.LAMP=tuple(LIGHT)
FPS=30
COUNT=180
filename=HERE/'AfterstormReceivers.blend'
shots=HERE/'AfterstormGallery'
if '--qa' in sys.argv:shots=HERE.parent.parent/'QA/Gallery'
assert HERE==Path(__file__).resolve().parent
assert filename.parent==HERE and shots in (HERE/'AfterstormGallery',HERE.parent.parent/'QA/Gallery')
def base(scene,i,glove=False):
    n=NAMES[i]
    scene.name=str(53+i)+' '+n.title()+(' Field' if glove else ' Bench')
    scene['family']=i+53
    scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=.01
    scene.frame_start=1;scene.frame_end=COUNT;scene.render.fps=FPS
    scene.render.threads_mode='FIXED';scene.render.threads=1
    scene.render.engine='CYCLES'
    scene.cycles.samples=8;scene.cycles.use_denoising=True;scene.cycles.device='CPU'
    scene.render.film_transparent=True
    scene.render.resolution_x=1440;scene.render.resolution_y=810;scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGBA'
    scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.world=bpy.data.worlds.new('Arctic ambient');scene.world.use_nodes=True
    scene.world.node_tree.nodes.get('Background').inputs[0].default_value=(.21,.28,.38,1)
    # Convert +Y player-right into Blender right-handed scene.
    root=create(scene,'Bench' if not glove else 'Camera to receiver')
    root.scale.y=-1
    center=((16,9.6,29.3,20)[i],0,(-3.2,-2.1,-2.21,-3.2)[i]) if not glove else (46,-10,-7)
    light(scene,(-32,-30,61),center,58720,38,(.98,.98,1),'Overhead')
    light(scene,(56,29,28),center,71150,32,(.51,.77,1),'Strip')
    light(scene,(53,-23,-31),center,31210,26,(1,.55,.27),'Belly')
    light(scene,(-38,21,8),center,33430,21,(1,.89,.7),'Hot card')
    if not glove:
        length=B[i]-REAR[i]
        pos=add(center,(-.55*length,1.11*length,.44*length))
        scene.camera=camera(scene,'Quarter',pos,center,[49,57,48,48][i])
        side=camera(scene,'Magazine',(center[0],-162,center[2]),center,49)
        side.data.type='ORTHO';side.data.ortho_scale=max(length*1.178,55.)
        camera(scene,'Rear',(REAR[i]-23,14,13),(REAR[i]+6,0,2),48)
        tip=B[i]
        camera(scene,'Muzzle',(tip+25,-29,14),(tip-15,0,2),47)
    else:scene.camera=camera(scene,'Player eye',A,X,94)
    def group(title):
        col=bpy.data.collections.new(title);scene.collection.children.link(col);return col
    col=group(n.title()+' moving parts')
    obj=create(scene,'Receiver',None,root,col)
    obj['mount']=True;obj['muzzle']=(B[i],0,2.5);obj['wrist']=RIGHT;obj['trigger']=TRIGGER
    h=5 if i==1 else 0
    obj['load_point']=LOADS[h][1];obj['support_point']=SUPPORT[h][1];obj['pin_point']=PIN[h]
    parts={}
    for slot in SLOTS:
        if glove and slot=='iron':continue
        k=n+'_'+slot
        o=model(scene,col,k,obj);parts[slot]=o
    return obj,root,parts,group
def still(scene,i,tag):
    res=640 if '--small'in sys.argv else 1152 if '--sheet'in sys.argv else 1440
    scene.render.resolution_x=res;scene.render.resolution_y=res*9//16
    if '--small'in sys.argv:scene.cycles.samples=4
    elif '--sheet'in sys.argv:scene.cycles.samples=6
    scene.render.filepath=str(shots/(NAMES[i]+tag+'.png'))
    bpy.ops.render.render(scene=scene.name,write_still=True)
def proof():
    build()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for i,n in enumerate(NAMES):
        scene=bpy.context.scene if not i else bpy.data.scenes.new(n)
        base(scene,i)
        still(scene,i,'Quarter')
        scene.camera=next(c for c in scene.objects if c.name.startswith('Rear')and c.type=='CAMERA')
        still(scene,i,'Rear')
if __name__=='__main__'and '--proof'in sys.argv:proof()

sys.path.insert(0,str(HERE))
from AfterstormReplay import arms,parts,readout,glasses,seat,mount,SCREENS
def prepare(scene,i,glove=False):
    bpy.context.window.scene=scene
    receiver,root,moving,group=base(scene,i,glove)
    if glove:
        grips=group('Argent')
        for k,p,r,s in glasses(i):anim(model(scene,grips,k,receiver),p,r,s)
        pin=model(scene,grips,['rill','orris','kora','juno'][i],receiver)
        anim(pin,PIN[0])
        right=model(scene,grips,'hand_right',receiver)
        index=model(scene,grips,'hand_trigger',receiver)
        upper=model(scene,grips,'sleeve_right',root)
        left=model(scene,grips,'sleeve_left',root)
        fingers={k:model(scene,grips,k,receiver)for k in ('hand_'+LOADS[seat(i)][0],'hand_'+SUPPORT[seat(i)][0])}
    for frame,label in [(1,'Seat'),(12,'Hip release'),(47,'Aim'),(65,'Aimed stroke'),(83,'Recover'),(101,'Exchange'),(121,'Withdraw'),(142,'Insert'),(178,'Ready')]:
        scene.timeline_markers.new(label,frame=frame)
    roll={}
    for f in range(1,COUNT+1):
        for key,p,r in parts(i,f):
            if glove and key=='iron':continue
            angle=r[2]+360*round((roll.get(key,r[2])-r[2])/360)
            roll[key]=angle
            anim(moving[key],p,(r[0],r[1],angle),1,f)
        if glove:
            p,r=mount(i,f)
            anim(receiver,p,r,frame=f)
            cam=scene.camera.data
            ads,t,*_=readout(i,f)
            cam.angle=radians(94-SCREENS[i]*ads)
            cam.keyframe_insert(data_path='lens',frame=f)
            (_,g,gr),(_,a,ar),(k,l,lr)=arms(i,f)
            anim(right,g,gr)
            anim(index,a,ar,frame=f)
            for key,hand in fingers.items():
                anim(hand,l,lr,1 if key==k else 1.e-5,f)
            for arm,wrist,anchor in [(upper,g,(6,28,-42)),(left,l,(6,-25,-42))]:
                v=add(p,spin(wrist,r))
                angle,scale=sleeve(v,anchor)
                anim(arm,v,angle,scale,f)
    scene.frame_set(1)
def create_set():
    assert filename.parent==Path(__file__).resolve().parent
    build()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.edit.use_global_undo=False
    for glove in (False,True):
        for i,n in enumerate(NAMES):
            prepare(bpy.context.scene if not i and not glove else bpy.data.scenes.new(n),i,glove)
    for a in bpy.context.screen.areas:
        if a.type=='VIEW_3D':
            a.spaces.active.region_3d.view_perspective='CAMERA'
            a.spaces.active.shading.color_type='MATERIAL'
            a.spaces.active.overlay.show_overlays=False
    bpy.ops.wm.save_as_mainfile(filepath=str(filename),compress=True)
def transform(o,p,r):
    err=0
    for a in (A,(3,0,0),(0,4,0),(0,0,5)):
        v=add(p,spin(a,r))
        err=max(err,math.dist(o.matrix_basis@Vector(a),v))
    return err
def reopen():
    bpy.ops.wm.open_mainfile(filepath=str(filename))
    assert len(bpy.data.scenes)==8
    worst=0;count=0;faces=0;keys=0
    for scn in bpy.data.scenes:
        bpy.context.window.scene=scn
        i=scn['family']-53
        name=NAMES[i]
        gloved=scn.name.endswith('Field')
        obj=next(o for o in scn.objects if o.get('mount'))
        items={o['part']:o for o in obj.children if 'part'in o}
        if not gloved:
            for key in SLOTS:
                k=name+'_'+key
                mesh=items[k].data
                raw=list(deserialize(data(k,OUT)))
                j=0
                for poly in mesh.polygons:
                    ids=poly.vertices
                    for a in range(1,len(ids)-1):
                        col,*points=raw[j]
                        assert tuple(mesh.materials[poly.material_index]['color_srgb'])==col,k
                        assert all(math.dist(mesh.vertices[ids[v]].co,p)<.00012 for p,v in zip(points,(0,a,a+1))),k
                        j+=1
                assert j==len(raw),k
                faces+=j
        for f in range(1,COUNT+1):
            scn.frame_set(f)
            if gloved:
                worst=max(worst,transform(obj,*mount(i,f)))
                for k,p,r in arms(i,f):worst=max(worst,transform(items[k],p,r))
                assert abs(math.degrees(scn.camera.data.angle)-(94-SCREENS[i]*readout(i,f)[0]))<.0001
                if f==57:
                    # The player eye is aligned down X, through the actual optic.
                    q=items[('optic_zenith' if i==2 else 'optic_quay')].matrix_world.translation
                    assert q.x>32 and abs(q.y)+abs(q.z)<.001,(name,q)
            for key,p,r in parts(i,f):
                if gloved and key=='iron':continue
                worst=max(worst,transform(items[name+'_'+key],p,r))
                keys+=1
            count+=1
        print('Reopened',scn.name,'worst',worst,'cm',flush=True)
    print('Checked',faces,'triangles,',count,'frames,',keys,'component poses')
    assert worst<.00025,worst
def render():
    assert shots in (HERE/'AfterstormGallery',HERE.parent.parent/'QA/Gallery')
    bpy.ops.wm.open_mainfile(filepath=str(filename))
    for scene in bpy.data.scenes:
        bpy.context.window.scene=scene
        i=scene['family']-53
        if set(sys.argv)&set(NAMES)and not NAMES[i] in sys.argv:continue
        if scene.name.endswith('Bench'):
            for pos in ['Quarter','Rear','Muzzle','Magazine']:
                if '--'+pos in sys.argv:
                    scene.camera=next(c for c in scene.objects if c.type=='CAMERA' and c.name.startswith(pos))
                    scene.frame_set(1)
                    still(scene,i,pos)
        else:
            for label,frame in [('Hip',1),('Cycle',13),('Aim',57),('Load',121)]:
                if '--'+label in sys.argv:
                    scene.frame_set(frame)
                    still(scene,i,label)
def pose_proof():
    build()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for i,n in enumerate(NAMES):
        scene=bpy.context.scene if not i else bpy.data.scenes.new(n)
        prepare(scene,i,True)
        for label,frame in [('Hip',1),('Aim',57),('Load',121)]:
            scene.frame_set(frame)
            still(scene,i,label)
if __name__=='__main__' and '--proof'not in sys.argv:
    if '--render' in sys.argv:render()
    elif '--pose'in sys.argv:pose_proof()
    elif '--verify'in sys.argv:reopen()
    else:create_set();reopen()
