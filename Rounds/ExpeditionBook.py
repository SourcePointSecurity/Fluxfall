"""Build the offline PvE playbook after generating Previews/Classes.html and ClassesMedia.

python -B Rounds/ExpeditionBook.py [--out PATH] [--windows] [--check]
Uses Pillow to embed existing portraits and screenshots. No network or save access.
"""
import argparse
import base64
import hashlib
import json
import math
import re
import zlib
from io import BytesIO
from pathlib import Path

from PIL import Image
from OperatorPortraits import portrait, roster_art

ROOT = Path(__file__).resolve().parents[1]
TEMPLATE = Path(__file__).with_suffix('.html.in')

# Operator name, class and branch number select live game and class-planner data.
# Opening sequences use only the two bound spells and the operator power.
KITS = [
    dict(hero='Vega', role='Gunner', slot=0, style='Sustained fire',
         pet='Gasket', species='beetle', branch='Loader',
         spell=['Chain Lightning', 'Fireball'], finish='Iron Comet',
         headline='Keep the barrel hot',
         aim='Carry an automatic rifle. Fire until the magazine runs low, then pick a fresh pack.',
         play='Stun the front row. Quickdraw refills the gun and speeds up your shots. Aim Fireball at the ground between the survivors to call down the comet.',
         follow='Use Feed belt on a long burst. Build heat, close the gap and reload to vent the blast.',
         assist='Keep shooting as the beetle tops up your magazine. Hot reload adds another 18% of a magazine to its assist.'),
    dict(hero='Moss', role='Paladin', slot=2, style='Front line',
         pet='Faro', species='ram', branch='Stone wall',
         spell=['Undertide', 'Moon Gate'], finish='Moon Mirror',
         headline='Hold a narrow doorway',
         aim='Take a shotgun to a choke point with cover one step away. Leave a lane open for your retreat.',
         play='Cast Undertide into the doorway, raise Sanctuary to recover health, then call Moon Gate. Moon Mirror shields you and reflects up to three bolts. Shoot the same target to launch a Moon Gate blade.',
         follow='Save Vow of steel for the next volley. Guard as it lands and aim the returning smite at the front rank.',
         assist='Let the ram intercept a charge. Breakwater braces your shield and blocks up to two extra bolts.'),
    dict(hero='Lux', role='Arcanist', slot=1, style='Crowd control',
         pet='Nori', species='axolotl', branch='River song',
         spell=['Fireball', 'Ice Storm'], finish='Winter Crown',
         headline='Freeze the whole pack',
         aim='Approach a corner at an angle. Let the group round it before you commit your first spell.',
         play='Open with Fireball. Pull stragglers together with Singularity, then drop Ice Storm on the cluster. Winter Crown freezes a ring twice. Bosses resist the pull.',
         follow='Start Spell echo before the next pair. Alternate schools to regain mana, then use Choral vortex when the pack spreads out.',
         assist='Spend mana before the Mending wave arrives. Spring tide adds 12 mana and restores another 6% of maximum health.'),
    dict(hero='Nyx', role='Ranger', slot=0, style='Precision',
         pet='Cirrus', species='hawk', branch='Talon',
         spell=['Ice Storm', 'Sun Lens'], finish='Noon Lance',
         headline='Line up a piercing shot',
         aim='Choose a scoped rifle and a long sightline. Pick an escape route before looking down the scope.',
         play='Slow the approach with Ice Storm. Phase step along a clear flank to reload and mark enemies. Turn and cast Sun Lens through the line for a piercing lance. Hold aim and release to fire a beam.',
         follow='Cast Trail mark on an exposed target. Keep your distance and finish the marked enemy to pass the mark on.',
         assist='Shoot the target painted by the hawk. Keen eye adds eight percentage points to its damage mark and extends it by 1.5 seconds.'),
    dict(hero='Rill', role='Beastmaster', slot=2, style='Summons',
         pet='Tock', species='storm hare', branch='Lightning',
         spell=['Thornwake', 'Spirit Wolf'], finish='Starling',
         headline='Hunt behind a decoy',
         aim='Take a fast-handling gun. Find a clump of enemies on open ground and leave a clear path for the fox.',
         play='Plant Thornwake, send Foxfire across clear ground to draw attacks, then summon Spirit Wolf. Starling brings in a hawk for three shots. Trigger the fox again to burst near the pack.',
         follow='Use Pack order and follow your hunting partner with gunfire. Keep your field pet close when Glimmer pack makes its final leap.',
         assist='Give the hare a clean line to a group. Forked bolt chains to up to four targets. Your wolf spell and field pet can both be active.'),
    dict(hero='Neve', role='Bladesinger', slot=1, style='Close combat',
         pet='Rime', species='snow lynx', branch='Glacier',
         spell=['Ice Storm', 'Thornwake'], finish='Briar Choir',
         headline='Catch the rush on the return',
         aim='Take a sidearm and a cutlass. Find a group rushing through a gap and leave yourself room to sidestep.',
         play='Slow the front rank with Ice Storm. Throw Frost wheel through the gap, then plant Thornwake in their path. Move sideways as the saw returns. Briar Choir snares regular enemies entering the grove.',
         follow='Start Singing steel. Land a pistol shot, then a melee hit for a blade dance and 18 mana. Turn through the group during the four cuts of Ballroom lunge.',
         assist='Frost pounce briefly freezes regular enemies. Frost twins reaches one more target and keeps them chilled for an extra 1.5 seconds. Open with Ice Storm to get Evade back 1.2 seconds sooner.'),
    dict(hero='Amra', role='Firetail', slot=2, style='Fire lanes',
         pet='Brim', species='salamander', branch='Fire trail',
         spell=['Sun Lens', 'Fireball'], finish='Iron Comet',
         headline='Lead a pack into the flames',
         aim='Take an SMG to a passage. Let the enemies bunch up, with a clear lane to dodge across their approach.',
         play='Send Sun Lens through the pack. Mark the middle with Flashfall to draw the flares inward. Aim Fireball just ahead of the group so Iron Comet lands as they reach it.',
         follow='Cast Trailing sun, evade and score a gun critical to dive through the fire lane. Phoenix stride leaves a return point. Use it to get back to cover.',
         assist='Draw enemies along Cinder wake. Firewalk adds two pulses to the usual three and boosts power by 25%. Opening with Sun Lens also refills 12% of your magazine on the reply.'),
    dict(hero='Omar', role='Reefcaller', slot=0, style='Water & arc',
         pet='Fin', species='stingray', branch='Conduct',
         spell=['Chain Lightning', 'Undertide'], finish='Twin Tide',
         headline='Pull a shooter into the swell',
         aim='Bring a rifle. Pick a distant shooter with a clear path back to the pack. Stay in sight of the group so your partner can attack.',
         play='Stun the pack with Chain Lightning. Reel in the shooter with Brinehook and aim Undertide through the group. Twin Tide sweeps in from both sides.',
         follow='On the next engagement, start Dolphin pair while your partner is ready. Cast a spell before the pet assist to raise a double geyser. Use Dolphin escort to send a second hunter after stragglers.',
         assist='Keep targets within six metres of each other for Surf arc. Fin hits wet foes 20% harder. High tide extends the soak by 1.5 seconds. A Chain Lightning opener also gives back 9 mana on the reply.'),
    dict(hero='Doro', role='Railgunner', slot=0, style='Armor break',
         pet='Mica', species='pangolin', branch='Roll',
         spell=['Spirit Wolf', 'Chain Lightning'], finish='Bellstorm',
         headline='Drill through a plated line',
         aim='Take a marksman rifle. Stand to one side of a column so the nearest armored target lines up with the last row.',
         play='Send Spirit Wolf after the front rank. Aim Bore line through it so the drill erupts under the rear guard. Cast Chain Lightning while the wolf attacks. Bellstorm can arc to four targets.',
         follow='Start Coil driver and land a shot followed by a critical for a piercing arc and 22% of a magazine. Sweep the line with Cathode beam while the targets overlap.',
         assist='Shoot the armored enemy marked by Shale roll. Deep cut adds eight percentage points to the usual 20% mark against armor and extends it by 1.5 seconds. A Spirit Wolf opener also raises your shield to at least 9% of max HP.'),
    dict(hero='Ione', role='Apothecary', slot=1, style='Recovery',
         pet='Lux', species='moth', branch='Siphon',
         spell=['Sun Lens', 'Moon Gate'], finish='Moon Mirror',
         headline='Turn a volley into cover',
         aim='Bring an SMG and choose a spot beside hard cover. Leave room to step out for a shot and back into the spring.',
         play='Fire Sun Lens down the lane, then plant Blue mercy at your feet. Cast Moon Gate before the volley hits. Moon Mirror returns up to three bolts over 3.5 seconds. Stay in the spring through its last pulse.',
         follow='When hurt, start Healing mist, cast a spell and use Heal to scatter healing spores. Release LT before pressing LB. Salve mantle protects a small circle and heals you on its first hit.',
         assist='Lamp sip interrupts a regular attacker and restores 5% of max HP on a hit. Dusk sip adds another 3% and half a second of blindness. A Sun Lens opener also lets Lux intercept up to three bolts.'),
]

SHORE = {
    'Vega': ('Pogo', 'Prism claw'),
    'Moss': ('Skip', 'Scavenge'),
    'Lux': ('Rasp', 'Jawbreaker'),
    'Nyx': ('Chit', 'Clamps'),
    'Rill': ('Ora', 'Lumens'),
    'Neve': ('Nacre', 'Shell guard'),
    'Amra': ('Burr', 'Coal seam'),
    'Omar': ('Coil', 'Siphon'),
    'Doro': ('Flit', 'Skyline'),
    'Ione': ('Silt', 'Safe harbor'),
}

def read(path):
    return path.read_text(encoding='utf-8-sig')

def require(ok, message):
    if not ok:
        raise ValueError('Expedition playbook: ' + message)

def shore_partners(root, originals):
    planner = read(root / 'Previews/Partners.html')
    def field(name):
        return json.JSONDecoder().raw_decode(planner.split('const '+name+'=',1)[1].lstrip())[0]
    schools, pets = field('schools'), field('pets')
    cards = {p['name']:p for p in pets}
    shore = re.findall(r'^\| (\w+) · ([\w ]+) \| ([^|]+) \| ([^|]+) \| [^|]+ \|$',
                       read(root / 'ShorePets.md'), re.M)
    notes = {name:(kind, assist, bond) for name,kind,assist,bond in shore}
    require(len(pets) == len(cards) == 20 and len(schools) == 8 and len(notes) == len(shore) == 10
            and set(cards) == set(originals) | set(notes), 'update both partner guides and planner')
    require(set(SHORE) == {kit['hero'] for kit in KITS} and {p for p,_ in SHORE.values()} == set(notes),
            'each shore companion needs one matching build')
    result = {}
    for kit in KITS:
        name,branch = SHORE[kit['hero']]
        pet = cards[name]
        kind,assist,bond = notes[name]
        require(kind == pet['kind'].lower() and branch in pet['trees']
                and assist.startswith(pet['move']) and bond.startswith(pet['art'][0]),
                'stale partner card for '+name)
        affinity = pet['affinity']
        choice = next((school for school in kit['spell'] if schools.index(school) in affinity['choices']), None)
        require(choice and affinity['benefit'], 'no equipped spell matches '+name)
        line = ('Start the sequence with ' + choice + ' when the link is ready.'
                if choice == kit['spell'][0] else
                'For a separate link after this combo, wait for recovery and cast ' + choice + ' first.')
        result[kit['hero']] = dict(pet=name, species=kind, branch=branch, assist=assist+' '+bond,
                                    trigger=choice, link=line+' '+affinity['benefit']+' on the next assist.')
    return result

def screenshot(previews, stem):
    with Image.open(previews / (stem + '.png')) as source, BytesIO() as buf:
        # These are the five in-game scenes. Operators use the roster art.
        source.save(buf, 'WEBP', quality=82, method=1)
        return 'data:image/webp;base64,' + base64.b64encode(buf.getvalue()).decode('ascii')

def painter(root, planner):
    # Share the class planner's offline renderer, with no fetch() or local server.
    # Match both the embedded module and the checked-in compressed master.
    module = re.search(r"const payload='([A-Za-z0-9+/=]+)'", planner)
    require(module, 'missing class renderer')
    wasm = base64.b64decode(module[1], validate=True)
    master = (root/'Art'/'ClassesCinema.z').read_bytes()
    require(master[:8] == b'FLC96W1\0' and master[40:72] == hashlib.sha256(wasm).digest()
            and zlib.decompress(master[72:]) == wasm, 'rebuild the class planner and renderer together')
    code = read(root/'Art'/'ClassesRehearsal.js').split('// Mirror the small portion', 1)[0]
    require(code.count('%%WASM%%') == 1 and 'return {load,view}' in code, 'recheck class preview API')
    return code.replace('%%WASM%%', module[1])

def catalogue(root):
    previews = root / 'Previews'
    src = root / 'Source' / 'Flux'
    planner = read(previews / 'Classes.html')
    records = json.JSONDecoder().raw_decode(planner.split('const data=', 1)[1].lstrip())[0]
    roles, levels = records['roles'], records['levels']
    names = [role['name'] for role in roles]
    roster = read(src / 'VocationRules.h').split('FRole Roster[]={', 1)[1].split('};', 1)[0]
    roster = roster.replace('#include "VocationSeasRoster.inl"', read(src / 'VocationSeasRoster.inl'))
    require(len(roles) == len(set(names)) == 120 and names == re.findall(r'\{\s*"([^"]+)"', roster),
            'rebuild the Classes planner')
    studio = records['studio']
    require(studio['original'] == 23 and studio['hz'] == 18 and 0 < studio['cue'] < studio['frames'],
            'check class preview timeline')
    pages = read(src/'VocationPages.h')
    columns = int(re.search(r'Across=(\d+)', pages)[1])
    require(studio['sheets'] == re.findall(r'"([^"]+)"', pages.split('Names[]={',1)[1].split('};',1)[0])
            and columns * int(re.search(r'Down=(\d+)', pages)[1]) == studio['size']
            and len(studio['sheets'])*studio['size'] == len(roles), 'check class sheet layout')
    hero_src = read(src / 'Hero.h')
    def hero_table(key):
        return re.findall(r'TEXT\("([^"]+)"\)', hero_src.split('* '+key+'(int H)', 1)[1].split('};', 1)[0])
    roster, powers = hero_table('Name'), hero_table('Power')
    operators = dict(zip(roster, powers))
    require(len(operators) == len(roster) == len(powers) == 60, 'verify the current operator roster')
    portrait_files = roster_art(root, roster)
    spells, partners = read(root / 'Arcanum.md'), read(root / 'Partners.md')
    trees = {pet:(kind, paths.split(', ')) for pet,kind,paths in
             re.findall(r'^\| (\w+), ([\w ]+) \| [^|]+ \| ([^|]+) \|', partners, re.M)}
    linked = {pet:schools.split(' or ') for pet,schools in
              re.findall(r'^\| (\w+) \| ([\w ]+ or [\w ]+) \|', partners, re.M)}
    require(len(trees) == 10 and len(linked) == 5, 'check partner guide')
    alternates = shore_partners(root, trees)
    # The guide names both schools. Get the actual displayed bonus for their
    # reaction from the current game and reject an out-of-date guide.
    effects = read(src / 'Resonance.cpp').split('FRule Effects[]={', 1)[1].split('};', 1)[0]
    bonuses = dict(re.findall(r'\{TEXT\("([^"]+)"\),TEXT\("([^"]+)"\)', effects))
    pair_table = {}
    for a,b,name in re.findall(r'^\| ([A-Za-z ]+) \+ ([A-Za-z ]+) \| ([A-Za-z ]+) \|', spells, re.M):
        a = 'Chain Lightning' if a == 'Lightning' else a
        pair_table[frozenset((a,b))] = name
    require(len(pair_table) == 28 and set(pair_table.values()) == set(bonuses), 'check spell-pair guide against native rules')
    media = previews / 'ClassesMedia'
    cue_text = read(media / 'cues.js')
    cues = json.loads(cue_text[cue_text.index('{'):cue_text.rindex('}')+1])
    require(len(cues) == 989, 'expected the complete 989-clip cue catalogue')
    kits, icons = [], []
    require(len(KITS) == 10 and all(len({k[attr] for k in KITS}) == 10 for attr in ('hero','role','pet')),
            'expected ten distinct operators, classes and partners')
    for position, choice in enumerate(KITS):
        hero = choice['hero'].upper()
        require(hero in operators, 'unknown operator ' + hero)
        pet = choice['pet']
        require(pet in trees and trees[pet][0] == choice['species'] and choice['branch'] in trees[pet][1],
                'unknown partner or tree for '+hero)
        first, second = choice['spell']
        require(first != second and '| '+first+' |' in spells and
                '| '+second+' | **'+choice['finish']+'**' in spells, 'check spell order for ' + hero)
        reaction = pair_table[frozenset((first,second))]
        ident = names.index(choice['role'])
        live = ident >= studio['original']
        require(live == (position >= 5) == (roster.index(hero) >= 22) == (pet in linked),
                'check operator, partner and class grouping for '+hero)
        require(not live or first in linked[pet], 'check partner school for '+hero)
        role, lane = roles[ident], choice['slot']
        path = role['lanes'][lane]
        cast, other, again = path['cast'], path['forms'][0], path['echoes'][0]
        require(cast['id'] == ident*3 + lane, 'branch IDs changed')
        focus, alternate = [3*row + lane for row in records['manual']['roots'][:2]]
        ranks = levels[-1]['paths'][lane]
        def note(idx):
            return role['nodes'][idx]['name']+' · demo rank '+ranks[idx]
        clips = [
            dict(key=f'power{ident:02}', kind='Signature', title=role['power'], detail=role['summary'],
                 mark=role['highlight']['caption'], unlock='Equip '+role['name']+' to use this signature.'),
            dict(key=f'path{cast["id"]:02}', kind='Branch', title=cast['name'], detail=cast['guide'],
                 mark=note(focus), unlock='Learn '+role['nodes'][focus]['name']+' in row 1 of '+path['name']+'.'),
            dict(key=f'form{cast["id"]*2:03}', kind='Alternate', title=other['name'], detail=other['guide'],
                 mark=note(alternate), unlock='Learn '+role['nodes'][alternate]['name']+' in row 3. Set this form in the class tree with RT / C, then A / Enter.'),
            dict(key=f'echo{ident*15+lane:03}', kind='Follow-up', title=again['name'], detail=again['guide'],
                 mark=cast['name']+' · '+note(focus), unlock='Learn an apex and row 5 on this branch. Train '+again['name']+' in the extra rows. Pin it with RB / V if you know a later move. Repeat the branch input during the cast.'),
        ]
        for clip in clips:
            key = clip['key']
            if live:
                require(key not in cues, 'unexpected film key '+key)
                cue = (studio['cue'] + .1) / studio['hz']
            else:
                cue = cues[key]
                require(math.isfinite(cue) and cue > 0 and (media / (key+'.mp4')).stat().st_size > 0,
                        'missing clip or cue '+key)
            clip['live'] = live
            clip['cue'] = cue
        require(int(clips[0]['cue']*studio['hz']) == role['highlight']['frame'], 'stale signature caption for '+hero)
        crest = 'crest'+str(ident)
        icons.append(re.search(r'<symbol id="'+crest+r'"[^>]*>.*?</symbol>', planner, re.S)[0])
        page, cell = divmod(ident, studio['size'])
        row, column = divmod(cell, columns)
        kits.append(dict(**choice, clips=clips, power=operators[hero], lane=path['name'],
                         tile=f'{roster.index(hero)+1:02}', sheet=studio['sheets'][page],
                         position=f'row {row+1}, column {column+1}',
                         reaction=reaction, bonus=bonuses[reaction],
                         color=role['color'], first=role['nodes'][focus]['name'], crest=crest,
                         image=portrait(portrait_files[hero]), shore=alternates[choice['hero']]))
    return kits, ''.join(icons), studio, painter(root, planner)

def compose(root, windows=False):
    root = Path(root)
    kits, icons, studio, renderer = catalogue(root)
    version = re.search(r'^VERSION\s*=\s*"([^"]+)"', read(root/'Rounds'/'Editions.py'), re.M)[1]
    prefix = '../Handbook/' if windows else ''
    for kit in kits:
        for clip in kit['clips']:
            clip['ability'] = prefix + 'Classes.html#play/' + clip['key']
    scenes = [screenshot(root/'Previews', name) for name in
              ('FieldContract','Gate_1_0_Volley121','Marshal_1_1_Lens121','Warden1','ClassFirstSkill121')]
    data = json.dumps(dict(kits=kits, scenes=scenes, studio=studio), ensure_ascii=False, separators=(',',':')).replace('<',r'\u003c')
    return (read(TEMPLATE).replace('%%VERSION%%', version).replace('%%DIRECTORY%%', prefix)
            .replace('%%ICONS%%', icons).replace('%%DATA%%', data).replace('%%RENDERER%%', renderer))

def build(root, out, windows=False):
    """Write one movable playbook page. out is the full target HTML path."""
    target = Path(out)
    text = compose(root, windows)
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(text.encode('utf-8'))
    return target

if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--out', type=Path)
    cli.add_argument('--windows', action='store_true')
    cli.add_argument('--check', action='store_true')
    args = cli.parse_args()
    if args.windows and not args.out:
        cli.error('--windows needs --out pointing at Windows/PvE/Playbook.html')
    path = args.out or ROOT/'Previews'/'Expedition.html'
    if args.check:
        require(read(path) == compose(ROOT, args.windows), 'regenerate '+str(path))
    else:
        build(ROOT, path, args.windows)
    print(f'Expedition playbook OK | {path} | {path.stat().st_size:,} bytes')
