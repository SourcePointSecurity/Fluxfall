"""Offline animation and fit fixture, not a level asset. All distances in centimeters."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
import Transit as craft
from Transit import *
# Arrive, dwell, leave. Integrated half-cosine acceleration keeps the velocity
# and acceleration continuous at both ends of the easing interval.
FPS=30
RADIUS=3360.
PITCH=(0,1370,2460)
CARS=(3,2,1,2)
def position(frame):
    t=(frame-1)/FPS
    def distance(t):
        t=max(0,t)
        return 920*(t-.75 if t>=1.5 else .5*t-.75*sin(pi*t/1.5)/pi)
    return 82-distance(2.5-t)+distance(t-3.5)
def path(x):
    boundary=1490
    if abs(x)<=boundary:return (x,0,0),0
    a=(abs(x)-boundary)/RADIUS
    s=-1 if x<0 else 1
    return (s*(boundary+RADIUS*sin(a)),RADIUS*(1-cos(a)),0),s*a
def track():
    part('fixture')
    for sign in sides:
        for m,z,w,h in [('deep',-30,62,52),('steel',-6,58,9),('light',-1,18,2)]:
            rings=[]
            for i in range(99):
                p,r=path(-4330+i*78)
                rings.append([add(p,rot((0,sign*130+u,z+v),2,r)) for u,v in [(-w/2,-h/2),(-w/2,h/2),(w/2,h/2),(w/2,-h/2)]])
            loft('Demonstration guideway',m,rings)
    for i in range(25):
        p,r=path(-4190+i*295)
        loft('Sleeper','ink',[[add(p,rot((x,y,z),2,r)) for y,z in [(-189,-80),(189,-80),(189,-44),(-189,-44)]] for x in (-27,27)])
    box('deep',0,-425,18,1490,370,190,'Sample platform')
    box('stripe',0,-254,113,1480,22,3,'Yellow line')
    for i in range(9):box('light',146*(i-4),-266,115,34,37,3,'Edge marker')
def stage():
    import bpy
    from mathutils import Vector
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    sc=bpy.context.scene
    sc.frame_start=1;sc.frame_end=181
    sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=.01
    sc.render.engine='BLENDER_WORKBENCH'
    sc.render.threads_mode='FIXED';sc.render.threads=1;sc.render.fps=FPS
    sc.render.resolution_x=1920;sc.render.resolution_y=1080;sc.render.resolution_percentage=100
    sc.display.shading.color_type='MATERIAL';sc.display.shading.show_cavity=True
    sc.view_settings.view_transform='Standard'
    mats={}
    def material(line,m):
        real=colors(line)[m]
        if real not in mats:
            mat=bpy.data.materials.new(m+' • '+line if m in ('body','stripe','light') else m)
            mat['rgb']=list(bytes.fromhex(palette[m]));mat['swatch']=real
            mat.diffuse_color=tuple(((x/255+.055)/1.055)**2.4 for x in bytes.fromhex(real))+(1,)
            mat.metallic=.73 if m in ('steel','glint','copper') else .21
            mat.roughness=.19 if m=='glass' else .47
            mats[real]=mat
        return mats[real]
    build()
    track()
    templates={}
    def craft_object(collection,name,line,tag):
        if name not in templates:
            m=bpy.data.meshes.new(name)
            verts=[];faces=[];indices=[];slots=[];groups={}
            for label,mat,points,polys in models[name]:
                off=len(verts);verts.extend(points)
                groups.setdefault(label,[]).extend(range(off,len(verts)))
                if mat not in slots:slots.append(mat)
                # Match UE's triangle fan exactly for non-planar hull stations.
                for f in polys:
                    for j in range(1,len(f)-1):faces.append((off+f[0],off+f[j],off+f[j+1]))
                indices.extend([slots.index(mat)]*(len(faces)-len(indices)))
            m.from_pydata(verts,[],faces)
            assert not m.validate(verbose=True)
            for slot in slots:m.materials.append(material(line,slot))
            m.polygons.foreach_set('material_index',indices)
            m.update()
            templates[name]=m,slots,groups
        m,slots,groups=templates[name]
        ob=bpy.data.objects.new(tag,m);collection.objects.link(ob)
        if name not in ('fixture',):
            ob['asset']=name
            ob['family']=line
        if not m.vertices[0].groups:
            for group,ids in groups.items():ob.vertex_groups.new(name=group).add(ids,1,'REPLACE')
        else:
            for group in groups:ob.vertex_groups.new(name=group)
        for i,slot in enumerate(slots):
            ob.material_slots[i].link='OBJECT'
            ob.material_slots[i].material=material(line,slot)
        return ob
    for i,line in enumerate(lines):
        coll=bpy.data.collections.new(line);sc.collection.children.link(coll)
        def offset(p):return add(p,(0,i*2950,0))
        track_obj=craft_object(coll,'fixture',line,line+' • rail clearance test');track_obj.location=offset((0,0,-8))
        for k in range(CARS[i]):
            name='relay_wagon' if k else 'relay_engine'
            obj=craft_object(coll,name,line,line+' '+str(k))
            obj['pitch_from_leader']=PITCH[k]
            for f in range(1,182):
                xyz,yaw=path(position(f)-PITCH[k])
                obj.location=offset(xyz)
                obj.rotation_euler[2]=yaw
                obj.keyframe_insert('location',frame=f)
                obj.keyframe_insert('rotation_euler',index=2,frame=f)
        kiosk=craft_object(coll,'relay_stop',line,line+' validator')
        kiosk.location=offset((-405,-475,105))
        def camera(tag,eye,target,scale):
            c=bpy.data.cameras.new(tag)
            c.clip_end=26000;c.type='ORTHO';c.ortho_scale=scale
            ob=bpy.data.objects.new(tag,c);coll.objects.link(ob)
            ob.location=offset(eye)
            ob.rotation_euler=(Vector(target)-Vector(eye)).to_track_quat('-Z','Y').to_euler()
            return ob
        camera(line+' full consist',(1610,-4270,1500),(-751,0,189),4130)
        hero=camera(line+' boarding',(1760,-2850,1330),(0,0,211),1940)
        if i==0:sc.camera=hero
    lod=bpy.data.collections.new('Distance meshes • hidden')
    sc.collection.children.link(lod)
    for i,n in enumerate(('relay_engine_lo','relay_wagon_lo','relay_stop_lo')):
        ob=craft_object(lod,n,'Switchyard',n);ob.location=(-PITCH[i],0,0)
    lod.hide_viewport=True;lod.hide_render=True
    for f,title in [(1,'Approach'),(31,'Decelerate'),(76,'Door alignment'),(106,'Depart'),(151,'Clear')]:
        sc.timeline_markers.new(title,frame=f)
    sc.frame_set(91)
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            v=area.spaces.active;v.clip_end=26000
            v.region_3d.view_perspective='CAMERA'
            v.overlay.show_overlays=False;v.shading.color_type='MATERIAL'
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Transit.blend'),compress=True)
if __name__=='__main__':stage()
