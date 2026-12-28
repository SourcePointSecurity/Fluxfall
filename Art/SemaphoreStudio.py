"""Author one linked, fully animated collection per training exercise."""
import bpy,sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from SemaphoreCheck import *
from mathutils import Vector
KIT=('Repair','Crossfire','Seal')
def finish(m):
    label='Signal • '+m.title()
    if label in bpy.data.materials:return bpy.data.materials[label]
    mat=bpy.data.materials.new(label)
    channels=bytes.fromhex(PALETTE[m]);mat['sRGB']=list(channels)
    color=tuple((k/255/12.92 if k<=10 else ((k/255+.055)/1.055)**2.4)for k in channels)+(1.,)
    mat.diffuse_color=color
    mat.metallic=.83 if m in ('copper','gold','silver')else .23
    mat.roughness=.24 if m in ('gold','blue','light')else .44
    if not mat.node_tree:mat.use_nodes=True
    n=mat.node_tree.nodes.get('Principled BSDF')
    n.inputs['Base Color'].default_value=color
    n.inputs['Metallic'].default_value=mat.metallic
    n.inputs['Roughness'].default_value=mat.roughness
    if m=='pulse':n.inputs['Emission Strength'].default_value=1
    if m in ('gold','copper','blue'):
        bevel=mat.node_tree.nodes.new('ShaderNodeBevel')
        bevel.inputs['Radius'].default_value=.078;bevel.samples=2
        bevel.location=(-350,-130)
        mat.node_tree.links.new(bevel.outputs['Normal'],n.inputs['Normal'])
    return mat
def metal(key):
    v=[];faces=[];names=[];groups={}
    for label,mat,points,polys in models[key]:
        k=len(v);v.extend(points)
        groups.setdefault(label,[]).extend(range(k,len(v)))
        for polygon in polys:
            faces.append([k+j for j in polygon]);names.append(mat)
    mesh=bpy.data.meshes.new(key)
    mesh.from_pydata(v,[],faces);mesh.update()
    slots=list(dict.fromkeys(names))
    for m in slots:mesh.materials.append(finish(m))
    mesh.polygons.foreach_set('material_index',np.array([slots.index(m)for m in names],dtype=np.int32))
    return mesh,groups
def build_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.edit.use_global_undo=False
    s=bpy.context.scene;s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.frame_start=1;s.frame_end=360;s.render.fps=60
    s.render.engine='CYCLES';s.cycles.device='CPU';s.cycles.samples=12;s.cycles.use_denoising=True
    s.render.resolution_x=1920;s.render.resolution_y=600;s.render.resolution_percentage=100
    s.world=bpy.data.worlds.new('Proofroom twilight');s.world.color=(.039,.074,.12)
    s.view_settings.view_transform='AgX';s.view_settings.look='AgX - Medium High Contrast'
    s.display.shading.color_type='MATERIAL';s.display.shading.show_cavity=True
    for f,title in [(1,'Engage'),(131,'Crossfire handoff'),(295,'Closing'),(301,'Latch'),(313,'Spring'),(346,'Settle')]:
        s.timeline_markers.new(title,frame=f)
    objects={k:metal(k)for k in NAMES}
    for i,title in enumerate(KIT):
        c=bpy.data.collections.new(title);s.collection.children.link(c)
        root=bpy.data.objects.new(title+' • base',None);c.objects.link(root)
        root.location=(0,(1-i)*75,0)
        led=finish('pulse').copy();led.name=title+' • metronome'
        v=led.node_tree.nodes.get('Principled BSDF').inputs
        for f in range(360):
            color=tuple(light(i,f))+(1.,)
            led.diffuse_color=color;led.keyframe_insert(data_path='diffuse_color',frame=f+1)
            for attr in ('Base Color','Emission Color'):
                v[attr].default_value=color
                v[attr].keyframe_insert(data_path='default_value',frame=f+1)
        for j,key in enumerate(keys(i)):
            mesh,groups=objects[key]
            ob=bpy.data.objects.new(title+'_%02d'%j,mesh);c.objects.link(ob)
            ob.parent=root;ob['asset']=key;ob['index']=j
            for name,ids in groups.items():ob.vertex_groups.new(name=name).add(ids,1,'REPLACE')
            for slot in ob.material_slots:
                if list(slot.material['sRGB'])==[255,53,92]:slot.link='OBJECT';slot.material=led
            for f in range(360):
                on,x,y,z,a,l,w=frames(i,f)[j]
                ob.location=(x,y,z);ob.scale=(w,w*l,w)if on else (.0001,)*3
                ob.rotation_euler=(-radians(a),0,0)
                ob.hide_render=not on
                for path in ('location','scale','rotation_euler','hide_render'):ob.keyframe_insert(data_path=path,frame=f+1)
    def point(obj,p,at):
        obj.location=p
        obj.rotation_euler=(Vector(at)-Vector(p)).to_track_quat('-Z','Y').to_euler()
        s.collection.objects.link(obj)
    center=Vector((0,0,228))
    camera=bpy.data.cameras.new('Obverse')
    camera.clip_end=1500;camera.type='ORTHO';camera.ortho_scale=230
    s.camera=bpy.data.objects.new('Obverse',camera)
    point(s.camera,(400,-26,241),center)
    for j,(p,power,color,size) in enumerate([((76,-51,97),151000,(1,.81,.63),100),((65,82,27),126000,(.61,.84,1),125),
                                      ((-55,47,31),142000,(.99,.73,.46),103),((70,-29,-86),61000,(.49,.79,1),142)]):
        lightdata=bpy.data.lights.new('Lamp %d'%j,'AREA')
        lightdata.energy=power;lightdata.size=size;lightdata.color=color
        point(bpy.data.objects.new('Lamp %d'%j,lightdata),center+Vector(p),center)
    s.frame_set(29)
    for a in bpy.context.screen.areas:
        if a.type=='VIEW_3D':
            v=a.spaces.active;v.region_3d.view_perspective='CAMERA';v.overlay.show_overlays=False;v.clip_end=2000
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'SemaphoreStudy.blend'),compress=True)
def verify():
    s=bpy.context.scene
    peak=0;count=0
    for i,title in enumerate(KIT):
        for j,key in enumerate(keys(i)):
            ob=bpy.data.objects[title+'_%02d'%j]
            assert ob.data.name==key==ob['asset']
            assert sum(len(p.vertices)-2 for p in ob.data.polygons)==len(soup(key)[0])
            lamp=next(slot.material for slot in ob.material_slots if list(slot.material['sRGB'])==[255,53,92])
            for f in [0,1,3,48,50,90,129,130,153,196,249,283,299,300,310,323,341,359]:
                s.frame_set(f+1)
                on,x,y,z,a,l,w=frames(i,f)[j]
                assert ob.hide_render==bool(not on)
                m=np.array(ob.matrix_local)
                expected=np.array((w,w*l,w)if on else (.0001,)*3)
                delta=np.max(abs(m[:3,:3]-rotation(0,a).T*expected))
                color=np.array(lamp.node_tree.nodes.get('Principled BSDF').inputs['Emission Color'].default_value)
                peak=max(peak,delta,np.max(abs(m[:3,3]-[x,y,z])),np.max(abs(color[:3]-light(i,f))))
                count+=1
    assert peak<.0001,peak
    print('Verified',count,'Blender transforms and signals, peak',peak)
if __name__=='__main__':
    if '--verify' in sys.argv:verify()
    else:build();build_scene()
    if '--photos' in sys.argv:
        s=bpy.context.scene
        for f in (17,313):
            s.frame_set(f);s.render.filepath=str(HERE/('Semaphore%03d.png'%f))
            bpy.ops.render.render(write_still=True)
