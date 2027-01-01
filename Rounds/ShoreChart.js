'use strict';
const Atlas = JSON.parse(document.getElementById('atlas').textContent);

// URL fragments are plain chart entries, never filenames. Port, job and shield
// values always come from the embedded export, including paths in reverse.
const Shore = (() => {
  const {ports,home,width,count,shore,paths,freight,ranks} = Atlas;
  // A tile code identifies a place only within its own reach. The crossings,
  // line geometry and risk rules are shared, but the two logs never are.
  const charts = Atlas.reaches.map((title,i) => ({
    title, names:i?Atlas.otherNames:Atlas.names, shores:i?Atlas.otherShores:Atlas.shores,
    water:i?Atlas.otherWater:ports.map(p=>p.water), rotations:i?Atlas.otherRotations:Atlas.rotations,
    defenses:Atlas.defenses[i], final:Atlas.strongholds[i],
  }));
  const views = ['route','line','mark'];
  const code = i => String.fromCharCode(65 + Math.floor(i / width)) + (1 + i % width);
  const district = (i,reach=0) => code(i) + ' ' + charts[reach].names[i];
  const rank = level => ranks.findIndex(t => !t.next || t.next > level);
  const terrain = (site,region,reach=0) => Number(charts[reach].water[site][(region-1) % Atlas.zones]);
  const matches = (observations,reach=0) => charts[reach].rotations.filter(row => observations.every(([i,j]) => +row[i] === j));
  function defense(s,site) {
    const chart=charts[s.reach];
    const last=site===home && s.secured.size===count && !s.won;
    const card=last?chart.final:chart.defenses[site];
    const host=last?Atlas.finalHost:card.hosts[(s.region-1)%card.hosts.length];
    const waves=card.numbers[Number(s.region>1)];
    const total=waves.reduce((a,b)=>a+b,0);
    return {last,host,family:Atlas.families[host],waves,total,lead:card.lead/1000,rest:Atlas.breather/1000};
  }
  function order(site,options) {
    return options.length && options.every(row => row[site] === options[0][site]) ? +options[0][site] : -1;
  }
  function trip(start,goal) {
    let at = start, boat = -1;
    const sites = [at], legs = [];
    for (const digit of paths[start * count + goal]) {
      const way = Number(digit) % 4, next = ports[at].neighbors[way], ferry = +digit >= 4;
      if (ferry) boat = at;
      legs.push({from:at,to:next,way,ferry});
      sites.push(next);
      at = next;
    }
    return {sites,legs,boat};
  }
  function routeBetween(start,goal,via=null) {
    const direct = trip(start,goal);
    if (direct.boat<0 || via===null) return {...direct,extra:0,custom:false};
    const a = (start<shore ? shore-width : shore)+via;
    const b = a+(start<shore ? width : -width);
    const legs = [...trip(start,a).legs,...trip(a,b).legs,...trip(b,goal).legs];
    const sites = [start,...legs.map(step=>step.to)];
    return {sites,legs,boat:a,extra:legs.length-direct.legs.length,custom:true};
  }
  function shield(s,site) {
    const neighbors = ports[site].neighbors.filter(i => s.secured.has(i));
    const rivals = neighbors.filter(i => s.rivals.has(i)).length;
    const line = ports[site].line;
    const bonus = s.stamps[line] === freight[line].stops.length ? freight[line].shield : 0;
    return {neighbors,rivals,bonus:bonus/10,floor:(Atlas.guard[neighbors.length][rivals]+bonus)/10};
  }
  function jump(s,to) {
    return to !== s.from && (to === home || s.secured.has(to));
  }
  function fresh(reach=0) {
    return {reach,from:home,to:32,via:null,region:1,view:'route',line:4,level:1,spec:0,charge:0,
      secured:new Set(),rivals:new Set(),caches:new Set(),stamps:Array(10).fill(0),won:false,observed:[]};
  }
  function encode(s,full=true) {
    const pairs = [];
    const record = (key,value) => pairs.push(key + '=' + value);
    // A missing tag remains the original Lantern Coast format. Both full
    // and route-only Cinder codes identify the atlas before any progress.
    if (s.reach===1) record('reach','cinder');
    if (s.lesson) record('lesson',s.lesson);
    if (s.region !== 1) record('region',s.region);
    if (s.via!==null) record('via',s.via+1);
    if (s.observed.length) record('jobs',s.observed.map(([i,j]) => code(i)+j).join('.'));
    if (s.view === 'line') record('line',s.line+1);
    if (full) {
      for (const key of ['secured','rivals','caches']) {
        if (s[key].size) record(key,[...s[key]].sort((a,b) => a-b).map(code).join('.'));
      }
      if (s.won) record('won',1);
      if (s.stamps.some(Boolean)) record('stamps',s.stamps.join(''));
      if (s.level !== 1 || s.spec || s.charge) record('wm',[s.level,s.spec,s.charge].join('.'));
      if (s.view === 'mark') record('view','mark');
    }
    return '#' + code(s.from) + '-' + code(s.to) + (pairs.length?'?'+pairs.join('&'):'');
  }
  function decode(value) {
    function require(condition) {
      if (!condition) throw new Error('Check the two districts and the log entries in the route code.');
    }
    const read = text => {
      require(/^[A-J][1-5]$/.test(text));
      return (text.charCodeAt(0)-65)*width + Number(text[1])-1;
    };
    const number = (text,low,high) => {
      require(/^(0|[1-9][0-9]{0,8})$/.test(text));
      const n = +text;
      require(n >= low && n <= high);
      return n;
    };
    const s = fresh();
    require(typeof value === 'string' && value.length <= 1400);
    const header = /^#?([A-J][1-5])-([A-J][1-5])(?:\?([a-z0-9A-Z.=&]+))?$/i.exec(value.trim());
    require(header);
    s.from = read(header[1].toUpperCase());
    s.to = read(header[2].toUpperCase());
    s.line = ports[s.to].line;
    const seen = new Set();
    for (const pair of header[3] ? header[3].split('&') : []) {
      const fields = pair.split('=');
      const [key,text] = fields;
      require(fields.length === 2 && text && !seen.has(key));
      seen.add(key);
      switch (key) {
        case 'reach':
          require(text==='cinder');
          s.reach=1;
          break;
        case 'lesson':
          require(['atlas','breakwater','watch','roll1','roll2','roll3'].includes(text));
          s.lesson=text;
          break;
        case 'region':
          s.region = number(text,1,Atlas.last);
          break;
        case 'via':
          s.via = number(text,1,width)-1;
          require((s.from<shore)!==(s.to<shore));
          break;
        case 'jobs':
          for (const item of text.split('.')) {
            require(/^[A-J][1-5][0-7]$/.test(item));
            const site = read(item.slice(0,2));
            require(site % shore !== home && !s.observed.some(([i]) => i === site));
            s.observed.push([site,+item[2]]);
          }
          require(s.observed.length <= 4);
          break;
        case 'line':
          s.line = number(text,1,10)-1;
          s.view = 'line';
          break;
        case 'view':
          require(text === 'mark');
          s.view = 'mark';
          break;
        case 'secured':
        case 'rivals':
        case 'caches':
          for (const item of text.split('.')) {
            const site = read(item);
            require(!s[key].has(site));
            s[key].add(site);
          }
          break;
        case 'won':
          require(text === '1');
          s.won = true;
          break;
        case 'stamps':
          require(/^[0-5]{10}$/.test(text));
          s.stamps = [...text].map(Number);
          break;
        case 'wm': {
          const parts = text.split('.');
          require(parts.length === 3);
          s.level = number(parts[0],1,100000000);
          s.spec = number(parts[1],0,2);
          const tier = rank(s.level);
          s.charge = number(parts[2],0,tier?ranks[tier].target:0);
          break;
        }
        default:
          require(false);
      }
    }
    require(!seen.has('line') || !seen.has('view'));
    require(!s.lesson || (s.from===home && s.to===home && seen.size===1+s.reach));
    require(matches(s.observed,s.reach).length);
    require(!s.won || s.secured.size === count);
    for (const site of s.rivals) require(s.secured.has(site));
    s.stamps.forEach((n,i) => require(!n || s.secured.has(freight[i].stops[0])));
    return s;
  }
  function waymark(s) {
    const index = rank(s.level);
    const info = ranks[index];
    return {index,info,full:!!index && s.charge >= info.target};
  }
  function setLevel(s,level) {
    const old = rank(s.level);
    s.level = level;
    const next = rank(level);
    s.charge = next ? Math.min(old?s.charge:ranks[next].target,ranks[next].target) : 0;
  }
  function earn(s,amount) {
    const {index,full,info} = waymark(s);
    if (!index || full) return false;
    s.charge = Math.min(info.target,s.charge+amount);
    return true;
  }
  function spend(s) {
    if (!waymark(s).full) return false;
    s.charge = 0;
    return true;
  }
  function lineState(s,line) {
    const route = freight[line], stops = route.stops, n = s.stamps[line];
    const root = stops[0], secure = s.secured.has(root), complete = n === stops.length;
    const pickup = secure ? route.resume[n] : -1;
    const next = complete ? -1 : stops[n];
    const total = Atlas.rewards.slice(0,n).reduce(([xp,metal],[x,m]) => [xp+x,metal+m],[0,0]);
    return {stops,n,root,secure,complete,pickup,next,total};
  }
  function stamp(s,line,step) {
    const {n,secure,complete} = lineState(s,line);
    if (!secure || (step > 0 && complete) || (step < 0 && !n) || Math.abs(step) !== 1) return false;
    s.stamps[line] += step;
    return true;
  }
  function toggleDock(s,site) {
    if (s.secured.has(site)) {
      s.secured.delete(site);
      s.rivals.delete(site);
      s.won = false;
      if (ports[site].stop === 0) s.stamps[ports[site].line] = 0;
    } else {
      s.secured.add(site);
    }
  }
  function nextRegion(s,region) {
    const next = fresh(s.reach);
    Object.assign(next,{from:s.from,to:s.to,region,level:s.level,spec:s.spec,view:s.view,line:s.line});
    return next;
  }
  // A rehearsal owns a temporary log. It uses the same graph, issue dock,
  // stamp rules and rewards as the chart without touching its URL or data.
  function aurora(reach=0) {
    const scratch=fresh(reach), line=ports[home].line, order=freight[line];
    const route=trip(home,order.stops.at(-1));
    let index=0, phase='prepare', ferries=0;
    function read() {
      const {stops,n,pickup,total}=lineState(scratch,line);
      const site=stops[index], leg=route.legs[index];
      return {phase,line,stops,n,pickup,total,index,site,leg,ferries,boat:route.boat,
        carrying:phase==='gate'||phase==='confirm',shield:order.shield/10};
    }
    function deliver() {
      if (!stamp(scratch,line,1)) return false;
      phase=lineState(scratch,line).complete?'done':'gate';
      return true;
    }
    function choose(action) {
      const state=read();
      switch (phase+' '+action) {
        case 'prepare light': toggleDock(scratch,home); phase='map'; break;
        case 'map open': phase='region'; break;
        case 'region district': phase='pickup'; break;
        case 'pickup collect':
          if (state.site!==state.pickup) return false;
          if (!state.n) return deliver();
          // A paused shipment can be reissued but never earns another stamp.
          phase='gate'; break;
        case 'gate detour': phase='detour'; break;
        case 'detour resume':
          index=state.stops.indexOf(state.pickup);
          phase='map'; break;
        case 'gate request': phase='confirm'; break;
        case 'confirm cancel': phase='gate'; break;
        case 'confirm confirm':
          if (!state.leg || state.n!==index+1 || state.leg.to!==state.stops[index+1]) return false;
          if (state.leg.ferry) ferries++;
          index++;
          phase=['','core','relay','storm','terminal'][index];
          break;
        case 'core retrieve':
        case 'storm aim':
        case 'terminal fight': phase='mast'; break;
        case 'relay guard':
        case 'mast return': return deliver();
        default:return false;
      }
      return true;
    }
    return Object.freeze({read,choose});
  }
  return Object.freeze({charts,views,code,district,rank,terrain,matches,order,trip,routeBetween,shield,jump,defense,
    fresh,encode,decode,waymark,setLevel,earn,spend,lineState,stamp,toggleDock,nextRegion,aurora});
})();

(() => {
  const $ = id => document.getElementById(id);
  const {ports,home,count,shore,width,freight} = Atlas;
  const {code,charts} = Shore;
  const logbook = charts.map((_,reach)=>Shore.fresh(reach));
  const localKey = reach=>reach===1?'Fluxfall.ShoreChart.v1.cinder':'Fluxfall.ShoreChart.v1';
  const district = i=>Shore.district(i,s.reach);
  const matches = sightings=>Shore.matches(sightings,s.reach);
  const coastAt = i=>Shore.terrain(i,s.region,s.reach);
  let names=charts[0].names, shores=charts[0].shores;
  const water = ['','Beach','Open ocean','Tidal delta'];
  const stageNames = ['Load the case','Find the core','Guard the relay','Redirect the storm','Defeat the quartermaster'];
  const stageCopy = [
    'Collect the case at the dock mast. Take the marked exit and confirm the crossing.',
    'Reach the dock, pick up the lost signal core and return to the mast.',
    'Hold within 8 m of the relay for 8 seconds. Block two frontal shots at least a second apart to save 3 seconds.',
    'Reach the mast and aim at the blue light from within 29 m. Hold a clear sight line for 2.4 seconds in total, dodge ground strikes and return the case.',
    'Approach the dock, defeat the marked quartermaster and bring the case back to the mast.',
  ];
  const briefs = [
    'Stay by each lamp for 2.25 seconds. Light all three in any order.',
    'Stay within 12 m of the courier. It waits if you fall behind. Follow its route in order.',
    'Shoot all three reactors. Each broken reactor temporarily boosts weapon damage.',
    'Collect a lifepod, return it to the dock and repeat for the other two.',
    'Hold each circle for eight seconds. Progress drains if you leave.',
    'Visit a post and defeat its captain before drawing out the next one.',
    'Run all three gates in order. Finish within 55 seconds of the first for 40 bonus Alloy.',
    'Aim directly at each lens from within 36 m. Hold a clear sight line for 1.4 seconds.',
  ];
  const icon = (name,extra='') => `<svg class="icon ${extra}" aria-hidden="true"><use href="#i-${name}"/></svg>`;
  const turnIcon = way => `<svg class="icon arrow" style="transform:rotate(${(way-1)*90}deg)" aria-hidden="true"><use href="#i-next"/></svg>`;
  const plural = (n,label) => n+' '+label+(n===1?'':'s');
  const percent = n => n.toLocaleString('en-US',{maximumFractionDigits:1})+'%';
  const checked = on => ' aria-pressed="'+String(!!on)+'"';
  const disabled = on => on?' disabled':'';
  const option = (v,title,on=false) => `<option value="${v}"${on?' selected':''}>${title}</option>`;
  const summary = i => district(i)+' · '+shores[Number(i >= shore)];
  const regionText = n => 'Region '+String(n).padStart(2,'0');
  const mailLine = ports[home].line;
  const mailStops = freight[mailLine].stops;
  const practiceButton = id => `<button id="${id}" class="post-entry" aria-haspopup="dialog" aria-keyshortcuts="P">
    ${icon('case')}<span>Rehearse ${Atlas.lines[mailLine]}</span><kbd>P</kbd></button>`;
  let practice = null;
  const pad = {index:null,ready:false,last:[],repeat:null,repeatAt:0,menu:false,active:false};
  let s = logbook[0], cursor = null, dialog = '', toastTimer = 0, drawFrame = 0, choices = [], historyOK = true;
  const tiles = [], ferries = [], shapes = [];
  const position = () => cursor ?? s.to;
  const selectedLine = () => s.view==='line' && cursor!==null ? ports[cursor].line : s.line;
  const chosenRoute = () => {
    if (s.view === 'line') {
      const stops = freight[selectedLine()].stops;
      return Shore.trip(stops[0],stops.at(-1));
    }
    return Shore.routeBetween(s.from,position(),position()===s.to?s.via:null);
  };
  const options = (selected,filter=()=>true) => names.map((name,i) =>
    filter(i)?option(i,code(i)+' · '+name,i===selected):'').join('');
  function toast(message,error=false) {
    window.clearTimeout(toastTimer);
    $('toast').textContent = message;
    $('toast').classList.toggle('invalid',error);
    $('toast').hidden = false;
    toastTimer = window.setTimeout(()=>{$('toast').hidden=true;},4200);
  }
  function announce(message) {
    $('announce').textContent = message;
  }
  function remember() {
    const hash = Shore.encode(s);
    if (location.hash===hash) return;
    try { history.replaceState(null,'',hash); }
    catch {
      if (historyOK) toast('Address updates are blocked. Use Route link to keep your log.',true);
      historyOK = false;
    }
  }
  function activate(chart,persist=true) {
    if ($('drawer').open) shut();
    const lesson=chart.lesson;
    delete chart.lesson;
    logbook[chart.reach]=chart;
    s=chart;
    cursor = null;
    choices=[];
    practice=null;
    pad.menu=false;
    render(persist);
    // A gallery link opens one annotated view. The log and subsequent
    // exports describe the route, without carrying a modal into another tab.
    if (lesson==='atlas') reachSheet();
    if (lesson==='breakwater') craftSheet(1);
    if (lesson==='watch') defenseSheet();
    if (lesson?.startsWith('roll')) rollSheet(+lesson.at(-1)-1);
  }
  function resetFromAddress() {
    const launch=location.hash==='#aurora';
    let chart;
    try { chart = location.hash&&!launch ? Shore.decode(location.hash) : Shore.fresh(); }
    catch { chart=s; toast('Unknown route code. Your chart stays open.',true); }
    activate(chart,launch);
    if (launch) postSheet(true);
  }
  function focusTile(id,scroll=true) {
    const node = tiles[id];
    node.focus({preventScroll:true});
    if (scroll) node.scrollIntoView({block:'nearest',inline:'nearest'});
  }
  function stay(id) {
    if (!id) return;
    const item = $(id);
    if (item && !item.disabled && item.offsetParent!==null) item.focus({preventScroll:true});
  }
  function showPanel() {
    $('inspector').focus({preventScroll:true});
    $('inspector').scrollIntoView({block:'start'});
  }

  function syncAtlas() {
    const chart = charts[s.reach];
    names=chart.names;
    shores=chart.shores;
    document.body.dataset.reach=String(s.reach);
    $('reachName').textContent=chart.title;
    $('reachNumber').textContent=`${s.reach+1} / ${charts.length}`;
    $('reach').setAttribute('aria-label',chart.title+' · Switch atlas');
    $('firstShore').textContent = shores[0];
    $('lastShore').textContent = shores[1];
    $('origin').innerHTML = $('destination').innerHTML = options(-1);
    ferries.forEach((button,j)=>{
      const a=shore-width+j, b=a+width;
      button.setAttribute('aria-label','Ferry between '+district(a)+' and '+district(b));
      button.title = district(a)+' ↔ '+district(b);
    });
  }
  function drawChart() {
    for (let i=0;i<count;i++) {
      const button = document.createElement('button');
      button.className = 'tile';
      button.id = 'tile'+code(i);
      button.dataset.site = String(i);
      $(i<shore?'glasswake':'stormreach').append(button);
      tiles.push(button);
    }
    for (let j=0;j<width;j++) {
      const button = document.createElement('button');
      const a = shore-width+j, b = a+width;
      button.id = 'ferry'+j;
      button.className = 'boat';
      button.setAttribute('aria-haspopup','dialog');
      button.innerHTML = icon('ferry');
      button.addEventListener('click',()=>ferrySheet(a,b));
      $('boats').append(button);
      ferries.push(button);
    }
    // Irregular depth contours and two compass rings engraved beneath the slips.
    let engraving = '';
    for (let j=-15;j<=21;j++) {
      const y = 220 + j*24;
      engraving += `<path d="M-40 ${y+120} Q90 ${y-45} 215 ${y+Math.abs(j)*8} T480 ${y-43} T850 ${y+21}"/>`;
    }
    for (const [x,y] of [[123,87],[685,538]]) {
      for (let r=30;r<360;r+=22) engraving += `<circle cx="${x}" cy="${y}" r="${r}"/>`;
      for (let r=0;r<360;r+=15) engraving += `<path transform="rotate(${r} ${x} ${y})" d="M${x} ${y}h420"/>`;
    }
    $('contours').innerHTML = `<g fill="none" stroke="#b0ecda" stroke-width=".65">${engraving}</g>`;
  }
  function drawCourse() {
    drawFrame = 0;
    const bounds = $('course').getBoundingClientRect();
    const route = chosenRoute();
    const points = route.sites.map(site => {
      const b = tiles[site].getBoundingClientRect();
      return [(b.left+b.right)/2-bounds.left,(b.top+b.bottom)/2-bounds.top];
    });
    $('course').innerHTML = points.length>1 ? `<polyline points="${points.join(' ')}" stroke="#ffe0a0" stroke-linejoin="round" stroke-width="5.5" fill="none"/>` : '';
  }
  function scheduleCourse() {
    if (!drawFrame) drawFrame = window.requestAnimationFrame(drawCourse);
  }
  function focusIndex() {
    if (cursor !== null) return cursor;
    if (s.view !== 'line') return s.to;
    const {pickup,root} = Shore.lineState(s,s.line);
    return pickup < 0 ? root : pickup;
  }
  function pips(risk) {
    return `<i class="pips${risk>=4?' high':''}" aria-hidden="true">${'<b></b>'.repeat(risk)}</i>`;
  }
  function updateHint() {
    if (cursor!==null) {
      $('hint').innerHTML=`<strong>Previewing ${district(cursor)}</strong> · A / Enter to choose · B / Esc to cancel`;
    } else if (pad.active) {
      $('hint').innerHTML='<strong>D-pad</strong> browse · A choose · X set start · LT / RT shore · View tools';
    } else if (s.view==='line') {
      $('hint').textContent='Choose a district to see its line. A check in a circle marks a stamped stop.';
    } else if (window.matchMedia('(pointer:coarse)').matches) {
      $('hint').textContent='Tap a tile to plot a route. Tap a ship to choose a ferry.';
    } else {
      $('hint').innerHTML='<strong>Choose a goal</strong> · Arrows to preview · Enter to plot · X to set the start';
    }
  }
  function renderMap() {
    if (document.body.dataset.reach!==String(s.reach)) syncAtlas();
    const route = chosenRoute(), isLine = s.view === 'line';
    const line = selectedLine();
    const ref = route.sites[0], goal = route.sites.at(-1);
    const known = matches(s.observed);
    const focus = focusIndex();
    const tabName = isLine?'Line':s.view==='mark'?'Charge':'Route';
    for (const [i,button] of tiles.entries()) {
      const port = ports[i], nth = route.sites.indexOf(i), onPath = nth>=0;
      const start = i===ref, end = i===goal, open = s.secured.has(i);
      const coast = coastAt(i);
      const logged = s.stamps[port.line]>port.stop;
      const ordered = Shore.order(i,known);
      const status = open?'secured':port.citadel?'citadel':'order open';
      const showStamp = isLine && onPath;
      const meaning = [summary(i),water[coast],status,'Threat '+port.risk,
        open? (s.rivals.has(i)?'rivals defeated':'rivals available') : ordered>=0?Atlas.jobs[ordered]:'',
        logged?'stamped':'',s.caches.has(i)?'cache collected':'',
        start?'start':'',end?'goal':'',showStamp?Atlas.lines[line]+', stop '+(nth+1):''].filter(Boolean).join(' · ');
      button.setAttribute('aria-label',meaning);
      button.title = meaning;
      button.tabIndex = focus===i ? 0 : -1;
      button.setAttribute('aria-pressed',String(isLine?onPath:end));
      button.className = ['tile',coast?'coastal':'',open?'open':'',onPath?'onpath':'',
        start?'start':'',end && !start?'goal':'',cursor===i?'cursor':''].filter(Boolean).join(' ');
      const seal = open?icon('check'):port.citadel?icon('tower'):i===home?icon('home'):'';
      const tag = start?'From':end?'To':'';
      const badge = showStamp ? `<b class="indicator${logged?' done':''}">${logged?icon('check'):nth+1}</b>` :
        onPath && nth<route.legs.length ? turnIcon(route.legs[nth].way) : end?icon('pin'):'';
      const html = `<span class="tile-top"><span class="tile-id">${code(i)}</span>${badge}
        ${tag?`<span class="dep">${tag}</span>`:''}
        <span class="signs${seal&&coast?' paired':''}">${seal}${coast?icon('wave'):''}${pips(port.risk)}</span></span><span class="tile-name">${names[i]}</span>`;
      if (shapes[i] !== html) {
        button.innerHTML = html;
        shapes[i] = html;
      }
    }
    ferries.forEach((button,j) => button.classList.toggle('chosen',route.boat>=0 && route.boat%width===j));
    $('tally').innerHTML = `<strong>${s.secured.size} / ${count}</strong><span> docks secure</span>`;
    $('narrowTrip').innerHTML = `<div><strong>${isLine?Atlas.lines[line]:district(goal)}</strong><small>${code(ref)} → ${code(goal)} · ${plural(route.legs.length,'crossing')}${route.boat>=0?' · Ferry '+code(route.boat):''}</small></div>
      <button id="inspect" class="primary">${tabName} ↓</button>`;
    updateHint();
    $('bookmarks').textContent = s.won?'Last defense complete':s.secured.size===count?'Last defense at '+names[home]:
      `${s.caches.size} / 50 caches   ·   ${s.rivals.size} / 50 rivals   ·   ${s.stamps.filter(n=>n===5).length} / 10 lines`;
    $('region').querySelector('span').textContent = regionText(s.region);
    scheduleCourse();
  }
  function direction(leg) {
    return Atlas.directions[leg.way]+(leg.ferry?' ferry':' gate');
  }
  function ribbon(route) {
    return `<ol class="ribbon" aria-label="Crossings in order">${route.sites.map((site,n) => {
      const leg = route.legs[n];
      const joint = leg ? `<span class="joint${leg.ferry?' boating':''}">${leg.ferry?icon('ferry'):icon('next')}<span class="sr">${direction(leg)} to</span></span>` : '';
      return `<li><span class="token" title="${district(site)}">${code(site)}<span class="sr"> ${names[site]}</span></span>${joint}</li>`;
    }).join('')}</ol>`;
  }
  function renderRoute() {
    const to = position(), route = chosenRoute();
    const first = route.legs[0], pending = cursor!==null;
    $('origin').value = String(s.from);
    $('destination').value = String(to);
    $('reverse').disabled = s.from === to;
    const label = first ? plural(route.legs.length,'crossing')+
      (route.boat>=0?` · <button id="compare" class="compare" aria-haspopup="dialog" title="Compare ferry crossings">${route.custom?'Via':'Ferry at'} ${code(route.boat)} ${icon('swap')}</button>`:' · On foot') : 'Current district';
    const heading = first ? `<em>${direction(first)}</em><br>to ${names[first.to]}` : 'You’re at the dock';
    const mark = first?(first.ferry?icon('ferry'):turnIcon(first.way)):icon('pin');
    $('summary').innerHTML = `<div class="heading">
        <div><span class="overline">${pending?'Preview · ':''}${label}</span><h2>${heading}</h2></div>${mark}
      </div>
      ${route.custom?`<p class="override">Track ${code(route.boat)} first, cross by ferry, then track ${code(to)}. ${route.extra?'+'+route.extra+' crossings.':'Same distance.'}</p>`:''}
      ${first?ribbon(route):'<p class="position single">Choose another tile to plot a crossing.</p>'}
      <div class="directions">
        ${pending?'<button class="gold" id="pin">Plot to '+code(to)+'</button>':
          first?'<button class="gold" id="advance">I’m at '+code(first.to)+icon('next')+'</button>':
          '<button class="gold" id="browse">Choose goal</button>'}
        <button id="steps" class="text" aria-haspopup="dialog">${first?'All steps':'Travel help'}</button>
      </div>
      ${!pending&&!route.custom&&s.from===home&&to===mailStops.at(-1)?practiceButton('postRoute'):''}`;
    renderDistrict(to);
  }
  function checklist(id,text,active,locked=false) {
    return `<button id="${id}"${checked(active)}${disabled(locked)}><span class="box">${active?icon('check'):''}</span>${text}</button>`;
  }
  function renderDistrict(site) {
    const p = ports[site], map = matches(s.observed), job = Shore.order(site,map);
    const secure = s.secured.has(site), rival = s.rivals.has(site), final = site===home && s.secured.size===count && !s.won;
    const fixed = site%shore===home, coast = water[coastAt(site)];
    const shield = Shore.shield(s,site), canJump = Shore.jump(s,site);
    const status = p.risk?(p.citadel?'Citadel · ':'')+'Threat '+p.risk:'Home port';
    let tag, title, instruction;
    if (final) {
      tag = 'Last defense';
      title = 'Defend '+names[home];
      instruction = 'Hold the home dock to begin. Clear the waves, then defeat the final guardian before rivals or freight.';
    } else if (secure) {
      tag = s.won?'Region defended':'Dock secure';
      title = rival?'Safe harbor':'Optional rival crew';
      instruction = rival?'Resupply at the mast. This dock and its rivals now reinforce neighboring districts.':
        'Track the triangle on the district map. Defeat the captain before the crew leaves.';
    } else if (job>=0) {
      tag = (fixed?'Fixed order':'Matched order') + (Atlas.orders[job].sequence?' · In order':'');
      title = Atlas.jobs[job];
      instruction = briefs[job];
    } else {
      tag = 'District order';
      title = 'Match your map';
      instruction = 'Enter two orders from your region map to reveal the jobs across both shores.';
    }
    const action = final?'<button id="won" class="secondary small-action">Mark won</button>':
      site===home && s.won?'<button id="unwon" class="small-action">Undo win</button>':
      secure || fixed?'<button id="jobList" class="small-action" aria-haspopup="dialog">All orders</button>':
      '<button id="match" class="small-action secondary" aria-haspopup="dialog">'+(job<0?'Match':'Edit')+'</button>';
    const line = Atlas.lines[p.line];
    const arrival = site===s.from?'You are here':canJump?'Fast travel unlocked':'Secure this dock for fast travel';
    $('district').innerHTML = `<div class="spread">
        <span class="overline">${code(site)} · ${shores[Number(site>=shore)]}${coast?' · '+coast:''}</span>
        <span class="risk${p.risk>=4?' high':''}">${pips(p.risk)}${status}</span>
      </div>
      <h2>${names[site]}</h2>
      <div class="info-card job">
        <div class="copy"><span class="label">${tag}</span><h3>${title}</h3></div>${action}
      </div>
      <p class="body-text">${instruction}</p>
      ${watchButton(site)}
      <div class="info-card">
        <div class="spread"><span class="overline">District log</span><button class="text small-action" id="details" aria-haspopup="dialog">Field guide</button></div>
        <div class="checks">
          ${checklist('secure','Dock secure',secure)}
          ${checklist('cache','Cache',s.caches.has(site))}
          ${checklist('rival','Rivals',rival,!secure || final)}
        </div>
        <div class="shield-line"><span class="shield-note">${icon('shield')} <b>${percent(shield.floor)}</b> arrival shield</span>
          <button class="text small-action" id="lineLink">${line} · ${s.stamps[p.line]} / 5</button>
        </div>
        <div class="passage ${canJump?'':'locked'}"><div class="spread"><b>${arrival}</b>
          ${canJump?'<button class="text small-action" id="jump">Travel rules</button>':''}</div>
          ${canJump?'<span>Leave combat and wait 4 s after a hit.</span>':''}
        </div>
      </div>`;
  }

  function watchButton(site) {
    const {last,waves,family}=Shore.defense(s,site);
    const open=last||!s.secured.has(site);
    return `<button id="defense" class="watch" aria-haspopup="dialog">
      <span class="watch-glyph" aria-hidden="true">${waves.map(n=>`<i style="height:${n*2}px"></i>`).join('')}</span>
      <span><span class="label">${!open?'Original defense':last?'Final defense':'Dock defense'}</span>
        <b>${waves.length} waves · ${family[0]} family</b></span>${icon('next')}</button>`;
  }
  function defenseSheet() {
    const site=position();
    const {last,waves,total,lead,rest,family}=Shore.defense(s,site);
    const secure=!last&&s.secured.has(site);
    const rows=waves.map((n,j)=>`<li>
        <span>Wave ${j+1}</span><span class="wave-pips" aria-hidden="true">${('<i></i>').repeat(n)}</span>
        <b>${n}</b></li>`).join('');
    openSheet('defense',last?'Final defense':'Dock defense',`<div id="watchBrief">
      <div class="watch-plan"><span class="overline">${charts[s.reach].title} · ${regionText(s.region)}</span>
      <h3>${district(site)}</h3>
      <p>${secure?'This dock is marked secure. These were its original waves. Return for supplies or track rivals instead.':
        (last?'All 50 docks are secure. Return to the home dock.':'Finish all three district checkpoints.')+
        ' Stay within 3.4 m of the mast for 1.35 s to start. Once the warning appears, move freely.'}</p>
      <div class="wave-sheet">
        <div class="spread"><b>${waves.length} waves · ${total} enemies</b><span>${lead} s warning</span></div>
        <ol class="wave-list" aria-label="Enemy count per wave">${rows}</ol>
        <div class="guardian"><span class="label">Guardian family</span><strong>${family[0]}</strong></div>
      </div>
      <p class="note">The guardian’s exact name depends on your run. Highcourt variants include ${family.slice(1,-1).join(', ')} and ${family.at(-1)}.</p></div>
      <div class="watch-tricks"><h3>Read the wave</h3>
      <p>The arrow marks the approach, then the nearest contact. Clear the wave for up to 13% health and a full magazine if you aren’t reloading. You get ${rest} s before the next warning or guardian.</p>
      ${s.reach?`<div id="valve"><b>Cooling valve</b> · Enter the cyan ring once per wave when it appears. It readies your dodge, adds shield and staggers nearby enemies. Earn 22 extra Dockcraft XP on that clear.</div>`:''}
      <p>At cover, release aim and fire. Move toward another nearby wall and press B or Ctrl. You roll to it if the path is clear, or evade if no cover is in reach.</p>
      <div class="actions"><button class="primary" id="watchSchool">${icon('book')} Dockcraft</button>
        <button id="watchRoll">Cover roll</button></div></div>
    </div>`);
  }

  function craftSheet(path=0) {
    const text=[
      'Move and press B or Ctrl to evade. From cover, release aim and fire first. Roll to another wall for the rank 4 shockwave.',
      'Press A or Space beside low cover. Release aim and fire, face incoming shots and let the cover block one.',
      'Cast a signature with LT + Y or 3, or use a class path action. Keep an uncloaked target in clear sight within 27 m.',
    ];
    const buttons=Atlas.techniques.map((name,i)=>
      `<button id="school${i}" data-craft="${i}"${checked(i===path)}>${name}</button>`).join('');
    const rows=Atlas.craft.map((tier,j)=>`<li>
      <span class="craft-tier">${j+1}</span>
      <div><b>${Atlas.perks[path][j]}</b>
      <span>${tier.xp.toLocaleString('en-US')} XP · ${tier.delay[path]/1000} s recovery</span></div>
    </li>`).join('');
    openSheet('school','Dockcraft',`<p>Open the map with D-pad right or M, then View or H. Choose with LB / RB or Left / Right. Equip with A or Enter. B or Esc cancels.</p>
      <div class="school-choices" role="group" aria-label="Preview a path">${buttons}</div>
      <p id="schoolTrigger">${text[path]}</p>
      <ol class="school-steps" aria-label="Ranks for ${Atlas.techniques[path]}">${rows}</ol>
      <p class="note">Orders, waves and deliveries train the equipped path. Every rank stays with you on both atlases. Changing paths keeps the current recovery timer. This guide only previews the skills.</p>`);
    $('school'+path).focus({preventScroll:true});
  }
  function cycleCraft(step) {
    const active=Number(document.querySelector('[data-craft][aria-pressed=true]').dataset.craft);
    craftSheet((active+step+Atlas.techniques.length)%Atlas.techniques.length);
  }
  function rollSheet(index=0) {
    const phases=[
      ['Tuck in','Pick a second wall','Stand beside cover and press A or Space. Release aim and fire. Look for a different wall a few steps away with a clear route to it. Check that Evade is ready.'],
      ['Roll','Cross the gap','Push the left stick toward the other wall and tap B. On keyboard, hold a movement key and tap Ctrl. Leave aim and fire released. A blocked path or a wall out of reach gives you a normal evade.'],
      ['Land','Check the landing','A clean roll tucks you behind the new wall. Wait for cover before peeking. Aim with LT or the right mouse button and fire with RT or the left mouse button.'],
    ];
    const [x,y]=[[69,99],[164,115],[262,99]][index];
    const rail=`<svg viewBox="0 0 330 154" id="rollDiagram" role="img" aria-label="${phases[index][1]} · top view, from left rail to right rail">
      <defs>
       <pattern id="yardGrid" width="22" height="22" patternUnits="userSpaceOnUse"><path d="M0 22V0H22" fill="none" stroke="#90d1c0" opacity=".18"/></pattern>
      </defs>
      <rect width="330" height="154" fill="url(#yardGrid)"/>
      <g fill="#ebecd3" stroke="#e7cc98" stroke-width="1">
        <rect x="18" y="53" width="103" height="19" rx="4"/><rect x="209" y="53" width="103" height="19" rx="4"/>
      </g>
      <path d="M47 23V42M92 23V42M238 23V42M283 23V42" stroke="#ec9561" stroke-width="3" stroke-linecap="round"/>
      <path d="M16 78H122M208 78H313" stroke="#6ce0c0" stroke-width="3"/>
      <path d="M69 99Q165 132 262 99" stroke="#ffe7a6" stroke-width="2" stroke-dasharray="4 4" fill="none"/>
      <path d="M248 95L262 99L254 111" stroke="#ffe7a6" stroke-width="2.5" fill="none"/>
      <g transform="translate(${x} ${y})"><circle r="12" fill="#f6bb5a" stroke="#fff4c1" stroke-width="2"/>
        <path d="M-5 4L0 -6L5 4L0 2Z" fill="#183c38" transform="rotate(${index===1?90:0})"/></g>
    </svg>`;
    openSheet('roll','Cover to cover',`<div class="school-choices" role="group" aria-label="Cover roll steps">${
      phases.map(([label],i)=>`<button data-roll="${i}" id="roll${i}"${checked(i===index)}>${i+1}. ${label}</button>`).join('')}
      </div>${rail}
      <h3 id="rollTitle">${phases[index][1]}</h3><p>${phases[index][2]}</p>
      <p class="note">A roll uses the usual evade cooldown. At rank 4, Slipstream adds a shockwave to a clean landing when Dockcraft is ready.</p>
      <div class="actions"><button id="rollSchool">Slipstream ranks</button><button id="gameKeys">Game controls</button></div>`);
    $('roll'+index).focus({preventScroll:true});
  }
  function cycleLesson(step) {
    if (dialog==='school') cycleCraft(step);
    else {
      const active=Number(document.querySelector('[data-roll][aria-pressed=true]').dataset.roll);
      rollSheet((active+step+3)%3);
    }
  }

  function renderLine() {
    const line = selectedLine();
    const {stops,n,root,secure,complete,pickup,next,total} = Shore.lineState(s,line);
    const final = root===home && s.secured.size===count && !s.won && n<=1;
    const totals = Atlas.rewards.reduce(([x,m],[a,b])=>[x+a,m+b],[0,0]);
    const title = complete?'All five docks stamped':!secure?'Secure '+names[root]:
      final?'Defend '+names[home]:stageNames[n];
    const tip = complete?'Arrive at any of these five docks with at least '+percent(freight[line].shield/10)+' of max HP as shield.':
      !secure?'Finish the order, clear the dock waves and defeat the guardian. The other stops can still be hostile.':
      final?'Clear the home dock waves and defeat the last guardian before taking this delivery.':
      stageCopy[n];
    const action = !secure ? `<button class="primary" id="openRoot">Mark ${code(root)} secure</button>` :
      complete ? '' : `<button id="stamp" class="primary"${disabled(final)}>Stamp ${code(next)}</button>`;
    const leg = n>0 && !complete && !final ? Shore.trip(pickup,next).legs[0] : null;
    const start = secure && pickup>=0 ? pickup : root;
    const ferry = Shore.trip(root,stops.at(-1)).boat;
    $('linePanel').innerHTML = `<div class="dark">
      <label class="line-picker"><span class="overline">Freight route</span>
        <select id="lineSelect">${Atlas.lines.map((name,i) => option(i,name+' · '+code(freight[i].stops[0])+' → '+code(freight[i].stops.at(-1)),line===i)).join('')}</select>
      </label>
      <div class="receipt"><strong>${n} / 5 stamped</strong><span>${total[0]} XP · ${total[1]} Alloy logged</span></div>
      <div class="progress" aria-hidden="true">${stops.map((_,j)=>'<span class="'+(j<n?'done':'')+'"></span>').join('')}</div>
      ${line===mailLine?practiceButton('postLine'):''}
    </div>
    <section class="section-body">
      <div class="spread"><span class="overline">${complete?'Line complete':secure?(n?'Resume at ':'Pickup at ')+code(pickup):'First dock locked'}</span>
        <strong class="muted">${ferry<0?'Overland':'Ferry at '+code(ferry)}</strong></div>
      <h3 style="margin-top:6px">${title}</h3>
      <p class="stamp-detail">${tip}</p>
      <ol class="stoplist">${stops.map((site,i) => {
        const done = i<n, current = i===n;
        const [xp,alloy] = Atlas.rewards[i];
        return `<li class="${done?'done':current?'current':''}">
            <span class="code">${code(site)}</span>
            <div class="names"><strong>${names[site]}</strong><small>${stageNames[i]}</small></div>
            ${done?icon('check')+'<span class="sr">Stamped</span>':''}
            <div class="reward">${i?xp+' XP<span>'+alloy+' Alloy</span>':'Pickup'}</div>
          </li>`;
      }).join('')}</ol>
      <div class="actions">${action}
        ${n?'<button id="unstamp">Undo last stamp</button>':''}
        ${!complete?`<button id="pickupRoute">Route to ${code(start)}</button>`:''}
      </div>
      ${leg?`<button id="plotLeg" class="wide secondary" style="margin-top:9px">${leg.ferry?icon('ferry'):icon('route')} ${direction(leg)} · Plot ${code(pickup)} → ${code(next)}</button>`:''}
      <p class="note">${complete?'All four deliveries earned '+totals[0]+' XP and '+totals[1]+' Alloy.':
        'Open the district map, select D and press X / R. A detour pauses delivery. Collect again at the last stamped dock.'}</p>
      <div class="spread"><small>${totals[0]} XP · ${totals[1]} Alloy · ${percent(freight[line].shield/10)} shield</small>
        <button id="lineHelp" class="text small-action">How it works</button></div>
    </section>`;
  }
  function benefits(item) {
    const [shield,mana,ammo,seconds,dash] = item;
    const gifts = [shield?'At least '+shield+'% of max HP in shield':'',
      dash?'Dodge ready now':'',mana?'+'+mana+' mana':'',
      seconds?(seconds/100)+' s off active spell cooldowns':'',
      ammo?'+'+ammo+'% of a magazine':''].filter(Boolean);
    return gifts.map(text=>'<li>'+text+'</li>').join('');
  }
  function renderWaymark() {
    const {index,info,full} = Shore.waymark(s);
    const ratio = index ? s.charge/info.target : 0;
    $('markPanel').innerHTML = `<div class="dark">
      <div class="fields">
        <label><span class="overline">Operator level</span><input id="level" type="number" step="1" min="1" max="100000000" value="${s.level}" inputmode="numeric"></label>
        <label><span class="overline">Specialty</span><select id="spec">${Atlas.specialties.map((name,i)=>option(i,name,s.spec===i)).join('')}</select></label>
      </div>
      <div class="gauge">
        <div class="meter" role="img" aria-label="${index?s.charge+' of '+info.target+' charge':'Waymark locked'}">
          <svg viewBox="0 0 110 110" aria-hidden="true">
            <circle cx="55" cy="55" r="47" fill="none" stroke="#32675e" stroke-width="8"/>
            <circle cx="55" cy="55" r="47" fill="none" stroke="#ffdb96" stroke-width="8" pathLength="100"
              stroke-dasharray="${ratio*100} 100" transform="rotate(-90 55 55)"/>
            <circle cx="55" cy="55" r="37" fill="none" stroke="#ace7d2" stroke-width="3.5" stroke-dasharray="1 5"/>
          </svg>
          <span>${index?s.charge:'5'}<small>${index?'of '+info.target:'unlock level'}</small></span>
        </div>
        <div><span class="overline">${index?'Waymark '+index:'Waymark'}</span><h2>${full?'Charge ready':index?'Building charge':'Unlock at level 5'}</h2>
          <p>${!index?'Your first charge is full when you reach level 5.':info.next?
            'Next rank at level '+info.next+'.':'Maximum rank reached.'}</p></div>
      </div>
      ${index?`<div class="meter-row"><label for="charge">Set charge</label>
        <input id="charge" type="range" min="0" max="${info.target}" value="${s.charge}" step="1">
        <output id="value" for="charge">${s.charge} / ${info.target}</output></div>`:
        '<button class="gold wide" id="tryFive">Try level 5</button>'}
    </div>
    <section class="section-body">
      <div class="spread"><h3>Log a takedown</h3><button class="text small-action" id="resetMeter"${disabled(!s.charge)}>Clear charge</button></div>
      <div class="actions">
        <button class="primary" id="kill"${disabled(!index||full)}>Enemy +1</button>
        <button class="primary" id="boss"${disabled(!index||full)}>Boss +6</button>
      </div>
      <p class="backstory">${index?'The first Heal or Nova you use at full charge gains one bonus.':'The two cards preview the bonuses at level 5.'}</p>
      <div class="perks">${['Heal','Nova'].map((name,i)=>`<article class="perk">
        <span>${i?'RB / F':'LB / E'} · ${Atlas.specialties[s.spec]}</span>
        <h3>${name}</h3>
        <ul>${benefits((index?info:Atlas.ranks[1]).gifts[s.spec*2+i])}</ul>
        <button id="${i?'nova':'heal'}" class="primary"${disabled(!full)}>Use ${name}</button>
      </article>`).join('')}</div>
      <p class="note">In the game, gates, ferries, fast travel and switching atlases keep your charge. Starting a new region or redeploying clears it. Each chart here has a separate slider to match your game.</p>
    </section>`;
  }
  function render(persist=true) {
    const previous = document.activeElement?.id;
    for (const name of Shore.views) {
      const active = name===s.view;
      $(name+'Tab').setAttribute('aria-selected',String(active));
      $(name+'Tab').tabIndex = active?0:-1;
      $(name+'Panel').hidden = !active;
    }
    renderMap();
    if (s.view==='route') renderRoute();
    if (s.view==='line') renderLine();
    if (s.view==='mark') renderWaymark();
    if (document.activeElement===document.body && previous) stay(previous);
    if (persist) remember();
  }
  function switchTab(view,focus=false) {
    if (!Shore.views.includes(view)) return;
    cursor = null;
    s.view = view;
    render();
    if (focus) stay(view+'Tab');
    announce($(view+'Tab').textContent.trim());
  }
  function select(site) {
    cursor = null;
    if (site!==s.to) s.via = null;
    s.to = site;
    s.line = ports[site].line;
    if (s.view==='mark') s.view = 'route';
    render();
    announce(s.view==='line'?Atlas.lines[s.line]:summary(site)+'. '+plural(Shore.trip(s.from,site).legs.length,'crossing')+'.');
  }
  function depart(site) {
    cursor = null;
    s.from = site;
    if ((s.from<shore)===(s.to<shore)) s.via=null;
    s.view = 'route';
    render();
    announce('Start set to '+district(site));
  }
  function plot(start,end,via=null) {
    cursor = null;
    s.from = start;
    s.to = end;
    s.via = via;
    s.view = 'route';
    select(end);
  }
  function preview(site) {
    if (site<0 || site>=count) return;
    if (s.view==='mark') s.view='route';
    cursor = site;
    render(false);
    focusTile(site);
  }
  function cancelPreview() {
    cursor = null;
    render(false);
    focusTile(focusIndex());
  }

  function openSheet(kind,title,body) {
    dialog = kind;
    $('drawer').dataset.kind=kind;
    $('drawerTitle').textContent = title;
    $('detail').innerHTML = body;
    if (!$('drawer').open) $('drawer').showModal();
    $('drawer').scrollTop = 0;
    $('close').focus({preventScroll:true});
  }
  function shut() {
    $('drawer').close();
    dialog = '';
  }
  function controlRows(entries) {
    return [['Action','Xbox','Keyboard'],...entries].map(([name,pad,key],i) =>
      `<div class="ctl-row${i?'':' head'}"><strong>${name}</strong><span>${pad}</span><span>${key}</span></div>`).join('');
  }
  function controlsSheet(field=false) {
    const planner = [
      ['Browse tiles','D-pad or left stick','Arrows or WASD'],
      ['Other shore','LT or RT','Page Up or Down'],
      ['Switch atlas','Press LS','G'],
      ['Dockcraft guide','Press RS','H'],
      ['Plot goal','A','Enter or Space'],
      ['Set start','X','X'],
      ['Find start','Y','T'],
      ['Change view','LB or RB','Q or E'],
      ['Focus tools','View','Tab'],
      ['Choose a tool','D-pad, then A','Tab, then Enter'],
      ['Scroll a guide','LT or RT','Page Up or Down'],
      ['Adjust a field','Left or right','Arrows'],
      ['Cancel or return','B','Esc'],
      ['Rehearse Aurora Post','Choose this line, then View','P'],
      ['Open controls','Menu','?'],
    ];
    const inGame = [
      ['Open map','D-pad right','M'],
      ['Browse tiles','D-pad or left stick','Arrows or WASD'],
      ['Other shore','LT or RT','Page Up or Down'],
      ['Region or district','LB or RB','Q or E'],
      ['Switch atlas','Press LS on Region','G on Region'],
      ['Dockcraft','View on map','H on map'],
      ['Track goal','A','Enter or Space'],
      ['Travel request','X on region map','R on region map'],
      ['Collect freight','D, then X','D, then R'],
      ['Board at arch','A twice','Space, then Enter'],
      ['Leave a menu','B','Esc'],
      ['Enter cover','A','Space or C'],
      ['Roll to nearby cover','B + left stick','Ctrl + move'],
      ['Peek and shoot','LT and RT','Right and left mouse'],
      ['Heal or Nova','LB or RB','E or F'],
    ];
    openSheet('controls','Controls',`<div class="dialog-tabs"><button id="chartKeys"${checked(!field)}>This chart</button><button id="gameKeys"${checked(field)}>In the game</button></div>
      <p>${field?'The regional chart names your first gate. At a crossing, confirm the trip or cancel to stay.':
        'Tap a district to plot a route. Change From to move the start. With a keyboard or pad, preview a goal before choosing it.'}</p>
      ${controlRows(field?inGame:planner)}
      <p class="note">${field?'For freight, choose the square D on the district map. For Heal and Nova release LT. With the shoulder melee layout use R3 for Nova, or LT + R3 with the quick wheel.':
        'Press a button with this page active to connect a standard Xbox pad. Center the sticks and release all buttons first. If the browser blocks gamepads on local files, use the keyboard or touch.'}</p>`);
  }
  function compareSheet() {
    const auto = Shore.trip(s.from,s.to);
    if (auto.boat<0) return;
    const rows = Array.from({length:width},(_,j) => {
      const alt = Shore.routeBetween(s.from,s.to,j);
      const to = alt.legs.find(leg=>leg.ferry).to;
      const native = alt.boat===auto.boat, active = s.via===null ? native : j===s.via;
      return `<button class="result${active?' preferred':''}" data-via="${native?-1:j}"${checked(active)}>
          <span><strong>${code(alt.boat)} → ${code(to)} · ${names[alt.boat]}</strong>
          <small>${native?'Game route':alt.extra?'+'+alt.extra+' crossings':'Same distance'}${active?' · Selected':''}</small></span>
          <span>${plural(alt.legs.length,'crossing')}</span></button>`;
    });
    openSheet('compare','Choose a ferry',`<p><b>${district(s.from)} → ${district(s.to)}</b></p>
      <p class="note">The game picks a shortest route. For a different ferry, first track the boarding district, cross using its ship arch, then track your destination.</p>
      <div class="results">${rows.join('')}</div>`);
  }
  function ferrySheet(a,b) {
    const auto = Shore.trip(s.from,s.to);
    const via = auto.boat%width===a%width?-1:a%width;
    const approach = auto.boat<0 ? '' : `<h3>On your current route</h3>
      <p>${code(s.from)} → ${code(s.to)} via ${s.from<shore?code(a):code(b)} · ${plural(Shore.routeBetween(s.from,s.to,a%width).legs.length,'crossing')}</p>
      <div class="actions"><button data-via="${via}" class="secondary">Use this ferry</button>
      <button id="compareLegs">Compare all five</button></div>`;
    openSheet('boat','Ferry '+code(a)+' ↔ '+code(b),`<p class="dialogcopy">This crossing joins ${names[a]} on ${shores[0]} to ${names[b]} on ${shores[1]}. Reach the matching arch, then press A twice on Xbox or Space and Enter on keyboard.</p>
      <div class="actions"><button class="primary" data-sail="${a}-${b}">South · ${code(a)} → ${code(b)}</button>
        <button class="primary" data-sail="${b}-${a}">North · ${code(b)} → ${code(a)}</button></div>
      ${approach}
      <h3>Reach the ferry</h3><p>Route from ${district(s.from)} to either landing. The shortest approach may use another ferry first.</p>
      <div class="actions"><button data-goal="${a}">To ${district(a)}</button><button data-goal="${b}">To ${district(b)}</button></div>`);
  }
  function travelText(to) {
    const open = Shore.jump(s,to);
    return `<h3>Fast travel</h3><p>${to===s.from?'You’re already here.':open?'Your log has this destination unlocked.':'This dock must be secured first.'}
      ${names[home]} always accepts jumps. Other docks open after their guardians fall.</p>
      <p class="note">Keep enemies at least 13.5 m away and wait four seconds after a hit. Finish waves, guardian and captain fights, vaults and lifepod deliveries. A jump can pause freight. Collect loose gear before leaving.</p>
      <p style="margin-top:12px">On the region map choose the destination, press <b>X / R</b> and confirm. This chart only tracks your route.</p>
      ${open?'<div class="actions"><button class="primary" id="arrived">I reached '+code(to)+'</button></div>':''}`;
  }
  function stepsSheet() {
    const route = Shore.routeBetween(s.from,s.to,s.via);
    const rows = route.legs.map((leg,i) => `<div class="log-step${leg.ferry?' ferry':''}">
      ${leg.ferry?icon('ferry'):turnIcon(leg.way)}
      <div><b>${i+1}. ${direction(leg)} at ${code(leg.from)}</b>
      <small>${district(leg.to)} · Threat ${ports[leg.to].risk}</small></div>
      <button data-start="${leg.to}">At ${code(leg.to)}</button></div>`).join('');
    openSheet('steps','Passage log',`<p><b>${district(s.from)} → ${district(s.to)}</b></p>
      <p class="dialogcopy">${plural(route.legs.length,'crossing')}${route.boat>=0?' · Board the ferry at '+names[route.boat]:''}</p>
      ${route.boat>=0?'<button id="compareLegs" class="text">Compare ferry crossings</button>':''}
      ${route.custom?`<p class="note">Custom crossing. Track ${code(route.boat)} first. Use the ferry arch, then track ${code(s.to)} on the other shore.</p>`:''}
      ${rows}
      <h3>At each crossing</h3>
      <p>Press <b>D-pad right / M</b> for the map. Track the goal with <b>A / Enter</b>. Walk under the arch or ferry sign and press <b>A / Space</b>. Confirm or cancel with <b>B / Esc</b>.</p>
      <p class="note">Each stop loads a district. Pick up any gear you want first. Use “At” in this chart after arriving to move the start of your route.</p>
      ${travelText(s.to)}`);
  }
  function fieldSheet() {
    const i = s.to, p = ports[i], match = matches(s.observed), job = Shore.order(i,match);
    const effect = Shore.shield(s,i);
    const adjacent = effect.neighbors.map(code).join(', ');
    const status = s.caches.has(i)?'Already logged in this district.':
      p.risk>=2?'Select the plus from at least 17 m away to track a guarded cache. Stop the carrier before the gate or timeout, then return for gear, 145 XP and 70 Alloy.':
      'Walk to the plus to collect gear, 60 XP and 25 Alloy.';
    const duty = i===home && s.secured.size===count && !s.won?'Defend '+names[home]:job<0?'Identify this order':Atlas.jobs[job];
    const notes = i===home && s.secured.size===count && !s.won?
      'Start the last defense at the mast. When it’s over, the region stays open.'+(s.region<Atlas.last?' On the region map Y / T offers a new one.':' This is the last region.'):
      (job<0?'Look up orders for two unsolved districts on your region map.':briefs[job])+
      ' Finish all three marks, hold the dock, clear the waves and defeat the guardian.';
    openSheet('field',district(i),`<p class="overline">${shores[Number(i>=shore)]} · Threat ${p.risk} · ${water[coastAt(i)] || 'Inland'}</p>
      <h3>${duty}</h3><p>${notes}</p>
      ${p.citadel?'<p class="note">Citadel guardians change attacks at two-thirds and one-third health.</p>':''}
      ${i>=shore?'<p class="note">Leave the marked area when a blue beacon appears. A squall hits three seconds later.</p>':''}
      <div class="actions"><button id="fieldDefense">Dock defense</button><button id="editJobs">Match orders</button>
        <button id="allOrders">All eight orders</button></div>
      <h3>Gear cache</h3><p>${status}</p>
      <h3>Rival crew</h3><p>After securing the dock, wait eight seconds. Track the triangle. Stay within 5 m for 1.35 seconds, then defeat the captain. Duck behind cover during a scan to interrupt it.</p>
      <h3>${percent(effect.floor)} arrival shield</h3>
      <p>Each adjacent secure dock offers 5.5% of max HP. Clearing its rivals adds 2.5%. A completed line adds 12% at all five stops. The resulting shield sets a minimum on arrival.</p>
      <p class="note">Secure neighbors · ${adjacent || 'None'}<br>Rivals cleared next door · ${effect.rivals}<br>${Atlas.lines[p.line]} · ${percent(effect.bonus)}</p>
      ${travelText(i)}`);
  }
  function lineSheet() {
    const {stops,root,n} = Shore.lineState(s,s.line);
    openSheet('line','Lantern Lines',`<p><b>${Atlas.lines[s.line]}</b> · ${code(root)} → ${code(stops.at(-1))} · ${n} of 5 stamps</p>
      <h3>Collect the case</h3><p>Secure the first dock. Open the map with D-pad right / M. Use RB / E to view the district. Select the square D, press X / R and wait by the mast.</p>
      <h3>Follow the marked exit</h3><p>Each stamp needs the previous one. A direct crossing with the case starts the next job. Other districts can still be hostile. Fast travel, changing route or a failed visit pauses delivery. Collect again at the last stamped dock.</p>
      <h3>Stop by stop</h3>
      ${stops.map((site,j) => `<div class="log-step"><div><b>${district(site)}</b><p>${stageCopy[j]}</p></div></div>`).join('')}
      <p class="note">Use Stamp after each stop in the game. The chart records progress manually. Undo removes the most recent stamp on this line.</p>`);
  }
  function postRail(state) {
    const {stops,index,n,boat} = state;
    return `<div class="post-rail" aria-label="Practice stops" role="list">
      ${stops.map((site,j)=>{
        const here=j===index, paid=j<n;
        return `<div role="listitem" class="post-seal${paid?' paid':''}"${here?' aria-current="step"':''}>
          <span>${code(site)}${paid?icon('check'):''}</span>
          <span class="sr"> ${names[site]}${paid?', stamped':''}</span>
        </div>${site===boat?'<span class="post-water" title="Ferry crossing">'+icon('ferry')+'<span class="sr">Ferry</span></span>':''}`;
      }).join('')}
    </div>`;
  }
  function postScene(state,art) {
    const {site,phase,n,carrying} = state;
    const cargo = phase==='done'?'Delivered':carrying?'Case aboard':phase==='prepare'?'Dock locked':
      !n?'Dock secure':['detour','map','region','pickup'].includes(phase)?'Case paused':
      phase==='mast'?'Return to dock':'On assignment';
    return `<div class="post-view">
      <div><span class="overline">${code(site)} · ${shores[Number(site>=shore)]}</span>
       <strong>${names[site]}</strong>
       <span class="post-count">${n} / ${state.stops.length} stamps · ${cargo}</span>
      </div>
      <svg viewBox="0 0 188 104" aria-hidden="true"><use href="#post-sea"/><use href="#post-${art}"/></svg>
    </div>`;
  }
  function postReport() {
    const walk=Atlas.auroraWalk;
    // The recorded C3 run began on Lantern Coast. The other route has
    // matching station codes, but different districts and no walk sample.
    if (s.reach || !walk) return '';
    const metres=n=>n.toLocaleString('en-US',{minimumFractionDigits:1,maximumFractionDigits:1});
    return `<div id="postReport"><strong>${metres(walk.low)}–${metres(walk.high)} m</strong>
      <p>Lantern Coast · ${walk.samples} completed scripted trips, from the C3 guardian’s defeat to delivery.</p></div>`;
  }
  function postSheet(start=false,notice='') {
    if (start) practice=Shore.aurora(s.reach);
    const state=practice.read();
    const {phase,index,n,site,leg,pickup,total,shield,stops}=state;
    const here=code(site), label=Atlas.lines[mailLine];
    const choices=[];
    const option=(op,text,key='')=>choices.push(`<button data-post="${op}" id="post_${op}">
      ${text}${key?'<kbd>'+key+'</kbd>':''}</button>`);
    let scene='beacon', title='', body='', help='', retry='';
    switch (phase) {
      case 'prepare': {
        const job=Shore.order(home,charts[s.reach].rotations);
        title='Unlock the first shipment';
        const start=job===2?'Shoot all three reactors.':`Stay by each lamp for ${Atlas.orders[job].centiseconds/100} seconds.`;
        const waves=Shore.defense({...s,secured:new Set()},home).waves.length;
        if (job===2) scene='reactor';
        body=`${start} Hold the dock for 1.35 s, clear ${waves} waves and defeat the guardian to unlock freight.`;
        help='Choose the first step. This untimed practice leaves your chart log and game saves alone.';
        option('light',job===2?'Break the reactors':'Light the lamps');
        option('wrong','Collect the case');
        retry='The dock must be secure first. '+start+' Clear the waves and defeat the guardian.';
        break;
      }
      case 'map':
        title=n?'Reissue the case here':'Open the region map';
        body=`${n?'You’re back at your last stamp.':'The guardian is down.'} Release LT, then press D-pad right or M. The map opens on Region.`;
        help='The other docks can still be hostile. If freight is unavailable, finish any active cargo hunt first.';
        option('open','Open map','D-pad → / M');
        break;
      case 'region':
        scene='chart'; title='Find the dock control';
        body='Switch from Region to District with RB or E. Use the arrows or D-pad to select the square marked D.';
        help='The same button does different things on these two maps.';
        option('district','District map','RB / E');
        option('wrong','Fast travel','X / R');
        retry='X or R on Region is for fast travel. Switch to District to request freight.';
        break;
      case 'pickup':
        scene='chart'; title=n?'Reissue at square D':'Select the dock';
        body='On District, choose the square D with the arrows or D-pad, then press X or R. Go to the mast and stay there for 1.2 seconds to load the case.';
        help=n?'Reissuing a case keeps your stamps. It does not pay again.':'The plus sign marks a cache. Switch to D to earn your first stamp.';
        option('collect',n?'Reissue at D':'Dock D','X / R');
        if (!n) option('wrong','+ Cache');
        retry='The plus sign offers salvage. Move left to the square D and press X or R to start a Lantern Line.';
        break;
      case 'gate': {
        const to=district(leg.to);
        scene=leg.ferry?'boat':'arch'; title=direction(leg)+' to '+to;
        body=leg.ferry?`Walk under the ship sign at ${here}. This ferry takes your case to ${code(leg.to)} on ${shores[Number(leg.to>=shore)]}.`:
          `Take the marked arch at ${here}. Keep the case with you by going directly to ${code(leg.to)}.`;
        help='Press A or Space at the exit to request a crossing. Check the destination before confirming.';
        option('request',leg.ferry?'Board ferry':'Use arch','A / Space');
        option('detour','Try a detour');
        break;
      }
      case 'confirm':
        scene=leg.ferry?'boat':'arch'; title=`Cross to ${district(leg.to)}?`;
        body='Confirm with a second press. Loose items and unfinished defenses reset. At the next dock, walk up to the mast to start your task.';
        help=`${direction(leg)} · ${here} → ${code(leg.to)}`;
        option('confirm','Confirm','A / Enter');
        option('cancel','Stay here','B / Esc');
        break;
      case 'detour':
        scene='case'; title='The case stayed behind';
        body=`A detour or fast travel pauses delivery. Return to ${district(pickup)}, your last stamped dock. Open District again to reissue the case.`;
        help=`You still have ${plural(n,'stamp')}. To pause on purpose, use Y or T on the District map.`;
        option('resume','Go back to '+code(pickup));
        break;
      case 'core':
        scene='case'; title='Locate the signal core';
        body='Reach the dock to reveal the loose core. Follow the signal, collect it and bring it back to the same mast.';
        help='The marker changes when you pick up the core.';
        option('wrong','Leave for '+code(leg.to));
        option('retrieve','Recover core');
        retry=`The case needs a fresh stamp at ${here}. Collect the core first.`;
        break;
      case 'relay':
        scene='relay'; title='Protect the relay';
        body='Reach the mast. '+stageCopy[index];
        help='Use A or Space beside cover. Stay in range as enemies close in. The dock stamps the case when the relay fills.';
        option('guard','Hold near the relay');
        option('wrong','Chase attackers');
        retry='The relay stops charging outside 8 m. Stay close and block incoming fire.';
        break;
      case 'storm':
        scene='storm'; title='Redirect the storm';
        body='Reach the dock, then find the blue light. Aim from inside 29 m with a clear sight line. Accumulate 2.4 seconds of aim and dodge the ground strikes.';
        help='Choose the action here. In the game, hold LT or the right mouse button to aim.';
        option('wrong','Shoot the light');
        option('aim','Aim','LT / RMB');
        retry='Use aim, then sidestep the strike and aim again. You can split the 2.4 seconds.';
        break;
      case 'terminal':
        scene='arch'; title='The final handoff';
        body='Approach the dock. Watch for the marked quartermaster and dodge the ground strikes. Which target unlocks the return?';
        help='You can finish this delivery while the district is still hostile.';
        option('fight','The quartermaster');
        option('wrong','Every enemy');
        retry='The marked quartermaster is the delivery target. Defeat that officer and return the case.';
        break;
      case 'mast':
        scene='beacon'; title='Return to the mast';
        body=`Bring the case back to ${district(site)}. Stay near the dock mast for 1.2 seconds to earn this stamp.`;
        help='Stepping away drains the handoff meter. Wait for your receipt before leaving.';
        option('return','Hand over at '+here);
        break;
      case 'done':
        scene='case'; title='All five stops rehearsed';
        body=`The four deliveries earn ${total[0]} XP and ${total[1]} Alloy in the game. All five docks add ${percent(shield)} of max HP to your arrival shield floor.`;
        help='Your chart log is unchanged. Add stamps in Lantern Lines as you earn them in the game.';
        option('exit','Back to chart');
        option('again','Try again');
        break;
    }
    openSheet('aurora',label+' · Practice',`<section id="postSession" data-phase="${phase}" data-stamps="${n}" data-crossings="${index}" data-ferries="${state.ferries}">
      ${postScene(state,scene)}${postRail(state)}
      <div class="post-copy"><h3 id="postTitle">${title}</h3><p id="postBrief">${body}</p></div>
      ${phase==='done'?postReport():''}
      <p id="postNote" role="status">${notice||help}</p>
      <div id="postActions" role="group" aria-labelledby="postTitle" aria-describedby="postBrief postNote">${choices.join('')}</div>
      <div class="post-foot">Choose a response · ← → or D-pad · Enter or A</div>
    </section>`);
    $('postNote').dataset.retry=retry;
    const first=phase==='pickup'&&!n?$('post_wrong'):$('postActions').querySelector('button');
    first.focus({preventScroll:true});
    announce(district(site)+'. '+title+'. '+body);
  }
  function reply(op) {
    if (!practice||!$('drawer').open||dialog!=='aurora'||!$('post_'+op)) return;
    if (op==='exit') {shut();return;}
    if (op==='again') {postSheet(true);return;}
    if (op==='wrong') {
      $('postNote').classList.add('retry');
      $('postNote').textContent=$('postNote').dataset.retry;
      return;
    }
    if (practice.choose(op)) postSheet(false,op==='cancel'?'Crossing cancelled. You still have the case.':'');
  }
  function cancelHandoff() {
    if (dialog!=='aurora'||!$('drawer').open||practice?.read().phase!=='confirm') return false;
    reply('cancel');return true;
  }
  function tryCollect() {
    const choice=document.activeElement?.dataset.post;
    if (choice==='collect'||choice==='wrong') reply(choice);
  }
  function allOrders() {
    openSheet('orders','Eight district orders',`<p>Finish three checkpoints, hold the dock to begin the waves and defeat the guardian. Courier and race gates follow a fixed sequence.</p>
      ${Atlas.jobs.map((job,j)=>`<div class="log-step"><div><b>${job}</b><p>${briefs[j]}</p></div></div>`).join('')}
      <div class="actions"><button id="editJobs" class="primary">Match my orders</button></div>`);
  }
  function firstPair() {
    const available = names.map((_,i)=>i).filter(i=>i%shore!==home && !s.secured.has(i));
    for (const i of available) for (const j of available) {
      if (i<j && new Set(charts[s.reach].rotations.map(row=>row[i]+row[j])).size===charts[s.reach].rotations.length) {
        return [i,j];
      }
    }
    return [available[0]??0,available[1]??(available[0]===1?2:1)];
  }
  function evidenceRow(site,job,n) {
    return `<div class="fields observed">
      <label><span class="label">District ${n+1}</span>
        <select class="observedSite" id="sighting${n}">${options(site,i=>i%shore!==home)}</select></label>
      <label><span class="label">Order on the map</span>
        <select class="observedJob" id="order${n}">${option(-1,'Choose order',job<0)}${Atlas.jobs.map((name,i)=>option(i,name,job===i)).join('')}</select></label>
    </div>`;
  }
  function assess() {
    const rows = [...$('detail').querySelectorAll('.observed')].map(row => [
      +row.querySelector('.observedSite').value,+row.querySelector('.observedJob').value]);
    choices = rows.filter(([,j])=>j>=0);
    const candidates = matches(choices);
    const duplicate = new Set(choices.map(([i])=>i)).size!==choices.length;
    const valid = !duplicate && !!candidates.length;
    const countKnown = names.filter((_,i)=>Shore.order(i,candidates)>=0).length;
    const report = duplicate?'Choose a different district on each row.':
      !valid?'These orders do not fit the same region. Check the tile and its order.':
      candidates.length===1?'Matched all 50 districts on both shores.':
      choices.length?countKnown+' districts identified. Add a different order to narrow the remaining '+candidates.length+' patterns.':
      'C3 and H3 have fixed orders. Match two other docks to fill this chart.';
    $('evidenceReport').textContent = report;
    $('evidenceReport').classList.toggle('invalid',!valid);
    $('applyJobs').disabled = !valid || !choices.length;
    $('addRow').disabled = rows.length>=4 || candidates.length===1;
  }
  function addObservation() {
    const used = [...$('detail').querySelectorAll('.observedSite')].map(el=>+el.value);
    const possible = matches(choices);
    const remaining = names.map((_,i)=>i).filter(i=>i%shore!==home && !used.includes(i));
    const score = i=>new Set(possible.map(row=>row[i])).size+(s.secured.has(i)?0:10);
    const suggest = remaining.sort((a,b)=>score(b)-score(a))[0];
    if (used.length<4 && suggest!==undefined) {
      $('evidence').insertAdjacentHTML('beforeend',evidenceRow(suggest,-1,used.length));
      assess();
      $('sighting'+used.length).focus();
    }
  }
  function matchSheet() {
    const current = s.observed.map(row=>[...row]);
    const pair = firstPair();
    while (current.length<2) {
      const pick = pair.find(site=>!current.some(([i])=>i===site));
      current.push([pick,-1]);
    }
    openSheet('match','Match your map',`<p><b>${regionText(s.region)}</b> · Open the region map with <b>D-pad right / M</b>. Choose an unfinished district and read its order from the side panel. Then choose a second district.</p>
      <p class="note">Try A1 and A2 first. If a restored dock hides its order, choose another unfinished district. C3 and H3 have fixed jobs.</p>
      <div id="evidence">${current.map(([site,job],j)=>evidenceRow(site,job,j)).join('')}</div>
      <p id="evidenceReport" class="note" role="status"></p>
      <div class="actions"><button id="addRow">Add district</button><button id="applyJobs" class="primary">Apply orders</button></div>
      <div class="actions"><button id="clearJobs" class="text">Clear matches</button><button id="allOrders" class="text">Read all orders</button></div>`);
    assess();
  }

  function findSheet() {
    const filters = [['all','All districts'],['open','Unfinished districts'],['citadel','Citadels'],['coast','Coastal districts'],
      ['rivals','Rival crews'],['cache','Unclaimed caches'],['guarded','Guarded caches'],['line','Available line pickups'],
      ['jump','Fast-travel docks']];
    openSheet('find','Find a district',`<p>Closest crossings from <strong>${district(s.from)}</strong>. Distances use the game’s standard route.</p>
      <div class="fields"><label><span class="label">Name, code or guardian</span><input type="text" id="search" placeholder="C3 or ${names[home]}" maxlength="40" autocomplete="off"></label>
        <label><span class="label">Activity</span><select id="filter">
         ${filters.map(([id,name])=>option(id,name)).join('')}
         <optgroup label="Open dock defenses">${[2,3,4,5].map(n=>option('waves'+n,n+' waves')).join('')}</optgroup>
         <optgroup label="Unfinished orders">${Atlas.jobs.map((name,j)=>option('job'+j,name)).join('')}</optgroup>
        </select></label></div>
      <div class="spread"><p class="muted" id="resultCount" role="status"></p><button id="editJobs" class="text">Match orders</button></div>
      <p class="note" id="findNote" hidden>Only identified orders are shown. Match your map for full results.</p>
      <div id="results" class="results"></div>`);
    showResults();
    if (!pad.menu && window.matchMedia('(pointer:fine)').matches) $('search').focus();
  }
  function showResults() {
    const filter = $('filter').value, query = $('search').value.toLowerCase().trim();
    const patterns = matches(s.observed), final = s.secured.size===count && !s.won;
    const orderOnly = filter.startsWith('job'), byWave = filter.startsWith('waves');
    const rows = [];
    for (const [i,port] of ports.entries()) {
      const coast = water[coastAt(i)];
      const secure = s.secured.has(i), job = Shore.order(i,patterns);
      const line = Shore.lineState(s,port.line);
      const rival = secure && !s.rivals.has(i) && !(i===home && final);
      const plan=Shore.defense(s,i);
      const normal=summary(i).toLowerCase().includes(query);
      const alias=normal?-1:plan.family.findIndex(title=>title.toLowerCase().includes(query));
      if (!normal && (alias===-1 || (secure&&!plan.last))) continue;
      if (byWave && ((secure&&!plan.last) || 'waves'+plan.waves.length!==filter)) continue;
      if (filter==='open' && secure) continue;
      if (filter==='citadel' && !port.citadel) continue;
      if (filter==='coast' && !coast) continue;
      if (filter==='rivals' && !rival) continue;
      if (filter==='cache' && s.caches.has(i)) continue;
      if (filter==='guarded' && (s.caches.has(i) || port.risk<2)) continue;
      if (filter==='line' && (line.pickup!==i || (i===home && final))) continue;
      if (filter==='jump' && !Shore.jump(s,i)) continue;
      if (orderOnly && (secure || 'job'+job!==filter)) continue;
      const trip = Shore.trip(s.from,i);
      const task = i===home && final?'Last defense':secure?(rival?'Rival crew':'Secure'):
        job<0?'Unmatched order':Atlas.jobs[job];
      const display = filter==='line'?Atlas.lines[port.line]:filter==='cache'||filter==='guarded'?
        (port.risk>=2?'Guarded cache':'Gear cache'):task;
      const watch=byWave||!normal?`${plan.waves.length} waves · ${plan.family[0]} family`:'';
      const details = [coast,display,watch,alias>0?'Possible variant · '+plan.family[alias]:'',
        trip.boat>=0?'Ferry '+code(trip.boat):''].filter(Boolean);
      rows.push({site:i,count:trip.legs.length,title:details.join(' · ')});
    }
    rows.sort((a,b)=>a.count-b.count || ports[a.site].risk-ports[b.site].risk || a.site-b.site);
    $('resultCount').textContent = plural(rows.length,'district');
    $('findNote').hidden = !orderOnly || patterns.length===1;
    $('results').innerHTML = rows.length ? rows.map(({site,count,title})=>
      `<button class="result" data-goal="${site}"><span><strong>${district(site)}</strong>
        <small>${title}</small></span><span>${count?plural(count,'crossing'):'Here'}</span></button>`).join('') :
      '<p class="note">No matching docks. Check the activity or search another part of the name.</p>';
  }
  function reachSheet() {
    const active=s.reach, to=1-active;
    const secured=logbook.reduce((n,page)=>n+page.secured.size,0);
    const cards=charts.map((chart,id)=>{
      const page=logbook[id], route=Shore.trip(page.from,page.to);
      const stops=[route.sites[0],route.sites.at(-1)].map(i=>code(i)).join(' → ');
      return `<article class="atlas-card" data-atlas="${id}">
        <span class="overline">${id===active?'Open chart':'Other chart'} · ${regionText(page.region)}</span>
        <h3>${chart.title}</h3><span>${chart.shores.join(' · ')}</span>
        <div class="dock-progress"><i style="width:${page.secured.size/count*100}%"></i></div>
        <div class="spread"><b>${page.secured.size} / ${count} secure</b><span>${stops}</span></div>
      </article>`;
    }).join('');
    openSheet('atlas','Switch atlas',`<div class="atlas-pair">${cards}</div>
      <div class="atlas-action"><strong>${secured} / ${count*charts.length} docks</strong>
        <button id="visitReach" class="primary">Open ${charts[to].title} ${icon('next')}</button></div>
      <p class="note">Switch freely here. Both logs stay in this tab. Before closing or reloading, use <b>Route link</b> on each chart to save or copy its full log.</p>
      <h3>Cross in the game</h3>
      <p>Secure a dock on ${charts[0].title} to unlock ${charts[1].title}. Open the map with D-pad right or M. On Region, press the left stick (L3) or G, then A or Enter to confirm. B or Esc cancels.</p>
      <p>You arrive at C3 ${charts[to].names[home]} on your first visit and return to the last district you visited there. Collect loose gear first. Finish fights and deliveries. Stay at least 13.5 m from enemies and wait four seconds after a hit.</p>
      <div class="actions"><button id="atlasSchool">${icon('book')} Dockcraft guide</button><button id="gameKeys">Game controls</button></div>`);
    $('visitReach').focus({preventScroll:true});
  }
  function visitReach() {
    activate(logbook[1-s.reach]);
    const title=charts[s.reach].title+' · '+regionText(s.region);
    focusTile(focusIndex());
    toast(title+' opened.');
    announce(title+'. '+district(position()));
  }
  function regionSheet() {
    const lane=s.reach?1:3;
    openSheet('region','Chart settings',`<h3>${charts[s.reach].title} · ${regionText(s.region)}</h3>
      <p>${s.secured.size} docks secure · ${s.stamps.filter(n=>n===5).length} lines complete · ${s.won?'Last defense won':'Last defense open'}</p>
      <p class="note">Every region here has a beach at C${lane}, an ocean crossing at E${lane} and a tidal delta at F${lane}. Extra coastal districts follow a nine-region cycle.</p>
      <div class="actions"><button id="editJobs" class="primary">Match district orders</button>
      <button id="allOrders">All orders</button></div>
      <div class="actions"><button id="regionAtlas">${icon('swap')} Switch atlas</button>
        <button id="regionSchool">${icon('book')} Dockcraft guide</button></div>
      <h3>Plot another region</h3>
      <p>Use the region number on your game map. Changing it clears this chart’s district log, order matches, stamps and Waymark charge. It keeps your level and specialty.</p>
      <div class="fields"><label><span class="label">Region · 1 to ${Atlas.last.toLocaleString('en-US')}</span>
        <input id="regionValue" type="number" inputmode="numeric" min="1" max="${Atlas.last}" step="1" value="${s.region}"></label></div>
      <div class="actions"><button id="setRegion" class="primary" disabled>Change region</button>
        <button id="reset" class="warn">Reset chart</button></div>
      <p class="note">Only this chart changes. ${s.region===Atlas.last?'This is the last region here. You can keep exploring after the final defense.':
        'To start another region in the game, finish the last defense at '+names[home]+', press Y / T on the map and confirm. You start at C3.'}</p>`);
  }
  function confirmSheet(title,body,action,positive) {
    openSheet('confirm',title,`<p>${body}</p>
      <div class="actions"><button id="cancel">Cancel</button><button class="primary" id="approve">${positive}</button></div>`);
    $('approve').addEventListener('click',()=>{ shut(); action(); },{once:true});
    $('cancel').focus();
  }
  function applyRegion(region) {
    if (region===s.region || !Number.isInteger(region) || region<1 || region>Atlas.last) return;
    confirmSheet('Switch to '+regionText(region)+'?',
      'This clears progress on the open chart. Use Route link to keep a copy before switching.',
      ()=>{ activate(Shore.nextRegion(s,region)); toast(regionText(region)+' opened.'); },
      'Switch region');
  }
  function saveLocal() {
    try {
      localStorage.setItem(localKey(s.reach),Shore.encode(s));
      $('loadHere').disabled = false;
      $('copyReport').textContent = 'Chart saved in this browser for '+charts[s.reach].title+' at this file location.';
    } catch {
      $('copyReport').textContent = 'This browser blocked local storage. Keep a full log code instead.';
    }
  }
  function savedChart() {
    try {
      const text = localStorage.getItem(localKey(s.reach));
      const saved = text ? Shore.decode(text) : null;
      return saved?.reach===s.reach ? saved : null;
    } catch { return null; }
  }
  async function copyShare() {
    $('code').focus();
    $('code').select();
    const target = $('copyReport'), value = $('code').value;
    try {
      await navigator.clipboard.writeText(value);
      target.textContent = 'Code copied. Paste it into Route link on another chart.';
    } catch {
      target.textContent = 'Select the code and copy it using Ctrl+C or your browser’s Copy action.';
    }
  }
  function loadShared(chart) {
    if (!chart) {
      $('copyReport').textContent = 'No saved chart is available in this browser.';
      return;
    }
    const name=charts[chart.reach].title;
    confirmSheet('Open this chart?','Open '+Shore.district(chart.from,chart.reach)+' → '+Shore.district(chart.to,chart.reach)+' in '+
      name+' · '+regionText(chart.region)+'? This replaces the '+name+' working log. The other atlas and both saved copies stay intact.',
      ()=>{activate(chart);toast('Opened '+name+' · '+regionText(s.region)+'.');},'Open chart');
  }
  function shareSheet() {
    const stored = savedChart();
    const route = chosenRoute();
    openSheet('share','Route link',`<p class="overline">${charts[s.reach].title} · ${regionText(s.region)}</p>
      <p><b>${district(route.sites[0])} → ${district(route.sites.at(-1))}</b></p>
      <p class="note">Copy a code to paste into another Shore Chart or add it to the end of the chart’s file address. A route code includes the region and matched jobs. Use the full log to carry over your marks.</p>
      <div class="dialog-tabs hash-block"><button id="briefCode" aria-pressed="true">Route only</button><button id="fullCode" aria-pressed="false">Full log</button></div>
      <label class="control"><span class="label">Share code</span><textarea id="code" rows="2" readonly spellcheck="false"></textarea></label>
      <div class="actions"><button id="copy" class="primary">Copy code</button><button id="saveHere">Save in browser</button></div>
      <p id="copyReport" class="note" role="status">${stored?'Saved here · '+regionText(stored.region)+' · '+code(stored.from)+' → '+code(stored.to):
        'Save in browser keeps a separate full log per atlas at this location. Codes exclude local paths.'}</p>
      <h3>Open a route</h3>
      <p class="note">Codes with <b>reach=cinder</b> open Cinder Sound. Earlier codes always open Lantern Coast.</p>
      <label class="control"><span class="label">Paste a code</span>
        <textarea id="paste" rows="2" maxlength="1400" spellcheck="false" placeholder="#C3-G3"></textarea></label>
      <div class="actions"><button id="loadCode" class="primary">Open code</button>
        <button id="loadHere"${disabled(!stored)}>Load saved chart</button></div>
      <p id="pasteReport" role="alert" class="notice"></p>`);
    setShareCode(false);
  }
  function setShareCode(full) {
    const stops = freight[s.line].stops;
    const source = !full && s.view==='line'?{...s,from:stops[0],to:stops.at(-1),via:null}:s;
    $('code').value = Shore.encode(source,full);
    $('briefCode').setAttribute('aria-pressed',String(!full));
    $('fullCode').setAttribute('aria-pressed',String(full));
  }
  function toggleDock(site) {
    const p=ports[site], removes=s.secured.has(site);
    const flags = [s.won?'the last defense':'',s.rivals.has(site)?'its rival win':'',
      !p.stop && s.stamps[p.line]?Atlas.lines[p.line]+' stamps':''].filter(Boolean);
    const commit = () => {
      Shore.toggleDock(s,site);
      render();
      toast(code(site)+(removes?' marked open.':' marked secure.'));
    };
    if (removes && flags.length) {
      confirmSheet('Unmark '+code(site)+'?','This correction also removes '+flags.join(' and ')+
        ' from this chart. Gear caches stay recorded.',commit,'Unmark');
    } else commit();
  }
  function adjustLevel(value) {
    if (!Number.isInteger(value) || value<1 || value>100000000) {
      $('level').value = String(s.level);
      toast('Use a whole level between 1 and 100,000,000.',true);
      return;
    }
    Shore.setLevel(s,value);
    render();
    stay('level');
  }
  function applyCharge(value) {
    const {index,info} = Shore.waymark(s);
    if (!index || !Number.isInteger(value) || value<0 || value>info.target) return;
    s.charge=value;
    render();
    stay('charge');
  }
  function useStamp(step) {
    if (Shore.stamp(s,s.line,step)) {
      render();
      toast(Atlas.lines[s.line]+' · '+s.stamps[s.line]+' of 5 stamped.');
      if (step===1 && s.stamps[s.line]===5) stay('unstamp');
    }
  }
  function commitPreview() {
    if (cursor!==null) select(cursor);
  }
  function action(id) {
    switch (id) {
      case 'reach':
      case 'regionAtlas': reachSheet(); return;
      case 'visitReach': visitReach(); return;
      case 'regionSchool':
      case 'rollSchool':
      case 'schoolQuick':
      case 'atlasSchool':
      case 'watchSchool': craftSheet(); return;
      case 'defense':
      case 'fieldDefense': defenseSheet(); return;
      case 'watchRoll': rollSheet(); return;
      case 'postRoute':
      case 'postLine': postSheet(true); return;
      case 'close':
      case 'cancel': shut(); return;
      case 'controls':
      case 'chartKeys': controlsSheet(false); return;
      case 'gameKeys': controlsSheet(true); return;
      case 'region': regionSheet(); return;
      case 'find': findSheet(); return;
      case 'share': commitPreview(); shareSheet(); return;
      case 'match':
      case 'editJobs': matchSheet(); return;
      case 'jobList':
      case 'allOrders': allOrders(); return;
      case 'addRow': addObservation(); return;
      case 'applyJobs':
        if (choices.length && matches(choices).length) {
          s.observed = choices;
          shut(); render();
          toast(matches(choices).length===1?'Orders matched for all 50 districts.':'Order clues saved.');
        }
        return;
      case 'clearJobs':
        s.observed = [];
        shut(); render();
        toast('Cleared order matches.');
        return;
      case 'setRegion': applyRegion($('regionValue').valueAsNumber); return;
      case 'reset':
        confirmSheet('Reset this chart?','Open a fresh '+names[home]+' chart and clear only the '+charts[s.reach].title+' working log. Your browser saves stay available.',
          ()=>{activate(Shore.fresh(s.reach));toast('Fresh chart opened.');},'Reset chart');
        return;
      case 'briefCode': setShareCode(false); return;
      case 'fullCode': setShareCode(true); return;
      case 'copy': copyShare(); return;
      case 'saveHere': {
        const current=savedChart();
        if (current && Shore.encode(current)!==Shore.encode(s)) {
          confirmSheet('Replace the saved chart?','The saved route from '+code(current.from)+' to '+code(current.to)+' will be replaced.',
            ()=>{shareSheet();saveLocal();},'Save this chart');
        } else saveLocal();
        return;
      }
      case 'loadHere': loadShared(savedChart()); return;
      case 'loadCode':
        try { loadShared(Shore.decode($('paste').value)); }
        catch { $('pasteReport').textContent = 'Invalid code. Try #C3-G3 or a full log copied from this chart.'; }
        return;
      case 'arrived': shut(); depart(s.to); toast('Updated start to '+code(s.to)+'.'); return;
      case 'pin': commitPreview(); return;
      case 'browse':
      case 'return':
        pad.menu=false;
        focusTile(focusIndex());
        return;
      case 'inspect': showPanel(); return;
    }
    commitPreview();
    switch (id) {
      case 'reverse': plot(s.to,s.from,s.via); return;
      case 'steps': stepsSheet(); return;
      case 'compare':
      case 'compareLegs': compareSheet(); return;
      case 'details': fieldSheet(); return;
      case 'jump': openSheet('jump','Travel to '+code(s.to),travelText(s.to)); return;
      case 'advance': {
        const leg=Shore.routeBetween(s.from,s.to,s.via).legs[0];
        if (leg) { depart(leg.to); toast('Chart start moved to '+district(leg.to)+'.'); }
        return;
      }
      case 'secure': toggleDock(s.to); return;
      case 'cache':
      case 'rival': {
        if (id==='rival' && (!s.secured.has(s.to) || (s.to===home && s.secured.size===count && !s.won))) return;
        const set = id==='cache'?s.caches:s.rivals;
        if (!set.delete(s.to)) set.add(s.to);
        render();
        return;
      }
      case 'won':
        if (s.to===home && s.secured.size===count) {s.won=true;render();toast('Last defense recorded.');}
        return;
      case 'unwon':
        if (s.to===home && s.won) {s.won=false;render();toast('Last defense reopened in the log.');}
        return;
      case 'lineLink': s.line=ports[s.to].line; switchTab('line',true); return;
      case 'lineHelp': lineSheet(); return;
      case 'openRoot': toggleDock(freight[s.line].stops[0]); stay('stamp'); return;
      case 'stamp': useStamp(1); return;
      case 'unstamp': useStamp(-1); return;
      case 'pickupRoute': {
        const {pickup,root} = Shore.lineState(s,s.line);
        plot(s.from,pickup>=0?pickup:root);
        return;
      }
      case 'plotLeg': {
        const {pickup,next} = Shore.lineState(s,s.line);
        if (pickup>=0 && next>=0) plot(pickup,next);
        return;
      }
      case 'tryFive': adjustLevel(5); return;
      case 'resetMeter': applyCharge(0); return;
      case 'kill':
      case 'boss':
        if (Shore.earn(s,id==='boss'?6:1)) {
          render();
          if (Shore.waymark(s).full) {toast('Waymark ready. Choose Heal or Nova.');stay('heal');}
        }
        return;
      case 'heal':
      case 'nova':
        if (Shore.spend(s)) {
          render();
          toast('Charge spent on '+(id==='heal'?'Heal':'Nova')+'.');
          stay('kill');
        }
        return;
    }
  }
  document.addEventListener('click',event=>{
    if (event.target.id==='skip') {event.preventDefault();showPanel();return;}
    const button=event.target.closest('button');
    if (!button || button.disabled) return;
    const d=button.dataset;
    if (d.post) reply(d.post);
    else if (d.craft!==undefined) craftSheet(+d.craft);
    else if (d.roll!==undefined) rollSheet(+d.roll);
    else if (d.site!==undefined) select(+d.site);
    else if (d.tab) switchTab(d.tab);
    else if (d.sail) {shut();plot(...d.sail.split('-').map(Number));}
    else if (d.via!==undefined) {shut();plot(s.from,s.to,+d.via<0?null:+d.via);}
    else if (d.goal!==undefined) {shut();plot(s.from,+d.goal);}
    else if (d.start!==undefined) {shut();depart(+d.start);}
    else if (!button.classList.contains('boat')) action(button.id);
  });
  document.addEventListener('change',event=>{
    const input = event.target;
    switch (input.id) {
      case 'filter': showResults();break;
      case 'origin': depart(+input.value);break;
      case 'destination': select(+input.value);break;
      case 'lineSelect':
        cursor=null;
        s.line=+input.value;
        render();
        stay('lineSelect');
        break;
      case 'level': adjustLevel(input.valueAsNumber);break;
      case 'spec':
        s.spec=+input.value;
        render();
        stay('spec');
        break;
      case 'charge': applyCharge(+input.value);break;
    }
    if (input.closest('.observed')) assess();
  });
  document.addEventListener('input',event=>{
    const input = event.target;
    if (input.id==='search') showResults();
    if (input.id==='charge') $('value').textContent=input.value+' / '+Shore.waymark(s).info.target;
    if (input.id==='regionValue') {
      const n=input.valueAsNumber;
      $('setRegion').disabled = !Number.isInteger(n) || n<1 || n>Atlas.last || n===s.region;
    }
  });
  $('drawer').addEventListener('close',()=>{if (!$('drawer').open) {dialog='';practice=null;}});
  $('drawer').addEventListener('contextmenu',event=>{
    if (dialog==='aurora'&&event.target.closest('#post_aim')) {event.preventDefault();reply('aim');}
  });
  $('drawer').addEventListener('click',event=>{
    if (event.target!==$('drawer')) return;
    const r=$('drawer').getBoundingClientRect();
    if (event.clientX<r.left || event.clientX>r.right || event.clientY<r.top || event.clientY>r.bottom) shut();
  });

  const directions = {arrowup:0,w:0,arrowright:1,d:1,arrowdown:2,s:2,arrowleft:3,a:3};
  function changeView(step) {
    const names=Shore.views, index=names.indexOf(s.view);
    switchTab(names[(index+step+names.length)%names.length],true);
  }
  function mapMove(way) {
    const item=document.activeElement;
    const here=item.matches('.tile') ? +item.dataset.site : focusIndex();
    const next=way===4?(here+shore)%count:ports[here].neighbors[way];
    if (next>=0) preview(next);
  }
  function postFocus(step) {
    const choices=[...$('postActions').querySelectorAll('button')];
    const i=choices.indexOf(document.activeElement);
    const next=choices[i<0?0:(i+step+choices.length)%choices.length];
    next.focus();
    next.scrollIntoView({block:'nearest'});
  }
  function postKey(event) {
    const key=event.key.toLowerCase(),phase=practice.read().phase;
    if (key==='escape') {
      if (event.repeat || cancelHandoff()) event.preventDefault();
      return;
    }
    if (key==='enter'||key===' ') {
      if (event.repeat) event.preventDefault();
      return;
    }
    if (!['arrowup','arrowright','arrowdown','arrowleft','m','e','q','r'].includes(key)) return;
    event.preventDefault();
    if (event.repeat) return;
    if (phase==='map'&&(key==='m'||key==='arrowright')) reply('open');
    else if (phase==='region'&&(key==='e'||key==='q')) reply('district');
    else if (phase==='region'&&key==='r') reply('wrong');
    else if (phase==='pickup'&&key==='r') tryCollect();
    else if (key.startsWith('arrow')) postFocus(key==='arrowleft'||key==='arrowup'?-1:1);
  }
  function scrollGuide(direction) {
    const drawer=$('drawer');
    const overlap=drawer.querySelector('.drawerhead').offsetHeight+26;
    drawer.scrollTop+=direction*Math.max(32,drawer.clientHeight-overlap);
  }
  document.addEventListener('pointerdown',()=>{if (pad.active) {pad.active=false;pad.menu=false;updateHint();}});
  document.addEventListener('keydown',event=>{
    if (pad.active) {pad.active=false;pad.menu=false;updateHint();}
    if (event.key==='Enter' && event.target.matches('input[type="number"]')) {event.preventDefault();event.target.blur();return;}
    if (event.altKey || event.metaKey || event.ctrlKey) return;
    if ($('drawer').open) {
      if (dialog==='aurora') postKey(event);
      else if (['PageUp','PageDown'].includes(event.key) && !event.target.matches('input,select,textarea')) {
        event.preventDefault();
        scrollGuide(event.key==='PageUp'?-1:1);
      }
      if (['school','roll'].includes(dialog) && ['ArrowLeft','ArrowRight'].includes(event.key)) {
        event.preventDefault();
        if (!event.repeat) cycleLesson(event.key==='ArrowRight'?1:-1);
      }
      return;
    }
    const node = event.target;
    const key = event.key.toLowerCase();
    if (node.matches('select,input,textarea')) return;
    if (key==='g') {event.preventDefault();if (!event.repeat) reachSheet();return;}
    if (key==='h') {event.preventDefault();if (!event.repeat) craftSheet();return;}
    if (key==='p') {event.preventDefault();if (!event.repeat) postSheet(true);return;}
    if ((key==='enter'||key===' ') && event.repeat && node.matches('button')) {event.preventDefault();return;}
    if (key==='?') {event.preventDefault();controlsSheet();return;}
    if (node.matches('[role="tab"]') && ['arrowright','arrowleft','home','end'].includes(key)) {
      event.preventDefault();
      if (key==='home' || key==='end') switchTab(key==='home'?'route':'mark',true);
      else changeView(key==='arrowright'?1:-1);
      return;
    }
    if (key==='escape') {
      event.preventDefault();
      pad.menu=false;
      if (cursor!==null) cancelPreview(); else focusTile(focusIndex());
      return;
    }
    if (key==='q'||key==='e') {
      event.preventDefault();
      if (!event.repeat) changeView(key==='e'?1:-1);
      return;
    }
    if (node!==document.body && !node.matches('.tile,#inspector,[role="tab"]')) return;
    if (key in directions) {event.preventDefault();mapMove(directions[key]);return;}
    if (key==='pageup'||key==='pagedown') {
      event.preventDefault();
      if (!event.repeat) mapMove(4);
      return;
    }
    if (key==='x') {
      event.preventDefault();
      if (!event.repeat) {depart(focusIndex());focusTile(s.from);}
    }
    if (key==='t') {event.preventDefault();preview(s.from);}
    if ((key==='enter'||key===' ') && node===document.body) {
      event.preventDefault();select(focusIndex());
    }
  });
  function focusables() {
    const panels=$('drawer').open?[$('drawer')]:[$('inspector'),document.querySelector('.maphead'),document.querySelector('.tools'),$('chartInfo'),$('boats')];
    return panels.flatMap(panel=>[...panel.querySelectorAll('button:not(:disabled),select,input,textarea')])
      .filter(item=>item.offsetParent!==null && !item.hasAttribute('data-tab'));
  }
  function focusControl(step) {
    const items=focusables();
    if (!items.length) return;
    const active=items.indexOf(document.activeElement);
    const index=active<0 ? (step>0?0:items.length-1) : (active+step+items.length)%items.length;
    items[index].focus();
    items[index].scrollIntoView({block:'nearest'});
  }
  function padAdjust(item,step) {
    if (item instanceof HTMLSelectElement) {
      item.selectedIndex = (item.selectedIndex+step+item.options.length)%item.options.length;
    } else if (item instanceof HTMLInputElement && ['range','number'].includes(item.type)) {
      if (step>0) item.stepUp(); else item.stepDown();
      item.dispatchEvent(new Event('input',{bubbles:true}));
    } else return false;
    item.dispatchEvent(new Event('change',{bubbles:true}));
    return true;
  }
  function padUse(button) {
    if (!pad.active) {pad.active=true;updateHint();}
    const modal=$('drawer').open;
    if (modal && dialog!=='aurora' && (button===6||button===7)) {scrollGuide(button===6?-1:1);return;}
    if (modal&&dialog==='aurora') {
      const phase=practice.read().phase;
      if (button===1&&cancelHandoff()) return;
      if (button===15&&phase==='map') {reply('open');return;}
      if ((button===4||button===5)&&phase==='region') {reply('district');return;}
      if (button===2&&phase==='region') {reply('wrong');return;}
      if (button===2&&phase==='pickup') {tryCollect();return;}
      if (button===6&&phase==='storm') {reply('aim');return;}
      if (button>=12&&button<=15) {postFocus(button===12||button===14?-1:1);return;}
    }
    if (button===1) {
      if (modal) shut();
      else if (pad.menu) {pad.menu=false;focusTile(focusIndex());}
      else if (cursor!==null) cancelPreview();
      else { switchTab('route'); focusTile(s.to); }
      return;
    }
    if (!modal && button===9) {controlsSheet();return;}
    if (!modal && button===10) {reachSheet();return;}
    if (!modal && button===11) {craftSheet();return;}
    if (modal && ['school','roll'].includes(dialog) && [4,5,14,15].includes(button)) {cycleLesson(button%2===1?1:-1);return;}
    if (!modal && button===8) {
      pad.menu=!pad.menu;
      if (pad.menu) {commitPreview();focusControl(1);}
      else focusTile(focusIndex());
      return;
    }
    if (!modal && (button===4 || button===5)) {
      pad.menu=false;
      changeView(button===5?1:-1);
      if (s.view==='mark') {pad.menu=true;focusControl(1);}
      return;
    }
    if (modal || pad.menu) {
      const item=document.activeElement;
      const valid=focusables().includes(item);
      if (button===0) {
        if (!valid) focusControl(1);
        else if (item.matches('button')) item.click();
        else if (item.matches('select')) padAdjust(item,1);
        else if (item.matches('textarea')) item.select();
        else focusControl(1);
      } else if (button>=12 && button<=15) {
        const step=button===12 || button===14?-1:1;
        if (button<=13 || !valid || !padAdjust(item,step)) focusControl(step);
      }
      return;
    }
    switch (button) {
      case 0: select(focusIndex());focusTile(focusIndex());break;
      case 2: depart(focusIndex());focusTile(s.from);break;
      case 3: preview(s.from);break;
      case 6:
      case 7: mapMove(4);break;
      case 12: mapMove(0);break;
      case 13: mapMove(2);break;
      case 14: mapMove(3);break;
      case 15: mapMove(1);break;
    }
  }
  function disarm() {
    if (pad.ready||pad.active) cancelHandoff();
    if (pad.active) {pad.active=false;updateHint();}
    pad.ready=false;
    pad.index=null;
    pad.last=[];
    pad.menu=false;
    pad.repeat=null;
  }
  function readPad(time) {
    if (document.hidden || !document.hasFocus()) {disarm();return;}
    let current;
    try {current = [...navigator.getGamepads()].find(p=>p?.connected && p.mapping==='standard');}
    catch {disarm();return;}
    if (!current) {disarm();return;}
    const identity=current.index+':'+current.id;
    if (pad.index!==identity) {disarm();pad.index=identity;}
    const pressed=Array.from({length:16},(_,i)=>!!current.buttons[i]?.pressed || (current.buttons[i]?.value||0)>.58);
    const x=current.axes[0]||0, y=current.axes[1]||0;
    if (!pad.ready) {
      if (!pressed.some(Boolean) && Math.abs(x)<.25 && Math.abs(y)<.25) pad.ready=true;
      return;
    }
    if (Math.max(Math.abs(x),Math.abs(y))>.58) {
      pressed[Math.abs(x)>Math.abs(y)?(x>0?15:14):(y>0?13:12)]=true;
    }
    const hit=pressed.findIndex((down,i)=>down && !pad.last[i]);
    if (hit>=0) {
      padUse(hit);
      pad.repeat=hit>=12&&dialog!=='aurora'?hit:null;
      pad.repeatAt=time+420;
    } else if (pad.repeat!==null && pressed[pad.repeat] && time>=pad.repeatAt) {
      padUse(pad.repeat);
      pad.repeatAt=time+125;
    }
    pad.last=pressed;
  }
  function poll(time) {
    readPad(time);
    window.requestAnimationFrame(poll);
  }
  window.addEventListener('blur',()=>{cancelHandoff();disarm();});
  document.addEventListener('visibilitychange',()=>{if (document.hidden) {cancelHandoff();disarm();}});
  window.addEventListener('gamepaddisconnected',disarm);
  window.addEventListener('hashchange',resetFromAddress);
  window.addEventListener('resize',scheduleCourse);
  window.addEventListener('beforeprint',drawCourse);
  window.addEventListener('afterprint',scheduleCourse);
  if (window.ResizeObserver) new ResizeObserver(scheduleCourse).observe($('course').parentElement);
  drawChart();
  resetFromAddress();
  if (typeof navigator.getGamepads==='function') window.requestAnimationFrame(poll);
})();
