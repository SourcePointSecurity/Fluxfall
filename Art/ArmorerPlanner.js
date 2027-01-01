'use strict';
const $=id=>document.getElementById(id);
const studio=ArmorStage($('stage'),D);
const color=n=>'#'+n.toString(16).padStart(6,'0');
const rank=(v,i)=>(v>>(2*i))&3;
const spent=v=>rank(v,0)+rank(v,1)+rank(v,2);
const dots=(count,filled)=>Array.from({length:count},(_,i)=>'<i'+(i<filled?' class="on"':'')+'></i>').join('');
const pct=n=>(n/10).toFixed(1)+'%';
const cycle=(v,add,n)=>(v+add+n)%n;
const band=id=>D.list[14].includes(id);
const label=id=>band(id)?D.bands[D.list[14].indexOf(id)]:D.series[D.items[id][0]];
const cape=id=>Math.max(-1,D.list[12].indexOf(id)-8);
const piece=(id,tier=0,level=0,tree=0,paint=0)=>({id,paint,tier,tree,level});
const copy=bag=>({hero:bag.hero,slots:bag.slots.map(q=>q?{...q}:null),mantle:bag.mantle||0,move:bag.move||0});
const message=(s,alert=false)=>{$('message').textContent=s;$('message').classList.toggle('alert',alert)};
function press(el,state,text){
 el.setAttribute('aria-pressed',String(state));
 if(text)el.textContent=text;
}
function choices(id,names,keys=null){
 $(id).replaceChildren(...names.map((name,i)=>new Option(name,String(keys?keys[i]:i))));
}
function benefits(slots){
 const pieces=Array(D.series.length).fill(0),values=Array(8).fill(0);
 let worn=0;
 for(const item of slots)if(item){
  const {id,tier,level,tree}=item;
  const base=D.items[id],up=(band(id)?D.ringUpgrade:D.gearUpgrade)[tree];
  const first=1+(tier*12+level)*8;
  worn++;pieces[base[0]]++;
  for(let i=0;i<8;i++)values[i]+=base[first+i]+up[i+1];
 }
 return {worn,pieces,bonus:pieces.map(n=>n>=6?2:n>=3?1:0),stats:values.map((n,i)=>Math.min(n,D.cap[i]))};
}
// A compact standalone code for the planner. Never passed to the game.
const packed=p=>p?((p.id%128)+1)|(Math.floor(p.id/128)<<25)|(p.paint<<8)|(p.tree<<12)|(p.tier<<18)|(p.level<<21):0;
function encode(bag){
 const values=[bag.hero,...bag.slots.map(packed)],extended=bag.mantle||bag.move;
 if(extended)values.push(bag.mantle||0,bag.move||0);
 return (extended?'AP2-':'AP1-')+values.map(n=>n.toString(36)).join('-');
}
function decode(input){
 const raw=input.trim().toLowerCase();
 if(!/^ap1(-[a-z0-9]{1,6}){25}$/.test(raw)&&!/^ap2(-[a-z0-9]{1,6}){27}$/.test(raw))return null;
 const [hero,...fields]=raw.slice(4).split('-').map(v=>parseInt(v,36));
 if(hero>=D.heroes.length)return null;
 const [mantle=0,move=0]=fields.splice(24);
 if(mantle>=D.mantles.length||move>=D.mantles.length)return null;
 const used=new Set(),slots=[];
 for(const [n,v] of fields.entries()){
  if(!v){slots.push(null);continue}
  const id=(v&255)-1+((v>>25)&3)*128,tier=(v>>18)&7,level=(v>>21)&15,tree=(v>>12)&63,paint=(v>>8)&15;
  if(!D.list[n].includes(id)||used.has(id)||tier>=6||level>=12||paint>=9||spent(tree)>D.budget[level])return null;
  used.add(id);slots.push(piece(id,tier,level,tree,paint));
 }
 const bag={hero,slots,mantle,move};
 return encode(bag).toLowerCase()===raw?bag:null;
}
function sample(name,hero=0){
 const slots=Array(24).fill(null);
 if(name==='starter'){
  D.starter.forEach((cut,i)=>slots[i]=piece(i*8+cut));
  [15,16,20,21].forEach((n,i)=>slots[n]=piece(112+i));
 }else if(name!=='blank'){
  const [a,b,c,paint,tree]={
   guard:[0,1,4,6,3|(2<<4)],
   caster:[2,5,7,7,2|(3<<2)],
   rifle:[3,4,0,5,2|(3<<4)],
   surf:[16,17,19,3,2|(3<<4)],
   rescue:[19,18,16,4,3|(2<<2)]
  }[name];
  [a,b,c,a,a,a,b,b,c,b,c,b,a,b].forEach((cut,i)=>{
   slots[i]=piece(D.list[i][cut],i%4===0?4:3,9,tree,[1,2,6,8,10].includes(i)?1:paint);
  });
  [a,b,c].forEach((cut,i)=>{
   const pair=D.list[14].filter(id=>D.items[id][0]===cut);
   slots[15+i]=piece(pair[0],3,9,tree);
   slots[20+i]=piece(pair[1],3,9,tree);
  });
 }
 return {hero,slots,mantle:0,move:0};
}
let current=sample('starter'),draft=copy(current),locationIndex=0,track=0,comparing=false;
let mantleOpen=false;
const previous=[],which=()=>draft.slots[locationIndex],dirty=()=>encode(current)!==encode(draft);
function changeCount(){
 return draft.slots.reduce((n,p,i)=>n+Number(packed(p)!==packed(current.slots[i])),0);
}
function rollback(){
 draft=copy(current);render();message('Reverted to the last applied plan.');
}
function undo(){
 if(dirty())return rollback();
 if(!previous.length)return message('No earlier plan in this session.');
 current=previous.pop();draft=copy(current);render();message('Restored the previous outfit.');
}
function apply(){
 if(!dirty())return message('This plan is already applied.');
 if(previous.length>=60)previous.shift();
 previous.push(current);current=copy(draft);
 render();message('Plan applied here. Copy a plan code before you close this page.');
}
function focusSlot(index){
 mantleOpen=false;
 locationIndex=index;
 if(locationIndex<2&&studio.open)studio.face();
 render();
 message(which()?label(which().id)+' · '+D.slot[index]:'Empty '+D.slot[index].toLowerCase()+' · Choose a design to preview.');
}
function operator(n){
 draft.hero=n;render();
 message(D.heroes[n]+' · '+(studio.open?'Face visible.':'Choose Show face to remove the helmet and visor from view.'));
}
function find(id){return draft.slots.findIndex(p=>p?.id===id)}
function selectItem(id){
 if(id===-1){
  if(!which())return;
  draft.slots[locationIndex]=null;render();message('Previewing an empty '+D.slot[locationIndex].toLowerCase()+'.');
  return;
 }
 if(!D.list[locationIndex].includes(id))return;
 const old=find(id),before=which();
 if(old===locationIndex)return;
 const from=old>=0?draft.slots[old]:current.slots.find(p=>p?.id===id);
 // A band in another location moves with all of its settings.
 if(old>=0)draft.slots[old]=null;
 draft.slots[locationIndex]=from?{...from}:before?{...before,id}:piece(id);
 if(locationIndex<2&&studio.open)studio.face();
 render();
 if(old>=0)message(label(id)+' moved from '+D.slot[old].toLowerCase()+' to '+D.slot[locationIndex].toLowerCase()+'. Revert cancels the move.',true);
 else message(label(id)+' · '+(before&&!from?'Carried over the previous level, rarity, finish and ranks.':'Review the outfit bonuses below.'));
}
function browse(step){
 const opts=D.list[locationIndex],here=opts.indexOf(which()?.id);
 selectItem(opts[here<0?(step>0?0:opts.length-1):cycle(here,step,opts.length)]);
}
function tweak(field,n){
 if(!which())return message('Pick an item before changing its settings.',true);
 if(field==='level'&&spent(which().tree)>D.budget[n]){
  $('level').value=String(which().level);
  return message('Refund a rank before lowering gear level.',true);
 }
 which()[field]=n;if(locationIndex<2&&studio.open)studio.face();render();
 const tip=field==='paint'?D.finish[n]+' finish':field==='tier'?D.rarity[n]+' · Requires operator level '+D.gates[n]:
  'Level '+(n+1)+' · '+D.xp[n]+' XP · '+D.budget[n]+' skill points';
 message(label(which().id)+' · '+tip+'.');
}
function cycleValue(field,step,n){
 const p=which();
 if(!p)return message('Choose a design first.',true);
 let i=cycle(p[field],step,n);
 if(field==='level')while(spent(p.tree)>D.budget[i])i=cycle(i,step,n);
 tweak(field,i);
}
function adjust(i,step=0){
 track=i;
 const p=which();
 if(!p)return message('Choose a design to tune.',true);
 if(step){
  const target=rank(p.tree,i)+step;
  if(target<0||target>3)return message(target<0?'This track has no points to refund.':'This track is at rank three.');
  if(spent(p.tree)+step>D.budget[p.level])return message('Raise gear level or refund another rank to gain points.',true);
  p.tree+=step<<(2*i);
  if(locationIndex<2&&studio.open)studio.face();
 }
 render();message(D.track[i]+' · '+D.trackInfo[i]);
}
function match(set){
 mantleOpen=false;
 if(locationIndex<14)return selectItem(D.list[locationIndex][set]);
 const choice=D.list[locationIndex].find(q=>D.items[q][0]===set&&(find(q)<0||find(q)===locationIndex));
 if(choice===undefined)return message('Both '+D.series[set]+' bands are worn. Select one by name to move it.',true);
 selectItem(choice);
}
// Hand-drawn location silhouettes. Shapes and names both identify the socket.
const marks=[
 'M4 13V8Q12-3 20 8V13L17 20L14 21V15H10V21L7 20ZM4 10L12 12L20 10',
 'M2 7L12 9L22 7L20 15L15 17L12 14L9 17L4 15ZM6 11L9 12M18 11L15 12',
 'M2 8L8 5L9 10H15L16 5L22 8L18 16L12 20L6 16ZM4 12L12 16L20 12',
 'M2 13L4 7L11 3L20 7L22 14L18 19L11 16L5 20ZM4 7L11 11L20 7M11 11V16',
 'M7 3L12 7L17 3L22 9L18 12V21H6V12L2 9ZM6 11L12 14L18 11M6 15L12 18L18 15',
 'M2 7L7 3L12 6L17 3L22 7L18 14V19L12 22L6 19V14ZM3 9L12 14L21 9M12 14V22',
 'M2 8L9 2L21 16L15 22ZM6 12L13 6M11 17L17 11M16 20L19 17',
 'M4 15L2 11L4 9L7 12V5Q8 2 10 5V10V3Q12 1 13 3V10V5Q15 3 16 5V11V8Q19 6 19 9V14L17 18V22H8V18ZM8 18H17',
 'M2 8H8V6H16V8H22V16H16V18H8V16H2ZM8 8V16M16 8V16M11 10H13V14H11Z',
 'M4 3H20L19 19L14 21L12 9L10 21L5 19ZM4 7H20M5 13L10 11M19 13L14 11',
 'M5 6L12 2L19 6L16 19L12 22L8 19ZM5 6L12 10L19 6M12 10V22',
 'M6 3H15V11L21 15V20H3V15L6 11ZM3 16H21M6 7H15M6 11H15',
 'M8 4L12 2L16 4L21 21L13 18L4 21ZM10 7L8 17M14 7L16 17',
 'M3 2L12 13L21 2M12 10L17 16L12 22L7 16ZM12 14V18',
 'M7 7L5 4L9 2H15L19 4L17 7ZM7 7A8 8 0 1 0 17 7M9 10A5 5 0 1 0 15 10Z'
];
const crests=[
 'M12 2L21 6V13L17 19L12 22L7 19L3 13V6ZM8 9L12 11L16 9M12 11V17',
 'M3 8L8 12L12 3L16 12L21 8L18 18H6ZM7 21H17M12 14V16',
 'M2 4L3 10L9 13L12 21L15 13L21 10L22 4M7 2L6 8L9 13M17 2L18 8L15 13M8 16L6 15M16 16L18 15',
 'M9 3L4 5L2 10L7 16L11 12L4 10ZM15 3L20 5L22 10L17 16L13 12L20 10ZM8 19L12 21L16 19M12 15V21',
 'M12 7L3 3L5 9L12 13L19 9L21 3ZM4 12L12 17L20 12M7 18L12 21L17 18M12 7V13',
 'M12 1L15 9L23 12L15 15L12 23L9 15L1 12L9 9ZM5 6Q12-1 19 6M5 18Q12 25 19 18M12 11V13'
];
function setMantle(open){
 mantleOpen=open;
 if(open){
  studio.focus(false);
  if(studio.open)studio.face();
  if(![0,5,8,12].includes(locationIndex))locationIndex=0;
 }
 render();
 message(open?'Try any look and technique together. Your equipment and individual dyes carry over.':'Choose a location to adjust the gear under your mantle.');
}
function setLook(i){
 draft.mantle=i;
 if(studio.open)studio.face();
 render();
 message(D.mantles[i].name+' · '+D.mantles[draft.move].move+' · Choose Match look to pair both.');
}
function setMove(i){
 draft.move=i;render();
 message(i?D.mantles[i].move+' · '+D.mantles[i].first+' → '+D.mantles[i].then:'Technique removed. Your outfit keeps its set bonuses.');
}
function tour(dir){
 const targets=[0,5,8,12];
 locationIndex=targets[cycle(targets.indexOf(locationIndex),dir,targets.length)];
 if(studio.open)studio.face();
 studio.focus(true);render();
 message(D.slot[locationIndex]+(which()?' · Drag to orbit.':' · Empty. Choose Edit gear to equip a piece.'));
}
function mantlePower(slots){
 const r=D.mantleRules,body=slots.slice(0,14).filter(Boolean);
 const trained=body.filter(p=>p.level+1>=r.advanceLevel).length;
 return {body:body.length,trained,rank:body.length<r.required?0:trained>=r.advanced?2:1};
}
function earn(card){
 return card.wins?card.wins+' Warden win'+(card.wins===1?'':'s')+
  (card.guardian?' or clear '+card.guardian+' in Expedition':''):'Available from the start';
}
function renderMantle(){
 const panel=$('mantlePanel');
 panel.hidden=!mantleOpen;
 panel.parentElement.classList.toggle('victory',mantleOpen);
 $('mantles').setAttribute('aria-expanded',String(mantleOpen));
 if(!mantleOpen)return;
 D.mantles.forEach((card,i)=>press($('look'+i),i===draft.mantle));
 const look=D.mantles[draft.mantle],move=D.mantles[draft.move];
 const power=mantlePower(draft.slots),r=D.mantleRules;
 $('lookDetail').textContent=look.detail;
 $('lookGoal').textContent=earn(look)+'.';
 $('fillBody').hidden=power.body===14;
 $('fillBody').textContent='Fill '+(14-power.body)+' empty armor slot'+(power.body===13?'':'s')+' · G / RT';
 $('fillBody').title='Use starter pieces in empty armor slots only. Keep all worn gear and rings.';
 $('matchMove').disabled=draft.mantle===draft.move;
 $('technique').value=String(draft.move);
 $('rank').textContent=draft.move?['Inactive','Rank I','Rank II'][power.rank]:'Unbound';
 $('trigger').textContent=draft.move?move.first+' → '+move.then:'Choose a technique';
 $('timing').textContent=draft.move?r.window+' s to finish · '+r.restTime+' s cooldown on success':'Any technique works with any look.';
 $('rankI').textContent='I · '+Math.min(power.body,r.required)+' / '+r.required+' body pieces';
 $('rankII').textContent='II · '+Math.min(power.trained,r.advanced)+' / '+r.advanced+' at level '+r.advanceLevel+'+';
 $('rankOne').querySelector('.dots').innerHTML=dots(r.required,power.body);
 $('rankTwo').querySelector('.dots').innerHTML=dots(r.advanced,power.trained);
 $('rankOne').classList.toggle('live',!!draft.move&&power.rank===1);
 $('rankTwo').classList.toggle('live',!!draft.move&&power.rank===2);
 $('effect').textContent=draft.move?move.reward:'Wear armor to activate a technique.';
 $('stronger').textContent=draft.move?move.stronger:'Level up six armor pieces to improve it.';
 $('boundAt').textContent=draft.move&&draft.move!==draft.mantle?
  'From '+move.name+' · '+earn(move)+'.':'Rings do not count. Individual dyes override the look’s color.';
}
function makeControls(){
 choices('technique',D.mantles.map(card=>card.move));
 D.mantles.forEach((card,i)=>{
  const b=document.createElement('button');b.id='look'+i;
  b.innerHTML='<svg aria-hidden="true" viewBox="0 0 24 24"><path d="'+crests[i]+'"/></svg>'+card.name;
  b.style.setProperty('--stone',color(card.light));
  b.style.setProperty('--house',color(card.paint)+'48');
  b.title=card.detail+' '+earn(card)+'.';b.onclick=()=>setLook(i);
  $('looks').append(b);
 });
 choices('hero',D.heroes);choices('where',D.slot);choices('tier',D.rarity);
 choices('level',D.xp.map((xp,i)=>'Lv '+(i+1)+' · '+xp+' XP'));
 D.slot.forEach((name,i)=>{
  const b=document.createElement('button');
  b.className='loc';b.id='place'+i;
  b.innerHTML='<svg aria-hidden="true" viewBox="0 0 24 24"><path d="'+marks[Math.min(i,14)]+'"/></svg><span>'+name+'</span><small></small>';
  b.onclick=()=>focusSlot(i);$('slots').append(b);
 });
 D.finish.forEach((name,i)=>{
  const b=document.createElement('button');
  b.id='color'+i;b.title=name;b.setAttribute('aria-label',name);
  if(i)b.style.setProperty('--swatch',color(D.paint[i]));
  b.onclick=()=>tweak('paint',i);
  $('colors').append(b);
 });
 D.track.forEach((name,i)=>{
  const div=document.createElement('div');div.className='track';div.id='row'+i;
  div.innerHTML='<button class="label" id="track'+i+'">'+name+'</button>'+
   '<button id="down'+i+'" aria-label="Refund '+name+'">−</button><span class="dots" id="pip'+i+'"></span>'+
   '<button id="up'+i+'" aria-label="Raise '+name+'">+</button>';
  $('tracks').append(div);
  $('track'+i).onclick=()=>adjust(i);
  $('track'+i).title=D.trackInfo[i];
  $('down'+i).onclick=()=>adjust(i,-1);
  $('up'+i).onclick=()=>adjust(i,1);
 });
 D.series.forEach((set,i)=>{
  const box=document.createElement('section');box.id='set'+i;box.className='bonus';
  box.innerHTML='<div class="line"><b>'+set+'</b><small></small></div><div class="dots"></div><p>'+D.perk[i]+'</p>'+
   '<strong>'+D.amount[i]+'</strong><div>'+D.gap[i]+'s cooldown</div>'+
   '<button id="match'+i+'"></button>';
  $('sets').append(box);
  $('match'+i).onclick=()=>{
   match(i);
   if(window.innerWidth<990)$('where').scrollIntoView({block:'center'});
  };
 });
}
function loadDesigns(){
 const group=D.list[locationIndex];
 const names=group.map(id=>{
  const pos=find(id);
  return label(id)+(cape(id)>=0?" · "+D.arts[cape(id)]:"")+(pos>=14&&pos!==locationIndex?' · '+D.slot[pos]:'');
 });
 choices('item',[locationIndex>=14?'No ring':'No armor',...names],[-1,...group]);
 $('item').value=String(which()?.id??-1);
}
function renderKit(benefit){
 const ring=locationIndex>=14;
 $('where').value=String(locationIndex);$('hero').value=String(draft.hero);
 $('hero').style.setProperty('--hero',color(D.colors[draft.hero]));
 $('index').textContent=String(locationIndex+1).padStart(2,'0')+' / 24';
 $('count').textContent=benefit.worn+' / 24';
 press($('body'),!ring);press($('bands'),ring);
 draft.slots.forEach((q,i)=>{
  const b=$('place'+i);
  b.hidden=ring!==(i>=14);b.style.display=b.hidden?'none':'';
  const t=q?label(q.id):'Empty';
  b.querySelector('small').textContent=t;press(b,i===locationIndex);
  b.title=D.slot[i]+' · '+t+(q?' · '+D.rarity[q.tier]+' · Level '+(q.level+1):'');
  b.setAttribute('aria-label',b.title);b.style.setProperty('--grade',q?color(D.hue[q.tier]):'#56727e');
  b.classList.toggle('changed',packed(q)!==packed(current.slots[i]));
 });
 loadDesigns();
 const p=which(),empty=!p;
 const view=p??piece(D.list[locationIndex][0]),{id,level,tier,tree,paint}=view;
 const n=D.items[id][0],unspent=D.budget[level]-spent(tree);
 $('fit').disabled=empty;$('remove').disabled=empty;
 $('affinity').textContent=empty?'Choose a design to fit this location.':
   D.series[n]+' · '+D.names[D.mapped[n]]+' · '+benefit.pieces[n]+' worn';
 const art=cape(id);
 $('capeArt').hidden=empty||art<0;
 $('capeArt').textContent=empty||art<0?'':'Hold B / Ctrl · '+D.arts[art]+' · '+D.rest[art]+' s. '+D.cast[art];
 $('tier').value=String(tier);$('tier').style.setProperty('--tier',color(D.hue[tier]));
 $('level').value=String(level);
 Array.from($('level').options).forEach((option,i)=>option.disabled=spent(tree)>D.budget[i]);
 $('cost').textContent=empty?'No equipped item':
  'Operator level '+D.gates[tier]+' · '+(ring?D.ringPrice:D.gearPrice)[tier]+' alloy for '+D.rarity[tier];
 $('paintName').textContent=empty?'—':D.finish[paint];
 $('color0').style.setProperty('--swatch',color(!ring&&draft.mantle?D.mantles[draft.mantle].paint:D.enamel[n]));
 D.finish.forEach((name,i)=>press($('color'+i),i===paint&&!empty));
 $('budget').textContent=empty?'No points':unspent+' / '+D.budget[level]+' available';
 D.track.forEach((name,i)=>{
  const count=rank(tree,i);
  $('row'+i).classList.toggle('active',track===i&&!empty);
  press($('track'+i),track===i&&!empty);
  $('track'+i).setAttribute('aria-label',name+' rank '+count+' of 3');
  $('down'+i).disabled=count===0;
  $('up'+i).disabled=count>=3||!unspent;
  $('pip'+i).innerHTML=dots(3,count);
 });
 const nextRank=D.budget.indexOf(D.budget[level]+1);
 $('grow').textContent=empty?'Select an item above to unlock its settings.':D.trackInfo[track]+
   (nextRank>=0?' Next point at level '+(nextRank+1)+'.':' All six points earned.');
}
function renderStats(b){
 const old=benefits(current.slots);
 $('basis').textContent=dirty()?'Preview vs. applied':'Applied plan';
 $('totals').innerHTML=b.stats.map((v,i)=>{
  const delta=v-old.stats[i],cap=D.cap[i];
  const diff=delta?'<em class="'+(delta>0?'pos':'neg')+'">'+(delta>0?'+':'')+pct(delta)+'</em>':'';
  return '<section title="'+D.names[i]+' · Limit '+pct(cap)+'"><span>'+D.names[i]+'</span>'+
   '<div class="line"><strong>'+pct(v)+'</strong>'+diff+'</div>'+
   '<div class="meter'+(v>=cap?' full':'')+'"><div style="width:'+100*v/cap+'%"></div></div></section>';
 }).join('');
 b.pieces.forEach((n,i)=>{
  const box=$('set'+i),bonus=b.bonus[i],change=bonus-old.bonus[i];
  box.classList.toggle('live',bonus>0);
  const badge=box.querySelector('small');
  badge.textContent=n+' · '+(bonus===2?'Full':bonus?'Active':'Inactive')+(change>0?' ↑':change<0?' ↓':'');
  badge.className=change?'shift':'';
  box.querySelector('.dots').innerHTML=dots(6,Math.min(n,6));
  const btn=$('match'+i);
  const fitted=which()&&D.items[which().id][0]===i;
  btn.textContent=(fitted?'Wearing ':'Try ')+D.slot[locationIndex].toLowerCase();
  btn.disabled=!!fitted;
  btn.setAttribute('aria-label',D.series[i]+' · '+btn.textContent);
 });
}
function renderScene(){
 const model=comparing?current:draft;
 $('compare').disabled=!dirty();
 press($('compare'),comparing,comparing?'Preview':'Compare');
 $('compare').title=comparing?'Return to your preview · C':'Show the last applied plan · C';
 document.querySelector('.scene').classList.toggle('saved',comparing);
 press($('detail'),studio.detail,studio.detail?'Full outfit':'Inspect');
 press($('face'),studio.open,studio.open?'Show gear':'Show face');
 const reduce=matchMedia('(prefers-reduced-motion: reduce)').matches;
 press($('motion'),studio.moving,reduce?'Still':studio.moving?'Pause':'Animate');
 $('motion').disabled=reduce;
 $('motion').title=reduce?'Motion reduced in system settings':'Toggle breathing, finger movements and ornaments';
 $('viewTag').textContent=comparing?'Applied · '+D.heroes[model.hero]:studio.detail?D.slot[locationIndex]:studio.open?'Face view':
  model.mantle?D.mantles[model.mantle].name:'Full outfit';
 $('stage').setAttribute('aria-label',D.heroes[model.hero]+' · '+$('viewTag').textContent+'. Drag or use arrow keys to turn. Select a piece to edit.');
}
function render(){
 comparing=false;
 const b=benefits(draft.slots),modified=dirty(),n=changeCount();
 renderKit(b);renderStats(b);renderMantle();
 $('apply').disabled=$('discard').disabled=!modified;
 $('undo').disabled=!modified&&!previous.length;
 const items=n?n+' changed slot'+(n===1?'':'s'):'';
 const changed=draft.mantle!==current.mantle||draft.move!==current.move;
 $('pending').textContent=modified?items+(items&&changed?' + mantle':items?'':changed?'Mantle changed':'Operator changed'):'Plan applied';
 $('pending').className=modified?'dirty':'';
 studio.fit(draft.hero,draft.slots,locationIndex,draft.mantle);renderScene();
}
function bind(){
 const click=(id,fn)=>$(id).onclick=fn;
 const select=(id,fn)=>$(id).onchange=e=>fn(Number(e.target.value));
 click('mantles',()=>{
  setMantle(!mantleOpen);
  if(window.innerWidth<721)document.querySelector('.scene').scrollIntoView({block:'start'});
 });
 click('guideMantles',()=>{$('manual').close();setMantle(true)});
 click('gearBack',()=>setMantle(false));
 click('matchMove',()=>setMove(draft.mantle));select('technique',setMove);
 click('fillBody',()=>{
  D.starter.forEach((cut,i)=>{if(!draft.slots[i])draft.slots[i]=piece(i*8+cut)});
  render();message('Starter cuts added to the empty armor slots in this preview. Rings stay unchanged.');
 });
 select('where',focusSlot);select('hero',operator);select('item',selectItem);
 select('tier',n=>tweak('tier',n));select('level',n=>tweak('level',n));
 $('examples').onchange=e=>{
  const name=e.target.value;
  if(!name)return;
  const title=e.target.selectedOptions[0].textContent;
  draft=sample(name,draft.hero);e.target.value='';
  studio.focus(false);if(studio.open)studio.face();locationIndex=0;
  render();message(title+' · '+(dirty()?'Apply this example or revert to your plan.':'Matches the applied plan.'));
 };
 click('prev',()=>browse(-1));click('next',()=>browse(1));
 click('heroBack',()=>operator(cycle(draft.hero,-1,D.heroes.length)));
 click('heroNext',()=>operator(cycle(draft.hero,1,D.heroes.length)));
 click('body',()=>{if(mantleOpen||locationIndex>=14)focusSlot(locationIndex>=14?0:locationIndex)});
 click('bands',()=>{if(locationIndex<14)focusSlot(14)});
 click('detail',()=>{
  if(!studio.detail&&locationIndex<=1&&studio.open)studio.face();
  studio.focus();renderScene();
 });
 click('face',()=>{
  if(studio.detail&&locationIndex>1&&!studio.open){
   if(mantleOpen){locationIndex=0;render()}else focusSlot(0);
  }
  studio.face();renderScene();
 });
 click('motion',()=>{studio.animate();renderScene()});
 click('compare',()=>{
  comparing=!comparing;
  const model=comparing?current:draft;
  studio.fit(model.hero,model.slots,locationIndex,model.mantle);
  renderScene();
  message(comparing?'Applied model · '+D.mantles[current.mantle].name+' · '+D.mantles[current.move].move+'. Numbers and edits still refer to the preview.':'The model shows your latest changes.');
 });
 matchMedia('(prefers-reduced-motion: reduce)').addEventListener('change',renderScene);
 click('home',()=>studio.reset());click('zoomIn',()=>studio.wheel(.19));click('zoomOut',()=>studio.wheel(-.19));
 click('apply',apply);click('remove',()=>selectItem(-1));click('discard',rollback);click('undo',undo);
 click('share',()=>{
  $('code').value=encode(draft);$('report').textContent='';$('codes').showModal();$('code').select();
 });
 click('copy',async()=>{
  $('code').focus();$('code').select();
  try{await navigator.clipboard.writeText($('code').value);$('report').textContent='Code copied.'}
  catch(e){$('report').textContent='Code selected. Press Ctrl+C or choose Copy.'}
 });
 click('load',()=>{
  const next=decode($('code').value);
  if(!next){$('report').textContent='Check the code. A location, ring, rank, mantle or value is invalid.';return}
  draft=next;$('codes').close();studio.focus(false);
  if(studio.open)studio.face();
  if(draft.mantle||draft.move){mantleOpen=true;locationIndex=0}
  render();message(dirty()?'Code loaded as a preview. Apply the plan to keep it here.':'This code matches your applied plan.');
 });
 const guide=()=>{$('manual').showModal();$('manual').querySelector('.scroll').scrollTop=0};
 click('help',guide);click('guide',guide);
 document.querySelectorAll('dialog .close').forEach(b=>b.onclick=()=>b.closest('dialog').close());
 studio.onPick(i=>{
  focusSlot(i);
  if(window.innerWidth<721)$('where').scrollIntoView({block:'nearest'});
 });
}
function shortcuts(){
 const keys={
  w:()=>focusSlot(cycle(locationIndex,-1,24)),s:()=>focusSlot(cycle(locationIndex,1,24)),
  a:()=>browse(-1),d:()=>browse(1),q:()=>cycleValue('paint',-1,9),e:()=>cycleValue('paint',1,9),
  l:()=>cycleValue('level',1,12),r:()=>cycleValue('tier',1,6),
  '1':()=>adjust(0),'2':()=>adjust(1),'3':()=>adjust(2),
  '[':()=>adjust(track,-1),']':()=>adjust(track,1),
  i:()=>$('detail').click(),c:()=>$('compare').click(),p:apply,u:()=>selectItem(-1),f:()=>$('face').click(),
  o:()=>$('heroNext').click(),'?':()=>$('help').click(),
  v:()=>$('mantles').click(),
  escape:()=>{if(dirty())rollback();else if(studio.detail)$('detail').click()}
 };
 const mantleKeys={
  w:()=>setLook(cycle(draft.mantle,-1,D.mantles.length)),s:()=>setLook(cycle(draft.mantle,1,D.mantles.length)),
  a:()=>setMove(cycle(draft.move,-1,D.mantles.length)),d:()=>setMove(cycle(draft.move,1,D.mantles.length)),
  m:()=>$('matchMove').click(),g:()=>{if(!$('fillBody').hidden)$('fillBody').click()},
  q:()=>tour(-1),e:()=>tour(1),escape:()=>setMantle(false),
  i:keys.i,c:keys.c,p:keys.p,f:keys.f,o:keys.o,'?':keys['?'],v:keys.v
 };
 document.addEventListener('keydown',e=>{
  if(e.defaultPrevented||e.repeat||e.altKey||e.isComposing)return;
  if($('manual').open&&e.key.toLowerCase()==='v'&&!e.ctrlKey&&!e.metaKey){
   e.preventDefault();$('guideMantles').click();return;
  }
  if(document.querySelector('dialog[open]'))return;
  if(e.target.matches('input,textarea,select,[contenteditable]'))return;
  const key=e.key.toLowerCase();
  if(e.ctrlKey||e.metaKey){
   if(key==='z'&&!e.shiftKey){e.preventDefault();undo()}
   return;
  }
  const map=mantleOpen?mantleKeys:keys;
  if(Object.hasOwn(map,key)){e.preventDefault();map[key]()}
 });
 // Only consume newly pressed edges. On first connection, disconnection,
 // blur, hidden tab or controller replacement start from the current state.
 let unit='',held=[],last=0;
 function clear(){
  unit='';held=[];last=0;$('device').textContent='Keyboard · Mouse';
  $('mantleHelp').textContent='W/S look · A/D technique · Q/E inspect';
 }
 function get(){
  try{return Array.from(navigator.getGamepads?.()||[]).find(g=>g?.connected&&g.mapping==='standard')}catch{return null}
 }
 function poll(time){
  requestAnimationFrame(poll);
  const g=document.hidden||!document.hasFocus()?null:get();
  if(!g){if(unit)clear();return}
  const buttons=g.buttons.map(b=>b.pressed||b.value>.56),axes=g.axes;
  buttons[17]=axes[0]<-.62;buttons[18]=axes[0]>.62;
  buttons[19]=axes[1]<-.62;buttons[20]=axes[1]>.62;
  const identity=g.index+' '+g.id;
  if(unit!==identity){
   unit=identity;held=buttons;last=time;$('device').textContent='Controller connected';
   $('mantleHelp').textContent='↑ ↓ look · ← → technique · X match · LB / RB inspect · B gear';return;
  }
  const edge=buttons.map((b,i)=>b&&!held[i]);
  held=buttons;
  const dt=Math.min(.06,(time-last)*.001);last=time;
  const open=document.querySelector('dialog[open]');
  if(open){
   if(edge[1]||edge[9]){open.close();return}
   if(open.id==='manual'){
    if(edge[0]){$('guideMantles').click();return}
    const dir=(edge[13]?1:0)-(edge[12]?1:0);
    open.querySelector('.scroll').scrollTop+=dir*100+((Math.abs(axes[3])>.18)?axes[3]*dt*450:0);
   }
   return;
  }
  const actions=mantleOpen?{
   0:apply,1:mantleKeys.escape,2:mantleKeys.m,3:keys.i,4:mantleKeys.q,5:mantleKeys.e,
   7:mantleKeys.g,8:keys.c,9:keys['?'],10:keys.o,11:keys.f,12:mantleKeys.w,13:mantleKeys.s,14:mantleKeys.a,15:mantleKeys.d,
   17:mantleKeys.a,18:mantleKeys.d,19:mantleKeys.w,20:mantleKeys.s
  }:{0:apply,1:undo,2:keys.u,3:keys.i,4:keys.q,5:keys.e,6:keys.r,7:keys.l,8:keys.c,
   9:keys['?'],10:keys.o,11:keys.f,12:keys.w,13:keys.s,14:keys.a,15:keys.d,
   17:keys['['],18:keys[']'],19:()=>adjust(cycle(track,-1,3)),20:()=>adjust(cycle(track,1,3))};
  for(let i=0;i<edge.length;i++)if(edge[i]&&actions[i]){actions[i]();break}
  const axis=x=>Math.sign(x||0)*Math.max(0,Math.abs(x||0)-.18)/.82;
  const x=axis(axes[2]),y=axis(axes[3]);
  if(x||y)studio.turn(x*dt*2.85,y*dt*1.62);
 }
 window.addEventListener('blur',clear);window.addEventListener('gamepaddisconnected',clear);
 document.addEventListener('visibilitychange',clear);
 requestAnimationFrame(poll);
}
makeControls();bind();render();shortcuts();
$('device').textContent='Keyboard · Mouse';
message('Starter kit · Try on gear, inspect the model and compare bonuses. Your game save stays untouched.');

