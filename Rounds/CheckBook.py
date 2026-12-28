"""Check the local player reader with Playwright and an installed browser. Avoid the game and all network content."""
from pathlib import Path
from Editions import OPERATORS, PAGES, VERSION, HIGHLIGHTS
import argparse
from playwright.sync_api import sync_playwright
import os,sys
sys.stdout.reconfigure(encoding='utf8')
opt=argparse.ArgumentParser(description=__doc__)
opt.add_argument('file',type=Path)
opt.add_argument('--screens',type=Path)
opt.add_argument('--thorough',action='store_true')
a=opt.parse_args()
base=a.file.resolve().parent
assert a.file.exists()
if a.screens:a.screens.mkdir(parents=True,exist_ok=True)
with sync_playwright() as engine:
    browsers=[Path(os.environ.get('PROGRAMFILES',''))/'Google/Chrome/Application/chrome.exe',Path(os.environ.get('ProgramFiles(x86)',''))/'Microsoft/Edge/Application/msedge.exe']
    exe=next((q for q in browsers if q.is_file()),None)
    errors=[]
    b=engine.chromium.launch(headless=True,args=['--disable-gpu','--no-first-run','--disable-background-networking'],**({'executable_path':str(exe)} if exe else {}))
    page=b.new_page(viewport={'width':1440,'height':970},device_scale_factor=1)
    page.set_default_timeout(5500)
    page.on('pageerror',lambda e:errors.append(str(e)))
    page.on('console',lambda m:errors.append(m.text[:180]) if m.type=='error' else None)
    page.on('request',lambda r:errors.append('Unrequested network load '+r.url[:120]) if r.url.startswith('http') else None)
    page.goto(a.file.resolve().as_uri(),wait_until='load')
    def go(tag):
        page.evaluate('(tag)=>{location.hash=tag;navigate()}',tag)
        page.wait_for_timeout(20)
    def screen(tag):
        if a.screens:page.screenshot(path=str(a.screens/(tag+'.png')),animations='disabled')
    def bounds(tag):
        dims=page.evaluate('[document.body.scrollWidth,document.documentElement.clientWidth,document.documentElement.scrollWidth]')
        assert max(dims)-min(dims)<2,(tag,dims)
        assert not errors,errors
    def title(tag):
        page.locator('[data-view="'+tag+'"]').wait_for(state='visible',timeout=4000)
    def verify_links():
        refs=page.eval_on_selector_all('a[href]','els=>els.map(e=>e.getAttribute("href")).filter(x=>x[0]!=="#"&&!x.startsWith("https://"))')
        for key in refs:
            target=(base/key).resolve()
            assert target.is_relative_to(base) and target.is_file(),target
    title('start');bounds('first');screen('intro')
    tip=page.locator('p.tip').inner_text()
    assert 'Back up the entire' in tip and 'SaveGames' in tip
    assert all(name in tip for name in ('Campaign','PvE Expedition','Endless Swarm'))
    assert page.locator('#commands dl').count()==4
    page.locator('.lead a[href="#expedition"]').click()
    assert page.url.endswith('#expedition')
    def trip(sector,level):
        page.fill('#runSector',str(sector))
        page.fill('#runLevel',str(level))
        assert page.locator('#road [aria-current="step"]').count()==1
        assert page.locator('#road li').count()==4
        assert f'{sector:,}' in page.locator('#road [aria-current="step"]').inner_text()
    trip(1,1)
    assert page.locator('#prevKeep').is_disabled() and 'sector 4' in page.inner_text('#runTitle')
    assert 'Sector 24' in page.inner_text('#windMark')
    page.click('#nextKeep')
    assert page.input_value('#runSector')=='5' and 'two sigils' in page.inner_text('#runTip')
    page.click('#prevKeep')
    assert page.input_value('#runSector')=='1'
    for level,grade,better in [(89,'Legendary','Mythic'),(90,'Mythic','Astral'),(179,'Mythic','Astral'),
                                 (180,'Astral','Eclipse'),(299,'Astral','Eclipse'),(300,'Eclipse','Zenith'),
                                 (499,'Eclipse','Zenith'),(500,'Zenith','Polaris'),(749,'Zenith','Polaris'),
                                 (750,'Polaris','Aurum')]:
        trip(22,level)
        assert grade in page.inner_text('#windTip') and better in page.inner_text('#windTip')
    trip(22,180)
    assert 'this keep' in page.inner_text('#windMark') and 'KEEP 3 OF 3' in page.inner_text('#runMark')
    screen('keep')
    trip(24,180)
    assert 'Fight the Warden now' in page.inner_text('#runTitle') and 'Prizewind now' in page.inner_text('#windMark')
    page.select_option('#runKind','scored')
    assert 'sector 36' in page.inner_text('#windTip') and 'pet medals' in page.inner_text('#runTip')
    trip(12,90)
    assert 'sector 24' in page.inner_text('#windTip')
    page.select_option('#runKind','regular')
    trip(25,90)
    assert 'Sector 36' in page.inner_text('#windMark')
    trip(100000000,100000000)
    assert page.locator('#nextKeep').is_disabled()
    for inp in ['','-1','0','1.5','100000001']:
        page.fill('#runSector',inp)
        assert page.get_attribute('#runSector','aria-invalid')=='true' and page.locator('#road li').count()==0
        assert page.locator('#prevKeep').is_disabled() and page.locator('#nextKeep').is_disabled()
    trip(22,180)
    page.locator('#itinerary a[href^="#read/Zenith"]').click()
    page.locator('#read-put-a-score-on-a-keep').wait_for(state='visible')
    go('start')
    page.locator('.lead a').first.click()
    assert page.url.endswith('#controls')
    page.click('#kb')
    assert page.locator('#commands').get_by_text('Right click',exact=True).count()==1
    assert page.locator('#commands').get_by_text('Invert Y',exact=True).count()==1
    assert page.locator('#commands').get_by_text('Save and exit',exact=True).count()==1
    assert page.get_attribute('#kb','aria-pressed')=='true'
    screen('controls')
    page.click('#pad')
    assert page.locator('#commands').get_by_text('LB',exact=True).count()==1
    page.locator('header .nav a[href="#roster"]').click()
    title('roster')
    assert page.locator('#crew button').count()==OPERATORS
    for i in range(OPERATORS):
        button=page.locator('#crew button').nth(i)
        button.click()
        page.wait_for_function('(i)=>document.querySelectorAll("#crew button")[i].getAttribute("aria-pressed")==="true"',arg=i)
        page.wait_for_function('()=>document.querySelector("#portrait").naturalWidth>=1280')
        assert page.inner_text('#name')==button.inner_text()
        if i==0:screen('vega')
    page.keyboard.press('ArrowRight')
    page.locator('#name',has_text='Vega').wait_for(state='visible')
    page.keyboard.press('/')
    page.fill('#query','Shield Hound')
    assert page.locator('#results a').count()>0
    screen('search')
    page.keyboard.press('Enter')
    page.wait_for_selector('#article:visible')
    assert not page.locator('#search').is_visible()
    page.keyboard.press('Control+k')
    page.fill('#query','<img src=x onerror=x>')
    assert page.locator('#results img').count()==0 and 'no matches' in page.inner_text('#total').lower()
    page.keyboard.press('Escape')
    page.locator('header .nav a[href="#tools"]').click()
    title('tools')
    planners=page.eval_on_selector_all('.cards a','links=>links.map(a=>a.getAttribute("href").split("/").pop())')
    assert planners==['Arsenal.html','Crew.html','Spellbook.html','Atlas.html','Workshop.html','Partners.html']
    screen('planners')
    verify_links()
    page.locator('header .nav a[href="#manual"]').click()
    title('manual')
    assert page.locator('#chapters a').count()==25+len(PAGES)
    assert page.inner_text('.brand .cap').strip()==VERSION
    sections=page.evaluate('docs.map(d=>d.name)')
    assert set(n for _,n,_ in PAGES).issubset(sections)
    assert len(sections)==len(set(sections))
    go('read/Fieldbook/progress-and-saves')
    assert 0<=page.locator('#read-progress-and-saves').bounding_box()['y']<200
    screen('saves')
    if 'Production' in sections:
        go('read/Production')
        assert page.inner_text('#title')=='First steps in Fluxfall 1.1'
        assert all(s in page.inner_text('#article') for s in ('PvE Expedition','Endless Swarm','Moss'))
        bounds('first expedition')
        screen('expedition')
        go('read/README/save-quit-and-update')
        assert 0<=page.locator('#read-save-quit-and-update').bounding_box()['y']<200
        body=page.inner_text('body')
        for journey in ('','Expedition_','Swarm_'):
            for side in ('A','B'):
                assert 'Flux_'+journey+side+'.sav' in body
        bounds('profile table')
        screen('transfer')
    page.locator('header .nav a[href="#gallery"]').click()
    title('gallery')
    assert len(HIGHLIGHTS)==21 and len({row[0] for row in HIGHLIGHTS})==21
    assert {"ModeGate12","SlotGate12","EraseGate12"} <= {row[0] for row in HIGHLIGHTS}
    total_photos=len(HIGHLIGHTS)+6
    assert page.locator('#photos button').count()==total_photos
    assert str(total_photos)+' views from Unreal' in page.locator('[data-view="gallery"] .intro').inner_text()
    for i in range(total_photos):
        page.locator('#photos button').nth(i).click()
        page.wait_for_function('()=>document.querySelector("#lightbox").open && document.querySelector("#frame").naturalWidth>=1280')
        page.keyboard.press('Escape')
    for width,height in [(1920,1080),(1280,720),(1024,768),(768,1024),(390,844),(320,568)]:
        page.set_viewport_size({'width':width,'height':height})
        for tag in ['start','roster','tools','manual','gallery','expedition','read/README','read/Fieldbook','read/Skills','read/Arcanum']:
            go(tag);bounds((width,tag))
            if width in (1280,390) and tag in ['start','roster','read/README','expedition']:screen(str(width)+'-'+tag.split('/')[-1])
        if a.thorough or width==1280:
            for key in page.evaluate('docs.map(d=>d.name)'):
                go('read/'+key);bounds((width,key));verify_links()
                assert page.inner_text('#article').strip(),key
    assert not errors,errors
    b.close()
    print(f'PASS offline reader with {len(sections)} chapters, {OPERATORS} operator views, both input layouts, search, keyboard navigation, {total_photos} images, local links and 6 viewport sizes.')

