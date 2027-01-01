"""Fresh level-one Lifeline and Outlands journeys using the HarborRun controller.

Print the planned row for each pilot by default. --run starts the UE editor,
one private profile per hero. --check reopens every original log and receipt.
Use --route 3 for Lifeline, 4 for Outlands. --only is *always* a hero index.
A completed subset may seed a fresh destination with --recover-from. Previous
failed launches and their logs travel with the row and remain in its history.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import time
import CrewTours as crew
from ReleaseChecks import check, decode, ERROR


def roster(route):
    check(route in (3,4),'choose Lifeline (3) or Outlands (4)')
    rows=crew.roster()
    offset=(route-3)*crew.OPERATORS
    plans=[dict(hero=i,mode=route,id=r['id'],role=r['role'],branch=r['id']%3,world=71000+route*1000+i)
           for i,r in enumerate(rows[offset:offset+crew.OPERATORS])]
    check(len(plans)==60 and all(r['hero']==r['id']%60 for r in plans),'hero rotation')
    return plans


def dock(text,objectives,deaths,elapsed,kills):
    pattern=(r'HarborRun dock lamps=(\d+) guardian=1 from=(\d+) to=(\d+) entry=(\d+) '
             r'chart=(\d+) consent=1 shots=(\d+) cover=(\d+) signatures=(\d+) casts=(\d+)')
    found=re.findall(pattern,text)
    check(len(found)==1,'missing or duplicate crossing receipt')
    lamps,start,finish,entry,chart,shots,cover,powers,casts=map(int,found[0])
    check((lamps,start,finish,entry,chart)==(7,12,13,3,2) and shots>0 and objectives==3,
          'lamps, guardian or adjacent crossing')
    downs=re.findall(r'HarborRun down [\d.]+s kills=(\d+)',text)
    check(len(downs)==deaths and deaths<=2,'unverified defeat count')
    shelter=re.findall(r'HarborRun shelter tries=(\d+) entries=(\d+) seconds=(\d+\.\d+) fights=(\d+) '
                       r'rounds=(\d+) killsWhileInCover=(\d+) blocks=(\d+)\b',text)
    check(len(shelter)==1 and text.count('HarborRun shelter ')==1,'missing or duplicate shelter receipt')
    tries,entries,seconds,fights,rounds,during,blocks=shelter[0]
    tries,entries,fights,rounds,during,blocks=map(int,(tries,entries,fights,rounds,during,blocks))
    seconds=float(seconds)
    check(entries==cover and tries<=2 and seconds<=elapsed+.02 and (entries>0)==(seconds>0),
          'cover duration or entry count')
    check(fights<=entries and fights<=rounds<=shots and (rounds>0)==(fights>0),
          'impossible shooting stance or round count')
    check(during<=kills and (entries>0 or not (blocks or during)),'impossible events during cover')
    return dict(lamps=lamps,guardian=1,origin=start,destination=finish,entry=entry,consent=1,
                coverAttempts=tries,coverSeconds=seconds,coverFights=fights,coverRounds=rounds,
                killsWhileInCover=during,blockedSequences=blocks,
                shots=shots,cover=cover,signatures=powers,casts=casts)


def verify(row,log):
    check(log.stat().st_mtime_ns>=crew.DLL.stat().st_mtime_ns,'stale log')
    raw=log.read_bytes()
    text=decode(raw)
    failures=re.findall(r'HarborRun (?:complete|journey) FAIL ([^\r\n]+)',text)
    check(not failures,failures)
    check('Log file closed' in text and not ERROR.search(text),'incomplete editor log')
    found=re.findall(r'HarborRun journey PASS route=(\d+) hero=(\d+) class=(\d+) branch=(\d+) '
                     r'seed=(\d+) time=(\d+\.\d+) kills=(\d+) objectives=(\d+) boarded=1 deaths=(\d+) writes=0\b',text)
    check(len(found)==1 and text.count('HarborRun journey PASS')==1,'missing or duplicate journey result')
    route,hero,role,branch,seed,elapsed,kills,objectives,deaths=found[0]
    check(tuple(map(int,(route,hero,role,branch,seed)))==
          tuple(row[k] for k in ('mode','hero','id','branch','world')),'journey mismatch')
    elapsed,kills,objectives,deaths=float(elapsed),int(kills),int(objectives),int(deaths)
    check(0<elapsed<=1200 and kills>0 and 1<=objectives<=3,'missing objective, encounter or time')
    if row['mode']==3:
        from LifelineTours import verify_receipt
        receipt=verify_receipt(text,row)
        check(len(re.findall(r'LifelineHarbor loss hero=',text))==deaths and
              re.search(rf'LifelineHarbor receipt [^\r\n]* saved={objectives}\b',text),
              'rescue receipt and journey differ')
    else:
        receipt=dock(text,objectives,deaths,elapsed,kills)
    return dict(**row,time=elapsed,kills=kills,objectives=objectives,deaths=deaths,
                receipt=receipt,sha256=hashlib.sha256(raw).hexdigest())


def history(row,folder):
    name=crew.label(row)
    earlier=[]
    for i,file in enumerate(sorted(folder.glob(name+'.prior.*.log'))):
        log=crew.proof_file(folder,f'{name}.prior.{i:04}.log')
        check(log==file,'inconsistent earlier log numbering')
        text=decode(log.read_bytes())
        failure=re.findall(r'HarborRun (?:complete|journey) FAIL ([^\r\n]+)',text)
        count=len(re.findall(r'LifelineHarbor loss hero=|HarborRun down [\d.]+s kills=',text))
        earlier.append(dict(log=file.name,sha256=crew.digest(log),deaths=count,
                            reason=failure[-1] if failure else 'unverified or interrupted'))
    return earlier


def process(row,folder,source,run,spec):
    name=crew.label(row)
    log=folder/(name+'.log')
    record=folder/(name+'.json')
    copied=False
    if source:
        prior=history(row,source)
        for item in prior:
            shutil.copy2(source/item['log'],folder/item['log'])
        if (source/log.name).is_file():
            old=crew.proof_file(source,log.name)
            if (source/record.name).is_file():
                verified=dict(**verify(row,old),earlier=prior)
                check(crew.proof_file(source,record.name).read_bytes()==crew.checkpoint(spec,old,verified),
                      name+' prior checkpoint mismatch')
                shutil.copy2(old,log)
                copied=True
            else:
                shutil.copy2(old,folder/f'{name}.prior.{len(prior):04}.log')
    if run and not copied:crew.execute(row,folder)
    result=dict(**verify(row,crew.proof_file(folder,log.name)),earlier=history(row,folder))
    proof=crew.checkpoint(spec,log,result)
    if run:crew.publish(record,proof)
    else:check(crew.proof_file(folder,record.name).read_bytes()==proof,name+' changed log or receipt')
    return result


def metadata(route,plans,dll):
    scripts=[Path(__file__),Path(crew.__file__),Path(__file__).with_name('ReleaseChecks.py')]
    if route==3:scripts.append(Path(__file__).with_name('LifelineTours.py'))
    return crew.document(dict(format=1,route=route,editorSha256=dll,roster=plans,
                              runner={p.name:crew.digest(p) for p in scripts}))


def review(route,folder,dll):
    """Re-derive all 60 rows, including prior attempts, from the original logs."""
    folder=folder.resolve()
    check((crew.ROOT/'Saved').resolve() in folder.parents,'expected saved mission logs')
    plans=roster(route)
    meta=metadata(route,plans,dll)
    check(crew.proof_file(folder,'CoastalRun.json').read_bytes()==meta,'build or roster changed')
    spec=hashlib.sha256(meta).hexdigest()
    rows=[process(row,folder,None,False,spec) for row in plans]
    result=crew.document(dict(editorSha256=dll,route=route,runs=rows))
    check(crew.proof_file(folder,'CoastalTours.json').read_bytes()==result,'stale coastal summary')
    check(len({r['sha256'] for r in rows})==60,'repeated route log')
    return rows


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    action=parser.add_mutually_exclusive_group()
    action.add_argument('--run',action='store_true')
    action.add_argument('--check',action='store_true')
    parser.add_argument('--route',type=int,choices=(3,4),required=True)
    parser.add_argument('--out',type=Path)
    parser.add_argument('--recover-from',type=Path)
    parser.add_argument('--only',help='comma-separated hero IDs from 0 through 59')
    parser.add_argument('--stop',action='store_true')
    args=parser.parse_args()
    plans=selected=roster(args.route)
    if args.only:
        ids=list(map(int,args.only.split(',')))
        check(len(ids)==len(set(ids)) and all(0<=i<len(plans) for i in ids),'invalid pilot indices')
        selected=[plans[i] for i in sorted(ids)]
    if not(args.run or args.check):
        for row in selected:print(row)
        return 0
    if not args.out:parser.error('supply --out under Saved')
    if args.recover_from and not args.run:parser.error('--recover-from requires --run')
    folder=args.out.resolve()
    saved=(crew.ROOT/'Saved').resolve()
    check(saved in folder.parents,'write below Saved')
    dll=crew.digest(crew.DLL)
    meta=metadata(args.route,plans,dll)
    spec=hashlib.sha256(meta).hexdigest()
    source=args.recover_from.resolve() if args.recover_from else None
    if args.run:
        check(crew.EDITOR.is_file(),'missing UE editor')
        if source:
            check(saved in source.parents and folder!=source and source not in folder.parents,
                  'use separate Saved folders')
            check(crew.proof_file(source,'CoastalRun.json').read_bytes()==meta,
                  'recovery build, roster, route or script mismatch')
        folder.mkdir(parents=True,exist_ok=False)
        crew.publish(folder/'CoastalRun.json',meta)
    else:
        check(crew.proof_file(folder,'CoastalRun.json').read_bytes()==meta,'build or roster changed')
    passed,failed=[],[]
    for row in selected:
        started=time.monotonic()
        try:
            r=process(row,folder,source,args.run,spec)
            passed.append(r)
            print('PASS',crew.label(row),'hero',r['hero'],'seconds',r['time'],'kills',r['kills'],
                  'deaths',r['deaths'],'earlier launches',len(r['earlier']),'wall',round(time.monotonic()-started,2),flush=True)
        except Exception as e:
            failed.append(dict(hero=row['hero'],reason=str(e)))
            print('FAIL',crew.label(row),e,flush=True)
            if args.stop:break
    check(crew.digest(crew.DLL)==dll,'editor changed during tour')
    if failed:
        if args.run:
            crew.publish(folder/'CoastalUnfinished.json',crew.document(dict(failed=failed,completed=[r['hero'] for r in passed])))
        return 1
    if args.route==4:
        receipts=[r['receipt'] for r in passed]
        print('Cover',sum(r['cover']>0 for r in receipts),'operators,',
              round(sum(r['coverSeconds'] for r in receipts),2),'seconds,',
              sum(r['coverFights'] for r in receipts),'firing stances,',
              sum(r['coverRounds'] for r in receipts),'rounds spent,',
              sum(r['killsWhileInCover'] for r in receipts),'kills while in cover,',
              sum(r['blockedSequences'] for r in receipts),'block sequences.')
    if len(passed)==60:
        summary=crew.document(dict(editorSha256=dll,route=args.route,runs=passed))
        if args.run:crew.publish(folder/'CoastalTours.json',summary)
        else:check(crew.proof_file(folder,'CoastalTours.json').read_bytes()==summary,'changed tour')
    print('PASS',len(passed),'journeys for route',args.route,'with',sum(r['deaths'] for r in passed),
          'defeats on final runs and',sum(len(r['earlier']) for r in passed),'earlier launches.')
    return 0


if __name__=='__main__':raise SystemExit(main())
