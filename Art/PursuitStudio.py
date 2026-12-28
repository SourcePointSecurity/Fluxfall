"""Editable Pursuit action study. Run under Blender 5.3 in background with -t 1."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from PursuitPose import *
import bpy
from mathutils import Vector
BLEND=HERE/'PursuitDuel.blend'
def world():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene
    s.render.engine='CYCLES'
    s.cycles.device='CPU'
    s.cycles.samples=7
    s.cycles.max_bounces=3
    s.cycles.use_denoising=True
    s.render.threads_mode='FIXED'
    s.render.threads=1
    s.render.fps=30
    s.frame_end=210
    s.render.image_settings.file_format='PNG'
    s.render.resolution_percentage=100
    s.render.resolution_x=1440
    s.render.resolution_y=1000
    s.unit_settings.system='METRIC'
    s.unit_settings.scale_length=.01
    s.world=bpy.data.worlds.new('Steel blue')
    s.world.use_nodes=True
    s.world.node_tree.nodes['Background'].inputs[0].default_value=(.055,.082,.158,1)
    try:s.view_settings.look='AgX - Medium High Contrast'
    except TypeError:pass
    for f,n in [(1,'Guard'),(12,'Advance'),(34,'Side step'),(70,'Left load'),(79,'Strike'),(86,'Reset'),
                (124,'Right load'),(133,'Drive'),(140,'Cross-cut'),(157,'Flinch'),(178,'Interrupt'),(206,'Recover')]:
        s.timeline_markers.new(n,frame=f)
    return s

def make_mat(name,c,metal,rough,lit=0):
    m=bpy.data.materials.new(name);m.use_nodes=True
    m.diffuse_color=(*c,1)
    p=m.node_tree.nodes.get('Principled BSDF')
    p.inputs['Base Color'].default_value=(*c,1)
    p.inputs['Metallic'].default_value=metal
    p.inputs['Roughness'].default_value=rough
    if lit:
        p.inputs['Emission Color'].default_value=(*c,1)
        p.inputs['Emission Strength'].default_value=lit
    return m
def materials(t):
    out={}
    for name,val in palette(t).items():
        color=[(v/255.)**2.2 for v in bytes.fromhex(val)]
        metal,rough=(.81,.28)if name in ('silver','steel','gold')else(.32,.29)if name in('bone','paint','wine')else(.15,.47)
        if name=='eye':color=(1,.025,.15 if t else .037)
        m=make_mat(NAMES[t]+' '+name,color,metal,rough,3.5 if name=='eye' else 0)
        if name=='eye':
            p=m.node_tree.nodes['Principled BSDF'].inputs['Emission Strength']
            for frame in range(1,211):
                p.default_value=frames()[t,0,frame,0][0][-1]
                p.keyframe_insert('default_value',frame=frame)
        out[name]=m
    return out
def animate(obj,t,n,k):
    obj.rotation_mode='XYZ'
    for f in range(1,211):
        x,y,z,p,a,r,w,_=frames()[t,n,f,0][k]
        obj.location=(x,y,z)
        obj.rotation_euler=(-radians(r),-radians(p),radians(a))
        obj.scale=(1,1,w)
        for prop in ('location','rotation_euler','scale'):
            obj.keyframe_insert(prop,frame=f,group='Solver')
def sculpt(key,prims,mats):
    vertices=[];faces=[];indices=[];groups=[]
    for i,(label,m,p,F) in enumerate(prims):
        start=len(vertices)
        vertices.extend([tuple(round(x,3) for x in v) for v in p])
        for f in F:
            for j in range(1,len(f)-1):
                faces.append(tuple(start+l for l in (f[0],f[j],f[j+1])))
                indices.append(list(mats).index(m))
        groups.append((label,list(range(start,len(vertices)))))
    mesh=bpy.data.meshes.new(key)
    mesh.from_pydata(vertices,[],faces)
    assert not mesh.validate()
    for m in mats.values():mesh.materials.append(m)
    mesh.polygons.foreach_set('material_index',indices)
    mesh.update()
    return mesh,groups
def name(t,n):return ('Vanguard','Reaper')[t]+' '+TIER[n]
def group(s,t,n,mats):
    title=name(t,n)
    collection=bpy.data.collections.new(title)
    s.collection.children.link(collection)
    root=bpy.data.objects.new(title+' root',None)
    collection.objects.link(root)
    root.location=(0,97 if t==0 else -97,85)
    root.rotation_euler.z=radians(-22 if not t else 22)
    root.empty_display_size=8
    cache={}
    for k in range(5 if n else 12):
        key=asset(t,n,PART[k])
        if key not in cache:cache[key]=sculpt(key,models[key],mats)
        mesh,names=cache[key]
        obj=bpy.data.objects.new(title+' '+str(k)+' '+KEY[PART[k]],mesh)
        collection.objects.link(obj)
        obj.parent=root
        for tag,indices in names:obj.vertex_groups.new(name=tag).add(indices,1,'REPLACE')
        animate(obj,t,n,k)
    collection.hide_render=collection.hide_viewport=bool(n)
def aim(o,p):
    o.rotation_euler=(Vector(p)-o.location).to_track_quat('-Z','Y').to_euler()
def studio(s):
    bpy.ops.mesh.primitive_plane_add(size=6000,location=(0,0,-.05))
    o=bpy.context.object;o.name='Obsidian stage'
    o.data.materials.append(make_mat('Brushed slate',(.046,.067,.111),.4,.32))
    bpy.ops.object.camera_add(location=(583,5,175))
    c=s.camera=bpy.context.object
    aim(c,(0,0,99))
    c.data.lens=53
    c.data.clip_end=4000
    for title,pt,power,size,col in [
      ('Softbox',(220,-237,360),1600000,265,(.91,.96,1)),
      ('Key',(197,284,191),865000,235,(1,.70,.50)),
      ('Azure edge',(-160,-145,242),1550000,196,(.43,.68,1)),
      ('Ember rim',(-195,172,228),1540000,163,(1,.36,.09)),
      ('Bounce',(237,31,8),258000,137,(.62,.72,1))]:
        bpy.ops.object.light_add(type='AREA',location=pt)
        o=bpy.context.object;o.name=title
        aim(o,(0,pt[1]*.4,87))
        o.data.shape='DISK';o.data.size=size;o.data.color=col;o.data.energy=power
def verify():
    bpy.ops.wm.open_mainfile(filepath=str(BLEND))
    s=bpy.context.scene
    for c in bpy.data.collections:c.hide_viewport=False
    peak=0;checked=0
    for f in range(1,211):
        s.frame_set(f)
        for t in range(2):
            for n in range(3):
                for o in bpy.data.collections[name(t,n)].objects:
                    if o.parent is None:continue
                    k=int(o.name.split()[2])
                    p,r=matrix(frames()[t,n,f,0][k])
                    m=np.array(o.matrix_local)
                    peak=max(peak,np.abs(m[:3,:3].T-r).max(),np.abs(m[:3,3]-p).max())
                    checked+=1
    assert peak<.0001 and checked==9240,(peak,checked)
    print('Pursuit Blender pose parity',checked,'max matrix error',float(peak))
def run():
    if '--verify' in sys.argv:verify();return
    if '--render' in sys.argv:
        bpy.ops.wm.open_mainfile(filepath=str(BLEND));s=bpy.context.scene
        for f in ([75,79] if '--both' in sys.argv else [75]):
            if f==79:
                for t in range(2):
                    root=bpy.data.objects[name(t,0)+' root']
                    root.rotation_euler.z=radians((54,-49)[t])
                    root.location.y=(67,-67)[t]
                s.camera.data.lens=46
            s.frame_set(f)
            s.render.filepath=str(HERE/('PursuitClose%d.png'%f))
            bpy.ops.render.render(write_still=True)
        return
    s=world()
    build()
    for t in range(2):
        mats=materials(t)
        for n in range(3):group(s,t,n,mats)
    studio(s)
    s.frame_set(75)
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(BLEND),compress=True)
run()
