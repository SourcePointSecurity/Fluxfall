"""Read native viewer pixels from Unreal, independent of the scene transforms.

Run python -B Art/StudioViewportQA.py --group Studio01 --capture once
before the main suite, then omit --capture for read-only rechecks. Every
recorded image is tied to its private editor run, build and recipe. Only
the rendered images are measured. No user saves or controller input.
"""
from pathlib import Path
import argparse
import json
import re
import sys

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'Rounds'))
import FarShoreFrames as native

CASES = {
    'Bench': 'BenchHome BenchScope BenchMagazine BenchExpandedInspect BenchSensor BenchDockTurn BenchCoat BenchCoatLocked BenchCoatDrag',
    'ArmorShop': 'SuitFirst SuitTurned SuitRing SuitCapeLoupe SuitChest SuitRightBand SuitRear SuitComplete',
    'GunsmithStudio': 'StudioAssembly StudioIron StudioCompare StudioDraft StudioDock StudioFamily05 StudioFamily60',
    'GearStudio': 'Gear01 Gear02 Gear04 Gear05 Gear06 Gear28 Gear80 Gear109',
}
PLANS = {case: {stem:stem for stem in names.split()} for case,names in CASES.items()}
SIZES = ((1280,720),(1600,1200),(1680,720))
VISUALS = ROOT/'Saved/Verification/Visuals'


def require(test, message):
    if not test:
        raise ValueError(message)


def screens(group, enabled=False):
    require(re.fullmatch('[a-zA-Z0-9_-]{1,25}',group),'Invalid capture group')
    build = native.sha(native.MODULE)
    # The read-only path must never launch a missing test.
    if not enabled:
        for w,h in SIZES:
            base = VISUALS/f'{group}_{w}x{h}'
            require(base.resolve()==base and base.is_dir(),'Missing native folder '+base.name)
            for case in PLANS:
                require((base/(case+'Check.json')).is_file(),'Missing capture '+case+' in '+base.name)
    frames = {}
    digests = set()
    for size in SIZES:
        if enabled:
            deliveries = native.capture(group,PLANS,size,build,PLANS)
        else:
            deliveries = readback(group,size,build)
        for case,shots in deliveries:
            for stem in PLANS[case]:
                path = shots/(stem+'.png')
                digest = native.inspect(path,size)
                require(digest not in digests, 'Repeated frame '+path.name)
                frames[size,stem] = (path,digest)
                digests.add(digest)
    require(len(frames)==len(SIZES)*sum(map(len,PLANS.values())) and native.sha(native.MODULE)==build, 'Incomplete or mixed camera cohort')
    return frames,build


def readback(group,size,build):
    base = VISUALS/f'{group}_{size[0]}x{size[1]}'
    for tag,names in PLANS.items():
        name = tag+'Check'
        run,receipt = base/name,base/(name+'.json')
        log = run/'Editor.log'
        for path in (run,log,receipt):
            require(path.resolve()==path and not path.is_symlink(),'Unexpected capture path')
        shots = native.verify_log(name,run,log,size)
        hashes = {}
        for key in names:
            path = shots/(key+'.png')
            require(path.resolve()==path and not path.is_symlink(),'Unexpected image path')
            hashes[key] = native.inspect(path,size)
        expected = dict(editorSha256=build, verifierSha256=native.sha(ROOT/'Verify.ps1'),
                        size=list(size), case=name, log=native.sha(log),frames=hashes)
        require(json.loads(receipt.read_bytes())==expected,'Stale receipt for '+name)
        yield tag,shots


def sample(record):
    path,digest = record
    require(native.sha(path)==digest,'File changed after readback')
    with Image.open(path) as im:
        width,height = im.size
        scale = min(width/1280,height/720)
        # Read the nearest native sample at the center of each logical pixel.
        x = np.floor((np.arange(1280)+.5-640)*scale+width/2).astype(int)
        y = np.floor((np.arange(720)+.5-360)*scale+height/2).astype(int)
        return np.asarray(im)[y[:,None],x,:3].astype(np.int16)

# Each search region is inside an unobstructed part of the 1280 x 720 HUD.
# The second rectangle bounds the lit metal at normal zoom. Partial close-ups
# are intentional and therefore have their own checks below.
LIMITS = {
    'Gear04':         ((190,143,1097,478), (366,150,955,430), 13500),
    'Gear01':         ((160,146,1120,483), (200,149,1076,482), 14400),
    'StudioAssembly': ((140,126,1085,539), (245,191,986,481), 9000),
    'BenchScope':     ((430,119,1110,337), (486,120,1082,335), 7200),
    'BenchCoat':      ((370,147,1225,492), (500,196,1201,454), 8400),
    'StudioDock':     ((425,120,1130,337), (494,123,1072,332), 5050),
}
for _label in ('First','Complete','Rear','Turned'):
    LIMITS['Suit'+_label] = ((344,134,780,550),(470,148,662,549),5750)

LENSES = {
    'SuitRing': (678,343,102), 'SuitRightBand': (449,343,102),
    'SuitCapeLoupe': (690,453,86), 'SuitChest': (690,453,86),
}
LEVER = 'BenchExpandedInspect'


def silhouette(frame, stem):
    (x,y,X,Y),wanted,floor = LIMITS[stem]
    bright = frame.max(axis=2)>116
    j,i = np.where(bright[y:Y,x:X])
    require(len(i)>=floor,stem+' empty foreground')
    bounds = (int(i.min()+x),int(j.min()+y),int(i.max()+x),int(j.max()+y))
    # The off-center gun camera fits the three-dimensional bounds at a
    # fixed depth. The visible width changes with the projection, even when
    # its center is steady. Check center and span independently.
    for axis in (0,1):
        span = bounds[axis+2]-bounds[axis]
        mid = (bounds[axis+2]+bounds[axis])/2
        intended = wanted[axis+2]-wanted[axis]
        center = (wanted[axis]+wanted[axis+2])/2
        allowed = .10 if axis==0 and stem in ('BenchScope','BenchCoat','StudioDock') else .075
        require(abs(span-intended)<=max(8,allowed*intended) and abs(mid-center)<=12,
                stem+' framing '+str(bounds))
    if stem.startswith('Suit'):
        for title,l,t,r,b,minimum in (('visor',490,132,638,210,560),('torso',486,222,642,304,1150),
                                      ('left boot',452,489,559,542,205),('right boot',568,489,674,542,205)):
            require(int(bright[t:b,l:r].sum())>=minimum,stem+' lost '+title)
    return bounds


def loupe(frame, stem):
    x,y,radius = LENSES[stem]
    side = radius+10
    square = frame[y-side:y+side,x-side:x+side]
    r,g,b = square.transpose(2,0,1)
    metal = (r>158)&(g>72)&(r>1.15*g)&(b<.7*r)
    v,u = np.ogrid[-side:side,-side:side]
    distance = np.hypot(v+.5,u+.5)
    rim = metal&(distance>radius-6)&(distance<radius+3)
    azimuth = (np.arctan2(v+.5,u+.5)+np.pi)*16/np.pi
    hits = np.bincount(azimuth[rim].astype(int),minlength=32)
    # The three brass clamps and dark lettering interrupt the ring. Check
    # most sectors, then the opposite edges and the actual magnified item.
    require(rim.sum()>radius*9 and int((hits>8).sum())>=23,stem+' broken or shifted ring')
    j,i = np.where(rim)
    center = (x-side+(int(i.min())+int(i.max())+1)/2,
              y-side+(int(j.min())+int(j.max())+1)/2)
    require(abs(center[0]-x)<=4 and abs(center[1]-y)<=4,stem+' optical center')
    middle = square[distance<.6*radius].max(axis=1)
    require((middle>128).sum()>len(middle)*.10 and middle.std()>28,stem+' empty mount')
    return center


def marker(frame):
    r,g,b = frame.transpose(2,0,1)
    mint = (r<170)&(g>235)&(b>190)&(b<253)
    corners=[]
    for x,y in ((598,301),(684,301),(598,383),(684,383)):
        j,i = np.where(mint[y-12:y+12,x-12:x+12])
        require(len(i)>=10 and int(i.max()-i.min())>=5 and int(j.max()-j.min())>=5,'Missing socket tick')
        corners.append((int((i.max()+i.min())/2+x-12),int((j.max()+j.min())/2+y-12)))
    # The frame is a projection, the violet double pivot belongs to the gun.
    # Losing either pivot must fail even if all four HUD marks still draw.
    enamel = (r>139)&(b>185)&(b>g+24)&(r>g+14)
    for x,y in ((629,326),(649,358)):
        require(enamel[y-16:y+16,x-16:x+16].sum()>57,'Missing violet lever pivot')
    return tuple(v for pair in corners for v in pair)


def measure(frame,stem):
    if stem in LENSES:return loupe(frame,stem)
    if stem in LIMITS:return silhouette(frame,stem)
    if stem==LEVER:return marker(frame)
    raise ValueError('Unknown studio view '+stem)


def challenges(frame,stem):
    """Withhold evidence or displace samples in memory only."""
    edits=[]
    if stem in LIMITS:
        l,t,r,b = LIMITS[stem][0]
        edits.append((l,t,r,b))
        if stem.startswith('Suit'):
            edits.extend(((490,132,638,210),(486,222,642,304),
                          (452,489,559,542),(568,489,674,542)))
        else:
            left,_,right,_ = LIMITS[stem][1]
            edits.extend(((l,t,left+69,b),(right-69,t,r,b)))
    elif stem in LENSES:
        x,y,rad = LENSES[stem]
        edits.extend(((x-rad-5,y-rad-5,x+rad+5,y-5),
                      (x-rad*.65,y-rad*.65,x+rad*.65,y+rad*.65)))
    elif stem==LEVER:
        edits.extend((x-13,y-13,x+13,y+13) for x,y in ((598,301),(684,301),(598,383),(684,383)))
        edits.extend((x-17,y-17,x+17,y+17) for x,y in ((629,326),(649,358)))
    for rect in edits:
        altered = frame.copy()
        l,t,r,b=map(int,rect)
        altered[t:b,l:r]=0
        try: measure(altered,stem)
        except ValueError: continue
        raise ValueError('Fault not caught '+stem+str(rect))
    return len(edits)


def review(group,challenge=False,capture=False):
    frames,build=screens(group,capture)
    total=0
    proof={}
    for name in [*LIMITS,*LENSES,LEVER]:
        rows=[]
        for size in SIZES:
            data=sample(frames[size,name])
            row=measure(data,name)
            rows.append(row)
            if challenge:total+=challenges(data,name)
        # The full body, lever, and loupe must stay registered to the HUD.
        # The large side-on gun fits may move up to 5% of the lit width.
        error=max(max(c)-min(c) for c in zip(*rows))
        if name in LIMITS:
            _,(left,_,right,_),_ = LIMITS[name]
            tolerance=max(10,(right-left)*.05)
        else:
            tolerance=5
        require(error<=tolerance,
                f'{name} differs across resolutions {rows}')
        proof[name]=dict(maximumSpread=error,samples=rows)
    return dict(editorSha256=build, resolutions=[list(s) for s in SIZES],
                frames=len(frames),measured=len(proof)*len(SIZES),rejections=total,
                landmarks=proof, frameDigests={f'{w}x{h}/{name}':digest for ((w,h),name),(_,digest) in frames.items()})


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--group',required=True)
    cli.add_argument('--capture',action='store_true')
    cli.add_argument('--challenge',action='store_true')
    opt=cli.parse_args()
    report=review(opt.group,opt.challenge,opt.capture)
    for name,item in report['landmarks'].items():
        print(name,'maximum spread',item['maximumSpread'])
    print('PASS',report['frames'],'native images,',report['measured'],'landmark checks,',
          report['rejections'],'faults rejected,',len(report['resolutions']),'aspect ratios')
