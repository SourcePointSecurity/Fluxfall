"""Blender stage for both Regalia assemblies. Independently inspectable rounds and handoff sockets."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy
from mathutils import Vector
from Regalia import *
from collections import Counter
MAT={}
MODELS=('shiver','diadem')
HANDS=[('vertical',(16.43,-6.16,-7.91),(-2.,0.,0.)),('pair',(-5.88,-7.18,-7.93),ZERO)]
LOAD=[(6.29,-5.88,-11.21),(-4.8,-5.8,-15.31)]
TIPS=[(55.,0.,4.8),(38.,0.,2.5)]
PINS=[(0.,-2.15,0.),(0.,-2.65,0.)]
def color(c):
    return tuple(x/3294.6 if x<=10 else pow((x/255+.055)/1.055,2.4) for x in c)+(1.,)
def material(k):
    if k in MAT:return MAT[k]
    c=PALETTE[k]
    m=bpy.data.materials.new(k);MAT[k]=m
    m['rgb']=c;m.diffuse_color=color(c)
    m.use_nodes=True
    b=m.node_tree.nodes.get('Principled BSDF')
    b.inputs['Base Color'].default_value=color(c)
    b.inputs['Metallic'].default_value=.79 if k in ('aureate','ginger','steel','silver','graph') else .41 if k in ('pearl','plum','veil','night') else .13
    b.inputs['Roughness'].default_value=.57 if k in ('black','abyss') else .24 if k in ('steel','silver','aureate','ivory') else .34
    b.inputs['Coat Weight'].default_value=.32 if k in ('plum','pearl','ivory','veil') else .09
    if k in ('petal','boreal','coldFire'):
        b.inputs['Emission Color'].default_value=color(c)
        b.inputs['Emission Strength'].default_value=3.45
    return m
def editmesh(k):
    mesh=bpy.data.meshes.new(k)
    vv=[];ff=[];mm=[];vg={}
    materials=sorted(set(m for name,m,*_ in library[k]))
    for name,m,vs,fs in library[k]:
        start=len(vv);vv.extend(vs)
        vg.setdefault(name,[]).extend(range(start,len(vv)))
        for f in fs:
            for j in range(1,len(f)-1):
                ff.append((start+f[0],start+f[j],start+f[j+1]));mm.append(materials.index(m))
    mesh.from_pydata(vv,[],ff)
    assert not mesh.validate(verbose=True),k
    for s in materials:mesh.materials.append(material(s))
    mesh.polygons.foreach_set('material_index',mm);mesh.update()
    return mesh,vg
def angles(t):return (-radians(t[2]),-radians(t[0]),radians(t[1]))
def poses(n,f):
    times=[36,57] if n=='shiver' else [12,24,36,57]
    kick=max(max(0.,1-abs(f-t)/5.)**2 for t in times)
    u=max(0.,min(1.,(f-68)/53))
    charge=(smooth(13,34,f)-smooth(34,36,f)+smooth(42,55,f)-smooth(55,57,f)) if n=='shiver' else 0.
    target=2 if f>40 else 1
    nshot=sum(f>=j for j in times)
    spin=sum(smooth(j-1,j+8,f) for j in times)*120+60*smooth(20,56,f)+180*smooth(60,121,f)
    count=Counter()
    for k,p,r in locations(n,kick,charge,3,spin):
        j=count[k];count[k]+=1
        a=1.
        if k.endswith('_blade'):
            # Extend from the carriage in the same order as live ammunition.
            a=.19+.81*(smooth([7,19,31][j], [11,24,34][j],f)-smooth(35,36,f)+smooth(42+4*j,45+4*j,f)-smooth(56,57,f)+smooth(109,115,f))
        if k.endswith('_mote'):
            a=.55+.45*(smooth(10+j*12,15+j*12,f)-smooth(57,61,f))
        if k.endswith('_mag'):
            q=smooth(.16,.4,u)*(1-smooth(.46,.7,u));h=sin(pi*q)
            p=(-4*q-4*h,2*q+(3 if u<.43 else -4)*h+14*q*q*q,-32*q)
            r=(-20*q,(16 if u<.43 else -19)*h,5*q-14*h)
        yield k,p,r,a

def camera(scene,title,eye,target,width):
    data=bpy.data.cameras.new(title)
    data.type='ORTHO';data.ortho_scale=width
    obj=bpy.data.objects.new(title,data);scene.collection.objects.link(obj)
    obj.location=eye;obj.rotation_euler=(Vector(target)-obj.location).to_track_quat('-Z','Y').to_euler()
    scene.camera=obj
    return obj
def area(scene,name,eye,target,strength,span,clr):
    d=bpy.data.lights.new(name,'AREA');d.energy=strength;d.color=clr;d.shape='RECTANGLE'
    d.size=span;d.size_y=span*.52
    o=bpy.data.objects.new(name,d);scene.collection.objects.link(o)
    o.location=eye;o.rotation_euler=(Vector(target)-o.location).to_track_quat('-Z','Y').to_euler()
def scene_for(i):
    n=MODELS[i]
    s=bpy.context.scene if i==0 else bpy.data.scenes.new('Diadem')
    s.name=n.capitalize();s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.frame_start=1;s.frame_end=121;s.render.fps=30
    s.render.engine='CYCLES';s.cycles.device='CPU';s.cycles.samples=12;s.cycles.use_denoising=True
    s.cycles.max_bounces=4;s.cycles.diffuse_bounces=1;s.cycles.glossy_bounces=2
    s.render.threads_mode='FIXED';s.render.threads=3
    s.render.resolution_x=1560;s.render.resolution_y=900;s.render.resolution_percentage=100
    s.render.image_settings.file_format='PNG';s.render.film_transparent=False
    s.world=bpy.data.worlds.new(n+' twilight');s.world.use_nodes=True
    w=s.world.node_tree.nodes.get('Background')
    w.inputs[0].default_value=(.028,.048,.082,1) if not i else (.055,.032,.081,1);w.inputs[1].default_value=.43
    s.view_settings.view_transform='AgX'
    root=bpy.data.objects.new(n,None);s.collection.objects.link(root)
    root['muzzle']=TIPS[i];root['operator_pin_offset']=PINS[i]
    parts=bpy.data.collections.new('Mechanism '+n);s.collection.children.link(parts)
    fittings=bpy.data.collections.new('Sockets '+n);s.collection.children.link(fittings)
    def marker(label,p,r=ZERO):
        o=bpy.data.objects.new(label,None);fittings.objects.link(o);o.parent=root
        o.empty_display_type='ARROWS';o.location=p;o.rotation_euler=angles(r);o.empty_display_size=2.
    marker('Firing grip',RIGHT);marker('Support '+HANDS[i][0],HANDS[i][1],HANDS[i][2])
    marker('Magazine grip',LOAD[i]);marker('Emitter',TIPS[i]);marker('Aim eye',(-39,0,11))
    geo={};obs=[]
    def geo_obj(k,txt):
        if k not in geo:geo[k]=editmesh(k)
        mesh,groups=geo[k]
        o=bpy.data.objects.new(txt,mesh);o['tri']=k
        for label,vs in groups.items():o.vertex_groups.new(name=label).add(vs,1.,'REPLACE')
        return o
    for j,(k,p,r,a) in enumerate(poses(n,1)):
        o=geo_obj(k,k+' '+str(j));obs.append(o)
        o.parent=root;parts.objects.link(o)
        o['idx']=j
    projectiles=bpy.data.collections.new('Flight '+n);s.collection.children.link(projectiles)
    shot=geo_obj(n+'_round',n+' round');projectiles.objects.link(shot)
    shot.location=(82,0,2.5)
    shot.hide_render=True;projectiles.hide_viewport=True
    for f in range(1,122):
        for o,(key,p,r,a) in zip(obs,poses(n,f),strict=True):
            o.location=p;o.rotation_euler=angles(r);o.scale=(a,a,a)
            if key.endswith('_frame'):continue
            for ch in ('location','rotation_euler','scale'):o.keyframe_insert(ch,frame=f)
    target=(20.8 if i==0 else 14.2,0,.18)
    area(s,'Softbox',(0,-58,62),target,127000,62,(1.,.95,.87))
    area(s,'Backlight',(42,37,31),target,158000,57,(.47,.83,1.) if i==0 else (1.,.65,.44))
    area(s,'Silk',(-41,-9,11),target,38500,33,(.56,.71,1.))
    area(s,'Ground bounce',(22,-12,-35),target,16500,47,(.46,.65,1.))
    camera(s,'Profile',(22.,-121.,19.),target,81 if not i else 72)
    camera(s,'Lock detail',(-26,-43,29),(4,0,3.2),34 if not i else 30)
    camera(s,'Hero',(-27 if not i else -22,-113,54),target,81 if not i else 72)
    for j,label in [(1,'Rest'),(12,'First'),(24,'Second'),(34,'Charged'),(36,'Fire'),(55,'Crown'),(57,'Release'),(73,'Unload'),(92,'Clear'),(111,'Seat'),(121,'Rest')]:
        s.timeline_markers.new(label,frame=j)
    s.frame_set(34 if not i else 55)
    s.render.filepath='//Regalia'+s.name+'.png'
    return s
def verify():
    bpy.ops.wm.open_mainfile(filepath=str(ART/'Regalia.blend'))
    samples=0
    for n in MODELS:
        s=bpy.data.scenes[n.title()]
        if bpy.context.window:bpy.context.window.scene=s
        obs=sorted([o for o in s.objects if 'idx' in o],key=lambda o:o['idx'])
        for o in s.objects:
            if 'tri' not in o:continue
            mesh=o.data
            for poly,(c,*v) in zip(mesh.polygons,deserialize(data(o['tri'],DEST)),strict=True):
                assert tuple(mesh.materials[poly.material_index]['rgb'])==c
                assert all(math.dist(mesh.vertices[j].co,p)<.001 for j,p in zip(poly.vertices,v))
        for f in range(1,122):
            s.frame_set(f)
            for o,(k,p,r,a) in zip(obs,poses(n,f),strict=True):
                assert o['tri']==k and math.dist(o.location,p)<.0005 and math.dist(o.rotation_euler,angles(r))<.0005 and abs(o.scale.x-a)<.0005,(s.name,f,k,tuple(o.location),p,tuple(o.rotation_euler),angles(r),o.scale.x,a)
                samples+=1
    print('Regalia PASS',samples,'timed rig transforms, all triangle coordinates, winding and swatches')
if __name__=='__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.edit.use_global_undo=False
    build()
    for i in range(2):scene_for(i)
    for area_ctx in bpy.context.screen.areas:
        if area_ctx.type=='VIEW_3D':
            a=area_ctx.spaces.active;a.region_3d.view_perspective='CAMERA';a.overlay.show_overlays=False;a.shading.color_type='MATERIAL'
    bpy.ops.wm.save_as_mainfile(filepath=str(ART/'Regalia.blend'),compress=True)
    verify()
    for n in MODELS:
        s=bpy.data.scenes[n.title()];s.frame_set(34 if n=='shiver' else 55)
        bpy.ops.render.render(scene=s.name,write_still=True)

