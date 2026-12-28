"""Caravan semaphore guards. Build an editable turntable per creature with rig timings."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CaravanPoses import *
import bpy
from mathutils import Vector,Matrix
frames=range(385)
heroes=(167,39,185)
angles=(-29,24,-28)
QA=ART.parent/'QA'
BLEND=ART/'CaravanGuard.blend'
def linear(code):
    return tuple(x/3294.6 if x<=10 else ((x/255+.055)/1.055)**2.4 for x in bytes.fromhex(code))+(1.,)
def surface(i,k,eye):
    title=names[i]+' · '+(('iris' if eye else 'tool') if k=='cue' else k)
    if title in bpy.data.materials:return bpy.data.materials[title]
    c=linear(colors(i,True)[k])
    d=bpy.data.materials.new(title)
    if not d.node_tree:d.use_nodes=True
    d['mask']=colors(i)[k]
    d.diffuse_color=c
    d.metallic={'metal':.72,'gold':.72,'shell':.51,'dark':.48,'ink':.04}.get(k,.23)
    d.roughness={'metal':.37,'gold':.28,'ink':.64,'silk':.38,'light':.29}.get(k,.33)
    node=d.node_tree.nodes.get('Principled BSDF')
    for key,val in [('Base Color',c),('Metallic',d.metallic),('Roughness',d.roughness)]:node.inputs[key].default_value=val
    if k in ('cue','lamp'):
        node.inputs['Emission Color'].default_value=c
        gain=node.inputs['Emission Strength']
        gain.default_value=1.92
        if k=='cue':
            hue=linear(signal[i])
            if not eye:
                node.inputs['Base Color'].default_value=hue
                d.diffuse_color=hue
            for t in frames:
                amp=poses()[i,t][0][0 if eye else 1]
                p=min(.85,.22+.13*amp if eye else .015*amp)
                v=tuple(a+(b-a)*p for a,b in zip(hue,c))
                gain.default_value=(.61+amp*1.17) if eye else .71*amp
                glow=node.inputs['Emission Color']
                glow.default_value=v
                glow.keyframe_insert(data_path='default_value',frame=t+1)
                gain.keyframe_insert(data_path='default_value',frame=t+1)
    return d
def shell(i,n,eye):
    if n in bpy.data.meshes:return bpy.data.meshes[n]
    m=bpy.data.meshes.new(n)
    keys=list(dict.fromkeys(k for label,k,points,fs in models[n]))
    verts=[];polys=[];mats=[]
    for label,k,points,fs in models[n]:
        b=len(verts);verts.extend(points)
        for f in fs:
            for j in range(1,len(f)-1):
                polys.append((b+f[0],b+f[j],b+f[j+1]))
                mats.append(keys.index(k))
    m.from_pydata(verts,[],polys)
    assert not m.validate(),n
    for k in keys:m.materials.append(surface(i,k,eye))
    m.polygons.foreach_set('material_index',mats)
    m.update()
    return m
def place(i,j,far,shelf):
    n=tag(i,j,far)
    ob=bpy.data.objects.new('%02d • '%j+n,shell(i,n,j==2))
    ob['mesh']=n+'.tri';ob['slot']=j;ob['far']=far
    shelf.objects.link(ob)
    base=0
    for label,key,pts,faces in models[n]:
        group=ob.vertex_groups.get(label) or ob.vertex_groups.new(name=label)
        group.add(list(range(base,base+len(pts))),1.,'REPLACE');base+=len(pts)
    ob.rotation_mode='QUATERNION'
    previous=None
    for t in frames:
        at,rows=matrix(poses()[i,t][1][j])
        scale=np.linalg.norm(rows,axis=1)
        quat=Matrix((rows/scale[:,None]).T).to_quaternion()
        if previous is not None and previous.dot(quat)<0:quat.negate()
        previous=quat
        ob.location=at;ob.scale=scale;ob.rotation_quaternion=quat
        for attr in ('location','scale','rotation_quaternion'):
            ob.keyframe_insert(data_path=attr,frame=t+1)
def aim(o,p,target):
    o.location=p;o.rotation_euler=(Vector(target)-Vector(p)).to_track_quat('-Z','Y').to_euler()
def fit(s,i,t,angle,raise_angle,margin=.85):
    a,b=map(radians,(angle,raise_angle))
    D=Vector((cos(a)*cos(b),sin(a)*cos(b),sin(b)))
    q=D.to_track_quat('Z','Y')
    basis=np.array(q.to_matrix())
    c=np.concatenate([xyz.reshape(-1,3) for _,xyz,_ in fig(i,t)])
    p=c@basis
    mid=Vector(basis@((p.min(axis=0)+p.max(axis=0))*.5))
    s.camera.location=mid+D*660
    s.camera.rotation_euler=q.to_euler()
    s.camera.data.ortho_scale=float(max(np.ptp(p[:,:2],axis=0)))/margin
    s.frame_set(t+1)
def create(i):
    s=bpy.data.scenes.new(names[i]) if i else bpy.context.scene
    s.name=names[i]
    bpy.context.window.scene=s
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.world=bpy.data.worlds.new('Trade wind');s.world.color=(.13,.19,.32)
    r=s.render;r.engine='CYCLES';s.cycles.device='CPU';s.cycles.samples=20
    s.cycles.max_bounces=3;s.cycles.use_denoising=True
    r.threads_mode='FIXED';r.threads=1;r.fps=60
    r.resolution_x=640;r.resolution_y=640;r.resolution_percentage=100
    r.film_transparent=True;r.image_settings.file_format='PNG';r.image_settings.color_mode='RGBA'
    s.view_settings.view_transform='AgX';s.view_settings.look='AgX - Medium High Contrast'
    s.frame_start=1;s.frame_end=385
    cast=116+[69,63,81][i]
    for t,state in [(0,'Watch'),(16,'Advance'),(60,'Impact'),(116,'Tell'),(cast-4,'Aim'),(cast,'Release'),(cast+20,'Recover'),(245,'Recall'),(303,'Break'),(360,'Wake')]:
        s.timeline_markers.new(state,frame=t+1)
    for far in (False,True):
        shelf=bpy.data.collections.new(names[i]+(' • Far' if far else ' • Near'))
        s.collection.children.link(shelf)
        for j in range(len(joints[i])):place(i,j,far,shelf)
        shelf.hide_render=shelf.hide_viewport=far
    def light(name,p,size,power,rgb):
        d=bpy.data.lights.new(name,'AREA');d.energy=power;d.color=rgb;d.size=size
        o=bpy.data.objects.new(name,d);s.collection.objects.link(o);aim(o,p,(4,0,111))
    sign=1 if i==1 else -1
    light('Key',(218,-sign*190,264),157,1220000,(1,.81,.63))
    light('Hull wash',(213,sign*112,104),114,495000,(.53,.74,1.))
    light('Rim',(-130,sign*134,231),92,1740000,((.42,1.,.77),(.61,.41,1.),(1,.52,.21))[i])
    light('Rebound',(-44,-sign*167,56),74,378000,(.73,.81,1.))
    d=bpy.data.cameras.new('Portrait')
    s.camera=bpy.data.objects.new('Full figure',d);s.collection.objects.link(s.camera)
    d.type='ORTHO';d.clip_end=2000
    fit(s,i,heroes[i],angles[i],10)
    r.filepath='//../Content/Portraits/Caravan%d.png'%(i+1)
def check():
    # Compare reopened animated matrices, material masks and geometry to the exact export.
    worst=0;matrices=0
    for i,n in enumerate(names):
        s=bpy.data.scenes[n];bpy.context.window.scene=s
        for coll in s.collection.children:coll.hide_viewport=False
        parts=[ob for ob in s.objects if ob.type=='MESH']
        assert len(parts)==len(joints[i])*2
        for ob in parts:
            m=ob.data
            p=np.empty((len(m.vertices),3),dtype=np.float32);m.vertices.foreach_get('co',p.ravel())
            t=np.array([f.vertices[:] for f in m.polygons])
            paint=np.array([list(bytes.fromhex(m.materials[f.material_index]['mask']))for f in m.polygons])
            w,c=mesh(tag(i,ob['slot'],ob['far']))
            assert np.max(np.abs(p[t]-w))<.000505 and np.array_equal(c,paint)
        for t in sorted(set(list(range(0,385,4))+marks(i)+[heroes[i]])):
            s.frame_set(t+1);bpy.context.view_layer.update()
            for ob in parts:
                j=ob['slot']
                a,b=matrix(poses()[i,t][1][j])
                v=np.array(ob.matrix_world)
                err=np.max(np.abs(v[:3,3]-a))+np.max(np.abs(v[:3,:3]-b.T))*90.
                matrices+=1;worst=max(err,worst)
                assert err<.002,(n,t,j,err)
        for coll in s.collection.children:coll.hide_viewport=coll.hide_render
    print('PASS mesh, material masks and local pose. Matrices',matrices,'error',worst,'cm')
def main():
    if '--check' in sys.argv:
        check();return
    if '--existing' not in sys.argv:
        build()
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.context.preferences.filepaths.save_version=0
        for i in range(3):create(i)
        bpy.context.window.scene=bpy.data.scenes[names[0]]
        bpy.ops.wm.save_as_mainfile(filepath=str(BLEND),compress=True)
    if '--study' in sys.argv or '--render' in sys.argv:
        for i,n in enumerate(names):
            s=bpy.data.scenes[n];bpy.context.window.scene=s
            if '--study' in sys.argv:
                s.cycles.samples=4;s.render.resolution_percentage=58
                s.render.filepath=str(QA/(n+'.png'));QA.mkdir(exist_ok=True)
            else:
                (OUT.parent/'Portraits').mkdir(exist_ok=True)
                s.render.filepath=str(OUT.parent/'Portraits'/('Caravan%d.png'%(i+1)))
            from bpy_extras.object_utils import world_to_camera_view
            bpy.context.view_layer.update()
            at=Vector(poses()[i,heroes[i]][1][2,:3])
            def uv(p):
                q=world_to_camera_view(s,s.camera,p)
                return (round(float(q.x),5),round(1.-float(q.y),5))
            print('Portrait',i+1,n,'seal center',uv(at),'faceplate',uv(at+Vector((4.,0,0))), 'tip', uv(Vector(poses()[i,heroes[i]][2][1])))
            bpy.ops.render.render(write_still=True)
if __name__=='__main__':main()
