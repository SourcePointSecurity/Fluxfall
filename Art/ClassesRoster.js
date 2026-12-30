// Search the same four sheets as the in-game roster while keeping a
// continuous result list. Only one option needs to precede the tree in Tab order.
const sheetOf=i=>Math.floor(i/studio.size);
const classSheets=studio.sheets.map((name,tab)=>{
 const b=document.createElement('button');
 b.type='button';b.textContent=tab===3?'Allies':name;
 b.title=name+' · Page Up / Down · View + ↑ / ↓';
 b.setAttribute('aria-controls','roles');
 b.onclick=()=>goToSheet(tab,false,false);
 $('classSheets').append(b);
 return b;
});
function markSheets(){
 const list=$('roles'),counts=classSheets.map(()=>0);
 const selected=list.querySelector('[aria-pressed="true"]')||list.querySelector('button');
 for(const b of list.querySelectorAll('button')){
  counts[sheetOf(+b.dataset.id)]++;
  b.tabIndex=b===selected?0:-1;
 }
 classSheets.forEach((b,i)=>{
  b.disabled=counts[i]===0;
  b.setAttribute('aria-pressed',String(sheetOf(id)===i));
  b.setAttribute('aria-label','Jump to '+studio.sheets[i]+' · '+counts[i]+' classes');
 });
}
function goToSheet(tab,keepCell,focus){
 const cards=[...$('roles').querySelectorAll('button')].filter(b=>sheetOf(+b.dataset.id)===tab);
 const match=keepCell?cards.find(b=>+b.dataset.id%studio.size===id%studio.size):null;
 const button=match||cards[0];
 if(!button)return;
 button.click();
 if(!keepCell){
  const list=$('roles'),child=button.getBoundingClientRect(),outer=list.getBoundingClientRect();
  if(list.scrollWidth>list.clientWidth)list.scrollLeft+=child.left-outer.left-4;
  else list.scrollTop+=child.top-outer.top-4;
 }
 if(focus&&!document.querySelector('dialog[open]'))button.focus({preventScroll:true});
}
function turnSheet(step,focus=false){
 const n=classSheets.length;
 for(let i=1;i<n;i++){
  const tab=(sheetOf(id)+n+step*i)%n;
  if(!classSheets[tab].disabled){goToSheet(tab,true,focus);return}
 }
}
$('filter').addEventListener('keydown',event=>{
 if(event.ctrlKey||event.metaKey||event.altKey||event.shiftKey)return;
 if(event.key==='Escape'){
  event.preventDefault();$('filter').value='';roster();
 }else if(event.key==='Enter'||event.key==='ArrowDown'){
  const b=$('roles').querySelector('button');
  if(!b)return;
  event.preventDefault();
  if(event.key==='Enter')b.click();
  if(!document.querySelector('dialog[open]'))b.focus();
 }
});
document.addEventListener('keydown',event=>{
 if(event.defaultPrevented||event.ctrlKey||event.metaKey||event.altKey||event.shiftKey||event.repeat||
    event.target.isContentEditable||event.target.matches('input,select,textarea')||
    document.querySelector('dialog[open]'))return;
 const key=event.key.toLowerCase();
 if(key==='/'){$('filter').focus();$('filter').select()}
 else if(key==='g')openGear();
 else if(key==='pageup'||key==='pagedown'){
  const tree=$('tree').contains(event.target);
  turnSheet(key==='pageup'?-1:1,$('roles').contains(event.target));
  if(tree&&!document.querySelector('dialog[open]'))focusTree();
 }else return;
 event.preventDefault();
});

// Equipment switches are a scratch preview, independent of share codes,
// point spending and the undo stack. The table uses the native category match rules.
const alternatives=new Intl.ListFormat('en',{type:'disjunction'});
const outfits=roles.map(()=>[false,false,false,false]);
const gearButtons=['Firearm','Melee','Armor','Spell'].map((name,k)=>{
 const b=document.createElement('button');
 b.type='button';b.dataset.slot=k;
 b.innerHTML='<span class="kitCheck" aria-hidden="true"></span><span><b>'+name+'</b><small></small></span><strong></strong>';
 b.onclick=()=>{outfits[id][k]=!outfits[id][k];renderGear()};
 $('kitChoices').append(b);
 return b;
});
function gearSetup(i,rank,picks,tree){
 const r=ranks[rank-1],matches=picks.filter(Boolean).length;
 const haste=Plan.stats(i,tree,true,rank)[9],rest=roles[i].wait*(1-haste/100);
 const crest=r.crest[matches],wait=rest*(1-crest/100);
 return {matches,rest,wait,crest,damage:r.damage,armor:r.armor};
}
function renderGear(){
 const o=role(),k=o.kit,s=book(),picks=outfits[id];
 const state=gearSetup(id,s.m,picks,s.r);
 const rows=[k.guns,k.melee,[k.plate],k.spells];
 text('gearRank',o.name+' · Class rank '+s.m);
 text('gearTitle','Gear matches');
 text('crestName',k.crest);
 text('worn',state.matches+' / 4 matched');
 gearButtons.forEach((b,i)=>{
  b.setAttribute('aria-pressed',String(picks[i]));
  b.querySelector('small').textContent=alternatives.format(rows[i]);
  b.querySelector('.kitCheck').textContent=picks[i]?'✓':'';
  b.querySelector('strong').textContent=i===2?(state.armor?'−'+state.armor+'% taken':'Base armor'):
   state.damage?'+'+state.damage+'% damage':'Base damage';
 });
 const crest=state.crest?' · −'+state.crest+'% crest cooldown':
  s.m<5?' · Crest unlocks at rank 5':' · Match any two categories to activate the crest';
 text('gearWait',o.power+' · '+state.wait.toFixed(1)+'s'+crest);
 const benefits=[];
 if(state.matches>0&&s.m<2)benefits.push('Matching gear bonuses begin at rank 2.');
 if(state.damage&&picks.some((on,i)=>on&&i!==2))benefits.push('Matching attacks deal '+state.damage+'% more damage.');
 if(state.armor&&picks[2])benefits.push('Armor reduces incoming damage by '+state.armor+'%.');
 if(state.crest)benefits.push('You save '+(state.rest-state.wait).toFixed(2)+'s per signature.');
 text('gearBuff',benefits.join(' ')||'Select a matching firearm, melee weapon, armor plate or spell.');
 text('kitAll',state.matches===4?'Clear matches':'Match all');
}
function openGear(){
 if(document.querySelector('dialog[open]'))return;
 $('gearMark').innerHTML=crest(id);renderGear();
 $('gearDesk').showModal();$('gearDesk').scrollTop=0;
 gearButtons[0].focus({preventScroll:true});
}
function gearInput(b){
 const at=gearButtons.indexOf(document.activeElement);
 if(b===0&&at>=0)gearButtons[at].click();
 else if(b===0&&$('gearDesk').contains(document.activeElement))document.activeElement.click();
 else if(b===3)$('kitAll').click();
 else if(b===4||b===5)$('gearDesk').scrollBy(0,(b===4?-1:1)*$('gearDesk').clientHeight*.52);
 else if(b>=12&&b<=15)gearButtons[at<0?0:(at+(b===12||b===14?-1:1)+4)%4].focus();
}
$('closeGear').onclick=()=>$('gearDesk').close();
$('kitAll').onclick=()=>{outfits[id].fill(!outfits[id].every(Boolean));renderGear()};
$('gearDesk').onkeydown=e=>{
 if(e.altKey||e.ctrlKey||e.metaKey||e.shiftKey)return;
 if(e.key==='ArrowUp'||e.key==='ArrowDown'){e.preventDefault();gearInput(e.key==='ArrowUp'?12:13)}
};
