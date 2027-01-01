"""Check every fresh two-shore log, then test rejection with altered in-memory copies.

This only reads the requested editor evidence under Saved. It never starts
Unreal, writes a profile or alters a report. Pass --only 0,1 to check a
subset while the full run is still in progress.
"""
import argparse
from pathlib import Path
import re
import statistics

from ReleaseChecks import check, decode
import TideTours as trips
import CrewTours as crew


def challenge(row,folder):
    log=crew.proof_file(folder,crew.label(row)+'.log')
    baseline=trips.review(row,folder)
    original=decode(log.read_bytes())
    cases=0
    def reject(test, pattern, sub=''):
        nonlocal cases
        if pattern.startswith('-'):
            # Command arguments are also echoed by the optional CSV profiler.
            # Corrupt the launch line we actually validate.
            pattern=r'^(LogInit: Command Line:[^\r\n]*)'+pattern
            sub=r'\g<1>'+sub
        changed,count=re.subn(pattern,sub,original,count=1,flags=re.M)
        check(count==1 and changed!=original,'missing stimulus for '+test)
        try:
            trips.validate(row,changed.encode())
        except ValueError:
            cases+=1
            return
        raise AssertionError('invalid recording accepted for '+test)
    reject('wrong world',r'-FluxHarborWorld=\d+', '-FluxHarborWorld=600000')
    reject('wrong journey',r'-FluxRoute=4\b','-FluxRoute=3')
    reject('wrong rate',r'-FPS=30\b','-FPS=120')
    reject('missing controller fencing',r'-NoGamepad\b')
    reject('interrupted exit',r'Log file closed')
    reject('mixed result',r'FluxTidePlay complete',r'HarborRun journey FAIL \g<0>')
    reject('unhandled error',r'FluxTidePlay complete',r'Fatal error: \g<0>')
    reject('missing final result',trips.PASS)
    reject('duplicate result',trips.PASS,r'\g<0>\n\g<0>')
    reject('late award',trips.EARN,lambda m: m[0].split(' at=')[0]+' at=1199.99')
    reject('duplicated payout',trips.EARN,r'\g<0>\n\g<0>')
    reject('lost reactor mask',r'FluxTidePlay earned shore=1 mask=7',r'FluxTidePlay earned shore=1 mask=3')
    reject('wrong skill',r'FluxTidePlay earned shore=1 mask=7 xp0=\d+',r'FluxTidePlay earned shore=1 mask=7 xp0=0')
    reject('overspent XP',r' training=\d+,\d+',r' training=9001,200')
    reject('missing return',r' guardians=2 trips=2 ',r' guardians=2 trips=1 ')
    reject('layout repeated',r' layouts=(\d+),\d+',r' layouts=\1,\1')
    reject('missing asset',r'OutlandsYard reach=1 site=12 seed=\w+ landmark=1',r'OutlandsYard reach=1 site=12 seed=0 landmark=0')
    reject('broken yard before retry',r'OutlandsYard reach=1 site=12 seed=\w+ landmark=1[^\r\n]*? missing=0',r'\g<0>1\n\g<0>')
    reject('switched home',r'OutlandsYard reach=0 site=12',r'OutlandsYard reach=0 site=23')
    reject('save written',r' deaths=\d+ writes=0\b',r' deaths=0 writes=1')
    reject('death unreported',r' deaths=\d+ writes=0\b',r' deaths=3 writes=0')
    reject('wrong operator',r'FluxTidePlay complete PASS hero=\d+',r'FluxTidePlay complete PASS hero=88')
    reject('inserted wave',trips.DEPLOY,r'\g<0>\n\g<0>')
    reject('missing wave',trips.DEPLOY)
    reject('incorrect strength',r'FluxTidePlay wave shore=0 wave=1 troops=4',r'FluxTidePlay wave shore=0 wave=1 troops=3')
    reject('incorrect platoon',trips.DEPLOY,lambda m: m[0].replace('kind=0','kind=6'))
    reject('inverted order',trips.DEPLOY,lambda m: m[0].split(' at=')[0]+' at=0.00')
    check(cases==27 and crew.digest(log)==baseline['sha256'],'incomplete challenge or changed evidence')
    return baseline,cases


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out',type=Path,required=True)
    parser.add_argument('--only',default='')
    args=parser.parse_args()
    root=args.out.resolve()
    check((crew.ROOT/'Saved').resolve() in root.parents,'use editor logs below Saved')
    group=trips.selection(args.only)
    dll=crew.digest(crew.DLL)
    rows=[]
    rejected=0
    for row in group:
        proof,cases=challenge(row,root)
        rows.append(proof)
        rejected+=cases
    if not args.only:
        check(trips.evidence(root,dll)==trips.document(dll,rows),'re-read changed the evidence')
    print('PASS',len(rows),'two-shore runs,',rejected,'in-memory changes rejected,',
          'median seconds',round(statistics.median(r['seconds'] for r in rows),2),
          'kills',sum(r['kills'] for r in rows),'deaths',sum(r['deaths'] for r in rows))


if __name__=='__main__':
    main()
