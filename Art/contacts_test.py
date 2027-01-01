"""Offline mobile and desktop checks for the illustrated enemy guide."""
import argparse
import os
import tempfile
from pathlib import Path
from playwright.sync_api import sync_playwright
ROOT=Path(__file__).resolve().parent.parent
work=ROOT/'Saved'/'Release14'/'Contacts'
work.mkdir(parents=True,exist_ok=True)
cli=argparse.ArgumentParser()
cli.add_argument('--draft',action='store_true')
config=cli.parse_args()
target=work/'ContactsPreview.html' if config.draft else ROOT/'Previews/Contacts.html'
assert target.is_file()
with tempfile.TemporaryDirectory(dir=work) as scratch:
    os.environ['TEMP']=os.environ['TMP']=os.environ['TMPDIR']=str(Path(scratch).resolve())
    with sync_playwright() as pw:
        engine=next(p for p in (Path(os.environ.get('BROWSER_BIN','')),Path('C:/Program Files/Google/Chrome/Application/chrome.exe'),
             Path('C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'),Path(pw.chromium.executable_path)) if p.is_file())
        browser=pw.chromium.launch(headless=True,executable_path=engine,
            args=['--disable-gpu','--disable-background-networking','--disable-component-update',
                  '--disable-accelerated-2d-canvas','--disable-gpu-compositing','--disable-3d-apis'])
        ctx=browser.new_context(offline=True,reduced_motion='reduce',has_touch=True)
        pg=ctx.new_page()
        errors=[]
        pg.on('pageerror',lambda e:errors.append(str(e)))
        pg.on('request',lambda req:errors.append('External resource') if req.url.startswith('http') else None)
        pg.goto(target.as_uri())
        pg.wait_for_function('!!document.querySelector("#gallery b, #gallery button")',timeout=20000)
        roster=('Needlewing','Coal Skitter','Thunder Kite','Brass Strider','Rimclaw','Slipfin','Embermoth','Rimehorn','Forkfin',
                'Vanguard','Lancer','Bulwark','Wisp','Hornet','Wasp')
        n=pg.locator('#gallery button').count()
        assert n==len(roster) or config.draft and 5<=n<=len(roster)
        frames=347+88*(n-5)
        assert pg.evaluate('contacts.reduce((num,entry)=>num+entry.images.length,0)')==frames
        assert pg.locator('#play').inner_text()=='Play'
        pg.evaluate('document.fonts.ready')
        pg.wait_for_function('Array.from(document.images).every(i=>i.complete&&i.naturalWidth>0)')
        layouts=signals=drills=0
        for w,h in [(320,620),(360,720),(390,844),(720,1100),(820,440),(821,650),(990,710),(1280,720),(1920,1080),(3840,2160)]:
            pg.set_viewport_size({'width':w,'height':h})
            for i,name in enumerate(roster[:n]):
                if i in (0,5,9):pg.locator('#shelves button').nth((0,5,9).index(i)).click()
                entry=pg.locator('#gallery button').nth(i)
                if w<430:entry.tap()
                else:entry.click()
                pg.wait_for_function('document.querySelector("#frame").complete')
                assert pg.locator('#contact').inner_text()==name
                assert pg.locator('#play').inner_text()=='Play'
                assert pg.locator('#attacks>div').count()==(1 if i>=9 else 2)
                bad=pg.evaluate("""() => {
                  const items=Array.from(document.querySelectorAll('button:not([hidden]),.desk,.controls,#gallery,.brand,nav,a,h1,h2,h3,p,#studyCard'))
                  return items.filter(x=>x.offsetWidth&&(x.scrollWidth>x.clientWidth+2||x.getBoundingClientRect().right>innerWidth+1)).map(x=>[x.textContent.slice(0,70),x.scrollWidth,x.clientWidth])
                }""")
                assert not bad,(w,name,bad)
                assert pg.evaluate('document.body.scrollWidth<=innerWidth') 
                wraps=pg.evaluate("""()=>{
                  const word=new Range(), broken=[]
                  for(const e of document.querySelectorAll('#gallery button:not([hidden]) span')){
                    const label=e.textContent, node=e.firstChild
                    for(const m of label.matchAll(/[^ ]+/g)){
                      word.setStart(node,m.index)
                      word.setEnd(node,m.index+m[0].length)
                      if(word.getClientRects().length>1||e.scrollWidth>e.clientWidth+1)broken.push(m[0])
                    }
                  }
                  return broken
                }""")
                assert not wraps,(w,name,wraps)
                pg.keyboard.press('v')
                assert int(pg.locator('#line').input_value())==pg.evaluate('current().attack')
                assert pg.evaluate('location.hash==="#"+current().key.toLowerCase()')
                if i>=9:assert 'Keep moving' in pg.locator('#critical').inner_text()
                pg.locator('#back').click()
                assert pg.locator('#phase').inner_text().lower()=='windup'
                pg.locator('#next').click()
                assert pg.locator('#phase').inner_text().lower()=='attack'
                if w in (320,390,1280) and i in (0,3,5,8,9,13,14):
                    pg.screenshot(path=work/f'Contacts{w}-{i}.png',full_page=True)
                layouts+=1
                if w==390:
                    pg.keyboard.press('g')
                    shape=[1,2,3,3,2,1,3,2,3,0,1,3,1,3,1][i]
                    assert pg.evaluate('lab.shape')==shape
                    assert pg.evaluate('lab.ms===Number(current().duration[0])*1000')
                    assert name in pg.locator('#sample').inner_text()
                    if i in (7,8):
                        pg.locator('#marks button').nth(3 if i==7 else 1).tap()
                        assert pg.evaluate('lab.ms===Number(current().duration[1])*1000')
                        assert pg.evaluate('sample.textContent.includes(current().forms[1])')
                    pg.keyboard.press('g')
                    assert pg.evaluate('!trainer.open&&!lab.running&&!playing&&position===current().attack')
            initial=pg.evaluate('[selected,position]')
            if w<430:pg.locator('#readSignals').tap()
            else:pg.locator('#readSignals').click()
            assert pg.evaluate('trainer.open&&!playing&&!lab.running&&lab.percent===0')
            for k in range(6):
                b=pg.locator('#marks button').nth(k)
                if w<430:b.tap()
                else:b.click()
                assert pg.evaluate('lab.shape')==k
                assert b.get_attribute('aria-pressed')=='true'
                if k==4:assert pg.evaluate('lab.ms===720&&sample.textContent.startsWith("Mender")')
                if k==5:assert pg.evaluate('lab.ms===800')
                check=pg.evaluate("""()=>{
                  const output=[]
                  for(const value of [0,41,42,75,76,100]){
                    markPosition.value=value
                    markPosition.dispatchEvent(new Event('input'))
                    const pieces=[...bigMark.querySelectorAll('polygon')].map(p=>[p.getAttribute('fill'),...p.getAttribute('points').split(' ').map(Number)])
                    const expected=warningArt.models[lab.shape][lab.stage].slice().sort((a,b)=>a[1]-b[1]).map(([color,,...coords])=>[color,...coords])
                    if(JSON.stringify(pieces)!==JSON.stringify(expected))return 'wrong artwork'
                    output.push(lab.stage)
                  }
                  return output
                }""")
                assert check==[0,0,1,1,2,2],(w,k,check)
                assert pg.locator('#markBeat').inner_text()=='3 bars'
                bad=pg.evaluate("""()=>{
                  return [trainer,...trainer.querySelectorAll('button,p,div,h3,input,span')].filter(x=>
                    x.offsetWidth&&(x.scrollWidth>x.clientWidth+1||x.getBoundingClientRect().right>innerWidth+1||
                    x.getBoundingClientRect().left<0)).map(x=>[x.id||x.textContent.slice(0,40),x.scrollWidth,x.clientWidth])
                }""")
                assert not bad,(w,k,bad)
                if w in (320,820,1280) and k in (2,5):
                    pg.screenshot(path=work/f'Signals{w}-{k}.png')
                signals+=1
            pg.keyboard.press('ArrowRight')
            assert pg.evaluate('lab.shape===0&&lab.stage===0')
            pg.keyboard.press('ArrowDown')
            assert pg.evaluate('lab.stage===1&&!lab.running')
            pg.keyboard.press('ArrowLeft')
            assert pg.evaluate('lab.shape===5&&lab.stage===0')
            pg.locator('#markPosition').focus()
            pg.keyboard.press('ArrowRight')
            assert pg.evaluate('lab.percent===1&&lab.shape===5')
            pg.keyboard.press('Escape')
            assert pg.evaluate('!trainer.open&&!lab.running&&!playing')
            assert pg.evaluate('[selected,position]')==initial
            if w<430:pg.locator('#openDrills').tap()
            else:pg.locator('#openDrills').click()
            for k in range(2):
                pg.keyboard.press(str(k+1))
                assert pg.evaluate("k=>drills.open&&!playing&&!drill.go&&drill.kind===k&&targetMode()===k&&drill.slow",k)
                assert pg.evaluate("drillRun.textContent==='Start'&&drillCrit.disabled")
                bad=pg.evaluate("""()=>{
                   const box=plan.getBoundingClientRect()
                   if(box.width<198||Math.abs(box.width-box.height)>1)return ['canvas',box.width,box.height]
                   const nodes=[drills,...drills.querySelectorAll('button,p,div,h2,span,canvas')]
                   return nodes.filter(x=>x.offsetWidth&&(x.scrollWidth>x.clientWidth+1||
                     x.getBoundingClientRect().right>innerWidth+1||x.getBoundingClientRect().left<0))
                     .map(x=>[x.id||x.className,x.scrollWidth,x.clientWidth])
                }""")
                assert not bad,(w,k,bad)
                if w in (320,390,820,1280):
                    pg.screenshot(path=work/f'Drill{w}-{k}.png')
                drills+=1
            pg.keyboard.press('Escape')
            assert pg.evaluate("!drills.open&&!playing&&location.hash==='#'+current().key.toLowerCase()")
            assert pg.evaluate('[selected,position]')==initial
        # Separate speed-of-simulation checks from live input. Exact clock
        # boundaries stay deterministic on a heavily loaded machine. The
        # preceding viewport tests and live cases below use the real canvas.
        pg.keyboard.press('c')
        responses=pg.evaluate("""()=>{
          const saved=drawDrill
          let runs=0
          drawDrill=()=>{}
          try{
            for(const hz of [12,15,24,30,60,90,120,144,240])for(const side of [1,-1]){
              const step=seconds=>{while(drill.go&&seconds>1e-8){
                const dt=Math.min(seconds,1/hz)
                advanceDrill(dt)
                seconds-=dt
              }}
              const close=(a,b)=>Math.abs(a-b)<1/239
              const check=(label,ok)=>{if(!ok)throw Error(JSON.stringify([hz,side,label,drill,drillResult.textContent]))}
              const start=k=>{clearDrill(k,side);playDrill(true)}
              const end=(phrase,success,at)=>{
                step(4)
                check(phrase,drill.end===(success?'ok':'hit')&&!drill.go&&drillResult.textContent.includes(phrase)
                  &&drillCrit.disabled&&drillRun.textContent==='Try again'&&(at===undefined||close(drill.t,at)))
                runs++
              }
              start(0);drill.dest=drill.pad
              end('Pad claimed',true,(Math.hypot(272,380)-162)/660)
              check('canceled markers',!drill.hazards.length&&!drill.shifted)
              start(0);drill.keys.add('ArrowUp');drill.keys.add(side===1?'ArrowRight':'ArrowLeft')
              end('Pad claimed',true)
              start(0);drill.dest=drill.exit
              end('dodged both',true,1.72+2000/1040)
              check('free landing',drill.shifted)
              start(0);drill.dest=[100*side,-380]
              step(1.72)
              check('close but outside stripes',!drill.shifted&&drill.live&&drill.hazards.length===2)
              end('dodged both',true,1.72+2000/1040)
              start(0);step(1.719);criticalHit();end('Core hit',true,1.719)
              start(0);step(1.72);criticalHit();end('bolt caught',false,1.72+1095/1040)
              start(0);drill.dest=[side*450,0]
              end('flank blast',false,2.70)
              start(0);step(1.72);drill.dest=drill.pad
              end('dodged both',true)
              start(1);end('center burst',false,2.23)
              start(1);drill.dest=drill.exit;end('Line cleared',true,2.65)
              start(1);drill.dest=[0,-506];end('outer ring',false,2.44)
              start(1);drill.dest=[0,506];end('outer ring',false,2.65)
              start(1);step(1.319);criticalHit();check('one fuse',drill.cut&&drill.hazards.length===1)
              end('center burst',false,2.23)
              start(1);drill.dest=[0,-506];step(1.319);criticalHit();end('Fuses cut',true,2.23)
              start(1);drill.dest=[0,506];step(1.32);criticalHit();check('three fuses',!drill.cut&&drill.hazards.length===3)
              end('outer ring',false,2.65)
            }
            return runs
          }finally{drawDrill=saved;clearDrill(0)}
        }""")
        assert responses==270
        assert pg.evaluate('drills.open&&!playing&&drill.slow&&!drill.go')
        pg.set_viewport_size({'width':390,'height':844})
        bounds=pg.locator('#plan').bounding_box()
        pg.touchscreen.tap(bounds['x']+bounds['width']*1372/2200,bounds['y']+bounds['height']*970/2200)
        pg.wait_for_function("drill.end==='ok'",timeout=6000)
        assert pg.evaluate("drillResult.textContent.startsWith('Pad claimed')&&drill.side===1")
        pg.keyboard.press('Space')
        assert pg.evaluate('drill.side===-1&&drill.go')
        pg.keyboard.press('x')
        assert pg.evaluate("drill.end==='ok'&&drillResult.textContent.startsWith('Core hit')")
        pg.keyboard.press('2')
        pg.keyboard.press('q')
        assert pg.evaluate('!drill.slow&&!drill.go&&drill.kind===1')
        pg.keyboard.down('ArrowRight')
        pg.wait_for_function('drill.x>=290',timeout=4000)
        pg.keyboard.up('ArrowRight')
        pg.keyboard.press('Space')
        assert pg.evaluate("!drill.go&&drillPhase.textContent==='Paused'&&drill.keys.size===0")
        pg.keyboard.press('Space')
        pg.keyboard.press('x')
        assert pg.evaluate('drill.go&&drill.cut&&drillCrit.disabled&&drill.hazards.length===1')
        pg.wait_for_function("drill.end==='ok'",timeout=6000)
        pg.keyboard.press('r')
        assert pg.evaluate('!drill.go&&drill.kind===1&&drill.t===0')
        pg.keyboard.press('c')
        assert pg.evaluate('!drills.open&&!playing')
        for route in ('sapper','specter'):
            pg.evaluate("route=>location.hash='#'+route",route)
            pg.wait_for_function('drills.open&&targetMode()===drill.kind&&!drill.go')
            assert pg.evaluate("route=>drill.kind===(route==='sapper'?1:0)",route)
        pg.evaluate("location.hash='#skitter'")
        pg.wait_for_function("!drills.open&&current().key==='Skitter'")
        pg.evaluate("location.hash='#'+contacts[0].key.toLowerCase()")
        pg.wait_for_function('selected===0&&!playing')
        assert pg.evaluate("""async()=>{for(const c of contacts)for(const src of c.images){
            const im=new Image();im.src=src;await im.decode();if(im.naturalWidth!==c.width||im.naturalHeight!==c.height)return false
        }return true}""")
        pg.set_viewport_size({'width':390,'height':844})
        pg.locator('#gallery button').nth(n-1).focus()
        pg.keyboard.press('ArrowRight')
        assert pg.locator('#contact').inner_text()=='Needlewing'
        if n>5:
            pg.keyboard.press('PageDown')
            assert pg.locator('#contact').inner_text()=='Slipfin'
            pg.keyboard.press('PageUp')
            assert pg.locator('#contact').inner_text()=='Needlewing'
        pg.locator('#slow').click()
        assert pg.locator('#slow').get_attribute('aria-pressed')=='true'
        pg.locator('#play').click()
        pg.wait_for_function("document.querySelector('#line').value!='14'",timeout=2000)
        pg.locator('#scene').click()
        assert pg.locator('#play').inner_text()=='Play'
        for correct in (False,True):
            pg.locator('#test').click()
            visited=set()
            for i in range(n):
                visited.add(pg.locator('#contact').inner_text())
                assert pg.locator('#choices button').count()==3
                pg.evaluate('k=>Array.from(document.querySelectorAll("#choices button")).find(b=>b.textContent.endsWith(current().answers[k])).click()',0 if correct else 1)
                assert pg.locator('#choices .correct').count()==1 and pg.locator('#choices .miss').count()==int(not correct)
                assert pg.locator('#choices button:disabled').count()==3
                assert pg.evaluate('document.body.scrollWidth<=innerWidth')
                if i==n-1: assert f"Score {n if correct else 0} of {n}." in pg.locator('#outcome').inner_text()
                pg.locator('#proceed').click()
            assert len(visited)==n
            assert pg.locator('#contact').inner_text()=='Needlewing'
        pg.locator('#test').click()
        assert pg.locator('#readSignals').is_disabled()
        assert pg.locator('#openDrills').is_disabled()
        pg.keyboard.press('c')
        assert pg.evaluate('!drills.open&&!!quiz')
        pg.keyboard.press('g')
        assert pg.evaluate('!trainer.open&&!!quiz')
        pg.keyboard.press('Escape')
        assert pg.locator('#gallery').is_visible()
        pg.keyboard.press('g')
        pg.keyboard.press('ArrowLeft')
        pg.locator('#runMark').click()
        pg.wait_for_function('lab.running&&lab.percent>0')
        pg.wait_for_function('!lab.running&&lab.percent===100',timeout=4000)
        assert pg.evaluate('lab.stage===2&&!playing&&lab.shape===0&&position===current().poster')
        pg.locator('#runMark').click()
        assert pg.evaluate('lab.running&&lab.percent<100')
        pg.locator('#leaveSignals').click()
        assert pg.evaluate('!trainer.open&&!playing&&!lab.running')
        pg.evaluate("""()=>{
          window.pad={index:0,id:'Probe',connected:true,mapping:'standard',buttons:Array.from({length:17},(_,i)=>({pressed:i===13}))}
          Object.defineProperty(navigator,'getGamepads',{value:()=>[pad],configurable:true})
          controller()
        }""")
        assert pg.locator('#contact').inner_text()=='Needlewing'
        pg.evaluate('pad.buttons[13].pressed=false;controller()')
        def tap(k):
            pg.evaluate('k=>{pad.buttons[k].pressed=true;controller();controller();pad.buttons[k].pressed=false;controller()}',k)
        tap(13)
        assert pg.locator('#contact').inner_text()=='Coal Skitter'
        tap(2)
        assert pg.locator('#line').input_value()=='20'
        tap(14)
        assert pg.locator('#line').input_value()=='19'
        tap(8)
        assert pg.evaluate('trainer.open&&lab.shape===2&&!lab.running&&!playing')
        assert 'LB / RB' in pg.locator('#markHelp').inner_text()
        tap(15)
        tap(13)
        tap(5)
        assert pg.evaluate('lab.shape===3&&lab.percent===65')
        tap(4)
        tap(14)
        tap(0)
        assert pg.evaluate('lab.running&&!playing&&lab.shape===2')
        tap(0)
        assert pg.evaluate('!lab.running&&!playing')
        pg.evaluate('pad.connected=false;controller();pad.connected=true;pad.buttons[8].pressed=true;controller()')
        assert pg.evaluate('trainer.open')
        pg.evaluate('pad.buttons[8].pressed=false;controller()')
        tap(1)
        assert pg.evaluate('!trainer.open&&!playing&&selected===1&&position===19')
        tap(9)
        assert pg.evaluate('drills.open&&!playing&&!drill.go&&drill.kind===0')
        assert 'Left stick' in pg.locator('#drillHelp').inner_text()
        tap(3)
        assert pg.evaluate('drill.slow')
        tap(0)
        pg.evaluate('pad.axes=[0.8,-1];controller()')
        pg.wait_for_function("drill.end==='ok'",timeout=6000)
        assert pg.evaluate("drillResult.textContent.startsWith('Pad claimed')")
        pg.evaluate('pad.axes=[0,0];controller()')
        tap(5);tap(0);tap(2)
        assert pg.evaluate('drill.go&&drill.kind===1&&drill.cut&&drill.hazards.length===1')
        pg.evaluate('pad.buttons[15].pressed=true;controller()')
        pg.wait_for_function('drill.x>12')
        pg.evaluate('pad.connected=false;controller();pad.connected=true;pad.buttons[0].pressed=true;controller()')
        assert pg.evaluate('drills.open&&!drill.go&&drill.stick.every(v=>v===0)')
        pg.evaluate('pad.buttons[0].pressed=pad.buttons[15].pressed=false;controller()')
        tap(4);tap(1)
        assert pg.evaluate('!drills.open&&!playing&&selected===1&&position===19')
        tap(8)
        tap(8)
        assert pg.evaluate('!trainer.open')
        if n>=9:
            tap(5)
            assert pg.locator('#contact').inner_text()=='Slipfin'
        pg.evaluate('pad.connected=false;controller();pad.connected=true;pad.buttons[13].pressed=true;controller()')
        assert pg.locator('#contact').inner_text()==('Slipfin' if n>=9 else 'Coal Skitter')
        pg.evaluate('pad.buttons[13].pressed=false;controller()')
        tap(3);tap(13);tap(0)
        assert pg.locator('#proceed').is_visible()
        tap(1)
        assert pg.locator('#gallery').is_visible()
        pg.evaluate('pad.connected=false;controller()')
        assert not pg.locator('#gamepad').is_visible()
        pg.evaluate("location.hash='#skitter'")
        pg.wait_for_function("current().key==='Skitter'")
        pg.emulate_media(reduced_motion='no-preference')
        pg.locator('#play').click()
        assert pg.evaluate('playing')
        pg.keyboard.press('c')
        assert pg.evaluate('drills.open&&!playing&&drill.owner')
        pg.keyboard.press('Escape')
        assert pg.evaluate('playing&&!drills.open')
        pg.keyboard.press('c')
        pg.keyboard.press('q')
        pg.keyboard.press('Space')
        assert pg.evaluate('drill.go&&!drill.slow&&!playing')
        pg.emulate_media(reduced_motion='reduce')
        pg.wait_for_function('drill.slow&&!drill.go&&!drill.owner')
        pg.keyboard.press('Escape')
        assert pg.evaluate('!playing&&!drills.open')
        pg.emulate_media(reduced_motion='no-preference')
        pg.locator('#play').click()
        assert pg.evaluate('playing')
        pg.keyboard.press('g')
        assert pg.evaluate('!playing&&lab.resume')
        pg.keyboard.press('g')
        assert pg.evaluate('playing')
        pg.keyboard.press('g')
        pg.locator('#runMark').click()
        pg.emulate_media(reduced_motion='reduce')
        pg.wait_for_function('!lab.running&&!lab.resume')
        pg.keyboard.press('Escape')
        assert pg.evaluate('!playing')
        for index,hash_name in enumerate(('specter','sapper')):
            # Navigate from another document to test fresh handbook links.
            pg.goto('about:blank')
            pg.goto(target.as_uri()+'#'+hash_name)
            pg.wait_for_function("drills.open&&drill.slow&&!drill.go&&!playing")
            assert pg.evaluate("[drill.kind,targetMode()]") == [index,index]
            pg.keyboard.press('Enter')
            pg.wait_for_function("drill.go")
            pg.keyboard.press('Escape')
            assert pg.evaluate('!drills.open&&!drill.go&&!playing')
        assert not errors,errors
        ctx.close()
        browser.close()
        print('PASS',layouts,'responsive views,',frames,'frame decodes,',signals,'warning views,',signals*6,
              'warning boundaries,',drills,'drill views,',responses,'timed counters, touch, keyboard, gamepad reconnect, reduced motion,',2*n,'quiz responses, offline')
    
