"""Check the Highwater capture collection without editing any PNGs or running Unreal.

With --captures, verify each delivery byte against an isolated editor run and
rerun the three HUD pixel checks on the original 76 frames. The optional
catalogue is portable. It contains file names, test switches and digests only.
"""
import argparse
import collections
import hashlib
import json
from pathlib import Path
import re
import struct
import sys

from PIL import Image
from Editions import VERSION

ROOT=Path(__file__).resolve().parents[1]
CATALOGUE=Path(__file__).with_name('HighwaterFrames.json')
SIZES=((1280,720),(1600,900),(1920,1080),(1600,1200),(1680,720))


def require(ok,why):
    if not ok:
        raise ValueError(why)


def inspect(file, size=(1920,1080)):
    data=file.read_bytes()
    require(data.startswith(b'\x89PNG\r\n\x1a\n'),file.name+' format')
    require(struct.unpack('>II',data[16:24])==size,file.name+' dimensions')
    with Image.open(file) as im:
        require(im.format=='PNG' and im.mode in ('RGB','RGBA'),file.name+' colors')
        im.verify()
    return hashlib.sha256(data).hexdigest()


def clean(name):
    require(re.fullmatch('[A-Za-z0-9_.-]+',name) and not name.startswith('.'),'invalid capture name')
    return name


def published():
    # Skyvault 121 is the district number in an older Crosswind series.
    return {p.name for p in (ROOT/'Previews').glob('*121.png') if p.name!='Skyvault121.png'}


def audit(entries):
    require(len(entries)==132 and set(entries)==published(),'missing or extra Highwater frame')
    unique={}
    for name,frame in sorted(entries.items()):
        digest=inspect(ROOT/'Previews'/clean(name))
        require(digest==frame['sha256'],name+' differs from the verified capture')
        require(digest not in unique,'duplicate frames '+name+' and '+unique.get(digest,''))
        unique[digest]=name
        clean(frame['frame'])
        require('-FluxShots' in frame['args'].split() and re.fullmatch(r'[A-Za-z0-9 =-]+',frame['args']),name+' switches')
    print(f'PASS {len(unique)} distinct Highwater screenshots at 1920 x 1080')


def receipt(folder, tag, case, size, module):
    log=folder/(clean(tag)+'.log')
    body=log.read_text('utf-8-sig',errors='replace')
    require(log.stat().st_mtime_ns>=module.stat().st_mtime_ns,tag+' predates editor build')
    require('Log file closed' in body and case['pass']+' PASS' in body,tag+' missing completion')
    for error in ('Fatal error',': Error:','Ensure condition failed','complete FAIL'):
        require(error not in body,tag+' '+error)
    command=next(line.split('LogInit: Command Line: ',1)[1] for line in body.splitlines() if 'LogInit: Command Line: ' in line)
    switches=set(command.split())
    required={'-RenderOffscreen','-NoGamepad','-DisablePlugins=XInputDevice','-FluxTrial','-game',
              '-UseFixedTimeStep',f'-ResX={size[0]}',f'-ResY={size[1]}',*case['args'].split()}
    require(required<=switches,tag+' expected '+str(required-switches))
    require(any(s.startswith('-UserDir=') and (tag+'User') in s for s in switches),tag+' private user directory')
    # Only switch values go into the catalogue. Never publish user paths.
    shots=folder/(tag+'User')/'Saved/Screenshots'
    require(shots.resolve().is_relative_to(folder.resolve()),tag+' outside capture area')
    return shots


def native(folder, tests):
    sys.path.insert(0,str(ROOT/'Art'))
    import ScopeMapQA, BoldMapQA, ImpactCueQA
    module=ROOT/'Binaries/Win64/UnrealEditor-Flux.dll'
    dll=hashlib.sha256(module.read_bytes()).hexdigest()
    data={}
    hud=collections.Counter()
    used=set()
    for t in tests:
        size=tuple(t['size'])
        shots=receipt(folder,t['tag'],t,size,module)
        switches=set(t['args'].split())
        if '-FluxScopeMap' in switches:
            fixed='-FluxScopeFixed' in switches
            bold='-FluxScopeBold' in switches
            if bold:
                BoldMapQA.verify(shots,fixed)
            else:
                ScopeMapQA.verify(shots,fixed,True)
            prefix='Scope'+('Bold' if bold else '')+('Fixed' if fixed else '')
            names=[n.replace('Scope',prefix,1)+'.png' for n,_ in ScopeMapQA.FRAMES]
            ScopeMapQA.check_aid(shots/(prefix+'Notices.png'), fixed, bold)
            hud[('map',size,fixed,bold)]+=1
        elif '-FluxImpactCue' in switches:
            ImpactCueQA.verify(shots)
            names=['Impact'+suffix+'.png' for suffix in ('Bolt','Shield','Guard','Defeat')]
            hud[('impact',size)]+=1
        else:
            names=[]
        for name in names:
            digest=inspect(shots/name,size)
            require(digest not in used,t['tag']+' repeated HUD photo '+name)
            used.add(digest)
        for key,src in t['captures'].items():
            name=clean(key)+'121.png'
            require(name not in data and size==(1920,1080),'bad frame '+name)
            source=Path(src)
            require((shots/source).resolve().is_relative_to(shots.resolve()),'capture path')
            digest=inspect(shots/source)
            data[name]=dict(sha256=digest,frame=source.name,args=t['args'])
    for size in SIZES:
        for fixed in (False,True):
            for bold in (False,True):
                require(hud['map',size,fixed,bold]==1,'missing map settings or resolution')
        if size!=(1600,900):
            require(hud['impact',size]==1,'missing impact trial')
    require(len(used)==76 and sum(hud.values())==24,'HUD coverage')
    require(dll==hashlib.sha256(module.read_bytes()).hexdigest(),'editor changed during capture validation')
    return dict(version=VERSION,editorSha256=dll,frames=dict(sorted(data.items())),mapViews=60,impactViews=16)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--captures',type=Path,help='Local list of isolated trial folders, sizes and expected outputs')
    parser.add_argument('--publish',action='store_true',help='Refresh the portable catalogue after full validation')
    args=parser.parse_args()
    if args.publish and not args.captures:
        parser.error('--publish requires native captures')
    if args.captures:
        result=native(args.captures.parent,json.loads(args.captures.read_text('utf-8-sig')))
    else:
        result=json.loads(CATALOGUE.read_text('utf-8'))
    require(result['version']==VERSION and result['mapViews']==60 and result['impactViews']==16,'stale release')
    audit(result['frames'])
    if args.publish:
        tmp=CATALOGUE.with_suffix('.json.tmp')
        tmp.write_text(json.dumps(result,indent=1)+'\n',encoding='utf-8')
        tmp.replace(CATALOGUE)
    elif args.captures:
        require(result==json.loads(CATALOGUE.read_text('utf-8')),'stale catalogue')
