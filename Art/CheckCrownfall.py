"""Check Crownfall loose model keys, topology, sockets, heart clearance and all PCM cues.

Optional --poses PATH compares a fresh CrownfallStudy stream to the 30 Hz Blender source.
Run with --scene in headless Blender to check the actual exported .blend instead.
"""
import os
os.environ['OPENBLAS_NUM_THREADS']='1'
os.environ['OMP_NUM_THREADS']='1'
from pathlib import Path
import collections,math,re,sys,zlib
sys.dont_write_bytecode=True
import numpy as np

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'Art'))
FAMILIES=('regent','furnace','toll')
PARTS=('hull heart diadem ring tail aft rivet sail shoulder_l shoulder_r wrist_l wrist_r '
       'wing_l wing_r spar_l spar_r horn_l horn_r sash_l sash_r').split()
COURTS='prism shoal coal ember garden lantern'.split()
GATES='salvo arc lance'.split()
SIGNAL=(255,53,92)
HIGHLIGHT=(255,240,255)
EXPECTED={(family,name):f'cfall_{family}_{name}' for family in FAMILIES for name in PARTS}

EXTRAS=['cfall_'+s+'_'+p for s in COURTS for p in ('gate','sky')]+['cfall_key_'+k for k in GATES]
ALL=set(EXTRAS)|set(EXPECTED.values())

def source():
    raw=zlib.decompress((ROOT/'Art/CrownfallCycle.z').read_bytes())
    if '--poses' in sys.argv:
        assert raw==Path(sys.argv[sys.argv.index('--poses')+1]).read_bytes()
    log={}
    for line in raw.decode('ascii').splitlines():
        family,frame,index,part,*pose=line.split('\t')
        key=family,int(frame),int(index)
        assert key not in log and PARTS[key[2]]==part and family in FAMILIES
        x,y,h,pitch,yaw,roll=map(float,pose)
        p,r,b=map(math.radians,(pitch,yaw,roll))
        sp,cp=math.sin(p),math.cos(p)
        sy,cy=math.sin(r),math.cos(r)
        sr,cr=math.sin(b),math.cos(b)
        rot=np.array([[cp*cy,cp*sy,sp],[sr*sp*cy-cr*sy,sr*sp*sy+cr*cy,-sr*cp],
                      [-(cr*sp*cy+sr*sy),cy*sr-cr*sp*sy,cr*cp]])
        assert abs(np.linalg.det(rot)-1.)<1.e-6
        log[key]=(np.array([x,y,h]),rot)
    assert len(log)==3*181*20
    return log

def mesh(folder,stem,marker):
    payload=(folder/(stem+'.tri')).read_bytes()
    assert 0<len(payload)<=1024**2
    assert not re.search(rb'[^0-9.\- \r\n]|\.\d\d\d\d',payload)
    stream=np.fromstring(payload.decode('ascii'),sep=' ').reshape(-1,12)
    assert 8<=stream.shape[0]<=9300 and np.isfinite(stream).all()
    assert np.max(np.abs(stream))<=1024
    rgb=stream[:,:3]
    palette=set(map(tuple,rgb.astype(int).tolist()))
    assert (rgb==rgb.astype(int)).all() and 1<=len(palette)<=10
    for color in palette:
        assert all(0<=v<=255 for v in color)
        assert color[0]!=255 or color in (SIGNAL,HIGHLIGHT)
    if marker:assert SIGNAL in palette,stem
    triangles=stream[:,3:].reshape(-1,3,3)
    points=triangles.astype(np.float32)
    a,b,c=points[:,2],points[:,1],points[:,0]
    crosses=np.cross(b-a,c-a)
    assert np.min(np.sum(crosses*crosses,axis=1))>=1.e-9,stem
    # Runtime winding is reversed once. A closed object has balanced edge
    # directions even at a repeated seam, and positive signed source volume.
    vertices,idx=np.unique((triangles.reshape(-1,3)*1000.).round().astype(np.int32),axis=0,return_inverse=True)
    edges=collections.Counter()
    for a0,b0,c0 in idx.ravel().reshape(-1,3):
        for start,end in ((a0,b0),(b0,c0),(c0,a0)):edges[start,end]+=1
    assert all(edges[u,v]==edges[v,u] for u,v in edges),stem
    assert np.sum(a*crosses)>1.,stem
    return vertices*.001,len(stream)

def runtime():
    import CrownfallAudio
    CrownfallAudio.validate()
    folder=ROOT/'Content/Models'
    assert len(ALL)==75
    assert set(f.stem for f in folder.glob('cfall_*.tri'))==ALL
    manifest=ROOT/'Source/Flux/RailArt.cpp'
    if manifest.is_file():
        text=manifest.read_text('utf8')
        assert set(re.findall(r'TEXT\("(cfall_[a-z_]+)"\)',text))==ALL
    bank={pair:mesh(folder,stem,pair[1] in ('heart','ring')) for pair,stem in EXPECTED.items()}
    for key in EXTRAS:
        xyz,n=mesh(folder,key,True)
        if key.endswith('_gate'):
            # A player-sized cylinder has full standing clearance above the
            # etched floor ring even when the legacy arch uses 80% scale.
            r=np.linalg.norm(xyz[:,:2],axis=1)
            assert not np.any((r<64)&(xyz[:,2]>8)&(xyz[:,2]<241)),key
    log=source()
    checked=0
    for family in FAMILIES:
        triangles=sum(bank[family,item][1] for item in PARTS)
        assert 20500<=triangles<39000
        bounds=np.zeros(3)
        k=FAMILIES.index(family)
        center=np.array([(-104.,0.,32.),(-146.,0.,38.),(-38.,0.,-40.)][k])
        extent=np.array([(329.,458.,201.),(341.,198.,166.),(207.,346.,279.)][k])
        for frame in range(181):
            for index,item in enumerate(PARTS):
                move,rot=log[family,frame,index]
                projected=bank[family,item][0]@rot+move
                if frame==180:
                    a,b=log[family,0,index]
                    assert np.linalg.norm(a-move)<1.e-4 and np.max(np.abs(b-rot))<1.e-4
                if item=='heart':
                    assert np.max(np.abs(move-[119.,0.,-15.]))<1.e-6
                    assert np.max(projected[:,0])>146.
                if item not in ('heart','ring'):
                    front=projected[projected[:,0]>140.]
                    if len(front):
                        assert np.min(np.linalg.norm(front[:,1:]-[0.,-15.],axis=1))>32.,(family,frame,item)
                bounds=np.maximum(bounds,np.max(np.abs(projected),axis=0))
                assert np.all(np.max(np.abs(projected-center),axis=0)<extent-10.),(family,item,frame)
                checked+=1
        assert np.max(bounds)<590.
        print(family,triangles,'triangles / max extents',np.round(bounds,2),'cm')
    assert checked==10860
    print('PASS Crownfall / 75 meshes / 10860 joints / 543 poses / 3 fixed weak points')

def scene():
    import bpy
    bpy.ops.wm.open_mainfile(filepath=str(ROOT/'Art/Crownfall.blend'),load_ui=False,use_scripts=False)
    items=list(bpy.context.scene.objects)
    rigs=[o for o in items if o.type=='ARMATURE']
    meshes=[o for o in items if o.type=='MESH' and 'Socket' in o]
    assert len(rigs)==3 and len(meshes)==60
    assert {o['Runtime mesh'] for o in items if o.get('Runtime mesh')}=={v+'.tri' for v in ALL}
    assert all(len(o.data.bones)==20 and o.animation_data and o.animation_data.action for o in rigs)
    assert bpy.context.scene.render.fps==30
    assert not bpy.data.libraries and not bpy.data.texts
    log=source()
    checked=0
    worst=0.
    for frame in range(181):
        bpy.context.scene.frame_set(frame+1)
        for item in meshes:
            kind=item['Runtime mesh'].split('_')[1]
            index=item['Socket']
            assert item['Runtime mesh']==EXPECTED[kind,PARTS[index]]+'.tri'
            place,rot=log[kind,frame,index]
            local=np.array(item.parent.matrix_world.inverted()@item.matrix_world)
            assert np.max(np.abs(local[:3,:3]-rot.T))<.0001
            err=np.linalg.norm(place-local[:3,3])
            assert err<.005,(kind,index,frame,err)
            worst=max(worst,err)
            checked+=1
    print(f'PASS Crownfall / 3 armatures, {len(meshes)} meshes, {checked} joints, worst drift {worst:.6f} cm')

if __name__=='__main__':
    if '--scene' in sys.argv:scene()
    else:runtime()
