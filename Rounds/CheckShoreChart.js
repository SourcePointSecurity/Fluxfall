// Evaluated by CheckShoreChart.py in the released offline page. Exercise its
// actual JavaScript helpers independently of the native exporter's assertions.
() => {
  const A = Atlas, R = Shore;
  let checks=0, native=0, custom=0, charges=0, rejected=0, known=0, saved=0, assignments=0, plans=0;
  const ok=(value,name)=>{checks++;if (!value) throw new Error(name);};
  const same=(x,y,name)=>ok(JSON.stringify(x)===JSON.stringify(y),name);
  const all=Array.from({length:A.count},(_,i)=>i);
  const metric=(a,b)=>Math.abs(a%5-b%5)+Math.abs(Math.floor(a/5)-Math.floor(b/5));
  const encode=s=>{
    const h=R.encode(s);
    ok(h.length<=1400 && h.startsWith('#') && !/[/\\:<>]/.test(h),'portable fragment');
    const next=R.decode(h);
    ok(h===R.encode(next),'full snapshot');
    ok(next.reach===s.reach && h.includes('reach=cinder')===!!s.reach,'atlas retained');
    saved++;
    return next;
  };
  const route=(u,v,via,trip)=>{
    const {sites,legs,boat}=trip;
    ok(sites[0]===u && sites.at(-1)===v && legs.length+1===sites.length,'trip ends');
    ok(new Set(sites).size===sites.length,'no repeated ports');
    ok(legs.filter(leg=>leg.ferry).length===Number((u<25)!==(v<25)),'one boat per crossing');
    for (let j=0;j<legs.length;j++) {
      const l=legs[j];
      ok(l.from===sites[j] && l.to===sites[j+1] && metric(l.from,l.to)===1,'connected leg');
      ok(A.ports[l.from].neighbors[l.way]===l.to,'correct direction');
      ok(A.ports[l.to].neighbors[(l.way+2)%4]===l.from,'return direction');
      ok(l.ferry===((l.from<25)!==(l.to<25)),'ferry marker');
      if (l.ferry) ok(l.from===boat,'boarding port');
    }
    if (via===null) {
      native++;
      ok(legs.length===metric(u,v),'shortest automatic route');
      for (const l of legs) {
        const options=A.ports[l.from].neighbors.filter(p=>p>=0 && metric(p,v)<metric(l.from,v));
        options.sort((a,b)=>A.ports[a].risk-A.ports[b].risk);
        ok(options[0]===l.to,'risk then compass tie break');
      }
    } else {
      custom++;
      const berth=(u<25?20:25)+via, arrival=berth+(u<25?5:-5);
      ok(boat===berth && trip.custom,'chosen berth');
      ok(legs.length===metric(u,berth)+1+metric(arrival,v),'custom length');
      ok(trip.extra===legs.length-metric(u,v) && trip.extra>=0,'extra crossing count');
    }
  };
  const baseline=R.fresh();
  ok(R.encode(baseline)==='#C3-G3','default route');
  ok(R.encode(R.fresh(1))==='#C3-G3?reach=cinder','explicit second atlas');
  same(A.reaches,['Lantern Coast','Cinder Sound'],'reach names');
  same(R.charts.map(c=>c.shores),[['Glasswake','Stormreach'],['Kilnwater','Moonreef']],'four shores');
  same([R.district(12,0),R.district(12,1)],['C3 Compass Dock','C3 Marrow Kilns'],'home');
  ok(new Set(R.charts.flatMap(c=>c.names)).size===100,'distinct names');
  const legacy='#C3-G3?region=4&via=2&jobs=A10.A21&secured=C3&stamps=0000300000&wm=75.1.11';
  ok(R.decode(legacy).reach===0 && R.encode(R.decode(legacy))===legacy,'legacy full route byte stability');
  const copied=R.decode(legacy+'&reach=cinder');
  ok(copied.reach===1 && R.encode(copied)===legacy.replace('?','?reach=cinder&'),'tag order independent');
  const plain=R.decode(R.encode(copied,false));
  ok(plain.reach===1 && plain.observed.length===2 && plain.via===1 && !plain.secured.size &&
      !plain.stamps.some(Boolean) && !plain.charge,'Cinder route only excludes log');
  for (const tag of ['','reach=cinder&']) for (const lesson of ['atlas','breakwater','watch','roll1','roll2','roll3']) {
    const url='#C3-C3?'+tag+'lesson='+lesson;
    const lessonState=R.decode(url);
    ok(lessonState.lesson===lesson && R.encode(lessonState)===url,'bookmarked lesson');
  }
  same(R.trip(12,32).sites,[12,17,22,27,32],'Aurora Post');
  for (const reach of [0,1]) for (const u of all) for (const v of all) {
    const s=R.fresh(reach);
    s.from=u;s.to=v;
    route(u,v,null,R.trip(u,v));
    ok(R.jump(s,v)===(v===12 && u!==v),'home');
    R.toggleDock(s,v);
    ok(R.jump(s,v)===(u!==v),'secure dock');
    const h=encode(s);
    ok(h.from===u && h.to===v && h.secured.has(v) && R.district(v,h.reach)===R.code(v)+' '+
      (reach?A.otherNames:A.names)[v],'endpoint decoding and binding');
    if ((u<25)!==(v<25)) for (let via=0;via<5;via++) {
      route(u,v,via,R.routeBetween(u,v,via));
      s.via=via;
      const next=encode(s);
      ok(next.via===via,'custom ferry round trip');
    }
  }
  ok(native===5000 && custom===12500,'all pairs on both atlases');
  for (let region=1;region<=A.last;region++) {
    ok(R.terrain(12,region)===1 && R.terrain(22,region)===2 && R.terrain(27,region)===3,'fixed coast');
    ok(R.terrain(21,region)===+(region%9===1),'strand');
    ok(R.terrain(23,region)===2*+(region%9===4),'offshore');
    ok(R.terrain(28,region)===3*+(region%9===7),'delta');
    ok(R.terrain(10,region,1)===1 && R.terrain(20,region,1)===2 && R.terrain(25,region,1)===3,'fixed Cinder coast');
    ok(R.terrain(24,region,1)===+(region%9===6),'Kilnwater strand');
    ok(R.terrain(21,region,1)===2*+(region%9===0),'Kilnwater offshore');
    ok(R.terrain(26,region,1)===3*+(region%9===3),'Moonreef delta');
    const s=R.fresh(1);
    s.region=region;
    for (const i of all) {
      const mirrored=i-i%5+(i+2)%5;
      ok(R.terrain(i,region,1)===R.terrain(mirrored,(region+3)%9+1,0),'same tide offset throughout');
      const actual=R.defense(s,i).host;
      ok(actual===A.defenses[0][i].hosts[(region+6)%15],'guardian rotation throughout');
      assignments++;
    }
  }
  ok(R.order(12,R.matches([]))===0 && R.order(37,R.matches([]))===7,'both fixed jobs');
  ok(R.order(12,R.matches([],1))===2 && R.order(37,R.matches([],1))===3,'kilns and rescue');
  for (const reach of [0,1]) {
    const map=R.matches([],reach);
    ok(all.filter(i=>R.order(i,map)>=0).length===2,'unidentified jobs stay unknown');
  }
  for (const reach of [0,1]) for (const row of R.charts[reach].rotations) {
    const s=R.fresh(reach);
    s.observed=[[0,+row[0]],[1,+row[1]]];
    const found=R.matches(s.observed,reach);
    ok(found.length===1 && found[0]===row,'pair calibration');
    const decoded=encode(s);
    const matches=R.matches(decoded.observed,decoded.reach);
    for (const i of all) {
      ok(R.order(i,matches)===+row[i],'all district jobs');
      known++;
    }
    for (const i of [0,1,16,28,49]) {
      const partial=R.matches([[i,+row[i]]],reach);
      ok(partial.includes(row),'single observation keeps real assignment');
      for (const site of all) {
        const matching=R.order(site,partial);
        ok(matching===-1 || matching===+row[site],'no false promise');
      }
    }
  }
  for (const reach of [0,1]) for (const region of [1,2]) for (const id of [...all,-1]) {
    const last=id<0, site=last?12:id, s=R.fresh(reach);
    s.region=region;
    if(last) s.secured=new Set(all);
    const w=R.defense(s,site), risk=A.ports[site].risk;
    const later=Number(region>1), n=last?5:2+Number(risk>=1)+Number(risk>=4)+Number(reach||later);
    const sizes=Array.from({length:n},(_,i)=>Math.min(12,4+i+Math.floor((risk+1)/2)+reach+later+3*last));
    same(w.waves,sizes,'deployment sizes');
    ok(w.total===sizes.reduce((a,b)=>a+b) && w.rest===2 && w.last===last,'deployment totals and status');
    ok(w.lead===(last?2.35:reach?2.25:site===12?3:2.65),'warning seconds');
    same(w.family,A.families[last?32:A.defenses[reach][site].hosts[region-1]],'Highcourt binding');
    ok(new Set(w.family).size===4,'distinct guardian titles');
    if(last) {
      s.won=true;
      ok(w.family[0]==='Brambleheart'&&!R.defense(s,site).last,'last fight retired');
    }
    plans++;
  }
  same(A.techniques,['Slipstream','Breakwater','Arc Lamp'],'Dockcraft');
  same(A.craft.map(t=>t.xp),[0,200,650,1650,4100,9000],'six thresholds');
  for (const [i,tier] of A.craft.entries()) {
    same(tier.delay,i<4?[7000,10000,9000]:[5000,8000,7000],'cooldowns');
    ok(A.perks.every(row=>row[i].length>10),'tier text');
  }
  for (const reach of [0,1]) for (let line=0;line<A.freight.length;line++) {
    const s=R.fresh(reach), stops=A.freight[line].stops;
    s.view='line';s.line=line;
    ok(!R.stamp(s,line,1) && R.lineState(s,line).pickup===-1,'origin lock');
    R.toggleDock(s,stops[0]);
    for (let n=0;n<=5;n++) {
      const state=R.lineState(s,line);
      ok(state.n===n && state.complete===(n===5),'progress');
      ok(state.pickup===(n===5?-1:stops[Math.max(0,n-1)]),'collect last stamp');
      ok(state.next===(n===5?-1:stops[n]),'next line job');
      const restored=encode(s);
      ok(restored.stamps[line]===n && restored.secured.size===1,'hostile stop can still be stamped');
      for (const site of stops) ok(R.shield(s,site).bonus===(n===5?12:0),'line bonus');
      ok(R.stamp(s,line,1)===(n<5),'single step');
    }
    same(R.lineState(s,line).total,[420,170],'payout');
    R.toggleDock(s,stops[2]);R.toggleDock(s,stops[2]);
    ok(s.stamps[line]===5,'hostile intermediate preserves stamps');
    s.rivals.add(stops[0]);s.caches.add(stops[0]);
    R.toggleDock(s,stops[0]);
    ok(!s.stamps[line] && !s.rivals.size && s.caches.size===1,'revoke only dependent status');
  }
  for (const site of all) {
    const around=A.ports[site].neighbors.filter(i=>i>=0);
    for (let adjacent=0;adjacent<=around.length;adjacent++) for(let rivals=0;rivals<=adjacent;rivals++) {
      const s=R.fresh();
      s.secured=new Set(around.slice(0,adjacent));
      s.rivals=new Set(around.slice(0,rivals));
      ok(R.shield(s,site).floor===adjacent*5.5+rivals*2.5,'arrival shield floor');
    }
  }
  for (const level of [...Array.from({length:1200},(_,i)=>i+1),1201,999999,100000000]) {
    const s=R.fresh();
    R.setLevel(s,level);
    const {index,info,full}=R.waymark(s);
    ok(index===(level<5?0:Math.min(49,1+Math.floor(level/25))),'rank');
    ok(full===(level>=5),'one introductory charge');
    if (!index) {
      ok(!R.spend(s) && !R.earn(s,6),'locked');
      continue;
    }
    ok(R.spend(s) && !R.spend(s),'spend once');
    ok(info.target===24-Math.floor((index-1)/4),'threshold');
    for (let n=0;n<info.target;n++) {
      ok(R.earn(s,1),'one enemy');
      ok(R.waymark(s).full===(n+1===info.target),'full at target');
      charges++;
    }
    ok(!R.earn(s,6) && R.spend(s) && !s.charge,'no excess storage');
    R.earn(s,6);
    ok(encode(s).charge===6,'a boss adds six');
    for (let spec=0;spec<3;spec++) {
      const heal=info.gifts[spec*2],nova=info.gifts[spec*2+1];
      ok(heal[4]===1 && heal[0]===10+Math.floor((index-1)/4)+(spec===1?7:0),'Heal');
      ok(nova[1]===16+Math.floor((index-1)/2) && nova[4]===0,'Nova');
      ok(heal[2]===(spec===0?35:0) && nova[2]===(spec===0?60:0),'ammo');
    }
  }
  const end=R.fresh();
  for (const key of ['secured','rivals','caches']) end[key]=new Set(all);
  end.won=true; end.stamps.fill(5);end.observed=[[0,0],[1,1]];
  end.region=10000;end.view='mark';end.level=100000000;end.spec=2;end.charge=12;
  const loaded=encode(end);
  ok(loaded.won && loaded.rivals.size===50 && R.shield(loaded,12).floor===44,'full log');
  const full=encode({...end,reach:1});
  R.toggleDock(full,12);
  ok(!full.won && full.secured.size===49 && full.stamps[4]===0 && loaded.won &&
    loaded.secured.size===50 && loaded.stamps[4]===5,'full atlases isolated');
  const reset=R.nextRegion(full,48);
  ok(reset.reach===1 && reset.region===48 && reset.level===end.level && !reset.secured.size &&
    !reset.charge && !reset.stamps.some(Boolean),'new second region');
  const bare=R.decode(R.encode(end,false));
  ok(!bare.secured.size && !bare.stamps.some(Boolean) && !bare.charge,'share route without private log');
  const next=R.nextRegion(loaded,1);
  ok(next.spec===end.spec && next.level===end.level && !next.charge && !next.observed.length &&
    !next.rivals.size && !next.caches.size && !next.secured.size && !next.won && !next.stamps.some(Boolean),'new region');
  const bad=['','#','C3--G3','C3-G6','Z3-G1','C00-A1','C3-G3?','C3-G3?view=line','C3-G3?unknown=1',
    'C3-G3?reach=', 'C3-G3?reach=1', 'C3-G3?reach=lantern', 'C3-G3?reach=CINDER', 'C3-G3?reach=moonreef',
    'C3-G3?reach=cinder&reach=cinder', 'C3-G3?reach=cinder&jobs=C32', 'C3-G3?reach=cinder&jobs=H33',
    'C3-G3?reach=cinder&stamps=0000500000','C3-G3?reach=cinder&region=10001',
    'C3-C3?lesson=roll0','C3-C3?lesson=roll4','C3-C3?lesson=watch&lesson=watch',
    'C3-C3?lesson=watch&secured=C3','A1-J5?lesson=watch','C3-C3?lesson=constructor',
    'C3-G3?region=0','C3-G3?region=1.5','C3-G3?region=10001','C3-G3?region=1&region=2',
    'C3-G3?jobs=A10.A20','C3-G3?jobs=C31','C3-G3?jobs=A10.A10','C3-G3?jobs=A19',
    'C3-G3?stamps=0000500000','C3-G3?stamps=11111111','C3-G3?stamps=6000000000',
    'C3-G3?via=0','C3-G3?via=9','C3-C4?via=1','C3-G3?line=6&view=mark',
    'C3-G3?view=mark&line=6','C3-G3?line=11','C3-G3?line=0','C3-G3?rivals=A1',
    'C3-G3?wm=2.0.1','C3-G3?wm=5.0.25','C3-G3?wm=1200.0.13','C3-G3?wm=4.4.0',
    'C3-G3?wm=2.3.1','C3-G3?wm=5.2.-1','C3-G3?won=1','C3-G3?caches=A2.A2',
    'C3-G3?constructor=1','C3-G3?__proto__=bad','C3-G3?<script>','C3-G3?jobs='+'a'.repeat(3000)];
  for(const h of bad) {
    try {R.decode(h);throw new Error('accepted invalid '+h);}
    catch(error) {
      ok(!error.message.startsWith('accepted invalid'),error.message.slice(0,120));
      rejected++;
    }
  }
  // Exercise the actual practice state machine without interacting with chart
  // history. Reject premature rewards at each handoff and repeated reissues.
  const log=R.encode(end), lesson=R.aurora(), second=R.aurora();
  const moves=['light','open','district','collect','request','confirm','cancel','detour',
    'resume','retrieve','return','guard','aim','fight','wrong','again','exit'];
  let actions=0;
  function play(before,action,after) {
    const current=lesson.read();
    same(current.phase,before,'expected '+before);
    const okActions=[action];
    if(before==='gate')okActions.push('request','detour');
    if(before==='confirm')okActions.push('cancel','confirm');
    for(const invalid of moves) if(!okActions.includes(invalid)) {
      ok(!lesson.choose(invalid),'unexpected '+invalid+' in '+before);
      same(lesson.read(),current,'illegal action changed cargo');
    }
    ok(lesson.choose(action),'could not '+action);
    same(lesson.read().phase,after,'expected '+after);
    actions++;
  }
  play('prepare','light','map');
  function pickup() {
    play('map','open','region');
    play('region','district','pickup');
    play('pickup','collect','gate');
  }
  pickup();
  let earned=[0,0];
  for(let stop=0;stop<4;stop++) {
    const dock=lesson.read();
    same([dock.index,dock.site,dock.n,dock.pickup,dock.total,dock.carrying,dock.leg.way,dock.leg.ferry],
      [stop,12+stop*5,stop+1,12+stop*5,earned,true,2,stop===2],'wrong stamp or exit');
    play('gate','request','confirm');
    play('confirm','cancel','gate');
    same(lesson.read(),dock,'cancelled crossing');
    for(let again=0;again<2;again++) {
      play('gate','detour','detour');
      play('detour','resume','map');
      pickup();
      same(lesson.read(),dock,'repeat reissue');
    }
    play('gate','request','confirm');
    const task=['core','relay','storm','terminal'][stop];
    play('confirm','confirm',task);
    same(lesson.read().total,earned,'unearned delivery');
    play(task,['retrieve','guard','aim','fight'][stop],task==='relay'?'gate':'mast');
    if (task!=='relay') play('mast','return',stop===3?'done':'gate');
    earned=earned.map((n,j)=>n+A.rewards[stop+1][j]);
  }
  const done=lesson.read();
  for(const op of moves) ok(!lesson.choose(op),'duplicate completion');
  same([done.n,done.index,done.ferries,done.shield,done.total,done.site],[5,4,1,12,[420,170],32],'delivery receipt');
  same([second.read().phase,second.read().n,R.encode(end)],['prepare',0,log],'separate chart and practices');
  return {checks,native,custom,charges,rejected,known,saved,actions,assignments,plans};
}
