'use strict';
const $=id=>document.getElementById(id);
const data=JSON.parse($('fittings').textContent);
const format=(v,d=0)=>Number(v).toLocaleString('en-US',{minimumFractionDigits:d,maximumFractionDigits:d});
const clamp=(x,a,b)=>Math.min(Math.max(x,a),b);
const grades=['','#dae2e6','#92ea99','#82c4ff','#d0a7ff','#ffc476','#70f9dd'];
const tints=['#e9f8ff','#ff5038','#ffc752','#62ffa3','#38edff','#78aaff','#dc94ff','#ff70b9','#ffffff'];
const FIRST=10,RETICLE=15,TINT=16,CHARM=17,MAX=12,COUNT=data.slots.length;
const expand=digits=>[...digits.slice(0,FIRST),0,0,0,0,0,...digits.slice(FIRST)];
const makeRecipe=picks=>Array.from({length:COUNT},(_,s)=>picks[s]||0).join('');
const presets=[
 ['First patrol','0002002000001'],['Winter sun','8007007073006'],['Warden watch','0432008800007'],
 ['Field medic','2200602030001'],['Ambush','0273300005003'],['Mirror storm','0000006066006'],
 ['Long horizon','0400577000607'],['The conductor','0000070086008']
].map(([name,classic])=>[name,expand(classic).join('')]).concat([
 ['Snap shot',makeRecipe({3:1,6:2,10:4,11:5,12:5,13:3,14:3,15:3,16:2,17:5})],
 ['Storm harvest',makeRecipe({2:5,8:6,10:3,11:6,12:5,13:5,14:1,15:7,16:4,17:6})],
 ['Roof runner',makeRecipe({1:7,6:2,9:2,10:5,11:6,12:3,13:7,14:1,15:2,16:6,17:2})],
 ['Counter volley',makeRecipe({10:8,11:2,12:8,13:4,14:5,15:8,16:1,17:7})],
 ['Wing watch',makeRecipe({1:4,5:3,6:7,10:6,11:1,12:1,13:4,14:1,15:5,16:3,17:2})],
 ['Wisp escort',makeRecipe({2:5,4:7,6:3,9:1,11:8,12:5,13:1,15:3,16:7,17:1})]
]);
const Fittings={
 encode(a,version=2){
  if(!Array.isArray(a)||a.length!==(version===1?13:COUNT)||![1,2].includes(version)||
     !a.every(v=>Number.isInteger(v)&&v>=0&&v<=8))return '';
  let check=version;for(const d of a)check=(check*10+d)%97;
  return 'FF'+version+'-'+a.join('').match(/.{1,5}/g).join('-')+'-'+String(check).padStart(2,'0');
 },
 parse(s){
  if(typeof s!=='string'||s.length>64)return null;
  const key=s.trim().toUpperCase();
  if(!/^(?:FF1(?:-[0-8]{5}){2}|FF2(?:-[0-8]{5}){3})-[0-8]{3}-[0-9]{2}$/.test(key))return null;
  const version=Number(key[2]),p=key.split('-').slice(1,-1).join('').split('').map(Number);
  if(this.encode(p,version)!==key)return null;
  return version===1?expand(p):p;
 },
 min(s,i){
  if(!i||s===RETICLE||s===TINT)return 1;
  return s===CHARM?i>=7?4:i>=5?3:i>=3?2:1:i>=8?4:i>=7?3:i>=5?2:1;
 },
 gate(s,i,t){
  if(!i||s===RETICLE||s===TINT)return 1;
  return Math.max((s===CHARM?data.charmLevels:data.gates)[i],[1,1,2,3,6,12,30][t]);
 },
 capacity(mark,quality){
  return Math.min(10,1+mark+Number(quality>=4)+Number(quality>=8))+Number(mark>=12)+Number(mark>=18);
 },
 unlock(points,quality){
  if(points>MAX)return null;
  let mark=1;
  while(this.capacity(mark,quality)<points)mark++;
  return {mark,xp:10*(mark-1)*(mark+6)};
 },
 grade(build,s,i){return Math.max(build.grades[s][i],this.min(s,i));},
 cost(parts){return parts.reduce((n,i,s)=>n+data.parts[s][i].cost,0);},
 // Match the game card's dynamic program. An offline plan assumes every
 // selected part is available. The live card also checks actual ownership.
 match(parts,budget){
  const best=Array(budget+1).fill(null);best[0]=[];
  for(let s=0;s<RETICLE;s++){
   const cost=data.parts[s][parts[s]].cost;
   if(!cost)continue;
   for(let k=budget;k>=cost;k--){
    const prev=best[k-cost];
    if(prev&&(!best[k]||prev.length+1>best[k].length))best[k]=[...prev,s];
   }
  }
  const keep=best.reduce((a,b)=>b&&b.length>=a.length?b:a,[]);
  return parts.map((i,s)=>s>=RETICLE||keep.includes(s)?i:0);
 },
 springs(build){
  const [first,step,promote,scale]=data.craft;
  return build.parts.reduce((total,i,s)=>{
   if(!i||s===RETICLE||s===TINT)return total;
   const starter=s<FIRST&&i<=2||s===CHARM&&i===1;
   let cost=starter?0:first+step*i;
   for(let g=this.min(s,i);g<this.grade(build,s,i);g++)cost+=promote+g*g*scale;
   return total+cost*(s===CHARM?2:1);
  },0);
 },
 gain(p,grade){return Math.floor((p.bonus*(100+8*(grade-1))+50)/100);},
 evaluate(build,gun){
  const points=Array(8).fill(0),events=new Map();
  for(let s=0;s<RETICLE;s++){
   const i=build.parts[s];if(!i)continue;
   const p=data.parts[s][i];
   points[p.gain]+=this.gain(p,this.grade(build,s,i));points[p.loss]-=p.penalty;
   if(p.perk&&!events.has(p.perk))events.set(p.perk,p.name);
  }
  const scaled=points.map((n,a)=>clamp(1+.01*n,...data.limits[a]));
  const [power,cycle,load,group,draw,steady,size,speed]=scaled;
  const magBase=gun.mag,mag=Math.max(1,Math.ceil(magBase*size-.0001)),reload=gun.reload/load;
  const hit=gun.hit*power,period=gun.period/cycle;
  const dps=hit*gun.pellets*mag/(period*mag+reload);
  const stats=[hit,60/period,mag,reload,gun.spread/group,100*draw,100/steady,100*speed];
  const required=Math.max(...build.parts.map((i,s)=>this.gate(s,i,this.grade(build,s,i))));
  return {dps,mag,stats,events,points,cost:this.cost(build.parts),required};
 },
 timing(events,o){
  const enabled=(n)=>events.has(data.events.indexOf(n));
  let gross=0;
  if(o.open&&enabled('FirstRound'))gross+=9;
  if(o.aim&&o.distance>12&&enabled('Measured'))gross+=9;
  if(o.roll&&enabled('RollShot'))gross+=11;
  if(o.height==='air'&&enabled('AirTime'))gross+=9;
  if(o.height==='land'&&enabled('Grounded'))gross+=10;
  if(o.tell&&enabled('Overwatch'))gross+=12;
  if(o.mark&&enabled('Predator'))gross+=11;
  if(!o.aim&&o.distance<9&&enabled('SideSight'))gross+=9;
  return Math.min(data.timing,gross);
 },
 charm(i,t){
  return ['Land shots and reload to activate a charm.',
   'First hit restores '+(4+t)+'% of maximum health.',
   'Mark for 4 s. Repeated hits deal +'+(6+2*t)+'% damage.',
   '+'+(15+4*t)+'% damage against enemies under 35% health.',
   'Earn '+(1+Math.floor(t/3))+' spring'+(t>=3?'s':'')+' on first hit, double on a six. Disabled in practice.',
   'Cycle the firing action '+(9+2*t)+'% faster.',
   'Electrify on impact. +'+(4+t)+'% damage to electrified enemies.',
   '+'+(10+2*t)+'% on precision hits. Critical hits also grant guard.',
   'Chill on hit. Stagger a regular foe for '+(.48+.12*t).toFixed(1)+' s.'][i];
 }
};
const blank=()=>({parts:Array(COUNT).fill(0),grades:Array.from({length:COUNT},()=>Array(9).fill(1)),baseline:1,skin:0});
const state={builds:[blank(),blank()],side:0,id:0,slot:6,budget:10,undo:[]};
const current=()=>state.builds[state.side];
const gun=()=>data.guns[state.id];
const saveUndo=()=>{
 state.undo.push(JSON.stringify([state.builds,state.side,state.slot]));
 if(state.undo.length>80)state.undo.shift();
};
function undo(){
 if(!state.undo.length)return;
 [state.builds,state.side,state.slot]=JSON.parse(state.undo.pop());paint();say('Last edit reversed.');
}
function opt(sel,v,title){
 const el=document.createElement('option');el.value=v;el.textContent=title;sel.append(el);return el;
}
function fill(sel,items){
 sel.replaceChildren();for(const [v,t] of items)opt(sel,v,t);
}
function say(s,bad=false){$('message').textContent=s;$('message').classList.toggle('bad',bad);}
function selectGun(){
 const q=$('query').value.trim().toLowerCase().split(/\s+/),group=$('category').value;
 const ids=[];
 data.guns.forEach((g,i)=>{
  if(group&&g.cls!==group)return;
  const desc=[g.name,g.cls,g.sig,g.behavior].join(' ').toLowerCase();
  if(q.every(term=>desc.includes(term)))ids.push(i);
 });
 $('count').textContent=ids.length+' / '+data.guns.length;
 $('gun').disabled=ids.length===0;
 if(!ids.length){fill($('gun'),[['','No matches']]);return;}
 if(!ids.includes(state.id))state.id=ids[0];
 fill($('gun'),ids.map(i=>[i,data.guns[i].name+'   ·   LV '+data.guns[i].level]));
 $('gun').value=state.id;paint();
}
function choice(s,i){return data.parts[s][i];}
function choosePart(i){
 if(current().parts[state.slot]===i)return;
 saveUndo();current().parts[state.slot]=i;paint();
}
function formatBonus(p,t){
 return '+'+Fittings.gain(p,t)+'% '+data.axes[p.gain]+'   /   −'+p.penalty+'% '+data.axes[p.loss];
}
function buildControls(){
 const row=(parent,n,handler)=>{
  for(let i=0;i<n;i++){
   const b=document.createElement('button');b.type='button';
   b.onclick=()=>handler(i);$(parent).append(b);
  }
 };
 row('slots',COUNT,s=>{state.slot=s;paint();});
 row('cards',9,choosePart);
 fill($('category'),[['','All families'],...Array.from(new Set(data.guns.map(g=>g.cls))).sort().map(t=>[t,t])]);
 fill($('budget'),Array.from({length:MAX-1},(_,i)=>[i+2,(i+2)+' points']));
 $('budget').value=state.budget;
 fill($('grade'),[...data.tiers.slice(1).map((name,i)=>[i+1,i?name:'Base grades']),[0,'Custom']]);
 $('grade').lastChild.disabled=true;
 fill($('starter'),[['','Try a build…'],...presets.map(([title,s],i)=>[i,title+'  ·  '+Fittings.cost(s.split('').map(Number))+' pt'])]);
 $('query').oninput=selectGun;$('category').onchange=selectGun;
 $('gun').onchange=()=>{state.id=Number($('gun').value);paint();};
 $('budget').onchange=()=>{state.budget=Number($('budget').value);paint();};
 fill($('quality'),data.rarity.map((t,i)=>[i,t]));
 for(const [label,start,limit] of [['Standard skins',0,20],['Tideplates',20,data.swatches.length]]){
  const group=document.createElement('optgroup');group.label=label;
  for(let i=start;i<limit;i++)opt(group,i,data.swatches[i].name);
  $('skin').append(group);
 }
 $('skin').onchange=()=>{saveUndo();current().skin=Number($('skin').value);paint();};
 $('quality').onchange=()=>paintSchedule();
 $('conditions').oninput=()=>paintSchedule();
 $('travel').oninput=()=>inspect(gun(),current().parts);
 $('grade').onchange=()=>{
  const rank=Number($('grade').value);if(!rank)return;
  saveUndo();current().grades.forEach(a=>a.fill(rank));current().baseline=rank;paint();
 };
 $('specific').onchange=()=>{
  const rank=Number($('specific').value);saveUndo();current().grades[state.slot][current().parts[state.slot]]=rank;
  current().baseline=0;paint();
 };
 $('starter').onchange=()=>{
  if(!$('starter').value)return;
  saveUndo();
  current().parts=presets[Number($('starter').value)][1].split('').map(Number);
  $('starter').value='';paint();say('Example loaded into build '+(state.side?'B':'A')+'.');
 };
 $('useA').onclick=()=>{state.side=0;paint();};$('useB').onclick=()=>{state.side=1;paint();};
 $('duplicate').onclick=()=>{
  saveUndo();state.builds[1-state.side]=JSON.parse(JSON.stringify(current()));paint();say('Both builds now match. Undo to restore the other build.');
 };
 $('empty').onclick=()=>{saveUndo();current().parts.fill(0);paint();say('Cleared this build. Undo restores your parts.');};
 $('trim').onclick=()=>{
  if(Fittings.cost(current().parts)<=state.budget)return;
  saveUndo();current().parts=Fittings.match(current().parts,state.budget);paint();
  say('Fitted to '+state.budget+' points. Undo brings back all previous choices.');
  $('undo').focus({preventScroll:true});
 };
 $('undo').onclick=undo;
 $('help').onclick=()=>$('guide').showModal();
 $('code').onfocus=()=>$('code').select();
 $('code').onkeydown=e=>{if(e.key==='Enter')$('import').click();};
 $('import').onclick=()=>{
  const p=Fittings.parse($('code').value);
  if(!p){say('Check the FF2 or legacy FF1 code and the two check digits. No choices were changed.',true);return;}
  saveUndo();current().parts=p;paint();say('Loaded into build '+(state.side?'B':'A')+'. Your selected grades stay in place.');
 };
 $('copy').onclick=async()=>{
  const text=Fittings.encode(current().parts);$('code').value=text;
  try{
   await navigator.clipboard.writeText(text);say('Copied. Use Gunsmith → Designs → Design code in the game.');
  }catch{
   $('code').focus();$('code').select();
   say('Code selected. Press Ctrl + C to copy it.');
  }
 };
}
function paintParts(){
 const b=current(),s=state.slot,sel=b.parts[s],p=choice(s,sel);
 $('partName').textContent=data.slots[s];
 $('grade').value=b.baseline;
 [...$('slots').children].forEach((button,j)=>{
  const i=b.parts[j];button.textContent=data.slots[j];button.classList.toggle('factory',!i);
  const label=document.createElement('small');label.textContent=choice(j,i).name;
  button.append(label);button.title=label.textContent;button.setAttribute('aria-pressed',j===s);
 });
 const gated=s<RETICLE||s===CHARM;
 [...$('cards').children].forEach((button,i)=>{
  const part=choice(s,i),t=Fittings.grade(b,s,i);
  const name=document.createElement('b');name.textContent=part.name;
  const tag=document.createElement('span');tag.className='tags';
  const value=document.createElement('span');value.textContent=part.cost?part.cost+' pt':'Free';
  const rank=document.createElement('span');
  if(gated&&i){rank.style.color=grades[t];rank.textContent=data.tiers[t];}
  tag.append(rank,value);
  const line=document.createElement('span');line.className='perLine';
  line.textContent=!i?'No fitting':s===6?data.lenses[i].split('   ')[0]:
   s<RETICLE?'+'+Fittings.gain(part,t)+'% '+data.axes[part.gain]:s===CHARM?'LV '+Fittings.gate(s,i,t):
   s===RETICLE?'Reticle style':'Lens tint';
  if(s===TINT&&i)line.style.color=tints[i];button.replaceChildren(name,line,tag);
  button.setAttribute('aria-pressed',sel===i);
 });
 const grade=Fittings.grade(b,s,sel),gate=Fittings.gate(s,sel,grade);
 $('partGate').textContent=!gated?'Free choice':!sel?'Stock equipment':gate>1?'Operator LV '+gate:'From level 1';
 $('partTitle').textContent=p.name;
 const rank=$('specific');rank.disabled=!gated||!sel;
 if(!rank.disabled){
  const lower=Fittings.min(s,sel);fill(rank,data.tiers.slice(lower).map((t,i)=>[i+lower,t]));rank.value=grade;rank.style.color=grades[grade];
 }
 let desc='Leave this socket empty to recover its fitting points.';
 if(s===CHARM)desc=Fittings.charm(sel,grade);
 else if(s===TINT)desc='Choose a color that contrasts with the lighting in your current sector.';
 else if(s===RETICLE)desc='Choose the shape you see while aiming. Your zoom comes from the sight.';
 else if(sel){
  desc=formatBonus(p,grade)+'.'+(s===6?' '+data.lenses[sel]+'.':'')+(p.perk?' '+data.perks[p.perk]:'');
  if(p.perk){
   const other=b.parts.findIndex((v,j)=>j!==s&&v&&choice(j,v).perk===p.perk);
   if(other>=0)desc+=' '+choice(other,b.parts[other]).name+' also grants this perk. It applies once.';
  }
 }
 $('description').textContent=desc;
 const macro=sel&&(s<7||s>=FIRST&&s<RETICLE||s===CHARM);
 $('closeup').hidden=!macro;
 $('action').hidden=!(s>=FIRST&&s<RETICLE);
 $('actionName').textContent=['Trigger pull','Sling swing','Compression','Signal','Lever throw'][s-FIRST]||'';
 $('macro').setAttribute('aria-label','Close-up of '+p.name);
}
function compare(a,b,reverse=false){
 const pct=Math.abs(b)<.00001?0:100*(a-b)/b;
 if(Math.abs(pct)<.05)return ['—','neutral'];
 const places=Math.abs(pct)<1?1:0;
 return [(pct>0?'+':'−')+format(Math.abs(pct),places)+'%',pct>0!==reverse?'good':'bad'];
}
function paintStats(sets){
 const now=sets[state.side],alt=sets[1-state.side];
 const [change,style]=compare(now.dps,alt.dps);
 $('dps').innerHTML='<b>'+format(now.dps,1)+'</b><div><span>Sustained DPS</span><strong class="'+style+'">'+change+' vs '+(state.side?'A':'B')+'</strong></div>';
 $('colA').className=state.side?'':'active';$('colB').className=state.side?'active':'';
 $('colChange').textContent=state.side?'B vs A':'A vs B';
 const names=['Hit / pellet','Rounds / min','Magazine','Reload, s','Spread, °','Aim speed %','Kick %','Move speed %'];
 $('stats').replaceChildren();
 names.forEach((name,k)=>{
  const d=[1,0,0,2,2,0,0,0][k];
  const [delta,color]=compare(now.stats[k],alt.stats[k],[3,4,6].includes(k));
  const row=$('stats').insertRow();
  [name,format(sets[0].stats[k],d),format(sets[1].stats[k],d),delta].forEach((v,i)=>{
   const td=row.insertCell();td.textContent=v;if(i===3)td.className=color;
  });
 });
 $('points').textContent=now.cost+' / '+state.budget+' pt';
 $('points').className=now.cost>state.budget?'bad':'good';
 $('leds').replaceChildren();
 for(let k=0;k<MAX;k++){
  const led=document.createElement('i');
  led.className=k<now.cost?k>=state.budget?'excess':'on':k>=state.budget?'off':'';
  $('leds').append(led);
 }
 const effects=$('effects');effects.replaceChildren();
 function effect(name,text){
  const card=document.createElement('article'),title=document.createElement('b'),p=document.createElement('p');
  title.textContent=name;p.textContent=text;card.append(title,p);effects.append(card);
 }
 const i=current().parts[CHARM];
 if(i){
  const t=Fittings.grade(current(),CHARM,i);
  const n=Math.min(3,now.mag);
  const tip='Land '+n+' hit'+(n===1?'':'s')+', then reload for '+(3+.5*t)+' s. ';
  effect(choice(CHARM,i).name,tip+Fittings.charm(i,t));
 }
 now.events.forEach((n,k)=>effect(n,data.perks[k]));
 $('buffLabel').textContent=effects.children.length+' active';
 if(!effects.children.length){const p=document.createElement('p');p.textContent='Fit a charm or special part to see its trigger here.';effects.append(p);}
 const extra=now.cost-state.budget;
 $('fewer').hidden=extra<=0;
 if(extra>0){
  const fit=Fittings.match(current().parts,state.budget),skip=[];
  current().parts.forEach((i,s)=>{if(fit[s]!==i)skip.push(choice(s,i).name);});
  $('trim').textContent='Fit to '+state.budget+' points';
  $('without').textContent='This would remove '+skip.join(', ')+'.';
 }
 say(extra>0?'Over budget by '+extra+' point'+(extra===1?'':'s')+'.':'Use the code in Gunsmith → Designs → Design code.',extra>0);
}
function paintSchedule(sets=state.builds.map(b=>Fittings.evaluate(b,gun()))){
 const q=Number($('quality').value),now=sets[state.side],key=Fittings.unlock(now.cost,q);
 const power=Fittings.unlock(state.budget,q);
 $('target').textContent=key?'Build '+(state.side?'B':'A')+' needs MK '+key.mark+' ('+format(key.xp)+' XP), operator LV '+now.required+' to craft.':'This design exceeds the maximum budget.';
 $('budgetGate').textContent='At MK '+power.mark+' ('+format(power.xp)+' weapon XP) you can fit at least '+state.budget+' points.';
 const price=Fittings.springs(current());
 $('cost').textContent=price?format(price)+' springs to craft these grades from starter gear. Drops can lower the cost.':'Already included with starter gear.';
 const o={height:$('height').value,distance:Number($('distance').value)};
 for(const id of ['aim','open','roll','tell','mark'])o[id]=$(id).checked;
 $('distLabel').textContent=o.distance+' m';
 for(let j=0;j<2;j++){
  const bonus=Fittings.timing(sets[j].events,o);
  const name=j?'B':'A';
  $('timing'+name).textContent=name+'  +'+bonus+'%';
  $('timing'+name).className=bonus?'good':'neutral';
 }
}
function paintSkin(){
 const id=current().skin,swatch=data.swatches[id];
 $('skin').value=id;
 $('plateTools').hidden=id<20;
 $('controlNote').hidden=id>=20;
 if(id<20)setSealFocus(false);
 $('sample').style.background='linear-gradient(110deg,rgb('+swatch.body.join(',')+') 58%,rgb('+swatch.foil.join(',')+') 59%)';
 if(id>=20){
  $('unlock').textContent='In game, L3 / V · '+swatch.need+' Warden win'+(swatch.need===1?'':'s')+' or clear '+data.guardians[id-20]+' in Expedition.';
  return;
 }
 $('unlock').textContent=id>=16?'Expedition · Clear '+data.heroics[id-16]+' on Heroic.':
  id>=12?'Fly both routes at '+data.traders[id-12]+'.':
  swatch.need?'Complete '+swatch.need+' contract'+(swatch.need===1?'':'s')+'.':'Starter finish';
}
function paint(){
 const g=gun();
 $('name').textContent=g.name;
 $('gunMeta').textContent=g.cls+'  /  LV '+g.level+'  /  '+g.sig;
 $('useA').setAttribute('aria-pressed',state.side===0);$('useB').setAttribute('aria-pressed',state.side===1);
 $('duplicate').textContent=state.side?'Copy B to A':'Copy A to B';
 $('activeLabel').textContent=state.side?'Build B':'Build A';
 $('code').value=Fittings.encode(current().parts);$('undo').disabled=!state.undo.length;
 const sets=state.builds.map(b=>Fittings.evaluate(b,g));
 paintSkin();paintParts();paintStats(sets);paintSchedule(sets);
 drawLens(current().parts);inspect(g,current().parts);
}

function drawLens(parts){
 const c=$('glass').getContext('2d'),color=tints[parts[TINT]];
 c.clearRect(0,0,220,220);c.save();c.translate(110,110);
 function ring(r,fill){c.beginPath();c.arc(0,0,r,0,Math.PI*2);if(fill)c.fill();else c.stroke();}
 function line(x,y,u,v){c.beginPath();c.moveTo(x,y);c.lineTo(u,v);c.stroke();}
 c.fillStyle='#061420c9';ring(95,true);c.strokeStyle='#467384';c.lineWidth=3;ring(95);
 c.strokeStyle='#80a2ae';c.lineWidth=2;
 for(let n=0;n<4;n++){line(91,0,103,0);c.rotate(Math.PI*.5);}
 c.strokeStyle=color;c.fillStyle=color;c.lineWidth=3;c.shadowColor=color;c.shadowBlur=3;
 const shape=parts[RETICLE]||[4,1,2,3,4,5,2,7,8][parts[6]];
 if(shape===1){line(-60,0,-17,0);line(17,0,60,0);line(0,0,0,60);}
 if(shape===2){c.beginPath();c.arc(0,0,39,.24,Math.PI-.24);c.stroke();ring(4,true);}
 if(shape===3)ring(5,true);
 if(shape===4){line(-26,17,0,0);line(0,0,26,17);}
 if(shape===5){line(-42,0,42,0);for(let j=1;j<=3;j++)line(-j*6,15*j,j*6,15*j);}
 if(shape===6){for(let j=0;j<4;j++){line(0,26,26,0);c.rotate(.5*Math.PI);}ring(3,true);}
 if(shape>=7){
  c.lineWidth=2;line(-70,0,70,0);line(0,-70,0,70);
  if(shape===8)for(let j=-4;j<=4;j++)if(j){
   line(-5,j*14,5,j*14);line(j*14,-5,j*14,5);
   for(let h=1;h<=4;h++)c.fillRect(14*j-1,14*h-1,2,2);
  }
 }
 c.restore();
 $('optic').textContent=parts[6]?data.lenses[parts[6]].split('   ')[0].replace(' / ','–'):'Factory';
}
// Sockets are in native receiver centimeters. The small optics shoe and
// pendant pin are separate meshes so the preview uses the real attachment sites.
function components(g,p,skin=current().skin){
 const f=data.seats[g.m],o=data.rail[g.m],q=data.hooks[g.m];
 const list=[['g'+g.art,-1,0,0,0,1,1,1]];
 if(skin>=20&&skin<24)for(const k of [0,5]){
  const [x,y,z,size,depth]=data.plates[g.m].slice(k,k+5);
  list.push(['seal'+skin,-2,x,y,z,size,Math.sign(y)*size,size,0,0,depth]);
 }
 const add=(name,slot,x,y,z,a=1,b=a,c=b,pitch=0,yaw=0)=>list.push([name,slot,x,y,z,a,b,c,pitch,yaw]);
 const key=s=>'f'+s+'_'+p[s];
 if(p[0])add(key(0),0,f[0],0,f[1],f[2],g.m===21?2.98:f[3],g.m===21?2.98:f[4]);
 if(p[1])add(key(1),1,f[0],0,f[1],f[5],g.m===21?2.93:f[6],g.m===21?2.93:f[7]);
 if(p[2]===3&&f[24]>0)add('sleeve',2,f[24],0,f[25],f[27],f[28],f[29],f[26]);
 else if(p[2])add(key(2),2,f[8],0,f[9],f[10]);
 if(p[3])add(key(3),3,f[11],f[12],f[13],f[14],f[15],f[10],f[23]);
 if(p[4])add(key(4),4,f[16],0,f[17],f[18],f[10],f[10]);
 if(p[5])add(key(5),5,f[19],f[20],f[21],f[22]);
 const origin=o[2]-.268;
 add('shoe',6,o[0],0,origin,o[3],o[3],o[1]+o[8]*o[6]+.024-origin);
 const sight=p[6]?['','iron','reflex','point','scout','range','nocturne','marksman','sniper'][p[6]]:['quay','beacon','zenith'][o[4]];
 add(sight,6,o[0],0,o[1],o[5],o[6],o[6]);
 for(let s=FIRST;s<RETICLE;s++)if(p[s]){
  const k=(s-FIRST)*4,[x,y,z,a]=data.moving[g.m].slice(k,k+4);
  const m=s===state.slot?Number($('travel').value)/100:0;
  const tilt=[-7*m,8*m,0,0,24*m][s-FIRST];
  add(key(s),s,x,y,z,a*(s===FIRST+2?1-.16*m:1),a,a,tilt);
 }
 const item=p[CHARM];
 if(item){
  add('pin',CHARM,q[0],q[1],q[2],1,q[3]/3,1);
  for(let j=1;j<=3;j++){
   const right=j===3?1:-1,t=-61*Math.PI/180;
   const x=j===1?0:item===4?right*.78:item===3?right*.37:0;
   const z=j===1?0:item===4?-2.45:item===3?-1.65:item===8?-1.27:-2.68;
   add('c'+item+'_'+j,CHARM,q[0]+x*Math.cos(t),q[1]-q[3]+x*Math.sin(t),q[2]+z,1,1,1,0,-61);
  }
 }
 return list;
}
const cache=new Map();
function geometry(name){
 if(!cache.has(name)){
  const packed=data.meshes[name];if(!packed)throw new Error('Unavailable mesh '+name);
  const bytes=Uint8Array.from(atob(packed),c=>c.charCodeAt(0));
  const stream=new Blob([bytes]).stream().pipeThrough(new DecompressionStream('gzip'));
  const pending=new Response(stream).arrayBuffer().then(raw=>{
   const mesh=new Int16Array(raw);
   if(mesh.length%12)throw new Error('Invalid face count');
   return mesh;
  });
  if(cache.size>=44)cache.delete(cache.keys().next().value);
  cache.set(name,pending);
 }
 return cache.get(name);
}
// Bake coating coordinates once in receiver space. The dominant face normal
// chooses the same UV plane as FluxShapeData, so turning the gun leaves the
// engraved pattern fixed to the stock, receiver top and magazine.
function plateLayout(t,model){
 const [mill,shear,phase,front]=data.registration[model];
 const uv=new Float32Array(t.length/2),material=new Uint8Array(t.length/12);
 for(let i=0;i<t.length;i+=12){
  const r=t[i],g=t[i+1],b=t[i+2],sum=r+g+b;
  if(sum<=106||r>225&&g<65||b>220&&g>180&&r<140)continue;
  const x=t[i+3],y=t[i+4],z=t[i+5];
  const ax=t[i+6]-x,ay=t[i+7]-y,az=t[i+8]-z,bx=t[i+9]-x,by=t[i+10]-y,bz=t[i+11]-z;
  const nx=Math.abs(ay*bz-az*by),ny=Math.abs(az*bx-ax*bz),nz=Math.abs(ax*by-ay*bx);
  const facing=Math.max(nx,ny,nz)/(Math.sqrt(nx*nx+ny*ny+nz*nz)||1);
  const neutral=Math.max(r,g,b)-Math.min(r,g,b)<64;
  const brass=r===196&&g===130&&b===67||r===195&&g===129&&b===64||r===215&&g===157&&b===76;
  const cx=x+(ax+bx)/3,cy=y+(ay+by)/3,cz=z+(az+bz)/3;
  const backGrip=cx>=-8&&cx<=1.8&&cz< -2.5&&cz> -13.2;
  const foreGrip=front&&Math.abs(cx-Math.abs(front))<(front<0?3.4:6.6)&&cz<(front<0?-3.2:-2)&&cz> -13;
  if(neutral&&sum<230&&Math.abs(cy)<5.8&&(backGrip||foreGrip))continue;
  if(brass||neutral&&sum>=285&&facing<(sum<598?.972:.93)){
   material[i/12]=brass?3:2;continue;
  }
  material[i/12]=1;
  const top=nz>Math.max(nx,ny),a=!top&&nx>ny?1:0,bv=top?1:2;
  for(let v=0;v<3;v++){
   const j=i+3+v*3,q=i/2+v*2;
   const u=t[j+a],v0=t[j+bv],v1=v0*.099*mill+.25;
   uv[q]=(u*.081*mill+phase+shear*v0-.5*v1)*data.inkSize-.5;
   uv[q+1]=v1*data.inkSize-.5;
  }
 }
 return {uv,material};
}
function sampleInk(sheet,x,y){
 const size=data.inkSize,wrap=size-1;
 const x0=Math.floor(x),y0=Math.floor(y),fx=x-x0,fy=y-y0;
 const a=x0&wrap,b=(x0+1)&wrap,top=(y0&wrap)*size,bottom=((y0+1)&wrap)*size;
 const u=sheet[top+a]*(1-fx)+sheet[top+b]*fx,v=sheet[bottom+a]*(1-fx)+sheet[bottom+b]*fx;
 return (u*(1-fy)+v*fy)/255;
}
let yaw=3.33,pitch=.17,isolated=false,revision=0,sceneRevision=0,scene=[],pendingFrame=0,drag=null,sealFocus=false;
function setSealFocus(on){
 sealFocus=on&&current().skin>=20;
 $('sealZoom').setAttribute('aria-pressed',sealFocus);
 document.querySelector('.lens').hidden=sealFocus;
 if(sealFocus){
  isolated=false;$('isolate').setAttribute('aria-pressed',false);
  if(Math.abs(Math.cos(yaw))<.5||Math.abs(pitch)>.8){
   yaw=Math.cos(yaw)<0?3.33:3.33-Math.PI;pitch=.17;
  }
 }
}
function drawSoon(){
 if(!pendingFrame)pendingFrame=requestAnimationFrame(()=>{
  pendingFrame=0;
  if(sceneRevision!==revision)return;
  raster();
  if(!$('closeup').hidden)raster(true);
 });
}
async function inspect(g,p){
 const request=++revision,skin=current().skin;
 try{
  const rows=components(g,p,skin);
  const incoming=await Promise.all(rows.map(async([k,s,tx,ty,tz,sx,sy,sz,a=0,b=0,inset=0])=>{
   const mesh=await geometry(k);
   const cp=Math.cos(a*Math.PI/180),sp=Math.sin(a*Math.PI/180),cy=Math.cos(b*Math.PI/180),syaw=Math.sin(b*Math.PI/180);
   const verts=new Float32Array(mesh.length);
   for(let i=0;i<mesh.length;i+=12){
    verts[i]=mesh[i];verts[i+1]=mesh[i+1];verts[i+2]=mesh[i+2];
    for(let j=i+3;j<i+12;j+=3){
     const unit=s===-2?.001:.01,x=mesh[j]*unit;
     let y=mesh[j+1]*unit,z=mesh[j+2]*unit;
     if(s===-2&&y<0)y*=inset/Math.abs(sy);
     if(g.m===21&&(s===0||s===1)){
      const cut=.43+1.58/Math.max(.1,Math.hypot(y,z));y*=cut;z*=cut;
     }
     const w=x*sx*cp-z*sz*sp;
     verts[j]=tx+w*cy-y*sy*syaw;verts[j+1]=ty+w*syaw+y*sy*cy;verts[j+2]=tz+x*sx*sp+z*sz*cp;
    }
   }
   return {s,verts,layout:s===-1&&skin>=20?plateLayout(verts,g.m):null};
  }));
  if(revision!==request)return;
  scene=incoming;sceneRevision=request;$('status').textContent='';drawSoon();
 }catch(error){
  if(revision!==request)return;
  $('status').textContent='3D preview unavailable. Use a current version of Edge or Chrome.';
  scene=[];sceneRevision=request;drawSoon();
 }
}
// A depth buffer keeps thin details stable at glancing angles and works on
// offline Windows systems where browser hardware acceleration is disabled.
function raster(closeup=false){
 const canvas=$(closeup?'macro':'model'),ctx=canvas.getContext('2d',{alpha:true});
 const w=canvas.width,h=canvas.height;
 const meshes=closeup?scene.filter(({s})=>s===state.slot):scene;
 if(!meshes.length){ctx.clearRect(0,0,w,h);return;}
 const c=Math.cos(yaw),s=Math.sin(yaw),u=Math.cos(pitch),v=Math.sin(pitch);
 let x0=Infinity,x1=-Infinity,y0=Infinity,y1=-Infinity;
 const id=current().skin,coat=data.swatches[id];
 const sheet=coat.ink?(coat.screen??=Uint8Array.from(atob(coat.ink),c=>c.charCodeAt(0))):null;
 const focusPlate=sealFocus&&!closeup&&sheet;
 const signal=Number($('travel').value)/100;
 let projected=meshes.map(({s:slot,verts:t,layout})=>{
  const f=new Float32Array(t.length);
  const focus=!closeup&&isolated&&(slot===state.slot||slot===6&&(state.slot===RETICLE||state.slot===TINT));
  for(let i=0;i<f.length;i+=12){
   let bright=isolated&&!closeup?.55:1;
   let r=t[i],g=t[i+1],b=t[i+2];
   if(layout){
    const finish=layout.material[i/12];
    if(finish===1){
     bright*=clamp(Math.sqrt((r+g+b)/240),.7,1.18);
     [r,g,b]=coat.body;
    }else if(finish===2)[r,g,b]=[145,157,169];
    else if(finish===3)[r,g,b]=[180,132,80];
   }else if(slot===-1&&id&&r+g+b>106&&!(r>225&&g<65||b>220&&g>180&&r<140)){
    // The same body and foil palette as the game, approximated by material
    // batch. The actual renderer adds procedural wear, normals and decals.
    const foil=(r>g*1.22&&r>b*1.4)||r+g+b>555;
    bright*=clamp(Math.sqrt((r+g+b)/240),.63,1.2);
    [r,g,b]=foil?coat.foil:coat.body;
   }else if(slot===-2){
    const ink=r===38?.56:r===36?1:r===217?.66:r===244?.84:r===119?.8:1;
    [r,g,b]=r===119||r===255?coat.foil:r>=200?(coat.wire??coat.foil):coat.body;
    bright*=ink;
   }
   if(slot===FIRST+3&&slot===state.slot&&Math.max(r,g,b)>180)bright*=1+signal*1.3;
   f[i]=focus?70:r*bright;
   f[i+1]=focus?226:g*bright;
   f[i+2]=focus?190:b*bright;
   for(let j=i+3;j<i+12;j+=3){
    const a=t[j]*c-t[j+1]*s,b=t[j]*s+t[j+1]*c,z=t[j+2]*u+b*v;
    f[j]=a;f[j+1]=z;f[j+2]=b*u-t[j+2]*v;
    x0=Math.min(x0,a);x1=Math.max(x1,a);y0=Math.min(y0,z);y1=Math.max(y1,z);
   }
  }
  return f;
 });
 let scale=Math.min(w*(closeup?.93:.805)/(x1-x0),h*.91/(y1-y0));
 let cx=(closeup?.50:.46)*w-scale*(x0+x1)*.5,cy=.51*h+scale*(y0+y1)*.5;
 if(focusPlate){
  // Aim at the actual mount on the facing side. Some receivers have an
  // asymmetric pair of sockets so flipping to the reverse needs a new pivot.
  const k=c<0?0:5,[x,y,z,radius]=data.plates[gun().m].slice(k,k+4);
  scale=h*.405/radius;
  cx=.5*w-scale*(x*c-y*s);
  cy=.5*h+scale*(z*u+(x*s+y*c)*v);
 }
 const image=ctx.createImageData(w,h),zbuffer=new Float32Array(w*h).fill(-Infinity);
 for(const [k,f] of projected.entries()){
  const layout=meshes[k].layout,uv=layout?.uv;
  for(let j=0;j<f.length;j+=12){
   const x=cx+f[j+3]*scale,y=cy-f[j+4]*scale,z=f[j+5]*scale;
   const dx=(f[j+6]-f[j+3])*scale,dy=(f[j+4]-f[j+7])*scale,dz=(f[j+8]-f[j+5])*scale;
   const ex=(f[j+9]-f[j+3])*scale,ey=(f[j+4]-f[j+10])*scale,ez=(f[j+11]-f[j+5])*scale;
   const det=dx*ey-ex*dy;if(Math.abs(det)<.005)continue;
   const nx=dy*ez-dz*ey,ny=dz*ex-dx*ez,len=Math.sqrt(nx*nx+ny*ny+det*det);
   const light=.68+.6*Math.abs((-.43*nx-.73*ny+.535*det)/len);
   const shine=33*Math.pow(Math.abs((-.11*nx-.41*ny+.905*det)/len),14);
   const red=f[j]*light+shine,green=f[j+1]*light+shine,blue=f[j+2]*light+shine;
   const printed=layout&&layout.material[j/12]===1,q=j/2;
   const ax=printed?uv[q+2]-uv[q]:0,bx=printed?uv[q+4]-uv[q]:0;
   const az=printed?uv[q+3]-uv[q+1]:0,bz=printed?uv[q+5]-uv[q+1]:0;
   const left=Math.max(0,Math.floor(x+Math.min(0,dx,ex))),right=Math.min(w-1,Math.ceil(x+Math.max(0,dx,ex)));
   const top=Math.max(0,Math.floor(y+Math.min(0,dy,ey))),end=Math.min(h-1,Math.ceil(y+Math.max(0,dy,ey)));
   for(let r=top;r<=end;r++)for(let i=left;i<=right;i++){
    const a=((i-x)*ey-(r-y)*ex)/det,b=(dx*(r-y)-dy*(i-x))/det;
    if(a<0||b<0||a+b>1)continue;
    const n=r*w+i,d=z+a*dz+b*ez;
    if(zbuffer[n]>=d)continue;zbuffer[n]=d;
     const at=n*4;
     if(printed){
      const mask=sampleInk(sheet,uv[q]+a*ax+b*bx,uv[q+1]+a*az+b*bz),k1=mask*.96;
      const cut=clamp((mask-.68)/.27,0,1),gilt=.72*cut*cut*(3-2*cut);
      const edge=light*(isolated&&!closeup?.55:1);
      const foil=edge*k1*(1-gilt),wire=edge*k1*gilt;
      image.data[at]=red*(1-k1)+coat.foil[0]*foil+coat.wire[0]*wire;
      image.data[at+1]=green*(1-k1)+coat.foil[1]*foil+coat.wire[1]*wire;
      image.data[at+2]=blue*(1-k1)+coat.foil[2]*foil+coat.wire[2]*wire;
     }else{
      image.data[at]=red;image.data[at+1]=green;image.data[at+2]=blue;
     }
     image.data[at+3]=255;
   }
  }
 }
 ctx.putImageData(image,0,0);canvas.dataset.rendered=String(revision);
}
function bindView(){
 $('orient').onclick=()=>{yaw=3.33;pitch=.17;setSealFocus(false);drawSoon();};
 $('isolate').onclick=()=>{setSealFocus(false);isolated=!isolated;$('isolate').setAttribute('aria-pressed',isolated);drawSoon();};
 $('sealZoom').onclick=()=>{setSealFocus(!sealFocus);drawSoon();};
 $('flipPlate').onclick=()=>{yaw+=Math.PI;drawSoon();};
 for(const view of [$('model'),$('macro')]){
 view.onpointerdown=e=>{view.setPointerCapture(e.pointerId);drag={x:e.clientX,y:e.clientY};};
 view.onpointermove=e=>{
  if(!drag)return;
  yaw+=(e.clientX-drag.x)*.011;pitch=clamp(pitch+(e.clientY-drag.y)*.011,-1.5,1.5);
  drag={x:e.clientX,y:e.clientY};drawSoon();
 };
 view.onlostpointercapture=view.onpointercancel=view.onpointerup=()=>{drag=null;};
 view.onkeydown=e=>{
  if(!['ArrowLeft','ArrowRight','ArrowDown','ArrowUp','Home'].includes(e.key))return;
  e.preventDefault();
  if(e.key==='Home'){$('orient').click();return;}
  yaw+=(e.key==='ArrowRight'?1:e.key==='ArrowLeft'?-1:0)*.18;
  pitch=clamp(pitch+(e.key==='ArrowDown'?1:e.key==='ArrowUp'?-1:0)*.14,-1.5,1.5);drawSoon();
 };
 }
}
buildControls();bindView();
current().parts=presets[0][1].split('').map(Number);
if(location.hash==='#tideplates')current().skin=20;
selectGun();
