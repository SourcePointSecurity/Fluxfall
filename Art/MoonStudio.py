"""CPU Blender 5.3 master and cropped inventory portraits."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
import bpy
from mathutils import Euler,Vector
from MoonStudy import *
def material(i,k):
    label=titles[i]+' / '+k
    if label in bpy.data.materials:return bpy.data.materials[label]
    m=bpy.data.materials.new(label)
    if not m.node_tree:m.use_nodes=True
    m['sRGB']=list(bytes.fromhex(colors(i)[k]))
    raw=bytes.fromhex(colors(i,True)[k])
    col=tuple(x/3294.6 if x<=10 else ((x/255+.055)/1.055)**2.4 for x in raw)+(1,)
    m.diffuse_color=col;m.roughness=.31 if k in ('trim','edge') else .52;m.metallic=.67 if k in ('trim','edge') else .19
    b=m.node_tree.nodes.get('Principled BSDF')
    b.inputs['Base Color'].default_value=col
    b.inputs['Roughness'].default_value=m.roughness
    b.inputs['Metallic'].default_value=m.metallic
    if k in ('eye','rune','spirit'):
        b.inputs['Emission Color'].default_value=col
        b.inputs['Emission Strength'].default_value={'eye':2.7,'rune':1.46,'spirit':.16}[k]
    return m
def shell(i,n):
    if n in bpy.data.meshes:return bpy.data.meshes[n]
    out=bpy.data.meshes.new(n);xyz=[];faces=[];labels=[];mats=[]
    for label,k,v,polys in models[n]:
        a=len(xyz);xyz+=v
        for f in polys:
            for j in range(1,len(f)-1):
                faces.append((a+f[0],a+f[j],a+f[j+1]));mats.append(keys.index(k))
    out.from_pydata(xyz,[],faces);assert not out.validate()
    for k in keys:out.materials.append(material(i,k))
    out.polygons.foreach_set('material_index',mats)
    out.update()
    return out
def aim(o,pos,t):
    o.location=pos
    o.rotation_euler=(Vector(t)-Vector(pos)).to_track_quat('-Z','Y').to_euler()
def specimen(s,i):
    s.name=titles[i]
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.world=bpy.data.worlds.new('Moonwash');s.world.color=(.12,.2,.37)
    s.render.engine='CYCLES';s.cycles.device='CPU';s.cycles.samples=8;s.cycles.max_bounces=3;s.cycles.use_denoising=True
    s.render.threads_mode='FIXED';s.render.threads=1
    s.render.resolution_x=512;s.render.resolution_y=512;s.render.resolution_percentage=100
    s.render.film_transparent=True;s.render.image_settings.file_format='PNG';s.render.image_settings.color_mode='RGBA'
    s.view_settings.view_transform='AgX';s.view_settings.look='AgX - Medium High Contrast'
    s.render.fps=30;s.frame_start=1;s.frame_end=180
    for text,f in [('Listen',1),('Accelerate',25),('Bound',57),('Heel',80),('Wind',101),('Bite',110),('Look',149)]:s.timeline_markers.new(text,frame=f)
    for l in (False,True):
        shelf=bpy.data.collections.new('Far | display separately' if l else 'Hero | live')
        s.collection.children.link(shelf)
        for k in folded if l else range(21):
            n=filename(i,k,l)
            ob=bpy.data.objects.new(str(k).zfill(2)+'_'+n,shell(i,n));shelf.objects.link(ob)
            ob['part']=k;ob['tri']=n+'.tri';ob['far']=l
            g0=0
            for label,tag,v,poly in models[n]:
                group=ob.vertex_groups.get(label) or ob.vertex_groups.new(name=label)
                group.add(list(range(g0,g0+len(v))),1.,'REPLACE');g0+=len(v)
            for f in range(1,181):
                p,(pitch,yaw,roll),sz,w=samples()[i,f][k]
                ob.location=p;ob.rotation_euler=(-radians(roll),-radians(pitch),radians(yaw));ob.scale=(1,1,sz)
                for key in ('location','rotation_euler','scale'):ob.keyframe_insert(data_path=key,frame=f)
        shelf.hide_render=l;shelf.hide_viewport=l
    def light(tag,pos,size,power,col):
        d=bpy.data.lights.new(tag,'AREA');d.energy=power;d.color=col;d.size=size
        ob=bpy.data.objects.new(tag,d);s.collection.objects.link(ob);aim(ob,pos,(12,0,66))
    light('Key',(190,-155,220),126,820000,(1,.88,.74))
    light('Bounce',(202,85,83),87,340000,(.38,.67,1))
    light('Rim',(-83,97,172),96,1270000,((.22,.94,1),(1,.49,.17),(.84,.37,1))[i])
    light('Kicker',(-52,-152,64),97,235000,(.59,.68,1))
    cam=bpy.data.cameras.new('Portrait')
    s.camera=bpy.data.objects.new('Operator study',cam);s.collection.objects.link(s.camera)
    target=((12,0,61),(10,0,58),(15,0,80))[i]
    aim(s.camera,add(target,((227,-270,80),(241,-249,89),(178,-322,52))[i]),target)
    cam.type='ORTHO';cam.ortho_scale=(162,162,179)[i];cam.clip_end=2000
    s.frame_set(149)
def main():
    build()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    for i in range(3):
        specimen(bpy.data.scenes.new(titles[i]) if i else bpy.context.scene,i)
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Moonwell.blend'),compress=True)
    if '--render' in sys.argv:
        for i in range(3):
            if '--guard' in sys.argv and i!=1:continue
            s=bpy.data.scenes[titles[i]]
            s.render.filepath=str(OUT.parent/'Portraits'/('Moonwell%d.png'%i))
            bpy.ops.render.render(scene=s.name,write_still=True)
if __name__=='__main__':main()

