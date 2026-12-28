"""Reconstruct editable Crown scenes, verify saved playback, optionally render CPU studies."""
import sys,bpy,math
from pathlib import Path
from mathutils import Vector
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from CrownFit import *
target=HERE/'Crown.blend'
def surface(i,tag):
    k=scene[i]+' | '+tag
    if k in bpy.data.materials:return bpy.data.materials[k]
    mat=bpy.data.materials.new(k)
    c=colors(i)
    mat['export_color']=c[tag]
    raw=bytes.fromhex(c['sky'] if tag=='signal' else c[tag])
    rgba=tuple((a/255)**2.2 for a in raw)+(1.,)
    mat.diffuse_color=rgba
    if not mat.node_tree:mat.use_nodes=True
    b=mat.node_tree.nodes.get('Principled BSDF')
    b.inputs['Base Color'].default_value=rgba
    b.inputs['Metallic'].default_value=.81 if tag in ('metal','bright') else .29
    b.inputs['Roughness'].default_value=.31
    if tag in ('sky','mint','signal'):
        b.inputs['Emission Color'].default_value=rgba
        b.inputs['Emission Strength'].default_value=2.35
    elif tag in ('body','ivory'):
        b.inputs['Coat Weight'].default_value=.64
    return mat
def assemble(s,k,p=(0,0,0)):
    vertices=[];tri=[];slots=[];idx=[];groups={}
    for lab,m,v,faces in models[k]:
        if m not in slots:slots.append(m)
        off=len(vertices);vertices+=v
        groups.setdefault(lab,[]).extend(range(off,len(vertices)))
        for f in faces:
            for j in range(1,len(f)-1):tri.append((off+f[0],off+f[j],off+f[j+1]));idx.append(slots.index(m))
    mesh=bpy.data.meshes.new(k);mesh.from_pydata(vertices,[],tri)
    assert not mesh.validate()
    for slot in slots:mesh.materials.append(surface(themeof(k),slot))
    mesh.polygons.foreach_set('material_index',idx);mesh.update()
    ob=bpy.data.objects.new(k,mesh)
    ob['source']=k
    for name,ix in groups.items():ob.vertex_groups.new(name=name).add(ix,1,'REPLACE')
    s.collection.objects.link(ob);ob.location=p
    return ob
def pose(o,f,p,r,scale):
    o.location=p;o.rotation_euler=tuple(map(radians,(-r[2],-r[0],r[1])))
    o.scale=scale
    for k in ('location','rotation_euler','scale'):o.keyframe_insert(data_path=k,frame=f+1)
def stage(s,c,eye,size):
    s.render.engine='CYCLES';s.cycles.device='CPU';s.cycles.samples=9;s.cycles.use_denoising=True
    s.render.threads_mode='FIXED';s.render.threads=1;s.render.fps=60
    s.render.resolution_x=740;s.render.resolution_y=478;s.render.resolution_percentage=100
    s.render.film_transparent=True;s.render.image_settings.color_mode='RGBA'
    s.world=bpy.data.worlds.new('Abyss');s.world.color=(.15,.26,.43)
    s.view_settings.view_transform='AgX';s.view_settings.look='AgX - Medium High Contrast'
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    camera=bpy.data.cameras.new('Study')
    cam=bpy.data.objects.new('Study',camera);s.collection.objects.link(cam)
    cam.location=Vector(c)+Vector(eye);cam.rotation_euler=(-Vector(eye)).to_track_quat('-Z','Y').to_euler()
    camera.type='ORTHO';camera.ortho_scale=size;camera.clip_end=5000;s.camera=cam
    for label,p,r,power,color in [('Aurora',(.67,-.89,.62),.76,7,(1,.84,.65)),('Lunar',(.37,.61,.53),.66,5,(.36,.45,1)),('Edge',(-.45,.24,.44),.45,5,(.25,1,.79)),('Flare',(-.47,-.34,.24),.38,3,(1,.55,.29))]:
        l=bpy.data.lights.new(label,'AREA');l.energy=size*size*power;l.color=color;l.size=size*r
        ob=bpy.data.objects.new(label,l);s.collection.objects.link(ob)
        ob.location=Vector(c)+Vector(p)*size;ob.rotation_euler=(-Vector(p)).to_track_quat('-Z','Y').to_euler()
def smooth(a,b,t):
    u=min(1,max(0,(t-a)/(b-a)))
    return u*u*(3-2*u)
def create():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    s=bpy.context.scene;s.name='Undertide'
    crest=[assemble(s,'wavecrest')for i in range(4)]
    pillar=assemble(s,'tide_spire')
    stage(s,(45,0,88),(1405,-740,430),742)
    for f in range(91):
        t=f/60
        for k,o in enumerate(crest):
            h=(.95+.14*sin(t*12+2*k))*smooth(0,.19,t)*(1-smooth(1.18,1.48,t))
            pose(o,f,(210*t-122,(k-1.5)*161,0),(0,0,0),(1,1,max(.001,h)))
        lift=smooth(.52,.98,t)*(1-smooth(1.32,1.5,t))
        pose(pillar,f,(111,0,0),(0,106*t,0),(max(.001,lift),)*3)
    s.frame_end=90;s.frame_set(63)
    s=bpy.data.scenes.new('Moon Gate')
    ring=assemble(s,'moon_blade');core=assemble(s,'moon_pearl')
    stage(s,(0,0,0),(66,-33,121),94)
    for f in range(91):
        t=f/60
        pose(ring,f,(0,0,0),(13*sin(t*6),t*280,32+35*smooth(.9,1.4,t)),(1,)*3)
        pose(core,f,(0,0,0),(t*280,0,41),(.86+.09*sin(t*17),)*3)
    s.frame_end=90;s.frame_set(21)
    for i in range(2):
        s=bpy.data.scenes.new(scene[i]+' | Palm')
        stage(s,(50,-16,6),(-90,-32,15),27)
        objects=[assemble(s,palmname(i+4,k))for k in range(2)]
        for f in range(49):
            for k,o in enumerate(objects):
                v=samples[i+4,k,1,f,94]
                pose(o,f,v[:3],v[3:6],(v[6],)*3)
        s.render.fps=120;s.frame_end=49;s.frame_set(20)
    s=bpy.data.scenes.new('Focus mounts')
    stage(s,(-9,2.7,7.5),(5,17,41),17)
    for i in range(2):assemble(s,'focus'+str(5+i),(8*i-4,0,0))
    for a in bpy.context.screen.areas:
        if a.type=='VIEW_3D':
            a.spaces.active.region_3d.view_perspective='CAMERA'
            a.spaces.active.shading.color_type='MATERIAL'
            a.spaces.active.overlay.show_overlays=False
            a.spaces.active.clip_end=5000
    bpy.ops.wm.save_as_mainfile(filepath=str(target),compress=True)
def check():
    bpy.ops.wm.open_mainfile(filepath=str(target))
    assert {o['source']for o in bpy.data.objects if 'source'in o}==set(models)
    for o in bpy.data.objects:
        if 'source'not in o:continue
        for f,(m,a,b,c)in zip(o.data.polygons,tris(models[o['source']]),strict=True):
            assert o.data.materials[f.material_index]['export_color']==colors(themeof(o['source']))[m]
            for v,p in zip(f.vertices,[a,c,b]):assert (o.data.vertices[v].co-Vector(p)).length<.0001
    err=0
    for i in range(2):
        s=bpy.data.scenes[scene[i]+' | Palm'];bpy.context.window.scene=s
        for f in range(49):
            s.frame_set(f+1)
            for k in range(2):
                n=palmname(i+4,k)
                v=samples[i+4,k,1,f,94];p=(1,3,2)
                q=next(L.world([((0,0,0),p,p,p)],v[:3],v[3:6],(v[6],)*3))[1]
                err=max(err,(bpy.data.objects[n].matrix_world@Vector(p)-Vector(q)).length)
        s.frame_set(20)
    print('Pose agreement',err)
    assert err<.0001
def render():
    for i,k in enumerate([*scene,scene[0]+' | Palm',scene[1]+' | Palm','Focus mounts']):
        if '--focus' in sys.argv and i!=4:continue
        s=bpy.data.scenes[k];bpy.context.window.scene=s
        s.render.filepath=str(HERE/('CrownStudy'+str(i)+'.png'))
        bpy.ops.render.render(write_still=True,scene=s.name)
build();create();check()
if '--render' in sys.argv:render()

