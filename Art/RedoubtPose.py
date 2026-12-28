"""Use the native local transforms to read back the exact exported triangles."""
from pathlib import Path
import os,sys,zlib
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
for key in ('OPENBLAS_NUM_THREADS','MKL_NUM_THREADS','OMP_NUM_THREADS'):os.environ[key]='1'
from functools import lru_cache
import numpy as np
from RedoubtForge import *
COLORS=('59ffc6','ffd15b','4dd4ff','dd8fff','ff9539','ff4024','dbffff')
def native_stress():
    """Build the actual motion sampler in isolation, including from an extracted source kit."""
    import shutil,subprocess,tempfile
    with tempfile.TemporaryDirectory(prefix='FluxRig-') as tmp:
        work=Path(tmp)
        # Relative paths also work in directories containing spaces and shell metacharacters.
        for src in (HERE/'RedoubtSamples.cpp',HERE.parent/'Source/Flux/RedoubtMotion.h'):
            shutil.copyfile(src,work/src.name)
        if os.name=='nt':
            setup=Path(os.environ['ProgramFiles(x86)'])/'Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat'
            commands=['@echo off']
            if not shutil.which('cl'):
                commands+=['call "'+str(setup)+'" >nul','if errorlevel 1 exit /b 1']
            commands+=['cl /nologo /W4 /WX /O2 /EHsc /std:c++17 /Fe:sample.exe RedoubtSamples.cpp']
            (work/'run.cmd').write_text('\n'.join(commands)+'\n',encoding='mbcs')
            cmd=['cmd.exe','/d','/c','run.cmd']
        else:
            cmd=['c++','-std=c++17','-O2','-o','sample.exe','RedoubtSamples.cpp']
        subprocess.run(cmd,cwd=work,check=True)
        prog=str(work/'sample.exe')
        result=subprocess.check_output([prog,'--stress'],cwd=work)
    if len(result.splitlines())!=6*640:
        raise ValueError('Incomplete Redoubt motion export')
    return result

@lru_cache(None)
def samples(stress=False):
    raw=native_stress() if stress else zlib.decompress((HERE/'RedoubtSamples.z').read_bytes())
    poses={}
    for line in raw.splitlines():
        row=np.fromstring(line,dtype=float,sep=' ')
        i,f,rank,tint,power,count=map(int,row[:6])
        p=row[6:].reshape(count,8)
        assert len(p)==len(KEYS[i])
        rgb=np.array(list(bytes.fromhex(COLORS[tint])))/255
        lamp=np.where(rgb>.04045,((rgb+.055)/1.055)**2.4,rgb/12.92)*(power/9)
        poses[i,f]=(rank,p,lamp)
    required={(i,f) for i in range(6) for f in range(640 if stress else 300)}
    if set(poses)!=required or len(raw.splitlines())!=len(required):
        raise ValueError('Missing or duplicate Redoubt joint samples')
    return poses
def rotmat(p,a,b):
    return np.array([rot(rot(rot(k,0,-radians(b)),1,-radians(p)),2,radians(a))for k in (X,Y,Z)])
def matrices(i,f,stress=False):
    _,pose,_=samples(stress)[i,f]
    chain=[]
    for parent,enabled,x,y,z,p,a,b in pose:
        p0=np.array([x,y,z])
        matrix=rotmat(p,a,b)
        if parent>=0:
            pos,axes,_=chain[int(parent)]
            p0=pos+p0@axes
            matrix=matrix@axes
        chain.append((p0,matrix,enabled))
    return chain
@lru_cache(None)
def mesh(key):
    data=np.loadtxt(OUT/(key+'.tri'))
    return data[:,:3].astype('uint8'),data[:,3:].reshape((-1,3,3))[:,[0,2,1]]
def posed(i,f,stress=False):
    for j,(p,m,enabled) in enumerate(matrices(i,f,stress)):
        if not enabled:continue
        c,q=mesh(KEYS[i][j])
        yield j,c,q@m+p
def project(i,f):
    def gamma(v):
        return np.uint8(np.clip(np.array(v)**(1/2.2)*255,0,255))
    for k,c,q in posed(i,f):
        c=c.copy()
        c[(c[:,0]==255)&(c[:,1]==53)]=gamma(samples()[i,f][2])
        c[(c[:,0]==255)&(c[:,1]==240)]=gamma(TRIM[i])
        for col,(a,b,d)in zip(c,q):
            yield tuple(map(int,col)),tuple(a),tuple(b),tuple(d)
