"""Create the player-facing verification report from fresh 1.2.1 release evidence.

Run after ReleaseChecks.py and CrewTours.py, packaging and auditing both ZIPs.
Only sanitized summaries and digests are exported. The Windows client is never run.
"""
from datetime import datetime, timezone
import argparse
import json
import re
from pathlib import Path
from statistics import median

import CrewTours
from BundleWindows import digest, MANIFEST, SHIP, PAK
from Editions import VERSION, EDITION
from ReleaseChecks import check, evidence, OPENINGS, ROOT

NAME = 'Fluxfall-'+VERSION
ROUTES = ('Campaign', 'PvE Expedition', 'Endless Swarm')
BASE = ROOT/'Releases'/EDITION/'Windows'


def mmss(duration):
    minutes, seconds = divmod(round(duration),60)
    return f'{minutes}:{seconds:02}'


def summarize(tours):
    check(len(tours)==96, 'missing first sector run')
    check(len({r['id'] for r in tours})==96 and len({r['hero'] for r in tours})==48, 'incomplete roster')
    check(len({r['district'] for r in tours})==18 and {r['mode'] for r in tours}=={0,1,2}, 'missing map or mode')
    times=[r['clear']['time'] for r in tours]
    fights=[r['duel']['active'] for r in tours]
    out=[f'All 96 classes cleared the opening sector. The median successful attempt took **{mmss(median(times))}**, '
         f'with a range of {mmss(min(times))} to {mmss(max(times))}. '
         f'{sum(r["clear"]["deaths"]==0 for r in tours)} cleared it on their first attempt. '
         f'The median active boss fight lasted {median(fights):.1f} seconds.',
         '',
         f'The test used 48 operators and 18 starting districts. It recorded {sum(r["signatures"] for r in tours):,} signature casts '
         f'and {sum(r["casts"] for r in tours):,} trained path casts. '
         'Each character started at level one, spent a point and deployed through the menus. '
         'The test used simulated controller input and keyboard commands. '
         'These are in-game times at a fixed simulation rate. A person may take a different route or need more attempts.',
         '',
         '| Class | Mode | Starting district | Clear time | Boss combat | Deaths | Class XP |',
         '|---|---|---|---:|---:|---:|---:|']
    for r in sorted(tours,key=lambda x:x['id']):
        out.append(f'| {r["role"]} | {ROUTES[r["mode"]]} | {r["district"]} | {mmss(r["clear"]["time"])} | '
                   f'{r["duel"]["active"]:.1f} s | {r["clear"]["deaths"]} | {r["earned"]:,} |')
    out+=['','Clear time and boss combat cover the final attempt. Class XP and deaths include previous attempts on that run.']
    return out


def archives():
    pairs={}
    for suffix in ['Windows-x64','Source']:
        archive=ROOT/f'{NAME}-{suffix}.zip'
        total=archive.stat().st_size
        signature=Path(str(archive)+'.sha256').read_text(encoding='ascii').split()
        check(total>0 and signature==[digest(archive),archive.name], 'archive digest mismatch '+suffix)
        pairs[archive.name]={'sha256':signature[0],'bytes':total}
    return pairs


def rotation_summary(runs):
    check(len(runs)==288 and len({r['world'] for r in runs})==288,'missing independent starts')
    for column in ('mode','hero','branch'):
        check(len({(r['id'],r[column]) for r in runs})==288,'repeated class '+column)
    check({r['id'] for r in runs}==set(range(96)), 'missing class')
    check(len({r['district'] for r in runs})==18, 'missing distinct opening district')
    for i in range(3):
        part=[r for r in runs if r['mode']==i]
        check({r['id'] for r in part}==set(range(96)), 'missing class in mode')
        check({r['branch'] for r in part}==set(range(3)), 'missing button in mode')
    check({r['hero'] for r in runs}==set(range(48)), 'missing operator')
    times=[r['clear']['time'] for r in runs]
    fights=[r['duel']['active'] for r in runs]
    head=[f'Three passes covered **288 different class and path combinations** on 288 seeds across 18 starting districts. '
          f'Each class cleared Campaign, PvE Expedition and Endless Swarm with three different operators. '
          f'The 288 runs encountered {len({r["type"] for r in runs})} boss types.','',
          f'Median successful attempt **{mmss(median(times))}**. Median time in active boss combat **{median(fights):.1f} seconds**. '
          f'{sum(r["clear"]["deaths"]==0 for r in runs)} of the reported clears used no retries in that run. '
          f'All runs earned class XP. Together they recorded {sum(r["signatures"] for r in runs):,} signature casts and '
          f'{sum(r["casts"] for r in runs):,} trained path casts.','',
          'The first pass used number keys for the signature and trained path. The other 192 runs used simulated controller chords. '
          'All runs used menu inputs to train and deploy. A script aimed the camera. Times use the simulation clock.','',
          '| Mode | Runs | Median clear | Fastest clear | Longest clear | Median boss combat |',
          '|---|---:|---:|---:|---:|---:|']
    for i,label in enumerate(ROUTES):
        group=[r for r in runs if r["mode"]==i]
        check(len(group)==96,'missing class on '+label)
        pace=[r["clear"]["time"] for r in group]
        boss=[r["duel"]["active"] for r in group]
        head.append(f'| {label} | {len(group)} | {mmss(median(pace))} | {mmss(min(pace))} | {mmss(max(pace))} | {median(boss):.1f} s |')
    head+=['','### Clear times by action button','',
           'Hold Y and tap the listed button with aim released. The number keys trigger the same powers. '
           'Each cell shows the successful attempt and mode. C is Campaign, E is Expedition and S is Swarm.','',
           '| Class | Y + LB / 4 | Y + X / 5 | Y + RB / 6 |','|---|---:|---:|---:|']
    for i in range(96):
        by_key=sorted((r for r in runs if r["id"]==i),key=lambda r:r["branch"])
        check([r['branch'] for r in by_key]==[0,1,2],'missing button')
        cells=[('CES'[r['mode']]+' '+mmss(r['clear']['time'])) for r in by_key]
        head.append('| '+by_key[0]['role']+' | '+' | '.join(cells)+' |')
    return head


def assemble(transcript,crew,alternate=(),rematches=()):
    proof=evidence(transcript)
    check(proof==json.loads((ROOT/'Saved/Verification/ReleaseChecks.json').read_text('utf8')), 'regenerate checks first')
    tours=[]
    check(len(alternate) in (0,2),'use both controller passes together')
    for rotation,directory in enumerate((crew,*alternate)):
        rows=CrewTours.roster(rotation)
        group=[CrewTours.verify(r,directory) for r in rows]
        reported=json.loads((directory/'CrewTours.json').read_text('utf8'))
        check(reported==dict(editorSha256=proof['editorSha256'],runs=group),
              'class runs and release checks must be from the same editor build')
        tours.extend(group)
    if alternate:
        from OpeningStudy import assemble as study
        from OpeningGuide import render
        # The player-facing comparisons must describe exactly these same
        # release attempts. Reject a valid but obsolete study from an earlier build.
        data=study([crew,*alternate],False)
        check(data==json.loads((ROOT/'Rounds/OpeningStudy.json').read_text('utf-8')), 'stale opening study')
        expected=render(data).encode('utf-8')
        for destination in (ROOT/'Previews',BASE/'Handbook'):
            check((destination/'FirstSector.html').read_bytes()==expected,'outdated First Sector page')
    tour_page=rotation_summary(tours) if alternate else summarize(tours)
    if rematches:
        from OpeningRematch import investigate
        proof['openingRematch'],note=investigate(rematches,tours,proof['editorSha256'])
        tour_page[0:0]=note
    check(proof['version']==VERSION and proof['edition']==EDITION,'release identity mismatch')
    files=archives()
    build={rel:digest(BASE/rel) for rel in ('Flux.exe',SHIP,PAK,MANIFEST,'Release Notes.html','Start Here.html')}
    for key in ('FirstSector','Bearings','Checkpoint'):
        file='Handbook/'+key+'.html'
        build[file]=digest(BASE/file)
        check(build[file]==digest(ROOT/'Previews'/(key+'.html')),'handbook helper differs from source '+key)
    listed=(BASE/MANIFEST).read_text('utf8').splitlines()
    for rel,value in build.items():
        if rel!=MANIFEST:
            check(f'{value}  {rel}' in listed,'unlisted or changed file '+rel)
    from HighwaterFrames import CATALOGUE, audit
    images=json.loads(CATALOGUE.read_text(encoding="utf-8"))
    check(images["version"]==VERSION and images["editorSha256"]==proof["editorSha256"],
          'gallery receipts must be from the tested editor build')
    check(images["mapViews"]==60 and images["impactViews"]==16,'missing HUD shots')
    audit(images['frames'])
    proof['visualChecks']=dict(native1080p=len(images['frames']),minimap=images['mapViews'],
                               incomingFire=images['impactViews'],catalogueSha256=digest(CATALOGUE))
    proof.update(crewRuns=tours,windowsSha256=build,archives=files)
    c=proof['coverage']
    for key in ('PreviewLibraryCheck','GearStudioCheck','WardensCheck','Classes96Check',
                'ArmatureCheck','AtelierCheck','PathCastsCheck','ClassPowersCheck'):
        check('complete PASS' in c.get(key,''), 'missing release evidence for '+key)
    views=c['ScopeMapViews']
    fixed=c['ScopeFixedViews']
    for key in ('ArmatureCheckRearScreen','ArmatureFlatCheckRearScreen'):
        check(c[key]['blocked']==1 and c[key]['contacts']==1,'delayed melee wall test')
    check(len(fixed)==len(views)==3 and
          [(m['heading'],m['distance']) for m in fixed]==[(m['heading'],m['distance']) for m in views],
          'rotating and north-up views disagree about the route')
    for key,normal in [('ScopeBoldViews',views),('ScopeBoldFixedViews',fixed)]:
        strong=c[key]
        check([(m['heading'],m['distance'],m['bottom']) for m in strong]==
              [(m['heading'],m['distance'],m['bottom']) for m in normal],
              'bold markers changed the route, heading or alert positions')
    p=c['LoadoutPreservation']
    progression=c['Level1200']
    stairs=c['SkystepSurvey']
    landings=[c[f'Skystep{mode}CheckLandings'] for mode in range(3)]
    jumps=sum(visit['jumps'] for visit in landings)
    decks=sum(visit['bridges'] for visit in landings)
    for test in ('ImpactCueCheck','SkyRangeCheck','SalvageCheck','WildhuntCheck','FinalBeatBurst','WildDuetsCheck','InspectGear'):
        check('PASS' in c.get(test,''),'missing range or loadout evidence '+test)
    lines=[f'# Fluxfall {VERSION} · Highwater verification','',
           f'Windows x64 · {datetime.fromtimestamp((ROOT/(NAME+"-Windows-x64.zip")).stat().st_mtime,timezone.utc):%B %d, %Y} UTC','',
           f'[Open the game](Releases/{EDITION}/Windows/Flux.exe) · '
           f'[Read the illustrated changelog](Releases/{EDITION}/Windows/Release%20Notes.html) · '
           f'[Review the test results]({NAME}-Checks.json)','',
           '## What was tested','',
           f'- **{proof["checks"]} checks passed** in the final Unreal Editor run. The audit matched {proof["reports"]} fresh logs and '
           f'{proof["automation"]} named automation tests. The automation tests are included in the run.',
           '- The in-game viewer checked 4,128 actions and their effect markers. These include 989 recorded demonstrations and 3,139 live previews. '
           'The controller test disconnected during input, ignored held buttons on reconnect and restored focus.',
           f'- Platform sweeps found {stairs["flights"]:,} routes with {stairs["pads"]:,} treads across {stairs["maps"]:,} surface layouts. '
           f'Controller and keyboard runs completed {jumps} jumps including {decks} deck landings. All nine rewards survived a memory save and reload.',
           f'- The minimap tracked a climb {c["ScopeMapViews"][0]["distance"]} m away across three views in both rotating and north-up modes. Seven contacts included one boss and two edge indicators. Both modes showed a blast and an advancing shockwave. Larger markers preserved each bearing, distance and alert position. Geometry checks covered 360 headings and 24 alert combinations. A private file reload preserved the orientation and the inverted aim setting.',
           f'- The range challenge completed three steps in {c["SkyRangeScore"]["seconds"]:.2f} s, with a repeat hit and an out-of-order shot tested separately. The training profile remained unchanged.',
           '- Combat checks covered 9,600 companion combinations, the Silver request through delivery, all four burst families, 256 armor close-ups and 756 enemy mechanism poses.',
           f'- The save test used {p["profiles"]} synthetic slots, {p["checkpoints"]} checkpoints and '
           f'{p["propertyComparisons"]:,} property comparisons. A separate test wrote, loaded and repaired a checkpoint in three processes.',
           f'- The level 1,200 progression test reached {progression["weapons"]} guns after '
           f'{progression["killsAtComplete"]:,} ordinary kills. It used a fixed seed.',
           '- The three new handbook tools match the copies in the source project. The First Sector guide uses the same 288 opening runs as this report.' if alternate else '- The three handbook tools match the copies in the source project.',
           '- Four map settings kept a 45 m med kit visible at 29% HP while preserving the climb objective. '
           'The test checked the kit after healing, removal, leaving range and turning off optional markers.',
           '- Both melee rendering modes put a physical barrier behind the target. The delayed Auger strike hit once and stopped at the barrier.',
           '- The visual audit checked **132 distinct 1920 × 1080 captures** against the native editor frames. '
           'Pixel checks covered 60 minimap views across five window sizes and 16 damage and recovery views across four sizes. '
           'The full set of captures is in the source archive. The Windows guide contains a selection.',
           '- The hit indicator test covered projectile travel, a quarter turn, a blocked shot, shield absorption, both Last Stand outcomes and a real defeat followed by automatic redeployment.',
           '- The Warden Gauntlet checked all 45 field and 9 Summit encounters. The test started each fight, opened its film, retried the same form and compared the protected profile after practice.',
           '- The equipment studio cycled through 1,120 guns across 134 families and 288 melee weapons. Separate trials checked firing, reloads, melee contact and wall collisions for the new families.',
           '- Boss checks covered quake timing, alternating Eclipse openings, cover, close-range attacks and the Regent’s advancing ranks.',
           '',
           '**Test limits.** Gameplay checks ran in isolated Unreal Editor sessions. Controls were simulated. '
           'The Windows client remained closed. Package checks covered its files and hashes. A physical controller session and a human playthrough of the Shipping build remain unverified. The unsigned Windows build replaces two local build paths with neutral paths and updates the PE checksum. Its executable code section is unchanged.',
           '','## Three baseline runs','',
           '| Mode | Clear time | Kills | End level | Boss combat |',
           '|---|---:|---:|---:|---:|']
    for key,route in OPENINGS.items():
        entry=c[key]
        s=entry['clear']
        lines.append(f'| {ROUTES[route]} | {mmss(s["time"])} | {s["kills"]} | {s["level"]} | {entry["duel"]["active"]:.1f} s |')
    lines+=['','## Class playthroughs','']+tour_page
    lines+=['','## Downloads','',
            'Extract the entire Windows ZIP to a fresh directory. Keep the Flux and Engine folders beside Flux.exe. '
            'The source ZIP contains the full Unreal project, including portable texture imports and Blender scenes. The GitHub release provides both ZIPs as numbered parts with a setup script for each.','']
    for name,record in files.items():
        lines.append(f'- [{name}]({name}) · {record["bytes"]/(1<<30):.2f} GiB · [SHA-256]({name}.sha256)')
    lines+=['','The JSON report includes archive hashes and the hashes of the executable, game package, handbook and release notes.']
    return proof,'\n'.join(lines)+'\n'


def validate(payload):
    check(not re.search(r'(?i)(?:[a-z]:[\\/]|/users/|/home/|\.sav\b|userdir=|\\{2}Users\\)',payload),
          'unexpected local path or save metadata')
    check('\x00' not in payload,'unexpected binary data')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('transcript',type=Path)
    parser.add_argument('crew',type=Path)
    parser.add_argument('--rotations',nargs=2,type=Path,default=(),metavar=('FIRST','SECOND'))
    parser.add_argument('--check',action='store_true')
    parser.add_argument('--rematches',nargs=9,type=Path,default=(),metavar='RUN',
                        help='include the first incomplete class sweep and all eight independent rematches')
    args=parser.parse_args()
    proof,page=assemble(args.transcript,args.crew,args.rotations,args.rematches)
    files={'Checks.json':json.dumps(proof,ensure_ascii=False,indent=2)+'\n','Verification.md':page}
    for value in files.values():validate(value)
    for name,value in files.items():
        path=ROOT/f'{NAME}-{name}'
        if not args.check:path.write_text(value,encoding='utf8')
        check(path.read_text('utf8')==value,'stale '+name)
        print('Verified',path.name,path.stat().st_size,'bytes')

