"""Build the editable mechanical choreography, reopen and verify, or render.
Designed for Blender 5.3 in background mode. No external art dependencies.
"""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from MoonsailPoses import *
import bpy
from mathutils import Vector,Matrix
from bpy_extras.object_utils import world_to_camera_view
SAMPLES=range(865)
MASTER=ART/'Moonsail.blend';QA=ART.parent/'QA'
# frame sampled at 50 Hz, camera bearing about the bird, elevation
PORTRAIT=(661,16,5)
STUDIES=[(100,20,4),(147,-25,4),(197,-31,8),(202,29,1),(387,18,8),(421,-48,13),(560,-28,1),(661,16,5)]
def linear(s):return tuple(x/3294.6 if x<=10 else ((x/255+.055)/1.055)**2.4 for x in bytes.fromhex(s))+(1.,)
def rgb(k,t):
    meta,g,pose,ports=poses()[t]
    hot=meta[2]>=0 and (meta[2]==k or (meta[2]>0 and k==meta[2]+2))
    base=linear('ff9f53' if k==0 else 'ff7744')
    if hot:base=linear('ffbd64')
    pearl=linear('fff2cd')
    alpha=min(1,.32+.33*g[k]) if hot else min(.72,.18*g[k])
    return tuple(x+(y-x)*alpha for x,y in zip(base,pearl)),g[k]*(1.14 if hot else .91)+(.73 if hot else 0)
def material(k,j):
    channel=light(j)
    name='Moonsail · '+(k+str(channel) if k=='cue' else k)
    if name in bpy.data.materials:return bpy.data.materials[name]
    d=bpy.data.materials.new(name)
    if not d.node_tree:d.use_nodes=True
    d['mark']=colors()[k]
    color=linear(colors(True)[k])
    metal=k in ('metal','gold','steel','shell')
    d.diffuse_color=color
    d.metallic={'metal':.71,'gold':.74,'shell':.52,'steel':.72,'dark':.52,'ink':.02}.get(k,.24)
    d.roughness={'metal':.35,'gold':.27,'ink':.66,'dark':.52,'linen':.39,'silk':.53,'light':.24}.get(k,.33)
    node=d.node_tree.nodes.get('Principled BSDF')
    for key,val in [('Base Color',color),('Metallic',d.metallic),('Roughness',d.roughness)]:node.inputs[key].default_value=val
    if k in ('cue','lamp'):
        node.inputs['Base Color'].default_value=linear('5e2409' if k=='lamp' else '59220c')
        glow=node.inputs['Emission Color'];gain=node.inputs['Emission Strength']
        glow.default_value=color;gain.default_value=1.71
        if k=='cue':
            for t in SAMPLES:
                c,a=rgb(channel,t)
                glow.default_value=c;gain.default_value=a*1.29
                for row in (glow,gain):row.keyframe_insert(data_path='default_value',frame=t+1)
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
    n=tag(j,far)
    ob=bpy.data.objects.new('%02d • '%j+n,geometry(j,n))
    ob['mesh']=n+'.tri';ob['slot']=j;ob['far']=far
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
        at,rows=matrix(poses()[t][2][j])
        scale=np.linalg.norm(rows,axis=1)
        quat=Matrix((rows/scale[:,None]).T).to_quaternion()
        if previous is not None and previous.dot(quat)<0:quat.negate()
        previous=quat
        ob.location=at;ob.scale=scale;ob.rotation_quaternion=quat
        for attr in ('location','scale','rotation_quaternion'):
            ob.keyframe_insert(data_path=attr,frame=t+1)
    ob.animation_data.action.name='Moonfall • %02d • %s'%(j,joints[j])
def aim(o,p,target):
    o.location=p;o.rotation_euler=(Vector(target)-Vector(p)).to_track_quat('-Z','Y').to_euler()
def fit(s,t,angle,elevation,margin=.885):
    a,b=map(radians,(angle,elevation))
    direction=Vector((cos(a)*cos(b),sin(a)*cos(b),sin(b)))
    q=direction.to_track_quat('Z','Y')
    basis=np.array(q.to_matrix())
    p=np.concatenate([xyz.reshape(-1,3) for _,xyz,_ in fig(t)])@basis
    mid=Vector(basis@((p.min(axis=0)+p.max(axis=0))*.5))
    s.camera.location=mid+direction*1100
    s.camera.rotation_euler=q.to_euler()
    s.camera.data.ortho_scale=float(max(np.ptp(p[:,:2],axis=0)))/margin
    s.frame_set(t+1);bpy.context.view_layer.update()
    uv=[]
    for port in poses()[t][3][:3]:
        k=world_to_camera_view(s,s.camera,Vector(port));uv.append([round(1-k.x,4),round(1-k.y,4)])
    print('Pose',t,'UV core / port / starboard',uv)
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
    s=bpy.context.scene;s.name='Moonsail'
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.world=bpy.data.worlds.new('Lantern sky');s.world.color=(.15,.21,.35)
    r=s.render;r.engine='CYCLES';s.cycles.device='CPU';s.cycles.samples=18
    s.cycles.max_bounces=3;s.cycles.use_denoising=True
    r.threads_mode='FIXED';r.threads=1;r.fps=50
    r.resolution_x=640;r.resolution_y=640;r.resolution_percentage=100
    r.film_transparent=True;r.image_settings.file_format='PNG';r.image_settings.color_mode='RGBA'
    s.view_settings.view_transform='AgX';s.view_settings.look='AgX - Medium High Contrast'
    stagehand(s)
    s.frame_start=1;s.frame_end=865
    for t,state in [(0,'Emergence'),(83,'Cruise'),(99,'Wound'),(121,'Port windup'),(207,'Fan'),
                    (285,'First ribbon'),(309,'Starlight'),(400,'Rain'),(468,'Second ribbon'),
                    (470,'Iris charge'),(576,'Toll'),(613,'Starboard'),(664,'Interrupted'),
                    (764,'Recover'),(775,'Descent'),(863,'Settle')]:
        s.timeline_markers.new(state,frame=t+1)
    refs={}
    for far in (False,True):
        shelf=bpy.data.collections.new('Moonsail'+(' • Far' if far else ' • Near'))
        s.collection.children.link(shelf)
        for j in range(len(joints)):place(j,far,shelf,refs)
        shelf.hide_render=shelf.hide_viewport=far
    def light(name,p,size,power,rgb,target=(0,0,228)):
        d=bpy.data.lights.new(name,'AREA');d.energy=power;d.color=rgb;d.size=size
        o=bpy.data.objects.new(name,d);s.collection.objects.link(o);aim(o,p,target)
    light('Warm key',(505,254,690),366,5300000,(1,.83,.65))
    light('Ice fill',(382,-430,180),253,2100000,(.43,.65,1.))
    light('Moonrim',(-430,-214,533),307,6800000,(.46,.72,1.))
    light('Ember',(-200,420,131),161,2100000,(1,.32,.12))
    light('Deck bounce',(120,-310,20),122,640000,(.33,.63,1.),(-20,0,92))
    light('Aperture bounce',(180,18,152),67,64000,(1,.39,.09))
    d=bpy.data.cameras.new('Portrait')
    s.camera=bpy.data.objects.new('Moonsail • gallery',d);s.collection.objects.link(s.camera)
    d.type='ORTHO';d.clip_end=3000
    fit(s,*PORTRAIT)
    r.filepath='//../Content/Portraits/Moonsail.png'
def check(s):
    for coll in s.collection.children:coll.hide_viewport=False
    parts=[ob for ob in s.objects if ob.type=='MESH']
    assert len(parts)==len(joints)*2
    for ob in parts:
        m=ob.data
        p=np.empty((len(m.vertices),3),dtype=np.float32);m.vertices.foreach_get('co',p.ravel())
        t=np.array([f.vertices[:] for f in m.polygons])
        paint=np.array([list(bytes.fromhex(m.materials[f.material_index]['mark']))for f in m.polygons])
        w,c=mesh(tag(ob['slot'],ob['far']))
        assert np.max(np.abs(p[t]-w))<.00051 and np.array_equal(c,paint),ob.name
    matrices=0;worst=0
    for t in sorted(set(list(range(0,865,4))+marks()+[PORTRAIT[0]])):
        s.frame_set(t+1);bpy.context.view_layer.update()
        for ob in parts:
            j=ob['slot']
            a,b=matrix(poses()[t][2][j])
            v=np.array(ob.matrix_world)
            err=np.max(np.abs(v[:3,3]-a))+np.max(np.abs(v[:3,:3]-b.T))*200.
            matrices+=1;worst=max(err,worst)
            assert err<.002,(t,j,err)
    print('PASS mesh, material masks and local pose. Matrices',matrices,'error',worst,'cm')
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
    if '--study' in sys.argv:
        s.cycles.samples=4;s.render.resolution_percentage=60;QA.mkdir(exist_ok=True)
        for j,framing in enumerate(STUDIES):
            fit(s,*framing);s.render.filepath=str(QA/('Profile%d.png'%j))
            bpy.ops.render.render(write_still=True)
    if '--render' in sys.argv:
        fit(s,*PORTRAIT)
        s.cycles.samples=24;s.render.resolution_percentage=100
        (OUT.parent/'Portraits').mkdir(exist_ok=True)
        s.render.filepath=str(OUT.parent/'Portraits'/'Moonsail.png')
        bpy.ops.render.render(write_still=True)
if __name__=='__main__':main()
