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
    check('Flux.Release.LoadoutPreservation' in success and
          'LoadoutPreservation PASS sample=0 profiles=30 checkpoints=60' in body,
          'missing 30-slot preservation check')
    return sorted(success)

def automation_coverage(body, passed):
    # Progress.cpp's Flux.Loot trial advances through the last unlock, checks
    # the levels immediately before and after it, then allows 400 extra kills.
    # Its completion line is a separate witness from the level-1200 fixture.
    required={'Flux.Loot','Flux.Progression','Flux.Highwater.Waymarks',
              'Flux.Arsenal.HighwaterMigration','Flux.Expedition.Reserve.Choices',
              'Flux.Expedition.Reserve.Credit','Flux.Arena.Blindside',
              'Flux.Release.ThreeJourneys','Flux.Release.LoadoutPreservation'}
    check(required <= set(passed), ('missing release automation',sorted(required-set(passed))))
    loot=re.findall(r'LogTemp: Display: Loot sweep seed=757 killsAtComplete=(\d+) found=(\d+)\b',body)
    check(len(loot)==1,'missing or repeated level 1200 sweep')
    kills,found=map(int,loot[0])
    # 20 XP per ordinary kill. Check the stepped costs independently of the
    # observed completion, using the same thresholds as WaymarkRules.h.
    gate=sum(14+2*min(10,level-1)+min(12,max(0,(level-11)//4))+
             min(8,max(0,(level-59)//50)) for level in range(1,1200))
    check(gate<=kills<=gate+400 and found==1120,'incomplete or mistimed level 1200 armory')
    loads=re.findall(r'LogTemp: Display: LoadoutPreservation PASS sample=(\d+) profiles=(\d+) checkpoints=(\d+) properties=(\d+)\b',body)
    check(len(loads)==1,'missing or repeated save preservation result')
    sample,profiles,files,compared=map(int,loads[0])
    check((sample,profiles,files)==(0,30,60) and compared>100*profiles and compared%profiles==0,
          'incomplete synthetic profile or property comparisons')
    return dict(Level1200=dict(seed=757,unlockAtKills=gate,killsAtComplete=kills,weapons=found),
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
    check(len(district_counts)==353,'unexpected district or special arena count')
    counts=re.match(r'maps=1296 plans=353 rooms=(\d+) caches=10368 wardens=324 sites=6480 atria=(\d+)\b',after)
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
    'MedalsCheck': r'Medals complete PASS classes=96 grades=3 pooled=2 saves=0',
    'WardensCheck': r'WardenBoard complete PASS first=0 duels=54 summits=9 effects=36 retries=54 films=54 views=8 checks=[1-9]\d* writes=0',
    'PeakFacesCheck': r'PeakFaces complete PASS duels=9 tickets=9 reloads=9 paid=9 medals=6 previews=9 checks=[1-9]\d* writes=0',
    'HighcourtCheck': r'Highcourt complete PASS foes=36 signatures=36 guards=36 impacts=36 counters=36 wins=36 phases=108 panels=36 armor=36 pieces=743 moving=36 live=6 views=72 folds=36 probes=[1-9]\d* finishes=36 checks=[1-9]\d* writes=0',
    'Operators48Check': r'Operators48 complete PASS operators=26 textures=7 surfaces=[1-9]\d* controls=13 casts=78 hits=[1-9]\d* guards=54 walls=26 armed=78 actions=78 pauses=78 views=8 checks=[1-9]\d*',
    'Classes96Check': r'Classes96 complete PASS checks=[1-9]\d* views=5 roles=73 plans=657 previews=3139 hits=[1-9]\d* blocked=1 writes=0',
    'AllPinsCheck': r'PathCasts complete PASS casts=1728 natural=1728 main=1728 focus=1728 impacts=1728 contacts=[1-9]\d* counter=[1-9]\d* missed=0 keys=672 views=0 checks=[1-9]\d* all=1',
    'PathFormsCheck': r'PathCasts complete PASS casts=576 natural=576 main=576 focus=576 impacts=576 contacts=[1-9]\d* counter=[1-9]\d* missed=0 keys=288 views=0 checks=[1-9]\d* all=0',
    'SecondCastCheck': r'PathCasts complete PASS casts=1440 natural=1440 main=1440 focus=1440 impacts=1440 contacts=[1-9]\d* counter=[1-9]\d* missed=0 keys=720 views=0 checks=[1-9]\d* all=0',
    'AtelierCheck': r'Atelier complete PASS first=67 models=67 shots=[1-9]\d* special=67 reloads=67 issued=[1-9]\d* settled=[1-9]\d* sweeps=[1-9]\d* bounces=[1-9]\d* surfaces=[1-9]\d* checks=[1-9]\d* views=0 shaded=1',
    'AtelierFlatCheck': r'Atelier complete PASS first=67 models=67 shots=0 special=0 reloads=0 issued=0 settled=0 sweeps=0 bounces=0 surfaces=0 checks=[1-9]\d* views=0 shaded=0',
    'ArmatureCheck': r'Armature complete PASS start=12 items=144 links=561 forms=24 ordinary=192 walls=12 echoes=12 contacts=12 passes=[1-9]\d* blocks=1 layouts=7 checks=[1-9]\d* views=0 shaded=1',
    'ArmatureFlatCheck': r'Armature complete PASS start=12 items=144 links=561 forms=24 ordinary=192 walls=12 echoes=12 contacts=12 passes=[1-9]\d* blocks=1 layouts=7 checks=[1-9]\d* views=0 shaded=0',
    'RainfrontCheck': r'Rainfront complete PASS biomes=10 entries=10 reactions=30 blocked=10 old=10 retries=10 motion=40 shaded=1 views=20 checks=[1-9]\d* writes=0',
    'RainfrontFlatCheck': r'Rainfront complete PASS biomes=10 entries=10 reactions=30 blocked=10 old=10 retries=10 motion=40 shaded=0 views=20 checks=[1-9]\d* writes=0',
    'PartnersCheck': r'Partners complete PASS checks=[1-9]\d* views=5 contacts=8 blocked=7 writes=0',
    'PartnerViewCheck': r'PetEscort complete PASS checks=[1-9]\d* views=18 species=5 strikes=5 far=5 walk=5 slope=[1-9]\d*/[1-9]\d*/[1-9]\d* tickUs=[\d.]+ peakQueries=\d+ saves=0 t=[1-9]\d*\.\d{2}',
    'PartnerStudioCheck': r'Roost complete PASS views=45 rigs=15 checks=[1-9]\d* poseUs=\d+\.\d{3}',
    'PartnerStudioBaseCheck': r'Roost complete PASS views=45 rigs=15 checks=[1-9]\d* poseUs=\d+\.\d{3}',
    'CapeFlightCheck': r'CapeFlight complete PASS checks=[1-9]\d* capes=8 casts=9 primers=10 ring=255 blocked=1 cloth=[1-9]\d* shaded=1 views=17 saves=0',
    'CapeFlightFlatCheck': r'CapeFlight complete PASS checks=[1-9]\d* capes=8 casts=9 primers=10 ring=255 blocked=1 cloth=[1-9]\d* shaded=0 views=17 saves=0',
    'MechCheck': r'Mech complete PASS binds=5 walls=5 interrupts=5 telegraphs=15 attacks=15 deaths=5 debris=5 hits=[1-9]\d* frames=[1-9]\d* checks=[1-9]\d* views=20 quiet=0',
    'MechQuietCheck': r'Mech complete PASS binds=5 walls=5 interrupts=5 telegraphs=15 attacks=15 deaths=5 debris=0 hits=[1-9]\d* frames=[1-9]\d* checks=[1-9]\d* views=20 quiet=1',
    'RuneArmsCheck': r'Runearms complete PASS modes=8 casts=15 pulses=7 blocks=3 lamps=1 drag=1 retire=14 views=0 checks=[1-9]\d* writes=0',
    'TrainingMapCheck': r'TrainingMap complete PASS checks=[1-9]\d* views=8 visits=29 writes=0',
    'CrownfallCheck': r'Crownfall complete PASS routes=6 hunts=12 coasts=6 gates=12 warnings=12 crits=18 interrupts=6 dodges=6 payouts=6 quiet=6 retire=6 views=30 saves=0 checks=[1-9]\d*',
    'TideplateCheck': r'Tideplate complete PASS shaded=1 models=137 checks=[1-9]\d* views=9',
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
    'ShoulderCheck': r'Shoulder complete PASS checks=[1-9]\d* families=134 live=134 sights=12 reloads=19 wheels=15 contacts=[1-9]\d* cases=[1-9]\d* peak=[1-9]\d* views=36',
    'WeaponFinderCheck': r'WeaponFinder complete PASS guns=1120 filters=7 visits=6 replay=2 checks=[1-9]\d* views=8 writes=0',
    'HeartsCheck': r'Hearts complete PASS hearts=3 moves=6 inputs=7 checks=[1-9]\d* contacts=[1-9]\d* views=10 writes=0',
    'EdgeArtsCheck': r'EdgeArts complete PASS forms=48 guard=1 counters=1 finishes=1 paid=49 normal=146 layouts=7 clicks=4 checks=[1-9]\d* shots=0',
    'SpellEvolutionCheck': r'SpellEvolution complete PASS schools=8 forms=16 links=8 controls=10 range=2 checks=[1-9]\d* views=0',
    'ArchipelagoCheck': r'Archipelago complete PASS models=6 views=24 shots=[1-9]\d* techniques=[1-9]\d* checks=[1-9]\d*',
    'IslesRunCheck': r'IslesRun complete PASS rooms=4 guardians=2 breaks=[2-6] level=[1-9]\d* class=[1-9]\d* xp=[1-9]\d* guns=[1-9]\d* shots=[1-9]\d* kills=[1-9]\d* deaths=\d+ writes=0',
    'IslesDrakeCheck': r'IslesRun complete PASS rooms=4 guardians=2 breaks=[2-6] level=[1-9]\d* class=[1-9]\d* xp=[1-9]\d* guns=[1-9]\d* shots=[1-9]\d* kills=[1-9]\d* deaths=\d+ writes=0',
    'IslesCheck': r'Isles complete PASS maps=12 guardians=12 breaks=36 releases=36 awards=12 wardens=6 bridges=68 views=15 checks=[1-9]\d*',
    'GlasswingCheck': r'Glasswing complete PASS species=2 seats=2 parts=44 samples=48 counters=8 contacts=2 drops=2 studies=2 views=12 checks=[1-9]\d*',
    'SalvageCheck': r'SilverRequest complete PASS families=134 marks=3 target=1119 elite=1',
    'WildhuntCheck': r'Wildhunt forge PASS assemblies=3 joints=12 poses=756 clear=1',
    'WildDuetsCheck': r'WildDuets complete PASS pairs=9600 pets=10 controls=11 range=2 checks=[1-9]\d* views=0',
    'CaptainCheck': r'Captains complete PASS issued=3 signals=4 breaks=6 defeats=3 parts=3 armor=3 counters=6 checks=[1-9]\d* views=0',
    'ReserveCheck': r'Reserve complete PASS checks=[1-9]\d* views=6',
    'VantageCheck': r'Blindside complete PASS checks=[1-9]\d* views=0',
    'LaunchGateCheck': r'LaunchGate complete PASS',
    'KitBagCheck': r'KitBag sight PASS iron=1 reflex=1 animated=2 ammo=6',
    'ClassDeskCheck': r'ClassDesk complete PASS checks=[1-9]\d+ views=[1-9]\d*',
    'BranchDeskCheck': r'ClassDesk complete PASS checks=[1-9]\d+ views=[1-9]\d*',
    'MasteryDeskCheck': r'ClassDesk complete PASS checks=[1-9]\d+ views=[1-9]\d*',
    'PreviewLibraryCheck': r'PreviewLibrary complete PASS clips=4128 markers=4128 chords=96 keys=96 clicks=96 checks=[1-9]\d* views=\d+',
    'GuideGalleryCheck': r'GuideGallery complete PASS classes=96 paths=288 enemies=5 checks=[1-9]\d* changed=0',
    'GearStudioCheck': r'GearStudio complete PASS checks=[1-9]\d* guns=1120 models=134 melee=288 plateViews=20 saves=0',
    'GunsmithStudioCheck': r'BenchStudio complete PASS checks=[1-9]\d* families=134 views=\d+',
    'RehearsalCheck': r'Rehearsal complete PASS checks=49 views=0',
    'RehearsalPlainCheck': r'Rehearsal complete PASS checks=49 views=0',
    'ArmorShopCheck': r'ArmorShop complete PASS checks=[1-9]\d* pilots=48 models=256 sets=16 views=\d+',
    'WildcoastCheck': r'Wildcoast complete PASS districts=24 wells=72 pins=24 drains=24 views=\d+ maps=\d+ bridges=\d+',
    'PathCastsCheck': r'PathCasts complete PASS casts=288 natural=288 main=288 focus=288\b.*',
    'ClassPowersCheck': r'ClassPowers complete PASS casts=96 natural=96 shots=96\b.*',
}

OPENINGS = {'HarborCampaignCheck': 0, 'HarborExpeditionCheck': 1, 'HarborSwarmCheck': 2}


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
    return dict(clear=result, duel=duel, loot=loot, type=numbers(bosses[-1])['type'], captains=officers)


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
            check(0<maps<=1296 and maps<=sets<=3*maps and 2*sets<=pads<=4*sets and 0<links<=sets,'incomplete jump platforms')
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
            evidence_lines=[s.split('LogTemp: Display: ',1)[1].strip() for s in data.splitlines() if 'LogTemp: Display: ' in s]
            lines=[s for s in evidence_lines if re.fullmatch(FEATURES[case],s)]
            check(len(lines)==1,'missing or repeated Highwater result '+case)
            summary[case]=lines[0][:250]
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
            check(assignments==[('1','4' if active else '0','0'),('0','1' if active else '0','0')],'Vanguard district schedule')
            summary[case]=dict(current=int(assignments[0][1]),pinned=int(assignments[1][1]))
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
            lens='ArmorShop loupe PASS copies=256 pilots=48 woven=1 reduced=1 fixedlights=1'
            check(data.count(lens)==1,'missing or repeated loupe coverage')
            summary['InspectGear']=lens
        if case=='Operators48Check':
            pulses='Operators48 device lamps checked=78 visible first pulses=78'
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
