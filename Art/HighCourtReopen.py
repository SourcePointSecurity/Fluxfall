"""Reopen the packed Blender source, check its data or make a new render.

Use --check for the indexed meshes and a cross-section of keys, --full
for every key. Optional still arguments are ID.frame or ID.frame.lens,
where lens is portrait, reverse or detail. Add --preview for quick proofs.
"""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
import bpy
from HighcourtTimeline import *
from HighcourtPortfolio import album,inspect_png,verify as check_portfolio

args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
all_frames='--full' in args
scenes={s['Identity']:s for s in bpy.data.scenes if 'Identity' in s}
overview=next(s for s in bpy.data.scenes if s.get('Authoring')=='Highcourt overview')
PROOF.mkdir(parents=True,exist_ok=True)

def set_scene(s):
    if bpy.context.window and bpy.context.window.scene!=s:bpy.context.window.scene=s
def output(s,name):
    path=PROOF/(name+'.png')
    if '--folio' in args and name!='HighcourtCast':
        path=PROOF/'HighcourtPortraits'/path.name
        path.parent.mkdir(exist_ok=True)
        if '--resume' in args and path.is_file() and inspect_png(path):
            print('Already captured',path.name,flush=True)
            return
    s.render.filepath=str(path)
    bpy.ops.render.render(write_still=True,scene=s.name)
    assert path.stat().st_size>4096
    if '--folio' in args and name!='HighcourtCast':assert inspect_png(path),path
    print('Rendered',path,flush=True)
def still(i,frame,angle='portrait'):
    s=scenes[i]
    assert 1<=frame<=FRAMES and angle in ('portrait','reverse','detail')
    set_scene(s)
    s.render.threads_mode='FIXED'
    s.render.threads=3
    if '--folio' in args:
        s.render.resolution_x=s.render.resolution_y=1920
        s.cycles.samples=10
        s.cycles.adaptive_threshold=.06
    elif '--preview' in args:
        s.render.resolution_x=s.render.resolution_y=720
        s.cycles.samples=6
        s.cycles.adaptive_threshold=.08
    elif '--medium' in args:
        s.render.resolution_x=s.render.resolution_y=1152
        s.cycles.samples=15
    lens={'portrait':'Full action','reverse':'Armor back','detail':'Detail'}[angle]
    s.camera=next(o for o in s.objects if o.type=='CAMERA' and o.get('Lens')==lens)
    s.frame_set(frame)
    output(s,f'Highcourt{i:02d}_{frame:03d}_{angle}')
def geometry(m,rgb,xyz,check_uv=False):
    n=len(xyz)
    assert len(m.polygons)==n and len(m.loops)==3*n and m['Faces']==n,m.name
    points=np.empty((len(m.vertices),3),'f')
    indices=np.empty((n,3),'i')
    inks=np.empty(n,'i')
    m.vertices.foreach_get('co',points.ravel())
    m.loops.foreach_get('vertex_index',indices.ravel())
    m.polygons.foreach_get('material_index',inks)
    raw=points[indices]
    assert np.max(np.abs(raw-.01*xyz))<.000002,m.name
    pin=np.array([list(bytes.fromhex(c['Pigment'])) for c in m.materials],dtype='u1')
    assert (pin[inks]==rgb).all(),m.name
    if check_uv:
        assert len(m.uv_layers)==2
        i=int(m.name[4:6])
        pitch=96.*natural_size(KINDS[i])
        normals=np.abs(np.cross(xyz[:,1]-xyz[:,0],xyz[:,2]-xyz[:,0]))
        x,y,z=normals.T
        xy=z>np.maximum(x,y)
        yz=(~xy)&(x>y)
        uc=np.where(yz[:,None],xyz[:,:,1],xyz[:,:,0])/pitch+.5
        vc=np.where(xy[:,None],xyz[:,:,1],xyz[:,:,2])/pitch+.5
        uv=np.empty((n,3,2),'f')
        for label,k in (('Press',1.),('Die',2.25)):
            m.uv_layers[label].data.foreach_get('uv',uv.ravel())
            assert np.max(np.abs(uv[:,:,0]-uc*k))<.000002
            assert np.max(np.abs(uv[:,:,1]-(1-vc*k)))<.000002
    return points
def matrix(world,position,basis,size,name):
    actual=np.array(world)
    expected=position*size*.01
    assert np.isfinite(actual).all()
    e_pos=np.max(np.abs(actual[:3,3]-expected))
    e_rot=np.max(np.abs(actual[:3,:3]-basis*size))
    assert e_pos<.00005 and e_rot<.00005,(name,e_pos,e_rot)
    return float(max(e_pos,e_rot))
def check():
    images=[im for im in bpy.data.images if im.name.startswith('T_Highcourt')]
    preview=len(scenes)!=36
    assert preview or sorted(scenes)==list(range(36))
    assert preview or len(images)==7
    for im in images:
        dim=4096 if im.name=='T_Highcourt.tga' else 2048
        assert tuple(im.size)==(dim,dim)
        assert im.alpha_mode=='CHANNEL_PACKED' and im.colorspace_settings.name=='Non-Color'
        assert im.packed_file and im.packed_file.size==18+4*dim*dim
        disk=ART/im.name
        if disk.is_file():assert im.packed_file.data==disk.read_bytes()
    checked=0
    pieces=0
    viewed=0
    host_count=0
    triangles=0
    largest=0.
    projected=0.
    floors=100.
    sample=range(FRAMES) if all_frames else (0,16,29,40,47,62,75,92,100,123,131,150)
    for i in sorted(scenes):
        s=scenes[i]
        assert s['Chassis']==KINDS[i] and s.frame_start==1 and s.frame_end==FRAMES
        assert s.render.fps==RATE and s.camera and s.render.engine=='CYCLES'
        cameras=[o for o in s.objects if o.type=='CAMERA']
        assert len(cameras)==3
        set_scene(s)
        t=KINDS[i]
        sources=timeline(t)
        items=look(i)['parts']
        layers={o['Armor joint']:o for o in s.objects if 'Armor joint' in o}
        foundation={o['Host joint']:o for o in s.objects if 'Host joint' in o}
        actor=next(o for o in s.objects if 'Edition' in o)
        mounts={0:actor}
        assert len(layers)==len(items) and len(foundation)==len(sources[0].parts)
        clouds=[]
        for n,h in enumerate(sources[0].parts):
            obj=foundation[n]
            assert obj.parent==actor
            if h.socket>0:mounts[h.socket]=obj
            pts=geometry(obj.data,*mesh(h.model))
            clouds.append((obj,pts,False))
            host_count+=1
        for j,p in enumerate(items):
            obj=layers[j]
            parent=layers[p['parent']] if p['parent']>=0 else mounts[p['socket']]
            assert obj.parent==parent and obj['Source TRI']==file(i,j)
            assert obj['Clearance bits']==p['guard']
            pts=geometry(obj.data,*raw(i,j),check_uv=True)
            clouds.append((obj,pts,True))
            triangles+=len(obj.data.polygons)
            pieces+=1
        for n in sample:
            s.frame_set(n+1)
            body=sources[n]
            size=SIZES[t]
            largest=max(largest,matrix(actor.matrix_world,body.p,body.rot,size,actor.name))
            for j,h in enumerate(body.parts):
                world=foundation[j].matrix_world
                largest=max(largest,matrix(world,body.p+body.rot@h.p,body.rot@h.rot,size,h.model))
            for j,(p,b) in enumerate(attached(i,n,items)):
                largest=max(largest,matrix(layers[j].matrix_world,p,b,size,layers[j].name))
                checked+=1
            view=np.array(s.camera.matrix_world.inverted())[:3]
            for obj,points,gear in clouds:
                trans=np.array(obj.matrix_world)
                if gear:floors=min(floors,float((points@trans[2,:3]+trans[2,3]).min()))
                proj=view@trans
                dst=points@proj[:2,:3].T+proj[:2,3]
                projected=max(projected,float(np.abs(dst).max()/s.camera.data.ortho_scale))
            viewed+=1
        print('Verified',f'{i:02}',NAMES[i],len(items),'joints',len(sample),'frames',flush=True)
    assert preview or (pieces,triangles)==(743,580360)
    assert floors>=0 and projected<.498,(floors,projected)
    print('Highcourt source PASS',len(scenes),'stages',len(images),'packed maps',pieces,
        'armor links',host_count,'body links',triangles,'armor triangles',viewed,'frames',checked,
        'world transforms',round(largest,8),'max error',round(floors,5),'lowest m',
        round(projected,4),'view extent',flush=True)
if __name__=='__main__':
    if not args or '--check' in args or all_frames:check()
    if '--board' in args:
        set_scene(overview)
        if '--preview' in args:overview.render.resolution_percentage=49
        overview.frame_set(30)
        output(overview,'HighcourtCast')
    if '--folio' in args and not any(a[0].isdigit() for a in args):
        for i,frame,path in album():still(i,frame)
        check_portfolio()
    for arg in args:
        if arg.startswith('--'):continue
        nums=arg.split('.')
        still(int(nums[0]),int(nums[1]),nums[2] if len(nums)>2 else 'portrait')
