"""Blender master and geometry proof. Run via Blender 5.3 with one CPU thread."""
import sys,os,zlib
from pathlib import Path
os.environ['OPENBLAS_NUM_THREADS']='1'
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from ZenithInsignia import *
import bpy,numpy as np
from functools import lru_cache
from mathutils import Vector,Matrix
from mathutils.bvhtree import BVHTree
SOURCE=next(q/'Content/Models' for q in HERE.parents if (q/'Content/Models/batt_monk_near_head.tri').is_file())
BLEND=HERE/'ZenithInsignia.blend'
PREFIX=['sight_bulwark','batt_harvester','batt_monk']
NAMES='thigh thigh upper upper torso head shin shin foot foot hand hand'.split()
SCALE=[1.22,.98,1.07]
PHASE=['Ward','Breach','Spent']
def asset(k,t,j):
    return '_'.join((PREFIX[k],['near','mid','far'][t],NAMES[j]))
def trace():
    for line in zlib.decompress((HERE/'ZenithTrace.z').read_bytes()).splitlines():
        q=list(map(float,line.split()))
        assert len(q)==97
        key=tuple(map(int,q[:3]))
        yield key,(tuple(map(int,q[3:5])),[q[i:i+4] for i in (5,9)],[q[i:i+7] for i in range(13,97,7)])
REPLAY=dict(trace())
assert len(REPLAY)==1350
@lru_cache(None)
def read(n):
    folder=OUT if n.startswith('zenith_') else SOURCE
    p=folder/(n+'.tri')
    d=np.loadtxt(p)
    assert d.shape[1]==12 and np.isfinite(d).all()
    a=d[:,3:].reshape(-1,3,3)[:,[0,2,1]]
    return d[:,:3].astype(np.uint8),a
def solve(x,y,z,p=0,a=0,r=0,s=1):
    return Matrix.Translation((x,y,z)) @ Matrix.Rotation(radians(a),4,'Z') @ Matrix.Rotation(-radians(p),4,'Y') @ Matrix.Rotation(-radians(r),4,'X') @ Matrix.Diagonal((1,1,s,1))
def sample(k,t,f):
    sig,wings,joints=REPLAY[k,t,f]
    bones=[solve(*q) for q in joints]
    return sig,bones,[bones[4]]+[bones[4] @ solve(x,y,z,r=r)for x,y,z,r in wings]
def moved(points,m):
    d=np.array(m)
    return points @ d[:3,:3].T+d[:3,3]
@lru_cache(None)
def faces(n):return np.arange(n*3).reshape(-1,3).tolist()
def tree(arr):
    return BVHTree.FromPolygons(arr.reshape(-1,3).tolist(),faces(len(arr)),all_triangles=True)
def check():
    generate()
    for k in range(3):
        parts=[]
        for j in range(3):
            key=name(k,j)
            ink,a=read(key)
            src=list(triangles(library[key]))
            assert len(src)==len(a) and len(set(map(tuple,ink)))<=8
            assert np.array_equal(ink,[list(bytes.fromhex(PALETTES[k][c]))for c,*_ in src])
            assert np.max(abs(a-np.array([v for _,*v in src])))<.000501
            assert np.any(ink[:,0]==255)
            assert np.all(ink[ink[:,0]==255]==(255,53,92))
            parts.append(a)
        assert set(map(tuple,parts[1].reshape(-1,3)*[1,-1,1]))==set(map(tuple,parts[2].reshape(-1,3)))
        blocked=0;total=0;height=0;width=0
        armhits=0;packhits=0;winghits=0;headhits=0;openlit=[]
        for t in range(3):
            torso=tree(read(asset(k,t,4))[1])
            assert tree(parts[0]).overlap(torso),'backplate unseated'
            for f in range(1,151):
                sig,bones,rig=sample(k,t,f)
                actual=[moved(q,r)for q,r in zip(parts,rig)]
                combined=np.vstack(actual)
                height=max(height,(85+combined[:,:,2].max())*SCALE[k])
                width=max(width,np.abs(combined[:,:,1]).max()*SCALE[k])

                if (f-1)%3:continue
                b=[tree(q)for q in actual]
                if b[1].overlap(b[2]):winghits+=1
                if t==0:
                    face=tree(moved(read(asset(k,t,5))[1],bones[5]))
                    if any(ff.overlap(face)for ff in b):
                        if not headhits:print('head',k,t,f,[len(ff.overlap(face))for ff in b])
                        headhits+=1
                for j in ((2,3,10,11) if t==0 else (2,3)):
                    arm=tree(moved(read(asset(k,t,j))[1],bones[j]))
                    if any(wing.overlap(arm)for wing in b[1:]):armhits+=1
                    if b[0].overlap(arm):
                        if packhits<4:print('Pack',f,j,parts[0][b[0].overlap(arm)[0][0]])
                        packhits+=1
                # A disk sampled around the shared head target must be unobstructed.
                for d in (240,800,3000):
                    for yaw in (-45,0,45):
                        start=Vector((d*cos(radians(yaw)),d*sin(radians(yaw)),166/SCALE[k]-85))
                        for yy,zz in [(0,0),(-13,0),(13,0),(0,-13),(0,13)]:
                            delta=Vector((0,yy,79+zz))-start
                            if any(q.ray_cast(start,delta.normalized(),delta.length)[0] is not None for q in b):blocked+=1
                            total+=1
        print(FAMILIES[k],int(height),'cm max,',round(width,2),'half width, blocked',blocked,'/',total,'contacts arms / mount / wings / head',armhits,packhits,winghits,headhits,flush=True)
        assert height<307 and width<95 and blocked==0 and not (winghits or armhits or packhits or headhits)
def tint(key):
    return tuple((v/255/12.92 if v<=10 else ((v/255+.055)/1.055)**2.4)for v in key)+(1.,)
@lru_cache(None)
def material(rgb,k):
    m=bpy.data.materials.new(('Pulse '+FAMILIES[k]) if k>=0 else '%02x%02x%02x'%rgb)
    m.use_nodes=True
    nd=m.node_tree.nodes.get('Principled BSDF').inputs
    color=tint(rgb)
    nd['Base Color'].default_value=color
    nd['Roughness'].default_value=.34
    nd['Metallic'].default_value=.63 if max(rgb)<220 else .27
    if k>=0:
        for f in range(1,151):
            (state,level),_,_=REPLAY[k,0,f]
            light=[LIGHT[k],'f3ffdb','ff6b35'][state]
            nd['Emission Color'].default_value=tint(bytes.fromhex(light))
            nd['Emission Strength'].default_value=level/6
            for p in ['Emission Color','Emission Strength']:nd[p].keyframe_insert('default_value',frame=f)
    elif rgb[0]==255:
        nd['Emission Color'].default_value=color
        nd['Emission Strength'].default_value=2.8
    return m
def create(n,k,collection):
    rgb,points=read(n)
    me=bpy.data.meshes.new(n)
    if k<0:me.from_pydata(points.reshape(-1,3).tolist(),[],faces(len(points)))
    else:
        # Keep the original profile rings and quads editable in Blender.
        pts=[];loops=[];mats=[]
        for _,m,q,p in library[n]:
            loops.extend([tuple(i+len(pts)for i in t)for t in p])
            pts.extend(q);mats.extend([tuple(bytes.fromhex(PALETTES[k][m]))]*len(p))
        me.from_pydata(pts,[],loops);rgb=mats
    colors={}
    for p,c in zip(me.polygons,rgb):
        col=tuple(map(int,c))
        if col not in colors:
            colors[col]=len(colors)
            me.materials.append(material(col,k if col[0]==255 else -1))
        p.material_index=colors[col]
    me.update()
    obj=bpy.data.objects.new(n,me)
    collection.objects.link(obj)
    return obj
def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    sc=bpy.context.scene
    sc.name='Vigil / the three sentinels'
    sc.frame_end=150;sc.render.fps=30;sc.render.engine='CYCLES'
    sc.cycles.device='CPU';sc.cycles.samples=5;sc.cycles.use_denoising=True
    sc.render.resolution_x=1536;sc.render.resolution_y=720
    sc.render.resolution_percentage=100;sc.render.film_transparent=False
    sc.world=bpy.data.worlds.new('Blue slate');sc.world.color=(.014,.024,.045)
    sc.view_settings.view_transform='AgX'
    sc.view_settings.look='AgX - Medium High Contrast'
    def link(n,data,p,aim):
        obj=bpy.data.objects.new(n,data);sc.collection.objects.link(obj)
        obj.location=p;obj.rotation_euler=(Vector(aim)-Vector(p)).to_track_quat('-Z','Y').to_euler()
        return obj
    eye=bpy.data.cameras.new('Formation')
    eye.type='ORTHO';eye.ortho_scale=702;eye.clip_end=3000
    sc.camera=link('Formation',eye,(940,-240,228),(0,0,139))
    for n,p,size,color,power in [
      ('Softbox',(470,-230,460),460,(1,.79,.66),4200000),
      ('Fill',(300,400,275),450,(.5,.76,1),3550000),
      ('Rim',(-245,-40,387),330,(.59,.76,1),6150000)]:
        light=bpy.data.lights.new(n,'AREA')
        light.energy=power*.78;light.color=color;light.shape='DISK';light.size=size
        link(n,light,p,(0,0,127))
    for k,n in enumerate(FAMILIES):
        c=bpy.data.collections.new(n.title());sc.collection.children.link(c)
        root=bpy.data.objects.new('Host '+n,None);c.objects.link(root)
        root.location=(0,(k-1)*216,85*SCALE[k])
        root.scale=(SCALE[k],)*3
        host=[create(asset(k,0,j),-1,c)for j in range(12)]
        gear=[create(name(k,j),k,c)for j in range(3)]
        for ob in host:ob.parent=root
        for ob in gear:ob.parent=host[4]
        for f in range(1,151):
            sig,bones,rig=sample(k,0,f)
            for ob,m in zip(host+gear,bones+[bones[4].inverted()@q for q in rig]):
                ob.matrix_basis=m
                for path in ('location','rotation_euler','scale'):ob.keyframe_insert(path,frame=f)
    for f,n in [(1,'Latched'),(31,'Rupture'),(44,'Exposed'),(139,'Spent')]:
        sc.timeline_markers.new(n,frame=f)
    sc.frame_set(8)
    bpy.ops.wm.save_as_mainfile(filepath=str(BLEND))
def reopen():
    bpy.ops.wm.open_mainfile(filepath=str(BLEND))
    sc=bpy.context.scene
    worst=0
    for f in [1,8,31,44,80,120,135,150]:
        sc.frame_set(f)
        for k in range(3):
            for j,pose in enumerate(sample(k,0,f)[2]):
                ob=bpy.data.objects[name(k,j)]
                expect=ob.parent.parent.matrix_world@pose
                error=max(abs(x-y)for a,b in zip(expect,ob.matrix_world)for x,y in zip(a,b))
                worst=max(worst,error)
    print('Reopen max transform delta',worst,flush=True);assert worst<.001
    if '--render' in sys.argv:
        for phase,f in zip(PHASE,[7,73,150]):
            sc.frame_set(f)
            sc.render.filepath=str(HERE/('Zenith'+phase+'.png'))
            bpy.ops.render.render(write_still=True)
if __name__=='__main__':
    if '--render' not in sys.argv:
        check()
        if '--check'not in sys.argv:build()
    if '--check'not in sys.argv:reopen()
