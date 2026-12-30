"""Compile the portable gameplay and motion study. --pose exports 120 native frames.
--art compares both shipped mesh levels with the live parts and their moving joints.
"""
from pathlib import Path
import argparse,os,sys,shutil,subprocess,tempfile,math,hashlib
sys.dont_write_bytecode=True
ART=Path(__file__).resolve().parent
ROOT=ART.parent
PROJECT=ROOT if (ROOT/'Rounds/VerifyMotion.py').is_file() else ROOT.parents[2]
QA=PROJECT/'Saved/Release13/MechProof'
QA.mkdir(exist_ok=True,parents=True)
TAKE=QA/'Mech.tsv'
MODELS=ROOT/'Content/Models'
COUNTS=(18,22,16,18,22)
EYES=((27,0,4),(24,0,3),(22,0,3),(21,0,0),(24,0,3))
BARRELS=((2,39,0,-4),(4,56,0,0),(12,36,0,0),(6,20,0,0),(8,118,0,2))
sys.path.insert(0,str(PROJECT/'Rounds'))
from VerifyMotion import environment

def study(save):
    e=environment()
    roots=list(dict.fromkeys((ROOT/'Source/Flux',PROJECT/'Source/Flux')))
    with tempfile.TemporaryDirectory(prefix='motion-',dir=QA) as stage:
        e.update(TMP=stage,TEMP=stage)
        if os.name=='nt':
            cc=shutil.which('cl',path=e.get('Path',e.get('PATH')))
            assert cc
            exe=Path(stage)/'MechStudy.exe'
            command=[cc,'/nologo','/std:c++20','/O2','/W4','/WX','/UNDEBUG','/EHsc',*('/I'+str(x) for x in roots),'/Fe:'+str(exe)]
        else:
            exe=Path(stage)/'study'
            command=['c++','-std=c++20','-O2','-UNDEBUG','-Wall','-Wextra','-Werror',*('-I'+str(x) for x in roots),'-o',str(exe)]
        subprocess.run([*command,str(ART/'MechStudy.cpp')],check=True,cwd=stage,env=e)
        subprocess.run([str(exe)],check=True,cwd=stage,env=e)
        if save:
            take=subprocess.check_output([str(exe),'--pose'],cwd=stage,env=e)
            assert len(take.splitlines())==120*sum(COUNTS)
            TAKE.write_bytes(take.replace(b'\r\n',b'\n'))

def inspect():
    import numpy as np
    take=np.loadtxt(TAKE)
    assert take.shape==(120*sum(COUNTS),10) and np.isfinite(take).all()
    def rotation(p,y,r):
        a,b,c=np.radians([p,y,r])
        cp,cy,cr=np.cos([a,b,c]);sp,sy,sr=np.sin([a,b,c])
        return np.array([[cy*cp,cy*sp*sr-sy*cr,-cy*sp*cr-sy*sr],
                         [sy*cp,sy*sp*sr+cy*cr,-sy*sp*cr+cy*sr],[sp,-cp*sr,cp*cr]])
    total=size=0
    names=set()
    for k,count in enumerate(COUNTS,1):
        layers=[];lit=[];sums=[]
        for lod in ('','_lo'):
            parts=[];lamps=[];swatches=set();n=0
            for index in range(count):
                name=f'mech_{k}_{index:02}{lod}.tri'
                blob=(MODELS/name).read_bytes();names.add(name)
                assert 0<len(blob)<1024*1024,name
                rows=np.fromstring(blob.decode('ascii'),sep=' ').reshape(-1,12)
                assert 0<len(rows)<9300 and np.isfinite(rows).all(),name
                colors=rows[:,:3]
                assert np.array_equal(colors,colors.astype('uint8')),name
                swatches.update(map(tuple,colors.astype('uint8')))
                verts=rows[:,3:].reshape(-1,3,3)
                assert abs(verts).max()<160,name
                normal=np.cross(verts[:,2]-verts[:,0],verts[:,1]-verts[:,0])
                assert (normal**2).sum(axis=1).min()>1.e-9,name
                mask=(colors==[255,53,92]).all(axis=1)
                if mask.any():lamps.append(index)
                assert not mask.all(),name
                if index==1:
                    glow=verts[mask].reshape(-1,3)
                    d=np.linalg.norm(glow-np.array(EYES[k-1]),axis=1)
                    assert d.min()<8.5,(name,'eye misalignment',d.min())
                barrel,*point=BARRELS[k-1]
                if index==barrel:
                    d=np.linalg.norm(verts.reshape(-1,3)-point,axis=1)
                    assert d.min()<10.,(name,'weapon tip',d.min())
                assert all(rgb[0]!=255 or rgb in ((255,53,92),(255,240,255)) for rgb in swatches)
                parts.append(np.unique(verts.reshape(-1,3),axis=0))
                total+=len(rows);n+=len(rows);size+=len(blob)
            assert all((153,91,192+i) in swatches for i in range(5)),k
            assert lamps and 1 in lamps
            lit.append(lamps);layers.append(parts);sums.append(n)
        assert lit[0]==lit[1],(k,lit)
        assert sums[1]<sums[0]*.5,(k,sums)
        rows=take[take[:,0]==k]
        floor=999.;drift=0.;apex=-999.;width=0.;active=0
        for i in range(120):
            world=[]
            pose=rows[rows[:,1]==i]
            for _,_,j,parent,x,y,z,p,yaw,r in pose:
                assert j==len(world) and -1<=parent<j
                mat=rotation(p,yaw,r);point=np.array([x,y,z])
                if parent>=0:
                    m,t=world[int(parent)];point=m@point+t;mat=m@mat
                world.append((mat,point))
            if i==0:rest=world
            if i==57:active=sum(abs(m-n).max()>.02 or abs(t-q).max()>.15 for (m,t),(n,q) in zip(world,rest))
            bounds=[]
            for parts in layers:
                allpoints=np.vstack([v@m.T+t for v,(m,t) in zip(parts,world)])
                box=np.vstack((allpoints.min(axis=0),allpoints.max(axis=0)))
                bounds.append(box)
                floor=min(floor,box[0,2]);apex=max(apex,box[1,2]);width=max(width,box[1,1]-box[0,1])
                if i==0 and parts is layers[0]:
                    print(f'  Rest span {(box[1]-box[0]).round(1)}')
            drift=max(drift,abs(bounds[0]-bounds[1]).max())
        print(f'Mech {k} {count} joints, {active} moving, {sums[0]} near / {sums[1]} far. Z {floor:.2f}..{apex:.2f}, width {width:.2f}, max LOD drift {drift:.2f}')
        assert active>=count*.5 and drift<16.,(k,active,drift)
        assert floor>=(-86. if k in (1,2,5) else -130.),(k,floor)
    assert {x.name for x in MODELS.glob('mech_*.tri')}==names
    print(f'PASS {len(names)} mesh files, {total:,} triangles, {size:,} bytes, {120*sum(COUNTS):,} posed joints')

if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--pose',action='store_true')
    cli.add_argument('--art',action='store_true')
    args=cli.parse_args()
    assert __debug__
    study(args.pose or args.art)
    if args.art:inspect()
