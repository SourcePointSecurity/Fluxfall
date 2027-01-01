// Run with node crew_test.cjs. No browser, engine or dependency installation.
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto');
const staged=path.basename(__dirname)==='Planner';
const read=f=>fs.readFileSync(path.join(__dirname,f),'utf8');
const page=read(staged?'Crew.html':'../Previews/Crew.html');
const gameFile=name=>read((staged?'../Runtime':'..')+'/Source/Flux/'+name).replace(/^\ufeff/,'').replace(/\r\n?/g,'\n');
const body=id=>page.split('id="'+id+'">')[1].split('</script>')[0];
new Function(body('app'));
const model=Function(body('model')+';return {crew,snap,utility,open,build,preset,plans,preview,budget,requires,talent,payout,hashes,simulate,tempo,releaseLimit,targetLimit,training,activeBoard,trainBudget,recipe,clean,spent,routeTo,trainingNode,trainingGains,castShield}')();
const {crew,snap,utility,open,build,preset,plans,preview,budget,requires,talent,payout,hashes,simulate,tempo,releaseLimit,targetLimit,training,activeBoard,trainBudget,recipe,clean,spent,routeTo,trainingNode,trainingGains,castShield}=model;
assert.deepEqual(Object.keys(hashes).sort(),['CrewPanel.cpp','CrewRules.h','FireflyRules.h','Hero.h','OperatorData.inl','OperatorRules.h','OperatorShapes.h','PathCatalog.h','PathRules.h','PathTree.h','SunprintRules.h','TalentDeck.cpp','TalentRules.h']);
for(const [name,hash] of Object.entries(hashes))assert.equal(hash,crypto.createHash('sha256').update(gameFile(name)).digest('hex'),'regenerate after changes to '+name);
assert(!/\b(fetch|localStorage|sessionStorage|XMLHttpRequest)\b|https?:\/\//.test(page));
const art=JSON.parse(body('portraits'));
const movies=JSON.parse(body('pilotFilms'));
assert.equal(movies.length,60);assert.equal(new Set(movies.map(m=>m[2])).size,60);
for(const [i,row] of movies.entries()){
 assert.equal(row[3],'CrewMedia/pilot'+String(i).padStart(2,'0')+'.mp4');
 const data=fs.readFileSync(path.join(__dirname,staged?'':'../Previews',row[3]));
 assert.equal(crypto.createHash('sha256').update(data).digest('hex'),row[2]);
 assert.equal(data.slice(4,8).toString(),'ftyp');
}
assert.equal(crew.length,60);
assert.deepEqual(crew.slice(0,22).map(c=>c.name),['VEGA','MOSS','LUX','FLINT','NYX','SOL','ROOK','IRIS','TERN','BRIAR','LYRA','BERYL','ECHO','FERRIS','KORA','VALE','JUNO','CAIRN','RILL','ORRIS','SURI','KEST']);
assert.deepEqual(crew.slice(18,22).map(c=>c.power),['Foxfire','Peal','Sunprint','Ramjet']);
assert.deepEqual(crew.slice(18,22).map(c=>c.path.power),['Cinder trail','Overtone','Daymark','Breakout']);
assert.equal(new Set(art).size,crew.length);
assert.equal(plans.length,crew.length);
// Independent path reference, including the original malformed-code sweep
// and every write and clear from Flux.Slipstream.Paths.Branches.
const {pathRules,cleanPath,pathPicks,editPath,suggestedPath}=Function(body('model')+';return {pathRules,cleanPath,pathPicks,editPath,suggestedPath}')();
const levels=[1,2,7,8,17,18,950],tag=0x2D00;
assert.deepEqual(pathRules,{tag,weights:[1,3,9],level:[2,8,18,2],order:[0,3,1,2]});
assert.deepEqual([...page.matchAll(/<label>(Opening|Action|Style|Finish) · LV (\d+)<select id="route(\d)"/g)].map(m=>m.slice(1)),
 [['Opening','2','0'],['Action','2','3'],['Style','8','1'],['Finish','18','2']]);
const decoded=(raw,lv)=>{
 const flagged=raw>=tag&&raw<tag+27,base=flagged?raw-tag:raw;
 if(lv<2||base<0||base>26||base%3===0)return [0,0,0,0];
 return [base%3,lv>=8?Math.floor(base/3)%3:0,lv>=18?Math.floor(base/9):0,flagged?2:1];
};
const encoded=([a,b,c,d])=>a?a+3*b+9*c+(d===2?tag:0):0;
let legal=0,writes=0;
for(let raw=-2048;raw<=tag+2048;raw++){
 const active=decoded(raw,18)[0]!==0;
 if(active)legal++;
 for(const level of levels){
  const rows=decoded(raw,level);
  assert.equal(cleanPath(raw,level),encoded(rows));
  assert.deepEqual(pathPicks(raw,level),rows);
  if(!active)continue;
  for(let slot=0;slot<8;slot++)for(const clear of [false,true]){
   const k=slot>>1,expected=rows.slice();
   if(level>=[2,8,18,2][k]&&(!k||rows[0])){
    expected[k]=clear?0:(slot&1)+1;
    if(k===3&&!expected[3])expected[3]=1;
   }
   const value=editPath(raw,level,k,clear?0:(slot&1)+1);
   assert.equal(value,encoded(expected));
   assert.equal(cleanPath(value,level),value);
   writes++;
  }
 }
}
assert.equal(legal,36);assert.equal(writes,4032);
const nativeRoutes=[...gameFile('PathTree.h').matchAll(/\{\{(\d),(\d),(\d)\},\{(\d),(\d),(\d)\},TEXT\("([^"]+)"\)/g)];
const nativeAlternates=[...gameFile('PathCatalog.h').matchAll(/\{TEXT\("([^"]+)"\),TEXT\("([^"]+)"\),TEXT\("([^"]+)"\),TEXT\("([^"]+)"\)\}/g)];
assert.equal(nativeRoutes.length,crew.length);assert.equal(nativeAlternates.length,crew.length);
let suggestions=0;
for(let h=0;h<crew.length;h++){
 const c=crew[h].path,alt=nativeAlternates[h];
 assert.deepEqual(c.choices[6],[c.power,c.effect]);
 assert.deepEqual(c.choices[7],[alt[1],alt[3]+' '+alt[4]]);
 assert.deepEqual(c.summary,[nativeRoutes[h][7],alt[2]]);
 for(const side of [0,1]){
  const i=1+side*3;
  const raw=encoded([...nativeRoutes[h].slice(i,i+3).map(Number),side+1]);
  assert.equal(c.suggest[side],raw);
  for(const level of levels){
   assert.equal(suggestedPath(h,side,level),encoded(decoded(raw,level)));
   suggestions++;
  }
 }
}
assert.equal(suggestions,60*14);
console.log('Verified '+legal+' legal paths, '+writes+' writes and clears, 60 alternate powers and '+suggestions+' native suggestion boundaries.');
const near=(a,b,why='')=>assert.ok(Math.abs(a-b)<1e-5,why+' '+a+' vs '+b);
let builds=0,checks=0,casts=0;
for(let h=0;h<crew.length;h++){
 const hero=crew[h];
 const file=(h<12?'Keel':'')+hero.name[0]+hero.name.slice(1).toLowerCase()+'.png';
 const img=(staged?['../Runtime/','../../../']:['../']).map(root=>path.join(__dirname,root,'Content/Portraits',file)).find(p=>fs.existsSync(p));
 assert.ok(img,file);assert.equal(art[h],'data:image/png;base64,'+fs.readFileSync(img).toString('base64'));
 assert.equal(hero.talents.length,6);assert.equal(hero.options.length,6);
 for(let i=0;i<2;i++){
  const p=preset(h,i);assert.equal(p.order.length,9);
  const r=[0,0,0,0,0,0];
  for(const idx of p.order){
   assert(open(r,idx)&&r[idx]<2,'Invalid preset '+hero.name+' '+plans[h][3+i][0]+' node '+idx);
   r[idx]++;
  }
  for(let n=0;n<=20;n++){
   const q=build(p,n);
   assert.equal(q.left,0);assert.equal(q.order.length,Math.min(9,n+1));
   for(let j=0;j<3;j++)assert.equal(q.choices[j],n>=3*j+3?p.choices[j]:0);
   const s=snap(h,q.r,p.choices,n);
   assert.equal(s.Mode,q.choices[2]);
   for(const pair of preview(h,s,q.r,20,200))assert(!/undefined|NaN|Infinity/.test(pair[1]));
   builds++;
  }
 }
 // Independent power reference, all 3^6 rank vectors, including non-purchasable states
 // for formula checks, plus base and both power modes. No C++ compilation required.
 for(let v=0;v<729;v++)for(let m=0;m<3;m++){
  const r=Array.from({length:6},(_,i)=>Math.floor(v/3**i)%3);
  const [z,a,b,c,d,e]=r,s=snap(h,r,[1,2,m],9);
  const choose=(x,y,w)=>[x,y,w][m];
  near(s.Cooldown,22-2*z);
  if(h>=22){
   const p=crew[h].drive,mode=p.Modes[m];
   const xs=(key,obj)=>Object.hasOwn(obj,key)?obj[key]:1;
   const gap=p.Interval*(1-.09*c)*xs(mode,{Long:1.08,Heavy:1.17,Drive:.77});
   const strikes=p.Pulses+d+Number(mode==='Long');
   const hit=(1+.14*b)*xs(mode,{Focus:1.31,Wide:.8,Drive:.86,Long:.89,Heavy:1.22,Aegis:.79,Restore:.81,Capacitor:.83,Point:1.26});
   near(s.Range,p.Reach*xs(mode,{Point:.8,Reach:1.35}));
   near(s.Radius,p.Radius*(1+.12*a)*xs(mode,{Focus:.72,Wide:1.37,Reach:.88}));
   near(s.Hit,hit);near(s.Shots,strikes);near(s.Interval,gap);near(s.Duration,p.Charge+gap*(strikes-1)+.27);
   assert.equal(s.Targets,p.Targets);assert.equal(s.Capacity,['Eclipse','Glass','Catch','Breakwater','Convoy'].includes(p.Form)?Math.min(7,Math.max(3,strikes+1)):0);
   for(const n of [0,1,strikes-1,strikes,100]){
    const x=simulate(s,200,200,55,n,12,0),landed=Math.min(n,strikes);
    const center=xs(p.Form,{Scissor:1.54,Bell:1.31});
    near(p.Center,center);near(p.Charged,xs(p.Form,{Glass:1.46,Breakwater:1.42,Convoy:1.27}));
    near(x.hits,p.Targets*landed);near(x.damage,p.Force*11*hit*center*p.Targets*(landed+(landed===strikes?p.Finish-1:0)));
    near(x.gain,Math.min(15,landed*200*((p.Effect==='Veil'?.015*(1+e):0)+(mode==='Aegis'?.025:0))));
    near(x.mana,landed*((p.Effect==='Siphon'?2+e:0)+(mode==='Capacitor'?3:0)));
    near(x.mend,landed*200*((p.Effect==='Mend'?.026+.01*e:p.Effect==='Repair'?.012+.01*e:0)+(mode==='Restore'?.015:0)));
   }
  }
  switch(h){
  case 0: near(s.Duration,choose(6,4,8)+d);near(s.ShotInterval,choose(.78,.66,.9));break;
  case 1: near(s.Duration,7+d);near(s.Shield,choose(0,.32+.02*b,0));near(s.Regen,choose(.085,.035,.11+.005*b));break;
  case 2: near(s.Radius,choose(1,.75,1.28));near(s.Hit,choose(1,1.3,.65));break;
  case 3: near(s.Duration,choose(7,5,9)+d);near(s.Hit,choose(1,1.25,.8));break;
  case 4: near(s.Dash,choose(2840,0,3550));near(s.Mark,choose(5,8,3)+a);break;
  case 5: near(s.Duration,8+c);near(s.Range,choose(2200,1600,3000)+400*e);near(s.Interval,.56*(1-.12*a)*choose(1,.8,1.2));break;
  case 6: near(s.Duration,7+d);near(s.Radius,choose(1,.75,1.3));near(s.Hit,choose(1,1.5,.65));break;
  case 7: near(s.Duration,5+d);near(s.Radius,choose(1,.7,1.25));near(s.Hit,choose(1,1.4,.7));break;
  case 8: near(s.Lift,740+55*a);near(s.Dash,(880+95*b)*choose(1,1,.75));near(s.Control,.62+.09*c);near(s.Radius,(440+70*d)*choose(1,1,1.25));near(s.Stun,(.55+.15*e)*choose(1,0,2));near(s.Mag,choose(0,.3+.05*d,0));near(s.Mana,choose(0,10+2*e,0));break;
  case 9: near(s.Range,1000+200*a);near(s.Radius,540+80*b);near(s.Duration,8+d);near(s.Interval,2);near(s.Shield,choose(.045+.01*c,.09+.02*c+.005*e,0));near(s.Mana,choose(6+2*e,0,6+2*e));near(s.Stun,choose(0,0,.45+.05*c));assert.equal(Math.floor(s.Duration/s.Interval),d===2?5:4);break;
  case 10:
    near(s.Range,3400+500*a);near(s.Duration,6+.5*d);
    assert.equal(s.Targets,choose(4+c,1,7+c));assert.equal(s.Shots,choose(1,3+c,1));
    near(s.Stun,(.35+.15*e)*choose(1,1,2));near(s.Hit,(1+.18*b)*choose(1,.90,.60));
    for(const n of [-1,0,1,4,9,15])for(const level of [1,71,600]){
     const x=payout(s,level,100,0,n),k=Math.min(s.Targets,Math.max(0,n));
     near(x.damage,k*s.Shots*(90+level*4.3)*s.Hit);assert.equal(x.gain,0);near(x.stun,k?s.Stun:0);
    }
    break;
  case 12:case 13:{
    const echo=h===12;
    if(echo){
     near(s.Range,2600+400*a);near(s.Hit,(1+.15*b)*choose(1,1.45,.65));near(s.Shots,choose(5,3,7)+c);
     near(s.Duration,choose(4,2.6,5.4));near(s.Interval,choose(.47,.44,.47));near(s.Stun,(.15+.08*d)*choose(1,1,2));near(s.Shield,.03+.02*e);
    }else{
     near(s.Range,2300+350*a);near(s.Hit,(1+.17*b)*choose(1,1.4,.75));near(s.Targets,choose(4,2,6)+c);
     near(s.Duration,5.6);near(s.Radius,1100+200*d);near(s.Stun,(.32+.11*e)*choose(1,1,1.7));near(s.Shield,choose(0,.13,0));
    }
    for(const n of [-1,0,1,3,20])for(const shield of [0,42,83])for(const alt of [true,false]){
     const x=payout(s,200,200,shield,n,alt),k=Math.max(0,Math.min(echo?(alt?Math.ceil(s.Shots/2):s.Shots):s.Targets,n));
     near(x.damage,k*(echo?616:880)*s.Hit*(echo&&alt?.45:1));near(x.stun,k?s.Stun*(echo&&alt?.45:1):0);
     near(x.gain,k&&(echo||alt)?Math.max(0,Math.min(50-shield,200*s.Shield)):0);
    }
    break;
   }
     case 14:{
    near(s.Duration,choose(1.8,.82,2.4)+.12*d);near(s.Range,1080+180*a);near(s.Mark,.31+.09*c);
    near(s.Stun,.32+.12*e);near(s.Radius,choose(56,30,81));near(s.Capacity,choose(3,1,5));near(s.Targets,choose(5,1,8));
    for(const n of [-1,0,1,2,3,5,8])for(const hit of [true,false]){
      const x=payout(s,200,100,0,n,hit),k=Math.max(0,Math.min(n,s.Capacity));
      const strike=825*(1+.15*b)*(1+.48*k+(k&&hit?.42:0))*choose(1,k?1.7:1,.68);
      near(x.n,k);near(x.damage,strike);near(x.execute,strike*choose(1,1.25,1));
    }
    break;
   }
   case 15:{
    near(s.Duration,choose(5.6,7.2,3.6));near(s.Range,1350+200*a);near(s.Shots,choose(7,9,8));
    near(s.Interval*s.Shots,s.Duration);near(s.Targets,3+d);near(s.Stun,.12);near(s.Radius,choose(190,275,145)+30*c);
    for(const n of [0,1,4,12])for(const hit of [true,false])for(const shield of [0,22,90]){
     const x=payout(s,200,100,shield,n,hit);
     near(x.damage,Math.min(n,s.Shots)*341*(1+.15*b)*choose(1,.7,1.05));
     near(x.gain,hit&&m!==2?Math.max(0,Math.min(25-shield,10+2.5*e)):0);
     near(x.mana,hit&&m===2?20+5*e:0);
    }
    break;
   }
   case 16:{
    near(s.Duration,1.6);near(s.Range,1800+300*a);near(s.Radius,choose(135,90,235)+22*c);
    near(s.Capacity,3+d);near(s.Mark,.12+.04*e);near(s.Targets,choose(3,1,6));
    near(s.Hit,(1+.14*b)*choose(1,1.4,.70));
    for(const n of [-1,0,1,3,9])for(const both of [true,false]){
     const x=payout(s,200,100,0,n,both);
     const first=814*s.Hit,back=first*(1+Math.min(Math.max(n,0),3+d)*(.12+.04*e));
     near(x.back,back);near(x.damage,both?first+back:back);
    }
    break;
   }
   case 17:{
    near(s.Range,2350+300*a);near(s.Radius,choose(300,225,410)+40*c);
    near(s.Shots,3+d);near(s.Interval,1.55);near(s.Duration,1.6*(4+d));near(s.Targets,choose(4,3,6));
    near(s.Mark,m===2?0:2+.45*e);near(s.Control,choose(.12,.24,0));near(s.Capacity,choose(1,2,0));
    near(s.Stun,m===2?.8+.15*e:0);near(s.Hit,(1+.13*b)*choose(1,1.15,.7));
    for(const n of [-1,0,3,6]){
     const x=payout(s,200,100,0,n);
     near(x.single,583*s.Hit);near(x.damage,x.single*Math.min(Math.max(n,0),3+d));
    }
    break;
   }
   case 18:case 19:case 20:case 21:{
    if(h===18){
     near(s.Range,1600+300*a);near(s.Hit,(1+.16*b)*choose(1,1.35,.5));near(s.Capacity,4+c);
     near(s.Duration,5.4+.6*d-(m===1?1:0));near(s.Radius,500+60*e);near(s.Targets,6);
     near(s.Mana,m===2?3:0);near(s.Shield,m===2?.14:0);
    }else if(h===19){
     near(s.Range,2100+200*a);near(s.Hit,(1+.15*b)*choose(1,1.6+.1*e,.65));
     near(s.Mark,(m===1?.18:.26)+.045*c);near(s.Shots,4+d);near(s.Targets,choose(2+e,1,4+e));
     near(s.Radius,35);near(s.Interval,1.4);near(s.Duration,1.4*(4+d)+.9);
     for(const t of [.5,1.16,1.17,1.5,2.16,2.17,4]){
      const beat=Math.max(1.4,Math.min(t+.24,2.4)),cast=tempo(s,t);
      near(cast.Interval,beat);near(cast.Duration,(4+d)*beat+.9);
     }
    }else if(h===20){
     near(s.Range,2300+300*a);near(s.Hit,(1+.14*b)*choose(1,1.2,.7));
     near(s.Interval,.88-.08*c);near(s.Duration,6+.8*d);near(s.Capacity,2+e);
     near(s.Radius,600);near(s.Targets,m===2?2:1);
    }else{
     near(s.Range,(m===1?800:1100)+150*a);near(s.Hit,(1+.14*b)*choose(1,1.35,.7));
     near(s.Dash,800-100*c);near(s.Duration,6.2+.9*d);near(s.Radius,38+4*e);
     near(s.Interval,.8);near(s.Targets,m===1?2:3);near(s.Shield,m===2?.03:0);
    }
    // Count actual eligible release slots on a millisecond timeline.
    let slots=0;
    if(h>=20)for(let ms=0;ms<Math.round(s.Duration*1000);ms+=Math.round(s.Interval*1000))slots++;
    else slots=h===18?s.Capacity:s.Shots;
    assert.equal(releaseLimit(s),slots);
    for(const count of [-1,0,1,4,99])for(const visible of [0,1,5,12])for(const spells of [0,1,2]){
     const shield=[0,44,90][spells],x=simulate(s,200,200,shield,count,visible,spells);
     const n=Math.min(slots,Math.max(0,count)),targets=h===20&&m!==1&&spells?s.Targets+1:s.Targets;
     assert.equal(targetLimit(s,spells),targets);
     const foes=Math.min(visible,targets);
     near(x.n,h>=20&&!foes?0:n);near(x.foes,foes);
     if(h===18){
      near(x.single,990*s.Hit*(1+.08*n));near(x.damage,foes*x.single);near(x.mana,n*s.Mana);
      near(x.gain,m===2?Math.min(28,Math.max(0,50-shield)):0);
     }else if(h===19){
      near(x.base,495*s.Hit);near(x.damage,foes*x.base*(1+n));near(x.mana,0);near(x.gain,0);
     }else if(h===20){
      let hits=0,total=0,bright=0,one=0;
      for(let j=0;j<n&&visible;j++){
       const lit=j<(2+e)*spells,strike=297*s.Hit*(lit?1.4:1);
       const landed=Math.min(visible,s.Targets+Number(lit&&m!==1));
       hits+=landed;total+=strike*landed;one+=strike;if(lit)bright++;
      }
      near(x.bright,bright);near(x.damage,total);near(x.hits,hits);near(x.single,one);
     }else{
      near(x.damage,n*foes*396*s.Hit);near(x.travel,Math.max(0,x.n-1-spells)*(800-100*c));
      near(x.gain,m===2?Math.min(6*x.n,Math.max(0,50-shield)):0);
     }
     casts++;
    }
    break;
   }
   case 11:
    near(s.Duration,6+d);near(s.Radius,260+45*a);near(s.Range,950+100*a);
    near(s.Capacity,5+2*c+(m===2?3:0));near(s.Hit,(1+.18*b)*choose(1,0,1.4));
    near(s.Shield,m===1?.035+.0075*b:0);near(s.Stun,.6+.2*e);
    for(const n of [-1,0,1,3,12,44])for(const shield of [0,20,81,200]){
     const x=payout(s,104,200,shield,n),k=Math.max(0,Math.min(s.Capacity,n));
     near(x.damage,k*(36+1.75*104)*s.Hit);near(x.gain,Math.min(Math.max(0,80-shield),k*200*s.Shield));
     near(x.stun,k?s.Stun:0);
    }
    break;
  }
  checks++;
 }
}
for(const n of [-3,0,1,2,3,5,6,8,9,10,300]){
 assert.equal(budget(n),Math.max(1,Math.min(n+1,9)));
 for(let a=0;a<=2;a++)for(let b=0;b<=2;b++)for(const speed of [0,39,40,299,300,301])for(const shield of [0,40,49,50,100]){
  const u=utility(snap(9,[],[a,b,1],n),speed,shield,200);
  near(u.Mana,n>=3&&a===1?15:0);near(u.Recovery,n>=3&&a===2?1.5:0);
  near(u.Shield,n>=6&&b===2&&speed<40?Math.min(14,Math.max(0,50-shield)):0);
  near(u.DashReduction,n>=6&&b===1&&speed>=300?2:0);
 }
}
assert.match(talent(8,4,1),/magazine/);assert.match(talent(1,2,2),/0.5%/);
assert.match(talent(9,5,1),/shield/);assert.match(talent(9,3,2),/stun/);
assert.match(talent(10,3,1),/strike/);assert.match(talent(10,5,2),/stun/);assert.match(talent(11,2,1),/shield/);
console.log('Verified '+crew.length+' portraits, '+builds+' preset budgets, '+checks+' rank/mode snapshots, '+casts+' additional cast simulations and 2970 utility boundaries.');
// Operator training is independent of the six two-rank core talents.
assert.deepEqual(training.gates,[0,1,2,3,4,6,8,10,14,20]);
assert.deepEqual(training.lanes,['Signature','Safety','Momentum']);
assert.equal(training.nodes.length,15);assert.equal(new Set(crew.map(c=>c.signature[0])).size,crew.length);
const signatures=[
 {DashCD:1.2,Pulse:3},{Mana:16,Pet:2.5},{Pulse:2.5,Load:.2},{Pair:1.5,Load:.25},
 {Guard:.1,Mana:15},{Pair:2,DashCD:1},{Mend:.06,Load:.2},{Pet:2,Pair:1.8},
 {Pulse:3,Mana:12},{Mend:.05,Pet:3},{Mana:18,Pair:1},{Heal:2,Pulse:3},
 {Load:.35,DashCD:1},{Guard:.09,Pulse:3},{Heal:2,Load:.25},{Guard:.1,Pair:1.5},
 {Mend:.05,DashCD:1.5},{Guard:.09,Pet:2.5},{Mana:12,Load:.3},{Pair:2,Pulse:1.75},
 {Guard:.09,Load:.25},{DashCD:1.2,Pet:3},
 {Load:.25,DashCD:1.3},{Guard:.09,Pulse:3},{Mana:15,Pet:2.5},{Mana:15,Load:.25},
 {Guard:.09,Load:.25},{DashCD:1.3,Pet:2.5},{Guard:.09,Mend:.05},{Load:.25,Heal:2},
 {Mana:15,Pulse:3},{DashCD:1.3,Pulse:3},{Mana:15,Pair:1.6},{Guard:.09,DashCD:1.3},
 {Guard:.09,Heal:2},{Load:.25,Pet:2.5},{Load:.25,Pair:1.6},{DashCD:1.3,Pair:1.6},
 {Pet:2.5,Mend:.05},{Heal:2,Mend:.05},{Guard:.09,Mana:15},{Pulse:3,Pet:2.5},
 {DashCD:1.3,Mend:.05},{Load:.25,Pulse:3},{Pulse:3,Heal:2},{DashCD:1.3,Heal:2},
 {Heal:2,Pair:1.6},{Mend:.05,Pair:1.6},
 {Mana:15,Pulse:3},{Guard:.09,Heal:2},{Mend:.05,Pulse:3},{Load:.25,Mana:15},
 {Guard:.09,Pet:2.5},{DashCD:1.3,Mana:15},{Guard:.09,Load:.25},{DashCD:1.3,Heal:2},
 {Pet:2.5,Pair:1.6},{Mend:.05,Mana:15},{Load:.25,Pet:2.5},{Pair:1.6,Pulse:3}
];
for(let h=0;h<crew.length;h++){
 assert.deepEqual(trainingNode(h,12),crew[h].signature);
 assert.deepEqual(trainingGains(h,1<<12),signatures[h]);
}
assert.deepEqual(trainingGains(18,recipe(0,10)),{Mana:17,Mend:.03,DashCD:.6,Guard:.06,Pulse:1.75,Load:.3});
near(trainingGains(19,recipe(0,10)).Pulse,3.5);
near(trainingGains(20,recipe(0,10)).Guard,.09);
near(trainingGains(21,recipe(1,10)).Guard,.15);
near(trainingGains(21,recipe(1,10)).Mend,.07);
near(trainingGains(20,recipe(2,10)).Pair,2.25);
for(const [h,floor] of [[1,85],[6,68],[18,0],[20,0]]){
 const r=[0,0,2,0,0,0],s=snap(h,r,[0,2,0],20);
 for(const current of [0,22,50,90]){
  const u=utility(s,0,current,200),g=trainingGains(h,recipe(1,10));
  near(castShield(h,s,r,200,current,u,g),Math.max(floor,current+Math.min(14,Math.max(0,50-current)),30));
 }
}
let routes=0,cleaned=0;
for(let n=-1;n<25;n++)for(let lane=0;lane<3;lane++){
 const allowed=trainBudget(n),bits=recipe(lane,allowed);
 assert.equal(allowed,training.gates.filter(i=>i<=n).length);
 assert.equal(clean(bits,allowed),bits);assert.equal(spent(bits),allowed);
 assert.equal(activeBoard({bits:0,lane},n),bits);
 assert.equal(Boolean(bits&(1<<(lane+12))),n>=10);
}
for(let bits=0;bits<=32767;bits++){
 const out=clean(bits,10);cleaned++;
 assert.equal(out&~bits,0);assert.equal(clean(out,10),out);assert(spent(out)<=10);
 assert(spent(out&28672)<=1);
 if(out!==bits)continue;
 for(let i=0;i<15;i++){
  const r=routeTo(bits,i,10);routes++;
  assert.equal(r.added,spent(r.bits&~bits));
  assert.equal(r.removed,spent(bits&~r.bits));
  assert.equal(clean(r.bits,15),r.bits);
  if(r.fits){
   assert.equal(clean(r.bits,10),r.bits);
   assert.equal(Boolean(r.bits&(1<<i)),!(bits&(1<<i)));
   if(!(bits&(1<<i)))assert.equal((r.bits&bits)&4095,bits&4095);
  }else assert(spent(r.bits)>10);
 }
}
assert.equal(cleaned,32768);assert.equal(routes,14925);
assert.equal(routeTo(-1,0,10),null);assert.equal(routeTo(0,15,10),null);
assert.ok(!routeTo(0,12,7).fits);assert.ok(routeTo(0,12,8).fits);
console.log('Checked all signatures, '+cleaned+' training masks and '+routes+' routes from valid boards.');
// Exercise actual event handlers using a minimal stand-in for rendered elements.
const byID={};
for(const [,id] of page.matchAll(/ id="([^"]+)"/g))byID[id]={
 dataset:{},value:'0',min:'0',max:'99999',textContent:'',children:[],addEventListener(){},hasAttribute(){return false},
 getAttribute(){return null},setAttribute(k,v){this[k]=v}
};
byID.portraits.textContent=body('portraits');byID.hp.value='200';byID.level.value='20';
byID.interval.value='.5';byID.interval.min='.01';byID.interval.max='4';byID.spells.value='1';
byID.roster.children=crew.map(()=>({setAttribute(){}}));
const document={getElementById:id=>byID[id],activeElement:byID.hp,documentElement:{style:{setProperty(){}}}};
const handlers=Function('document',body('model')+'\n'+body('app')+'\nreturn {selectHero,learn,pick,checklist,read:()=>build(plansByHero[h],n),bits:()=>activeBoard(plansByHero[h],n)}')(document);
for(let h=0;h<crew.length;h++){
 handlers.selectHero(h);
 assert.equal(byID.name.textContent,crew[h].name);
 for(const shards of [0,3,6,9]){
  byID.shards.oninput({target:{value:shards}});
  assert.equal(handlers.read().left,0);
  assert.ok(!byID.stats.innerHTML.includes('NaN'));
  assert.equal((byID.talents.innerHTML.match(/class="node"/g)||[]).length,6);
  assert.equal((byID.pairs.innerHTML.match(/class="pair"/g)||[]).length,6);
 }
 byID.reset.onclick();handlers.learn(4);assert.equal(handlers.read().left,9);
 handlers.learn(0);handlers.learn(2);handlers.learn(4);
 handlers.pick(2,2);assert(handlers.checklist().includes(crew[h].options[5][0]));
 byID.undo.onclick();assert.equal(handlers.read().choices[2],0);
 assert.equal(handlers.read().left,6);
 byID.shards.oninput({target:{value:2}});handlers.pick(0,1);assert.equal(handlers.read().choices[0],0);
 byID.shards.oninput({target:{value:9}});
}
handlers.selectHero(0);assert.equal(handlers.read().left,6);
console.log('Render and edit functions passed '+crew.length+' operator switches, '+4*crew.length+' shard renders, resets, prerequisites, locked choices, undo and checklists.');

handlers.selectHero(-1);assert.equal(byID.name.textContent,'YARA');
handlers.selectHero(12);byID.variant.checked=true;byID.variant.onchange();assert.equal(+byID.amount.max,Math.ceil(snap(12,handlers.read().r,handlers.read().choices,9).Shots/2));
handlers.selectHero(11);assert.equal(byID.name.textContent,'BERYL');
byID.amount.value='0';byID.amount.oninput();assert.match(byID.result.textContent,/No bolts caught/);
handlers.selectHero(10);byID.amount.value='0';byID.amount.oninput();assert.match(byID.result.textContent,/No visible marks/);
handlers.selectHero(14);byID.amount.value='0';byID.amount.oninput();assert.match(byID.result.textContent,/No parry bonus/);
handlers.selectHero(15);byID.variant.checked=true;byID.variant.onchange();assert.match(byID.result.textContent,/mana|shield/);
assert.equal(talent(15,5,2),'+5 mana on crossing');
handlers.selectHero(16);assert.equal(byID.payloadLabel.textContent,'Gun charges');
byID.amount.value='2';byID.amount.oninput();
const one=byID.result.textContent;byID.variant.checked=true;byID.variant.onchange();
assert.notEqual(one,byID.result.textContent);assert.match(byID.result.textContent,/outbound/);
handlers.selectHero(17);assert.equal(byID.situation.hidden,true);
assert.equal(byID.payloadLabel.textContent,'Shells landed');
byID.amount.value='0';byID.amount.oninput();assert.match(byID.result.textContent,/Missed/);
byID.amount.value='1';handlers.pick(2,2);assert.match(byID.result.textContent,/Stun ordinary/);
assert.equal(talent(17,5,2),'+0.15s stun on ordinary enemies');
handlers.selectHero(crew.length);assert.equal(byID.name.textContent,'VEGA');assert.equal(byID.payload.hidden,true);
let selected=-1;
const buttons=crew.map((_,i)=>({dataset:{id:String(i)},hasAttribute:()=>true,focus(){selected=i;}}));
byID.roster.querySelectorAll=()=>buttons;
for(const cols of [11,6,4,3]){
 globalThis.getComputedStyle=()=>({gridTemplateColumns:Array(cols).fill('80px').join(' ')});
 for(let i=0;i<crew.length;i++)for(const [key,d] of [['ArrowRight',1],['ArrowLeft',-1],['ArrowUp',-cols],['ArrowDown',cols]]){
  byID.roster.onkeydown({key,target:buttons[i],preventDefault(){}});
  const indices=crew.map((_,j)=>j).filter(j=>Math.abs(d)===1||j%cols===i%cols);
  assert.equal(selected,indices[(indices.length+indices.indexOf(i)+Math.sign(d))%indices.length]);
  assert.equal(byID.name.textContent,crew[selected].name);
 }
}
delete globalThis.getComputedStyle;
for(let h=0;h<crew.length;h++){
 handlers.selectHero(h);
 const c=crew[h].path;assert.equal(c.choices.length,8);
 for(const lv of [1,2,7,8,17,18,600]){
  byID.level.value=String(lv);byID.level.oninput();
  for(const i of [0,3,1,2]){
   const obj=byID['route'+i];
   assert.equal(obj.disabled,lv<[2,8,18,2][i]);
   for(const v of [1,2]){
    obj.onchange({target:{value:String(v)}});
    if(obj.disabled){assert.equal(obj.value,'0');continue;}
     assert.equal(obj.value,String(v));
     if(i===3){
      assert.equal(byID.info3.textContent,c.summary[v-1]);
      assert.equal(byID.routeBody.textContent,c.choices[2*i+v-1][1]);
      assert(byID.routeTitle.textContent.includes(c.choices[2*i+v-1][0]));
      assert(!obj.innerHTML.includes('value="0"'));
     }else assert.equal(byID['info'+i].textContent,c.choices[2*i+v-1][1]);
    assert(handlers.checklist().includes(c.choices[2*i+v-1][0]));
   }
  }
 }
 byID.route0.onchange({target:{value:'0'}});assert(byID.route1.disabled&&byID.route2.disabled&&byID.route3.disabled);
 assert.match(handlers.checklist(),/No operator path/);
 byID.undo.onclick();assert.equal(byID.route2.value,'2');assert.equal(byID.route3.value,'2');
 const original=handlers.read(),bits=handlers.bits();
 for(const lv of levels){
  byID.level.value=String(lv);byID.level.oninput();
  for(const side of [0,1]){
   const btn=byID['suggest'+side],code=c.suggest[side];
   assert.equal(btn.disabled,lv<2);btn.onclick();
   const picks=decoded(code,lv);
   assert.equal(btn['aria-pressed'],String(lv>=2));
   assert.deepEqual([0,1,2,3].map(i=>+byID['route'+i].value),picks);
   assert.deepEqual(handlers.read(),original);assert.equal(handlers.bits(),bits);
   if(lv>=2)assert(handlers.checklist().includes(pathRules.order.map(k=>picks[k]?c.choices[2*k+picks[k]-1][0]:'None').join(' / ')));
  }
 }
}
console.log('Verified all '+crew.length*8+' operator path options, opening dependency, level boundaries, copy text, suggestions and undo.');
console.log('Passed Furnace spending, range, contact sliders, zero catches and wrap checks.');
const control=(id,value)=>{byID[id].value=String(value);byID[id].oninput({target:byID[id]})};
const click=(name,id)=>{
 const button={dataset:{id:String(id)},hasAttribute:k=>k==='data-id'};
 byID[name].onclick({target:{...button,closest:()=>button}});
};
assert.match(talent(19,5,1),/Solo/);assert.match(talent(19,5,2),/target/);
control('level',20);control('hp',200);control('shield',0);control('shards',20);
for(let h=0;h<crew.length;h++){
 handlers.selectHero(h);byID.reset.onclick();
 for(let k=0;k<3;k++){
  click('lanes',k);
  assert.equal(handlers.bits(),recipe(k,10));
  assert(handlers.checklist().includes(trainingNode(h,12+k)[0]));
  assert.equal((byID.board.innerHTML.match(/aria-pressed="true"/g)||[]).length,10);
  control('shards',0);assert.equal(handlers.bits(),1<<k);control('shards',20);
  assert.equal(handlers.bits(),recipe(k,10));
 }
 byID.trainClear.onclick();assert.equal(handlers.bits(),0);
 control('shards',9);click('board',12);assert.equal(handlers.bits(),0);
 assert.match(byID.feedback.textContent,/Reach 10 shards/);
 control('shards',10);click('board',12);assert.equal(handlers.bits(),routeTo(0,12,8).bits);
 click('board',12);assert.equal(spent(handlers.bits()),7);
 byID.trainUndo.onclick();assert.equal(spent(handlers.bits()),8);
 control('shards',20);click('lanes',0);
 for(let k=0;k<2;k++){
  click('presets',k);assert.equal(handlers.bits(),recipe(0,10));
  assert.equal(handlers.read().left,0);assert.equal(handlers.read().choices[2],k+1);
  assert.equal(byID.targetRow.hidden,h<18);assert.equal(byID.tempoRow.hidden,h!==19);
  assert.equal(byID.spellRow.hidden,h<20||h>=22);
  if(h<18)continue;
  assert.equal(byID.situation.hidden,true);
  assert.equal(byID.payloadLabel.textContent,h>=22?'Pulses landed':['Attacks diverted','Notes scored','Ray attempts','Wave attempts'][h-18]);
  for(const ns of [0,1,2]){
   control('spells',ns);control('targets',0);
   assert.match(byID.result.textContent,/No foe|No visible/);
   control('targets',+byID.targets.max);
   for(const amount of [0,+byID.amount.max]){
    control('amount',amount);
    assert.doesNotMatch(byID.result.textContent,/NaN|Infinity|undefined/);
    if(amount||h<=19)assert.match(byID.result.textContent,/damage/);
    if(h===20&&amount)assert.match(byID.result.textContent,/bright|ray/);
   }
  }
 }
}
handlers.selectHero(18);assert.equal(handlers.bits(),recipe(0,10));
control('amount',0);assert.match(byID.result.textContent,/\+28 shield/);assert.match(byID.result.textContent,/0 mana/);
control('shield',81);assert.match(byID.result.textContent,/\+0 shield/);control('shield',0);
handlers.selectHero(19);control('interval',1.6);assert.match(byID.stats.innerHTML,/1.84 s/);
control('interval',3);assert.match(byID.stats.innerHTML,/2.4 s/);
handlers.selectHero(20);control('spells',2);assert.equal(+byID.targets.max,3);
control('targets',3);control('amount',2);assert.match(byID.result.textContent,/4 extra hits/);
control('spells',0);assert.equal(+byID.targets.max,2);assert.equal(+byID.targets.value,2);
handlers.selectHero(21);control('amount',1);control('targets',1);assert.match(byID.result.textContent,/\+6 shield/);
control('shield',48);assert.match(byID.utility.textContent,/\+2 shield/);assert.match(byID.result.textContent,/\+0 shield/);
control('speed',375);assert.match(byID.result.textContent,/\+2 shield/);
control('targets',0);assert.match(byID.result.textContent,/Charge held/);
console.log('Verified 60 training plans, refunds, shard changes, preset isolation, four cast panels and UI limits.');
