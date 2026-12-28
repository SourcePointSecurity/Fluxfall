"""Blender 5.3.1 animated rigs and hand studies, run after Lodestar.py."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy
from mathutils import Vector,Quaternion,Euler,Matrix
from LodestarFit import *
F=156
SCENES=('01 Sundog','02 Chasm','03 Bellvine','04 Krait')
filename=HERE/'Lodestar.blend'
FPS=30
materials={}
meshes={}
def color(c):
    return tuple(x/3294.6 if x<=10 else ((x/255+.055)/1.055)**2.4 for x in c)+(1.,)
def mat(k,custom=None):
    c=custom or PALETTE[k]
    if c in materials:return materials[c]
    name=k if not custom else 'Grip '+bytes(c).hex()
    m=bpy.data.materials.new(name);m.use_nodes=True
    m['color_srgb']=c
    m.diffuse_color=color(c)
    bs=m.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=color(c)
    metal=0 if custom else (.73 if k in ('steel','silver','gun','brass') else .41 if k in COAT else .15)
    bs.inputs['Metallic'].default_value=metal
    bs.inputs['Roughness'].default_value=.54 if custom else .21 if k in ['brass','silver'] else .325
    if k in COAT+('gun','steel'):bs.inputs['Coat Weight'].default_value=.37
    if (c[0]>225 and c[1]<65) or (c[2]>220 and c[1]>180 and c[0]<140):
        bs.inputs['Emission Color'].default_value=color(c)
        bs.inputs['Emission Strength'].default_value=2.45
    materials[c]=m
    return m
def make(k):
    if k in meshes:return meshes[k]
    # Tagged, manifold islands with native quads and service groups. Indexing follows .tri order.
    v=[];polys=[];g=defaultdict(list);ids=[]
    m=bpy.data.meshes.new(k)
    if k in library:
        stamp=library[k]
    else:
        stamp=[('Glove' if k!='lyra' else 'Operator',c,p,[(0,1,2)]) for c,*p in props(k)]
    weld={} if k not in library else None
    for tag,index,pts,faces in stamp:
        if weld is not None:
            refs=[]
            for p in pts:
                if p not in weld:weld[p]=len(v);v.append(p);g[tag].append(len(v)-1)
                refs.append(weld[p])
        else:
            refs=range(len(v),len(v)+len(pts))
            g[tag].extend(refs);v.extend(pts)
        for f in faces:
            polys.append(tuple(refs[a] for a in f))
            ids.append(index)
    m.from_pydata(v,[],polys)
    assert not m.validate(verbose=True),k
    keys=sorted(set(ids))
    for j in keys:
        m.materials.append(mat(j) if isinstance(j,str) else mat('Grip',j))
    m.polygons.foreach_set('material_index',[keys.index(i) for i in ids])
    m.update()
    meshes[k]=(m,g)
    return m,g
def create(scene,n,item=None,parent=None,group=None):
    o=bpy.data.objects.new(n,item)
    (group or scene.collection).objects.link(o)
    o.parent=parent
    if not item:
        o.empty_display_type='PLAIN_AXES';o.empty_display_size=1.5
    return o
def model(scene,col,k,root,arm=False):
    mesh,groups=make(k)
    o=create(scene,k,mesh,root,col);o['part']=k
    for g,ids in groups.items():o.vertex_groups.new(name=g).add(ids,1,'REPLACE')
    return o
def aim(o,p,center):
    o.location=p;o.rotation_euler=(Vector(center)-Vector(p)).to_track_quat('-Z','Y').to_euler()
def light(scene,p,center,power,sz,rgb,n):
    data=bpy.data.lights.new(n,'AREA');data.color=rgb;data.energy=power;data.shape='DISK';data.size=sz
    o=create(scene,n,data);aim(o,p,center)
    return o
def camera(scene,name,p,center,fov):
    lens=bpy.data.cameras.new(name);lens.angle=radians(fov)
    lens.clip_start=.14;lens.clip_end=1800;lens.sensor_fit='HORIZONTAL'
    o=create(scene,name,lens);aim(o,p,center);return o
def anim(o,p=A,r=A,s=(1,1,1),frame=None):
    o.location=p;o.rotation_euler=(-radians(r[2]),-radians(r[0]),radians(r[1]))
    o.scale=s if isinstance(s,tuple) else (s,s,s)
    if frame:
        for field in ('location','rotation_euler','scale'):o.keyframe_insert(data_path=field,frame=frame)
def tpose(i,f,hand):
    ads=smooth(33,49,f)*(1-smooth(71,82,f))
    strikes=((12,17,22,52,57,62),(12,52),(12,52),(12,16,20,24,52,56,60,64))[i]
    age=min([f-start for start in strikes if f>=start],default=100)
    kick=1-smooth(0,(5,11,9,4)[i],age)
    t=max(0,min(1,(f-89)/58))
    pump=smooth(1,5,age)*(1-smooth(6,12,age))
    count=sum(f>=q for q in strikes)
    if i==2:
        pump=sum(smooth(q-8,q-1,f)*(1-smooth(q+3,q+8,f)) for q in strikes)
    if i==3:pump=sum(smooth(q,q+2,f)*(1-smooth(q+2,q+4,f)) for q in strikes)
    turn=max(0,count-1+smooth(0,4,age)) if count else 0
    e=smooth(0,5,age)*(1-smooth(7,11,age))
    return ads,kick,t,pump,turn,e
def pieces(i,f):
    ads,j,t,pump,turn,e=tpose(i,f,1)
    for k,p,r,sc in locations(i,j,t,full=True,pump=pump,turn=turn,eject=e):
        if k=='bellvine_seed':
            u=next((f-q for q in (12,52) if q<=f<=q+12),None)
            if u is not None:
                if u<5:p=(50+9*u,0,2.5);r=(0,0,27*u)
                else:sc*=smooth(7,12,u)
        yield k,p,r,sc
def setup(scene,i,bench=False):
    scene.name=SCENES[i]+(' • Bench' if bench else ' • Grip')
    scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=.01
    scene.frame_start=1;scene.frame_end=F;scene.render.fps=FPS
    scene.render.threads_mode='FIXED';scene.render.threads=1
    scene.render.engine='CYCLES'
    scene.cycles.samples=7;scene.cycles.use_denoising=True;scene.cycles.device='CPU'
    scene.render.film_transparent=True
    scene.render.resolution_x=1088;scene.render.resolution_y=612;scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGBA'
    scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.world=bpy.data.worlds.new('Opal');scene.world.use_nodes=True
    scene.world.node_tree.nodes.get('Background').inputs[0].default_value=(.41,.55,.8,1)
    root=create(scene,'Bench' if bench else 'Camera space')
    root.scale.y=-1
    center=((19,22,24,26)[i],0,-2) if bench else (45,0,-10)
    light(scene,(-21,-31,51),center,70200,41,(.88,.96,1),'Main')
    light(scene,(58,35,21),center,87800,31,(.58,.81,1),'Cerulean kicker')
    light(scene,(36,-27,-39),center,19340,26,(1,.48,.24),'Copper bounce')
    light(scene,(-40,11,7),center,32480,22,(1,.85,.66),'Trim')
    if bench:
        camera_pos=((-26,-88,31),(-29,-97,39),(-28,-89,35),(-37,-111,39))[i]
        scene.camera=camera(scene,'Quarter',camera_pos,center,49)
        view=camera(scene,'Broadside',(center[0],-173,center[2]),center,43);view.data.type='ORTHO';view.data.ortho_scale=(86,97,89,109)[i]
        camera(scene,'Action',(1,-28,13),(12,0,2),51)
        camera(scene,'Rear',(-35,-7,12),(-2,0,7),50)
    else:
        scene.camera=camera(scene,'Eye',A,X,94)
    for f,n in [(1,'Held'),(12,'Discharge'),(18,'Cycle'),(50,'Sight line'),(52,'Fire'),(89,'Drop'),(110,'Exchange'),(147,'Ready')]:
        scene.timeline_markers.new(n,frame=f)
    for hand in [1]:
        col=bpy.data.collections.new('Right' if hand==1 else 'Left')
        scene.collection.children.link(col)
        obj=create(scene,'Receiver',None,root,col)
        obj['hand']=hand;obj['muzzle']=TIPS[i];obj['right_wrist']=RIGHT;obj['trigger']=TRIGGER
        obj['load_point']=LOADS[i][1];obj['support_point']=SUPPORT[i][1];obj['pin_point']=PIN[i]
        parts={k:model(scene,col,k,obj) for k,*_ in locations(i)}
        for k,o in parts.items():
            o['pivot']=pivot(k)
        if i==1 and bench:
            shard=model(scene,col,'chasm_shard',obj)
            shard.hide_render=True;shard.hide_viewport=True
            anim(shard,(65,0,2.5),A,.37)
        if not bench:
            palm=model(scene,col,'hand_right',obj)
            anim(palm,RIGHT)
            trigger=model(scene,col,'hand_trigger',palm)
            pin=model(scene,col,'lyra',obj);anim(pin,PIN[i])
            forearm=model(scene,col,'sleeve_right',root)
            support=model(scene,col,'hand_'+SUPPORT[i][0],obj)
            clasp=model(scene,col,'hand_'+LOADS[i][0],obj)
            left=model(scene,col,'sleeve_left',root)
        for f in range(1,F+1):
            ads,j,t,pump,turn,e=tpose(i,f,hand)
            p,r=receiver(i,ads,j,t,hand)
            if not bench:
                anim(obj,p,r,(1,hand,1),f);anim(trigger,TRIGGER,(0,-10*j,0),frame=f)
                if hand>0:
                    scene.camera.data.angle=radians(94-18*ads)
                    scene.camera.data.keyframe_insert(data_path='lens',frame=f)
                w=add(p,spin((RIGHT[0],hand*RIGHT[1],RIGHT[2]),r))
                h,sz=sleeve(w,(6,28*hand,-42))
                anim(forearm,w,h,(sz[0],hand,1),f)
                if hand:
                    k,l,rot=grip(i,t,j,pump)
                    anim(support,l,rot,1 if k==SUPPORT[i][0] else .00001,f)
                    anim(clasp,l,rot,1 if k==LOADS[i][0] else .00001,f)
                    w=add(p,spin(l,r))
                    h,sz=sleeve(w,(6,-25,-42))
                    anim(left,w,h,sz,f)
            for k,pt,rt,sc in pieces(i,f):
                anim(parts[k],pt,rt,max(.00001,sc),f)
    scene.frame_set(1)
def produce():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.edit.use_global_undo=False
    for bench in (True,False):
        for i in range(4):setup(bpy.context.scene if i==0 and bench else bpy.data.scenes.new('Kit'),i,bench)
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            area.spaces.active.region_3d.view_perspective='CAMERA'
            area.spaces.active.shading.color_type='MATERIAL'
            area.spaces.active.overlay.show_overlays=False
    bpy.ops.wm.save_as_mainfile(filepath=str(filename),compress=True)


def verify():
    bpy.ops.wm.open_mainfile(filepath=str(filename))
    count=0
    for scene in bpy.data.scenes:
        bpy.context.window.scene=scene
        i=int(scene.name[1])-1
        bench=scene.name.endswith('Bench')
        guns=[ob for ob in scene.objects if 'hand' in ob]
        assert len(guns)==1
        for ob in guns:
            parts={o.get('part'):o for o in ob.children if 'part' in o}
            for k,*_ in locations(i):
                m=parts[k].data
                assert m is not None
                j=0;exported=read(k)
                for face in m.polygons:
                    ids=face.vertices
                    for h in range(1,len(ids)-1):
                        tri=exported[j];j+=1
                        assert tri[0]==tuple(m.materials[face.material_index]['color_srgb'])
                        assert all(math.dist(m.vertices[ids[v]].co,tri[w+1])<.00012 for w,v in enumerate((0,h,h+1)))
                assert j==len(exported)
        for f in range(1,F+1):
            scene.frame_set(f)
            for ob in guns:
                hand=ob['hand'];ads,j,t,pump,turn,e=tpose(i,f,hand)
                p,r=receiver(i,ads,j,t,hand)
                parts={o.get('part'):o for o in ob.children if 'part' in o}
                if not bench:
                    assert math.dist(ob.location,p)<1e-4 and abs(scene.camera.data.angle-radians(94-18*ads))<.00015
                    assert math.dist(parts['hand_right'].location,RIGHT)<.00001
                for k,pt,rt,sc in pieces(i,f):
                    o=parts[k]
                    assert math.dist(o.location,pt)<1e-4 and abs(o.scale.x-sc)<.000015,(k,f,sc,o.scale.x)
                    tip=TIPS[i]
                    expected=add(pt,spin(mul(tip,sc),rt))
                    if not bench:
                        expected=add(p,spin((expected[0],hand*expected[1],expected[2]),r))
                    expected=(expected[0],-expected[1],expected[2])
                    assert math.dist(o.matrix_world@Vector(tip),expected)<.002,(i,k,f,expected,o.matrix_world@Vector(tip))
                    count+=1
    print('Verified',len(bpy.data.scenes),'scenes and',count,'moving socket transforms')
def render():
    # A full-bleed bench study, eyepiece, and animated grip frame in actual FOV.
    for scene in bpy.data.scenes:
        bpy.context.window.scene=scene
        i=int(scene.name[1])-1
        prefix=RIGS[i].title()
        if '--chasm' in sys.argv and i!=1:continue
        if '--dial' in sys.argv and i not in (1,2):continue
        bench=scene.name.endswith('Bench')
        cameras=[('Quarter',1,'Bench'),('Action',17,'Detail')] if bench else [('Eye',1,'Hip'),('Eye',50,'Aim'),('Eye',103,'Load')]
        for name,f,shot in cameras:
            if '--proof' in sys.argv and shot not in ('Bench','Aim'):continue
            if '--bench' in sys.argv and shot!='Bench':continue
            scene.camera=next(o for o in scene.objects if o.type=='CAMERA' and o.name.startswith(name))
            scene.frame_set(f)
            scene.render.filepath=str(HERE/('Lodestar'+prefix+shot+'.png'))
            if '--proof' in sys.argv:
                scene.render.resolution_percentage=84
                scene.cycles.samples=5
            bpy.ops.render.render(write_still=True,scene=scene.name)
if __name__=='__main__':
    build()
    if '--verify' not in sys.argv:produce()
    verify()
    if '--render' in sys.argv:render()

