// The course owns the animation clock. Poll once per frame after explicit opt-in.
const BearingsPad = (() => {
  'use strict';
  const still = Object.freeze({turn:0, aim:false});
  const commands = [[0,'confirm'], [2,'hint'], [3,'reset'], [4,'prev'], [5,'next'], [12,'northUp'], [13,'hazard']];
  const dead = .18;

  function create({status, actions}) {
    let active = false, away = false, state = 'off';
    let slot = -1, position = -1, neutral = 0, held = [], aim = false;
    const doc = globalThis.document;
    const paused = () => away || doc?.hidden || doc?.hasFocus?.() === false;
    function report(name) {
      if (state === name) return;
      state = name;
      status(name);
    }
    function disarm(name) {
      slot = position = -1;
      neutral = 0;
      held = [];
      aim = false;
      report(name);
    }
    function restart(event) {
      if (!active || state === 'blocked') return;
      if (event.type === 'blur' || event.type === 'pagehide') away = true;
      if (event.type === 'focus' || event.type === 'pageshow') away = false;
      disarm(paused() ? 'paused' : 'waiting');
    }
    function listen(method) {
      for (const name of ['gamepadconnected','gamepaddisconnected','blur','focus','pagehide','pageshow']) {
        globalThis.window?.[method](name, restart);
      }
      doc?.[method]('visibilitychange', restart);
    }
    function disable() {
      if (!active) return;
      active = false;
      listen('removeEventListener');
      disarm('off');
    }
    function toggle() {
      if (active) return disable();
      active = true;
      away = false;
      listen('addEventListener');
      disarm(paused() ? 'paused' : 'waiting');
    }
    function poll() {
      if (!active || state === 'blocked') return still;
      if (paused()) {
        disarm('paused');
        return still;
      }
      let pads;
      try {
        pads = Array.from(navigator.getGamepads());
      } catch {
        disarm('blocked');
        return still;
      }
      const i = pads.findIndex(p => p && p.connected !== false && p.mapping === 'standard' && p.buttons?.length >= 16);
      if (i === -1) {
        disarm('waiting');
        return still;
      }
      const pad = pads[i];
      // Connection events also cover a replacement in the very same slot.
      if (position !== i || slot !== pad.index) {
        disarm('neutral');
        position = i;
        slot = pad.index;
      }
      const buttons = pad.buttons;
      const axis = k => Number.isFinite(pad.axes?.[k]) ? pad.axes[k] : 0;
      const x = axis(2), radius = Math.hypot(x, axis(3));
      if (neutral < 2) {
        const resting = radius <= dead && Math.hypot(axis(0), axis(1)) <= dead &&
          Array.from(buttons).every(b => !b.pressed && !(b.value > .2));
        neutral = resting ? neutral + 1 : 0;
        if (neutral === 2) report('ready');
        return still;
      }
      const down = n => buttons[n].pressed || buttons[n].value > .5;
      if (down(1)) {
        disable();
        return still;
      }
      // Preserve diagonal direction while rescaling the usable radius to 0..1.
      const stick = radius <= dead ? 0 : x / radius * ((Math.min(1, radius) - dead) / (1 - dead));
      const left = down(14), right = down(15);
      const turn = left || right ? Number(right) - Number(left) : stick;
      aim = !!buttons[6].pressed || buttons[6].value >= (aim ? .30 : .48);
      const keys = commands.map(([k]) => down(k));
      const first = keys.indexOf(true);
      const fire = first >= 0 && first === keys.lastIndexOf(true) && !held[first];
      held = keys;
      // Rolling through a diagonal while turning should never flip the map.
      if (fire) {
        const [, action] = commands[first];
        if (!((action === 'northUp' || action === 'hazard') && (left || right))) actions(action);
      }
      return active ? {turn, aim} : still;
    }
    return {toggle, poll, enabled:() => active, disable};
  }
  return {create};
})();
