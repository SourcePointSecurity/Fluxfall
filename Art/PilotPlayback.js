// Optional local recording player. The planner and the gameplay clip never exchange save data.
if (typeof window!=='undefined' && document.getElementById('pilotMovie')){
 const panel=$('pilotMovie'),film=$('pilotVideo'),watch=$('watchPower'),list=JSON.parse($('pilotFilms').textContent);
 const reduced=matchMedia('(prefers-reduced-motion: reduce)');
 const repaint=()=>{ $('pilotPlay').textContent=film.ended?'Replay':film.paused?'Play':'Pause'; };
 let pending=0;
 function playNow(){
  const serial=pending;
  film.play().catch(()=>{if(serial===pending&&panel.open)$('pilotMessage').textContent='Press Play to start this clip.';});
 }
 function showClip(){
  const name=crew[h].name;
  $('filmTitle').textContent=crew[h].power;
  $('filmName').textContent=(h+1).toString().padStart(2,'0')+' / '+list.length+'     '+name;
  $('filmGuide').textContent=plans[h][2];
  $('pilotMessage').textContent='Original in-game capture  ·  Standard loadout';
  film.pause();film.src=list[h][3];film.setAttribute('aria-label',name+' demonstrating '+crew[h].power);
  const id=++pending;
  film.onloadedmetadata=()=>{
   if(id!==pending)return;
   film.playbackRate=+$('pilotSpeed').value;
   if(reduced.matches){film.currentTime=Math.min(1.68,film.duration*.5);repaint();}
   else playNow();
  };
  film.onerror=()=>{if(id===pending&&panel.open)$('pilotMessage').textContent='Clip unavailable. Keep CrewMedia next to Crew.html.'};
  film.load();
 }
 const switchTo=d=>{selectHero(h+d);showClip()};
 const toggle=()=>{if(film.paused){if(film.ended)film.currentTime=0;playNow();}else film.pause()};
 const step=d=>{if(!Number.isFinite(film.duration))return;film.pause();film.currentTime=Bound(film.currentTime+d/18,0,film.duration-.005)};
 watch.onclick=()=>{panel.showModal();showClip()};
 $('filmExit').onclick=()=>panel.close();
 panel.onclose=()=>{++pending;film.pause();film.removeAttribute('src');film.removeAttribute('aria-label');film.load();watch.focus({preventScroll:true});};
 $('pilotPrev').onclick=()=>switchTo(-1);$('pilotNext').onclick=()=>switchTo(1);
 $('pilotPlay').onclick=toggle;
 $('pilotSpeed').onchange=()=>film.playbackRate=+$('pilotSpeed').value;
 $('backFrame').onclick=()=>step(-1);$('forwardFrame').onclick=()=>step(1);
 for(let e of ['play','pause','ended'])film.addEventListener(e,repaint);
 panel.addEventListener('keydown',e=>{
  if(e.target.tagName==='SELECT'||e.metaKey||e.ctrlKey||e.altKey)return;
  if(e.key==='ArrowRight'||e.key==='ArrowLeft'){e.preventDefault();e.stopPropagation();step(e.key==='ArrowRight'?1:-1);}
  if(e.key==='['||e.key===']'){e.preventDefault();e.stopPropagation();switchTo(e.key==='['?-1:1);}
  if(e.code==='Space'&&e.target.tagName!=='BUTTON'){e.preventDefault();e.stopPropagation();toggle();}
 });
 // Never interpret a held button during focus changes or hot-plug as a click.
 let active='',previous=[],armed=false;
 function poll(){
  if(document.hidden||!document.hasFocus()||typeof navigator.getGamepads!=='function'){armed=false;return;}
  const pad=Array.from(navigator.getGamepads()).find(p=>p&&p.connected&&p.mapping==='standard');
  if(!pad){armed=false;active='';return;}
  const key=pad.index+'/'+pad.id;
  if(active!==key){armed=false;active=key;}
  const buttons=pad.buttons.map(b=>b.pressed);
  if(!armed){armed=!buttons.some(Boolean);previous=buttons;return;}
  const prior=previous;previous=buttons;
  const hit=n=>buttons[n]&&!prior[n];
  if(!panel.open){
   if(hit(3))watch.click();
   return;
  }
  if(hit(1))panel.close();
  else if(hit(0))toggle();
  else if(hit(4)||hit(5))switchTo(hit(5)?1:-1);
  else if(hit(14)||hit(15))step(hit(15)?1:-1);
 }
 if(navigator.getGamepads){
  const clear=()=>{armed=false;active=''};
  for(let ev of ['blur','gamepaddisconnected','gamepadconnected'])window.addEventListener(ev,clear);
  window.setInterval(poll,24);
 }
}
