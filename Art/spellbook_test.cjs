// Node built-ins only. Tests the actual distributed script and the embedded assets.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const project=path.dirname(__dirname)
const source=file=>fs.readFileSync(path.join(project,'Source','Flux',file),'utf8').replaceAll('\r','')
const page=fs.readFileSync(process.argv[2]||path.join(project,'Previews','Spellbook.html'),'utf8')
assert.match(page,/default-src 'none'/)
assert.doesNotMatch(page,/\b(?:fetch|XMLHttpRequest|localStorage|sessionStorage|WebSocket|sendBeacon|indexedDB)\b/)
const assets=[...page.matchAll(/<img src="data:image\/png;base64,([^"]+)"/g)]
assert.equal(assets.length,7)
assets.forEach((m,i)=>assert(Buffer.from(m[1],'base64').equals(fs.readFileSync(path.join(project,'Content','Portraits',(i<4?'Focus'+(i+5):'Moonwell'+(i-4))+'.png')))))
if(page.includes('href="Crew.html"'))assert(fs.existsSync(path.join(path.dirname(process.argv[2]||path.join(project,'Previews','Spellbook.html')),'Crew.html')))
const native=source('MoonPack.h').replace(/\s/g,'')
for(const term of ['MinRush=500.f','MaxRush=1710.f','Recovery=2.4f','D<MinRush||D>MaxRush','Shield=330.f','.72f+(Counter?.75f:0.f)','.88f+(Dash?.55f:Pursuit&&Follow>0?.22f:0.f)','Gift==1?2.f:3.f','Gift==1?4:3'])assert(native.includes(term),term)
const shots=source('ArcCombat.cpp').replace(/\s/g,'')
for(const term of ['?.18f:0.f','Pounce?2.f:1.f','Scented.Num()<4','Mana+3.f'])assert(shots.includes(term),term)
const spell=source('SpellProgress.cpp').replace(/\s/g,'')
for(const term of ['S.Damage=50.f*(1+.08f*RankAt(0))*(1-.15f*Split)','S.Cost=38.f*(1-.06f*RankAt(2))','S.Damage*=.80f;S.Radius*=1.35f','S.Cooldown*=.83f;S.Radius*=.92f'])assert(spell.includes(term),term)
const targets=source('BondRules.h').replace(/\s/g,'')
for(const term of ['Enemy==7||Enemy==15','Enemy==3||Enemy==17','Unlock=2,Master=4,Gate=3'])assert(targets.includes(term),term)
const js=page.split('<script>')[1].split('</script>')[0]
const fields={},listeners={}
function element(id){
 return {id,style:{setProperty(){}},dataset:{},addEventListener(k,fn){this[k]=fn},setAttribute(k,v){this[k]=v},closest(){return this}}
}
const form=[0,1,2].map(element),gift=[0,1,2].map(element)
const document={documentElement:element('root'),getElementById(k){return fields[k]??=element(k)},
 addEventListener(k,f){listeners[k]=f},querySelectorAll(s){return s==='[data-form]'?form:gift}}
const m=Function('document',js+';return {canticles,recasts,planChain,nodes,rules,setArtifact,bond,books,forms,gifts,stats,render,preset,gear,free,slots:()=>slots,pairId,restore,configure(i,l,a){school=i;level=l;arc=a}}')(document)
const click=(dataset,id='')=>listeners.click({target:{...element(id),dataset}})
const {books,bond,stats}=m
assert.equal(fields.moon.hidden,true)
assert.deepEqual(m.slots(),[6,7])
const cards=name=>Array.from(source(name).matchAll(/\{"([^"]+)","([^"]+)","([^"]+)","([^"]+)",([.\d]+),?/g),v=>v.slice(1))
const verses=Array.from(source('CanticleRules.h').matchAll(/\{"([^"]+)","([^"]+)","([^"]+)","([^"]+)",/g),v=>v.slice(1))
assert.equal(verses.length,8)
assert.deepEqual(m.canticles,verses)
assert.deepEqual(m.recasts,cards('RecastRules.h').map(row=>[...row.slice(0,3),Number(row[4])]))
const amounts=[8,12,10,12,10,8,14,12]
let plans=0
for(let a=0;a<8;a++)for(let b=0;b<8;b++)if(a!==b)for(const lead of [1,2,3,4,5,6])for(const end of [1,2,3,4,5,6]){
 const plan=m.planChain(a,b,lead,end)
 assert.equal(plan.lead,verses[a][2]);assert.equal(plan.finish,verses[b][0])
 assert.equal(plan.bonus,lead>=3);assert.equal(plan.master,end>=6)
 assert.deepEqual(plan.improved,[lead>=5,end>=5])
 assert.equal(plan.extra,(lead>=2?amounts[a]:0)+(end>=2?amounts[b]:0))
 plans++
}
assert.equal(plans,2016)
assert.match(fields['weave-cards'].innerHTML,/Noon Lance/)
click({},'weave-swap')
assert.deepEqual(m.slots(),[7,6])
assert.match(fields['weave-cards'].innerHTML,/Briar Choir/)
click({},'weave-swap')
console.log('PASS • 8 Recasts, 56 Canticle orders, '+plans+' rank combinations')
assert.equal(m.nodes.length,72)
assert.equal(m.rules.length,28)
assert.deepEqual(m.nodes,Array.from(source('SpellProgress.cpp').matchAll(/\{TEXT\("([^"]+)"\),TEXT\("([^"]+)"\)\}/g),v=>v.slice(1)).slice(0,72))
assert.deepEqual(m.rules,Array.from(source('Resonance.cpp').matchAll(/\{TEXT\("([^"]+)"\),TEXT\("([^"]+)"\),([\d.,f]+)\}/g),v=>[v[1],v[2],...v[3].replaceAll('f','').split(',').map(Number)]))
click({pair:'0'});click({school:'3'})
assert.equal(fields.moon.hidden,false)
click({},'bondEquip');assert.deepEqual(m.slots(),[3,1])
click({},'bondEquip');assert.deepEqual(m.slots(),[1,3])
click({form:'2'});click({gift:'2'});assert.equal(gift[2]['aria-pressed'],'true')
fields.gap.input({target:{value:4.9}});assert(!stats(3).pack.rush)
for(const v of [5,17.1,17.2,20]){
 fields.gap.input({target:{value:v}});assert.equal(stats(3).pack.rush,v<=17.1)
}
listeners.change({target:{id:'mk',value:2,min:1,max:14653}})
assert(gift[1].disabled&&gift[2].disabled);assert.equal(bond.choice[2],0)
click({school:'0'});assert(fields.moon.hidden)
for(let i=0;i<28;i++){click({pair:String(i)});assert.equal(m.pairId(),i)}
const near=(a,b)=>assert(Math.abs(a-b)<.000001*Math.max(1,b),a+' vs '+b)
let trees=0,traces=0
for(let k=0;k<8;k++)for(let mk=1;mk<=12;mk++)for(let c=0;c<3;c++){
 m.configure(k,1,false);const b=books[k];b.mk=mk;m.preset(b,c)
 assert.equal(m.free(b),0)
 const snapshot=b.r.join();m.restore(b);assert.equal(b.r.join(),snapshot)
 assert.equal(b.r[6+c],Number(mk>=8));trees++
}
const b=books[3]
for(let lv of [1,20,300,8000])for(let mk of [1,3,12,1400])for(let cat=0;cat<5;cat++)for(let f=0;f<3;f++)for(let g=0;g<3;g++)for(let gap of [4.9,5,17.1,17.2])for(let bell of [false,true])for(let arc of [false,true]){
 m.configure(3,lv,arc);b.mk=mk;b.cat=cat;b.grade=3;b.rank=7;m.preset(b,1)
 bond.form=f;bond.choice[f]=g;bond.bell=bell;bond.gap=gap
 const s=stats(3),p=s.pack,q=mk<3?0:g
 const [fang,frenzy,pact,hunt,split,scent]=b.r
 const base=50*(1+.08*fang)*(1-.15*split)*(1+.044*(lv-1))*(1+.06*Math.sqrt(mk-1))*1.285*[1,1.18,.92,1,1.12][cat]*(bell?.8:1)
 near(s.damage,base*[1,.72,.88][f]);near(s.cost,38*(1-.06*pact)*(arc?.85:1)*[1,1.1,.78,1,1][cat])
 near(s.cd,15*(arc?.8:1)*(cat===3?.83:1));near(s.interval,.78*(1-.06*frenzy));near(s.duration,10+2*hunt)
 near(s.reach,(19+2.5*scent)*(cat===3?.92:cat===4?1.15:1)*(bell?1.35:1))
 const rush=f===2&&gap>=5&&gap<=17.1
 assert.equal(p.rush,rush);near(p.event,s.damage+base*(rush?.55:f===1&&q===2?.75:0));near(p.after,s.damage+base*(rush&&q===2?.22:0))
 assert.equal(p.blocks,f===1?(q===1?4:3):0)
 near(p.wind,(bell?.44:.22)+(q===1&&f===0?.18:0))
 traces++
}
let samples=0
for(const id of [4,5,6,7])for(const level of [1,30,900])for(const arc of [false,true])for(const mk of [1,8,12,100])for(let cat=0;cat<9;cat++)for(const focus of [false,true])for(let col=0;col<3;col++){
 m.configure(id,level,arc)
 const b=books[id]
 b.mk=mk;b.cat=cat;b.grade=3;b.rank=7;m.preset(b,col);m.setArtifact(focus?id:-1)
 const [a,r,c,d,e,f]=b.r,mode=mk>=8&&col<2?col+1:0
 const s=stats(id),range=cat===4?1.15:cat===3?.92:1
 const scale=(1+.044*(level-1))*(1+.06*Math.sqrt(mk-1))*1.285*(cat===1?1.18:cat===2?.92:cat===4?1.12:1)
 assert.equal(s.mode,mode)
 near(s.cost,[32,36,34,32][id-4]*(1-.06*c)*(arc?.85:1)*(cat===1?1.1:cat===2?.78:1))
 near(s.cd,[9,14,13,15][id-4]*(1-(id===6?.07:.08)*d)*(arc?.8:1)*(cat===3?.83:1))
 near(s.ward,cat===4?4:0)
 if(id===4){
  near(s.damage,94*(1+.09*a)*(mode===2?.84:1)*scale*(focus?.86:1))
  near(s.reach,(290+55*r)/100*range);near(s.duration,focus?1.05:1.25)
  near(s.pull,focus?3.15:1.8);near(s.stun,.28+.12*f);near(s.distance,16+3.5*e)
 }else if(id===5){
  near(s.damage,58*(1+.08*a)*(mode===1?.62:mode===2?.80:1)*scale*(focus?.88:1))
  near(s.reach,(mode===1?390+65*r:2400+300*r)/100*range)
  near(s.duration,6+.8*f);near(s.interval,(mode===1?.70:.58)*(focus?.78:1))
  assert.equal(s.budget,8+2*e);assert.equal(s.count,2+e)
 }else if(id===6){
  near(s.damage,95*(1+.10*a)*scale*(focus?.82:1))
  near(s.reach,(310+36*r)/100*range*(focus?1.30:1));near(s.duration,6.5+1.2*f);near(s.distance,focus?6.5:17.5)
  assert.equal(s.count,3+e)
 }else{
  near(s.damage,138*(1+.09*a)*(mode===1?.75:1)*scale*(focus?.8:1))
  near(s.reach,(33+8*r)/100*range);near(s.interval,1.16*(1-.12*f)*(focus?.63:1));near(s.duration,8.5);near(s.distance,82)
  assert.equal(s.count,2+e)
 }
 samples++
}
m.setArtifact(3);assert.equal(bond.bell,true)
m.setArtifact(5);assert.equal(bond.bell,false)
for(const i of [0,1,2]){
 m.setArtifact(-1);const old=stats(i)
 m.setArtifact(i);const v=stats(i)
 near(old.damage*[.85,1.2,1][i],v.damage);near(old.reach*[1.3,.8,.7][i],v.reach)
}
console.log('PASS • 7 exact portraits, 28 reactions, 72 skills, '+trees+' trees, '+traces+' pack combinations, '+samples+' gear combinations')
