"""Build the illustrated Fluxfall 1.2.1 Highwater notes for source or Windows."""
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
MARKDOWN = "Fluxfall-1.2.1-Release-Notes.md"
TEMPLATE = Path(__file__).with_name("HighwaterNotes.html.in")

CLIPS = [('path09','Oathkeeper','Citadel reply','Y + LB / 4. Counter incoming fire and stun nearby attackers.'),
       ('path10','Beacon guard','Lantern march','Y + X / 5. Watch the companion pulse as the lanterns circle.'),
       ('path11','Sun hammer','Hammer of noon','Y + RB / 6. The last swing ignites the point you aimed at.'),
       ('echo045','Shield Psalm','Second press','Cast Oathkeeper again while active to brace and push nearby attackers away.'),
       ('power03','Paladin','Vow of steel','LT + Y / 3. Guard against an incoming hit, then aim the smite.'),
       ('pilot11','Beryl','Ward Bell','Catch incoming shots and send a shockwave back.'),
       ('pilot14','Kora','Sunsteel','Follow Kora into a close-range fight.'),
       ('pilot17','Cairn','Tremor','Watch the walking mortar move beside you and fire into the group.'),
       ('power09','Necromancer','Wake the fallen','Summon spectral gunners to fight alongside you.'),
       ('power11','Engineer','Field turret','Deploy a sentry to cover your line of fire.')]

GALLERY = [
    ('ClassFirstSkill','Paladin and three branching actions'),('ClassPathPlayer','Find the effect marker'),
    ('ClassEncore','Train the second press'),('ClassChooseForm','Change the action form'),
    ('WildDuetGasket','Watch Gasket fire'),('WildDuetCirrus','Follow Cirrus in combat'),
    ('SuitComplete','Fit a complete set'),('SuitRing','Inspect one finger'),('SuitTraining','Train an armor piece'),
    ('SuitRightBand','Read the ring’s training lights'),('SuitCapeLoupe','Check a cloak under the light'),
    ('BenchExpandedInspect','Inspect the assembled weapon'),('BenchSensor','Fit a sensor'),('BenchCoat','Preview a finish'),
    ('SalvageTarget','Choose a missing gun'),('SalvageGold','Claim a Silver request at Gold'),
    ('LegacyBeatSight','Time the Faultline follow-up'),('EdgeLocker','Pick a melee weapon'),('Species_04_Split','Brass Strider changes stance'),
    ('HuntPrismTell','Spot the raised shield'),('HuntWeevilTell','Read the mortar shutters'),
    ('HuntSentryTell','Dodge the Sentry’s beam'),('Captain1Tell','Break a Pyre signal'),('Heron','Face the Cinder Heron'),
    ('ImpactBolt','Locate incoming fire'),('ImpactShield','Spot a shield hit'),
    ('ImpactGuard','Time the Last Stand escape'),('ImpactDefeat','Read the final hit'),
    ('ScopeNorth','Find a route in combat'),('ScopeFixedEast','Face east with north up'),
    ('ScopeBoldEast','See larger enemy markers'),('CabinetComfort','Choose your map settings'),
    ('ScopeNotices','Track a pin in Compact mode'),
    ('SkystepMap','Pin a climb by reward'),('SkystepClimb','Take the high route'),
    ('SkyRangeLaunch','Find the first platform'),('SkyRangeClear','Shoot from each step'),('RehearsalJudgeStep','Dodge the Tide Judge'),
    ('Wildcoast0Peak','Cross the Lava Fields'),('Wildcoast2Peak','Flank on Palm Island'),
    ('Wildcoast4Peak','Work the stadium edges'),('TrainOperator','Practice with your operator'),
    ('WardensDesk','Practice any form in the Gauntlet'), ('GlassHarrier','Evade Twin rails at the Celestial Loom'),
    ('Corsair','Try the Corsair in Cluster'), ('AzureBaths','Time a splash in the Azure Baths'),
    ('ClassGallery','Compare the roster'), ('Operator','Choose an operator')]

SHORTCUTS = {'path09':'4', 'path10':'5', 'path11':'6', 'power03':'3'}
# Operator reels use the first marked frame, offset just inside the 18 fps frame.
PILOTS = {'pilot11':27.1/18, 'pilot14':43.1/18, 'pilot17':39.1/18}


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

    jump_files = ('Skystep.html','SkystepRun121.mp4','SkyRange121.mp4','SkyRangeLaunch121.png','SkystepApproach121.png')

    def asset(name):
        # Accept only the shared player media, planner entries and flat highlight
        # files. A link to a developer directory must fail before any file copy.
        shared = re.fullmatch(r'ClassesMedia/[A-Za-z0-9_-]+\.mp4|[A-Za-z0-9_-]+\.html', name)
        if name in jump_files:
            shared = None
            extras.add(name)
        elif not shared:
            if not (re.fullmatch(r'[A-Za-z0-9_-]+\.png', name)
                    or name in {f'Reel-{k}-121.mp4' for k in PILOTS}):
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
    for i, (key, name, power, detail) in enumerate(CLIPS):
        file = asset(f'Reel-{key}-121.mp4' if key in PILOTS else f'ClassesMedia/{key}.mp4')
        if not i:
            first = file
        shortcut = SHORTCUTS.get(key)
        aria = f' aria-keyshortcuts="{shortcut}"' if shortcut else ''
        hint = f'<span>{shortcut}</span>' if shortcut else ''
        buttons.append(f'<button type="button" data-take="{key}" data-at="{cues[key]:.5f}" '
                       f'data-file="{file}" data-label="{escape(name+" / "+power)}" '
                       f'data-detail="{escape(detail)}" aria-pressed="{str(i == 0).lower()}"'
                       f'{aria}>{hint}{escape(name)}</button>')
    screens = []
    for key, caption in GALLERY:
        image = asset(key+'121.png')
        label = escape(caption)
        screens.append(f'<a href="{image}" data-still><img loading="lazy" src="{image}" '
                       f'alt="{label}"><span>{label}</span></a>')
    values = dict(BOOK=book, TOOLS=tools, STATUS=escape(status), STAMP=escape(stamp),
                  VERIFY=verify, FIRST=first, CURRENT=str(doc), CLIPS='\n'.join(buttons),
                  SCREENS='\n'.join(screens))
    page = re.sub(r'%%([A-Z]+)%%', lambda m: values[m[1]], TEMPLATE.read_text(encoding='utf-8'))
    page = with_classes(page,root,tools)
    if re.search(r'(?i)(?:[a-z]:[/\\]|file:/{2}|(?:saved|releases|users)[/\\])', page):
        raise ValueError('Nonportable path in release notes')
    return page, tuple(sorted(extras))


def build(root, out, windows=False):
    """Build Previews/Highwater.html or the Windows bundle's Release Notes.html."""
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
    out.write_text(page, encoding='utf-8')
    return out


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('out', type=Path, nargs='?', help='Output HTML path')
    cli.add_argument('--windows', action='store_true', help='Use Handbook/ and copy the highlights')
    args = cli.parse_args()
    if args.windows and not args.out:
        cli.error('Provide the Windows Release Notes.html output path')
    print(build(ROOT, args.out or ROOT/'Previews/Highwater.html', args.windows))
