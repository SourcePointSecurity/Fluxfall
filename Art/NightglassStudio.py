from pathlib import Path
import bpy,sys,math
from mathutils import Vector
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from NightglassPose import *
import NightglassCheck
blend=HERE/'Nightglass.blend'
def mat(i,key):
    label=NAMES[i]+' / '+key.title()
    if label in bpy.data.materials:return bpy.data.materials[label]
    m=bpy.data.materials.new(label)
    raw=list(bytes.fromhex(colors(i)[key]))
    m['rgb']=raw
    c=tuple((v/255)**2.2 for v in raw)+(1,)
    m.diffuse_color=c
    if not m.node_tree:m.use_nodes=True
    tree=m.node_tree
    bs=tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=c
    metal=key in ('gold','steel','iron')
    glass=key in ('paint','white')
    glow=key in ('arc','flame')
    soft=key in ('ink','dark')
    m.metallic=.82 if metal else .21 if glass else .05 if soft else .36
    m.roughness=.22 if glass else .36 if metal else .61 if soft else .34
    bs.inputs['Metallic'].default_value=m.metallic
    bs.inputs['Roughness'].default_value=m.roughness
    if not soft:
        bs.inputs['Coat Weight'].default_value=.81 if glass else .22
        bs.inputs['Coat Roughness'].default_value=.16 if glass else .31
    if glow:
        bs.inputs['Emission Color'].default_value=c
        bs.inputs['Emission Strength'].default_value=2.6 if key in ('flame',) else 1.34
    if not soft and not glow:
        edge=tree.nodes.new('ShaderNodeBevel')
        edge.location=(-325,-134);edge.samples=3
        edge.inputs['Radius'].default_value=.048 if glass else .086 if metal else .058
        tree.links.new(edge.outputs['Normal'],bs.inputs['Normal'])
    return m
def partmesh(i,key,parent,col,items):
    verts=[];faces=[];groups={};slots=[];ids=[]
    for label,m,pts,polys in items:
        v=len(verts);verts+=pts
        groups.setdefault(label,[]).extend(range(v,len(verts)))
        if m not in slots:slots.append(m)
        for f in polys:
            for k in range(1,len(f)-1):
                faces.append((v+f[0],v+f[k],v+f[k+1]))
                ids.append(slots.index(m))
    g=bpy.data.meshes.new(key)
    g.from_pydata(verts,[],faces)
    assert not g.validate(),key
    for tag in slots:g.materials.append(mat(i,tag))
    g.polygons.foreach_set('material_index',ids);g.update()
    o=bpy.data.objects.new(key,g)
    col.objects.link(o)
    for label,indices in groups.items():o.vertex_groups.new(name=label).add(indices,1,'REPLACE')
    o.parent=parent
    o['source']=key+'.tri'
    return o

def aim(o,p,t):
    o.location=p
    o.rotation_euler=(Vector(t)-Vector(p)).to_track_quat('-Z','Y').to_euler()
def render_settings(s,c):
    s.unit_settings.system='METRIC'
    s.unit_settings.scale_length=1
    s.frame_start=1;s.frame_end=1441;s.render.fps=24
    s.render.engine='CYCLES'
    s.render.threads_mode='FIXED';s.render.threads=2
    s.cycles.device='CPU';s.cycles.samples=10;s.cycles.max_bounces=3;s.cycles.seed=122
    s.cycles.use_denoising=True
    s.render.resolution_x=1060;s.render.resolution_y=710
    s.render.resolution_percentage=100
    s.render.image_settings.file_format='PNG';s.render.image_settings.color_mode='RGBA'
    s.render.film_transparent=True
    s.view_settings.view_transform='AgX'
    s.view_settings.look='AgX - Medium High Contrast'
    s.world=bpy.data.worlds.new(NAMES[c]+' air')
    s.world.color=[(.19,.23,.31),(.26,.15,.11),(.28,.34,.45),(.105,.071,.16)][c]
    s.render.filepath='//Nightglass'+NAMES[c]+'.png'
def cameras(s,c,col):
    p=data()[c,0,0,8][0][:3]
    for name,lens,at in [('Study',62,(0,0,1.66)),('94 degree FOV',36/(2*math.tan(radians(47))),(0,0,1.66))]:
        cam=bpy.data.cameras.new(NAMES[c]+' '+name)
        cam.lens=lens;cam.clip_end=1450;cam.clip_start=.1;cam.sensor_fit='HORIZONTAL'
        ob=bpy.data.objects.new(cam.name,cam)
        col.objects.link(ob)
        aim(ob,at,p if lens>40 else (100,0,12.33))
        if lens>40:s.camera=ob
    warm=[(1,.79,.57),(1,.45,.16),(.96,.83,.72),(.87,.52,1)][c]
    for k,r,color,dim,energy in [
            ('Sun',(-91,-94,87),warm,94,563000),
            ('Atmosphere',(-49,113,-23),(.56,.75,1),88,330000),
            ('Rim',(77,40,87),(.33,.77,1),61,730000),
            ('Bounce',(-41,-70,-46),(.81,.48,.24),58,127000)]:
        lamp=bpy.data.lights.new(NAMES[c]+' '+k,'AREA')
        lamp.color=color;lamp.energy=energy;lamp.shape='DISK';lamp.size=dim
        obj=bpy.data.objects.new(lamp.name,lamp)
        col.objects.link(obj)
        aim(obj,add(p,r),p)
def stage():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    build();write()
    first=bpy.context.scene
    for c,n in enumerate(NAMES):
        s=bpy.data.scenes.new(n) if c else first
        s.name=n
        bpy.context.window.scene=s
        render_settings(s,c)
        rig=bpy.data.collections.new(n+' • 3 depth layers');s.collection.children.link(rig)
        studio=bpy.data.collections.new(n+' • studio');s.collection.children.link(studio)
        for i in range(4):
            key=asset(c,i)
            obj=partmesh(c,key,None,rig,models[key])
            if i==3:continue
            for k in range(121):
                x,y,z,yaw,roll=data()[c,0,0,k][i]
                obj.location=x,y,z
                obj.rotation_euler=(-roll,0,yaw)
                obj.keyframe_insert('location',frame=1+12*k)
                obj.keyframe_insert('rotation_euler',frame=1+12*k)
        cameras(s,c,studio)
        for t in (0,15,30,45,60):s.timeline_markers.new(str(t)+' s',frame=t*24+1)
        s.frame_set(97)
    bpy.context.window.scene=first
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            v=area.spaces.active;v.clip_end=2000.;v.clip_start=.1
            v.region_3d.view_perspective='CAMERA'
            v.overlay.show_overlays=False;v.shading.color_type='MATERIAL'
    bpy.ops.wm.save_as_mainfile(filepath=str(blend),compress=True)
def verify():
    seen=total=keys=0;peak=0
    for c,n in enumerate(NAMES):
        s=bpy.data.scenes[n];bpy.context.window.scene=s
        assert sum(o.type=='MESH' for o in s.objects)==4
        for i in range(4):
            name=asset(c,i)
            ob=s.objects[name];g=ob.data
            rows=(OUT/(name+'.tri')).read_text().splitlines()
            assert len(rows)==len(g.polygons)
            for f,row in zip(g.polygons,rows):
                v=row.split()
                assert list(g.materials[f.material_index]['rgb'])==list(map(int,v[:3]))
                a,b,d=f.vertices
                coords=[q*100 for k in (a,d,b) for q in g.vertices[k].co]
                err=max(abs(x-float(y)) for x,y in zip(coords,v[3:]))
                peak=max(peak,err)
                assert err<.004,(name,err)
            total+=len(rows);seen+=1
        for k in range(121):
            s.frame_set(k*12+1)
            for i in range(3):
                x,y,z,a,r=data()[c,0,0,k][i]
                obj=s.objects[asset(c,i)]
                assert (obj.location-Vector((x,y,z))).length<.00006
                assert abs(obj.rotation_euler.z-a)<.000002 and abs(obj.rotation_euler.x+r)<.000002
                keys+=1
    print('Reimported',seen,'meshes',total,'triangles',keys,'poses, peak error',peak,'cm')
if __name__=='__main__':
    if '--verify' in sys.argv or '--render' in sys.argv:
        bpy.ops.wm.open_mainfile(filepath=str(blend))
        if '--verify' in sys.argv:verify()
        if '--render' in sys.argv:
            for c,n in enumerate(NAMES):
                s=bpy.data.scenes[n]
                bpy.context.window.scene=s
                for i in (2,3):s.objects[asset(c,i)].hide_render=True
                s.render.filepath=str(HERE/('Nightglass'+n+'.png'))
                bpy.ops.render.render(scene=n,write_still=True)
    else:stage()
