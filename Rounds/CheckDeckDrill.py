"""Verify the offline Deck drill and its input contracts.

Use --browser for deterministic browser playback. Hardware access is replaced
before the document loads. These tests do not exercise native Xbox routing.
"""
from __future__ import annotations

import argparse
from collections import Counter
from html.parser import HTMLParser
import json
import os
from pathlib import Path
import re
import shutil
import tempfile

ROOT = Path(__file__).resolve().parents[1]
PAGE = ROOT / 'Previews' / 'DeckDrill.html'
SOURCES = ROOT / 'Source' / 'Flux'
DRILLS = ('aim', 'class', 'camera', 'radio', 'reset', 'roll')
WIDTHS = (320, 344, 360, 375, 379, 380, 390, 414, 480, 540, 555, 556, 600,
          672, 768, 820, 844, 845, 846, 852, 900, 1024, 1050, 1051, 1152,
          1240, 1280, 1366, 1440, 1600, 1920, 2560)


class Inspect(HTMLParser):
    def __init__(self):
        super().__init__()
        self.ids = set()
        self.links = []
        self.keys = []
        self.orders = []
        self.sticks = []
        self.inline = Counter()

    def handle_starttag(self, tag, attrs):
        attrs = dict(attrs)
        assert tag not in ('link', 'img', 'iframe', 'object', 'base', 'audio', 'video', 'form'), tag
        assert not any(k.startswith('on') or k in ('src', 'srcset', 'ping', 'action') for k in attrs)
        if tag in ('script', 'style'):
            self.inline[tag] += 1
        if 'id' in attrs:
            assert attrs['id'] not in self.ids, attrs['id']
            self.ids.add(attrs['id'])
        if tag == 'a':
            self.links.append(attrs['href'])
        elif 'href' in attrs:
            assert tag == 'use' and attrs['href'].startswith('#')
        for name, group in (('data-key', self.keys), ('data-order', self.orders), ('data-stick', self.sticks)):
            if name in attrs:
                group.append(attrs[name])


def structure(page: Path):
    source = page.read_text('utf8')
    check = Inspect()
    check.feed(source)
    check.close()
    assert check.inline == {'script': 1, 'style': 1}
    assert check.links == ['../Start%20Here.html#controls', *('#' + n for n in DRILLS)]
    assert '../../Start%20Here.html#controls' in source
    assert set(check.keys) == set('LT RT LB RB View Menu Y X B A Up Down Left Right'.split())
    assert check.sticks == ['LS', 'RS'] and check.orders == list('012345')
    assert "default-src 'none'" in source and "connect-src 'none'" in source
    assert "form-action 'none'" in source
    assert not re.search(r'https?://|@\s*import|(?:fetch|sendBeacon|open|XMLHttpRequest)\s*\('
                         r'|WebSocket|EventSource|localStorage|sessionStorage|indexedDB|document\.cookie'
                         r'|postMessage|navigator\.clipboard|vibrationActuator|gamepadconnected', source, re.I)
    assert source.count('navigator.getGamepads(') == 1
    assert 'Browser input cannot verify native Xbox routing' in source
    assert 'No game saves, settings or telemetry' in source
    assert source.index('function poll(') < source.index('navigator.getGamepads(')
    assert 'const timing={reveal:240,reply:180,finish:280,limit:2600,view:550,radio:160}' in source
    assert 'travel:470+.31*580,grace:270,evade:3400,slip:7000,settle:220' in source
    assert 'strength:.43,alignment:.845,mag:30,reload:1720' in source
    # The checks below deliberately fail on timing drift. Updating the
    # lesson alone should never conceal a changed gameplay contract.
    markers = {
        'Field.cpp': ('?.05f:Tune[3]', 'Gamepad_LeftTriggerAxis)>.2f', 'Turn.X*225*Dt', 'Turn.Y*165*Dt',
                      'FocusPad::Pull(PadFeel.TriggerHeld,TriggerDepth', 'Gamepad_LeftTriggerAxis)>.45f',
                      'DashCD<=0 && !Outlands.Rolling()', 'Outlands.TryRoll(*this,Heading.RotateVector(FVector(X,Y,0)))',
                      'WasInputKeyJustPressed(EKeys::LeftControl)', 'WasInputKeyJustPressed(EKeys::RightControl)',
                      'P->RelicLaw().Span:3.4f', 'Evade=FMath::Max(Evade,.27f)'),
        'Field.h': ('Tune[8]={1,1,1,.13f,1,1,1,.45f}',),
        'FocusRules.h': ('WasDown?.18f:.22f', '1./32.-1./60.', '18.609295698'),
        'SightlineRules.h': ('M*(.52+.48*M)', '1,.13f,1,0,.48f'),
        'Sightline.cpp': ('MoveRaw.Radius()<=.16', 'LookRaw.Radius()<=.16'),
        'Rejoin.cpp': ('Trigger>.12f', 'Gamepad_LeftTriggerAxis)>.05f'),
        'VocationKeys.h': ('Reveal=.24f', 'Signature=In.Aiming', 'if(N==1)Out.Branch=In.Left?0:In.Middle?1:2'),
        'VocationSeas.h': ('Next=.18f', 'Recovery=.28f', 'Elapsed<TimeLimit', 'FirstLegal+Recovery<Limit'),
        'VocationSeasArts.inl': ('Power("Tacking turn"', 'F::Evade,T::Water,3,536.f,341.f,2.6f,13.f'),
        'VocationSeasCombos.inl': ('{"Wash line",D::Wake,"Hard port",D::Cross}',),
        'Outlands.cpp': ('S.Tempt>=.55f', 'Gamepad_LeftTriggerAxis)>.3f', 'Tap(EKeys::F6)', 'Tap(EKeys::LeftAlt)'),
        'OutlandsCamera.cpp': ('F.PadFeel.Move.Y>.33','S.Free=.18f','S.Duck>.7f','S.Peek=.26f',
                              'S.Peek=.24f','F.Aim>.08f','EKeys::SpaceBar','EKeys::C)',
                              'Intent.SizeSquared2D()<.43*.43','State->Peek>0.f','!State->InCover'),
        'OutlandsRoll.inl': ('Along<.845','float(.47+.00031*Length)','S.Free=.14f','T.Settle=.22f',
                             'Hit.bBlockingHit||FVector::DistSquared','S.Candidate=S.Wall=Face'),
        'OutlandsRoll.h': ('MinReach=205.,MaxReach=715.', 'SmoothStep(0.,1.,Progress)',
                           'SmoothStep(.06,.94,Fraction())', 'SmoothStep(0.,.24,T)*FMath::SmoothStep(0.,.26,1.-T)'),
        'OutlandsCraft.inl': ('S.DashPending&&!S.Roll.Active()', 'F.Ammo<Mag&&F.Reload<=0.f',
                              '(Mag+4)/5','else if(Tier==1)return;', 'S.SkillWait=Dockcraft::Cooldown(Path,Tier)'),
        'OutlandsWaves.h': ('Path==2?9.f:7.f)-(Tier>=5?2.f:0.f)',),
        'Progress.cpp': ('TEXT("Kestrel AR")', '.103f, .82f, 1.72f, 30, 1, 1}',),
        'OutlandsFeel.h': ('Pull>=.87','Pull>.49','Withdraw>=.070','18.609296'),
        'LifelineTactics.h': ('HoldForRadio=.16f', 'Distance<.585'),
        'LifelineSignals.cpp': ('Gamepad_LeftTriggerAxis)>.35f', 'Thumb.SizeSquared()<.15',
                                'Thumb.SizeSquared()>.26', 'Barrage=1.15f;Pulse=3', 'Barrage=.48f'),
        'LifelineRules.h': ('ECall::Barrage?2:Call==ECall::Shelters?1:0',),
        'LifelineHUD.cpp': ('TEXT("PING"),TEXT("HOLD"),TEXT("FIELD KIT"),TEXT("RALLY"),TEXT("SKY LANCES"),TEXT("CLOSE GUARD")',),
    }
    for file, values in markers.items():
        raw = (SOURCES / file).read_text('utf8')
        for item in values:
            assert item in raw, (file, item)
    assert (ROOT / 'Start Here.html').is_file()
    print(f'PASS Deck drill / {len(DRILLS)} drills, {len(check.keys)} buttons, 2 sticks, 6 orders, '
          f'{sum(map(len, markers.values()))} gameplay references, self-contained HTML', flush=True)


# Only the test page sees these fixtures. RAF and button edges are advanced
# separately, including exact boundary times and skipped controller samples.
SIM = r"""
(() => {
 let clock=1000, pending=[], hidden=false;
 Object.defineProperty(performance,'now',{value:()=>clock});
 Object.defineProperty(document,'hidden',{get:()=>hidden});
 window.requestAnimationFrame=cb=>pending.push(cb);
 const create=(index=0)=>({index,connected:true,id:'Test '+index,mapping:'standard',
   axes:[0,0,0,0],buttons:Array.from({length:17},()=>({pressed:false,value:0}))});
 const d=create(),alt=create(1);
 const f=window.fx={d,alt,reads:0,checks:0,pads:[d],deny:false};
 Object.defineProperty(navigator,'getGamepads',{value:()=>{
  f.reads++;
  if(f.deny)throw new Error('blocked by browser');
  return f.pads;
 }});
 const $=name=>document.getElementById(name);
 const ok=(test,reason)=>{f.checks++;if(!test)throw Error(reason+' at '+clock+' ms / '+
   ($('action')?.textContent||'')+' / '+($('note')?.textContent||'')+' / '+($('source')?.textContent||''))};
 function pump(ms=16,once=false){
  do{
   const n=once?ms:Math.min(ms,16);ms-=n;clock+=n;
   const work=pending;pending=[];
   for(const cb of work)cb(clock);
  }while(ms>0);
 }
 function set(buttons=[],x=0,y=0,lt,rt,p=d,lx=0,ly=0){
  p.axes=[lx,ly,x,y];
  p.buttons.forEach((b,i)=>{
   b.pressed=buttons.includes(i);
   b.value=(i===6&&lt!==undefined)?lt:(i===7&&rt!==undefined)?rt:Number(b.pressed);
  });
 }
 function pad(...args){set(...args);pump(0)}
 function go(hash){
  if(location.hash!=='#'+hash){
   location.hash=hash;
   dispatchEvent(new Event('hashchange'));
  }else $('restart').click();
  pump(1);
 }
 function tap(code,wait=12){
  window.dispatchEvent(new KeyboardEvent('keydown',{code,bubbles:true}));
  pump(wait);
  window.dispatchEvent(new KeyboardEvent('keyup',{code,bubbles:true}));
 }
 const word=id=>$(id).textContent;
 const has=(id,text)=>ok(word(id).includes(text),id+' lacks '+text+' (found '+word(id)+')');
 const step=n=>ok(Number($('steps').dataset.step)===n,'step '+n+' expected, got '+$('steps').dataset.step);
 const wheel=visible=>ok($('scope').hidden!==visible,'wheel '+visible);
 function ready(){
  if(word('deckState')==='Live browser input')return;
  f.deny=false;f.pads=[d];d.mapping='standard';d.connected=true;
  if(word('deckState')!=='Waiting for pad')$('inputAction').click();
  pad([0]);pad([]);pump(34);has('deckState','Live browser input');
 }
 function visibility(v){hidden=v;document.dispatchEvent(new Event('visibilitychange'))}
 Object.assign(f,{$,ok,pump,set,pad,go,tap,word,has,step,wheel,ready,visibility});
})();
"""

SCENARIO = r"""
name=>{
 const {d,alt,$,ok,pump,set,pad,go,tap,word,has,step,wheel,ready,visibility}=fx;
 const run=(n)=>{go(n);pad([]);pump(40);ready();step(0)};
 if(name==='route'){
  pump(500);ok(!fx.reads,'unexpected pad read');
  fx.deny=true;$('inputAction').click();has('source','unavailable');
  const reads=fx.reads;pump(160);ok(fx.reads===reads,'reading after denial');
  fx.deny=false;d.mapping='';$('inputAction').click();pad([0,6,7]);has('deckState','Waiting');
  d.mapping='standard';fx.pads=[d,alt];set([0],0,0,0,0,alt);pump(16);has('source','one pad');
  set([],0,0,0,0,alt);pump(16);pad([6,7]);has('deckState','Waiting');has('ltValue','100%');step(0);
  pad([],0,0,.051,.12);pump(80);has('deckState','Waiting');
  pad([],0,0,.05,.121);pump(80);has('deckState','Waiting');
  pad([],0,0,0,0,d,.161,0);pump(80);has('deckState','Waiting');
  pad([],0,0,.05,.12,d,.16,0);pump(16);has('deckState','Waiting');
  pump(16);has('deckState','Live');step(0);
  set([]);set([7],0,0,0,1,alt);pump(20);has('rtValue','0%');
  $('inputAction').click();const cut=fx.reads;pump(200);ok(fx.reads===cut,'pad stop ignored');
  has('deckState','Virtual');
 }
 if(name==='aim'){
  run('aim');
  pad([],0,0,.23999,.25899);has('elapsed','HIP');has('elapsed','RT UP');
  pad([],0,0,.24001,.25901);has('elapsed','AIM');has('elapsed','RT DOWN');
  pad([],0,0,0,.22101);has('elapsed','RT DOWN');
  pad([],0,0,0,.22099);has('elapsed','RT UP');
  pad([0]);step(0);has('note','Too far');pad([]);
  pad([],0,0,0,0,d,.9,-.63);has('lsValue','+90 / +63');step(0);
  pad([],0,0,0,0,d,.17,0);step(0);pad([]);step(1);
  pad([0]);pad([]);pump(250);step(2);has('hud','TUCKED');
  pad([0],0,0,0,0,d,0,-1);step(2);has('note','Vault blocked');pad([]);
  const spot=()=>$('sight').getAttribute('transform').match(/[-0-9.]+/g).map(Number);
  pad([],.13,-.13);pump(100);ok(spot()[0]===270&&spot()[1]===97.5,'dead zone');
  pad([],.44,-.42);pump(80);
  ok(spot()[0]>270&&spot()[1]<97.5,'normal aim');
  pad([]);pump(10);const first=spot();
  $('invert').click();pad([],0,-.42);pump(80);
  ok(spot()[0]===first[0]&&spot()[1]>first[1],'inverted vertical aim');
  has('rsValue','+00 / +42');
  pad([]);pump(20);pad([],0,.48);pump(135);pad([]);pump(20);
  pad([],.48,0);pump(225);pad([]);step(2);
  pad([7]);step(2);has('note','Aim first');pad([]);pad([6,7]);step(3);
  pad([6]);pump(320);step(3);has('hud','EXPOSED');pad([]);pump(210);step(3);
  pump(550);step(4);has('hud','TUCKED');pad([0]);step(5);has('action','complete');pad([]);
  pad([2]);pump(20);step(0);has('deckState','Waiting');pad([]);pump(36);
  pad([],0,0,0,0,d,0,-1);pad([]);pad([0]);pad([]);step(2);
  pad([],0,0,0,0,d,0,.6);pump(69);step(2);pump(1);step(1);has('note','Left cover early');
  pad([0]);step(1);has('note','Just left');pad([]);pump(180);pad([0]);step(2);
  pad([],0,0,0,0,d,0,.95);step(1);
 }
 if(name==='class'){
  run('class');
  pad([3]);pump(239);pad([]);has('note','swaps weapons');step(0);
  pad([3]);pump(240);has('action','Class tray');pad([]);step(0);
  pad([3,6,4]);has('note','signature');pad([3]);pad([3,4]);step(0);pad([]);
  pad([3,4,5]);has('note','Neither');step(0);pad([]);
  pad([3,4]);pump(150);step(1);pad([3]);pump(29);pad([3,4]);has('note','Too early');step(1);
  pump(1);step(1);pad([3]);pad([3,4]);step(2);
  pump(279);pad([3]);pad([3,4]);step(2);has('note','Too early');
  pump(1);pad([3]);pad([3,4]);step(3);has('note','0.460 s');
  run('class');pad([3]);pump(1400);pad([3,4]);pad([]);step(1);
  pump(2319);pad([3,4]);pad([]);step(2);pump(280);pad([3,4]);step(3);has('note','2.599 s');
  run('class');pad([3,4]);pad([3]);pump(2320);has('action','Reply only');
  pad([3,4]);step(2);has('action','unavailable');pad([3]);pump(280);step(0);has('note','closed');
  run('class');pad([3]);pad([4]);step(1);pad([]);pump(2600);step(0);
 }
 if(name==='camera'){
  run('camera');pad([2],0,0,.3,0);pump(560);pad([]);step(0);
  has('note','30%');pad([2],0,0,.301,0);pump(549);pad([]);step(1);has('action','Left shoulder');
  pad([6,2]);pump(549);step(1);pump(1);step(2);has('action','First person');
  pump(1500);step(2);pad([6]);pad([6,2]);pump(550);step(3);has('action','complete');
  run('camera');pad([6,2]);pad([2]);pump(550);has('action','First person');step(0);
  pad([]);pad([6,2]);pump(550);pad([]);has('action','Right shoulder');step(0);
 }
 if(name==='radio'){
  run('radio');
  pad([8],0,0,.35,0);pump(160);wheel(false);pad([]);step(0);
  has('note','35%');pad([8],0,0,.351,0);pump(159);wheel(false);pad([]);step(1);has('hud','SENT 1');
  pad([6,8]);pump(159);wheel(false);pump(1);wheel(true);
  pad([6,8,1]);wheel(false);step(2);pad([6,8]);pump(800);pad([]);step(2);has('hud','SENT 1');
  pad([6,8],-.92,.56);pump(190);wheel(true);has('choice','Ping');has('elapsed','Center RS');
  pad([6,8],.31,.22);pad([6,8],-.5,0);has('choice','Ping');
  pad([6,8],-.76,.55);has('choice','Sky Lances');has('elapsed','2 charges');
  pad([6,8,15],-.76,.55);has('choice','Close Guard');pad([6,8],-.76,.55);has('choice','Close Guard');
  pad([6,8]);pad([6,8],-.76,.55);pad([]);step(3);wheel(false);has('hud','0 OF 3');
  pump(1149);has('hud','0 OF 3');pump(1);has('hud','1 OF 3');pump(480);has('hud','2 OF 3');
  pump(480);has('hud','3 OF 3');
  run('radio');pad([6,8,5]);wheel(true);has('who','Medic');
  for(const recipient of ['Breacher','Scout','Everyone']){pad([6,8]);pad([6,8,5]);has('who',recipient)}
  pad([6,8,12]);has('who','Scout');pad([6,8,13]);has('who','Everyone');
  const slots=['Ping','Hold','Field Kit','Rally','Sky Lances','Close Guard'];
  const turn=a=>pad([6,8],Math.sin(a*Math.PI/3),-Math.cos(a*Math.PI/3));
  for(let k=0;k<6;k++){
   turn(k);has('choice',slots[k]);
   turn(k+.58);has('choice',slots[k]);
   turn(k+.59);has('choice',slots[(k+1)%6]);
   turn(k+.42);has('choice',slots[(k+1)%6]);
   turn(k+.41);has('choice',slots[k]);
  }
  pad([6,8,0]);wheel(false);has('hud','SENT 1');pad([6,8]);pump(250);pad([]);has('hud','SENT 1');
  run('radio');pad([6,8]);pump(160);pad([6,8,14]);pad([6,8]);pad([6,8,14]);has('choice','Sky Lances');
  pad([6,8,1]);pad([]);step(0);has('hud','READY');
 }
 if(name==='reset'){
  run('reset');pad([7]);pump(599);step(0);pump(1);step(1);has('action','interrupted');
  pump(2000);step(1);pad([2]);step(1);pad([],0,.2);step(1);
  pad([],0,0,.08,0);step(1);pad([]);step(2);has('action','RT release gate');
  pump(800);step(2);pad([7]);has('action','Fresh');pad([]);step(3);has('elapsed','1 fresh');
 }
 if(name==='roll'){
  const lane=$('rollLane'),pose=kind=>ok(lane.dataset.pose===kind,'expected '+kind+', got '+lane.dataset.pose);
  const mag=n=>ok(+lane.dataset.ammo===n,'expected '+n+' rounds, got '+lane.dataset.ammo);
  const move=(x,buttons=[],y=0,lt=0,rt=0)=>pad(buttons,0,0,lt,rt,d,x,y);
  const press=b=>{pad([b]);pad([])};
  const start=()=>{run('roll');pose('ready');mag(11);press(0);step(1);pose('tucked')};
  const ring=on=>ok(($('evadeRing').getAttribute('visibility')==='visible')===on,'protection cue '+on);
  // Angle and minimum intent use the processed stick, not its raw axes.
  for(const [x,y] of [[0,0],[.504,0],[1,-1],[-1,0]]){
   start();move(x,[1],y);pose('dodge');step(0);mag(17);has('note','Ordinary');
   pad([]);pump(350);pose('ready');press(0);step(1);
   move(.98,[1]);pose('tucked');has('note','Evade needs');step(1);mag(17);
  }
  for(const trigger of [6,7]){
   start();pad([trigger]);pump(120);pose('exposed');pad([]);pump(150);
   move(.9,[1]);pose('dodge');has('note','Release aim');step(0);
  }
  start();pad([6]);pump(150);pad([]);pump(490);pose('tucked');
  move(.505,[1]);pose('roll');ring(true);step(1);mag(11);has('slipClock','Ready');
  pump(269);ring(true);pump(1);ring(false);has('rollTarget','EXPOSED');
  pump(379);pose('roll');mag(11);pump(1);pose('tucked');step(2);mag(17);has('note','+6');
  has('slipClock','7.0 s');has('evadeClock','2.8 s');
  pad([]);pump(2749);move(-1,[1]);pose('tucked');has('note','Evade needs');
  pump(1);has('evadeClock','Ready');pump(350);pose('tucked');step(2);
  move(-1);move(-1,[1]);pose('roll');pad([]);pump(650);pose('tucked');step(3);mag(17);
  has('note','recovering');has('action','complete');
  start();press(2);move(1,[1]);pose('roll');pump(650);step(2);mag(11);
  has('note','stays ready');has('slipClock','Ready');pump(1070);mag(30);
  pad([]);pump(1700);move(-1,[1]);pump(650);mag(30);step(3);has('slipClock','Ready');
  start();press(13);has('note','Crate armed');move(1,[1]);pump(259);pose('roll');mag(11);
  pump(1);pose('open');has('rollTarget','BLOCKED');mag(17);step(0);
  press(0);has('note','Out of reach');move(1);pump(500);pose('open');
  move(-1);pump(390);pose('ready');press(0);pose('tucked');pump(2400);
  move(1,[1]);pump(650);step(2);pose('tucked');mag(17);has('note','recovering');
  // The rig must also roll back to the *right* rail if blocked on the
  // return. The first transfer still counts, the failed second one does not.
  start();move(1,[1]);pad([]);pump(3400);step(2);press(13);move(-1,[1]);pump(280);
  has('action','Walk right');move(-1);pump(340);pose('open');step(2);
  move(1);pump(400);pose('ready');press(0);step(2);pose('tucked');
  pump(3310);has('slipClock','Ready');move(-1,[1]);pump(250);pose('roll');
  press(2);pump(400);step(3);mag(17);has('note','stays ready');has('elapsed','Reload');
  pump(1319);mag(17);pump(1);mag(30);has('elapsed','30 / 30');has('slipClock','Ready');
  // With a built-in pad, A routes to the next unfinished drill and X
  // restarts this one. Held face buttons cannot reattach on restart.
  pad([2]);pump(240);step(0);has('deckState','Waiting');mag(11);
  pad([]);pump(65);pose('ready');has('deckState','Live');
  // Pad loss and tab suspension during a transfer must discard both the
  // landing and the delayed magazine bonus, with a neutral reconnect.
  for(const hide of [false,true]){
   start();move(1,[1]);pump(420);pose('roll');
   if(hide){visibility(true);visibility(false)}else{fx.pads=[];pump(16);fx.pads=[d]}
   step(0);pose('ready');mag(11);has('deckState','paused');
   set([0,1],0,0,0,0,d,1);$('inputAction').click();pump(800);has('deckState','Waiting');
   pad([]);pump(80);has('deckState','Live');pose('ready');mag(11);step(0);
  }
 }
 return fx.checks;
}
"""

INTERRUPT = r"""
()=>{
 const {$,d,alt,pad,go,set,pump,ok,step,word,has,ready,wheel,visibility}=fx;
 const start=()=>{go('radio');pad([]);pump(50);ready();pad([6,8]);pump(170);wheel(true)};
 function blocked(){
  wheel(false);step(0);
  has('deckState','paused');has('hud','READY');has('ltValue','0%');has('rtValue','0%');
  ok(!$('paused').hidden,'missing interruption message');
  const n=fx.reads;pad([6,7,8]);pump(1000);pad([]);ok(fx.reads===n,'polled after cut');
 }
 start();pad([6,8],-.8,.72);fx.pads=[];pump(16);blocked();
 fx.pads=[d];set([0,6,7,8]);$('inputAction').click();pump(50);pad([6,7,8]);pump(300);
 has('deckState','Waiting');step(0);wheel(false);
 pad([]);pump(60);step(0);wheel(false);has('hud','READY');
 pad([6,8]);pump(50);pad([]);step(1);
 start();fx.pads=[alt];pump(16);blocked();
 start();d.connected=false;pump(16);blocked();d.connected=true;
 start();d.mapping='';pump(16);blocked();d.mapping='standard';
 start();d.axes[2]=NaN;pump(16);blocked();d.axes[2]=0;
 start();fx.deny=true;pump(16);blocked();fx.deny=false;
 start();pump(501,true);blocked();
 start();visibility(true);blocked();visibility(false);
 start();window.dispatchEvent(new Event('blur'));blocked();
 start();pad([9,8,6]);blocked();
 start();const lost=new Event('gamepaddisconnected');Object.defineProperty(lost,'gamepad',{value:d});
 dispatchEvent(lost);blocked();
 ready();go('camera');pump(50);pad([6,2]);pump(529);visibility(true);step(0);visibility(false);
 ready();pad([]);step(0);has('action','Right shoulder');
 go('class');pump(60);pad([3,4]);pump(200);step(1);window.dispatchEvent(new Event('blur'));
 ready();pad([]);step(0);has('action','Y + LB');
 go('aim');pad([]);pump(45);pad([],0,0,0,0,d,0,-1);pad([]);step(1);
 pad([0]);pad([]);pump(200);step(2);has('hud','TUCKED');pad([6,7]);has('hud','EXPOSED');
 fx.pads=[];pump(17);has('deckState','paused');step(0);has('rtValue','0%');has('ltValue','0%');
 fx.pads=[d];set([0,6,7]);$('inputAction').click();pump(100);
 pad([0]);pump(500);has('deckState','Waiting');step(0);
 pad([],0,.27);pump(75);has('deckState','Waiting');step(0);
 pad([]);pump(50);has('deckState','Live');step(0);has('hud','RANGE 01');has('elapsed','HIP');has('elapsed','RT UP');
 $('inputAction').click();
 go('radio');$('pin').click();wheel(false);has('note','Tap LT');
 document.querySelector('[data-key=LT]').click();$('pin').click();pump(161);wheel(true);
 visibility(true);wheel(false);step(0);visibility(false);
 $('resume').click();has('deckState','Virtual');has('ltValue','0%');step(0);
 ok(!$('pin').hidden&&$('pin').getAttribute('aria-pressed')==='false','pin persisted');
 return fx.checks;
}
"""

KEY_FLOW = r"""
()=>{
 const {pump,step,go,has,ok,wheel,tap,$}=fx;
 const key=(code,down=true)=>document.dispatchEvent(new KeyboardEvent(down?'keydown':'keyup',{code,bubbles:true,cancelable:true}));
 const up=k=>key(k,false);
 go('aim');tap('KeyW');step(1);tap('Space');step(2);key('ArrowRight');pump(311);up('ArrowRight');
 key('ArrowUp');pump(185);up('ArrowUp');step(2);
 key('ShiftLeft');tap('KeyJ');step(3);up('ShiftLeft');pump(520);step(4);tap('Space');step(5);
 go('aim');tap('KeyW');tap('KeyC');step(2);tap('KeyC');step(1);
 tap('KeyI');ok($('invert').checked,'invert key');go('aim');tap('KeyI');has('hud','CLASSIC');tap('KeyI');has('hud','INVERT Y');
 go('class');key('KeyF');tap('KeyZ');pump(180);tap('KeyZ');pump(280);tap('KeyZ');up('KeyF');step(3);
 go('class');tap('Digit4');pump(170);tap('Digit4');pump(270);tap('Digit4');step(3);
 go('camera');key('ShiftRight');tap('KeyX',100);step(1);
 tap('KeyX',550);step(2);tap('KeyX',550);step(3);up('ShiftRight');
 go('radio');tap('KeyY',80);step(1);key('KeyY');pump(170);wheel(true);
 tap('Escape');up('KeyY');wheel(false);step(2);
 key('KeyY');tap('Digit5');wheel(true);has('choice','Sky Lances');up('KeyY');step(3);
 go('reset');tap('KeyJ',602);step(2);tap('KeyJ');step(3);has('count','5 / 6');
 const roll=(side,button='ControlLeft')=>{key(side);tap(button);up(side)};
 go('roll');tap('KeyC');
 for(const code of ['ControlLeft','KeyC','KeyW','KeyS','KeyD','KeyA']){
  const event=new KeyboardEvent('keydown',{code,ctrlKey:true,bubbles:true,cancelable:true});
  document.dispatchEvent(event);ok(!event.defaultPrevented,'browser shortcut stolen '+code);up(code);
 }
 step(1);has('evadeClock','Ready');has('hud','TUCKED');has('elapsed','11 / 30');
 go('roll');roll('KeyD');has('note','Tuck first');step(0);
 go('roll');tap('KeyC');roll('KeyA');has('action','Ordinary');step(0);pump(350);
 tap('Space');step(1);roll('KeyD');has('note','Evade needs');step(1);
 go('roll');tap('Space');key('ShiftLeft');pump(120);roll('KeyD');up('ShiftLeft');
 has('note','Release aim');step(0);
 go('roll');tap('KeyC');tap('KeyO');roll('KeyD');pump(300);step(0);
 has('rollTarget','BLOCKED');key('KeyA');pump(420);up('KeyA');tap('KeyC');step(1);
 go('roll');tap('Space');roll('KeyD');pump(220);has('action','Rolling');
 window.dispatchEvent(new Event('blur'));step(0);has('deckState','paused');$('resume').click();pump(800);
 has('elapsed','11 / 30');tap('Space');roll('KeyD');pump(638);step(2);has('elapsed','17 / 30');
 pump(2750);has('note','wait for another top-up');
 pump(4249);has('slipClock','0.1 s');pump(1);has('slipClock','Ready');has('note','Slipstream ready');
 roll('KeyA','ControlRight');pump(650);step(3);has('elapsed','23 / 30');has('count','6 / 6');
 go('roll');tap('Space');tap('KeyR');roll('KeyD','KeyB');pump(650);step(2);has('note','stays ready');
 go('radio');key('KeyY');pump(160);tap('ArrowUp');has('who','Scout');tap('ArrowRight');has('choice','Hold');
 tap('Enter');wheel(false);up('KeyY');has('hud','SENT 1');
 go('class');key('KeyF');key('KeyZ');pump(430);
 document.dispatchEvent(new KeyboardEvent('keydown',{code:'KeyZ',repeat:true,bubbles:true}));step(1);
 document.dispatchEvent(new KeyboardEvent('keyup',{code:'KeyF',bubbles:true}));up('KeyZ');
 window.dispatchEvent(new Event('blur'));step(0);has('deckState','paused');
 $('resume').click();pump(16);step(0);ok(fx.reads===0,'keyboard path accessed a pad');
 return fx.checks;
}
"""

LAYOUT = r"""
()=>{
 const {go,$,pump,step,pad,ready}=fx;
 const issues=[];
 const visible=el=>!!el.getClientRects().length;
 const bounds=el=>el.getBoundingClientRect();
 const check=()=>{
  const name=location.hash;
  if(document.documentElement.scrollWidth>innerWidth+1)issues.push([name,'page scroll',document.documentElement.scrollWidth]);
  if(visible($('rollLane'))!==(name==='#roll'))issues.push([name,'roll visible on wrong lesson']);
  for(const node of document.querySelectorAll('nav a,button,p,h1,h2,header,article,.mono,.ruling,output,li,.paneltitle,#hardware,#lesson,#source,.tip,.state,.assignment,.navkey,.mast,.brief,#rollKit,#rollTimers div,#rollButtons,#rollChallenge')){
   if(!visible(node))continue;
   const r=bounds(node);
   if(node.scrollWidth>node.clientWidth+2||node.scrollHeight>node.clientHeight+2)
    issues.push([name,'clipped',node.id||node.dataset.key||node.className||node.tagName,
      node.scrollWidth,node.clientWidth,node.scrollHeight,node.clientHeight]);
   if(r.left<-.5||r.right>innerWidth+.5)issues.push([name,'outside',node.id||node.tagName]);
  }
  for(const query of ['#pad button','#scope button','nav a','.triggers button','#lessonActions button','#rollKit button']){
   const group=Array.from(document.querySelectorAll(query)).filter(visible);
   for(let i=0;i<group.length;i++)for(let j=i+1;j<group.length;j++){
    const a=bounds(group[i]),b=bounds(group[j]);
    const w=Math.min(a.right,b.right)-Math.max(a.left,b.left),h=Math.min(a.bottom,b.bottom)-Math.max(a.top,b.top);
    if(w>1&&h>1){
     const oval=group[i].classList.contains('stick')||group[j].classList.contains('stick');
     if(!oval||Math.min(w,h)>Math.min(a.width,b.width)*.24)
      issues.push([name,'overlap',group[i].textContent,group[j].textContent,w,h]);
    }
   }
  }
 };
 document.querySelector('details').open=true;
 for(const name of ['aim','class','camera','radio','reset','roll']){
  go(name);check();
  $('wide').click();check();
  for(const el of document.querySelectorAll('#pad button,#rollKit button')){
   if(!visible(el))continue;
   const box=bounds(el);
   if(box.width<44||box.height<44)issues.push([name,'small large key',box.width,box.height]);
  }
  $('wide').click();
  if(name==='radio'){
   document.querySelector('[data-key=LT]').click();$('pin').click();pump(180);
   document.querySelector('[data-order="4"]').click();check();$('cancel').click();
  }
  if(name==='roll'){
   $('tuckBtn').click();$('crateBtn').click();$('leanRight').click();check();
   $('evadeBtn').click();pump(260);check();
   $('leanLeft').click();pump(450);$('tuckBtn').click();pump(2700);
   $('leanRight').click();$('evadeBtn').click();pump(375);check();
   pump(3100);$('leanLeft').click();$('evadeBtn').click();pump(675);step(3);check();
  }
 }
 go('radio');ready();pad([6,8],-.92,.68,1,1,fx.d,-1,-1);pump(170);check();
 window.dispatchEvent(new Event('blur'));check();$('resume').click();
 return issues;
}
"""


def pointer_test(p):
    p.goto(PAGE.as_uri(), wait_until='load')
    p.reload()
    def step(n):
        assert p.locator('#steps').get_attribute('data-step') == str(n), p.locator('#note').text_content()
    def tick(ms=16):
        p.evaluate('n=>fx.pump(n)', ms)
    def key(n):
        return p.locator('[data-key="' + n + '"]')
    def hold(node, ms):
        node.hover()
        p.mouse.down()
        tick(ms)
        p.mouse.up()
    def navigate(name):
        p.evaluate('n=>fx.go(n)', name)
    # Real browser pointer events, pointer capture and accessible focus.
    left = p.locator('[data-stick=LS]').bounding_box()
    x, y = left['x'] + left['width'] / 2, left['y'] + left['height'] / 2
    p.mouse.move(x, y)
    p.mouse.down()
    p.mouse.move(x, y - left['height'])
    p.mouse.up()
    step(1)
    key('A').click()
    p.locator('#plate circle').last.click()
    step(2)
    key('LT').click()
    key('RT').click()
    step(3)
    key('LT').click()
    tick(580)
    step(4)
    key('A').click()
    step(5)
    navigate('class')
    key('Y').click()
    key('LB').click()
    tick(180)
    key('LB').click()
    tick(280)
    key('LB').click()
    step(3)
    navigate('camera')
    key('LT').click()
    key('X').click()
    step(1)
    hold(key('X'), 550)
    hold(key('X'), 560)
    step(3)
    navigate('radio')
    key('LT').click()
    key('View').click()
    step(1)
    p.locator('#pin').click()
    tick(180)
    p.locator('#cancel').click()
    step(2)
    p.locator('#pin').click()
    tick(180)
    p.locator('[data-order="4"]').click()
    p.locator('#pin').click()
    step(3)
    navigate('reset')
    hold(key('RT'), 625)
    step(2)
    key('RT').click()
    step(3)
    assert p.locator('#count').text_content() == '5 / 6'
    navigate('roll')
    p.locator('#tuckBtn').click()
    p.locator('#leanRight').click()
    p.locator('#leanRight').click()
    assert p.locator('#leanRight').get_attribute('aria-pressed') == 'false'
    p.locator('#leanRight').click()
    p.locator('#evadeBtn').click()
    tick(325)
    step(1)
    assert p.locator('#rollLane').get_attribute('data-pose') == 'roll'
    assert p.locator('#rollActor').get_attribute('transform').startswith('translate(95 ')
    tick(325)
    step(2)
    p.locator('#leanLeft').click()
    p.locator('#evadeBtn').click()
    step(2)
    assert 'Evade needs' in p.locator('#note').text_content()
    tick(2750)
    p.locator('#evadeBtn').click()
    tick(650)
    step(3)
    assert p.locator('#count').text_content() == '6 / 6'
    p.emulate_media(reduced_motion='no-preference')
    navigate('roll')
    p.locator('#tuckBtn').click()
    p.locator('#leanRight').click()
    p.locator('#evadeBtn').click()
    for delay, minimum, maximum in [(150, 100, 154), (175, 267, 273), (175, 385, 427)]:
        tick(delay)
        x, rotation = p.evaluate("""()=>[fx.$('rollActor').transform.baseVal[0].matrix.e,
                                         fx.$('rollTurn').transform.baseVal[0].angle]""")
        assert minimum < x < maximum, (delay, x)
        assert 0 < rotation < 360
    tick(150)
    step(2)
    p.emulate_media(reduced_motion='reduce')
    navigate('camera')
    key('LT').click()
    key('X').hover()
    p.mouse.down()
    tick(530)
    p.evaluate("""() => {
       const n=document.querySelector('[data-key="X"]');
       n.dispatchEvent(new PointerEvent('pointercancel',{pointerId:1}));
    }""")
    p.mouse.up()
    tick(200)
    step(0)
    assert p.locator('#paused').is_visible()
    p.locator('#resume').click()
    key('LT').hover()
    p.mouse.down()
    p.evaluate("""() => {
       document.querySelector('[data-key="LT"]').dispatchEvent(new PointerEvent('pointercancel',{pointerId:1}));
    }""")
    p.mouse.up()
    assert p.locator('#paused').is_visible()
    assert p.locator('#ltValue').text_content() == '0%'
    assert p.evaluate('fx.reads') == 0


def touch_test(page):
    page.goto(PAGE.as_uri() + '#radio')
    page.locator('#wide').tap()
    assert page.locator('#pad').get_attribute('class') == 'large'
    def tap(selector):
        page.locator(selector).tap()
    tap('[data-key=LT]')
    tap('[data-key=View]')
    assert page.locator('#steps').get_attribute('data-step') == '1'
    tap('#pin')
    page.evaluate('fx.pump(180)')
    tap('#cancel')
    assert page.locator('#steps').get_attribute('data-step') == '2'
    tap('#pin')
    page.evaluate('fx.pump(180)')
    tap('[data-order="4"]')
    tap('#pin')
    assert page.locator('#steps').get_attribute('data-step') == '3'
    tap('a[href="#class"]')
    page.wait_for_url(PAGE.as_uri() + '#class')
    tap('[data-key=Y]')
    tap('[data-key=LB]')
    page.evaluate('fx.pump(230)')
    tap('[data-key=LB]')
    page.evaluate('fx.pump(323)')
    tap('[data-key=LB]')
    assert page.locator('#steps').get_attribute('data-step') == '3'
    tap('a[href="#roll"]')
    page.wait_for_url(PAGE.as_uri() + '#roll')
    for selector in ('#tuckBtn', '#crateBtn', '#leanRight', '#evadeBtn'):
        tap(selector)
    page.evaluate('fx.pump(320)')
    assert 'blocked' in page.locator('#note').text_content()
    tap('#leanLeft')
    page.evaluate('fx.pump(500)')
    tap('#tuckBtn')
    page.evaluate('fx.pump(2600)')
    for direction in ('#leanRight', '#leanLeft'):
        tap(direction)
        tap('#evadeBtn')
        page.evaluate('fx.pump(3410)')
    assert page.locator('#steps').get_attribute('data-step') == '3'
    assert page.evaluate('fx.reads') == 0


def live_clock(page):
    """Optional human-scale timing smoke. Exact limits use deterministic time above."""
    page.goto(PAGE.as_uri() + '#aim')
    page.keyboard.press('w')
    page.keyboard.press('Space')
    page.locator('#plate circle').last.click()
    page.keyboard.down('Shift')
    page.keyboard.press('j')
    page.keyboard.up('Shift')
    page.locator('#action').filter(has_text='Leave cover').wait_for()
    page.keyboard.press('Space')
    page.locator('#action').filter(has_text='complete').wait_for()
    page.locator('a[href="#camera"]').click()
    page.keyboard.down('Shift')
    page.keyboard.press('x')
    page.locator('#action').filter(has_text='Left shoulder').wait_for()
    page.keyboard.down('x')
    page.locator('#action').filter(has_text='First person').wait_for()
    page.keyboard.up('x')
    page.keyboard.down('x')
    page.locator('#action').filter(has_text='complete').wait_for()
    page.keyboard.up('x')
    page.keyboard.up('Shift')
    page.locator('a[href="#class"]').click()
    page.keyboard.press('4')
    page.locator('#action').filter(has_text='Ready').wait_for()
    page.keyboard.press('4')
    page.locator('#action').filter(has_text='Ready').wait_for()
    page.keyboard.press('4')
    page.locator('#action').filter(has_text='complete').wait_for()
    page.locator('a[href="#radio"]').click()
    page.keyboard.press('y')
    page.keyboard.down('y')
    page.locator('#scope').wait_for(state='visible')
    page.keyboard.press('Escape')
    page.keyboard.up('y')
    page.keyboard.down('y')
    page.keyboard.press('5')
    page.keyboard.up('y')
    page.locator('#action').filter(has_text='complete').wait_for()
    page.locator('a[href="#reset"]').click()
    page.keyboard.down('j')
    page.locator('#action').filter(has_text='interrupted').wait_for()
    page.keyboard.up('j')
    page.keyboard.press('j')
    page.locator('#action').filter(has_text='complete').wait_for()
    assert page.locator('#count').text_content() == '5 / 6'
    page.locator('a[href="#roll"]').click()
    page.keyboard.press('Space')
    for key, prompt in [('d', 'Roll left'), ('a', 'complete')]:
        page.keyboard.down(key)
        page.keyboard.press('Control')
        page.keyboard.up(key)
        page.locator('#action').filter(has_text=prompt).wait_for()
    assert page.locator('#count').text_content() == '6 / 6'
    assert page.evaluate('readCount') == 0


def browser(realtime=False):
    from playwright.sync_api import sync_playwright
    choices = [Path(os.environ.get('BROWSER_BIN', '')),
               Path('C:/Program Files/Google/Chrome/Application/chrome.exe'),
               Path('C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe')]
    executable = next((str(a) for a in choices if a.is_file()), None)
    errors = []
    with tempfile.TemporaryDirectory(prefix='deck-qa-', dir=ROOT / 'Saved') as tmp:
        os.environ['TMP'] = os.environ['TEMP'] = os.environ['TMPDIR'] = tmp
        # The distributed file is byte-identical. Only its parent folders differ.
        deployed = Path(tmp) / 'Handbook' / 'Highlights' / PAGE.name
        deployed.parent.mkdir(parents=True)
        shutil.copyfile(PAGE, deployed)
        allowed = {p.as_uri() for p in (PAGE, deployed)}
        with sync_playwright() as pw:
            b = pw.chromium.launch(executable_path=executable, headless=True,
                args=['--disable-gpu','--no-first-run','--disable-background-networking'])
            ctx = b.new_context(offline=True, reduced_motion='reduce', viewport={'width': 1280, 'height': 832})
            ctx.add_init_script(SIM)
            page = ctx.new_page()
            page.set_default_timeout(4000)
            page.on('request', lambda req: errors.append('unexpected URL ' + req.url[:100])
                    if req.url.split('#')[0] not in allowed else None)
            page.on('pageerror', lambda e: errors.append(str(e)[:240]))
            page.on('console', lambda m: errors.append(m.text[:240]) if m.type == 'error' else None)
            try:
                def load(path=PAGE, drill='aim'):
                    page.goto(path.as_uri() + '#' + drill)
                    page.reload()
                    assert page.evaluate('fx.reads') == 0
                for path, depth in ((PAGE, 1), (deployed, 2)):
                    for name in DRILLS:
                        load(path, name)
                        assert page.locator('#steps').get_attribute('data-drill') == name
                        link = page.locator('#back')
                        assert link.get_attribute('href') == '../' * depth + 'Start%20Here.html#controls'
                        assert link.evaluate('a=>a.href') == (path.parents[depth] / 'Start Here.html').as_uri() + '#controls'
                load(PAGE, 'constructor')
                assert page.locator('#steps').get_attribute('data-drill') == 'aim'
                print(f'PASS {2 * len(DRILLS)} direct links and both Back to controls routes', flush=True)
                results = {}
                for name in ('route', *DRILLS):
                    load()
                    results[name] = page.evaluate(SCENARIO, name)
                for name, fn in [('interruption', INTERRUPT), ('keyboard', KEY_FLOW)]:
                    load()
                    results[name] = page.evaluate(fn)
                print('PASS deterministic browser checks', json.dumps(results, sort_keys=True), flush=True)
                pointer_test(page)
                print('PASS pointer, latch, cancel, roll travel and reduced motion across all six drills', flush=True)
                load()
                # A is allowed to advance once. A held through the transition
                # must return to neutral before any new lesson can accept it.
                page.evaluate("""()=>{
                    fx.go('class');fx.ready();fx.pad([3,4]);fx.pad([3]);fx.pump(185);
                    fx.pad([3,4]);fx.pad([3]);fx.pump(285);fx.pad([3,4]);fx.step(3);
                    fx.pad([]);fx.pad([0]);
                }""")
                page.wait_for_url(PAGE.as_uri() + '#camera')
                page.evaluate("""()=>{fx.pump(100);fx.step(0);fx.has('deckState','Waiting');
                    fx.pad([]);fx.pump(60);fx.has('deckState','Live');fx.step(0)}""")
                # Rejoin was previously last. A now opens Roll, where
                # the carried press must never attach to the first rail.
                page.evaluate("""()=>{
                    fx.go('reset');fx.pad([]);fx.pump(60);fx.pad([7]);fx.pump(605);
                    fx.pad([]);fx.pump(45);fx.pad([7]);fx.step(2);fx.pad([]);fx.step(3);fx.pad([0]);
                }""")
                page.wait_for_url(PAGE.as_uri() + '#roll')
                page.evaluate("""()=>{
                    fx.pump(90);fx.has('deckState','Waiting');fx.step(0);
                    fx.pad([]);fx.pump(60);fx.has('deckState','Live');fx.step(0);
                    fx.pad([0]);fx.step(1);fx.pad([]);fx.pad([1],0,0,0,0,fx.d,1);
                    fx.pump(3400);fx.pad([]);fx.pad([1],0,0,0,0,fx.d,-1);
                    fx.pump(650);fx.step(3);fx.pad([]);fx.pad([0]);
                }""")
                page.wait_for_url(PAGE.as_uri() + '#aim')
                page.evaluate("""()=>{fx.pump(100);fx.step(0);fx.has('deckState','Waiting')}""")
                load()
                for width in WIDTHS:
                    page.set_viewport_size({'width': width, 'height': 720 if width > 800 else 812})
                    problems = page.evaluate(LAYOUT)
                    assert not problems, (width, problems[:5])
                with b.new_context(offline=True, has_touch=True, is_mobile=True,
                                   viewport={'width': 360, 'height': 780}) as mobile:
                    mobile.add_init_script(SIM)
                    phone = mobile.new_page()
                    phone.set_default_timeout(4000)
                    phone.on('pageerror', lambda e: errors.append(str(e)[:240]))
                    phone.on('request', lambda r: errors.append(r.url) if r.url.split('#')[0] not in allowed else None)
                    touch_test(phone)
                    print('PASS simulated phone touch, large keys, radio cancel, lances, class chain and blocked roll recovery')
                if realtime:
                    with b.new_context(offline=True) as regular:
                        regular.add_init_script("""window.readCount=0;
                            Object.defineProperty(navigator,'getGamepads',{value:()=>{readCount++;return []}});""")
                        actual = regular.new_page()
                        actual.set_default_timeout(5000)
                        actual.on('pageerror', lambda e: errors.append(str(e)[:240]))
                        actual.on('request', lambda r: errors.append(r.url) if r.url.split('#')[0] not in allowed else None)
                        live_clock(actual)
                        print('PASS real-time keyboard and pointer smoke for all six drills')
                assert not errors, errors[:4]
                print(f'PASS {len(WIDTHS)} widths / {19 * len(WIDTHS)} layouts, held A advance, zero external requests or errors')
            finally:
                ctx.close()
                b.close()


if __name__ == '__main__':
    if not __debug__:
        raise RuntimeError('Assertions must be enabled')
    arg = argparse.ArgumentParser(description=__doc__)
    arg.add_argument('--browser', action='store_true', help='Use a local browser with simulated input only')
    arg.add_argument('--realtime', action='store_true', help='Add a real-time keyboard smoke in the offline browser')
    opts = arg.parse_args()
    structure(PAGE)
    if opts.browser or opts.realtime:
        browser(opts.realtime)
