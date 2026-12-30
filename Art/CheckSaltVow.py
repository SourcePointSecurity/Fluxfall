"""Check Salt Vow loose model keys, topology, sockets, ground clearance and all PCM cues.

Optional --poses PATH compares a fresh SaltVowStudy stream to the 30 Hz Blender source.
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
FAMILIES=('lance','vane','halo','mason')
PARTS='oyster mask belt shell shell port starboard fin fin sash thigh thigh shin shin boot boot upper upper vambrace vambrace fist fist'.split()
SIGNAL=(255,53,92)
HIGHLIGHT=(255,240,255)
EXPECTED={(family,name):f'saltvow_{family}_{name}' for family in FAMILIES for name in PARTS}

def source():
    raw=zlib.decompress((ROOT/'Art/SaltVowCycle.z').read_bytes())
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
    assert len(log)==4*121*22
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
    import SaltVowAudio
    SaltVowAudio.validate()
    folder=ROOT/'Content/Models'
    assert set(f.stem for f in folder.glob('saltvow_*.tri'))==set(EXPECTED.values())
    manifest=ROOT/'Source/Flux/RailArt.cpp'
    if manifest.is_file():
        text=manifest.read_text('utf8')
        assert set(re.findall(r'TEXT\("(saltvow_[a-z]+_[a-z]+)"\)',text))==set(EXPECTED.values())
    bank={pair:mesh(folder,stem,pair[1] in ('oyster','mask','port','starboard')) for pair,stem in EXPECTED.items()}
    log=source()
    checked=0
    for family in FAMILIES:
        triangles=sum(bank[family,item][1] for item in PARTS)
        assert 9000<=triangles<18000
        feet=[]
        for frame in range(121):
            high=0.;shoes=[]
            for index,item in enumerate(PARTS):
                move,rot=log[family,frame,index]
                projected=bank[family,item][0]@rot+move
                floor=np.min(projected[:,2]);high=max(high,np.max(projected[:,2]))
                assert floor>=-.02,(family,item,frame,floor)
                if item=='boot':shoes.append(floor)
                if item in ('port','starboard'):
                    hand=log[family,frame,index+15][0]
                    head=log[family,frame,1][0]
                    assert np.linalg.norm(hand-move)<.0001
                    assert np.linalg.norm(projected-head,axis=1).min()>20.
                checked+=1
            assert 158.<high<267.,(family,frame,high)
            feet.append(min(shoes))
        assert np.max(feet)<.03,(family,max(feet))
        print(family,triangles,'triangles / 22 articulated joints / 121 grounded frames')
    assert checked==10648
    print('PASS Salt Vow • 56 meshes • 10,648 joints • 484 poses • no disconnected weapon grips')

def scene():
    import bpy
    bpy.ops.wm.open_mainfile(filepath=str(ROOT/'Art/SaltVow.blend'),load_ui=False,use_scripts=False)
    items=list(bpy.context.scene.objects)
    rigs=[o for o in items if o.type=='ARMATURE']
    meshes=[o for o in items if o.type=='MESH' and o.get('Runtime mesh')]
    assert len(rigs)==4 and len(meshes)==88
    assert all(len(o.data.bones)==22 and o.animation_data and o.animation_data.action for o in rigs)
    assert bpy.context.scene.render.fps==30
    assert not bpy.data.libraries and not bpy.data.texts
    log=source()
    checked=0
    worst=0.
    for frame in range(121):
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
    print(f'PASS Salt Vow / 4 armatures, {len(meshes)} meshes, {checked} joints, worst drift {worst:.6f} cm')

if __name__=='__main__':
    if '--scene' in sys.argv:scene()
    else:runtime()
