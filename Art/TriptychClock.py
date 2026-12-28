"""Background Blender authoring, reopening and first-person staging."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from TriptychFit import *
MASTER=HERE/'TriptychClock.blend'
TRACE={(int(k),int(f)):(float(a),float(b),int(c)) for k,f,a,b,c in [s.split() for s in (HERE/'TriptychTrace.txt').read_text().splitlines()]}
def setup(x,y):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    s=bpy.context.scene
    s.unit_settings.system='METRIC';s.unit_settings.scale_length=.01
    s.frame_start=1;s.frame_end=120
    s.render.fps=30;s.render.engine='CYCLES';s.render.threads_mode='FIXED';s.render.threads=1
    s.cycles.device='CPU';s.cycles.samples=7;s.cycles.use_denoising=True;s.cycles.max_bounces=3
    s.render.resolution_x=x;s.render.resolution_y=y;s.render.resolution_percentage=100
    s.render.image_settings.file_format='PNG'
    s.world=bpy.data.worlds.new('Night tarpaulin');s.world.color=(.013,.025,.052)
    s.view_settings.view_transform='AgX'
    return s
def link(d,p,target):
    o=bpy.data.objects.new(d.name,d)
    o.location=p
    o.rotation_euler=(V(target)-V(p)).to_track_quat('-Z','Y').to_euler()
    bpy.context.scene.collection.objects.link(o)
    return o
def light(label,p,size,energy,color,aim=(0,0,0)):
    d=bpy.data.lights.new(label,'AREA')
    d.shape='DISK';d.size=size;d.energy=energy;d.color=color
    return link(d,p,aim)
def camera(s,p,aim,size=None):
    d=bpy.data.cameras.new('Workbench' if size else 'Wide 94')
    d.clip_start=.01
    d.sensor_fit='HORIZONTAL'
    if size:d.type='ORTHO';d.ortho_scale=size
    else:d.angle=radians(94)
    s.camera=link(d,p,aim)
def lampcolor(k):
    return ('56efe9','ff6a23','c77dff','fff4a8','fff4a8','fff4a8')[k]
@lru_cache(None)
def swatch(v,key='',k=-1):
    c=tuple((x/3294.6 if x<=10 else ((x/255+.055)/1.055)**2.4)for x in v)+(1,)
    m=bpy.data.materials.new((name(k,' ')if k>=0 else 'Reference ') + key+bytes(v).hex())
    m.diffuse_color=c;m.use_nodes=True
    nd=m.node_tree.nodes.get('Principled BSDF').inputs
    nd['Base Color'].default_value=c
    nd['Roughness'].default_value=.215 if key in ['t','g','b','w'] else .417
    nd['Metallic'].default_value=.76 if key in ['t','g'] else .34 if key=='b'else .06
    if key=='l':
        nd['Emission Color'].default_value=c
        for f in range(1,121):
            nd['Emission Strength'].default_value=TRACE[k,f][2]*.118
            nd['Emission Strength'].keyframe_insert('default_value',frame=f)
    elif v[2]>220 and v[1]>180 and v[0]<140:
        nd['Emission Color'].default_value=c;nd['Emission Strength'].default_value=1.24
    return m
def jewels(k,scene,pos):
    make(k)
    group=bpy.data.collections.new(name(k,'assembly'));scene.collection.children.link(group)
    for part in ['base','dial']:
        label=name(k,part)
        pts=[];faces=[];mats=[];tags={}
        for title,h,vs,indices in library[label]:
            faces.extend([tuple(i+len(pts)for i in g)for g in indices])
            tags.setdefault(title,[]).extend(range(len(pts),len(pts)+len(vs)))
            pts+=vs;mats.extend([h]*len(indices))
        d=bpy.data.meshes.new(label);d.from_pydata(pts,[],faces)
        ids={}
        for g,h in zip(d.polygons,mats):
            if h not in ids:
                ids[h]=len(ids)
                d.materials.append(swatch(tuple(bytes.fromhex(lampcolor(k)))if h=='l'else palette(k)[h],h,k))
            g.material_index=ids[h]
        d.update()
        ob=bpy.data.objects.new(label,d)
        group.objects.link(ob)
        for h,ids in tags.items():ob.vertex_groups.new(name=h).add(ids,1.,'REPLACE')
        if part=='base':
            ob.matrix_world=pos;base=ob
        else:
            ob.parent=base
            for f in range(1,121):
                a,b,_=TRACE[k,f]
                ob.location=(0,0,b);ob.rotation_euler=(0,0,radians(a))
                ob.keyframe_insert('location',frame=f);ob.keyframe_insert('rotation_euler',frame=f)
def render(s,label):
    s.render.filepath=str(STAGE/(label+'.png'))
    bpy.ops.render.render(write_still=True)
def showroom():
    export()
    s=setup(1410,900)
    camera(s,(.01,-9,21),(0,0,0),16.7)
    for k in range(6):jewels(k,s,tr(((k%3-1)*5.35,2.72-5.44*(k//3),0)))
    light('Silk',(-6,-9,9),6,1210,(1,.903,.79))
    light('Softbox',(6,5,8),5,890,(.53,.81,1))
    light('Rim',(-5,6,2),3,640,(.57,.81,1))
    light('Amber',(8,-3,2),4,580,(1,.58,.29))
    bpy.ops.mesh.primitive_plane_add(size=40,location=(0,0,-.56))
    floor=bpy.context.object;floor.name='Study ground';floor.data.materials.append(swatch((16,30,47)))
    for t,f in [('Idle',1),('Seat',31),('Feed',45),('Rebound',61),('Cast',85),('Return',97)]:
        s.timeline_markers.new(t,frame=f)
    s.frame_set(48)
    bpy.ops.wm.save_as_mainfile(filepath=str(MASTER))
    if '--sheet'in sys.argv:render(s,'TriptychStudy')
def reopen():
    bpy.ops.wm.open_mainfile(filepath=str(MASTER))
    s=bpy.context.scene;peak=0
    for k in range(6):
        for part in ['base','dial']:
            n=name(k,part)
            d=bpy.data.objects[n].data
            assert len(mesh(n)[1])==sum(len(p.vertices)-2 for p in d.polygons)
    for f in range(1,121):
        s.frame_set(f)
        for k in range(6):
            turn,z,l=TRACE[k,f]
            mat=bpy.data.objects[name(k,'base')].matrix_world@tr((0,0,z),(0,turn,0))
            obs=bpy.data.objects[name(k,'dial')]
            peak=max(peak,max(abs(i-j)for a,b in zip(mat,obs.matrix_world)for i,j in zip(a,b)))
    print('Reopen PASS',len(TRACE),'poses maximum error',peak);assert peak<.0001
def dummy(n,mt):
    pts,cols=mesh(n)
    d=bpy.data.meshes.new(n)
    d.from_pydata(pts,[],polys(len(pts)));ids={}
    for p,c in zip(d.polygons,cols):
        if c not in ids:ids[c]=len(ids);d.materials.append(swatch(c))
        p.material_index=ids[c]
    d.update()
    ob=bpy.data.objects.new(n,d)
    bpy.context.scene.collection.objects.link(ob);ob.matrix_world=mt
def example(k,t=0,cast=-1):
    swatch.cache_clear()
    s=setup(1152,648)
    s.cycles.samples=4
    camera(s,(0,0,0),(1,0,0))
    light('Window',(-8,-15,13),42,10700,(1,.905,.72),(38,-8,-15))
    light('Rim',(58,-6,10),24,8700,(.51,.77,1),(37,-7,-14))
    light('Fire',(24,34,12),24,4200,(1,.62,.34),(49,8,-16))
    m,w,slot,g,arm,mag=pose(0,t,cast)
    jewels(k,s,m)
    prefix='argent_'+'gma'[k%3]+'_'
    for n,p in [('sleeve_left',arm),('shuttle',arm@tr((-21,0,6.62))),('meter',arm@tr((-16,0,6.82))),('hand_'+slot,w),('hand_right',g@tr((-6,4,-9))),('hand_trigger',g@tr((1,3.45,-5.8))),('distal',g@tr((4.02,.91,-3.06)))]:
        dummy(prefix+n,p)
    firing=g@V((-6,4,-9))
    armv=firing-V((6,28,-42))
    armr=tr(firing,(degrees(atan2(armv.z,hypot(armv.x,armv.y))),degrees(atan2(armv.y,armv.x)),0),max(.91,min(1.55,armv.length/32)))
    dummy(prefix+'sleeve_right',armr)
    if cast>=0:
        dummy(prefix+'hand_'+slot+'_index',w@tr((7,.55,3.2)))
        dummy(prefix+slot+'_flex',w@tr((7,.55,.23)))
    dummy('focus'+str(k+1),arm)
    dummy('kestrel_frame',g);dummy('kestrel_action',g);dummy('kestrel_mag',g@mag)
    # UE screen right is +Y. Blender cameras look along -Z with +Y up.
    mirror=bpy.data.objects.new('Handedness',None);s.collection.objects.link(mirror)
    for ob in list(s.objects):
        if ob.type=='MESH' and not ob.parent:ob.parent=mirror
    mirror.scale=(1,-1,1)
    s.frame_set(90 if cast>=0 else 31+round(30*t))
    render(s,'TriptychWrist'+str(k))
if __name__=='__main__':
    if '--author' in sys.argv:showroom()
    if '--reopen'in sys.argv:reopen()
    if '--examples'in sys.argv:
        for k in range(6):
            if '--reloads' in sys.argv and k<3:continue
            if '--one'in sys.argv and k!=int(sys.argv[-1]):continue
            if k<3:example(k,cast=k)
            else:example(k,t=[.205,.59,.638][k-3])
