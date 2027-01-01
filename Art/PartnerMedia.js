// Silent 18 fps takes recorded in Unreal. Navigation changes only the replay,
// never the focused planner, its suggested pair or its current choice of spell.
const film=(()=>{
 const panel=$('film'),view=$('filmScreen'),toggle=$('filmPlay');
 const still=matchMedia('(prefers-reduced-motion: reduce)');
 const frameCount=84,hz=18;
 let kind='pet',index=0,speed=1,frame=0,handle=0;
 const size=()=>kind==='pet'?pets.length:schools.length;
 const open=()=>panel.open;
 const answer=i=>pets[i].affinity?.choices[pets[i].name==='Mica'?1:0]??0;
 const group=k=>k==='pet'?id-1:Number($('school').value);
 function paint(){
  const current=Number.isFinite(view.currentTime)?Math.floor(view.currentTime*hz+1e-5):0;
  frame=Math.min(frameCount-1,Math.max(current,0));
  $('filmPos').value=frame;
  $('filmPos').setAttribute('aria-valuetext','Frame '+(frame+1)+' of '+frameCount);
  $('filmRead').textContent=String(frame+1).padStart(2,'0')+' / '+frameCount;
  toggle.textContent=view.paused?'Play':'Pause';
  $('filmSpeed').setAttribute('aria-pressed',String(speed!==1));
 }
 function tick(){
  handle=0;
  if(!open())return;
  paint();
  if(!view.paused)handle=requestAnimationFrame(tick);
 }
 function alertError(){
  if(!open()||!view.error)return;
  $('filmNote').textContent='Unable to load the replay. Keep the PartnerMedia folder beside Partners.html and open the extracted page in an H.264 browser.';
  $('filmNote').hidden=false;
  paint();
 }
 function play(){
  if(!open())return;
  if(view.error){alertError();return}
  view.playbackRate=speed;
  view.play().catch(error=>{
   if(!open()||error.name==='AbortError')return;
   if(view.error)alertError();else paint();
  });
 }
 function start(k='pet',i=group(k)){
  const first=!open(),run=first?!still.matches:!view.paused;
  kind=k;
  index=(i+size())%size();
  const partner=kind==='pet',subject=partner?pets[index]:pet();
  const spell=partner?answer(index):index;
  const title=partner?subject.name+' · '+subject.move:schools[spell];
  $('filmTitle').textContent=title;
  $('filmType').textContent=(partner?'Companions':'Spells')+'    '+String(index+1).padStart(2,'0')+' / '+size();
  $('filmText').textContent=partner?'Recorded with '+schools[spell]+'. Watch '+subject.name+' answer the cast and spend a full charge.':
   'Cast and follow-up. '+(suits(subject,spell)?subject.name+' can add '+subject.affinity.benefit+'.':'Try it with '+subject.name+' in the planner.');
  $('filmSwap').textContent=partner?'My spell':'My pet';
  $('filmNote').hidden=true;
  panel.style.setProperty('--accent',colors[partner?index:id-1]);
  view.setAttribute('aria-label',title+' combat replay');
  view.pause();
  view.src='PartnerMedia/'+kind+String(index).padStart(2,'0')+'.mp4';
  view.muted=true;
  view.loop=!still.matches;
  view.load();
  if(first){
   panel.showModal();
   toggle.focus({preventScroll:true});
   panel.scrollTop=0;
  }
  if(run)play();
  paint();
 }
 function seek(n){
  if(view.readyState<1)return;
  view.pause();
  // Center the timestamp in the requested frame to avoid rounding backwards.
  view.currentTime=((n+frameCount)%frameCount+.5)/hz;
  paint();
 }
 function act(key){
  if(!open())return;
  switch(key){
   case 'back':case 'film':panel.close();return;
   case 'lb':case 'rb':start(kind,index+(key==='lb'?-1:1));return;
   case 'left':case 'right':seek(frame+(key==='left'?-1:1));return;
   case 'accept':if(view.paused)play();else view.pause();return;
   case 'x':speed=speed===1?.5:1;view.playbackRate=speed;paint();return;
   case 'y':start(kind==='pet'?'spell':'pet');return;
  }
 }
 function cleanup(){
  if(open())return;
  cancelAnimationFrame(handle);handle=0;
  view.pause();
  view.removeAttribute('src');
  view.load();
  speed=1;
 }
 $('watchPet').onclick=()=>start();
 $('watchSpell').onclick=()=>start('spell');
 for(const button of panel.querySelectorAll('button[data-film]'))button.onclick=()=>act(button.dataset.film);
 $('filmPos').oninput=event=>seek(+event.target.value);
 view.onplay=()=>{if(!handle)tick()};
 view.onpause=view.onloadeddata=view.onseeked=view.onended=paint;
 view.onerror=alertError;
 view.onclick=()=>act('accept');
 panel.onclose=cleanup;
 panel.addEventListener('keydown',event=>{
  if(event.altKey||event.ctrlKey||event.metaKey)return;
  const key=event.key.toLowerCase(),command={arrowleft:'left',arrowright:'right',q:'lb',e:'rb',j:'y',k:'accept',s:'x'}[key];
  if(!command)return;
  event.preventDefault();
  if(!event.repeat||key.startsWith('arrow'))act(command);
 });
 document.addEventListener('visibilitychange',()=>{if(document.hidden&&open())view.pause()});
 return {start,act,open};
})();
