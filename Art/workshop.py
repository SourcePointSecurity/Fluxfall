"""Build the portable preview from the weapon archive and challenge rules."""
import json,re,sys
from pathlib import Path
here=Path(__file__).resolve().parent
project=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else here.parent
archive=(project/'Previews/Arsenal.html').read_text(encoding='utf8')
def data(key):return json.JSONDecoder().raw_decode(archive.split(key,1)[1])[0]
guns,meshes=data('const guns='),data(',packed=')
rules=(project/'Source/Flux/TempestRules.h').read_text()
curve=[[float(v) for v in re.findall(r'\d+(?:\.\d+)?',line)] for line in rules.split('Ladder[]={')[1].split('};')[0].splitlines() if '{' in line]
traits=re.findall(r'"([^"]+)"',rules.split('Names[]={')[1].split('};')[0])
scales=list(map(int,rules.split('Scales[]={')[1].split('};')[0].split(',')))
def constant(name):return int(re.search(r'\b'+name+r'=(\d+)',rules)[1])
assert len(guns)==1400 and len(meshes)==171 and len(curve)==6 and len(traits)==len(scales)==8
assert constant('UnlockCost')==12 and constant('DuplicateLimit')==6
names=re.findall(r'TEXT\("(\w+)"\)',(project/'Source/Flux/Finish.h').read_text(encoding='utf-8-sig').split('Models[]={')[1].split('};')[0])
catalog=(project/'Source/Flux/Progress.cpp').read_text(encoding='utf-8-sig').replace('#include "AfterstormCatalog.inl"',(project/'Source/Flux/AfterstormCatalog.inl').read_text(encoding='utf-8-sig')).replace('#include "HighwaterCatalog.inl"',(project/'Source/Flux/HighwaterCatalog.inl').read_text(encoding='utf-8-sig')).replace('#include "ArchipelagoCatalog.inl"',(project/'Source/Flux/ArchipelagoCatalog.inl').read_text(encoding='utf-8-sig')).replace('#include "ArsenalCatalog.inl"',(project/'Source/Flux/ArsenalCatalog.inl').read_text(encoding='utf-8-sig')).split('FFluxGun Catalog[]')[1].split('};')[0]
pairs=re.findall(r'\{TEXT\("([^"]+)"\),\s*(\d+)',catalog)
from ArsenalDesign import NAMES
assert len(names)==168 and names[67:]==NAMES and names[57:67]==['gannet','killick','snowline','thresher','fulmar','catspaw','polestar','cutwater','helmsman','shearwater']
assert [(g['name'],str(g['m'])) for g in guns]==pairs, 'Rebuild Arsenal.html first'
assert all(g['id']==i for i,g in enumerate(guns)) and set(g['m'] for g in guns)==set(range(len(names)))
assert all(g["art"]==(len(names)+g["dungeon"] if g["dungeon"]>=0 else g["m"]) for g in guns)
families=[name.upper() if name in ('ak','smg','lmg') else name.title() for name in names]

# Preproject the same gun preview geometry as the armory. Keep front-facing triangles.
def project(source):
    out=[]
    for r,g,b,x,y,z,x1,y1,z1,x2,y2,z2 in source:
        if (z1-z)*(x2-x)-(x1-x)*(z2-z)>=0:continue
        out.append((y+y1+y2,[r,g,b,x,z,x1,z1,x2,z2]))
    assert out
    return [item for _,item in sorted(out,reverse=True,key=lambda v:v[0])]
from WeaponTriangles import unpack
art=[project(unpack(m)) for m in meshes]

page="""<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Fluxfall · Afterstorm workshop</title>
<style>
:root{color-scheme:dark;--ice:#69f2da;--matte:#0e1a28;--border:#2d4558;--grey:#adc1d2;--gold:#ffcf7c}
*{box-sizing:border-box}
body{background:radial-gradient(ellipse at 82% 0%,#16344a,transparent 50%),#07101a;color:#ecf6fc;font:16px/1.42 system-ui,sans-serif;margin:0;min-height:100vh}
main{max-width:1280px;margin:auto;padding:20px 30px 36px}
.picker{display:grid;grid-template-columns:minmax(120px,.72fr) minmax(130px,1fr);gap:8px;align-items:center}
.picker select{width:100%;min-width:0}
@media(max-width:480px){.picker{grid-template-columns:1fr}}
header,.line,.bar,.buttons{display:flex;gap:12px;align-items:center;justify-content:space-between;flex-wrap:wrap}
header{padding:8px 0 18px;border-bottom:1px solid var(--border)}
header b{letter-spacing:.2em}em{color:var(--ice);font-style:normal}
h1{font-size:clamp(30px,4vw,48px);line-height:1;margin:23px 0 9px;letter-spacing:-.04em}
h2{font-size:22px;margin:0 0 14px}small,.caps{font-size:12px;letter-spacing:.09em;text-transform:uppercase;font-weight:700;color:var(--grey)}
.flag{color:var(--gold);font-size:13px;letter-spacing:.07em;font-weight:bold}
p{color:var(--grey);margin:8px 0 16px;font-size:15px}
button,select{font:inherit;font-size:15px;border:1px solid #405c71;background:#142739;color:inherit;border-radius:5px;padding:10px 12px;cursor:pointer;min-height:42px}
button:hover:not(:disabled),select:hover{border-color:var(--ice)}
button:disabled{cursor:default;opacity:.52}
button:focus-visible,select:focus-visible{outline:3px solid var(--gold);outline-offset:3px}
.primary{background:var(--ice);border-color:var(--ice);color:#062322;font-weight:700}
.bar{background:#112436;border-left:4px solid var(--ice);padding:13px 18px;margin:19px 0}
.bar span{display:grid;gap:0;font-size:22px;font-weight:700}
.gold{color:var(--gold)}
.columns{display:grid;grid-template-columns:1fr 1.03fr;gap:18px;align-items:start}
section{padding:20px;border:1px solid var(--border);background:var(--matte);border-radius:7px;min-width:0}
.tiers{display:grid;grid-template-columns:repeat(6,1fr);gap:5px}
.tiers button{padding:9px 2px;display:grid;gap:4px;font-size:19px;font-weight:bold}
.tiers small{font-size:11px;letter-spacing:0}
[aria-pressed=true]{border-color:var(--ice);box-shadow:inset 0 -3px var(--ice);color:var(--ice);background:#133435}
.values{display:grid;grid-template-columns:repeat(4,1fr);margin:14px 0;padding:14px 0;border-block:1px solid var(--border);gap:8px}
.values b{display:block;font-size:21px}
.buttons{justify-content:start;gap:8px}
.buttons button{flex:1 1 auto}
.note{padding:11px 0;color:var(--grey);font-size:14px;min-height:47px}
#gun{max-width:100%;width:100%;font-weight:650}
canvas{width:100%;height:134px;display:block;background:repeating-linear-gradient(90deg,#24374999 0px,transparent 1px,transparent 33px),radial-gradient(ellipse at center,#2d4958,#0b1824);margin:11px 0}
.slot{background:#0a1520;padding:10px 12px;min-height:70px;border-left:3px solid var(--border)}
.slot b{display:block;margin-top:4px;font-size:15px}
.pair{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin:9px 0}
.picker{display:grid;gap:6px;grid-template-columns:repeat(2,1fr);margin:8px 0}
.picker button{text-align:left;font-size:14px;min-height:54px;padding:7px 9px}
.picker small{display:block;font-size:11px;margin-top:4px}
.rule{height:1px;background:var(--border);margin:18px 0}
#log{background:#0a262b;padding:13px;border-left:3px solid var(--ice);color:#d4fcf5;font-size:15px;margin-top:14px;min-height:54px}
footer{color:var(--grey);font-size:14px;margin-top:18px}#trial{max-width:100%}
@media(max-width:870px){.columns{grid-template-columns:1fr}main{padding:14px}.bar span{font-size:18px}section{padding:14px}}
@media(max-width:490px){.values{grid-template-columns:repeat(2,1fr)}.tiers{grid-template-columns:repeat(3,1fr)}.line label,.line select{width:100%}}
</style>
<main>
<header><b>FLUXFALL　 /　 <em>AFTERSTORM</em></b><span class="flag">OFFLINE PREVIEW　 /　 NO PLAYER SAVES</span></header>
<div class="line"><div><h1>Afterstorm workshop</h1><p>Plan the next sector and try a different weapon trait.</p></div>
<div class="buttons"><select id="trial" aria-label="Scenario"><option>Veteran · Level 968</option><option>First challenge · Level 30</option><option>Hot drop · Level 300</option><option>Practice · Read only</option><option>All weapons · Level 1200</option></select><button id="reset">Restart trial</button></div></div>
<div class="bar"><span><small>Sector</small><b id="wave"></b></span><span><small>Active</small><b id="now"></b></span><span><small>Scheduled</small><b id="next"></b></span><span><small>Clear bonus</small><b id="bounty"></b></span><span class="gold"><small>Sparks</small><b id="wallet"></b></span></div>
<div class="columns">
<section>
<h2><em>01</em>　Choose your challenge</h2>
<div class="tiers" id="tiers"></div>
<div class="values"><span><small>District HP</small><b id="d"></b></span><span><small>Warden HP</small><b id="w"></b></span>
<span><small>Horde HP</small><b id="m"></b></span><span><small>Incoming</small><b id="in"></b></span></div>
<div id="reward" class="gold"></div><div id="lock" class="note"></div>
<div class="buttons"><button id="queue" class="primary">Schedule next</button><button id="lower">Lower now</button></div>
<p>Raising difficulty takes effect next sector. Lowering it immediately forfeits this sector’s clear bonus. Healing stays unchanged.</p>
<div class="rule"></div><h2><em>02</em>　Simulate rewards</h2>
<div class="line"><small id="quota"></small><small id="route"></small></div>
<p>From level 30, a duplicate with unchanged rarity and trait values earns one Spark, up to six each sector. A route pays two more, once.</p>
<div class="buttons"><button id="dupe">Duplicate +1</button><button id="objective">Route +2</button><button class="primary" id="clear">Clear sector</button></div>
<div id="log" role="status" aria-live="polite"></div>
</section>
<section>
<h2><em>03</em>　Research a secondary trait</h2>
<div class="picker"><select id="frame" aria-label="Weapon family"></select><select id="gun" aria-label="Sample weapon"></select></div>
<label id="qualityRow">Veteran sample <select id="quality" aria-label="Sample trait strength"><option>Polaris · 26</option><option>Aurum · 28</option><option>Aurora · 30</option></select></label>
<div class="note" id="behavior"></div>
<canvas width="980" height="268" id="stage" aria-label="Weapon profile"></canvas>
<div class="line"><small id="family"></small><small id="roll" class="gold"></small></div>
<div class="pair"><div class="slot"><small>Primary · fixed</small><b id="primary"></b></div><div class="slot" style="border-color:var(--ice)"><small>Active secondary</small><b id="secondary"></b></div></div>
<div id="conduit" class="note" aria-live="polite"></div><small>Available alternatives</small><div id="options" class="picker"></div>
<div class="buttons"><button id="buy" class="primary">Research</button><button id="restore">Restore original</button></div>
<div id="hint" class="note"></div>
</section></div>
<footer>Preview rules use the challenge tiers and all 1,400 weapons across 168 families. This preview uses ordinary level gates. In Expedition, earn dungeon arms by winning their matching dungeon. Trials use example rolls, assume ownership of eligible guns and let you compare top-grade trait values in Veteran or All weapons. Research requires Rare or better. Each alternate costs 12 Sparks to learn once per gun. You can freely switch learned traits or restore the original. Only one secondary applies at a time. Changing trials or refreshing clears this sandbox.</footer>
</main>
<script>
const DATA=__DATA__;
const {guns,curve,traits,scales,art,families,limit}=DATA, el=id=>document.getElementById(id),txt=(id,v)=>el(id).textContent=v;
const scenarios=[[968,298,0,12,336],[30,17,0,8,0],[300,103,4,24,151],[300,104,0,0,130],[1200,298,0,12,480]];
const tier=t=>t?'Tier '+t:'Standard';
let state,preview,selected,lastModel=-1;
el('quality').onchange=()=>{if(state.level>=900)render()};
function start(i){
 el('quality').selectedIndex=0;
 const [level,wave,active,sparks,gun]=scenarios[i];
 state={level,wave,active,scheduled:active,sparks,gun,practice:i===3,dupes:0,claimed:false,forfeit:false,slots:{}};
 preview=state.practice?0:Math.min(active+1,5);
 const filter=el('frame');filter.replaceChildren();
 filter.add(new Option('All families',-1));
 families.forEach((label,i)=>{
  const count=guns.filter(g=>g.m===i&&g.level<=level).length;
  if(count)filter.add(new Option(label+' · '+count,i));
 });
 filter.value=-1;populate(gun);
 notify(state.practice?'Practice shows the rules without spending Sparks.':'Try scheduling a tier, then clear the sector to activate it.');
}
function populate(preferred){
 const frame=+el('frame').value,list=el('gun');list.replaceChildren();
 const matches=guns.filter(g=>g.level<=state.level&&(frame<0||g.m===frame)).sort((a,b)=>a.name.localeCompare(b.name));
 for(const g of matches)list.add(new Option(g.name+(g.style?' · '+g.style:'')+' · LV '+g.level,g.id));
 const id=matches.some(g=>g.id===preferred)?preferred:matches[0].id;
 list.value=id;choose(id);
}
el('frame').onchange=()=>populate(state.gun);
function gear(){
 const id=state.gun,primary=id%8,original=(primary+3)%8;
 const slot=state.slots[id]??={primary,original,active:original,learned:[]};
 slot.value=state.level>=900?26+2*el('quality').selectedIndex:state.level>=300?22:8;
 return slot;
}
function choose(id){if(!guns[id]||guns[id].level>state.level)return;state.gun=id;const g=gear();selected=available(g)[0];render()}
function available(g){return traits.map((_,i)=>i).filter(i=>i!==g.primary&&i!==g.original)}
function fmt(i){let n=gear().value*scales[i]/10;return (n>0?'+':'')+n+'% '+traits[i]}
function notify(s){txt('log',s)}
function button(label,sub,value,callback){
 const b=document.createElement('button');b.textContent=label;const note=document.createElement('small');note.textContent=sub;
 b.append(note);b.setAttribute('aria-pressed',String(value));b.onclick=callback;return b;
}
function draw(model){
 if(lastModel===model)return;
 lastModel=model;
 const cv=el('stage'),ctx=cv.getContext('2d'),W=cv.width,H=cv.height;
 ctx.clearRect(0,0,W,H);
 let lo=Infinity,hi=-Infinity,bottom=Infinity,top=-Infinity;
 for(const row of art[model])for(let i=3;i<9;i+=2){lo=Math.min(lo,row[i]);hi=Math.max(hi,row[i]);bottom=Math.min(bottom,row[i+1]);top=Math.max(top,row[i+1])}
 let k=Math.min(W*.88/(hi-lo),H*.86/(top-bottom));
 for(const row of art[model]){
  ctx.fillStyle=ctx.strokeStyle='rgb('+row.slice(0,3).map(n=>Math.min(255,Math.round(n*1.3))).join(',')+')';ctx.lineWidth=.55;
  ctx.beginPath();
  for(let i=3;i<9;i+=2)ctx.lineTo(W*.5+(row[i]-(lo+hi)*.5)*k,H*.5-(row[i+1]-(top+bottom)*.5)*k);
  ctx.closePath();ctx.fill();ctx.stroke();
 }
}
function render(){
 const s=state,g=gear(),gun=guns[s.gun],r=curve[preview],locked=s.level<r[5],known=g.learned.includes(selected);
 const grant=n=>Math.min(n,limit-s.sparks);
 txt('dupe',s.sparks===limit?'Wallet full':'Duplicate +1');
 txt('objective',s.claimed?'Route claimed':'Route +'+grant(2));
 txt('wave',s.wave);txt('wallet',s.sparks);txt('now',tier(s.active));txt('next',tier(s.scheduled));txt('bounty',s.forfeit?'Forfeited':'+'+grant(curve[s.active][4]));
 const row=el('tiers');row.replaceChildren();
 curve.forEach((rule,i)=>row.append(button(i?'T'+i:'Base',s.level<rule[5]?'LV '+rule[5]:i===s.active?'Live':i===s.scheduled?'Next':'Open',preview===i,()=>{preview=i;render()})));
 ['d','w','m','in'].forEach((k,i)=>txt(k,r[i].toFixed(2)+'×'));
 txt('reward',tier(preview)+' · up to '+r[4]+' Sparks on clear');
 txt('lock',locked?'Requires operator level '+r[5]+'.':preview===5?'Highest tier unlocked.':'Next tier opens at operator level '+curve[preview+1][5]+'.');
 txt('lower',!s.forfeit&&preview<s.active?'Lower now · lose '+grant(curve[s.active][4]):'Lower now');
 txt('quota',s.dupes+' / 6 duplicate Sparks');txt('route',s.claimed?'Route complete':'Route available');
 el('queue').disabled=s.practice||locked||preview===s.scheduled;
 el('lower').disabled=s.practice||preview>=s.active;
 el('dupe').disabled=s.practice||s.dupes>=6||s.level<30||s.sparks===limit;el('objective').disabled=s.practice||s.claimed;el('clear').disabled=s.practice;
 el('qualityRow').hidden=s.level<900;txt('family',gun.cls+' / '+gun.sig);txt('roll',(s.level>=900?['Polaris','Aurum','Aurora'][el('quality').selectedIndex]:s.level>=300?'Eclipse':'Epic')+' sample · '+g.value+' base');
 txt('behavior',gun.behavior||families[gun.m]+' · '+gun.tree+' mastery');
 el('conduit').hidden=gun.m<39;
 if(gun.m>=47){
  txt('conduit',gun.dungeon<0?'Temper 5 · Both signatures on the same hit restore 5 mana or cut 0.5 s from the longest active spell cooldown. Toggle in the Forge.':
   gun.site+' · '+gun.perk+' · '+gun.effect+' '+gun.second+' · '+gun.upgrade);
 }else if(gun.m>=43){
  const bonus=['headshot damage','capacity','fire rate','reload time'][gun.m-43];
  txt('conduit','Drill reward · '+bonus+' on the next missing variant. At Temper 5 choose +1 round or +5 mana when both traits trigger.');
 }else if(gun.m>=39){
  const f=gun.m-39,spell=['Fireball','Ice Storm','Spirit Wolf','Chain Lightning'][f],pair=[[4,5],[0,7],[1,3],[2,6]][f];
  const cut=i=>pair.includes(g.primary)||pair.includes(i)?'0.80':'0.60';
  txt('conduit','At rank 5 · '+spell+' recovery on linked hits · '+cut(g.active)+' s now → '+cut(selected)+' s selected');
 }
 draw(gun.art);txt('primary',fmt(g.primary));txt('secondary',fmt(g.active));
 const choices=el('options');choices.replaceChildren();
 for(const i of available(g))choices.append(button(fmt(i),g.active===i?'Equipped':g.learned.includes(i)?'Learned · free':'12 Sparks',selected===i,()=>{selected=i;render()}));
 txt('buy',g.active===selected?'Equipped':known?'Equip for free':'Research · 12 Sparks');
 el('buy').disabled=s.practice||g.active===selected||(!known&&s.sparks<12);
 el('restore').disabled=s.practice||g.active===g.original;
 txt('hint',s.practice?'Campaign only.':!known&&s.sparks<12?'Need '+(12-s.sparks)+' more Sparks.':'Original secondary · '+fmt(g.original)+'.');
}
const paid=n=>'+'+n+(n===1?' Spark':' Sparks');
function act(id){
 const s=state,g=gear();if(el(id).disabled||s.practice)return;
 const earn=n=>{const gain=Math.min(limit-s.sparks,n);s.sparks+=gain;return gain};
 if(id==='queue'){s.scheduled=preview;notify(tier(preview)+' queued for sector '+(s.wave+1)+'.')}
 if(id==='lower'){s.scheduled=s.active=preview;s.forfeit=true;notify('Difficulty reduced. No clear bonus this sector.')}
 if(id==='dupe'){s.dupes++;earn(1);notify('Unchanged duplicate · +1 Spark.')}
 if(id==='objective'){s.claimed=true;notify('Route completed · '+paid(earn(2))+'.')}
 if(id==='clear'){
  const n=earn(s.forfeit?0:curve[s.active][4]);s.wave++;s.active=s.scheduled;s.forfeit=s.claimed=false;s.dupes=0;
  notify('Sector cleared · '+paid(n)+'. '+tier(s.active)+' is now active.');
 }
 if(id==='buy'){
  if(!available(g).includes(selected))return;
  if(!g.learned.includes(selected)){g.learned.push(selected);s.sparks-=12}
  g.active=selected;notify(guns[s.gun].name+' now uses '+fmt(selected)+'.');
 }
 if(id==='restore'){g.active=g.original;notify('Original restored. All researched options remain unlocked.')}
 render();
}
for(const id of ['queue','lower','dupe','objective','clear','buy','restore'])el(id).onclick=()=>act(id);
el('trial').onchange=el('reset').onclick=()=>start(el('trial').selectedIndex);
el('gun').onchange=()=>choose(+el('gun').value);
start(0);
</script></html>"""
payload=json.dumps(dict(art=art,guns=guns,families=families,limit=constant("SparkLimit"),curve=curve,traits=traits,scales=scales),separators=(',',':'))
(here.parent/'Previews/Workshop.html').write_text(page.replace('__DATA__',payload),encoding='utf8')
print(len(guns),'guns',len(art),'meshes',len(payload),'data bytes')
