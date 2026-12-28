"""Asset/placement cross-check for the exact C++ export, no engine or renderer."""
from collections import Counter
from pathlib import Path
import os
for key in ('OMP_NUM_THREADS','OPENBLAS_NUM_THREADS','MKL_NUM_THREADS'):os.environ[key]='1'
import csv,math,re,struct,numpy as np
root=Path(__file__).resolve().parents[2]
stage=root/'Source/Flux'
def source(f):
    return (stage/f).read_text('utf8')
def names(f):
    return re.findall('TEXT\\("opera_([a-z]+)"\\)',source(f))
keys=names('TheatreMesh.inl')
flex=names('RailArt.cpp')
assert len(keys)==72 and keys==names('CisternBatch.inl') and keys==re.findall('[A-Za-z]+',source('TheatreWorks.h').split('enum EKit')[1].split('DecorCount')[0].lower())
assert len(flex)==17 and set(flex)==set(names('TheatreWorks.cpp'))
assert set(keys+flex)=={p.stem[6:] for p in (root/'Content/Models').glob('opera_*.tri')}
counts=Counter();finishes=Counter();glowing=Counter()
for key in keys+flex:
    data=np.loadtxt(root/'Content/Models'/('opera_'+key+'.tri'),dtype=np.float32)
    counts[key]=len(data)
    palette=np.unique(data[:,:3],axis=0)
    finishes[key]=len(palette)
    glowing[key]=int((palette==[255,53,92]).all(1).any())
    assert not (key in keys and glowing[key])
    points=data[:,3:].reshape(-1,3,3)
    a,b,c=np.moveaxis(points,1,0)
    assert ((np.cross(c-a,b-a)**2).sum(1)>1.e-9).all()
caps=list(map(int,re.search('Sizes.*?\\{([0-9,]+)',source('TheatreMesh.inl')).group(1).split(',')))
assert caps==[min(128,32768//counts[k])for k in keys]
for cut in [0,1,2]:
    num=Counter()
    for kind,*vals in csv.reader((root/f'Art/Theatre/Samples/Site{cut}.csv').open()):
        num[kind]+=1
        if kind in keys:
            v=list(map(float,vals))
            assert all(math.isfinite(x) for x in v) and max(map(abs,v[:3]))<=1e6 and min(v[3:6])>=.025 and max(v[3:6])<=12.,(kind,v)
    assert num['cp']==num['goal']==num['secret']==4 and num['prelude']==num['gate']==3
    chunks={k:math.ceil(num[k]/n) for k,n in zip(keys,caps)}
    single=dict(door=3,lock=3,badge=7,irispoint=4,banner=num['banner'],drum=num['drum'],surf=num['reefline'],
        mandala=1,crown=1,clapper=1,basket=1,lunette=1,vellum=1,goblet=1,drawer=1,lid=1,echo=14)
    assert set(single)==set(flex)
    combined=chunks|single
    total=sum(counts[k]*n for k,n in ({k:num[k]for k in keys}|single).items())
    sections=sum(n*(glowing[k]+1) for k,n in combined.items())
    basic=sum(n*finishes[k]for k,n in combined.items())
    assert sum(combined.values())<=240 and sections<300 and basic<1550
    print(f'Cut {cut}, {sum(combined.values())} art meshes, <= {sections} grouped sections / {basic} basic, {total:,} triangles before culling and {num["light"]+2} unshadowed practicals')
thumb=(root/'Content/Portraits/Departure6.png').read_bytes()
assert thumb[1:4]==b'PNG' and struct.unpack('>II',thumb[16:24])==(1470,600)
print('PASS allowlists, face tolerance, batch caps, scene budgets, departure dimensions')

