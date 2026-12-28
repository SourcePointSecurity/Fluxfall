"""Build articulated authoring study from actual C++ pose solver samples."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
import bpy
from mathutils import Vector
from SlipstreamPose import *

def rig_name(t,n,k):
    return '%s %s %02d'%(NAMES[t],LABELS[n],k)
def stage():
    build();write();metrics()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    s=bpy.context.scene
    s.frame_start=1;s.frame_end=150;s.render.fps=30
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.render.engine='BLENDER_WORKBENCH'
    s.render.threads_mode='FIXED';s.render.threads=1
    s.render.resolution_x=1920;s.render.resolution_y=1080;s.render.resolution_percentage=100
    s.display.shading.color_type='MATERIAL';s.display.shading.show_cavity=True
    s.view_settings.view_transform='Standard'
    @lru_cache(None)
    def material(k,c):
        m=bpy.data.materials.new(k+' '+c)
        m['srgb']=c
        m.diffuse_color=tuple(((x/255+.055)/1.055)**2.4 for x in bytes.fromhex(c))+(1,)
        m.roughness=.34 if k=='steel' else .47
        m.metallic=.68 if k in ('steel','carbon') else .19
        return m
    @lru_cache(None)
    def mesh(name):
        data=bpy.data.meshes.new(name)
        v=[];f=[];indices=[];colors=[];groups=defaultdict(list)
        for label,m,verts,faces in models[name]:
            base=len(v)
            v.extend(verts)
            groups[label].extend(range(base,len(v)))
            for polygon in faces:
                f.extend((base+polygon[0],base+polygon[j],base+polygon[j+1]) for j in range(1,len(polygon)-1))
            if m not in colors:colors.append(m)
            indices.extend([colors.index(m)]*(len(f)-len(indices)))
        data.from_pydata(v,[],f)
        assert not data.validate(verbose=True)
        for m in colors:data.materials.append(material(m,palette[m]))
        data.polygons.foreach_set('material_index',indices)
        data.update()
        return data,groups
    for n in range(3):
        collection=bpy.data.collections.new(LABELS[n]+' â€¢ articulated')
        s.collection.children.link(collection)
        for ti,t in enumerate(NAMES):
            tint(t)
            root=bpy.data.objects.new(NAMES[t]+' â€¢ '+LABELS[n],None)
            root.location=(-n*370,(ti-1.5)*219,(85*SCALE[t]+(0 if t==4 else 72)));root.scale=(SCALE[t],)*3
            collection.objects.link(root)
            for k in range(5 if n else 12):
                name=asset(t,n,mapping[k])
                m,groups=mesh(name)
                first=not m.users
                ob=bpy.data.objects.new(rig_name(t,n,k),m)
                ob['part']=name
                ob.parent=root
                collection.objects.link(ob)
                for label,ids in groups.items():
                    g=ob.vertex_groups.new(name=label)
                    if first:g.add(ids,1,'REPLACE')
                for f in range(1,151):
                    p,(pitch,yaw,roll),scale,brightness=poses()[t,n,f][k]
                    ob.location=p
                    # Sampled shaft headings wrap at ±180°. Unroll the Euler
                    # keys before interpolation to avoid one-frame reversals.
                    angles=(-radians(roll),-radians(pitch),radians(yaw))
                    if f>1:angles=tuple(last+((a-last+pi)%tau-pi) for a,last in zip(angles,previous))
                    previous=angles
                    ob.rotation_euler=angles
                    ob.scale=scale
                    ob.keyframe_insert('location',frame=f)
                    ob.keyframe_insert('rotation_euler',frame=f)
                    if n and k<2:ob.keyframe_insert('scale',frame=f)
                if k==(4 if n else 5):
                    ob['signal_power']=3.6
                    for f in range(1,151):
                        ob['signal_power']=poses()[t,n,f][k][3]
                        ob.keyframe_insert(data_path='["signal_power"]',frame=f)
        collection.hide_viewport=bool(n);collection.hide_render=bool(n)
    for frame,label in ((1,'Neutral'),(22,'Advance'),(58,'Sidestep'),(83,'Load'),(107,'Warning'),(111,'Release'),(124,'Flinch'),(132,'Stagger')):
        s.timeline_markers.new(label,frame=frame)
    for name,eye,width in [('Front',(1200,0,126),553),('Raised',(1200,-309,376),590),('Back',(-1200,0,126),565)]:
        m=bpy.data.cameras.new(name)
        m.clip_end=3000;m.type='ORTHO';m.ortho_scale=width*1.65
        ob=bpy.data.objects.new(name,m);s.collection.objects.link(ob)
        ob.location=eye;ob.rotation_euler=(Vector((0,0,112))-Vector(eye)).to_track_quat('-Z','Y').to_euler()
        if name=='Front':s.camera=ob
    s.frame_set(1)
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            v=area.spaces.active
            v.region_3d.view_perspective='CAMERA'
            v.overlay.show_overlays=False;v.shading.color_type='MATERIAL';v.clip_end=4500
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Slipstream.blend'),compress=True)
if __name__=='__main__':stage()
