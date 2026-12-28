"""Build or reopen three pose studies of the native Expedition cast.
Blender 5.3. No add-ons or external illustrations. Run after SpellhandTiming.cmd.
"""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from SpellhandPose import *
import bpy
from mathutils import Vector,Matrix
blend=HERE/'Spellhand.blend'
SCHOOLS=[1,0,3]
tit=['Copper split breech','Porcelain calyx','Iolite fork']
def sample(s,t):
    return native()[s,SCHOOLS[s],0,0,94,t]
def objects(v):
    yield from figures(v,focus=int(v[1])+1)
def mat(s,rgb):
    r,g,b=map(int,rgb)
    glow=r==255
    if glow:r,g,b=tint(SCHOOLS[s])
    metal=(r,g,b) in [(232,155,71),(194,131,255),(26,37,55),(22,55,70),(50,30,80)]
    key1=f'{r:02x}{g:02x}{b:02x}'+(' Signal' if glow else ' Finish')
    if key1 in bpy.data.materials:return bpy.data.materials[key1]
    m=bpy.data.materials.new(key1);m.use_nodes=True
    c=tuple((i/255.)**2.2 for i in (r,g,b))+(1.,)
    p=m.node_tree.nodes.get('Principled BSDF').inputs
    m.diffuse_color=p['Base Color'].default_value=c
    p['Metallic'].default_value=.51 if metal else .22
    p['Roughness'].default_value=.31 if metal else .45
    if glow:
        p['Emission Color'].default_value=c
        p['Emission Strength'].default_value=1.84
    return m
def editable(s,n):
    m=bpy.data.meshes.new(n)
    points=[];faces=[];material=[];groups=[]
    lut={}
    def addmat(c):
        c=tuple(c)
        if c not in lut:
            lut[c]=len(lut)
            m.materials.append(mat(s,c))
        return lut[c]
    if n in shapes:
        for label,k,v,fs in shapes[n]:
            a=len(points);points+=v
            faces.extend(tuple(i+a for i in f) for f in fs)
            groups.append((label,list(range(a,a+len(v)))))
            material.extend([addmat(color(s,k))]*len(fs))
    else:
        q,c=mesh(n)
        points,inv=np.unique(q.reshape(-1,3),axis=0,return_inverse=True)
        points=points.tolist();faces=inv.reshape(-1,3).tolist()
        material=[addmat(rgb)for rgb in c]
    m.from_pydata(points,[],faces)
    m.polygons.foreach_set('material_index',np.asarray(material,dtype='int32'))
    m.update()
    o=bpy.data.objects.new(n,m);o.rotation_mode='QUATERNION'
    for label,group in groups:o.vertex_groups.new(name=label).add(group,1.,'REPLACE')
    return o
def air(s):return np.array([0.,130*s,0.])
def opt(sc,s,group):
    origin=Vector(air(s))
    target=origin+Vector((34,-11,.65))
    c=bpy.data.cameras.new(tit[s]);o=bpy.data.objects.new('Study '+str(s),c)
    group.objects.link(o)
    o.location=origin+Vector((.1,2.3,3.6));o.rotation_euler=(target-o.location).to_track_quat('-Z','Y').to_euler()
    c.lens=47;c.clip_start=.15;c.clip_end=112
    for a,pos,power,size,col in [
        ('Skylight',(-14,-18,27),17400,23,(.81,.88,1)),
        ('Warm rim',(13,6,11),14400,14,(1,.74,.51)),
        ('Edge',(11,-4,-6),6200,9,(.33,.64,1.)),
        ('Bounce',(-12,24,0),4900,13,(.84,.89,1.))]:
        d=bpy.data.lights.new(a,type='AREA');d.energy=power;d.size=size;d.color=col
        obj=bpy.data.objects.new(a,d);group.objects.link(obj);obj.location=target+Vector(pos)
        obj.rotation_euler=(target-obj.location).to_track_quat('-Z','Y').to_euler()
def assemble():
    build()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc=bpy.context.scene
    sc.render.engine='CYCLES';sc.cycles.device='CPU';sc.cycles.samples=9
    sc.cycles.use_denoising=True;sc.cycles.max_bounces=3
    sc.render.threads_mode='FIXED';sc.render.threads=1
    sc.render.resolution_x=856;sc.render.resolution_y=576;sc.render.resolution_percentage=100
    sc.render.image_settings.file_format='PNG';sc.render.image_settings.color_mode='RGB'
    sc.world=bpy.data.worlds.new('Harbor blue');sc.world.use_nodes=True
    sc.world.node_tree.nodes.get('Background').inputs[0].default_value=(.007,.021,.049,1)
    sc.view_settings.view_transform='AgX'
    # Each frame represents 5ms of the original solve, slowed for review.
    sc.frame_start=20;sc.frame_end=47;sc.render.fps=24
    for s in range(3):
        group=bpy.data.collections.new(tit[s]);sc.collection.children.link(group)
        lookup={}
        for t in range(20,48):
            for i,(n,(at,m)) in enumerate(objects(sample(s,t))):
                if i not in lookup:
                    obj=editable(s,n);group.objects.link(obj)
                    obj['sample_index']=i;obj['style']=s;obj['export']=n;lookup[i]=obj
                obj=lookup[i]
                obj.location=at+air(s)
                obj.scale=np.linalg.norm(m,axis=1)
                q=Matrix((m/np.array(obj.scale)[:,None]).T).to_quaternion()
                if t>20:q.make_compatible(obj.rotation_quaternion)
                obj.rotation_quaternion=q
                for prop in ['location','scale','rotation_quaternion']:obj.keyframe_insert(prop,frame=t)
        opt(sc,s,group)
    for name,frame in [('Gather',23),('Ready',28),('Release',36),('Return',44)]:
        sc.timeline_markers.new(name,frame=frame)
    sc.camera=bpy.data.objects['Study 0'];sc.frame_set(36)
    sc.render.filepath='//SpellhandFrame.png'
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(blend),compress=True)
def verify(render):
    bpy.ops.wm.open_mainfile(filepath=str(blend))
    sc=bpy.context.scene
    count=0
    for t in range(20,48):
        sc.frame_set(t)
        q=[list(objects(sample(s,t)))for s in range(3)]
        for o in sc.objects:
            if 'sample_index' not in o:continue
            s=o['style']
            n,(a,m)=q[s][o['sample_index']]
            assert n==o['export'] and np.allclose(o.matrix_world.translation,a+air(s),atol=.00004)
            assert np.allclose(np.array(o.matrix_world.to_3x3()).T,m,atol=.00004),(n,s,t)
            count+=1
    print('PASS',count,'reopened transformations',flush=True)
    if render:
        for s in range(3):
            sc.camera=bpy.data.objects['Study '+str(s)]
            sc.frame_set(36)
            sc.render.filepath=str(HERE/('Spellhand'+str(s)+'.png'))
            bpy.ops.render.render(write_still=True)
if __name__=='__main__':
    if '--reuse' not in sys.argv:assemble()
    verify('--render' in sys.argv)
