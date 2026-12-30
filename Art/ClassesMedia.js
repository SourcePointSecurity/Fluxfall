// Each clip is a real rehearsal with its own action timing. Never spend a
// point or change a pin when a clip or its transport controls are selected.
const player={mode:'path',node:-1,forms:false,atCue:false,review:false,key:'',url:'',speed:1,stamp:0,frame:0};
const video=$('film'),sheet=$('powerSheet');
let film=video;
// The stick owns only playback. A new reel or controller must see a centered
// sample before accepting travel. A deflection never changes modes mid-gesture.
const scrub={armed:false,axis:'',position:null,time:0};
function resetScrub(){
 scrub.armed=false;scrub.axis='';scrub.position=null;scrub.time=0;
}
function canSeek(){
 return sheet.open&&!!player.key&&film.currentSrc===player.url&&!film.error&&
  $('screen').dataset.status==='loaded'&&film.readyState>=1&&Number.isFinite(film.duration)&&film.duration>0;
}
// ClassFilms preserves native frame rates and places cues one tenth of a
// frame inside the target interval. Reject a missing or inconsistent cue.
function recordingHz(key=player.key){
 if(decodeClip(key)?.live)return studio.hz;
 const hz=/^(skill|echo)\d{3}$/.test(key)?16:/^((path|power)\d{2}|form\d{3})$/.test(key)?18:0;
 const frame=window.FluxCues?.[key]*hz-.1;
 return hz&&Number.isFinite(frame)&&Math.abs(frame-Math.round(frame))<.001?hz:0;
}
function seekPaused(t){
 player.atCue=false;player.review=true;
 film.pause();
 // Seeking to duration itself can restart a looping video.
 const next=Math.max(0,Math.min(film.duration-.001,t));
 if(Math.abs(film.currentTime-next)>.0001)film.currentTime=next;
 syncTimeline();
}
function stepFrame(direction){
 const hz=recordingHz();
 if(!hz||!canSeek())return;
 resetScrub();
 const end=Math.round(film.duration*hz)-1;
 const frame=Math.min(end,Math.floor(film.currentTime*hz+.0001));
 const next=Math.max(0,Math.min(end,frame+direction));
 // Stay inside the frame, even if the browser rounds the seek to milliseconds.
 seekPaused(next===frame?film.currentTime:(next+.1)/hz);
}
function scrubSpeed(x){
 const tilt=(Math.min(1,Math.abs(x))-.26)/.74;
 return tilt>0?Math.sign(x)*(.18+1.92*tilt*tilt):0;
}
function readStick(t,x,y){
 if(!sheet.open||!Number.isFinite(x)||!Number.isFinite(y)){resetScrub();return}
 const dt=Math.min(.05,Math.max(0,(t-scrub.time)*.001));
 scrub.time=t;
 const dx=Math.abs(x),dy=Math.abs(y);
 if(dx<=.26&&scrub.position!==null){
  if(canSeek())seekPaused(scrub.position);
  scrub.position=null;
 }
 if(dx<.18&&dy<.18){
  scrub.armed=true;scrub.axis='';scrub.position=null;
  return;
 }
 if(!scrub.armed)return;
 if(!scrub.axis){
  if(dy>=dx&&dy>.48)scrub.axis='scroll';
  else if(dx>dy&&dx>.26)scrub.axis='seek';
  else return;
 }
 if(scrub.axis==='scroll'){
  if(dy>.48){
   const box=matchMedia('(max-width:1000px)').matches?sheet:sheet.classList.contains('wide')?$('watchPane'):$('tunePane');
   box.scrollBy(0,y*13);
  }
  return;
 }
 if(!canSeek()){resetScrub();return}
 const speed=scrubSpeed(x);
 if(!speed||!dt)return;
 // Preserve sub-frame changes and avoid cancelling an in-flight decode each
 // tick. The final desired position is flushed when the stick comes to rest.
 scrub.position=Math.max(0,Math.min(film.duration-.001,(scrub.position??film.currentTime)+speed*dt));
 if(!film.seeking)seekPaused(scrub.position);
}
const serial=(prefix,id,n=3)=>prefix+String(id).padStart(n,'0');
// Guide links name a manifest entry, never a URL. Decode its class and
// preview cursor, then use the same selection path as local button presses.
function filmRoute(hash){
 if(!hash.startsWith('#play/'))return null;
 const entry=decodeClip(hash.slice(6));
 if(!entry||(!entry.live&&(!Object.hasOwn(window.FluxCues??{},entry.key)||!Number.isFinite(clipCue(entry.key)))))return null;
 return entry;
}
function followFilm(){
 if(document.querySelector('dialog[open]:not(#powerSheet)'))return;
 const entry=filmRoute(location.hash);
 if(!entry)return;
 const {who,kind,slot}=entry;
 pendingButton=null;resetScrub();
 if(sheet.classList.contains('wide'))setWide(false);
 if(id!==who){
  id=who;msg('');
  if($('roles').querySelector('[data-id="'+id+'"]'))roster();else resetFilters();
  header();grid();details();
 }
 if(!sheet.open)$('tree').querySelector('[aria-pressed="true"]').focus({preventScroll:true});
 if(kind==='power')openPower(book().n%3,undefined,'hero',book().n);
 else if(kind==='path')openPower(slot,0);
 else if(kind==='form')openPower(Math.floor(slot/2),1+slot%2);
 else openSkill(slot+(kind==='echo'?18:0));
}
// cues.js is deferred and may be absent in a planner-only installation.
document.addEventListener('DOMContentLoaded',followFilm,{once:true});
window.addEventListener('hashchange',followFilm);
// Browsing has its own cursor. J always returns to the tree selection,
// even after a dozen branch changes or a trip to the class power.
const previewNode=()=>sheet.open&&player.node>=0?player.node:book().n;
const pathVisible=()=>sheet.open&&player.mode==='path'&&!sheet.classList.contains('wide');
const comparingForms=()=>pathVisible()&&player.forms;
function resetPane(){
 sheet.scrollTop=0;$('tunePane').scrollTop=0;$('watchPane').scrollTop=0;
}
function openSkill(n=book().n){openPower(n%3,undefined,'skill',n)}
function openClass(){openPower(previewNode()%3,undefined,'hero',previewNode())}
function openPath(){openPower(previewNode()%3)}
function openForms(k=previewNode()%3,mode=book().forms[k]){
 if(sheet.classList.contains('wide'))setWide(false);
 openPower(k,mode,'path',undefined,true);
}
function changeBranch(delta){
 const n=previewNode(),k=(n%3+3+delta)%3;
 if(comparingForms())openForms(k);
 else if(player.mode==='skill')openSkill(row(n)*3+k);
 else openPower(k);
}
function browseEffect(delta){
 if(comparingForms()){
  viewForm((inspectMode+3+delta)%3);
  $('forms').children[inspectMode].focus({preventScroll:true});
  return;
 }
 const n=previewNode(),index=player.mode==='skill'?row(n):delta>0?-1:0;
 openSkill((index+11+delta)%11*3+n%3);
}
function effectStatus(s,n){
 const k=n%3,second=extra(n),rank=owned(s,n);
 if(!rank)return block(s,n)?'Locked':'Ready to train';
 const active=second?autoEcho(s,k)===row(n)-5:Plan.focus(s.r,s.pins,k)===n;
 if(active)return (second?s.picks[k]:s.pins[k])?'Pinned':'Active';
 return second?'Learned':'Rank '+rank;
}
const filmBranches=Array.from({length:3},(_,k)=>{
 const b=document.createElement('button');b.type='button';
 b.onclick=()=>openPower(k);$('filmBranches').append(b);
 return b;
});
const strip=Array.from({length:11},(_,i)=>{
 const b=document.createElement('button');
 b.type='button';b.dataset.row=i+1;
 b.onclick=()=>openSkill(i*3+previewNode()%3);
 $(i<6?'castStrip':'repeatStrip').append(b);
 return b;
});
const stripLegend=document.createElement('small');
stripLegend.id='stripLegend';$('repeatStrip').append(stripLegend);
function refreshStrip(s,o,n,skill,hero){
 const k=n%3,form=comparingForms();
 text('castStripTitle',hero?o.lanes[k].name+' · Focus':'Focus');
 $('watchPane').dataset.mode=form?'forms':player.mode;
 text('watchInstructions',form?'↑↓ Forms   ·   A / C to equip   ·   R3 / P for path':
  hero?'RB / V for highlight   ·   4 / 5 / 6 for paths':
  '↑↓ Skills   ·   ←→ Branches   ·   RT / C for forms');
 for(let j=0;j<filmBranches.length;j++){
  const b=filmBranches[j],lane=o.lanes[j],power=activeForm(o,s,j);
  b.title=power.name+' · '+(s.r[j]?'Unlocked':'Locked preview');
  b.setAttribute('aria-label','Preview '+lane.name+', '+b.title+', '+castKey(j));
  b.setAttribute('aria-pressed',String(!hero&&player.mode==='path'&&k===j&&inspectMode===s.forms[j]));
  b.dataset.branch=!hero&&k===j;
  b.innerHTML='<strong>'+lane.name+'</strong><small>'+castKey(j)+'</small>';
 }
 const stripFocused=$('skillStrip').contains(document.activeElement);
 for(let i=0;i<strip.length;i++){
  const b=strip[i],v=3*i+k,x=nodeAt(o,v),selected=skill&&v===n;
  const state=effectStatus(s,v),locked=state==='Locked',active=state==='Active'||state==='Pinned';
  const kind=i<6?'Focus':'Second press',label=kind+' '+(i+1)+' · '+x.name+' · '+state;
  b.title=label;b.setAttribute('aria-label','Preview '+label);
  b.setAttribute('aria-pressed',String(selected));b.tabIndex=(skill?selected:i===0)?0:-1;
  b.dataset.state=locked?'locked':active?'active':owned(s,v)?'trained':'ready';
  b.innerHTML=eventBadge(i<6?x.action:x.actions[0])+'<span>'+(i+1)+'</span><strong>'+x.name+'</strong>';
  if(selected&&stripFocused)b.focus({preventScroll:true});
 }
 stripLegend.textContent=strip.some(b=>b.dataset.state==='locked')?'Locked skills still play.':'Underlines mark active skills.';
}
function clipRow(title,what){
 return '<div class="entryText"><h3>'+title+'</h3><p>'+what+'</p></div>';
}
function selectFilm(){
 const s=book(),o=role(),n=previewNode(),k=n%3,p=activeForm(o,s,k,inspectMode);
 const lane=o.lanes[k],x=nodeAt(o,n),hero=player.mode==='hero',skill=player.mode==='skill';
 const isPath=!hero&&!skill,second=extra(n),echo=autoEcho(s,k);
 $('watchPath').setAttribute('aria-pressed',String(isPath));
 $('watchHero').setAttribute('aria-pressed',String(hero));
 $('watchSkill').setAttribute('aria-pressed',String(skill&&n===s.n));
 $('watchSkill').title='Return to '+nodeAt(o,s.n).name+' · L3 / J';
 $('watchPath').title='Watch '+activeForm(o,s,k).name+' · R3 / P';
 $('watchHero').title='Watch '+o.power+' · LT + Y / 3';
 refreshStrip(s,o,n,skill,hero);
 $('pathDetail').hidden=!isPath;$('clipDetail').hidden=isPath;
 let key,label,control,tip,mark,state,notes='';
 if(hero){
  key=serial('power',id,2);label=o.power;control='Signature · LT + Y / 3';
  tip=o.summary;mark=crest(id);state=o.highlight.caption;
  const chain=o.chain;
  const steps=chain?clipRow(chain.first+' → '+chain.then,
   'While '+o.power+' is active, complete these two actions in order to '+chain.gift+'. '+
   (chain.pet?'Equip a companion for the assist. ':'')+'The follow-up triggers once per cast.')+
   clipRow(chain.tone+' · '+chain.pattern,chain.beats===1?'One release.':
    chain.beats+' pulses, '+chain.gap+' seconds apart. Keep a clear line to the target.'):'';
  notes=steps+clipRow('With this build',$('active').textContent+' active · '+$('cooldown').textContent+' cooldown · '+$('strength').textContent)+
   o.lanes.map((l,i)=>'<button class="lineFilm" data-path="'+i+'">'+glyph(i+id*3)+'<span>'+activeForm(o,s,i).name+
    '<small>'+l.name+' · '+castKey(i)+(s.r[i]?'':' · Locked')+'</small></span>▶</button>').join('');
 }else if(skill){
  key=second?serial('echo',id*15+n-18):serial('skill',id*18+n);
  label=x.name;mark=eventBadge(second?x.actions[0]:x.action);
  // VocationCastTrial records individual effects with the base form
  // and the full recommended route, regardless of the open draft.
  const focus=second?n-18:n,recorded=path(levels.length,k)[focus];
  control=(second?'Second press · ':'Focus · ')+castKey(k);
  const equipped=activeForm(o,s,k),status=effectStatus(s,n),why=owned(s,n)?'':block(s,n);
  const kind=(second?'Second press ':'Focus ')+(row(n)+1);
  state=kind+(second?'':' · Demo rank '+recorded)+' · '+(status.startsWith('Rank ')?status+' in draft':status);
  tip=second?x.guide:x.focus[recorded-1];
  const unlock=why||(owned(s,n)?'':'Train this skill in the tree.');
  const active=status==='Active'||status==='Pinned';
  const pin=active?'':'Select '+x.name+' in the tree and pin it with RB or V. ';
  const cast='Cast '+equipped.name+' with '+castKey(k)+'.';
  const use=pin+cast+(second?(equipped.form==='Recall'?' Press again to return. A successful return triggers this effect.':
    ' Press again within '+equipped.span+' seconds.'):'');
  // Old range takes show a particular opening focus before each second
  // press. Live demonstrations isolate the actual pair of follow-up events.
  const study=second&&id>=studio.original?'Second press '+(row(n)-5)+' of 5':
   (second?o.nodes[focus].name+' focus · ':'')+'Demo rank '+recorded;
  const draft=status+(!second&&active?' · Rank '+s.r[n]:'');
  notes=clipRow('In this replay',lane.cast.name+' · '+study+(s.forms[k]?'. Your draft uses '+equipped.name+'.':''))+
    clipRow('Your draft · '+draft,unlock||use)+
    (unlock?clipRow('Once trained',use):'')+
    x.effects.map((t,i)=>clipRow((second?'Effect ':'Rank ')+(i+1),second?t:t+' '+x.focus[i])).join('');
 }else{
  key=inspectMode?serial('form',p.id*2+inspectMode-1):serial('path',p.id,2);
  label=p.name;mark=glyph(p.id);control='Cast · '+castKey(k);
  const locked=!s.r[k]||!canShape(s.r,k,inspectMode);
  const anchor=manual.roots[inspectMode]*3+k;
  state=(locked?'Locked · ':'')+'Demo focus · '+o.nodes[anchor].name+' (rank '+path(levels.length,k)[anchor]+')';
  tip=echo?'Press again during the cast for '+lane.echoes[echo-1].name+'.':lane.idea;
 }
 $('clipDetail').innerHTML=notes;
 text('filmState',state);$('filmState').dataset.locked=state.includes('Locked');
 text('artLane',o.name+' / '+(hero?'Signature':lane.name));
 text('artTitle',label);text('filmCommand',control);text('filmHeading',label);text('filmTip',tip);
 $('filmBadge').innerHTML=mark;$('filmSign').innerHTML=mark;
 const live=id>=studio.original;
 const surface=live?rehearsal.canvas:video;
 surface.setAttribute('aria-label',o.name+' · '+label+(live?' · 3D rehearsal':' · range recording'));
 text('filmKind',live?'3D rehearsal':'Range recording');
 if(key===player.key)return;
 stopFilm();
 film=live?rehearsal:video;
 player.key=key;player.url=live?'rehearsal:'+key:new URL('ClassesMedia/'+key+'.mp4',location.href).href;
 const stamp=player.stamp;
 const cueName=hero?'Highlight':clipCue(key)===0?'Opening':'Impact';
 text('cueName',cueName);text('cueKey',cueName);
 text('filmMessage',live?'Preparing 3D rehearsal…':'Loading local replay…');$('artFallback').hidden=false;
 $('playOverlay').hidden=true;surface.hidden=true;
 $('screen').dataset.status='loading';
 syncTimeline();
 // Delay by one frame so rapidly cycling the roster doesn't request a
 // folder full of videos that will never reach the screen.
 player.frame=requestAnimationFrame(()=>{
  if(!sheet.open||player.stamp!==stamp)return;
  film.playbackRate=player.speed;
  if(live){rehearsal.open(key,player.url,stamp);return}
  film.muted=true;film.src=player.url;
  if(motionPreference.matches){film.preload='auto';film.load()}
  else playFilm();
 });
}
function stopFilm(){
 clearPreview();resetScrub();
 ++player.stamp;player.key='';player.url='';player.atCue=false;player.review=false;
 cancelAnimationFrame(player.frame);
 if(film===rehearsal)rehearsal.close();
 video.pause();video.hidden=true;
 if(video.hasAttribute('src')){video.removeAttribute('src');video.load()}
 film=video;
}
function closeFilm(){
 stopFilm();player.node=-1;player.forms=false;setWide(false);
}
function setWide(on){
 if(on)player.forms=false;
 sheet.classList.toggle('wide',on);$('wideClip').setAttribute('aria-pressed',String(on));text('wideClip',on?'Details':'Expand');
 $('wideClip').setAttribute('aria-label',on?'Show replay details':'Enlarge replay');
 if(sheet.open)refreshStrip(book(),role(),previewNode(),player.mode==='skill',player.mode==='hero');
 resetPane();
}
function failFilm(){
 if(!player.key||!sheet.open)return;
 clearPreview();resetScrub();
 $('screen').dataset.status='missing';$('artFallback').hidden=false;video.hidden=true;rehearsal.canvas.hidden=true;
 text('filmMessage',film===rehearsal?'3D rehearsal unavailable. Try a browser with WebAssembly enabled.':
  'Replay unavailable. Keep the ClassesMedia folder beside this page.');
 $('playOverlay').hidden=true;syncTimeline();
}
function playFilm(){
 if(!player.key||(film===video&&!video.getAttribute('src')))return;
 resetScrub();
 const stamp=player.stamp;
 player.atCue=false;player.review=false;
 film.playbackRate=player.speed;
 if(film===rehearsal){rehearsal.play();return}
 if(film.error)film.load();
 film.play().catch(error=>{
  if(stamp!==player.stamp||error.name==='AbortError')return;
  if(error.name==='NotAllowedError'){$('playOverlay').hidden=false;text('filmMessage','Press Play to watch.')}
  else failFilm();
 });
}
function replay(){if(film.readyState)film.currentTime=0;playFilm()}
function toggleFilm(){if(film.paused)playFilm();else film.pause()}
function marker(){
 const t=clipCue(player.key);
 return Number.isFinite(t)&&t>=0&&Number.isFinite(film.duration)&&t<film.duration?t:null;
}
function freeze(){
 if(!canSeek())return;
 const t=marker();if(t===null)return;
 resetScrub();
 player.atCue=true;film.pause();film.currentTime=t;syncTimeline();
}
function syncTimeline(){
 const valid=film.readyState>0&&Number.isFinite(film.duration)&&film.duration>0&&!!player.key&&!film.error;
 const t=valid?film.currentTime:0,d=valid?film.duration:0,cue=valid?marker():null;
 $('filmSeek').disabled=!valid;$('filmSeek').value=d?Math.round(1000*t/d):0;
 text('filmEnd',d?d.toFixed(2)+' s':'—');text('filmTime',t.toFixed(2)+' s');
 $('filmSeek').setAttribute('aria-valuetext',t.toFixed(2)+' of '+d.toFixed(2)+' seconds');
 text('playClip',film.paused?'Play':'Pause');
 $('playOverlay').hidden=!(valid&&film.paused&&t<.06&&!player.atCue&&!player.review);
 $('cueClip').disabled=cue===null;$('cueMark').hidden=cue===null;
 if(cue===null)$('cueClip').removeAttribute('title');
 if(cue!==null){
  // The native range thumb travels between inset endpoints.
  $('cueMark').style.left='calc('+100*cue/d+'% + '+(8-16*cue/d)+'px)';
  const action=player.mode==='hero'?role().highlight.caption:$('filmHeading').textContent;
  $('cueClip').title='RB / V · Pause at '+cue.toFixed(2)+' seconds · '+action;
 }
}
for(const event of ['timeupdate','pause','play','seeked','loadedmetadata'])
 video.addEventListener(event,()=>{if(film===video)syncTimeline()});
video.addEventListener('error',()=>{if(film===video&&video.error&&video.currentSrc===player.url)failFilm()});
video.addEventListener('loadeddata',()=>{
 if(film!==video||video.currentSrc!==player.url||!sheet.open)return;
 resetScrub();
 $('screen').dataset.status='loaded';film.hidden=false;$('artFallback').hidden=true;syncTimeline();
});
const rail=$('filmSeek'),hintFrame=$('seekPreview');
let grab=null;
function clearPreview(){hintFrame.hidden=true;grab=null}
function previewPosition(e){
 if(!canSeek()){clearPreview();return false}
 const r=rail.getBoundingClientRect(),tick=$('cueMark').getBoundingClientRect();
 const cue=marker(),snap=cue!==null&&Math.abs(e.clientX-tick.left-.5*tick.width)<=7;
 const pct=Math.max(0,Math.min(1,(e.clientX-r.left-8)/Math.max(1,r.width-16)));
 const t=snap?cue:Math.min(film.duration-.001,pct*film.duration),hz=recordingHz();
 const number=hz?'Frame '+(1+Math.floor(t*hz+.0001))+'  ·  ':'';
 hintFrame.textContent=(snap?$('cueName').textContent+'  ·  ':number)+t.toFixed(2)+' s';
 hintFrame.hidden=false;hintFrame.dataset.cue=String(snap);
 const pad=hintFrame.offsetWidth/2,x=e.clientX-r.left;
 hintFrame.style.left=(2*pad>=r.width?r.width/2:Math.min(r.width-pad,Math.max(pad,x)))+'px';
 return snap;
}
rail.addEventListener('pointerdown',e=>{
 if(e.button!==0||!e.isPrimary)return;
 grab=previewPosition(e)?{x:e.clientX,id:e.pointerId,key:player.key}:null;
});
rail.addEventListener('pointermove',e=>{
 if(grab&&Math.abs(e.clientX-grab.x)>7)grab=null;
 previewPosition(e);
});
rail.addEventListener('pointerup',e=>{
 if(grab&&grab.id===e.pointerId&&grab.key===player.key&&previewPosition(e))freeze();
 grab=null;if(e.pointerType!=='mouse')hintFrame.hidden=true;
});
rail.addEventListener('pointerleave',clearPreview);
rail.addEventListener('pointercancel',clearPreview);
window.addEventListener('blur',clearPreview);
rail.oninput=()=>{if(canSeek()){resetScrub();seekPaused(film.duration*(+rail.value/1000))}};
$('restartClip').onclick=replay;$('cueClip').onclick=freeze;
function cycleSpeed(){
 player.speed=player.speed===1?.5:player.speed===.5?.25:1;
 film.defaultPlaybackRate=film.playbackRate=player.speed;
 text('speedLabel',player.speed+'×');
 $('clipSpeed').setAttribute('aria-label','Playback speed '+player.speed+'×. Change with Menu or K.');
}
$('clipSpeed').onclick=cycleSpeed;
$('wideClip').onclick=()=>setWide(!sheet.classList.contains('wide'));
$('playClip').onclick=video.onclick=rehearsal.canvas.onclick=$('playOverlay').onclick=toggleFilm;
$('clipDetail').onclick=e=>{
 const b=e.target.closest('[data-path]');if(b)openPower(+b.dataset.path);
};
$('watchPath').onclick=$('seePath').onclick=openPath;
$('watchSkill').onclick=$('seeSkill').onclick=()=>openSkill();
$('watchHero').onclick=$('seeClass').onclick=openClass;
document.addEventListener('keydown',e=>{
 if(e.defaultPrevented||e.altKey||e.metaKey||e.ctrlKey||e.shiftKey||e.repeat)return;
 const key=e.key.toLowerCase(),el=e.target;
 if(!(el instanceof Element)||el.isContentEditable||document.querySelector('dialog[open]:not(#powerSheet)'))return;
 if(sheet.open&&sheet.contains(el)&&(key==='k'||key===','||key==='.')){
  if(el!==rail&&el.matches('input,select,textarea'))return;
  if(key==='k')cycleSpeed();else stepFrame(key===','?-1:1);
 }else if(el.matches('input,select,textarea')&&!(el===rail&&key==='v'))return;
 else if(['4','5','6'].includes(key))openPower(+key-4);
 else if(key==='3')openClass();
 else if(key==='j')openSkill();
 else if(key==='p')openPath();
 else if(!sheet.open&&key==='c')openForms();
 else if(sheet.open&&key==='v')freeze();
 else if(sheet.open&&key===' '&&!el.closest('button,a'))toggleFilm();
 else return;
 e.preventDefault();
});
document.addEventListener('visibilitychange',()=>{if(document.hidden)film.pause()});
window.addEventListener('pagehide',()=>film.pause());
