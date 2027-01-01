"""Validate and promote isolated Unreal gameplay takes into the offline preview library."""
from pathlib import Path
from collections import Counter
from io import BytesIO
import argparse
import hashlib
import os
import re
import struct
from PIL import Image

ROOT=Path(__file__).resolve().parents[1]
DEST=ROOT/'Content'/'Reels'
# Legacy class films are stored on disk. The extended classes are rendered at run time
# from the current profile by the class preview renderer and validated by Classes96.
LAYOUT={'power':23,'path':69,'skill':414,'pilot':60,'spell':8,'pet':20,'gun':168,'edge':30,'foe':15,'warden':72,'form':138,'echo':345}
def expected(k):
    return [k+str(i).zfill(3 if k in ('skill','form','echo') else 2) for i in range(LAYOUT[k])]
def check(p,thorough=False):
    data=p.read_bytes()
    if not 144<len(data)<24*1024*1024:raise ValueError(p.name+' size')
    t,w,h,rate,n=struct.unpack_from('<5I',data)
    if not (t in (0x314c5246,0x324c5246) and 6<=rate<=30 and w*9==h*16 and 256<=w<=1280 and 2<=n<=140):
        raise ValueError(p.name+' invalid header')
    sizes=struct.unpack_from(f'<{n}I',data,20)
    pos=20+n*4
    seen=set()
    for i,size in enumerate(sizes):
        frame=data[pos:pos+size]
        if not(128<size<=524288 and len(frame)==size and frame[:2]==b'\xff\xd8' and frame[-2:]==b'\xff\xd9'):
            raise ValueError(f'{p.name} frame {i}')
        seen.add(hashlib.sha256(frame).digest())
        if thorough or i in (0,n//2,n-1):
            with Image.open(BytesIO(frame)) as image:
                if image.format!='JPEG' or image.size!=(w,h):raise ValueError(f'{p.name} frame size {i}')
                image.load()
                if max(b-a for a,b in image.getextrema())<33:raise ValueError(f'{p.name} frame blank {i}')
        pos+=size
    if t==0x324c5246:
        if pos+4!=len(data) or not 0<=struct.unpack_from('<i',data,pos)[0]<n:raise ValueError(p.name+' bad cue')
        pos+=4
    elif p.stem.startswith(('path','skill','foe','form','echo','power')):raise ValueError(p.name+' missing cue')
    if pos!=len(data) or len(seen)<n//2:raise ValueError(f'{p.name} missing animation')
    return (len(data),n,rate)
def main():
    a=argparse.ArgumentParser(description=__doc__)
    a.add_argument('--install',type=Path)
    a.add_argument('--only',nargs='+',choices=list(LAYOUT))
    a.add_argument('--partial',action='store_true')
    a.add_argument('--thorough',action='store_true')
    a.add_argument('--folder',type=Path,default=DEST)
    args=a.parse_args()
    src=(args.install or args.folder).resolve()
    if args.install and (not src.is_relative_to(ROOT/'Saved') or args.folder!=DEST):
        a.error('Install takes only from the project Saved directory.')
    groups=args.only or list(LAYOUT)
    valid={name:group for group in groups for name in expected(group)}
    files={p.stem:p for p in src.glob('*.ffr') if p.stem in valid}
    missing=set(valid)-set(files)
    if not files or (not args.partial and missing):
        a.error(f'Missing {len(missing)} clips, including {sorted(missing)[:5]}')
    total=Counter()
    for key,p in sorted(files.items()):
        size,frames,rate=check(p,args.thorough)
        total['MiB']+=size/1048576
        total['frames']+=frames
        total['seconds']+=frames/rate
        total[valid[key]]+=1
    if args.install:
        DEST.mkdir(exist_ok=True,parents=True)
        for key,p in files.items():
            target=DEST/(key+'.ffr')
            temp=target.with_suffix('.new')
            temp.write_bytes(p.read_bytes())
            if temp.read_bytes()!=p.read_bytes():raise ValueError(key+' transfer')
            os.replace(temp,target)
    print('Installed' if args.install else 'Reviewed',len(files),'reels', {k:round(v,2) for k,v in total.items()})
if __name__=='__main__':main()
