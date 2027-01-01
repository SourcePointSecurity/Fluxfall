'use strict'
const $=id=>document.getElementById(id)
const {contacts,figures,marks:warningArt,drills:arena}=JSON.parse($('data').textContent)
$('data').remove()
const motion=matchMedia('(prefers-reduced-motion: reduce)')
const num=n=>String(n).padStart(2,'0')
let selected=0, position=1, playing=false, speed=1, stamp=0, quiz=null, allowed=!motion.matches
const current=()=>contacts[selected]
const counts=()=>current().images.length
const cache=new Map()
const buttons=[]
const shelves=[...$('shelves').querySelectorAll('button')]
const groupOf=n=>n<5?0:n<9?1:2
const startOf=n=>[0,5,9][n]
const groups=groupOf(contacts.length-1)+1
const selectGroup=d=>pick(startOf((groupOf(selected)+d+groups)%groups))
const indexFromHash=()=>Math.max(0,contacts.findIndex(c=>c.key.toLowerCase()===location.hash.slice(1).toLowerCase()))
function text(id,s){$(id).textContent=s}
function pic(n){
 const key=selected+'/'+n
 if(!cache.has(key)){
  const img=new Image()
  img.src=current().images[n-1]
  cache.set(key,img)
 }
 return cache.get(key)
}
function show(n){
 const entry=current(),length=counts()
 position=Math.max(1,Math.min(length,Math.round(n)))
 const i=pic(position)
 $('frame').src=i.src
 $('line').value=position
 $('line').setAttribute('aria-valuetext','Frame '+position+' of '+length)
 text('counter',num(position)+' / '+length)
 const name=entry.take&&position>=entry.attack+15?'Next exchange':position>=entry.attack+5?'Recovery':position>=entry.attack?'Attack':position>=entry.wind?'Windup':
  entry.key==='Crawler'||entry.key==='Roller'?position<24?'Deploy':position<55?'Stride':'Prepare':'Approach'
 text('phase',name)
 if(playing){
  for(let k=1;k<=4;k++)pic(1+(position+k-1)%length)
  if(cache.size>14)cache.delete(cache.keys().next().value)
 }
}
function move(yes){
 playing=!!yes
 stamp=performance.now()
 text('play',playing?'Pause':'Play')
 $('scene').setAttribute('aria-label',(playing?'Pause ':'Play ')+current().name+' animation')
 $('scene').classList.toggle('paused',!playing)
}
function tick(now){
 controller()
 if($('drills').open&&drill.go)cycleDrill(now)
 if($('trainer').open&&lab.running)advanceWarning(now)
 if(playing&&!document.hidden){
  const frame=1000/(current().fps*speed)
  if(now-stamp>=frame){
   const step=Math.floor((now-stamp)/frame)
   stamp+=step*frame
   show(1+(position-1+Math.min(step,4))%counts())
  }
 }
 requestAnimationFrame(tick)
}
function pauseAt(n){
 allowed=false
 move(false)
 show(n)
}
function toggle(){
 allowed=!playing
 move(allowed)
}
function pick(n){
 selected=(n+contacts.length)%contacts.length
 const c=current()
 cache.clear()
 const group=groupOf(selected)
 const live=!!c.take
 buttons.forEach((b,i)=>{
  b.hidden=groupOf(i)!==group
  b.setAttribute('aria-current',String(i===selected));b.tabIndex=(i===selected?0:-1)
 })
 shelves.forEach((b,i)=>b.setAttribute('aria-pressed',String(i===group)))
 $('gallery').dataset.group=String(group)
 $('gallery').style.setProperty('--cards',buttons.filter(b=>!b.hidden).length)
 $('scene').classList.toggle('live',live)
 text('number',(live?'Field recording':'Studio model')+'   ·   '+num(selected+1)+' / '+contacts.length)
 if(!quiz&&location.hash.slice(1)!==c.key.toLowerCase()){
  try{history.replaceState(null,'','#'+c.key.toLowerCase())}catch{}
 }
 $('frame').alt=c.name+(live?' in combat. ':' in a studio view. ')+c.tell
 $('line').max=counts()
 $('line').parentElement.style.setProperty('--mark',(c.attack-1)/(counts()-1))
 text('contact',c.name)
 text('style',c.style)
 text('tell',c.tell)
 text('answer',c.answer)
 text('study',c.replay)
 text('pattern',c.pattern)
 text('critical',c.shots?(c.shots===2?'Two critical hits':'One critical hit')+' during the windup can interrupt this attack.':
    'Aim between the bright plates for a critical hit. Keep moving until the attack passes.')
 $('attacks').replaceChildren()
 c.forms.forEach((name,i)=>{
  const row=document.createElement('div'),label=document.createElement('span'),time=document.createElement('b')
  label.textContent=name
  time.textContent=c.duration[i]+' s'
  row.append(label,time)
  $('attacks').append(row)
 })
 move(allowed&&!quiz)
 show(quiz?c.attack-2:playing?1:c.poster)
}
shelves.forEach((b,i)=>{
 b.hidden=i>=groups
 b.onclick=()=>pick(startOf(i))
 b.onkeydown=e=>{
  if(!['ArrowLeft','ArrowRight'].includes(e.key))return
  e.preventDefault();e.stopPropagation()
  selectGroup(e.key==='ArrowLeft'?-1:1)
  shelves[groupOf(selected)].focus()
 }
})
contacts.forEach((c,i)=>{
 const b=document.createElement('button'),img=new Image(),name=document.createElement('span')
 name.textContent=c.name
 name.dataset.number=num(i+1)
 img.src=c.images[c.poster-1]
 img.alt=''
 b.setAttribute('aria-label',c.name)
 b.append(img,name)
 b.onclick=()=>pick(i)
 b.onkeydown=e=>{
  const delta={ArrowLeft:-1,ArrowUp:-1,ArrowDown:1,ArrowRight:1,Home:-selected,End:contacts.length-1-selected}[e.key]
  if(delta===undefined)return
  e.preventDefault()
  e.stopPropagation()
  pick(selected+delta)
  buttons[selected].focus()
 }
 buttons.push(b)
 $('gallery').append(b)
})
$('longglass').src=figures[0]
$('flight').src=figures[1]
$('line').oninput=e=>pauseAt(Number(e.target.value))
$('play').onclick=$('scene').onclick=toggle
$('replay').onclick=()=>{show(1);allowed=true;move(true)}
$('next').onclick=()=>pauseAt(position%counts()+1)
$('back').onclick=()=>pauseAt(position>1?position-1:counts())
$('attack').onclick=()=>pauseAt(current().attack)
$('slow').onclick=()=>{
 speed=speed===1?.5:1
 stamp=performance.now()
 $('slow').setAttribute('aria-pressed',String(speed!==1))
}
// Practice shows the committed attack, independently of replay cadence.
// The native study exports each polygon in the game's own painter order.
const warnings=[
 ['Blade','Close strike','Step back before the arm swings.'],
 ['Dart','Shot or beam','Move across the line of fire. Keep moving until the volley ends.'],
 ['Rush','Charge','Dodge to the side. A backward dodge can leave you in its path.'],
 ['Blast','Area attack','Leave the marked ground. Check for a second circle before stopping.'],
 ['Aid','Enemy support','Focus on the Mender. Interrupt the heal before its ally recovers.'],
 ['Crown','Warden attack','Read the Warden’s counter and watch the floor for a safe route.']
]
const firstShape=[1,2,3,3,2,1,3,2,3,0,1,3,1,3,1]
const lab={shape:0,stage:-1,ms:0,percent:0,start:0,running:false,resume:false}
function signalIcon(shape,step){
 const pieces=warningArt.models[shape][step].slice().sort((a,b)=>a[1]-b[1])
 return '<svg aria-hidden="true" viewBox="-500 -500 1000 1000">'+
  pieces.map(([color,,...points])=>'<polygon points="'+points.join(' ')+'" fill="'+color+'"/>').join('')+'</svg>'
}
function warningSample(shape){
 const alt=selected===7&&shape===3||selected===8&&shape===1
 const from=alt||shape===firstShape[selected]?selected:[9,0,7,6][shape]
 const source=contacts[from]
 if(source){
  const n=alt?1:0
  return [source.name+' · '+source.forms[n],Number(source.duration[n])*1000]
 }
 // Fallback labels allow a five-entry draft to exercise all six symbols.
 return [['Vanguard · Punch',320],['Needlewing · Stinger',620],['Rimehorn · Horn Rush',1030],
  ['Embermoth · Ember Trail',1180],['Mender · Squad heal',720],['Warden · Example',800]][shape]
}
function warningFrame(value){
 const p=lab.percent=Math.max(0,Math.min(100,Math.round(value)))
 const stage=warningArt.percent.filter(x=>x<=p).length-1
 if(stage!==lab.stage){
  lab.stage=stage
  $('bigMark').innerHTML=signalIcon(lab.shape,stage)
  text('markBeat',['1 bar','2 bars','3 bars'][stage])
 }
 $('markPosition').value=p
 const seconds=(p*lab.ms/100000).toFixed(2)+' / '+(lab.ms/1000).toFixed(2)+' s'
 text('markTime',seconds)
 $('markPosition').setAttribute('aria-valuetext',p+'%, '+$('markBeat').textContent+', '+seconds)
}
function warningRun(play){
 if(play){
  if(lab.percent===100)warningFrame(0)
  lab.start=performance.now()-lab.ms*4*lab.percent/100
 }
 lab.running=play
 text('runMark',play?'Pause':lab.percent===100?'Replay':'Play ¼×')
 $('runMark').setAttribute('aria-label',play?'Pause the warning':'Play the warning at quarter speed')
}
function advanceWarning(now){
 const value=Math.max(0,(now-lab.start)*100/(lab.ms*4))
 warningFrame(value>=100?100:Math.floor(value))
 if(value>=100)warningRun(false)
}
function warningSeek(percent){
 warningFrame(percent)
 warningRun(false)
}
function chooseWarning(shape,focus=false){
 const i=lab.shape=(shape+warnings.length)%warnings.length
 const [sample,ms]=warningSample(i)
 lab.ms=ms
 lab.stage=-1
 Array.from($('marks').children).forEach((b,k)=>{
  b.setAttribute('aria-pressed',String(i===k))
  b.tabIndex=i===k?0:-1
 })
 text('markName',warnings[i][1])
 text('markAction',warnings[i][2])
 text('sample',sample)
 warningSeek(0)
 if(focus)$('marks').children[i].focus({preventScroll:true})
}
function warningStep(row){
 warningSeek([0,55,86][Math.max(0,Math.min(2,lab.stage+row))])
}
function signalHelp(){
 text('markHelp',padId?'← → sign   ·   ↑ ↓ bars   ·   LB / RB step   ·   A play   ·   B close':
  '← → sign   ·   ↑ ↓ bars   ·   Drag the slider to study timing.   Esc closes.')
}
function readSignals(){
 if(quiz||$('trainer').open||$('drills').open)return
 lab.resume=playing
 move(false)
 chooseWarning(firstShape[selected])
 signalHelp()
 $('trainer').showModal()
 $('marks').children[lab.shape].focus({preventScroll:true})
 $('trainer').scrollTop=0
}
function closeSignals(){
 if(!$('trainer').open)return
 warningRun(false)
 $('trainer').close()
 move(lab.resume&&allowed&&!motion.matches)
}
warnings.forEach(([label],i)=>{
 const button=document.createElement('button')
 button.innerHTML=signalIcon(i,2)
 button.append(label)
 button.onclick=()=>chooseWarning(i)
 $('marks').append(button)
})
$('trainer').oncancel=e=>{e.preventDefault();closeSignals()}
$('readSignals').onclick=readSignals
$('leaveSignals').onclick=closeSignals
$('runMark').onclick=()=>warningRun(!lab.running)
$('markPosition').oninput=e=>warningSeek(Number(e.target.value))
document.addEventListener('keydown',e=>{
 if(e.ctrlKey||e.altKey||e.metaKey||e.defaultPrevented)return
 if($('drills').open){steerDrill(e);return}
 if(!quiz&&!$('trainer').open&&e.key.toLowerCase()==='c'){
  e.preventDefault()
  if(!e.repeat)openDrills()
  return
 }
 if(!quiz&&e.key.toLowerCase()==='g'){
  e.preventDefault()
  if(!e.repeat)$('trainer').open?closeSignals():readSignals()
  return
 }
 if($('trainer').open){
  if(e.target===$('markPosition'))return
  if(e.key==='ArrowLeft'||e.key==='ArrowRight'){
   e.preventDefault()
   chooseWarning(lab.shape+(e.key==='ArrowRight'?1:-1),true)
  }else if(e.key==='ArrowUp'||e.key==='ArrowDown'){
   e.preventDefault()
   warningStep(e.key==='ArrowDown'?1:-1)
  }
  return
 }
 if(!quiz&&['PageUp','PageDown'].includes(e.key)){
  e.preventDefault()
  const focused=e.target.closest('#gallery,#shelves')
  selectGroup(e.key==='PageUp'?-1:1)
  if(focused)buttons[selected].focus()
  return
 }
 if(e.code==='Space'&&!e.target.closest('button,a,input')){e.preventDefault();toggle()}
 if(e.key.toLowerCase()==='v')$('attack').click()
 if(e.target===$('line'))return
 if(e.key==='ArrowLeft'||e.key==='ArrowRight'){
  e.preventDefault()
  $(e.key==='ArrowLeft'?'back':'next').click()
 }
 if(e.key==='Escape'&&quiz)endQuiz()
 if(quiz&&['1','2','3'].includes(e.key))$('choices').children[Number(e.key)-1]?.click()
})
document.addEventListener('visibilitychange',()=>{
 stamp=performance.now()
 if(document.hidden)idleDrill()
 if(document.hidden&&lab.running)warningRun(false)
})
motion.addEventListener('change',e=>{
 if(e.matches){
  drill.slow=true
  $('drillRate').setAttribute('aria-pressed','true')
  if($('drills').open){idleDrill();drill.owner=false;allowed=false;return}
  if($('trainer').open){lab.resume=false;allowed=false;warningRun(false)}
  else pauseAt(current().poster)
 }
})
function shuffle(items){
 const order=items.slice()
 for(let i=order.length-1;i>0;i--){
  const j=Math.floor(Math.random()*(i+1))
  ;[order[j],order[i]]=[order[i],order[j]]
 }
 return order
}
function startQuiz(){
 $('openDrills').disabled=true
 $('readSignals').disabled=true
 quiz={order:shuffle(contacts.map((_,i)=>i)),saved:selected,step:0,wins:0,answered:false,wasPlaying:allowed}
 $('test').textContent='End test'
 $('shelves').hidden=$('gallery').hidden=$('studyCard').hidden=true
 $('quiz').hidden=$('score').hidden=false
 ask()
}
function endQuiz(){
 $('openDrills').disabled=false
 $('readSignals').disabled=false
 const old=quiz
 quiz=null
 $('test').textContent='Test yourself ↗'
 $('shelves').hidden=$('gallery').hidden=$('studyCard').hidden=false
 $('quiz').hidden=$('score').hidden=true
 allowed=old.wasPlaying
 pick(old.saved)
 $('test').focus()
}
function ask(){
 quiz.answered=false
 pick(quiz.order[quiz.step])
 const c=current()
 text('question',c.tell)
 text('score',(quiz.step+1)+' / '+contacts.length)
 text('outcome','')
 $('proceed').hidden=true
 $('choices').replaceChildren()
 const order=shuffle([0,1,2])
 order.forEach((k,i)=>{
  const b=document.createElement('button')
  b.textContent=(i+1)+'   '+c.answers[k]
  b.onclick=()=>{
   if(!quiz||quiz.answered)return
   quiz.answered=true
   const good=k===0
   if(good)quiz.wins++
   Array.from($('choices').children).forEach((button,j)=>{
    button.disabled=true
    if(!order[j])button.className='correct'
    else if(j===i)button.className='miss'
   })
   pauseAt(c.attack)
   const done=quiz.step===contacts.length-1
   text('outcome',(good?'Correct. ':'Try a different move. ')+c.answer+(done?' Score '+quiz.wins+' of '+contacts.length+'.':''))
   text('proceed',done?'Return to guide':'Next enemy')
   $('proceed').hidden=false
   $('outcome').focus()
  }
  $('choices').append(b)
 })
 $('choices').firstElementChild.focus({preventScroll:true})
 if(innerWidth<821)$('scene').scrollIntoView({block:'start'})
}
$('proceed').onclick=()=>{if(quiz&&quiz.answered){if(++quiz.step>=contacts.length)endQuiz();else ask()}}
$('test').onclick=()=>quiz?endQuiz():startQuiz()
let padId='',held=[],armed=false,choice=0,padHelp=''
function controller(){
 let pad
 try{pad=[...(navigator.getGamepads?.()||[])].find(x=>x?.connected&&x.mapping==='standard')}catch{return}
 if(!pad||document.hidden){
  if(padId){padId='';armed=false;$('gamepad').hidden=true;$('keyboard').hidden=false;signalHelp();idleDrill();drillHint()}
  return
 }
 const id=pad.index+':'+pad.id
 const now=pad.buttons.map(b=>!!b.pressed)
 if(id!==padId){held=now;padId=id;armed=false;signalHelp();idleDrill();drillHint()}
 $('gamepad').hidden=false;$('keyboard').hidden=true
 const help=quiz?'D-pad choose   ·   A answer or continue   ·   B leave test   ·   RB find attack':
    '↑ ↓ enemy · ← → step · A play · LB / RB group · X attack · Y test · View signs · Menu drills'
 if(help!==padHelp){padHelp=help;text('gamepad',help)}
 if(!armed){armed=!now.some(Boolean);held=now;return}
 const fresh=now.map((p,i)=>p&&!held[i])
 held=now
 const row=Number(fresh[13])-Number(fresh[12])
 const step=Number(fresh[15])-Number(fresh[14])
 if($('drills').open){padDrill(pad,fresh,now);return}
 if($('trainer').open){
  if(fresh[1]||fresh[8])closeSignals()
  else if(step)chooseWarning(lab.shape+step,true)
  else if(row)warningStep(row)
  else if(fresh[4]!==fresh[5])warningSeek(lab.percent+(fresh[5]?10:-10))
  else if(fresh[0])warningRun(!lab.running)
  return
 }
 if(quiz){
  if(fresh[1]||fresh[3]){endQuiz();return}
  if(fresh[5]||fresh[2]){$('attack').click();return}
  if(quiz.answered){
   if(fresh[0]){$('proceed').click();choice=0}
  }else{
   choice=(choice+row+step+3)%3
   const option=$('choices').children[choice]
   if(row||step)option.focus()
   if(fresh[0])option.click()
  }
  return
 }
 if(fresh[8]){readSignals();return}
 if(fresh[9]){openDrills();return}
 if(fresh[3]){choice=0;startQuiz();return}
 if(fresh[4]!==fresh[5])selectGroup(fresh[4]?-1:1)
 else if(row)pick(selected+row)
 else if(step)$(step<0?'back':'next').click()
 else if(fresh[2])$('attack').click()
 else if(fresh[0])toggle()
 else if(fresh[1])pauseAt(current().poster)
}

// This open-lane drill uses the first legal landing, the locked salvo, a
// stock jog and an ideal critical shot. Units match the game (cm, seconds).
const drill={kind:0,go:false,slow:motion.matches,owner:false,keys:new Set(),stick:[0,0]}
const plan=$('plan'),paper=plan.getContext('2d')
const limit=(n,a,b)=>Math.max(a,Math.min(b,n))
const targetMode=()=>['#specter','#sapper'].indexOf(location.hash.toLowerCase())
function drillHint(){
 text('drillHelp',padId?
  'Left stick or D-pad moves. A starts or pauses, X hits the core, Y slows time, LB or RB switches enemy and B closes.':
  'Tap a destination or use the arrows to move. Space starts or pauses, X hits the core, 1 or 2 switches enemy and Esc closes.')
}
function feedback(words,kind=''){
 text('drillResult',words)
 $('drillResult').dataset.outcome=kind
}
function stopSteering(){
 drill.keys.clear()
 drill.stick=[0,0]
 drill.dest=null
 drill.drag=null
}
function brief(){
 const d=drill
 const time=d.end?d.t:d.live?d.limit:d.lock
 text('drillTime',Math.max(0,time-d.t).toFixed(2)+' s')
 $('drillBar').style.transform='scaleX('+(d.end?0:limit(1-(d.t-(d.live?d.lock:0))/(time-(d.live?d.lock:0)),0,1))+')'
 const phase=d.end?(d.end==='ok'?'Clear':'Hit'):!d.go&&d.t>0?'Paused':
    d.kind?(d.cut?'Center only':d.live?'Salvo':'Cut the line'):d.live?'Bolt in flight':'Take the pad'
 if(phase!==$('drillPhase').textContent)text('drillPhase',phase)
}
function clearDrill(n,side=1){
 const d=drill
 stopSteering()
 Object.assign(d,{kind:n,side,x:0,y:0,go:false,live:false,cut:false,shifted:false,end:'',t:0,stamp:0,lock:arena.wind[n],
     pad:[side*arena.land[0],arena.land[1]],exit:[side*arena.exit[n][0],arena.exit[n][1]]})
 const positions=n?[[0,0],[0,-arena.spacing],[0,arena.spacing]]:[[-arena.flanks,0],[arena.flanks,0]]
 d.hazards=positions.map(([x,y],i)=>({x,y,at:d.lock+(n?arena.delays[1]+i*arena.delays[2]:arena.delays[0]),spent:false}))
 d.limit=n?d.hazards[2].at:d.lock+2000/arena.bolt
 $('drillEcho').setAttribute('aria-pressed',String(!n))
 $('drillLine').setAttribute('aria-pressed',String(!!n))
 $('drillRate').setAttribute('aria-pressed',String(d.slow))
 text('drillTask',n?'Leave the line of crosses. A critical hit before launch removes the outer blasts. The center stays armed.':
   'Reach the striped pad before the Specter blinks, or hit its core during the warning to stop the attack.')
 plan.setAttribute('aria-label','Top-down '+(n?'Sapper line. The three danger circles run vertically through you.':
    'Specter. The landing pad is ahead and to your '+(side===1?'right.':'left.')))
 feedback(n?'You are the mint dot. Try moving left or right.':'You are the mint dot. Move up and '+(side===1?'right':'left')+' to take the pad.')
 text('drillRun','Start')
 $('drillCrit').disabled=true
 brief()
 drawDrill()
 try{history.replaceState(null,'',n?'#sapper':'#specter')}catch{}
}
function openDrills(n=0){
 if(quiz||$('trainer').open)return
 if(!$('drills').open){
  drill.owner=playing
  move(false)
  $('drills').showModal()
 }
 clearDrill(n)
 drillHint()
 $('drillRun').focus({preventScroll:true})
 $('drills').scrollTop=0
}
function exitDrills(restore=true){
 if(!$('drills').open)return
 stopSteering()
 drill.go=false
 $('drills').close()
 if(restore)try{history.replaceState(null,'','#'+current().key.toLowerCase())}catch{}
 move(drill.owner&&allowed&&!motion.matches)
}
function playDrill(go){
 const d=drill
 if(go&&d.end)clearDrill(d.kind,-d.side)
 if(!go)stopSteering()
 d.go=go
 d.stamp=performance.now()
 text('drillRun',go?'Pause':d.end?'Try again':'Resume')
 $('drillCrit').disabled=!go||d.cut||d.live
 brief()
}
function finishDrill(result,words){
 drill.end=result
 if(!drill.kind&&result==='ok'&&!drill.live)drill.hazards=[]
 playDrill(false)
 feedback(words,result)
 drawDrill()
}
function criticalHit(){
 const d=drill
 if(!d.go||d.live||d.cut)return
 if(!d.kind){
  finishDrill('ok','Core hit. The Specter is stunned. Its bolt, blink and both blasts are canceled.')
  return
 }
 d.cut=true
 d.hazards.length=1
 d.limit=d.hazards[0].at
 $('drillCrit').disabled=true
 feedback('Outer fuses cut. Get clear of the center cross before the last shell hits.')
 brief()
 drawDrill()
}
function passesPad(px,py,d){
 const dx=d.x-px,dy=d.y-py,length=dx*dx+dy*dy
 const u=length>1e-6?limit(((d.pad[0]-px)*dx+(d.pad[1]-py)*dy)/length,0,1):1
 return Math.hypot(px+dx*u-d.pad[0],py+dy*u-d.pad[1])<=arena.pad
}
function advanceDrill(elapsed){
 const d=drill
 // Short substeps preserve pad entry and bolt contacts across refresh rates.
 while(d.go&&elapsed>1e-8){
  let dt=Math.min(elapsed,1/240)
  if(!d.live)dt=Math.min(dt,d.lock-d.t)
  elapsed-=dt
  d.t+=dt
  let dx=Number(d.keys.has('ArrowRight'))-Number(d.keys.has('ArrowLeft'))
  let dy=Number(d.keys.has('ArrowDown'))-Number(d.keys.has('ArrowUp'))
  if(!dx&&!dy)[dx,dy]=d.stick
  let scale=arena.jog*dt
  if(dx||dy){
   d.dest=null
   scale/=Math.max(1,Math.hypot(dx,dy))
  }else if(d.dest){
   dx=d.dest[0]-d.x;dy=d.dest[1]-d.y
   const len=Math.hypot(dx,dy)
   if(len<=scale)d.dest=null
   scale=Math.min(1,scale/Math.max(1e-6,len))
  }
  const px=d.x,py=d.y
  d.x=limit(d.x+dx*scale,-1000,1000)
  d.y=limit(d.y+dy*scale,-950,755)
  if(!d.live){
   if(!d.kind&&passesPad(px,py,d)){
    finishDrill('ok','Pad claimed. The blink and both attacks are canceled. Aim at the stunned Specter.')
    return
   }
   if(d.t+1e-8<d.lock)continue
   d.live=true
   d.shifted=!d.kind&&Math.hypot(d.x-d.pad[0],d.y-d.pad[1])>arena.keepout
   $('drillCrit').disabled=true
   feedback(d.kind?(d.cut?'Center only. Stay clear until the cross disappears.':'The line is locked. Move across it, away from the crosses.'):
       (d.shifted?'The Specter blinked. ':'You stopped the blink only. ')+'Avoid the straight bolt and both flank blasts.')
  }
  for(const spot of d.hazards){
   if(spot.spent||d.t+1e-8<spot.at)continue
   spot.spent=true
   if(Math.hypot(d.x-spot.x,d.y-spot.y)<arena.radius[d.kind]){
    finishDrill('hit',d.kind?spot===d.hazards[0]?'The center burst caught you. It stays armed even after a critical hit.':'An outer ring caught you. Move across the line or hit the core before launch.':
       'Caught by a flank blast. Step diagonally toward the white arrows.')
    return
   }
  }
  if(!d.kind&&Math.hypot(d.x,d.y+1150-(d.t-d.lock)*arena.bolt)<arena.hit){
   finishDrill('hit','The bolt caught you. Move off its path before the shot reaches you.')
   return
  }
  if(d.t+1e-8>=d.limit){
   finishDrill('ok',d.cut?'Fuses cut and center avoided. The remaining blast landed safely behind you.':
    d.kind?'Line cleared. You stayed out of all three blasts.':'Clear. You dodged both blasts and the straight shot.')
  }
 }
 brief()
 drawDrill()
}
function cycleDrill(now){
 const elapsed=Math.max(0,(now-drill.stamp)/1000)
 if(elapsed>.4){playDrill(false);return}
 drill.stamp=Math.max(now,drill.stamp)
 advanceDrill(elapsed*(drill.slow?.25:1))
}

function drawDrill(){
 const c=paper,d=drill,amber='#ffb15c',mint='#76ffe6',white='#f1faff',black='#06101b'
 c.save()
 c.scale(plan.width/2200,plan.height/2200)
 c.translate(1100,1350)
 c.lineJoin='round'
 c.fillStyle='#081824'
 c.fillRect(-1100,-1350,2200,2200)
 const path=(points,ink,w=12,fill='')=>{
  c.beginPath()
  for(const [x,y] of points)c.lineTo(x,y)
  if(fill){c.closePath();c.fillStyle=fill;c.fill()}
  if(w){c.lineWidth=w;c.strokeStyle=ink;c.stroke()}
 }
 const arc=(x,y,r,ink,w,fill='',p=1)=>{
  c.beginPath();c.arc(x,y,r,-Math.PI/2,-Math.PI/2+2*Math.PI*p)
  if(fill){c.fillStyle=fill;c.fill()}
  if(w){c.strokeStyle=ink;c.lineWidth=w;c.stroke()}
 }
 for(let i=-1300;i<=1000;i+=100){
  const ink=i%500?'#102a39':'#204355'
  path([[-1100,i],[1100,i]],ink,3)
  path([[i,-1350],[i,850]],ink,3)
 }
 for(const flip of [-1,1]){
  for(let i=-1200;i<760;i+=205){
   path([[1025*flip,i],[1025*flip,i+70]],'#416276',20)
  }
 }
 const stunned=!d.kind&&!d.live&&d.end==='ok'
 const [ex,ey]=d.exit
 c.save()
 c.translate(ex,ey);c.rotate(Math.atan2(ey,ex))
 for(const i of stunned?[]:[-45,35]){
  const shape=[[i-55,-67],[i,0],[i-55,67]]
  path(shape,black,44);path(shape,white,21)
 }
 c.restore()
 if(!d.kind&&!d.live&&!stunned){
  c.save()
  c.translate(...d.pad)
  const r=arena.pad
  arc(0,0,r,black,42,'#16434b')
  arc(0,0,r,mint,18)
  c.rotate(.45)
  for(let y=-80;y<=80;y+=40){
   const x=Math.sqrt(116*116-y*y)
   path([[-x,y],[x,y]],mint,18)
  }
  c.restore()
  const [x,y]=d.pad
  path([[x,y-300],[x+53,y-241],[x,y-182],[x-53,y-241]],mint,18,black)
 }
 if(!d.kind&&d.live){
  const y=-1150+(d.t-d.lock)*arena.bolt
  path([[0,y-150],[0,y]],'#ee7555',22)
  arc(0,y,36,black,15,amber)
 }else if(stunned){
  c.setLineDash([47,25]);arc(0,-1150,172,mint,16);c.setLineDash([])
 }else if(!d.kind){
  c.setLineDash([45,40]);path([[0,-990],[0,-120]],amber,13);c.setLineDash([])
 }else if(!d.cut){
  path([[0,-arena.spacing],[0,arena.spacing]],'#8a5535',12)
 }
 for(const s of d.hazards){
  const r=arena.radius[d.kind]
  if(s.spent){
   arc(s.x,s.y,r,'#567382',9,'#143243')
   continue
  }
  arc(s.x,s.y,r,black,34,'#402521')
  c.setLineDash([41,15]);arc(s.x,s.y,r,amber,17);c.setLineDash([])
  if(d.live){
   const p=limit((s.at-d.t)/(s.at-d.lock),0,1)
   arc(s.x,s.y,r-27,white,11,'',p)
  }
  const half=d.kind?98:66
  for(const sign of [-1,1])path([[s.x-half,s.y+sign*half],[s.x+half,s.y-sign*half]],amber,24)
 }
 // The shoulder plates fold inward when the support fuses are cut.
 c.save()
 c.translate(...(d.shifted?d.pad:[0,-1150]))
 if(d.kind){
  for(let i=-1;i<=1;i++){
   const h=i&&d.cut?2:88
   path([[i*76-19,0],[i*76-19,h+34],[i*76+19,h+34],[i*76+19,0]],i&&d.cut?'#577183':amber,12,'#663c26')
  }
  path([[-124,-86],[124,-86],[113,5],[59,65],[-59,65],[-113,5]],'#dfa3ff',18,'#461f5a')
 }else{
  for(const s of [-1,1])path([[s*24,0],[s*208,-113],[s*151,18],[s*42,93]],'#d5a1fa',17,'#482960')
  path([[0,-132],[95,-53],[0,115],[-95,-53]],'#eadbfe',14,'#442451')
 }
 arc(0,-16,51,black,18,stunned?mint:d.cut?'#a6b1be':amber)
 arc(0,-16,20,black,0,black)
 c.restore()
 if(d.dest&&!d.end){
  c.setLineDash([36,35]);path([[d.x,d.y],d.dest],mint,10);c.setLineDash([])
  arc(...d.dest,38,mint,10)
 }
 const hit=d.end==='hit'
 arc(d.x,d.y,arena.hit+18,black,22,black)
 arc(d.x,d.y,arena.hit,hit?amber:mint,19,hit?'#4c291b':'#09483c')
 arc(d.x,d.y,27,white,0,white)
 if(hit){
  for(const s of [-1,1])path([[d.x-36,d.y+s*36],[d.x+36,d.y-s*36]],black,15)
 }
 c.restore()
}

$('openDrills').onclick=()=>openDrills()
$('exitDrills').onclick=()=>exitDrills()
$('drills').oncancel=e=>{e.preventDefault();exitDrills()}
$('drillEcho').onclick=()=>clearDrill(0)
$('drillLine').onclick=()=>clearDrill(1)
$('drillReset').onclick=()=>clearDrill(drill.kind,drill.side)
$('drillRun').onclick=()=>playDrill(!drill.go)
$('drillCrit').onclick=criticalHit
$('drillRate').onclick=()=>{
 drill.slow=!drill.slow
 $('drillRate').setAttribute('aria-pressed',String(drill.slow))
}
function routeAt(e){
 const rect=plan.getBoundingClientRect()
 drill.dest=[limit((e.clientX-rect.left)/rect.width*2200-1100,-1000,1000),
     limit((e.clientY-rect.top)/rect.height*2200-1350,-950,755)]
}
plan.addEventListener('pointerdown',e=>{
 if(!e.isPrimary||e.button!==0||drill.end)return
 e.preventDefault()
 plan.setPointerCapture(e.pointerId)
 if(!drill.go)playDrill(true)
 drill.drag=e.pointerId
 routeAt(e)
})
plan.addEventListener('pointermove',e=>{if(drill.go&&e.pointerId===drill.drag)routeAt(e)})
plan.addEventListener('lostpointercapture',()=>{drill.drag=null})
plan.addEventListener('pointercancel',()=>{if(drill.go)playDrill(false)})
function steerDrill(e){
 if(e.key.startsWith('Arrow')){
  e.preventDefault()
  if(drill.end||!drill.go&&e.repeat)return
  if(!drill.go)playDrill(true)
  drill.keys.add(e.key)
  return
 }
 const key=e.key.toLowerCase()
 if(!['1','2','x','c',' ','r','q'].includes(key))return
 e.preventDefault()
 if(e.repeat)return
 if(key==='1'||key==='2')clearDrill(Number(key)-1)
 else if(key===' ')playDrill(!drill.go)
 else if(key==='c')exitDrills()
 else if(key==='x')criticalHit()
 else if(key==='q')$('drillRate').click()
 else $('drillReset').click()
}
document.addEventListener('keyup',e=>drill.keys.delete(e.key))
function idleDrill(){
 if(drill.go)playDrill(false)
 stopSteering()
}
window.addEventListener('blur',idleDrill)
function padDrill(pad,fresh,now){
 if(fresh[1]||fresh[9]){exitDrills();return}
 if(fresh[4]!==fresh[5]){clearDrill(1-drill.kind);return}
 if(fresh[0])playDrill(!drill.go)
 if(fresh[3])$('drillRate').click()
 if(!drill.go)return
 if(fresh[2])criticalHit()
 const axes=pad.axes||[]
 const stick=i=>Math.abs(axes[i])>.23?axes[i]:0
 drill.stick=[Number(!!now[15])-Number(!!now[14])||stick(0),Number(!!now[13])-Number(!!now[12])||stick(1)]
}
function routeDrills(){
 if(quiz)return
 const index=targetMode()
 closeSignals()
 if(index>=0)openDrills(index)
 else{exitDrills(false);pick(indexFromHash())}
}
window.addEventListener('hashchange',routeDrills)
const initialDrill=targetMode()
pick(indexFromHash())
if(initialDrill>=0)openDrills(initialDrill)
requestAnimationFrame(tick)
