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
    check('Flux.Release.FiveJourneys' in success,'missing profile interruption check')
    check('Flux.Release.LoadoutPreservation' in success and
          'LoadoutPreservation PASS sample=0 profiles=50 checkpoints=100' in body,
          'missing 50-slot preservation check')
    return sorted(success)

def automation_coverage(body, passed):
    # Progress.cpp's Flux.Loot trial advances through the last unlock, checks
    # the levels immediately before and after it, then allows 400 extra kills.
    # Its completion line is a separate witness from the level-1200 fixture.
    required={'Flux.Loot','Flux.Progression','Flux.Highwater.Waymarks',
              'Flux.Arsenal.HighwaterMigration','Flux.Expedition.Reserve.Choices',
              'Flux.Expedition.Reserve.Credit','Flux.Arena.Blindside',
              'Flux.Studio.ViewportFit','Flux.Gunsmith.PartVisibility','Flux.Gunsmith.ReceiverAndSkins',
              'Flux.Release.FiveJourneys','Flux.Release.LoadoutPreservation','Flux.Highcourt.CounterPrompts'}
    check(required <= set(passed), ('missing release automation',sorted(required-set(passed))))
    loot=re.findall(r'LogTemp: Display: Loot sweep seed=757 killsAtComplete=(\d+) found=(\d+)\b',body)
    check(len(loot)==1,'missing or repeated level 1200 sweep')
    kills,found=map(int,loot[0])
    # 20 XP per ordinary kill. Check the stepped costs independently of the
    # observed completion, using the same thresholds as WaymarkRules.h.
    gate=sum(14+2*min(10,level-1)+min(12,max(0,(level-11)//4))+
             min(8,max(0,(level-59)//50)) for level in range(1,1200))
    check(gate<=kills<=gate+400 and found==1400,'incomplete or mistimed level 1200 armory')
    loads=re.findall(r'LogTemp: Display: LoadoutPreservation PASS sample=(\d+) profiles=(\d+) checkpoints=(\d+) properties=(\d+)\b',body)
    check(len(loads)==1,'missing or repeated save preservation result')
    sample,profiles,files,compared=map(int,loads[0])
    check((sample,profiles,files)==(0,50,100) and compared>100*profiles and compared%profiles==0,
          'incomplete synthetic profile or property comparisons')
    check(body.count('LogTemp: Display: WardenCoach PASS encounterPhases=162 lateDodge=9 actions=1023')==1,
          'missing live Warden counter cues')
    check(body.count('LogTemp: Display: StudioProjection viewports=10 lenses=2 axes=3 gates=2 points=360')==1,
          'missing or repeated studio projection comparison')
    return dict(WardenCoach=dict(encounters=54,phases=162,responses=10,lateDodge=9),
                StudioProjection=dict(viewports=10,lenses=2,axes=3,gates=2,referencePoints=360),
                Level1200=dict(seed=757,unlockAtKills=gate,killsAtComplete=kills,weapons=found),
                LoadoutPreservation=dict(synthetic=True,profiles=profiles,checkpoints=files,
                                         propertyComparisons=compared))

def resume_coverage(records):
    """Match the disposable ticket to all three editor logs. Do not publish keys or PIDs."""
    aggregate=records['ResumeCheck']
    stages={'Writer':2,'Reader':0,'Repair':1}
    rows=re.findall(r'^(Writer|Reader|Repair) pid=(\d+) layout=([^\r\n]+?) gun/grade=(\d+/\d+) Resume\1Check passed\r?$',
                    aggregate,re.M)
    check([r[0] for r in rows]==list(stages),'three recovery phases')
    check(len({r[1] for r in rows})==3 and len({r[2:] for r in rows})==1,
          'disposable checkpoint differed across processes')
    final=re.findall(r'^ResumeCheck passed key=([0-9A-F]{32}) layout=([^\r\n]+?) gun/grade=(\d+/\d+)\r?$',
                     aggregate,re.M)
    check(len(final)==1 and final[0][1:]==rows[0][2:],'recovery summary mismatch')
    key=final[0][0]
    for stage,pid,layout,prize in rows:
        data=records['Resume'+stage+'Check']
        phase=re.findall(r'LogTemp: Display: ResumeTrial (\w+) complete PASS key=(\S+) pid=(\d+) revision=(\d+) writes=(\d+) district=([^\r\n]+?) layout=(-?\d+)\b',data)
        check(len(phase)==1 and phase[0][:5]==(stage,key,pid,'2',str(stages[stage])) and
              ':'.join(phase[0][5:])==layout,'recovery evidence mismatch for '+stage)
        reward=re.findall(r'LogTemp: Display: ResumeTrial cache PASS gun=(\d+) grade=(\d+) honor=2 claims=5\b',data)
        check(len(reward)==1 and '/'.join(reward[0])==prize and int(reward[0][1])>=2,
              'cache reward changed during '+stage)
    death=re.findall(r'LogTemp: Display: ResumeTrial death restart PASS elapsed=([\d.]+) hp=([\d.]+) kills=17 claims=5\b',
                     records['ResumeWriterCheck'])
    check(len(death)==1 and 2.48<=float(death[0][0])<=2.75 and float(death[0][1])>0,
          'missing death restart or invalid recovery timing')
    return dict(processes=len(stages),writes=stages,revision=2,restartSeconds=float(death[0][0]))

# The campaign substitutes Summit arenas for some ordinary district visits.
# On seed 757 the first two draws of Prayer of Glass both hit Summit slots.
SURVEY_VISITS=1360
SUMMIT_NAMES={'Salt Cathedral','Hollow Dynamo','Celestial Loom'}

def district_names(atlas):
    head='<script id="native" type="application/json">'
    check(atlas.count(head)==1,'missing or repeated district atlas')
    raw,close,_=atlas.partition(head)[2].partition('</script>')
    check(close,'incomplete district atlas')
    plans=json.loads(raw)
    check(len(plans)==450 and [r['id'] for r in plans]==list(range(450)),'district atlas indices')
    names={r['name'] for r in plans}
    check(len(names)==450 and all(isinstance(x,str) and x.strip()==x and x for x in names)
          and not names & SUMMIT_NAMES,'ambiguous district names')
    return names | SUMMIT_NAMES

def survey_sectors(data):
    # The welcome map also loads sector 1 before the controlled sweep.
    head, start, body = data.partition('Load map complete /Engine/Maps/Entry')
    check(start and head, 'startup map missing')
    before, stop, after = body.partition('FluxSurvey PASS ')
    check(stop and 'FluxSurvey PASS ' not in after and 'FluxSurvey FAILED' not in data, 'survey result')
    tokens = re.findall(r'LogTemp: Display: (?:District ([^\n\r]+?), (\d+) indoor caches|Flux sector (\d+) active)',before)
    check(len(tokens)==2*SURVEY_VISITS,'incomplete or repeated sector record')
    district_counts=Counter()
    for j in range(SURVEY_VISITS):
        district,amount,unused=tokens[2*j]
        check(district and amount=='8' and not unused and tokens[2*j+1]==('','',str(j+1)),
              'wrong sector order or cache count at '+str(j+1))
        district_counts[district]+=1
    wanted=district_names((ROOT/'Previews'/'Atlas.html').read_text(encoding='utf-8-sig'))
    seen=set(district_counts)
    check(wanted==seen,f'district survey missing {sorted(wanted-seen)} and unexpected {sorted(seen-wanted)}')
    for sector,name in ((189,'Hollow Dynamo'),(652,'Celestial Loom'),(1347,'Prayer of Glass')):
        check(tokens[2*sector-2][0]==name,'unexpected Summit coverage at '+str(sector))
    counts=re.match(rf'maps={SURVEY_VISITS} plans={len(wanted)} rooms=(\d+) caches={8*SURVEY_VISITS} '
                    rf'wardens={SURVEY_VISITS//4} sites={5*SURVEY_VISITS} atria=(\d+)\b',after)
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

# These positive assertions cover the actual executed release features.
# A launch, a test registration, or a partial loop is not coverage.
FEATURES = {
    'MedalsCheck': r'Medals complete PASS classes=120 grades=3 pooled=2 saves=0',
    'WardensCheck': r'WardenBoard complete PASS first=0 duels=72 summits=12 effects=54 retries=72 films=72 views=12 checks=[1-9]\d* writes=0',
    'PeakFacesCheck': r'PeakFaces complete PASS duels=12 tickets=12 reloads=12 paid=12 medals=9 previews=12 checks=[1-9]\d* writes=0',
    'HighcourtCheck': r'Highcourt complete PASS foes=54 signatures=54 guards=54 impacts=54 counters=54 wins=54 phases=162 panels=54 armor=54 pieces=1231 moving=54 live=9 views=108 folds=54 probes=[1-9]\d* finishes=54 checks=[1-9]\d* writes=0',
    'Operators48Check': r'Operators48 complete PASS operators=38 textures=7 surfaces=[1-9]\d* controls=19 casts=114 hits=[1-9]\d* guards=93 walls=38 armed=114 actions=114 pauses=114 views=11 checks=[1-9]\d*',
    'SequenceViewsCheck': (r'SequenceViews complete PASS views=8 beats=3 writes=0 '
                           r'checks=(?P<checks>[1-9]\d*) t=(?P<seconds>\d+\.\d{2})'),
    'Classes96Check': r'Classes96 complete PASS checks=[1-9]\d* views=6 roles=97 plans=873 previews=4171 hits=[1-9]\d* blocked=1 writes=0 chains=72',
    'AllPinsCheck': r'PathCasts complete PASS casts=2160 natural=2160 main=2160 focus=2160 impacts=2160 contacts=[1-9]\d* counter=[1-9]\d* missed=0 keys=840 views=0 checks=[1-9]\d* all=1 chains=432',
    'PathFormsCheck': r'PathCasts complete PASS casts=720 natural=720 main=720 focus=720 impacts=720 contacts=[1-9]\d* counter=[1-9]\d* missed=0 keys=360 views=0 checks=[1-9]\d* all=0 chains=144',
    'SecondCastCheck': r'PathCasts complete PASS casts=1800 natural=1800 main=1800 focus=1800 impacts=1800 contacts=[1-9]\d* counter=[1-9]\d* missed=0 keys=900 views=0 checks=[1-9]\d* all=0 chains=360',
    'AtelierCheck': r'Atelier complete PASS first=67 models=101 shots=[1-9]\d* special=101 reloads=101 issued=[1-9]\d* settled=[1-9]\d* sweeps=[1-9]\d* bounces=[1-9]\d* surfaces=[1-9]\d* checks=[1-9]\d* views=24 shaded=1',
    'AtelierFlatCheck': r'Atelier complete PASS first=67 models=101 shots=0 special=0 reloads=0 issued=0 settled=0 sweeps=0 bounces=0 surfaces=0 checks=[1-9]\d* views=8 shaded=0',
    'ArmatureCheck': r'Armature complete PASS start=12 items=216 links=[1-9]\d* forms=36 ordinary=288 walls=18 echoes=18 contacts=18 passes=[1-9]\d* blocks=1 layouts=7 checks=[1-9]\d* views=0 shaded=1',
    'ArmatureFlatCheck': r'Armature complete PASS start=12 items=216 links=[1-9]\d* forms=36 ordinary=288 walls=18 echoes=18 contacts=18 passes=[1-9]\d* blocks=1 layouts=7 checks=[1-9]\d* views=0 shaded=0',
    'RainfrontCheck': r'Rainfront complete PASS biomes=10 entries=10 reactions=30 blocked=10 old=10 retries=10 motion=40 shaded=1 views=20 checks=[1-9]\d* writes=0',
    'RainfrontFlatCheck': r'Rainfront complete PASS biomes=10 entries=10 reactions=30 blocked=10 old=10 retries=10 motion=40 shaded=0 views=20 checks=[1-9]\d* writes=0',
    'PartnersCheck': r'Partners complete PASS checks=[1-9]\d* views=5 contacts=8 blocked=7 writes=0',
    'PartnerViewCheck': r'PetEscort complete PASS checks=[1-9]\d* views=18 species=5 strikes=5 far=5 walk=5 slope=[1-9]\d*/[1-9]\d*/[1-9]\d* tickUs=[\d.]+ peakQueries=\d+ saves=0 t=[1-9]\d*\.\d{2}',
    'ShoreTracksCheck': r'ShoreTracks complete PASS walkers=5 pairs=5 faded=5 photos=5 writes=0 checks=[1-9]\d* boots=[1-9]\d* paws=[1-9]\d* peak=[1-9]\d*',
    'ShoreEscortCheck': r'PetEscort complete PASS checks=[1-9]\d* views=33 species=10 strikes=10 far=10 walk=10 slope=[1-9]\d*/[1-9]\d*/[1-9]\d* tickUs=[\d.]+ peakQueries=\d+ saves=0 t=[1-9]\d*\.\d{2}',
    'PartnerStudioCheck': r'Roost complete PASS views=45 rigs=15 checks=[1-9]\d* poseUs=\d+\.\d{3}',
    'PartnerStudioBaseCheck': r'Roost complete PASS views=45 rigs=15 checks=[1-9]\d* poseUs=\d+\.\d{3}',
    'CapeFlightCheck': r'CapeFlight complete PASS checks=[1-9]\d* capes=12 casts=13 primers=10 ring=319 blocked=1 cloth=[1-9]\d* shaded=1 views=25 saves=0',
    'CapeFlightFlatCheck': r'CapeFlight complete PASS checks=[1-9]\d* capes=12 casts=13 primers=10 ring=319 blocked=1 cloth=[1-9]\d* shaded=0 views=25 saves=0',
    'MechCheck': r'Mech complete PASS binds=5 walls=5 interrupts=5 telegraphs=15 attacks=15 deaths=5 debris=5 hits=[1-9]\d* frames=[1-9]\d* checks=[1-9]\d* views=20 quiet=0',
    'MechQuietCheck': r'Mech complete PASS binds=5 walls=5 interrupts=5 telegraphs=15 attacks=15 deaths=5 debris=0 hits=[1-9]\d* frames=[1-9]\d* checks=[1-9]\d* views=20 quiet=1',
    'RuneArmsCheck': r'Runearms complete PASS modes=8 casts=15 pulses=7 blocks=3 lamps=1 drag=1 retire=14 views=0 checks=[1-9]\d* writes=0',
    'TrainingMapCheck': r'TrainingMap complete PASS checks=[1-9]\d* views=8 visits=29 writes=0',
    'CrownfallCheck': r'Crownfall complete PASS routes=6 hunts=12 coasts=6 gates=12 warnings=12 crits=18 interrupts=6 dodges=6 payouts=6 quiet=6 retire=6 views=30 saves=0 checks=[1-9]\d*',
    'TideplateCheck': r'Tideplate complete PASS shaded=1 models=171 checks=[1-9]\d* views=9',
    'TideplateFlatCheck': r'Tideplate complete PASS shaded=0 models=3 checks=[1-9]\d* views=9',
    'LootLensCheck': r'LootPriorities complete PASS paid=2 quiet=1 controls=9 views=9 checks=[1-9]\d* writes=0',
    'SpellVersesCheck': r'SpellVerses complete PASS controls=13 forms=16 denied=7 range=2 extra=3 checks=[1-9]\d* views=0',
    'FieldcraftCheck': r'Fieldcraft complete PASS groups=3 choices=30 hits=6 safety=5 range=2 controls=7 checks=[1-9]\d* views=14 writes=0',
    'SaltVowCheck': r'SaltVow complete PASS seats=8 captains=8 locks=8 counters=32 contacts=8 dodges=8 small=8 blocked=8 dry=8 reports=8 views=20 checks=[1-9]\d*',
    'ImpactCueCheck': r'ImpactCue complete PASS bolt=1 turn=1 shield=1 protected=2 defeat=1 redeploy=1 views=4',
    'ScopeMapCheck': r'ScopeMap complete PASS headings=360 selectors=24 layouts=24 contacts=7 hidden=3 leaders=1 edges=2 climb=1 views=0',
    'ScopeMapFixedCheck': r'ScopeMap complete PASS headings=360 selectors=24 layouts=24 contacts=7 hidden=3 leaders=1 edges=2 climb=1 views=0',
    'ScopeBoldCheck': r'ScopeMap complete PASS headings=360 selectors=24 layouts=24 contacts=7 hidden=3 leaders=1 edges=2 climb=1 views=0',
    'ScopeBoldFixedCheck': r'ScopeMap complete PASS headings=360 selectors=24 layouts=24 contacts=7 hidden=3 leaders=1 edges=2 climb=1 views=0',
    'SkyRangeCheck': r'SkyRange motion PASS jumps=5 landed=5 targets=3 repeat=1 outOfOrder=1 direct=5 score=4/4 elapsed=10\.0 reset=1 cleanup=1 profile=unchanged views=0',
    'Skystep0Check': r'Skystep complete PASS mode=0 flights=3 pads=[1-9]\d* jumps=[1-9]\d* docks=\d+ claims=7 persisted=7 cleanup=3 checks=[1-9]\d* views=0',
    'Skystep1Check': r'Skystep complete PASS mode=1 flights=3 pads=[1-9]\d* jumps=[1-9]\d* docks=\d+ claims=7 persisted=7 cleanup=3 checks=[1-9]\d* views=0',
    'Skystep2Check': r'Skystep complete PASS mode=2 flights=3 pads=[1-9]\d* jumps=[1-9]\d* docks=\d+ claims=7 persisted=7 cleanup=3 checks=[1-9]\d* views=0',
    'GunLegacyCheck': r'GunLegacy complete PASS controls=11 forms=12 schools=8 denied=3 range=2 checks=[1-9]\d* views=0',
    'MantlesCheck': r'VictoryMantles complete PASS sets=5 actions=10 views=9 checks=[1-9]\d*',
    'ShoulderCheck': r'Shoulder complete PASS checks=[1-9]\d* families=168 live=168 sights=18 reloads=23 wheels=19 contacts=[1-9]\d* cases=[1-9]\d* peak=[1-9]\d* views=46',
    'WeaponFinderCheck': r'WeaponFinder complete PASS guns=1400 filters=7 visits=6 replay=2 checks=[1-9]\d* views=8 writes=0',
    'HeartsCheck': r'Hearts complete PASS hearts=3 moves=6 inputs=7 checks=[1-9]\d* contacts=[1-9]\d* views=10 writes=0',
    'EdgeArtsCheck': r'EdgeArts complete PASS forms=60 guard=1 counters=1 finishes=1 paid=61 normal=182 layouts=7 clicks=4 checks=[1-9]\d* shots=0',
    'SpellEvolutionCheck': r'SpellEvolution complete PASS schools=8 forms=16 links=8 controls=10 range=2 checks=[1-9]\d* views=0',
    'ArchipelagoCheck': r'Archipelago complete PASS models=6 views=24 shots=[1-9]\d* techniques=[1-9]\d* checks=[1-9]\d*',
    'IslesRunCheck': r'IslesRun complete PASS rooms=4 guardians=2 breaks=[2-6] level=[1-9]\d* class=[1-9]\d* xp=[1-9]\d* guns=[1-9]\d* shots=[1-9]\d* kills=[1-9]\d* deaths=\d+ writes=0',
    'IslesDrakeCheck': r'IslesRun complete PASS rooms=4 guardians=2 breaks=[2-6] level=[1-9]\d* class=[1-9]\d* xp=[1-9]\d* guns=[1-9]\d* shots=[1-9]\d* kills=[1-9]\d* deaths=\d+ writes=0',
    'IslesCheck': r'Isles complete PASS maps=12 guardians=12 breaks=36 releases=36 awards=12 wardens=6 bridges=68 views=15 checks=[1-9]\d*',
    'GlasswingCheck': r'Glasswing complete PASS species=2 seats=2 parts=44 samples=48 counters=8 contacts=2 drops=2 studies=2 views=12 checks=[1-9]\d*',
    'SalvageCheck': r'SilverRequest complete PASS families=168 marks=3 target=1399 elite=1',
    'WildhuntCheck': r'Wildhunt forge PASS assemblies=3 joints=12 poses=756 clear=1',
    'WildDuetsCheck': r'WildDuets complete PASS pairs=24000 pets=20 controls=21 range=2 checks=[1-9]\d* views=20',
    'BondArtsCheck': r'BondArts complete PASS checks=[1-9]\d* pets=20 views=21',
    'PetTrainingCheck': r'FluxPetTraining PASS checks=[1-9]\d* views=4 routes=60 saves=0 t=\d+\.\d+',
    'CaptainCheck': r'Captains complete PASS issued=3 signals=4 breaks=6 defeats=3 parts=3 armor=3 counters=6 checks=[1-9]\d* views=0',
    'ReserveCheck': r'Reserve complete PASS checks=[1-9]\d* views=6',
    'VantageCheck': r'Blindside complete PASS checks=[1-9]\d* views=0',
    'ReadCheck': r'ReadTrial complete PASS signs=6 crowd=4 heavy=3 compact=2 blocks=1 bosses=3 hits=3 sections=1 peak=152 views=15 checks=[1-9]\d* writes=0',
    'OutlandsLineCheck': r'FluxLine complete PASS checks=[1-9]\d* stamps=5 trips=4 ferry=1 detour=1 recovery=1 saved=1 Xbox=1',
    'LinePlayCheck': r'FluxLinePlay complete PASS hero=37 class=97 seed=75037 stamps=5 crossings=4 ferries=1 metres=\d+\.\d+ seconds=\d+\.\d+ kills=[1-9]\d* deaths=[0-2] shots=[1-9]\d* cover=\d+\.\d+ writes=0',
    'OperatorWallCheck': r'OperatorWall complete PASS portraits=60 clips=60 views=8 xbox=1 stick=1 mouse=1 keyboard=1 isolated=1 deployed=58',
    'KeelworksCheck': r'Keelworks complete PASS founders=12 clips=36 meshes=684 shaded=[1-9]\d* shots=37 zoom=1 equipped=11',
    'DeckhandsCheck': r'Deckhands complete PASS pilots=10 legacy=0 clips=30 meshes=570 coated=[1-9]\d* shots=31 zoom=1 still=1 equipped=21',
    'DeckhandsClassicCheck': r'Deckhands complete PASS pilots=10 legacy=1 clips=10 meshes=120 coated=[1-9]\d* shots=11 zoom=1 still=0 equipped=21',
    'SignalsCheck': (r'SignalsTrial complete PASS modes=3 tactics=2 blinks=3 occupied=3 interrupted=3 lines=3 cuts=3 writes=0 '
                     r'casts=15 guards=60 support=4 peakTriangles=(?P<triangles>[1-9]\d*) '
                     r'tests=[1-9]\d* elapsed=(?P<seconds>\d+\.\d{3})'),
    'BraceReviewCheck': r'BraceReview complete PASS classic=0 pilots=60 stances=1440 paired=1260 casts=180 swaps=360 faces=[1-9]\d* min=[0-9.]+ id=\d+ key=\d+ gap=0\.0\d+ blocked=0 near=0 adjustment=[0-9.]+ shots=12 writes=0',
    'BraceClassicCheck': r'BraceReview complete PASS classic=1 pilots=60 stances=1440 paired=1260 casts=180 swaps=360 faces=[1-9]\d* min=[0-9.]+ id=\d+ key=\d+ gap=0\.0\d+ blocked=\d+ near=\d+ adjustment=0\.00 shots=0 writes=0',
    'ShoulderKitCheck': r'ShoulderKit complete PASS mode=4 families=168 changes=8 choices=120 checks=[1-9]\d* rigs=176 parts=[1-9]\d* glass=[1-9]\d* prisms=[1-9]\d* charms=175 muzzles=[1-9]\d* cleaned=[1-9]\d* shots=15 writes=0',
    'SquadKitCheck': r'ShoulderKit complete PASS mode=3 families=168 changes=8 choices=120 checks=[1-9]\d* rigs=176 parts=[1-9]\d* glass=[1-9]\d* prisms=[1-9]\d* charms=175 muzzles=[1-9]\d* cleaned=[1-9]\d* shots=0 writes=0',
    'MainsailCheck': r'Mainsail complete PASS designs=20 arts=12 stitch=20 moving=(?:18|19) checks=[1-9]\d* shots=20 writes=0',
    'MissionCapeCheck': r'Mainsail complete PASS designs=20 arts=12 stitch=20 moving=(?:18|19) checks=[1-9]\d* shots=0 writes=0',
    'MeritCheck': (r'MeritTrial complete PASS modes=3 goals=3 reports=3 payouts=3 caps=2 forfeits=1 retries=1 controls=2 writes=0 '
                   r'checks=(?P<checks>[1-9]\d*) elapsed=(?P<seconds>\d+\.\d{3})'),
    'CrossingCheck': (r'Crossing complete PASS duels=6 clears=6 rewards=6 coasts=3 repeats=6 writes=0 '
                      r'checks=[1-9]\d* shots=(?P<shots>[1-9]\d*) reloads=(?P<reloads>[1-9]\d*) '
                      r'rolls=(?P<rolls>[1-9]\d*) counters=[1-9]\d* windPairs=[1-9]\d* elapsed=(?P<seconds>\d+\.\d{3})'),
    'SaltprintCheck': r'Saltprint complete PASS trips=30 prints=120 photos=3 writes=0 checks=[1-9]\d* maxQuads=[1-9]\d* maxRays=[1-9]\d*',
    'BanksCheck': (r'BanksTrial complete PASS classic=0 coasts=30 habitats=3 contacts=30 recovered=30 meshes=30 photos=9 writes=0 '
                   r'channels=662 peak=(?P<vertices>[1-9]\d*) steps=30 quiet=30 far=30 retired=29 '
                   r'tests=(?P<checks>[1-9]\d*) elapsed=(?P<seconds>\d+\.\d{3})'),
    'ClassicBanksCheck': (r'BanksTrial complete PASS classic=1 coasts=3 habitats=3 contacts=0 recovered=0 meshes=0 photos=9 writes=0 '
                          r'channels=69 peak=0 steps=0 quiet=0 far=0 retired=0 '
                          r'tests=(?P<checks>[1-9]\d*) elapsed=(?P<seconds>\d+\.\d{3})'),
    'LanceOrderCheck': r'LifelineTrial lance PASS wave=1 preview=1 ready=1 stick=1 spent=2 pulses=3 hits=3 writes=0',
    'CoverRollCheck': r'FluxCoverRoll complete PASS pad=1 keyboard=1 transfers=2 late=1 poses=[1-9]\d* frames=[1-9]\d* turn=-?[0-9.]+ leg=[0-9.]+ grip=[0-9.]+ step=[0-9.]+ checks=[1-9]\d*',
    'CinderCheck': r'FluxDock complete PASS reaches=2 transfers=3 waves=3 kills=18 valves=[1-3] paths=3 profile=1 rollback=1 writes=0',
    'OutlandsYardCheck': r'FluxYard complete PASS sites=100 models=50 skills=18 waves=[1-9]\d{2} entrances=[1-9]\d{3} valves=[1-9]\d{2} coasts=[6-9] writes=0',
    'DocklightCheck': r'Docklight complete PASS posts=3 parts=15 faces=17424 channel=1 loss=1 resumed=1 raised=1 clearance=4 quiet=1 writes=0',
    'PicketCheck': r'PicketTrial complete PASS crews=4 counters=2 relief=2 silent=1 stronger=1 writes=0',
    'OutlandsCheck': r'FluxOutlands complete PASS checks=[1-9]\d* sites=4 cleared=1 shores=2 Xbox=1 crews=1 camera=1 freight=1 flank=1 gauges=1',
    'LifelineSweepCheck': r'LifelineTrial tour PASS stages=120 fronts=12 shores=3 regular=18 guests=20 life=3',
    'LiftClassicCheck': r'LifelineTrial budget wave=1 baseline=1 parts=57 shadows=57 batched=0 sections=493 faces=109928 lamps=0 poses=[1-9]\d* skipped=0 poseMS=\d+\.\d+ fire=[1-9]\d*',
    'LifelineCheck': r'LifelineTrial complete PASS t=\d+\.\d+ checks=[1-9]\d* shots=\d+ squadFire=[1-9]\d* hits=[1-9]\d* freight=[1-9]\d* losses=1',
    'FaunaCheck': r'BreakshoreFauna complete PASS species=4 covers=4 counters=4 tells=8 attacks=8 deaths=4 views=8 hits=[1-9]\d* triangles=[1-9]\d* checks=[1-9]\d* writes=0',
    'VistasCheck': r'BreakshoreVista complete PASS districts=20 motion=20 flights=15 coasts=3 peak=[1-9]\d* views=20 checks=[1-9]\d* writes=0',
    'CrestRigCheck': r'CrestTrial complete PASS foes=6 joints=12 signals=6 tells=6 releases=6 stuns=6 tiers=36 active=4 draws=8 views=12 checks=[1-9]\d* writes=0',
    'StationCheck': r'StationTrial complete PASS districts=12 modes=7 singles=6 pairs=6 surges=1 cards=7 visible=12 retired=11 views=12 checks=[1-9]\d* writes=0',
    'SurfCheck': r'SurfTrial complete PASS classic=0 coasts=30 tests=[1-9]\d* channels=[1-9]\d* blocked=30 combos=30 bullets=30 photos=12 writes=0',
    'DrySurfCheck': r'SurfTrial complete PASS classic=1 coasts=3 tests=[1-9]\d* channels=[1-9]\d* blocked=0 combos=0 bullets=3 photos=9 writes=0',
    'LandmarkCheck': r'LandmarkTrial complete PASS models=12 signs=4 districts=16 retired=16 coast=1 sections=2 peak=[1-5]\d{3} views=16 checks=[1-9]\d* writes=0',
    'BreakshoreCheck': r'Breakshore complete PASS plans=14 relays=56 links=14 legacy=14 retries=14 views=14 checks=[1-9]\d* writes=0',
    'LaunchGateCheck': r'LaunchGate complete PASS retry=1 writes=0 briefings=2',
    'WelcomeCheck': r'Welcome complete PASS views=11',
    'CompanionsCheck': r'Companions complete PASS checks=[1-9]\d* views=4 pets=20',
    'KitBagCheck': r'KitBag sight PASS iron=1 reflex=1 animated=2 ammo=6',
    'ClassDeskCheck': r'ClassDesk complete PASS checks=[1-9]\d+ views=[1-9]\d*',
    'BranchDeskCheck': r'ClassDesk complete PASS checks=[1-9]\d+ views=[1-9]\d*',
    'MasteryDeskCheck': r'ClassDesk complete PASS checks=[1-9]\d+ views=[1-9]\d*',
    'PreviewLibraryCheck': r'PreviewLibrary complete PASS clips=5160 markers=5160 chords=120 keys=120 clicks=120 checks=[1-9]\d* views=\d+',
    'GuideGalleryCheck': r'GuideGallery complete PASS classes=120 paths=360 enemies=15 checks=[1-9]\d* changed=0',
    'GearStudioCheck': r'GearStudio complete PASS checks=[1-9]\d* guns=1400 models=168 melee=360 plateViews=20 saves=0',
    'GunsmithStudioCheck': r'BenchStudio complete PASS checks=[1-9]\d* families=168 views=\d+',
    'RehearsalCheck': r'Rehearsal complete PASS checks=49 views=0',
    'RehearsalPlainCheck': r'Rehearsal complete PASS checks=49 views=0',
    'ArmorShopCheck': r'ArmorShop complete PASS checks=[1-9]\d* pilots=60 models=320 sets=20 views=\d+',
    'WildcoastCheck': r'Wildcoast complete PASS districts=24 wells=72 pins=24 drains=24 views=\d+ maps=\d+ bridges=\d+',
    'PathCastsCheck': r'PathCasts complete PASS casts=360 natural=360 main=360 focus=360\b.*missed=0\b.*chains=72',
    'ClassPowersCheck': r'ClassPowers complete PASS casts=120 natural=120 shots=120\b.*',
}

OPENINGS = {'HarborCampaignCheck': 0, 'HarborExpeditionCheck': 1, 'HarborSwarmCheck': 2}


def feature_result(case, data):
    """Require one complete receipt, including the native trial's final counters."""
    prefix='LogTemp: Display: '
    lines=(s.split(prefix,1)[1].strip() for s in data.splitlines() if prefix in s)
    matches=[m for line in lines if (m:=re.fullmatch(FEATURES[case],line))]
    check(len(matches)==1,'missing or repeated game result '+case)
    hit=matches[0]
    # Clocks are gameplay seconds. Only SequenceViews prints hundredths.
    if case=='SequenceViewsCheck':
        check(int(hit['checks'])>=11 and 5.19<=float(hit['seconds'])<=19,
              'incomplete class sequence preview')
    elif case=='SignalsCheck':
        check(int(hit['triangles'])<=1200 and 0<float(hit['seconds'])<90,
              'invalid signal geometry or duration')
    elif case=='MeritCheck':
        check(int(hit['checks'])>50 and 0<float(hit['seconds'])<90,
              'incomplete merit and retry checks')
    elif case=='CrossingCheck':
        # Each of the six duels requires at least 16 shots, a reload and a dash.
        check(int(hit['shots'])>=6*16 and int(hit['reloads'])>=6 and int(hit['rolls'])>=6
              and 0<float(hit['seconds'])<295,'incomplete crossing combat')
    elif case in ('BanksCheck','ClassicBanksCheck'):
        coasts=30 if case=='BanksCheck' else 3
        check(int(hit['checks'])>=10*coasts and 0<float(hit['seconds'])<120,
              'incomplete coast checks '+case)
        if case=='BanksCheck':
            vertices=int(hit['vertices'])
            check(vertices<=17700 and vertices%69==0,'invalid bank mesh vertex count')
    return hit[0]


def crossing_report(data, expected):
    """Two unassisted combat loops using a fixed-step input driver and synthetic aim."""
    segments=[]
    for line in data.splitlines():
        if 'LogTemp: Display: IslesRun stop=' not in line:
            continue
        values={key:float(value) if '.' in value else int(value)
                for key,value in re.findall(r'(\w+)=(-?\d+(?:\.\d+)?)', line)}
        values['deck']=line.partition(' deck=')[-1].strip()
        segments.append(values)
    check([entry['stop'] for entry in segments]==[1,2,3,4],'missing or duplicated isle crossing')
    check([r['body'] for r in segments]==[-1,*expected,-1],'unexpected guardian assignments')
    check([r['payouts'] for r in segments]==[0,1,2,2],'missing or duplicated island award')
    for i,r in enumerate(segments):
        check(300<=r['time']<=900 and r['xp']>0 and r['kills']>=100 and r['shots']>0,
              'district outside battle or pacing targets '+str(r))
        check(r['duel']>0 and r['deck'] and (r['gear']>0 or r['upgrades']>0),
              'missing battle report '+str(r))
        if i in (1,2):
            check(r['duel']>=22 and r['casts']>=2 and 1<=r['breaks']<=3,
                  'island battle too short or lacks counterplay '+str(r))
        if i>0:
            check(r['level']>=segments[i-1]['level'] and r['rank']>=segments[i-1]['rank'],
                  'progress lost between districts')
    return segments


def opening_report(data, route):
    """Audit the real first-sector schedule separately from the fast route traversal."""
    def records(tag):
        return [line.split('HarborRun '+tag+' ', 1)[1].strip() for line in data.splitlines()
                if 'LogTemp: Display: HarborRun '+tag+' ' in line]

    def numbers(row):
        return {key: float(value) if '.' in value else int(value)
                for key, value in re.findall(r'\b([a-z_]+)=(-?\d+(?:\.\d+)?)', row)}

    entries, clear, duels = records('enter'), records('complete'), records('duel')
    drops, bosses = records('loadout'), records('boss')
    check(entries and duels and bosses and len(clear) == len(drops) == 1, 'missing opening events')
    check(all(numbers(entry)['route'] == route and numbers(entry)['pet'] == 3 + route
              and numbers(entry)['wave'] == 1 for entry in entries), 'wrong starter or route')
    check(clear[0].startswith('PASS clear '), 'opening did not end with a clear')
    result, duel, loot = numbers(clear[0]), numbers(duels[-1]), numbers(drops[0])
    check(result['wave'] == 2 and result['boss'] == 1 and result['route'] == route and result['pet'] == route+3,
          'wrong journey or boss missing')
    check(300 <= result['time'] <= 900 and result['kills'] >= 185 and result['shots'] > 20,
          'first sector outside five to fifteen minutes or missing combat')
    check(result['level'] >= 8 and result['guns'] > 2 and result['marks'] > 0 and
          result['shelter'] + result['surge'] > 0, 'missing progression')
    check(result['contacts'] > 0 and result['answers'] > 0, 'no pet assist')
    check(loot['officers'] > 0 and loot['defeated'] > 0 and loot['armor'] > 0 and loot['parts'] > 0,
          'missing captain or gear drop')
    check(duel['active'] >= 20 and duel['windows'] >= 2 and duel['flanks'] >= 2 and
          duel['tells'] >= 2 and duel['shots'] > 0, 'commander skipped a combat phase')
    # The director restarts its counts after a death. Compare only captains
    # on the visit that ended in the clear, including kills during windup.
    last = data.rsplit('LogTemp: Display: HarborRun enter ', 1)[-1]
    officers = [numbers(row) for row in last.splitlines() if 'LogTemp: Display: HarborRun captain ' in row]
    check(len(officers) == loot['defeated'] <= loot['officers'], 'unaccounted captain')
    for row in officers:
        check(row['role'] in (1, 2, 3) and row['winding'] in (0, 1) and
              row['warnings'] == row['signals'] + row['interrupted'] + row['cancelled'] + row['winding'],
              'captain warning has no outcome')
    for key in ('signals', 'interrupted'):
        check(sum(row[key] for row in officers) == loot[key], 'captain count differs for ' + key)
    gates=[numbers(row) for row in last.splitlines() if 'LogTemp: Display: SwarmGates cleared ' in row]
    if route == 2:
        check(len(gates)==1,'missing Swarm gate report')
        g=gates[0]
        check(g['sector']==1 and g['drops']==271 and g['left']==0 and result['kills']>=271,
              'missing, excess or unspent Swarm arrivals '+str(g))
        check(40<=g['started']<=g['packs'] and 4<=g['largest']<=5 and g['peak']>=4 and g['earliest']>=.62,
              'sparse group, invalid peak or missing warning '+str(g))
    else:check(not gates,'Swarm packs active on a different route')
    return dict(clear=result, duel=duel, loot=loot, type=numbers(bosses[-1])['type'], captains=officers, gates=gates)


def shoreline(data,classic):
    levels=1 if classic else 10
    districts=[350+10*i+j for i in range(levels) for j in (0,4,8)]
    rows=[tuple(map(int,m)) for m in re.findall(r'SurfTrial run district=(\d+) seat=(\d+) wet=(\d+) spray=(\d+) primed=(\d+) vertices=(\d+)', data)]
    check([r[0] for r in rows]==districts,'missing coastal shots')
    for _,_,wet,spray,primed,vertices in rows:
        check(vertices>0 and ((wet,spray,primed)==(0,0,0) if classic else wet>0 and spray>=2 and primed==1),'invalid spray contact')
    rims=re.findall(r'SurfTrial rim district=(\d+) samples=(\d+) height=(\d+\.\d+)\b',data)
    check([int(row[0]) for row in rims]==districts,'incomplete splash geometry')
    pools=re.findall(r'Tidepool state district=(\d+) channel=(\d+) quiet=(\d) valid=1 faces=(\d+) hops=(\d+) longestUs=(\d+\.\d+)\b',data)
    check([int(row[0]) for row in pools]==([] if classic else districts),'missing animal poses')
    for i,(_,samples,height) in enumerate(rims):
        calm=classic or 3<=i<6
        if calm:check((int(samples),float(height))==(0,0.),'splash in still mode')
        else:check(int(samples)>0 and 16.<float(height)<74.,'missing or oversized rim')
        if classic:continue
        _,seat,quiet,faces,hops,wall=pools[i]
        check(int(seat)==rows[i][1] and int(quiet)==calm and float(wall)>=0.,'school in wrong channel')
        check((int(hops)==0)==calm and int(faces)==(2766,4144,2984)[i%3],'missing or misrigged wildlife')
    return dict(sites=len(rows),wildlife=len(pools),contacts=sum(r[3] for r in rows),
                reactions=sum(r[4] for r in rows),maxRimCm=max(float(s[2]) for s in rims))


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
    recovery={}
    for case in files:
        f=folder/(case+'.log')
        check(f.is_file() and f.stat().st_mtime>=start,'missing or predates editor '+case)
        b=f.read_bytes()
        data=decode(b)
        check(data.strip() and not ERROR.search(data),'failure in '+case)
        archive[case]=hashlib.sha256(b).hexdigest()
        if case=='AutomationCheck':
            cases=results(data)
            summary.update(automation_coverage(data,cases))
        if case in ('ResumeCheck','ResumeWriterCheck','ResumeReaderCheck','ResumeRepairCheck'):
            recovery[case]=data
        if case in ('IslesRunCheck','IslesDrakeCheck'):
            summary[case+'Segments']=crossing_report(data,(0,1) if case=='IslesRunCheck' else (2,0))
        if case in OPENINGS:
            summary[case]=opening_report(data,OPENINGS[case])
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
            flights=re.findall(r'Skystep survey maps=(\d+) flights=(\d+) pads=(\d+) links=(\d+)',data)
            check(len(flights)==1,'missing or repeated surface survey')
            maps,sets,pads,links=map(int,flights[0])
            check(0<maps<=SURVEY_VISITS and maps<=sets<=3*maps and 2*sets<=pads<=4*sets and 0<links<=sets,'incomplete jump platforms')
            summary['SkystepSurvey']=dict(maps=maps,flights=sets,pads=pads,links=links)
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
        if case in FEATURES:
            summary[case]=feature_result(case,data)[:250]
        if case=='OptionsCheck':
            for action in ('L3 previews bold map independently','H previews standard map',
                           'bold map click targets only its row','range bold map is temporary',
                           'restore bold map after range','campaign bold map pending','discard campaign bold map'):
                check(data.count('Cabinet OK '+action)==1,'bold map control '+action)
        if case=='ExitReplayCheck':
            check(data.count('FluxExitReplay bold map PASS absent=off malformed=off independent=1 reload=on')==1,'bold map persistence')
            check(data.count('FluxExitReplay minimap PASS absent=rotate malformed=rotate reload=north compact=1 sight=0 flash=50')==1,'minimap settings persistence')
        if case in ('ArmatureCheck','ArmatureFlatCheck'):
            screen=re.findall(r'Armature Auger rear screen PASS primary=1 contacts=1 blocked=1 passes=(\d+)',data)
            check(len(screen)==1 and 1<int(screen[0])<43,'Auger rear screen missing or no early stop')
            summary[case+'RearScreen']=dict(contacts=1,blocked=1,passes=int(screen[0]))
        if case in ('ScopeMapCheck','ScopeMapFixedCheck','ScopeBoldCheck','ScopeBoldFixedCheck'):
            check(data.count('ScopeMap aid PASS course=1 range=45 hp=29 headings=360')==1,'med kit obscured the active route')
            bold=case.startswith('ScopeBold')
            check(re.findall(r'rings=2 bold=(\d)\b',data)==[str(int(bold))]*3,'minimap marker setting mismatch')
            shots=re.findall(r'ScopeMap view=(\d+) yaw=(\d+) faces=([1-9]\d*) targets=7 edge=2 high=1 bosses=1 role=5 range=([1-9]\d*) alerts=(\d+) rings=2\b',data)
            check([(int(i),int(y)) for i,y,*_ in shots]==[(0,0),(1,90),(2,28)], 'incomplete minimap views')
            check(len({s[3] for s in shots})==1 and all(184<=int(s[4])<=294 for s in shots),'map pin moved or notices overlap')
            views=[dict(view=int(i),heading=int(y),faces=int(faces),distance=int(d),bottom=int(b)) for i,y,faces,d,b in shots]
            if case in ('ScopeMapFixedCheck','ScopeBoldFixedCheck'):
                import math
                fixed=re.findall(r'ScopeFixed view=(\d+) tip=(-?\d+\.\d+),(-?\d+\.\d+) pin=(-?\d+\.\d+),(-?\d+\.\d+)',data)
                check([int(x[0]) for x in fixed]==[0,1,2] and len({x[3:] for x in fixed})==1,'north-up pin moved or missing')
                for frame,(_,x,y,px,py) in zip(views,fixed):
                    angle=math.radians(frame['heading'])
                    check(math.hypot(float(x)-7.6*math.sin(angle),float(y)+7.6*math.cos(angle))<.002,'north-up player bearing')
                    check(abs(math.hypot(float(px),float(py))*.4-frame['distance'])<=.51,'north-up distance')
                summary['ScopeBoldFixedViews' if bold else 'ScopeFixedViews']=views
            else:
                check('ScopeFixed view=' not in data,'unexpected north-up override')
                summary['ScopeBoldViews' if bold else 'ScopeMapViews']=views
        if case in ('VanguardCheck','ClassicPatrolCheck'):
            assignments=re.findall(r'Vanguard sector=7 wide=(\d) trade=(\d) duplicate=(\d)',data)
            active=case=='VanguardCheck'
            check(assignments==[('2','3' if active else '0','0'),('1','4' if active else '0','0'),('0','1' if active else '0','0')],'Vanguard district schedule')
            summary[case]=dict(current=int(assignments[0][1]),rainfront=int(assignments[1][1]),pinned=int(assignments[2][1]))
        if case=='SkyRangeCheck':
            training=re.findall(r'SkyRange clock PASS clear=([0-9.]+) elapsed=10\.000 hits=4 damage=([0-9.]+)',data)
            check(len(training)==1 and data.count('SkyRange complete PASS')==1,'missing or repeated movement drill result')
            elapsed,loss=map(float,training[0])
            check(0<elapsed<10 and loss>0,'invalid SkyRange time or target damage')
            chord='SkyRange chord PASS light=0.30 desk=1 deep=0.75 bench=1 score=unchanged'
            check(data.count(chord)==1,'range desk and Gunsmith trigger conflict not covered')
            stamps='SkyRange stamps PASS from=0 to=1 outOfOrder=0 repeat=0 untagged=0'
            check(data.count(stamps)==1, 'missing delayed shot credit check')
            summary['SkyRangeScore']=dict(seconds=elapsed,damage=loss,hits=4,light=.30,deep=.75)
        if case in ('Skystep0Check','Skystep1Check','Skystep2Check'):
            pins='Skystep pins PASS visited=3 plotted=6 cleared=1 skipped=3'
            check(data.count(pins)==1,'missing or repeated climb map trial '+case)
            jumps=[tuple(map(int,row)) for row in re.findall(
                r'Skystep jump=(\d+) flight=(\d+) pad=(\d+) peak=[\d.]+ landed=[\d.]+ gap=[\d.]+ base=[^\n]*',data)]
            report=re.findall(r'Skystep complete PASS mode=\d+ flights=3 pads=(\d+) jumps=(\d+) docks=(\d+)',data)
            check(len(report)==1,'missing ascent count '+case)
            pads,total,docks=map(int,report[0])
            check(total==pads+docks and 6<=pads<=12 and 0<=docks<=2,'invalid ascent geometry '+case)
            check([j for j,f,n in jumps]==list(range(1,total+1)),'skipped landing '+case)
            for route in range(3):
                sequence=[n for j,f,n in jumps if f==route]
                check(2<=len(sequence)<=5 and sequence==list(range(len(sequence))),'unordered treads '+case)
            check(sum(step==4 for j,f,step in jumps)==docks,'missing deck jump '+case)
            if case=='Skystep0Check':
                check(docks>=1, 'no physical jump landed on a deck')
            summary[case+'Landings']=dict(pads=pads,jumps=total,bridges=docks,pins=6)
        if case=='WildhuntCheck':
            armor=re.findall(r'Wildhunt armor PASS contacts=0 scarred=([1-9]\d*) stowed=1',data)
            check(len(armor)==1 and data.count('HuntTest complete PASS cases=7 views=6')==1,'incomplete Wildhunt assembly or impact test')
            hunt_shots=re.findall(r'HuntTest shot (\w+) t=',data)
            check(hunt_shots==['Hunt'+a+b for a in ('Prism','Weevil','Sentry') for b in ('Tell','Release')] and data.count('HuntTest OK ')==7,'incomplete Wildhunt attack sequence')
            summary['WildhuntImpact']=int(armor[0])
        if case=='SalvageCheck':
            check(data.count('Salvage complete PASS')==1,'incomplete Silver order trial')
        if case=='GunLegacyCheck':
            beat='FinalBeat PASS builds=12 blocked=4 pad=3 profile=unchanged views=0'
            check(data.count(beat)==1,'missing or repeated final beat coverage')
            summary['FinalBeat']=beat
            burst='FinalBeatBurst PASS families=4 early=4 gold=4 fresh=4'
            check(data.count(burst)==1,'missing or repeated burst immunity coverage')
            summary['FinalBeatBurst']=burst
        if case=='ArmorShopCheck':
            lens='ArmorShop loupe PASS copies=320 pilots=60 woven=1 reduced=1 fixedlights=1'
            check(data.count(lens)==1,'missing or repeated loupe coverage')
            summary['InspectGear']=lens
        if case in ('ShoulderKitCheck','SquadKitCheck'):
            contacts=re.findall(r'ShoulderKit gloves pairs=(\d+) maxGap=([0-9.]+)',data)
            check(len(contacts)==1 and int(contacts[0][0])==176 and 0<=float(contacts[0][1])<=.05,'world grip contacts')
            summary[case.replace('Check','Grips')]=dict(pairs=176,maxGapCm=float(contacts[0][1]))
        if case=='KeelworksCheck':
            motion=re.findall(r'Keelworks movement id=(\d+) reach=([0-9.]+) stride=([0-9.]+)',data)
            check([int(n) for n,_,_ in motion]==list(range(12)) and
                  all(float(a)>8 and float(b)>20 for _,a,b in motion),'incomplete new operator animation review')
            summary['KeelworksMovement']=len(motion)
        if case=='StationCheck':
            nav='StationTrial navigation pins=24 transfers=6 pad=2 keyboard=1'
            check(data.count(nav)==1,'incomplete station chart and objective guidance')
            summary['StationNavigation']=nav
        if case in ('SurfCheck','DrySurfCheck'):
            summary[case+'Coverage']=shoreline(data,case=='DrySurfCheck')
        if case=='ImpactCueCheck':
            meter='CombatGauge PASS ammo=low reload=X barrier=1 critical=1 refill=1'
            check(data.count(meter)==1,'incomplete combat gauge trial')
            summary['CombatGauges']=meter
        if case=='LanceOrderCheck':
            berth='LifelineTrial berth PASS overlap=1 cleared=1 docked=1 launch=1'
            check(data.count(berth)==1,'missing lift and rescue skiff receipt')
            summary['LifelineBerth']=berth
        if case in ('OutlandsCheck','OutlandsLineCheck'):
            dock=re.findall(r'FluxOutlands dock assault PASS waves=2 warnings=2 fights=2 clears=2 initial=9 kills=9 seconds=([0-9.]+)',data)
            check(len(dock)==1 and 11.<float(dock[0])<30.,'opening dock sequence '+case)
        if case=='CinderCheck':
            arm=re.findall(r'FluxDock decor PASS valve=1 mast=1 first=1 returned=1 trim=1 short=(\d+\.\d+) full=(\d+\.\d+)',data)
            check(len(arm)==1 and 0.<float(arm[0][0])<.95 and float(arm[0][1])==1.,'brazier clearance or restored framing')
            summary['OutlandsLens']=dict(short=float(arm[0][0]),full=float(arm[0][1]))
        if case=='OutlandsYardCheck':
            wards=re.findall(r'FluxYard site=(\d+) reach=(\d+) tile=(\d+) label=(.+?) layout=(-?\d+) waves=(\d+) doors=(\d+) coast=(\d+)',data)
            check(len(wards)==100 and len({a[3] for a in wards})==100 and len({int(a[4]) for a in wards})==100,'two complete unique atlases')
            total=entries=water=0
            for i,(site,reach,tile,label,layout,waves,doors,coast) in enumerate(wards):
                check((int(site),int(reach),int(tile))==(i,i//50,i%50),'out-of-order atlas')
                check(2<=int(waves)<=8 and 4*int(waves)<=int(doors)<=12*int(waves) and 0<=int(coast)<=3,'wave size, valid coast')
                total+=int(waves)
                entries+=int(doors)
                water+=int(coast)!=0
            written=re.findall(r'FluxYard complete PASS sites=100 models=50 skills=18 waves=(\d+) entrances=(\d+) valves=(\d+) coasts=(\d+) writes=0',data)
            check(len(written)==1 and (total,entries,water)==tuple(int(written[0][n]) for n in (0,1,3)),'wrong shoreline totals')
            summary['OutlandsYards']=dict(waves=total,entrances=entries,coasts=water,valves=int(written[0][2]))
        if case=='OutlandsCheck':
            safe=['aim device loss cancels shoulder tap','fire device loss cancels shoulder hold',
                  'disconnect ignores release and turn','Xbox shoulder aim in tight space']
            markers=['FluxOutlands PASS '+item+' t=' for item in safe]
            check(all(data.count(item)==1 for item in markers) and sorted(markers,key=data.index)==markers,
                  'lost axis incorrectly applied a shoulder action')
            summary['ShoulderReconnect']=safe
        if case in ('LifelineCheck','LifelineSweepCheck'):
            safe=['sky lances selected before synthetic disconnect','disconnected View cancels without payment',
                  'neutral controller can immediately reopen radio','suspended handoff discards the armed radio',
                  'fresh radio after neutral cancels without payment']
            markers=['LifelineTrial OK '+item for item in safe]
            check(all(data.count(item)==1 for item in markers) and sorted(markers,key=data.index)==markers,
                  'missing or rearranged squad reconnect events')
            summary[case+'Reconnect']=safe
        if case=='LifelineSweepCheck':
            convoy='LifelineTrial convoy stops=6 rescued=6 depots=3 variants=7'
            check(data.count(convoy)==1, 'incomplete Lifeline convoy and depot tour')
            summary['LifelineConvoy']=convoy
            radio='LifelineTrial roles PASS recipients=3 post=1 guard=1 focus=1 trigger=0 support=2'
            check(data.count(radio)==1,'all three individual orders must pass')
            summary['LifelineOrders']=radio
            pair='LifelineTrial paired PASS wave=120 calls=2 spent=3 stabilize=1 pulses=3 disrupt=1'
            check(data.count(pair)==1,'missing paired rescue or boss disruption')
            summary['LifelineAssist']=pair
        if case=='Operators48Check':
            pulses='Operators48 device lamps checked=114 visible first pulses=114'
            check(data.count(pulses)==1,'missing or repeated operator lamp checks')
            summary['OperatorSignals']=pulses
        if case=='WildcoastCheck':
            crossing='CoastRun complete PASS maps=24 pve=12 routes=96 rewards=192 retired=47'
            check(data.count(crossing)==1,'missing or repeated Coast Run coverage')
            summary['CoastRun']=crossing
        if case=='CaptainCheck':
            signal='Blast cues PASS patterns=12 blocked=1 early=1.97 close=hidden rear=neutral'
            check(data.count(signal)==1,'missing or repeated blast cue coverage')
            summary['BossWarnings']=signal
        if case=='ClassDeskCheck':
            label='Class player precision PASS speeds=3 drift=1 neutral=1 framekeys=2 ends=2 draft=unchanged'
            check(data.count(label)==1,'missing or repeated precision preview result')
            summary['PlaybackControls']=label
            reconnect='Class player reconnect PASS pending=cancelled held=ignored neutral=armed focus=restored'
            check(data.count(reconnect)==1,'missing or repeated preview reconnect result')
            summary['PlaybackReconnect']=reconnect
        if case=='PadKeepCheck':
            pad=re.search(r'Pilgrimage pad PASS buttons=([1-9]\d*) axes=([1-9]\d*) castMask=3\b',data)
            check(pad and 'Pilgrimage retry PASS' in data and 'Pilgrimage retention PASS' in data,'incomplete gamepad-only playthrough')
            summary['GamepadOnly']=pad.group(0)
        if case in ['SignalCheck','RelayCheck','UpgradeCheck','SurgeCheck','OpeningCheck','ExitReplayCheck','PadJourneyCheck','OpticsCheck','RejoinCheck','RescueCheck','PilgrimageCheck','PadKeepCheck','SwarmRunCheck']:
            last=[s.split('Display: ')[-1].strip() for s in data.splitlines() if ' complete PASS' in s]
            check(last,'missing completion '+case)
            summary[case]=last[-1][:210]
    summary['ResumeCheck']=resume_coverage(recovery)
    captains = [c for name in OPENINGS for c in summary[name]['captains']]
    check(any(c['warnings'] for c in captains), 'no captain ever began a signal across the three openings')
    summary['CaptainSignals'] = dict(encounters=len(captains), warned=sum(c['warnings']>0 for c in captains),
        **{key:sum(c[key] for c in captains) for key in ('warnings','signals','interrupted','cancelled','winding')})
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
