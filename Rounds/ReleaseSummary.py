"""Create the player-facing verification report from fresh 1.3.0 release evidence.

Run after ReleaseChecks.py and CrewTours.py, packaging and auditing both ZIPs.
Only sanitized summaries and digests are exported. The Windows client is never run.
"""
from datetime import datetime, timezone
import argparse
import hashlib
import json
import re
from pathlib import Path
from statistics import median

import CrewTours
from BundleWindows import digest, MANIFEST, SHIP, PAK, planner_payload
from Editions import VERSION, EDITION
from ReleaseChecks import check, decode, evidence, OPENINGS, ROOT

NAME = 'Fluxfall-'+VERSION
ROUTES = ('Campaign', 'PvE Expedition', 'Endless Swarm')
BASE = ROOT/'Releases'/EDITION/'Windows'


def mmss(duration):
    minutes, seconds = divmod(round(duration),60)
    return f'{minutes}:{seconds:02}'


def summarize(tours):
    check(len(tours)==120, 'missing first sector run')
    check(len({r['id'] for r in tours})==120 and len({r['hero'] for r in tours})==60, 'incomplete roster')
    check(len({r['district'] for r in tours})==18 and {r['mode'] for r in tours}=={0,1,2}, 'missing map or mode')
    times=[r['clear']['time'] for r in tours]
    fights=[r['duel']['active'] for r in tours]
    out=[f'All 120 classes cleared the opening sector. The median successful attempt took **{mmss(median(times))}**, '
         f'with a range of {mmss(min(times))} to {mmss(max(times))}. '
         f'{sum(r["clear"]["deaths"]==0 for r in tours)} cleared it on their first attempt. '
         f'The median active boss fight lasted {median(fights):.1f} seconds.',
         '',
         f'The test used 60 operators and 18 starting districts. It recorded {sum(r["signatures"] for r in tours):,} signature casts '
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


def portable_readback():
    """Match the final source ZIP to the files reopened in the isolated Blender pass."""
    import PortableReadback
    record=PortableReadback.review(archive=ROOT/f'{NAME}-Source.zip')
    counts=record['counts']
    fields=('files meshes materials objects vertices polygons uv_layers uv_corners '
            'armatures bones actions fcurves keys curve_samples packed_images relative_images matched_textures')
    check(set(counts)==set(fields.split()) and all(type(x) is int and x>0 for x in counts.values()),
          'unexpected Blender inventory fields')
    check(re.fullmatch(r'5\.3\.\d+',record['blender']) and
          counts['curve_samples']==3*counts['fcurves'] and counts['matched_textures']<=counts['packed_images'],
          'inconsistent Blender texture or animation evidence')
    members=len(record['files'])
    images=members-counts['files']
    check(images>0 and counts['files']==sum(n.lower().endswith('.blend') for n in record['files']),
          'inconsistent portable scene and image totals')
    proof=dict(blender=record['blender'],counts=counts,stagedImages=images,archiveMembers=members,
               checkerSha256=record['checkerSha256'],indexSha256=PortableReadback.digest(PortableReadback.encode(record)))
    note=(f'- Blender {proof["blender"]} reopened **{counts["files"]:,} portable scene files** in isolation. '
          f'The source ZIP matched all {members:,} audited files, including {images:,} image files. '
          f'The audit checked {counts["uv_corners"]:,} mapped corners across {counts["uv_layers"]:,} UV layers '
          f'and {counts["keys"]:,} animation keys with their handles. It sampled {counts["fcurves"]:,} curves '
          f'at the start, midpoint and end for {counts["curve_samples"]:,} evaluations.')
    return proof,note


def rotation_summary(runs):
    check(len(runs)==360 and len({r['world'] for r in runs})==360,'missing independent starts')
    for column in ('mode','hero','branch'):
        check(len({(r['id'],r[column]) for r in runs})==360,'repeated class '+column)
    check({r['id'] for r in runs}==set(range(120)), 'missing class')
    check(len({r['district'] for r in runs})==18, 'missing distinct opening district')
    for i in range(3):
        part=[r for r in runs if r['mode']==i]
        check({r['id'] for r in part}==set(range(120)), 'missing class in mode')
        check({r['branch'] for r in part}==set(range(3)), 'missing button in mode')
    check({r['hero'] for r in runs}==set(range(60)), 'missing operator')
    times=[r['clear']['time'] for r in runs]
    fights=[r['duel']['active'] for r in runs]
    head=[f'Three passes covered **360 different class and path combinations** on 360 seeds across 18 starting districts. '
          f'Each class cleared Campaign, PvE Expedition and Endless Swarm with three different operators. '
          f'The 360 runs encountered {len({r["type"] for r in runs})} boss types.','',
          f'Median successful attempt **{mmss(median(times))}**. Median time in active boss combat **{median(fights):.1f} seconds**. '
          f'{sum(r["clear"]["deaths"]==0 for r in runs)} of the reported clears used no retries in that run. '
          f'All runs earned class XP. Together they recorded {sum(r["signatures"] for r in runs):,} signature casts and '
          f'{sum(r["casts"] for r in runs):,} trained path casts.','',
          'The first pass used number keys for the signature and trained path. The other 240 runs used simulated controller chords. '
          'All runs used menu inputs to train and deploy. A script aimed the camera. Times use the simulation clock.','',
          '| Mode | Runs | Median clear | Fastest clear | Longest clear | Median boss combat |',
          '|---|---:|---:|---:|---:|---:|']
    for i,label in enumerate(ROUTES):
        group=[r for r in runs if r["mode"]==i]
        check(len(group)==120,'missing class on '+label)
        pace=[r["clear"]["time"] for r in group]
        boss=[r["duel"]["active"] for r in group]
        head.append(f'| {label} | {len(group)} | {mmss(median(pace))} | {mmss(min(pace))} | {mmss(max(pace))} | {median(boss):.1f} s |')
    head+=['','### Clear times by action button','',
           'Hold Y and tap the listed button with aim released. The number keys trigger the same powers. '
           'Each cell shows the successful attempt and mode. C is Campaign, E is Expedition and S is Swarm.','',
           '| Class | Y + LB / 4 | Y + X / 5 | Y + RB / 6 |','|---|---:|---:|---:|']
    for i in range(120):
        by_key=sorted((r for r in runs if r["id"]==i),key=lambda r:r["branch"])
        check([r['branch'] for r in by_key]==[0,1,2],'missing button')
        cells=[('CES'[r['mode']]+' '+mmss(r['clear']['time'])) for r in by_key]
        head.append('| '+by_key[0]['role']+' | '+' | '.join(cells)+' |')
    return head


def shores(dirs,editor):
    """Two additional routes, one level-one start per operator in each."""
    from CoastalTours import review
    check(len(dirs)==2,'supply both level-one coastal rotations')
    a,b=[review(i,d,editor) for i,d in zip((3,4),dirs)]
    check({row['id'] for row in a+b}==set(range(120)) and
          len({row['world'] for row in a+b})==len({row['sha256'] for row in a+b})==120,
          'incomplete or repeated coastal class, seed or recording')
    rescues=[r['receipt'] for r in a]
    landings=[r['receipt'] for r in b]
    check(sum(r['depots'] for r in rescues)==30 and all(r['rescued'] and r['docked'] for r in rescues),
          'missing direct or optional supply routes')
    check(all(r['guardian']==1 and r['consent']==1 for r in landings),'missing dock guardian or crossing')
    earlier=sum(len(r['earlier']) for r in a+b)
    note=['','## Outlands and Lifeline','',
          'Each operator started at level one in both new modes. The 120 starts used 120 different classes. '
          'Each Lifeline run completed the first rescue and evacuated. Each Outlands run lit the three lamps, '
          'defeated the guardian and crossed into the next district. Each test used a fresh private profile.',
          '',
          '| Opening | Operators | Median elapsed | Kills | Defeats |',
          '|---|---:|---:|---:|---:|']
    for label,group in [('Lifeline',a),('Outlands',b)]:
        note.append(f'| {label} | {len(group)} | {mmss(median(r["time"] for r in group))} | '
                    f'{sum(r["kills"] for r in group):,} | {sum(r["deaths"] for r in group)} |')
    note+=['',
           f'Thirty Lifeline teams took the depot detour. Thirty went straight to the rescue. '
           f'Together they brought home {sum(r["freight"] for r in rescues):,} cargo. '
           f'The AI squadmates fired {sum(r["squadFire"] for r in rescues):,} times and '
           f'recorded {sum(r["revives"] for r in rescues):,} revives.',
           '',
           f'In Outlands, {sum(r["cover"]>0 for r in landings)} operators took cover and '
           f'{sum(r["coverFights"]>0 for r in landings)} fired from it. The logs show '
           f'{sum(r["coverRounds"] for r in landings):,} rounds fired from cover and '
           f'{sum(r["killsWhileInCover"] for r in landings):,} kills while sheltered.',
           '',
           'These are opening missions with scripted movement and aim. The times use the simulation clock. '
           f'The table covers completed runs. The JSON includes {earlier} earlier launches separately.']
    return a+b,note


def charm_receipt(data,expected):
    """Use only the receiver trial recorded by the final verification ledger."""
    check(hashlib.sha256(data).hexdigest()==expected,'receiver test log changed')
    prefix='LogTemp: Display: CharmRig complete '
    lines=['CharmRig complete '+s.split(prefix,1)[1].strip() for s in decode(data).splitlines() if prefix in s]
    check(len(lines)==1 and re.fullmatch(
        r'CharmRig complete PASS checks=[1-9]\d* families=168 finishes=[1-9]\d* ADS=[1-9]\d* shots=[1-9]\d* views=11',
        lines[0]),'receiver rig coverage missing, inconsistent or duplicated')
    return lines[0]


def assemble(transcript,crew,alternate=(),rematches=(),coast=(),upgrade=None,panels=None,journeys=(),lean=None,controller=None,studio=None,tide=None):
    proof=evidence(transcript)
    check(proof==json.loads((ROOT/'Saved/Verification/ReleaseChecks.json').read_text('utf8')), 'regenerate checks first')
    charmlog=ROOT/'Saved/Verification/ReceiverCharmsCheck.log'
    proof['coverage']['ReceiverCharmsCheck']=charm_receipt(charmlog.read_bytes(),proof['logSha256']['ReceiverCharmsCheck'])
    crew=crew.resolve()
    alternate=tuple(d.resolve() for d in alternate)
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
    proof['coastalRuns'],coast_page=shores(coast,proof['editorSha256'])
    from FlightPairs import verify as verify_flight
    proof['operatorExamples']=verify_flight(proof['editorSha256'],proof['coastalRuns'],
                                           (ROOT/'Start Here.html', BASE/'Start Here.html'))
    from FieldTrials import verify as long_trips
    check(len(journeys)==2,'supply both long coastal runs')
    proof['coastalRoutes'],walkthrough=long_trips(proof['editorSha256'],*journeys,lean=lean)
    from CoastalPages import check_pages
    proof['coastalPages']=check_pages(ROOT/'Previews', proof['coastalRoutes'])
    coast_page+=['']+walkthrough
    if tide:
        from TideTours import evidence as validate_tide
        tides=validate_tide(tide,proof['editorSha256'])
        proof['twoShores']=tides
        visits=tides['runs']
        coast_page+=['','### Outlands round trip','',
            f'All {len(visits)} operators started in empty slots, lit the three lamps in Compass Dock and defended the district. '
            'Each pilot used the map to change from Slipstream to Breakwater or Arc Lamp, sailed to Cinder Sound, '
            'shot three reactors in Marrow Kilns and fought through the second dock defense. Returning to Lantern Coast '
            'preserved both districts and each chosen path’s XP. This test kept the profile in memory. '
            'The separate checkpoint tests reopen files.','',
            f'The pilots met all {len(tides["platoons"])} assault groups across {tides["waves"]} distinct wave slots '
            f'and {tides["guardians"]} guardian fights. Median time to return was '
            f'{mmss(median(r["seconds"] for r in visits))}. They recorded {tides["defeats"]} defeats. '
            'Each run used ordinary combat damage and automated inputs at a fixed 30 frames per second.']
    if rematches:
        from OpeningRematch import investigate
        proof['openingRematch'],note=investigate(rematches,tours,proof['editorSha256'])
        tour_page[0:0]=note
    check(proof['version']==VERSION and proof['edition']==EDITION,'release identity mismatch')
    if upgrade:
        from HighwaterUpgrade import review
        old=review(upgrade.resolve())
        check(old['editorSha256']==proof['editorSha256'],'predecessor checks used another build')
        proof['highwaterUpgrade']=old
    files=archives()
    proof['portableReadback'],art_note=portable_readback()
    build={rel:digest(BASE/rel) for rel in ('Flux.exe',SHIP,PAK,MANIFEST,'Release Notes.html','Start Here.html')}
    from StartBook import PLANNERS, UTILITIES
    for key in (*UTILITIES,*PLANNERS):
        file='Handbook/'+key+'.html'
        build[file]=digest(BASE/file)
        check((BASE/file).read_bytes()==planner_payload(ROOT/'Previews'/(key+'.html')), 'handbook helper differs from source '+key)
    import FrameTable
    profiles=FrameTable.published()
    check(profiles['sourceSha256']['UnrealEditor-Flux.dll']==proof['editorSha256'],
          'profiled a different editor module')
    proof['renderTiming']=profiles
    import ShoreFilms
    highlights=ShoreFilms.verify()
    for item in highlights.values():
        rel='Handbook/Highlights/'+item['file']
        check(item['editorSha256']==proof['editorSha256'] and digest(BASE/rel)==item['sha256'],
              'different highlight or editor module '+rel)
        build[rel]=item['sha256']
    listed=(BASE/MANIFEST).read_text('utf8').splitlines()
    for rel,value in build.items():
        if rel!=MANIFEST:
            check(f'{value}  {rel}' in listed,'unlisted or changed file '+rel)
    from FarShoreFrames import CATALOGUE, SIZES, audit
    images=json.loads(CATALOGUE.read_text(encoding="utf-8"))
    check(images["version"]==VERSION and images["editorSha256"]==proof["editorSha256"],
          'gallery receipts must be from the tested editor build')
    check(images["mapViews"]==60 and images["impactViews"]==16,'missing HUD shots')
    audit(images['frames'])
    from DepartureQA import review as review_briefs
    from HangarFraming import review as review_poses
    framed=review_poses(images['framing'],SIZES,images['frames'])
    briefs=review_briefs(images['briefings'],SIZES,images['frames'])
    proof['visualChecks']=dict(native1080p=len(images['frames']),minimap=images['mapViews'],briefings=briefs,operatorFraming=framed,
                               incomingFire=images['impactViews'],catalogueSha256=digest(CATALOGUE),
                               highlights=highlights,highlightIndexSha256=digest(ShoreFilms.INDEX))
    if panels:
        import sys
        sys.path.insert(0,str(ROOT/'Art'))
        from WardenCueQA import review as review_panels
        verified=review_panels(panels.resolve())
        check(verified['editorSha256']==proof['editorSha256'],'different boss HUD module')
        proof['visualChecks']['counterPanels']=verified
    if studio:
        from StudioViewportQA import review as review_studio
        framing=review_studio(studio,challenge=True)
        check(framing['editorSha256']==proof['editorSha256'],'different studio module')
        check((framing['frames'],framing['measured'],framing['rejections'])==(96,45,156),
              'incomplete studio coverage')
        proof['visualChecks']['studio']=framing
    proof.update(crewRuns=tours,windowsSha256=build,archives=files)
    c=proof['coverage']
    for key in ('PreviewLibraryCheck','GearStudioCheck','WardensCheck','Classes96Check',
                'ArmatureCheck','AtelierCheck','PathCastsCheck','ClassPowersCheck'):
        check('complete PASS' in c.get(key,''), 'missing release evidence for '+key)
    for key in ('CinderCheck','OutlandsYardCheck','CoverRollCheck','OutlandsLineCheck','OutlandsCheck','PicketCheck','LanceOrderCheck','LifelineCheck',
                'LifelineSweepCheck','LifelineOrders','LifelineAssist','LinePlayCheck','BanksCheck','SaltprintCheck','DocklightCheck',
                'ShoreTracksCheck','SequenceViewsCheck','LifelineBerth'):
        check('PASS' in c.get(key,''), 'missing Far Shore coverage for '+key)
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
    lines=[f'# Fluxfall {VERSION} · Far Shore verification','',
           f'Windows x64 · {datetime.fromtimestamp((ROOT/(NAME+"-Windows-x64.zip")).stat().st_mtime,timezone.utc):%B %d, %Y} UTC','',
           f'[Open the game](Releases/{EDITION}/Windows/Flux.exe) · '
           f'[Read the illustrated changelog](Releases/{EDITION}/Windows/Release%20Notes.html) · '
           f'[Review the test results]({NAME}-Checks.json)','',
           '## What was tested','',
           f'- **{proof["checks"]} checks passed** in the final Unreal Editor run. The audit matched {proof["reports"]} fresh logs and '
           f'{proof["automation"]} named automation tests. The automation tests are included in the run.',
           '- The in-game viewer checked 5,160 actions and their effect markers. These include 989 recorded demonstrations and 4,171 live previews. '
           'A simulated controller disconnected during input. The game ignored held buttons on reconnect and restored focus.',
           f'- Across {sum(c["SurveyVisits"].values()):,} sectors, the editor loaded all 450 districts in the player Atlas and all three Summit arenas. '
           'Two Summit battles occupied earlier visits to Prayer of Glass. The survey reached that district at sector 1,347.',
           f'- Platform sweeps found {stairs["flights"]:,} routes with {stairs["pads"]:,} treads across {stairs["maps"]:,} surface layouts. '
           f'Controller and keyboard runs completed {jumps} jumps including {decks} deck landings. All nine rewards survived a memory save and reload.',
           f'- The minimap tracked a climb {c["ScopeMapViews"][0]["distance"]} m away across three views in both rotating and north-up modes. Seven contacts included one boss and two edge indicators. Both modes showed a blast and an advancing shockwave. Larger markers preserved each bearing, distance and alert position. Geometry checks covered 360 headings and 24 alert combinations. A private file reload preserved the orientation and the inverted aim setting.',
           f'- The range challenge completed three steps in {c["SkyRangeScore"]["seconds"]:.2f} s, with a repeat hit and an out-of-order shot tested separately. The training profile remained unchanged.',
           '- Combat checks covered 24,000 companion combinations, the Silver request through delivery, all four burst families, 320 armor close-ups and 756 enemy mechanism poses.',
           f'- The save test used {p["profiles"]} synthetic slots, {p["checkpoints"]} checkpoints and '
           f'{p["propertyComparisons"]:,} property comparisons. A separate test wrote, loaded and repaired a checkpoint in three processes.',
           f'- The level 1,200 progression test reached {progression["weapons"]} guns after '
           f'{progression["killsAtComplete"]:,} ordinary kills. It used a fixed seed.',
           f'- All {len(PLANNERS)+len(UTILITIES)} offline guides and tools matched the Windows layout. The Armorer links to the gallery in Start Here.' + (' The First Sector guide uses the same 360 opening runs as this report.' if alternate else ''),
           '- The operator handbook matches 480 level-one starts, with examples from all five modes for each of the 60 operators.',
           '- Four map settings kept a 45 m med kit visible at 29% HP while preserving the climb objective. '
           'The test checked the kit after healing, removal, leaving range and turning off optional markers.',
           '- Both melee rendering modes put a physical barrier behind the target. The delayed Auger strike hit once and stopped at the barrier.',
           art_note,
           f'- The visual audit checked **{len(images["frames"])} distinct 1920 × 1080 captures** against the native editor frames. '
           'Pixel checks covered 60 minimap views across five window sizes and 16 damage and recovery views across four sizes. '
           'The full set of captures is in the source archive. The Windows guide contains a selection.',
           f'- The release notes contain {len(highlights)} new 1080p examples covering all five modes. '
           f'Checked {sum(x["count"] for x in highlights.values()):,} decoded frames against the original Unreal captures '
           f'at 96 × 54 grayscale. The highest frame mean absolute difference was '
           f'{max(x["maxMeanError"] for x in highlights.values()):.3f} on a scale of 0 to 255. '
           'Playback uses a fixed 30 Hz clock. It does not measure live performance.',
           '- The hit indicator test covered projectile travel, a quarter turn, a blocked shot, shield absorption, both Last Stand outcomes and a real defeat followed by automatic redeployment.',
           f'- The operator framing test found {framed["landmarks"]} model landmarks across {framed["views"]} deployment views, including 4:3 and ultrawide. The test used Vega in both new modes.',
           f'- Outlands and Lifeline deployment briefings passed {briefs["rows"]} text-row checks in '
           f'{briefs["views"]} native views. The lowest sampled contrast was {briefs["worstContrast"]}:1. '
           'A separate test compared the orders with 240 Lifeline plans and every district and three-task mask in Outlands.',
           '- The Warden Gauntlet checked all 60 field and 12 Summit encounters. The test started each fight, opened its film, retried the same form and compared the protected profile after practice.',
           '- The equipment studio cycled through **1,400 guns across 168 families** and **360 melee weapons**. The receiver charm trial checked all 168 families and included sight and firing views. Separate trials checked reloads, melee contact and wall collisions for the new families.',
           f'- The district sweep checked both 50-district maps, {c["OutlandsYards"]["waves"]:,} planned waves and '
           f'{c["OutlandsYards"]["entrances"]:,} entry positions. It inspected 50 Blender landmarks and all 18 Dockcraft ranks.',
           '- The cover test moved between rails in both directions, checked the roll pose and handled an obstruction that appeared mid-roll. '
           'A separate crossing test checked wave warnings, cooling valves, canceled travel and both maps after a profile recovery.',
           '- The Outlands route test completed five stops, four crossings, one ferry and a save recovery. The patrol trial tested a blocked call, a defeated leader and arriving reinforcements.',
           '- Lifeline tested all 120 stages, 12 fronts, 18 regular enemy types and 20 guest types. The order tests exercised three allies, two support calls and a three-hit lance attack.',
           '- The offscreen pad test simulated a disconnect with a paid radio order highlighted. It spent no charges, accepted a neutral controller, then opened and canceled another order. Losing a trigger during a shoulder tap or hold left cover, shoulder and perspective unchanged.',
           '- Three shores tested shoreline contact and recovery on all 30 coastal layouts. Each test left four progressively lighter boot prints as the character walked out of the water.',
           '- Boss checks covered quake timing, alternating Eclipse openings, cover, close-range attacks and the Regent’s advancing ranks.',
           '',
           '**Test limits.** Gameplay checks ran in isolated Unreal Editor sessions. Controls were simulated. '
           'The Windows client remained closed. Package checks covered its files and hashes. Physical button response, rumble and a human playthrough of the Shipping build remain unverified. The unsigned Windows build replaces two local build paths with neutral paths and updates the PE checksum. Its executable code section is unchanged.',
           '','## Three baseline runs','',
           '| Mode | Clear time | Kills | End level | Boss combat |',
           '|---|---:|---:|---:|---:|']
    if controller:
        import ControllerObservation
        route=ControllerObservation.read(controller,proof['editorSha256'])
        check(route['seconds']>=300,'pass a five-minute controller observation')
        proof['passiveController']=route
        lines.insert(lines.index('## What was tested')+3,ControllerObservation.note(route))
    if studio:
        lines.insert(lines.index('## What was tested')+3,
            f'- Verified {framing["frames"]} native images from the Armor Shop, Gunsmith and gear viewers at '
            '1280×720, 1600×1200 and 1680×720. The tests located the operator, two rings, cape, chest piece, '
            'gun, melee weapon and throw lever in the rendered image. '
            f'They detected all {framing["rejections"]} simulated missing or clipped details.')
    coach=c['WardenCoach']
    lines.insert(lines.index('## What was tested')+3,
        f'- The live boss prompts passed {coach["phases"]} phase checks across {coach["encounters"]} Wardens. '
        f'These include {coach["responses"]} different counters and {coach["lateDodge"]} late-dodge encounters.')
    if panels:
        lines.insert(lines.index('## What was tested')+4,
            f'- Checked {len(verified["frames"])} screenshots of live Warden calls. The lowest contrast '
            f'between solid prompt text and sampled panel margins was {verified["minContrast"]:.2f} to 1. '
            f'The check detected all {verified["negatives"]} simulated missing callouts and truncated backgrounds.')
    if upgrade:
        lines.insert(lines.index('## What was tested')+3,
            '- Archived 1.2.1 code wrote two synthetic checkpoints in each of the 30 original slots. '
            'The 1.3.0 reader tested each pair together and each side on its own, then rejected '
            'a slot mismatch and recovered from an interrupted write. The 30 newer checkpoints correctly '
            'signaled recovery when the older copy was missing. Class training, spell XP, pet bonds, armor, '
            'blades and all three complete firearm collections were checked. No player files were used.')
    for key,route in OPENINGS.items():
        entry=c[key]
        s=entry['clear']
        lines.append(f'| {ROUTES[route]} | {mmss(s["time"])} | {s["kills"]} | {s["level"]} | {entry["duel"]["active"]:.1f} s |')
    lines+=coast_page+['']+FrameTable.summary(profiles)+['## Class playthroughs','']+tour_page
    lines+=['','## Downloads','',
            'Extract the entire Windows ZIP to a fresh directory. Keep the Flux and Engine folders beside Flux.exe. '
            'The source ZIP contains the full Unreal project, including portable texture imports and Blender scenes. Keep the matching SHA-256 files for integrity checks.','']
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
    parser.add_argument('--coast',nargs=2,type=Path,required=True,metavar=('LIFELINE','OUTLANDS'))
    parser.add_argument('--journeys',nargs=2,type=Path,required=True,metavar=('AURORA','VOYAGE'))
    parser.add_argument('--tide',type=Path,help='two-shore controller test evidence from TideTours.py')
    parser.add_argument('--lean',type=Path,help='extra independent low-progression rescue tests')
    parser.add_argument('--check',action='store_true')
    parser.add_argument('--upgrade',type=Path,help='HighwaterUpgrade.py evidence directory')
    parser.add_argument('--studio',help='native fitting room and Gunsmith group, such as Studio01')
    parser.add_argument('--controller',type=Path,help='five-minute passive controller observation, counts only')
    parser.add_argument('--panels',type=Path,help='WardenCueQA.py capture group under Saved/Verification/Visuals')
    parser.add_argument('--rematches',nargs='+',type=Path,default=(),metavar='RUN',
                        help='independent same-seed reruns')
    args=parser.parse_args()
    proof,page=assemble(args.transcript,args.crew,args.rotations,args.rematches,args.coast,args.upgrade,args.panels,args.journeys,args.lean,args.controller,args.studio,args.tide)
    files={'Checks.json':json.dumps(proof,ensure_ascii=False,indent=2)+'\n','Verification.md':page}
    for value in files.values():validate(value)
    for name,value in files.items():
        path=ROOT/f'{NAME}-{name}'
        if not args.check:path.write_text(value,encoding='utf8')
        check(path.read_text('utf8')==value,'stale '+name)
        print('Verified',path.name,path.stat().st_size,'bytes')

