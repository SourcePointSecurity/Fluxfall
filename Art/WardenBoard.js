'use strict';
const $=id=>document.getElementById(id),read=id=>JSON.parse($(id).textContent);
const lib=read('atlas'),films=read('wardenFilms'),pictures=read('thumbs');
const vid=$('vid'),art=$('art'),help=$('help'),quiet=matchMedia('(prefers-reduced-motion:reduce)');
const names=['Steady fire','Critical hit','Reposition','Last-second dodge','Flank','Rush','Cadence','Retreat','Settle','Return'];
const hues=['#ff956f','#79caff','#59e7cb','#ffc964','#d99dff','#95ddfd'];
const padded=n=>String(n).padStart(2,'0'),clamp=(x,a,b)=>Math.max(a,Math.min(b,x)),wrap=(x,n)=>(x%n+n)%n;
const buttons=id=>Array.from($(id).children);
function select(id,which){buttons(id).forEach((e,n)=>e.setAttribute('aria-pressed',String(n===which)))}
function make(text,parent,callback){
  const a=document.createElement('button');a.textContent=text;a.onclick=callback;$(parent).append(a);return a;
}
const all=lib.families,ids=all.map((_,i)=>i),keys=new Set();
const reply=Object.freeze(lib.reply),metres=cm=>(cm/100).toFixed(2)+' m';
$('escapeRing').setAttribute('r',reply.away);
let f=0,v=1,p=0,step=0,filter=0,available=ids,showArt=false,rate=1,wantRun=!quiet.matches;
let player=null,round=null,after=null,physical=false,pointerHeld=false,stick=[0,0],drag=null,rt=false;
let prevPad=null,armed=false,stickNeutral=true;
const face=()=>lib.forms[all[f].faces[v]],profile=()=>face()?.phase[p];
const label=(i,j)=>j?lib.forms[all[i].faces[j]].name:all[i].name;
// Old links and capture numbers 0..53 remain permanent. Fourth forms occupy
// a separate block in ascending family order.
const ticket=(family,form)=>form===3?54+family:3*family+form;
const address=n=>n>=54?[n-54,3]:[Math.floor(n/3),n%3];
const activeFilm=()=>films[ticket(f,v)],poster=()=>v?films[72+all[f].faces[v]]:null;
const index=()=>profile().turns[step];
function hits(shape,x,y){
  for(const [a,b,c,d,r] of shape.strokes){
    const u=c-a,w=d-b,length=u*u+w*w;
    const t=length?clamp(((x-a)*u+(y-b)*w)/length,0,1):0;
    if((x-a-u*t)**2+(y-b-w*t)**2<=r*r)return true;
  }
  return false;
}
function sweep(progress){
  if(v!==3||progress<=0)return [0,1];
  const u=Math.min(1,progress/.6),t=u*u*(3-2*u),crest=Math.sin(t*Math.PI),sign=index()%2?1:-1;
  switch(face().answer){
    case 4:return [sign*(27+9*p)*t,1-.12*crest];
    case 5:return [sign*16*crest,1+.35*crest-.19*t];
    case 6:return [sign*((94+14*p)*t-35*crest),1-.11*t];
    case 7:return [sign*8*t,1-.24*crest+.12*t];
    case 8:return [sign*(t<.5?0:44*(2*t-1)),1-.08*t];
    default:return [sign*(-68*t+42*crest),1+.23*crest-.09*t];
  }
}
function mappedHit(shape,x,y,turn){
  const [angle,scale]=turn,c=Math.cos(angle*Math.PI/180),s=Math.sin(angle*Math.PI/180);
  return hits(shape,(x*c+y*s)/scale,(y*c-x*s)/scale);
}
function spin(turn){
  $('zones').setAttribute('transform','rotate('+turn[0]+') scale('+turn[1]+')');
}
let coaching=false;
function coach(){
  $('coach').hidden=v!==3;
  $('coach').textContent=coaching?'Hide route':'Show route';
  $('coach').setAttribute('aria-pressed',String(coaching));
  const guide=$('route');
  guide.replaceChildren();
  if(v!==3||!coaching)return;
  const [x,y]=profile().motion[step].target,[angle,scale]=sweep(1);
  const marker=face().answer===6?
    '<text x="0" y="-723" text-anchor="middle" font-size="117" fill="white">FIRE IN BOTH HALVES</text>':
    '<line x1="0" y1="0" x2="'+y+'" y2="'+(-x)+'" stroke="#fff" stroke-width="16" stroke-dasharray="23 22"/>'+
    '<circle cx="'+y+'" cy="'+(-x)+'" r="75" stroke="#fff" stroke-width="16" fill="none"/>';
  guide.innerHTML='<g opacity=".21" color="#fff" transform="rotate('+angle+') scale('+scale+')">'+strokes(index())+'</g>'+
    marker+'<text x="0" y="1140" fill="white" text-anchor="middle" font-size="91" letter-spacing="8">WARDEN</text>';
}
function toggleCoach(){if(v===3){coaching=!coaching;coach()}}
$('coach').onclick=()=>{$('coach').blur();toggleCoach()};
function strokes(i){
  return lib.shapes[i].strokes.map(([a,b,c,d,r])=>a===c&&b===d?
    '<circle cx="'+b+'" cy="'+(-a)+'" r="'+r+'" fill="currentColor"/>':
    '<line x1="'+b+'" y1="'+(-a)+'" x2="'+d+'" y2="'+(-c)+'" stroke="currentColor" stroke-width="'+(2*r)+'" stroke-linecap="round"/>').join('');
}
function route(){return '#fight/'+ticket(f,v)+'/'+p}
function setHash(){
  if(location.hash!==route()){
    try{history.replaceState(null,'',route())}catch{location.hash=route()}
  }
}
function openRoute(){
  const m=location.hash.match(/^#fight\/(\d{1,2})(?:\/([0-2]))?$/);
  if(!m||Number(m[1])>71){pick(0,1,0);return}
  $('q').value='';filter=0;available=ids;select('groups',filter);
  pick(...address(Number(m[1])),Number(m[2]||0));
}
function fillRoster(){
  const board=$('roster'),offset=[board.scrollLeft,board.scrollTop];board.replaceChildren();
  for(const i of available){
    const a=make('','roster',()=>pick(i,match(i),0));
    a.dataset.family=i;a.setAttribute('aria-pressed',String(i===f));
    const thumb=document.createElement('img');thumb.alt='';if(pictures[i])thumb.src=pictures[i];
    const cap=document.createElement('span'),title=document.createElement('strong'),sub=document.createElement('small');
    title.textContent=all[i].name;
    sub.textContent=$('q').value.trim()?label(i,match(i)):(i<15?'Field':'Summit')+'  /  '+padded(i+1);
    cap.append(title,sub);a.append(thumb,cap);
  }
  board.scrollLeft=offset[0];board.scrollTop=offset[1];
  const now=board.querySelector('[aria-pressed=true]');
  if(now){
    if(board.scrollHeight>board.clientHeight+2){
      const y=now.offsetTop-board.offsetTop;
      if(y<board.scrollTop||y+now.offsetHeight>board.scrollTop+board.clientHeight)board.scrollTop=y-84;
    }else{
      const x=now.getBoundingClientRect().x-board.getBoundingClientRect().x;
      if(x<0||x+now.offsetWidth>board.clientWidth)board.scrollLeft+=x-12;
    }
  }
  $('empty').hidden=available.length>0;$('total').textContent=available.length+' / 18';
}
function match(i){
  const term=$('q').value.trim().toLowerCase();
  if(!term)return v;
  for(let j=0;j<4;j++)if(label(i,j).toLowerCase().includes(term))return j;
  for(let j=1;j<4;j++){
    const d=lib.forms[all[i].faces[j]];
    if([lib.elements[d.kind],names[d.answer],...d.moves.map(k=>lib.labels[k])].join(' ').toLowerCase().includes(term))return j;
  }
  return -1;
}
function find(){
  stop();
  select('groups',filter);
  available=ids.filter(i=>(filter===0||(filter===1)===(i<15))&&match(i)>=0);
  if(!available.length){fillRoster();return}
  const dest=available.includes(f)?f:available[0];pick(dest,match(dest),0);
}
function turn(d){
  if(!available.length)return;
  const i=available[wrap(available.indexOf(f)+d,available.length)];
  pick(i,match(i),0);
}
function jump(d){
  const n=wrap(4*f+v+d,72);
  $('q').value='';filter=0;select('groups',0);available=ids;pick(Math.floor(n/4),n%4,0);
}
function stats(pairs){
  const box=$('ledger');box.replaceChildren();
  for(const [value,key] of pairs){
    const cell=document.createElement('div'),n=document.createElement('strong'),desc=document.createElement('small');
    n.textContent=value;desc.textContent=key;cell.append(n,desc);box.append(cell);
  }
}
function pick(i,j,phase){
  if(i<0||i>17||j<0||j>3)return;
  stop();f=i;v=j;p=v?phase:0;step=0;showArt=false;
  setHash();fillRoster();
  const rec=face(),host=all[f],peak=f>=15;
  document.documentElement.style.setProperty('--accent',rec?hues[rec.kind]:'#6aebd3');
  $('category').textContent=(peak?'Summit':'Field')+'   /   '+padded(f*4+v+1)+' of 72   /   '+(rec?lib.elements[rec.kind]:'Original');
  $('title').textContent=label(f,v);
  $('forms').replaceChildren();
  for(let n=0;n<4;n++){
    const b=make(label(f,n),'forms',()=>pick(f,n,0));
    const t=document.createElement('span');t.className='mono';t.textContent=n===0?'Base':'0'+n;b.append(t);
  }
  select('forms',v);
  const lead=rec?['Keep hitting during the warning','Hit a weak point','Move '+metres(reply.away)+' from the mark','Dodge late or take cover',
    'Cross the attack axis','Close the gap','Hit in both halves','Back away from the Warden','Stop in a safe pocket','Leave the mark and return'][rec.answer]:'Read the original attack';
  $('advice').textContent=lead;
  // The alternate form adds its own warning to the underlying boss moves.
  const late=rec?.answer===3,lens=host.host===5;
  $('lateCue').hidden=!late;
  $('lensCue').hidden=!lens;
  $('fieldCues').hidden=!(late||lens);
  $('why').textContent=rec?lib.risks[rec.kind]+' '+(v===3?'The attack locks for the last 40% of its warning. Show route previews the final shape and a counter target.':host.tip):host.tip;
  $('fine').textContent=rec?'Earn the medal with one counter or two clean escapes before victory. The first clear and the medal each pay once. Practice gives no alloy.':'Try any alternate form to learn its patterns. A medal earned in a live campaign stays on your profile.';
  if(rec)stats([['+'+rec.clear,'First clear'],['+'+rec.medal,'Medal'],['+'+(rec.clear+rec.medal),'Total alloy']]);
  else stats([['4','Forms'],[peak?'3':'1','Threat '+(peak?'ranks':'rank')],['72','Practice fights']]);
  loadMedia();loadMap();
}
const frame=()=>clamp(Math.floor((vid.currentTime+.00005)*16),0,47);
function sync(){
  $('time').textContent=padded(frame()+1)+' / 48';$('seek').value=String(frame());
  $('player').textContent=vid.paused?'Play':'Pause';
}
function startVideo(){if(!showArt&&activeFilm()&&!document.hidden){const job=vid.play();if(job)job.catch(()=>sync())}}
function loadMedia(){
  vid.pause();$('still').hidden=true;vid.hidden=false;$('caption').textContent='Unreal capture';
  $('picture').textContent=v===3?'View still':'View model';$('picture').hidden=!poster();
  $('missing').hidden=!!activeFilm();
  for(const el of $('media').querySelectorAll('.track button,input'))el.disabled=!activeFilm();
  if(!activeFilm()){vid.removeAttribute('src');vid.load();return}
  vid.src=base+activeFilm()[0];vid.playbackRate=rate;sync();if(wantRun)startVideo();
}
function showModel(){
  if(!poster())return;
  showArt=!showArt;vid.hidden=showArt;$('still').hidden=!showArt;
  $('picture').textContent=showArt?'Watch fight':v===3?'View still':'View model';
  $('caption').textContent=showArt?(v===3?'Unreal still':'Blender model'):'Unreal capture';
  for(const el of $('media').querySelectorAll('.track button,input'))el.disabled=showArt&&el.id!=='zoom';
  if(showArt){vid.pause();$('still').src=base+poster()[0];$('still').alt=label(f,v)+(v===3?' attack still':' armor study');}
  else if(wantRun)startVideo();
}
function pauseAt(t){
  if(showArt)showModel();
  if(!activeFilm())return;wantRun=false;vid.pause();vid.currentTime=(clamp(t,0,47)+.1)/16;sync();
}
function toggle(){
  if(showArt){zoom();return}
  if(vid.paused){wantRun=true;startVideo()}else{wantRun=false;vid.pause()}
}
function zoom(){
  if(document.fullscreenElement){document.exitFullscreen().catch(()=>{});return}
  if(showArt&&poster()){$('large').src=base+poster()[0];$('imageTitle').textContent=label(f,v);art.showModal()}
  else if($('media').requestFullscreen)$('media').requestFullscreen().catch(()=>{});
  else if(vid.webkitEnterFullscreen)vid.webkitEnterFullscreen();
}
function inspect(){if(activeFilm())pauseAt(activeFilm()[3]+1)}
for(const event of ['timeupdate','seeking','play','pause','loadeddata','seeked'])vid.addEventListener(event,sync);
vid.addEventListener('loadedmetadata',()=>{if(!wantRun&&activeFilm())pauseAt(activeFilm()[3]+1)});
vid.addEventListener('error',()=>{$('missing').hidden=false});
$('player').onclick=$('surface').onclick=toggle;$('picture').onclick=showModel;$('zoom').onclick=zoom;
$('seek').oninput=()=>pauseAt(Number($('seek').value));
$('back').onclick=()=>pauseAt(frame()-1);$('ahead').onclick=()=>pauseAt(frame()+1);
$('speed').onclick=()=>{rate=rate===1?.5:rate===.5?.25:1;vid.playbackRate=rate;$('speed').textContent=rate+'×'};
$('cue').onclick=inspect;$('prev').onclick=()=>jump(-1);$('next').onclick=()=>jump(1);
$('q').oninput=find;buttons('groups').forEach((b,i)=>b.onclick=()=>{filter=i;find()});
$('shut').onclick=()=>art.close();$('close').onclick=()=>help.close();
$('controls').onclick=()=>{stop();clearInput();help.showModal()};

function loadMap(){
  const isBase=!v;
  for(const key of ['levels','map','timeline','call'])$(key).toggleAttribute('hidden',isBase);
  document.querySelector('.bar').hidden=isBase;
  $('family').textContent=isBase?'Core fight':'Phase '+(p+1)+' / 3';
  $('drillHeading').textContent=isBase?'Choose a drill':'Attack drill';
  $('begin').textContent=isBase?'Train against '+label(f,1):'Start drill';
  $('verdict').textContent='';$('answer').hidden=true;
  if(isBase){
    $('coach').hidden=true;
    $('counter').textContent=all[f].name;
    $('tip').textContent='Watch the original opponent, then try the other three forms to see where their extra attacks will land.';
    $('drill').style.minHeight='0';return;
  }
  $('drill').style.minHeight='';select('levels',p);
  const choices=profile().turns,bar=$('timeline');bar.replaceChildren();
  choices.forEach((n,k)=>{
    const btn=make('','timeline',()=>{stop();step=k;showStep()});
    btn.title=(k+1)+' • '+lib.labels[Math.floor(n/6)];btn.setAttribute('aria-label',btn.title);
    btn.innerHTML='<svg viewBox="-1210 -1210 2420 2420" aria-hidden="true">'+strokes(n)+'</svg>';
  });
  const c=face().answer;
  $('counter').textContent=names[c]+' counter';
  $('tip').textContent=[
    'Hold Space or RT to deal '+(profile().cost*100).toFixed(2)+'% of max health. Drill shots assume 3.2% per second.',
    'Press Space or RT for a simulated critical hit during the warning.',
    'Move the white dot beyond the inner ring. Use WASD, the left stick or drag on the map.',
    'Tap Space, RT or Dodge when the cue changes to Dodge now. The window opens with less than '+reply.late.toFixed(2)+' s left.',
    'Move '+metres(reply.side)+' left or right. Keep moving across the starting line of fire.',
    'Move '+metres(reply.forward)+' toward the Warden at the bottom of the map. Press S or pull the left stick down.',
    'Hit once before halfway, release, then hit again after halfway. Use Space, RT or the fire button.',
    'Move '+metres(reply.back)+' away from the Warden. Press W or push the left stick up.',
    'Leave the mark by at least '+metres(reply.beyond)+'. Stand outside the colored area for '+reply.hold.toFixed(2)+' s.',
    'Move '+metres(reply.turn)+' away. Double back within '+metres(reply.home)+' of the center before impact.'
  ][c]+' Or move clear of the colored area.';
  $('answer').textContent=['Hold to fire','Critical hit','','Dodge','','','Fire a shot'][c]||'';
  showStep();
}
function showStep(){
  if(!v)return;
  const n=index();select('timeline',step);
  $('attack').textContent=lib.labels[Math.floor(n/6)];
  $('zones').innerHTML=strokes(n);
  spin([0,1]);coach();
  $('zones').style.opacity=.84;
  $('countdown').textContent=profile().tell.toFixed(2)+' s';
  $('life').style.transform='scaleX(1)';
  $('trace').innerHTML='';
  point(0,0);
}
function point(x,y){
  $('traveller').setAttribute('cx',Math.round(y));
  $('traveller').setAttribute('cy',Math.round(-x));
}
function clearInput(){
  keys.clear();stick=[0,0];physical=pointerHeld=rt=false;drag=null;
  armed=false;stickNeutral=false;
}
// Match the locked axes and rounded-up tenths in Highcourt::LiveReply.
// This drill uses RT / Space for the currently selected shot or dodge.
const tenths=value=>(Math.ceil(Math.max(0,value)*10-.000001)/10).toFixed(1);
const inDodgeWindow=a=>a.evade>Math.max(0,a.remaining-reply.late);
function announce(action,value='',tone=''){
  const line=$('liveAction'),amount=$('liveValue'),box=$('liveReply');
  if(line.textContent!==action){
    line.textContent=action;
    $('answer').classList.toggle('pending',action.startsWith('WAIT FOR'));
  }
  if(amount.textContent!==value)amount.textContent=value;
  if(box.dataset.tone!==tone)box.dataset.tone=tone;
}
function guidePractice(inside=false){
  const a=player,r=Math.hypot(a.x,a.y);
  const move=(name,cm)=>cm<=0?announce('HOLD POSITION'):announce(name,tenths(cm/100)+' m');
  switch(face().answer){
    case 0:return announce('KEEP FIRING',clamp(Math.floor(100*a.spent/profile().cost),0,99)+'%');
    case 1:return announce('LAND A CRITICAL HIT');
    case 2:return move('MOVE OUT',reply.away-r);
    case 3:
      if(inDodgeWindow(a))return announce('DODGE ACTIVE','','ready');
      if(a.dodged)return announce('MOVE CLEAR','','warn');
      if(a.remaining<reply.late)return announce('DODGE NOW','RT / SPACE','ready');
      return announce('WAIT FOR RT / SPACE');
    case 4:return move('STRAFE',reply.side-Math.abs(a.y));
    case 5:return move('CLOSE IN',reply.forward+a.x);
    case 6:
      if(a.remaining>profile().tell*.5)return a.primed?announce('WAIT FOR HALF'):announce('HIT ONCE NOW','','ready');
      return a.primed?announce('HIT AGAIN NOW','','ready'):announce('MOVE CLEAR','','warn');
    case 7:return move('BACK AWAY',reply.back-a.x);
    case 8:
      if(inside)return announce('LEAVE THE MARK');
      if(r<reply.beyond)return move('MOVE OUT',reply.beyond-r);
      return announce('STAND STILL',tenths(reply.hold-a.held)+' s');
    case 9:return a.primed?move('RETURN',r-reply.home):move('MOVE OUT',reply.turn-r);
  }
}
function practiceMode(live){
  const action=live&&[0,1,3,6].includes(face().answer);
  $('drill').closest('.stage').classList.toggle('practicing',live);
  $('liveReply').hidden=!live;$('answer').hidden=!action;$('answer').disabled=false;
  $('practiceKeys').classList.toggle('action',action);
  $('begin').textContent=live?'Stop drill':'Start drill';
  if(!live)announce('');
}
function stop(){
  if(!round)return;
  round=null;after=null;player=null;clearInput();practiceMode(false);$('verdict').textContent='';
  showStep();if(wantRun)startVideo();
}
function prime(){
  showStep();
  player={x:0,y:0,spent:0,held:0,primed:false,remaining:profile().tell,evade:0,dodged:false};
  $('answer').disabled=false;
  const hint=['Hold RT or Space','Tap RT or Space','Move in any direction','One dodge','Move left or right',
    'Move down','Release between shots','Move up','Stop outside the shape','Turn back on Return'][face().answer];
  $('verdict').textContent='Attack '+(round.turn+1)+' of 6 · '+hint;
  guidePractice(true);
  drag=null;physical=pointerHeld=rt=false;
}
function begin(){
  if(!v){pick(f,1,0);return}
  if(round){stop();return}
  vid.pause();clearInput();
  round={turn:0,medals:0,avoided:0,hit:0};practiceMode(true);prime();after=null;
  $('actionLane').scrollIntoView({block:'nearest',inline:'nearest'});
}
function counter(){
  if(!round||after!==null||!player)return;
  if(face().answer===1)finish('counter');
  else if(face().answer===6){
    if(player.remaining>profile().tell*.5){
      player.primed=true;guidePractice();
    }else if(player.primed)finish('counter');
    else $('verdict').textContent='First half missed. Move clear.';
  }
  else if(face().answer===3&&!player.dodged){
    // A standard evade lasts .27 s. Its cooldown outlasts this attack.
    player.evade=.27;player.dodged=true;$('answer').disabled=true;
    if(player.remaining<reply.late)finish('counter');
    else{
      guidePractice();
      if(!inDodgeWindow(player))$('verdict').textContent='Early dodge. Move clear.';
    }
  }
}
function finish(how){
  if(!round||after!==null)return;
  const won=how==='counter',miss=how==='escape';
  if(won)round.medals++;
  else if(miss)round.avoided++;
  else round.hit++;
  $('trace').innerHTML='<line x1="0" y1="0" x2="'+player.y+'" y2="'+(-player.x)+'" stroke="white" stroke-width="15" stroke-dasharray="26 21"/>';
  $('zones').style.opacity=won?.32:.99;
  const text=won?'Break! '+profile().opening.toFixed(2)+' s to fire.':miss?'Clean escape.':'In the danger zone.';
  $('verdict').textContent=text;
  announce(won?'COUNTER':miss?'CLEAN ESCAPE':'HIT',(round.turn+1)+' / 6',won||miss?'ready':'warn');
  $('answer').disabled=true;
  if(++round.turn===6){
    const score=round;
    stop();$('begin').textContent='Try again';
    $('verdict').textContent=score.medals+' counters, '+score.avoided+' escapes, '+score.hit+' hits. '+
      (score.medals||score.avoided>=2?'Medal condition met in practice.':'Get a counter or two escapes for a medal.');
    $('verdict').scrollIntoView({block:'nearest',inline:'nearest'});
  }else after=1.2;
}
function advance(dt){
  if(!round)return;
  if(after!==null){after-=dt;if(after<=0){after=null;step=(step+1)%6;prime()}return}
  const a=player,k=face().answer,oldX=a.x,oldY=a.y;
  dt=Math.min(dt,a.remaining);
  if(dt<=0)return;
  const covered=k===3&&inDodgeWindow(a);
  a.remaining-=dt;a.evade=Math.max(0,a.evade-dt);
  let x=Number(keys.has('w')||keys.has('arrowup'))-Number(keys.has('s')||keys.has('arrowdown'))-stick[1];
  let y=Number(keys.has('d')||keys.has('arrowright'))-Number(keys.has('a')||keys.has('arrowleft'))+stick[0];
  let speed=660*dt;
  if(drag){x=drag[0]-a.x;y=drag[1]-a.y;speed=Math.min(speed,Math.hypot(x,y))}
  const ahead=speed/Math.max(1,Math.hypot(x,y));
  a.x=clamp(a.x+x*ahead,-1130,1130);a.y=clamp(a.y+y*ahead,-1130,1130);
  point(a.x,a.y);
  const ratio=a.remaining/profile().tell;
  const transform=sweep(1-ratio);
  if(v===3)spin(transform);
  $('countdown').textContent=a.remaining.toFixed(2)+' s';
  $('life').style.transform='scaleX('+ratio+')';
  $('zones').style.opacity=quiet.matches?.86:.5+.5*(1-ratio);
  if(k===0&&(physical||pointerHeld||rt)){
    a.spent+=.032*dt;
    if(a.spent>=profile().cost){finish('counter');return}
  }
  const travel=Math.hypot(a.x,a.y),danger=mappedHit(lib.shapes[index()],a.x,a.y,transform);
  if(k===6&&!a.primed&&ratio<=.5)$('answer').disabled=true;
  if(k===2&&travel>=reply.away||k===3&&covered&&a.remaining<reply.late||k===4&&Math.abs(a.y)>=reply.side||
     k===5&&a.x<=-reply.forward||k===7&&a.x>=reply.back){
    finish('counter');return;
  }
  if(k===8){
    const pace=Math.hypot(a.x-oldX,a.y-oldY)/dt;
    a.held=!danger&&travel>=reply.beyond&&pace<119?a.held+dt:0;
    if(a.held>=reply.hold){finish('counter');return}
  }
  if(k===9){
    if(travel>=reply.turn)a.primed=true;
    else if(a.primed&&travel<=reply.home){finish('counter');return}
  }
  if(a.remaining<=0)finish(danger?'hit':'escape');
  else guidePractice(danger);
}
function aim(e){
  if(!round||after!==null)return;
  const pt=new DOMPoint(e.clientX,e.clientY).matrixTransform($('map').getScreenCTM().inverse());
  drag=[-pt.y,pt.x];
}
$('map').onpointerdown=e=>{if(round){$('map').setPointerCapture(e.pointerId);aim(e)}};
$('map').onpointermove=e=>{if($('map').hasPointerCapture(e.pointerId))aim(e)};
$('map').onpointercancel=()=>{drag=null};
$('answer').onpointerdown=e=>{e.preventDefault();$('answer').setPointerCapture(e.pointerId);pointerHeld=true;counter()};
for(const event of ['pointerup','lostpointercapture','pointercancel'])$('answer').addEventListener(event,()=>{pointerHeld=false});
$('answer').onclick=e=>{if(e.detail===0)counter()};
$('begin').onclick=()=>{$('begin').blur();begin()};
function phase(n){if(!v)pick(f,1,n);else{stop();p=n;step=0;loadMap();setHash()}}
buttons('levels').forEach((b,i)=>b.onclick=()=>phase(i));
const busy=()=>art.open||help.open;
function leave(){
  if(art.open){art.close();return}
  if(help.open){help.close();return}
  if(document.fullscreenElement){document.exitFullscreen().catch(()=>{});return}
  if(round)stop();else if(showArt)showModel();
}
window.addEventListener('keydown',e=>{
  if(busy()||e.altKey||e.ctrlKey||e.metaKey||e.target===$('q'))return;
  const k=e.key.toLowerCase();
  if(k==='r'&&v===3&&!e.repeat){e.preventDefault();toggleCoach();return}
  if(!round&&e.target===$('seek')&&k.startsWith('arrow'))return;
  if(!round&&e.target instanceof HTMLButtonElement&&(k===' '||k==='enter'))return;
  if(k==='escape'){leave();return}
  if(round){
    if(['w','a','s','d','arrowup','arrowdown','arrowleft','arrowright'].includes(k)){e.preventDefault();keys.add(k);drag=null}
    if(k===' '){e.preventDefault();if(!e.repeat){physical=true;counter()}}
    return;
  }
  if(e.repeat&&k!=='.'&&k!==',')return;
  const actions={
   arrowup:()=>turn(-1),arrowdown:()=>turn(1),arrowleft:()=>pick(f,wrap(v-1,4),0),arrowright:()=>pick(f,(v+1)%4,0),
   q:()=>phase(wrap(p-1,3)),e:()=>phase((p+1)%3),enter:begin,' ':toggle,p:showModel,v:inspect,',':()=>pauseAt(frame()-1),'.':()=>pauseAt(frame()+1)
  };
  if(Object.hasOwn(actions,k)){e.preventDefault();actions[k]()}
});
window.addEventListener('keyup',e=>{const k=e.key.toLowerCase();keys.delete(k);if(k===' ')physical=false});
function pad(){
  if(document.hidden||typeof navigator.getGamepads!=='function')return;
  const pad=Array.from(navigator.getGamepads()).find(a=>a&&a.connected&&a.mapping==='standard');
  if(!pad){if(prevPad){clearInput();stop();prevPad=null;$('status').textContent='Controller disconnected'}return}
  const down=Array.from(pad.buttons,b=>b.pressed||b.value>.58),id=pad.index+' '+pad.id;
  const axes=pad.axes||[],a=[axes[0]||0,axes[1]||0];
  if(prevPad?.id!==id){clearInput();prevPad={id,down};$('status').textContent='Controller connected'}
  const tick=slot=>down[slot]&&!prevPad.down[slot];
  if(!armed){armed=!down.some(Boolean)&&Math.max(...a.map(Math.abs))<.32}
  else if(tick(1))leave();
  else if(!busy()){
    if(tick(8))toggleCoach();
    if(round){
      stick=a.map(t=>Math.abs(t)<.19?0:t);if(stick.some(t=>t))drag=null;
      rt=!!down[7];if(tick(7))counter();
    }else{
      const active=Math.max(...a.map(Math.abs)),vert=Math.abs(a[1])>Math.abs(a[0]);
      const lean=stickNeutral&&active>.67;
      if(active<.32)stickNeutral=true;else if(lean)stickNeutral=false;
      if(tick(12)||lean&&vert&&a[1]<0)turn(-1);
      else if(tick(13)||lean&&vert)turn(1);
      else if(tick(14)||lean&&a[0]<0)pick(f,wrap(v-1,4),0);
      else if(tick(15)||lean)pick(f,(v+1)%4,0);
      else if(tick(4))phase(wrap(p-1,3));
      else if(tick(5))phase((p+1)%3);
      else if(tick(0))begin();
      else if(tick(2))showModel();
      else if(tick(3))toggle();
      else if(tick(11))inspect();
      else if(tick(9))help.showModal();
    }
  }
  prevPad={id,down};
}
window.addEventListener('hashchange',openRoute);
function lostFocus(){stop();clearInput();vid.pause()}
window.addEventListener('blur',lostFocus);
document.addEventListener('visibilitychange',()=>{if(document.hidden)lostFocus();else if(wantRun)startVideo()});
window.addEventListener('focus',()=>{if(wantRun&&!round)startVideo()});
let last=performance.now();
function animate(t){
  const dt=clamp((t-last)*.001,0,.25);last=t;pad();
  if(round)advance(dt);
  if(!vid.paused&&String(frame())!==$('seek').value)sync();
  requestAnimationFrame(animate);
}
select('groups',0);openRoute();requestAnimationFrame(animate);
