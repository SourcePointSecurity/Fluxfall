"""Verify real same-seed repeats against the selected opening sweep.

ReleaseSummary has already checked the selected rows and their earlier logs.
Recovered copies are provenance only. Never count one log as two trials.
"""
import hashlib
import json
from pathlib import Path
import CrewTours as crew
from ReleaseChecks import check


def key(row):
    return ((row['branch'] - row['id']) % crew.ROTATIONS, row['id'])


def cleared(report):
    return dict(sha256=report['sha256'], seconds=report['clear']['time'],
                defeats=report['clear']['deaths'])


def investigate(dirs, selected, build):
    dirs=[Path(x).resolve() for x in dirs]
    saved=(crew.ROOT/'Saved').resolve()
    check(len(set(dirs))==len(dirs) and all(saved in d.parents and d.is_dir() for d in dirs),
          'provide distinct replay directories in Saved')
    check(build==crew.digest(crew.DLL),'different editor for opening repeats')
    use={key(row):row for row in selected}
    check(len(use)==len(selected) and use,'ambiguous selected run')
    by_hash={}
    for slot,row in use.items():
        for item in (row,*row['earlier']):
            check(item['sha256'] not in by_hash,'duplicate launch in release selection')
            by_hash[item['sha256']]=slot
    runner=crew.digest(Path(crew.__file__))
    controls={}
    backed=set()
    for folder in dirs:
        raw=crew.proof_file(folder,'CrewRun.json').read_bytes()
        rotation=json.loads(raw)['rotation']
        schedule=crew.roster(rotation)
        spec=crew.document(dict(format=1,editorSha256=build,runnerSha256=runner,
                                rotation=rotation,roster=schedule))
        check(raw==spec,'repeat roster, build or runner mismatch')
        spec_hash=hashlib.sha256(raw).hexdigest()
        novel=0
        for plan in schedule:
            name=crew.label(plan)
            if not (folder/(name+'.log')).exists():continue
            slot=key(plan)
            check(slot in use and all(use[slot][k]==v for k,v in plan.items()),
                  f'{name} has no matching class, branch, seed, operator and route')
            row=use[slot]
            log=crew.proof_file(folder,name+'.log')
            stamp=crew.digest(log)
            if stamp==row['sha256']:continue
            existing=next((item for item in row['earlier'] if item['sha256']==stamp),None)
            loss=crew.loss(plan,log)
            if existing is not None:
                check(existing==loss,'original loss differs from recovered evidence')
                if stamp not in backed:
                    novel+=1
                    backed.add(stamp)
                continue
            check(stamp not in by_hash,'repeat log already counted')
            if loss:
                record=dict(sha256=stamp,seconds=None,defeats=3,lossTimes=loss['defeats'])
            else:
                report=crew.verify(plan,folder)
                marker=crew.proof_file(folder,name+'.pass.json')
                check(marker.read_bytes()==crew.checkpoint(spec_hash,log,report),
                      'repeat checkpoint mismatch')
                check(report['type']==row['type'],'different starting boss')
                record=cleared(report)
                # If this repeat itself was recovered, retain each distinct
                # three-defeat log unless it is already in the release row.
                for prior in report['earlier']:
                    previous=prior['sha256']
                    if previous in by_hash:
                        check(by_hash[previous]==slot,'earlier run belongs to another pilot')
                        continue
                    controls.setdefault(slot,[]).append(
                        dict(sha256=previous,seconds=None,defeats=3,lossTimes=prior['defeats']))
                    by_hash[previous]=slot
            by_hash[stamp]=slot
            controls.setdefault(slot,[]).append(record)
            novel+=1
        check(novel>0,'folder has no independent repeats or original losses')
    proof=[]
    lines=['### Opening repeats','',
           'Each row uses the same operator, class, opening skill, mode and seed as the guide. '
           'Times cover the successful attempt. A run can end after three defeats. '
           'Repeated launches are listed separately and do not change the guide’s time.','',
           '| Class and path | District | Seed | Run | Result | Defeats |',
           '|---|---|---:|---|---:|---:|']
    for slot,row in sorted(use.items()):
        extra=controls.get(slot,[])
        if not row['earlier'] and not extra:continue
        case=dict(classId=row['id'],hero=row['hero'],mode=row['mode'],seed=row['world'],
                  branch=row['branch'],boss=row['type'],earlier=row['earlier'],
                  selected=cleared(row),independentRepeats=extra)
        proof.append(case)
        prefix=f"| {row['role']} · {row['branch']+1} | {row['district']} | {row['world']} |"
        for n,_ in enumerate(row['earlier'],1):
            lines.append(f'{prefix} Prior run {n} | No clear | 3 |')
        for title,r in [('Guide',case['selected']),*((f'Repeat {n}',r) for n,r in enumerate(extra,1))]:
            time='No clear' if r['seconds'] is None else f"{r['seconds']:.2f} s"
            lines.append(f"{prefix} {title} | {time} | {r['defeats']} |")
    if not proof:return dict(cases=[]),[]
    lines.extend(['','Results describe the scripted pilot. Outcomes can vary across runs.',''])
    return dict(cases=proof),lines
