"""Build the offline Field partners planner. Companion clips are optional. Python 3.9+, standard library."""
import base64
import hashlib
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCES = ('PetLaw.h', 'PetTraits.h', 'PetLaurel.h', 'PetTeam.cpp', 'PetDeskView.cpp',
           'PetBond.h', 'BondArts.h', 'PetArts.inl', 'PetTraining.h', 'PetTraining.inl', 'PartnerRules.h', 'SpellProgress.cpp')
DEST = ROOT / 'Previews' / 'Partners.html'


def read(name):
    return (ROOT / 'Source/Flux' / name).read_text(encoding='utf-8-sig')


def block(text, start, end='};'):
    return text.split(start, 1)[1].split(end, 1)[0]


def quoted(text):
    return re.findall(r'"([^"]+)"', text)


def values(text):
    return [float(t) for t in re.findall(r'[\d.]+', text)]


def rows(text):
    return [list(map(int, values(t))) for t in re.findall(r'\{([^{}]+)\}', text)]


def parse():
    law, traits, laurel, team, view, bond, arts, action, training, combat, mechanics, spellbook = map(read, SOURCES)
    assert 'Window=5.f,Recovery=12.f' in training and 'Training.Take(I)' in combat
    techniques = [quoted(line) for line in block(training, 'FRule List[]={').splitlines() if 'FGain{}' in line]
    assert len(techniques) == 60 and all(len(item) == 3 for item in techniques)
    assert 'MaxBond=12' in law and '8*N*(N+5)' in law
    assert 'Rows=5' in law and 'Trees=3' in law
    goals = list(map(int, values(block(laurel, 'int Goals[5]={'))))
    sides = rows(block(laurel, 'int Side[][3]='))
    layout = [int(i) for i in re.findall(r'-?\d+', block(laurel, 'int Layout[]={'))]
    assert goals == [1, 8, 20, 48, 100] and layout == [0, 0, -1, -1, 3, 4]
    ids = [name.split('=')[0].strip() for name in block(law, 'Alone=0,', '};').split(',')]
    cards = [quoted(line) for line in block(traits, 'FCard Cards[]={').splitlines() if '"' in line]
    skills = re.findall(r'\{"([^"]+)",EWhen::(\w+),EStat::(\w+),([\d.]+)f?\}', block(traits, 'FTalent Talents[]={'))
    gifts = re.findall(r'\{"([^"]+)","[^"]+",EGiftEffect::(\w+),([\d.]+)f?\}', block(laurel, 'FGift Pairs[]={'))
    calls = [values(s) for s in re.findall(r'\{([^{}]+)\}', block(traits, 'FAbility Calls[]={'))]
    bases = dict(re.findall(r'case (\w+):(.+?)break;', block(traits, 'switch(Id){', 'default:')))
    conditions = dict(re.findall(r'case W::(\w+):return TEXT\("([^"]+)"\)', view))
    conditions['Always'] = 'Every assist'
    tests = dict(re.findall(r'case EWhen::(\w+):return ([^;]+);', traits))
    assert len(cards) == len(ids) == len(calls) == len(bases) == len(sides) == 20
    assert len(skills) == 300 and len(gifts) == 60 and conditions.keys() == tests.keys()
    assert all(re.fullmatch(r'[A-Za-z0-9.<> =]+', expr) for expr in tests.values())
    assert 'Secondary?.65f:1.f' in team and 'Boss?.019f:.55f' in team
    assert '3.2f+Trigger.Read(S::Duration)' in team and 'Echo)>0?.62f' in team
    assert 'Window=5.f,Recovery=10.f' in bond
    assert 'Unlock=2,Quick=8,Capacity=4' in arts and 'Bond>=Quick?15.:17.' in arts
    assert 'Gift(1)?.1125f:.09f' in arts and 'Gift(1)?.45f:.36f' in arts and 'case Tock:return .19f' in arts and 'case Fin:return .155f' in arts and 'Target.Wet?1.2f' in mechanics
    assert 'Gift(0)?3.5f:2.5f' in action and 'Gift(0)?.18f:.12f' in action
    moves = [quoted(line) for line in block(arts, 'FCard Catalog[]={').splitlines() if '"' in line]
    assert len(moves) == 20 and all(len(move) == 5 for move in moves)
    responses = dict(re.findall(r'case (\w+):(.+?)break;', block(bond, 'switch(Id){', 'default:')))
    def labels(signature):
        return dict(re.findall(r'case (\w+): return "([^"]+)";', block(bond, signature, 'default:')))
    names = quoted(block(spellbook, 'const TCHAR* Names[]={'))
    assert len(names) == len(set(names)) == 8
    pairs = re.findall(r'\{(\d+),(\d+),EStat::(\w+),([\d.]+)f,"([^"]+)"\}', block(bond, 'FMatch Affinities[]={'))
    first = ids.index('Rime')
    assert len(pairs) == len(ids)-first
    assert 'Newcomer(Id)&&(School==Match(Id).First||School==Match(Id).Second)' in bond
    links = labels('Reply(int Id)')
    hints = labels('ReplyHelp(int Id)')
    pets, portraits = [], []
    for i, card in enumerate(cards):
        name, kind, move, about, *trees = card
        assert name == ids[i] and len(trees) == len(sides[i]) == len(calls[i]) == 3
        base = {k: float(v) for k, v in re.findall(r'A.Add\(EStat::(\w+),([\d.]+)f?\)', bases[name])}
        assert len(base) == bases[name].count('A.Add')
        pet_skills = [[label, when, effect, float(value)] for label, when, effect, value in skills[i*15:i*15+15]]
        perks = [[label, effect, float(step)] for label, effect, step in gifts[i*3:i*3+3]]
        effects = {k: float(v) for k, v in re.findall(r'A.Add\(EStat::(\w+),([\d.]+)f?\)', responses[name])}
        assert len(effects) == responses[name].count('A.Add') == 2
        affinity = None
        if i >= first:
            a, b, stat, value, detail = pairs[i-first]
            assert 0 <= int(a) < int(b) < len(names)
            affinity = dict(choices=[int(a), int(b)], stat=stat, value=float(value), benefit=detail)
        pets.append(dict(name=name, kind=kind, move=move, about=about, trees=trees, call=calls[i], affinity=affinity,
                         art=moves[i], link=links[name], hint=hints[name], effects=effects,
                         techniques=techniques[i*3:i*3+3],
                         base=base, skills=pet_skills, perks=perks, side=sides[i]))
        raw = (ROOT / 'Content/Portraits' / f'Pet{i+1}.png').read_bytes()
        assert raw.startswith(b'\x89PNG\r\n\x1a\n')
        portraits.append('data:image/png;base64,' + base64.b64encode(raw).decode('ascii'))
    # Only the simple conditions in FSignal::Check are translated to JavaScript.
    predicates = []
    for key, expr in tests.items():
        expr = re.sub(r'(?<=\d)f\b', '', expr)
        expr = re.sub(r'\b([A-Z]\w*)\b', r's.\1', expr)
        predicates.append(f"  case '{key}':return {expr};")
    hashes = {k: hashlib.sha256(read(k).encode()).hexdigest() for k in SOURCES}
    return dict(MEDIA=(ROOT / 'Art' / 'PartnerMedia.js').read_text(encoding='utf-8'), SCHOOLS=json.dumps(names), PETS=json.dumps(pets), CONDITIONS=json.dumps(conditions), GOALS=json.dumps(goals),
                LAYOUT=json.dumps(layout), TESTS='\n'.join(predicates), HASHES=json.dumps(hashes),
                IMAGES=json.dumps(portraits, separators=(',', ':')))


def render():
    if not __debug__:
        raise RuntimeError('Run without -O to validate the gameplay tables.')
    output = PAGE
    for key, value in parse().items():
        marker = '__' + key + '__'
        assert output.count(marker) == 1 and '</script' not in value.lower(), marker
        output = output.replace(marker, value)
    return output.encode('utf-8')


PAGE = r'''<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; img-src data:; media-src 'self' file:">
<title>Fluxfall · Field partners</title>
<style>
:root{color-scheme:dark;--accent:#ffd388;--mint:#83efda;--muted:#b1c5d6;--dim:#8da8bc;--ink:#081018;--line:#2c4052;--panel:#101d29;--pad:clamp(12px,1.18vw,20px);--tint:color-mix(in srgb,var(--accent) 10%,#0b1922)}
*{box-sizing:border-box}
body{margin:auto;padding:16px 1.7vw;max-width:1660px;min-height:100vh;font:clamp(14px,1vw,17px)/1.35 "Segoe UI",Arial,sans-serif;color:#f1f7fc;background:radial-gradient(ellipse at 25% 15%,#102b38,transparent 60%) no-repeat,#060d14}
h1,h2,h3,p,dl,dd{margin:0}
h1,h2,h3,.name{font-family:"Arial Narrow","Segoe UI",sans-serif;letter-spacing:-.025em;line-height:1.12}
h1{font-size:1.65em}h2{font-size:1.33em}h3{font-size:1.05em}
button,input,select{font:inherit;color:inherit;accent-color:var(--accent)}
button,input[type=number],select{background:#142433;border:1px solid #3a5266;border-radius:6px;padding:.45em .68em}
button,select,input[type=range],summary{cursor:pointer;touch-action:manipulation}
button:not(:disabled):hover,summary:hover{background:#20394c;border-color:var(--accent)}
button:disabled{cursor:default;opacity:.5}
:focus-visible{outline:3px solid #ffdd8c;outline-offset:3px;z-index:2;position:relative}
[hidden]{display:none!important}
button.primary,button.primary:hover,button.active,button.active:hover{background:var(--accent);color:var(--ink);border-color:var(--accent);font-weight:700}
button.primary:not(:disabled):hover{filter:brightness(1.12)}
input[type=range]{min-width:0;width:100%;margin:0;height:25px}
input[type=number]{width:5em;min-width:0;padding:.31em .4em}
.row,.bar,.tools,.actions,header{display:flex;align-items:center;gap:9px;flex-wrap:wrap}
header,.bar,.tools{justify-content:space-between}
small,.eyebrow,dt{font-size:.79em;text-transform:uppercase;font-weight:700;letter-spacing:.087em;color:var(--muted)}
.mark{width:27px;height:27px;background:var(--mint);clip-path:polygon(24% 0,100% 0,83% 24%,40% 24%,34% 39%,72% 39%,56% 63%,26% 63%,14% 100%,0 100%)}
.brand{color:var(--mint);letter-spacing:.18em}
.accent,output{color:var(--accent);font-weight:700}
.muted,details p{color:var(--muted)}
.small{font-size:.91em}
nav{display:grid;grid-template-columns:repeat(5,minmax(0,1fr));gap:9px;margin:16px 0 12px}
nav button{padding:0 .65em 0 0;min-width:0;display:flex;align-items:center;gap:6%;text-align:left;position:relative;background:linear-gradient(105deg,#223848,#0d1926)}
nav img{width:35%;object-fit:contain;height:clamp(55px,4.8vw,82px);filter:drop-shadow(0 5px 4px #0007)}
nav b{display:block;font-size:1.12em}
nav small{display:block;font-size:.76em;letter-spacing:.05em;color:inherit}
nav button[aria-pressed=true]{background:var(--tint);border-color:var(--accent);color:var(--accent);box-shadow:inset 0 -3px var(--accent)}
.tools,.panel,details,.message{border:1px solid var(--line);border-radius:10px;background:#0e1b27;min-width:0}
.tools{padding:.65em var(--pad)}
#bondLine{display:grid;grid-template-columns:auto minmax(100px,14vw) 4.3em;gap:.7em;align-items:center}
#bondLine output{font-size:1.08em;white-space:nowrap}
.jump{display:none}
#delta{margin:.2em 0 .5em;color:var(--mint);font-size:.91em;font-weight:600}
#snapshot{border-top:1px solid var(--line);margin:.65em 0 0;padding-top:.6em;line-height:1.42}
#snapshot div+div{margin-top:.35em}
#snapshot b{color:var(--accent)}
#treeTitle,#move,#pairTitle,#labTitle{scroll-margin-top:55px}
main{display:grid;grid-template-columns:minmax(0,.91fr) minmax(0,2.05fr) minmax(0,1fr);gap:12px;margin-top:12px}
.panel{background:linear-gradient(155deg,#142635,#0d1925 55%);padding:var(--pad)}
.profile{display:flex;flex-direction:column}
.hero{position:relative;isolation:isolate;background:radial-gradient(ellipse at 70% 40%,var(--tint),transparent 65%),linear-gradient(120deg,#061420,#102a37);border-radius:9px 9px 0 0;margin:calc(-1 * var(--pad));margin-bottom:var(--pad);height:clamp(142px,13.5vw,230px);overflow:hidden}
.hero:before,.hero:after{content:"";position:absolute;right:4%;width:65%;top:49%;aspect-ratio:1;border:1px solid var(--accent);opacity:.29;border-radius:50%;transform:translateY(-50%);z-index:-1}
.hero:after{width:52%;right:10.5%;border-width:4px;opacity:.1}
#portrait{position:absolute;right:0;width:74%;height:100%;object-fit:contain;filter:drop-shadow(0 8px 13px #0008);z-index:-1}
.hero>div{position:absolute;bottom:0;width:100%;padding:var(--pad);background:linear-gradient(0deg,#06121ef0,transparent);text-shadow:0 2px 6px #041424}
.name{display:block;font-size:clamp(29px,2.7vw,45px);font-weight:900;text-transform:uppercase}
#about{margin:.4em 0 .75em}
#scenario{max-width:100%;width:100%;margin:.35em 0 .4em}
#stats{display:grid;grid-template-columns:1fr 1fr;gap:.65em;margin:.5em 0 .7em}
#stats>div{border-top:1px solid var(--line);padding-top:.45em}
#stats dd{font-size:1.25em;font-weight:700}
#benefit{color:var(--mint);font-weight:600;margin-bottom:.6em}
#conditions{margin-top:auto;width:100%;color:var(--accent)}
#linkToggle{display:flex;align-items:center;gap:.6em;padding:.47em .65em;background:var(--tint);border:1px solid var(--line);border-radius:6px;cursor:pointer}
#linkToggle input{flex:none;margin:0;width:18px;height:18px}
#linkToggle b{color:var(--accent);display:block}
#linkHint{display:block;font-size:.9em;color:var(--muted)}
#padGuide{position:fixed;z-index:7;bottom:12px;left:50%;transform:translateX(-50%);max-width:94vw;width:max-content;background:#0e2434fa;color:#f3faff;border:1px solid #71929e;border-radius:8px;padding:9px 16px;box-shadow:0 8px 22px #04111aaa;font-weight:700;text-align:center;font-size:.93rem;pointer-events:none}
.padOn :focus{outline:3px solid #ffdd8c;outline-offset:3px}
.padOn .cell:focus-within{border-color:var(--accent)}
.padOn body{padding-bottom:100px}
#schoolBlock{display:grid;gap:.4em;margin:.55em 0 .7em}
#school{min-width:0;width:100%}
#schoolRow{display:grid;grid-template-columns:minmax(0,1fr) auto;gap:.48em;align-items:center}
#schoolMatch{font-size:.89em;line-height:1.36;color:var(--muted)}
#schoolMatch[data-active="true"]{color:var(--mint)}
#cycleMatch{white-space:normal;padding:.52em .7em;color:var(--accent)}
#bondArts{margin-top:12px}
#artBody{display:grid;grid-template-columns:minmax(0,.9fr) minmax(0,2.05fr) minmax(0,1fr);gap:12px;align-items:start}
#artBody h2{color:var(--accent);margin:.25em 0}
#artBody p+p{margin-top:.55em}
#artResult{color:var(--mint);font-weight:600}
#artBranches{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:9px}
#artBranches>div{background:#091420;border-top:3px solid var(--line);padding:.76em .72em;min-height:7.8em}
#artBranches>.active{background:var(--tint);border-color:var(--accent)}
#artBranches span{color:var(--muted);display:block;margin:.24em 0 .6em;font-size:.88em}
#artBranches .active span{color:var(--accent)}
@media(max-width:1000px){#artBody{grid-template-columns:1fr}#artBranches>div{min-height:0}}
@media(max-width:640px){#artBranches{grid-template-columns:1fr}}
#trees{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:9px}
.intro{font-size:.91em;color:var(--muted);margin:.43em 0 .85em}
.branch{display:grid;grid-template-rows:auto repeat(5,1fr);gap:8px;min-width:0}
.treeHead{display:flex;gap:4px;align-items:center;justify-content:space-between;min-height:34px}
.treeHead h3{color:var(--accent)}
.treeHead button{border:0;background:transparent;color:var(--muted);font-size:.87em;padding:.3em}
.treeHead button:disabled{opacity:.8}
.cell{position:relative;display:flex;flex-direction:column;justify-content:space-between;gap:5px;background:#112333;border:1px solid #3b566c;border-radius:7px;text-align:left;padding:.55em .61em;min-width:0}
.cell:not(:last-child):after{content:"";position:absolute;left:50%;width:2px;height:9px;bottom:-9px;background:#345065}
.cell.filled{border-color:var(--accent);background:var(--tint)}
.cell.filled:after{background:var(--accent)}
.cell.closed{background:#0a1722;border-color:#223749}
.closed .rank b{color:#a4bccc}
.cell.finish{border-top:3px solid #efba6d}
.cell.changed{outline:1px dashed var(--mint);outline-offset:-4px}
.cell.removed{outline:1px dashed #eea195;outline-offset:-4px}
.rank{display:flex;align-items:center;justify-content:space-between;gap:4px}
.rank b{font-size:1em}
.rank span{font-weight:700;font-size:.89em;white-space:nowrap;color:var(--accent)}
.skillText{font-size:.9em;color:#c1d2df}
.skillText em{font-style:normal;color:var(--dim)}
.skillText em.trigger{color:var(--mint)}
.edit{display:flex;align-items:center;gap:5px}
.edit button{padding:.2em .35em;min-height:27px;border-radius:5px;font-size:.87em}
.edit .learn{width:100%;font-weight:600}
.edit .minus{min-width:32px;font-size:1em;line-height:1}
.edit .learn:not(:disabled){color:var(--ink);background:var(--accent);border-color:var(--accent)}
.edit .learn:disabled{opacity:1;color:var(--dim);background:transparent;border-color:transparent;font-weight:500;text-align:left;cursor:default}
.edit .learn[aria-disabled=true]{color:var(--muted);border-color:transparent;background:transparent;font-weight:500}
.edit .learn[aria-disabled=true]:hover{background:#213745;color:white}
#tier{color:var(--accent)}
#medals{display:flex;align-items:center;justify-content:space-between;margin:.65em 0;gap:4px}
#medals input{width:4.1em}
#steps{display:grid;grid-template-columns:repeat(6,1fr);gap:4px}
#steps button{border-top-width:3px;padding:.34em .15em;position:relative;font-size:.91em;font-weight:700}
#steps button.earned{color:var(--accent);border-top-color:var(--accent)}
#steps button.active{color:var(--ink)}
#medalInfo,#fitInfo{margin:.53em 0;color:var(--muted);font-size:.9em}
#routes{display:grid;gap:8px}
.pair{display:flex;flex-direction:column;text-align:left;gap:3px;padding:.61em .7em;border-color:#365067;position:relative}
.pair .pairName{font-size:1.01em;color:var(--accent)}
.pair span{font-size:.91em;color:#c2d5e4}
.pair strong{font-size:.92em;font-weight:600}
.pair[aria-pressed=true]{border-color:var(--accent);background:var(--tint);box-shadow:inset 3px 0 var(--accent)}
.pair .pairTag{display:inline-block;font-size:.72em;letter-spacing:.04em;text-transform:uppercase;font-weight:700;color:var(--mint)}
.pair .pairTag:empty{display:none}
#fit{flex:1}
#fitActions{display:flex;gap:6px}
#pairStatus{color:var(--mint);font-size:.92em;font-weight:600}
.message{margin:12px 0;padding:.65em var(--pad);color:#ffde9c}
#notice{flex:1;min-width:160px}
#guide{width:100%;background:#0e1e2b;border:1px solid var(--line);border-radius:6px;margin-top:8px;padding:7px}
details{margin-top:12px;padding:.8em var(--pad)}
summary{font-weight:700;color:var(--mint)}
details p{margin-top:.7em}
#fields{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:10px 18px;margin-top:1em}
#fields label,#checks label{display:flex;align-items:center;gap:7px}
#fields label{justify-content:space-between}
#fields input{width:6em}
#checks{display:flex;align-items:center;flex-wrap:wrap;gap:9px 18px;margin:.85em 0}
#checks input{width:17px;height:17px}
#forecast{color:var(--mint);font-weight:600;line-height:1.5}
#rules p{max-width:100ch}
@media(min-width:1100px) and (max-height:850px){
 body{padding:10px 1.4vw;--pad:11px;font-size:14px}
 nav{margin:9px 0}nav img{height:47px}.tools{padding:6px 12px}main{margin-top:10px;gap:10px}
 .hero{height:133px}.intro{margin:.26em 0 .5em}.branch{gap:6px}.cell{padding:.4em .53em;gap:3px}
 .cell:not(:last-child):after{bottom:-7px;height:7px}.treeHead{min-height:29px}
 @supports (grid-template-rows:subgrid){#trees{row-gap:6px;grid-template-rows:auto repeat(5,max-content)}.branch{grid-template-rows:subgrid;grid-row:1/7}}
}
@media(max-width:1240px){#bondInfo{display:none}.treeHead{flex-wrap:wrap}.treeHead h3{font-size:1em}.panel{--pad:11px}}
@media(max-width:1099px){
 html{scroll-padding-top:50px}
 main{grid-template-columns:1fr 1.08fr}.talents{grid-column:1/-1;grid-row:2}.hero{height:200px}
 .pair{padding:.5em .65em}.tools,.actions{gap:6px}#fields{grid-template-columns:1fr 1fr}
 .jump{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:4px;position:sticky;top:0;background:#07111bf7;z-index:4;padding:6px 0}
 .jump button{font-size:.93em;padding:.48em .2em;min-height:34px}
 main{margin-top:4px}#treeTitle,#move,#pairTitle,#labTitle{scroll-margin-top:6px}
}
@media(max-width:740px){
 body{padding:12px}header .eyebrow:not(.brand){display:none}
 nav{gap:5px}nav button{display:block;padding:3px 1px 7px;text-align:center;font-size:.89em}
 nav img{width:100%;height:52px}nav small{display:none}
 .tools{display:block}.tools .actions{margin-top:9px;display:grid;grid-template-columns:repeat(3,1fr)}.actions button{padding:.4em .3em}
 #bondLine{grid-template-columns:auto 1fr 4.25em;width:100%}
 main{display:flex;flex-direction:column}.profile{display:grid;grid-template-columns:36% 1fr;gap:9px}
 .talents{order:3}.pairPanel{order:2}
 .hero{height:auto;margin:calc(-1 * var(--pad)) 0 calc(-1 * var(--pad)) calc(-1 * var(--pad));border-radius:9px 0 0 9px}
 #portrait{width:100%;height:78%;top:3%;right:0}.name{font-size:clamp(20px,5vw,28px)}
 .hero>div{padding:7px}#about{font-size:.91em}#stats dd{font-size:1.1em}
 #trees{gap:7px}.branch{gap:6px}.cell{padding:.47em;overflow-wrap:anywhere}.rank{flex-wrap:wrap}
 .treeHead{display:block}.treeHead h3{margin-bottom:4px;min-height:2.3em}
 .pair{gap:1px}.pair span{font-size:.91em}#steps button{min-height:36px}
 .edit button{min-height:32px}.edit .minus{min-width:25px}
 .actions{gap:4px}.tools .actions button{font-size:.93em}
}
@media(max-width:560px){
 #fields{grid-template-columns:1fr}.mark{display:none}header h1{font-size:1.3em}header button{font-size:.9em}
 .profile{display:block}.hero{height:145px;margin:calc(-1 * var(--pad));margin-bottom:10px;border-radius:8px 8px 0 0}
 #portrait{height:100%;width:70%;top:0}.name{font-size:30px}.hero>div{padding:12px}
 #trees{grid-template-columns:1fr}.treeHead{display:flex}.treeHead h3{min-height:0;margin-bottom:0;font-size:1.15em}
 .cell{display:grid;grid-template-columns:1fr minmax(100px,34%);gap:4px 10px;padding:.6em}.edit{grid-column:2;grid-row:1/3;justify-content:flex-end}
 .edit button{min-height:40px}.edit .minus{min-width:35px}
 .treeHead{background:#142635;padding:5px 0}
 .branch{grid-template-rows:auto repeat(5,minmax(72px,auto))}
 .branch+.branch{margin-top:10px}
 nav b{font-size:.96em}.brand{display:none}#steps button{font-size:1em}
}
#lessons{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:.5em}
#lessons button{padding:.48em .22em;color:var(--accent);font-weight:600;background:var(--tint);font-size:.94em}
#lessons button::before{content:'▶';margin-right:.5em;font-size:.8em}
#film{width:min(95vw,1180px);max-width:none;max-height:96dvh;overscroll-behavior:contain;padding:clamp(9px,1.3vw,22px);color:#edf6ff;background:#0a1925;border:1px solid #526576;border-radius:13px;box-shadow:0 0 80px #0009}
#film::backdrop{background:#02080fdf}
html:has(#film[open]){overflow:hidden}
#filmHead{display:grid;grid-template-columns:minmax(0,1fr) auto;gap:.35em .8em;align-items:center}
#filmType{color:var(--accent);white-space:pre}
#filmTitle{margin-top:.24em;letter-spacing:.01em;font-size:clamp(18px,1.8vw,29px)}
#filmScreen{display:block;width:100%;aspect-ratio:16/9;max-height:calc(92dvh - 208px);min-height:132px;margin:12px auto 0;background:#020910;object-fit:contain;cursor:pointer}
#filmText{margin:.7em 0 .2em;font-size:.95em;color:#d8edff}
#filmNote{color:#ffcc95;padding:.6em 0}
#filmRuler{display:flex;gap:14px;align-items:center}
#filmRead{font-size:.86em;letter-spacing:.08em;white-space:nowrap;font-variant-numeric:tabular-nums}
#filmControls{display:flex;flex-wrap:wrap;align-items:center;gap:.46em;margin-top:.44em}
#filmControls div{display:flex;gap:.46em}
#filmControls button{padding:.52em .85em;min-height:38px}
#filmSkip{margin-left:auto}
#filmPlay{min-width:5.1em}
#filmSpeed[aria-pressed=true]{color:var(--accent);border-color:var(--accent)}
#filmHelp{margin-top:.8em;font-size:.88em}
@media(max-width:620px){
 #filmControls{display:grid;grid-template-columns:auto auto;gap:.6em}
 #filmControls button{padding:.55em .28em;font-size:.94em}
 #filmControls div{display:grid;grid-template-columns:auto auto}
 #filmMain,#filmSkip{margin:0;grid-column:1/-1}
 #filmMain{grid-row:1}
 #filmTitle{letter-spacing:0}
 #filmScreen{max-height:46dvh}
}
</style>
</head>
<body>
<header><div class="row"><span class="mark" aria-hidden="true"></span><span class="eyebrow brand">Fluxfall</span><h1>Field partners</h1></div>
<div class="row"><span class="eyebrow">Offline planner · No save access</span><button id="help">How to play</button></div></header>
<nav id="roster" aria-label="Companions"></nav>
<section class="tools" aria-label="Build controls">
 <div class="row"><div id="bondLine"><label for="bond">Bond</label><input id="bond" type="range" value="12" min="1" max="12"><output for="bond" id="count">12 / 12</output></div><span id="bondInfo" class="small muted"></span></div>
 <div class="actions"><button id="undo">Undo</button><button id="reset">Reset build</button><button id="copy">Copy plan</button></div>
</section>
<div class="jump" aria-label="Planner sections">
 <button id="jumpTop">Roster</button><button id="jumpProfile">Assist</button><button id="jumpPairs">Pairs</button><button id="jumpTrees">Trees</button>
</div>
<main>
 <section class="profile panel" aria-label="Companion preview">
  <div class="hero"><img alt="" id="portrait"><div><span class="eyebrow accent" id="kind"></span><strong class="name" id="name"></strong></div></div>
  <div>
   <h2 id="move" tabindex="-1"></h2><p class="muted" id="about"></p>
   <label for="scenario" class="eyebrow" id="scenarioTitle">Try an assist</label>
   <select id="scenario"><option value="lane">Open lane</option><option value="pack">Close pack</option><option value="boss">Boss fight</option><option value="rescue">Low health</option><option value="custom">Custom conditions</option></select>
   <label id="linkToggle"><input id="link" type="checkbox"><span><b id="linkName"></b><span id="linkHint"></span></span></label>
   <div id="schoolBlock">
    <label for="school" class="eyebrow">Spell pairing</label>
    <div id="schoolRow"><select id="school" aria-describedby="schoolMatch"></select>
     <button id="cycleMatch" aria-label="Try a matching spell">Try match</button></div>
    <div id="schoolMatch" aria-live="polite" aria-atomic="true"></div>
    <div id="lessons"><button id="watchPet" aria-haspopup="dialog">Watch pet</button>
     <button id="watchSpell" aria-haspopup="dialog">Watch spell</button></div>
   </div>
   <dl id="stats"></dl>
   <p id="benefit" class="small"></p>
   <button id="conditions">Adjust conditions</button>
   <div id="snapshot" class="small muted"></div>
  </div>
 </section>
 <section class="panel talents" aria-labelledby="treeTitle">
  <div class="bar"><h2 id="treeTitle" tabindex="-1">Skill trees</h2><strong class="accent" id="left"></strong></div>
  <p class="intro" id="hint">Each rank costs one point. Pick one middle skill per branch. Refund a rank with − to switch.</p>
  <div id="trees"></div>
 </section>
 <section class="panel pairPanel" aria-labelledby="pairTitle">
  <div class="bar"><h2 id="pairTitle" tabindex="-1">Finisher pairs</h2><strong id="tier"></strong></div>
  <div id="medals"><label for="awards">Medals earned</label><input id="awards" type="number" min="0" max="100" step="1" value="1"></div>
  <div id="steps" role="group" aria-label="Medal milestones"></div>
  <p id="medalInfo"></p>
  <p id="pairStatus" aria-live="polite"></p>
  <p class="intro">Select a pair to preview both branches.</p>
  <div id="routes" role="group" aria-label="Suggested pair builds"></div>
  <div id="delta" aria-live="polite" hidden></div>
  <p id="fitInfo"></p>
  <div id="fitActions" hidden><button id="fit" class="primary">Apply pair</button><button id="cancel">Cancel</button></div>
 </section>
</main>
<div class="message">
 <div class="bar"><p id="notice" role="status"></p><button id="tips">Game controls</button></div>
 <textarea id="guide" hidden readonly aria-label="Select and copy your build"></textarea>
</div>
<section class="panel" id="bondArts" aria-labelledby="artName">
 <div id="artBody">
  <div><span id="artStatus" class="eyebrow"></span><h2 id="artName"></h2><p id="artGuide"></p></div>
  <div id="artBranches"></div>
  <div><p id="artResult" aria-live="polite"></p><p id="artLimits" class="small muted"></p></div>
 </div>
 <p class="intro">Fill four marks to release automatically near a visible target. A landed pet assist, a melee hit or a critical shot earns one. Ember, Ion, Frostglass and Relay fittings also let ordinary hits charge a mark. Gun and melee hits share a 1.5 second delay. Three points in a branch activate its upgrade.</p>
</section>
<details id="lab">
 <summary id="labTitle">Assist conditions and calculations</summary>
 <p>Try different moments in a fight. The partner needs a visible target in range. For a group, include the main foe and any others within 6 m of it.</p>
 <div id="fields">
  <label>Weapon DPS<input id="dps" type="number" min="1" max="100000000" value="500"></label>
  <label>Target max HP<input id="full" type="number" min="1" max="100000000" value="1200"></label>
  <label>Main foe HP %<input id="enemy" type="number" min="1" max="100" value="100"></label>
  <label>Distance (m)<input id="distance" type="number" min="0" max="100" value="12" step=".1"></label>
  <label>Foes in group<input id="foes" type="number" min="1" max="4" value="1"></label>
  <label>Your HP %<input id="hp" type="number" min="1" max="100" value="85"></label>
  <label>Shield % of HP<input id="shield" type="number" min="0" max="200" value="0"></label>
  <label>Mana %<input id="mana" type="number" min="0" max="100" value="70"></label>
  <label>Magazine %<input id="mag" type="number" min="0" max="100" value="60"></label>
  <label>Incoming bolts<input id="bolts" type="number" min="0" max="100" value="4"></label>
  <label>Max HP<input id="life" type="number" min="1" max="10000000" value="200"></label>
  <label>Max mana<input id="pool" type="number" min="1" max="100000" value="100"></label>
 </div>
 <div id="checks">
  <label><input type="checkbox" id="wind">Foe winding up</label>
  <label><input type="checkbox" id="boss">Boss target</label>
  <label><input type="checkbox" id="armor">Armor intact</label>
  <label><input type="checkbox" id="wet">Target soaked</label>
  <label><input type="checkbox" id="laneHold">Stays in fire</label>
  <label><input type="checkbox" id="aim">Aiming</label>
  <label><input type="checkbox" id="hurt">Hit in last 3s</label>
  <label><input type="checkbox" id="dodge">Evaded in last 4s</label>
  <label><input type="checkbox" id="reload">Reloaded in last 4s</label>
  <label><input type="checkbox" id="spell">Cast in last 4s</label>
 </div>
 <p id="forecast" aria-live="polite"></p>
 <p id="triggered"></p>
 <p class="small">Damage estimates use your weapon’s DPS before enemy defenses. Each hit is capped at 55% of a regular foe’s max HP or 1.9% of a boss’s max HP. Nearby hits deal 65% before those caps. An echo attacks again after 0.62s without repeating support effects. The estimate keeps the same visible targets and assumes regular secondary foes with the same maximum health. It excludes overkill adjustments, special immunity and later player shots.</p>
 <p class="small">Cooldown starts on release. A new assist winds up for 0.33s. Your pet can mark one enemy at a time. On the same foe, the stronger bonus and longer remaining time win. Regular foes can be stunned. A shield floor keeps a stronger shield. Eligible bolts approach you in clear view within 5.4 m. Ammo from a regular assist goes to your current gun. Finish switching before it lands. Magazine estimates show the percentage before rounding to whole rounds. Timer reductions stop at zero.</p>
 <div class="row" style="margin-top:12px"><button id="back">Back to build</button><button id="restore">Restore open lane</button></div>
</details>
<dialog id="film" aria-labelledby="filmTitle" aria-describedby="filmText">
 <div id="filmHead"><div><span class="eyebrow" id="filmType"></span><h2 id="filmTitle" aria-live="polite"></h2></div>
  <button data-film="back" id="filmClose">Close</button></div>
 <video id="filmScreen" playsinline muted disablepictureinpicture disableremoteplayback preload="none"></video>
 <div id="filmRuler">
  <input type="range" id="filmPos" min="0" max="83" step="1" value="0" aria-label="Replay frame">
  <output id="filmRead" aria-live="off" for="filmPos">01 / 84</output>
 </div>
 <p id="filmNote" hidden role="alert"></p>
 <div id="filmControls" role="group" aria-label="Replay controls">
  <div id="filmMain"><button class="primary" data-film="accept" id="filmPlay">Play</button>
   <button data-film="x" aria-pressed="false" id="filmSpeed">Half speed</button></div>
  <div><button data-film="left" aria-label="Step back one frame">−1</button>
   <button data-film="right" aria-label="Step forward one frame">+1</button></div>
  <button data-film="y" id="filmSwap">My spell</button>
  <div id="filmSkip"><button data-film="lb">← Previous</button>
   <button data-film="rb">Next →</button></div>
 </div>
 <p id="filmText"></p>
 <p id="filmHelp" class="muted">A / K play · X / S speed · ← → step · LB RB / Q E browse · Y / J swap · B / Esc close</p>
</dialog>
<div hidden id="padGuide"></div>
<details id="rules">
 <summary id="ruleTitle">Game controls and planner shortcuts</summary>
 <p><b>Deploy a partner.</b> After choosing a save slot, press L3 / P on the operator screen or use the pet portrait. Deploy confirms the choice. New Campaign slots start with Nori, Expedition with Cirrus, Endless Swarm with Tock, Lifeline with Gasket and Outlands with Faro. Returning slots keep their partner or Solo.</p>
 <p><b>Practice with all 20.</b> Choose Practice Range with X / T at the title. Press R3 / G for Spell Garden, choose a partner and start with A / Enter. Cast a spell to see the partner answer. To test a class and pet together, try the rank 30 loan in Class Lab with Start / C at the range desk.</p>
 <p><b>Plan with an Xbox controller.</b> In this planner, release the buttons once after connecting. LB and RB change pets. LT and RT step between trees, pairs, bond, medals, assist and spell. The D-pad navigates. A selects, X refunds a rank, Y previews a pair or finds a matching spell and B cancels. View undoes an edit. Press Menu for these controls. The right stick scrolls.</p>
 <p><b>Link a spell.</b> Cast with LT + LB / 1 or LT + RB / 2. Your partner can answer with an enhanced assist for five seconds. The gold line fills in ten seconds. Enable the link switch to preview a successful answer. “Cast in last 4s” controls recent-cast talents independently.</p>
 <p><b>Try a Wild Duet.</b> With any pet, use your class signature with LT + Y / 3. Land a gunshot or melee hit within four seconds while the white line shrinks. Your pet attacks the spot you hit. Look in the game’s Pets screen for your class challenge. Duet damage is separate from this planner’s estimates.</p>
 <p><b>Release a Bond Art.</b> After six ordinary kills with your pet, watch its four marks. The emblem appears at full charge. The pet keeps its charge if a wall interrupts the windup. Recovery starts on release and falls from 17 to 15 seconds at bond 8. Changing pets clears marks and preserves recovery. The estimate below your trees is for a single charged move, separate from the regular assist.</p>
 <p><b>Call a partner.</b> Open Skills with D-pad up / K, then Pets with RT / P. Pick a pet with LB / RB or Q / E. Use Y / C to call it or travel solo. Partners assist automatically in combat.</p>
 <p><b>Watch a partner.</b> In Pets, flick the right stick up or press J to preview an assist and charged move. Pause with A / Space. Step with left or right. Press B / Esc to return to the same skill.</p>
 <p><b>Train a skill.</b> Move with the D-pad or arrows. A / Enter learns a rank. X / R refunds one. View / Backspace resets a branch. Confirm a refund if other ranks depend on it. B / Esc returns to Skills. Menu / Tab resumes play.</p>
 <p><b>Grow your bond.</b> Each pet starts with one point. Earn one more per bond level, up to twelve. A typical kill gives 8 XP and a regular boss gives 40. Resting partners can gain XP up to bond 4 while a pet travels with you.</p>
 <p><b>Build a branch.</b> Buy the first skill to unlock a choice between the next two. Spend three points across the first skill and that choice to unlock the fourth. Max both, then learn the fourth to open the finisher. Six points complete one branch and teach its technique. Follow the two steps within five seconds. Each technique takes 12 seconds to recover. You can train two at bond 12. The assist forecast excludes these situational rewards.</p>
 <p><b>Earn medals.</b> Your active pet earns a medal when it hits an enemy in a district where the boss pays out for the first time. Bank medals at any bond. At bond 12, learn two finishers in any order and earn at least one medal to activate their perk. The perk improves at 1, 8, 20, 48 and 100 medals.</p>
 <p><b>Try a pair in game.</b> Use L3 / T on the pet page, move left or right to preview, then A / Enter to apply or B / Esc to cancel. A suggested build replaces that pet’s ranks and uses only available points. Apply it again after your bond rises. No currency is required.</p>
 <p><b>In this planner.</b> Use Q / E to change pets. Tab to controls, then use arrows on the roster, skills or pairs. Enter or Space selects. R refunds the focused skill. Esc closes a pair preview. Ctrl + Z undoes the last edit for this pet. Copy plan creates a checklist you can bring into the game.</p>
 <p>Press R3 or J for a recorded assist. Choose Watch spell to see your selected cast. These films show fixed builds. You can step one frame at a time and browse without changing your plan. If reduced motion is on, press Play to start.</p>
 <p>Each pet has a separate plan in this tab. Lowering bond trims a custom plan in branch order. Raising it restores the plan until you edit it. Fitted presets adapt while you move the slider. Reloading the page resets this offline preview.</p>
</details>
<script id="model">
'use strict';
const schools=__SCHOOLS__;
const pets=__PETS__,when=__CONDITIONS__,goals=__GOALS__,layout=__LAYOUT__,hashes=__HASHES__;
const clamp=(x,a,b)=>Math.min(b,Math.max(a,x)),threshold=b=>8*(b-1)*(b+4);
const tier=awards=>goals.filter(n=>awards>=n).length;
const rank=(code,i)=>code<0||i<0||i>=15?0:(code>>>(2*i))&3;
const cap=i=>i<0||i>=15?0:i%5<=2?2:1;
function write(code,i,v){
 const d=i*2;
 return (code&~(3<<d))|(clamp(v,0,cap(i))<<d);
}
function spent(code,tree=-1){
 let n=0;
 for(let i=0;i<15;i++)if(tree===-1||Math.floor(i/5)===tree)n+=rank(code,i);
 return n;
}
function available(code,i){
 if(i<0||i>=15)return false;
 const a=i-i%5,root=rank(code,a),first=rank(code,a+1),second=rank(code,a+2);
 switch(i%5){
  case 0:return true;
  case 1:return root>0&&!second;
  case 2:return root>0&&!first;
  case 3:return first+second>0&&root+first+second>=3;
  default:return root===2&&first+second===2&&rank(code,a+3)>0;
 }
}
function canon(code,bond){
 let result=0,left=clamp(bond,0,12);
 for(let i=0;i<15&&left>0;i++)if(available(result,i)){
  const add=Math.min(rank(code,i),cap(i),left);
  result=write(result,i,add);left-=add;
 }
 return result;
}
function gate(code,bond,i){
 if(i<0||i>=15)return 'Invalid';
 if(rank(code,i)>=cap(i))return 'Full';
 if(!available(code,i)){
  const r=i%5;
  if(r===4)return 'NeedFive';
  if(r===3)return 'NeedThree';
  return rank(code,i-r)?'OtherFork':'NeedRoot';
 }
 return spent(code)>=clamp(bond,0,12)?'NoPoint':'Ready';
}
function upgrade(code,bond,i){
 code=canon(code,bond);
 return gate(code,bond,i)==='Ready'?write(code,i,rank(code,i)+1):code;
}
function refund(code,bond,i,whole=false){
 code=canon(code,bond);
 if(i<0||i>=15)return code;
 if(whole)i-=i%5;
 return canon(write(code,i,whole?0:rank(code,i)-1),bond);
}
function plan(id,choice,bond){
 if(!pets[id-1]||choice<0||choice>2)return 0;
 let code=0;
 for(let k=0;k<2;k++){
  const tree=(choice+k)%3,side=pets[id-1].side[tree],fork=k?3-side:side;
  for(const row of layout)code=upgrade(code,bond,tree*5+(row<0?fork:row));
 }
 return code;
}
function route(code){
 if(spent(code)!==12||canon(code,12)!==code)return -1;
 for(let i=0;i<3;i++)if(rank(code,i*5+4)&&rank(code,((i+1)%3)*5+4))return i;
 return -1;
}
function check(k,s){
 switch(k){
__TESTS__
  default:return false;
 }
}
function suits(pet,school){
 return !!pet.affinity&&pet.affinity.choices.includes(school);
}
function prepare(id,code,awards,s,linked=false,school=-1){
 const pet=pets[id-1],values={...pet.base},pair=route(code),grade=tier(awards);
 const add=(k,x)=>{values[k]=(values[k]||0)+x};
 let enabled=0;
 pet.skills.forEach(([,condition,effect,v],i)=>{
  if(rank(code,i)&&check(condition,s)){
   add(effect,v*rank(code,i));enabled|=1<<i;
  }
 });
 const matched=!!linked&&suits(pet,school);
 if(linked)for(const [key,value] of Object.entries(pet.effects))add(key,value);
 if(matched)add(pet.affinity.stat,pet.affinity.value);
 if(pair>=0&&grade){
  const [,effect,step]=pet.perks[pair];add(effect,step*grade);
 }
 return {values,enabled,matched,pair:grade?pair:-1,period:Math.max(3.2,pet.call[1]-(values.Tempo||0)),
  hits:1+clamp(values.Chain||0,0,3),strength:pet.call[2]*(1+(values.Power||0))};
}
function signal(q){
 return {Winding:q.wind,Dodged:q.dodge,Hurt:q.hurt,Crowd:q.foes>=2,Aimed:q.aim,Loaded:q.reload,Spell:q.spell,
  Warden:q.boss,Plated:!!q.armor,HP:q.hp/100,Enemy:q.enemy/100,Magazine:q.mag/100,Mana:q.mana/100,Distance:q.distance};
}
function simulate(id,code,awards,q){
 const a=prepare(id,code,awards,signal(q),q.link,q.school),v=a.values;
 const range=pets[id-1].call[0],visible=q.distance<=range,targets=visible?Math.min(q.foes,a.hits):0;
 const scaleHit=id===8&&q.wet?1.20:id===20&&q.wet?1.25:id===9&&q.armor?1.18:1;
 const base=Math.max(q.dps,1)*a.strength*scaleHit;
 function damage(scale){
  const primary=Math.min(base*scale,q.full*(q.boss?.019:.55));
  const secondary=Math.min(base*scale*.65,q.full*.55);
  return targets?primary+(targets-1)*secondary:0;
 }
 const pulses=visible?Math.min(9,v.Cinders||0):0;
 const heat=pulses&&q.laneHold?pulses*Math.min(.032*q.dps,q.full*(q.boss?.00063:.026)):0;
 const markPower=(v.Mark||0)+(q.armor?v.Breach||0:0);
 return {...a,range,visible,targets,pulses,heat,markPower,first:damage(1)+heat,echo:damage(v.Echo||0),
  heal:visible?q.life*Math.min((v.Cure||0)+(v.Drain||0),100-q.hp)/100:0,
  guard:visible?q.life*Math.max(0,(v.Guard||0)-q.shield)/100:0,
  mana:visible?Math.min(v.Mana||0,q.pool*(100-q.mana)/100):0,
  mag:visible?Math.min(v.Rounds||0,100-q.mag):0,
  screen:visible?Math.min(v.Screen||0,q.bolts):0,mark:visible&&markPower?3.2+(v.Duration||0):0};
}
function charged(id,code,bond,q){
 const perks=[0,1,2].map(i=>spent(code,i)>=3&&bond>=2),[a,b,c]=perks;
 const ready=bond>=2,inRange=q.distance<=pets[id-1].call[0],out={perks,ready,inRange,recovery:bond>=8?15:17};
 if(!ready||!inRange)return out;
 const power=(factor,cap)=>Math.min(Math.max(q.dps,1)*factor,q.full*cap);
 if(id===1)return {...out,guard:q.life*Math.max(0,(b?14:9)-q.shield)/100,screen:Math.min(q.bolts,c?9:6)};
 if(id===2)return {...out,damage:3*power(b?.1125:.09,q.boss?.0025:.085),mag:Math.min(100-q.mag,a?18:12),mana:c?Math.min(9,q.pool*(1-q.mana/100)):0};
 if(id===3)return {...out,heal:q.life*Math.min(a?10.5:7.5,100-q.hp)/100,mana:Math.min(b?21:12,q.pool*(1-q.mana/100)),screen:c?Math.min(q.bolts,3):0};
 if(id===4)return {...out,damage:power(b?.45:.36,q.boss?.009:.32),window:a?4:3,evade:c?1.5:0};
 if(id===6){
  const count=Math.min(q.foes,b?3:2),hit=a?.20:.16;
  return {...out,count,damage:power(hit,q.boss?.005:.23)+(count-1)*power(hit,.23),evade:c?.7*count:0};
 }
 if(id===7){
  const pulses=a?5:3;
  const heat=q.laneHold?pulses*power(.032,q.boss?.00063:.026):0;
  return {...out,pulses,heat,damage:3*power(c?.10:.08,q.boss?.0025:.085)+heat,guard:b?q.life*Math.max(0,10-q.shield)/100:0};
 }
 if(id===8){
  const count=Math.min(q.foes,a?4:3),hit=.155*(q.wet?1.2:1);
  return {...out,count,damage:power(hit,q.boss?.005:.23)+(count-1)*power(hit,.23),
    mana:c?Math.min(4*count,q.pool*(1-q.mana/100)):0,lock:b?.4:0};
 }
 if(id===9)return {...out,damage:2*power((b?.175:.14)*(q.armor?1.18:1),q.boss?.0038:.125),
   mark:(q.armor?22:12)+(a?8:0),guard:c?q.life*Math.max(0,12-q.shield)/100:0};
 if(id===10)return {...out,damage:3*power(.075,q.boss?.0025:.085),heal:q.life*Math.min((a?3:2)*3,100-q.hp)/100,
   screen:c?Math.min(q.bolts,3):0,blind:b?1.7:1.2};
 // Repeated blows are capped per impact. Jumps spend one hit per distinct foe.
 const repeat=hit=>power(hit,q.boss?.0025:.085);
 const bite=hit=>power(hit,q.boss?.0038:.125);
 const leap=(hit,count)=>power(hit,q.boss?.005:.23)+(count-1)*power(hit,.23);
 const n=Math.min(q.foes,3),drain=pct=>q.life*Math.min(pct,100-q.hp)/100;
 const floor=pct=>q.life*Math.max(0,pct-q.shield)/100;
 switch(id){
  case 11:return {...out,damage:3*repeat(.074),screen:Math.min(3,q.bolts),guard:a?floor(4):0,
    lock:b&&!q.boss?.45:0,mend:c?1.5:0};
  case 12:return {...out,count:n,damage:leap(.141,n),screen:c?Math.min(n,q.bolts):0,
    soak:a?4:3,blind:q.boss?0:b?1.35:.95};
  case 13:return {...out,damage:3*repeat(.091),mag:Math.min(100-q.mag,a?18:9),
    chill:b?3.3:2.5,evade:c?1.2:0};
  case 14:return {...out,damage:2*bite(a?.18:.15),mark:q.armor?(b?24:18):10.5,heal:c?drain(6):0};
  case 15:return {...out,damage:bite(.155)+bite(.155*(c?1.25:1)),screen:b?Math.min(4,q.bolts):0,
    lock:q.boss?0:a?1.13:.63};
  case 16:return {...out,count:n,damage:leap(b?.2136:.178,n),window:a?5.5:3.5,mark:15,evade:c?.6*n:0};
  case 17:return {...out,damage:3*repeat(.096),mark:q.armor?(b?27:20):8,
    lock:a&&!q.boss?.4:0,nova:c?1.5:0};
  case 18:return {...out,damage:4*power(.061,q.boss?.0019:.065),heal:drain(a?8:4),
    mana:Math.min(c?16:8,q.pool*(1-q.mana/100)),blind:q.boss?0:b?.93:.58};
  case 19:{
   const pulses=a?5:3,heat=q.laneHold?pulses*power(.032,q.boss?.00063:.026):0;
   return {...out,damage:3*repeat(.079)+heat,pulses,heat,lock:q.boss?0:b?.75:.35,mend:c?1.8:0};
  }
  case 20:{
   const count=Math.min(q.foes,a?4:3);
   return {...out,count,damage:leap(.149*(q.wet?1.25:1),count),soak:b?4:3,guard:c?floor(9):0};
  }
 }
 const count=Math.min(q.foes,a?4:3);
 return {...out,count,damage:power(.19,q.boss?.005:.23)+(count-1)*power(.19,.23),nova:c?.6*count:0};
}
</script>
<script type="application/json" id="portraits">__IMAGES__</script>
<script id="app">
'use strict';
const $=id=>document.getElementById(id),portraits=JSON.parse($('portraits').textContent);
const colors=['#ffc876','#ffa576','#ff9cba','#75deff','#cfadff','#8febff','#f49351','#84f8df','#c9e98b','#ffb4ed',
 '#88e9c6','#baa9ff','#74cafc','#ff816f','#ffa883','#65ecfe','#ffcb72','#c4a2ff','#f48d52','#c0ec83'];
const fmt=x=>String(Math.round(x*100)/100),sec=x=>fmt(x)+'s',pct=x=>fmt(x)+'%';
const qty=(v,noun)=>fmt(v)+' '+noun+(v===1?'':'s');
const labels={
 Chill:v=>'Chill '+sec(v)+' longer',Cinders:v=>'+'+qty(v,'fire pulse'),Soak:v=>'Soak '+sec(v)+' longer',
 Breach:v=>'+'+pct(v)+' mark on armor',Daze:v=>'Blind '+sec(v)+' longer',Drain:v=>'Drain '+pct(v)+' HP',
 Power:v=>'+'+pct(100*v)+' damage',Stun:v=>'+'+sec(v)+' stun',Echo:v=>'Echo at '+pct(100*v)+' damage',
 Guard:v=>'+'+pct(v)+' HP to shield floor',Screen:v=>'Clear '+qty(v,'bolt'),Mend:v=>'Heal '+sec(v)+' sooner',
 Chain:v=>'+'+qty(v,'nearby target'),Evade:v=>'Evade '+sec(v)+' sooner',Mark:v=>'Mark for +'+pct(v)+' damage',
 Rounds:v=>'Refill '+pct(v)+' of magazine',Tempo:v=>'Assist '+sec(v)+' sooner',Cure:v=>'Restore '+pct(v)+' HP',
 Mana:v=>'Restore '+fmt(v)+' mana',Nova:v=>'Nova '+sec(v)+' sooner',Duration:v=>'Mark lasts '+sec(v)+' longer'
};
const empty=()=>({bond:12,awards:1,code:0,preset:-1});
const data=pets.map(empty),histories=pets.map(()=>[]);
let id=1,preview=-1,drag=null;
const pet=()=>pets[id-1],current=()=>data[id-1],historyFor=()=>histories[id-1];
function learned(x=current()){return x.preset<0?canon(x.code,x.bond):plan(id,x.preset,x.bond)}
function shown(){return preview<0?learned():plan(id,preview,current().bond)}
const pairName=i=>pet().perks[i][0];
const pairText=(i,k)=>{const [,stat,step]=pet().perks[i];return labels[stat](step*k)};
const pairTrees=i=>pet().trees[i]+' + '+pet().trees[(i+1)%3];
function tell(msg){$('notice').textContent=msg;$('guide').hidden=true}
function remember(old){
 const history=historyFor();history.push(old);if(history.length>60)history.shift();
}
function finishDrag(){
 if(drag&&drag.id===id&&drag.prev[drag.key]!==current()[drag.key])remember(drag.prev);
 drag=null;
}
function save(next,msg){
 finishDrag();
 remember(current());data[id-1]=next;preview=-1;draw();tell(msg);
}
function edit(code,msg){save({...current(),code,preset:-1},msg)}
function selectPet(index){
 finishDrag();preview=-1;id=(index+pets.length-1)%pets.length+1;draw();
 tell('Planning for '+pet().name+'. Each partner keeps its own build.');
}
function pickPair(i){
 finishDrag();preview=preview===i?-1:i;draw();
 tell(preview<0?'Returned to your plan.':'Previewing '+pairName(i)+'. Apply pair to replace the current ranks, or cancel to keep them.');
}
function cancel(){
 if(preview<0)return;
 preview=-1;draw();tell('Preview closed. Your build is unchanged.');
}
function fit(){
 if(preview<0)return;
 const i=preview,x=current(),code=shown();
 save({...x,code,preset:i},pairName(i)+' fitted for bond '+x.bond+'. '+(x.bond<12?'Reapply in game after earning more points.':x.awards?'The perk activates on the next assist.':'Earn a medal to activate the perk.'));
}
function undo(){
 if(preview>=0){$('cancel').click();return}
 finishDrag();
 const prev=historyFor().pop();if(!prev)return;
 preview=-1;data[id-1]=prev;draw();tell('Undid the last edit for '+pet().name+'.');
}
function message(code,i){
 const base=i-i%5,skills=pet().skills;
 const reason=gate(code,current().bond,i);
 return {
  Full:skills[i][0]+' is at maximum rank.',
  NeedRoot:'Learn '+skills[base][0]+' to open this choice.',
  OtherFork:'Refund '+skills[base+(i%5===1?2:1)][0]+' to switch choices.',
  NeedThree:'Spend three points on the first skill and one of its two choices.',
  NeedFive:'Max the first skill and one choice, then learn '+skills[base+3][0]+'.',
  NoPoint:'No points left. Refund a rank or increase bond.'
 }[reason]||'Spend one point to learn a rank.';
}
function manual(i,action){
 if(preview>=0){tell('Apply the preview or cancel it to edit individual skills.');return}
 const x=current(),code=learned(),name=pet().skills[i][0],branch=pet().trees[Math.floor(i/5)];
 if(action==='learn'){
  const next=upgrade(code,x.bond,i);
  if(next===code){$('hint').textContent=message(code,i);tell(message(code,i));return}
  edit(next,name+' reached rank '+rank(next,i)+' of '+cap(i)+'.');return;
 }
 const next=refund(code,x.bond,i,action==='tree'),amount=spent(code)-spent(next);
 if(!amount){tell('No points to return.');return}
 edit(next,(action==='tree'?branch+' reset. ':name+' refunded. ')+qty(amount,'point')+' returned. Undo restores the previous build.');
}
function adjust(key,val,done=false){
 val=key==='bond'?clamp(Math.round(val),1,12):clamp(Math.round(val),0,100);
 if(!drag||drag.key!==key){finishDrag();drag={id,key,prev:current()}}
 data[id-1]={...current(),[key]:val};
 if(done)finishDrag();
 draw();
 tell(key==='bond'?'Bond '+val+' grants '+qty(val,'point')+'. '+(val<12?'Pair perks need bond 12.':'You can finish two branches.'):
  qty(val,'medal')+' · Pair rank '+tier(val)+' of 5.');
}
const scene={
 lane:{dps:500,full:1200,enemy:100,distance:12,foes:1,hp:85,shield:0,mana:70,mag:60,bolts:4,life:200,pool:100,
  wind:true,boss:false,armor:false,wet:false,laneHold:false,aim:true,hurt:false,dodge:false,reload:false,spell:false,link:false},
 pack:{distance:5,wet:true,laneHold:true,foes:4,hp:65,shield:5,mag:22,wind:false,aim:false,hurt:true,dodge:true,spell:true},
 boss:{full:9000,distance:16,foes:1,enemy:35,hp:72,shield:12,mana:40,mag:90,boss:true,armor:true,aim:true,reload:true},
 rescue:{distance:6,foes:3,hp:24,shield:0,mana:20,mag:15,hurt:true,aim:false,dodge:true}
};
const controls=Object.keys(scene.lane);
function situation(){
 const q={school:Number($('school').value)};
 for(const key of controls){
  const field=$(key);
  if(field.type==='checkbox')q[key]=field.checked;
  else{
   const scale=key==='distance'?10:1;
   q[key]=clamp(Math.round(+field.value*scale)/scale,+field.min,+field.max);
  }
 }
 return q;
}
function useSituation(name){
 $('scenario').value=name;
 if(name==='custom'){openPanel('lab','labTitle');return}
 const state={...scene.lane,...scene[name]};
 for(const [key,value] of Object.entries(state)){
  const el=$(key);
  if(el.type==='checkbox')el.checked=value;else el.value=value;
 }
 draw();
}
function compare(a,prior,q){
 const parts=[];
 for(const [key,after,before] of [
  ['damage',a.first+a.echo,prior.first+prior.echo],['s cooldown',a.period,prior.period],
  ['HP',a.heal,prior.heal],['shield',a.guard,prior.guard],['mana',a.mana,prior.mana],
  ['% magazine',a.mag,prior.mag],['bolts',a.screen,prior.screen],['% mark',a.markPower,prior.markPower],
  ['s chill',a.values.Chill||0,prior.values.Chill||0],['s soak',a.values.Soak||0,prior.values.Soak||0],
  ['fire pulses',a.pulses,prior.pulses],['s blind',a.values.Daze||0,prior.values.Daze||0],
  ['s mark time',a.mark,prior.mark],['s stun',a.values.Stun||0,prior.values.Stun||0],
  ['s Heal wait',prior.values.Mend||0,a.values.Mend||0],
  ['s Nova wait',prior.values.Nova||0,a.values.Nova||0],
  ['s Evade wait',prior.values.Evade||0,a.values.Evade||0]
 ]){
  const d=after-before;
  if(Math.abs(d)<.005)continue;
  if((key==='s stun'&&q.boss&&a.targets===1)||(key==='s mark time'&&(!a.mark||!prior.mark)))continue;
  const label=key==='bolts'?Math.abs(d)===1?'bolt cleared':'bolts cleared':key;
  parts.push((d>0?'+':'−')+fmt(Math.abs(d))+(/^(s |% )/.test(key)?'':' ')+label);
 }
 return parts.length?parts.join(' · '):'Same hit and support in these conditions.';
}
function forecast(a,q){
 const effects=[],v=a.values;
 if(v.Guard)effects.push(pct(v.Guard)+' shield floor (+'+fmt(a.guard)+' shield)');
 if(v.Cure)effects.push('+'+fmt(a.heal)+' HP');
 if(v.Mana)effects.push('+'+fmt(a.mana)+' mana');
 if(v.Rounds)effects.push('+'+pct(a.mag)+' magazine');
 if(v.Screen)effects.push('Clear '+qty(a.screen,'bolt'));
 if(v.Drain)effects.push('+'+fmt(a.heal)+' HP drained');
 if(v.Daze)effects.push(q.boss?'Boss resists blind':sec(v.Daze)+' blind');
 if(v.Chill)effects.push(sec(v.Chill)+' chill');
 if(v.Soak)effects.push(sec(v.Soak)+(id===12?' soak':' soak · 1.9s arc'));
 if(a.pulses)effects.push(qty(a.pulses,'fire pulse')+' every 0.46s'+(q.laneHold?' · '+fmt(a.heat)+' damage included on the primary target':' · turn on Stays in fire to include damage'));
 if(a.mark)effects.push('Mark +'+pct(a.markPower)+' for '+sec(a.mark));
 if(v.Stun)effects.push(q.boss&&a.targets===1?'Boss resists stun':sec(v.Stun)+' stun on regular foes');
 for(const k of ['Mend','Nova','Evade'])if(v[k])effects.push(labels[k](v[k]));
 const main=a.visible?effects.join(' · ')||'Direct damage only.':'Out of range. Move within '+a.range+' m to trigger the assist.';
 const metrics=[['Damage',fmt(a.first+a.echo)],['Targets',a.targets+' / '+a.hits],['Cooldown',sec(a.period)],['Range',a.range+' m']];
 $('stats').innerHTML=metrics.map(([k,v])=>'<div><dt>'+k+'</dt><dd>'+v+'</dd></div>').join('');
 $('benefit').textContent=main;
 const lead=pet().name+(preview>=0?' · Pair preview':'')+' · ';
 $('forecast').textContent=lead+(a.visible?fmt(a.first)+' first attack'+(a.echo?' + '+fmt(a.echo)+' echo':'')+' across '+qty(a.targets,'foe')+'. ':'')+main;
 const skills=pet().skills.filter((skill,i)=>skill[1]!=='Always'&&(a.enabled&(1<<i))).map(t=>t[0]);
 const brief=a.visible?(a.echo?fmt(a.first)+' initial + '+fmt(a.echo)+' echo':qty(a.targets,'foe')+' at '+fmt(q.distance)+' m'):'No target in range';
 $('snapshot').innerHTML='<div><b>'+brief+'</b> · '+fmt(q.dps)+' DPS</div>'+
  (a.visible&&skills.length?'<div>Triggered · '+skills.join(', ')+'</div>':'')+
  (a.visible&&a.pair>=0?'<div>Pair · '+pairName(a.pair)+'</div>':'');
 $('delta').hidden=preview<0;
 if(preview>=0)$('delta').textContent=a.visible?'Change per assist · '+compare(a,simulate(id,learned(),current().awards,q),q):'Move closer to compare assists.';
 $('triggered').textContent=a.visible?(skills.length?'Conditional skills active · '+skills.join(', '):'No conditional skills triggered.')+
  (a.pair>=0?' Pair perk · '+pairName(a.pair)+' · '+pairText(a.pair,tier(current().awards))+'.':''):'The partner waits for a target.';
}
function drawTrees(x,code,a){
 const p=pet(),actual=learned(),staged=preview>=0;
 const gates={Ready:'+ Learn',Full:'Max',NeedRoot:'First skill',OtherFork:'Other chosen',NeedThree:'Need 3 pts',NeedFive:'Need 5 pts',NoPoint:'No points'};
 $('left').textContent=qty(x.bond-spent(code),'point')+' left';
 $('treeTitle').textContent=staged?'Pair preview':'Skill trees';
 $('hint').textContent=staged?'Dashed edges show changed ranks. Apply or cancel to return to editing.':
  'One point per rank. Pick one of the two middle choices. Use − to refund a rank and its dependents.';
 $('trees').innerHTML=p.trees.map((tree,t)=>{
  const start=t*5,used=spent(code,t);
  const heading='<div class="treeHead"><h3>'+tree+'</h3><button data-key="tree'+start+'" data-action="tree" data-id="'+start+'" aria-label="Reset '+tree+', '+used+' points" '+(!used||staged?'disabled':'')+'>'+used+'/6 · Reset</button></div>';
  const cells=p.skills.slice(start,start+5).map(([label,condition,stat,val],row)=>{
   const i=start+row,r=rank(code,i),old=rank(actual,i),max=cap(i),state=gate(code,x.bond,i),locked=!available(code,i);
   const style='cell'+(r?' filled':locked?' closed':'')+(row===4?' finish':'')+(staged&&old!==r?(old>r?' removed':' changed'):'');
   const signal=a.visible&&(a.enabled&(1<<i))!==0;
   const title=(row===4?'Finisher · ':row===1?'Choice A · ':row===2?'Choice B · ':'')+label;
   const conditionText=condition==='Always'?'':'<em class="'+(signal?'trigger':'')+'">'+(signal?'✓ ':'')+when[condition]+' · </em>';
   const effect=labels[stat](val*(r||1)),value=effect+(r===0&&max>1?' / rank':'');
   const plus=staged?(old===r?'Unchanged':old+' → '+r):state==='Ready'&&r?'+ Rank 2':gates[state];
   const tip=staged?plus:message(code,i);
   const minus=r&&!staged?'<button class="minus" data-key="minus'+i+'" data-id="'+i+'" data-action="refund" aria-label="Refund '+label+'" title="Refund '+qty(spent(code)-spent(refund(code,x.bond,i)),'point')+'">−</button>':'';
   return '<div class="'+style+'" data-cell="'+i+'"><div class="rank"><b>'+label+'</b><span>'+r+' / '+max+'</span></div>'+
    '<div class="skillText">'+conditionText+(row===4?'<em>Finisher · </em>':row===1?'<em>A · </em>':row===2?'<em>B · </em>':'')+value+'</div>'+
    '<div class="edit">'+minus+'<button class="learn" data-key="learn'+i+'" data-id="'+i+'" data-action="learn" title="'+tip+'" aria-label="'+tree+' · '+title+' · '+r+' of '+max+' · '+when[condition]+' · '+value+' · '+tip+'" aria-disabled="'+(state!=='Ready'||staged)+'" '+(staged?'disabled':'')+'>'+plus+'</button></div></div>';
  }).join('');
  return '<section class="branch" aria-label="'+tree+'">'+heading+cells+'</section>';
 }).join('');
}
function drawPairs(x,code){
 const p=pet(),now=tier(x.awards),fit=route(learned()),staged=preview>=0;
 $('tier').textContent='Rank '+now+' / 5';
 $('steps').innerHTML=[0,...goals].map(g=>'<button data-key="step'+g+'" data-step="'+g+'" class="'+(g===goals[now-1]||(!g&&!now)?'active':g<=x.awards?'earned':'')+'" aria-label="Set '+qty(g,'medal')+'" aria-pressed="'+(g===(goals[now-1]||0))+'">'+g+'</button>').join('');
 $('medalInfo').textContent=now===5?'All five ranks earned.':qty(goals[now]-x.awards,'medal')+' until rank '+(now+1)+'. Bank medals at any bond.';
 $('pairStatus').textContent=fit>=0?(staged?'Current · ':'')+pairName(fit)+(now?' · Active':' · Needs a medal'):
  staged?'Your current build has no pair.':'Finish two branches at bond 12 and earn a medal to activate a perk.';
 $('routes').innerHTML=p.perks.map(([label],i)=>{
  const tag=preview===i?'Preview':fit===i?(now?'Active':'Fitted'):x.preset===i?'In progress':'';
  return '<button class="pair" data-key="pair'+i+'" data-pair="'+i+'" aria-pressed="'+(i===preview)+'">'+
   '<span class="bar"><b class="pairName">'+label+'</b><span class="pairTag">'+tag+'</span></span><span>'+pairTrees(i)+'</span><strong>'+
   (now?'':'First medal · ')+pairText(i,Math.max(1,now))+'</strong></button>';
 }).join('');
 $('fitActions').hidden=!staged;
 $('fitInfo').textContent=staged?'Replaces current ranks with '+qty(spent(code),'point')+'. '+
  (x.bond<12?'Reapply in game as bond rises.':now?'Perk included.':'First medal required for the perk.'):'A partial build works at any bond. Previewing spends nothing.';
}
function drawArt(x,code,q){
 const p=pet(),a=charged(id,code,x.bond,q);
 $('linkName').textContent='Link · '+p.link;
 $('linkHint').textContent=p.hint;
 const pair=p.affinity,bonus=q.link&&suits(p,q.school);
 $('cycleMatch').hidden=!pair;
 $('schoolMatch').dataset.active=String(!!bonus);
 const focus=pair?pair.choices.map(i=>schools[i]).join(' or '):'';
 $('schoolMatch').textContent=pair?
  (bonus?'Matched · '+pair.benefit+'.':focus+' · '+pair.benefit+'.')+
  (q.link?(bonus?'':' Base reply selected.'):' Check Link to preview.') :
  (q.link?'All eight spells trigger the same reply.':'Any spell works. Check Link to preview.');
 $('artStatus').textContent=a.ready?'Bond Art · '+sec(a.recovery)+' recovery':'Bond Art · Unlocks at bond 2';
 $('artName').textContent=p.art[0];
 $('artGuide').textContent=p.art[1];
 $('artBranches').innerHTML=p.trees.map((tree,i)=>{
  const points=spent(code,i),on=a.perks[i];
  const [pattern,reward]=p.techniques[i],ready=rank(code,i*5+4)>0;
  const panel='<span><b>'+(ready?'Technique ready':qty(6-points,'more point')+' to train')+'</b></span>'+
   '<b>'+pattern+'</b><br>'+reward;
  return '<div class="'+(on?'active':'')+'"><b>'+tree+'</b><span>'+(on?'Active · '+qty(points,'point'):qty(3-points,'more point')+' needed')+'</span>'+p.art[i+2]+panel+'</div>';
 }).join('');
 const gains=[];
 if(a.damage)gains.push(fmt(a.damage)+' damage');
 if(a.heal)gains.push('+'+fmt(a.heal)+' HP');
 if(a.guard)gains.push('+'+fmt(a.guard)+' shield');
 if(a.screen)gains.push('Block '+qty(a.screen,'bolt'));
 if(a.mana)gains.push('+'+fmt(a.mana)+' mana');
 if(a.mag)gains.push('+'+pct(a.mag)+' magazine');
 if(a.mend)gains.push(sec(a.mend)+' off Heal');
  if(a.nova)gains.push(sec(a.nova)+' off Nova');
 if(a.evade)gains.push(sec(a.evade)+' off Evade');
 $('artResult').textContent=!a.ready?'48 bond XP to unlock.':!a.inRange?'Move within '+p.call[0]+' m.':
  gains.join(' · ')||'No extra recovery needed now.';
 $('artLimits').textContent=a.ready&&a.inRange?[
  'Three sweeps. Counts approaching, unprotected bolts.',
  'Keep the gun you held at release. Each of the three hits can refill it if you have finished switching and reloading. Ammo shown before rounding.',
  'Totals assume you receive three pulses without spending resources.',
  'Shoot the marked target within '+a.window+'s. The estimate excludes the triggering shot.',
  'Up to '+qty(a.count,'foe')+' in this group. Each target can be struck once.',
  qty(a.count,'leap')+' · Chill for 3.5s. Ordinary foes freeze for 0.9s.',
  'Three strikes and '+qty(a.pulses,'fire pulse')+'. '+(q.laneHold?fmt(a.heat)+' fire damage included.':'Enable Stays in fire for direct lane damage.'),
  qty(a.count,'arc hit')+' · Soak for 3.5s. Soaked foes take 20% extra before caps.'+(a.lock?' Regular foes stunned for 0.4s.':''),
  'Two strikes · +'+pct(a.mark)+' mark for 4.2s. Armor increases initial damage by 18% before caps.',
  'Three siphons. '+(q.boss?'Boss resists blind.':'Blind for '+sec(a.blind)+'.'),
   'Three sweeps, one bolt each. A shield floor refreshes instead of stacking.'+(a.lock?' Stagger for '+sec(a.lock)+'.':''),
   qty(a.count,'bounce')+' · Soak for '+sec(a.soak)+(a.blind?' and blind for '+sec(a.blind)+'.':'.'),
   'Three dives · Chill for '+sec(a.chill)+'. Each hit refills the gun you held at release if it is still equipped and you have finished switching and reloading. Ammo shown before rounding.',
   'Two bites · Mark for +'+pct(a.mark)+' damage for 4.3s. Armor makes the mark stronger.',
   'Two strikes.'+(a.lock?' Pin for '+sec(a.lock)+'.':' Bosses resist the pin.'),
   qty(a.count,'dive')+' · The +15% mark moves to the last enemy that survives a dive and lasts '+sec(a.window)+'.',
   'Three punches · Mark +'+pct(a.mark)+' for 3.8s.'+(a.lock?' Stun for '+sec(a.lock)+'.':''),
   'Four pulses.'+(a.blind?' Blind for '+sec(a.blind)+'.':' Bosses resist the blind.'),
   'Three hits and '+qty(a.pulses,'fire pulse')+'. '+(q.laneHold?fmt(a.heat)+' fire damage included.':'Enable Stays in fire to include burn damage.'),
   qty(a.count,'arc hit')+' · Soak for '+sec(a.soak)+'. Wet foes take 25% extra before caps.',
 ][id-1]:'Change the bond or encounter to inspect your charged move.';
}
function draw(){
 const x=current(),code=shown(),p=pet(),q=situation(),a=simulate(id,code,x.awards,q);
 const focus=document.activeElement?.dataset?.key;
 document.documentElement.style.setProperty('--accent',colors[id-1]);
 for(const b of $('roster').children)b.setAttribute('aria-pressed',Number(b.dataset.pet)===id);
 if($('name').textContent!==p.name)$('portrait').src=portraits[id-1];
 $('watchPet').textContent='Watch '+p.name;
 $('watchSpell').setAttribute('aria-label','Watch '+schools[Number($('school').value)]);
 $('name').textContent=p.name;$('kind').textContent=p.kind;$('move').textContent=p.move;
 $('about').textContent=p.about;$('count').textContent=x.bond+' / 12';
 $('bond').value=x.bond;if(document.activeElement!==$('awards'))$('awards').value=x.awards;
 $('bondInfo').textContent=threshold(x.bond)+' XP · '+(x.bond===12?'Max bond':'Next at '+threshold(x.bond+1)+' XP');
 $('undo').disabled=preview<0&&!historyFor().length&&!drag;
 $('undo').textContent=preview>=0?'Cancel':'Undo';
 $('reset').disabled=!learned()||preview>=0;
 $('scenarioTitle').textContent=preview>=0?'Preview assist':'Try an assist';
 $('copy').textContent=preview>=0?'Copy preview':'Copy plan';
 drawTrees(x,code,a);drawPairs(x,code);forecast(a,q);drawArt(x,code,q);
 if(focus){
  const next=document.querySelector('[data-key="'+focus+'"]');
  if(next&&!next.disabled)next.focus({preventScroll:true});
  else if(/^(minus|tree)/.test(focus))document.querySelector('[data-key="learn'+focus.replace(/\D/g,'')+'"]')?.focus({preventScroll:true});
 }
}
function checklist(){
 const p=pet(),x=current(),code=shown(),which=route(code),grade=tier(x.awards);
 const list=['Fluxfall · '+p.name+' · '+p.move+(preview>=0?' · Preview':''),
  'Bond '+x.bond+' · '+spent(code)+' points used · '+qty(x.awards,'medal')+' · Pair rank '+grade];
 for(let t=0;t<3;t++){
  const line=[];
  for(let i=t*5;i<t*5+5;i++)if(rank(code,i))line.push(p.skills[i][0]+' '+rank(code,i)+'/'+cap(i));
  if(rank(code,t*5+4))line.push('Technique / '+p.techniques[t][0]+' / '+p.techniques[t][1]);
  if(line.length)list.push(p.trees[t]+' · '+line.join(' → '));
 }
 if(which!==-1)list.push(pairName(which)+' · '+(grade?pairText(which,grade):'Needs the first medal'));
 list.push('Spell link · '+p.link+' · '+p.hint);
 const link=situation();
 if(link.link)list.push('Cast '+schools[link.school]+' · '+(suits(p,link.school)?p.affinity.benefit:'Base reply'));
 if(p.affinity)list.push('Best matches · '+p.affinity.choices.map(i=>schools[i]).join(' or ')+' · '+p.affinity.benefit);
 if(x.bond>=2){
  const move=charged(id,code,x.bond,situation());
  list.push(p.art[0]+' · '+sec(move.recovery)+' recovery · '+p.art[1]);
  move.perks.forEach((on,i)=>{if(on)list.push(p.trees[i]+' · '+p.art[i+2])});
 }
 return list.join('\n');
}
function openPanel(key,summary){
 $(key).open=true;$(summary).focus({preventScroll:true});$(key).scrollIntoView({block:'start'});
}
function returnBuild(){
 $('roster').querySelector('[aria-pressed=true]').focus({preventScroll:true});
 $('roster').scrollIntoView({block:'start'});
}
$('jumpTop').onclick=()=>{window.scrollTo(0,0);$('roster').children[id-1].focus({preventScroll:true})};
for(const [key,section] of [['jumpProfile','move'],['jumpPairs','pairTitle'],['jumpTrees','treeTitle']]){
 $(key).onclick=()=>{$(section).focus({preventScroll:true});$(section).scrollIntoView({block:'start'})};
}
function focusSkill(i){
 document.querySelector('[data-key="learn'+i+'"]')?.focus();
}
function reviewResult(){
 const panel=document.querySelector('.pairPanel');
 if(panel.getBoundingClientRect().bottom>innerHeight)$('fitActions').scrollIntoView({block:'nearest'});
}
$('roster').innerHTML=pets.map((p,i)=>'<button data-pet="'+(i+1)+'" aria-pressed="false"><img alt="" src="'+portraits[i]+'"><span><b>'+p.name+'</b><small>'+p.kind+'</small></span></button>').join('');
$('roster').onclick=e=>{const b=e.target.closest('[data-pet]');if(b)selectPet(+b.dataset.pet)};
$('trees').onclick=e=>{
 const b=e.target.closest('button[data-action]');
 if(!b||b.disabled)return;
 manual(+b.dataset.id,b.dataset.action);
};
$('routes').onclick=e=>{
 const b=e.target.closest('button[data-pair]');
 if(b){pickPair(+b.dataset.pair);if(preview>=0)reviewResult()}
};
$('steps').onclick=e=>{
 const b=e.target.closest('button[data-step]');
 if(b)adjust('awards',+b.dataset.step,true);
};
for(const key of ['bond','awards']){
 $(key).oninput=e=>{if(e.target.value!=='')adjust(key,+e.target.value)};
 $(key).onchange=e=>{adjust(key,+e.target.value,true);e.target.value=current()[key]};
}
$('reset').onclick=()=>{
 if(preview>=0){cancel();return}
 if(learned())edit(0,'Cleared all three branches. Bond and medals kept. Undo restores your points.');
};
$('undo').onclick=undo;
$('fit').onclick=()=>{
 const selected=preview;fit();if(selected>=0)document.querySelector('[data-pair="'+selected+'"]').focus({preventScroll:true});
};
$('cancel').onclick=()=>{
 const selected=preview;cancel();if(selected>=0)document.querySelector('[data-pair="'+selected+'"]').focus({preventScroll:true});
};
$('copy').onclick=async()=>{
 const text=checklist();
 try{await navigator.clipboard.writeText(text);tell('Copied '+pet().name+'’s checklist.')}
 catch{
  tell('Select the checklist and copy with Ctrl + C or your device’s Copy action.');
  const el=$('guide');el.value=text;el.hidden=false;el.rows=6;el.focus();el.select();
 }
};
schools.forEach((label,i)=>$('school').add(new Option(label,i)));
$('school').onchange=()=>{$('link').checked=true;draw()};
$('cycleMatch').onclick=()=>{
 const pair=pet().affinity;
 if(!pair)return;
 const [left,right]=pair.choices;
 $('school').value=String(Number($('school').value)===left&&$('link').checked?right:left);
 $('link').checked=true;draw();
};
$('scenario').onchange=e=>useSituation(e.target.value);
for(const key of controls){
 const el=$(key);
 if(key==='link'){el.onchange=draw;continue}
 el.oninput=()=>{$('scenario').value='custom';draw()};
 el.onchange=()=>{if(el.type!=='checkbox')el.value=situation()[key];$('scenario').value='custom';draw()};
}
$('help').onclick=$('tips').onclick=()=>openPanel('rules','ruleTitle');
$('conditions').onclick=()=>openPanel('lab','labTitle');
$('back').onclick=returnBuild;
$('restore').onclick=()=>useSituation('lane');
__MEDIA__
document.addEventListener('keydown',e=>{
 if(film.open())return;
 if(e.defaultPrevented||e.altKey||e.target.matches('select,input,textarea'))return;
 const key=e.key.toLowerCase(),dx=Number(key==='arrowright')-Number(key==='arrowleft'),dy=Number(key==='arrowdown')-Number(key==='arrowup');
 if(e.ctrlKey||e.metaKey){
  if(key==='z'&&!e.shiftKey){e.preventDefault();if(!e.repeat)undo()}
  return;
 }
 if(key==='j'){e.preventDefault();if(!e.repeat)film.start();return}
 const target=e.target.dataset;
 if(key==='escape'&&preview>=0){e.preventDefault();$('cancel').click();return}
 if(key==='q'||key==='e'||target.pet&&(dx||dy)){
  e.preventDefault();
  const row=getComputedStyle($('roster')).gridTemplateColumns.split(' ').length;
  selectPet(id+(key==='q'?-1:key==='e'?1:dx||dy*row));
  $('roster').children[id-1].focus();return;
 }
 if(target.pair!==undefined&&(dx||dy)){
  e.preventDefault();
  const next=(+target.pair+3+(dx||dy))%3;
  if(preview!==next)pickPair(next);
  $('routes').children[next].focus();return;
 }
 if(target.action&&preview<0){
  const i=+target.id;
  if(dx||dy){e.preventDefault();focusSkill(((Math.floor(i/5)+3+dx)%3)*5+(i%5+5+dy)%5)}
   if(key==='r'&&target.action!=='tree'){e.preventDefault();if(!e.repeat)manual(i,'refund')}
 }
});
// A browser may expose a controller only after the first button press.
// Arm on a neutral sample every time focus, controller or visibility changes.
(function attachPad(){
 if(!navigator.getGamepads)return;
 const bar=$('padGuide');
 const labels=['Trees','Pairs','Bond','Medals','Assist','Spell'];
 let zone=0,skill=0,pair=0,active=null,armed=false,last='',next=0,frame=0;
 function hide(){
  bar.hidden=true;
  document.documentElement.classList.remove('padOn');
 }
 function reset(){
  active=null;armed=false;last='';next=0;hide();
 }
 function jump(){
  const button=zone===0?document.querySelector('[data-key="learn'+skill+'"]'):
   zone===1?document.querySelector('[data-pair="'+pair+'"]'):
   $([null,null,'bond','awards','scenario','school'][zone]);
  if(!button)return;
  bar.hidden=false;
  document.documentElement.classList.add('padOn');
  const action=['A Learn · X Refund · Y Preview','A '+(preview<0?'Preview':'Apply')+' · B Back',
   '← → Adjust · A Trees','← → Adjust · ↑ ↓ ±10','← → Scenario · A Conditions','← → Choose · A Link · Y Match'][zone];
  bar.textContent=pet().name+' · '+labels[zone]+'   /   '+action+'   /   LT RT Tab · LB RB Pet · R3 Film';
  button.focus({preventScroll:true});button.scrollIntoView({block:'center',inline:'nearest'});
 }
 function act(key){
  if(film.open()){film.act(key);return}
  if(key==='film'){film.start(zone===5?'spell':'pet');return}
  if(key==='menu'){$('help').click();hide();return}
  if(key==='view'){undo();jump();return}
  if(key==='lb'||key==='rb'){
   selectPet(id+(key==='lb'?-1:1));
  }else if(key==='lt'||key==='rt'){
   cancel();zone=(zone+(key==='rt'?1:5))%6;
  }else if(key==='back'){
   if(preview>=0)cancel();
   else {zone=0;returnBuild();hide();return}
  }else if(key==='y'&&zone===5){
   if(pet().affinity)$('cycleMatch').click();else $('link').click();
  }else if(key==='y'){
   zone=1;if(preview>=0)pair=(preview+1)%3;pickPair(pair);
  }else if(key==='accept'){
   if(zone===0)manual(skill,'learn');
   else if(zone===1){if(preview===pair)fit();else pickPair(pair)}
   else if(zone===4){$('conditions').click();hide();return}
   else if(zone===5)$('link').click();
   else zone=0;
  }else if(key==='x'){
   if(zone===0)manual(skill,'refund');else undo();
  }else{
   const dx=Number(key==='right')-Number(key==='left'),dy=Number(key==='down')-Number(key==='up');
   if(zone===0)skill=((Math.floor(skill/5)+dx+3)%3)*5+(skill%5+dy+5)%5;
   else if(zone===1){
    pair=(pair+3+(dx||dy))%3;
    if(preview>=0&&pair!==preview)pickPair(pair);
   }else if(zone===2)adjust('bond',current().bond+(dx||-dy),true);
   else if(zone===3)adjust('awards',current().awards+(dx||-10*dy),true);
   else if(zone===4){
    const modes=Object.keys(scene);
    useSituation(modes[(Math.max(0,modes.indexOf($('scenario').value))+(dx||dy)+modes.length)%modes.length]);
   }else{
    $('school').value=String((Number($('school').value)+schools.length+(dx||dy))%schools.length);
    $('school').onchange();
   }
  }
  jump();
 }
 function poll(now){
  frame=0;
  if(document.hidden){reset();return}
  let pads;
  try{pads=Array.from(navigator.getGamepads()).filter(p=>p&&p.connected!==false&&p.mapping==='standard')}
  catch{reset();return}
  if(!pads.length){reset();return}
  frame=requestAnimationFrame(poll);
  if(!document.hasFocus()){if(active!==null)reset();return}
  const pad=pads.find(p=>p.index===active)||pads[0];
  if(active!==pad.index){reset();active=pad.index}
  const pressed=i=>pad.buttons[i]&&(pad.buttons[i].pressed||pad.buttons[i].value>.66);
  const keys=['accept','back','x','y','lb','rb','lt','rt','view','menu','','film','up','down','left','right'];
  const horizontal=pad.axes[0]||0,vertical=pad.axes[1]||0;
  const stick=Math.max(Math.abs(horizontal),Math.abs(vertical))<.58?'':Math.abs(horizontal)>Math.abs(vertical)?
    (horizontal>0?'right':'left'):(vertical>0?'down':'up');
  const action=keys.find((v,i)=>v&&pressed(i))||stick;
  if(!armed){
   if(!action&&Math.abs(pad.axes[3]||0)<.38)armed=true;
   return;
  }
  if(!film.open()&&Math.abs(pad.axes[3]||0)>.46)window.scrollBy(0,Math.round(pad.axes[3]*12));
  if(!action){last='';return}
  if(action===last){
   if(now<next||!['up','down','left','right'].includes(action))return;
   next=now+184;
  }else{
   if(last){armed=false;last='';return}
   next=now+425;last=action;
  }
  act(action);
 }
 function wake(){if(!frame&&!document.hidden)frame=requestAnimationFrame(poll)}
 window.addEventListener('gamepadconnected',()=>{reset();wake()});
 window.addEventListener('gamepaddisconnected',()=>{reset();wake()});
 window.addEventListener('blur',reset);
 window.addEventListener('focus',()=>{reset();wake()});
 window.addEventListener('pointerdown',hide);
 document.addEventListener('visibilitychange',()=>{reset();wake()});
 document.addEventListener('keydown',hide);
 wake();
})();
useSituation('lane');
tell('Start with an empty build, or preview a finisher pair. Pick any bond to see the available points.');
</script></body></html>
'''


if __name__ == '__main__':
    page = render()
    DEST.parent.mkdir(parents=True, exist_ok=True)
    DEST.write_bytes(page)
    print('Wrote', DEST, len(page), 'bytes')
