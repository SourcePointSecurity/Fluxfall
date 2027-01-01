"""Cast 216 full assemblies and the individual mounts used for first-person strikes.

Run ArmatureProbe.cmd before this exporter. Use --write to update the game files.
Without --write this audits every serialized coordinate, face and joint registry.
"""
from ArmatureDesign import *
from ArmatureTools import *
from ArmatureHeads import HEADS as LEGACY_HEADS
from ArmatureTide import HEADS as TIDE_HEADS
HEADS=tuple(LEGACY_HEADS)+TIDE_HEADS
from AuroraForge import triangles,serialized
from functools import lru_cache
from pathlib import Path
import hashlib,sys,struct,numpy as np

@lru_cache(None)
def motion():
    path=CHECK/'ArmaturePoses.bin'
    with path.open('rb') as f:
        tag,count,frames,fps,channels,width=struct.unpack('<6I',f.read(24))
        assert (tag,count,frames,fps,channels,width)==(0x41524D45,COUNT,241,60,12,9)
        out=np.frombuffer(f.read(),dtype='<f').reshape(count,frames,channels,width)
        assert np.isfinite(out).all()
        return out
def parts(d):return [frame(d.ID)]+[link(d.ID,j) for j in range(d.Links)]
def names():return [k for d in SPECS for k in [finished(d.ID)]+parts(d)]
def build(d):
    keys=parts(d)
    def begin(j):
        assert 0<=j<d.Links,(d.ID,j)
        start(keys[j+1])
    start(keys[0])
    handle(d)
    HEADS[d.Family](d,begin)
    table={key:library.pop(key) for key in keys}
    return table
def inspection(d,table):
    out=[]
    for j,k in enumerate(parts(d)):
        piece=table[k]
        if not j:out.extend(piece);continue
        xyz=motion()[d.ID,0,j].astype(float)
        for label,m,p,faces in piece:
            q=[add(xyz[:3],spin(x,xyz[3:6])) for x in p]
            out.append((label,m,q,faces))
    return out
def encode(mesh):
    return ''.join(serialized((CODE[m],a,b,c) for m,a,b,c in triangles(mesh))).encode('ascii')
def inspect(d,mesh):
    points=np.vstack([np.asarray(p) for _,_,p,_ in mesh])
    lo=points.min(0);hi=points.max(0)
    assert lo[0]>=-19 and -12>=lo[0] and hi[0]>=motion()[d.ID,0,11,0]-.45 and hi[0]<d.Tip+4.,(d.name,lo,hi,d.Tip)
    assert np.abs(points[:,1]).max()<21 and np.abs(points[:,2]).max()<39,(d.name,lo,hi)
    grip=points[np.abs(points[:,0])<5.5]
    assert np.linalg.norm(grip[:,1:],axis=1).min()>1.6,d.name
    return lo,hi
def check(d,write):
    from ArsenalForge import manifold
    raw={};sections=0;total=0;signatures=[]
    meshes=build(d)
    for key,mesh in meshes.items():
        colors={m for _,m,_,_ in mesh}
        assert 'signal' in colors and 2<=len(colors)<=10,(key,colors)
        sections+=len(colors)
        data=encode(mesh)
        count,checksum=manifold(data,key)
        assert 100<count<23500 and len(data)<8*1024*1024,(key,count)
        total+=count;signatures.append(checksum);raw[key]=data
    key=finished(d.ID)
    whole=inspection(d,meshes)
    lo,hi=inspect(d,whole)
    data=encode(whole)
    count,checksum=manifold(data,key)
    assert count==total and 3300<count<31000 and len(data)<8*1024*1024,(key,count)
    assert sections<=74,(key,sections)
    raw[key]=data
    for name,content in raw.items():
        path=MODELS/(name+'.tri')
        if write:path.write_bytes(content)
        assert path.read_bytes()==content,path.name
    size=sum(map(len,raw.values()))
    print(f'{d.ID+FIRST} {d.name:23s} {count:6d} triangles   {sections:2d} sections   {d.Links} joints   '+str(np.round(hi-lo,1)),flush=True)
    return checksum,count,sections,size
def main():
    audit(False)
    files=names()
    assert len(files)==1269==len(set(files))
    if '--manifest' in sys.argv:
        CHECK.mkdir(parents=True,exist_ok=True)
        target=(CHECK.parent if LIVE!=ROOT else CHECK)/'Models.txt'
        target.write_text('\n'.join(files)+'\n','utf8',newline='\n')
        print('Manifest',target)
        return
    args=sys.argv[1:]
    ids=[int(v)-FIRST for v in args if v.isdigit()] or list(range(144 if '--tide' in args else 0,COUNT))
    if '--write' in args:MODELS.mkdir(parents=True,exist_ok=True)
    summaries=[]
    for i in ids:
        assert 0<=i<COUNT,i
        summaries.append(check(SPECS[i],'--write' in args))
    assert len({s[0] for s in summaries})==len(ids),'Duplicate shape'
    print('PASS',len(summaries),'unique mechanical silhouettes,',sum(s[1] for s in summaries),
          'triangles, peak',max(s[2] for s in summaries),'sections,',sum(s[3] for s in summaries),'bytes.')
if __name__=='__main__':main()
