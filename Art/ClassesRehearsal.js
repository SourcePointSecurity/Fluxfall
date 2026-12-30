// The new classes share Flux's deterministic, frame-numbered 3D painter.
// Keep a single instance and one fixed 8 MiB memory. No network or WASI.
const studio=data.studio;
const motionPreference=matchMedia('(prefers-reduced-motion: reduce)');
function decodeClip(key){
 const hit=/^(power|path|form|skill|echo)([0-9]{2,4})$/.exec(key);
 if(!hit)return null;
 const kind=hit[1],index=Number(hit[2]);
 if(String(index).padStart(kind==='path'||kind==='power'?2:3,'0')!==hit[2])return null;
 const stride={power:1,path:3,form:6,skill:18,echo:15}[kind];
 const who=Math.floor(index/stride);
 if(!roles[who])return null;
 return {key,who,kind,slot:index%stride,live:who>=studio.original};
}
const clipCue=key=>decodeClip(key)?.live?(studio.cue+.1)/studio.hz:window.FluxCues?.[key];

const nativeCinema=(()=>{
 const payload='%%WASM%%';
 let loading=null,renderer=null;
 function load(){
  if(!loading)loading=(async()=>{
   const raw=atob(payload),bytes=new Uint8Array(raw.length);
   for(let i=0;i<raw.length;i++)bytes[i]=raw.charCodeAt(i);
   const module=await WebAssembly.compile(bytes);
   const symbols=WebAssembly.Module.imports(module).map(x=>x.module+'.'+x.name).sort();
   if(symbols.join('|')!=='env.cosf|env.sinf')throw Error('Unexpected rehearsal dependencies');
   const instance=await WebAssembly.instantiate(module,{env:{sinf:Math.sin,cosf:Math.cos}});
   renderer=instance.exports;
  })();
  return loading;
 }
 function view(key,number,width){
  if(!renderer||!decodeClip(key)?.live||!Number.isInteger(number)||number<0||number>=studio.frames||
     (width!==640&&width!==1280))return null;
  const bytes=renderer.memory.buffer,entry=new Uint8Array(bytes,renderer.clip_key(),10);
  for(let i=0;i<key.length;i++)entry[i]=key.charCodeAt(i);
  const address=renderer.render_frame(key.length,number,width);
  if(!address)return null;
  return new ImageData(new Uint8ClampedArray(bytes,address,width*width*9/4),width,width*9/16);
 }
 return {load,view};
})();

// Mirror the small portion of the media timeline used by the existing
// transport. A seek is synchronous and independent of prior frames.
const rehearsal={
 canvas:$('rehearsal'),context:null,key:'',currentSrc:'',readyState:0,error:false,
 duration:studio.frames/studio.hz,paused:true,seeking:false,playbackRate:1,
 time:0,previous:0,frame:-1,tick:0,slow:0,
 get currentTime(){return this.time},
 set currentTime(t){
  if(!this.readyState||!Number.isFinite(t))return;
  this.time=Math.min(Math.max(t,0),this.duration-.001);
  this.paint();
  syncTimeline();
 },
 async open(key,url,stamp){
  try{
   await nativeCinema.load();
   if(player.stamp!==stamp||!sheet.open||player.key!==key)return;
   this.context??=this.canvas.getContext('2d',{alpha:false});
   this.currentSrc=url;this.key=key;
   this.readyState=4;this.error=false;this.time=0;this.frame=-1;this.slow=0;
   if(!this.paint())return;
   this.canvas.hidden=false;
   $('screen').dataset.status='loaded';$('artFallback').hidden=true;
   resetScrub();syncTimeline();
   if(!motionPreference.matches)playFilm();
  }catch{
   if(player.stamp===stamp&&sheet.open)this.failed();
  }
 },
 failed(){
  this.error=true;this.readyState=0;this.paused=true;
  cancelAnimationFrame(this.tick);this.canvas.hidden=true;
  failFilm();
 },
 paint(){
  if(!this.readyState)return false;
  const frame=Math.min(studio.frames-1,Math.floor(this.time*studio.hz+.00001));
  const large=$('screen').clientWidth*devicePixelRatio>670;
  const w=large&&(this.paused||this.slow<3)?1280:640;
  if(this.frame===frame&&this.canvas.width===w)return true;
  try{
   const start=performance.now(),image=nativeCinema.view(this.key,frame,w);
   if(!image)throw Error('Unknown class rehearsal');
   if(this.canvas.width!==w){
    this.canvas.width=w;this.canvas.height=image.height;
   }
   this.context.putImageData(image,0,0);
   if(w===1280&&!this.paused&&performance.now()-start>35)this.slow++;
   this.frame=frame;
   return true;
  }catch{this.failed();return false}
 },
 pause(){
  if(this.paused)return;
  this.paused=true;cancelAnimationFrame(this.tick);
  this.paint();syncTimeline();
 },
 play(){
  if(!this.readyState||!this.paused)return;
  this.paused=false;this.previous=performance.now();
  const advance=t=>{
   if(this.paused||!sheet.open||film!==this)return;
   const dt=Math.max(0,Math.min(.2,(t-this.previous)*.001));
   this.previous=t;
   this.time=(this.time+dt*this.playbackRate)%this.duration;
   const old=this.frame;
   if(!this.paint())return;
   if(old!==this.frame)syncTimeline();
   this.tick=requestAnimationFrame(advance);
  };
  this.tick=requestAnimationFrame(advance);syncTimeline();
 },
 close(){
  cancelAnimationFrame(this.tick);
  this.paused=true;this.time=0;this.frame=-1;this.key='';this.currentSrc='';
  this.error=false;this.readyState=0;this.canvas.hidden=true;
 }
};
new ResizeObserver(()=>{if(rehearsal.readyState&&sheet.open)rehearsal.paint()}).observe($('screen'));
motionPreference.addEventListener('change',event=>{
 if(event.matches&&sheet.open)film.pause();
});
