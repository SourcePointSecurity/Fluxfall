"""Build the portable reference directly from the game's source catalog and preview meshes."""
from pathlib import Path
import re,json
root=Path(__file__).resolve().parents[1]
def file(name):
    return (root/'Source/Flux'/name).read_text(encoding='utf-8-sig')
s=file('Progress.cpp').replace('#include "AfterstormCatalog.inl"',file('AfterstormCatalog.inl')).replace('#include "HighwaterCatalog.inl"',file('HighwaterCatalog.inl')).replace('#include "ArchipelagoCatalog.inl"',file('ArchipelagoCatalog.inl')).replace('#include "ArchipelagoSigns.inl"',file('ArchipelagoSigns.inl'))
for sub in ('ArsenalCatalog.inl','ArsenalSigns.inl'):
    s=s.replace('#include "'+sub+'"',file(sub))
from WeaponTriangles import pack,unpack
import csv
def block(src,k):
    return src.split(k,1)[1].split('{',1)[1].split('}',1)[0]
def quoted(txt):return re.findall(r'TEXT\("([^"]+)"\)',txt)
def numbers(txt):return list(map(int,re.findall(r'\d+',txt)))
catalog=re.findall(r'\{TEXT\("([^"]+)"\),([^}]+)\}',s.split('FFluxGun Catalog[]')[1].split('};')[0])
signs=re.findall(r'\{TEXT\("([^"]+)"\),\s*(\w+),\s*(\w+)\}',s.split('FSignature Signs[]')[1].split('};')[0])
targets=quoted(block(s,'TCHAR* Targets[]'))
terms=re.findall(r'\w+',block(s,'enum ETrigger'))
classes=quoted(block(file('LootUI.cpp'),'const Groups[]'))
book=file('AuroraBook.h')
sites=quoted(book.split(' TCHAR* Site(')[1].split('}')[0])[:3]
terms_by_site=quoted(book.split(' TCHAR* Perk(')[1].split('}')[0])[:6]
effects_by_site=quoted(book.split(' TCHAR* Effect(')[1].split('}')[0])[:6]
masters=[int(re.search(r'\b'+n+r'=(\d+)',book)[1]) for n in ('Sunspoke','Counterflow','Lockwing')]
assert masters==[407,423,439] and len(terms_by_site)==len(effects_by_site)==6 and len(sites)==3
models=quoted(block(file('Finish.h'),'Models[]'))
cats=numbers(block(file('LootUI.cpp'),'Categories[]'))
arts=numbers(block(s,'int32 Groups[]'))
tiers=numbers(block(s,'int32 Thresholds[]'))[1:]
gates=numbers(block(s,'int32 ArtLevels[]'))
rarities=quoted(block(s.split('UFluxSave::RarityName(int32 Id)')[1],'Names[]'))
costs=numbers(block(s,'int32 Promote[]'))
assert len(rarities)==len(costs)==12 and len(gates)==15
# These two expressions use integer conditions, all valid in JavaScript too.
roll=s.split('int32 UFluxSave::RollLoot')[1]
quality=roll.split('const int32 Quality=')[1].split(';')[0]
floor=roll.split('const int32 Floor=')[1].split(';')[0].replace('Gun(Pick).Unlock','g.level').replace('AuroraBook::Zone(Pick)>=0&&JourneyId==1','expedition&&g.dungeon>=0')
assert 'Level/2' in roll and 'Elite?17:0' in roll and 'FMath::Min(30,Level/2)' in roll
behaviors=quoted(block(s,'Behaviors[]'))
assert len(models)==len(cats)==len(arts)==168 and len(terms)==len(targets)==93 and len(tiers)==16
assert len(behaviors)==31 and models[22:67]==['bullpup','breach','ion','harpoon','recurve','rampart','dynamo','skipper','cadence','bellows','cleaver','trident','pitch','duet','hailstone','shiver','diadem','sundog','chasm','bellvine','krait','bobbin','ratchet','accord','shrike','fanlight','tapper','stoker','longspur','cicada','tine','mainspring','turnstile','crosstie','palisade','gannet','killick','snowline','thresher','fulmar','catspaw','polestar','cutwater','helmsman','shearwater']
assert len(catalog)==len(signs)==1400
after=file('AfterstormBook.h')
styles=quoted(block(after.split(' TCHAR* Style(')[1],'Names[]'))
effects=quoted(block(after.split(' TCHAR* Effect(')[1],'Help[]'))
assert len(styles)==len(effects)==16 and 'Variant(Id)%4' in after
assert len(set(cats))==152 and len(set(classes[i] for i in cats))==152
high=quoted(block(file('HighwaterBook.h'),'Text[]'))
assert len(high)==16
isles=quoted(block(file('ArchipelagoBook.h'),'Text[]'))
assert len(isles)==len(set(isles))==48
growth=file('KilnGrowth.h')
marks=numbers(block(growth,'int Steps[]'))
assert marks==[0,5,20,60,150,360] and 'Lock=1.25f;' in growth
assert 'Trigger==FullBurst||Trigger==Crowned||Trigger==FanLink||Trigger==Sixth||Trigger==Crossfire?2*Base:Base' in s
assert len(set(g[0] for g in catalog))==len(set(g[0] for g in signs))==len(set(g[1:] for g in signs))==len(catalog)
hints=quoted(file('ArsenalHints.inl'))
fittings=[quoted(line) for line in file('ArsenalLabels.inl').splitlines() if 'TEXT(' in line]
ledger=[x.split('//')[0].strip(' {},').split(',') for x in file('ArsenalRegister.inl').splitlines() if 'EPump::' in x]
with (root/'Rounds/AtelierPlayback.tsv').open(encoding='utf8') as f:
    actions=list(csv.DictReader(f,delimiter='\t'))
assert len(actions)==len(hints)==840 and len(fittings)==len(ledger)==101
assert len(classes)==173 and len(set(tuple(r[i] for i in [6,8,9]) for r in ledger))==101
guns=[]
for i,(name,data) in enumerate(catalog):
    m,hit,rate,spread,reload,mag,pellets,level=map(lambda t:float(t.strip().rstrip('f')),data.split(','))
    m=int(m)
    sig,a,b=signs[i]
    def condition(t):
        return [targets[terms.index(t)],3 if t=='Opener' else 2 if t in ['Last','Shock','Edge','Triplet','Snared','Pierced','Banked','FullBurst','Crowned','FanLink','Sixth','Crossfire'] else 1]
    dungeon=masters.index(i) if i in masters else -1
    meta=dict(art=len(models)+dungeon if dungeon>=0 else m,dungeon=dungeon)
    if dungeon>=0:
        j=dungeon*2
        meta.update(site=sites[dungeon],perk=terms_by_site[j+1],effect=effects_by_site[j+1],second=terms_by_site[j],upgrade=effects_by_site[j])
    behavior=behaviors[m-22] if 22<=m<53 else ""
    if i>=560:
        j=i-560
        row=j//9 if j<216 else 24+(j-216)//8 if j<560 else 67+(j-560)//9 if j<632 else 75+(j-632)//8
        variant=j-8*row-min(24,row)-min(8,max(0,row-67))
        assert m==67+row
        label,prefix,idle,ready,flight=fittings[row]
        d=ledger[row]
        assert int(d[0])==row and int(d[3])==arts[m] and label==classes[cats[m]]
        house=classes[65+int(d[2])]
        record=actions[j]
        seq=record['string']
        assert (i,int(mag),int(level))==tuple(int(record[k]) for k in ('id','capacity','gate'))
        assert len(seq)==mag and seq.index('1')+1==int(record['first']) and seq.count('1')==int(record['procs'])
        assert abs(float(record['seconds'])*float(record['woven'])-float(record['power']))<.001
        meta.update(style=label,tune=variant,house=house,idle=idle,ready=ready,flight=flight,
                    effect=d[9].split('::')[1],motion=d[10].split('::')[1],pulse=d[6].split('::')[1],
                    technique={k:round(float(record[k]),5) for k in ('base','woven','seconds','power','prime','critical','finish')},seq=seq)
        behavior=hints[j]
    elif i>=512:
        assert m==61+(i-512)//8
        tune=(i-512)%4
        meta.update(style=models[m].title(),tune=tune)
        behavior=isles[i-512]
    elif i>=480:
        assert m==57+(i-480)//8
        tune=(i-480)%4
        meta.update(style=models[m].title(),tune=tune)
        behavior=high[4*(m-57)+tune]
    elif i>=448:
        assert m==53+(i-448)//8
        tune=(i-448)%4
        key=4*(m-53)+tune
        meta.update(style=styles[key],tune=tune)
        behavior=styles[key]+' · '+effects[key]
    guns.append(dict(id=i,m=m,**meta,behavior=behavior,name=name,cls=classes[cats[m]],tree=['Automatic','Close quarters','Precision'][arts[m]],hit=hit,period=rate,rpm=round(60/rate),mag=int(mag),pellets=int(pellets),level=int(level),spread=spread,reload=reload,sig=sig,a=condition(a),b=condition(b)))
import sys
mesh_dirs=[Path(folder) for folder in sys.argv[1:]]+[root/'Content/Models']
meshes=[]
# Resolve the same complete, animated receiver kits as Enamel::Model.
# Overlay directories have file-level precedence, like a Content merge.
def receivers():
    finish=file('Finish.h')
    if '--classic-receivers' in sys.argv[1:]:return
    def size(name):
        return next((p.stat().st_size for folder in mesh_dirs if (p:=folder/name).is_file()),-1)
    def use(i,name,limits):
        sizes=[size(name+'_'+part+'.tri') for part in limits]
        if all(n>=minimum for n,minimum in zip(sizes,limits.values())) and sum(sizes)==size(name+'_preview.tri'):
            models[i]=name
    if 'if(HeroReady(Id))' in finish:
        use(0,'kestrel',dict(frame=100001,action=10001,mag=10001))
        use(1,'courier',dict(frame=100001,action=10001))
    if 'if(ServiceReady(Id))' in finish:
        for i,(name,extra) in enumerate([('reed',['pump','shell']),('ox',['belt','roller']),('kite',['grip'])],2):
            use(i,name,dict.fromkeys(['frame','mag','action']+extra,9000))
receivers()
for name in models+['fanlight_sunspoke','stoker_counterflow','cicada_lockwing']:
    triangles=[]
    mesh=next((d/(name+'_preview.tri') for d in mesh_dirs if (d/(name+'_preview.tri')).is_file()),None)
    assert mesh, name
    for row in mesh.read_text().splitlines():
        v=list(map(float,row.split()))
        if not v:continue
        assert len(v)==12
        triangles.append([int(x) for x in v[:3]]+[round(x*100) for x in v[3:]])
    encoded=pack(triangles)
    assert all(tuple(a)==b for a,b in zip(triangles,unpack(encoded),strict=True))
    meshes.append(encoded)
assert all(meshes)
page="""<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Fluxfall · Weapon archive</title>
<style>
*{box-sizing:border-box}body{margin:0;padding:32px 5%;background:#07121d;color:#eaf1f5;font:16px system-ui;max-width:1610px;margin:auto}header,nav,.line{display:flex;align-items:center;justify-content:space-between;gap:14px;flex-wrap:wrap}a,small,em{color:#52e6db;text-decoration:none;font-style:normal}small,em,header,nav,aside{font:bold 13px ui-monospace,Consolas,monospace;letter-spacing:.07em}h1{font-size:clamp(26px,4vw,52px);letter-spacing:-.04em;margin:12px 0 20px}header{border-bottom:1px solid #295064;padding:0 0 17px}nav{padding:20px 0;justify-content:left}input,select,button{border:1px solid #305066;background:#122537;color:#f4fafc;padding:11px 14px;border-radius:3px;font:inherit}button,select{cursor:pointer}button:focus-visible,input:focus-visible,select:focus-visible{outline:2px solid #ffcc71}main{display:grid;grid-template-columns:minmax(278px,29%) 1fr;gap:26px}#rows{max-height:74vh;overflow:auto;scrollbar-color:#467083 #142435}#rows button{display:flex;width:100%;align-items:center;justify-content:space-between;text-align:left;border:0;margin-bottom:3px;gap:8px}b{font-weight:680}#rows small{display:block;margin-top:5px;font-size:11px}#rows button:hover{background:#234056}#rows button[aria-current=true]{background:#55e1d8;color:#061927}#rows button[aria-current=true] small{color:#153b47}article{padding:22px 26px;background:#0e1e2c;border-top:3px solid #56dfd3;min-width:0;align-self:start}canvas{width:100%;height:auto;display:block;touch-action:none;cursor:grab;background:radial-gradient(ellipse at center,#536e81,#1d3549)}aside{color:#93b1c5;margin:10px 0 16px;font-size:12px}#stats{display:grid;grid-template-columns:repeat(auto-fit,minmax(90px,1fr));gap:9px}#stats div{background:#192e41;padding:12px 9px}#stats small{font-size:10px}strong{font-size:20px;display:block}#sign{color:#ffca70;font-size:22px}section{border-top:1px solid #295064;margin-top:19px;padding-top:16px}p{line-height:1.55;margin:12px 0}footer{color:#aac0d0;font-size:13px;margin-top:16px}#count{margin-left:auto}@media(max-width:760px){main{grid-template-columns:1fr}#rows{max-height:185px}article{padding:14px}body{padding:18px 3%}}
#dungeon{margin:15px 0;background:linear-gradient(114deg,#233543,#111e35);border-left:4px solid #ffc06a;padding:14px 18px;line-height:1.5}
#dungeon strong{color:#ffc06a}#dungeon .line{flex-wrap:wrap;gap:12px;justify-content:flex-start}
#dungeon p{font-size:15px;margin:10px 0}#dungeon button{white-space:normal;background:#214556}
#dungeon div[role=status]{font-size:15px;color:#88ffe8;margin:8px 0 0}#dungeon a{color:#bdeaff}
#route{padding-top:8px;color:#a9bfd1;font-size:14px;line-height:1.6}
#level{width:94px}#meter{display:flex;height:12px;overflow:hidden;border-radius:2px;gap:1px}
#odds{display:flex;flex-wrap:wrap;gap:5px 17px;font-size:14px;margin-top:10px}
#meter i{display:block}#forecast{font-size:14px;color:#c2d1dd}#advice{font-size:14px;color:#c2d1dd}
label{display:inline-flex;align-items:center;gap:6px}input[type=checkbox]{accent-color:#4acfc7;width:17px;height:17px}
#compare{display:flex;flex-wrap:wrap;gap:9px;align-items:center;margin-top:12px}#compareText{font-size:15px;color:#c9e5ed;margin:.2em 0 .8em;line-height:1.6}
#compare button,#switchTemper{color:#81e6e0;background:#143743}#compare button:focus-visible,button:focus-visible{outline:3px solid #ffcb82;outline-offset:2px}
#technique{color:#ffc978;font-weight:580;line-height:1.55}
#switchTemper:disabled{color:#95a7b9;background:#192932}#temper p{line-height:1.5}
[hidden]{display:none!important}nav{flex-wrap:wrap}
@media(max-width:760px){header,.line{flex-wrap:wrap;gap:10px}#compare button{white-space:normal}}
#cycle{padding:17px;background:linear-gradient(115deg,#122b3d,#15263a);border-left:3px solid #ffc974;margin:4px 0 14px;line-height:1.5}
#cycle summary{color:#a6c3cc;font-size:14px;cursor:pointer}#cartridges{display:flex;gap:2px;height:15px;margin:13px 0}#cartridges i{flex:1;background:#486477;border-radius:2px}#cartridges i.hot{background:#ffc974}#atHit{font-size:14px;color:#d0eaf3;margin:8px 0}
</style>
<header><span>FLUXFALL　 /　 <em>ARSENAL</em></span><span>WEAPON ARCHIVE　 /　 1,400 WEAPONS</span></header>
<nav><input type="search" id="q" placeholder="Gun, trim, skill or trigger" aria-label="Search weapons"><select id="cls" aria-label="Weapon class"></select><select id="sort" aria-label="Sort"><option>Unlock level</option><option>Fire rate</option><option>Damage per shot</option><option>Magazine</option><option>Sustained DPS</option><option>Ideal DPS</option></select><label><input type="checkbox" id="newOnly"> Vector</label><label><input type="checkbox" id="kilnOnly"> Kiln</label><label><input type="checkbox" id="glassOnly"> Glassworks</label><label><input type="checkbox" id="starOnly"> Lodestar</label><label><input type="checkbox" id="brassOnly"> Brassline</label><label><input type="checkbox" id="auroraOnly"> Aurora</label><label><input type="checkbox" id="afterOnly"> Afterstorm</label><label><input type="checkbox" id="highOnly"> Highwater</label><label><input type="checkbox" id="isleOnly"> Archipelago</label><label><input type="checkbox" id="atelierOnly"> Atelier</label><select id="house" aria-label="Atelier foundry"><option value="">All foundries</option></select><label><input type="checkbox" id="vaultOnly"> Dungeon rewards</label><button id="reset" hidden>Reset filters</button><small id="count"></small></nav>
<div class="line" style="margin-bottom:16px;justify-content:flex-start"><small>LOOT PLANNER</small><label>Level <input type="number" id="level" value="30" min="1" max="99999" step="1" aria-label="Operator level"></label>
<label><input type="checkbox" id="elite"> Elite roll</label><label><input type="checkbox" id="expedition"> PvE Expedition</label><label><input type="checkbox" id="eligible"> Hide locked</label></div>
<main><div id="rows"></div><article><div class="line"><small id="type"></small><small id="lvl"></small></div><h1 id="name"></h1><strong id="behavior" style="color:#4acfc7"></strong>
<canvas id="stage" width="1000" height="370" tabindex="0" aria-label="3D gun model. Rotate with arrow keys."></canvas>
<aside>DRAG OR USE ARROWS TO ROTATE　 /　 DOUBLE CLICK TO RESET</aside><div id="stats"></div><p id="sustain" style="color:#add6ee"></p>
<p id="technique"></p>
<div id="cycle" hidden>
 <div class="line"><small id="flow"></small><b id="flight"></b></div>
 <div id="cartridges" role="img"></div><div id="pace"></div>
 <p id="atHit"></p>
 <details><summary>How to read a magazine</summary><p>Gold rounds land a technique. Compare a steady burst with the movement, aiming or timing shown above. The 120 Hz simulation includes preparation, full pellet contact and reload. It leaves out secondary targets, bonus headshot damage, gear and refunds. A low DPS technique can still pierce cover lanes, control a crowd or save ammo.</p></details>
</div>
<section id="dungeon" hidden aria-label="Dungeon reward preview">
<small>EXPEDITION   /   DUNGEON WEAPON</small>
<p><strong id="site"></strong> &nbsp; <span id="place"></span></p>
<p id="perk"></p><p id="second"></p>
<div class="line"><button id="win">Win once</button><button id="veteran">Qualifying win</button><button id="restart">Reset run history</button></div>
<div role="status" id="next"></div>
<p>Qualify on a repeat by clearing Veteran or finding all three secret caches in the same win. Gear and perk previews last only on this page.</p>
</section>
<div id="compare"><button id="benchmark">Keep for comparison</button><button id="clearBench" hidden>Clear comparison</button><button id="classmates">Show this class</button></div>
<p id="compareText" aria-live="polite"></p>
<section><div class="line"><b id="sign"></b><select id="tier" aria-label="Mastery tier"></select></div><label>Signature tuning　<select id="tune"><option>Standard</option><option>Primary</option><option>Secondary</option><option>Link</option></select></label><p id="conditions"></p><div id="route"></div><p id="method" style="color:#81e6e0"></p></section>
<section id="temper" hidden>
<div class="line"><small>TEMPER　 /　 CAMPAIGN</small><span id="temperRank"></span></div>
<p>One mark per successful technique shot, even with multiple pellets. At MK 3 or higher, meet both signature conditions in one hit while wielding this weapon to regain mana. The 1.25 s limit is shared across weapons. A fan counts once. At rank 5, Glassworks weapons can trade mana for spell recovery at the Forge with Y or C. Lodestar opens Conduit at 60 hits. The partner spell must be cooling down to spend the pulse.</p>
<section id="drills" hidden style="padding:12px;background:#1a2c36;border-left:3px solid #fabe6d">
<small>BRASSLINE   /   FIELD DRILL</small>
<p>Assume you own the selected gun. A crit or technique marks an enemy for 4 s. Kill three marked enemies in one sector with the same family. Train once per sector.</p>
<div class="line"><button id="drillOwn">Add another gun</button><button id="drillClear">Reset family</button></div>
<p id="drillResult" aria-live="polite"></p>
<small>The earliest missing variant is guaranteed. If your level is low, its blueprint waits for a qualifying kill at the required level. A full family earns up to 120 weapon XP instead.</small>
</section>
<div id="starGuide" hidden style="background:#102737;padding:14px;border-left:3px solid #54f5d8">
<label>Active trait <select id="trait"><option>Unmatched</option><option>Damage</option><option>Reload</option><option>Rate</option><option>Capacity</option><option>Spread</option><option>Headshot</option><option>Boss</option><option>Finisher</option></select></label>
<label>Seconds left <input type="number" id="clock" min="0" max="90" step=".05" value="2.5"></label>
<p id="channel" aria-live="polite"></p>
<small>Either active trait qualifies. Matching both gives the same bonus. Try researching an alternate in <a href="Workshop.html" style="color:#88f2ea">Workshop</a>.</small>
</div>
<div class="line"><label>Technique hits <input type="number" id="marks" value="0" min="0" max="360" step="1"></label><button id="nextRank">Next rank</button></div>
<button id="switchTemper" hidden>Choose spell recovery</button><p id="temperEffect" aria-live="polite"></p>
<p style="color:#afcdd9">Counts are local to this page and reset on reload.</p>
</section>
<section><small>RARITY ON DROP</small>
<p id="forecast" aria-live="polite"></p><div id="meter" aria-hidden="true"></div><div id="odds"></div><p id="advice"></p>
<footer>Odds apply once this gun has been selected for a drop. Duplicates preserve any higher rarity you already own. Gear caches, beacons, gold hunts, bosses and chapter rewards use elite rolls. Reserve a weapon on the elite request board in the Armory. Elite rolls introduce missing eligible Breakline families first, then crossbows, slugs, charge coils and bank discs in that order. Any model you already own counts. An eligible request takes precedence over an unclaimed Kiln or Glassworks discovery. Other elite discoveries introduce missing Kiln models, then Duet, Hailstone, Shiver, Diadem, Sundog, Chasm, Bellvine, Krait, Bobbin, Ratchet, Accord and Shrike, followed by Aurora, Afterstorm, Highwater and Archipelago families in catalog order, leaving duplicate rolls intact. Every third drop position also gives a regular discovery priority for the first missing eligible Lodestar family. After the starter drop, positions 6, 11, 16 and so on also prioritize new Brassline families on regular discoveries, skipping Lodestar positions. On a new regular drop after the starter, Aurora reserves positions 2, 7 and 13 in each block of 15. Afterstorm uses 4 and 14 to introduce Mainspring, Turnstile, Palisade and Crosstie in that order as levels allow. Highwater reserves positions 5 and 10 under the same conditions. Archipelago looks for a missing family at position 8 of each 15 when the same rules apply. Special reward floors are excluded from these odds. If just one eligible gun remains undiscovered, the next elite roll grants it.</footer></section>
<footer>Stats use the base model before rolls, training or operator bonuses. Sustained DPS includes reload time. For the seven Atelier foundries, the ideal column uses the better of the two measured rhythms. Afterstorm uses a full magazine fired from the hip with no stored wind or stance change. Damage and RPM in the stat row are catalog values. Both projections count gold chambers, the Cold bore opener, Line drive cadence and Flare hip damage. Ideal DPS holds full wind on Mainspring, picks the faster damage cycle for Turnstile and primes Fold by changing stance before each volley. All nine Palisade pellets hit. Highwater base DPS uses unprimed damage. Archipelago compares a steady magazine with a technique cycle. Both include normal Fulmar triples. Ideal cycles switch Catspaw targets, rest Polestar between shots, link Cutwater stances, vent Helmsman or switch from aimed Shearwater bolts to all three hip tines. These estimates count one foe per shot and exclude critical hits. Its ideal DPS assumes body hits, full contact, repeated discharges, an aimed Killick and a fully drawn Snowline after each reload. Ideal DPS models Kiln, Glassworks, Lodestar, Brassline and Aurora techniques. Aurora assumes an aimed opening, repeated pumps, one release every eight heat shots, successful lever returns, tracking a ground target and complete pairs. Secondary hits and optional perks are excluded except for Counterflow’s extra stored pulse. Sundog fan shards strike other targets. The perfect Chasm pair assumes a 0.50 s hold. Bellvine ideal includes the bloom on a surviving direct target. Krait uses continuous central hits without pausing for arcs. Bobbin assumes linked hits, Ratchet alternates pellet and primed slug, Accord holds a boss for the eighth-hit transfer and Shrike assumes full direct splash. Older families use base DPS for both. Technique projections assume ideal timing and a single target, excluding signatures, armor, crits, secondary enemies, chain damage and misses. Shiver ideal DPS includes its 0.48 s hold per fan and delayed shatter on surviving targets. Burst RPM is the average cadence. Beam damage excludes sustained fire. Hailstone splash excludes its direct target. A drop level marks eligibility. Tuning is a preview. No save files are read or changed. Guns in a family share a Blender model.</footer></article></main>
<script>
const guns=GUNDATA,packed=MESHDATA,tiers=TIERDATA,el=k=>document.getElementById(k);
// Decode one indexed model when selected. Keep just the three most recent turns.
const parts=[],cache=new Map();
function meshAt(id){
 if(cache.has(id))return cache.get(id);
 const raw=atob(packed[id]),bytes=new Uint8Array(raw.length);
 for(let n=0;n<raw.length;n++)bytes[n]=raw.charCodeAt(n);
 const dv=new DataView(bytes.buffer),n=dv.getUint32(0,true),mesh=[];
 for(let i=4+n*6;i<bytes.length;i+=9){
  const t=[bytes[i],bytes[i+1],bytes[i+2]];
  for(let j=i+3;j<i+9;j+=2){
   const k=4+dv.getUint16(j,true)*6;
   t.push(dv.getInt16(k,true),dv.getInt16(k+2,true),dv.getInt16(k+4,true));
  }
  mesh.push(t);
 }
 if(cache.size===3)cache.delete(cache.keys().next().value);
 cache.set(id,mesh);return mesh;
}
packed.forEach((_,id)=>Object.defineProperty(parts,id,{get:()=>meshAt(id)}));
let chosen=1120,yaw=-.27,tilt=.12;
const stage=el('stage'),ctx=stage.getContext('2d'),W=stage.width,H=stage.height;
let lastView='';
function draw(){
 const key=[guns[chosen].art,yaw,tilt].join(',');
 if(lastView===key)return;
 lastView=key;
 const mesh=parts[guns[chosen].art],c=Math.cos(yaw),s=Math.sin(yaw),v=Math.cos(tilt),u=Math.sin(tilt);
 let lo=Infinity,hi=-Infinity,bot=Infinity,top=-Infinity;
 let triangles=mesh.map(t=>{
   let a=[];
   for(let j=3;j<12;j+=3){
    let x=t[j]*c-t[j+1]*s,z=t[j]*s+t[j+1]*c,y=t[j+2]*v+z*u;
    lo=Math.min(x,lo);hi=Math.max(x,hi);bot=Math.min(y,bot);top=Math.max(y,top);
    a.push([x,y,z*v-t[j+2]*u]);
   }
   return [a,t];
 });
 let scale=Math.min(.88*W/(hi-lo),.82*H/(top-bot)),pix=ctx.createImageData(W,H),buf=pix.data,depth=new Float32Array(W*H).fill(-Infinity);
 for(let [a,t] of triangles){
  let [[x,y,z],[x1,y1,z1],[x2,y2,z2]]=a.map(([x,y,z])=>[W/2+(x-(hi+lo)/2)*scale,H/2-(y-(bot+top)/2)*scale,z*scale]);
  let dx=x1-x,dy=y1-y,dz=z1-z,ex=x2-x,ey=y2-y,ez=z2-z,n=dx*ey-dy*ex;
  if(Math.abs(n)<.001)continue;
  let nx=dy*ez-dz*ey,ny=dz*ex-dx*ez,l=.65+.58*Math.abs((-.34*nx-.77*ny+.54*n)/Math.hypot(n,nx,ny));
  const left=Math.floor(Math.min(x,x1,x2)),right=Math.ceil(Math.max(x,x1,x2)),end=Math.ceil(Math.max(y,y1,y2));
  for(let j=Math.floor(Math.min(y,y1,y2));j<=end;j++)for(let i=left;i<=right;i++){
   const p=((i-x)*ey-(j-y)*ex)/n,q=((j-y)*dx-(i-x)*dy)/n;
   if(p<0||q<0||p+q>1)continue;
   const d=z+p*dz+q*ez,k=j*W+i;if(d<depth[k])continue;
   depth[k]=d;buf[4*k]=t[0]*l;buf[4*k+1]=t[1]*l;buf[4*k+2]=t[2]*l;buf[4*k+3]=255;
  }
 }
 ctx.putImageData(pix,0,0);
}
const thresholds=MARKDATA,marksByGun=new Map(),timeByGun=new Set();
let bench=null;
function compare(){
 const g=guns[chosen],ref=bench;
 el('benchmark').textContent=ref?'Keep '+g.name:'Keep for comparison';
 el('clearBench').hidden=!ref;
 el('classmates').textContent='Filter to '+g.cls;
 el('benchmark').disabled=ref===g;
 const delta=n=>{const v=Math.round(n);return v>0?'+'+v:String(v)};
 const gap=flag=>Math.round(sustained(g,flag))-Math.round(sustained(ref,flag));
 el('compareText').textContent=!ref?'Choose a reference, then select a second weapon.':
 ref===g?ref.name+' is your reference. Pick a different weapon to compare.':
 'Against '+ref.name+' · '+delta(gap(false))+' base DPS · '+delta(gap(true))+' ideal DPS · '+delta(g.mag-ref.mag)+' ammo · '+delta((g.reload-ref.reload)*1000)+' ms reload';
 const h=g.hit,p=g.period;
 el('cycle').hidden=!g.technique;
 if(g.technique){
  const t=g.technique,n=g.seq.split('1').length-1,first=g.seq.indexOf('1')+1;
  el('technique').textContent=g.house+'  /  '+g.motion+' action · '+g.flight+' · '+g.effect.toLowerCase();
  el('flow').textContent=g.idle+'   →   '+g.ready;
  el('flight').textContent=n+' of '+g.mag+' empowered';
  el('cartridges').innerHTML=Array.from(g.seq,c=>c==='1'?'<i class="hot"></i>':'<i></i>').join('');
  el('cartridges').setAttribute('aria-label','Technique on rounds '+Array.from(g.seq,(c,i)=>c==='1'?i+1:0).filter(Boolean).join(', '));
  el('pace').textContent='First payoff on round '+first+'  ·  '+Math.round(t.power)+' damage in '+t.seconds.toFixed(2)+' s';
  el('atHit').textContent='Full technique contact  '+t.prime.toFixed(1)+(t.critical>t.prime?'   /   Precision  '+t.critical.toFixed(1):'')+(t.finish>t.prime?'   /   Execute  '+t.finish.toFixed(1):'')+(t.woven<t.base?'   ·   Steady fire wins on single-target DPS.':'');
  return;
 }
 if(g.m>=61){
  const k=g.tune,third=h*(k===2?1.56:1.30),rail=h*(k===2?1.73:1.49),linked=k===2?1.54:1.31;
  el('technique').textContent=[
   'Three-round string '+(2*h+third).toFixed(1)+' to one foe. The third shot reaches '+(k===0?'three':'two')+' in a line.',
   'Switching foes hits for '+(h*(k===2?1.64:1.45)).toFixed(1)+' damage. A miss does not extend your window.',
   'Charged rail '+rail.toFixed(1)+' damage with no spread. Release the trigger for '+(k===1?'0.55':'0.75')+' s.',
   'Linked fan '+(h*7*linked).toFixed(1)+' with all seven hits. Linked slug '+(h*6.05*linked).toFixed(1)+' damage.',
   (k===0?'Five':'Four')+' hot rounds at '+(h*(k===2?1.56:1.36)).toFixed(1)+' damage each.'+(g.id>=548?' Each pierces one more foe.':''),
   'Aimed skewer '+(h*2.42).toFixed(1)+' on the first foe. Hip trident '+(h*(k===2?3.50:3)).toFixed(1)+' with all three tines.'
  ][g.m-61];
  return;
 }
 if(g.m>=57){
  const k=g.tune;
  el('technique').textContent=[
   'Primed shot '+(h*1.23).toFixed(1)+' plus up to two arcs of '+(h*1.23*(k===2?.94:.70)).toFixed(1)+' within '+(k===0?'8.65':'6.50')+' m.',
   'Anchor burst '+(h*(k===0?1.92:1.64)).toFixed(1)+' on body hit. Splashes up to three targets within '+(k===2?'5.40':'3.65')+' m.',
   'Lance '+(h*(k===3?1.67:1.46)).toFixed(1)+'. Second and third hits retain '+(k===2?'91% and 79%':'74% and 54%')+'. Chill lasts '+(k===0?'0.68':'0.42')+' s on non-bosses.',
   'Primed salvo '+(h*g.pellets*(k===2?1.45:1.30)).toFixed(1)+' with all pellets. Quarter spread for '+(k===3?'5':'2.4')+' s or until fired.'
  ][g.m-57];
  return;
 }
 if(g.m>=53){
  el('technique').textContent=stormTechnique(g);
  return;
 }
 el('technique').textContent=[
 'Pair · '+(h*2.24).toFixed(1)+' damage over two hits · '+Math.round(1000*p)+' ms between shots.',
 'Skip · '+(h*1.35).toFixed(1)+' direct · '+(h*.15).toFixed(1)+'–'+(h*.45).toFixed(1)+' splash per nearby foe.',
 'Full fan · '+(h*3*1.19).toFixed(1)+' direct + '+(h*3*.15).toFixed(1)+' shatter · '+(p+.48).toFixed(3)+' s cycle.',
 'Crown · '+(h*1.35).toFixed(1)+' direct · '+(h*.45).toFixed(1)+' and '+(h*.28).toFixed(1)+' to other foes.',
 'Fan · '+(h*.4).toFixed(1)+' to each of two extra foes every four hits. No bonus on an isolated target.',
 'Twin shot · '+(h*8*2.4).toFixed(1)+' on perfect release at 0.50–0.68 s before shatter splash.',
 'Seed · '+(h*.75).toFixed(1)+' impact + '+(h*.55).toFixed(1)+' bloom. Stick a foe to heal.',
 'Sixth hit · '+(h*1.2).toFixed(1)+' damage. Timed restart delivers '+(h*.35).toFixed(1)+' to each of up to three other foes.',
 'Combined linked pair · '+(2.32*h).toFixed(1)+' damage. Splitting the pair can add '+(.24*h).toFixed(1)+' on the first foe.',
 'Slug · '+(7.5*h).toFixed(1)+' damage, or '+(9.75*h).toFixed(1)+' on a primed target.',
 'Transfer · three rounds at '+(1.18*h).toFixed(1)+' each. The first can intercept an incoming bolt.',
 'Rocket · '+(.85*h).toFixed(1)+' direct and up to '+(.35*h).toFixed(1)+' splash. Manual blast up to '+(1.25*h).toFixed(1)+' on the primary.',
 'Draw · '+(h*1.18).toFixed(1)+' direct and '+(h*.35).toFixed(1)+' to each of two nearby foes on a split.',
 'Pressure · '+(h*8*1.32).toFixed(1)+' for eight pellets. One Temper mark per shell.',
 'Surge · '+(h*1.75).toFixed(1)+' direct with '+(h*.62).toFixed(1)+' per neighbor. The beam reaches 12 m.',
 'Lever return · '+(h*1.28).toFixed(1)+' on a follow-up shot after landing a hit and holding aim.',
 'Tracking lock · '+(h*1.36).toFixed(1)+' on a fourth consecutive hit. Flyers need two.',
 'Fork · '+(h*2.24).toFixed(1)+' on a pair plus '+(h*.47).toFixed(1)+' on a nearby foe.'
 ][g.m-35]||'';
}
el('classmates').onclick=()=>{
 const g=guns[chosen];
 el('cls').value=g.cls;
 el('q').value='';
 for(const id of sets)el(id).checked=false;
 filter();
};
el('benchmark').onclick=()=>{bench=guns[chosen];compare()};
el('clearBench').onclick=()=>{bench=null;compare()};
function surges(g){
 const bank=g.id===423?2:1,cycle=8+bank;
 return bank*Math.floor(g.mag/cycle)+Math.max(0,g.mag%cycle-8);
}
// AfterstormCycle.h, FFireState::Plan. Compare complete magazines against one target.
function stormCycle(g,aim=false,charged=false){
 const n=g.mag,k=g.tune;
 let hit=g.hit*g.pellets,delay=g.period,bonus=0;
 if(g.m===53&&charged){
  hit*=1.135;
  delay*=k===1?.88:.97;
 }else if(g.m===54){
  hit*=aim?(k===2?1.39:1.29):.793;
  delay*=aim?1.19:k===1?.64:.74;
  // Count from a full magazine. A gold final shot uses exactly one multiplier.
  const last=k===3?1:0;
  bonus=hit*(Math.floor((n-last)/6)*(k===0?.51:.36)+last*.66);
 }else if(g.m===55){
  if(k===1)delay*=.918;
  if(k===2)bonus=hit*.24;
 }else if(g.m===56){
  if(k===2&&!aim)hit*=1.135;
  if(k===3&&charged)hit*=1.228;
 }
 return {hit,delay,dps:(hit*n+bonus)/(g.reload+delay*n)};
}
function stormTechnique(g){
 const k=g.tune,normal=stormCycle(g),sight=stormCycle(g,true),peak=stormCycle(g,false,true);
 const rate=cycle=>Math.round(60/cycle.delay)+' RPM';
 if(g.m===53)return 'Full wind · '+peak.hit.toFixed(1)+' per round at '+rate(peak)+' · '+(k===0?.63:.23)+' s of grace after strafing.';
 if(g.m===54){
  const gold=k===0?1.51:k===3?1.66:1.36;
  return 'Hip · '+rate(normal)+' · '+Math.round(normal.dps)+' DPS. Aimed · '+rate(sight)+' · '+Math.round(sight.dps)+' DPS. Aimed sixth · '+(sight.hit*gold).toFixed(1)+' damage.';
 }
 if(g.m===55)return 'Opening hit · '+(peak.hit*(k===2?1.24:1)).toFixed(1)+' at '+rate(peak)+'. Second and third targets take '+(k===0?'84% and 63%':'67% and 46%')+' of the shot.';
 return 'Nine pellets · '+peak.hit.toFixed(1)+' total on '+(k===3?'a primed volley.':'a full hip hit.');
}
// One-magazine estimates. Breakpoint jumps are intentional. A partial last
// string never gets a free finisher, surge, linked opener or steam reserve.
function isleCycle(g,perfect=false){
 const n=g.mag,k=g.tune;
 let hit=n,period=n*g.period;
 if(g.m===61){
  const finish=Math.floor(n/3);
  hit+=finish*(k===2?.56:.30);
  period=g.period*((n-finish)*.665+finish*(k===1?1.35:1.67));
 }else if(perfect){
  if(g.m===62)hit+=(n-1)*(k===2?.64:.45);
  if(g.m===63){
   const draw=k===1?.55:.75;
   period=draw+(n-1)*Math.max(g.period,draw)+g.period;
   hit=n*(k===2?1.73:1.49);
  }
  if(g.m===65){
   const bank=k===1?5:7,steam=k===0?5:4;
   let hot=0,vents=0;
   for(let i=bank;i<n;i+=bank+steam){vents++;hot+=Math.min(steam,n-i);}
   hit+=hot*(k===2?.56:.36);
   period+=Math.max(0,.13-g.period)*vents-.17*g.period*hot;
  }
  if(g.m===66)hit=n*(k===2?3.50:3);
 }
 if(g.m===66&&!perfect)hit=n*2.42;
 if(g.m===64){
  const pairs=Math.floor(n/2);
  hit=perfect?7+((n-pairs-1)*7+pairs*6.05)*(k===2?1.54:1.31):n*7;
 }
 return g.hit*hit/(g.reload+period);
}
function sustained(g,perfect=false){
 if(g.technique)return perfect?Math.max(g.technique.base,g.technique.woven):g.technique.base;
 if(g.m>=61)return isleCycle(g,perfect);
 if(perfect&&g.m>=57){
  const n=g.mag,k=g.tune;
  let extra=0,period=g.period,draw=0;
  if(g.m===57)extra=.23*Math.floor(n/(k===1?4:5));
  if(g.m===58){extra=(k===0?.92:.64)*Math.floor(n/2);period*=.935;}
  if(g.m===59){extra=(k===3?.67:.46)*n;draw=k===1?.4:.6;period=Math.max(period,draw);}
  if(g.m===60)extra=(k===2?.45:.30)*Math.floor(n/2);
  return g.hit*g.pellets*(n+extra)/(g.reload+n*period+draw);
 }
 if(g.m>=53&&g.m<57){
  const hip=stormCycle(g,false,perfect).dps;
  return perfect&&g.m===54?Math.max(hip,stormCycle(g,true).dps):hip;
 }
 const total=g.mag*g.hit*g.pellets;
 if(perfect&&g.m===37)return total*1.34/((g.mag/3)*(g.period+.48)+g.reload);
 if(perfect&&g.m===40)return total*1.2/(g.period+.50+g.reload);
 const boost=perfect?({30:1.45,32:1.12,33:1+.5*Math.floor(g.mag/3)/g.mag,34:1.20,35:1.12,36:1.35,38:1+.35/4,41:1.3,42:1+.2*Math.floor(g.mag/6)/g.mag,43:1+.32*Math.floor(g.mag/2)/g.mag,44:1+.21875*Math.floor(g.mag/2)/g.mag,45:1+.54*Math.floor(g.mag/8)/g.mag,46:1.20,
 47:1.18,48:1+.32*(g.mag-1)/g.mag,49:1+.75*surges(g)/g.mag,50:1+.28*(g.mag-1)/g.mag,
 51:1+.36*Math.floor(g.mag/4)/g.mag,52:1+.24*Math.floor(g.mag/2)/g.mag}[g.m]||1):1;
 const time=g.mag*g.period*(perfect&&g.m===31?.79:1)+g.reload;
 return total*boost/time;
}
function temper(){
 const g=guns[chosen],box=el('temper');box.hidden=g.m<30;el('starGuide').hidden=g.m<39||g.m>=43;
 if(box.hidden)return;
 const count=marksByGun.get(chosen)||0,rank=thresholds.filter(h=>h<=count).length-1;
 const next=thresholds[rank+1],ready=+el('tier').value>=2;
 el('temperRank').textContent='Rank '+rank+' / 5';
 el('nextRank').disabled=next===undefined;
 const brass=g.m>=43&&g.m<47,star=g.m>=39&&g.m<43,unlock=star?3:5,swap=el('switchTemper'),time=timeByGun.has(chosen)&&rank>=unlock&&g.m>=35;
 swap.hidden=g.m<35;swap.disabled=rank<unlock;
 swap.textContent=rank<unlock?(brass?'Ammo':'Spell recovery')+' at rank '+unlock:time?'Choose mana':brass?'Choose ammo':star?'Choose Conduit':'Choose spell recovery';
 if(star){
  const f=g.m-39,spell=['Fireball','Ice Storm','Spirit Wolf','Chain Lightning'][f],pair=[[4,5],[0,7],[1,3],[2,6]][f];
  const match=pair.includes(el('trait').selectedIndex-1);
  const left=Math.max(0,Math.min(90,Number(el('clock').value)||0)),cut=.12*Math.max(3,rank)+(match?.2:0);
  const source=['spread or headshot','damage or finisher','reload or capacity','rate or boss'][f];
  el('channel').textContent=(rank<3?'Rank 3 preview':time?'Conduit active':'Conduit preview')+' · '+spell+' '+left.toFixed(2)+' → '+Math.max(0,left-cut).toFixed(2)+' s · '+cut.toFixed(2)+' s maximum. '+source+(match?' adds 0.20 s.':' would add 0.20 s.');
 }
 el('temperEffect').textContent=(!ready?'Second condition unlocks at MK 3. ':time&&brass?'Both conditions refill 1 round if there is room and you are outside a reload. ':time&&star?'Both conditions shorten your partner spell timer. ':time?'Both conditions cut 0.5 s from the longest spell timer. ':rank?'Both conditions return '+rank+' mana. ':'Earn your first rank. ')+
  (next===undefined?'Maximum Temper.':(next-count)+' more hits to rank '+(rank+1)+' at '+next+'.');
}
el('trait').onchange=el('clock').oninput=temper;
el('switchTemper').onclick=()=>{
 if(guns[chosen].m<35||(marksByGun.get(chosen)||0)<(guns[chosen].m>=39&&guns[chosen].m<43?60:360))return;
 if(!timeByGun.delete(chosen))timeByGun.add(chosen);
 temper();
};
el('marks').oninput=()=>{
 marksByGun.set(chosen,Math.min(360,Math.max(0,Math.floor(+el('marks').value||0))));if(marksByGun.get(chosen)<(guns[chosen].m>=39&&guns[chosen].m<43?60:360))timeByGun.delete(chosen);temper();
};
el('marks').onchange=()=>el('marks').value=marksByGun.get(chosen)||0;
el('nextRank').onclick=()=>{
 const n=thresholds.find(h=>h>(marksByGun.get(chosen)||0));if(n===undefined)return;
 el('marks').value=n;el('marks').oninput();
};
function signature(){
 temper();
 let g=guns[chosen],n=+el('tier').value;
 const tune=el('tune').selectedIndex;
 const boost=(amount,pick)=>tune===1||tune===2?Math.floor(tune===pick?(3*amount+1)/2:amount/2):amount;
 const a=boost((5+3*n)*g.a[1],1),b=boost(3*Math.max(2,n)*g.b[1],2);
 el('conditions').textContent='+'+a+'% '+g.a[0]+'　 /　 '+(n===1?'At MK 3, ':'')+'+'+b+'% '+g.b[0]+(tune===3?'　 /　 +18% when both trigger at MK 3 or above':'');
 const tip=['Fire through a front target. Only the second and third enemies can trigger a piercing bonus.',
 'Aim down sights for the choke. Hip shots retain the base slug and cannot trigger the aimed bonus.',
 'Hold to automatic discharge for full charge. Tapping still fires at base power.',
 'Shoot a wall first. A direct hit earns no bank bonus.',
 'Release after a shot and press again on the beat. At base speed, press '+Math.round(1000*(g.period-Math.min(.106,.33*g.period)))+' to '+Math.round(1000*(g.period+Math.min(.149,.46*g.period)))+' ms after the shot. Holding fires normally.',
 'Aim for 0.43 s to pre-spin, then sustain fire. At 98% spin, each interval falls to 79% of base.',
 'Aim to converge the two fans. At 96% choke, a hit with the focused spread counts once per shot.',
 'One burst per tap. Land all three bullets on the same target. Only the third counts for Temper.',
 'Attach a charge directly to an enemy. Wall explosions and nearby splash do not count for Temper.',
 'Alternate hands and hit the same foe twice within 0.64 s. Each pair boosts the second shot. A miss clears your link.',
 'Aim low. One ground bounce boosts the next direct impact. The 3.6 m blast excludes the direct target and never earns extra Temper.',
 'Tap for one blade or hold 0.24 s for two, 0.48 s for three. Aim for convergence. Embedded blades shatter after 0.45 s for 15% of base damage. Only a full fan earns Temper.',
 'Land three hits to crown shot four. The crown can arc to two other visible targets, up to 6.25 m per hop. A miss resets the streak. Uses ammo, no mana.',
 'Keep landing shots. Every fourth hit splits into two smaller rays toward nearby foes.',
 'Tap for one shell. Hold 0.28 s for both barrels. Release from 0.50 to 0.68 s to freeze and shatter. One extra reserve shell at MK 9.',
 'Stick a living target with the seed for healing. Splash alone never improves Temper.',
 'Hit one foe six times for a stronger round. Release, then fire again within 0.15 to 0.45 s to chain lightning.',
 'Fire a pair. Land both hits while aiming, or crit with the first. The linked second shot earns Temper.',
 'Alternate a pellet blast with a slug. Land four pellets, then slug that foe within two seconds. A primed slug can hit one more enemy.',
 'After three hits or a kill, switch targets within one second. Against bosses stay on one target for eight hits. Only the transfer earns Temper.',
 'Hold for at least 0.18 s, then release before impact. The nearest enemy in the blast can earn Temper. A manual airburst cannot crit.',
 'Hold aim until the bow reads NOCKED. The next hit sends two shards to visible neighbors. Each re-draw needs 0.32 seconds at steady aim.',
 'Release, then tap again during the pump. Hold or tap at the end to fire a boosted shell. Release never fires a shell by itself.',
 'Release while the heat marker is amber, from 62 to 92 percent. Your next shot spends a pulse even on a miss. Shooting continuously leaves you past the window.',
 'After landing a hit, hold aim for 60 percent of the lever cycle. Your next shot gets the bonus. A miss resets the chain.',
 'Stay on one target for four consecutive hits within 0.72 seconds of each other. Flyers count twice. A miss or changing victims resets the lock.',
 'Tap to commit two rounds. Land both for a stronger second hit that arcs to a visible neighbor. Swapping ends the pair.'][g.m-26];
 const notes={
  Pierce:'Line up three targets. Each follow-through loses some power.',
  Chain:'Tag the nearest foe in a cluster. A live arc can jump to two more foes.',
  Blast:'Prime before the crowd closes. A blast can hit up to three nearby foes.',
  Freeze:'Use the freeze to hold a charging enemy in place for a follow-up shot. Bosses resist it.',
  Scorch:'The hit leaves a burn on ordinary enemies for 1.46 seconds. A stronger burn takes over.',
  Quick:'After a successful technique, the next shot can leave 40% sooner.',
  Needle:'Tighten the pattern for a precision hit. A critical technique carries extra power.',
  Return:'Score a technique to feed a round back into the magazine. Low-ammo variants refund only once.',
  Stagger:'A short stagger on ordinary enemies gives you room to reposition between shots.',
  Execute:'Spend the prepared round on a wounded foe for a stronger finishing hit.',
  Surge:'The prepared hit gains extra direct power. Save it for a clear sightline.'
 };
 el('method').textContent=g.technique?g.idle+' → '+g.ready+'. '+notes[g.effect]+(g.tune===8&&g.effect!=='Blast'?' This variant chains to as many as three nearby foes.':''):g.m>=53?[
  'Move sideways until charged. Full wind holds down to 60% energy. Each shot spends 4.5% of the meter.',
  'Every sixth round is gold. Reloading starts the count again. Last word also charges the final round, once.',
  'Pierce into a second target or score an aimed critical hit.'+(g.tune===2?' The first shot from a full magazine also qualifies.':''),
  'Finish aiming for a center hit or fire from the hip for an outer pellet hit.'+(g.tune===3?' Switch fully between the two to prime one volley for 1.35 s.':''),
  'Keep landing hits within 2.8 s. Crits count twice.'+(g.tune===3?' Aimed crits count three times.':'')+' The next hit after the meter fills spends the charge.',
  'Mark a living target and hit it again to detonate within '+(g.tune===1?'4':'2')+' s.'+(g.tune===3?' A critical detonation hits at 2.12 times damage.':''),
  'Hold aim until ICE LANCE. Line up three foes and fire. Firing spends the charge.',
  'Connect with '+(g.tune===1?'four':'five')+' of nine pellets. Your next volley spends the charge and cannot prime itself.',
  'Hold fire for a three-shot rhythm. Keep the gap under 0.56 s to finish the string. Stop after any round to save ammunition.',
  'Hit a different enemy before the switch meter fades. Each contact restarts the '+(g.tune===1?'5':'3')+' s window.',
  'Let go of fire until RAIL READY. You can aim or move during the rest. Firing spends the rail charge.',
  'Land a hip shot and then aim fully for a linked slug, or reverse the order. Change stance after every hit within '+(g.tune===1?'5':'3')+' s.',
  'Fire '+(g.tune===1?'five':'seven')+' ordinary shots. Lift the trigger for 0.13 s and spend your hot rounds within four seconds. Hot rounds cannot fuel a new vent.',
  'Catch a foe with either side tine from the hip. When aiming, strike a weak point or a second target behind the first.'
 ][g.m-53]:tip||'';
 const mk=tiers[n-1],xp=10*(mk-1)*(mk+6),pts=artGates.filter(v=>mk>=v).length;
 el('route').textContent='At MK '+mk+' · '+xp.toLocaleString('en-US')+' total weapon XP · '+pts+' Weapon Arts points'+
 (n<tiers.length?' · Next tier at MK '+tiers[n]:' · Final signature tier');
}
const artGates=GATEDATA,rarity=RAREDATA,costs=COSTDATA,colors=['#b8cad9','#7cec9c','#72c5ff','#d099ff','#ffad4e','#ff7183','#46eed7','#ffdb69','#ff7cca','#c1efff','#ffd380','#70ffe2'];
const level=()=>Math.max(1,Math.min(99999,Math.floor(Number(el('level').value)||1)));
const clears=[0,0,0],upgraded=[false,false,false];
const expeditionMode=()=>el('expedition').checked;
function available(g,lv,expedition=expeditionMode()){
 return expedition&&g.dungeon>=0?clears[g.dungeon]>0:lv>=g.level;
}
function reward(g,n){
 return n>=6?11:n>=3?10:n>=2?9:n>=1?6+g.dungeon:0;
}
function distribution(g,Level,Elite,expedition=expeditionMode()){
 const counts=Array(rarity.length).fill(0),lower=MINEXPR;
 if(available(g,Level,expedition))for(let r=0;r<100;r++){
  const Chance=r+(Elite?17:0)+Math.min(30,Math.floor(Level/2)),q=QUALITEXPR;
  counts[Math.max(q,lower,expedition&&g.dungeon>=0?reward(g,clears[g.dungeon]):0)]++;
 }
 return counts;
}
const acquired=new Set();
function drill(){
 const g=guns[chosen];el('drills').hidden=g.m<43||g.m>=47;
 if(g.m<43||g.m>=47)return;
 const rows=guns.filter(o=>o.m===g.m);
 const next=rows.find(o=>o.id!==chosen&&!acquired.has(o.id));
 el('drillOwn').disabled=!next;
 el('drillOwn').textContent=next?'Add '+next.name:'Family complete';
 const stat=['headshot damage','capacity','fire rate','reload time'][g.m-43];
 el('drillResult').textContent=next?(level()>=next.level?'Earn ':'Bank ')+next.name+' · Level '+next.level+' · '+stat+' trait':g.name+' · +120 weapon XP';
}
el('drillOwn').onclick=()=>{const next=guns.find(o=>o.m===guns[chosen].m&&o.id!==chosen&&!acquired.has(o.id));if(next)acquired.add(next.id);drill()};
el('drillClear').onclick=()=>{for(const g of guns)if(g.m===guns[chosen].m)acquired.delete(g.id);drill()};
function previewDungeon(g){
 const z=g.dungeon;
 el('dungeon').hidden=z<0;
 if(z<0)return;
 const n=clears[z];
 el('site').textContent=g.site;
 el('place').textContent='Win this dungeon for '+g.name+'. Other modes open it at LV '+g.level+'.';
 el('perk').textContent=g.perk+' · '+g.effect;
 el('second').textContent=g.second+' · '+g.upgrade+' Outside Expedition it unlocks at MK 100.';
 el('win').textContent=n?'Another win':'First win';
 el('veteran').disabled=!n;
 el('restart').disabled=!n;
 el('next').textContent=(n?n+(n===1?' win · ':' wins · ')+rarity[reward(g,n)]+' floor · '+(upgraded[z]?g.second+' active':'Base perk only')+' · ':'')+
  'Next win guarantees '+rarity[reward(g,n+1)]+' or better.';
}
function recordWin(excellence){
 const z=guns[chosen].dungeon;
 if(z<0||(excellence&&!clears[z]))return;
 if(excellence)upgraded[z]=true;
 clears[z]++;
 el('expedition').checked=true;
 filter();
}
el('win').onclick=()=>recordWin(false);
el('veteran').onclick=()=>recordWin(true);
el('restart').onclick=()=>{
 const z=guns[chosen].dungeon;
 if(z>=0){clears[z]=0;upgraded[z]=false;filter()}
};
function plan(){
 drill();
 const g=guns[chosen],lv=level(),elite=el('elite').checked,rolls=distribution(g,lv,elite);
 const pool=guns.filter(x=>available(x,lv)).length,locked=!available(g,lv);
 const hunt=expeditionMode()&&g.dungeon>=0;
 previewDungeon(g);
 const next=guns.filter(x=>x.level>lv&&(!expeditionMode()||x.dungeon<0)).sort((a,b)=>a.level-b.level)[0];
 const upcoming=next?guns.filter(x=>x.level===next.level).map(x=>x.name).join(', '):'';
 const lead=g.id<2?'Starter · Common · duplicate odds. ':locked&&hunt?'Beat '+g.site+' for the first copy. ':locked?g.name+' unlocks at level '+g.level+'. ':'';
 el('forecast').textContent=lead+pool+' of '+guns.length+' eligible　 /　 '+
   (next?'Level '+next.level+' adds '+upcoming:pool<guns.length?'Dungeon clears open the remaining rewards':'Full catalog unlocked');
 const idx=rolls.map((n,i)=>i).filter(i=>rolls[i]>0);
 el('meter').innerHTML=idx.map(i=>'<i style="flex:'+rolls[i]+';background:'+colors[i]+'"></i>').join('');
 el('odds').innerHTML=idx.map(i=>'<b style="color:'+colors[i]+'">'+rarity[i]+' '+rolls[i]+'%</b>').join('');
 el('advice').textContent=locked&&hunt?'Use the dungeon preview to include this gun in later rolls.':locked?'Raise the operator level to preview this drop.':
  idx[0]===11?'Aurora is the highest grade.':
  'Promotion from '+rarity[idx[0]]+' to Aurora costs '+costs.slice(idx[0]).reduce((a,b)=>a+b,0).toLocaleString('en-US')+' Alloy in total. Zenith needs MK 60, Polaris 90, Aurum 125 and Aurora 175.';
}
function show(g){
 chosen=g.id;el('behavior').textContent=g.behavior;el('type').textContent=(g.cls+'　 /　 '+g.tree+' arts').toUpperCase();el('name').textContent=g.name;el('lvl').textContent=expeditionMode()&&g.dungeon>=0?g.site:'LEVEL '+g.level;
 el('stats').innerHTML=[['DAMAGE',g.hit+(g.pellets>1?' × '+g.pellets:'')],['RPM',g.rpm],['MAG',g.mag],['RELOAD',g.reload+'s'],['SPREAD',g.spread+'°']].map(([k,v])=>'<div><small>'+k+'</small><strong>'+v+'</strong></div>').join('');
 el('sustain').textContent='Sustained    '+Math.round(sustained(g))+' DPS'+(g.technique?'　 /　 Technique   '+Math.round(g.technique.woven)+' DPS':g.m>=30?'　 /　 Ideal technique    '+Math.round(sustained(g,true))+' DPS':'');
 el('marks').value=marksByGun.get(g.id)||0;
 compare();el('sign').textContent=g.sig;signature();plan();draw();
 for(let b of el('rows').children)b.setAttribute('aria-current',+b.value===chosen);
}
function filter(){
 let term=el('q').value.toLowerCase(),family=el('cls').value;
 let list=guns.filter(g=>(!el('eligible').checked||available(g,level()))&&(!el('newOnly').checked||(g.id>=152&&g.id<184))&&(!el('kilnOnly').checked||(g.id>=184&&g.id<224))&&(!el('glassOnly').checked||(g.id>=224&&g.id<272))&&(!el('starOnly').checked||(g.id>=272&&g.id<336))&&(!el('brassOnly').checked||(g.id>=336&&g.id<400))&&(!el('auroraOnly').checked||(g.id>=400&&g.id<448))&&(!el('afterOnly').checked||(g.id>=448&&g.id<480))&&(!el('highOnly').checked||(g.id>=480&&g.id<512))&&(!el('isleOnly').checked||(g.id>=512&&g.id<560))&&(!el('atelierOnly').checked||g.id>=560)&&(!el('house').value||el('house').value===g.house)&&(!el('vaultOnly').checked||g.dungeon>=0)&&(!family||family===g.cls)&&[g.name,g.sig,g.cls,g.behavior,g.a[0],g.b[0],g.tree,g.site,g.perk,g.second,g.house,g.ready,g.flight,g.effect,g.motion,g.idle].join(' ').toLowerCase().includes(term));
 let by=el('sort').selectedIndex,key=g=>[-g.level,g.rpm,g.hit*g.pellets,g.mag,sustained(g),sustained(g,true)][by];
 list.sort((a,b)=>key(b)-key(a));el('count').textContent=list.length+' MATCHES';el('rows').replaceChildren();
 for(let g of list){
   let b=document.createElement('button');b.value=g.id;b.innerHTML='<div><b>'+g.name+'</b><small>'+g.sig+'</small></div><small>'+(expeditionMode()&&g.dungeon>=0?(clears[g.dungeon]?'EARNED':'DUNGEON'):'LV '+g.level)+'</small>';b.onclick=()=>show(g);el('rows').append(b);
 }
 document.querySelector('article').hidden=!list.length;
 el('reset').hidden=!!list.length&&!term&&!family&&!el('house').value&&!el('eligible').checked&&!sets.some(k=>el(k).checked);
 if(list.length)show(list.find(g=>g.id===chosen)||list[0]);
}
el('cls').add(new Option('All classes',''));for(let c of new Set(guns.map(g=>g.cls)))el('cls').add(new Option(c,c));
tiers.forEach((v,i)=>el('tier').add(new Option('T'+(i+1)+'　 MK '+v,i+1)));
el('tier').onchange=el('tune').onchange=signature;for(let k of ['q','cls','sort','eligible'])el(k).oninput=filter;
const sets=['newOnly','kilnOnly','glassOnly','starOnly','brassOnly','auroraOnly','afterOnly','highOnly','isleOnly','atelierOnly','vaultOnly'];
for(const name of new Set(guns.map(g=>g.house).filter(Boolean)))el('house').add(new Option(name,name));
el('house').value='';
el('house').oninput=()=>{if(el('house').value)for(const other of sets)el(other).checked=other==='atelierOnly';filter()};
for(const current of sets)el(current).oninput=()=>{el('house').value='';if(el(current).checked)for(const other of sets)if(current!==other)el(other).checked=false;filter()};
el('expedition').oninput=filter;el('elite').oninput=plan;el('level').oninput=()=>el('eligible').checked?filter():plan();
el('level').onchange=()=>{el('level').value=level()};
el('reset').onclick=()=>{el('eligible').checked=el('newOnly').checked=el('kilnOnly').checked=el('glassOnly').checked=el('starOnly').checked=el('brassOnly').checked=el('auroraOnly').checked=el('afterOnly').checked=el('highOnly').checked=el('isleOnly').checked=el('atelierOnly').checked=el('vaultOnly').checked=false;el('q').value=el('cls').value=el('house').value='';filter()};
let last=null;stage.onpointerdown=e=>{stage.setPointerCapture(e.pointerId);last=[e.clientX,e.clientY]};
stage.onlostpointercapture=()=>last=null;
stage.onpointermove=e=>{if(!last)return;yaw+=(e.clientX-last[0])*.013;tilt+=(e.clientY-last[1])*.011;last=[e.clientX,e.clientY];draw()};
stage.ondblclick=()=>{yaw=-.27;tilt=.12;draw()};
stage.onkeydown=e=>{if(!e.key.startsWith('Arrow'))return;e.preventDefault();yaw+=(e.key==='ArrowLeft'?-.13:e.key==='ArrowRight'?.13:0);tilt+=(e.key==='ArrowDown'?-.13:e.key==='ArrowUp'?.13:0);draw()};
filter();
</script></html>"""
page=page.replace('MINEXPR',floor).replace('QUALITEXPR',quality)
for key,value in [('GUNDATA',guns),('MESHDATA',meshes),('TIERDATA',tiers),('MARKDATA',marks),('GATEDATA',gates),('RAREDATA',rarities),('COSTDATA',costs)]:page=page.replace(key,json.dumps(value,separators=(',',':')))
(root/'Previews').mkdir(exist_ok=True)
(root/'Previews/Arsenal.html').write_text(page,encoding='utf8')
print(len(guns),sum(map(len,meshes)),len(page))

