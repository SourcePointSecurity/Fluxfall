"""Generate the offline operator planner. Python 3.10+ and standard library only."""
import base64, json, hashlib, re
from pathlib import Path
from FlightBench import profiles
from CrewFilms import table
if not __debug__:
    raise SystemExit('Run without -O to check the game data.')
here=Path(__file__).resolve().parent
staged=here.name=="Planner"
project=here.parents[2] if staged else here.parent
base=here.parent/"Runtime" if staged else project
src=base/"Source/Flux"
dest=here/"Crew.html" if staged else project/"Previews/Crew.html"
hashes={}
def text(name):
    value=(src/name).read_text(encoding='utf-8-sig')
    hashes[name]=hashlib.sha256(value.encode()).hexdigest()
    return value
def strings(s):
    return re.findall(r'TEXT\("([^"]+)"\)',s)
def section(s,start,end):
    return s.split(start,1)[1].split(end,1)[0]
def chunks(seq,n):
    return [seq[i:i+n] for i in range(0,len(seq),n)]
h=text("Hero.h")
p=text("CrewPanel.cpp")
rules=text("CrewRules.h")
names=strings(section(h,'Name(int H)','static_assert'))
powers=strings(section(h,'Power(int H)','static_assert'))
talents=strings(section(h,'Talent(int H','static_assert'))
effects=strings(section(h,'Effect(int H','static_assert'))
common=chunks(strings(section(p,'Shared[]={','};')),2)
styles=chunks(chunks(strings(section(p,'Styles[][2]={','};')),2),2)
count=int(re.search(r'constexpr int Count=(\d+)',rules)[1])
assert len(names)==len(set(names))==len(powers)==len(styles)==count
assert len(talents)==len(effects)==count*6 and len(common)==4
indices=dict(re.findall(r'(\w+)=(\d+)',re.search(r'constexpr int Tern=[^;]+;',rules)[0]))
assert all(names[int(i)]==key.upper() for key,i in indices.items())
portrait_files=strings(section(p,'const TCHAR* Files[]={','};'))
assert len(portrait_files)==len(set(portrait_files))==len(names)
assert all(re.fullmatch('[A-Za-z0-9]+[.]png',n) for n in portrait_files)
def portrait(name):
    file=portrait_files[names.index(name.upper())]
    for root in [base,project]:
        f=root/'Content/Portraits'/file
        if f.is_file():
            data=f.read_bytes()
            assert data[:8]==b'\x89PNG\r\n\x1a\n'
            return "data:image/png;base64,"+base64.b64encode(data).decode()
    raise FileNotFoundError(name)
crew=[dict(name=n,power=powers[i],talents=list(zip(talents[i*6:i*6+6],effects[i*6:i*6+6])),options=common+styles[i]) for i,n in enumerate(names)]
# Read gates, effects and finishers directly from the in-game path tables.
paths=text("PathRules.h")
catalog=text('PathCatalog.h')
tree=text('PathTree.h')
goal=dict(re.findall(r'case EGoal::(\w+):return TEXT\("([^"]+)"\)',paths))
gift=dict(re.findall(r'case EGift::(\w+):return TEXT\("([^"]+)"\)',paths))
gates_by_row=list(map(int,re.search(r'Need\[Rows\]=\{([0-9,]+)\}',paths)[1].split(',')))
weights=list(map(int,re.search(r'Weight\[3\]=\{([0-9,]+)\}',paths)[1].split(',')))
path_spec={k:int(v,0) for k,v in re.findall(r'(\w+)=(0x[\da-fA-F]+|\d+)',re.search(r'constexpr int Heroes=[^;]+;',paths)[0])}
assert path_spec==dict(Heroes=count,Rows=4,Nodes=8,ActionRow=3,Alternate=0x2D00)
assert weights==[1,3,9] and gates_by_row==[2,8,18,2]
# Saved row order remains opening, style, finish, action. The action is a
# checked flag and appears second in the actual tree, not a fourth digit.
assert 'StageRow(int At){return At==1?ActionRow:At==2?1:At==3?2:0;}' in paths
path_data=dict(tag=path_spec['Alternate'],level=gates_by_row,weights=weights,order=[0,3,1,2])
deck=section(paths,'inline constexpr FHero Deck[]={','static_assert').strip().removesuffix('};').strip()
records=deck.split('\n  {TEXT(')
second=chunks(strings(section(catalog,'FAlternative Second[Heroes]={','};')),4)
routes=re.findall(r'\{\{([12],[12],[12])\},\{([12],[12],[12])\},TEXT\("([^"]+)"\)\}',section(tree,'FPair Routes[]={','};'))
assert len(records)==len(crew)==len(second)==len(routes) and all(len(row)==4 for row in second)
assert len({row[0] for row in second})==count
for i,raw in enumerate(records):
    match=strings(raw if not i else '{TEXT('+raw)
    assert len(match)==9
    opening=re.findall(r'EGoal::(\w+),(\d+)',raw)
    benefits=re.findall(r'EGift::(\w+)',raw)
    closing=re.findall(r'EGoal::(\w+),EGift::',raw)
    assert len(opening)==len(closing)==2 and len(benefits)==4
    why=[goal[k]+(' ×'+n if int(n)>1 else '') for k,n in opening]
    why.extend(gift[k] for k in benefits[:2])
    why.extend(goal[k]+' → '+gift[benefits[2+j]] for j,k in enumerate(closing))
    standard=' '.join(match[1:3])
    alt,short,effect,detail=second[i]
    options=list(zip(match[3:],why))+[(match[0],standard),(alt,effect+' '+detail)]
    codes=[sum(int(k)*w for k,w in zip(row.split(','),weights))|(path_data['tag'] if side else 0)
           for side,row in enumerate(routes[i][:2])]
    assert len(options)==8 and match[0]!=alt
    crew[i]['path']=dict(power=match[0],effect=standard,choices=options,suggest=codes,summary=[routes[i][2],short])
# The Operator board has its own shard gates and a unique signature in slot 12.
training=text('TalentRules.h')
deck=text('TalentDeck.cpp')
def rows(s,start):
    return [list(map(int,re.findall(r'\d+',x))) for x in re.findall(r'\{([^{}]*)\}',section(s,start,'};'))]
thresholds=rows(training,'int Gates[Pages][Limit]={')[1]
recipes=rows(training,'int Routes[3][Limit]={')
lanes=chunks(strings(section(deck,'Lanes[][Width]={','};')),3)[3]
nodes=chunks(chunks(strings(section(deck,'Choices[][Nodes]={','};')),2),15)[3]
keys=chunks(strings(section(deck,'FNote Key[]={','};')),2)
assert lanes==['Signature','Safety','Momentum'] and nodes[12][0]=='Signature'
assert len(keys)==count and len(nodes)==15 and len(thresholds)==10
assert len(recipes)==3 and all(len(route)==len(thresholds) for route in recipes)
# Extract cast rewards rather than keeping a second set of signature values.
def bonuses(calls):
    parts=re.findall(r'(\w+)\(F(?:\.(\w+))?,([\d.]+)f?\);',calls)
    assert parts and len(parts)==calls.count(';'),calls
    return [[target if kind=='Cut' else kind,float(value)] for kind,target,value in parts]
specials={int(m[1]):bonuses(m[2]) for m in re.finditer(r'case (\d+):(.+?)break;',section(deck,'void Signature(','void Evolve('))}
assert len(specials)==count
for i,c in enumerate(crew):
    c['signature']=keys[i]
    c['special']=specials[i]
rewards=section(section(deck,'void Activated(','case Spell:'),'case Operator:','break;')
on_cast={int(i):bonuses(calls) for i,calls in re.findall(r'if\(Has\(B,(\d+)\)\)\{([^}]+)\}',rewards) if i!='12'}
assert sorted(on_cast)==[0,1,2,5,7,8,9,11,13,14]
board=dict(gates=thresholds,routes=recipes,lanes=lanes,nodes=nodes,cast=on_cast)
# Keep the original switch expressions and utility thresholds in the shipped preview.
def js(s):
    s=re.sub(r'(?<=[\d.])f\b','',s)
    s=re.sub(r'\b(?:const )?(float|bool) ', 'const ',s)
    return re.sub(r'case ([A-Za-z]\w*):',lambda m:'case '+indices[m[1]]+':',s).replace('S.Rank(', 'rank(')
switch=js(section(rules,'switch(H)','return S;')).strip()
utility=js(section(rules,'if(!Valid(S.Hero))return U;','return U;')).strip()
budget=js(section(rules,'constexpr int Budget(int Shards){return ',';'))
cool=js(section(rules,'constexpr float CooldownFromRank(int R){return ',';'))
gates=js(section(rules,'constexpr int Requires(int Row){return ',';'))
defaults={k:float(v.replace('f','')) for k,v in re.findall(r'(\w+)=(-?[\d.]+f?)\b',section(rules,'float Cooldown=','float Stamp='))}
assert len(defaults)==18 and 'U.Shield' in utility
assert sorted(map(int,re.findall(r'case (\d+):',switch)))==list(range(22))
drive=profiles(text,strings,section,crew,p)
movies=table(count,dest)
firefly=text('FireflyRules.h')
period=js(section(firefly.split('float Period(float Interval)',1)[1],'return ',';'))
grace=js(section(firefly,'float Grace=',';'))
max_targets=int(section(text('SunprintRules.h'),'int MaxTargets=',';'))
def impact(method,operator):
    eq=section(section(rules,'float '+method+'Damage(','}'),'return Hero=='+operator+'?',':0.f;')
    return js(re.sub(r'\b(Hit|Capacity|Shots)\b',r's.\1',eq))
hits=dict(FOX=impact('Fox','Rill'),PEAL=impact('Peal','Orris'),RAY=impact('Ray','Suri'),JET=impact('Jet','Kest'))
# Roster in one script, original unmodified PNG bytes in a separate JSON island.
template=r'''<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; img-src data:; media-src 'self' file:">
<title>Fluxfall · Operator workshop</title>
<style>
:root{color-scheme:dark;--ice:#83efda;--accent:#72daff;--muted:#a2b8c8;--ink:#081018;--line:#2a3a48;--panel:#101d29;--pad:clamp(12px,1.3vw,24px)}
*{box-sizing:border-box}
body{margin:auto;padding:18px 2vw;max-width:1660px;font:clamp(14px,1vw,17px)/1.35 "Segoe UI",Arial,sans-serif;background:radial-gradient(ellipse at 25% 30%,#102a38,transparent 60%),#060d14;color:#f2f7fb}
button,input,select{font:inherit;accent-color:var(--accent)}
button,input,select,summary{cursor:pointer}
button,input[type=number],select{color:inherit;background:#142331;border:1px solid #314455;border-radius:5px;padding:.42em .75em}
button:hover:not(:disabled),summary:hover{border-color:var(--accent);color:white;background:#213747}
button:active{transform:translateY(1px)}
:focus-visible{outline:3px solid #ffe49a;outline-offset:3px;z-index:2}
button:disabled{cursor:default;opacity:.48}
h1,h2,p{margin:0}
h1,h2,.portrait strong{font-family:"Arial Narrow","Segoe UI",sans-serif;letter-spacing:-.035em;line-height:1.1}
h1{font-size:1.6em} h2{font-size:1.34em}
.row,header,.tools,.actions,.bar,.status{display:flex;align-items:center;gap:10px;flex-wrap:wrap}
header,.bar{justify-content:space-between}
.brand,.tag,small,dt,.role,.unlock{font-weight:700;font-size:.79em;letter-spacing:.095em;text-transform:uppercase}
.brand{color:var(--ice);letter-spacing:.19em}
.mark{width:26px;height:26px;background:var(--ice);clip-path:polygon(24% 0,100% 0,83% 24%,40% 24%,34% 39%,72% 39%,56% 63%,26% 63%,14% 100%,0 100%)}
.tag{color:var(--muted)}
#roster{display:grid;grid-template-columns:repeat(12,minmax(0,1fr));gap:6px;margin:18px 0 14px}
#roster button{min-width:0;display:flex;justify-content:center;align-items:center;gap:7px;padding:0 6px 0 0;overflow:hidden;color:#c6d4df;font-size:.88em;font-weight:800;letter-spacing:.04em}
#roster img{width:40%;height:55px;object-fit:cover;object-position:center 22%;margin-right:auto}
#roster button[aria-pressed=true]{background:var(--accent);color:var(--ink);border-color:var(--accent)}
#roster button span{margin:auto}
.tools{justify-content:space-between;background:#0c1823;border:1px solid var(--line);padding:10px var(--pad);border-radius:8px}
input[type=range]{width:clamp(100px,14vw,245px);margin:0}
input[type=number]{width:5em;padding:.3em}
#count{color:var(--accent);font-size:1.16em;font-weight:800}
#shardInfo{color:var(--muted);font-size:.88em}
main{margin-top:14px;display:grid;grid-template-columns:.83fr 1.08fr 1.09fr;gap:14px;align-items:stretch}
.panel{border:1px solid var(--line);border-radius:9px;padding:var(--pad);background:linear-gradient(160deg,#132433 0%,#0d1925 56%);min-width:0}
.portrait{margin:calc(-1 * var(--pad));margin-bottom:var(--pad);height:clamp(148px,13vw,215px);position:relative;overflow:hidden;border-radius:8px 8px 0 0;background:linear-gradient(100deg,#06121e,#0d252f)}
.portrait img{position:absolute;right:0;width:77%;height:100%;object-fit:cover;object-position:center 28%;mask-image:linear-gradient(90deg,transparent,black 48%)}
.portrait>div{position:absolute;bottom:0;padding:var(--pad);background:linear-gradient(0deg,#06121ef7,transparent);width:100%;text-shadow:0 1px 10px black}
.portrait strong{display:block;font-size:clamp(30px,3vw,50px);font-weight:900}
.role,.accent,.unlock,.pair b{color:var(--accent)}
#power{font-weight:700;font-size:1.15em}
#cool{color:var(--accent);font-weight:700}
#summary,.muted,.node span,.pair span,.assist,dt{color:var(--muted)}
#summary{margin-top:6px;min-height:2.7em}
dl{display:grid;grid-template-columns:1fr 1fr;margin:12px 0;gap:10px}
dl div{border-top:1px solid var(--line);padding-top:7px}
dd{margin:0;font-size:1.22em;font-weight:700}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-top:12px}
.node,.pair{min-width:0;position:relative;text-align:left;padding:.7em .78em;display:flex;flex-direction:column;gap:5px}
.node{min-height:7.2em}
.node b,.pair b{font-size:1.02em}
.node span,.pair span{font-size:.94em;line-height:1.28}
.node[aria-disabled=true],.pair[aria-disabled=true]{background:#0c1822;border-color:#243344}
.node[aria-disabled=true] b,.pair[aria-disabled=true] b{color:#a0adba}
.node[data-on=true],.pair[aria-pressed=true]{border-color:var(--accent);background:color-mix(in srgb,var(--accent) 10%,#0b1922)}
.node footer{display:flex;gap:6px;align-items:center;margin-top:auto;align-self:stretch;color:var(--accent);font-weight:700;font-size:.87em}
.node i{height:5px;width:19%;display:block;background:#405361}
.node i.on{background:var(--accent)}
.node footer em{margin-left:auto;font-style:normal}
.node:nth-child(-n+4):after{content:"";height:10px;bottom:-11px;width:2px;background:#395365;position:absolute;left:50%}
.node[data-on=true]:after{background:var(--accent)}
.pair[aria-pressed=true] b:before{content:"✓ ";font-weight:700}
.choiceHead{display:flex;justify-content:space-between;align-items:center;margin-top:10px;font-size:.91em}
.unlock{font-size:.84em}
.choiceHead button,.link{color:var(--accent);background:transparent;border-color:transparent;padding:.18em .3em;font-size:.92em}
#pairs .grid{margin-top:4px;gap:7px}
.pair{font-size:.96em;min-height:6.3em}
.assist{margin:10px 0;font-size:.92em}
#presets{display:flex;gap:6px;margin:12px 0 8px}
#presets button{flex:1;padding:.43em .35em;font-weight:700;font-size:.93em}
#presets button[aria-pressed=true]{color:var(--ink);background:var(--accent)}
#purpose{font-size:.92em;line-height:1.34}
#remaining{color:var(--accent)}
#result{font-weight:600;color:var(--ice)}
#scenario{border-top:1px solid var(--line);margin:.7em 0;padding-top:.6em}
#scenario label{display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:6px;margin:.45em 0;font-size:.95em}
#scenario #situation{justify-content:start}
#scenario input[type=range]{order:3;flex-basis:100%;width:100%;height:18px}
#scenario output{font-weight:750;color:var(--accent)}
#scenario select{padding:.2em .55em}
#scenario small,#trainingTitle,#trainingCount{color:var(--accent)}
#roster button,#presets button,.node,.pair,#board button{touch-action:manipulation}
.boardGrid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:8px;margin:10px 0}
#board button{position:relative;font-size:.95em}
#board .pair{min-height:4.8em}
#board .pair:nth-last-child(-n+3){border-top:3px solid #eeb978}
#board .pair[aria-pressed=true]{border-color:var(--accent)}
#board .pair span{font-size:.97em}
#board .pair[data-preview=learn]{outline:2px dashed var(--ice);outline-offset:-4px}
#board .pair[data-preview=refund]{outline:2px dashed #ff958f;outline-offset:-4px}
#board .pair:focus-visible{outline:3px solid #ffe49a;outline-offset:2px}
#board .pair[data-preview=learn] b:before{content:"+ "}
#board .pair[data-preview=refund] b:before{content:"− ";color:#ff958f}
#training .bar{margin:10px 0}
#lanes button{font-weight:700;padding:.6em .35em}
#lanes button[aria-pressed=true]{background:var(--accent);color:var(--ink)}
#trainingEffect{font-weight:600;color:var(--ice)}
#trainingNotice{min-height:1.4em;color:#ffdb99}
#trainingNotice:empty:before{content:"Hover or focus a node to see which skills change."}
.status{margin:12px 0;padding:12px var(--pad);border:1px solid var(--line);border-radius:7px;background:#0c1822;justify-content:space-between}
.status label{display:flex;align-items:center;gap:6px}
#feedback{min-height:1.3em;margin-top:10px;color:#ffdb99;font-size:.92em}
details{margin:12px 0;padding:10px 12px;border:1px solid var(--line);border-radius:7px}
summary{font-weight:600;color:var(--ice)}
details p{margin-top:10px;color:#c6d6e1}
#guide{width:100%;font-family:monospace;margin:.65em 0;padding:.5em}
@media(min-width:1060px) and (max-height:850px){
body{font-size:14px;padding:10px 1.5vw;--pad:12px}
#roster{margin:10px 0}#roster img{height:41px}.tools{padding:6px 12px}
main{gap:10px;margin-top:10px}.portrait{height:134px}.node{min-height:6em}.pair{min-height:5.55em}.node,.pair{padding:.5em .61em;gap:3px}
#pairs .choiceHead{margin-top:5px}.assist{margin:6px 0}#summary{margin-top:4px}dl{gap:6px;margin:7px 0}.status{padding:7px 12px;margin:8px 0}
#scenario{margin:.4em 0;padding-top:.3em}
#scenario label{margin:.27em 0}
#scenario #payload,#scenario #targetRow{display:grid;grid-template-columns:1.32fr 1fr 3.35em}
#scenario input[type=range]{order:0;min-width:0}
#scenario output{text-align:right}
}
@media(max-width:1059px){#roster img{height:48px}main{grid-template-columns:1fr 1fr}.profile{grid-column:1/-1;display:grid;grid-template-columns:34% 1fr;gap:20px}.portrait{height:auto;margin:calc(-1 * var(--pad)) 0 calc(-1 * var(--pad)) calc(-1 * var(--pad));border-radius:8px 0 0 8px}.portrait img{width:100%}#scenario{display:grid;grid-template-columns:1fr 1fr;column-gap:15px}#scenario small{grid-column:1/-1}}
@media(min-width:1031px) and (max-width:1599px){#roster img{height:38px}}
@media(min-width:1031px) and (max-width:1600px){#roster button{gap:3px;letter-spacing:0;padding-right:3px;font-size:12px}#roster img{width:34%}}
[hidden]{display:none!important}
@media(max-width:1030px){#roster{grid-template-columns:repeat(6,1fr)}#roster button{font-size:12px;gap:4px}#roster img{width:34%;height:38px}}
@media(max-width:670px){#roster{grid-template-columns:repeat(4,minmax(0,1fr))}body{padding:14px}main,.profile,#scenario{display:block}.panel{margin-bottom:12px}.portrait{height:205px;margin:calc(-1 * var(--pad));margin-bottom:12px}#roster button{display:block;padding:0 0 4px;font-size:.78em}#roster img{width:100%;height:46px}.actions,.tools{gap:5px}.tag{font-size:.69em}.grid{gap:6px}.node,.pair{padding:.55em}.status label{justify-content:space-between;width:100%}.boardGrid{gap:5px}#board .pair{overflow-wrap:anywhere;padding:.45em;font-size:.91em}#lanes button{padding:.6em .18em;font-size:.86em}.tools button{padding:.55em .45em}}
@media(max-width:370px){#roster{grid-template-columns:repeat(3,minmax(0,1fr))}#lanes button{font-size:.78em}.node,.pair{overflow-wrap:anywhere}}
#pathGrid{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:12px;padding:12px 0}
#pathGrid select{width:100%;margin:.4rem 0;min-width:0}
#pathGrid select:disabled{cursor:default;color:var(--muted)}
#pathGrid label{display:block;color:var(--muted)}
#pathGrid p{color:var(--accent);margin:.15rem 0}
#routeBody{margin:.5rem 0}
#pathBuilds{margin-top:.6rem}
#pathBuilds .pair{min-height:4.5em}
#pathBuilds button:disabled{opacity:.7}
#pathBuilds span{color:var(--muted)}
@media(max-width:960px){#pathGrid{grid-template-columns:1fr 1fr}}
@media(max-width:570px){#pathGrid,#pathBuilds{grid-template-columns:1fr}}
@media(min-width:1600px){#roster button{font-size:12px;letter-spacing:0;gap:4px;padding-right:3px}#roster img{width:44px;height:44px}}
#roster button{font-weight:700}#roster img{height:40px}
@media(min-width:1031px) and (max-width:1450px){#roster{grid-template-columns:repeat(8,minmax(0,1fr));max-height:150px;overflow-y:auto;scrollbar-width:thin}}
@media(max-width:1030px){#roster{max-height:155px;overflow-y:auto;scrollbar-width:thin}}
#watchPower{position:absolute;right:10px;bottom:13px;display:inline-flex;align-items:center;gap:6px;font-weight:650;background:#aafbec;color:#072936;border:1px solid #eafff9;padding:7px 10px;box-shadow:0 0 0 3px #091b28c0}
#watchPower:hover{background:#e9fffb}
#pilotMovie{color:var(--ink);border:1px solid #38566e;border-radius:12px;background:#0b1722;color:#e2faf6;padding:16px;width:min(980px,96vw);max-height:96vh;overscroll-behavior:contain}
#pilotMovie::backdrop{background:#010712dd}
#pilotMovie .movieBar{display:flex;align-items:center;justify-content:space-between;gap:9px;flex-wrap:wrap}
#pilotMovie video{width:100%;height:auto;max-height:59vh;display:block;background:#05111d;margin:12px auto;border-radius:5px}
#pilotMovie #filmName{color:var(--accent);font-weight:800;letter-spacing:.07em;white-space:pre-wrap}
#pilotPlay{background:#aafbea;color:#072936;min-width:72px}
#pilotMovie p{margin:10px 0 0}#pilotMovie .assist{font-size:.91em}#filmTitle{font-size:1.4em;margin-left:10px}
@media(min-width:1059px) and (max-width:1220px){#watchPower{right:6px;font-size:12px;padding:5px;bottom:9px}.portrait strong{font-size:26px}}
@media(min-width:671px) and (max-width:1059px){.portrait>div{padding-bottom:calc(var(--pad) + 48px)}#watchPower{left:var(--pad);right:auto;bottom:var(--pad)}}
@media(max-width:390px){#watchPower{font-size:11px}.portrait strong{font-size:26px}#roster button{font-size:10px}}
</style></head>
<body><header><div class="row"><div class="mark"></div><span class="brand">Fluxfall</span><h1>Operator planner</h1></div>
<div class="row"><span class="tag">Offline preview · No save access</span><button id="help">Controls &amp; rules</button></div></header>
<nav id="roster" aria-label="Operators"></nav>
<section class="tools" aria-label="Build controls"><div class="row"><label for="shards">Earned shards</label><input id="shards" type="range" min="0" max="20" value="9" step="1"><output id="count" for="shards">9</output><span id="shardInfo"></span></div><div class="actions"><button id="goTrain">Training</button><button id="undo">Undo</button><button id="reset">Reset operator</button><button id="share">Copy build</button></div></section>
<main>
<section class="panel profile" aria-label="Power preview"><div class="portrait"><img alt="" id="portrait"><div><span class="role" id="role"></span><strong id="name"></strong></div><button id="watchPower" aria-haspopup="dialog" title="See the operator in action · Y on controller">&#9654; Watch power</button></div>
<div><div class="bar"><h2 id="power"></h2><span id="cool"></span></div><p id="summary"></p>
<dl id="stats"></dl>
<div id="scenario" hidden>
<small>Try a cast</small>
<label id="payload"><span id="payloadLabel"></span><input id="amount" type="range" min="0" max="12" value="12" step="1"><output id="reading" for="amount"></output></label>
<label id="targetRow" hidden>Foes in reach<input id="targets" type="range" min="0" max="6" value="1" step="1"><output id="targetCount" for="targets"></output></label>
<label id="spellRow" hidden>Spells cast<select id="spells"><option value="0">None</option><option value="1" selected>One</option><option value="2">Two</option></select></label>
<label id="tempoRow" hidden>Gun interval (s)<input id="interval" type="number" min="0.01" max="4" step="0.01" value="0.5"></label>
<label id="situation" hidden><input type="checkbox" id="variant"><span id="situationLabel"></span></label>
</div><p id="result" aria-live="polite"></p><p class="assist" id="driveHint" hidden></p></div></section>
<section class="panel"><div class="bar"><h2>Talents</h2><strong id="remaining"></strong></div>
<p class="assist">Select twice to max a talent. One rank opens the talent below. Effects shown per rank.</p>
<div class="grid" id="talents"></div>
<div class="bar"><small>Suggested builds</small><button class="link" id="clear">Clear talents</button></div>
<div id="presets"></div><p id="purpose"></p></section>
<section class="panel"><div class="bar"><h2>Advanced choices</h2><span class="tag">Free swaps</span></div>
<p class="assist">Choose one per row. Leave the last row empty to keep the original power.</p>
<div id="pairs"></div><p role="status" id="feedback"></p></section>
</main>
<section class="status" aria-label="Cast conditions"><strong>On cast</strong>
<label>Movement <select id="speed"><option value="0">Still</option><option value="150">Walk · 1.5 m/s</option><option value="375">Run · 3.75 m/s</option></select></label>
<label>Max HP <input id="hp" type="number" min="1" max="99999" value="200"></label>
<label>Shield <input id="shield" type="number" min="0" max="99999" value="0"></label>
<label>Level <input id="level" type="number" min="1" max="100000" value="20"></label>
<span id="utility" aria-live="polite"></span></section>
<input readonly hidden id="guide" aria-label="Select and copy build text">
<details id="paths"><summary id="routeTitle">Operator paths</summary>
<p id="routeBody" aria-live="polite"></p>
<div id="pathGrid">
<div><label>Opening · LV 2<select id="route0"></select></label><p id="info0"></p></div>
<div><label>Action · LV 2<select id="route3"></select></label><p id="info3"></p></div>
<div><label>Style · LV 8<select id="route1"></select></label><p id="info1"></p></div>
<div><label>Finish · LV 18<select id="route2"></select></label><p id="info2"></p></div>
</div>
<small>Suggested paths</small>
<div id="pathBuilds" class="grid" role="group" aria-label="Apply a suggested operator path">
<button id="suggest0" class="pair"></button><button id="suggest1" class="pair"></button>
</div>
<p>Choose a suggestion to change only the unlocked path rows. In Crew, press RT / P for Paths. Y / G compares suggestions and A / Enter equips one. Clear the opening to reset the path.</p>
<p>Cast your power and complete the opening within 8s. <span id="pathCommand"></span> Complete a selected finish in the next 5s. Style and finish are optional.</p>
</details>
<details id="training"><summary id="trainingTitle">Operator training</summary>
<p>In the armory, use LT / U to enter the Build room. Open Operator. This board has a separate point pool. Try a path below or pick any node to add its shortest affordable route. Selecting a learned node refunds it and its dependents. Only one final node can be active.</p>
<p>In game, use Y / C to try a path and RT / P to apply. Here, every change stays in this tab.</p>
<div class="bar"><strong id="trainingCount"></strong><div class="actions"><button id="trainUndo">Undo edit</button><button id="trainClear">Clear training</button></div></div>
<div class="boardGrid" id="lanes" role="group" aria-label="Try a training path"></div>
<p id="trainingEffect"></p><p role="status" id="trainingNotice"></p>
<div class="boardGrid" id="board" role="group" aria-label="Training nodes"></div>
</details>
<details id="rules"><summary>Game controls, planner shortcuts and calculation notes</summary>
<p><b>In combat</b> &nbsp; D-pad left / J opens the operator screen. If D-pad left is melee, use R3. D-pad down / Z casts your power. In the armory, press R3 / H for operators.</p>
<p><b>Operator screen</b> &nbsp; LB / V and Y / C cycle operators. LT / J previews a power. RT / P opens Paths. RB / K changes page. Use D-pad / arrows to move and A / Enter to learn. X / R clears all talents on the base page or one row on the advanced page. L3 / O opens armor. View / Backspace opens loadouts. Press B / Tab to return. Swapping ends active powers and preserves the remaining cooldown fraction.</p>
<p><b>Suri</b> &nbsp; While the lens is out, land direct gun hits on visible foes in range. Each trigger pull can release one ray, even with a shotgun. Each paid spell primes a batch of bright rays, up to two batches in reserve. A split finds another visible foe within 6 m of the original hit. Burning glass always stays on one target.</p>
<p><b>Kest</b> &nbsp; Start with one wave ready. Face an enemy to fire. Travel on the horizontal plane to recharge, or cast a spell for a charge. Travel fills the first charge and spells can bank a second. Rescue grants shield once per successful wave, up to 25% HP.</p>
<p><b>Rill</b> &nbsp; Send the fox along a clear route away from you. Ordinary shooters can turn new attacks toward it. D-pad down / Z recalls after 0.55 s. Press again for a ready Cinder trail or Foxglow. Hearthbound gives its shield once on return, even with no lures, and restores mana for each attack diverted.</p>
<p><b>Orris</b> &nbsp; Set your gun’s time between shots. Land direct gun hits released near the middle of each beat. A beat scores once, even with multiple pellets. Choir lets body hits use the full crit window. Aim the final 70° cone at visible foes. The base strike still lands with zero notes.</p>
<p><b>Juno</b> &nbsp; Choose Slipcut and strafe after the throw to steer its return. Every direct gun hit before recall charges the disc once per trigger. It waits 1.6 seconds at the far end. Cover blocks both passes. Crosscut strikes a separate line of up to four enemies.</p>
<p><b>Cairn</b> &nbsp; Place Tremor on open ground. The cart leads a moving pack, then fixes the landing ring. A target can dodge for 0.68 seconds. A clear arc is required. Repeated armor breaks refresh their charge limit. Barrage stuns ordinary enemies only. Skyfall adds an aimed shell.</p>
<p><b>Kora</b> &nbsp; Face bolts within 62° to either side. The first catch can be perfect. Aim the slash during its 0.22 s tell. First light deals 25% extra damage to a foe below 35% health. The preview shows one target before defenses.</p>
<p><b>Vale</b> &nbsp; A free lane spans 10.8 m. A cramped lane can shorten to 6.4 m. One crossing gives shield up to 25% total, or mana up to capacity. Regular foes stumble on pulses 1, 4 and 7. Use the slider to estimate damage to a foe that leaves early.</p>
<p><b>Echo and Ferris</b> &nbsp; Without recent targets Echo fires up to half the shots, rounded up, at 45% damage and stun. The first hit grants shield once. Ferris needs a hit and a clear catch to earn Catch guard. Each shield grant stops at 25% of max HP and keeps a higher existing barrier. The damage preview assumes visible targets and excludes enemy defenses.</p>
<p><b>Offline planner</b> &nbsp; Tab between controls. Use arrows inside panels, Space or Enter to select, [ and ] to switch operators, and Ctrl + Z to undo. A preset replaces the current build using your shard limit. Lowering shards keeps the earliest purchases. Raising the slider restores the original plan unless you edit it first. Plans stay in this tab until reloaded. Copy build gives you a text checklist for the game.</p>
<p>Earn shards from newly rewarded bosses. Each operator has one starting talent point plus one per shard, up to nine points. Free choices open at 3, 6 and 9 shards. The separate training budget reaches ten at 20 shards. Core presets keep your training intact. Each operator remembers its own plan.</p>
<p>For Suri and Kest, maximum counts model a first hit at cast time and perfect spacing thereafter. Set fewer hits for time spent shooting, moving or waiting for targets. Choose spells you can cast during the power and spend charges between casts. The same number of visible foes is available on every hit. Gun and spell damage are separate.</p>
<p>Lyra needs sight when painting and at impact. If cover blocks a mark, regain sight within 1.5 seconds. The slider counts visible surviving targets. Beryl catches hostile bolts until the guard expires or fills up. Count only actual catches. With no catches there is no wave. Shelter chime adds shield up to 40% of max HP and keeps any stronger existing shield. Both operators stun bosses for 20% of the ordinary duration.</p>
<p>Numbers preview a successful cast before enemy defenses. Stuns are shown for ordinary targets. Movement checks use horizontal speed. Values are rounded, and mana, healing, shields, magazines and timer reductions obey game caps. Second pulse trims Heal and Nova, never the operator power or a Nova already firing. Active casts keep their original choices. Terrain, visibility and target availability still matter.</p>
</details>
<dialog id="pilotMovie" aria-labelledby="filmTitle">
 <div class="movieBar"><div><span id="filmName"></span><strong id="filmTitle"></strong></div><button id="filmExit" autofocus>Close · B</button></div>
 <video id="pilotVideo" muted playsinline controls preload="none"></video>
 <div class="movieBar"><div class="row"><button id="pilotPrev">LB · Previous</button><button id="pilotNext">Next · RB</button></div><div class="row">
 <button id="backFrame" aria-label="Previous frame">−1</button><button id="pilotPlay">Play</button><button id="forwardFrame" aria-label="Next frame">+1</button>
 <select aria-label="Playback speed" id="pilotSpeed"><option value="1">1× speed</option><option value=".5">0.5×</option><option value=".25">0.25×</option></select></div></div>
 <p id="filmGuide"></p><p class="assist" id="pilotMessage"></p>
 <p class="assist">A plays or pauses. Step through frames with the D-pad or arrow keys. Switch operators with the bumpers or [ and ].</p>
</dialog>
<script id="model">
'use strict';
const crew=__DATA__, hashes=__HASHES__, sourceHash=hashes['CrewRules.h'],training=__TRAINING__,pathRules=__PATH_RULES__;
const Rows=3,Bound=(v,a,b)=>Math.max(a,Math.min(b,v)),budget=Shards=>__BUDGET__,requires=Row=>__GATES__,cooldown=R=>__COOL__;
function snap(H,r,c,shards){
 const rank=i=>Bound(r[i]||0,0,2),pick=i=>shards>=requires(i)&&[1,2].includes(c[i])?c[i]:0;
 const S={...__DEFAULTS__,Cooldown:cooldown(rank(0)),Hero:H,Resource:pick(0),Stance:pick(1),Mode:pick(2)};
 const A=S.Mode===1,B=S.Mode===2;
 if(crew[H]?.drive){
  const P=crew[H].drive,Mode=P.Modes[S.Mode];
  __DRIVE__
  return S;
 }
 switch(H)__SWITCH__
 return S;
}
function utility(S,Speed,ExistingShield,MaxHP){
 const U={Mana:0,Recovery:0,DashReduction:0,Shield:0};
 __UTILITY__
 return U;
}
// Mirror the operator page of TalentRules.h. A refund can disconnect later nodes.
const point=i=>1<<i,has=(bits,i)=>Boolean(bits&point(i)),baseMask=4095,lastMask=28672;
function spent(bits){
 let total=0;
 while(bits){bits&=bits-1;total++}
 return total;
}
function ready(bits,i){
 const c=i%3,adj=c===1?5:2;
 if(i<0||i>=15)return false;
 if(i<3)return true;
 if(i<6)return Boolean(bits&(adj|point(c)));
 if(i<9)return Boolean(has(bits,3+c)&&(bits&adj)||has(bits,c)&&(bits&(adj<<3)));
 if(i<12)return Boolean(has(bits,3+c)&&(bits&((adj|point(c))<<6)));
 return has(bits,c+6)&&has(bits,c+9)&&spent(bits&baseMask)>=7&&!(bits&lastMask&~point(i));
}
function clean(bits,allowance){
 if(bits<0||bits>32767)return 0;
 let out=0;
 for(let i=0;i<15&&allowance>0;i++)if(has(bits,i)&&ready(out,i)){out|=point(i);allowance--}
 return out;
}
const trainBudget=n=>training.gates.filter(k=>n>=k).length;
const recipe=(k,points)=>training.routes[k].slice(0,points).reduce((bits,i)=>bits|point(i),0);
function activeBoard(plan,n){
 const limit=trainBudget(n);
 return plan.lane>=0?recipe(plan.lane,limit):clean(plan.bits,limit);
}
function routeTo(current,i,allowance){
 if(i<0||i>=15||allowance<0||allowance>10||clean(current,allowance)!==current)return null;
 if(has(current,i)){
  const bits=clean(current&~point(i),10);
  return {bits,added:0,removed:spent(current^bits),fits:true};
 }
 // Enumerate the missing base nodes in game order to preserve ties.
 const must=(i>=12?current&baseMask:current)|point(i),free=baseMask&~must,preferred=recipe(i%3,10);
 let bits=0,need=16,score=-1;
 for(let add=0;;add=(add-free)&free){
  const trial=must|add,n=spent(trial),rank=spent(trial&preferred);
  if((n<need||n===need&&rank>score)&&clean(trial,15)===trial){
   bits=trial;need=n;score=rank;
   if(!add)break;
  }
  if(add===free)break;
 }
 return {bits,added:spent(bits&~current),removed:spent(current&~bits),fits:Boolean(bits&&need<=allowance)};
}
const trainingNode=(h,i)=>i===12?crew[h].signature:training.nodes[i];
function trainingGains(h,bits){
 const out={};
 for(let i=0;i<15;i++)if(has(bits,i)){
  for(const [kind,v] of (i===12?crew[h].special:training.cast[i]||[])){
   out[kind]=kind==='Guard'?Math.max(v,out[kind]||0):v+(out[kind]||0);
  }
 }
 return out;
}
function castShield(h,s,r,hp,shield,u,g){
 const base=h===1?(s.Mode?s.Shield*hp:55+15*r[2]):h===6?44+12*r[2]:0;
 return Math.max(shield+u.Shield,base,(g.Guard||0)*hp);
}
// Each purchase order is a legal build at every prefix, starting with one shard-free point.
const plans=[
 ['Assault','#ffba71','Reload instantly and accelerate fire. Start with an empty magazine.',
  ['Flash volley','020241334','111','Refill a slow weapon and spend the short window on a marked elite.'],
  ['Long pursuit','113505242','212','Sprint between packs. The longer power favors repeated target changes.']],
 ['Medic','#8de8a6','Restore HP over time. A starting barrier can cover the first incoming hit.',
  ['Hold the door','022441305','221','Brace in place and take the opening hit behind a barrier.'],
  ['Field medic','102243415','112','Move between cover while healing. Your barrier talent becomes stronger regeneration.']],
 ['Gravity','#cab3ff','Pull visible targets into a cluster. Bosses resist displacement and stun.',
  ['Crush elites','022413350','121','Group tightly packed targets for maximum impact and follow with a shotgun.'],
  ['Crowd control','113350524','212','Cover more ground. Stun a broad front and exploit Shatter with automatic fire.']],
 ['Incendiary','#ff966c','Ignite nearby enemies and fire incendiary rounds. Burn ticks every 0.42 seconds.',
  ['Hot opening','133022551','121','Raise burn damage first. Cast near a wave and follow up with fireballs.'],
  ['Long burn','024413552','212','Extend the incendiary window and reclaim power time on kills.']],
 ['Flanker','#77cdff','Refill the magazine and mark visible targets. Dash unless you choose Stand ground.',
  ['Overwatch','102214430','121','Hold a sightline. Mark more distant enemies for longer and spend the refill.'],
  ['Slip past','133550224','212','Use the longer dash to escape. Prioritize protection and interrupt time.']],
 ['Drone gunner','#ffe178','Orbiting drones attack the nearest visible target. Three beams deal one hit together.',
  ['Close escort','110224433','211','Keep targets close to land frequent hits and rebuild shield.'],
  ['Long patrol','135502231','122','Take a distant position. Extend reach and duration to keep targets in range.']],
 ['Interceptor','#72efd8','Absorb incoming bolts. Return fire when a visible threat is available.',
  ['Counterfire','133502245','121','Stand near a firing lane and turn each intercepted bolt into heavier damage.'],
  ['Wide screen','110243554','212','Advance behind a broad net. Recover shield from intercepted bolts.']],
 ['Controller','#ffa1d6','Place a gravity well ahead. Shoot captured enemies before its final triple pulse.',
  ['Deep impact','022441335','121','Center the field on a choke point. Stack pulse damage with follow-up shots.'],
  ['Crowd sweep','113350524','212','Catch a wider front and exploit the final stun to relocate.']],
 ['Aerial scout','#88daff','Launch from solid ground. Air control helps place the landing effect.',
  ['Quick supply','024413552','111','Land to refill ammunition and mana. Landing talents become supply upgrades.'],
  ['Shock landing','135502244','212','Steer above an advancing group and land in its center. Boss stun is reduced.']],
 ['Support pilot','#b6e486','Deploy a support kite. Stay linked for pulses every 2 seconds. Shield caps at 25% HP.',
  ['Safe haven','024413355','221','Place the kite near cover. Shield pulses replace mana. Reserve cell rank 2 adds a pulse.'],
  ['Tripwire','024413352','112','Place the kite at a choke. Stun ordinary enemies and stay linked for mana.']],
 ['Sky spotter','#ff8dcd','Paint foes with gun hits. Keep marks visible when the volley falls. You have 1.5s to regain sight.',
  ['Boss thread','102332045','211','Paint a tough target first. Keep a clear angle for the concentrated volley.'],
  ['Crowd weave','133550244','122','Sweep a group, then use the longer stun to relocate. Each extra thread adds a mark.']],
 ['Shield keeper','#ffc166','Place a guard ahead. A full bell or the end of its lifetime releases a wave if it caught any bolts.',
  ['Shelter','102233145','121','Stand still at cast to brace. Catch bolts to rebuild shield after incoming fire.'],
  ['Counterstrike','102332550','212','Face a firing lane. Extra capacity and stronger bolts reward a dense incoming volley.']],
 ['Temporal courier','#35f2e1','Record gun contacts as you move. Backtrace replays the preceding four seconds against visible foes.',
  ['Burst replay','022410355','211','Track an elite, cast, then flank as your short replay opens fire.'],
  ['Crossfire','133024450','122','Tag a group before casting for a longer stun window. Use the time to set up a spell.']],
 ['Magnetic mechanic','#79f7c8','Cast at a visible target. The saw jumps between distinct foes. Stay near its return path to catch it.',
  ['Catch guard','102240355','121','Trade two contacts for hard hits and a shield. Keep a clear return lane.'],
  ['Crowd sweep','133550244','212','Reach a distant pack and chain longer stuns through it. Dash to follow up.']],
 ['Sunsteel duelist','#ffcf55','Face incoming bolts. Parry early for a perfect catch, then aim the returning slash. No catch still gives a basic slash.',
  ['First light','102233045','211','Track an injured elite. Catch a bolt, slash, then use Dawn cut. Switch guns to refill.'],
  ['Halo sweep','024413355','122','Hit twice up close to ready Dawn cut, scorch nearby enemies, then cast for shield.']],
 ['Field architect','#62ffe0','Set two stones across a clear chokepoint. Walk through the link once for a shield, or mana with Conduit.',
  ['Courtyard','133024450','121','Cross the wide lane. Release Fault line for a stun, then shoot a stunned foe to speed a spell.'],
  ['Conduit','135502244','212','Hold still for three hits. Collapse the center for shield, then dash to mend.']],
 ['Salvage skater','#ffaf54','Throw, fire into a pack and strafe. The disc returns to you along a fresh line.',
  ['Duelist','022413550','211','Put two shots into an elite before recall. Cut across it and finish with a close hit to mend.'],
  ['Wake','133024450','122','Dash sideways to ready Crosscut. Slice the wave, then switch guns and hit a foe to speed a spell.']],
 ['Siege engineer','#96ffe0','Deploy on clear ground. Your mortar follows you and predicts where the pack will move.',
  ['Punch','102240355','121','Hit with Tremor. Fire Skyfall for a guard, then land a gun crit to trim your heal cooldown.'],
  ['Barrage','133550244','212','Aim for two hits. Fire Skyfall to regain mana, then cast on the move to hasten your next dash.']],
 ['Decoy runner','#ff9282','Send the fox past a firing lane. Divert shots to fuel a burst at its feet. Recall with Down / Z.',
  ['Brushfire','102233045','211','Draw fire, recall early near a pack, then cast Cinder trail and shoot a burning foe to mend.'],
  ['Hearthbound','133550244','122','Brace, send the fox wide and dash. Recall for shield and mana, then sprint through Cinder trail.']],
 ['Bell keeper','#cdb0ff','Fire on the middle of each beat. Aim the finale through an open lane. Each note adds one base hit.',
  ['Solo','102241355','121','Land two notes on an elite. Use Overtone, then shoot a stunned guard to recover Nova.'],
  ['Choir','133550244','212','Track the rhythm with aimed body shots. Follow Overtone with a crit to speed a spell.']],
 ['Solar surveyor','#65ead9','Gun hits trigger rays. Spells prime bright rays at +40% damage.',
  ['Burning glass','022413530','211','Fire through an elite. After two rays use Daymark, then land a crit to recover a spell.'],
  ['Kaleidoscope','135502244','122','Cast a spell into a group. Split bright rays across nearby targets and use Daymark for cover.']],
 ['Turbine pilot','#ff9964','Start charged. Move or cast spells to recharge.',
  ['Overdrive','102233045','111','Close in. Land two waves, release Breakout, then shoot a nearby foe to mend.'],
  ['Rescue','133550244','222','Brace as you start, then dash into a wave. Use Breakout and dash again to raise a shield.']]
];
plans.push(...crew.slice(22).map(c=>c.kits));
// Preserve SlipPaths' original three base-3 choices. The additional action
// bit is meaningful only when an opening has been selected.
function cleanPath(code,lv){
 const {tag,level}=pathRules,alt=code>=tag?tag:0,base=code-alt;
 if(!Number.isInteger(code)||base<0||base>=27||base%3===0||lv<level[0])return 0;
 return alt+(lv>=level[2]?base:lv>=level[1]?base%9:base%3);
}
function pathPicks(code,lv){
 const v=cleanPath(code,lv),base=v%pathRules.tag;
 return [...pathRules.weights.map(w=>Math.floor(base/w)%3),v?(v>=pathRules.tag?2:1):0];
}
function editPath(code,lv,k,value){
 const v=cleanPath(code,lv);
 if(!pathRules.order.includes(k)||![0,1,2].includes(value)||lv<pathRules.level[k]||(k&&!v))return v;
 if(k===3)return v%pathRules.tag+(value===2?pathRules.tag:0);
 return cleanPath(v+(value-pathPicks(v,lv)[k])*pathRules.weights[k],lv);
}
function suggestedPath(h,side,lv){return cleanPath(crew[h].path.suggest[side],lv)}
function blank(){return {order:[],choices:[0,0,0],route:0,preset:-1,lane:-1,bits:0}}
// Existing core builds describe the standard action. Native path suggestions
// are separate edits that preserve talents, advanced choices and training.
function preset(h,i,prior=blank()){const p=plans[h][i+3];return {...prior,order:[...p[1]].map(Number),choices:[...p[2]].map(Number),route:i?26:13,preset:i}}
function build(plan,n){
 const order=plan.order.slice(0,budget(n)),r=Array(6).fill(0);
 for(const i of order)r[i]++;
 const choices=plan.choices.map((v,i)=>n>=requires(i)?v:0);
 return {order,r,choices,left:budget(n)-order.length};
}
function open(r,i){return i<2||r[i-2]>0}
function talent(h,i,m){
 if(h===19&&m===1&&i===5)return '+10% base Solo damage';
 if(h===17&&m===2&&i===5)return '+0.15s stun on ordinary enemies';
 if(h===15&&m===2&&i===5)return '+5 mana on crossing';
 if(h===10&&m===1&&i===3)return '+1 strike on the same foe';
 if(h===10&&m===2&&i===5)return '+0.3s stun per target';
 if(h===11&&m===1&&i===2)return '+0.75% max HP as shield per bolt';
 if(h===8&&m===1&&i>=4)return i===4?'+5% magazine on landing':'+2 mana on landing';
 if(h===9&&m===1&&i===3)return '+2% max HP shield per pulse';
 if(h===9&&m===1&&i===5)return '+0.5% max HP shield per pulse';
 if(h===9&&m===2&&i===3)return '+0.05s stun per pulse';
 if(h===1&&m&&i===2)return m===1?'+2% max HP barrier on cast':'+0.5% HP restored per second';
 return crew[h].talents[i][1];
}
const fmt=x=>String(Math.round(x*100)/100),pct=x=>fmt(100*x)+'%',sec=x=>fmt(x)+' s',meters=x=>fmt(x)+' m';
const fox=(s,Level,Diversions)=>__FOX__,peal=(s,Level,Scores)=>__PEAL__;
const ray=(s,Level,Charged)=>__RAY__,jet=(s,Level)=>__JET__;
const period=Interval=>__PERIOD__,grace=__GRACE__,maxTargets=__MAX_TARGETS__;
function tempo(s,interval){
 if(s.Hero!==19)return s;
 const beat=period(interval);
 return {...s,Interval:beat,Duration:s.Shots*beat+grace};
}
// Maximum successful releases. Both newer gauges start ready and expire strictly
// before a hit at Duration. Actual hits depend on range, timing and line of sight.
function releaseLimit(s){
 if(s.Hero>=22)return s.Shots;
 if(s.Hero===18)return s.Capacity;
 if(s.Hero===19)return s.Shots;
 return Math.ceil((s.Duration-1e-6)/s.Interval);
}
function targetLimit(s,spells){
 if(s.Hero!==20)return s.Targets;
 return Math.min(maxTargets,s.Targets+Number(spells>0&&s.Mode!==1));
}
function simulate(s,level,hp,shield,amount,targets,spells){
 const n=Bound(Math.floor(amount),0,releaseLimit(s)),charges=Bound(Math.floor(spells),0,2);
 const foes=Bound(Math.floor(targets),0,targetLimit(s,charges));
 if(s.Hero>=22){
  const p=crew[s.Hero].drive,style=p.Modes[s.Mode],base=p.Force*(1+.05*Bound(level,1,1e8))*s.Hit*p.Center;
  const landed=n>0&&foes>0,full=landed&&n===s.Shots;
  const single=landed?base*(n+(full?p.Finish-1:0)):0;
  const guard=(style==='Aegis'?.025:0)+(p.Effect==='Veil'?s.Shield:0);
  const gain=Math.min(Math.max(.35*hp-shield,0),n*hp*guard);
  const mana=n*((style==='Capacitor'?3:0)+(landed?s.Mana:0));
  const mend=n*hp*((style==='Restore'?.015:0)+(landed||p.Effect==='Mend'?s.Regen:0));
  return {n,foes,base,full,single,damage:foes*single,hits:n*foes,gain,mana,mend};
 }
 const guard=portion=>Math.max(0,Math.min(.25*hp-shield,hp*portion));
 if(s.Hero===18||s.Hero===19){
  const lure=s.Hero===18,impact=lure?fox:peal,single=impact(s,level,n);
  return {n,foes,base:impact(s,level,0),single,damage:foes*single,gain:lure?guard(s.Shield):0,mana:lure?n*s.Mana:0};
 }
 const shots=foes?n:0;
 if(s.Hero===20){
  const bright=Math.min(shots,charges*s.Capacity),plain=shots-bright;
  const a=ray(s,level,false),b=ray(s,level,true),normalTargets=Math.min(foes,s.Targets);
  return {n:shots,foes,bright,plain,base:a,lit:b,hits:normalTargets*plain+foes*bright,
   single:a*plain+b*bright,damage:a*plain*normalTargets+b*bright*foes};
 }
 const base=jet(s,level),travel=Math.max(0,shots-1-charges)*s.Dash;
 return {n:shots,foes,base,travel,single:shots*base,damage:shots*base*foes,gain:guard(s.Shield*shots)};
}
function payout(s,level,hp,shield,amount,variant=false){
 if(s.Hero===16){
  const n=Bound(Math.floor(amount),0,s.Capacity),single=(74+3.7*level)*s.Hit,back=single*(1+s.Mark*n);
  return {n,single,back,damage:variant?single+back:back};
 }
 if(s.Hero===17){
  const n=Bound(Math.floor(amount),0,s.Shots),single=(53+2.65*level)*s.Hit;
  return {n,single,damage:n*single};
 }
 if(s.Hero===14){
  const n=Bound(Math.floor(amount),0,s.Capacity),p=n&&variant?.42:0;
  const damage=(75+3.75*level)*s.Hit*(1+.48*n+p)*(s.Mode===2?.68:s.Mode===1&&n?1.7:1);
  return {n,damage,execute:s.Mode===1?damage*1.25:damage,stun:s.Stun};
 }
 if(s.Hero===15){
  const n=Bound(Math.floor(amount),0,s.Shots),single=(31+1.55*level)*s.Hit;
  return {n,single,damage:n*single,gain:variant?Math.max(0,Math.min(.25*hp-shield,hp*s.Shield)):0,mana:variant?s.Mana:0};
 }
 if(s.Hero===12||s.Hero===13){
  const echo=s.Hero===12,fallback=echo&&variant;
  const n=Bound(Math.floor(amount),0,echo?(fallback?Math.ceil(s.Shots/2):s.Shots):s.Targets);
  const single=(echo?56+2.8*level:80+4*level)*s.Hit*(fallback?.45:1);
  const gain=n&&(echo||variant)?Math.max(0,Math.min(.25*hp-shield,hp*s.Shield)):0;
  return {damage:single*n,gain,single,n,stun:n?s.Stun*(fallback?.45:1):0};
 }
 const n=Bound(Math.floor(amount),0,s.Hero===10?s.Targets:s.Capacity);
 const single=s.Hero===10?(90+4.3*level)*s.Hit:(36+1.75*level)*s.Hit;
 const damage=single*(s.Hero===10?s.Shots:1)*n;
 const gain=s.Hero===11&&s.Mode===1?Math.max(0,Math.min(.4*hp-shield,hp*s.Shield*n)):0;
 return {damage,gain,single,n,stun:n?s.Stun:0};
}
function preview(h,s,r,l,hp){
 if(h>=22){
  const p=crew[h].drive;
  return [['Pulses',s.Shots+' × '+sec(s.Interval)],['First hit',sec(p.Charge)],['Reach',meters(s.Range/100)],[p.Center>1?'Center hit':'Per contact',fmt(p.Force*(1+.05*l)*s.Hit*p.Center)]];
 }
 const time=['Duration',sec(s.Duration)],pulse=Math.floor(s.Duration/(s.Interval||1));
 switch(h){
 case 0:return [time,['Shot interval',pct(s.ShotInterval)],['Rate boost','+'+pct(1/s.ShotInterval-1)],['Active damage','+'+pct(.12*r[2])]];
 case 1:return [time,['HP per second',fmt(hp*s.Regen)],['Barrier floor',fmt(s.Mode?s.Shield*hp:55+15*r[2])],['Total healing',pct(s.Regen*s.Duration)]];
 case 2:return [['Pull radius',meters(12.4*s.Radius*(1+.12*r[1]))],['Impact',fmt((112+l*5)*s.Hit*(1+.25*r[2]))],['Stun',sec(2+.6*r[3])],['Boss stun',sec((2+.6*r[3])*.2)]];
 case 3:return [time,['Burn tick',fmt((11+.8*l)*s.Hit*(1+.2*r[3]))],['Burn duration',sec(2+r[2])],['Ignition range','12.5 m']];
 case 4:return [['Mark time',sec(s.Mark)],['Mark radius',meters(15+2*r[4])],['Dash speed',s.Dash?meters(s.Dash/100)+'/s':'Stationary'],['Protection',sec(.55+.2*r[3])]];
 case 5:return [time,['Range',meters(s.Range/100)],['Shot interval',sec(s.Interval)],['Drone hit',fmt((43+l*1.65)*(1+.2*r[2]))]];
 case 6:return [time,['Net radius',meters((4.25+r[1])*s.Radius)],['Barrier floor',44+12*r[2]],['Return hit',fmt((45+2*l)*s.Hit*(1+.25*r[3]))]];
 case 7:return [time,['Well radius',meters((7.3+2*r[1])*s.Radius)],['Pulse',fmt((19+.98*l)*s.Hit*(1+.2*r[2]))],['Final pulse',fmt((19+.98*l)*s.Hit*(1+.2*r[2])*3)]];
 case 8:return [['Vertical speed',meters(s.Lift/100)+'/s'],['Forward',meters(s.Dash/100)+'/s'],...(s.Mode===1?[['Ammo refill',pct(s.Mag)],['Mana gain',s.Mana]]:[['Landing ring',meters(s.Radius/100)],['Stun',sec(s.Stun)]])];
 case 9:return [['Pulses',pulse+' in '+sec(s.Duration)],['Radius',meters(s.Radius/100)],['Mana total',pulse*s.Mana],s.Stun?['Stun per pulse',sec(s.Stun)]:['Shield / pulse',fmt(s.Shield*hp)]];
 case 10:return [['Window',sec(s.Duration)],['Reach',meters(s.Range/100)],['Max marks',s.Targets],['Hits per mark',s.Shots]];
 case 12:return [time,['Range',meters(s.Range/100)],['Replay shots',s.Shots],['Shot gap',sec(s.Interval)]];
 case 14:return [['Guard',sec(s.Duration)],['Perfect window',sec(s.Mark)],['Slash reach',meters(s.Range/100)],['Arc',2*s.Radius+'° · '+s.Targets+' max']];
 case 16:return [['Reach',meters(s.Range/100)],['Cut radius',meters(s.Radius/100)],['Per pass',s.Targets+' max'],['Per charge','+'+pct(s.Mark)]];
 case 17:return [['Range',meters(s.Range/100)],['Blast',meters(s.Radius/100)],['Per shell',s.Targets+' max'],['Shell gap',sec(s.Interval)]];
 case 18:return [time,['Travel',meters(s.Range/100)],['Burst radius',meters(s.Radius/100)],['Per lure','+8% damage']];
 case 19:return [['Beat gap',sec(s.Interval)],['Finale',sec(s.Duration)],['Reach',meters(s.Range/100)],['Body / crit ±',fmt(1000*s.Mark*(s.Mode===2?1:.5))+' / '+fmt(1000*s.Mark)+' ms']];
 case 20:return [time,['Lens range',meters(s.Range/100)],['Ray gap',sec(s.Interval)],['Per spell',s.Capacity+' bright rays']];
 case 21:return [time,['Wave reach',meters(s.Range/100)],['Wave gap',sec(s.Interval)],['Recharge',meters(s.Dash/100)+' or spell']];
 case 15:return [['Reach',meters(s.Range/100)],['Width',meters(s.Radius/50)],['Pulse interval',sec(s.Interval)],['Per pulse',s.Targets+' max']];
 case 13:return [['First throw',meters(s.Range/100)],['Bounce reach',meters(s.Radius/100)],['Targets',s.Targets],['Return window',sec(s.Duration)]];
 case 11:return [time,['Bolt capacity',s.Capacity],['Guard radius',meters(s.Radius/100)],['Wave radius',meters(s.Range/100)]];
 }
}
function describe(s,x){
 if(s.Hero>=22){
  const p=crew[s.Hero].drive;
  const main=!x.foes?'No visible foe.':x.n?fmt(x.damage)+' damage from '+x.hits+' contacts.':'No pulses landed.';
  const effect=[
   x.gain?'+'+fmt(x.gain)+' shield':'',x.mana?'+'+fmt(x.mana)+' mana':'',
   x.mend?'up to '+fmt(x.mend)+' HP':'',x.hits&&s.Dash?meters(s.Dash/100)+' displacement':'',
   x.hits&&s.Lift?sec(s.Lift)+' haste':'',x.hits&&s.Mag?pct(s.Mag)+' magazine per pulse':'',
   x.hits&&s.Stun&&(p.Effect!=='Break'||x.full)?sec(s.Stun)+' stun':'',
   x.hits&&s.Mark?sec(s.Mark)+' mark':'',x.hits&&s.Control?sec(s.Control)+' '+(p.Effect==='Fire'?'burn':'chill'):'',
   s.Capacity?'up to '+s.Capacity+' catches':'',x.full&&p.Finish>1?'×'+p.Finish+' finisher':''
  ].filter(Boolean);
  return main+' '+effect.join(' · ');
 }
 if(s.Hero===18||s.Hero===19){
  const effect=s.Hero===19?' Each note adds '+fmt(x.base)+'.':s.Mode===2?' +'+fmt(x.gain)+' shield, up to '+x.mana+' mana.':' Base burst '+fmt(x.base)+'.';
  return (x.foes?fmt(x.damage)+' damage'+(x.foes>1?' · '+fmt(x.single)+' per target.':'.'):'No foe in reach.')+effect;
 }
 if(!x.n)return !x.foes?'No visible target. Charge held.':s.Hero===20?'No rays fired. Land a direct gun hit.':'No waves fired. Face a visible target.';
 if(s.Hero===20){
  const rays=[x.bright?x.bright+' bright at '+fmt(x.lit):'',x.plain?x.plain+' regular at '+fmt(x.base):''].filter(Boolean);
  const extra=x.hits-x.n;
  return fmt(x.damage)+' damage'+(extra?' · '+fmt(x.single)+' to the main target.':'.')+' '+rays.join(', ')+' per ray.'+
   (extra?' '+extra+' extra hit'+(extra===1?'':'s')+'.':'');
 }
 return fmt(x.damage)+' damage · '+fmt(x.base)+' per wave per foe. '+(x.travel?'Move at least '+meters(x.travel/100)+' in total.':'Ready without moving.')+(s.Mode===2?' +'+fmt(x.gain)+' shield.':'');
}
</script>
<script type="application/json" id="portraits">__IMAGES__</script>
<script type="application/json" id="pilotFilms">__MOVIES__</script>
<script id="app">
'use strict';
const $=id=>document.getElementById(id),images=JSON.parse($('portraits').textContent);
let h=20,n=9,plansByHero=crew.map((_,i)=>preset(i,0)),historyByHero=crew.map(()=>[]);
function notice(text){
 const trainingFocus=document.activeElement?.closest?.('#training');
 if(trainingFocus)for(const button of $('board').children)delete button.dataset.preview;
 $('feedback').textContent=trainingFocus?'':text;
 $('trainingNotice').textContent=trainingFocus?text:'';
}
function apply(next,msg){const a=historyByHero[h];a.push(plansByHero[h]);if(a.length>40)a.shift();plansByHero[h]=next;render();notice(msg)}
function edit(){
 const b=build(plansByHero[h],n);
 return {...plansByHero[h],order:b.order,choices:b.choices,preset:-1};
}
function learn(i){
 const q=edit(),b=build(q,n);
 if(!open(b.r,i))return notice('First learn '+crew[h].talents[i-2][0]+'.');
 if(b.r[i]>=2)return notice('Both ranks learned. Undo or clear talents to change your path.');
 if(!b.left)return notice('No points left. Undo, clear talents or raise your shard count.');
 q.order.push(i);apply(q,crew[h].talents[i][0]+' increased to rank '+(b.r[i]+1)+'.');
}
function pick(i,v){
 if(n<requires(i))return notice('Earn '+requires(i)+' shards to unlock this row.');
 const q=edit();q.choices[i]=v;apply(q,v?crew[h].options[i*2+v-1][0]+' selected.':'Original effect restored.');
}
function revealPilot(){
 // Keep the selected tile visible after a film change or a column reflow.
 // Scroll only the roster so closing a film preserves the workshop position.
 const panel=$('roster'),tile=panel.children[h];
 if(!tile||!panel.clientHeight||panel.scrollHeight<=panel.clientHeight)return;
 const top=tile.getBoundingClientRect().top-panel.getBoundingClientRect().top;
 const bottom=top+tile.offsetHeight-panel.clientHeight;
 if(top<0)panel.scrollTop+=Math.floor(top);
 else if(bottom>0)panel.scrollTop+=Math.ceil(bottom);
}
if(typeof window!=='undefined')window.addEventListener('resize',revealPilot);
function selectHero(i){
 h=(i+crew.length)%crew.length;$('variant').checked=false;notice('');render();revealPilot();
}
function grid(id,action){
 const el=$(id);
 el.onclick=e=>{const b=e.target.closest('button[data-id]');if(b)action(+b.dataset.id)};
 el.onkeydown=e=>{
  const dir={ArrowUp:-2,ArrowDown:2,ArrowLeft:-1,ArrowRight:1}[e.key];
  if(!dir||!e.target.hasAttribute('data-id'))return;
  e.preventDefault();
  const buttons=el.querySelectorAll('button[data-id]'),i=+e.target.dataset.id;
  const columns=id==='roster'?getComputedStyle(el).gridTemplateColumns.split(' ').length:id==='board'?3:2;
  // In a partial last row, vertical navigation stays in the same column.
  const col=i%columns,end=col+columns*Math.floor((buttons.length-1-col)/columns);
  const j=Math.abs(dir)===1?(id==='roster'?(i+dir+buttons.length)%buttons.length:
    i-col+(col+dir+columns)%columns):dir<0?(i===col?end:i-columns):(i===end?col:i+columns);
  buttons[j].focus();if(id==='roster')selectHero(j);
 };
}
$('roster').innerHTML=crew.map((c,i)=>'<button data-id="'+i+'"><img alt="" src="'+images[i]+'"><span>'+c.name+'</span></button>').join('');
grid('roster',selectHero);
grid('talents',learn);
grid('pairs',i=>pick(i>>1,1+i%2));
$('pairs').addEventListener('click',e=>{if(e.target.hasAttribute('data-clear'))pick(+e.target.dataset.clear,0)});
$('presets').onclick=e=>{if(e.target.hasAttribute('data-id'))apply(preset(h,+e.target.dataset.id,plansByHero[h]),'Loaded in unlock order. Training kept.')};
$('variant').onchange=()=>render();
$('shards').oninput=e=>{n=+e.target.value;notice('');render()};
for(const id of ['hp','level','shield','speed','amount','targets','interval','spells']){
 // A number field's change event fires on blur, between mouse down and
 // mouse up on the next button. Keep that button alive through the click.
 const el=$(id);
 let shown;
 el.oninput=()=>{shown=el.value;render()};
 el.onchange=()=>{
  const redraw=shown!==el.value;
  shown=undefined;
  if(id!=='speed'&&id!=='spells')el.value=number(id);
  if(redraw)render();
 };
}
function number(id){const el=$(id),factor=id==='interval'?100:1;return Bound(Math.round(+el.value*factor)/factor,+el.min,+el.max)}
$('reset').onclick=()=>apply(blank(),'Cleared this operator’s talents, choices, path and training.');
$('clear').onclick=()=>{const q=edit();q.order=[];apply(q,'Talent budget restored. Advanced choices kept.')};
$('undo').onclick=()=>{
 const old=historyByHero[h].pop();if(old){plansByHero[h]=old;render();notice('Last edit undone.')}
};
$('help').onclick=()=>{$('rules').open=true;$('rules').querySelector('summary').focus();$('rules').scrollIntoView({block:'nearest'})};
$('goTrain').onclick=()=>{$('training').open=true;$('trainingTitle').focus();$('training').scrollIntoView({block:'start'})};
$('trainUndo').onclick=()=>$('undo').onclick();
$('trainClear').onclick=()=>apply({...plansByHero[h],bits:0,lane:-1},'Cleared training for '+crew[h].name+'.');
$('lanes').onclick=e=>{
 if(!e.target.hasAttribute('data-id'))return;
 const lane=+e.target.dataset.id;
 apply({...plansByHero[h],bits:0,lane},training.lanes[lane]+' path loaded for '+crew[h].name+'.');
};
function trainingHint(i,r){
 if(!r)return 'Choose a different node.';
 const name=trainingNode(h,i)[0],total=spent(r.bits),unlock=training.gates[total-1];
 if(!r.fits)return unlock?name+' needs '+total+' points with this plan. Reach '+unlock+' shards or refund nodes.':'Refund nodes before adding '+name+'.';
 const costs=[];
 if(r.added)costs.push('learn '+r.added+' node'+(r.added===1?'':'s'));
 if(r.removed)costs.push('refund '+r.removed+' node'+(r.removed===1?'':'s'));
 const left=trainBudget(n)-total;
 return name+' · '+costs.join(' and ')+'. '+left+' point'+(left===1?'':'s')+' left after this change.';
}
function traceRoute(cell){
 const bits=activeBoard(plansByHero[h],n);
 const i=cell?+cell.dataset.id:-1;
 const proposed=i>=0?routeTo(bits,i,trainBudget(n)):null;
 for(const button of $('board').children){
  const k=+button.dataset.id;
  if(proposed?.fits&&has(bits^proposed.bits,k))button.dataset.preview=has(bits,k)?'refund':'learn';
  else delete button.dataset.preview;
 }
 $('trainingNotice').textContent=proposed?trainingHint(i,proposed):'Hover or focus a node to see the route before choosing.';
}
// Keyboard focus may scroll another row beneath a stationary pointer.
// Change the preview only when that pointer actually moves.
let hovered=null;
$('board').addEventListener('mousemove',e=>{
 if(!e.movementX&&!e.movementY)return;
 const cell=e.target.closest('button[data-id]');
 if(cell!==hovered){hovered=cell;traceRoute(cell)}
});
$('board').addEventListener('focusin',e=>{hovered=null;traceRoute(e.target.closest('button[data-id]'))});
$('board').addEventListener('mouseleave',()=>{
 if(hovered)traceRoute($('board').contains(document.activeElement)?document.activeElement:null);
 hovered=null;
});
$('board').addEventListener('focusout',()=>{hovered=null;traceRoute()});
grid('board',i=>{
 const plan=plansByHero[h],bits=activeBoard(plan,n),r=routeTo(bits,i,trainBudget(n)),name=trainingNode(h,i)[0];
 if(!r?.fits)return notice(trainingHint(i,r));
 const msg=r.added?'Learned '+name+' with '+r.added+' point'+(r.added===1?'':'s')+(r.removed?' and swapped the final node.':'.'):
  'Refunded '+name+(r.removed>1?' and '+(r.removed-1)+' dependent node'+(r.removed>2?'s':''):'')+'.';
 apply({...plan,lane:-1,bits:r.bits},msg);
});
function trainingList(plan,n){
 const bits=activeBoard(plan,n),order=plan.lane>=0?training.routes[plan.lane]:training.nodes.map((_,i)=>i);
 return order.filter(i=>has(bits,i)).map(i=>trainingNode(h,i)[0]);
}
function drawBoard(plan,bits,g,hp){
 const count=trainBudget(n),free=count-spent(bits),last=[12,13,14].find(i=>has(bits,i));
 const next=training.gates[count],finalNode=last?trainingNode(h,last)[0]:crew[h].signature[0];
 $('trainingTitle').textContent='Operator training · '+crew[h].name+' · '+free+' / '+count+' left · '+(last?'Active · ':'Signature preview · ')+finalNode;
 $('goTrain').textContent='Training · '+free+' left';
 $('trainingCount').textContent=free+' / '+count+' points left · '+(next?'Next at '+next+' shard'+(next===1?'':'s'):'All points open');
 $('trainClear').disabled=!bits;$('trainUndo').disabled=!historyByHero[h].length;
 $('lanes').innerHTML=training.lanes.map((title,i)=>'<button aria-pressed="'+(plan.lane===i)+'" data-id="'+i+'">'+title+'</button>').join('');
 $('board').innerHTML=training.nodes.map((_,i)=>{
  const [title,effect]=trainingNode(h,i);
  return '<button class="pair" aria-pressed="'+has(bits,i)+'" data-id="'+i+'"><b>'+title+'</b><span>'+effect+'</span></button>';
 }).join('');
 const perks=rewardText(g,hp);
 if(g.Guard)perks.push('shield floor '+fmt(hp*g.Guard));
 $('trainingEffect').textContent=perks.length?'Training on cast · '+perks.join(' · '):
  'Try Signature for '+crew[h].signature[0]+'. '+crew[h].signature[1];
}
function rewardText(g,hp){
 const perks=[];
 if(g.Mana)perks.push('+'+g.Mana+' mana');
 if(g.Mend)perks.push('+'+fmt(hp*g.Mend)+' HP');
 if(g.Load)perks.push('+'+pct(g.Load)+' magazine');
 for(const [key,what] of [['DashCD','evade'],['Heal','Heal'],['Pulse','Nova'],['Pet','pet'],['Pair','both spells']])
  if(g[key])perks.push('−'+sec(g[key])+' '+what);
 return perks;
}
document.onkeydown=e=>{
 if(e.ctrlKey&&e.key.toLowerCase()==='z'&&!e.target.matches('input')){e.preventDefault();$('undo').click()}
 if(e.target.matches('input,select'))return;
 if(e.key==='['||e.key===']'){e.preventDefault();selectHero(h+(e.key==='['?-1:1));$('roster').children[h].focus()}
};
function currentPath(){
 return pathPicks(plansByHero[h].route,number('level'));
}
function drawPath(){
 const path=crew[h].path,route=currentPath(),lv=number('level');
 const active=route[3]?path.choices[5+route[3]]:null;
 $('routeTitle').textContent='Operator path · '+(active?active[0]+' · '+path.choices[route[0]-1][0]:'Optional');
 $('routeBody').textContent=active?active[1]:lv<pathRules.level[0]?'Reach level 2 to unlock follow-up actions.':'Pick an opening to unlock both actions.';
 $('pathCommand').textContent=h===18?'Recall the fox first. Press D-pad down or Z again within 4s of recall to release.':'Press D-pad down or Z again within 4s to release.';
 for(const k of pathRules.order){
  const node=$('route'+k),options=path.choices.slice(k*2,k*2+2);
  const hint=lv<pathRules.level[k]?'Unlock at level '+pathRules.level[k]:k&&!route[0]?'Select an opening first':'Optional';
  const required=k===3&&!!route[0],key=h+'/'+required;
  if(node.dataset.pathKey!==key){
   node.innerHTML=(required?'':'<option value="0">None</option>')+options.map((p,j)=>'<option value="'+(j+1)+'">'+p[0]+'</option>').join('');
   node.dataset.pathKey=key;
  }
  node.disabled=lv<pathRules.level[k]||Boolean(k&&!route[0]);node.value=String(route[k]);
  $('info'+k).textContent=required?path.summary[route[k]-1]:route[k]?options[route[k]-1][1]:hint;
 }
 for(let side=0;side<2;side++){
  const btn=$('suggest'+side),next=suggestedPath(h,side,lv);
  btn.disabled=!next;
  btn.setAttribute('aria-pressed',String(!!next&&next===cleanPath(plansByHero[h].route,lv)));
  if(btn.dataset.hero!==String(h)){
   btn.innerHTML='<b>'+(side?'Alternate':'Standard')+' · '+path.choices[6+side][0]+'</b><span>'+path.summary[side]+'</span>';
   btn.dataset.hero=String(h);
  }
 }
}
for(const k of pathRules.order)$('route'+k).onchange=e=>{
 if($('route'+k).disabled)return;
 const plan=plansByHero[h],lv=number('level'),route=editPath(plan.route,lv,k,+e.target.value);
 if(route!==cleanPath(plan.route,lv))apply({...plan,preset:-1,route},'Path updated for '+crew[h].name+'.');
};
for(let side=0;side<2;side++)$('suggest'+side).onclick=()=>{
 const plan=plansByHero[h],lv=number('level'),route=suggestedPath(h,side,lv);
 if(route&&route!==cleanPath(plan.route,lv))apply({...plan,preset:-1,route},'Suggested path applied for '+crew[h].name+'.');
};
function checklist(){
 const b=build(plansByHero[h],n),c=crew[h],route=currentPath();
 return 'Fluxfall · '+c.name+' · '+c.power+' · '+n+' shards | '+(b.order.map(i=>c.talents[i][0]).join(' → ')||'No ranks')+' | '+b.choices.map((v,i)=>v?c.options[i*2+v-1][0]:'Default').join(' / ')+
  ' | LV '+number('level')+' · '+(route[0]?pathRules.order.map(i=>route[i]?c.path.choices[i*2+route[i]-1][0]:'None').join(' / '):'No operator path')+
  ' | Training · '+(trainingList(plansByHero[h],n).join(' → ')||'None');
}
$('share').onclick=async()=>{
 const copy=checklist();
 try{await navigator.clipboard.writeText(copy);notice('Build copied in purchase order.')}
 catch{const t=$('guide');t.value=copy;t.hidden=false;t.focus();t.select();notice('Press Ctrl + C to copy the selected checklist.')}
};
function render(){
 drawPath();
 const active=document.activeElement,focus=active.parentElement?.closest('#talents,#pairs,#presets,#board,#lanes');
 const attr=active.hasAttribute('data-clear')?'data-clear':'data-id',idx=active.getAttribute(attr);
 const plan=plansByHero[h],c=crew[h],a=plans[h],b=build(plan,n),r=b.r;
 const hp=number('hp'),shield=number('shield'),s=tempo(snap(h,r,b.choices,n),number('interval')),u=utility(s,+$('speed').value,shield,hp);
 const bits=activeBoard(plan,n),trainingBuff=trainingGains(h,bits),protectedHP=castShield(h,s,r,hp,shield,u,trainingBuff);
 drawBoard(plan,bits,trainingBuff,hp);
 document.documentElement.style.setProperty('--accent',a[1]);
 $('guide').hidden=true;
 [...$('roster').children].forEach((el,i)=>el.setAttribute('aria-pressed',i===h));
 if($('name').textContent!==c.name)$('portrait').src=images[h];
 $('name').textContent=c.name;$('role').textContent=a[0];$('power').textContent=c.power;
 $('cool').textContent=sec(s.Cooldown)+' cooldown';
 $('summary').textContent=h===20?a[2]+' '+
  ['Bright rays split to a foe within 6 m.','All light stays on one target.','Up to 2 foes per ray, 3 when bright.'][s.Mode]:
  h===21?a[2]+' Face a pack within a '+2*s.Radius+'° arc.':a[2];
 $('stats').innerHTML=preview(h,s,r,number('level'),hp).map(([k,v])=>'<div><dt>'+k+'</dt><dd>'+v+'</dd></div>').join('');
 const extra=[
  'Base magazine refilled on cast. Headshot bonus +'+pct(.08*r[3])+'.',
  'Damage taken −'+pct(.05*r[1])+'. Heal '+pct(.015*r[3])+' HP per kill.',
  'Kill recovery '+sec(.6*r[4])+'. Damage vs stunned +'+pct(.12*r[5])+'.',
  'Damage vs burning +'+pct(.15*r[1])+'. Kill recovery '+sec(r[5])+'.',
  'Marked damage +'+pct(.3+.12*r[2])+'. Stun '+sec(.8+r[5])+'.',
  'Gain '+(8*r[4])+' shield per hit, up to 100.',
  'Gain '+(4*r[5])+' shield per interception.',
  'Gun damage against captured targets +'+pct(.12*r[3])+'.',
  'Air control '+pct(s.Control)+'. '+(s.Mode===1?'No landing stun.':'Launch again after landing and cooldown.'),
  'Deploy up to '+meters(s.Range/100)+'. '+(s.Mode===2?'No shield pulses.':'Shield after all pulses '+fmt(Math.max(protectedHP,Math.min(.25*hp,protectedHP+Math.floor(s.Duration/2)*s.Shield*hp)))+'.')
 ];
 $('situation').hidden=h>=17||h<14&&h!==12&&!(h===13&&s.Mode===1);
 $('situationLabel').textContent=h===16?'Also hit on the way out':h===14?'Perfect first catch':h===15?'Crossed the lane':h===12?'No usable history':'Caught within 88 cm';
 $('scenario').hidden=$('payload').hidden=h<10;
 $('driveHint').hidden=h<22;
 if(h>=22)$('driveHint').textContent='Against ordinary, visible foes in the center of each pulse. Boss damage per pulse is capped at '+fmt(3.8/s.Shots)+'% of boss HP.'+
    (crew[h].drive.Effect==='Mend'?' Stay inside the pool for healing.':'')+
    (crew[h].drive.Center>1?' A center hit deals '+fmt(100*crew[h].drive.Center)+'% damage.':'')+
    (crew[h].drive.Charged>1?' A caught bolt empowers a return by '+fmt(100*(crew[h].drive.Charged-1))+'%. The estimate assumes no catches.':'');
 $('targetRow').hidden=h<18;
 $('tempoRow').hidden=h!==19;
 $('spellRow').hidden=h!==20&&h!==21;
 if(h>=10){
  const variant=$('variant').checked;
  const limit=h>=18?releaseLimit(s):h===16?s.Capacity:h===17||h===15?s.Shots:h===14?s.Capacity:h===12?(variant?Math.ceil(s.Shots/2):s.Shots):h===11?s.Capacity:s.Targets,range=$('amount');
  if(range.dataset.owner!==h+':'+limit){
   range.max=limit;range.value=limit;range.dataset.owner=h+':'+limit;
  }
  $('payloadLabel').textContent=h>=22?'Pulses landed':h>=18?['Attacks diverted','Notes scored','Ray attempts','Wave attempts'][h-18]:h===16?'Gun charges':h===17?'Shells landed':h===15?'Pulses taken':h===12?'Replay hits':h===13?'Distinct hits':h===10?'Visible marks':'Caught bolts';
  $('reading').textContent=range.value+' / '+limit;
  const x=h<18?payout(s,number('level'),hp,protectedHP,number('amount'),variant):null;
  if(h>=18){
   const count=$('targets'),spells=+$('spells').value,cap=targetLimit(s,spells);
   if(count.dataset.owner!==String(h)){
    count.dataset.owner=String(h);count.value=1;
   }
   count.max=cap;
   count.value=number('targets');
   $('targetCount').textContent=count.value+' / '+cap;
   $('result').textContent=describe(s,simulate(s,number('level'),hp,protectedHP,number('amount'),number('targets'),spells));
  }else if(h===16){
   $('result').textContent=fmt(x.damage)+' damage to one foe. '+fmt(x.back)+' returning'+(variant?' + '+fmt(x.single)+' outbound.':'.')+' Catch the same foe twice by strafing.';
  }else if(h===17){
   const effect=s.Stun?'Stun ordinary foes for '+sec(s.Stun)+'.':'+'+pct(s.Control)+' on '+s.Capacity+' gun hit'+(s.Capacity===1?'':'s')+' within '+sec(s.Mark)+'. One hit per trigger.';
   $('result').textContent=fmt(x.damage)+' damage to one foe. '+fmt(x.single)+' per shell. '+(x.n?effect:'Missed shots have no effect.');
  }else if(h===14){
   $('result').textContent=fmt(x.damage)+' per target'+(s.Mode===1?' or '+fmt(x.execute)+' below 35% HP':'')+'. Stun '+sec(x.stun)+' on regular foes.'+(x.n?'':' No parry bonus.');
  }else if(h===15){
   $('result').textContent=fmt(x.damage)+' per target at '+fmt(x.single)+' per hit. '+(variant?(s.Mode===2?'Up to '+x.mana+' mana.':'+'+fmt(x.gain)+' shield.'):'Cross the link to recover once.');
  }else{
  const result=h>=12?fmt(x.damage)+' total damage · '+fmt(x.single)+' per hit · +'+fmt(x.gain)+' shield.':h===10?fmt(x.damage)+' total damage · '+fmt(x.single)+' per strike.':
    s.Mode===1?'+'+fmt(x.gain)+' shield after catches · '+fmt(protectedHP+x.gain)+' final.':
      fmt(x.damage)+' damage per enemy · '+fmt(x.single)+' per bolt.';
  $('result').textContent=x.n?result+' Stun '+sec(x.stun)+(h>=12?' (no boss stun).':' ('+sec(x.stun*.2)+' vs boss).'):
    h>=12?'No hit. No shield.':h===10?'No visible marks. No impact.':'No bolts caught. No wave.';
  }
 }else $('result').textContent=extra[h];
 // Combine additive timer reductions and mana. Show only the net shield increase.
 const gains=rewardText({...trainingBuff,Mana:(trainingBuff.Mana||0)+u.Mana,
   Heal:(trainingBuff.Heal||0)+u.Recovery,Pulse:(trainingBuff.Pulse||0)+u.Recovery,
   DashCD:(trainingBuff.DashCD||0)+u.DashReduction,Load:h===0||h===4?0:trainingBuff.Load},hp);
 if(protectedHP>shield)gains.push('+'+fmt(protectedHP-shield)+' shield on cast');
 if(s.Stance===2&&!u.Shield)gains.push(+$('speed').value>=40?'Brace needs stillness':'Brace at cap');
 if(s.Stance===1&&!u.DashReduction)gains.push('Run to shorten evade');
 $('utility').textContent=gains.join(' · ')||'No extra cast bonus';
 $('undo').disabled=!historyByHero[h].length;
 $('count').textContent=n===20?'20+':n;
 $('shardInfo').textContent=n>=9?'All choices open':'Next choice at '+(Math.floor(n/3)+1)*3;
 $('remaining').textContent=b.left+' / '+budget(n)+' left';
 $('talents').innerHTML=c.talents.map(([name],i)=>{
  const locked=!open(r,i);
  return '<button class="node" data-id="'+i+'" data-on="'+!!r[i]+'" aria-disabled="'+(locked||!b.left||r[i]===2)+'"><b>'+name+'</b><span>'+talent(h,i,s.Mode)+'</span><footer><i class="'+(r[i]?'on':'')+'"></i><i class="'+(r[i]===2?'on':'')+'"></i><em>'+(locked?'Locked':r[i]+' / 2')+'</em></footer></button>';
 }).join('');
 $('presets').innerHTML=[0,1].map(i=>'<button data-id="'+i+'" aria-pressed="'+(plan.preset===i)+'">'+a[i+3][0]+'</button>').join('');
 $('purpose').textContent=plan.preset<0?'Custom plan. Choose a preset to see a suggested purchase order. Undo restores this plan.':a[plan.preset+3][3];
 $('pairs').innerHTML=['Resource','Movement','Power style'].map((label,i)=>{
  const locked=n<requires(i);
  return '<div class="choiceHead"><span class="unlock">'+label+' · '+requires(i)+' shards</span><button data-clear="'+i+'" '+(!b.choices[i]?'disabled':'')+'>'+(locked?'Locked':'Clear')+'</button></div><div class="grid">'+[0,1].map(j=>{
   const k=2*i+j,v=c.options[k];
   return '<button class="pair" data-id="'+k+'" aria-disabled="'+locked+'" aria-pressed="'+(b.choices[i]===j+1)+'"><b>'+v[0]+'</b><span>'+v[1]+'</span></button>';
  }).join('')+'</div>';
 }).join('');
 if(focus&&idx!==null){
  const next=focus.querySelector('['+attr+'="'+idx+'"]');
  (next?.disabled?focus.querySelector('[data-id="'+(+idx*2)+'"]'):next)?.focus({preventScroll:true});
 }
}
render();
__PLAYBACK__
</script></body></html>'''
data={'PLAYBACK':(here/'PilotPlayback.js').read_text(encoding='utf8'),'DATA':json.dumps(crew),'HASHES':json.dumps(hashes),'TRAINING':json.dumps(board),'PATH_RULES':json.dumps(path_data),
      'BUDGET':budget,'GATES':gates,'COOL':cool,'DEFAULTS':json.dumps(defaults),
      'DRIVE':drive,'MOVIES':json.dumps(movies),'SWITCH':switch,'UTILITY':utility,'IMAGES':json.dumps([portrait(n) for n in names]),
      'PERIOD':period,'GRACE':grace,'MAX_TARGETS':str(max_targets),**hits}
for key,value in data.items():
    tag='__'+key+'__'
    assert template.count(tag)==1,tag
    template=template.replace(tag,value)
dest.parent.mkdir(parents=True,exist_ok=True)
dest.write_bytes(template.encode())
print(dest,dest.stat().st_size)
