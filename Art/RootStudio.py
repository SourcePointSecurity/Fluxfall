"""Blender 5.3 editable scene, six articulated petals, studio camera and portrait lights."""
from pathlib import Path
import bpy,sys,math
from mathutils import Vector
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Rootwake import *
import RootCheck
blend=HERE/'Rootwake.blend'
def mat(i,key):
    label='Rootwake'+' / '+key.title()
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
    metal=key in ('leaf','gold')
    glass=key in ('ruby','amber')
    glow=key in ('lamp','note','sun','sap')
    soft=key in ('ink','wood')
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
    s.cycles.device='CPU';s.cycles.samples=8;s.cycles.max_bounces=3;s.cycles.seed=247
    s.cycles.use_denoising=True
    s.render.resolution_x=1008;s.render.resolution_y=1152
    s.render.resolution_percentage=100
    s.render.image_settings.file_format='PNG'
    s.render.image_settings.color_mode='RGBA'
    s.render.film_transparent=True
    s.view_settings.view_transform='AgX'
    s.view_settings.look='AgX - Medium High Contrast';s.view_settings.exposure=.22
    s.world=bpy.data.worlds.new('Greenhouse')
    s.world.color=(.105,.128,.18)

    return s
def collection(s,name):
    c=bpy.data.collections.new(name);s.collection.children.link(c);return c
def aim(o,p,t):
    o.location=p
    o.rotation_euler=(Vector(t)-Vector(p)).to_track_quat('-Z','Y').to_euler()
def studio(s):
    c=collection(s,'05   |   Greenhouse')
    view=bpy.data.cameras.new('Hothouse')
    o=bpy.data.objects.new('Gardener',view)
    c.objects.link(o);s.camera=o
    aim(o,(1094,-505,198),(32,0,247))
    view.lens=60;view.clip_end=5000
    for k,p,light,col,size in [('Dawn',(521,-520,593),12100000,(1,.74,.48),422),
                              ('Moon',(263,641,307),9800000,(.4,.72,1),314),
                              ('Rim',(-610,313,778),26600000,(1,.71,.43),320),
                              ('Kick',(-300,-468,40),8500000,(.3,.48,1),280)]:
        lamp=bpy.data.lights.new(k,'AREA')
        l=bpy.data.objects.new(k,lamp);c.objects.link(l);aim(l,p,(0,0,257))
        lamp.energy=light;lamp.color=col;lamp.shape='DISK';lamp.size=size

from mathutils import Matrix
from RootRelic import seed
from math import sin,cos,pi
parent=[None,0,0]+[1]*6+[0,9,0,11]+[v for j in range(4) for v in (0,13+j*2)]
def curve(f,*values):
    for (i,a),(j,b) in zip(values,values[1:]):
        if f<=j:
            t=max(0,(f-i)/(j-i))
            return a+(b-a)*t*t*(3-2*t)
    return values[-1][-1]
def act(f):
    sink=curve(f,(1,-547),(12,-430),(27,0),(211,0),(221,-37),(240,-547))
    pitch=curve(f,(1,0),(28,11),(43,0),(68,0),(81,62),(104,58),(117,10),(129,0),(144,0),(151,38),(157,62),(201,56),(215,0))
    def strike(k):return curve(k,(1,-.7),(33,.5),(55,0),(81,1),(90,.96),(98,-1),(103,-.95),(120,0),(145,.34),(154,1),(170,.83),(181,-1),(194,-.8),(213,0),(232,-.8))
    phase=f*pi/16
    walk=curve(f,(1,0),(25,0),(39,1),(64,1),(79,0),(108,0),(123,1),(138,1),(153,0))
    bob=curve(f,(1,-6),(28,7),(35,-5),(45,0),(90,6),(99,-7),(112,0),(151,5),(159,-5),(167,7),(181,-8),(191,-4),(200,5),(213,-8))
    return dict(sink=sink,arm=(strike(f),strike(f-4)),roll=7*sin(phase*.36),pitch=pitch,
        lift=15*walk*sin(phase)**3,stride=6*walk*cos(phase),bob=bob*(1-walk)+5*walk*cos(2*phase),
        aim=11*sin(.35*phase),tilt=-7+5*cos(.44*phase),retract=curve(f,(1,0),(153,0),(157,9),(164,0),(172,5),(180,0)))
def matrices(f):
    out=[]
    for n,p,t,turn in pose(**act(f)):
        m=Matrix.Identity(3)
        for i,a in t:m=Matrix.Rotation(a,3,'XYZ'[i])@m
        mat=m.to_4x4();mat.translation=p
        out.append(mat)
    return out
def create(s):
    groups=[collection(s,n) for n in ('01   |   Seed vault','02   |   Six jaws','03   |   Sickles','04   |   Walking roots')]
    pieces=[]
    for j,(n,p,t,turn) in enumerate(pose()):
        key='rootwake_'+n
        col=groups[0 if j==0 else 1 if j<9 else 2 if j<13 else 3]
        obj=partmesh(0,key,None if not j else pieces[parent[j]],col,models[key])
        obj['piece']=j
        obj.rotation_mode='QUATERNION'
        pieces.append(obj)
    prev={}
    for f in range(1,241):
        mats=matrices(f)
        for j,obj in enumerate(pieces):
            mat=mats[j] if j==0 else mats[parent[j]].inverted()@mats[j]
            q=mat.to_quaternion()
            if j in prev and prev[j].dot(q)<0:q.negate()
            prev[j]=q
            obj.rotation_quaternion=q
            obj.location=mat.translation
            if not j or j==2 or f==1:obj.keyframe_insert(data_path='location',frame=f)
            if j:obj.keyframe_insert(data_path='rotation_quaternion',frame=f)
    for frame,name in [(1,'Burrow'),(28,'Erupt'),(45,'March'),(68,'Expose nectar'),(81,'Six petals'),(91,'Wind up'),(98,'Rake'),(129,'Curl'),(157,'Heart stagger'),(181,'Slam'),(213,'Wilt')]:
        s.timeline_markers.new(name,frame=frame)
    bonus=collection(s,'06   |   Relic 15   |   Hidden')
    relic=partmesh(0,'Relic 15',None,bonus,seed())
    del relic['source']
    bonus.hide_viewport=True;bonus.hide_render=True
    s.frame_set(81)
    return pieces[0]
def verify():
    s=bpy.context.scene
    pieces=sorted([o for o in s.objects if 'piece' in o],key=lambda x:x['piece'])
    assert len(pieces)==21
    cnt=sec=0
    seen=set()
    for o in pieces:
        mesh=o.data
        cnt+=len(mesh.polygons);sec+=len(mesh.materials)
        key=o['source']
        if key in seen:continue
        seen.add(key)
        rows=(OUT/key).read_text().splitlines()
        assert len(rows)==len(mesh.polygons)
        for face,row in zip(mesh.polygons,rows):
            swatch=mesh.materials[face.material_index]['rgb']
            assert list(swatch)==list(map(int,row.split()[:3]))
            ijk=face.vertices
            pts=[mesh.vertices[i].co for i in (ijk[0],ijk[2],ijk[1])]
            assert max(abs(a-b) for a,b in zip([v for p in pts for v in p],map(float,row.split()[3:])))<.0001
            assert face.area>1e-6
    err=0
    for f in range(1,241):
        s.frame_set(f)
        for o,m in zip(pieces,matrices(f)):
            err=max(err,max(abs(a-b) for r1,r2 in zip(o.matrix_world,m) for a,b in zip(r1,r2)))
    assert err<.001 and len(seen)==8
    print('Readback',len(seen),'files',cnt,'tris',sec,'sections',len(pieces),'pieces 240 poses max error',err)
def main():
    build()
    if '--verify' in sys.argv:
        bpy.ops.wm.open_mainfile(filepath=str(blend))
        verify()
        return
    write()
    s=init()
    hull=create(s);studio(s)
    s.render.resolution_x=1248;s.render.resolution_y=1152
    s.render.filepath='//RootHero.png'
    bpy.context.view_layer.objects.active=hull
    hull.select_set(True)
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type=='VIEW_3D':
                v=area.spaces.active;v.clip_end=5000;v.region_3d.view_distance=860
                v.region_3d.view_location=(0,0,250)
                v.shading.color_type='MATERIAL';v.overlay.show_floor=False
    bpy.ops.wm.save_as_mainfile(filepath=str(blend),compress=True)
    if '--render' in sys.argv:bpy.ops.render.render(write_still=True)
if __name__=='__main__':main()

