"""Build the self-contained Fluxfall player reader. Run from the project root with Python 3.10+, markdown-it-py and beautifulsoup4."""
from pathlib import Path
from base64 import b64encode
import re, argparse, json
from urllib.parse import unquote
from markdown_it import MarkdownIt
from bs4 import BeautifulSoup
from Editions import OPERATORS, WEAPONS, VERSION, PAGES, HIGHLIGHTS
HERE=Path(__file__).resolve().parent
ROOT=HERE.parent
INSTRUCTIONS=[
 ('Start','README','First deployment'),('Start','Fieldbook','Field manual'),('Start','Launch','Your first Campaign sector'),('Start','Studio','Motion and clarity'),
 ('Operator','Skills','Skills and weapon mastery'),('Operator','Paths','Advanced operator paths'),('Operator','Lens','Specialization techniques'),
 ('Operator','Starfall','Lyra and Beryl'),('Operator','Afterimage','Echo and Ferris'),('Operator','Solarium','Kora and Vale'),
 ('Loadout','Arcanum','Spells and catalysts'),('Loadout','Pathfinder','Companions and sigils'),('Loadout','Heirloom','Training and honors'),
 ('Loadout','Relics','Boss relics'),('Loadout','Prismforge','Sights and couplers'),('Loadout','Rootwake','Relic grafts'),
 ('Weapons','Ironwork','Quickdraw wheel'),('Weapons','Glassworks','Paired guns and staves'),('Weapons','Lodestar','Elemental weapons'),
 ('Weapons','Crosswind','Drill rewards and airbursts'),('Field','Orders','Field orders'),('Field','Galleria','Indoor strongboxes'),
 ('Field','Whitecap','Ice lanes and surveys'),('Field','Breakwater','Trains and field studies'),('Field','Headwater','Waterworks and the Vault')
]
INSTRUCTIONS[2:2]=[PAGES[-1]]
INSTRUCTIONS.extend(PAGES[:-1])
UTILITIES=('FirstSector','Bearings','Checkpoint')
PLANNERS=['Arsenal','Crew','Spellbook','Atlas','Workshop','Partners','Gunsmith','Classes','Contacts','Armorer','EdgeArts','Wardens','LifelineBriefing','ShoreChart']
HINTS=["Fire until your magazine runs low, then refill it with Quickdraw and unload the faster burst into a weak point.","Raise a barrier when you’re hurt. Stay mobile while Sanctuary restores your health.","Pull a group into one spot, then send Fireball into the center before the stun ends.","Close the distance, ignite the group and keep your incendiary rounds moving between targets.","Use Phase Step to reload and mark enemies. Turn back toward the closest mark and take the opening.","Release your drones before stepping out of cover. Keep enemies in range while the swarm fires.","Face a volley of bolts. Aegis Net intercepts the incoming fire and shoots back.","Hold a group in the gravity well. Pick off its strongest member while the others are trapped.","Lift off near a crowd. Aim your landing to stun nearby enemies and give yourself space.","Stay close to the kite as it pulses to restore shield and mana. Cast between pulses.","Activate Star Loom, then tag several enemies with gunfire. Keep them in sight until the strikes arrive.","Catch incoming bolts in the bell. Its stored energy releases in a wave.","Move and shoot for four seconds, then replay those attacks while you change position.","Throw the saw at a tight cluster. It jumps between enemies and returns toward you.","Time the guard as a bolt reaches you. A parry strengthens the slash that follows.","Lay a link across a narrow passage. Cross it once to earn a bonus as the lane pulses."]
HINTS.extend(["Throw the cutter down a lane. Shoot while it spins, then step sideways to change its return path.","Mark a pack with the moving mortar. Slow the group to keep it in the rings, then shoot a primed target."])
HINTS.extend(["Send Foxfire toward a dangerous group. Let it draw fire, then trigger the burst or call it home.","Fire in time with Peal. Use a steady weapon to build the chord before the finale.","Set Sunprint over a cluster, then cast a spell to power the next rays.","Keep moving while Ramjet is active. Turn toward the next group before each wave."])
CONTROLS = [
    ["At the title", [
        ["Select mode, then slot", "D-pad + A", "Arrows + Enter"],
        ["Practice Range at mode select", "X", "T"],
        ["Practice a saved slot", "Y", "R"],
        ["Field Guide at mode select", "L3", "L"],
        ["Control Room", "View", "O"],
        ["Invert Y", "R3 click", "I"],
        ["Save and exit at mode select", "B then A", "Esc then Enter"],
        ["Return from slots to modes", "B", "Esc"],
        ["Review deletion on an occupied slot", "X", "Delete"],
        ["Keep the slot at confirmation", "A", "Enter"],
    ]],
    ["Practice Range", [
        ["Range desk from firing line", "Release LT, tap →", "M"],
        ["Exit at range desk", "View", "Backspace"],
        ["Class Lab at range desk", "Start", "C"],
        ["Choose a tree at Class Lab", "Y, select, then A", "R, select, then Enter"],
        ["Spell Garden at loan desk", "R3 click", "G"],
    ]],
    ["At operator selection", [
        ["Choose an operator", "LS / LB / RB", "← • →"],
        ["Rotate the model", "Right stick", "A • D"],
        ["Choose a class", "Start", "C"],
        ["Choose a pet", "L3 click", "P"],
        ["Field Guide", "D-pad down", "L"],
        ["Warden Gauntlet", "Y", "G"],
        ["Choose among 72 bosses from Gauntlet Skills", "B, X, then Y", "Esc, R, then C"],
        ["Boss family, form and lineup", "D-pad, LB / RB", "Arrows, Q / E"],
        ["Study a phase or open the film", "Y or R3", "C or H"],
        ["Start the selected duel", "A", "Enter"],
        ["Deploy or resume", "A or RT", "Space"],
        ["Back to slots or retry a save", "B", "Esc"],
    ]],
    ["Outlands", [
        ["Take or leave cover by a wall", "A", "Space or C"],
        ["Peek over cover", "LT or RT", "Aim or fire"],
        ["Vault over low cover", "Forward + A", "Forward + Space"],
        ["Roll from cover", "Release LT and RT, LS toward cover + B", "Direction + Ctrl"],
        ["Change shoulder", "LT + tap X", "Left Alt"],
        ["Change camera", "LT + hold X for 0.55 s", "F6"],
        ["Follow a district on the map", "Release LT, D-pad right, LS, A", "M, arrows, Enter"],
        ["Switch region and district views", "LB / RB", "Q / E"],
        ["Change shores on region map", "LT / RT", "Page Up / Down"],
        ["Cross to the other reach on the region map", "L3 then A", "G then Enter"],
        ["Train Dockcraft on either map", "View", "H"],
        ["Change camera on the map", "R3", "F6"],
        ["Request fast travel on region map", "X", "R"],
        ["Collect freight on district map", "Select D, press X", "Select D, press R"],
        ["Use a crossing under its arch", "A", "Space / Enter"],
    ]],
    ["Lifeline", [
        ["Ping for everyone and clear personal orders", "LT + tap View", "Tap Y"],
        ["Call the squad radio on the ground", "LT + hold View", "Hold Y"],
        ["Select a teammate or the whole squad", "RB or D-pad up / down", "Up / down"],
        ["Choose an order", "Right stick or D-pad left / right", "Mouse or 1–6"],
        ["Issue a command", "Release View or press A", "Release Y or press Enter"],
        ["Switch between rescue and depot on the map", "X", "C"],
        ["Cancel command", "B", "Esc"],
        ["Open campaign chart", "Release LT, D-pad right, LB / RB", "M, Tab"],
        ["Browse one stage or ten", "D-pad left / right or up / down", "Left / right or up / down"],
        ["Return to current stage on chart", "A", "Enter"],
        ["Close both charts", "B twice", "Esc twice"],
        ["Swap shoulders", "LT + tap X", "Left Alt"],
        ["Change camera", "LT + hold X", "F6"],
        ["Track the optional prism on the map", "Y", "T"],
    ]],
    ["In a fight", [
        ["Move and look", "Both sticks", "WASD • Mouse"],
        ["Sprint", "Hold L3", "Hold Shift"],
        ["Jump", "A", "Space"],
        ["Evade", "B", "Ctrl"],
        ["Cast an equipped cape move", "Hold B for 0.21 s", "Hold Ctrl for 0.21 s"],
        ["Aim", "LT", "Right click"],
        ["Zoom while aimed", "L3 click", "T / Wheel"],
        ["Fire", "RT", "Left click"],
        ["Reload", "X", "R"],
        ["Cycle weapons", "Y", "Q"],
    ]],
    ["Abilities", [
        ["Heal", "LB", "E"],
        ["Nova", "RB", "F"],
        ["Spell 1", "LT + LB", "1"],
        ["Spell 2", "LT + RB", "2"],
        ["Operator power", "↓", "Z"],
        ["Class signature", "LT + Y", "3"],
        ["Three class paths", "Release LT, hold Y + LB / X / RB", "4 / 5 / 6"],
        ["High Seas reply and finisher", "Hold Y, tap same button at 2/3 and 3/3", "Repeat 4, 5 or 6"],
        ["Melee (default)", "R3", "X"],
        ["Melee gear", "LT + ←", "B"],
        ["Gunsmith", "LT + →", "N"],
        ["Spellbook", "LT + ↑", "G"],
    ]],
    ["Between fights", [
        ["Skills", "↑", "K"],
        ["Crew", "←", "H or J"],
        ["Map", "→", "M"],
        ["Pin a climb on the map", "R3 click", "N"],
        ["Clear climb pin or cycle route", "L3 click", "T"],
        ["Route Atlas at contract", "Menu", "M"],
        ["Trip finder from Atlas", "RT", "H"],
        ["Warden crests from Atlas", "R3 click", "T"],
        ["Armory", "Menu", "Tab"],
        ["Return to title from Armory", "View", "Backspace"],
    ]],
    ["Settings and controller", [
        ["Control Room", "Release LT, then View", "O"],
        ["Audio & display in Control Room", "X", "R"],
        ["Minimap in Audio & display", "R3 click", "N"],
        ["Bold map in Audio & display", "L3 click", "H"],
        ["Calibrate in Controller Lab", "L3 click", "C"],
        ["Resume after pad loss", "Release A, tap A", "Enter"],
    ]],
    ["Builds and equipment", [
        ["Build room from Skills", "LT", "U"],
        ["Pets from Skills", "RT", "P"],
        ["Browse companions", "LB / RB", "Q / E"],
        ["Call the highlighted pet", "Y", "C"],
        ["Compare pet pairs from Pets", "L3 click", "T"],
        ["Classes in Skills", "Y", "C"],
        ["Armor from Crew", "L3", "O"],
        ["Armor shop from Armor", "RT", "G"],
        ["Full-body fitting from Armor", "R3 click", "I"],
        ["Inspect piece in Armor Shop", "R3 click", "Z"],
    ]],
    ["Spellbook", [
        ["Change school", "Flick LS", "Q / C"],
        ["Bind left or right", "LT / RT", "U / P"],
        ["Recast at MK 2", "Repeat spell", "Repeat 1 or 2"],
        ["Confirm spell refund", "A", "Enter"],
        ["Cancel spell refund", "B", "Esc"],
    ]],
    ["Class powers in the guide", [
        ["Change class", "LT / RT", "Q / E"],
        ["Select a power", "D-pad up / down", "Up / down"],
        ["Watch the selected power", "A", "Enter"],
        ["Watch the signature", "Select it, then A", "3"],
        ["Watch a path in the guide or tree", "Hold Y + LB / X / RB", "4 / 5 / 6"],
        ["Preview a skill in the tree", "L3 click", "J"],
        ["Preview its path", "R3 click", "P"],
        ["Compare a pinned skill in the tree", "Hold LT", "Hold Shift"],
    ]],
    ["In the game’s preview player", [
        ["Play or pause", "A", "Space"],
        ["Replay", "X", "R"],
        ["Find the recorded effect", "RB", "V"],
        ["Step through the clip", "D-pad left / right", "Left / right"],
        ["Cycle speed (1x, 0.5x, 0.25x)", "Menu", "K"],
        ["Seek and pause", "Right stick left / right", "Click or drag the timeline"],
        ["Step a single frame", "D-pad left / right at 0.25x", "Comma / period"],
        ["Close preview", "B", "Esc"],
    ]],
    ["In a class path or skill preview", [
        ["Open a path from a signature", "Hold Y + LB / X / RB", "4 / 5 / 6"],
        ["Compare 11 skills on a path", "D-pad up / down", "Up / down or wheel"],
        ["Compare forms", "LT / RT", "Q / E"],
        ["Watch the class signature", "View", "3"],
        ["Return to the path action", "R3 click", "P"],
        ["Return to the highlighted skill", "L3 click", "J"],
    ]],
]
def read(file):
    return file.read_text(encoding='utf-8-sig')
def player(page,body):
    # Preserve in-package navigation when players move the extracted folder.
    body=body.split('## Development')[0]
    body=re.sub(r'^- \*\*Behind the scenes\*\*.*$','',body,flags=re.M)
    body=re.sub(r' If you downloaded the source instead, see \[Building from source\]\([^)]+\)\.','',body)
    body=body.replace(' · [Building from source](#development)','')
    body=body.replace('[Open the offline gallery](Previews/Gallery.html)','[View the galleries](Start%20Here.html#gallery)')
    body=re.sub(r'\[Open the offline gallery\].*','See Skills.md for operator builds.',body)
    body=body.replace('Previews/Gallery.html','Start%20Here.html#gallery')
    body=body.replace('](Previews/FarShore.html)','](../Release%20Notes.html)')
    body=body.replace('](Previews/DeckDrill.html)','](Highlights/DeckDrill.html)')
    for k in (*PLANNERS,*UTILITIES):body=body.replace('Previews/'+k+'.html',k+'.html')
    return body.strip()+'\n'
def identifier(label):
    return re.sub('[^a-z0-9 -]','',label.strip().lower()).replace(' ','-')
def articles(folder,rel):
    from BundleSource import project_file
    md=MarkdownIt('commonmark',{'html':False,'linkify':False}).enable('table')
    guides=[]
    index={item[1] for item in INSTRUCTIONS}
    files=set()
    anchors=set()
    hops=set()
    for group,name,title in INSTRUCTIONS:
        raw=player(name,read(project_file(folder, name+'.md')))
        doc=BeautifulSoup(md.render(raw),'html.parser')
        for x in doc.find_all('h1'):x.decompose()
        parts=[]
        for h in doc.find_all(['h2','h3','h4']):
            t=h.get_text(' ',strip=True)
            tag=identifier(t)
            start=tag
            i=1
            while name+'/'+tag in anchors:
                tag=start+'-'+str(i)
                i+=1
            anchors.add(name+'/'+tag)
            h['id']='read-'+tag
            if h.name=='h2':parts.append([tag,t])
        for table in doc.find_all('table'):
            wrapper=doc.new_tag('div',attrs={'class':'scrolltable','tabindex':'0','role':'region','aria-label':'Scrollable table'})
            table.wrap(wrapper)
        for e in doc.find_all('a'):
            key,_,section=unquote(e['href']).partition('#')
            if (not key and section) or Path(key).stem in index and key==Path(key).name and key.endswith('.md'):
                chapter=Path(key).stem or name
                route=chapter+('/'+section if section else '')
                e['href']='#read/'+route
                if section:hops.add(route)
            elif key=='Previews/'+name+'.md' and not section:
                # Source galleries are larger than the portable reader.
                e['href']='#gallery'
                e.string='Browse the game gallery'
            elif key=='Start Here.html':e['href']='#'+(section or 'start')
            elif key=='../Release Notes.html' and not section:
                e['href']='Release%20Notes.html' if rel=='Handbook/' else 'Previews/FarShore.html'
            elif key=='Highlights/DeckDrill.html' and not section:
                e['href']=rel+(key if rel=='Handbook/' else 'DeckDrill.html')
            elif key in (item+'.html' for item in UTILITIES):
                e['href']=rel+key+('#'+section if section else '')
            elif Path(key).stem in PLANNERS and key.endswith('.html'):
                files.add(Path(key).name)
                e['href']=rel+Path(key).name+('#'+section if section else '')
            elif key.startswith('https://learn.microsoft.com/'):
                e['rel']='noreferrer'
                e.append(' ↗')
            else:raise ValueError((name,e['href']))
        for im in doc.find_all('img'):
            local=unquote(im.get('src',''))
            if local!='Previews/'+name+'.png' or not im.get('alt'):raise ValueError(('Unknown illustration',name,local))
            im['src']=inline(folder/local)
            im['loading']='lazy'
            im['decoding']='async'
            im['style']='display:block;width:100%;height:auto;margin:18px 0;border-radius:6px;'
        guides.append({'name':name,'group':group,'title':title,'parts':parts,'html':str(doc)})
    assert not hops-anchors,sorted(hops-anchors)
    assert files=={item+'.html' for item in PLANNERS},files
    return guides
def chapter_rules(root):
    base=root/'Source/Flux'
    rules=read(base/'StrongholdRules.h')
    assert 'Rooms=4, Gates=3, Length=Rooms*Gates' in rules
    wind=read(base/'PrizewindRules.h')
    first=re.search(r'P\.Wave>=(\d+)&&P\.Wave%Driftbound::Length==0',wind)
    rank=re.search(r'const int Rank=([^;]+);',wind)[1]
    levels=[(int(t),int(q)) for t,q in re.findall(r'Level>=(\d+)\?(\d+):',rank)]
    levels.append((1,int(rank.rsplit(':',1)[-1])))
    grades=read(base/'Progress.cpp').split('UFluxSave::GradeText(int32 Grade)',1)[1]
    names=re.findall(r'TEXT\("([^"]+)"\)',grades.split('Names[]=',1)[1].split('};',1)[0])
    assert first and len(names)==12 and len(levels)==6
    assert 'Rank+(Stamps>=2?1:0)' in wind and all(0<=q<len(names)-1 for t,q in levels)
    return dict(first=int(first[1]),tiers=[[t,names[q],names[q+1]] for t,q in levels])

def inline(f):
    media={'.jpg':'jpeg','.png':'png','.webp':'webp','.ico':'vnd.microsoft.icon'}[f.suffix]
    return 'data:image/'+media+';base64,'+b64encode(f.read_bytes()).decode()
def build(root,output,package=False,*,check=False):
    rel='Handbook/' if package else 'Previews/'
    notes='Release Notes.html' if package else 'Previews/FarShore.html'
    playbook='PvE/Playbook.html' if package else 'Previews/Expedition.html'
    jumps=rel+('Highlights/' if package else '')+'Skystep.html'
    drills=rel+('Highlights/' if package else '')+'DeckDrill.html'
    def tool(x):return rel+x+'.html'
    out=Path(output)
    photos=root/'Previews'
    showcase=root/'Art/Showcase'
    docs=articles(root,rel)
    # The introductory loot guide quotes the balance values directly. Check them
    # on both handbook builds so an expanded catalog cannot leave it out of date.
    guide=read(root/'Skills.md')
    assert f'other {WEAPONS - 2} guns' in guide and f'three of the {WEAPONS} weapons' in guide
    arsenal=read(root/'Source/Flux/AfterstormCatalog.inl')
    entries=re.findall(r'\{TEXT\("([^"]+)"\),\s*(\d+),[^\n]*?,\s*(\d+)\},',arsenal)
    assert len(entries)==32
    first={}
    for name,family,gate in entries:
        first.setdefault(family,(name,int(gate)))
    last=max(entries,key=lambda item:int(item[2]))
    assert len(first)==4 and all(re.search(re.escape(name)+r' at (?:operator level )?'+str(gate)+r'\b',guide)
                                 for name,gate in first.values())
    assert last[0]+' enters the pool at operator level '+last[2] in guide
    grades=read(root/'Source/Flux/Progress.cpp').split('UFluxSave::GradeText(int32 Grade)',1)[1]
    names=re.findall(r'TEXT\("([^"]+)"\)',grades.split('Names[]=',1)[1].split('};',1)[0])
    assert len(names)==12 and ', '.join(names[:-1])+' and '+names[-1] in guide
    crewfile=read(root/'Source/Flux/Hero.h')
    def row(tag):
        line=next(l for l in crewfile.splitlines() if 'TCHAR* '+tag+'(' in l)
        return re.findall(r'TEXT\("([^"]+)"\)',line)
    names,powers=row('Name'),row('Power')
    hints=list(HINTS)
    for line in (read(root/'Operators48.md')+'\n'+read(root/'Operators60.md')).splitlines():
        if not re.match(r'^\|\s*\d+\s*\|',line):continue
        tile,name,power,advice,options=[x.strip() for x in line.strip('|').split('|')]
        i=int(tile)-1
        assert i==len(hints) and names[i]==name.upper() and powers[i].lower()==power.lower(),(name,power)
        hints.append(advice+' Choose '+options+'.')
    assert len(names)==len(powers)==len(hints)==OPERATORS
    hero=[dict(name=n.capitalize(),power=p,advice=s,frame=inline(photos/('Studio'+n+'.png'))) for n,p,s in zip(names,powers,hints)]
    render=HIGHLIGHTS+[
      ('Optics00Aim','Optical sights','Aim first. Click the left stick or press T to change power.'),
      ('MoonTrio','Spirit companions','Open Spirit Wolf to choose a form and a gift.'),
      ('MaelKrakenCharge','Kraken','Read the coils before the charge.'),
      ('BrassAirburst','Shrike airburst','Release the trigger over a group of enemies.'),
      ('ReserveChoice','Reserve training','Pick a second owned gun to train when your eligible collection is complete.'),
      ('HeirloomReward','Permanent loot','Read the rarity on the seal as the case opens.')
    ]
    gallery=[dict(frame=inline(photos/(name+'.png')),title=title,sub=sub) for name,title,sub in render]
    assert (out.parent/notes).is_file(),notes
    for guide in PLANNERS:assert (out.parent/tool(guide)).is_file(),guide
    assert (out.parent/playbook).is_file(),playbook
    for item in UTILITIES:
        assert (out.parent/tool(item)).is_file(),item
    assert (out.parent/jumps).is_file(),jumps
    assert (out.parent/drills).is_file(),drills
    from FlightPairs import read as flight_pairs
    data={'flightPairs':flight_pairs(root),'heroes':hero,'docs':docs,'gallery':gallery,'controls':CONTROLS,'keepRules':chapter_rules(root)}
    src=read(HERE/'PlayerBook.html.in')
    for tag,val in {'ICON':inline(showcase/'Pennant.ico'),'BRAND':inline(showcase/'Brand.png'),
            'COVER':inline(showcase/'BannerClean.png'),'NOTES':notes.replace(' ','%20'),'TOOLS':rel,'PLAYBOOK':playbook,'JUMPS':jumps,'DRILLS':drills,'GALLERY':str(len(gallery)),'VERSION':VERSION,'OPERATORS':str(OPERATORS),'WEAPONS':str(WEAPONS),
            'DATA':json.dumps(data,ensure_ascii=False,separators=(',',':')).replace('<',r'\u003c')}.items():
        tok='%%'+tag+'%%'
        assert tok in src
        src=src.replace(tok,val)
    assert '%%' not in src
    if check:
        if out.read_text(encoding='utf8')!=src:
            raise ValueError('Outdated handbook. Run python -B Rounds/StartBook.py')
    else:
        out.write_text(src,encoding='utf8')
    print(len(docs),'guides',sum(len(p['parts']) for p in docs),'sections',len(hero),'operators',len(gallery),'images',out.stat().st_size,'bytes')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--project',type=Path,default=ROOT)
    p.add_argument('--windows',type=Path)
    p.add_argument('--check',action='store_true',help='Check the output against the sources without rewriting it')
    opt=p.parse_args()
    build(opt.project,(opt.windows or opt.project)/'Start Here.html',bool(opt.windows),check=opt.check)

