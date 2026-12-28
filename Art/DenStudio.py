"""Build the editable mechanical choreography, reopen and verify, or render.
Designed for Blender 5.3 in background mode. No external art dependencies.
"""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from DenPoses import *
import bpy
from mathutils import Vector,Matrix
from bpy_extras.object_utils import world_to_camera_view

SAMPLES=range(501)
MASTER=ART/'DenSanctuary.blend';QA=ART.parent/'QA'
PORTRAITS={1:(70,38,10),2:(360,-24,17),5:(109,-37,10)}
CANDIDATES={
    1:[(70,38,10),(62,-13,15),(214,-31,12),(158,32,14),(240,-41,14)],
    2:[(371,26,11),(360,-24,17),(65,42,15),(240,-42,22),(359,41,18)],
    5:[(70,44,13),(70,-14,16),(109,-37,10),(410,-49,15),(446,38,13)]}
STUDIES=[(24,24,14),(70,-38,24),(180,84,8),(315,-145,30),(365,27,14),(420,12,12)]
def linear(s):return tuple(x/3294.6 if x<=10 else ((x/255+.055)/1.055)**2.4 for x in bytes.fromhex(s))+(1.,)
def material(k,j):
    lamp=channel(actor,j)
    name=labels[actor]+'  '+(k+str(lamp) if k=='cue' else k)
    if name in bpy.data.materials:return bpy.data.materials[name]
    d=bpy.data.materials.new(name)
    if not d.node_tree:d.use_nodes=True
    d['mark']=colors(actor)[k]
    color=linear(colors(actor,True)[k])
    metal=k in ('metal','gold','steel','shell','trim')
    d.diffuse_color=color
    d.metallic={'metal':.71,'gold':.74,'shell':.52,'steel':.72,'trim':.72,'dark':.46,'ink':.02}.get(k,.24)
    d.roughness={'metal':.35,'gold':.27,'ink':.36,'trim':.27,'dark':.46,'linen':.39,'silk':.53,'light':.24}.get(k,.33)
    node=d.node_tree.nodes.get('Principled BSDF')
    for key,val in [('Base Color',color),('Metallic',d.metallic),('Roughness',d.roughness)]:node.inputs[key].default_value=val

    if k=='trim':
        socket=node.inputs['Base Color']
        for t in (0,198,200,398,400):
            socket.default_value=linear(colors(actor,True,int(pose(actor,t)[0][0]))['trim'])
            socket.keyframe_insert(data_path='default_value',frame=t+1)
    if k in ('cue','lamp'):
        node.inputs['Base Color'].default_value=linear('121522')
        glow=node.inputs['Emission Color'];gain=node.inputs['Emission Strength']
        glow.default_value=color;gain.default_value=1.82
        if k=='cue':
            if actor==5 and lamp==1:glow.default_value=linear('bc75ff')
            for t in SAMPLES:
                gain.default_value=pose(actor,t)[1][lamp]*1.61
                gain.keyframe_insert(data_path='default_value',frame=t+1)
    else:
        nodes=d.node_tree.nodes;links=d.node_tree.links
        # Subtle rasp in the warm castings and fired ceramic. The game uses
        # M_Galleria's own material grain with the corresponding section tint.
        grain=nodes.new('ShaderNodeTexNoise');grain.location=(-750,-160)
        grain.inputs['Scale'].default_value=3.1 if metal else 1.9
        grain.inputs['Detail'].default_value=2.2
        geo=nodes.new('ShaderNodeTexCoord');geo.location=(-995,-160)
        links.new(geo.outputs['Object'],grain.inputs['Vector'])
        bump=nodes.new('ShaderNodeBump');bump.location=(-408,-192)
        bump.inputs['Strength'].default_value=.13 if metal else .061
        bump.inputs['Distance'].default_value=.043
        links.new(grain.outputs['Fac'],bump.inputs['Height'])
        links.new(bump.outputs['Normal'],node.inputs['Normal'])
    return d
def geometry(j,n):
    if n in bpy.data.meshes:return bpy.data.meshes[n]
    m=bpy.data.meshes.new(n)
    keys=list(dict.fromkeys(k for label,k,points,fs in models[n]))
    verts=[];polys=[];mats=[]
    for label,k,points,fs in models[n]:
        b=len(verts);verts.extend(points)
        for f in fs:
            for l in range(1,len(f)-1):
                polys.append((b+f[0],b+f[l],b+f[l+1]))
                mats.append(keys.index(k))
    m.from_pydata(verts,[],polys)
    assert not m.validate(),n
    for k in keys:m.materials.append(material(k,j))
    m.polygons.foreach_set('material_index',mats)
    m.update()
    return m
def place(j,far,shelf,refs):
    n=tag(actor,j,far)
    ob=bpy.data.objects.new('%02d  '%j+n,geometry(j,n))
    ob['mesh']=n+'.tri';ob['slot']=j;ob['far']=far;ob['actor']=actor
    shelf.objects.link(ob)
    base=0
    for label,key,pts,faces in models[n]:
        group=ob.vertex_groups.get(label) or ob.vertex_groups.new(name=label)
        group.add(list(range(base,base+len(pts))),1.,'REPLACE');base+=len(pts)
    ob.rotation_mode='QUATERNION'
    if far:
        src=refs[j].animation_data
        dst=ob.animation_data_create()
        dst.action=src.action
        dst.action_slot=src.action_slot
        return
    refs[j]=ob
    previous=None
    for t in SAMPLES:
        at,rows=matrix(pose(actor,t)[3][j])
        scale=np.linalg.norm(rows,axis=1)
        quat=Matrix((rows/scale[:,None]).T).to_quaternion()
        if previous is not None and previous.dot(quat)<0:quat.negate()
        previous=quat
        ob.location=at;ob.scale=scale;ob.rotation_quaternion=quat
        for attr in ('location','scale','rotation_quaternion'):
            ob.keyframe_insert(data_path=attr,frame=t+1)
    ob.animation_data.action.name='%s %02d %s'%(labels[actor],j,joints(actor)[j])
def aim(o,p,target):
    o.location=p;o.rotation_euler=(Vector(target)-Vector(p)).to_track_quat('-Z','Y').to_euler()
def fit(s,actor,t,angle,elevation,margin=.823):
    for coll in s.collection.children:
        if not coll.name.startswith("Stage"):coll.hide_render=coll.name!=labels[actor]
    a,b=map(radians,(angle,elevation))
    direction=Vector((cos(a)*cos(b),sin(a)*cos(b),sin(b)))
    q=direction.to_track_quat('Z','Y')
    basis=np.array(q.to_matrix())
    p=np.concatenate([xyz.reshape(-1,3) for _,xyz,_ in fig(actor,t)])@basis
    mid=Vector(basis@((p.min(axis=0)+p.max(axis=0))*.5))
    s.camera.location=mid+direction*420
    s.camera.rotation_euler=q.to_euler()
    s.camera.data.ortho_scale=float(max(np.ptp(p[:,:2],axis=0)))/margin
    s.frame_set(t+1);bpy.context.view_layer.update()
def stagehand(s):
    # UE +X faces the player with local -Y on screen right. Reflect the
    # rendered view once, preserving alignment of all authored mesh axes.
    graph=s.compositing_node_group=bpy.data.node_groups.new('Unreal handedness','CompositorNodeTree')
    graph.interface.new_socket(name='Image',in_out='OUTPUT',socket_type='NodeSocketColor')
    raw=graph.nodes.new('CompositorNodeRLayers');raw.location=(-300,0)
    flip=graph.nodes.new('CompositorNodeFlip')
    flip.inputs['Flip X'].default_value=True;flip.inputs['Flip Y'].default_value=False
    out=graph.nodes.new('NodeGroupOutput');out.location=(240,0)
    graph.links.new(raw.outputs['Image'],flip.inputs['Image'])
    graph.links.new(flip.outputs['Image'],out.inputs['Image'])

def create():
    s=bpy.context.scene;s.name='Sanctuary'
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.world=bpy.data.worlds.new('Lantern sky');s.world.color=(.15,.21,.35)
    r=s.render;r.engine='CYCLES';s.cycles.device='CPU';s.cycles.samples=24
    s.cycles.max_bounces=3;s.cycles.use_denoising=True
    r.threads_mode='FIXED';r.threads=1;r.fps=50
    r.resolution_x=768;r.resolution_y=768;r.resolution_percentage=100
    r.film_transparent=True;r.image_settings.file_format='PNG';r.image_settings.color_mode='RGBA'
    s.view_settings.view_transform='AgX';s.view_settings.look='AgX - Medium High Contrast'
    stagehand(s)

    s.frame_start=1;s.frame_end=501
    for t,name in [(0,'Stand'),(54,'Whistle'),(102,'Step'),(193,'Accelerate'),(200,'Gold'),
        (266,'Tuck'),(337,'Prime'),(375,'Dispatch'),(400,'Moon silver'),(402,'Joy'),(462,'Step test')]:
        s.timeline_markers.new(name,frame=t+1)
    global actor
    for actor in labels:
        refs={}
        case=bpy.data.collections.new(labels[actor]);s.collection.children.link(case)
        for far in (False,True):
            shelf=bpy.data.collections.new(labels[actor]+(' Low' if far else ' High'))
            case.children.link(shelf)
            for j in range(len(joints(actor))):place(j,far,shelf,refs)
            shelf.hide_render=shelf.hide_viewport=far
        case.hide_viewport=case.hide_render=actor!=1
    stage=bpy.data.collections.new('Stage');s.collection.children.link(stage)
    def light(name,p,size,power,rgb,target=(0,0,44)):
        d=bpy.data.lights.new(name,'AREA');d.energy=power;d.color=rgb;d.size=size
        o=bpy.data.objects.new(name,d);stage.objects.link(o);aim(o,p,target)
    light('Softbox',(112,87,146),84,202000,(1,.81,.66))
    light('Bounce',(110,-90,41),83,68000,(.51,.69,1.))
    light('Silver rim',(-92,-94,135),79,287000,(.55,.82,1.))
    light('Furnace',(-77,96,35),36,96900,(1,.45,.23))
    light('Low bounce',(61,-64,0),71,27600,(.78,.89,1.),(0,0,25))
    d=bpy.data.cameras.new('Pet portrait')
    s.camera=bpy.data.objects.new('Service record',d);stage.objects.link(s.camera)
    d.type='ORTHO';d.clip_end=2000
    fit(s,1,*PORTRAITS[1])
    r.filepath='//../Content/Portraits/Pet1.png'

def check(s):
    for c in bpy.data.collections:c.hide_viewport=False
    parts=[ob for ob in s.objects if ob.type=='MESH']
    assert len(parts)==sum(len(joints(a))*2 for a in labels)
    for ob in parts:
        m=ob.data
        p=np.empty((len(m.vertices),3),dtype=np.float32);m.vertices.foreach_get('co',p.ravel())
        t=np.array([f.vertices[:] for f in m.polygons])
        paint=np.array([list(bytes.fromhex(m.materials[f.material_index]['mark']))for f in m.polygons])
        w,c=mesh(tag(ob['actor'],ob['slot'],ob['far']))
        assert np.max(np.abs(p[t]-w))<.00051 and np.array_equal(c,paint),ob.name
    matrices=0;worst=0
    for t in sorted(set(list(range(0,501,5))+[q[0] for q in PORTRAITS.values()]+[q[0] for q in STUDIES])):
        s.frame_set(t+1);bpy.context.view_layer.update()
        for ob in parts:
            j=ob['slot'];a,b=matrix(pose(ob['actor'],t)[3][j])
            v=np.array(ob.matrix_world)
            err=np.max(np.abs(v[:3,3]-a))+np.max(np.abs(v[:3,:3]-b.T))*88
            matrices+=1;worst=max(worst,err)
            assert err<.002,(t,ob.name,err)
    print('PASS mesh, material masks and local pose. Matrices',matrices,'error',worst,'cm')
def render(s,a,shot,path,samples,pct):
    for c in s.collection.children:
        c.hide_viewport=c.hide_render=c.name not in (labels[a],'Stage')
    fit(s,a,*shot)
    s.cycles.samples=samples;s.render.resolution_percentage=pct
    s.render.filepath=str(path)
    bpy.ops.render.render(write_still=True)

def main():
    if '--check' in sys.argv:
        check(bpy.context.scene);return
    if '--existing' not in sys.argv:
        build()
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.context.preferences.filepaths.save_version=0
        create()
        bpy.ops.wm.save_as_mainfile(filepath=str(MASTER),compress=True)
    s=bpy.context.scene
    QA.mkdir(exist_ok=True)
    if '--select' in sys.argv:
        for a,shots in CANDIDATES.items():
            for j,shot in enumerate(shots):render(s,a,shot,QA/('Pose%d_%d.png'%(a,j)),6,52)
    if '--test' in sys.argv:
        for a,shot in PORTRAITS.items():render(s,a,shot,QA/('Pet%d.png'%a),5,55)
    if '--study' in sys.argv:
        for j,shot in enumerate(STUDIES):
            for a in labels:render(s,a,shot,QA/('Pet%d_%d.png'%(a,j)),5,49)
    if '--render' in sys.argv:
        (OUT.parent/'Portraits').mkdir(exist_ok=True)
        for a,shot in PORTRAITS.items():render(s,a,shot,OUT.parent/'Portraits'/('Pet%d.png'%a),28,100)
if __name__=='__main__':main()
