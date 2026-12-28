"""Tandem companion rig, Blender studio lighting and native replay verifier."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy
from TandemChecks import *
OUTPUT=HERE/'TandemFlight.blend'
ROLE=('Finch','Cradle')
SIGNAL=['6efffb','84ffbb','ffdd61','c7faff','ff6037']
def tint(key):
    return tuple((v/255/12.92 if v<=10 else ((v/255+.055)/1.055)**2.4)for v in bytes.fromhex(key))+(1,)
@lru_cache(None)
def material(k,m):
    names=['Obsidian','Carbon','Brushed','Ceramic','Fleet','Alloy','Accent','Enamel','Inlay','Status']
    d=bpy.data.materials.new(ROLE[k]+' / '+names['pibwrgcesl'.index(m)])
    d.use_nodes=True
    nd=d.node_tree.nodes.get('Principled BSDF').inputs
    color=tint(PAINT[k][m])
    d.diffuse_color=color
    nd['Base Color'].default_value=color
    nd['Roughness'].default_value=.22 if m in 'wre' else .32 if m in 'gib' else .43
    nd['Metallic'].default_value=.81 if m in 'sbig' else .34 if m in 're' else .19
    if m=='l':
        nd['Base Color'].default_value=(.018,.024,.029,1)
        for f in range(1,181):
            (state,level),_,_=TRACE[k,f]
            light=SIGNAL[k if not state else state+1]
            nd['Emission Color'].default_value=tint(light)
            nd['Emission Strength'].default_value=level*.2
            for p in ['Emission Color','Emission Strength']:nd[p].keyframe_insert('default_value',frame=f)
    return d
def create(k,j,collection):
    n=name(k,j)
    me=bpy.data.meshes.new(n)
    pts=[];loops=[];mats=[];groups=[]
    for label,m,q,p in library[n]:
        loops.extend([tuple(i+len(pts)for i in t)for t in p])
        groups.append((label,list(range(len(pts),len(pts)+len(q)))))
        pts.extend(q);mats.extend([m]*len(p))
    me.from_pydata(pts,[],loops)
    colors={}
    for p,col in zip(me.polygons,mats):
        if col not in colors:
            colors[col]=len(colors)
            me.materials.append(material(k,col))
        p.material_index=colors[col]
    me.update()
    obj=bpy.data.objects.new(n,me)
    collection.objects.link(obj)
    for label,ids in groups:
        gr=obj.vertex_groups.get(label)or obj.vertex_groups.new(name=label)
        gr.add(ids,1.,'REPLACE')
    return obj
def setup(k):
    sc=bpy.context.scene
    sc.name=ROLE[k]+' / tool actuation'
    sc.frame_end=180;sc.render.fps=30;sc.render.engine='CYCLES'
    sc.cycles.device='CPU';sc.cycles.samples=10;sc.cycles.use_denoising=True
    sc.render.resolution_x=1200;sc.render.resolution_y=768
    sc.render.resolution_percentage=100;sc.render.film_transparent=True
    sc.world=bpy.data.worlds.new('Hangar '+ROLE[k])
    sc.world.color=(.08,.092,.165)
    sc.view_settings.view_transform='AgX'
    sc.view_settings.look='AgX - Medium High Contrast'
    def link(n,data,p,aim):
        obj=bpy.data.objects.new(n,data);sc.collection.objects.link(obj)
        obj.location=p;obj.rotation_euler=(Vector(aim)-Vector(p)).to_track_quat('-Z','Y').to_euler()
        return obj
    for cue,p,span in [('Quarter',(376,-294,137 if k==0 else 104),174),('Front',(390,0,28),169),
                       ('Top',(1,0,420),209),('Rear',(-310,212,148),184),('Tool',(390,-123,-89),134)]:
        eye=bpy.data.cameras.new(cue)
        eye.type='ORTHO';eye.ortho_scale=span;eye.clip_end=3000
        loc=(11,0,-6) if cue=='Tool'else (-1,0,1 if k==0 else -8)
        cam=link(ROLE[k]+' '+cue,eye,p,loc)
        if cue=='Quarter':sc.camera=cam
    for n,p,size,color,power in [
      ('Key',(175,-162,235),145,(1,.84,.69),584000),
      ('Fill',(230,168,63),198,(.7,.85,1),283000),
      ('Floor',(65,-93,-174),178,(.46,.72,1),135000),
      ('Edge',(-186,-62,120),93,(.63,.87,1),610000),
      ('Kick',(-82,130,75),94,(1,.62,.26),372000)]:
        light=bpy.data.lights.new(n,'AREA')
        light.energy=power;light.color=color;light.shape='DISK';light.size=size
        link(n,light,p,(0,0,0))
    c=bpy.data.collections.new(ROLE[k]);sc.collection.children.link(c)
    parts=[]
    for j,_ in enumerate(NAMES[k]):
        ob=create(k,j,c)
        t=int(TRACE[k,1][2][j][0])
        if t>=0:ob.parent=parts[t]
        parts.append(ob)
    tip=bpy.data.objects.new(ROLE[k]+' socket',None)
    tip.empty_display_size=.86;tip.empty_display_type='SPHERE'
    c.objects.link(tip);tip.parent=parts[1]
    tip.location=(TRACE[k,1][1][0],0,0)
    for f in range(1,181):
        _,_,d=TRACE[k,f]
        for ob,row in zip(parts,d):
            # Euler keyframes keep the rotors continuous even across wrapped yaw.
            ob.location=row[1:4]
            r=Vector(tuple(map(radians,(-row[6],-row[4],row[5]))))
            if f>1:
                for i in range(3):r[i]+=tau*round((ob.rotation_euler[i]-r[i])/tau)
            ob.rotation_euler=r
            ob.keyframe_insert('location',frame=f);ob.keyframe_insert('rotation_euler',frame=f)
    for f,n in [(1,'Station'),(30,'Cruise'),(48,'Deploy'),(75,'Channel'),(100,'Withdraw'),(122,'Impact'),(150,'Salute')]:
        sc.timeline_markers.new(n,frame=f)
    sc.frame_set(79)
def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    generate()
    for k in range(2):
        if k:bpy.context.window.scene=bpy.data.scenes.new(ROLE[k])
        setup(k)
    bpy.context.window.scene=next(s for s in bpy.data.scenes if s.name.startswith('Finch'))
    bpy.ops.wm.save_as_mainfile(filepath=str(OUTPUT))
def reopen():
    bpy.ops.wm.open_mainfile(filepath=str(OUTPUT))
    worst=0;count=0
    for k in range(2):
        sc=next(s for s in bpy.data.scenes if s.name.startswith(ROLE[k]))
        bpy.context.window.scene=sc
        for j,_ in enumerate(NAMES[k]):
            ob=bpy.data.objects[name(k,j)]
            me=ob.data
            assert len(read(ob.name)[1])==sum(len(p.vertices)-2 for p in me.polygons)
            assert all(len(x.polygons)>0 for x in [me])
        for f in range(1,181):
            sc.frame_set(f)
            rig=matrices(k,f)
            for j,m in enumerate(rig):
                actual=bpy.data.objects[name(k,j)].matrix_world
                worst=max(worst,max(abs(a-b)for p,q in zip(m,actual)for a,b in zip(p,q)))
                count+=1
            tip=rig[1] @ Vector((TRACE[k,f][1][0],0,0))
            pos=bpy.data.objects[ROLE[k]+' socket'].matrix_world.translation
            worst=max(worst,(tip-pos).length)
    print('Native/Blender verified',count,'joints and 360 beam origins. Worst error',worst,flush=True);assert worst<.0008
def render():
    for k in range(2):
        sc=next(s for s in bpy.data.scenes if s.name.startswith(ROLE[k]))
        bpy.context.window.scene=sc
        shots=[('Hero','Quarter',76),('Flight','Front',30),('Top','Top',5),('Rear','Rear',159),('Salute','Front',148),('Tools','Tool',82)]
        for badge,c,f in shots:
            if any('--'+b in sys.argv for b,*_ in shots)and '--'+badge not in sys.argv:continue
            sc.camera=bpy.data.objects[ROLE[k]+' '+c]
            if '--small' in sys.argv:
                sc.render.resolution_percentage=53;sc.cycles.samples=4
            sc.frame_set(f)
            sc.render.filepath=str(HERE/('Tandem'+ROLE[k]+badge+'.png'))
            bpy.ops.render.render(write_still=True,scene=sc.name)
if __name__=='__main__':
    if '--render' not in sys.argv and '--verify'not in sys.argv:build()
    reopen()
    if '--render' in sys.argv:render()
