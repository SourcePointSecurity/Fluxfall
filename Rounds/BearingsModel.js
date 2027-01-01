// Standalone practice for both minimap views in ScopeMap.cpp. Positions are
// metres from the player. Contact z already includes lift relative to the floor.
const BearingsModel = (() => {
  'use strict';
  const rad = Math.PI / 180;
  const directions = ['N','NE','E','SE','S','SW','W','NW'];
  const wrap = value => (value % 360 + 360) % 360;
  const bearing = point => wrap(Math.atan2(point.e, point.n) / rad);
  const turn = (to, from) => wrap(to - from + 180) - 180;
  const freeze = value => {
    if (value && typeof value === 'object' && !Object.isFrozen(value)) {
      Object.values(value).forEach(freeze);
      Object.freeze(value);
    }
    return value;
  };
  const point = (n, e) => ({n, e});
  const contact = (id, n, e, z = 0, flags = {}) =>
    ({id, n, e, z, major:false, alert:false, hidden:false, cloaked:false, dead:false, ...flags});
  const pin = (role, n, e) => ({id:'pin', role, n, e, priority:true});
  const local = (role, n, e) => ({id:role, role, n, e, priority:false});
  const layouts = [
    // Shaded ground and streets first, then solid footprints and small cover.
    [[3,0,2,36,5],[3,7,0,4,38],[0,20,-17,8,10],[0,-14,15,8,7],
     [0,-19,-15,10,8],[0,21,19,6,9],[1,-3,-9,1,4],[1,12,24,1,4]],
    [[2,0,-25,36,4],[3,-3,4,5,37],[3,1,12,37,3],[0,13,-11,7,6],
     [0,-18,22,7,5],[0,-21,-7,6,9],[0,20,25,9,7],[1,5,5,3,1],[1,-9,-17,1,3]],
    [[2,-8,0,3,38],[3,-8,1,6,4],[3,5,-9,31,3],[0,16,9,7,4],
     [0,21,-21,5,7],[0,-21,-19,6,8],[0,-23,17,6,11],[1,1,15,1,4],[1,3,-16,3,1]],
    [[3,0,-8,39,4],[2,2,20,37,3],[3,-8,19,3,8],[0,-20,8,12,5],
     [0,-12,-20,7,5],[0,18,-20,7,7],[0,24,6,5,9],[1,8,-5,1,3],[1,1,12,3,1]],
    // Spindle Delta. Approximate the visible piers, paired posts and
    // low rails from the three native views, in metres from the player.
    [[0,24.5,24.25,3.4,1.05],[0,15.4,15.75,3.35,.95],
     ...[-1,1].flatMap(d=>[[0,23.7,d*7.35,.95,.9],[0,20,d*7.5,.85,.85],
       [0,14.5,d*6.7,.9,.9],[0,6.5,d*6.75,.78,1.2],[0,-6.5,d*6.75,.63,2.15]]),
     ...[-1,1].flatMap(d=>[[0,-20+d*6.1,20,.6,2.5],[0,-20+d*6.3,13.5,.65,.7],
       [0,-20+d*6.3,26.5,.65,.7]]),[0,-4.7,-36.2,.96,1.25]]
  ];

  // ScopeMap::Trial, seed 757, sector four. The launch is measured from
  // the trial's world origin. The painted leg turns just outside the map.
  const climb = pin('jump',26.20,47.35);
  const approach = point(36*.64,73*.64); // visible slope ~.493, 64 cm nav cells
  const staging = [
    contact('left',10.70,-2.94), contact('right',9.40,6.08),
    contact('rear',-13.40,-9.97), contact('flyer',16.50,11.30,2.83),
    contact('far-a',38,33.10), contact('far-b',-43.10,24.70),
    contact('boss',19.10,-11.20,0,{major:true}),
    contact('cloak',12.40,-14,0,{cloaked:true}), contact('hidden',11.30,-17.80,0,{hidden:true}),
    contact('fallen',8.40,-16.30,0,{dead:true})
  ];

  // Elapsed milliseconds in a flat, stationary practice encounter. The
  // shot in ScopeMap::Trial freezes both warnings 1.43 s into this clock.
  const snapshot = 1430;
  const blast = point(6.8,13.2), origin = point(-17.6,-7);
  // FluxTactics::QuakeLead measures the leading edge, including 66 cm
  // of contact width. Score the press against the HUD's 460 ms jump cue.
  function warning(elapsed = snapshot) {
    if (!Number.isFinite(elapsed) || elapsed < 0) throw new RangeError('Invalid practice time');
    const life = (2700-elapsed)/1000, remaining = (1720-elapsed)/1000;
    const radius = 1 + 10*Math.max(0,2.6-life);
    const lead = life-2.6 + (Math.hypot(origin.n,origin.e)-1-.66)/10;
    const cue = lead < 0 ? 'late' : lead <= .46 ? 'jump' : lead <= 1 ? 'ready' : 'watch';
    const zones = [];
    if (remaining > 0 && remaining <= 1)
      zones.push({...blast, id:'blast', radius:4.2, life:remaining, closing:remaining < .34});
    if (cue !== 'late')
      zones.push({...origin, id:'quake', radius, life, closing:false});
    return {elapsed,lead,cue,zones};
  }

  const drills = [
    {
      title:'First contact', task:'Face the red dot.',
      hint:'Your arrow stays at the centre. Turn until the dot is directly above its tip.',
      fixedHint:'The dot stays still. Turn until your arrow points straight at it.',
      success:'The enemy is ahead. Each grid square spans ten metres.',
      yaw:0, target:'patrol', tolerance:10, layout:0,
      contacts:[contact('patrol',8,13)],
      goals:[pin('mission',17,-4)]
    },
    {
      title:'Find north', task:'Bring the mint notch to the top edge.',
      hint:'The short mint line always points north. Watch it travel around the frame as you turn.',
      fixedTask:'Point your arrow at the mint notch on the top edge.',
      fixedHint:'The mint line stays at the top. Point your arrow towards N 000.',
      success:'North is near 000. D-pad right or M opens the larger north-up chart in the game.',
      yaw:113, target:'north', tolerance:9, layout:1,
      contacts:[contact('guard',-11,9), contact('runner',9,-1)],
      goals:[pin('waypoint',-5,-16)]
    },
    {
      title:'The chosen route', task:'Face the large gold mission diamond.',
      hint:'Find the white centre inside the gold outline. The smaller diamond marks a nearby task.',
      success:'The number beside the diamond is the straight-line range. The gold route bends around cover.',
      yaw:232, target:'pin', tolerance:9, layout:1,
      contacts:[contact('guard',-7,17), contact('runner',-10,-4)],
      goals:[pin('mission',14,12),local('mission',1,-13)],
      via:[point(0,9),point(10,9)]
    },
    {
      title:'At the edge', task:'Face the red triangle on the rim.',
      hint:'The hostile count includes distant contacts. A triangle points towards an enemy outside the frame.',
      success:'That enemy is ahead but still distant. Its marker becomes a dot once it fits inside the map.',
      yaw:38, target:'scout', tolerance:8, layout:0,
      contacts:[contact('scout',-46,24), contact('guard',10,-11), contact('runner',-3,-15)],
      goals:[pin('waypoint',9,18)]
    },
    {
      title:'A flash of white', task:'Face the red dot with a white centre.',
      hint:'A white centre can mean a mark or an attack winding up. Find the bright centre among the solid dots.',
      success:'Check the enemy’s motion for an attack cue before you dodge.',
      yaw:328, target:'alert', tolerance:8, layout:2,
      contacts:[contact('alert',-10,12,0,{alert:true}), contact('runner',11,-9),
                contact('sentry',3,8), contact('guard',-17,0)],
      goals:[pin('mission',-6,-18)]
    },
    {
      title:'Overhead', task:'Face the dot with a white angle above it.',
      hint:'An upper angle marks an enemy more than 2.1 metres above your floor. Check the roofline.',
      success:'Look up along this bearing. Flyers and enemies on upper decks can share this mark.',
      yaw:72, target:'high', tolerance:7, layout:3,
      contacts:[contact('high',12,-9,4.8), contact('low',-9,15,-3.8),
                contact('sentry',11,9,2.1), contact('guard',-14,-3)],
      goals:[pin('defend',-3,-12)]
    },
    {
      title:'Below the span', task:'Face the dot with a white angle below it.',
      hint:'From a raised crossing, look for a downward angle to find an enemy on the street below.',
      success:'Check the landing before you drop. The angle gives height relative to your floor.',
      yaw:312, target:'low', tolerance:7, layout:2,
      contacts:[contact('high',9,17,3.2), contact('low',-15,-8,-4.4),
                contact('lookout',2,-9,-2.1), contact('guard',15,1,0,{alert:true})],
      goals:[pin('mission',-4,13),local('supply',-10,2)]
    },
    {
      title:'Major threat', task:'Face the red ring around a white diamond.',
      hint:'A boss or major pursuer has a broad ring. Look for the dark gap between the ring and its core.',
      success:'You found the major threat. The red triangles still count toward the total above the map.',
      yaw:26, target:'boss', tolerance:7, layout:1,
      contacts:[contact('boss',-4,-17,0,{major:true}),contact('sentry',15,8,0,{alert:true}),
                contact('runner',-9,4),contact('east',20,46),contact('rear',-44,16)],
      goals:[pin('defend',8,-1)]
    },
    {
      title:'Field medicine', task:'Face the mint cross for nearby health.',
      hint:'A cross marks a health pickup. The mint diamond is the supply you selected as a destination.',
      success:'Your view points towards the pickup. The range still belongs to the large diamond.',
      yaw:194, target:'supply', tolerance:6, layout:0,
      contacts:[contact('guard',-14,3),contact('runner',7,-13)],
      goals:[pin('supply',22,3),local('supply',-2,14),local('gear',-10,-4)]
    },
    {
      title:'Gear on the way', task:'Face the small violet gear case.',
      hint:'Look for the rectangular case. The violet diamond leads to the exit.',
      success:'Pick up the gear, then turn back to the exit diamond when you’re ready.',
      yaw:12, target:'gear', tolerance:6, layout:3,
      contacts:[contact('guard',13,5), contact('scout',-23,42), contact('runner',-7,-3)],
      goals:[pin('exit',-4,17),local('gear',-3,-16),local('supply',12,-10)]
    },
    {
      title:'Hold the core', task:'Face the blue defence diamond on the rim.',
      hint:'The small blue pointer keeps your bearing to the defence point when it lies beyond the map.',
      success:'Follow the marked route to the objective. The white-tipped red triangle is a distant major threat.',
      yaw:146, target:'pin', tolerance:5, layout:1,
      contacts:[contact('boss',-42,26,0,{major:true}),contact('patrol',-6,-14),
                contact('guard',5,13,3.4),contact('runner',-9,1,0,{alert:true})],
      goals:[pin('defend',43,-15),local('mission',3,-7),local('gear',12,4)],
      via:[point(23,-2),point(23,-15)]
    },
    {
      title:'The climb', task:'Face the gold diamond with a white angle inside.',
      hint:'Aim at the small gold pointer beyond the diamond. The line shows the approach.',
      success:'At the run-up, press A or Space to jump to the first landing.',
      yaw:0, target:'pin', tolerance:5, layout:4,
      contacts:staging, goals:[climb,local('supply',7.33,1.67)], via:[approach]
    }
  ];
  const lessons = freeze(drills.map(({title,task,hint,success,fixedTask=task,fixedHint=hint}) =>
    ({title,task,hint,success,fixedTask,fixedHint})));

  // Seed zero is the authored route. Mirror, swap and stretch both axes
  // together so buildings, turns and the answer remain in the same world.
  function make(index, seed = 0) {
    if (!Number.isInteger(index) || index < 0 || index >= drills.length) throw new RangeError('Unknown lesson');
    const drill = drills[index];
    seed = seed >>> 0;
    let state = seed ^ Math.imul(index+1, 0x9e3779b9);
    const random = () => ((state = (Math.imul(1664525, state)+1013904223)>>>0) / 4294967296);
    const swap = seed !== 0 && random() < .5;
    const stretch = () => seed ? (random() < .5 ? 1 : -1) * (.93 + .14*random()) : 1;
    const ns = stretch(), es = stretch();
    const move = p => ({...p, n:(swap ? p.e : p.n)*ns, e:(swap ? p.n : p.e)*es});
    const goals = drill.goals.map(move), contacts = drill.contacts.map(move);
    const blocks = layouts[drill.layout].map(([kind,n,e,hn,he]) => ({
      ...move({kind,n,e}), hn:(swap ? he : hn)*Math.abs(ns), he:(swap ? hn : he)*Math.abs(es)
    }));
    const route = drill.via ? [point(0,0), ...drill.via.map(move), point(goals[0].n,goals[0].e)] : [];
    const {target, tolerance} = drill;
    const scene = {index,seed,...lessons[index],yaw:drill.yaw,target,tolerance,contacts,goals,blocks,route};
    if (index===11 && seed===0) {
      scene.task='Face the gold climb diamond, 54 metres away. Watch for the blast on the route.';
      scene.fixedTask='Point your arrow at the gold climb diamond, 54 metres away. Watch for the blast on the route.';
      scene.success='Wait for the blast to clear. Follow the line to the run-up, then press A or Space to jump.';
    }
    if (seed) {
      const offset = (random() < .5 ? -1 : 1) * (46 + random()*120);
      scene.yaw = Math.round(wrap(heading(scene) + offset)) % 360;
    }
    return freeze(scene);
  }

  function heading(scene) {
    if (scene.target === 'north') return 0;
    return bearing(scene.contacts.find(c => c.id === scene.target) || scene.goals.find(g => g.id === scene.target));
  }
  function judge(scene, yaw = scene.yaw) {
    const to = heading(scene), delta = turn(to, yaw);
    const tolerance = scene.tolerance;
    return {ok:Math.abs(delta) <= tolerance+1e-9, delta, heading:to, tolerance};
  }

  const edge = (p, pad) => Math.max(Math.abs(p.x)/(77-pad), Math.abs(p.y)/(65-pad));
  function marker(item, p, pad) {
    const t = edge(p,pad), off = t > 1;
    let {x,y} = p;
    if (off) { x /= t; y /= t; }
    else if (x*x+y*y < 121) {
      if (x*x+y*y < .0001) { x = 0; y = -11; }
      else { const k = 11/Math.hypot(x,y); x *= k; y *= k; }
    }
    const r = Math.hypot(x,y);
    return {...item, x, y, off, dx:x/r, dy:y/r, rise:0};
  }
  const finite = p => Number.isFinite(p.n) && Number.isFinite(p.e) && Number.isFinite(p.z ?? 0);
  // Only the drawing frame changes. Headings, targets and answers are always world bearings.
  function project(scene, yaw = scene.yaw, northUp = false, elapsed = snapshot) {
    const facing = wrap(yaw);
    const mapYaw = northUp ? 0 : facing, playerYaw = northUp ? facing : 0;
    const degrees = Math.round(facing) % 360;
    const direction = directions[Math.floor((degrees+22)/45) % 8];
    const bearing = direction + ' ' + String(degrees).padStart(3, '0');
    const angle = mapYaw*rad, s = Math.sin(angle), c = Math.cos(angle);
    const at = ({n,e}) => ({x:(e*c-n*s)*2.5, y:(-n*c-e*s)*2.5});
    const t = edge({x:-s,y:-c},2);
    const north = {id:'north',x:-s/t,y:-c/t,dx:-s,dy:-c,off:false,rise:0};
    const east = {x:c, y:-s};
    const contacts = [], goals = [];
    let primary = null, distance = -1, outside = 0, above = 0, below = 0, leaders = 0;
    for (const g of scene.goals) {
      if (!finite(g)) continue;
      const p = at(g);
      if (g.priority && !primary) {
        primary = marker(g,p,12);
        distance = Math.round(Math.hypot(g.n,g.e));
      } else if (edge(p,6) < 1) goals.push(marker({...g, priority:false},p,6));
    }
    if (primary) goals.push(primary);
    for (const major of [false,true]) for (const b of scene.contacts) {
      if (Boolean(b.major) !== major || b.hidden || b.cloaked || b.dead || b.invalid ||
          b.valid === false || (b.hp !== undefined && !(b.hp > 0)) || !finite(b)) continue;
      const p = marker(b, at(b), major ? 9 : 6);
      const band = b.z > 2.1 ? 1 : b.z < -2.1 ? -1 : 0;
      if (p.off) ++outside;
      if (major) ++leaders;
      if (band > 0) ++above;
      if (band < 0) ++below;
      if (!p.off && edge(p,9) < 1) p.rise = band;
      contacts.push(p);
    }
    // Leave the geometry uncut for the renderer's rectangular clip.
    const blocks = (scene.blocks || []).map(b => {
      const hn = Math.max(.89/2.5, b.hn), he = Math.max(.89/2.5, b.he);
      const corner = (u,v) => at({n:b.n+u*hn,e:b.e+v*he});
      return {kind:b.kind,points:[corner(-1,-1),corner(1,-1),corner(1,1),corner(-1,1)]};
    });
    const route = (scene.route || []).map(at);
    // Pin distant contacts only. A ground contour stays at its world
    // position even when its centre falls outside the clipped viewport.
    const zones = scene.index === 11 && scene.seed === 0
      ? warning(elapsed).zones.map(z => ({...z, ...at(z), radius:z.radius*2.5})) : [];
    const target = scene.target === 'north' ? north : contacts.find(c => c.id === scene.target)
      || goals.find(g => g.id === scene.target) || null;
    return {degrees,direction,bearing,mapYaw,playerYaw,count:contacts.length,distance,outside,above,below,leaders,
            north,east,contacts,goals,primary,target,blocks,route,zones};
  }

  return freeze({lessons, make, project, judge, warning, snapshot});
})();
