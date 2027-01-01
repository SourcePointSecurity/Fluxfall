"""Check the local player reader with Playwright and an installed browser. Avoid the game and all network content."""
from pathlib import Path
from urllib.parse import unquote
from Editions import OPERATORS, PAGES, VERSION, HIGHLIGHTS
from StartBook import CONTROLS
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
bindings=sum(len(rows) for _,rows in CONTROLS)
assert len(CONTROLS)>=12 and bindings>=98, 'Incomplete 1.3.0 controls catalog'
assert len({name for name,_ in CONTROLS})==len(CONTROLS), 'Duplicate controls group'
for name,rows in CONTROLS:
    assert rows and len({action for action,_,_ in rows})==len(rows),name
    assert all(part.strip() for row in rows for part in row),name
if a.screens:a.screens.mkdir(parents=True,exist_ok=True)
with sync_playwright() as engine:
    browsers=[Path(os.environ.get('PROGRAMFILES',''))/'Google/Chrome/Application/chrome.exe',Path(os.environ.get('ProgramFiles(x86)',''))/'Microsoft/Edge/Application/msedge.exe']
    exe=next((q for q in browsers if q.is_file()),None)
    errors=[]
    b=engine.chromium.launch(headless=True,args=['--disable-gpu','--no-first-run','--disable-background-networking'],**({'executable_path':str(exe)} if exe else {}))
    page=b.new_page(viewport={'width':1440,'height':970},device_scale_factor=1,has_touch=True,offline=True)
    page.set_default_timeout(5500)
    # Install before the first page script. The reader needs no controller
    # access to preview bindings, and a real device must never reach this test.
    page.add_init_script("""window.bookPadReads=0;
        Object.defineProperty(navigator,'getGamepads',{configurable:true,value(){bookPadReads++;return []}})""")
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
    def verify_controls(keyboard):
        # Compare the rendered text to the release source, independently of
        # the embedded JSON. Stale pages and missing input rows must fail.
        layout='keyboard' if keyboard else 'controller'
        assert page.get_attribute('#kb','aria-pressed')==str(keyboard).lower(),layout
        assert page.get_attribute('#pad','aria-pressed')==str(not keyboard).lower(),layout
        assert page.locator('#commands dl').count()==len(CONTROLS),layout
        groups=page.eval_on_selector_all('#commands > section',"""cards=>cards.map(card=>[
            card.querySelector(':scope > h3').textContent,
            Array.from(card.querySelectorAll(':scope > dl > div'), row=>[
                row.querySelector(':scope > dt').textContent,
                row.querySelector(':scope > dd > kbd').textContent
            ])
        ])""")
        assert [heading for heading,_ in groups]==[name for name,_ in CONTROLS],layout
        for (heading,actual),(_,rows) in zip(groups,CONTROLS):
            expected=[[action,key if keyboard else pad] for action,pad,key in rows]
            assert actual==expected,(layout,heading,actual,expected)
    def verify_links():
        refs=page.eval_on_selector_all('a[href]','els=>els.map(e=>e.getAttribute("href")).filter(x=>x[0]!=="#"&&!x.startsWith("https://"))')
        for key in refs:
            target=(base/unquote(key.split('#',1)[0])).resolve()
            assert target.is_relative_to(base) and target.is_file(),target
    def verify_journeys():
        playbook=page.locator('#expedition a').filter(has_text='Expedition playbook').get_attribute('href')
        folder='Handbook/' if playbook=='PvE/Playbook.html' else 'Previews/'
        # Expected routes, action IDs and captured frame keys are independent
        # of the HTML. Resolve the actual button text from the live catalog.
        plans=[
            ('campaign','Campaign','Launch/start-with-a-short-run',folder+'Crew.html','Hangar130',
             ['Choose an operator','Deploy or resume','Aim','Fire','Operator power'],['Vega','magazine','Quickdraw']),
            ('expedition','PvE Expedition','Outrider/pve-expedition',playbook,'FieldContract',
             ['Map'],['Discovery','optional','Warden']),
            ('swarm','Endless Swarm','Outrider/endless-swarm',folder+'Partners.html','PetPairField5',
             ['Fire','Nova'],['posts','Nova','Field Dressing']),
            ('lifeline','Lifeline','Lifeline',folder+'LifelineBriefing.html','LifelineTender',
             ['Ping for everyone and clear personal orders'],['clears individual orders','tender','bank freight']),
            ('outlands','Outlands','Outlands/your-first-crossing',folder+'ShoreChart.html','Outlands04Cover',
             ['Map','Switch region and district views','Take or leave cover by a wall','Aim'],['lamps','peek','guardian'])
        ]
        shots={key:title for key,title,_ in HIGHLIGHTS}
        directions={'↑':'D-pad up','↓':'D-pad down','←':'D-pad left','→':'D-pad right'}
        def labels(keyboard):
            verify_controls(keyboard)
            for key,pressed in [('modePad',not keyboard),('modeKeys',keyboard)]:
                assert page.get_attribute('#'+key,'aria-pressed')==str(pressed).lower(),key
            caps=page.eval_on_selector_all('[data-bind]','els=>els.map(e=>[e.dataset.bind,e.textContent])')
            assert [name for name,_ in caps]==['Select mode, then slot','Deploy or resume',
                'Practice Range at mode select','Armory']+[action for plan in plans for action in plan[5]]
            for name,text in caps:
                rows=[(pad,key) for _,group in CONTROLS for action,pad,key in group if action==name]
                assert len(rows)==1,(name,rows)
                pad,key=rows[0]
                assert text==(key if keyboard else directions.get(pad,pad)),(name,text)
            assert page.locator('#goal-expedition kbd').first.text_content()==('Enter' if keyboard else 'A')
            assert ('both mouse buttons' if keyboard else 'both triggers') in page.text_content('#goal-outlands')
        def selected(slug,focused=False):
            assert page.locator('#modeTabs [aria-selected=true]').count()==1,slug
            assert page.locator('#modeTabs [tabindex="0"]').count()==1,slug
            assert page.locator('#modeTabs [tabindex="-1"][aria-selected=false]').count()==4,slug
            assert page.locator('#journeys [role=tabpanel]:visible').count()==1,slug
            assert page.locator('#mode-'+slug+'[aria-selected=true][tabindex="0"]').count()==1,slug
            assert page.locator('#goal-'+slug).is_visible(),slug
            if focused:assert page.evaluate('document.activeElement.id')=='mode-'+slug,slug
        link=page.locator('.lead a[href="#journeys"]')
        assert link.is_visible()
        link.click()
        page.locator('#mode-campaign:focus').wait_for()
        selected('campaign',True);labels(False)
        assert page.locator('#modeTabs[role=tablist] [role=tab]').count()==5
        assert page.locator('#journeys [role=tabpanel]').count()==5
        assert page.locator('#photos button').count()==0
        assert page.locator('#journeys .routePhoto').count()==1
        for i,(slug,name,chapter,tool,shot,actions,moves) in enumerate(plans):
            tab=page.locator('#modeTabs [role=tab]').nth(i)
            pane=page.locator('#goal-'+slug)
            assert tab.get_attribute('aria-controls')=='goal-'+slug and name in tab.text_content()
            assert pane.get_attribute('aria-labelledby')=='mode-'+slug and pane.get_attribute('tabindex')=='0'
            tab.click()
            selected(slug)
            assert page.url.endswith('#journeys/'+slug)
            assert pane.locator('h4').inner_text().strip()
            steps=pane.locator('ol li').all_text_contents()
            assert len(steps)==3 and all(word in step for word,step in zip(moves,steps)),(slug,steps)
            assert pane.locator('li').first.locator('kbd').first.inner_text().strip(),slug
            assert pane.locator('[data-bind]').evaluate_all('els=>els.map(e=>e.dataset.bind)')==actions
            assert pane.locator('a').evaluate_all('els=>els.map(e=>e.getAttribute("href"))')==['#read/'+chapter,tool]
            assert (base/tool).is_file(),tool
            photo=pane.get_by_role('button',name='Enlarge '+shots[shot],exact=True)
            assert photo.get_attribute('aria-controls')=='lightbox'
            page.wait_for_function("""slug=>{
                const pane=document.getElementById('goal-'+slug),img=pane.querySelector('img');
                return img?.naturalWidth>=1280&&img.src===gallery.find(f=>f.title===pane.dataset.shot)?.frame
            }""",arg=slug)
            screen('journey-'+slug)
            photo.click()
            assert page.locator('#lightbox').is_visible() and page.inner_text('#caption')==shots[shot]
            page.keyboard.press('Escape')
            assert photo.evaluate('el=>document.activeElement===el')
            pane.locator('a').first.click()
            title('read')
            assert page.url.endswith('#read/'+chapter)
            book,_,anchor=chapter.partition('/')
            assert page.inner_text('#title')==page.evaluate('name=>docs.find(doc=>doc.name===name).title',book)
            if anchor:assert page.locator('#read-'+anchor).is_visible(),chapter
            page.evaluate('history.back()')
            page.locator('#mode-'+slug+':focus').wait_for()
            selected(slug,True)
        assert page.locator('#photos button').count()==0 and page.evaluate('bookPadReads')==0
        # Tab navigation is scoped to the tab buttons and adds no history
        # entries. The global search and standard Back shortcuts remain free.
        entries=page.evaluate('history.length')
        for key,slug in [('ArrowRight','campaign'),('ArrowLeft','outlands'),('Home','campaign'),
                         ('ArrowRight','expedition'),('End','outlands'),('Shift+ArrowLeft','outlands')]:
            page.keyboard.press(key)
            selected(slug,True)
        assert page.evaluate('history.length')==entries
        page.keyboard.press('Tab')
        assert page.evaluate('document.activeElement.id')=='goal-outlands'
        page.keyboard.press('ArrowLeft')
        selected('outlands')
        page.keyboard.press('Tab')
        assert page.evaluate('document.activeElement.getAttribute("href")')=='#read/Outlands/your-first-crossing'
        page.keyboard.press('Tab')
        assert page.evaluate('document.activeElement.getAttribute("href")')==folder+'ShoreChart.html'
        page.keyboard.press('/')
        page.fill('#query','first goal')
        hits=page.locator('#results a[href^="#journeys/"]')
        assert hits.count()==5
        page.locator('#results a[href="#journeys/lifeline"]').click()
        page.locator('#mode-lifeline:focus').wait_for()
        selected('lifeline',True)
        assert not page.locator('#search').is_visible()
        page.tap('#modeKeys');labels(True)
        page.click('#pad');labels(False)
        page.click('#kb');labels(True)
        page.tap('#modePad');labels(False)
        assert page.evaluate('bookPadReads')==0
        page.click('#pickButton')
        page.wait_for_function('()=>bookPadReads>0')
        page.tap('#mode-swarm')
        assert page.get_attribute('#pickButton','aria-pressed')=='false'
        reads=page.evaluate('bookPadReads')
        for w,h in ((1280,720),(1024,768),(820,700),(768,1024),(560,740),(390,844),(320,568)):
            page.set_viewport_size({'width':w,'height':h})
            page.locator('#journeys').evaluate('e=>e.scrollIntoView()')
            assert page.evaluate("""()=>{
                const top=document.querySelector('header').getBoundingClientRect().bottom;
                const title=document.getElementById('modeTitle').getBoundingClientRect();
                const tabs=document.getElementById('modeTabs').getBoundingClientRect();
                return title.top>=top && tabs.bottom<=innerHeight
            }"""),('sticky header covers chooser',w)
            for mode in ('modeKeys','modePad'):
                page.tap('#'+mode)
                for slug,*_ in plans:
                    tab=page.locator('#mode-'+slug)
                    tab.tap()
                    selected(slug)
                    issues=page.locator('#journeys').evaluate("""box=>{
                        const fields=[box,...box.querySelectorAll('section,button,a,kbd,ol,li,h4,.choice,[role=tablist]')];
                        return fields.filter(el=>el.getClientRects().length&&(el.scrollWidth>el.clientWidth+1||
                            (el.matches('button,a')&&el.getBoundingClientRect().height<44)||
                            getComputedStyle(el).animationName!=='none')).map(el=>el.id||el.outerHTML.slice(0,80));
                    }""")
                    assert not issues,(slug,w,mode,issues)
            bounds(('journeys',w))
            if w==390:
                page.locator('#journeys').evaluate('e=>e.scrollIntoView()')
                screen('journey-mobile')
        # With color and shadows suppressed, keep a visible underline on
        # the current goal and a separate keyboard focus indicator.
        page.emulate_media(forced_colors='active',reduced_motion='reduce')
        page.locator('#mode-outlands').focus()
        page.keyboard.press('ArrowLeft')
        selected('lifeline',True)
        assert page.evaluate("""()=>{
            const current=getComputedStyle(document.activeElement);
            const other=getComputedStyle(document.getElementById('mode-outlands'));
            return parseFloat(current.borderBottomWidth)>parseFloat(other.borderBottomWidth)&&
                   current.outlineStyle!=='none' && parseFloat(current.outlineWidth)>=2;
        }""")
        bounds('journey contrast')
        page.emulate_media(forced_colors='none',reduced_motion='no-preference')
        assert page.evaluate('bookPadReads')==reads
        page.set_viewport_size({'width':1440,'height':970})
        go('journeys/unknown');selected('campaign')
        go('start')
    title('start');bounds('first');screen('intro')
    tip=page.locator('p.tip').inner_text()
    assert 'Back up the entire' in tip and 'SaveGames' in tip
    assert all(name in tip for name in ('Campaign','PvE Expedition','Endless Swarm'))
    verify_controls(False)
    note=page.locator('.lead a').filter(has_text='What’s new in '+VERSION)
    assert note.is_visible() and (base/unquote(note.get_attribute('href'))).is_file()
    verify_journeys()
    page.locator('.lead a[href="#expedition"]').click()
    assert page.url.endswith('#expedition')
    link=page.locator('#expedition a').filter(has_text='Expedition playbook')
    assert link.is_visible()
    path=link.get_attribute('href')
    assert path in ('PvE/Playbook.html','Previews/Expedition.html') and (base/path).is_file(),path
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
    verify_controls(True)
    assert page.locator('#commands').get_by_text('Right click',exact=True).count()==1
    assert page.locator('#commands').get_by_text('Invert Y',exact=True).count()==1
    assert page.locator('#commands').get_by_text('Save and exit at mode select',exact=True).count()==1
    assert page.get_attribute('#kb','aria-pressed')=='true'
    screen('controls')
    page.click('#pad')
    verify_controls(False)
    assert page.locator('#commands').get_by_text('LB',exact=True).count()==1
    # Never poll a real controller during testing. Simulate disconnection,
    # held inputs, mixed layouts, chords and a new pad using the same index.
    page.evaluate("""()=>{
        window.testPads=[];window.testReads=0;
        Object.defineProperty(navigator,'getGamepads',{configurable:true,value(){testReads++;return testPads}});
        window.demoPad=(down=[],mapping='standard',index=1)=>({
            mapping,connected:true,index,
            buttons:Array.from({length:17},(_,i)=>({pressed:down.includes(i),value:down.includes(i)?1:0}))
        });
    }""")
    lookup=page.locator('#controlQuery')
    def calls():return set(page.locator('#commands dt:visible').all_text_contents())
    def pad(js):page.evaluate("testPads="+js)
    def hint(msg):page.wait_for_function("msg=>document.getElementById('padHint').textContent.includes(msg)",arg=msg)
    def tap(idx):
        pad('[demoPad()]')
        hint('Press one button')
        pad('[demoPad(['+str(idx)+'])]')
        page.wait_for_function("()=>document.getElementById('pickButton').getAttribute('aria-pressed')==='false'")
    for label,action in [('R3','Melee (default)'),('X','Practice Range at mode select'),('D-pad left','Crew'),
                         ('LT + LB','Spell 1'),('control room','Control Room'),('miniMap','Minimap in Audio & display')]:
        lookup.fill(label)
        assert action in calls(),(label,calls())
    lookup.fill('zz_no_controls')
    assert not calls() and 'No matches' in page.inner_text('#commandCount')
    lookup.press('Escape')
    assert lookup.input_value()=='' and page.locator('#commands dt:visible').count()==bindings
    assert page.evaluate('testReads')==0
    page.click('#pickButton')
    hint('Connect a controller')
    pad("[demoPad([],'')]")
    hint("custom layout")
    pad('[demoPad([1])]')
    hint('Release all')
    pad('[demoPad()]')
    hint('Press one button')
    pad('[demoPad([1,4])]')
    hint('Release all')
    pad('[demoPad([1])]')
    page.wait_for_timeout(80)
    assert lookup.input_value()==''
    pad('[]')
    hint('Connect a controller')
    pad('[demoPad([9])]')
    hint('Release all')
    tap(2)
    assert lookup.input_value()=='X' and {'Practice Range at mode select','Review deletion on an occupied slot','Reload','Three class paths'}<=calls()
    screen('lookup-x')
    reads=page.evaluate('testReads')
    page.wait_for_timeout(80)
    assert reads==page.evaluate('testReads')
    page.click('#kb')
    assert calls()=={'Melee (default)'},calls()
    for i,match in enumerate(('Jump','Evade','Reload','Cycle weapons','Heal','Nova','Aim','Fire',
                             'Control Room','Armory','Sprint','Melee (default)','Skills','Operator power','Crew','Map')):
        page.click('#pickButton')
        tap(i)
        assert match in calls(),(i,calls())
    page.click('#pickButton')
    page.keyboard.press('Escape')
    assert page.get_attribute('#pickButton','aria-pressed')=='false'
    page.click('#clearLookup')
    page.evaluate("Object.defineProperty(navigator,'getGamepads',{configurable:true,value(){throw Error('unavailable')}})")
    page.click('#pickButton')
    hint("unavailable")
    page.evaluate("Object.defineProperty(navigator,'getGamepads',{configurable:true,value(){bookPadReads++;return []}})")
    page.click('#kb')
    lookup.fill('x')
    assert calls()=={'Melee (default)'}
    lookup.fill('enter')
    assert 'Select mode, then slot' in calls()
    page.click('#clearLookup')
    page.click('#pad')
    verify_controls(False)
    for w,h in ((1280,720),(390,844),(320,568)):
        page.set_viewport_size({'width':w,'height':h})
        page.evaluate("document.getElementById('controls').scrollIntoView()")
        bounds(('controls',w))
        assert page.evaluate("()=>[...document.querySelectorAll('.choice button')].every(b=>b.offsetHeight<48 && b.scrollWidth<=b.clientWidth+1)")
        assert page.evaluate("""()=>[...document.querySelectorAll('#controls dl div,.lookupBar')].every(
            e=>e.scrollWidth<=e.clientWidth+1)""")
        screen('lookup-'+str(w))
    page.set_viewport_size({'width':1440,'height':970})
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
    assert planners==['Arsenal.html','Crew.html','Spellbook.html','Atlas.html','Workshop.html','Partners.html','Gunsmith.html','Classes.html','Contacts.html','Armorer.html','EdgeArts.html','Wardens.html','LifelineBriefing.html','ShoreChart.html']
    utility=page.eval_on_selector_all('.fieldKit a','items=>items.map(a=>a.getAttribute("href"))')
    prefix='Handbook/' if path.startswith('PvE/') else 'Previews/'
    assert utility==[prefix+'FirstSector.html',prefix+'Bearings.html',
                     prefix+('Highlights/' if prefix=='Handbook/' else '')+'Skystep.html',prefix+'Checkpoint.html']
    drill = prefix + ('Highlights/' if prefix=='Handbook/' else '') + 'DeckDrill.html'
    assert page.locator(f'#controls a[href="{drill}"]').count()==1 and (base/drill).is_file(), drill
    for url in utility:
        assert page.locator(f'[data-view="start"] a[href="{url}"]').count()==1, url
        assert (base/url).is_file() and page.locator(f'.fieldKit a[href="{url}"]').is_visible(), url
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
        assert page.inner_text('#title')=='First steps in Fluxfall 1.3.0'
        assert all(s in page.inner_text('#article') for s in ('PvE Expedition','Endless Swarm','Moss'))
        bounds('first expedition')
        screen('expedition')
        go('read/README/save-quit-and-update')
        assert 0<=page.locator('#read-save-quit-and-update').bounding_box()['y']<200
        body=page.inner_text('body')
        for journey in ('','Expedition_','Swarm_','Lifeline_','Outlands_'):
            for side in ('A','B'):
                assert 'Flux_'+journey+side+'.sav' in body
        bounds('profile table')
        screen('transfer')
    page.locator('header .nav a[href="#gallery"]').click()
    title('gallery')
    assert len(HIGHLIGHTS)==60 and len({row[0] for row in HIGHLIGHTS})==60
    assert {'WardensDesk121','GlassHarrier121','StudioMYRA','Corsair121','AzureBaths121','MapNeedleInspect'}<={row[0] for row in HIGHLIGHTS}
    assert {'ClassAllSkills121','ClassPrecision121','Action_path11121','GuideFreeze121'} <= {row[0] for row in HIGHLIGHTS}
    assert set(["Hangar130","Outlands04Cover","Outlands03District","Outlands14Chase","OutlandsLine05Ferry","OutlandsLine06Storm","Outlands23CapeCast","LifelineMedic","LifelineTender","LifelineReceipt","SailmakerStrand130","SpindleDelta130","SurfWildlife130","Deckhands12Stand","StationBonus130","NacreGuard130"]) <= {row[0] for row in HIGHLIGHTS}
    assert {"FarShoreTitle130","Slots130","Erase130","ScopeBoldEast130","SkystepMap121","ImpactGuard130"} <= {row[0] for row in HIGHLIGHTS}
    total_photos=len(HIGHLIGHTS)+6
    assert page.locator('#photos button').count()==total_photos
    assert str(total_photos)+' views from Unreal' in page.locator('[data-view="gallery"] .intro').inner_text()
    page.locator('#photos button').first.click()
    page.keyboard.press('ArrowLeft')
    assert page.inner_text('#imagePos')==f'{total_photos} / {total_photos}'
    assert page.inner_text('#caption')=='Permanent loot'
    page.click('#nextImage')
    assert page.inner_text('#imagePos')==f'1 / {total_photos}'
    page.keyboard.press('ArrowRight')
    assert page.inner_text('#caption')==HIGHLIGHTS[1][1]
    assert page.inner_text('#imageHelp')==HIGHLIGHTS[1][2]
    for w,h in ((1440,970),(320,568),(390,844)):
        page.set_viewport_size({'width':w,'height':h})
        assert page.evaluate("()=>document.getElementById('lightbox').scrollWidth<=document.getElementById('lightbox').clientWidth+1")
        screen('frame-'+str(w))
    page.click('#backImage')
    assert page.inner_text('#caption')==HIGHLIGHTS[0][1]
    page.keyboard.press('Escape')
    page.set_viewport_size({'width':1440,'height':970})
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
    print(f'PASS offline reader with {len(sections)} chapters, {OPERATORS} operator views, {len(CONTROLS)} groups and {bindings} bindings on both input layouts, 5 journey previews across 7 touch sizes, 16 simulated buttons, reconnect, search, keyboard navigation, {total_photos} images, local links and 6 viewport sizes.')

