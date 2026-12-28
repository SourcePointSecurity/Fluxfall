"""CPU Blender 5.3 master and cropped inventory portraits."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
import bpy
from mathutils import Euler,Vector,Quaternion
from GiltStudy import *
keys=list(SWATCH[0])
def material(i,k):
    label=TITLE[i]+' / '+k
    if label in bpy.data.materials:return bpy.data.materials[label]
    m=bpy.data.materials.new(label)
    if not m.node_tree:m.use_nodes=True
    m['sRGB']=list(bytes.fromhex(SWATCH[i][k]))
    raw=bytes.fromhex(COLOR[i]if k in ('l','g')else SWATCH[i][k])
    col=tuple(x/3294.6 if x<=10 else ((x/255+.055)/1.055)**2.4 for x in raw)+(1,)
    m.diffuse_color=col;m.roughness=.31 if k in ('y','s','r') else .52;m.metallic=.67 if k in ('y','s','r') else .19
    b=m.node_tree.nodes.get('Principled BSDF')
    b.inputs['Base Color'].default_value=col
    b.inputs['Roughness'].default_value=m.roughness
    b.inputs['Metallic'].default_value=m.metallic
    if k in ('g','l'):
        b.inputs['Emission Color'].default_value=col
        b.inputs['Emission Strength'].default_value={'g':1.35,'l':2.2}[k]
    if k=='l':
        q=b.inputs['Emission Strength']
        for f in (1,62,85,108,111,121,132,151,169,174,177,210):
            q.default_value=.055 if f>=174 else 4.3 if f in(108,111,169)else 2.47 if f in(85,121,151) else 1.64
            q.keyframe_insert('default_value',frame=f)
    return m
def shell(i,n):
    if n in bpy.data.meshes:return bpy.data.meshes[n]
    out=bpy.data.meshes.new(n);xyz=[];faces=[];labels=[];mats=[]
    for label,k,v,polys in library[n]:
        a=len(xyz);xyz+=v
        for f in polys:
            faces.append(tuple(a+x for x in f));mats.append(keys.index(k))
    out.from_pydata(xyz,[],faces);assert not out.validate()
    for k in keys:out.materials.append(material(i,k))
    out.polygons.foreach_set('material_index',mats)
    out.update()
    return out
def aim(o,pos,t):
    o.location=pos
    o.rotation_euler=(Vector(t)-Vector(pos)).to_track_quat('-Z','Y').to_euler()
def specimen(s,i):
    s.name=TITLE[i]
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.world=bpy.data.worlds.new('Moonwash');s.world.color=(.12,.2,.37)
    s.render.engine='CYCLES';s.cycles.device='CPU';s.cycles.samples=6;s.cycles.max_bounces=3;s.cycles.use_denoising=True
    s.render.threads_mode='FIXED';s.render.threads=1
    s.render.resolution_x=512;s.render.resolution_y=512;s.render.resolution_percentage=100
    s.render.film_transparent=True;s.render.image_settings.file_format='PNG';s.render.image_settings.color_mode='RGBA'
    s.view_settings.view_transform='AgX';s.view_settings.look='AgX - Medium High Contrast'
    s.render.fps=30;s.frame_start=1;s.frame_end=210
    for text,f in [('Watch',1),('Walk',31),('Prepare',65),('Tell',104),('Release',111),('Recover',132),('Interrupted',174)]:s.timeline_markers.new(text,frame=f)
    for l in (False,True):
        shelf=bpy.data.collections.new('Far | display separately' if l else 'Hero | live')
        s.collection.children.link(shelf)
        for k in LOW if l else range(21):
            n=asset(i,k,l)
            ob=bpy.data.objects.new(str(k).zfill(2)+'_'+n,shell(i,n));shelf.objects.link(ob)
            ob['part']=k;ob['tri']=n+'.tri';ob['far']=l
            g0=0
            for label,tag,v,poly in library[n]:
                group=ob.vertex_groups.get(label) or ob.vertex_groups.new(name=label)
                group.add(list(range(g0,g0+len(v))),1.,'REPLACE');g0+=len(v)
            ob.rotation_mode="QUATERNION";prior=None
            for f in range(1,211):
                p,(pitch,yaw,roll),sz,spin,w,flags=samples()[i,f][k]
                ob.location=p;r=Euler((-radians(roll),-radians(pitch),radians(yaw))).to_quaternion() @ Quaternion((0,0,1),radians(spin))
                if prior and prior.dot(r)<0:r.negate()
                ob.rotation_quaternion=r;prior=r;ob.scale=(1,1,sz)
                for key in ('location','rotation_quaternion','scale'):ob.keyframe_insert(data_path=key,frame=f)
        shelf.hide_render=l;shelf.hide_viewport=l
    def light(tag,pos,size,power,col):
        d=bpy.data.lights.new(tag,'AREA');d.energy=power*1.42;d.color=col;d.size=size
        ob=bpy.data.objects.new(tag,d);s.collection.objects.link(ob);aim(ob,pos,(12,0,116))
    light('Key',(190,-155,220),126,820000,(1,.88,.74))
    light('Bounce',(202,85,83),87,340000,(.38,.67,1))
    light('Rim',(-83,97,172),96,1270000,((.15,.98,.81),(1,.42,.12),(.77,.35,1))[i])
    light('Kicker',(-52,-152,64),97,235000,(.59,.68,1))
    cam=bpy.data.cameras.new('Portrait')
    s.camera=bpy.data.objects.new('Operator study',cam);s.collection.objects.link(s.camera)
    target=(4,0,101)
    aim(s.camera,add(target,[(427,-192,51),(427,177,53),(427,-95,50)][i]),target)
    cam.type='ORTHO';cam.ortho_scale=224;cam.clip_end=2000
    s.frame_set([96,40,104][i])
def main():
    make()
    (OUT.parent/"Portraits").mkdir(exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    for i in range(3):
        specimen(bpy.data.scenes.new(TITLE[i]) if i else bpy.context.scene,i)
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'GiltCourt.blend'),compress=True)
    if '--reopen' in sys.argv:
        bpy.ops.wm.open_mainfile(filepath=str(HERE/'GiltCourt.blend'))
        peak=0;checks=0
        for i in range(3):
            sc=bpy.data.scenes[TITLE[i]]
            bpy.context.window.scene=sc
            for c0 in sc.collection.children:c0.hide_viewport=False
            arms=[ob for ob in sc.objects if 'part' in ob]
            assert len(arms)==21+len(LOW)
            for ob in arms:
                assert sum(len(g.vertices)-2 for g in ob.data.polygons)==len(read(ob['tri'][:-4])[0])
            for f in range(1,211):
                sc.frame_set(f)
                for ob in arms:
                    j=samples()[i,f][ob['part']]
                    err=(ob.matrix_world@Vector((1,2,3))-Vector(j[4])).length
                    peak=max(peak,err)
                    checks+=1
        print('Blender reopened',checks,'poses error',peak,flush=True)
        assert peak<.00015
    if '--render' in sys.argv:
        for i in range(3):
            if '--guard' in sys.argv and i!=1:continue
            s=bpy.data.scenes[TITLE[i]]
            bpy.context.window.scene=s
            s.frame_set([96,40,104][i])
            s.render.filepath=str(OUT.parent/'Portraits'/('Aether%d.png'%(i+1)))
            bpy.ops.render.render(scene=s.name,write_still=True)
            if '--large' in sys.argv:
                s.frame_set([33,104,118][i])
                s.render.resolution_x=940;s.render.resolution_y=1000
                s.cycles.samples=10
                target=(10,0,104)
                aim(s.camera,add(target,[(354,194,12),(461,-143,105),(479,202,63)][i]),target)
                s.camera.data.ortho_scale=217
                s.render.filepath=str(HERE.parent/(TITLE[i]+'Detail.png'))
                bpy.ops.render.render(scene=s.name,write_still=True)
if __name__=='__main__':main()
