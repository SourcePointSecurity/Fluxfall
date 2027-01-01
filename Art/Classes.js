'use strict';
const $=id=>document.getElementById(id);
const text=(id,s)=>{$(id).textContent=s};
const {levels,roles,rows,stats,ranks,manual}=data;
const points=(op,m)=>ranks[m-1].points[op-1];
const total=v=>v.reduce((a,b)=>a+b,0);
const blank=()=>Array(18).fill(0);
const row=n=>Math.floor(n/3);
const extra=n=>n>=18;
const limit=n=>extra(n)?1:rows[row(n)].cap;
const path=(p,k)=>levels[p-1].paths[k].split('').map(Number);
const same=(a,b)=>a.join('')===b.join('');
const crest=id=>'<svg viewBox="0 0 128 128" aria-hidden="true"><use href="#crest'+id+'"></use></svg>';
const glyph=id=>'<svg viewBox="0 0 128 128" aria-hidden="true"><use href="#power'+id+'"></use></svg>';
const castKey=k=>'Y + '+['LB','X','RB'][k]+' / '+(4+k);
const automatic=()=>[0,0,0];
const zeroMastery=()=>({forms:automatic(),depth:automatic(),picks:automatic()});
const eventBadge=id=>'<svg viewBox="0 0 128 128" aria-hidden="true"><use href="#action'+id+'"></use></svg>';
const echoIndex=(k,depth)=>15+k+3*depth;
const echoAt=(o,n)=>o.lanes[n%3].echoes[row(n)-6];
const nodeAt=(o,n)=>extra(n)?echoAt(o,n):o.nodes[n];
const owned=(s,n)=>extra(n)?+(s.depth[n%3]>=row(n)-5):s.r[n];
const echoFree=s=>ranks[s.m-1].echo-total(s.depth);
const gate=(r,k)=>!!r[12+k]&&r.slice(15).some(Boolean);
const canShape=(r,k,mode)=>mode===0||!!r[3*manual.roots[mode]+k];
const autoEcho=(s,k)=>s.picks[k]||s.depth[k];
const activeForm=(o,s,k,mode=s.forms[k])=>{
 const lane=o.lanes[k];
 return mode?{...lane.cast,...lane.forms[mode-1]}:lane.cast;
};
const cohere=(r,m,ext)=>{
 const x=zeroMastery();
 let left=ranks[m-1].echo;
 for(let k=0;k<3;k++){
  const form=ext.forms?.[k],depth=ext.depth?.[k],pick=ext.picks?.[k];
  if(Number.isInteger(form)&&form>=0&&form<=2&&canShape(r,k,form))x.forms[k]=form;
  if(!gate(r,k)||!Number.isInteger(depth)||depth<1||depth>manual.steps)continue;
  x.depth[k]=Math.min(depth,left);left-=x.depth[k];
  if(Number.isInteger(pick)&&pick>0&&pick<=x.depth[k])x.picks[k]=pick;
 }
 return x;
};
const sameExtra=(a,b)=>['forms','depth','picks'].every(t=>same(a[t],b[t]));
const nextMastery=(s,r,k)=>{
 if(!extra(s.n))return cohere(r,s.m,s);
 const depth=manual.routes[(s.p-1)*(manual.cap+1)+ranks[s.m-1].echo][k].split('').map(Number);
 return cohere(r,s.m,{...s,depth,picks:automatic()});
};
function secondLock(s,n){
 const k=n%3,cost=row(n)-5-s.depth[k];
 if(cost<=0)return autoEcho(s,k)===row(n)-5?'Active on your second press.':'Learned. Pin to activate.';
 if(!s.r[12+k])return 'Train the row 5 bridge in this branch.';
 if(!s.r.slice(15).some(Boolean))return 'Train an apex in any branch.';
 if(cost<=echoFree(s))return '';
 const required=3*(cost+total(s.depth));
 return required>30?'Refund some mastery to extend this branch.':'Reach class rank '+required+' or refund mastery.';
}
const block=(s,n)=>extra(n)?secondLock(s,n):Plan.block(s.r,n,s.p);
const msg=s=>text('status',s);
const tier=['Passive','Reaction','Class power','5s combo','Bridge','Apex'];
const hot=s=>s.toLowerCase().trim();

// The planner mirrors the game's row order, parent links and guarded refunds.
// Use the native probe's table for the exact level gates and sample routes.
const Plan={
 block(v,n,p){
  const r=row(n),k=n%3;
  if(v[n]>=limit(n))return 'Fully trained';
  if(total(v)>=p)return p<levels.length?'Earn a point or refund a rank.':'Refund a rank to free a point.';
  if(r&&!v[n-3])return 'Train the skill immediately above.';
  if(r===4&&!v[3+(k+1)%3]&&!v[3+(k+2)%3])return 'Train a row 2 skill in another branch.';
  if(r===5&&v.slice(15).some(Boolean))return 'Refund the current apex first.';
  const due=rows[r].gate-total(v.slice(0,r*3));
  if(due>0)return 'Invest '+due+' more point'+(due===1?'':'s')+' in earlier rows.';
  return '';
 },
 trim(v,p){
  const out=blank();
  for(let n=0;n<18;n++)if(Number.isInteger(v[n])&&v[n]<=limit(n))
   for(let j=0;j<v[n];j++)if(!this.block(out,n,p))out[n]++;
  return out;
 },
 legal(v,p){
  return v.length===18&&Number.isInteger(p)&&p>=1&&p<=levels.length&&
   v.every((a,n)=>Number.isInteger(a)&&a>=0&&a<=limit(n))&&same(v,this.trim(v,p));
 },
 refund(v,n,p){
  const a=v.slice();
  if(a[n])a[n]--;
  return this.trim(a,p);
 },
 stats(id,v,live,m=1){
  const values=stats.map(()=>0);
  roles[id].nodes.forEach((node,n)=>{
   if(node.axis&&(row(n)!==4||live))values[node.axis]+=node.values[v[n]];
  });
  return values.map((x,i)=>i?Math.min(x,stats[i].limit)+(i===7?ranks[m-1].strength:0):0);
 },
 clean(v,pins){
  return pins.map((pick,k)=>Number.isInteger(pick)&&pick>0&&pick<=rows.length&&v[(pick-1)*3+k]?pick:0);
 },
 focus(v,pins,k){
  const pick=this.clean(v,pins)[k];
  if(pick)return (pick-1)*3+k;
  for(let n=15+k;n>=0;n-=3)if(v[n])return n;
  return -1;
 },
 pin(v,pins,n){
  const a=this.clean(v,pins),k=n%3;
  if(v[n])a[k]=a[k]===row(n)+1?0:row(n)+1;
  return a;
 },
 encode(id,s){
  const ext=cohere(s.r,s.m,s),extended=total(ext.forms)+total(ext.depth)>0;
  return [extended?'FC3':'FC2',roles[id].name.toUpperCase(),levels[s.op-1].level,s.m,
   this.clean(s.r,s.pins||automatic()).join(''),
   ...(extended?[ext.forms.join(''),ext.depth.join(''),ext.picks.join('')]:[]),
   ...s.r.join('').match(/.../g)].join('-');
 },
 decode(raw){
  const parts=raw.trim().toUpperCase().split('-');
  const old=parts[0]==='FC1',newer=parts[0]==='FC3',start=old?4:newer?8:5;
  if(!old&&!newer&&parts[0]!=='FC2'||parts.length!==start+6||!parts.slice(start).every(x=>/^[012]{3}$/.test(x)))return null;
  if(!old&&!/^[0-6]{3}$/.test(parts[4]))return null;
  if(newer&&(!/^[0-2]{3}$/.test(parts[5])||!parts.slice(6,8).every(t=>/^[0-5]{3}$/.test(t))))return null;
  const digits=k=>parts[k].split('').map(Number);
  const pins=old?automatic():digits(4);
  const id=roles.findIndex(r=>r.name.toUpperCase()===parts[1]);
  const op=1+levels.findIndex(s=>String(s.level)===parts[2]);
  const m=1+ranks.findIndex(s=>String(s.rank)===parts[3]);
  if(!op||!m||id<0)return null;
  const p=points(op,m),r=parts.slice(start).join('').split('').map(Number);
  const ext=newer?{forms:digits(5),depth:digits(6),picks:digits(7)}:zeroMastery();
  if(!this.legal(r,p)||!same(this.clean(r,pins),pins)||!sameExtra(ext,cohere(r,m,ext)))return null;
  return {id,p,r,op,m,pins,...ext};
 }
};

const books=roles.map(()=>({op:12,m:1,p:12,n:0,r:path(12,0),pins:automatic(),...zeroMastery(),undo:[]}));
let id=3,confirmAction=null,inspectMode=0;
const book=()=>books[id];
const role=()=>roles[id];
const indexByRole=roles.map(rt=>{
 const names=rt.nodes.map((skill,i)=>{
  const lane=rt.lanes[i%3],power=lane.cast;
  return [skill.name,skill.label,...skill.effects,...skill.focus,skill.first,skill.then,lane.name,lane.idea,
   power.name,power.form,power.tone,power.guide,power.after,...(lane.sequence||[]).flatMap(v=>[v.name,v.effect])].join(' ').toLowerCase();
 });
 const {kit,chain}=rt,signature=chain?[chain.first,chain.then,chain.tone,chain.pattern,
  chain.gift,chain.tone==='Volt'?'lightning':'',chain.pet?'companion pet':'']:[];
 const title=hot([rt.name,rt.style,rt.power,rt.summary,...signature].join(' '));
 const gear=hot([kit.crest,...kit.melee,...kit.guns,...kit.spells,kit.plate].join(' '));
 const exact=new Map();
 for(let k=0;k<3;k++){
  const lane=rt.lanes[k];
  for(const label of [lane.name,lane.cast.name])exact.set(hot(label),{n:k,detail:label});
  for(const [phase,v] of (lane.sequence||[]).entries()){
   const pick={n:k,detail:v.name};
   exact.set(hot(v.name),pick);
   exact.set((phase?'finish ':'reply ')+hot(v.name),pick);
  }
  lane.forms.forEach((alt,j)=>{
   const match={n:manual.roots[j+1]*3+k,detail:alt.name,mode:j+1};
   exact.set(hot(alt.name),match);
   exact.set('form '+hot(alt.name),match);
  });
 }
 for(let n=0;n<33;n++){
  const label=nodeAt(rt,n).name;
  exact.set(hot(label),{n,detail:label});
 }
 return {title,names,gear,exact};
});
function preview(id,p,n){
 const s=books[id],rt=roles[id],{title,names,gear,exact}=indexByRole[id];
 if(n>=0&&rt.base!==n)return {show:false,n:s.n};
 if(exact.has(p))return {show:true,...exact.get(p)};
 if(!p||title.includes(p))return {show:true,n:s.n};
 for(let i=0;i<33;i++){
  const skill=nodeAt(rt,i);
  if(hot(skill.name).includes(p))return {show:true,n:i,detail:skill.name};
 }
 for(let i=0;i<3;i++)for(let j=0;j<2;j++){
  const alt=rt.lanes[i].forms[j];
  if(hot(alt.name).includes(p))return {show:true,n:manual.roots[j+1]*3+i,detail:alt.name,mode:j+1};
 }
 const match=names.findIndex(t=>t.includes(p));
 if(match>=0)return {show:true,n:match};
 for(let i=18;i<33;i++){
  const x=echoAt(rt,i);
  if(hot([x.guide,...x.effects].join(' ')).includes(p))return {show:true,n:i,detail:x.name};
 }
 for(let i=0;i<3;i++)for(let j=0;j<2;j++){
  const alt=rt.lanes[i].forms[j];
  if(hot([alt.guide,alt.form,alt.tone].join(' ')).includes(p))return {show:true,n:manual.roots[j+1]*3+i,detail:alt.name,mode:j+1};
 }
 const kit=rt.kit;
 if(gear.includes(p))return {show:true,n:s.n,detail:[kit.crest,...kit.guns,...kit.melee,kit.plate,...kit.spells]
    .find(name=>hot(name).includes(p))||kit.crest};
 return {show:false,n:0};
}
function revealRole(){
 const list=$('roles'),item=list.querySelector('[aria-pressed="true"]');
 if(!item){list.scrollTop=list.scrollLeft=0;return}
 const outer=list.getBoundingClientRect(),inner=item.getBoundingClientRect();
 if(list.scrollWidth>list.clientWidth){
  list.scrollLeft+=(inner.left+inner.right-outer.left-outer.right)/2;
 }else if(inner.top<outer.top+2||inner.bottom>outer.bottom-2){
  list.scrollTop+=(inner.top+inner.bottom-outer.top-outer.bottom)/2;
 }
}
function cycleRole(delta,keyboard){
 const list=$('roles'),buttons=[...list.querySelectorAll('button')];
 if(!buttons.length)return;
 const at=buttons.findIndex(b=>keyboard?b===document.activeElement:b.getAttribute('aria-pressed')==='true');
 const next=delta===0?0:delta===Infinity?buttons.length-1:
  at<0?(delta<0?buttons.length-1:0):(at+delta+buttons.length)%buttons.length;
 buttons[next].click();
 if(keyboard)buttons[next].focus({preventScroll:true});
}
function roster(){
 const term=hot($('filter').value),base=Number($('family').value);
 const list=$('roles');
 list.replaceChildren();
 let count=0;
 roles.forEach((o,i)=>{
  const match=preview(i,term,base);
  if(!match.show)return;
  const b=document.createElement('button');
  b.type='button';b.dataset.id=i;
  b.setAttribute('aria-pressed',String(id===i));
  b.title=o.summary;
  const detail=match.detail||o.style;
  b.innerHTML=crest(i)+'<span>'+o.name+'<small>'+detail+'</small></span>';
  b.addEventListener('click',()=>{
   const hit=preview(i,hot($('filter').value),Number($('family').value));
   id=i;book().n=hit.n;msg('');
   list.querySelectorAll('button').forEach(el=>el.setAttribute('aria-pressed',String(+el.dataset.id===id)));
   draw();markSheets();revealRole();
   if(hit.mode)openForms(hit.n%3,hit.mode);
  });
  count++;list.append(b);
 });
 if(!count)list.textContent='No matches. Try a class name, melee, burn or mana.';
 $('prevRole').disabled=$('nextRole').disabled=count===0;
 $('showAll').hidden=!term&&base===-1;
 text('count',count+' / '+roles.length);
 markSheets();revealRole();
}
function resetFilters(){
 $('filter').value='';$('family').value='-1';roster();
}
function build(){
 const titles=$('branchTitles'),tree=$('tree');
 for(let i=0;i<3;i++){
  const b=document.createElement('button');b.type='button';
  b.setAttribute('aria-haspopup','dialog');
  b.addEventListener('click',()=>openPower(i));titles.append(b);
  const chip=document.createElement('button');
  chip.type='button';chip.addEventListener('click',()=>viewForm(i));$('forms').append(chip);
 }
 for(let i=0;i<6;i++){
  const b=document.createElement('button');b.type='button';
  b.addEventListener('click',()=>{if(pathVisible())setPin(i*3+previewNode()%3)});$('choices').append(b);
 }
 for(let i=0;i<18;i++){
  const b=document.createElement('button');
  b.type='button';b.dataset.n=i;
  b.innerHTML='<span class="name"></span><span class="row"><span></span><span class="pips" aria-hidden="true"></span></span>';
  b.addEventListener('click',()=>{book().n=Number(b.dataset.n);msg('');draw()});
  tree.append(b);
 }
 for(let k=0;k<3;k++)$('family').append(new Option(roles[k].name+' foundation',k));
 levels.forEach((s,i)=>$('level').append(new Option(s.level+' · '+(i+1)+' pt'+(i?'s':''),i+1)));
 ranks.forEach(r=>$('mastery').append(new Option(r.rank+' · +'+r.bonus+' pt'+(r.bonus===1?'':'s'),r.rank)));
}
function header(){
 const o=role(),s=book();
 if($('crest').dataset.id!==String(id)){
  document.documentElement.style.setProperty('--accent',o.color);
  $('crest').innerHTML=crest(id);$('crest').dataset.id=id;
  text('title',o.name);text('base',roles[o.base].name+' foundation');
  text('style',o.style);text('power',o.power);text('summary',o.summary);
  $('sequence').hidden=!o.chain;
  text('chainOrder',o.chain?o.chain.first+' → '+o.chain.then:'');
  text('chainGift',o.chain?o.chain.gift:'');
 }
 const v=Plan.stats(id,s.r,true,s.m);
 text('active',(o.live*(1+v[8]/100)).toFixed(1)+'s');
 text('cooldown',(o.wait*(1-v[9]/100)).toFixed(1)+'s');
 text('strength',(v[7]?'+'+v[7]+'%':'Base')+' class strength');
 const used=total(s.r);
 $('level').value=s.op;
 $('mastery').value=s.m;
 const rank=ranks[s.m-1];
 const later=s.p===levels.length?'Full 20-point budget':('Next point at level '+levels[s.op].level+(rank.next?' or class rank '+rank.next:''));
 text('xp','Rank '+rank.rank+' at '+rank.xp.toLocaleString('en-US')+' XP · '+later);
 $('xp').title=rank.rank<ranks.length?'Next class rank at '+ranks[rank.rank].xp.toLocaleString('en-US')+' XP':'Maximum class rank';
 text('free',(s.p-used)+' / '+s.p+' points free');
 $('meter').innerHTML=levels.map((x,i)=>'<i class="'+(i<used?'used':i<s.p?'available':'')+'"></i>').join('');
 const ext=extra(s.n);
 for(const [tab,on] of [['baseTab',!ext],['extraTab',ext]])$(tab).setAttribute('aria-pressed',String(on));
 text('masteryFree',rank.echo?echoFree(s)+' / '+rank.echo+' mastery free':'Mastery at class rank 3');
 $('masteryFree').title=s.m<30?'Next mastery point at class rank '+3*(rank.echo+1):'Full mastery budget';
 $('clear').disabled=!used;
 $('undo').disabled=!s.undo.length;
 const proposal=path(s.p,s.n%3);
 $('suggest').disabled=same(s.r,proposal)&&sameExtra(s,nextMastery(s,proposal,s.n%3));
}
function grid(){
 const o=role(),s=book();
 [...$('branchTitles').children].forEach((el,k)=>{
   const lane=o.lanes[k],p=activeForm(o,s,k);
   el.className=(s.n%3===k?'chosen ':'')+(s.r[k]?'on':'off');
   el.innerHTML=glyph(p.id)+'<span><strong>'+(s.forms[k]?p.name:lane.name)+'</strong><small>'+castKey(k)+'</small></span><i class="playSign" aria-hidden="true">▶</i>';
   el.setAttribute('aria-label','Watch '+p.name+', '+lane.name+', '+(s.r[k]?'unlocked':'untrained'));
   el.title=lane.name+' · '+p.name+' · '+p.guide;
 });
 const start=extra(s.n)?15:0;
 [...$('tree').children].forEach((el,i)=>{
   const n=i+start,k=n%3,x=nodeAt(o,n),r=owned(s,n),max=limit(n),extended=extra(n);
   const why=block(s,n), linked=i>=3&&(n>=18&&n<21?gate(s.r,k):owned(s,n-3)&&(row(n)!==4||s.r[3+(n+1)%3]||s.r[3+(n+2)%3]));
   el.dataset.n=n;
   el.className='node'+(linked?' linked':'')+(row(n)===4?' bridge':row(n)===5?' apex':extended?' extra':'');
   el.dataset.state=r?'trained':why?'locked':'open';
   const focus=extended?autoEcho(s,k)===row(n)-5?(s.picks[k]?'Pinned':'Auto'):'':
     Plan.focus(s.r,s.pins,k)===n?(s.pins[k]?'Pinned':'Auto'):'';
   const mode=manual.roots.indexOf(row(n));
   const label=extended?focus==='Auto'?'Active':focus|| (r?'Learned':'Second cast'):
      mode>0&&s.forms[k]===mode?'Equipped':x.label;
   el.children[0].textContent=x.name;
   el.children[1].children[0].textContent=extended?(row(n)+1)+' · '+label:label;
   el.children[1].children[1].innerHTML=Array.from({length:max},(_,i)=>'<i class="'+(i<r?'trained':'')+'"></i>').join('');
   el.tabIndex=s.n===n?0:-1;
   el.setAttribute('aria-pressed',String(n===s.n));
   el.dataset.focus=focus;
   el.setAttribute('aria-label',o.lanes[k].name+', row '+(row(n)+1)+', '+x.name+', rank '+r+' of '+max+'. '+(focus?focus+' focus. ':'')+(why||'Available.'));
   el.title=(extended?x.guide:x.effects[Math.min(r,max-1)])+(why?' '+why:'');
 });
}
// Each manual cast has two hand-plotted ribbons. Show a stationary seal
// first, then let the user play the real stroke timings at quarter speed.
let traceFrame=0;
function sketch(x,play=false){
 cancelAnimationFrame(traceFrame);
 $('trace').replaceChildren();
 if(!x)return;
 const lines=x.ink.map((a,i)=>{
  const el=document.createElementNS('http://www.w3.org/2000/svg','line');
  el.setAttribute('stroke',i<6?'var(--accent)':'#ffcb75');
  el.setAttribute('stroke-linecap','round');
  el.setAttribute('stroke-width',a[7]*1.6);
  ['x1','y1','x2','y2'].forEach((attr,j)=>el.setAttribute(attr,a[j]));
  $('trace').append(el);
  return el;
 });
 if(!play||matchMedia('(prefers-reduced-motion: reduce)').matches)return;
 const start=performance.now();
 const frame=t=>{
  const age=(t-start)/4;
  lines.forEach((el,i)=>{
   const [a,b,c,d,xp,yp,life,,spin]=x.ink[i],u=Math.min(1,Math.max(0,age/life));
   el.setAttribute('transform','translate('+u*xp+' '+u*yp+') rotate('+(spin*life*u*.001)+' '+(a+c)*.5+' '+(b+d)*.5+')');
   el.setAttribute('opacity',1-u**3);
  });
  if(age<355)traceFrame=requestAnimationFrame(frame);
  else sketch(x);
 };
 traceFrame=requestAnimationFrame(frame);
}
function details(){
 const s=book(),o=role(),n=s.n,x=nodeAt(o,n),r=owned(s,n),max=limit(n),extended=extra(n),k=n%3;
 const locked=block(s,n),active=Plan.focus(s.r,s.pins,k);
 const pinned=extended?s.picks[k]===row(n)-5:s.pins[k]===row(n)+1;
 const power=activeForm(o,s,k),echo=autoEcho(s,k);
 text('tier','Row '+(1+row(n))+' / '+(extended?'Second cast':tier[row(n)]));
 text('rank',extended?(r?'Learned':'Preview'):r+' of '+max);
 text('skill',x.name);text('quickName',x.name);
 $('traceButton').hidden=!extended;
 $('traceButton').disabled=matchMedia('(prefers-reduced-motion: reduce)').matches;
 sketch(extended?x:null);
 $('effects').innerHTML=extended?'<p>'+x.guide+'</p>'+x.effects.map((v,i)=>'<div class="event">'+eventBadge(x.actions[i])+'<span>'+v+'</span></div>').join(''):
 x.effects.map((body,k)=>{
   const active=r===k+1,next=r===k;
   const state=active?'Current':next?'Next':'';
   if(!active&&!next&&r===max)return '';
   return '<span class="eyebrow">'+state+' rank '+(k+1)+'</span><p'+(!(next||r===max)?' class="muted"':'')+'>'+body+'</p>';
 }).join('');
 const cost=extended?row(n)-5-s.depth[k]:1;
 const drop=extended?1-cost:total(s.r)-total(Plan.refund(s.r,n,s.p));
 text('condition',locked||(extended?(cost>1?'Train through here for '+cost+' mastery.':'Ready for 1 mastery.'):'Ready to train for 1 point.'));
 $('learn').disabled=!!locked;
 text('learn',extended?(r?'Learned':cost>1?'Route +'+cost:'Learn +1'):'Train +1');
 $('refund').disabled=!r;
 $('refund').title=drop>1?'Refund '+drop+' linked ranks':'Refund one rank';
 text('branch',power.name);
 text('castControl',castKey(k));
 if(extended){
   text('focusTitle',power.form==='Recall'?'Trigger on a successful return':'Press again within '+power.span+'s');
   text('imbue',echo?(s.picks[k]?'Pinned':'Auto')+' · '+o.lanes[k].echoes[echo-1].name:'Learn a second cast for this branch.');
   text('linked',active>=0?'First cast · '+o.nodes[active].name:'First cast locked');
 }else{
   text('focusTitle',(!r?'Preview':active===n?'Active':'Available')+' effect · Rank '+(r||1));
   text('imbue',x.focus[Math.max(r,1)-1]);
   text('linked',active<0?'Train '+o.nodes[k].name+' to unlock this cast.':
    (s.pins[k]?'Pinned':'Auto')+' · '+o.nodes[active].name);
 }
 $('pin').disabled=!r;
 $('pin').setAttribute('aria-pressed',String(pinned));
 $('pin').innerHTML=(pinned?'Unpin':extended?'Pin cast':'Pin effect')+' <kbd>V</kbd>';
 $('inspect').innerHTML='Forms <kbd>C</kbd>';
 const values=Plan.stats(id,s.r,$('live').checked,s.m);
 $('stats').innerHTML=values.map((v,i)=>{
  if(!v)return '';
  const label=stats[i].label;
  const suffix=label.slice(label.indexOf(' ')+1);
  return '<div class="row"><span>'+suffix[0].toUpperCase()+suffix.slice(1)+'</span><span>'+label[0]+v+'%</span></div>';
 }).join('')||'Train a passive or class power skill to see its effect.';
}
function castSheet(){
 const s=book(),o=role(),k=previewNode()%3,lane=o.lanes[k],power=activeForm(o,s,k,inspectMode),combo=o.nodes[9+k];
 const active=Plan.focus(s.r,s.pins,k);
 const unlocked=canShape(s.r,k,inspectMode),equipped=s.forms[k]===inspectMode;
 [...$('forms').children].forEach((el,mode)=>{
  const form=activeForm(o,s,k,mode),ready=canShape(s.r,k,mode);
  const status=mode===s.forms[k]?'Selected':ready?'Available':'Row '+(manual.roots[mode]+1);
  el.innerHTML='<strong>'+form.name+'</strong><span>'+form.form+' · '+form.tone+'</span><small>'+status+'</small>';
  el.setAttribute('aria-pressed',String(inspectMode===mode));
  el.dataset.lock=!ready;
 });
 $('equip').disabled=equipped||!unlocked;
 text('equip',equipped?'Selected':unlocked?'Use this form':'Locked');
 text('formAdvice',unlocked?(equipped?'Your chosen form':'Keeps your focus and second cast'):'Train '+o.nodes[manual.roots[inspectMode]*3+k].name+' in row '+(manual.roots[inspectMode]+1));
 const selected=autoEcho(s,k);
 text('artEncore',selected?lane.echoes[selected-1].name:'Second cast');
 text('artEncoreTip',selected?lane.echoes[selected-1].guide:'Train a bridge and any apex, then spend mastery in rows 7–11.');
 $('goEncore').onclick=()=>{
  if(!pathVisible())return;
  $('powerSheet').close();
  s.n=echoIndex(k,selected||1);draw();focusTree();
 };
 text('artLane',o.name+' / '+lane.name);
 text('artTitle',power.name);
 $('glyph').innerHTML=glyph(power.id);
 text('artControl',castKey(k));
 text('artLock',active<0?'Train '+o.nodes[k].name+' to unlock':unlocked?'Unlocked':'Form preview');
 text('artGuide',power.guide);
 text('artAfter',power.after);
 const repeat=$('artRepeat');
 repeat.hidden=!lane.sequence;
 repeat.replaceChildren();
 if(lane.sequence){
  for(const [step,move] of lane.sequence.entries()){
   const line=document.createElement('div'),label=document.createElement('strong');
   label.textContent=(step+2)+' / 3    '+move.name+'  ';
   line.append(label,document.createTextNode(move.effect+'.'));
   repeat.append(line);
  }
  const desc=document.createElement('small');
  desc.textContent='Repeat '+castKey(k)+' while active. Land the second move to boost the finisher.';
  repeat.append(desc);
 }
 const base=[['Hits',power.hits],['Reach',power.reach+' m'],['Radius',power.radius+' m'],
   ['Window',power.span+' s'],['Cooldown',power.cd+' s']];
 $('baseNumbers').innerHTML=base.map(([key,value])=>'<div><span>'+key+'</span><b>'+value+'</b></div>').join('');
 text('artFocus',active<0?'Preview':(s.pins[k]?'Pinned':'Auto')+' · '+o.nodes[active].name);
 [...$('choices').children].forEach((b,i)=>{
  const n=i*3+k,x=o.nodes[n],r=s.r[n],pin=s.pins[k]===i+1;
  b.setAttribute('aria-pressed',String(pin));b.disabled=!r;
  b.className=active===n?'lit':'';
  b.innerHTML='<span><strong>'+x.name+'</strong><small>'+(!r?'Preview':(active===n?(pin?'Pinned':'Auto')+' · ':'')+'Rank '+r)+
   '</small></span><span>'+x.focus[Math.max(1,r)-1]+'</span>';
 });
 text('strategy',lane.idea);
 $('combo').innerHTML=combo.first+' <span class="arrow">→</span> '+combo.then+' <span class="arrow">/ 5s</span>';
 $('combo').title=combo.name+' · '+combo.effects[0];
 selectFilm();
}
function viewForm(mode){
 if(inspectMode===mode&&comparingForms()){replay();return}
 openForms(previewNode()%3,mode);
}
function equip(){
 if(!pathVisible())return;
 const s=book(),k=previewNode()%3,mode=inspectMode;
 if(!canShape(s.r,k,mode)||s.forms[k]===mode)return;
 const forms=s.forms.slice();forms[k]=mode;
 commit(s.r,s.p,s.n,activeForm(role(),s,k,mode).name+' selected.',s.op,s.m,s.pins,{...s,forms});
}
function openPower(k,mode=book().forms[k],entry='path',node=3*manual.roots[mode]+k,forms=false){
 const opening=!sheet.open;
 if(opening)closeFilm();
 player.mode=entry;player.node=node;player.forms=forms;inspectMode=mode;
 if(opening)sheet.showModal();
 castSheet();resetPane();
 // A keyboard shortcut can hide the button that had focus. Keep the next
 // arrow inside this dialog and Space away from the planner behind it.
 if(opening||!sheet.contains(document.activeElement)||document.activeElement.closest('[hidden]'))
  $('artTitle').focus({preventScroll:true});
}
function setPin(n){
 const s=book(),k=n%3;
 if(!owned(s,n)){msg('Train this skill before pinning it.');return}
 if(extra(n)){
  const picks=s.picks.slice(),rowId=row(n)-5;
  picks[k]=picks[k]===rowId?0:rowId;
  commit(s.r,s.p,n,picks[k]?echoAt(role(),n).name+' pinned.':'Automatic selection follows your deepest second cast.',s.op,s.m,s.pins,{...s,picks});
  return;
 }
 const pins=Plan.pin(s.r,s.pins,n);
 commit(s.r,s.p,s.n,pins[k]?role().nodes[n].name+' pinned to '+activeForm(role(),s,k).name+'.':
  'Automatic focus follows the deepest skill in this branch.',s.op,s.m,pins);
}
function draw(){header();grid();details();if($('powerSheet').open)castSheet()}
function commit(r,p,n,note,op=book().op,m=book().m,draft=book().pins,ext=book()){
 const s=book();
 if(!Plan.legal(r,p)||p!==points(op,m))throw Error('Invalid class draft');
 const pins=Plan.clean(r,draft),training=cohere(r,m,ext);
 if(!same(r,s.r)||op!==s.op||m!==s.m||!same(pins,s.pins)||!sameExtra(training,s)){
  if(s.undo.length===40)s.undo.shift();
  const {undo,...old}=s;s.undo.push(old);
 }
 Object.assign(s,{r,p,n,op,m,pins,...training});msg(note);draw();
}
function ask(title,explanation,r,run,who=id,ext=cohere(r,books[who].m,books[who])){
 const s=books[who],o=roles[who];
 text('confirmTitle',title);text('confirmText',explanation);
 $('loss').replaceChildren();
 s.r.forEach((old,n)=>{
  if(old>r[n]){
   const li=document.createElement('li');
   li.textContent=o.nodes[n].name+'   '+old+' → '+r[n];
   $('loss').append(li);
  }
 });
 s.depth.forEach((old,k)=>{
  for(let step=ext.depth[k];step<old;step++){
   const li=document.createElement('li');
   li.textContent=o.lanes[k].echoes[step].name+'   −1 mastery';$('loss').append(li);
  }
  if(ext.forms[k]!==s.forms[k]){
   const li=document.createElement('li');
   li.textContent=activeForm(o,s,k).name+' → '+activeForm(o,ext,k).name;
   $('loss').append(li);
  }
 });
 confirmAction=run;
 $('confirm').showModal();
}
function learn(){
 const s=book(),n=s.n;
 const blocked=block(s,n);
 if(blocked){msg(blocked);return}
 if(extra(n)){
  const k=n%3,depth=s.depth.slice(),target=row(n)-5,cost=target-depth[k];
  depth[k]=target;
  const run=()=>commit(s.r,s.p,n,echoAt(role(),n).name+' trained.',s.op,s.m,s.pins,{...s,depth});
  if(cost>1)ask('Train through this skill?',role().lanes[k].echoes.slice(s.depth[k],target).map(e=>e.name).join(' → ')+' · '+cost+' mastery.',s.r,run);
  else run();
  return;
 }
 const r=s.r.slice();r[n]++;
 commit(r,s.p,n,role().nodes[n].name+' trained to rank '+r[n]+'.');
}
function refund(){
 const s=book(),n=s.n;
 if(!owned(s,n))return;
 const r=extra(n)?s.r:Plan.refund(s.r,n,s.p),depth=s.depth.slice();
 if(extra(n))depth[n%3]=row(n)-6;
 const ext=cohere(r,s.m,{...s,depth});
 const cost=total(s.r)-total(r),mastery=total(s.depth)-total(ext.depth);
 const returned=[cost?cost+' point'+(cost===1?'':'s'):'',mastery?mastery+' mastery':''].filter(Boolean).join(' and ');
 const run=()=>commit(r,s.p,n,returned+' returned.',s.op,s.m,s.pins,ext);
 if(cost+mastery>1||!same(s.forms,ext.forms))
  ask('Refund linked skills?','You get '+returned+' back. Check the affected skills and forms below.',r,run,id,ext);
 else run();
}
function suggest(){
 const s=book(),n=s.n,k=n%3,r=path(s.p,k),ext=nextMastery(s,r,k);
 if(same(s.r,r)&&sameExtra(s,ext))return;
 const lane=role().lanes[k].name;
 const run=()=>commit(r,s.p,n,lane+' path selected.',s.op,s.m,s.pins,ext);
 if(total(s.r))ask('Use the '+lane+' path?','Replace this draft with '+s.p+' points and '+total(ext.depth)+' mastery focused on '+lane+'.',r,run,id,ext);
 else run();
}
function clearAll(){
 const s=book(),points=total(s.r),mastery=total(s.depth);
 if(points)ask('Clear this tree?','Return '+points+' training points and '+mastery+' mastery. The other classes stay as they are.',blank(),()=>commit(blank(),s.p,0,'Tree cleared.'));
}
function undo(){
 const s=book(),last=s.undo.pop();
 if(last){Object.assign(s,last);msg('Previous draft restored.');draw()}
}
function moveLevel(op,m){
 const s=book(),p=points(op,m),r=Plan.trim(s.r,p),ext=cohere(r,m,s);
 const run=()=>commit(r,p,s.n,'Operator level '+levels[op-1].level+' · Class rank '+m+'.',op,m);
 $('level').value=s.op;
 $('mastery').value=s.m;
 if(total(r)<total(s.r)||total(ext.depth)<total(s.depth))
  ask('Lower the point budget?','Review the ranks removed to fit '+p+' points and '+ranks[m-1].echo+' mastery.',r,run,id,ext);
 else run();
}
function exchange(){
 $('card').value=Plan.encode(id,book());
 $('paste').value='';text('copyStatus','');text('check','');$('load').disabled=true;
 $('exchange').showModal();
}
function previewLoad(){
 const raw=$('paste').value,a=Plan.decode(raw);
 $('load').disabled=!a;
 text('check',a?roles[a.id].name+' · Level '+levels[a.op-1].level+' · Rank '+a.m+' · '+total(a.r)+' points · '+total(a.depth)+' mastery · '+a.forms.filter(Boolean).length+' alternate forms':raw.trim()?'Invalid class, budget, prerequisite, form or pin.':'');
}
function load(){
 const a=Plan.decode($('paste').value);
 if(!a)return;
 const target=books[a.id];
 const apply=()=>{
  id=a.id;resetFilters();
   const k=a.depth.findIndex(Boolean),n=k>=0?echoIndex(k,autoEcho(a,k)):a.r.findIndex((r,n)=>r&&n>=15);
   commit(a.r,a.p,Math.max(n,0),'Plan loaded for '+role().name+'.',a.op,a.m,a.pins,a);
  $('roles').querySelector('[aria-pressed="true"]').scrollIntoView({block:'nearest',inline:'nearest'});
 };
 $('exchange').close();
 if(total(target.r)&&(!same(a.r,target.r)||!same(a.pins,target.pins)||!sameExtra(a,target)||a.m!==target.m||a.op!==target.op))
   ask('Load '+roles[a.id].name+'?','Replace the current draft for this class. Undo restores the previous plan.',a.r,apply,a.id,a);
 else apply();
}
// The detail panel stacks below the tree on phones. Keep a one-touch
// route between the selection and its exact effects in that layout.
const compact=matchMedia('(max-width:880px)');
function jumpHint(){
 if(!compact.matches)return;
 const selected=$('details').getBoundingClientRect().top<innerHeight*.48;
 $('jump').dataset.details=String(selected);
 text('jumpLabel',selected?'↑ Back to tree':'Inspect ↓');
}
$('jump').onclick=()=>{
 if($('jump').dataset.details==='true'){
  $('tree').querySelector('[aria-pressed=true]').scrollIntoView({block:'center'});
  focusTree();
 }else $('details').scrollIntoView({block:'start'});
 jumpHint();
};
window.addEventListener('scroll',jumpHint,{passive:true});
window.addEventListener('resize',jumpHint);
const focusTree=()=> $('tree').querySelector('[aria-pressed="true"]').focus({preventScroll:false});
function scrollTree(dx,dy){
 const s=book();
 s.n=(row(s.n)+11+dy)%11*3+(s.n%3+3+dx)%3;
 msg('');draw();focusTree();
}
function showRows(toEcho){
 const s=book(),k=s.n%3;
 if(toEcho!==extra(s.n)){
  s.n=toEcho?echoIndex(k,autoEcho(s,k)||1):15+k;
  msg('');draw();
 }
 focusTree();
}
$('extraTab').onclick=()=>showRows(true);
$('baseTab').onclick=()=>showRows(false);
$('traceButton').onclick=()=>{if(extra(book().n))sketch(echoAt(role(),book().n),true)};
$('equip').onclick=equip;
$('powerSheet').addEventListener('close',()=>{if(!$('powerSheet').open){closeFilm();inspectMode=book().forms[book().n%3]}});
$('prevRole').onclick=()=>cycleRole(-1,false);
$('nextRole').onclick=()=>cycleRole(1,false);
$('roles').addEventListener('keydown',e=>{
 if(e.altKey||e.metaKey||e.ctrlKey||e.shiftKey)return;
 const keys={ArrowLeft:-1,ArrowUp:-1,ArrowRight:1,ArrowDown:1,Home:0,End:Infinity};
 if(Object.hasOwn(keys,e.key)){e.preventDefault();cycleRole(keys[e.key],true)}
});
window.addEventListener('resize',revealRole);
$('filter').oninput=roster;
$('family').onchange=roster;
$('showAll').onclick=resetFilters;
$('level').onchange=e=>moveLevel(Number(e.target.value),book().m);
$('mastery').onchange=e=>moveLevel(book().op,Number(e.target.value));
$('live').onchange=details;
$('suggest').onclick=suggest;
$('undo').onclick=undo;
$('clear').onclick=clearAll;
$('learn').onclick=learn;
$('refund').onclick=refund;
$('pin').onclick=()=>setPin(book().n);
$('inspect').onclick=()=>openForms();
$('closePower').onclick=()=>sheet.close();
$('prevPower').onclick=()=>changeBranch(-1);
$('nextPower').onclick=()=>changeBranch(1);
$('powerSheet').addEventListener('keydown',e=>{
 if(e.defaultPrevented||e.altKey||e.metaKey||e.ctrlKey||e.shiftKey||e.target.isContentEditable||e.target.matches('input,select,textarea'))return;
 if(['ArrowLeft','ArrowRight'].includes(e.key)){
  e.preventDefault();changeBranch(e.key==='ArrowLeft'?-1:1);
 }else if(['ArrowUp','ArrowDown'].includes(e.key)){
  e.preventDefault();browseEffect(e.key==='ArrowUp'?-1:1);
 }else if(e.key.toLowerCase()==='c'){
  e.preventDefault();if(!e.repeat){if(comparingForms())equip();else openForms()}
 }
});
$('help').onclick=()=>{$('how').showModal();$('how').scrollTop=0};
$('closeHow').onclick=$('hideHelp').onclick=()=>$('how').close();
$('cancel').onclick=()=>$('confirm').close();
$('proceed').onclick=()=>{const run=confirmAction;confirmAction=null;$('confirm').close();if(run)run()};
$('share').onclick=exchange;
$('closeShare').onclick=()=>$('exchange').close();
$('copy').onclick=async()=>{
 try{await navigator.clipboard.writeText($('card').value);text('copyStatus','Code copied.')}
 catch{ $('card').focus();$('card').select();text('copyStatus','Code selected. Press Ctrl + C.'); }
};
$('paste').oninput=previewLoad;
$('load').onclick=load;
$('tree').addEventListener('keydown',e=>{
 if(e.altKey||e.metaKey||e.ctrlKey||e.shiftKey)return;
 const s=book(),k=e.key.toLowerCase();
 const arrows={arrowleft:[-1,0],arrowright:[1,0],arrowup:[0,-1],arrowdown:[0,1]};
 if(Object.hasOwn(arrows,k)){
  e.preventDefault();
  const [x,y]=arrows[k];
   scrollTree(x,y);
 }else if(['h','c','k'].includes(k)){
   e.preventDefault();if(e.repeat)return;
   if(k==='h')showRows(!extra(s.n));else if(k==='c')openForms(s.n%3);else if(extra(s.n))$('traceButton').click();
 }else if(['4','5','6'].includes(k)){
  e.preventDefault();if(!e.repeat)openPower(Number(k)-4);
 }else if(['enter','r','t','z','v'].includes(k)){
  e.preventDefault();if(e.repeat)return;
  if(k==='enter')learn();else if(k==='r')refund();else if(k==='t')suggest();else if(k==='v')setPin(s.n);else clearAll();
 }
});
/* INSERT_CLASS_MEDIA */
build();roster();draw();revealRole();jumpHint();

// Gamepad controls use the same guarded edits as the buttons. A driver is
// selected only after a neutral frame. Losing focus or disconnecting clears
// every held edge and suspended repeat.
let pendingButton=null;
let actor='',savedKeys=[],ready=false,nextMove=0;
function disconnect(){
 pendingButton=null;actor='';savedKeys=[];ready=false;nextMove=0;
 resetScrub();
 $('padKeys').hidden=true;
}
function budget(){
 $('schedule').showModal();
 $('budgetOp').value=book().op;$('budgetRank').value=book().m;budgetRead();
}
for(const [a,b] of [['level','budgetOp'],['mastery','budgetRank']])
 for(const o of $(a).options)$(b).append(new Option(o.textContent,o.value));
function budgetRead(){
 const op=Number($('budgetOp').value),m=Number($('budgetRank').value);
 text('previewBudget',points(op,m)+' points · '+ranks[m-1].echo+' mastery');
}
$('budgetOp').onchange=$('budgetRank').onchange=budgetRead;
$('closeBudget').onclick=()=>$('schedule').close();
$('takeBudget').onclick=()=>{
 const op=Number($('budgetOp').value),m=Number($('budgetRank').value);
 $('schedule').close();moveLevel(op,m);
};
function padAction(b){
 const modal=document.querySelector('dialog[open]');
 if(modal){
  if(b===1){modal.close();return}
  if(modal.id==='confirm'){
   if(b===0)$('proceed').click();
   else if([12,13].includes(b))$('loss').scrollBy(0,b===12?-80:80);
  }else if(modal.id==='gearDesk'){
   gearInput(b);
  }else if(modal.id==='schedule'){
   if(b===0){$('takeBudget').click();return}
   if(![12,13,14,15].includes(b))return;
   const el=$(b<14?'budgetRank':'budgetOp'),n=Number(el.value)+(b===12||b===15?1:-1);
   el.value=Math.max(1,Math.min(el.options.length,n));budgetRead();
  }else if(modal.id==='powerSheet'){
   if(b===10)openSkill();
   else if(b===11)openPath();
   else if(b===7)openForms();
   else if(b===14||b===15)changeBranch(b===14?-1:1);
   else if(b===12||b===13)browseEffect(b===12?-1:1);
   else if(b===0&&comparingForms())equip();
   else if(b===3&&comparingForms())$('goEncore').click();
   else if(b===0||b===2)toggleFilm();
   else if(b===4)replay();
   else if(b===5)freeze();
   else if(b===9)cycleSpeed();
  }else if(modal.id==='how'){
   if([12,13,4,5].includes(b))modal.scrollBy(0,(b===12||b===4?-1:1)*modal.clientHeight*.54);
   if(b===0||b===9)modal.close();
  }
  return;
 }
 if(b===0)learn();
 else if(b===1)undo();
 else if(b===2)refund();
 else if(b===3)suggest();
 else if(b===4)clearAll();
 else if(b===5)setPin(book().n);
 else if(b===6)budget();
 else if(b===7)openForms();
 else if(b===8)showRows(!extra(book().n));
 else if(b===9)$('help').click();
 else if(b===10)openSkill();
 else if(b===11)openPath();
 else if(b>=12&&b<=15)scrollTree(b===14?-1:b===15?1:0,b===12?-1:b===13?1:0);
}
// The first press may be X, a shoulder or LT. Wait for release before
// committing any one-button edit. A chord consumes both releases, in
// either order, and Y may stay down across several previews.
const partners=[2,4,5,6],shortcuts=[...partners,3,8];
function padShortcuts(keys,prior,t){
 const down=shortcuts.filter(j=>keys[j]),was=shortcuts.some(j=>prior[j]);
 if((!down.length&&!was)||document.querySelector('dialog[open]:not(#powerSheet)')){
  pendingButton=null;return false;
 }
 const fresh=j=>keys[j]&&!prior[j];
 const scope=[id,book().n,sheet.open?[player.stamp,player.forms,player.mode].join('/'):'tree'].join('/');
 if(pendingButton?.scope!==scope)pendingButton=null;
 const first=pendingButton?.key;
 if(!was&&down.length===1)pendingButton={key:down[0],scope,since:t};
 if(down.some(j=>j!==pendingButton?.key)||keys.some((v,j)=>j<16&&fresh(j)&&!shortcuts.includes(j)))
  pendingButton=null;
 if(keys[8]||prior[8]){
  if(keys[8]&&!sheet.open&&keys[2]&&down.length===2&&(fresh(8)||fresh(2))){
   pendingButton=null;openGear();
  }else if(keys[8]&&down.length===1&&!sheet.open){
   const move=[12,13,14,15].filter(fresh);
   if(move.length===1){
    if(move[0]<14)turnSheet(move[0]===12?-1:1);
    else cycleRole(move[0]===14?-1:1,false);
    if(!document.querySelector('dialog[open]'))focusTree();
   }
  }
 }else{
  const held=partners.filter(j=>keys[j]||(fresh(3)&&first===j));
  if((keys[3]||first===3)&&held.length===1&&(fresh(3)||fresh(held[0]))){
   pendingButton=null;
   const button=held[0];
   if(button===6)openClass();else openPower(button===4?0:button===2?1:2);
  }
 }
 if(!down.length&&pendingButton){
  const {key,since}=pendingButton;pendingButton=null;
  // Match the in-game Classes tree. Only a solo Y tap expires, so
  // reading the prompts never suggests a build or breaks a later chord.
  if(key!==3||(t>=since&&t-since<320))padAction(key);
 }
 return true;
}
for(const event of ['keydown','pointerdown'])document.addEventListener(event,()=>{pendingButton=null},true);
function padTick(t){
 requestAnimationFrame(padTick);
 if(document.hidden||!document.hasFocus()){if(actor)disconnect();return}
 let pads;
 try{pads=Array.from(navigator.getGamepads()||[])}
 catch{disconnect();return}
 const viable=pads.filter(p=>p&&p.connected!==false&&p.mapping==='standard'&&p.buttons.length>=16);
 const read=p=>{
  const keys=Array.from(p.buttons,v=>v.pressed||v.value>.58);
  const x=p.axes[0]||0,y=p.axes[1]||0;
  if(Math.max(Math.abs(x),Math.abs(y))>.59)
   keys[Math.abs(x)>Math.abs(y)?x<0?14:15:y<0?12:13]=true;
  return keys;
 };
 const label=p=>String(p.index)+':'+p.id;
 const pad=viable.find(p=>read(p).some(Boolean))||viable.find(p=>label(p)===actor)||viable[0];
 if(!pad){if(actor)disconnect();return}
 if(label(pad)!==actor){disconnect();actor=label(pad);$('padKeys').hidden=false}
 const keys=read(pad);
 if(!ready){ready=!keys.some(Boolean);savedKeys=keys;return}
 const edge=keys.findIndex((down,b)=>down&&b<16&&!savedKeys[b]);
 const held=keys.findIndex((down,b)=>down&&b>=12&&b<16);
 const prior=savedKeys;savedKeys=keys;
 if(sheet.open&&!keys.some(Boolean))readStick(t,pad.axes[2]??0,pad.axes[3]??0);
 else if(scrub.armed)resetScrub();
 if(padShortcuts(keys,prior,t)){nextMove=Infinity;return}
 if(edge>=0){padAction(edge);nextMove=t+360}
 else if(held>=0&&t>=nextMove){padAction(held);nextMove=t+124}
}
for(const name of ['gamepadconnected','gamepaddisconnected','blur','pagehide'])window.addEventListener(name,disconnect);
document.addEventListener('visibilitychange',disconnect);
if(navigator.getGamepads)requestAnimationFrame(padTick);
