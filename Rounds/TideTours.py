"""Verify both opening fights from a fresh profile, including the return journey.

Use --run --out Saved/TwoShores to collect new editor logs. --only takes
zero-based operator indices. --check replays the validation from disk. A
separate log per run preserves deaths, retreats and failed visits for review.
"""
import argparse
import hashlib
import re
import subprocess
from pathlib import Path

import CrewTours as crew
from CoastalTours import roster
from ReleaseChecks import check, decode, ERROR

PASS = (r'FluxTidePlay complete PASS hero=(\d+) class=(\d+) seed=(\d+) shores=2 orders=6 '
        r'waves=5 arrivals=27 guardians=2 trips=2 layouts=(\d+),(\d+) level=(\d+) '
        r'path=(\d+) training=(\d+),(\d+) kills=(\d+) shots=(\d+) seconds=(\d+\.\d+) deaths=(\d+) writes=0\b')
DEPLOY = r'FluxTidePlay wave shore=(\d+) wave=(\d+) troops=(\d+) kind=(\d+) at=(\d+\.\d+)'
EARN = (r'FluxTidePlay earned shore=(\d+) mask=7 xp0=(\d+) xp1=(\d+) xp2=(\d+) '
        r'path=(\d+) level=(\d+) kills=(\d+) at=(\d+\.\d+)')


def validate(row, data):
    text=decode(data)
    req=['FluxTidePlay','FluxTrial','FluxHarborRun','FluxRoute=4','FluxHarborClass='+str(row['id']),
         'FluxHarborWorld='+str(row['world']),'NoGamepad','NullRHI','FPS=30']
    cmd=re.findall(r'LogInit: Command Line: ([^\r\n]+)',text)
    check(len(cmd)==1 and all('-'+arg in cmd[0].split() for arg in req),'different pilot launch')
    check('Log file closed' in text and 'HarborRun journey FAIL' not in text and not ERROR.search(text),
          'editor reported a failure or ended before closing')
    result=re.findall(PASS,text)
    check(len(result)==1 and text.count('FluxTidePlay complete')==1,'missing or duplicate result')
    fields=result[0]
    hero,role,seed,coast,kilns,level,path,glide,expert,kills,shots=map(int,fields[:11])
    seconds,deaths=float(fields[11]),int(fields[12])
    check((hero,role,seed)==tuple(row[k] for k in ('hero','id','world')),'incorrect class or seed')
    check(coast!=kilns and 1<level<100 and 200<=min(glide,expert)<=max(glide,expert)<=9000
          and path==1+hero%2 and kills>=29 and shots>=3 and 0<seconds<=1200,'progression mismatch')
    check(0<=deaths<=2 and deaths==len(re.findall(r'HarborRun down [0-9.]+s kills=\d+',text)),
          'wrong death count')
    wave=[list(map(int,r[:4]))+[float(r[4])] for r in re.findall(DEPLOY,text)]
    read=[list(map(int,r[:7]))+[float(r[7])] for r in re.findall(EARN,text)]
    check(len(wave)==5 and len(read)==2 and [a[:3] for a in wave]==
          [[0,1,4],[0,2,5],[1,1,5],[1,2,6],[1,3,7]],'wrong wave composition')
    check([a[3] for a in wave]==decks(seed),'roster incompatible with world')
    timeline=[0.,wave[0][-1],wave[1][-1],read[0][-1],wave[2][-1],wave[3][-1],wave[4][-1],read[1][-1],seconds]
    check(all(a<b for a,b in zip(timeline,timeline[1:])),'overlapping or reordered fights')
    check(read[0][:5]==[0,glide,0,0,path] and read[1][:5]==
          [1,glide,expert if path==1 else 0,expert if path==2 else 0,path] and
          1<=read[0][5]<=level==read[1][5] and 10<=read[0][6]<=kills-19 and read[1][6]==kills,
          'payout differs from returned profile')
    yards=re.findall(r'OutlandsYard reach=(\d+) site=(\d+) seed=([a-f0-9A-F]+) landmark=(\d+)[^\r\n]*? missing=(\d+)\b',text)
    check(len(yards)==text.count('OutlandsYard reach=') and len(yards)>=3 and
          all(y[1]=='12' and y[3]==y[0] and y[4]=='0' for y in yards) and
          re.fullmatch('0+1+0+',''.join(y[0] for y in yards)) and
          len(set(yards))==len({y[2] for y in yards})==2,'changed yard or missing landmark')
    return dict(hero=hero,role=role,world=seed,layouts=[coast,kilns],level=level,path=path,xp=[glide,expert],
                kills=kills,shots=shots,deaths=deaths,seconds=seconds,waves=wave,payouts=read,
                sha256=hashlib.sha256(data).hexdigest())


def decks(seed):
    key=seed^0x57618a31
    base=key%997+12*13
    stride=7 if key&8 else 3
    return [0,1]+[(base+k*stride)%10 for k in range(3)]


def selection(only=''):
    rows=roster(4)
    if not only:
        return rows
    ids=[int(v) for v in only.split(',')]
    check(len(ids)==len(set(ids)) and all(0<=v<len(rows) for v in ids),'invalid operator index')
    return [rows[v] for v in ids]


def review(row,folder):
    log=crew.proof_file(folder,crew.label(row)+'.log')
    check(log.stat().st_mtime_ns>=crew.DLL.stat().st_mtime_ns,'outdated evidence')
    return validate(row,log.read_bytes())


def document(dll,results):
    plans=sorted({w[3] for r in results for w in r['waves']})
    if len(results)==60:
        check(plans==list(range(10)) and len({r['hero'] for r in results})==60,'incomplete roster')
    return dict(editorSha256=dll,runs=results,platoons=plans,defeats=sum(r['deaths'] for r in results),
                waves=len(results)*5,guardians=len(results)*2,arrivals=len(results)*27)


def evidence(folder,editor):
    results=[review(row,folder.resolve()) for row in selection()]
    check(crew.digest(crew.DLL)==editor,'different editor')
    payload=document(editor,results)
    check(crew.proof_file(folder.resolve(),'TideTours.json').read_bytes()==crew.document(payload),'receipt changed')
    return payload


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    mode=parser.add_mutually_exclusive_group(required=True)
    mode.add_argument('--run',action='store_true')
    mode.add_argument('--check',action='store_true')
    parser.add_argument('--out',required=True,type=Path)
    parser.add_argument('--only',default='')
    parser.add_argument('--stop',action='store_true')
    args=parser.parse_args()
    folder=args.out.resolve()
    check((crew.ROOT/'Saved').resolve() in folder.parents,'use a new folder below Saved')
    rows=selection(args.only)
    dll=crew.digest(crew.DLL)
    if args.run:
        folder.mkdir(parents=True,exist_ok=False)
    passed=[]
    for row in rows:
        try:
            if args.run:
                crew.execute(row,folder,tide_play=True)
            report=review(row,folder)
            print('PASS',crew.label(row),report['seconds'],'seconds',report['kills'],'kills',
                  report['deaths'],'losses','Lv',report['level'],'XP',*report['xp'],flush=True)
            passed.append(report)
        except (ValueError,OSError,subprocess.TimeoutExpired) as error:
            print('FAIL',crew.label(row),error,flush=True)
            if args.stop:
                break
    check(len(passed)==len(rows) and dll==crew.digest(crew.DLL),'incomplete or mismatched build')
    payload=document(dll,passed)
    name='TideTours.json'
    if args.run:
        crew.publish(folder/name,crew.document(payload))
    check(crew.proof_file(folder,name).read_bytes()==crew.document(payload),'changed receipt')
    print('PASS',len(passed),'round trips,',len(payload['platoons']),'squads,',payload['waves'],'waves,',
          payload['guardians'],'guardians,',payload['defeats'],'losses.')


if __name__=='__main__':
    main()
