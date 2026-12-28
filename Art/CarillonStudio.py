"""Blender 5.3 editable scene, animated gauges, studio camera and portrait lights."""
from pathlib import Path
import bpy,sys,math
from mathutils import Vector
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Carillon import *
import CarillonCheck
blend=HERE/'Carillon.blend'
def mat(i,key):
    label='Carillon'+' / '+key.title()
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
    metal=key in ('bronze','stone','gold','ultra')
    glass=key in ('glass','cup','nebula')
    glow=key in ('lamp','note','sun')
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
        bs.inputs['Emission Strength'].default_value=2.6 if key in ('rose','coal') else 1.34
    if not soft and not glow:
        edge=tree.nodes.new('ShaderNodeBevel')
        edge.location=(-325,-134);edge.samples=3
        edge.inputs['Radius'].default_value=.19 if glass else .39 if metal else .45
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
def init():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    pref=bpy.context.preferences
    pref.filepaths.save_version=0
    pref.edit.use_global_undo=False
    s=bpy.context.scene
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01;s.unit_settings.length_unit='CENTIMETERS'
    s.frame_start=1;s.frame_end=240;s.render.fps=30
    s.render.threads_mode='FIXED';s.render.threads=2
    s.render.engine='CYCLES'
    s.cycles.device='CPU';s.cycles.samples=12;s.cycles.max_bounces=3;s.cycles.seed=247
    s.cycles.use_denoising=True
    s.render.resolution_x=1008;s.render.resolution_y=1152
    s.render.resolution_percentage=100
    s.render.image_settings.file_format='PNG'
    s.render.image_settings.color_mode='RGBA'
    s.render.film_transparent=True
    s.view_settings.view_transform='AgX'
    s.view_settings.look='AgX - Medium High Contrast';s.view_settings.exposure=.22
    s.world=bpy.data.worlds.new('Concert hall')
    s.world.color=(.105,.128,.18)

    return s
def collection(s,name):
    c=bpy.data.collections.new(name);s.collection.children.link(c);return c
def aim(o,p,t):
    o.location=p
    o.rotation_euler=(Vector(t)-Vector(p)).to_track_quat('-Z','Y').to_euler()
def studio(s):
    c=collection(s,'05   |   Concert hall')
    view=bpy.data.cameras.new('Box seat')
    o=bpy.data.objects.new('Conductor',view)
    c.objects.link(o);s.camera=o
    aim(o,(938,-417,185),(0,0,239))
    view.lens=55;view.clip_end=5000
    for k,p,light,col,size in [('Dawn',(521,-520,593),12100000,(1,.74,.48),422),
                              ('Moon',(263,641,307),9800000,(.4,.72,1),314),
                              ('Rim',(-610,313,778),26600000,(1,.71,.43),320),
                              ('Kick',(-300,-468,40),8500000,(.3,.48,1),280)]:
        lamp=bpy.data.lights.new(k,'AREA')
        l=bpy.data.objects.new(k,lamp);c.objects.link(l);aim(l,p,(0,0,257))
        lamp.energy=light;lamp.color=col;lamp.shape='DISK';lamp.size=size
def create(s):
    chassis=collection(s,'01   |   Chapel')
    bells=collection(s,'02   |   Belfry')
    legs=collection(s,'03   |   Gait')
    arms=collection(s,'04   |   Conductors')
    def mesh(n,c=chassis,parent=None,pos=None):
        key='carillon_'+n
        m=partmesh(0,key,parent,c,models[key])
        m.location=sub(P[n],P['hull']) if pos is None else pos
        return m
    hull=mesh('hull',pos=P['hull'])
    rotor=mesh('crown',bells,hull)
    mesh('spire',bells,hull)
    for j in range(3):
        a=tau*j/3
        bell=mesh('bell',bells,rotor,polar(123,a,51))
        bell.rotation_euler.z=a
    pend=mesh('pendulum',chassis,hull)
    plate=mesh('plate',chassis,hull)
    batons=[mesh('arm_l',arms,hull),mesh('arm_r',arms,hull)]
    limbs=[]
    for j in range(4):
        a=pi/4+j*pi/2
        hip=mesh('leg',legs,hull,polar(56*sqrt(2),a,-30))
        hip.rotation_euler.z=a
        shin=mesh('foot',legs,hip,P['foot'])
        limbs.append((hip,shin))
    for k in range(241):
        f=k+1;t=k/30
        walk=tau*t*.75
        bob=4.5*cos(walk*2)
        hull.location.z=200+bob;hull.keyframe_insert(data_path='location',frame=f)
        def angle(o,i,a):
            o.rotation_euler[i]=a;o.keyframe_insert(data_path='rotation_euler',index=i,frame=f)
        angle(pend,0,radians(26)*sin(walk))
        angle(rotor,2,-.71+t*tau/8)
        for j,(hip,shin) in enumerate(limbs):
            lift=18*max(0,sin(walk+j*pi))**2
            a=math.atan2(58,94)-math.asin((58+bob-lift)/math.hypot(94,58))
            angle(hip,1,-a);angle(shin,1,a)
        for side,o in zip(sides,batons):
            drive=.5+.5*sin(walk+side*1.52)
            angle(o,1,radians(20-34*drive))
            angle(o,2,side*radians(44-10*drive))
    for frame,name in [(1,'Opening'),(11,'Port'),(31,'Starboard'),(81,'Peal'),(161,'Echo')]:
        s.timeline_markers.new(name,frame=frame)
    s.frame_set(11)
    return hull
def validate():
    s=bpy.context.scene
    nodes=[o for o in s.objects if o.type=='MESH']
    assert len(nodes)==18,len(nodes)
    seen=set()
    for o in nodes:
        key=o['source']
        if key in seen:continue
        seen.add(key)
        rows=(OUT/key).read_text().splitlines()
        assert len(o.data.polygons)==len(rows)
        for p,r in zip(o.data.polygons,rows):
            rgb,*vertices=r.split()
            row=r.split()
            assert list(o.data.materials[p.material_index]['rgb'])==list(map(int,row[:3]))
            x,y,z=p.vertices
            assert max(abs(a-float(b)) for a,b in zip([v for i in (x,z,y) for v in o.data.vertices[i].co],row[3:]))<.00009
    low=999;high=0
    for f in range(1,242):
        s.frame_set(f)
        for o in nodes:
            if 'foot' in o.name:
                sole=(o.matrix_world@Vector((32,0,-112))).z
                low=min(low,sole);high=max(high,sole)
                assert abs(o.matrix_world.to_3x3()[2][0])<.0001
            if 'bell' in o.name:
                d=o.matrix_world.translation-bpy.data.objects['carillon_crown'].matrix_world.translation
                assert abs(math.hypot(d.x,d.y)-123)<.0001 and abs(d.z-51)<.0001
    assert low>-.01 and high<18.01
    print('Verified',len(seen),'source meshes, 241 frames, sole lift',low,high)
def main():
    build()
    if '--verify' in sys.argv:
        bpy.ops.wm.open_mainfile(filepath=str(blend))
        validate()
        return
    write();s=init()
    hull=create(s);studio(s)
    s.render.resolution_x=1312;s.render.resolution_y=1440
    s.render.filepath='//CarillonHero.png'
    bpy.context.view_layer.objects.active=hull
    hull.select_set(True)
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type=='VIEW_3D':
                v=area.spaces.active;v.clip_end=5000;v.region_3d.view_distance=850
                v.region_3d.view_location=(0,0,250)
                v.shading.color_type='MATERIAL';v.overlay.show_floor=False
    bpy.ops.wm.save_as_mainfile(filepath=str(blend),compress=True)
    if '--render' in sys.argv:bpy.ops.render.render(write_still=True)
if __name__=='__main__':main()



