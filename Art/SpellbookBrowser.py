"""Check the portable planner in a headless browser with network access disabled."""
from pathlib import Path
import argparse,os
from playwright.sync_api import sync_playwright
root=Path(__file__).resolve().parent.parent
cli=argparse.ArgumentParser()
cli.add_argument('--page',type=Path,default=root/'Previews/Spellbook.html')
cli.add_argument('--shots',type=Path)
o=cli.parse_args()
if o.shots:o.shots.mkdir(parents=True,exist_ok=True)
with sync_playwright() as engine:
    candidates=[Path(os.environ.get('PROGRAMFILES',''))/'Google/Chrome/Application/chrome.exe',Path(os.environ.get('ProgramFiles(x86)',''))/'Microsoft/Edge/Application/msedge.exe']
    exe=next((p for p in candidates if p.is_file()),None)
    browser=engine.chromium.launch(headless=True,args=['--disable-gpu','--no-first-run','--disable-background-networking'],**({'executable_path':str(exe)} if exe else {}))
    page=browser.new_page(viewport={'width':1440,'height':970},device_scale_factor=1,offline=True)
    page.set_default_timeout(4000)
    errors=[]
    page.on('pageerror',lambda e:errors.append(str(e)))
    page.on('console',lambda m:errors.append(m.text[:180]) if m.type=='error' else None)
    page.on('request',lambda r:errors.append('Unexpected URL '+r.url[:120]) if r.url.startswith('http') else None)
    page.goto(o.page.resolve().as_uri())
    def check(label):
        bad=page.evaluate("""() => [...document.querySelectorAll('nav,button,.panel,.pair,.node,.stat,select,.workspace,body,html,#vault,#title')].filter(el => el.clientWidth && el.scrollWidth-el.clientWidth>2).map(el => [el.id||el.className||el.tagName,el.innerText.slice(0,22),el.clientWidth,el.scrollWidth])""")
        if bad:errors.append([label,bad[:4]])
    def take(name):
        if o.shots:
            page.evaluate('window.scrollTo(0,0)')
            page.screenshot(path=o.shots/(name+'.png'))
    assert page.locator('[data-school]').count()==8
    assert page.locator('[data-pair]').count()==28
    for i in range(28):
        page.locator('[data-pair="%d"]'%i).click()
        assert page.locator('[data-pair="%d"]'%i).get_attribute('aria-pressed')=='true'
        assert 'undefined' not in page.locator('#res').inner_text()
        before=page.locator('#weave-order').inner_text()
        assert page.locator('#weave-cards article').count()==3
        page.locator('#weave-swap' if i%2 else '#swap').click()
        assert before!=page.locator('#weave-order').inner_text()
        assert page.locator('[data-pair="%d"]'%i).get_attribute('aria-pressed')=='true'
    if o.shots:page.locator('#weave').screenshot(path=o.shots/'Canticles.png')
    for width in (1440,1240,1024,760,640,412,360):
        page.set_viewport_size({'width':width,'height':991})
        for i in range(8):
            page.locator('[data-school="%d"]'%i).click()
            assert page.locator('#title').inner_text()
            page.locator('#pre%d'%(i%3)).click()
            if i!=3:page.locator('#focusItem').check()
            assert not any(x in page.locator('body').inner_text() for x in ('undefined','NaN','[object Object]'))
            if i in (6,7):
                assert page.locator('#moss' if i==6 else '#daybreak').is_visible()
                if width in (1440,760,360):take('School%d-%d'%(i,width))
            check((i,width))
    browser.close()
    if errors:
        print(len(errors), 'issues',errors[:9])
        raise SystemExit(1)
    print('Garden planner PASS 56 school layouts, 56 ordered reactions, 0 network requests')
