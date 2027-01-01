"""Build the illustrated Fluxfall 1.3.0 Far Shore notes for source or Windows."""
import argparse
from html import escape
import json
from pathlib import Path
import re
import shutil

from bs4 import BeautifulSoup
from markdown_it import MarkdownIt
from NotePlayer import player as with_classes

ROOT = Path(__file__).resolve().parents[1]
MARKDOWN = "Fluxfall-1.3.0-Release-Notes.md"
TEMPLATE = Path(__file__).with_name("FarShoreNotes.html.in")

CLIPS = [('path09','Oathkeeper','Citadel reply','Y + LB / 4. Counter incoming fire and stun nearby attackers.'),
       ('path10','Beacon guard','Lantern march','Y + X / 5. Watch the companion pulse as the lanterns circle.'),
       ('path11','Sun hammer','Hammer of noon','Y + RB / 6. The last swing ignites the point you aimed at.'),
       ('power03','Paladin','Vow of steel','LT + Y / 3. Guard against an incoming hit, then aim the smite.'),
       ('pilot48','Aris','Dawn fan','Spread a fan of light across the street. Follow through with gunfire.'),
       ('pilot59','Yara','Vortex','Aim at the center of the group to bring the targets together.')]

GALLERY = [
    ('FarShoreTitle130','Choose a mode'),
    ('Hangar130','Compare new operators'),
    ('Slots130','Choose one of ten slots'),
    ('OutlandsBrief130','Read your district order before deploying'),
    ('LifelineBrief130','Check the first squad objective before boarding'),
    ("Docklight130","Find the brass compass at the harbor entrance"),
    ("DockSteady130","Stay beside the lamp while the clock counts down"),
    ("DockInterrupted130","Step back in before the remaining charge drains"),
    ("DockLock130","Look for the raised compass after the lamp locks"),
    ("Outlands04Cover","Peek over a low rail at Compass Dock"),
    ("Outlands03District","Pick a marker on the district map"),
    ("OutlandsLine05Ferry","Take the ferry to The Salt Road"),
    ("PicketCaller130","Block the shot to stop a patrol call"),
    ("Outlands14Chase","Intercept a cargo convoy"),
    ("Outlands15Critical","Watch your health and the six rounds left in the magazine"),
    ("Outlands20Incoming","Read the incoming shot"),
    ("Outlands23CapeCast","Catch the light on a cloak"),
    ("LanceOrder130","Line up Sky lances with the right stick"),
    ("LanceLaunch130","Follow Wren’s mark into the strike zone"),
    ("LifelineMedic","Send the medic an order"),
    ("LifelineDepot","Find the optional depot"),
    ("LifelineTender","Keep the tender moving"),
    ("LifelineReceipt","Check the rescue manifest"),
    ("Outlands05Guardian","Fight the dock guardian"),
    ("OutlandsLine06Storm","Survive a storm delivery"),
    ("OutlandsLine08Complete","Finish a Lantern Line"),
    ("Deckhands12Stand","See the new flight suit up close"),
    ("SequenceForms130","Preview all three moves in Tacking turn"),
    ("SequenceReply130","Fire Wash line along the dash trail"),
    ("SequenceFinish130","Cross the target twice with Hard port"),
    ("Deckhands16Step","Follow the hangar walk cycle"),
    ("NacreGuard130","Brace for the first strike"),
    ("GravemastCast130","Watch the opening cast"),
    ("GravemastHit130","Read the impact"),
    ("SignalEcho130","Claim the Specter’s striped landing pad"),
    ("SignalLine130","Interrupt the Sapper’s volley with a critical hit"),
    ("SignalCut130","Dodge the one remaining shell"),
    ("StationBonus130","Compare current and next rewards"),
    ("SailmakerStrand130","Cross the rolling surf"),
    ("PelicanReaches130","Use the buoys for a shield top-up"),
    ("SpindleDelta130","Take a channel through the delta"),
    ("BankDunes130","Brush against the sea oats"),
    ("BankKelp130","Look for limpets in the kelp"),
    ("BankCattails130","Cross the reed beds"),
    ("WetBoots130","Follow wet boot marks out of the shallows"),
    ("PetTracks130","Spot Skip’s paw print beside the grass and two larger boot marks"),
    ("SurfConduct130","Track the waves as you move"),
    ("SurfCrown130","Watch a round hit the water"),
    ("SurfWildlife130","Look for life in the tide pools"),
    ("SkiffGantry130","Follow the gantry"),
    ("NorthGate130","Find the North Gate"),
    ("Cistern130","Enter the cistern"),
    ("GardenRoof130","Survey the roof garden"),
    ("CommonsBell130","Find the bell"),
    ("Outlands24Spells","Read spell costs and cooldowns"),
    ("ScopeEast130","Read the route as the minimap turns"),
    ("ScopeFixedEast130","Compare the same view with north at the top"),
    ("ScopeBoldEast130","Turn on larger markers"),
    ("ScopeBoldFixedEast130","Combine large contacts and a fixed bearing"),
    ("ImpactBolt130","See which direction the shot came from"),
    ("ImpactShield130","Spot a hit absorbed by your shield"),
    ("ImpactGuard130","Use the protection window"),
    ("ImpactDefeat130","Return to the fight after a defeat"),
    ("Outlands07Arrival","Arrive at the next district"),
    ("Outlands25DockWarning","Read the countdown and face the west lane"),
    ("Outlands26DockFight","Locate the four Vanguard raiders"),
    ("Outlands27RollReady","Choose your next rail from cover"),
    ("Outlands28RollTurn","Roll with B and the left stick"),
    ("Outlands29RollLand","Settle behind the new rail"),
    ("Outlands30Dockcraft","Compare the three Dockcraft paths and their six ranks"),
    ("Outlands31CinderPass","Sail to Cinder Sound after securing a district"),
    ("Outlands32CinderArrival","Find the first reactor at Marrow Kilns"),
    ("Outlands33CinderChart","Plot a route through Kilnwater"),
    ("Outlands34CinderValve","Reach the blue valve before the wave breaks"),
    ("Outlands35CompactWave","Watch for marksmen in wave two"),
    ("Outlands36LanternPass","Return to Lantern Coast with your ranks intact"),
    ("OutlandsYard02","Follow the light to Tideglass Hall"),
    ("OutlandsYard07","Look for the bells of Brass Sound"),
    ("OutlandsYard12","Face the chimneys at Marrow Kilns"),
    ("OutlandsYard17","Seek the twin sails at Threadwind"),
    ("OutlandsYard22","Find the frost spires at Salt Orchard"),
    ("OutlandsYard27","Look up at the telescope in Moonreef Dome"),
    ("OutlandsYard32","Spot the wheel at Copper Narrows"),
    ("OutlandsYard37","Cut through the awnings at Kite Market"),
    ("OutlandsYard42","Watch the towers at Storm Coil"),
    ("OutlandsYard47","Look for the lighthouse at Beacon Crown"),
]

SHORTCUTS = {'path09':'4', 'path10':'5', 'path11':'6', 'power03':'3'}
PILOTS = {'pilot48':30.25/18, 'pilot59':19.25/18}
# Live Editor captures, each with one marked frame and a related guide.
# key, name, title, lesson, frame, fps, guide landing, call to action
MOVIES = [
    ("lift", "Windlift", "Hold the ring", "Stay in the ring with the tender. An intruder pauses boarding, but the mission clock keeps ticking.", 122, 30, "LifelineBriefing.html", "Plan a Lifeline mission"),
    ("lantern", "First light", "Charge the lamp", "At Compass Dock, stay within the circle until the flame catches. Follow the next marker across the water.", 80, 30, "ShoreChart.html", "Explore the Outlands chart"),
    ("tender", "Gravemast", "Take the flank", "Once the tender reaches safety, move to the side of Gravemast. Check the counter prompt before the next broadside.", 85, 30, "Wardens.html#fight/54/0", "Study Gravemast’s attacks"),
    ("storm", "Pearl Stair", "Speed up the relay", "Stay within 8 m. Block two frontal shots at least a second apart to save three seconds on the Aurora Post delivery.", 103, 30, "ShoreChart.html#aurora", "Trace the freight route"),
    ("gates", "Swarm", "Watch both gates", "Hold LT for the 1.6× sight. The second attacker is already left of the reticle. Release aim to scan both entrances.", 78, 30, "Gunsmith.html", "Compare sights in the Gunsmith"),
    ("expedition", "Expedition", "Bank the seal", "Watch the wave count. Bounty complete pays Alloy here, but you still have to clear the district to bank the seal.", 179, 30, "Expedition.html", "Open the Expedition playbook"),
    ("warden", "Keelhaul", "Break its charge", "Follow the double arrow. Hit Keelhaul and strafe left to open the armor, then fire into the damage window.", 78, 30, "Wardens.html#fight/35/0", "Practice the Keelhaul counter"),
    ("hangar", "Rook", "See the operator in motion", "Select Rook and press LT or J to watch Aegis Net. It intercepts nearby bolts and returns fire for seven seconds.", 74, 30, "Crew.html", "Browse all 60 operators"),
]


def edition(source):
    """Read only the publication state and time from the non-portable preamble."""
    start = re.search(r'^## Watch\b', source, re.MULTILINE)
    if not start:
        raise ValueError('Missing Watch section in '+MARKDOWN)
    heading = re.search(r'^\*\*((?:Development|Release) changelog)\s*·\s*([^\n*]+?)\*\*\s*$',
                        source[:start.start()], re.MULTILINE)
    if not heading:
        raise ValueError('Missing changelog status or date stamp in '+MARKDOWN)
    return heading[1], heading[2], source[start.start():]


def require_release():
    """Keep draft notes usable during development, but out of official archives."""
    status = edition((ROOT/MARKDOWN).read_text(encoding='utf-8-sig'))[0]
    if status != 'Release changelog':
        raise ValueError('The release notes still identify this build as a draft')
    if not MOVIES:
        raise ValueError('The release notes have no native gameplay chapters')
    import FrameTable, ShoreFilms
    if FrameTable.published()['sourceSha256']['UnrealEditor-Flux.dll'] != ShoreFilms.release():
        raise ValueError('Screenshots and benchmark traces are from different builds')
    ShoreFilms.verify()


def render(root, windows=False):
    """Return the HTML and exact set of supplementary files for the Windows layout."""
    root = Path(root)
    previews = root/'Previews'
    book = ('' if windows else '../')+'Start%20Here.html'
    tools = 'Handbook/' if windows else ''
    extras = set()
    status, stamp, body = edition((root/MARKDOWN).read_text(encoding='utf-8-sig'))
    data = (previews/'ClassesMedia/cues.js').read_text(encoding='utf-8-sig')
    cues = json.loads(data.partition('=')[2].strip().removesuffix(';'))
    cues.update(PILOTS)

    jump_files = ('DeckDrill.html','Skystep.html','SkystepRun121.mp4','SkyRange121.mp4','SkyRangeLaunch121.png','SkystepApproach121.png')
    jump_files += tuple('Shore-'+m[0]+'-130.mp4' for m in MOVIES)

    def asset(name):
        # Accept only the shared player media, planner entries and flat highlight
        # files. A link to a developer directory must fail before any file copy.
        shared = re.fullmatch(r'(?:ClassesMedia|CrewMedia)/[A-Za-z0-9_-]+\.mp4|[A-Za-z0-9_-]+\.html', name)
        if name in jump_files:
            shared = None
            extras.add(name)
        elif not shared:
            if not re.fullmatch(r'[A-Za-z0-9_-]+\.png', name):
                raise ValueError('Unexpected preview link '+name)
            extras.add(name)
        path = previews/name
        if not path.is_file() or not path.stat().st_size:
            raise FileNotFoundError(path)
        if not path.resolve().is_relative_to(previews.resolve()):
            raise ValueError('Preview escapes source media folder '+name)
        if windows and name == 'Expedition.html':
            return 'PvE/Playbook.html'
        return tools+('Highlights/' if windows and not shared else '')+name

    for name in jump_files:
        asset(name)
    md = MarkdownIt('commonmark', {'html':False}).enable('table')
    doc = BeautifulSoup(md.render(body), 'html.parser')
    for link in doc.select('a[href]'):
        url = link['href']
        if re.fullmatch(r'[A-Za-z0-9_-]+\.md', url):
            link['href'] = book+'#read/'+Path(url).stem
        elif url in ('Start%20Here.html#roster/aris','Start%20Here.html#journeys'):
            link['href'] = book+'#'+url.partition('#')[2]
        elif url.startswith('Previews/'):
            link['href'] = asset(url.removeprefix('Previews/'))
            if url.endswith('.png'):
                link['data-still'] = ''
        else:
            raise ValueError('Unmapped release note link '+url)
    if doc.find('img'):
        raise ValueError('Link to an illustration in Previews instead of embedding it')
    for table in doc.find_all('table'):
        table.wrap(doc.new_tag('div', attrs={'class':'table'}))
    sections = []
    for h in doc.find_all('h2'):
        slug = re.sub(r'[^a-z0-9]+', '-', h.get_text().lower()).strip('-')
        if slug in sections or not slug:
            raise ValueError('Invalid release note section '+slug)
        sections.append(slug)
        h['id'] = slug
    # The verification heading changes when the final checks are complete.
    verify = next((k for k in sections if re.search(r'verification|checks|test|validation', k)), None)
    if not verify:
        raise ValueError('Missing release verification section')
    buttons = []
    fields={m[0]:m for m in MOVIES}
    features=[m[:4] for m in MOVIES]+CLIPS
    if len({m[0] for m in features})!=len(features):raise ValueError('Repeated scene')
    for i, (key, name, power, detail) in enumerate(features):
        destination=''
        if key in fields:
            frame,hz,landing,label=fields[key][4:]
            base,_,pin=landing.partition('#')
            simple = re.fullmatch(r'[A-Za-z0-9_-]*',pin)
            duel = base=='Wardens.html' and re.fullmatch(r'fight/(?:[0-9]|[1-6][0-9]|7[01])/[0-2]',pin)
            if not 0<frame<360 or hz not in (30,60) or not (simple or duel):
                raise ValueError('Invalid chapter '+key)
            jump=asset(base)+('#'+pin if pin else '')
            destination=f' data-jump="{escape(jump)}" data-link="{escape(label)}"'
            file=asset('Shore-'+key+'-130.mp4')
            cues[key]=(frame+.1)/hz
        else:
            file=asset(f'CrewMedia/{key}.mp4' if key in PILOTS else f'ClassesMedia/{key}.mp4')
            jump=asset('Crew.html') if key in PILOTS else asset('Classes.html')+'#play/'+key
            label='Browse the operator gallery' if key in PILOTS else 'Open this action in the class planner'
        if not i:
            first=file
            intro=dict(SCENE=escape(name+' / '+power),DETAIL=escape(detail),LANDING=escape(jump),ACTION=escape(label))
        shortcut = SHORTCUTS.get(key)
        aria = f' aria-keyshortcuts="{shortcut}"' if shortcut else ''
        hint = f'<span>{shortcut}</span>' if shortcut else ''
        buttons.append(f'<button type="button" data-take="{key}" data-at="{cues[key]:.5f}" '
                       f'data-file="{file}" data-label="{escape(name+" / "+power)}" '
                       f'data-detail="{escape(detail)}" aria-pressed="{str(i == 0).lower()}"'
                       f'{destination}{aria}>{hint}{escape(name)}</button>')
    screens = []
    for key, caption in GALLERY:
        image = asset(key+'.png')
        label = escape(caption)
        screens.append(f'<a href="{image}" data-still><img loading="lazy" src="{image}" '
                       f'alt="{label}"><span>{label}</span></a>')
    chart=''
    if status=='Release changelog' or (root/'Rounds/FrameTable.json').is_file():
        import FrameTable
        data=FrameTable.published()
        if data['sourceSha256']['UnrealEditor-Flux.dll']!=json.loads((root/'Rounds/FarShoreFrames.json').read_text('utf-8'))['editorSha256']:
            raise ValueError('Mismatched editor for release recordings and render timing')
        chart=FrameTable.panel(data)
    values = dict(BOOK=book, TOOLS=tools, PERFORMANCE=chart, STATUS=escape(status), STAMP=escape(stamp),
                  VERIFY=verify, FIRST=first, CURRENT=str(doc), CLIPS='\n'.join(buttons),
                  SCREENS='\n'.join(screens),**intro)
    page = re.sub(r'%%([A-Z]+)%%', lambda m: values[m[1]], TEMPLATE.read_text(encoding='utf-8'))
    page = with_classes(page,root,tools)
    if re.search(r'(?i)(?:[a-z]:[/\\]|file:/{2}|(?:saved|releases|users)[/\\])', page):
        raise ValueError('Nonportable path in release notes')
    return page, tuple(sorted(extras))


def build(root, out, windows=False):
    """Build Previews/FarShore.html or the Windows bundle's Release Notes.html."""
    root, out = Path(root), Path(out)
    page, extras = render(root, windows)
    out.parent.mkdir(parents=True, exist_ok=True)
    if windows:
        target = out.parent/'Handbook'/'Highlights'
        if not target.resolve().is_relative_to(out.parent.resolve()):
            raise ValueError('Highlight directory escapes bundle')
        target.mkdir(parents=True, exist_ok=True)
        for name in extras:
            shutil.copyfile(root/'Previews'/name, target/name)
    out.write_bytes(page.encode('utf-8'))
    return out


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('out', type=Path, nargs='?', help='Output HTML path')
    cli.add_argument('--windows', action='store_true', help='Use Handbook/ and copy the highlights')
    args = cli.parse_args()
    if args.windows and not args.out:
        cli.error('Provide the Windows Release Notes.html output path')
    print(build(ROOT, args.out or ROOT/'Previews/FarShore.html', args.windows))
