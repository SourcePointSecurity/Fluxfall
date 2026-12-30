'use strict'
const $=id=>document.getElementById(id)
const {contacts,figures}=JSON.parse($('data').textContent)
$('data').remove()
const motion=matchMedia('(prefers-reduced-motion: reduce)')
const num=n=>String(n).padStart(2,'0')
let selected=0, position=1, playing=false, speed=1, stamp=0, quiz=null, allowed=!motion.matches
const current=()=>contacts[selected]
const counts=()=>current().images.length
const cache=new Map()
const buttons=[]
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
 const name=position>=entry.attack+5?'Recovery':position>=entry.attack?'Attack':position>=entry.wind?'Windup':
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
 if(playing&&!document.hidden){
  const frame=1000/(15*speed)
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
 buttons.forEach((b,i)=>{b.setAttribute('aria-current',String(i===selected));b.tabIndex=(i===selected?0:-1)})
 $('frame').alt=c.name+' in a studio view. '+c.tell
 $('line').max=counts()
 $('line').parentElement.style.setProperty('--mark',(c.attack-1)/(counts()-1))
 text('contact',c.name)
 text('style',c.style)
 text('tell',c.tell)
 text('answer',c.answer)
 text('study',c.replay)
 text('pattern',c.pattern)
 text('critical',(c.shots===2?'Two critical hits':'One critical hit')+' during the windup can interrupt this attack.')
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
document.addEventListener('keydown',e=>{
 if(e.ctrlKey||e.altKey||e.metaKey||e.defaultPrevented)return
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
document.addEventListener('visibilitychange',()=>{stamp=performance.now()})
motion.addEventListener('change',e=>{if(e.matches)pauseAt(current().poster)})
function shuffle(items){
 const order=items.slice()
 for(let i=order.length-1;i>0;i--){
  const j=Math.floor(Math.random()*(i+1))
  ;[order[j],order[i]]=[order[i],order[j]]
 }
 return order
}
function startQuiz(){
 quiz={order:shuffle(contacts.map((_,i)=>i)),saved:selected,step:0,wins:0,answered:false,wasPlaying:allowed}
 $('test').textContent='End test'
 $('gallery').hidden=$('studyCard').hidden=true
 $('quiz').hidden=$('score').hidden=false
 ask()
}
function endQuiz(){
 const old=quiz
 quiz=null
 $('test').textContent='Test yourself ↗'
 $('gallery').hidden=$('studyCard').hidden=false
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
pick(Math.max(0,contacts.findIndex(c=>c.key.toLowerCase()===location.hash.slice(1).toLowerCase())))
requestAnimationFrame(tick)
