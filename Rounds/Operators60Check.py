"""Audit authored character meshes, fitted sockets, model keys and UI assets.

Run with --meshes while Cycles is exporting. The default includes sounds,
portraits and Unreal registration. No profile or editor access.
"""
import argparse
import io
import hashlib
import re
import struct
import sys
from pathlib import Path

from PIL import Image
import numpy as np

sys.dont_write_bytecode=True
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'Art'))
from Operators60 import ROSTER

SRC=ROOT/'Source/Flux'
ART=ROOT/'Art'


def require(value, message):
    if not value:
        raise RuntimeError(str(message))


def inspect_meshes():
    seen=set()
    names=set()
    peak=total=0
    for p in ROSTER:
        emitted=[]
        palette={tuple(bytes.fromhex(v)) for v in p.colors.values()}
        count=0
        for j,part in enumerate(p.parts):
            require(part not in names, 'Duplicate key '+part)
            names.add(part)
            data=(ROOT/'Content/Models'/f'{part}.tri').read_bytes()
            require(0<len(data)<2_000_000, part+' size')
            t=np.fromstring(data.decode('ascii'),sep=' ').reshape(-1,12)
            require(0<len(t)<20000 and np.isfinite(t).all(),part)
            count+=len(t)
            peak=max(peak,len(t))
            rgb=t[:,:3].astype('u1')
            require(np.array_equal(t[:,:3],rgb),part+' invalid color')
            ink=set(map(tuple,rgb))
            if j!=20:
                require(ink<=palette,part+' palette mismatch')
                if tuple(bytes.fromhex(p.colors['lamp'])) in ink:
                    emitted.append(j)
            else:
                require(ink<={tuple(bytes.fromhex(c)) for c in
                    '141c29 647b93 1655dd dce5e4 664335 d3a264 293544 e61933 21ef4a bd25eb ff355c'.split()},part)
            require(len(ink)>1,part+' fewer than two colors')
            v=t[:,3:].reshape(-1,3,3)
            cross=np.cross(v[:,2]-v[:,0],v[:,1]-v[:,0])
            require((cross**2).sum(axis=1).min()>1.e-9,part+' degenerate face')
            require(abs(v).max()<156,part+' bounds')
            mn,mx=v.min(axis=(0,1)),v.max(axis=(0,1))
            if j in (1,10,19):
                key=hashlib.sha256(v.tobytes()).digest()
                require(key not in seen,part+' duplicated mesh')
                seen.add(key)
            if j==1:
                fit=np.maximum(abs(mn),abs(mx))*[.56,.59,.64]
                require((fit<[14.,13.5,24.]).all() and (fit>[8.,8.,17.]).all(),(part,fit))
                require(mn[2]*.64>=-2.1 and mn[2]<.9,(part,mn))
            if j==10:
                require((mx-mn).max()<27.,(part,mx-mn))
            if j in (14,17):
                require(abs(mn[2]+10.5)<.0001,(part,mn))
            if j==18:
                require(mx[2]<-46. and mn[2]>-61.,(part,mn,mx))
            if j==19:
                require((mn>[-8.5,-8.,.2]).all() and (mx<[-5.6,-.1,5.9]).all(),(part,mn,mx))
            if j==20:
                require((mn>[-13.,2.,7.]).all() and (mx<[14.,15.,33.]).all(),(part,mn,mx))
        require(17500<count<52000,(p.name,count))
        require({0,1,10,19}.issubset(emitted),(p.name,emitted))
        total+=count
    require(len(names)==252 and len(seen)==36,'Signal Crew asset totals')
    print(f'Meshes PASS   {len(names)} parts   {total} triangles   largest component {peak}')


def portraits():
    seen=set()
    for p in ROSTER:
        path=ROOT/'Content/Portraits'/f'{p.name}.png'
        seen.add(hashlib.sha256(path.read_bytes()).digest())
        with Image.open(path) as face:
            require(face.size==(1120,1280) and face.mode=='RGBA',p.name+' size or channels')
            mask=np.asarray(face)[:,:,3]
            y,x=np.nonzero(mask>160)
            require(.18<len(x)/mask.size<.89,p.name+' alpha')
            require(y.min()>0 and y.max()<1279 and x.min()>0 and x.max()<1119,p.name+' cropped')
    require(len(seen)==12,'Duplicate pilot portraits')
    print('Portraits PASS   12 roughness-lit RGBA captures')


def registration():
    def source(name):
        return (SRC/name).read_text(encoding='utf-8-sig')
    keys=source('OperatorModels.inl')
    names=source('Hero.h')
    models=re.findall(r'TEXT\("([a-z0-9_]+)"\)',keys)
    require(len(models)==len(set(models))==38*21,'Expected 38 unique model registrations')
    for p in ROSTER:
        base=(p.i-22)*21
        require(models[base:base+21]==p.parts,p.name+' rig order')
        require(p.name.upper() in names and p.power.upper() in names.upper(),p.name+' hero registration')
        require(('0x'+p.colors['lamp']) in keys,p.name+' signal palette')
        for name in ('OperatorData.inl','OperatorRig.inl','OperatorFollow.inl'):
            require(p.name in source(name),p.name+' in '+name)
    print('Registration PASS   60 pilot IDs and 38 detailed rig sets')


def wake_receipts(text,retake=None):
    require(retake is None or retake in range(48,60),'only pilots 48 through 59 use these effects')
    ids=[retake] if retake is not None else list(range(48,60))
    require(text.count('PilotFootage complete PASS all operator reels')==1 and
            not re.search(r'PilotFootage .*FAIL|Fatal error:|Ensure condition failed|Failed to compile Material',text),
            'operator reel run did not finish cleanly')
    pulses=re.findall(r'PilotFootage power (\d+) [^=\r\n]+ pulses=(\d+)/(\d+) hits=(\d+) catches=(\d+)',text)
    layers=re.findall(r'PilotFootage contour (\d+) visible=(\d+)/(\d+) motifs=(\d+) contacts=(\d+) '
                      r'peak=(\d+) area=(\d+\.\d+) rifle=(\d+\.\d+)',text)
    for label,values in [('powers',pulses),('effects',layers)]:
        require([int(row[0]) for row in values]==ids,label+' incomplete or repeated')
    require([int(x) for x in re.findall(r'PilotFootage end (\d+) ',text)]==ids,'missing power finish')
    require([int(x) for x in re.findall(r'Footage PASS key=pilot(\d+) frames=84 width=1280 ',text,re.I)]==ids,
            'recorded frame or size mismatch')
    data=[]
    for pulse,layer in zip(pulses,layers):
        pilot,actual,expected,hits,catches=map(int,pulse)
        _,visible,total,signs,contacts,peak=map(int,layer[:6])
        area,rifle=map(float,layer[6:])
        require(actual==expected and 4<=actual<=9 and hits>0 and (catches>0)==(pilot in (54,58)),pulse)
        require(6<=visible<=total and signs>=actual and contacts>=1 and 0<peak<=144 and
                0<area<=.0361 and 1.<rifle<4.,layer)
        data.append((pilot,visible,total,rifle))
    return data


def footage(path):
    blob=path.read_bytes()
    magic,w,h,hz,count=struct.unpack_from('<5I',blob)
    require(magic in (0x314c5246,0x324c5246) and (w,h,hz,count)==(1280,720,18,84),path.name)
    offset=20+count*4
    sizes=struct.unpack_from('<84I',blob,20)
    require(offset+sum(sizes)+(4 if magic==0x324c5246 else 0)==len(blob),path.name+' lengths')
    for size in sizes:
        with Image.open(io.BytesIO(blob[offset:offset+size])) as view:
            require(view.size==(1280,720) and view.mode=='RGB' and view.format=='JPEG',path.name+' frame format')
            yield np.asarray(view)
        offset+=size


def signal_pixels(pilot,frame):
    # Light capture is an observation aid. Bright background structures can
    # share the pilot's color, so the separate runtime receipt proves contact.
    field=frame[96:560:2,176:1104:2].astype(np.int16)
    red,green,blue=field.transpose(2,0,1)
    if pilot in (50,57):
        mask=(green>158)&(green-red>32)&(green-blue>18)
    elif pilot in (53,55):
        mask=(red>187)&(green>145)&(np.minimum(red,green)-blue>59)
    elif pilot==56:
        mask=(red>184)&(red-green>48)&(red-blue>58)
    elif pilot==51:
        mask=(blue>157)&(green-red>22)&(blue-red>49)
    else:
        mask=(np.minimum(green,blue)>148)&(green-red>32)&(blue-red>25)
    white=(np.minimum(np.minimum(red,green),blue)>238)
    return float(mask.mean()),float(white.mean()),float(mask[60:200,128:336].mean())


def review_roll(folder,retake=None):
    records=wake_receipts((folder/'Editor.log').read_text('utf-8-sig',errors='replace'),retake)
    folder=folder/'Saved/Reels'
    require({p.name for p in folder.glob('*.ffr')}=={f'pilot{row[0]:02}.ffr' for row in records},
            'unexpected reel set')
    seen=set()
    print('Pilot  drawn     cue frames (zero-based)    hue peak     white      center')
    for pilot,visible,total,rifle in records:
        path=folder/f'pilot{pilot:02}.ffr'
        seen.add(hashlib.sha256(path.read_bytes()).digest())
        samples=np.array([signal_pixels(pilot,frame) for frame in footage(path)])
        # Exclude the established opening and the later rifle demonstration.
        # 0.55 s trigger, 0.18 s pre-roll and a 0.13 s gap before firing.
        bounds=min(83,int((.55-.18+rifle-.13)*18))
        active=samples[10:bounds]
        peak=active.max(axis=0)
        require(len(samples)==84 and len(active)>=10 and np.isfinite(samples).all(),path.name)
        require(peak[0]<.55 and peak[1]<.27 and peak[2]<.69,path.name+' excessive center wash')
        best=[]
        for frame in np.argsort(-active[:,0]):
            candidate=10+int(frame)
            if all(abs(candidate-other)>=3 for other in best):
                best.append(candidate)
            if len(best)>=3:break
        print(f'{pilot:02}   {visible:3}/{total:<3}    {str(best):22}   {peak[0]:7.2%}   {peak[1]:7.2%}   {peak[2]:7.2%}')
    require(len(seen)==len(records),'duplicate recording')
    print(f'Contour PASS   {len(records)} live casts   {len(records)*84:,} decoded frames')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--meshes',action='store_true')
    parser.add_argument('--portraits',action='store_true')
    parser.add_argument('--roll',type=Path,help='Optional isolated PilotRoll directory covering 48 through 59')
    parser.add_argument('--retake',type=int,choices=range(48,60),help='Expect an isolated recording of this pilot only')
    opts=parser.parse_args()
    if opts.retake is not None and opts.roll is None:
        parser.error('--retake needs an isolated --roll folder')
    if not opts.portraits:
        inspect_meshes()
    if not opts.meshes:
        portraits()
    if not opts.meshes and not opts.portraits:
        registration()
        from Operators60Sounds import verify
        verify()
    if opts.roll:
        review_roll(opts.roll,opts.retake)
