"""Standalone Highcourt rig study. No Unreal process or save file required.
Use --keys to sample native animation curves for Blender, --art to validate
the exported TRI meshes, or --sight for projected target and floor checks.
"""
from pathlib import Path
import argparse,os,sys,shutil,tempfile,subprocess
sys.dont_write_bytecode=True
from HighcourtRoster import *
from HighcourtHost import np,mounts
sys.path.insert(0,str(PROJECT/'Rounds'))
from VerifyMotion import environment
KEYS=PROOF/'HighcourtMotion.tsv'
def study(keys=False):
    PROOF.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='curves-',dir=PROOF) as stage:
        env=environment()
        env.update(TMP=stage,TEMP=stage)
        source=ART/'HighcourtStudy.cpp'
        native=ROOT/'Source/Flux'
        if os.name=='nt':
            cc=shutil.which('cl',path=env.get('PATH',env.get('Path')))
            assert cc
            exe=Path(stage)/'HighcourtStudy.exe'
            cmd=[cc,'/nologo','/std:c++20','/O2','/W4','/WX','/UNDEBUG','/EHsc',
                '/I'+str(native),'/I'+str(PROJECT/'Source/Flux'),'/Fe:'+str(exe),str(source)]
        else:
            exe=Path(stage)/'HighcourtStudy'
            cmd=['c++','-std=c++20','-O2','-UNDEBUG','-Wall','-Wextra','-Werror',
                '-I'+str(native),'-I'+str(PROJECT/'Source/Flux'),'-o',str(exe),str(source)]
        subprocess.run(cmd,check=True,cwd=stage,env=env)
        subprocess.run([str(exe)],check=True,cwd=stage,env=env)
        if keys:
            stream=subprocess.check_output([str(exe),'--keys'],cwd=stage,env=env)
            total=sum(len(look(i)['parts']) for i in range(36))
            assert len(stream.splitlines())==151*total
            KEYS.write_bytes(stream.replace(b'\r\n',b'\n'))
            host=subprocess.check_output([str(exe),'--ensemble'],cwd=stage,env=env)
            assert len(host.splitlines())==156*151
            (PROOF/'HighcourtHosts.tsv').write_bytes(host.replace(b'\r\n',b'\n'))
            print('Captured',151*total,'native joint keys and',155*151,'host keys',flush=True)
def verify():
    import hashlib
    import HighcourtIndex
    HighcourtIndex.emit(verify=True)
    names=set()
    seen=set()
    cost=0
    for i in range(36):
        comp=look(i)
        rig=mounts(KINDS[i])
        assert comp['id']==i and comp['colors']==palette(i)
        ink={tuple(bytes.fromhex(code)):SURFACE[name] for name,code in palette(i).items()}
        count=0
        channels=set()
        for j,p in enumerate(comp['parts']):
            key=file(i,j)
            path=OUT/key
            assert path.stat().st_size<=8*1024*1024
            seen.add(key)
            digest=hashlib.sha256(path.read_bytes()).digest()
            names.add(digest)
            raw=np.loadtxt(path)
            count+=len(raw)
            assert raw.shape==(p['count'],12) and np.isfinite(raw).all(),key
            for color in np.unique(raw[:,:3].astype('u1'),axis=0):
                code=ink.get(tuple(color))
                assert code is not None,(key,color)
                channels.add(code)
            points=raw[:,3:].reshape(-1,3,3)
            a,b,c=points.transpose(1,0,2)
            assert np.min(np.linalg.norm(np.cross(c-a,b-a),axis=1))>.0001,key
            assert np.abs(points).max()<900,key
            assert np.allclose([points.min((0,1)),points.max((0,1))],p['dimensions']),key
            assert p['parent']<j and p['socket'] in rig,key
        assert count==comp['triangles'] and {8,9}<=channels,i
        cost+=count
    actual={f.name for f in OUT.glob('hca_*.tri')}
    assert actual==seen,(sorted(actual-seen),sorted(seen-actual))
    print('Highcourt art PASS',len(seen),'TRI files,',len(names),'unique vertex streams,',cost,'triangles',flush=True)
if __name__=='__main__':
    assert __debug__
    cli=argparse.ArgumentParser(description=__doc__)
    for key in ('keys','art','sight'):cli.add_argument('--'+key,action='store_true')
    opts=cli.parse_args()
    study(opts.keys or opts.sight)
    if opts.art:verify()
    if opts.sight:
        from HighcourtSightlines import sightlines
        import HighcourtTimeline
        HighcourtTimeline.diagnostics(range(36))
        sightlines()
