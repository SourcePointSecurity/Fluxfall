"""Build and verify 101 independent receiver assemblies for the actual game.

python -B Art/ArsenalForge.py --write
python -B Art/ArsenalForge.py
Optionally give one or more lowercase receiver names to limit a study.
"""
import sys,hashlib
from pathlib import Path
from collections import Counter
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
BASE=HERE.parent
ART=next(q for q in (HERE,*[p/'Art' for p in HERE.parents]) if (q/'AfterstormStudio.py').is_file())
sys.path[:0]=[str(HERE),str(ART)]
import AfterstormStudio as rig
from AuroraForge import PALETTE,triangles,serialized,deserialize,library
from ArsenalDesign import FAMILIES,NAMES,house,audit
from ArsenalForms import FORMS,native
from ArsenalCasting import shoulder,plaque,forearm,exit_port,particulars
from ArsenalMotor import rotary,clockwork,wings
from ArsenalCrests import assemble
TRI=BASE/'Content'/'Models'
NATIVE=BASE/'Source'/'Flux'
SLOTS=tuple(rig.SLOTS)
def initialize(i):
    desc=FAMILIES[i];p=desc.port
    m,b,c=['at_%s_%d'%(tag,i) for tag in ('coat','trim','glow')]
    for key,rgb in zip((m,b,c),(desc.body,desc.trim,desc.glow)):PALETTE[key]=tuple(bytes.fromhex(rgb))
    rig.NAMES=[NAMES[i]]*4;rig.CAST=[m]*4;rig.LIGHT=[c]*4;rig.MARK=[b]*4
    return desc,m,b,c,i

def build(i):
    library.clear()
    args=initialize(i)
    desc,m,b,c,n=args;p=desc.port
    rig.grip(p);rig.reservoir(p);rig.drive(p);rig.sight(p)
    rig.resume_part(p,'frame');rig.yoke(p)
    shoulder(*args);forearm(*args);plaque(*args);exit_port(*args)
    assemble(*args)
    rotary(*args);wings(*args);clockwork(*args);particulars(*args)
    rig.pack(p)
    for slot in SLOTS:
        mesh=library[NAMES[i]+'_'+slot]
        mapping={'marigold':'brass','glass':'gun','mirror':'steel'}
        if slot!='frame':mapping[b]='steel'
        if slot in ('pawl_l','pawl_r','cam','trigger','iron'):mapping['gun']='black'
        if slot=='rotor' and p==3:mapping[b]=m
        mesh[:]=[(title,mapping.get(mat,mat),v,faces) for title,mat,v,faces in mesh]
    return args

def encode(mesh):
    return ''.join(serialized((PALETTE[m],a,b,c) for m,a,b,c in triangles(mesh))).encode('ascii')

def manifold(data,key):
    # Audit the serialized mesh, not in-memory pre-rounded vertices.
    import numpy as np
    a=np.fromstring(data,sep=' ').reshape(-1,12)
    assert np.all(np.isfinite(a)) and a.shape[0]>0,key
    p=a[:,3:].reshape(-1,3,3)[:,[0,2,1],:]
    n=np.cross(p[:,1]-p[:,0],p[:,2]-p[:,0])
    assert (np.sum(n*n,axis=1)>1.e-11).all(),(key,p[np.argmin(np.sum(n*n,axis=1))])
    assert np.sum(n*p[:,0])>0,key
    # Intern coordinates as exact integer ten-thousandths, then count every
    # directed edge in a sorted integer stream, including all shared shells.
    pts=np.rint(p*10000).astype('int32').reshape(-1,3)
    _,indices=np.unique(pts,axis=0,return_inverse=True)
    left=indices.reshape(-1,3).astype('int64');right=np.roll(left,-1,axis=1)
    cardinal=int(left.max())+1
    assert np.array_equal(np.sort((left*cardinal+right).ravel()),np.sort((right*cardinal+left).ravel())),key
    return len(p),hashlib.sha256(pts.tobytes()).digest()

def verify(i,write=False):
    frame,m,b,c,index=build(i);name=NAMES[i]
    raw=[];count=0;sections=0;code=[];table={}
    for slot in SLOTS:
        key=name+'_'+slot
        mesh=library[key]
        colors={PALETTE[mat] for _,mat,*_ in mesh}
        if slot=='frame':assert PALETTE[m] in colors and PALETTE[c] in colors
        if slot in ('cam','rotor','pawl_l','pawl_r'):assert PALETTE[c] in colors
        assert 1<=len(colors)<=9,(key,colors)
        sections+=len(colors)
        data=encode(mesh)
        num,identity=manifold(data,key)
        count+=num;code.append(identity)
        raw.append(data);table[key]=data
    preview=b''.join(raw)
    assert 12000<count<30000 and sections<=46 and len(preview)<8*1024*1024,(name,count,sections,len(preview))
    table[name+'_preview']=preview
    for key,data in table.items():
        path=TRI/(key+'.tri')
        if write:path.write_bytes(data)
        assert path.read_bytes()==data,key
    print(i+67,name,count,'triangles',sections,'material groups',len(preview),'bytes',flush=True)
    return count,len(preview),tuple(code)
def main():
    audit();write='--write' in sys.argv
    if write:TRI.mkdir(exist_ok=True,parents=True)
    names=[n for n in sys.argv[1:] if not n.startswith('--')]
    if '--tide' in sys.argv:names=NAMES[67:]
    models=sorted(NAMES.index(n) for n in names) if names else list(range(len(NAMES)))
    a=[];fingerprints=set();stems=[]
    for i in models:
        count,size,digest=verify(i,write)
        assert digest not in fingerprints,NAMES[i]
        fingerprints.add(digest);a.append((count,size))
        stems.extend(NAMES[i]+'_'+s for s in SLOTS+('preview',))
    if not names:
        body='\n'.join(native(i) for i in range(len(NAMES)))+'\n'
        path=NATIVE/'ArsenalForms.inl'
        if write:path.write_text(body,encoding='utf-8',newline='\n')
        assert path.read_text()==body
        if write and (BASE/'QA').is_dir():(BASE/'QA/Models.txt').write_text('\n'.join(stems)+'\n')
    print('PASS',len(models),'rigs',len(stems),'meshes',sum(v[0] for v in a),'assembly triangles',sum(v[1] for v in a)*2,'bytes')
if __name__=='__main__':main()
