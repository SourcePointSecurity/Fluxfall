"""Editable Blender 5.3 scene, game coordinate frames, modular relief and layout previews."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
import bpy
from mathutils import Vector
from Galleria import *
import GalleriaContact
import GalleriaLocker
import Galleria as g
from GalleriaLayout import layout,types,size
import math
blend=HERE/'Galleria.blend'
folder={}
def material(i,tag):
    name=(titles[i])+' / '+tag.title()
    existing=bpy.data.materials.get(name)
    if existing:return existing
    mat=bpy.data.materials.new(name)
    raw=bytes.fromhex(colors(i)[tag])
    mat['export_rgb']=list(raw)
    preview=bytes.fromhex(colors(i,True)[tag])
    color=tuple(q/3294.6 if q<=10 else ((q/255+.055)/1.055)**2.4 for q in preview)+(1,)
    mat.diffuse_color=color
    mat.metallic=.81 if tag in ('metal','glint') else .31 if tag in ('ink','deep') else .18
    mat.roughness=.31 if tag=='edge' else .4 if tag in ('metal','glint') else .53
    if not mat.node_tree:mat.use_nodes=True
    shader=mat.node_tree.nodes.get('Principled BSDF')
    shader.inputs['Base Color'].default_value=color
    shader.inputs['Metallic'].default_value=mat.metallic
    shader.inputs['Roughness'].default_value=mat.roughness
    if tag in ('lit','key'):
        shader.inputs['Emission Color'].default_value=color
        shader.inputs['Emission Strength'].default_value=2.65
    return mat
def mount(name,prims):
    index=themeof(name)
    keys=[tag for tag in tags if any(p[1]==tag for p in prims)]
    xyz=[];polygons=[];ids=[];labels={}
    for label,m,verts,faces in prims:
        start=len(xyz)
        xyz+=verts
        labels.setdefault(label,[]).extend(range(start,len(xyz)))
        for f in faces:
            for j in range(1,len(f)-1):
                polygons.append((start+f[0],start+f[j],start+f[j+1]));ids.append(keys.index(m))
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(xyz,[],polygons)
    assert not mesh.validate(verbose=True),name
    for tag in keys:mesh.materials.append(material(index,tag))
    mesh.polygons.foreach_set('material_index',ids)
    mesh.update()
    ob=bpy.data.objects.new(name,mesh)
    for label,vs in labels.items():ob.vertex_groups.new(name=label).add(vs,1.,'REPLACE')
    ob['runtime']=name+'.tri'

    folder[index].objects.link(ob)
    typ=types.index(name.split('_')[-1])
    ob['wall_size_cm']=size[typ]
    ob.location=(0.,(index-1.5)*1700+(0,0,366,-408,0,-670,0)[typ],(200,615,200,243,-142,292,10)[typ])
    return ob
def new(scene,name,data=None):
    o=bpy.data.objects.new(name,data);scene.collection.objects.link(o);return o
def aim(ob,p,q):
    ob.location=p;ob.rotation_euler=(Vector(q)-Vector(p)).to_track_quat('-Z','Y').to_euler()
def shoot(scene):
    scene.render.engine='CYCLES';scene.cycles.samples=4;scene.cycles.use_denoising=True;scene.cycles.max_bounces=3
    scene.render.threads_mode='FIXED';scene.render.threads=1
    scene.render.resolution_x=768;scene.render.resolution_y=432;scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='PNG';scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.world=bpy.data.worlds.new('Ambient');scene.world.color=(.49,.63,.83)
    if not scene.world.node_tree:scene.world.use_nodes=True
    back=scene.world.node_tree.nodes.get('Background');back.inputs[0].default_value=(.28,.44,.65,1);back.inputs[1].default_value=.61
    scene.view_settings.exposure=.87
    scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=.01
def camera(scene,p,t,fov=69):
    data=bpy.data.cameras.new(scene.name)
    ob=new(scene,'Observer',data);data.angle=radians(fov)
    data.clip_end=25000;data.clip_start=1;scene.camera=ob;aim(ob,p,t)
    return ob
def lamps(scene,p,t,energy,width,c):
    sun=bpy.data.lights.new('Sidelight','AREA')
    sun.energy=energy;sun.shape='DISK';sun.size=width;sun.color=c
    aim(new(scene,'Area',sun),p,t)
def demo(i):
    scene=bpy.data.scenes.new(titles[i]);shoot(scene)
    # The samples stage individual wall modules at actual small building scale.
    # Source castings carry Blender outward winding; study geometry reproduces runtime shallow relief.
    H=[527,471,436,471][i]
    part('shell')
    box('deep',0,0,-12,4620,3210,24)
    box('ink',0,0,H+25,1422,1296,50)
    box('deep',0,0,H+59,1450,1303,19)
    box('ink',0,0,1,1410,1230,2)
    box('clay',0,0,2,1410,387,1)
    box('deep',-648,0,151+H*.5,47,420,H-302)
    box('key',-611,0,322,24,407,18)
    box('paint',-1712,0,253,101,2600,506)
    for j in range(-5,6):
        box('metal',-1651,j*234,220,31,24,401)
        box('deep',-1653,j*234+113,212,22,182,161)
        box('lit',-1638,j*234+113,271,11,124,8)
    for s in sides:
        box('deep',-648,s*404,H*.5,47,388,H)
        box('lit',-614,223*s,180,12,14,195)
        box('lit',0,s*172,2.65,1401,6,.58)
    for s in sides:
        box('paint',648,s*404,H/2,47,388,H)
        box('deep',676,s*226,157,26,36,314)
        box('lit',691,s*226,180,6,14,201)
        box('deep',0,s*574,H/2,1251,48,H)
        box('paint',669,s*588,H/2,28,39,H)
        box('metal',613,s*456,51,20,257,102)
        box('metal',0,s*281,2.2,1840,11,1)
        box('deep',0,s*291,H-12,685,48,23)
        box('lit',0,s*291,H-26,611,24,7)
    box('paint',648,0,151+H*.5,47,420,H-302)
    box('ink',701,0,326,178,601,41)
    box('lit',738,0,302,56,389,8)
    box('deep',677,0,384,12,498,72)
    box('deep',617,0,349,14,427,84)
    box('lit',608,0,337,8,237,11)
    box('deep',421,472,93,314,158,186)
    for t in [318,417,516]:
        box('paint',t,389,93,87,13,173)
        box('ink',t,378,112,41,9,9)
    def mesh(k,rows):
        m=bpy.data.meshes.new(k)
        xyz=[];polys=[];idx=[]
        for tag,a,b,d in rows:
            n=len(xyz);xyz.extend((a,d,b));polys.append((n,n+1,n+2));idx.append(tags.index(tag))
        m.from_pydata(xyz,[],polys)
        for tag in tags:m.materials.append(material(i,tag))
        m.polygons.foreach_set('material_index',idx);m.update()
        return new(scene,k,m)
    mesh('Wall samples',tris(models.pop('shell')))
    for s in layout('Studio'):
        if s.x<0:continue
        key=filename(i,types[s.unit])
        ob=mesh('Fit / '+types[s.unit],relief(models[key]))
        w,h=size[s.unit];ob.scale=(s.d,s.w/w,s.h/h)
        ob.location=(s.x,s.y,s.z+(H if s.roof else 0))
        ob.rotation_euler=(0,0,s.face*pi/2)
    # Framed identification strips mimic the existing runtime text placement.
    font=bpy.data.curves.new('Directory','FONT')
    font.body=('CONTROL','REPAIR','MEDICAL','STORES')[i]+'   0'+str(i+1)
    font.align_x='CENTER';font.align_y='CENTER';font.size=48;font.extrude=.12
    font.materials.append(material(i,'key'))
    ob=new(scene,'Sign',font);ob.location=(686,0,384);ob.rotation_euler=(pi/2,0,pi/2)
    lamps(scene,(1171,-930,1160),(515,22,115),6930000,820,(1,.82,.67))
    lamps(scene,(1519,450,227),(602,132,236),2120000,552,(.47,.67,1))
    lamps(scene,(-69,-123,367),(533,-357,146),2080000,371,(.81,.87,1))
    scene.frame_start=1;scene.frame_end=120;scene.render.fps=24
    lamps(scene,(-98,293,314),(-521,-141,61),1270000,232,(1,.77,.51))
    eye=camera(scene,(1700,-201,166),(671,0,251))
    for f,p,t,a in [(1,(1738,-246,164),(669,0,262),73),(54,(942,0,161),(320,-1,182),83),
            (79,(309,-4,169),(62,-454,201),83),(106,(106,-137,161),(599,-301,205),79),
            (120,(159,-160,161),(615,-357,211),72)]:
        aim(eye,p,t);eye.data.angle=radians(a)
        eye.keyframe_insert(data_path='location',frame=f);eye.keyframe_insert(data_path='rotation_euler',frame=f)
        eye.data.keyframe_insert(data_path='lens',frame=f)
    for f,n in [(1,'Threshold'),(54,'Entry'),(79,'Turn'),(120,'Directory')]:scene.timeline_markers.new(n,frame=f)
    scene.frame_set(1)
def locker():
    s=bpy.data.scenes.new('Dual display');shoot(s)
    keys=list(GalleriaLocker.palette)
    v=[];polys=[];mats=[];tags={}
    items=GalleriaLocker.make()
    groups=sorted(GalleriaContact.groups(items),key=len,reverse=True)
    assert len(groups)==1,[(len(q),q[0][0],q[0][1],q[0][2][0])for q in groups[1:]]
    for label,tag,points,faces in items:
        start=len(v);v.extend(points)
        tags.setdefault(label,[]).extend(range(start,len(v)))
        for f in faces:polys.append(tuple(k+start for k in f));mats.append(keys.index(tag))
    models.pop('gall_locker')
    mesh=bpy.data.meshes.new('gall_locker');mesh.from_pydata(v,[],polys);mesh.update()
    for tag in keys:
        c=bytes.fromhex(GalleriaLocker.palette[tag])
        mat=bpy.data.materials.new('Locker / '+tag)
        if not mat.node_tree:mat.use_nodes=True
        color=tuple(k/3294.6 if k<=10 else ((k/255+.055)/1.055)**2.4 for k in c)+(1.,)
        mat['export_rgb']=list(c)
        mat.diffuse_color=color
        node=mat.node_tree.nodes.get('Principled BSDF');node.inputs['Base Color'].default_value=color
        node.inputs['Metallic'].default_value=.56
        if tag in ['mint','glow']:
            node.inputs['Emission Color'].default_value=color
            node.inputs['Emission Strength'].default_value=2.14
        mesh.materials.append(mat)
    mesh.polygons.foreach_set('material_index',mats)
    body=new(s,'gall_locker',mesh)
    for tag,ids in tags.items():body.vertex_groups.new(name=tag).add(ids,1.,'REPLACE')
    for sign,label in [(-1,'Tune'),(1,'Find')]:
        p=new(s,label);p.location=(0,59*sign,114);p.empty_display_size=12
    camera(s,(260,59,194),(0,0,52),56)
    lamps(s,(137,-207,271),(8,0,44),147000,172,(.68,.81,1))
    lamps(s,(144,132,164),(8,0,44),98500,95,(1,.83,.65))
def produce():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.edit.use_global_undo=False
    s=bpy.context.scene;s.name='01 / Workshop';s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    for i in range(4):
        folder[i]=bpy.data.collections.new(titles[i]);s.collection.children.link(folder[i])
    for n,p in models.items():mount(n,p)
    cam=camera(s,(6500,0,295),(0,0,295));cam.data.type='ORTHO';cam.data.ortho_scale=6750
    for i in range(4):demo(i)
    locker()
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            sp=area.spaces.active
            sp.region_3d.view_perspective='CAMERA'
            sp.shading.color_type='MATERIAL';sp.overlay.show_overlays=False;sp.clip_end=25000
    bpy.ops.wm.save_as_mainfile(filepath=str(blend),compress=True)
def validate():
    bpy.ops.wm.open_mainfile(filepath=str(blend))
    count=0
    for n,parts in models.items():
        ob=bpy.data.objects[n]
        assert ob['runtime']==n+'.tri'
        m=ob.data
        assert len(m.polygons)==len(list(tris(parts)))
        for face,(tag,a,b,c) in zip(m.polygons,tris(parts)):
            assert bytes(list(m.materials[face.material_index]['export_rgb'])).hex()==colors(themeof(n))[tag]
            for idx,p in zip(face.vertices,(a,c,b)):
                assert math.dist(m.vertices[idx].co,p)<.001
            count+=1
    print('Galleria verified',len(models),'modules',count,'faces',len(bpy.data.scenes),'scenes',flush=True)
def render():
    s=bpy.data.scenes['Dual display'];s.render.filepath=str(HERE/'GalleriaLocker.png');bpy.ops.render.render(write_still=True,scene=s.name)
    for i,n in enumerate(names):
        s=bpy.data.scenes[titles[i]];bpy.context.window.scene=s
        for f,role in [(1,'Street'),(120,'Room')]:
            s.frame_set(f)
            s.render.filepath=str(HERE/('Galleria'+n.title()+role+'.png'))
            bpy.ops.render.render(write_still=True,scene=s.name)
if __name__=='__main__':
    GalleriaContact.check(True);build()
    if '--verify' not in sys.argv:produce()
    validate()
    if '--render' in sys.argv:render()

