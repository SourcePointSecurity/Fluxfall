"""Blender 5.3.1 animated rigs and hand studies, run after Argent.py."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy
from mathutils import Vector,Quaternion,Euler,Matrix
from ArgentFit import *
from collections import defaultdict
F=156
SCENES=('01 Gunner','02 Medic','03 Arcanist')
filename=HERE/'Argent.blend'
FPS=30
materials={}
meshes={}
def color(c):
    return tuple(x/3294.6 if x<=10 else ((x/255+.055)/1.055)**2.4 for x in c)+(1.,)
def mat(k,custom=None):
    c=custom or PALETTE[k]
    if c in materials:return materials[c]
    name=k if not custom else 'Grip '+bytes(c).hex()
    m=bpy.data.materials.new(name)
    if not m.node_tree:m.use_nodes=True
    m['color_srgb']=c
    m.diffuse_color=color(c)
    bs=m.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=color(c)
    metal=.72 if any(c==swatch(s)['edge'] for s in range(3)) else .22 if custom else (.73 if k in ('steel','silver','gun','brass') else .41 if k in ('hunter','rust','navy') else .15)
    bs.inputs['Metallic'].default_value=metal
    bs.inputs['Roughness'].default_value=.54 if custom else .21 if k in ['brass','silver'] else .325
    if k in ('hunter','rust','navy','gun','steel'):bs.inputs['Coat Weight'].default_value=.37
    if (c[0]>225 and c[1]<65) or (c[2]>220 and c[1]>180 and c[0]<140):
        bs.inputs['Emission Color'].default_value=color(c)
        bs.inputs['Emission Strength'].default_value=2.45
    if custom:
        t=m.node_tree
        cloth=any(c==swatch(s)['weave']for s in range(3))
        if c==swatch(0)['steel']:
            bs.inputs['Metallic'].default_value=.76
            bs.inputs['Roughness'].default_value=.29
        if c==swatch(0)['light']:bs.inputs['Emission Strength'].default_value=1.5
        if cloth:
            noise=t.nodes.new('ShaderNodeTexNoise')
            noise.inputs['Scale'].default_value=216
            noise.inputs['Detail'].default_value=2
            bump=t.nodes.new('ShaderNodeBump')
            bump.inputs['Strength'].default_value=.32
            bump.inputs['Distance'].default_value=.09
            t.links.new(noise.outputs['Fac'],bump.inputs['Height'])
            t.links.new(bump.outputs['Normal'],bs.inputs['Normal'])
            bs.inputs['Roughness'].default_value=.77
        else:
            bevel=t.nodes.new('ShaderNodeBevel')
            bevel.samples=2
            bevel.inputs['Radius'].default_value=.017
            t.links.new(bevel.outputs['Normal'],bs.inputs['Normal'])
    materials[c]=m
    return m
def make(k):
    if k in meshes:return meshes[k]
    # Tagged, manifold islands with native quads and service groups. Indexing follows .tri order.
    v=[];polys=[];g=defaultdict(list);ids=[]
    m=bpy.data.meshes.new(k)
    if k in library:
        stamp=[(label,swatch(SUITS.index(k.split('_')[1]))[m],pts,faces) for label,m,pts,faces in library[k]]
    else:
        stamp=[('Glove' if k!='lyra' else 'Operator',c,p,[(0,1,2)]) for c,*p in (read(k) if k.startswith(('reed_','ox_','kite_')) else readpart(k))]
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
    if k in library and not mesh.uv_layers:
        uv=mesh.uv_layers.new(name='Argent 25 cm')
        for f in mesh.polygons:
            x,y,z=map(abs,f.normal)
            for loop in f.loop_indices:
                a,b,c=mesh.vertices[mesh.loops[loop].vertex_index].co
                q=(a,b) if z>max(x,y) else (b,c) if x>y else (a,c)
                uv.data[loop].uv=(q[0]/25,q[1]/25)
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

def frame(i,f):
    ads=smooth(12,26,f)*(1-smooth(45,56,f))
    kick=smooth(29,32,f)*(1-smooth(32,40,f))
    t=max(0,min(1,(f-57)/44))
    pulse=smooth(104,116,f)*(1-smooth(138,151,f))
    gesture=('point','cup','cast')[i]
    spell=gesture if pulse>.5 else 'ready' if pulse>.18 else ''
    pull=sin(pi*max(0,min(1,(f-110)/17)))**2+.42*sin(pi*max(0,min(1,(f-128)/10)))**2
    charge=smooth(1,105,f)*(1-smooth(121,129,f))
    items=list(rig(i,t=t,ads=ads,kick=kick,pump=kick,charge=charge,spell=spell,pull=pull,focus=i+1))
    gun=receiver(i,ads,kick,t)
    pos=add(gun[0],(0,0,-10*pulse));angle=add(gun[1],(0,0,18*pulse))
    k,p,r=grip(i,t,kick,kick)
    g=add(pos,spin(p,angle));end,ang=cast_wrist(gesture)
    wrist=add(mix(g,end,pulse),mul((0,-9,-3),sin(pi*pulse)))
    hand=key(i,'hand_'+(spell or k))
    for n,parent,pt,rot,scale in items:
        if n=='Gun':pt=pos;rot=angle
        elif n==hand:
            parent='Root';pt=wrist
            rot=mix(add(r,angle),ang,pulse)
            if pulse<.001:parent='Gun';pt=p;rot=r
        elif n==key(i,'sleeve_left'):pt=wrist;rot,scale=sleeve(pt,(6,-25+1.5*ads,-42))
        elif n==key(i,'sleeve_right'):
            pt=add(pos,spin(RIGHT,angle));rot,scale=sleeve(pt,(6,28-1.5*ads,-42))
        if n==hand:
            parent='Root'
            if pulse<.001:
                pt=g
                q=Euler((-radians(angle[2]),-radians(angle[0]),radians(angle[1]))).to_quaternion()@Euler((-radians(r[2]),-radians(r[0]),radians(r[1]))).to_quaternion()
                x,y,z=q.to_euler();rot=(-math.degrees(y),math.degrees(z),-math.degrees(x))
        yield n,parent,pt,rot,scale
def studio(scene,label):
    scene.name=label
    scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=.01
    scene.frame_start=1;scene.frame_end=F;scene.render.fps=30
    scene.render.engine='CYCLES';scene.cycles.device='CPU';scene.cycles.samples=6;scene.cycles.use_denoising=True
    scene.render.threads_mode='FIXED';scene.render.threads=2
    scene.render.film_transparent=True
    scene.render.resolution_x=1120;scene.render.resolution_y=630;scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGBA'
    scene.view_settings.view_transform='AgX';scene.view_settings.look='AgX - Medium High Contrast'
    scene.world=bpy.data.worlds.new('Dusk');scene.world.color=(.36,.48,.65)
    center=(16,0,0)
    light(scene,(-21,-31,51),center,52800,41,(.88,.96,1),'Main')
    light(scene,(58,35,21),center,70100,31,(.58,.81,1),'Cool')
    light(scene,(36,-27,-39),center,16980,26,(1,.48,.24),'Bounce')
    return create(scene,'Root')
def motion(scene,i):
    root=studio(scene,SCENES[i]);root.scale.y=-1
    scene.camera=camera(scene,'Camera',A,X,94)
    nodes={'Root':root,'Gun':create(scene,'Gun',None,root)}
    frames=[list(frame(i,f)) for f in range(1,F+1)]
    for rows in frames:
        for n,pa,*_ in rows:
            if n not in nodes:nodes[n]=model(scene,scene.collection,n,nodes[pa])
    for f,rows in enumerate(frames,1):
        show=set(['Root'])
        for n,pa,p,r,s in rows:
            if s:show.add(n)
            anim(nodes[n],p,r,s,f)
        for n,o in nodes.items():
            o.hide_render=n not in show
            o.hide_viewport=n not in show
            o.keyframe_insert(data_path='hide_render',frame=f);o.keyframe_insert(data_path='hide_viewport',frame=f)
        ads=smooth(12,26,f)*(1-smooth(45,56,f))
        scene.camera.data.angle=radians(94-18*ads)
        scene.camera.data.keyframe_insert(data_path='lens',frame=f)
    for f,n in [(1,'Hip'),(26,'Precision'),(32,'Trigger'),(58,'Reload'),(73,'Exchange'),(105,'Windup'),(117,'Cast'),(129,'Pulse'),(151,'Return')]:
        scene.timeline_markers.new(n,frame=f)
    scene.frame_set(1)
def gallery(scene):
    root=studio(scene,'00 Portraits')
    scene.camera=camera(scene,'Gloves',(-12,-78,75),(-8,0,0),36)
    scene.camera.data.type='ORTHO';scene.camera.data.ortho_scale=63
    scene.render.resolution_x=1180;scene.render.resolution_y=1030
    for i in range(3):
        parent=create(scene,STYLES[i],None,root)
        parent.location=(0,19-19*i,0)
        for k,p in [('sleeve_left',A),('hand_cast',A),('hand_cast_index',INDEX),('meter',METER),('cast_flex',(7,.55,.23)),('shuttle',(-21.48,0,6.62))]:
            ob=model(scene,scene.collection,key(i,k),parent)
            anim(ob,p,(0,-28+i*31,0) if k=='meter' else A)
    # A source rack also preserves all interchangeable grip and charm meshes.
    col=bpy.data.collections.new('Spare poses');scene.collection.children.link(col)
    col.hide_render=True;col.hide_viewport=True
    for k in library:
        if k not in meshes:model(scene,col,k,None)
def verify():
    bpy.ops.wm.open_mainfile(filepath=str(filename))
    for k in library:
        mesh=bpy.data.meshes[k];rows=readpart(k);j=0
        for face in mesh.polygons:
            ids=face.vertices
            for h in range(1,len(ids)-1):
                c,*v=rows[j];j+=1
                assert c==tuple(mesh.materials[face.material_index]['color_srgb'])
                assert max(math.dist(mesh.vertices[ids[b]].co,p) for b,p in zip((0,h,h+1),v))<.00011
        assert j==len(rows)
    checks=0
    for i in range(3):
        scene=bpy.data.scenes[SCENES[i]];bpy.context.window.scene=scene
        objs={o.get('part'):o for o in scene.objects if o.get('part')}
        for f in range(1,F+1):
            scene.frame_set(f)
            for n,pa,p,r,s in frame(i,f):
                if not n.startswith('argent_'):continue
                o=objs[n]
                assert not o.hide_render and math.dist(o.location,p)<.0001
                assert math.dist(o.rotation_euler,(-radians(r[2]),-radians(r[0]),radians(r[1])))<.0001
                checks+=1
    print('Verified',len(library),'meshes and',checks,'active transforms')
if __name__=='__main__':
    build()
    if '--verify' not in sys.argv:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.context.preferences.filepaths.save_version=0
        bpy.context.preferences.edit.use_global_undo=False
        for i in range(3):motion(bpy.data.scenes.new('Rig'),i)
        gallery(bpy.context.scene)
        for a in bpy.context.screen.areas:
            if a.type=='VIEW_3D':
                a.spaces.active.region_3d.view_perspective='CAMERA';a.spaces.active.shading.color_type='MATERIAL'
                a.spaces.active.overlay.show_overlays=False
        bpy.ops.wm.save_as_mainfile(filepath=str(filename),compress=True)
    verify()
    if '--render' in sys.argv:
        s=bpy.data.scenes['00 Portraits'];bpy.context.window.scene=s
        s.render.filepath=str(HERE/'ArgentHero.png')
        bpy.ops.render.render(write_still=True,scene=s.name)
