// Class selector for the illustrated field notes. The original actions use
// recorded footage. Render the later actions with the same module and the
// same timeline as the class planner. Load at most one surface at a time.
const noteScreen=(()=>{
 const data={studio:%%STUDIO%%},roles=Array(%%CLASSES%%).fill(true);
 %%RENDERER%%
 const video=document.getElementById('take'),wrap=document.getElementById('replayStage');
 const canvas=wrap.querySelector('canvas'),seek=wrap.querySelector('input');
 const toggle=wrap.querySelector('button'),stamp=wrap.querySelector('output');
 const ctx=canvas.getContext('2d',{alpha:false});
 let seq=0,tick=0,mark=0,index=-1,time=0,slow=0,name='',current='',resume=false;
 function paint(){
  if(!live.readyState)return;
  const frame=Math.min(studio.frames-1,Math.floor(time*studio.hz+.000001));
  const w=wrap.clientWidth*devicePixelRatio>665&&(live.paused||slow<3)?1280:640;
  if(frame!==index||canvas.width!==w){
   const start=performance.now();
   try{
    const bitmap=nativeCinema.view(current,frame,w);
    if(!bitmap)throw new Error('No frame');
    if(canvas.width!==w){canvas.width=w;canvas.height=bitmap.height}
    ctx.putImageData(bitmap,0,0);
    if(!live.paused&&w===1280&&performance.now()-start>36)slow++;
   }catch{failed();return}
   index=frame;canvas.dataset.frame=frame;canvas.dataset.action=current;
  }
  seek.value=String(frame);
  seek.setAttribute('aria-valuetext','Frame '+(frame+1)+' of '+studio.frames);
  stamp.value=(frame+1)+' / '+studio.frames;
  if(typeof showCue==='function')showCue();
 }
 function failed(){
  cancelAnimationFrame(tick);live.readyState=0;live.error=true;live.paused=true;
  canvas.hidden=true;wrap.querySelector('p').hidden=false;stamp.value='Unavailable';
  toggle.disabled=seek.disabled=true;
 }
 function advance(t){
  if(media!==live||live.paused||!live.readyState)return;
  time=(time+Math.max(0,Math.min(.18,(t-mark)*.001))*live.playbackRate)%live.duration;
  mark=t;paint();
  if(!live.paused)tick=requestAnimationFrame(advance);
 }
 class CuePlayer extends EventTarget{
  constructor(){
   super();this.readyState=0;this.error=null;this.paused=true;this.seeking=false;this.playbackRate=1;
  }
  setAttribute(key,value){canvas.setAttribute(key,value)}
  get currentTime(){return time}
  get duration(){return studio.frames/studio.hz}
  get currentSrc(){return name}
  set currentTime(t){
   time=Number.isFinite(t)?Math.max(0,Math.min(this.duration-.001,t)):0;
   paint();
  }
  set src(url){
   const token=++seq;
   this.pause();time=0;index=-1;slow=0;this.error=null;this.readyState=0;
   name=url;current=url.slice('rehearsal:'.length);
   toggle.disabled=seek.disabled=true;canvas.hidden=false;stamp.value='Loading';
   wrap.querySelector('p').hidden=true;
   ctx?.clearRect(0,0,canvas.width,canvas.height);
   const load=nativeCinema.load();
   load.then(()=>{
    if(token!==seq||media!==live)return;
    this.readyState=4;toggle.disabled=seek.disabled=false;paint();
    if(!this.error)this.dispatchEvent(new Event('loadedmetadata'));
   }).catch(()=>{if(token===seq&&media===live)failed()});
  }
  pause(){
   cancelAnimationFrame(tick);this.paused=true;toggle.textContent='Play';
   if(media===this&&this.readyState)paint();
  }
  async play(){
   if(!this.paused||!this.readyState||media!==this||wrap.closest('[hidden]')||document.hidden||document.querySelector('dialog[open]'))return;
   mark=performance.now();this.paused=false;toggle.textContent='Pause';
   tick=requestAnimationFrame(advance);
  }
 }
 const live=new CuePlayer();
 seek.max=String(studio.frames-1);
 seek.oninput=()=>{const at=Number(seek.value)/studio.hz;live.pause();live.currentTime=at};
 toggle.onclick=canvas.onclick=()=>live.paused?live.play():live.pause();
 new ResizeObserver(()=>{if(media===live)paint()}).observe(wrap);
 document.addEventListener('visibilitychange',()=>{
  if(document.hidden){resume=media===live&&!live.paused;if(resume)live.pause()}
  else if(resume){resume=false;live.play()}
 });
 return function pick(button){
  const target=button.hasAttribute('data-stage')?live:video;
  if(target===media)return;
  ++seq;++generation;resume=false;media.pause();
  if(media===live)live.readyState=0;
  video.hidden=target===live;wrap.hidden=target!==live;
  media=target;
 };
})();
