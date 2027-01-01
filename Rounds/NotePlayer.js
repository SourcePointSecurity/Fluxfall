// Watch controls shared by the combined and portable release notes.
(function(){
 const byId=id=>document.getElementById(id);
 const chooser=byId('watchClass'), featured=byId('featured'), padBar=byId('classPad');
 const groups=[...document.querySelectorAll('[data-slot]')];
 const stage=byId('take').closest('figure');
 const buttons=[...stage.querySelectorAll('[data-take],[data-reel]')];
 const current=()=>chooser.value===''?featured:groups[Number(chooser.value)];
 function show(group){
  for(const el of [featured,...groups])el.hidden=el!==group;
  chooser.value=group.dataset.slot??'';
 }
 function press(button){
  pending=null;show(button.parentElement);
  for(const b of buttons)b.setAttribute('aria-pressed',String(b===button));
  noteScreen(button);showNoteAction(button);
 }
 const action=key=>current().querySelector('button[aria-keyshortcuts="'+key+'"]');
 function swap(){
  const key=stage.querySelector('button[aria-pressed=true][aria-keyshortcuts]')?.getAttribute('aria-keyshortcuts');
  show(current());
  press((current()===featured&&!key?null:action(key||'4'))||current().querySelector('button'));
 }
 function cycle(step){
  const count=chooser.options.length;
  chooser.selectedIndex=(chooser.selectedIndex+count+step)%count;
  swap();
 }
 // Vertical input stays inside a row, whether the current actions are
 // live rehearsals or films. A held D-pad cannot skip the first frame.
 function through(step,focus=false){
  const list=[...current().querySelectorAll('button')];
  const old=list.findIndex(b=>b.getAttribute('aria-pressed')==='true');
  const next=list[(Math.max(0,old)+step+list.length)%list.length];
  if(next){
   press(next);
   if(focus)next.focus({preventScroll:true});
   stage.scrollIntoView({block:'nearest'});
  }
 }
 for(const b of buttons)b.onclick=()=>press(b);
 chooser.value='';
 chooser.onchange=swap;
 byId('castPrev').onclick=()=>cycle(-1);
 byId('castNext').onclick=()=>cycle(1);
 function active(){
  return !stage.closest('[hidden]')&&!document.hidden&&!document.querySelector('dialog[open]');
 }
 document.addEventListener('keydown',evt=>{
  if(evt.repeat||evt.ctrlKey||evt.altKey||evt.metaKey||evt.isComposing||!active())return;
  if(evt.key==='['||evt.key===']'){
   evt.stopImmediatePropagation();evt.preventDefault();through(evt.key===']'?1:-1,true);return;
  }
  if(evt.target===chooser&&evt.key.length===1&&!/^[3456vrk]$/i.test(evt.key)){
   evt.stopImmediatePropagation();return;
  }
  if(!/^[3456]$/.test(evt.key))return;
  const b=action(evt.key);
  if(!b)return;
  evt.stopImmediatePropagation();evt.preventDefault();
  b.click();b.focus({preventScroll:true});stage.scrollIntoView({block:'nearest'});
 },true);

 // Only read a standard controller while this visible player has focus.
 // Reconnecting or returning from the gallery requires a neutral sample.
 let id='',before=null,armed=false,request=0,pending=null;
 const controls=[0,1,2,3,4,5,6,9,12,13,14,15];
 function disarm(){before=null;pending=null;armed=false;id='';padBar.hidden=true}
 function schedule(){if(!request)request=requestAnimationFrame(poll)}
 function poll(){
  request=0;
  let pads;
  try{pads=Array.from(navigator.getGamepads?.()||[])}catch{disarm();return}
  const pad=pads.find(g=>g&&g.connected!==false&&g.mapping==='standard'&&g.buttons?.length>=16);
  if(!pad){disarm();return}
  schedule();
  const r=stage.getBoundingClientRect();
  if(!active()||!document.hasFocus()||r.bottom<=0||r.top>=innerHeight){disarm();return}
  const source=String(pad.index)+'-'+pad.id;
  if(id!==source){disarm();id=source}
  padBar.hidden=false;
  const keys=Array.from(pad.buttons,b=>!!b.pressed||b.value>.55);
  const tap=n=>keys[n]&&!before[n];
  if(!armed){armed=!controls.some(n=>keys[n]);before=keys;return}
  if(keys[3]){
   pending=null;
   const chord=[6,4,2,5].filter(n=>keys[n]);
   if(chord.length===1&&(tap(3)||tap(chord[0]))){
    const key={6:3,4:4,2:5,5:6}[chord[0]];
    action(key)?.click();
   }
  }else if(!before[3]){
   // Wait for release on shared buttons. Starting a chord on X or a
   // shoulder cannot alter the previous film, even for a single frame.
   const directions=[12,13,14,15].filter(n=>keys[n]);
   const other=tap(0)||tap(1)||tap(9)||directions.length>0;
   const down=[2,4,5].filter(n=>keys[n]);
   if(other||down.length>1)pending=null;
   if(directions.length===1&&(tap(14)||tap(15)))cycle(tap(14)?-1:1);
   else if(directions.length===1&&(tap(12)||tap(13)))through(tap(12)?-1:1);
   else if(tap(9))byId('clipRate').click();
   else if(tap(0)){
    if(media.paused)media.play().catch(()=>{});else media.pause();
   }else if(tap(1)&&chooser.value!==''){chooser.value='';swap()}
   else if(!other&&down.length===1&&tap(down[0]))pending=down[0];
   else if(!other&&pending!==null&&!keys[pending]){
    const solo=pending;pending=null;
    if(solo===5)byId('focus').click();
    else if(solo===4)byId('again').click();
    else if(media.paused)media.play().catch(()=>{});else media.pause();
   }
  }
  before=keys;
 }
 window.addEventListener('gamepadconnected',schedule);
 window.addEventListener('gamepaddisconnected',disarm);
 window.addEventListener('blur',disarm);
 document.addEventListener('visibilitychange',disarm);
 schedule();
})();

