const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path'),vm=require('node:vm');
const page=fs.readFileSync(path.join(__dirname,'../Previews/Workshop.html'),'utf8');
const source=page.split('<script>')[1].split('</script>')[0];
assert(!/(https?:|fetch\(|localStorage|sessionStorage|indexedDB)/.test(page));
const ids=[...page.matchAll(/\bid="(\w+)"/g)].map(m=>m[1]);
assert.equal(ids.length,new Set(ids).size);
let faces=0;
const ctx={
 clearRect(){faces=0},beginPath(){},lineTo(x,y){assert(x>0&&x<980&&y>0&&y<268)},
 closePath(){},fill(){faces++},stroke(){}
};
function node(){
 return {children:[],disabled:false,selectedIndex:0,width:980,height:268,
  textContent:'',getContext:()=>ctx,append(n){this.children.push(n)},
  add(n){this.append(n)},replaceChildren(){this.children=[]},setAttribute(k,v){this[k]=v}};
}
function Option(text,value){this.text=text;this.value=value}
const dom=Object.fromEntries(ids.map(id=>[id,node()]));
const document={getElementById(k){assert(dom[k],k);return dom[k]},createElement:node};
vm.runInNewContext(source+String.raw`
 assert.equal(guns.length,1400);assert.equal(curve.length,6);assert.equal(el('gun').children.length,1277);
 assert.equal(state.level,968);assert.equal(state.gun,336);
 choose(479);assert.equal(state.gun,336);
 assert.equal(families.length,168);assert.equal(art.length,171);assert.equal(el('frame').children.length,169);
 assert.equal(families.slice(43,47).join('/'),'Bobbin/Ratchet/Accord/Shrike');
 const click=(key,i)=>el(key).children[i].onclick();
 const trial=i=>{el('trial').selectedIndex=i;el('trial').onchange()};
 const action=id=>el(id).onclick();
 const name=id=>el(id).value=id;
 assert.equal(state.sparks,12);action('buy');assert.equal(state.sparks,0);
 const first=gear().active;action('restore');assert.equal(gear().active,gear().original);
 action('buy');assert.equal(gear().active,first);assert.equal(state.sparks,0);
 el('gun').value=0;el('gun').onchange();assert.equal(gear().learned.length,0);
 el('gun').value=336;el('gun').onchange();assert.equal(gear().active,first);
 trial(4);assert.equal(state.level,1200);assert.equal(el('gun').children.length,1400);
 assert.equal(families.slice(53,67).join('/'),'Mainspring/Turnstile/Crosstie/Palisade/Gannet/Killick/Snowline/Thresher/Fulmar/Catspaw/Polestar/Cutwater/Helmsman/Shearwater');
 for(const g of guns){
  choose(g.id);
  assert(faceCount()>200);assert.equal(el('conduit').hidden,g.m<39);
  if(g.m>=47){
   assert(el('conduit').textContent.includes(g.dungeon>=0?g.perk:'Temper 5'));
   assert.equal(lastModel,g.art);
  }else if(g.m>=43)assert(el('conduit').textContent.includes('Drill reward'));
  else if(g.m>=39){
   for(const k of available(gear())){
    selected=k;render();
    const pair=[[4,5],[0,7],[1,3],[2,6]][g.m-39];
    const expected=pair.includes(k)||pair.includes(gear().primary)?'0.80':'0.60';
    assert(el('conduit').textContent.includes(expected+' s selected'));
   }
  }
  assert.equal(el('options').children.length,6);
  const q=gear();
  assert(!available(q).includes(q.primary)&&!available(q).includes(q.original));
  for(let i=0;i<6;i++)assert(!el('options').children[i].textContent.includes('NaN'));
 }
 const current=gear().active;
 for(let choice=0;choice<3;choice++){
  el('quality').selectedIndex=choice;el('quality').onchange();
  assert.equal(gear().value,26+2*choice);assert.equal(gear().active,current);
  assert(el('roll').textContent.includes(['Polaris','Aurum','Aurora'][choice]));
 }
 const family=m=>{el('frame').value=m;el('frame').onchange()};
 for(let m=0;m<168;m++){
  family(m);assert.equal(guns[state.gun].m,m);
  assert.equal(el('gun').children.length,guns.filter(g=>g.m===m).length);
  assert(el('gun').children.every(o=>guns[o.value].m===m));
  if(m>=26){assert.equal(el('gun').children.length,(m>=67&&m<91)||(m>=134&&m<142)?9:m>=47?8:m>=39?16:m>=35?12:8);assert.equal(el('behavior').textContent,guns[state.gun].behavior)}
 }
 family(-1);assert.equal(el('gun').children.length,1400);
 trial(1);
 assert(el('gun').children.length<1400);assert.equal(state.level,30);
 const beginner=state.gun;choose(183);assert.equal(state.gun,beginner);
 for(let m=26;m<30;m++){family(m);assert.equal(el('gun').children.length,m===60?1:2);assert(el('gun').children.every(o=>guns[o.value].level<=30))}
 click('tiers',5);assert(el('queue').disabled);action('queue');assert.equal(state.scheduled,0);
 click('tiers',1);action('queue');assert.equal(state.scheduled,1);assert.equal(state.active,0);
 for(let i=0;i<8;++i)action('dupe');
 action('objective');action('objective');assert.equal(state.sparks,16);
 action('clear');assert.equal(state.active,1);assert.equal(state.sparks,16);
 action('clear');assert.equal(state.sparks,19);assert.equal(state.dupes,0);assert(!state.claimed);
 trial(2);
 click('tiers',1);action('lower');assert(state.forfeit);assert.equal(state.active,1);
 click('tiers',5);action('queue');action('clear');assert.equal(state.sparks,24);
 action('clear');assert.equal(state.sparks,35);
 state.sparks=limit-1;render();action('objective');assert.equal(state.sparks,limit);assert(el('log').textContent.includes('+1 Spark.'));
 action('dupe');assert.equal(state.dupes,0);assert.equal(el('bounty').textContent,'+0');
 action('clear');assert(el('log').textContent.includes('+0 Sparks'));assert.equal(state.sparks,limit);
 action('buy');action('dupe');assert.equal(state.sparks,limit-11);
 trial(1);assert.equal(state.level,30);
 for(let m=67;m<168;m++){
  let visible=guns.filter(g=>g.m===m&&g.level<=30);
  assert.equal(el('frame').children.some(o=>+o.value===m),!!visible.length);
  if(!visible.length)continue;
  family(m);assert.equal(el('gun').children.length,visible.length);
  assert(el('gun').children.every(o=>guns[o.value].level<=30&&o.text.includes(guns[o.value].style)));
 }
 for(let m=61;m<67;m++){
  family(m);assert.equal(el('gun').children.length,m<64?2:1);
  assert(el('gun').children.every(o=>guns[o.value].level<=30&&o.text.includes(guns[o.value].style)));
 }
 for(let m=53;m<61;m++){
  family(m);assert.equal(el('gun').children.length,m===60?1:2);
  assert(el('gun').children.every(o=>guns[o.value].level<=30&&o.text.includes(guns[o.value].style)));
 }
 for(let m=30;m<35;m++){family(m);assert.equal(el('gun').children.length,m===34?1:2);assert(el('gun').children.every(o=>guns[o.value].level<=30))}
 assert(el('qualityRow').hidden);
 for(let m=47;m<53;m++){family(m);assert.equal(el('gun').children.length,m<=49?2:1)}
 for(let m=43;m<47;m++){family(m);assert.equal(el('gun').children.length,m===43?3:2);assert(el('gun').children.every(o=>guns[o.value].level<=30))}
 for(let m=39;m<43;m++){family(m);assert.equal(el('gun').children.length,m<=41?2:1);assert(el('gun').children.every(o=>guns[o.value].level<=30))}
 for(let m=35;m<39;m++){family(m);assert.equal(el('gun').children.length,m===60?1:2);assert(el('gun').children.every(o=>guns[o.value].level<=30))}
 trial(0);family(28);const purchased=state.gun;action('buy');assert.equal(gear().learned.length,1);
 family(29);assert.equal(gear().learned.length,0);family(28);assert.equal(state.gun,purchased);assert.equal(gear().learned.length,1);
 trial(3);const old=JSON.stringify(state);
 for(const id of ['dupe','queue','lower','clear','objective','buy','restore']){assert(el(id).disabled);action(id)}
 assert.equal(old,JSON.stringify(state));
 trial(0);assert.equal(state.sparks,12);assert.equal(gear().learned.length,0);
`,{assert,Option,document,faceCount:()=>faces});
console.log('Passed 1400 weapon previews across 168 families, Vector, Kiln and Glassworks level gates, capped payouts, six valid choices each, 5 trials, tier locks, downshift, Sparks, restore, practice and reset.');
