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
PLANNERS=['Arsenal','Crew','Spellbook','Atlas','Workshop','Partners']
HINTS=["Fire until your magazine runs low, then refill it with Quickdraw and unload the faster burst into a weak point.","Raise a barrier when you’re hurt. Stay mobile while Sanctuary restores your health.","Pull a group into one spot, then send Fireball into the center before the stun ends.","Close the distance, ignite the group and keep your incendiary rounds moving between targets.","Use Phase Step to reload and mark enemies. Turn back toward the closest mark and take the opening.","Release your drones before stepping out of cover. Keep enemies in range while the swarm fires.","Face a volley of bolts. Aegis Net intercepts the incoming fire and shoots back.","Hold a group in the gravity well. Pick off its strongest member while the others are trapped.","Lift off near a crowd. Aim your landing to stun nearby enemies and give yourself space.","Stay close to the kite as it pulses to restore shield and mana. Cast between pulses.","Activate Star Loom, then tag several enemies with gunfire. Keep them in sight until the strikes arrive.","Catch incoming bolts in the bell. Its stored energy releases in a wave.","Move and shoot for four seconds, then replay those attacks while you change position.","Throw the saw at a tight cluster. It jumps between enemies and returns toward you.","Time the guard as a bolt reaches you. A parry strengthens the slash that follows.","Lay a link across a narrow passage. Cross it once to earn a bonus as the lane pulses."]
HINTS.extend(["Throw the cutter down a lane. Shoot while it spins, then step sideways to change its return path.","Mark a pack with the moving mortar. Slow the group to keep it in the rings, then shoot a primed target."])
HINTS.extend(["Send Foxfire toward a dangerous group. Let it draw fire, then trigger the burst or call it home.","Fire in time with Peal. Use a steady weapon to build the chord before the finale.","Set Sunprint over a cluster, then cast a spell to power the next rays.","Keep moving while Ramjet is active. Turn toward the next group before each wave."])
CONTROLS=[["At the title",[["Choose an operator","LS / LB / RB","← • →"],["Rotate the model","Right stick","A • D"],["Deploy or resume","A","Space"],["Practice in Proofroom","X","T"],["Warden Gauntlet","Y","G"],["Field guide","↓","L"],["Control Room","View","O"]]],["In a fight",[["Move and look","Both sticks","WASD • Mouse"],["Sprint","Hold L3","Hold Shift"],["Jump","A","Space"],["Evade","B","Left Ctrl"],["Aim","LT","Right click"],["Fire","RT","Left click"],["Reload","X","R"],["Cycle weapons","Y","Q"]]],["Abilities",[["Heal","LB","E"],["Nova","RB","F"],["Spell 1","LT + LB","1"],["Spell 2","LT + RB","2"],["Operator power","↓","Z"],["Spellbook","LT + ↑","G"]]],["Between fights",[["Skills","↑","K"],["Crew","←","J"],["Map","→","M"],["Armory","Menu","Tab"],["Control Room","View","O"],["Return to title from Armory","View","Backspace"]]]]
CONTROLS[0][1].insert(0,["Select mode, then slot","D-pad + A","Arrows + Enter"])
CONTROLS[0][1].extend([["Invert Y","R3 click","I"],["Save and exit","B then A","Esc then Enter"]])
CONTROLS[1][1].insert(5,["Zoom while aimed","L3 click","T / Wheel"])
CONTROLS[3][1].extend([["Calibrate in Controller Lab","L3 click","C"],["Resume after pad loss","Release A, tap A","Enter"]])
CONTROLS[3][1].extend([["Build room from Skills","LT","U"],["Pets from Skills","RT","P"],["Compare pet pairs from Pets","L3 click","T"],["Route Atlas at contract","Menu","M"],["Trip finder from Atlas","RT","H"],["Warden crests from Atlas","R3 click","T"]])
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
    for k in PLANNERS:body=body.replace('Previews/'+k+'.html',k+'.html')
    return body.strip()+'\n'
def identifier(label):
    return re.sub('[^a-z0-9 -]','',label.strip().lower()).replace(' ','-')
def articles(folder,rel):
    md=MarkdownIt('commonmark',{'html':False,'linkify':False}).enable('table')
    guides=[]
    index={item[1] for item in INSTRUCTIONS}
    files=set()
    anchors=set()
    hops=set()
    for group,name,title in INSTRUCTIONS:
        raw=player(name,read(folder/(name+'.md')))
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
            elif Path(key).stem in PLANNERS and key.endswith('.html'):
                files.add(Path(key).name)
                e['href']=rel+Path(key).name
            elif key.startswith('https://learn.microsoft.com/'):
                e['rel']='noreferrer'
                e.append(' ↗')
            else:raise ValueError((name,e['href']))
        if doc.find('img'):raise ValueError(('Use portable illustrations',name))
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
def build(root,output,package=False):
    rel='Handbook/' if package else 'Previews/'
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
    assert len(names)==len(powers)==len(HINTS)==OPERATORS
    hero=[dict(name=n.capitalize(),power=p,advice=s,frame=inline(photos/('Studio'+n+'.png'))) for n,p,s in zip(names,powers,HINTS)]
    render=HIGHLIGHTS+[
      ('Optics00Aim','Optical sights','Aim first. Click the left stick or press T to change power.'),
      ('MoonTrio','Spirit companions','Open Spirit Wolf to choose a form and a gift.'),
      ('MaelKrakenCharge','Kraken','Read the coils before the charge.'),
      ('BrassAirburst','Shrike airburst','Release the trigger over a group of enemies.'),
      ('ReserveChoice','Reserve training','Pick a second owned gun to train when your eligible collection is complete.'),
      ('HeirloomReward','Permanent loot','Read the rarity on the seal as the case opens.')
    ]
    gallery=[dict(frame=inline(photos/(name+'.png')),title=title,sub=sub) for name,title,sub in render]
    for guide in PLANNERS:assert (out.parent/tool(guide)).is_file(),guide
    data={'heroes':hero,'docs':docs,'gallery':gallery,'controls':CONTROLS,'keepRules':chapter_rules(root)}
    src=read(HERE/'PlayerBook.html.in')
    for tag,val in {'ICON':inline(showcase/'Pennant.ico'),'BRAND':inline(showcase/'Brand.png'),
            'COVER':inline(showcase/'BannerClean.png'),'TOOLS':rel,'GALLERY':str(len(gallery)),'VERSION':VERSION,'OPERATORS':str(OPERATORS),'WEAPONS':str(WEAPONS),
            'DATA':json.dumps(data,ensure_ascii=False,separators=(',',':')).replace('<',r'\u003c')}.items():
        tok='%%'+tag+'%%'
        assert tok in src
        src=src.replace(tok,val)
    assert '%%' not in src
    out.write_text(src,encoding='utf8')
    print(len(docs),'guides',sum(len(p['parts']) for p in docs),'sections',len(hero),'operators',len(gallery),'images',out.stat().st_size,'bytes')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--project',type=Path,default=ROOT)
    p.add_argument('--windows',type=Path)
    opt=p.parse_args()
    build(opt.project,(opt.windows or opt.project)/'Start Here.html',bool(opt.windows))

