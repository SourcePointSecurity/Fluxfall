// Browser-free validation of the local trainer. Run after CheckEdgeArts.py.
// Virtual devices exercise the real event handlers without a controller,
// network, graphics driver, audio device or access to a player profile.
'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs');
const path=require('node:path');
const vm=require('node:vm');

const game=path.resolve(__dirname,'..');
const page=fs.readFileSync(path.join(game,'Previews','EdgeArts.html'),'utf8');
const scripts=[...page.matchAll(/<script>([\s\S]*?)<\/script>/g)];
assert.equal(scripts.length,1);
assert.doesNotMatch(page,/https?:|<script [^>]*src|<iframe|<link |<audio |<video /i);
const events=new Map(),nodes=new Map();
class Element{
 constructor(tagName){
  this.tagName=tagName.toUpperCase();this.children=[];this.attributes={};
  this.style={setProperty(name,value){this[name]=String(value)}};
  this.innerHTML=this.textContent=this.className=this.value='';
  this.hidden=false;this.open=false;
 }
 get lastElementChild(){return this.children.at(-1)}
 appendChild(el){this.children.push(el);return el}
 replaceChildren(){this.children.length=0}
 setAttribute(name,value){this.attributes[name]=String(value)}
 getAttribute(name){return this.attributes[name]}
 addEventListener(name,handler){this['on'+name]=handler}
 click(){this.onclick({target:this})}
 change(value){this.value=String(value);this.onchange({target:this})}
 showModal(){assert(!this.open);this.open=true}
 close(){this.open=false}
 seek(value){this.value=String(value);this.oninput({target:this})}
}
for(const [,tag,id] of page.matchAll(/<([a-z0-9]+)[\s>][^<>]*?\bid="([^"]+)"/gi)){
 assert(!nodes.has(id),'Duplicate element '+id);
 nodes.set(id,new Element(tag));
}
const get=id=>{assert(nodes.has(id),'Missing element '+id);return nodes.get(id)};
for(let i=0;i<3;i++)get('drive').appendChild(new Element('i'));
const doc=new Element('document'),win=new Element('window');
doc.getElementById=get;
doc.createElement=name=>new Element(name);
const mq=new Element('query');mq.matches=false;
win.matchMedia=()=>mq;
const location={hash:'#fit/4/0/6/1'};
let now=0,shots=[],loop=null,task=null,device=null;
const mocks={
 document:doc,window:win,location,history:{replaceState:(a,b,c)=>location.hash=c},
 navigator:{getGamepads:()=>[device]},performance:{now:()=>now},
 requestAnimationFrame:cb=>{loop=cb;return 1},cancelAnimationFrame:()=>{loop=null},
 setTimeout:cb=>{task=cb;return 2},clearTimeout:()=>{task=null},atob
};
class Channel{
 constructor(){this.currentTime=5;this.state='running'}
 createBuffer(n,frames,rate){
  assert.equal(n,1);assert.equal(rate,48000);assert(frames>=6000&&frames<48000);
  const values=new Float32Array(frames);
  return {getChannelData:()=>values,values};
 }
 createGain(){return {gain:{},connect(){}}}
 createBufferSource(){
  return {start(time){
   const samples=this.buffer.values;
   assert(samples.some(x=>Math.abs(x)>.1)&&samples.every(x=>Math.abs(x)<=1));
   shots.push(time);
  },stop(){},connect(){}};
 }
}
win.AudioContext=Channel;
const context=vm.createContext(mocks,{codeGeneration:{strings:false,wasm:false}});
new vm.Script(scripts[0][1],{filename:'EdgeArts-trainer.js'}).runInContext(context,{timeout:3000});
const read=expr=>vm.runInContext(expr,context);
const state=read('state'),db=read('data');
assert.equal(state.family,4);
assert.equal(get('name').textContent,'Split horizon');
assert.equal(get('rank').value,'6');
assert.equal(get('families').children.length,30);
assert.equal(get('families').children.filter(b=>!b.hidden).length,12);
assert.equal(get('nodes').children.length,7);
assert.equal(db.items.length,360);
assert.equal(new Set(db.items).size,360);
assert.equal(db.traces.length,60);
assert.equal(db.cues.length,96);
assert.equal(new Set(db.cues).size,96);
assert.equal(new Set(db.cards).size,360);
assert.equal(new Set(db.classes.flat()).size,120);
for(const name of new Set(db.classes.flat()))assert.equal(db.classes.filter(row=>row.includes(name)).length,4);
assert.equal(db.flights.filter(Boolean).length,18);
for(const card of db.cards){
 const bytes=Buffer.from(card,'base64');
 assert.equal(bytes.subarray(0,4).toString(),'RIFF');
 assert.equal(bytes.subarray(8,12).toString(),'WEBP');
}
const atlas=page.match(/data:image\/png;base64,([a-zA-Z0-9+/=]+)/)[1];
assert(Buffer.from(atlas,'base64').equals(fs.readFileSync(path.join(game,'Content','Portraits','EdgeArts.png'))));
assert.match(page,/background-size:400% 1500%/);
for(let i=0;i<96;++i){
 const id=i<16?1496+i:i<24?1652+i-16:i<72?2364+i-24:2814+i-72;
 assert.equal(db.cueIDs[i],id);
 assert(Buffer.from(db.cues[i],'base64').equals(fs.readFileSync(path.join(game,'Content','Audio',id+'.pcm'))));
}
const key=(name,target='body')=>{
 let consumed=false;
 win.onkeydown({key:name,target:new Element(target),preventDefault(){consumed=true}});
 return consumed;
};
assert(!key('ArrowRight','select'));
assert(!key('ArrowRight','input'));
assert(key('PageDown'));assert.equal(state.family,16);
assert.equal(get('bankB').getAttribute('aria-pressed'),'true');
assert.equal(get('families').children.filter(b=>!b.hidden).length,12);
assert(key(']'));assert.equal(get('weapon').value,'1');
assert(key('['));assert.equal(get('weapon').value,'0');
assert(key('i'));assert(get('bench').open);
get('previousLarge').click();assert.equal(get('weapon').value,'11');
assert.equal(get('inspectName').textContent,db.items[203]);
assert(key('ArrowRight'));assert.equal(get('weapon').value,'0');
assert(key('Escape'));assert(!get('bench').open);
assert(key('PageUp'));assert.equal(state.family,4);
assert(key('ArrowLeft'));
assert.equal(get('name').textContent,'Sounding line');
assert(key('Q'));assert.equal(state.family,3);
assert(key('E'));assert.equal(state.family,4);
assert(key('n'));assert.equal(state.step,1);
assert(key('Escape'));assert.equal(state.step,0);
assert(key(' '));assert(state.playing&&loop);
for(let i=0;i<28&&loop;i++){now+=1600;loop(now)}
assert(!state.playing&&!loop);
assert.equal(get('advance').textContent,'Start over');
get('cover').click();
assert(get('readout').textContent.includes('wall'));
assert(get('geometry').innerHTML.includes('url(#hatch)'));
get('advance').click();
assert.equal(state.step,0);
assert(!get('geometry').innerHTML.includes('url(#hatch)'));
get('cover').click();
get('jump').click();
assert.equal(state.phase,.58);
assert.equal(read('story[state.step].signal'),'contact');
assert.equal(get('stage').textContent,'Drive 0 / 3');
get('seek').seek(330);
assert.equal(state.phase,.33);
assert.equal(get('stage').textContent,'Drive 3 / 3');
assert(!state.playing);
get('watch').click();now+=13;loop(now);
assert(state.phase>.33&&state.phase<.84);
const paused=state.phase;get('watch').click();assert.equal(state.phase,paused);
get('reset').click();
get('guard').click();
assert.equal(get('rank').value,'1');
assert.equal(state.lesson,1);
get('finish').click();
assert.equal(get('rank').value,'2');
get('nodes').children[6].children[2].click();
assert.equal(get('rank').value,'6');
assert.equal(get('detail').textContent,'First light');
get('rank').change(0);
assert.equal(state.lesson,0);
get('rank').change(6);
assert.equal(get('nodes').children[6].children[2].getAttribute('aria-pressed'),'true');
get('weapon').change(11);
assert.equal(get('weapon').value,'11');
assert(location.hash.startsWith('#fit/4/11/6/'));
mq.matches=true;mq.onchange();
get('watch').click();
assert.equal(state.step,1);assert(!state.playing&&!loop);
mq.matches=false;mq.onchange();
const makePad=()=>({connected:true,mapping:'standard',index:0,id:'local pad',axes:[0,0,0,0],
 buttons:Array.from({length:16},()=>({pressed:false,value:0}))});
device=makePad();
device.buttons[5].pressed=true;
device.axes[0]=.82;
win.ongamepadconnected();
task();
assert.equal(state.family,4,'held input after rejoin');
assert.equal(get('weapon').value,'11','held stick after rejoin');
device.axes[0]=0;
device.buttons[5].pressed=false;task();
function tap(index){
 device.buttons[index].pressed=true;
 task();task();
 device.buttons[index].pressed=false;task();
}
function flick(index,value){
 device.axes[index]=value;task();task();
 device.axes[index]=Math.sign(value)*.44;task();
 device.axes[index]=value;task();
 device.axes[index]=0;task();
}
flick(0,.5);assert.equal(get('weapon').value,'11');
flick(0,1);assert.equal(get('weapon').value,'0');
flick(0,-1);assert.equal(get('weapon').value,'11');
tap(11);assert(get('bench').open);
tap(15);assert.equal(get('weapon').value,'0');
tap(1);assert(!get('bench').open);
tap(7);assert.equal(state.family,16);
flick(3,1);assert.equal(state.row,1);
flick(2,1);assert.equal(get('nodes').children[1].children[2].getAttribute('aria-pressed'),'true');
flick(2,-1);assert.equal(get('nodes').children[1].children[1].getAttribute('aria-pressed'),'true');
flick(3,-1);assert.equal(state.row,0);
tap(9);assert(state.cover);tap(9);assert(!state.cover);
device.buttons[7].value=.9;task();task();
device.buttons[7].value=.49;task();device.buttons[7].value=.88;task();
assert.equal(state.family,28,'analog trigger must return neutral before repeating');
device.buttons[7].value=0;task();
tap(7);assert.equal(state.family,4,'third page wraps after release');
tap(5);assert.equal(state.family,5);tap(4);assert.equal(state.family,4);
tap(15);assert.equal(get('name').textContent,'Split horizon');
tap(14);assert.equal(get('name').textContent,'Sounding line');
tap(0);assert(state.playing);
tap(1);assert.equal(state.step,0);
tap(2);assert.equal(state.step,1);
tap(3);assert.equal(state.lesson,1);
tap(13);assert.equal(get('rank').value,'5');
tap(12);assert.equal(get('rank').value,'6');
for(let i=0;i<4;i++)tap(5);
assert.equal(state.family,8);
tap(6);assert.equal(get('primary').getAttribute('aria-pressed'),'true');
tap(6);assert.equal(get('alternate').getAttribute('aria-pressed'),'true');
tap(1);assert.equal(state.step,0);
for(let i=0;i<4;i++)tap(4);
doc.hasFocus=()=>false;
win.onblur();assert(!task);win.ongamepadconnected();assert(!task);
doc.hasFocus=()=>true;
device.buttons[5].pressed=true;win.onfocus();task();
assert.equal(state.family,4,'held input after switching windows');
device=null;win.ongamepaddisconnected();assert(!task);
device=makePad();
device.mapping='custom';win.ongamepadconnected();assert(!task);
device.mapping='standard';win.ongamepadconnected();task();
const beforeSwap=state.family;
device.id='replacement at same slot';device.buttons[5].pressed=true;
task();task();assert.equal(state.family,beforeSwap,'replacement cannot replay a held bumper');
win.onpagehide();assert(!task);win.onpageshow();task();
assert.equal(state.family,beforeSwap,'restored page does not replay a held bumper');
device=null;win.ongamepaddisconnected();assert(!task);
for(const fragment of ['#fit/30/0/1/1','#fit/5/12/6/0','#fit/4/1/6/190','#fit/2/1/0/3','#fit/4/2/7/1','#fit/0/0/NaN/-1','#fit/11/11/6/128','#fit/11/0/0/0/1']){
 const old=get('name').textContent;location.hash=fragment;
 win.onhashchange();
 assert.equal(get('name').textContent,old);
}
location.hash='#fit/11/11/6/127';win.onhashchange();
assert.equal(get('name').textContent,'Keel arc');
assert.equal(get('weapon').value,'11');
assert(key('e'));assert.equal(state.family,12);
location.hash='#fit/23/11/6/127';win.onhashchange();
assert.equal(get('name').textContent,'Cardinal cut');
assert.equal(get('crest').style.backgroundPosition,'100% '+(1100/14)+'%');
assert(key('e'));assert.equal(state.family,24);
assert.equal(get('families').children.filter(b=>!b.hidden).length,6);
assert.equal(get('bankC').getAttribute('aria-pressed'),'true');
assert(key('PageDown'));assert.equal(state.family,0);
assert(key('PageUp'));assert.equal(state.family,24);
location.hash='#fit/29/11/6/127';win.onhashchange();
assert.equal(get('name').textContent,'Red moon');
assert.equal(get('crest').style.backgroundPosition,'100% 100%');
assert(key('e'));assert.equal(state.family,0);
assert(key('q'));assert.equal(state.family,29);
assert.equal(get('name').textContent,'Red moon');
for(let i=0;i<360;i++){
 get('catalog').change(i);
 assert.equal(state.family,Math.floor(i/12));
 assert.equal(get('weapon').value,String(i%12));
 assert.equal(get('inspectName').textContent,db.items[i]);
 const img='data:image/webp;base64,'+db.cards[i];
 assert.equal(get('weaponArt').getAttribute('src'),img);
 assert.equal(get('largeArt').getAttribute('src'),img);
 assert.equal(get('families').children[state.family].hidden,false);
}
for(let k=0;k<30;k++){
 get('families').children[k].click();
 assert.equal(state.family,k);assert.equal(get('weapon').children.length,12);
 get('reset').click();get('audio').click();
 assert.equal(shots.length,k<12?(k+1)*2:24+(k-11)*4);
 assert(Math.abs(shots.at(-1)-shots.at(k<12?-2:-4)-read('load.contact'))<1e-6);
 if(k>=12){assert.equal(shots.at(-4),shots.at(-3));assert.equal(shots.at(-2),shots.at(-1))}
 for(let side=0;side<2;side++){
  get('form').children[side].click();
  assert.equal(get('name').textContent,db.nodes[k][0][side][0]);
  const mode=2*k+side;
  assert.equal(get('crest').style.backgroundPosition,(mode%4)*100/3+'% '+Math.floor(mode/4)*100/14+'%');
  const follow=(mode>=16&&mode<24)||(mode>24&&side===1);
  assert.equal(get('scenarios').hidden,!follow);
  assert.equal(get('afterNote').hidden,!follow);
  for(const type of ['charge','guard','finish']){
   get(type).click();
   for(const child of get('beats').children){
    child.click();
    assert(get('answer').textContent&&get('readout').textContent);
    assert.doesNotMatch(get('sweep').innerHTML,/NaN|Infinity|undefined/);
   }
   if(!follow){assert(!key('v'));continue}
   const drive=get('stage').textContent;
   assert.equal(get('phaseLabel').textContent,'After contact');
   const first=get('geometry').innerHTML+get('sweep').innerHTML+get('readout').textContent;
   get('alternate').click();
   assert.equal(get('stage').textContent,drive);
   assert.notEqual(get('geometry').innerHTML+get('sweep').innerHTML+get('readout').textContent,first);
   assert.equal(get('alternate').getAttribute('aria-pressed'),'true');
   assert(key('v'));assert.equal(get('primary').getAttribute('aria-pressed'),'true');
   get('cover').click();
   assert(get('scenarios').hidden&&!key('v'));
   assert(get('geometry').innerHTML.includes('url(#hatch)'));
   assert.equal(read('story.at(-1).signal'),'blocked');
   assert(!read('story.some(x=>x.scene)'));
   get('cover').click();
   assert(!get('scenarios').hidden);
  }
 }
}
assert.equal(shots.length,96);
get('guard').click();get('audio').click();
assert.equal(shots.length,101);
assert(Math.abs(shots.at(-2)-shots.at(-5)-read('load.contact')*.84)<1e-6);
assert(shots.at(-1)>shots.at(-2));
get('cover').click();get('audio').click();assert.equal(shots.length,104);
assert.equal(shots.at(-3),shots.at(-2));assert(shots.at(-1)>shots.at(-2));
assert(!read('story.some(x=>x.scene)'));
get('cover').click();
get('watch').click();
doc.hidden=true;doc.onvisibilitychange();
assert(!state.playing&&!loop&&!task);
const build=read('materialize'),chart=read('chart'),script=read('scriptFor'),ordinary=read('normalSwing');
const plan=read('followPlan'),project=read('followChart'),draw=read('followFrame'),distance=read('distance');
const baseRules=[
 [.53,100,.84,0,0,3],[.9,325,.67,0,0,5],[.65,218,.93,0,0,3],[1.2,300,0,0,0,0],
 [2,0,0,60,24,0],[2,345,1.07,35,14,4],[.29,0,0,0,0,0],[.78,223,.9,0,0,4]
];
const expectedHits=[[3,1],[3,1],[3,1],[4,1],[4,2],[4,2],[4,1],[1,0],[4,2],[3,3],[3,1],[4,1],[3,1],[4,1],[3,1],[4,1],[4,1],[4,1]];
let fits=0,variants=0,scenes=0;
for(let family=0;family<30;family++)for(let tier=0;tier<=6;tier++){
 for(let route=0;route<(2<<tier);route++){
  ++fits;
  for(let weapon=0;weapon<12;weapon++){
   ++variants;
   const recipe=build({tier,route,weapon},family);
   const v=chart(recipe,false);
   const f=recipe;
   assert.equal(f.mode,family*2+(route&1));
   assert(f.contact>.05&&f.contact<.75&&f.contacts>0&&f.contacts<=7);
   assert(f.block===(tier<1?0:route&2?22:40));
   assert.equal(v.targets.length,f.contacts);
   assert.doesNotMatch(v.html+v.trace,/NaN|Infinity|undefined/);
   const expectedMark=(f.pattern===2||f.pattern===3)?Math.max(.60*f.reach,f.reach-.63*f.radius):.60*f.reach;
   assert(Math.abs(distance(v.first)/v.scale-expectedMark)<.001,'native first contact');
   if(!tier&&route===0){
    const basic=chart(ordinary(f),false);
    assert.equal(basic.targets.length,f.baseCap);
    assert(basic.targets.every(p=>distance(p)/basic.scale<=f.base+.01),'normal swing out of reach');
   }
   const seen=new Set();
   for(const [i,p] of v.targets.entries()){
    assert(Math.abs(p.x)<301&&p.y+v.cy>21&&p.y+v.cy<331,'target clipping');
    const key=p.x.toFixed(3)+'/'+p.y.toFixed(3);
    assert(!seen.has(key),'overlapping markers');seen.add(key);
    for(let j=0;j<i;j++)assert(distance(p,v.targets[j])>25,'crowded markers in '+f.name);
    const span=Math.hypot(p.x,p.y)/v.scale;
    const heading=Math.abs(Math.atan2(p.x,-p.y)*180/Math.PI);
    if(i&&(f.pattern===2||f.pattern===3)){
     const q=f.pattern===2?v.first:v.targets[i-1];
     assert(Math.hypot(q.x-p.x,q.y-p.y)<=f.radius*v.scale+.01,'unreachable relay');
     if(f.pattern===3)assert(v.targets.slice(i+1).every(t=>distance(q,t)>=distance(q,p)),'nearest chain link');
     continue;
    }
    assert(span>0&&span<=f.reach+.01);
    if(i&&f.pattern===4)continue;
    if(f.pattern===5)assert(p.y<0&&Math.abs(p.x)<=v.scale*f.radius,'outside lane');
    else if(f.pattern===6)assert(heading<8.1||Math.abs(heading-21)<=f.angle,'outside fork');
    else assert(heading<=f.angle+.01,'outside arc');
   }
   if(family>=8&&family<12){
    const [seconds,span,power,blockHit,blockBoss,limit]=baseRules[f.mode-16];
    const signature=tier>=5&&!(route&32);
    const r=f.follow;
    assert.equal(r.seconds,seconds+(signature&&family===10?1:0));
    assert.equal(r.span,span+(signature&&family===9?90:0));
    assert.equal(r.power,power);assert(Math.abs(r.riposte-power*.91)<.00001);
    assert.equal(r.blockHit,blockHit);assert.equal(r.blockBoss,blockBoss);
    assert.equal(r.limit,limit);
    for(const variant of [0,1]){
     scenes++;
     const s=plan(f,variant),view=project(s);
     assert(s.text&&s.title&&s.hits.length<=limit);
     assert.doesNotMatch(s.text+s.title+view.html+draw(view,1),/undefined|Infinity|NaN/);
     for(const p of [...view.targets,...view.from,view.here,view.first]){
      assert(p.x+view.cx>20&&p.x+view.cx<680&&p.y+view.cy>26&&p.y+view.cy<331,'follow-up clipped');
     }
     if(f.mode===16)assert.equal(s.hits.length,variant?3:2);
     if(f.mode===17)assert.equal(s.hits.length,variant?4:3);
     if(f.mode===18)assert.equal(s.hits.length,variant?(signature?2:1):3);
     if(f.mode===19)assert.equal(s.heal,!variant);
     if(family===10)assert.equal(s.block,variant?blockBoss:blockHit);
     if(f.mode===22)for(const [i,p] of s.targets.entries()){
      assert(Math.abs(distance(p,s.from[i])-(variant?0:Math.max(0,Math.min(180,distance(s.from[i])-140))))<.001);
     }
     if(f.mode===23)assert.equal(s.hits.length,variant?3:4);
     if(!weapon&&!tier)for(let step=0;step<=12;step++)assert.doesNotMatch(draw(view,step/12),/NaN|Infinity|undefined/);
    }
   }else if(family>=12&&route%2){
    const r=f.follow;
    assert(r.mechanical&&r.paths.length===r.lanes&&r.paths.every(p=>p.length===3*(r.frames+1)));
    assert(Math.abs(r.riposte-r.power*.91)<.00001);
    assert.equal(r.frames,Math.ceil(r.duration*72));
    for(const variant of [0,1]){
     ++scenes;
     const s=plan(f,variant),view=project(s);
     assert.equal(s.hits.length,new Set(s.hits).size);
     assert.equal(s.hits.length,expectedHits[family-12][variant],f.name);
     assert(s.hits.length<=r.limit&&s.hits.every(i=>s.paid[i]>0&&s.paid[i]<=s.frames));
     if(f.mode===39)assert.equal(Boolean(s.lost),Boolean(variant));
     if(f.mode===43)assert(Math.abs(s.duration-(variant?Math.sqrt(152/980):.79))<.00001);
     if(f.mode===45)assert(s.hits.every(i=>s.paid[i]===s.frames));
     if(f.mode===47)assert(s.hits.every(i=>s.paid[i]===1||s.paid[i]===s.frames));
     assert.doesNotMatch(s.text+s.title+view.html+draw(view,1),/undefined|Infinity|NaN/);
     for(const p of [...view.targets,...view.from,view.here,view.first]){
      assert(p.x+view.cx>20&&p.x+view.cx<680&&p.y+view.cy>26&&p.y+view.cy<331,'delayed effect clipped');
     }
     if(!tier&&!weapon)for(let step=0;step<=s.frames;step++){
      assert.doesNotMatch(draw(view,step/s.frames),/NaN|Infinity|undefined/);
     }
    }
   }else assert.equal(f.follow,null);
   if(!weapon)for(let lesson=0;lesson<=Math.min(2,tier);lesson++){
    const story=script(f,lesson,false),paid=story.find(step=>step.signal==='contact'),blocked=script(f,lesson,true).at(-1);
    assert.equal(blocked.drive-paid.drive,lesson===1?1:3,'incorrect debit');
    assert.equal(paid.signal,'contact');assert.equal(blocked.signal,'blocked');
    assert.equal(story.at(-1).drive,paid.drive);
    assert.equal(story.at(-1).signal,f.follow?'after':'contact');
   }
  }
 }
}
assert.equal(fits,7620);assert.equal(variants,91440);assert.equal(scenes,79248);
console.log('PASS trainer logic, 7,620 routes across 91,440 equipment combinations, 79,248 follow-up scenes, 360 cards, 96 cues, pointer, keyboard, pad, reconnect, reduced motion and fragment guards');
