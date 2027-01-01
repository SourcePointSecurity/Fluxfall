"""Run the optional fresh-character playthroughs in private Unreal editor profiles.

With no arguments, print the intended opening roster. --run and --check require
--out below Saved. Use --only 0,2,17 for a targeted repeat in a fresh folder.
Use --rotation 1 or 2 for the two alternate paths. These use a different
operator, different seed, next mode and controller action chords. The replay
aims the camera programmatically in all three passes.
To continue a stopped run, repeat --run with the same rotation, a NEW --out
directory and --recover-from Saved/old-run. Only completed, reverified logs
from this editor build and roster can be reused. Old logs are never edited.
Do not launch a standalone player or connect to XInput.
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

from ReleaseChecks import check, opening_report, decode, ERROR

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'Source'/'Flux'
CLASSES=120
OPERATORS=60
PATHS=CLASSES*3
ROTATIONS=3
DLL=ROOT/'Binaries'/'Win64'/'UnrealEditor-Flux.dll'
EDITOR=Path.home()/'Epic Games'/'UE_5.9'/'Engine'/'Binaries'/'Win64'/'UnrealEditor-Cmd.exe'


def mix(x):
    x &= 0xffffffff
    x = ((x ^ (x >> 16)) * 0x7feb352d) & 0xffffffff
    x = ((x ^ (x >> 15)) * 0x846ca68b) & 0xffffffff
    return x ^ (x >> 16)


def opener(seed):
    # Independent prediction of the opening card. Compare with the district
    # actually entered from the menu, not just with a second table lookup.
    key=mix(seed+0x11cd54eb)
    biome=key%3
    return 162+6*biome+mix(key+0x371ddc91*(1+biome))%6


def roster(rotation=0):
    check(rotation in (0,1,2), 'invalid rotation')
    arena=(SRC/'Arena.cpp').read_text('utf-8-sig').split('static FString WayfindingTitle(int32 Plan)\n{')[-1]
    names=re.findall(r'TEXT\("([^"]+)"\)',arena.split('static_assert(UE_ARRAY_COUNT(Names)')[0])
    check(len(names)==192, 'district roster')
    check([names[opener(i)] for i in (757,758,759)]==['Noon Chapel','Brine Mill','Aureate Cut'], 'baseline layouts')
    header=(SRC/'VocationRules.h').read_text('utf-8-sig')
    declared=header.split('enum EKind:int {',1)[1].split('Count };',1)[0]
    entries=(SRC/'VocationSeasClasses.inl').read_text('utf-8-sig')
    declared=declared.replace('#include "VocationSeasClasses.inl"',entries)
    classes=re.findall(r'\b([A-Za-z]+)\s*,',re.sub(r'//[^\n]*','',declared))
    check(len(classes)==len(set(classes))==CLASSES, 'class roster')
    rows=[]
    for i,name in enumerate(classes):
        # Rotate sites and modes independently of the branch key.
        route=(i//3+i%3+rotation)%3
        card=162+(i*7+5*rotation)%18
        base=1800+300*i+10000*rotation
        seed=next(n for n in range(base,base+300) if opener(n)==card)
        # A nine-seat shift gives each operator two turns with each button
        # and in each mode, across six classes and six distinct districts.
        slot=i%OPERATORS
        column=slot%9
        size=1+(OPERATORS-1-column)//9
        hero=column+9*((slot//9+rotation)%size)
        rows.append(dict(id=i,role=name,hero=hero,branch=(i+rotation)%3,
                         mode=route,world=seed,district=names[card]))
    check(len(set(row['district'] for row in rows))==18, 'missing a starting district')
    check(len(set(row['hero'] for row in rows))==OPERATORS, 'missing an operator')
    check(all(sum(row['hero']==pilot for row in rows)==2 for pilot in range(OPERATORS)),'uneven operator pairing')
    check(len(set((row['branch'],row['mode']) for row in rows))==9, 'missing a mode and button pair')
    return rows


def label(row):
    return f"Crew{row['id']:02d}"


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def document(value):
    # Match the original write_text output, including native line endings.
    return (json.dumps(value,indent=2)+'\n').replace('\n',os.linesep).encode('utf-8')


def publish(path, data):
    # A truncated .tmp file can never count as a successful run or row.
    temp=path.with_suffix(path.suffix+'.tmp')
    with temp.open('xb') as f:
        f.write(data)
        f.flush()
        os.fsync(f.fileno())
    temp.replace(path)


def checkpoint(spec, log, report):
    return document(dict(specSha256=spec,logMtimeNs=log.stat().st_mtime_ns,report=report))


def proof_file(folder, name):
    path=folder/name
    check(path.is_file() and not path.is_symlink() and path.resolve().parent==folder,
          'invalid evidence file '+name)
    return path


def loss(row, log):
    """Distinguish an exhausted three-life run from a stopped editor or a failed check."""
    raw=log.read_bytes()
    text=decode(raw)
    tag='LogTemp: Display: HarborRun '
    if tag+'complete FAIL retries ' not in text:
        return None
    check(log.stat().st_mtime>=DLL.stat().st_mtime and 'Log file closed' in text and
          not ERROR.search(text), 'stale or incomplete attempt '+log.name)
    shift=(row['branch']-row['id'])%ROTATIONS
    fields={'FluxHarborClass':row['id'],'FluxHarborWorld':row['world'],'FluxRoute':row['mode']}
    if shift:
        fields['FluxHarborShift']=shift
    for key,value in fields.items():
        check(re.search(fr'-{key}={value}(?!\d)',text), 'different attempt '+key)
    check(text.count(tag+'complete ')==1 and
          re.search(fr'HarborRun complete FAIL retries route={row["mode"]} .*?deaths=3\b',text),
          'wrong loss result')
    start=tag+f'enter route={row["mode"]} layout={row["world"]+7919} district={row["district"]} pet={3+row["mode"]} wave=1'
    check(text.count(start)==text.count(tag+'enter ')==3,'wrong loss schedule')
    downs=[float(t) for t in re.findall(r'HarborRun down ([0-9.]+)s kills=',text)]
    check(len(downs)==3 and min(downs)>0, 'wrong loss timeline')
    return dict(sha256=hashlib.sha256(raw).hexdigest(),defeats=downs)


def earlier(row,folder):
    """Use only original, re-readable gameplay losses for the same build and seed."""
    prefix=label(row)+'.previous.'
    logs=sorted(folder.glob(prefix+'*.log'))
    history=[]
    for i,path in enumerate(logs):
        log=proof_file(folder,prefix+f'{i:04}.log')
        record=loss(row,log)
        check(path==log and record is not None,'invalid loss file')
        history.append((log,record))
    check(len({record['sha256'] for _,record in history})==len(history),'duplicate earlier run')
    return history


def carry(row,source,out,passed):
    history=earlier(row,source)
    name=label(row)
    if not passed and (source/(name+'.log')).exists():
        latest=proof_file(source,name+'.log')
        proof=loss(row,latest)
        if proof:
            history.append((latest,proof))
    for i,(log,proof) in enumerate(history):
        target=out/(name+f'.previous.{i:04}.log')
        shutil.copy2(log,target)
        check(loss(row,target)==proof,'loss copy changed')


def reuse(row, source, out, spec):
    name=label(row)
    if not (source/(name+'.pass.json')).exists():
        return None
    try:
        log=proof_file(source,name+'.log')
        marker=proof_file(source,name+'.pass.json')
        report=verify(row,source)
        check(marker.read_bytes()==checkpoint(spec,log,report),'checkpoint does not match log')
    except (ValueError, LookupError, OSError) as error:
        print('REJECT',name,'checkpoint:',error,'- running fresh',flush=True)
        return None
    # Copy the verified log alone. No old profiles, editor state or launch
    # output enter the new private directory. Verify the copy independently.
    target=out/log.name
    shutil.copy2(log,target)
    check(target.stat().st_mtime_ns==log.stat().st_mtime_ns,'copy changed log timestamp')
    return report


def execute(row, out, *, tide_play=False):
    name=label(row)
    private=(out/name)
    private.mkdir(exist_ok=False)
    args=[str(EDITOR),str(ROOT/'Flux.uproject'),'-game','-Multiprocess','-NoGamepad','-DisablePlugins=XInputDevice','-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False',
          '-NoSound','-NoP4','-NoLiveCoding','-unattended','-NoSplash','-NoVSync','-NullRHI','-RenderOffscreen',
          '-UseFixedTimeStep','-FPS=30','-FluxTrial','-FluxSiege','-FluxHarborRun',f"-FluxRoute={row['mode']}",
          f"-FluxHarborClass={row['id']}",f"-FluxHarborWorld={row['world']}",
          f"-UserDir={private.as_posix()}/",f"-abslog={out/(name+'.log')}"]
    if tide_play:
        check(row['mode']==4, 'the two-shore pilot requires Outlands')
        args.append('-FluxTidePlay')
    rotation=(row["branch"]-row["id"])%3
    if rotation:args.append(f'-FluxHarborShift={rotation}')
    with (out/(name+'.txt')).open('xb') as console:
        result=subprocess.run(args,cwd=ROOT,stdout=console,stderr=subprocess.STDOUT,timeout=600,
                              creationflags=subprocess.CREATE_NO_WINDOW)
    check(result.returncode==0, f'{name} editor status {result.returncode}')


def verify(row, out):
    logfile=out/(label(row)+'.log')
    check(logfile.stat().st_mtime>=DLL.stat().st_mtime,'stale report')
    raw=logfile.read_bytes()
    data=decode(raw)
    why=re.findall(r'HarborRun complete FAIL ([^\r\n]+)',data)
    check(not why,' '.join(why))
    check('Log file closed' in data and not ERROR.search(data), 'failure or incomplete log')
    report=opening_report(data,row['mode'])
    entries=re.findall(r'HarborRun enter route=\d+ layout=(\d+) district=(.+?) pet=\d+ wave=1',data)
    check(entries and all(int(layout)==row['world']+7919 and district==row['district'] for layout,district in entries),
          f'unexpected opener {entries}')
    records=re.findall(r'HarborRun crew hero=(\d+) class=(\d+) branch=(\d+) seed=(\d+) earned=(\d+) signatures=(\d+) casts=(\d+)',data)
    check(len(records)==1, 'missing or duplicate crew result')
    rotation=(row["branch"]-row["id"])%3
    pads=re.findall(r'HarborRun action pad shift=(\d+) signature=(\d+) branch=(\d+) attempts=(\d+)',data)
    check(len(pads)==int(bool(rotation)), 'missing or unexpected action controller trace')
    if rotation:
        shift,powers,lane,attempts=map(int,pads[0])
        check(shift==rotation and lane==row['branch'] and powers>=int(records[0][5]) and
              attempts>=int(records[0][6]),'missing controller chord presses')
    hero,role,branch,seed,xp,signatures,casts=map(int,records[0])
    check((hero,role,branch,seed)==(row['hero'],row['id'],row['branch'],row['world']), 'wrong build')
    check(min(xp,signatures,casts)>0, 'no class progression or action')
    deaths=len(re.findall(r'LogTemp: Display: HarborRun down [\d.]+s kills=',data))
    check(deaths==report['clear']['deaths'] and len(entries)==1+deaths,'attempt count disagrees with replay')
    check(0<=deaths<=2,'invalid cleared attempt number')
    return dict(**row,earned=xp,signatures=signatures,casts=casts,sha256=hashlib.sha256(raw).hexdigest(),
                earlier=[item for _,item in earlier(row,out)],**report)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    action=p.add_mutually_exclusive_group()
    action.add_argument('--run',action='store_true')
    action.add_argument('--check',action='store_true')
    p.add_argument('--out',type=Path)
    p.add_argument('--recover-from',type=Path,help='reuse proven rows from a stopped run in Saved, with --run and a new --out')
    p.add_argument('--only',help='comma-separated class indices')
    p.add_argument('--rotation',type=int,choices=(0,1,2),default=0,help='rotate mode, branch and operator')
    p.add_argument('--stop',action='store_true',help='stop on first test failure')
    args=p.parse_args()
    if args.recover_from and not args.run:
        p.error('--recover-from requires --run and a new --out')
    rows=all_rows=roster(args.rotation)
    if args.only:
        ids=list(map(int,args.only.split(',')))
        check(len(set(ids))==len(ids) and all(0<=i<len(rows) for i in ids),'invalid class indices')
        rows=[rows[i] for i in ids]
    if not (args.run or args.check):
        for row in rows:print(*row.values())
        return 0
    if not args.out:p.error('give a fresh output folder under Saved')
    out=args.out.resolve()
    check((ROOT/'Saved').resolve() in out.parents,'output must be inside Saved')
    check(DLL.is_file(),'compile the editor module first')
    build=digest(DLL)
    source=args.recover_from.resolve() if args.recover_from else None
    if args.run:
        check(EDITOR.is_file(),'install UE 5.9')
        # Bind the full roster, so a verified subset can seed the same
        # rotation without making any assumption about its missing rows.
        metadata=document(dict(format=1,editorSha256=build,runnerSha256=digest(Path(__file__)),
                               rotation=args.rotation,roster=all_rows))
        spec=hashlib.sha256(metadata).hexdigest()
        if source:
            check(source.is_dir() and (ROOT/'Saved').resolve() in source.parents,
                  'recovery directory must be inside Saved')
            check(source!=out and source not in out.parents,'use a new directory outside the previous run')
            check(proof_file(source,'CrewRun.json').read_bytes()==metadata,
                  'recovery build, runner, rotation or roster mismatch')
        out.mkdir(exist_ok=False,parents=True)
        publish(out/'CrewRun.json',metadata)
    passed=[]
    failed=[]
    for row in rows:
        begin=time.monotonic()
        try:
            prior=reuse(row,source,out,spec) if source else None
            if source:
                carry(row,source,out,prior is not None)
            if args.run and prior is None:
                execute(row,out)
            report=verify(row,out)
            if args.run:
                check(prior is None or prior==report,'recovered report differs')
                check(digest(DLL)==build,'editor changed mid-run')
                log=out/(label(row)+'.log')
                with log.open('r+b') as f:
                    os.fsync(f.fileno())
                publish(out/(label(row)+'.pass.json'),checkpoint(spec,log,report))
                if prior is not None:
                    print('REUSED',label(row),'verified checkpoint and copy',flush=True)
            passed.append(report)
            print('PASS',label(row),row['role'],row['district'],report['clear']['time'],'seconds',
                  report['signatures'],'signatures',report['casts'],'casts',report['earned'],'class XP',
                  'wall',round(time.monotonic()-begin,1),flush=True)
        except (ValueError,OSError,LookupError,TypeError,subprocess.TimeoutExpired) as error:
            failed.append(label(row))
            print('FAIL',label(row),row['role'],error,flush=True)
            if args.stop:break
    check(digest(DLL)==build,'editor changed mid-run')
    if failed:
        if args.run:
            publish(out/'CrewUnfinished.json',document(dict(completed=[r['id'] for r in passed],failed=failed)))
        print('Failed',*failed)
        return 1
    check(len(passed)==len(rows),'missing class')
    print('PASS',len(rows),'class runs,',len(set(r['hero'] for r in passed)),'operators,',
          len(set(r['district'] for r in passed)),'starting districts,',
          sum(r['clear']['kills'] for r in passed),'kills,',sum(r['casts'] for r in passed),'branch actions,',
          sum(r['signatures'] for r in passed),'signatures,',
          sum(r['clear']['deaths'] for r in passed),'defeats on clear runs,',
          sum(len(r['earlier']) for r in passed),'earlier failed runs')
    if len(passed)==CLASSES:
        proof=dict(editorSha256=build,runs=passed)
        dest=out/'CrewTours.json'
        if args.run:publish(dest,document(proof))
        else:check(json.loads(dest.read_text(encoding='utf-8'))==proof,'different results')
    return 0


if __name__=='__main__':
    sys.exit(main())
