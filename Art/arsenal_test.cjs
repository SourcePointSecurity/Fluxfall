const fs=require("fs"),assert=require('assert');
function Option(k,v){this.value=v}
let pixels;
const ctx={createImageData:(w,h)=>({data:new Uint8ClampedArray(w*h*4)}),putImageData:p=>{pixels=p.data}};
function make(){return {value:'',checked:false,width:1000,height:370,selectedIndex:0,getContext:()=>ctx,children:[],add(b){if(!this.children.length)this.value=b.value;this.append(b)},append(b){this.children.push(b)},replaceChildren(){this.children=[]},setAttribute(){}}}
const nodes={},document={getElementById:k=>nodes[k]??=make(),createElement:make,querySelector:()=>nodes.article??=make()};
const js=fs.readFileSync("Previews/Arsenal.html","utf8").split("<script>")[1].split("</script>")[0];
eval(js+"\n"+String.raw`
assert.equal(parts.length,171);
assert.equal(chosen,1120);
assert.equal(el('rows').children.length,1400);
el('newOnly').checked=true;filter();assert.equal(el('rows').children.length,32);
el('q').value="Terminus";filter();assert.equal(el('rows').children.length,0);
el('newOnly').checked=false;filter();assert.equal(el('rows').children.length,1);
assert.equal(el('name').textContent,'Terminus');
el('q').value='nonsense-no-weapon';filter();assert(document.querySelector('article').hidden);
el('q').value='';el('newOnly').checked=false;
for(const g of new Set(guns.map(g=>g.cls))){
 el("cls").value=g;filter();assert(el("rows").children.length);
}
el("cls").value='';el("tier").value=10;
for(let k=0;k<6;k++){el("sort").selectedIndex=k;filter();assert(el("rows").children.length===1400)}
assert.equal(new Set(guns.map(g=>g.cls)).size,152);
for(let m=0;m<168;m++){
 let item=guns.find(g=>g.m===m);show(item);
 let count=0;
 for(let i=3;i<pixels.length;i+=4)count+=pixels[i]>0;
 assert(count>9000&&count<360000);
 assert(!el("conditions").textContent.includes('NaN'));
 if(m>=22){
  assert.equal(guns.filter(g=>g.m===m).length,m<26?6:m<35?8:m<39?12:m<47?16:(m>=67&&m<=90)||(m>=134&&m<=141)?9:8);
  if(m>=67)assert.equal(item.level,1+((m-67)*31+[0,5,10,15,20,25,30][['Bellworks','Orchard','Cinder Hall','Undersound','Star Court','Ropewalk','Icehouse'].indexOf(item.house)])%73);
  else assert.equal(item.level,m<26?(m-21)*2:m<30?3+(m-26)*2:m<35?2+(m-30)*2:m<39?2+(m-35)*3:m<43?4+(m-39)*4:m<47?2+(m-43)*2:[2,3,5,7,9,12,2,4,8,6,1,3,5,8,2,4,6,9,12,16][m-47]);
  assert(el("behavior").textContent.length>10);
 }else assert.equal(el("behavior").textContent,'');
}

el('tier').value=1;
show(guns[128]);assert(el("conditions").textContent.includes("+16% every third mag slot"));
show(guns[129]);assert(el("conditions").textContent.includes("+8% at 6 to 15 m"));
show(guns[130]);assert(el("conditions").textContent.includes("+8% last third of mag"));
show(guns[131]);assert(el("conditions").textContent.includes("+16% stunned inside 10 m"));
el('level').value='297';show(guns[151]);assert(el('forecast').textContent.includes('Level 298 adds Black Tide'));
assert.equal(distribution(guns[151],298,false)[7],100);
el('level').value='1';el('eligible').checked=true;filter();
assert.equal(el('rows').children.length,6);
show(guns[0]);assert(el('forecast').textContent.includes('duplicate odds'));
assert(el('forecast').textContent.includes('Atlas LMG')&&el('forecast').textContent.includes('Viper PDW'));
show(guns[127]);assert(el('forecast').textContent.includes('unlocks at level 300')&&el('forecast').textContent.includes('Spur .44'));
el('newOnly').checked=true;filter();
assert(!el('reset').hidden&&document.querySelector('article').hidden);
el('reset').onclick();
assert.equal(el('rows').children.length,1400);
assert(!document.querySelector('article').hidden);
const base=guns[0];
assert.deepEqual(distribution(base,1,false),[30,32,26,12,0,0,0,0,0,0,0,0]);
assert.deepEqual(distribution(base,1,true),[0,0,71,21,8,0,0,0,0,0,0,0]);
assert.equal(distribution(base,89,false)[6],0);
assert.equal(distribution(base,90,false)[6],3);
assert.equal(distribution(base,179,true)[7],0);
assert.equal(distribution(base,180,false)[7],1);
assert.equal(distribution(base,180,true)[7],18);
assert.equal(distribution(guns[127],299,true)[7],0);
assert.equal(distribution(guns[127],300,false)[7],100);
for(let lv=1;lv<=1200;lv++)for(let g of guns)for(let elite of [false,true]){
 const odds=distribution(g,lv,elite);
 assert.equal(odds.reduce((a,b)=>a+b,0),g.level>lv?0:100);
 if(g.level>=200)assert.equal(odds.slice(0,6).reduce((a,b)=>a+b,0),0);
 if(elite)assert.equal(odds[0]+odds[1],0);
}
el('level').value='300';show(guns[127]);assert(el('odds').innerHTML.includes('Eclipse 100%'));
el('tier').value=10;signature();
assert(el('route').textContent.includes('170,180 total weapon XP'));
assert(el('route').textContent.includes('15 Weapon Arts points'));
el('tier').value=2;signature();
assert(el('route').textContent.includes('180 total weapon XP'));
el('tier').value=12;
show(guns[152]);assert(el('conditions').textContent.includes('+82% after piercing'));
assert(el('route').textContent.includes('409,940 total weapon XP'));
el('tune').selectedIndex=1;signature();assert(el('conditions').textContent.includes('+123% after piercing'));
el('tune').selectedIndex=2;signature();assert(el('conditions').textContent.includes('+41% after piercing'));
el('tune').selectedIndex=3;signature();assert(el('conditions').textContent.includes('+18% when both'));
el('tune').selectedIndex=0;
el('level').value='409';show(guns[183]);assert(el('forecast').textContent.includes('Level 410 adds Event Horizon'));
assert.equal(distribution(guns[183],410,false)[7],100);
for(let g of guns.slice(152)){show(g);assert(el('method').textContent.length>40);}
el('kilnOnly').checked=true;el('kilnOnly').oninput();assert.equal(el('rows').children.length,40);
el('sort').selectedIndex=4;filter();
for(let i=1;i<40;i++)assert(sustained(guns[+el('rows').children[i-1].value])>=sustained(guns[+el('rows').children[i].value]));
for(let g of guns.slice(184)){
 show(g);assert(!el('temper').hidden&&el('method').textContent.length>55);
 if(g.technique)assert(sustained(g,true)===Math.max(g.technique.base,g.technique.woven));
 else assert((g.m===39||g.m===55||g.m===61||(g.m===56&&g.tune!==3)?sustained(g,true)===sustained(g):sustained(g,true)>sustained(g))&&sustained(g,true)<645);
 el('tier').value=1;signature();assert(el('temperEffect').textContent.includes('MK 3'));
 el('tier').value=2;signature();
 for(const [n,step] of thresholds.entries()){
  el('marks').value=step;el('marks').oninput();
  assert.equal(el('temperRank').textContent,'Rank '+n+' / 5');
  if(n)assert(el('temperEffect').textContent.includes(n+' mana.'));
  assert.equal(el('nextRank').disabled,n===5);
  if(n<5){el('nextRank').onclick();assert.equal(+el('marks').value,thresholds[n+1]);}
 }
}
show(guns[0]);assert(el('temper').hidden);
el('newOnly').checked=true;el('newOnly').oninput();assert.equal(el('rows').children.length,32);assert(!el('kilnOnly').checked);
el('level').value='599';show(guns[223]);assert(el('forecast').textContent.includes('Level 600 adds End of Summer'));
el('level').value='600';plan();assert(el('forecast').textContent.includes('Level 601 adds Cold Trench'));
el('level').value='968';plan();assert(el('forecast').textContent.includes('Level 969 adds Great Soarer'));
el('level').value='972';plan();assert(el('forecast').textContent.includes('Level 974 adds Curtain Call'));
el('level').value='974';plan();assert(el('forecast').textContent.includes('Level 975 adds Red Canyon'));
el('level').value='1007';plan();assert(el('forecast').textContent.includes('Level 1008 adds Ancient Path'));
el('level').value='1008';plan();assert(el('forecast').textContent.includes('Level 1009 adds Sky Temple'));
el('level').value='1200';plan();assert(el('forecast').textContent.includes('Full catalog unlocked'));
for(let [gate,legacy] of [[620,'Razor Pines'],[972,'Burning Wheel'],[1007,'Frost Barque'],[1080,'Storm Petrel']]){
 el('level').value=gate-1;plan();
 assert(el('forecast').textContent.includes('Level '+gate+' adds '+legacy));
}
el('level').value=1200;plan();

el('tier').value=14;show(guns[208]);assert(el('conditions').textContent.includes('+94% on triple finish'));
assert(el('route').textContent.includes('1,039,940 total weapon XP'));
el('glassOnly').checked=true;el('glassOnly').oninput();
assert(!el('newOnly').checked&&!el('kilnOnly').checked);
el('sort').selectedIndex=5;filter();assert.equal(el('rows').children.length,48);
const sorted=el('rows').children.map(x=>guns[+x.value]);
assert(sorted.every((g,i)=>g.m>=35&&(!i||sustained(sorted[i-1],true)>=sustained(g,true))));
for(let g of guns.slice(224,272)){
 show(g);const h=g.hit,mag=g.mag,p=g.period,r=g.reload;
 const per=[2.24,1.35,4.02,4.35][g.m-35],chain=[2,1,3,4][g.m-35];
 const expected=h*per*mag/chain/(r+(g.m===37?mag/3*(p+.48):mag*p));
 assert(Math.abs(sustained(g,true)-expected)<.0001);
 assert(!el('switchTemper').hidden&&!el('switchTemper').disabled);
 assert(el('technique').textContent.length>20&&!el('technique').textContent.includes('NaN'));
 el('switchTemper').onclick();assert(el('temperEffect').textContent.includes('0.5 s'));
}
show(guns[224]);assert(el('temperEffect').textContent.includes('0.5 s'));
el('marks').value=359;el('marks').oninput();assert(el('switchTemper').disabled);
el('nextRank').onclick();assert(el('temperEffect').textContent.includes('5 mana.'));
el('benchmark').onclick();assert(el('benchmark').disabled);
show(guns[260]);assert(el('compareText').textContent.includes('Against Side by Side'));
assert(el('conditions').textContent.includes('+94% on a crowned hit'));
el('clearBench').onclick();assert(el('clearBench').hidden);
show(guns[184]);assert(el('switchTemper').hidden);
el('reset').onclick();assert.equal(el('rows').children.length,1400);
assert(!/(https?:|fetch\(|localStorage|sessionStorage|indexedDB)/.test(js));
el('starOnly').checked=true;el('starOnly').oninput();
assert.equal(el('rows').children.length,64);
for(let g of guns.slice(272,336)){
 show(g);const mag=g.mag,p=g.period,r=g.reload;
 const expected=g.hit*g.pellets*mag*[1,1.2,1.3,1+.2*Math.floor(mag/6)/mag][g.m-39]/(r+(g.m===40?p+.50:mag*p));
 assert(Math.abs(sustained(g,true)-expected)<.001);
 assert(!el('starGuide').hidden);
 el('marks').value=59;el('marks').oninput();assert(el('switchTemper').disabled);
 el('nextRank').onclick();assert(!el('switchTemper').disabled);el('switchTemper').onclick();
 for(let s=0;s<=8;s++){
  el('clock').value=1.75;el('trait').selectedIndex=s;el('trait').onchange();
  const bonus=[[5,6],[1,8],[2,4],[3,7]][g.m-39].includes(s);
  assert(el('channel').textContent.includes('1.75 → '+(bonus?'1.19':'1.39')));
  assert(el('channel').textContent.includes('Conduit active'));
 }
 el('marks').value=360;el('marks').oninput();el('clock').value=.2;el('clock').oninput();
 assert(el('channel').textContent.includes('0.20 → 0.00'));
}
assert.equal(distribution(base,299,true)[8],0);assert.equal(distribution(base,300,true)[8],8);
assert.equal(distribution(base,499,true)[9],0);assert.equal(distribution(base,500,true)[9],3);
assert.equal(distribution(guns[335],900,false)[9],100);
el('brassOnly').checked=true;el('brassOnly').oninput();
assert.equal(el('rows').children.length,64);
assert(!el('starOnly').checked);
for(const g of guns.slice(336,400)){
 el('tier').value=16;show(g);
 assert(el('starGuide').hidden&&!el('drills').hidden);
 assert(el('route').textContent.includes('2,942,940 total weapon XP'));
 el('drillClear').onclick();
 el('level').value=1;plan();assert(el('drillResult').textContent.includes('Bank '));
 el('level').value=968;plan();assert(el('drillResult').textContent.includes('Earn '));
 for(let j=0;j<15;j++)el('drillOwn').onclick();
 assert(el('drillOwn').disabled&&el('drillResult').textContent.includes('120 weapon XP'));
 el('marks').value=359;el('marks').oninput();assert(el('switchTemper').disabled);
 el('marks').value=360;el('marks').oninput();el('switchTemper').onclick();assert(el('temperEffect').textContent.includes('refill 1 round'));
 el('switchTemper').onclick();assert(el('temperEffect').textContent.includes('5 mana.'));
 const h=g.hit,gain=[1.16,1.109375,1+.54*Math.floor(g.mag/8)/g.mag,1.2][g.m-43];
 assert(Math.abs(sustained(g,true)-gain*sustained(g))<.00001);
}
el('reset').onclick();el('auroraOnly').checked=true;el('auroraOnly').oninput();
assert.equal(el('rows').children.length,48);
for(const g of guns.slice(400,448)){
 show(g);assert(el('drills').hidden&&el('starGuide').hidden);
 assert.equal(el('dungeon').hidden,g.dungeon<0);
 assert(!el('technique').textContent.includes('NaN')&&el('technique').textContent.length>20);
 el('tier').value=16;signature();el('marks').value=360;el('marks').oninput();el('switchTemper').onclick();
 assert(el('temperEffect').textContent.includes('0.5 s'));
 const n=g.mag,pulses=g.id===423?2:1;
 let hot=0,charged=0,boosted=0;
 for(let i=0;i<n;i++){
  if(charged){charged--;boosted++}
  else if(++hot>=8){charged=pulses;hot=0}
 }
 const count=[n,n-1,boosted,n-1,Math.floor(n/4),Math.floor(n/2)][g.m-47];
 const multiplier=[.18,.32,.75,.28,.36,.24][g.m-47];
 assert(Math.abs(sustained(g,true)/sustained(g)-1-count*multiplier/n)<1e-6);
}
el('afterOnly').checked=true;el('afterOnly').oninput();
assert.equal(el('rows').children.length,32);
assert(!el('auroraOnly').checked);
assert.deepEqual([...new Set(guns.slice(448,480).map(g=>g.m))],[53,54,55,56]);
for(const g of guns.slice(448,480)){
 show(g);
 assert.equal(g.tune,(g.id-448)%4);
 assert.equal(g.art,g.m);
 assert.equal(g.dungeon,-1);
 assert(el('behavior').textContent.startsWith(g.style+' · '));
 assert(!el('technique').textContent.match(/undefined|NaN/) && el('technique').textContent.length>22);
 assert(el('drills').hidden&&el('starGuide').hidden&&el('dungeon').hidden);
 const trigger=['at full wind','on a charged round','on a rail strike','on a core pellet'][g.m-53];
 assert([g.a,g.b].some(([label,amount])=>label===trigger&&amount===1));
 // Replay per-round in chamber order independently of the planner’s whole-mag expression.
 const play=(aim,perfect,n=g.mag)=>{
  let time=g.reload,damage=0;
  for(let i=0;i<n;i++){
   let shot=g.hit*g.pellets,p=g.period;
   if(g.m===53&&perfect){shot*=1.135;p*=g.tune===1?.88:.97}
   if(g.m===54){
    p*=aim?1.19:(g.tune===1?.64:.74);
    shot*=aim?(g.tune===2?1.39:1.29):.793;
    if(g.tune===3&&i===n-1)shot*=1.66;
    else if(i%6===5)shot*=g.tune===0?1.51:1.36;
   }
   if(g.m===55&&g.tune===2&&i===0)shot*=1.24;
   if(g.m===55&&g.tune===1)p*=.918;
   if(g.m===56&&g.tune===2&&!aim)shot*=1.135;
   if(g.m===56&&g.tune===3&&perfect)shot*=1.228;
   time+=p;damage+=shot;
  }
  return damage/time;
 };
 assert(Math.abs(sustained(g)-play(false,false))<1e-8);
 assert(Math.abs(sustained(g,true)-Math.max(play(false,true),play(true,true)))<1e-8);
 if(g.m===54)for(let n=1;n<=24;n++){
  for(const aim of [false,true])assert(Math.abs(stormCycle({...g,mag:n},aim).dps-play(aim,false,n))<1e-8);
 }
}
el('q').value='Freewheel';el('q').oninput();
assert.equal(el('rows').children.length,2);
el('benchmark').onclick();const keep=chosen;
el('classmates').onclick();
assert.equal(el('rows').children.length,8);assert.equal(chosen,keep);assert.equal(el('q').value,'');
assert(el('rows').children.every(b=>guns[b.value].m===53));
el('rows').children.find(b=>+b.value!==keep).onclick();
assert(el('compareText').textContent.includes(guns[keep].name));
el('clearBench').onclick();
el('reset').onclick();el('afterOnly').checked=true;el('afterOnly').oninput();el('eligible').checked=true;
for(const [lvl,total] of [[1,0],[2,1],[4,2],[6,3],[8,4],[30,8],[973,31],[974,32]]){
 el('level').value=lvl;filter();assert.equal(el('rows').children.length,total);
}
el('reset').onclick();
assert.deepEqual(distribution(base,749,true).slice(9),[3,0,0]);
assert.deepEqual(distribution(base,750,true).slice(9),[1,2,0]);
assert.deepEqual(distribution(base,900,true).slice(9),[1,1,1]);
el('vaultOnly').checked=true;el('vaultOnly').oninput();
assert.equal(el('rows').children.length,3);
el('expedition').checked=true;el('level').value=1;el('expedition').oninput();
for(const id of [407,423,439]){
 const g=guns[id];show(g);const z=g.dungeon;
 assert.equal(g.art,168+z);assert(parts[g.art].length>1000);
 assert(!available(g,968));assert(available(g,g.level,false)&&!available(g,g.level-1,false));
 assert(el('veteran').disabled&&el('next').textContent.includes(rarity[6+z]));
 assert.equal(distribution(g,968,true).reduce((a,b)=>a+b),0);
 el('win').onclick();assert(available(g,1)&&!upgraded[z]);
 assert.equal(distribution(g,1,false)[6+z],100);
 el('win').onclick();assert(!upgraded[z]);assert.equal(distribution(g,1,false)[9],100);
 el('veteran').onclick();assert(upgraded[z]);assert.equal(distribution(g,1,false)[10],100);
 for(let i=3;i<6;i++)el('win').onclick();
 assert.equal(distribution(g,1,false)[11],100);assert(el('next').textContent.includes(g.second));
 el('restart').onclick();assert(!available(g,1));
}
el('eligible').checked=true;filter();assert.equal(el('rows').children.length,0);
el('reset').onclick();el('level').value='968';el('eligible').checked=true;filter();
assert.equal(el('rows').children.length,1274);
el('expedition').checked=false;el('expedition').oninput();assert.equal(el('rows').children.length,1277);
el('level').value='974';el('level').oninput();assert.equal(el('rows').children.length,1282);
el('level').value='1200';el('level').oninput();assert.equal(el('rows').children.length,1400);
el('reset').onclick();el('highOnly').checked=true;el('highOnly').oninput();el('eligible').checked=true;
assert.equal(el('rows').children.length,32);
assert.deepEqual([...new Set(guns.slice(480,512).map(g=>g.m))],[57,58,59,60]);
for(const g of guns.slice(480,512)){
 show(g);assert.equal(g.tune,(g.id-480)%4);
 assert(el('technique').textContent.length>20 && el('method').textContent.length>20);
 assert(!/NaN|undefined/.test(el('technique').textContent));
 assert(sustained(g,true)>sustained(g) && Number.isFinite(sustained(g,true)));
}
for(const [lvl,total] of [[1,1],[2,1],[3,2],[5,3],[8,4],[12,5],[30,7],[974,28],[1199,31],[1200,32]]){
 el('level').value=lvl;filter();assert.equal(el('rows').children.length,total);
}
el('reset').onclick();assert(!el('highOnly').checked);
el('isleOnly').checked=true;el('isleOnly').oninput();assert.equal(el('rows').children.length,48);
assert.deepEqual([...new Set(guns.slice(512,560).map(g=>g.m))],[61,62,63,64,65,66]);
for(const g of guns.slice(512,560)){
 show(g);assert.equal(g.tune,(g.id-512)%4);
 for(const label of ['method','conditions','technique','behavior','route']){
  const copy=el(label).textContent;
  assert(copy.length>12&&!/NaN|undefined/.test(copy),g.name+' '+label);
 }
 assert.equal(g.art,g.m);assert(parts[g.art].length>15000);
 assert(!available(g,g.level-1)&&available(g,g.level));
 assert(Number.isFinite(sustained(g,true))&&sustained(g)>0);
 assert(g.m===61?sustained(g,true)===sustained(g):sustained(g,true)>sustained(g));
}
el('eligible').checked=true;
for(const [lvl,total] of [[1,0],[2,1],[4,2],[6,3],[9,4],[12,5],[16,6],[30,9],[968,40],[1199,47],[1200,48]]){
 el('level').value=lvl;filter();assert.equal(el('rows').children.length,total);
}
el('reset').onclick();assert(!el('isleOnly').checked);
el('atelierOnly').checked=true;el('atelierOnly').oninput();
assert.equal(el('rows').children.length,840);
const plans=new Set(),reactions=new Set();let shots=0,procs=0,trade=0;
for(let g of guns.slice(560)){
 const a=g.technique,seq=g.seq;
 assert.equal(seq.length,g.mag);assert(/^[01]*1[01]*$/.test(seq));
 shots+=2*g.mag;procs+=seq.split('1').length-1;
 assert(a.prime>g.hit*g.pellets && Math.abs(a.power-a.seconds*a.woven)<.01);
 assert.equal(sustained(g),a.base); assert.equal(sustained(g,true),Math.max(a.base,a.woven));
 trade+=+(a.woven<a.base);
 plans.add([g.pulse,g.flight,g.effect].join('/')); reactions.add(g.pulse);
 show(g);assert(!el('cycle').hidden && el('technique').textContent.includes(g.motion));
 assert(!/NaN|undefined/.test(el('atHit').textContent+el('conditions').textContent+el('pace').textContent));
 assert.equal((el('cartridges').innerHTML.match(/class="hot"/g)||[]).length,seq.split('1').length-1);
 assert(cache.size<=3);
}
assert.deepEqual([plans.size,reactions.size,shots,procs,trade],[101,28,29310,10802,269]);
for(let [name,total] of [['Bellworks',99],['Orchard',99],['Cinder Hall',90],['Undersound',136],['Star Court',136],['Ropewalk',144],['Icehouse',136]]){
 el('house').value=name;el('house').oninput();assert(el('atelierOnly').checked);
 assert.equal(el('rows').children.length,total);
 for(const b of el('rows').children)assert.equal(guns[b.value].house,name);
}
el('reset').onclick();assert.equal(el('house').value,'');assert.equal(el('rows').children.length,1400);
show(guns[0]);assert(el('cycle').hidden);
console.log('Passed 1400 guns, 64 Brassline drills, 171 previews, 152 classes, 16 tiers, drop distributions, partner affixes, 3 dungeon ladders and 112 Afterstorm/Highwater/Archipelago cycles.');
`);
