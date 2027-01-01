"""Join the two longer coastal runs to the common release report.

Only reads verified test folders. Run after both long-form guides were exported.
    python -B Rounds/FieldTrials.py Saved/Release14/Aurora Saved/Release14/Voyage
"""
import argparse
import hashlib
import json
from pathlib import Path
from contextlib import redirect_stdout
import io

import AuroraTrips as post
import LifelineVoyage as rescue
from ReleaseChecks import check

CHALLENGE=(121,125,180,239,240)


def stamp(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def portable(editor):
    """Check the two exported tables without requiring any editor, saves or private test files."""
    freights=json.loads(post.PUBLIC.read_bytes())
    lifts=json.loads(rescue.GUIDE.read_bytes())
    check(freights['editorSha256']==editor==lifts['build']['moduleSha256'],'mixed coastal builds')
    check(post.portable(freights)==post.PUBLIC.read_bytes() and
          rescue.document(lifts)==rescue.GUIDE.read_bytes(),'noncanonical coastal records')
    check(freights['runnerSha256']==stamp(Path(post.__file__)),
          'different Aurora Post replay implementation')
    expected=post.summary(dict(freights,roster=post.roster()),freights['runs'])
    check(freights==expected,'different freight summary')
    totals=freights['totals']
    check((totals['stamps'],totals['crossings'],totals['ferries'],totals['writes'])==(300,240,60,0)
          and all((r['stamps'],r['crossings'],r['ferries'],r['writes'])==(5,4,1,0) for r in freights['runs']),
          'incomplete post run')
    rows=lifts['stages']
    check([r['stage'] for r in rows]==list(range(1,241)) and lifts['summary']==rescue.totals(rows)
          and lifts['pilot']==dict(seed=lifts['pilot']['seed'],fps=30,learner=True,rescuePilot=True,lean=False)
          and len(lifts['circuits'])==2,'Lifeline needs a complete first and second crossing')
    for index,section in enumerate(lifts['circuits'],1):
        cohort=[r for r in rows if r['circuit']==index]
        check(section['circuit']==index and section['coverage']=='full' and len(cohort)==120
              and len({r['districtId'] for r in cohort})==120 and section['summary']==rescue.totals(cohort),
              'stale rescue circuit')
    check(lifts['lostStages']==[r['stage'] for r in rows if r['result']!='lift'],'omitted extraction loss')
    for r in rows:
        check(r['seed']==lifts['pilot']['seed'] and r['writes']==0 and len(r['squad'])==3 and
              r['result'] in rescue.RESULTS and r['endLevel']>=r['level'] and r['owned']>=r['kept']>=2 and
              r['elapsed']>0,'invalid squad outcome')
        if r['result']!='lift':
            check(r['freight']==r['alloy']==r['mastery']==0 and r['nextStage']==r['stage'],'paid failed evacuation')
    all_digests=[r['logSha256'] for r in rows]+[x['sha256'] for x in freights['runs']]
    check(len(set(all_digests))==300,'duplicate mission evidence')
    return freights,lifts


def cohort(folder,identity,lean=False):
    folder=rescue.folder_for(folder)
    plan=rescue.read_json(folder/'plan.json')
    spec=rescue.settings(folder,plan['seed'],lean,not lean,identity)
    check(rescue.document(plan)==rescue.document(spec),'wrong rescue plan or build')
    with rescue.owner(folder):
        history=rescue.audit(folder,spec)
        rescue.coverage(history,CHALLENGE if lean else spec['stages'])
        if lean:check(sorted(history)==list(CHALLENGE),'undeclared light-loadout stage')
        rescue.verify_build(spec)
    return spec,history


def verify(editor,freight,voyage,lean=None):
    a,b=portable(editor)
    with redirect_stdout(io.StringIO()):
        check(post.audit(freight,list(range(60)),compare=True)==a,'different native five-stop records')
        identity=rescue.build()
        spec,h=cohort(voyage,identity)
        check(rescue.report(spec,h)==b,'different lift records')
        comparison=[]
        if lean:
            alt,k=cohort(lean,identity,True)
            check(alt['seed']==spec['seed'],'different seeds for comparison runs')
            rescue.compare(h,k,CHALLENGE)
            for stage in CHALLENGE:
                record=k[stage][-1]
                comparison.append(dict(logSha256=record['logSha256'],**record['outcome']))
    t,s=a['totals'],b['summary']
    lines=['## Longer coastal routes','',
           '**Outlands.** All 60 operators made the Aurora Post delivery. Across their successful runs, '
           f'they collected {t["stamps"]} stamps, crossed {t["crossings"]} borders and took {t["ferries"]} ferries. '
           f'The median time after title selection was {t["medianSeconds"]:.1f} seconds. '
           f'After the guardian they traveled {t["metres"]/1000:.1f} km in total. '
           'The pilot used scripted Xbox controls with assisted camera turns. '
           f'{t["usedCover"]} operators spent time in cover. '
           f'There were {t["finalDefeats"]} defeats during the completed runs, '
           f'{t["earlierLosses"]} earlier losses and {t["interruptions"]} interrupted launches.','',
           '**Lifeline.** A test pilot and three AI allies attempted each stage independently on seed '
           f'{b["pilot"]["seed"]}. The simulation estimated prior XP, weapon training and skills for each '
           'opening profile. These results describe two passes through the 120-stage circuit. '
           'They cannot predict a human win rate or the length of a continuous campaign.','',
           '| Circuit | Evacuations | Wipes | Timeouts | Falls | Wardens defeated | Median time | Banked freight | Lost load |',
           '|---|---:|---:|---:|---:|---:|---:|---:|---:|']
    for section in b['circuits']:
        c=section['summary']
        m=c['outcomes']
        lines.append(f'| {section["title"]} | {m["lift"]} / {c["stages"]} | {m["wipe"]} | {m["timeout"]} | '
                     f'{m["fall"]} | {c["wardensDown"]} | {c["medianSeconds"]:.1f} s | {c["freight"]} | {c["lostLoad"]} |')
    lines+=['',f'The squad recorded {s["revives"]} revives, {s["squadKills"]} squadmate kills and '
            f'{s["rescues"]} rescues. The simulation recorded {s["writes"]} profile writes. '
            f'{len(b["priorLaunchErrors"])} earlier launches lacked a valid mission outcome.','']
    if b['lostStages']:
        lines+=['Unsuccessful stages included in the totals — '+', '.join(map(str,b['lostStages']))+'.','']
    if comparison:
        lines+=['The comparison pilot started with fewer training points, lower mastery and less career XP. '
                'It used the same route, jobs and boss at five veteran stages. These extra runs are separate from '
                'the table above. When evacuation failed, the test checked for lost freight, unchanged stage, '
                'retained weapons, level, experience and starter weapon rank.','',
                '| Stage | District | Standard | Lower progression | Freight earned on lower progression |',
                '|---:|---|---|---|---:|']
        for row in comparison:
            u=b['stages'][row['stage']-1]
            lines.append(f'| {row["stage"]} | {row["district"]} | {u["result"]} in {u["elapsed"]:.1f} s | '
                         f'{row["result"]} in {row["elapsed"]:.1f} s | {row["freight"]} |')
        lines+=['']
    return dict(auroraSha256=stamp(post.PUBLIC),lifelineSha256=stamp(rescue.GUIDE),aurora=t,
                lifeline=b['circuits'],priorErrors=b['priorLaunchErrors'],missedLifts=b['lostStages'],
                lowerProgression=comparison),lines


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('aurora',type=Path)
    cli.add_argument('voyage',type=Path)
    cli.add_argument('--lean',type=Path)
    args=cli.parse_args()
    report,summary=verify(stamp(rescue.DLL),args.aurora,args.voyage,args.lean)
    print('\n'.join(summary))
