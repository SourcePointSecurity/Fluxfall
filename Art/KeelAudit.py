"""Audit the First Watch bindings, textures, Blender scene and Unreal rig.

python -B Art/KeelAudit.py --native --blender "path/to/blender"
"""
import hashlib, os, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from Founders import ROSTER, HERE, ROOT, headers


def inspect():
    from PIL import Image
    import numpy as np
    headers()
    names=set()
    groups={j:set() for j in (0,1,10,19)}
    total=0
    for p in ROSTER:
        lamp=tuple(bytes.fromhex(p.colors['lamp']))
        palette={tuple(bytes.fromhex(k)) for k in p.colors.values()}
        parts=0
        for j,key in enumerate(p.parts):
            path=ROOT/'Content/Models'/(key+'.tri')
            assert key not in names and 0<path.stat().st_size<2_000_000,key
            names.add(key)
            data=np.fromstring(path.read_text('ascii'),sep=' ').reshape(-1,12)
            assert len(data)>0 and np.isfinite(data).all(),key
            parts+=len(data)
            ink=data[:,:3].astype('uint8')
            assert np.array_equal(ink,data[:,:3]),key
            colors=set(map(tuple,ink))
            if j<20:assert colors<=palette,(key,colors-palette)
            else:
                assert colors<={tuple(bytes.fromhex(k)) for k in '141c29 647b93 1655dd dce5e4 d3a264 ff355c'.split()}
            v=data[:,3:].reshape(-1,3,3)
            normal=np.cross(v[:,1]-v[:,0],v[:,2]-v[:,0])
            assert (normal**2).sum(axis=1).min()>1e-9 and abs(v).max()<156,key
            lo=v.min(axis=(0,1))
            hi=v.max(axis=(0,1))
            if j in groups:
                groups[j].add(hashlib.sha256(v.tobytes()).digest())
                assert lamp in colors,key
            if j==1:
                fitted=np.maximum(abs(lo),abs(hi))*[.56,.59,.64]
                assert (fitted<[14,13.5,24]).all() and (fitted>[8.,8.,16.]).all(),(key,fitted)
                assert -2.11<=lo[2]*.64<.75,key
            if j==10:assert (hi-lo).max()<27,key
            if j in (14,17):assert abs(lo[2]+10.5)<.0001,key
            if j==18:assert hi[2]<-46. and lo[2]>-61.,key
            if j==19:assert (lo>[-8.6,-8.5,.35]).all() and (hi<[-5.6,-.1,5.9]).all(),(key,lo,hi)
            if j==20:assert (lo>[-13.,2.,7.]).all() and (hi<[14.,15.,33.]).all(),(key,lo,hi)
        assert 17500<parts<52000,p.name
        total+=parts
        path=ROOT/'Content/Portraits'/('Keel'+p.name+'.png')
        with Image.open(path) as art:
            assert art.size==(1344,1536) and art.mode=='RGBA',p.name
            opacity=np.asarray(art)[:,:,3]
            y,x=np.nonzero(opacity>160)
            assert .18<len(x)/opacity.size<.89,p.name
            assert min(x.min(),y.min(),art.width-1-x.max(),art.height-1-y.max())>=32,p.name
    assert len(names)==252 and total==305408,(len(names),total)
    assert all(len(items)==12 for items in groups.values())
    print('Keelworks geometry PASS',len(names),'meshes',total,'triangles, 12 head fits, 24 soles, 12 separate pins and 12 portraits',flush=True)


def check_scene(path):
    import bpy
    from mathutils import Quaternion,Vector
    scene=bpy.context.scene
    assert Path(bpy.data.filepath).name=='Keelworks.blend'
    sheet=[item for item in bpy.data.images if item.name.startswith('T_OpWeave')]
    assert len(sheet)==1 and sheet[0].packed_file and tuple(sheet[0].size)==(4096,4096)
    rig={}
    for group in scene.collection.children:
        for ob in group.objects:
            if ob.type!='MESH':continue
            h=int(group.name.split(' /')[0])
            j=ob['joint']
            assert ob['asset']==ROSTER[h].parts[j] and (h,j) not in rig
            assert ob.data.uv_layers.get('Operator_25cm') and len(ob.data.polygons)>0
            assert ob.parent and (j>=18 or ob.animation_data.action)
            assert ob.parent.get('joint',-1)==ob['parent_joint']
            rig[h,j]=ob
    assert len(rig)==252
    rows=path.read_text().splitlines()
    assert len(rows)==12*144*18
    by_frame=[[] for i in range(144)]
    for row in rows:
        s=row.split()
        h,frame,j,parent=map(int,s[:4])
        x,y,z,qx,qy,qz,qw=map(float,s[4:])
        if not j and frame<80:z+=138.08
        by_frame[frame].append((h,j,parent,Vector((x,y,z)),Quaternion((qw,qx,qy,qz))))
    count=0
    worst=angle=0
    for f,entries in enumerate(by_frame):
        assert len({(h,j) for h,j,*_ in entries})==12*18
        scene.frame_set(f+1)
        for h,j,parent,at,q in entries:
            ob=rig[h,j]
            assert ob['parent_joint']==parent
            offset=(ob.location-at).length
            delta=1.-abs(sum(float(a)*b for a,b in zip(ob.rotation_quaternion,q)))
            worst=max(offset,worst)
            angle=max(angle,delta)
            assert offset<.0006 and abs(delta)<.000005,(h,j,f,offset,delta,at,ob.location)
            count+=1
    print('Keelworks motion PASS',count,'joint keys over 36 clips, max position error cm',worst,'rotation dot error',angle,flush=True)


def run_native(blender):
    sys.path.insert(0,str(ROOT/'Rounds'))
    from VerifyMotion import environment
    env=environment()
    archive=ROOT/'Saved'/'KeelAudit'
    archive.mkdir(exist_ok=True,parents=True)
    with tempfile.TemporaryDirectory(prefix='rig-',dir=archive) as tmp:
        env.update(TMP=tmp,TEMP=tmp)
        compiler=shutil.which('cl',path=env.get('PATH',env.get('Path')))
        assert compiler
        app=Path(tmp)/'KeelAudit.exe'
        subprocess.run([compiler,'/nologo','/std:c++20','/O2','/W4','/WX','/EHsc','/UNDEBUG','/utf-8',
                        '/I'+str(ROOT/'Source/Flux'),'/Fe:'+str(app),str(HERE/'OperatorRigStudy.cpp')],cwd=tmp,env=env,check=True)
        for extra in ([],['--keels']):subprocess.run([app,*extra],cwd=tmp,env=env,check=True)
        if blender:
            poses=Path(tmp)/'Keys.tsv'
            poses.write_bytes(subprocess.check_output([app,'--keel-poses'],cwd=tmp,env=env))
            subprocess.run([blender,'-b',HERE/'Keelworks.blend','-t','4','--python-exit-code','4',
                 '--python',Path(__file__).resolve(),'--','--scene',poses],cwd=tmp,env=env,check=True)


if __name__=='__main__':
    if '--scene' in sys.argv:check_scene(Path(sys.argv[-1]))
    else:
        import argparse
        cli=argparse.ArgumentParser()
        cli.add_argument('--native',action='store_true')
        cli.add_argument('--blender',type=Path)
        options=cli.parse_args()
        inspect()
        if options.native or options.blender:run_native(options.blender)
