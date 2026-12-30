"""Carry the original Swarmwright loss and its eight independent repeats into the release report."""
import hashlib
import re
import CrewTours as crew
from ReleaseChecks import check


def investigate(dirs, selected, build):
    check(len(dirs)==9, 'provide the original run and all eight controls')
    dirs=[x.resolve() for x in dirs]
    check(len(set(dirs))==9 and all((crew.ROOT/'Saved').resolve() in f.parents for f in dirs),
          'use independent rematch folders in Saved')
    rows=crew.roster(2)
    row=rows[76]
    check((row['role'],row['world'],row['branch'],row['mode'])==('Swarmwright',44618,0,1),'unexpected pilot')
    spec=crew.document(dict(format=1,editorSha256=build,runnerSha256=crew.digest(crew.ROOT/'Rounds/CrewTours.py'),
                            rotation=2,roster=rows))
    for d in dirs:
        check(crew.proof_file(d,'CrewRun.json').read_bytes()==spec,'rematch settings differ')
    key=hashlib.sha256(spec).hexdigest()
    original=crew.proof_file(dirs[0],'Crew76.log')
    originalText=crew.decode(original.read_bytes())
    check(original.stat().st_mtime>=crew.DLL.stat().st_mtime and 'Log file closed' in originalText,
          'missing or stale original run')
    for flag in ('FluxHarborClass=76','FluxHarborWorld=44618','FluxHarborShift=2','FluxRoute=1'):
        check('-'+flag in originalText,'missing original pilot setting')
    check(originalText.count('HarborRun enter route=1 layout=52537 district=The Crescent pet=4 wave=1')==3,
          'expected three attempts at The Crescent')
    check(re.findall(r'HarborRun boss [0-9.]+s type=(\d+)',originalText)==['13']*3,'unexpected starting boss')
    check(len(re.findall(r'HarborRun complete FAIL retries route=1 .*?deaths=3',originalText))==1,
          'unexpected outcome in first run')
    downs=[float(x) for x in re.findall(r'HarborRun down ([0-9.]+)s kills=',originalText)]
    check(len(downs)==3, 'expected three defeats')
    replacement=[x for x in selected if x['id']==76 and x['mode']==1]
    check(len(replacement)==1 and all(replacement[0][k]==v for k,v in row.items()),'missing valid replay')
    replacement=replacement[0]
    results=[]
    for d in dirs[1:]:
        run=crew.verify(row,d)
        log=crew.proof_file(d,'Crew76.log')
        check(crew.proof_file(d,'Crew76.pass.json').read_bytes()==crew.checkpoint(key,log,run),
              'missing or inconsistent control')
        check(run['type']==13,'different boss')
        results.append(dict(sha256=run['sha256'],seconds=run['clear']['time'],deaths=run['clear']['deaths']))
    check(len({x['sha256'] for x in results+[replacement]}|{crew.digest(original)})==10,'duplicate replay')
    report=dict(classId=76,mode=1,seed=44618,branch=0,boss=13,firstLogSha256=crew.digest(original),
                originalDefeats=downs,replacementLogSha256=replacement['sha256'],independentRepeats=results)
    lines=['### The Crescent rematch','',
        'The first sweep cleared 287 of 288 combinations. The Swarmwright pilot lost all three attempts against '
        'Forgeheart in PvE Expedition. The class table counts the same-seed replay. It does not include those three defeats. '
        'The release build and test settings stayed the same.','',
        '| Run on seed 44618 | Outcome | Earlier defeats in that run |','|---|---:|---:|',
        '| Original | No clear | 3 |',
        f'| Replay used in the guide | {replacement["clear"]["time"]:.2f} s | {replacement["clear"]["deaths"]} |']
    for i,item in enumerate(results,1):
        lines.append(f'| Independent repeat {i} | {item["seconds"]:.2f} s | {item["deaths"]} |')
    lines+=['','Each repeat started with a new disposable profile. The map stayed the same. Combat outcomes varied. '
        'These runs test a scripted pilot, so the results cannot predict a player’s success rate.','']
    return report,lines
