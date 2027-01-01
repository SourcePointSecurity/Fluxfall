"""Record and audit native Far Shore frames and the minimap and damage HUD.

python -B Rounds/FarShoreFrames.py --capture Shore01 --publish
python -B Rounds/FarShoreFrames.py

The first command runs isolated offscreen Unreal Editor tests. It writes a
new capture directory for each size under Saved/Verification/Visuals. Repeat
with the same name to resume a stopped pass. --publish installs the selected
PNG files verbatim after every receipt and pixel test passes. Without either
argument this tool verifies only the delivered files and portable catalogue.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import time
import subprocess
import sys

from Editions import VERSION
from HighwaterFrames import ROOT, SIZES, require, inspect, clean
from FarShoreNotes import GALLERY

CATALOGUE=Path(__file__).with_suffix('.json')
FULL=(1920,1080)
VERIFY=ROOT/'Saved/Verification'
MODULE=ROOT/'Binaries/Win64/UnrealEditor-Flux.dll'
MAPS=['ScopeMap','ScopeMapFixed','ScopeBold','ScopeBoldFixed']
HIT='ImpactCue'
# Keys are the destination stems. Values describe the untouched native files.
FIELDS={
    'TrainSlot':{'FarShoreTitle130':'TrainTitle'},
    'Outrider':{'Hangar130':'JourneyTitle'},
    'LaunchGate':{'Slots130':'WindowsEditor/ScreenShot00001','Erase130':'WindowsEditor/ScreenShot00003',
                  'OutlandsBrief130':'LaunchOutlands','LifelineBrief130':'LaunchLifeline'},
    'Outlands':{s:s for s in ('Outlands04Cover','Outlands03District','Outlands14Chase','Outlands15Critical',
        'Outlands20Incoming','Outlands23CapeCast','Outlands05Guardian','Outlands24Spells','Outlands07Arrival',
        'Outlands25DockWarning','Outlands26DockFight')},
    'CoverRoll':{s:s for s in ('Outlands27RollReady','Outlands28RollTurn','Outlands29RollLand')},
    'Cinder':{s:s for s in ('Outlands30Dockcraft','Outlands31CinderPass','Outlands32CinderArrival','Outlands33CinderChart','Outlands34CinderValve','Outlands35CompactWave','Outlands36LanternPass')},
    'OutlandsYard':{s:s for s in ('OutlandsYard02','OutlandsYard07','OutlandsYard12','OutlandsYard17','OutlandsYard22','OutlandsYard27','OutlandsYard32','OutlandsYard37','OutlandsYard42','OutlandsYard47')},
    'OutlandsLine':{s:s for s in ('OutlandsLine05Ferry','OutlandsLine06Storm','OutlandsLine08Complete')},
    'LifelineSweep':{'LifelineMedic':'Lifeline-07b-Medic','LifelineDepot':'Lifeline-14-Depot',
                    'LifelineTender':'Lifeline-13-Skiff','LifelineReceipt':'Lifeline-06-Receipt'},
    'Deckhands':{'Deckhands12Stand':'Deckhands12Stand','Deckhands16Step':'Deckhands16Step'},
    'ShoreEscort':{'NacreGuard130':'Escort03Assist'},
    'Read':{'GravemastCast130':'Read11','GravemastHit130':'Read12'},
    'Merit':{'StationBonus130':'Merit2Report'},
    'Vistas':{'SailmakerStrand130':'BreakshoreVista350','PelicanReaches130':'BreakshoreVista394',
              'SpindleDelta130':'BreakshoreVista438'},
    'Surf':{'SurfConduct130':'Surf1Flow','SurfWildlife130':'Surf2Wild','SurfCrown130':'Surf3Crown'},
    'Landmark':{'SkiffGantry130':'Landmark01_001','GardenRoof130':'Landmark03_035',
                'CommonsBell130':'Landmark06_002','NorthGate130':'Landmark12_034'},
    'Headwater':{'Cistern130':'Cistern130'},
    'SequenceViews':{'SequenceReply130':'SequenceReply','SequenceForms130':'SequenceForms',
                     'SequenceFinish130':'SequenceFinish'},
    'Docklight':{'Docklight130':'OutlandsDocklight','DockLock130':'OutlandsLocked',
                 'DockSteady130':'OutlandsCharging','DockInterrupted130':'OutlandsLosing'},
    'Saltprint':{'WetBoots130':'Saltprint1'},
    'ShoreTracks':{'PetTracks130':'ShoreTracks13'},
    'Picket':{'PicketCaller130':'OutlandsSignal'},
    'LanceOrder':{'LanceOrder130':'Lifeline-19-Lances','LanceLaunch130':'Lifeline-20-Launch'},
    'Signals':{'SignalEcho130':'Signals0Echo','SignalLine130':'Signals0Line','SignalCut130':'Signals0Cut'},
    'Banks':{'BankDunes130':'Banks1Close','BankKelp130':'Banks2Close','BankCattails130':'Banks3Close'},
}

def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()


def hd():
    """Include all four map orientations/styles and each incoming fire state."""
    sys.path.insert(0,str(ROOT/'Art'))
    import ScopeMapQA
    groups=FIELDS.copy()
    for tag in MAPS:
        prefix=tag.replace('Map','')
        stems=[k.replace('Scope',prefix,1) for k,_ in ScopeMapQA.FRAMES]
        groups[tag]={stem+'130':stem for stem in stems}
    groups[HIT]={'Impact'+s+'130':'Impact'+s for s in ('Bolt','Shield','Guard','Defeat')}
    return groups


def arguments(tag):
    text=(ROOT/'Verify.ps1').read_text('utf-8-sig')
    rows=re.findall('^Invoke-FluxCheck "'+clean(tag)+'Check" \'([a-zA-Z0-9 =-]+)\'',text,re.M)
    require(len(rows)==1,'cannot find capture recipe for '+tag)
    args=rows[0].split()
    if '-FluxShots' not in args:
        args.append('-FluxShots')
    require({'-FluxTrial','-RenderOffscreen','-UseFixedTimeStep'}<=set(args),tag+' expected trial flags')
    return args


def audit(entries,where=None):
    expected={name+'.png':(tag+'Check',Path(src).name+'.png') for tag,items in hd().items() for name,src in items.items()}
    require(set(entries)==set(expected) and len(expected)==sum(map(len,hd().values())),'missing or duplicate frames')
    require(all(key+'.png' in expected for key,_ in GALLERY),'missing gallery image')
    seen=set()
    for name,row in sorted(entries.items()):
        digest=inspect(where[name] if where else ROOT/'Previews'/clean(name))
        case,frame=expected[name]
        require(row==dict(case=case,frame=frame,sha256=digest,args=' '.join(arguments(case[:-5]))),name+' delivery mismatch')
        require(digest not in seen,name+' repeats another capture')
        seen.add(digest)
    print('PASS',len(seen),'unique 1920 x 1080 Far Shore screenshots')


def verify_log(case,d,log,size):
    script=log.read_text('utf-8-sig',errors='replace')
    require(log.stat().st_mtime_ns>=MODULE.stat().st_mtime_ns,case+' log too old')
    require('Log file closed' in script and 'complete PASS' in script,case+' missing pass or close')
    for error in ('Fatal error',': Error:','Ensure condition failed','complete FAIL','Failed to compile Material'):
        require(error not in script,case+' '+error)
    line=next(x.partition('LogInit: Command Line: ')[2] for x in script.splitlines() if 'LogInit: Command Line: ' in x)
    flags={'-NoGamepad','-DisablePlugins=XInputDevice','-game','-Multiprocess','-unattended',
           '-NoP4',f'-ResX={size[0]}',f'-ResY={size[1]}',*arguments(case[:-5])}
    require(flags<=set(line.split()),case+' missing flags '+str(flags-set(line.split())))
    require('-UserDir='+d.as_posix()+'/' in line.replace('"','').replace('\\','/'),case+' wrong private directory')
    require(' -NullRHI ' not in line,case+' missing renderer')
    return d/'Saved/Screenshots'


def capture(group,tags,size,build,plans):
    label=group+'_'+str(size[0])+'x'+str(size[1])
    base=VERIFY/'Visuals'/label
    require(not base.is_symlink() and base.resolve()==base, 'unexpected working directory')
    base.mkdir(parents=True,exist_ok=True)
    # Keep completed cases usable across a restart. Every proof includes the
    # launch log and the selected frame digests, not just a success marker.
    verifier=sha(ROOT/'Verify.ps1')
    baseline=dict(editorSha256=build,verifierSha256=verifier,size=list(size))
    env=dict(os.environ,FLUX_CAPTURE_GROUP=label,FLUX_CAPTURE_SIZE=f'{size[0]}x{size[1]}',FLUX_CAPTURE_SHOTS='1')
    for tag in tags:
        case=tag+'Check'
        d=base/case
        require(d.resolve()==d and d.parent==base and not d.is_symlink(),'unexpected capture path')
        stamp=base/(case+'.json')
        require(stamp.resolve()==stamp and not stamp.is_symlink(),'unexpected receipt path')
        first=not stamp.is_file()
        if first:
            # Interrupted attempts are kept. A fresh user directory prevents
            # Unreal from numbering a new capture after an incomplete sequence.
            if d.exists():
                require(d.is_dir() and d.resolve().parent==base and base.resolve()==base,'unexpected old capture')
                retired=base/(case+'-interrupted-'+str(time.time_ns()))
                require(retired.resolve().parent==base and not retired.exists(),'capture path conflict')
                d.rename(retired)
            subprocess.run([sys.executable,'-B','-u','Rounds/VerifyTogether.py','--workers','1','--only',case],
                           cwd=ROOT,env=env,check=True)
            require(build==sha(MODULE) and verifier==sha(ROOT/'Verify.ps1'),'build or recipe changed')
            require(d.resolve()==d,'capture working path changed')
            live=VERIFY/(case+'.log')
            verify_log(case,d,live,size)
            with (d/'Editor.log').open('xb') as copy:
                copy.write(live.read_bytes())
            require(sha(live)==sha(d/'Editor.log'),'capture log changed')
        shots=verify_log(case,d,d/'Editor.log',size)
        digests={}
        for stem in plans[tag].values():
            p=shots/(stem+'.png')
            require(p.resolve().is_relative_to(shots.resolve()) and not p.is_symlink(),'unexpected frame')
            digests[stem]=inspect(p,size)
        recipe=dict(**baseline,case=case,log=sha(d/'Editor.log'),frames=digests)
        if first:
            temp=base/(case+'-'+str(time.time_ns())+'.writing')
            with temp.open('x',encoding='utf-8') as file:
                json.dump(recipe,file,sort_keys=True)
                file.flush()
                os.fsync(file.fileno())
            temp.replace(stamp)
        require(json.loads(stamp.read_text('utf8'))==recipe,case+' has changed since capture')
        yield tag,shots


def run(group,publish):
    require(re.fullmatch('[A-Za-z0-9_-]{1,25}',group),'invalid capture prefix')
    scenes=hd()
    import ScopeMapQA, BoldMapQA, ImpactCueQA, DepartureQA, HangarFraming, VerifyTogether
    # Simulated cameras can run without the GPU. Screenshot requests cannot.
    selector, rules=VerifyTogether.contract(ROOT)
    for tag in scenes:
        require(selector.search(rules[tag+'Check'][0]),'no renderer for '+tag+'Check in Verify.ps1')
    module=sha(MODULE)
    frames,originals,photos={}, {}, set()
    briefings=[]
    framing=[]
    maps=hits=0
    for size in (FULL,*(s for s in SIZES if s!=FULL)):
        active=list(scenes) if size==FULL else ['LaunchGate']+MAPS+([HIT] if size!=(1600,900) else [])
        for tag,d in capture(group,active,size,module,scenes):
            if tag in MAPS:
                fixed=tag.endswith('Fixed')
                bold='Bold' in tag
                if bold: BoldMapQA.verify(d,fixed)
                else: ScopeMapQA.verify(d,fixed,True)
                ScopeMapQA.check_aid(d/(tag.replace('Map','')+'Notices.png'),fixed,bold)
                maps+=len(scenes[tag])
            if tag==HIT:
                ImpactCueQA.verify(d)
                hits+=len(scenes[tag])
            for key,src in scenes[tag].items():
                f=d/(src+'.png')
                require(f.resolve().is_relative_to(d.resolve()) and not f.is_symlink(),'unexpected source')
                require(f.stat().st_mtime_ns>=MODULE.stat().st_mtime_ns,'old capture '+f.name)
                digest=inspect(f,size)
                if tag=='LaunchGate' and key.endswith('Brief130'):
                    mode=key.removesuffix('Brief130')
                    briefings.append(DepartureQA.measure(f,mode,size,True))
                    framing.append(HangarFraming.measure(f,mode,size,True))
                require(digest not in photos,tag+' duplicate screenshot '+f.name)
                photos.add(digest)
                if size==FULL:
                    name=key+'.png'
                    originals[name]=f
                    frames[name]=dict(sha256=digest,case=tag+'Check',frame=f.name,args=' '.join(arguments(tag)))
    require(maps==60 and hits==16,'HUD view count failed')
    require(module==sha(MODULE),'editor changed during verification')
    print('Briefings',DepartureQA.review(briefings,SIZES,frames))
    print('Operator framing',HangarFraming.review(framing,SIZES,frames))
    report=dict(version=VERSION,editorSha256=module,mapViews=maps,impactViews=hits,briefings=briefings,
                framing=framing,frames=frames)
    audit(frames,originals)
    if publish:
        for name,f in originals.items():
            dest=ROOT/'Previews'/clean(name)
            require(dest.resolve().parent==ROOT/'Previews' and not dest.is_symlink(),'unexpected output path')
            if not dest.exists() or sha(dest)!=frames[name]['sha256']:
                swap=dest.with_suffix('.png.new')
                with swap.open('xb') as target:
                    target.write(f.read_bytes())
                require(inspect(swap)==frames[name]['sha256'],'copy failed')
                swap.replace(dest)
        audit(frames)
        tmp=CATALOGUE.with_suffix('.json.new')
        with tmp.open('x',encoding='utf8',newline='\n') as out:
            json.dump(report,out,indent=2,sort_keys=True)
            out.write('\n')
        tmp.replace(CATALOGUE)
    print(f'PASS {maps} map and {hits} combat views across {len(SIZES)} viewport sizes')


if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--capture',metavar='PREFIX')
    ap.add_argument('--publish',action='store_true',help='Install verified original PNGs and their catalogue')
    opt=ap.parse_args()
    if opt.capture:
        run(opt.capture,opt.publish)
    elif opt.publish:
        ap.error('Supply a --capture prefix to publish')
    else:
        doc=json.loads(CATALOGUE.read_text('utf-8'))
        require(doc['version']==VERSION and re.fullmatch('[0-9a-f]{64}',doc['editorSha256']),'invalid build identity')
        require(doc['mapViews']==60 and doc['impactViews']==16,'incomplete HUD proof')
        audit(doc['frames'])
        import DepartureQA, HangarFraming
        print('Briefings',DepartureQA.review(doc['briefings'],SIZES,doc['frames']))
        print('Operator framing',HangarFraming.review(doc['framing'],SIZES,doc['frames']))
