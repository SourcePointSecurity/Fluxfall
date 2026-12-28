"""Blender 5.3.1 animated rigs and hand studies, run after AuroraForge.py and AuroraProbe.cmd."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy
from mathutils import Vector,Quaternion,Euler,Matrix
from AuroraReplay import *
from AuroraClear import fixtures,SEAT
SCENES=tuple(str(47+i)+' '+k.title() for i,k in enumerate(RIGS))
filename=HERE/'AuroraFoundry.blend'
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
    if k in LAMP:
        bs.inputs['Emission Color'].default_value=color(c)
        bs.inputs['Emission Strength'].default_value=2.45
    if k not in LAMP and not custom:
        # Editable authoring material. Unreal uses its own SurfaceFinish.
        nodes,links=m.node_tree.nodes,m.node_tree.links
        tex=nodes.new('ShaderNodeTexCoord');tex.location=(-1120,200)
        mapnode=nodes.new('ShaderNodeMapping');mapnode.location=(-880,200)
        links.new(tex.outputs['Object'],mapnode.inputs['Vector'])
        mapnode.inputs['Scale'].default_value=(.28,3,3) if metal>.5 else (1,1,1)
        grain=nodes.new('ShaderNodeTexNoise');grain.location=(-640,200)
        grain.inputs['Scale'].default_value=6 if metal>.5 else 18
        grain.inputs['Detail'].default_value=2
        links.new(mapnode.outputs['Vector'],grain.inputs['Vector'])
        rough=nodes.new('ShaderNodeMapRange');rough.location=(-365,220)
        rough.inputs['To Min'].default_value=.135 if metal>.5 else .235
        rough.inputs['To Max'].default_value=.42 if metal>.5 else .55
        links.new(grain.outputs['Fac'],rough.inputs[0])
        links.new(rough.outputs[0],bs.inputs['Roughness'])
        bump=nodes.new('ShaderNodeBump');bump.location=(-335,-145)
        bump.inputs['Strength'].default_value=.18
        bump.inputs['Distance'].default_value=.013
        links.new(grain.outputs['Fac'],bump.inputs['Height'])
        links.new(bump.outputs['Normal'],bs.inputs['Normal'])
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

def setup(scene,i,bench):
    n=RIGS[i]
    scene.name=SCENES[i]+(' Bench' if bench else ' Gloves')
    scene['family']=i+47
    scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=.01
    scene.frame_start=1;scene.frame_end=F;scene.render.fps=FPS
    scene.render.threads_mode='FIXED';scene.render.threads=1
    scene.render.engine='CYCLES'
    scene.cycles.samples=7;scene.cycles.use_denoising=True;scene.cycles.device='CPU'
    scene.render.film_transparent=True
    scene.render.resolution_x=1280;scene.render.resolution_y=720;scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGBA'
    scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.world=bpy.data.worlds.new('Pale blue');scene.world.use_nodes=True
    scene.world.node_tree.nodes.get('Background').inputs[0].default_value=(.318,.381,.46,1)
    root=create(scene,'Fixture' if bench else 'Camera space')
    root.scale.y=-1
    center=([17,19,19,22,22,8][i],0,-2) if bench else (46,0,-7)
    light(scene,(-24,-32,59),center,72830,38,(.97,.98,1),'Canopy')
    light(scene,(56,29,28),center,86150,32,(.46,.74,1),'Cyan rim')
    light(scene,(49,-21,-31),center,28640,26,(1,.55,.27),'Bronze')
    light(scene,(-38,21,8),center,41110,21,(1,.89,.7),'Underside')
    if bench:
        pos=((-36,-94,56),(-31,-92,28),(-31,-89,38),(-37,-111,31),(-29,-106,38),(-16,-61,17))[i]
        scene.camera=camera(scene,'Quarter',pos,center,49)
        side=camera(scene,'Magazine',(center[0],-162,center[2]),center,49)
        side.data.type='ORTHO';side.data.ortho_scale=(95,87,87,112,102,49)[i]
        camera(scene,'Rear',(-39,-11,15) if i<5 else (-26,-11,12),(-9 if i<5 else -2,0,5),44)
        tip=TIPS[i][0]
        camera(scene,'Muzzle',(tip+25,-29,14),(tip-16,0,3),47)
    else:
        scene.camera=camera(scene,'Eye',A,X,94)
    for f,note in [(1,'Grip'),(12,'Release'),(17,'Recovery'),(49,'Sight line'),(65,'Burst'),(99,'Lower'),(121,'Exchange'),(143,'Release grip'),(169,'Recover')]:
        scene.timeline_markers.new(note,frame=f)
    def group(title):
        c=bpy.data.collections.new(title);scene.collection.children.link(c);return c
    col=group('Service parts')
    obj=create(scene,'Receiver',None,root,col)
    obj['mount']=True;obj['muzzle']=TIPS[i];obj['wrist']=RIGHT;obj['trigger']=TRIGGER
    obj['load_point']=LOADS[i][1];obj['support_point']=SUPPORT[i][1];obj['pin_point']=PIN[i]
    stock={k for k,*_ in locations(i)}
    cosmetic=group(RARE[i].title()+' signature') if i in RARE else None
    parts={}
    for k,*_ in locations(i,rare=i in RARE,iron=bench):
        p=model(scene,col if k in stock else cosmetic,k,obj)
        p['pivot']=pivot(k)
        parts[k]=p
    if not bench:
        glove=group('Operator')
        palm=model(scene,glove,'hand_right',obj)
        anim(palm,RIGHT);finger=model(scene,glove,'hand_trigger',palm)
        pin=model(scene,glove,('kora','cairn','echo','juno','vale','lyra')[i],obj);anim(pin,PIN[i])
        forearm=model(scene,glove,'sleeve_right',root)
        support=model(scene,glove,'hand_'+SUPPORT[i][0],obj)
        clasp=model(scene,glove,'hand_'+LOADS[i][0],obj)
        left=model(scene,glove,'sleeve_left',root)
        sights=group('Optics')
        for name,p,r,s in fixtures(i,0):anim(model(scene,sights,name,obj),p,r,s)
    unwrap={}
    for f in range(1,F+1):
        ads,t,j,pump,*_=tpose(i,f)
        if not bench:
            p,r=receiver(i,ads,j,t)
            p=add(p,(0,0,-(SEAT[i][1]-11)*smooth(.07,1.,ads)))
            anim(obj,p,r,frame=f);anim(finger,TRIGGER,(0,-10*j,0),frame=f)
            scene.camera.data.angle=radians(94-ZOOM[i]*ads)
            scene.camera.data.keyframe_insert(data_path='lens',frame=f)
            w=add(p,spin(RIGHT,r))
            hm,sz=sleeve(w,(6,28,-42))
            anim(forearm,w,hm,sz,f)
            k,l,rot=grip(i,t,j,pump)
            anim(support,l,rot,1 if k==SUPPORT[i][0] else .00001,f)
            anim(clasp,l,rot,1 if k==LOADS[i][0] else .00001,f)
            w=add(p,spin(l,r))
            h,sz=sleeve(w,(6,-25,-42))
            anim(left,w,h,sz,f)
        for k,pt,rt,sc in pieces(i,f,iron=bench):
            # Keep roll continuous at each wrap through zero degrees.
            ang=rt[2]+360*round((unwrap.get(k,rt[2])-rt[2])/360);unwrap[k]=ang
            anim(parts[k],pt,(rt[0],rt[1],ang),max(.00001,sc),f)
    scene.frame_set(1)
def produce():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.edit.use_global_undo=False
    for bench in (True,False):
        for i in range(6):setup(bpy.context.scene if i==0 and bench else bpy.data.scenes.new('Kit'),i,bench)
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            area.spaces.active.region_3d.view_perspective='CAMERA'
            area.spaces.active.shading.color_type='MATERIAL'
            area.spaces.active.overlay.show_overlays=False
    bpy.ops.wm.save_as_mainfile(filepath=str(filename),compress=True)
def verify():
    bpy.ops.wm.open_mainfile(filepath=str(filename))
    assert len(bpy.data.scenes)==12
    count=0;checked=set();worst=0
    for scene in bpy.data.scenes:
        bpy.context.window.scene=scene
        i=scene['family']-47
        bench=scene.name.endswith('Bench')
        gun=next(o for o in scene.objects if o.get('mount'))
        parts={o.get('part'):o for o in gun.children if 'part' in o}
        if bench:
            for k,*_ in locations(i,rare=i in RARE):
                mesh=parts[k].data
                checked.add(k);j=0;exported=read(k)
                for face in mesh.polygons:
                    ids=face.vertices
                    for h in range(1,len(ids)-1):
                        tri=exported[j];j+=1
                        assert tri[0]==tuple(mesh.materials[face.material_index]['color_srgb'])
                        assert all(math.dist(mesh.vertices[ids[v]].co,tri[w+1])<.00012 for w,v in enumerate((0,h,h+1)))
                assert j==len(exported)
        for f in range(1,F+1):
            scene.frame_set(f)
            if not bench:
                ads,t,j,pump,*_=tpose(i,f)
                p,r=receiver(i,ads,j,t)
                p=add(p,(0,0,-(SEAT[i][1]-11)*smooth(.07,1.,ads)))
                assert math.dist(gun.location,p)<1.e-4 and abs(scene.camera.data.angle-radians(94-ZOOM[i]*ads))<.00015
                assert math.dist(parts['hand_right'].location,RIGHT)<.00001
                k,pos,rot=grip(i,t,j,pump)
                assert math.dist(parts['hand_'+k].location,pos)<1.e-4
            for k,p,r,s in pieces(i,f,iron=bench):
                mat=parts[k].matrix_local
                q=Vector((5,1.6,-2.31))
                err=math.dist(mat@q,add(p,spin(mul(q,max(s,.00001)),r)))
                worst=max(worst,err);assert err<.0004,(scene.name,k,f,err)
                count+=1
    assert checked==set(library)
    print('Matched',len(checked),'part meshes and',count,'Blender transforms, worst cm',worst,flush=True)
def render():
    for scene in bpy.data.scenes:
        i=scene['family']-47
        if any('--'+k in sys.argv for k in RIGS) and '--'+RIGS[i] not in sys.argv:continue
        bpy.context.window.scene=scene
        cameras=[('Quarter',62,'Bench'),('Rear',1,'Detail'),('Muzzle',66,'Front')] if scene.name.endswith('Bench') else [('Eye',1,'Hip'),('Eye',62,'Aim'),('Eye',114,'Load')]
        for name,f,shot in cameras:
            if any('--'+t in sys.argv for t in ('Bench','Detail','Front','Hip','Aim','Load')) and '--'+shot not in sys.argv:continue
            scene.camera=next(o for o in scene.objects if o.type=='CAMERA'and o.name.startswith(name))
            scene.frame_set(f)
            scene.render.filepath=str(HERE/('Aurora'+RIGS[i].title()+shot+'.png'))
            if '--small' in sys.argv:
                scene.render.resolution_percentage=64
                scene.cycles.samples=5
            bpy.ops.render.render(write_still=True,scene=scene.name)
if __name__=='__main__':
    build()
    if '--verify' not in sys.argv and '--render' not in sys.argv:produce()
    if '--render' in sys.argv:
        bpy.ops.wm.open_mainfile(filepath=str(filename));render()
    else:verify()
