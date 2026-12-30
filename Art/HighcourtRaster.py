"""Optional speedup for the contact sheet and numeric silhouette study.
The compiled review library lives in a private temporary directory, never
in the project binaries. Pure NumPy rasterization is also supported.
"""
from pathlib import Path
import ctypes,os,sys,tempfile,subprocess,shutil
sys.dont_write_bytecode=True
from HighcourtHost import PROJECT,PROOF,ART,np,lru_cache
sys.path.insert(0,str(PROJECT/'Rounds'))
from VerifyMotion import environment
PROOF.mkdir(parents=True,exist_ok=True)
@lru_cache(None)
def library():
    env=environment()
    temp=tempfile.TemporaryDirectory(prefix='highcourt-sight-',dir=PROOF)
    root=Path(temp.name)
    env.update(TMP=str(root),TEMP=str(root))
    src=ART/'HighcourtSight.cpp'
    if os.name=='nt':
        cc=shutil.which('cl',path=env.get('PATH',env.get('Path')))
        assert cc
        lib=root/'Sight.dll'
        cmd=[cc,'/nologo','/std:c++20','/O2','/W4','/WX','/EHsc','/LD','/Fe:'+str(lib),str(src)]
    else:
        lib=root/'Sight.so'
        cmd=['c++','-std=c++20','-O3','-Wall','-Wextra','-Werror','-shared','-fPIC',str(src),'-o',str(lib)]
    subprocess.run(cmd,check=True,cwd=root,env=env,stdout=subprocess.PIPE)
    module=ctypes.CDLL(str(lib))
    call=module.Sight
    call.argtypes=[ctypes.c_void_p,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_void_p,ctypes.c_void_p]
    call.restype=None
    # Windows keeps a DLL locked until process teardown. Release the
    # exact library before the temporary directory is collected.
    import atexit
    def release():
        if os.name=='nt':
            import _ctypes
            _ctypes.FreeLibrary(module._handle)
        temp.cleanup()
    atexit.register(release)
    return call
def draw(points,w,h):
    vertices=np.ascontiguousarray(points,'f8')
    assert vertices.shape==(len(vertices),3,3) and 0<len(vertices)<1000000
    assert 0<w<8192 and 0<h<8192
    depth=np.full(w*h,-1e8,'f')
    tag=np.full(w*h,-1,'i')
    library()(vertices.ctypes.data,len(vertices),w,h,depth.ctypes.data,tag.ctypes.data)
    return depth,tag
