"""Read-only check of a complete VerifyTogether transcript and fresh editor logs.

After running the full suite, pass the path to its redirected text output.
The JSON report contains case names, hashes and the recovery result. It has
no absolute paths, device identifiers, player settings or profile contents.
"""
from pathlib import Path
from collections import Counter
import argparse
import hashlib
import json
import re

from Editions import EDITION, VERSION
from VerifyTogether import itinerary
from Endurance import report as expedition_report

ROOT = Path(__file__).resolve().parents[1]
JOURNEYS = {
  'TockExpeditionCheck': (5, 21, 2, 1, 1),
  'NoriExpeditionCheck': (3, 19, 3, 0, 1),
  'CirrusExpeditionCheck': (4, 20, 5, 1, 0),
  'GasketExpeditionCheck': (2, 18, 6, 0, 0),
}
AUTOMATION = re.compile(r'IMPLEMENT_(?:SIMPLE|COMPLEX|CUSTOM_SIMPLE)_AUTOMATION_TEST\(\s*\w+\s*,\s*"(Flux\.[^"]+)"')
ERROR = re.compile(r'Result=\{Fail|Fatal error:|Ensure condition failed|mesh .* : 0 sections|Failed to compile Material|doesn.t have a valid ShaderMap|LogNiagara: Error:|LogShaderCompilers: Error:|MaterialShaderMap is null',re.I)

def check(flag,info):
    if not flag:
        raise ValueError(str(info))

def decode(b):
    return b.decode('utf-16' if b.startswith(b'\xff\xfe') else 'utf-8-sig',errors='replace')

def matching(label,observed,expected):
    actual=Counter(observed)
    wanted=Counter(expected)
    check(len(wanted)>0 and max(wanted.values())==1,('empty or duplicate registrations',label))
    check(actual==wanted,(label,'missing',wanted-actual,'extra',actual-wanted))

def paths():
    return [name for f in sorted((ROOT/'Source/Flux').iterdir())
            if f.suffix in ('.h','.inl','.cpp')
            for name in AUTOMATION.findall(decode(f.read_bytes()))]

def results(body):
    check(not ERROR.search(body),'Unreal automation reported errors')
    success=re.findall(r'Result=\{Success\}[^\n]+Path=\{(Flux\.[^}]+)\}',body)
    matching('automation',success,paths())
    check('Flux.Release.ThreeJourneys' in success,'missing profile interruption check')
    return sorted(success)

def survey_sectors(data):
    # The welcome map also loads sector 1 before the controlled sweep.
    head, start, body = data.partition('Load map complete /Engine/Maps/Entry')
    check(start and head, 'startup map missing')
    before, stop, after = body.partition('FluxSurvey PASS ')
    check(stop and 'FluxSurvey PASS ' not in after and 'FluxSurvey FAILED' not in data, 'survey result')
    tokens = re.findall(r'LogTemp: Display: (?:District ([^\n\r]+?), (\d+) indoor caches|Flux sector (\d+) active)',before)
    check(len(tokens)==2592,'incomplete or repeated sector record')
    district_counts=Counter()
    for j in range(1296):
        district,amount,unused=tokens[2*j]
        check(district and amount=='8' and not unused and tokens[2*j+1]==('','',str(j+1)),
              'wrong sector order or cache count at '+str(j+1))
        district_counts[district]+=1
    check(len(district_counts)==165,'unexpected district or special arena count')
    counts=re.match(r'maps=1296 plans=165 rooms=(\d+) caches=10368 wardens=324 sites=6480 atria=(\d+)\b',after)
    check(counts and int(counts[1])>0 and int(counts[2])>=16,'incomplete survey totals')
    return dict(district_counts)

def directed_crossings(data):
    takeoffs=re.findall(r'Gyres takeoff plan=(\d+) time=([\d.]+) progress=(-?[\d.]+) speed=([\d.]+)',data)
    landings=re.findall(r'Gyres landing plan=(\d+) flight=(\d+) progress=(-?[\d.]+) height=(-?[\d.]+)',data)
    check(len(takeoffs)==len(landings)==12,'one launch and landing per rooftop')
    for zone,(launch,land) in enumerate(zip(takeoffs,landings)):
        check(int(launch[0])==int(land[0])==zone,'wrong rooftop order')
        check(float(launch[3])>900 and -28.01<=float(launch[2])<=132,'takeoff outside the runway')
        check(land[1]=='1' and float(land[2])>=728 and float(land[3])>=597,'incomplete crossing')
    check('Gyres complete PASS cases=12 ' in data and 'Gyres FAIL' not in data,'missing banked rewards')
    return dict(crossings=len(landings),slowestSprintCmPerSec=min(float(a[3]) for a in takeoffs),
                shortestLandingCm=min(float(b[2]) for b in landings))

def skyline_parity(paired):
    """Compare simulation outputs across two independently rendered scene variants."""
    views=['Expedition','Tidewing','Rookery','Lifeline','Bellgarden',
           'TidewingPort','RookeryPort','LifelinePort','BellgardenPort','Still','Campaign']
    sky=r'Skyline view=(\w+) wave=(\d+) climate=(\d+) plan=(\d+) seed=(\d+) map=([0-9a-fA-F]{8}) rng=(-?\d+) pieces=(\d+) tris=(\d+) time=([\d.]+)'
    floor=r'Strata census zone=(\d+) batches=(\d+) instances=(\d+) solid=(\d+) floors=(\d+) sheet=(\d+) unique=(\d+)'
    flights,tiles=[],[]
    for classic,key in enumerate(['','Old']):
        c=paired['Skyline'+key+'Check']
        d=paired['Strata'+key+'Check']
        rows=re.findall(sky,c)
        census=[tuple(map(int,x)) for x in re.findall(floor,d)]
        check([x[0] for x in rows]==views,'missing, reordered or duplicate airship view')
        check('Skyline complete PASS classic='+str(classic)+' views=11' in c,'skyline variant')
        check(re.search(r'Strata complete PASS rooms=4 checks=[1-9]\d* views=\d+ climates=15 classic='+str(classic)+r'\b',d),'surface variant')
        check(sorted(x[0] for x in census)==[0,1,2,3],'missing or repeated floor climate')
        for row in rows:
            title,wave,zone,plan,seed,digest,rng,pieces,tris,time=row
            check(int(seed)==757+7919*int(wave) and 0<=int(zone)<=3,'invalid skyline seed or climate')
            if classic:
                check(int(pieces)==0 and int(tris)==0,'unexpected airship in old sky')
            else:
                check(int(pieces)==5 and 0<int(tris)<=6800,'skyline mesh budget')
                check((float(time)==0)==(title=='Still'),'motion setting')
        for zone,batches,total,solid,parts,metal,unique in census:
            check(0<solid<=total and 0<metal<=batches,'missing surface or obstacle')
            if classic:
                check(parts==unique==0,'unexpected new floor in old view')
            else:
                check(1<=unique<=4 and unique<=parts<=batches,'floor material count')
        flights.append(rows)
        tiles.append(census)
    for a,b in zip(*flights):
        check(a[:7]==b[:7],'scenery changed layout, objectives or random stream in '+a[0])
    for a,b in zip(*tiles):
        check((a[0],a[2],a[3])==(b[0],b[2],b[3]),'surface changed instance or collision count')
    return dict(matchedSkyViews=len(views),matchedClimates=len(tiles[0]),
                maxShipTriangles=max(int(a[8]) for a in flights[0]),
                solidInstances=sum(a[3] for a in tiles[0]),
                totalInstances=sum(a[2] for a in tiles[0]))

def evidence(transcript):
    ids,_=itinerary(ROOT)
    text=decode(transcript.read_bytes()).replace('\r','')
    seen=re.findall(r'^(\w+Check) passed(?: .*)?$',text,re.M)
    matching('checklist',seen,ids)
    check('Check failed' not in text,'verifier failure')
    files=ids+['Resume'+k+'Check' for k in ['Writer','Reader','Repair']]
    timing=re.findall(r'^Completed (\d+) checks and (\d+) fresh reports in ([\d.]+) s$',text,re.M)
    check(len(timing)==1 and list(map(int,timing[0][:2]))==[len(ids),len(files)],'completion summary')
    folder=ROOT/'Saved/Verification'
    build=ROOT/'Binaries/Win64/UnrealEditor-Flux.dll'
    start=build.stat().st_mtime
    archive={}
    summary={}
    landscapes={}
    for case in files:
        f=folder/(case+'.log')
        check(f.is_file() and f.stat().st_mtime>=start,'missing or predates editor '+case)
        b=f.read_bytes()
        data=decode(b)
        check(data.strip() and not ERROR.search(data),'failure in '+case)
        archive[case]=hashlib.sha256(b).hexdigest()
        if case=='AutomationCheck':
            cases=results(data)
        if case=='ResumeCheck':
            processes=re.findall(r'^(Writer|Reader|Repair) pid=(\d+) layout=(\S+) gun/grade=(\S+) Resume\w+Check passed',data,re.M)
            check([x[0] for x in processes]==['Writer','Reader','Repair'],'three recovery phases')
            check(len({x[1] for x in processes})==3 and len({x[2:] for x in processes})==1,'disposable checkpoint differed across processes')
            check('ResumeCheck passed' in data,'recovery incomplete')
            summary[case]='Three processes restored matching layout, weapon and grade'
        if case=='Redoubt2Check':
            run=re.findall(r'RedoubtPlay continuous wave=(\d+) issued=(\d+) commanders=(\d+)',data)
            check([int(r[0]) for r in run]==list(range(2,18)),'intermediate defense wave missing')
            issued=[int(r[1]) for r in run]
            check(all(x>y for x,y in zip(issued,[0]+issued)),'intermediate wave skipped enemies')
            check(all(int(k)==int(w)//6 for w,_,k in run),'intermediate commander count')
            check(data.count('RedoubtPlay continuous PASS waves=18 commanders=3')==1 and
                  'RedoubtPlay complete PASS site=2 commander=18' in data,'final defense incomplete')
            summary['ContinuousDefense']='18 scheduled waves, three commander payments, accelerated damage'
        if case=='GyresCheck':
            summary['RooftopLandings']=directed_crossings(data)
        if case in ['SkylineCheck','SkylineOldCheck','StrataCheck','StrataOldCheck']:
            landscapes[case]=data
        if case=='SurveyCheck':
            summary['SurveyVisits']=survey_sectors(data)
        if case=='LongExpeditionCheck':
            walk=expedition_report(data, 8)
            active=walk['summary']
            check((active['partner'],active['operator'],active['invert'],active['setback'],active['reverse'])==(1,1,0,0,0),'default crew route')
            summary['ExpeditionController']=active
            summary['WardenSeconds']=walk['medianWardenSeconds']
        if case in JOURNEYS:
            walk=expedition_report(data,16 if case=='TockExpeditionCheck' else 12,paired=True)
            check(not walk['adjacentRepeats'],'back-to-back boss on '+case)
            active=walk['summary']
            check(tuple(active[k] for k in ('partner','operator','setback','reverse','invert'))==JOURNEYS[case], 'incorrect crew route '+case)
            check(any(f['wave']==active['setback'] for f in walk['failuresRecovered']), 'missing retry '+case)
            check(any(s['wave']==active['setback'] and s['attempt']==2 for s in walk['starts']), 'missing return '+case)
            summary[case]=active
        if case in ('CrestCheck','PetPairCheck','PrizewindCheck','IlluminatorCheck','TalentCheck','SpillwayCheck','TrailheadCheck'):
            tag={'IlluminatorCheck':'FluxIlluminator PASS ', 'SpillwayCheck':'Spillway PASS '}.get(case, case[:-5]+' complete PASS ')
            passes=[s.split('Display: ')[-1].strip() for s in data.splitlines() if 'LogTemp: Display: '+tag in s]
            check(len(passes)==1,'missing or repeated result '+case)
            summary[case]=passes[0][:200]
        if case=='PadKeepCheck':
            pad=re.search(r'Pilgrimage pad PASS buttons=([1-9]\d*) axes=([1-9]\d*) castMask=3\b',data)
            check(pad and 'Pilgrimage retry PASS' in data and 'Pilgrimage retention PASS' in data,'incomplete gamepad-only playthrough')
            summary['GamepadOnly']=pad.group(0)
        if case in ['SignalCheck','RelayCheck','UpgradeCheck','SurgeCheck','OpeningCheck','ExitReplayCheck','PadJourneyCheck','OpticsCheck','RejoinCheck','RescueCheck','PilgrimageCheck','PadKeepCheck','SwarmRunCheck']:
            last=[s.split('Display: ')[-1].strip() for s in data.splitlines() if ' complete PASS' in s]
            check(last,'missing completion '+case)
            summary[case]=last[-1][:210]
    summary['LandscapeParity']=skyline_parity(landscapes)
    journeys=[summary[label] for label in JOURNEYS]+[summary['ExpeditionController']]
    check({v['partner'] for v in journeys}==set(range(1,6)), 'incomplete pet coverage')
    summary['RecoveryRoutes']=dict(districts=sum(v['districts'] for v in journeys),
                                   partners=len(journeys),naturalDefeats=sum(v['deaths'] for v in journeys),
                                   keeps=sum(v['keeps'] for v in journeys),spells=sum(v['spells'] for v in journeys))
    return dict(version=VERSION,edition=EDITION,checks=len(ids),seconds=float(timing[0][2]),
                reports=len(archive),automation=len(cases),coverage=summary,automationNames=cases,
                logSha256=archive,editorSha256=hashlib.sha256(build.read_bytes()).hexdigest())

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('transcript',type=Path)
    args=p.parse_args()
    proof=evidence(args.transcript)
    out=ROOT/'Saved/Verification/ReleaseChecks.json'
    out.write_text(json.dumps(proof,sort_keys=True,indent=2)+'\n',encoding='utf8')
    print('PASS',proof['checks'],'checks including',proof['automation'],'automation tests,',proof['reports'],'fresh log hashes')
