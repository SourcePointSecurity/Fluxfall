"""Check Cinder Sound exports and the shared Outlands placement rules.

Use python -B Rounds/OutlandsYardCheck.py. The optional --models-only skips
the standalone C++20 recipe study. Rounds/OutlandsLanes.py adds actual arena
layouts and navigation. No engine, Blender, or player data is used here.
"""
import argparse
import hashlib
import math
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

HERE=Path(__file__).resolve().parent
ROOT=HERE.parent
MODELS=ROOT/'Content'/'Models'
SRC=ROOT/'Source'/'Flux'
ACCESSORIES=('convoy_ferry_anchor','beacon_sextant','estuary_wheel','kerb_coil',
             'estuary_barrel','estuary_rope','estuary_crate','estuary_gantry')


def require(ok,*info):
    if not ok:
        raise ValueError(' '.join(map(str,info)))


def examine(key,rows):
    colours=set()
    peak=bottom=extent_x=extent_y=volume=0.
    seen_floor=False
    total=0
    silhouette=hashlib.sha256()
    for i,row in enumerate(rows,1):
        fields=row.split()
        require(len(fields)==12,key,'field count',i)
        rgb=tuple(map(int,fields[:3]))
        require(min(rgb)>=0 and max(rgb)<=255,key,'colour',i)
        colours.add(rgb)
        xyz=list(map(float,fields[3:]))
        require(all(map(math.isfinite,xyz)),key,'finite',i)
        x,y,z,bx,by,bz,cx,cy,cz=xyz
        a,b,c=cx-x,cy-y,cz-z
        r,s,t=bx-x,by-y,bz-z
        nx,ny,nz=b*t-c*s,c*r-a*t,a*s-b*r
        require(nx*nx+ny*ny+nz*nz>1.e-12,key,'collapsed face',i)
        volume+=nx*x+ny*y+nz*z
        total+=1
        peak=max(peak,z,bz,cz)
        bottom=min(bottom,z,bz,cz)
        seen_floor|=(z==bz==cz==0)
        extent_x=max(extent_x,abs(x),abs(bx),abs(cx))
        extent_y=max(extent_y,abs(y),abs(by),abs(cy))
        if min(z,bz,cz)>770:
            # Discard pigment and everything below the sill. Recoloured
            # duplicates on different foundations still fail the silhouette test.
            silhouette.update((' '.join(fields[3:])+'\n').encode('ascii'))
    require(volume>0. and seen_floor and bottom==0.,key,'grounded outward solids')
    require(2300.<=peak<=3500.,key,'height cm',peak)
    require(900.<=extent_x<=960. and 550.<=extent_y<=680.,key,'quay footprint')
    require(7<=len(colours)<=12,key,'material palette',len(colours))
    require(1000<=total<=3000,key,'face budget',total)
    return total,silhouette.digest()


def models():
    master=ROOT/'Art'/'OutlandsYard.blend'
    with master.open('rb') as stream:
        require(stream.read(7).startswith((b'BLENDER',b'\x28\xb5\x2f\xfd')),master,'Blender source')
    keys=[f'outlands_yard_{n:02}' for n in range(50)]
    require(sorted(p.stem for p in MODELS.glob('outlands_yard_*.tri'))==keys,'model inventory')
    faces=[]
    signatures=set()
    for key in keys:
        with (MODELS/(key+'.tri')).open(encoding='ascii') as stream:
            count,signature=examine(key,stream)
        faces.append(count)
        signatures.add(signature)
    require(len(signatures)==50,'repeated landmark above the sill')
    code=(SRC/'OutlandsYard.inl').read_text('utf-8-sig')
    require({m for m in re.findall(r'TEXT\("([a-z_]+)"\)',code) if '_' in m}==set(ACCESSORIES),
            'check the yard accessory inventory')
    sizes={}
    for key in ACCESSORIES:
        with (MODELS/(key+'.tri')).open(encoding='ascii') as stream:
            sizes[key]=sum(1 for line in stream if line.strip())
            require(sizes[key]>0,key,'empty accessory')
    # Conservative upper bound, charging every wall, deck and edge quota
    # even though only nine loose displays can be present at the same time.
    wheel=sizes['estuary_wheel']
    barrel=sizes['estuary_barrel']
    crate=sizes['estuary_crate']
    coil=sizes['estuary_rope']
    plate=max(wheel,sizes['beacon_sextant'],sizes['convoy_ferry_anchor'])
    cap=max(max(faces),wheel+barrel+crate+sizes['estuary_gantry']+40*12)
    gates=4*(12*12+plate)
    walls=4*(25*12+max(plate,sizes['kerb_coil']))
    roofs=3*(7*12+max(barrel+crate,barrel+coil,crate+coil))
    deck=4*(7*12+max(barrel,crate)+coil)
    budget=int(re.search(r'\bMaxFaces=(\d+);',(SRC/'OutlandsYard.h').read_text('utf-8-sig'))[1])
    require(cap+gates+walls+roofs+deck<=budget,'face budget',cap,gates,walls,roofs,deck)
    print(f'OutlandsYard models PASS {len(keys)} distinct landmarks, {sum(faces)} faces total, '
          f'{min(faces)}..{max(faces)} per quay, {len(sizes)} accessories, '
          f'{cap+gates+walls+roofs+deck}/{budget} conservative faces per sector.',flush=True)


def native():
    from VerifyMotion import environment
    work=ROOT/'Saved'/'Release14'/'OutlandsYard'
    work.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(dir=work,prefix='recipes-') as folder:
        target=Path(folder)/'study.exe'
        env=environment()
        env.update(TEMP=folder,TMP=folder)
        cpp=HERE/'OutlandsYardStudy.cpp'
        if os.name=='nt':
            compiler=shutil.which('cl',path=env.get('Path',env.get('PATH')))
            require(compiler,'MSVC missing')
            cmd=[compiler,'/nologo','/std:c++20','/O2','/EHsc','/utf-8','/UNDEBUG',
                 '/Fe:'+str(target),str(cpp)]
        else:
            cmd=['c++','-std=c++20','-O2','-UNDEBUG','-o',str(target),str(cpp)]
        subprocess.run(cmd,cwd=folder,env=env,check=True)
        subprocess.run([str(target)],cwd=folder,env=env,check=True)


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--models-only',action='store_true')
    settings=parser.parse_args()
    models()
    if not settings.models_only:native()
