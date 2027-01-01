"""Check the standalone Armorer and cross-check every exported native outfit."""
from pathlib import Path
import argparse, os, subprocess, tempfile
from playwright.sync_api import sync_playwright
from ArmorerPlanner import ROOT,DEFAULT,TARGET

cli=argparse.ArgumentParser(description=__doc__)
cli.add_argument('--page',type=Path,default=TARGET)
cli.add_argument('--views',type=Path)
cli.add_argument('--probe',type=Path,default=DEFAULT)
cli.add_argument('--quick',action='store_true')
args=cli.parse_args()
if args.views:
    args.views.mkdir(parents=True,exist_ok=True)
fixtures=subprocess.check_output([str(args.probe.resolve()),'--fixtures'],encoding='ascii').splitlines()
assert len(fixtures)==384
with tempfile.TemporaryDirectory(prefix='armor-qa-',dir=args.views or ROOT/'Saved') as scratch:
  os.environ['TEMP']=os.environ['TMP']=os.environ['TMPDIR']=str(Path(scratch).resolve())
  with sync_playwright() as pw:
    binary=next((x for x in [Path(os.environ.get('BROWSER_BIN','')),Path('C:/Program Files/Google/Chrome/Application/chrome.exe'),
          Path('C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'),
          Path(pw.chromium.executable_path)] if x.is_file()),None)
    assert binary,'Set BROWSER_BIN to your local Chromium browser path'
    browser=pw.chromium.launch(headless=True,executable_path=str(binary),timeout=15000,
        args=['--disable-gpu','--disable-accelerated-video-decode'])
    ctx=browser.new_context(viewport=dict(width=1440,height=1000),offline=True)
    issues=[]
    def create(cpu=False):
        page=ctx.new_page()
        page.set_default_timeout(5500)
        page.on('pageerror',lambda error: issues.append(str(error)))
        page.on('request',lambda req:issues.append(req.url) if not req.url.startswith('file:') else None)
        page.add_init_script("""window.pad={mapping:'standard',index:1,id:'Armorer test',connected:true,axes:[0,0,0,0],
        buttons:Array.from({length:17},()=>({pressed:false,value:0}))};
        window.connected=false;
        Object.defineProperty(navigator,'getGamepads',{value:()=>connected?[null,pad]:[]});""")
        if cpu:
            page.add_init_script("""const originalContext=HTMLCanvasElement.prototype.getContext;
              HTMLCanvasElement.prototype.getContext=function(kind,...args){
                return kind==='webgl2'?null:originalContext.call(this,kind,...args);
              };""")
        page.goto(args.page.resolve().as_uri())
        assert not issues,issues
        page.wait_for_function("document.getElementById('stage').dataset.state==='ready'")
        return page
    page=create()
    q=page.locator
    js=page.evaluate
    click=lambda id:q('#'+id).click()
    select=lambda id,value:q('#'+id).select_option(str(value))
    def settle():
        js("()=>new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(()=>resolve(1))))")
    def shot(name,width,height,section=None):
        page.set_viewport_size(dict(width=width,height=height))
        settle()
        if args.views:
            if section:
                q(section).screenshot(path=args.views/(name+'.png'))
            else:
                page.screenshot(path=args.views/(name+'.png'),full_page=True)
        assert js('document.documentElement.scrollWidth<=innerWidth'),(name,'page overflow')
        assert not issues,issues
    print('Stage',js("[$('stage').dataset.renderer,studio.visible,studio.triangles,studio.moving]"))
    assert js('studio.visible>50&&studio.triangles>16000')
    shot('Opening',1440,1000)
    select('examples','caster')
    select('hero',18)
    shot('Arcana',1280,850,'.studio')
    select('where',15)
    click('detail')
    shot('Band',1280,850,'.scene')
    select('where',12)
    shot('Cloak',1280,850,'.scene')
    select('where',0)
    click('face')
    shot('Face',1280,850,'.scene')
    click('face')
    click('detail')
    shot('Tablet',850,1112)
    shot('Mobile',365,780)
    shot('Small',320,695)
    click('discard')
    if args.quick:
        print('PASS armorer initial screenshots')
        browser.close()
        raise SystemExit(0)
    # Mixed plans from native AttireRules.h include capped, uncapped,
    # partial and repeated sets, with occupied rings on both hands.
    result=js(r"""lines=>{
      let count=0,records=0,caps=0;
      for(const line of lines){
       const [packedList,...rest]=line.split('\t');
       const slots=packedList.slice(0,-1).split(',').map(s=>{
        if(s==='0')return null;
        const [p,tier,lv]=s.split(':').map(Number);
        records++;return piece((p&255)-1+((p>>18)&3)*128,tier,lv,(p>>12)&63,(p>>8)&15);
       });
       const bag={hero:count%D.heroes.length,slots},code=encode(bag);
       if(!decode(code)||encode(decode(code))!==code)throw Error('Round trip '+count);
       const b=benefits(slots);
       caps+=b.stats.filter((v,n)=>v===D.cap[n]).length;
       const row=[b.worn,...b.stats,...b.pieces.flatMap((v,i)=>[v,b.bonus[i]])];
       if(row.join('|')!==rest.join('|'))throw Error('Native mismatch '+count);
       count++;
      }
      return {count,records,caps}
    }""",fixtures)
    assert result['count']==384 and result['records']==8378 and result['caps']>0
    print('PASS native stats and code parity',result)
    invalid=js("""()=>{
      const bad=(pairs,hero=0)=>{const a=Array(24).fill(null);for(const [i,p] of pairs)a[i]=p;return encode({slots:a,hero})};
      const plan=encode(current);
      const list=[bad([[14,piece(112)],[16,piece(112)]]),bad([[3,piece(0)]]),
                  bad([[6,piece(48,6)]]),bad([[0,piece(1,0,12)]]),bad([[0,piece(0,1,0,1)]]),
                  bad([[0,piece(0,2,11,63)]]),bad([[0,piece(0,0,0,0,9)]]),
                  bad([],60),plan+'-x','',plan.replace('AP1','AP3'),plan.replace('-0-','-00-'),'<script>alert(1)</script>'];
      return list.filter(v=>decode(v)!==null)
    }""")
    assert not invalid,invalid
    page.set_viewport_size(dict(width=1440,height=940))
    page.evaluate('scrollTo(0,0)')
    origin=js('encode(current)')
    assert js("benefits(draft.slots).worn===18&&!dirty()")
    # A real pointer click on the torso chooses the hit triangle's mount.
    click('place11')
    rect=q('#stage').bounding_box()
    page.mouse.click(rect['x']+rect['width']*.49,rect['y']+rect['height']*.29)
    assert js('locationIndex!==11'),js('locationIndex')
    page.mouse.move(rect['x']+155,rect['y']+180)
    page.mouse.down()
    page.mouse.move(rect['x']+220,rect['y']+205,steps=4)
    page.mouse.up()
    click('home')
    click('place0')
    select('tier',5)
    select('level',11)
    for i in (0,0,0,2,2,2):
        click('up'+str(i))
    assert q('#up1').is_disabled() and js('which().tree===51')
    assert q('#level option:disabled').count()==11
    click('down2')
    select('level',9)
    click('color4')
    preview=js('encode(draft)')
    click('compare')
    assert js("comparing&&$('viewTag').textContent.includes('Applied')")
    click('compare')
    assert not js('comparing') and js('encode(draft)')==preview and js('encode(current)')==origin
    click('apply')
    applied=js('encode(current)')
    assert origin!=applied and js('!dirty()')
    click('face')
    select('hero',18)
    assert js('studio.open')
    click('detail')
    assert js('!studio.open&&studio.detail')
    click('face')
    click('heroNext')
    assert js('studio.open')
    click('face')
    click('detail')
    click('discard')
    click('undo')
    assert origin==js('encode(current)')
    print('PASS rank caps, camera, hero, gear, apply, revert and undo')
    click('bands')
    assert js('locationIndex===14&&!which()&&$("fit").disabled')
    select('item',112)
    assert js("!draft.slots[15]&&draft.slots[14].id===112&&benefits(draft.slots).worn===18")
    assert 'left index' in q('#message').inner_text()
    select('level',11)
    click('up1')
    click('color7')
    click('detail')
    shot('Thumb',1390,980,'.scene')
    select('where',19)
    select('item',112)
    assert js('!draft.slots[14]&&which().paint===7&&which().tree===4')
    click('apply')
    saved=js('encode(draft)')
    click('share')
    assert q('#code').input_value()==saved
    q('#code').fill('AP1-0')
    click('load')
    assert q('#codes').is_visible() and q('#report').inner_text()
    page.keyboard.press('Escape')
    click('remove')
    assert js('which()===null')
    click('share')
    q('#code').fill(saved)
    click('load')
    assert not q('#codes').is_visible() and js('!dirty()')
    click('undo')
    assert origin==js('encode(current)')
    print('PASS left and right ring relocation, grade, rank, dye, code and invalid input')
    # Each unique item, attachment socket and operator must appear at least
    # once in a draw list, including the second finger bank.
    model_stats=js("""async()=>{
      const drawn=new Set(),heroes=new Set();
      let frames=0,peak=0,low=1e9;
      async function draw(){
       studio.fit(draft.hero,draft.slots,locationIndex);
       await new Promise(resolve=>requestAnimationFrame(()=>resolve()));
       if(draft.slots.some((p,i)=>p&&!studio.limbs.includes(i)))throw Error('Missing mount');
       for(const p of draft.slots)if(p)drawn.add(p.id);
       heroes.add(draft.hero);frames++;peak=Math.max(peak,studio.triangles);low=Math.min(low,studio.triangles)
      }
      studio.focus(false);
      for(let i=0;i<D.heroes.length;i++){
       draft={hero:i,slots:D.slot.map((s,j)=>piece(D.list[j][(i+j)%D.list[j].length],i%6,11,42,i%9))};
       await draw();
      }
      draft=copy(current);render();
      return {models:drawn.size,heroes:heroes.size,frames,peak,low}
    }""")
    assert model_stats['models']==320 and model_stats['heroes']==60 and model_stats['low']>30000
    print('PASS full native fitting library',model_stats)
    for plan in ('guard','caster','rifle','surf','rescue','blank','starter'):
        select('examples',plan)
        assert js('decode(encode(draft))!==null')
        if plan not in ('blank','starter'):
            assert js('benefits(draft.slots).bonus.filter(x=>x===2).length>=2')
        if plan in ('surf','rescue'):
            assert js('draft.slots.filter(Boolean).every(p=>p.id>=256)&&find(319)>=0')
            assert js('cape(draft.slots[12].id)')==(8 if plan=='surf' else 11)
            assert js("""()=>{
              const copyBag=copy(draft);
              copyBag.hero=59;
              copyBag.mantle=5;
              copyBag.move=4;
              const copyCode=encode(copyBag);
              if(!decode(copyCode)||encode(decode(copyCode))!==copyCode)return false;
              copyBag.slots[14]=piece(119,5,11,15,8);
              if(!decode(encode(copyBag)))return false;
              copyBag.slots[14]=piece(319);
              return decode(encode(copyBag))===null;
            }""")
            if plan=='rescue':
                select('hero',59)
                select('where',23)
                select('item',319)
                assert js('find(319)===23&&which().tree===11&&!draft.slots[20]')
                shot('Squall',1390,980,'.studio')
                select('where',12)
                click('match18')
                assert js('which().id===306&&cape(which().id)===10')
                shot('Foamlark',1390,980,'.scene')
    click('match6')
    assert js('which().id%8===6')
    click('discard')
    print('PASS seven presets, third-page capes, 40th ring, AP1/AP2 and set matching')
    # Analog and digital hot-plug edges are sampled in a deterministic
    # controller shim. Held buttons must not alter the kit on connect.
    page.evaluate("scrollTo(0,0);document.activeElement.blur()")
    page.keyboard.press('1')
    assert js('track===0')
    page.keyboard.press('s')
    page.keyboard.press('d')
    page.keyboard.press('r')
    assert js('locationIndex===1&&which().tier===1')
    page.keyboard.press('Escape')
    assert not js('dirty()')
    page.keyboard.press('?')
    assert q('#manual').is_visible()
    page.keyboard.press('Escape')
    assert js('document.hasFocus()')
    js('pad.buttons[15].pressed=true;connected=true')
    page.wait_for_function("$('device').textContent.includes('connected')")
    settle()
    assert js('!dirty()')
    js('pad.buttons[15].pressed=false')
    settle()
    def press(button):
        js('index=>{pad.buttons[index].pressed=true}',button)
        settle()
        js('index=>{pad.buttons[index].pressed=false}',button)
        settle()
    press(15)
    assert js('which().id===12')
    press(5)
    press(8)
    assert js('comparing')
    press(7)
    assert not js('comparing')
    assert js('which().paint===1&&which().level===1')
    js('pad.axes[1]=1')
    settle()
    js('pad.axes[1]=0;pad.axes[0]=1')
    settle()
    js('pad.axes[0]=0')
    settle()
    assert js('track===1&&which().tree===4'),js('[track,which()]')
    press(0)
    assert js('!dirty()')
    press(2)
    assert js('!which()')
    press(1)
    assert js('which().tree===4')
    press(3)
    assert js('studio.detail')
    press(9)
    assert q('#manual').is_visible()
    press(1)
    assert not q('#manual').is_visible()
    js('connected=false')
    page.wait_for_function("$('device').textContent.includes('Keyboard')")
    js('connected=true;pad.buttons[2].pressed=true')
    settle()
    assert js('which().tree===4')
    print('PASS keyboard, controller, analog ranks and held reconnect')
    js('pad.buttons[2].pressed=false')
    settle()
    before=js('encode(current)')
    assert before.startswith('AP1-')
    press(9);press(0)
    assert js("mantleOpen&&!dirty()&&!studio.detail&&!$('manual').open")
    assert q('#mantlePanel').is_visible() and not q('#fit').is_visible()
    press(13);press(15);press(15)
    assert js("draft.mantle===1&&draft.move===2&&$('trigger').textContent==='Cast spell → Dash'")
    assert js("draft.slots.every((p,i)=>packed(p)===packed(current.slots[i]))&&studio.hinges.length===4")
    press(8)
    assert js('comparing&&studio.shells.length===0&&draft.move===2')
    press(8);press(2)
    assert js('draft.move===1&&draft.mantle===1&&studio.shells.length===24')
    press(5)
    assert js('studio.detail&&locationIndex===5')
    press(11)
    assert js('studio.open&&studio.hinges.length===3&&mantleOpen')
    press(11);press(3)
    assert js('!studio.open&&!studio.detail&&mantleOpen')
    press(1)
    assert js('!mantleOpen&&dirty()&&draft.mantle===1') and js('encode(current)')==before
    page.keyboard.press('v')
    page.keyboard.press('s')
    page.keyboard.press('m')
    page.keyboard.press('d')
    assert js('mantleOpen&&draft.mantle===2&&draft.move===3')
    for key in ('u','r','l',']','Control+v'):
        page.keyboard.press(key)
    assert js("draft.slots.every((p,i)=>packed(p)===packed(current.slots[i]))&&mantleOpen")
    page.keyboard.press('Escape')
    assert js('!mantleOpen&&dirty()')
    click('mantles')
    press(0)
    plan=js('encode(current)')
    assert plan.startswith('AP2-') and plan.endswith('-2-3')
    click('share')
    assert q('#code').input_value()==plan
    q('#code').fill(plan[:-3]+'6-1');click('load')
    assert q('#codes').is_visible() and js('encode(current)')==plan
    q('#code').fill(before);click('load')
    assert js('draft.mantle===0&&draft.move===0&&dirty()')
    click('discard');click('undo')
    assert js('encode(current)')==before
    click('share');q('#code').fill(plan);click('load')
    assert js('mantleOpen&&draft.move===3&&draft.mantle===2')
    print('PASS independent look, move, compare, controller guide, AP1 and AP2 import, apply and undo')
    result=js("""async()=>{
      const original=encode(current), extended=original.replace('AP1','AP2');
      const previous=copy(draft),seen=new Set(), stats=JSON.stringify(benefits(draft.slots));
      if(D.mantles.length!==6||D.meshes.length!==538)throw Error('catalog count');
      const invalid=['0-0','6-1','1-6','0-01','5-0-0','5','-1-0'];
      if(invalid.some(q=>decode(extended+'-'+q)))throw Error('Invalid AP2 read');
      let combos=0;
      for(let i=0;i<6;i++){
       for(let n=0;n<6;n++){
        const bag={...current,mantle:i,move:n},code=encode(bag);
        if(code!==(i||n?extended+'-'+i+'-'+n:original))throw Error('AP2 encoding');
        const back=decode(code);
        if(!back||back.mantle!==i||back.move!==n||encode(back)!==code)throw Error('AP2 decoding');
        combos++;
       }
       draft.mantle=i;draft.move=i;render();
       await new Promise(r=>requestAnimationFrame(r));
       if(!i)continue;
       for(const id of studio.shells)seen.add(id);
       if(studio.shells.length!==24||studio.hinges.length!==4||!studio.limbs.includes(15))throw Error('Socket');
       if(!studio.hinges.flat().every(Number.isFinite))throw Error('Motion');
       if(stats!==JSON.stringify(benefits(draft.slots)))throw Error('Static gear change');
       if($('effect').textContent!==D.mantles[i].reward||$('stronger').textContent!==D.mantles[i].stronger)throw Error('Benefits');
       if(!$('rankOne').classList.contains('live'))throw Error('Starter rank');
      }
      draft=previous;render();
      const bag=sample('blank');
      for(let i=14;i<24;i++)bag.slots[i]=piece(112+i-14,5,11);
      const statuses=[mantlePower(bag.slots).rank];
      for(let i=0;i<6;i++){
       bag.slots[i]=piece(i*8,0,3);
       statuses.push(mantlePower(bag.slots).rank);
      }
      bag.slots[0].level=2;statuses.push(mantlePower(bag.slots).rank);
      return {combos,models:seen.size,statuses}
    }""")
    assert result==dict(combos=36,models=85,statuses=[0,0,0,1,1,1,2,1]),result
    print('PASS mantle recipes, 85 source meshes, body-slot thresholds, no phantom bonus',result)
    click('gearBack');click('help');page.keyboard.press('v')
    assert js("mantleOpen&&!$('manual').open")
    select('examples','blank');click('look1');click('matchMove')
    settle()
    assert js("studio.shells.length===0&&$('rank').textContent==='Inactive'")
    press(7)
    assert js("benefits(draft.slots).worn===14&&$('rank').textContent==='Rank I'")
    js('connected=false')
    settle()
    select('examples','caster');click('look5');select('technique',4)
    assert js("$('rank').textContent==='Rank II'&&$('rankTwo').classList.contains('live')")
    click('gearBack');click('color6');click('mantles')
    assert js('which().paint===6&&draft.mantle===5&&draft.move===4')
    select('examples','starter');click('look2');select('technique',5)
    shot('MantleFitting',1440,990,'.studio')
    shot('MantleTablet',850,1024,'.studio')
    shot('MantleMobile',365,780,'.studio')
    shot('MantleNarrow',320,695,'.studio')
    assert js("[...$('looks').children].every(b=>b.clientWidth>=b.scrollWidth-1)&&$('mantlePanel').clientWidth>=$('mantlePanel').scrollWidth-1")
    if not js('studio.moving'):
        click('motion')
    previous_hinges=js('JSON.stringify(studio.hinges)')
    page.wait_for_function('start=>JSON.stringify(studio.hinges)!==start',arg=previous_hinges)
    page.emulate_media(reduced_motion='reduce')
    settle()
    assert js('!studio.moving&&$("motion").disabled')
    frozen=js('JSON.stringify(studio.hinges)')
    js('studio.wake()');settle()
    assert frozen==js('JSON.stringify(studio.hinges)')
    print('PASS full and empty looks, body fill, rank II, dyes, moving ornaments, reduced motion and responsive layout')
    assert not issues,issues
    page.close()
    page=create(cpu=True)
    q=page.locator
    js=page.evaluate
    assert js("!studio.accelerated&&!studio.moving&&$('stage').dataset.renderer==='canvas'")
    shot('Software',1280,780,'.scene')
    opaque=js("""()=>{
     const c=$('stage'),rgba=c.getContext('2d').getImageData(0,0,c.width,c.height).data;
     let count=0;
     for(let i=3;i<rgba.length;i+=4)if(rgba[i]>128)count++;
     return count/(c.width*c.height);
    }""")
    assert .035<opaque<.65,opaque
    click('bands')
    select('item',127)
    click('detail')
    settle()
    assert js('studio.limbs.includes(14)')
    click('motion')
    page.wait_for_function('studio.clock>0')
    click('motion')
    assert not issues,issues
    print('PASS reduced motion and CPU depth renderer',round(opaque,3))
    browser.close()
    print('PASS offline Armorer')

