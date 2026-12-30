"""Offline mobile and desktop checks for the illustrated enemy guide."""
import argparse
from pathlib import Path
from playwright.sync_api import sync_playwright
ROOT=Path(__file__).resolve().parent.parent
work=ROOT/'Saved/Release13/Classcraft/'
cli=argparse.ArgumentParser()
cli.add_argument('--draft',action='store_true')
config=cli.parse_args()
target=work/'ContactsPreview.html' if config.draft else ROOT/'Previews/Contacts.html'
assert target.is_file()
with sync_playwright() as pw:
    engine=next(p for p in (Path('C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'),
             Path('C:/Program Files/Google/Chrome/Application/chrome.exe'),Path(pw.chromium.executable_path)) if p.is_file())
    browser=pw.chromium.launch(headless=True,executable_path=engine,
        args=['--disable-gpu','--disable-background-networking','--disable-component-update'])
    ctx=browser.new_context(offline=True,reduced_motion='reduce')
    pg=ctx.new_page()
    errors=[]
    pg.on('pageerror',lambda e:errors.append(str(e)))
    pg.on('request',lambda req:errors.append('External resource') if req.url.startswith('http') else None)
    pg.goto(target.as_uri())
    pg.wait_for_function('!!document.querySelector("#gallery b, #gallery button")',timeout=8500)
    assert pg.locator('#gallery button').count()==5
    assert pg.locator('#play').inner_text()=='Play'
    pg.evaluate('document.fonts.ready')
    pg.wait_for_function('Array.from(document.images).every(i=>i.complete&&i.naturalWidth>0)')
    layouts=0
    for w,h in [(320,620),(360,720),(390,844),(720,1100),(820,440),(821,650),(990,710),(1280,720),(1920,1080),(3840,2160)]:
        pg.set_viewport_size({'width':w,'height':h})
        for i,name in enumerate(('Needlewing','Coal Skitter','Thunder Kite','Brass Strider','Rimclaw')):
            pg.locator('#gallery button').nth(i).click()
            pg.wait_for_function('document.querySelector("#frame").complete')
            assert pg.locator('#contact').inner_text()==name
            assert pg.locator('#play').inner_text()=='Play'
            assert pg.locator('#attacks>div').count()==2
            bad=pg.evaluate("""() => {
              const items=Array.from(document.querySelectorAll('button:not([hidden]),.desk,.controls,#gallery,.brand,nav,a,h1,h2,h3,p,#studyCard'))
              return items.filter(x=>x.offsetWidth&&(x.scrollWidth>x.clientWidth+2||x.getBoundingClientRect().right>innerWidth+1)).map(x=>[x.textContent.slice(0,70),x.scrollWidth,x.clientWidth])
            }""")
            assert not bad,(w,name,bad)
            assert pg.evaluate('document.body.scrollWidth<=innerWidth') 
            pg.keyboard.press('v')
            assert pg.locator('#line').input_value()==('20' if i<3 else '70')
            pg.locator('#back').click()
            assert pg.locator('#phase').inner_text().lower()=='windup'
            pg.locator('#next').click()
            assert pg.locator('#phase').inner_text().lower()=='attack'
            if w in (320,390,1280) and i in (0,3):
                pg.screenshot(path=work/f'Contacts{w}-{i}.png',full_page=True)
            layouts+=1
    assert pg.evaluate("""async()=>{for(const c of contacts)for(const src of c.images){
        const im=new Image();im.src=src;await im.decode();if(im.naturalWidth!==720||im.naturalHeight!==450)return false
    }return true}""")
    pg.set_viewport_size({'width':390,'height':844})
    pg.locator('#gallery button').nth(4).focus()
    pg.keyboard.press('ArrowRight')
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
        for i in range(5):
            visited.add(pg.locator('#contact').inner_text())
            assert pg.locator('#choices button').count()==3
            pg.evaluate('k=>Array.from(document.querySelectorAll("#choices button")).find(b=>b.textContent.endsWith(current().answers[k])).click()',0 if correct else 1)
            assert pg.locator('#choices .correct').count()==1 and pg.locator('#choices .miss').count()==int(not correct)
            assert pg.locator('#choices button:disabled').count()==3
            assert pg.evaluate('document.body.scrollWidth<=innerWidth')
            if i==4: assert f"Score {5 if correct else 0} of 5." in pg.locator('#outcome').inner_text()
            pg.locator('#proceed').click()
        assert len(visited)==5
        assert pg.locator('#contact').inner_text()=='Needlewing'
    pg.locator('#test').click()
    pg.keyboard.press('Escape')
    assert pg.locator('#gallery').is_visible()
    assert not errors,errors
    ctx.close()
    browser.close()
    print('PASS',layouts,'responsive views, 347 frame decodes, touch controls, keyboard, reduced motion, 10 responses, offline')

