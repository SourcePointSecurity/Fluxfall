"""Exercise the local source gallery in one offline, software-only Chromium instance.

All pages see synthetic Gamepad API samples. No physical controller is read.
"""
from collections import Counter
from hashlib import sha256
import json
import os
from pathlib import Path
import re
from urllib.parse import unquote

from playwright.sync_api import sync_playwright

from FarShoreFrames import CATALOGUE, hd
from FarShoreNotes import CLIPS, GALLERY as NOTE_STILLS
from SceneGallery import ROOT, render

GALLERY = ROOT/'Previews/Gallery.html'
PALADIN = ('path09','path10','path11','power03','form018','skill054','echo045')
RECORDED = {
    'path09':'Citadel reply','path10':'Lantern march','path11':'Hammer of noon',
    'power03':'Vow of steel','form018':'Radiant crest','skill054':'Tempered oath',
    'echo045':'Shield Psalm','path21':'Crimson reaper','path23':'Hound pursuit',
    'power04':'Element wheel','skill126':'Heavy haft','skill057':'Knock at dusk',
    'echo117':'Final Reaping','path28':'Bone sanctuary','form057':'Crypt storm',
    'echo139':'Bone Shiver','path67':'Howitzer rain'
}
HISTORY = {'Bosses':22,'Equipment':11,'Operators':17,'Hostiles':12,'Districts':16,'Blender':27}
SHORE = {'Outlands':29,'Lifeline':6,'Cinder Sound':10,'Coast':11,'Crew':6,'Landmarks':6,'Threats':9,'Minimap':12,'Start':6}
# Independent landing expectations, including the photographed orders. Only
# C3 and H3 are fixed in every run. This yard sweep used A3 and B3 as clues.
FIELD_TRIPS = {
    'Outlands25DockWarning':('C3-C3?lesson=watch','#watchBrief','Compass Dock'),
    'Outlands26DockFight':('C3-C3?lesson=watch','#watchBrief','2 waves'),
    'Outlands27RollReady':('C3-C3?lesson=roll1','#rollTitle','Pick a second wall'),
    'Outlands28RollTurn':('C3-C3?lesson=roll2','#rollTitle','Cross the gap'),
    'Outlands29RollLand':('C3-C3?lesson=roll3','#rollTitle','Check the landing'),
    'Outlands30Dockcraft':('C3-C3?lesson=breakwater','#school1[aria-pressed=true]','Breakwater'),
    'Outlands31CinderPass':('C3-C3?lesson=atlas','#visitReach','Open Cinder Sound'),
    'Outlands32CinderArrival':('C3-C3?reach=cinder','#district','Cut the grid'),
    'Outlands33CinderChart':('C3-F3?reach=cinder','#district','Moonreef Dome'),
    'Outlands34CinderValve':('C3-C3?reach=cinder&lesson=watch','#valve','Cooling valve'),
    'Outlands35CompactWave':('C3-C3?reach=cinder&lesson=watch','#watchBrief','3 waves'),
    'Outlands36LanternPass':('C3-C3?reach=cinder&lesson=atlas','#visitReach','Open Lantern Coast'),
}
YARDS = [
    ('Tideglass Hall','Pilot the courier'), ('Brass Sound','Cut the grid'),
    ('Marrow Kilns','Cut the grid'), ('Threadwind','Read the stars'),
    ('Salt Orchard','Light the harbor'), ('Moonreef Dome','Cut the grid'),
    ('Copper Narrows','The bounty'), ('Kite Market','Bring them home'),
    ('Storm Coil','Stem the tide'), ('Beacon Crown','Read the stars'),
]
for _row,(_name,_order) in enumerate(YARDS):
    _fragment='C3-'+'ABCDEFGHIJ'[_row]+'3?reach=cinder&jobs=A31.B32'
    FIELD_TRIPS[f'OutlandsYard{_row*5+2:02d}']=(_fragment,'#district h2',_name)
# These signatures cover the original Gallery.html metadata in publication
# order, including legacy screenshot paths, keyboard prompts and film links.
ARCHIVES = {
    'highwater':'811e65334b2006f2b17b236ecefcbf81ad23c38a062c9b6e985577a4f2ce3632',
    'eclipse':'e32bde8009dde0f331faaae576ac0e2ccd1c1d2b8bd807a968b19ce7619768ae',
}


def inspect_index():
    source = GALLERY.read_text(encoding='utf-8')
    assert source == render(), 'Rebuild the gallery with python -B Rounds/SceneGallery.py'
    assert not re.search(r'(?i)https?:|[A-Z]:[/\\]|%%(?:VERSION|INDEX)%%',source)
    data = json.loads(source.split('<script type="application/json" id="data">')[1].split('</script>')[0])
    assert tuple(data['scenes'])==('farshore','highwater','eclipse')
    shore,shots,old = data['scenes'].values()
    assert len(shots)==134 and len(old)==sum(HISTORY.values())
    for edition,digest in ARCHIVES.items():
        packed=json.dumps(data['scenes'][edition],ensure_ascii=False,sort_keys=True,separators=(',',':'))
        assert sha256(packed.encode('utf-8')).hexdigest()==digest,edition+' archive changed'
    assert Counter(row['group'] for row in shore)==SHORE and len(shore)==95
    assert len(NOTE_STILLS)==86 and len(FIELD_TRIPS)==22
    assert set(FIELD_TRIPS).issubset(key for key,_ in NOTE_STILLS)
    assert [s['id'] for s in shore if s['group']=='Cinder Sound']==[k for k in FIELD_TRIPS if k.startswith('OutlandsYard')]
    field={row['id']:row for row in shore}
    for name,(fragment,_,_) in FIELD_TRIPS.items():
        assert field[name]['action']=='ShoreChart.html#'+fragment,name
        assert field[name]['guide']=='../Start%20Here.html#read/Outlands',name
    for name in ('DockLock130','Outlands05Guardian'):
        assert 'wave' in field[name]['detail'].lower() and 'guardian' in field[name]['detail'].lower(),name
    frames={key:(case+'Check',Path(name).name+'.png') for case,bank in hd().items()
            for key,name in bank.items()}
    manifest=json.loads(CATALOGUE.read_text(encoding='utf-8'))['frames']
    assert set(frames)=={row['id'] for row in shore}
    assert set(manifest)=={key+'.png' for key in frames}
    assert len({s['title'] for s in shore})==len(shore)
    assert len({s['detail'] for s in shore})==len(shore)
    assert {s['id'] for s in shore if s['still']}=={key for key,_ in NOTE_STILLS}
    assert [row['film'] for row in data['clips']]==[key for key,*_ in CLIPS]
    assert data['pairs']=={
        s['id']+'130':s['id'] for s in shots if s['id']+'130' in frames
    }
    assert len(data['pairs'])==11
    for row in shore:
        stem=row['id']
        assert row['src']==stem+'.png' and row['size']=='1920 × 1080' and row['type']=='Unreal',stem
        stamped=manifest[row['src']]
        assert frames[stem]==(stamped['case'],stamped['frame'])
        assert sha256((GALLERY.parent/row['src']).read_bytes()).hexdigest()==stamped['sha256'],stem
        assert row['action'] and row['guide'].startswith('../Start%20Here.html#read/'),stem
        assert not row['still'] or row['still']=='FarShore.html#still/'+stem
        assert row['title']!=row['detail'] and len(row['detail'])>45
    published = {p.name for p in GALLERY.parent.glob('*121.png') if p.is_file()}
    indexed = {unquote(s['src']) for s in shots}
    assert len(indexed)==len(shots), 'Repeated Highwater capture'
    assert not published-indexed, f'Unlisted Highwater captures: {sorted(published-indexed)}'
    by_id = {s['id']:s for s in shots}
    for key,group,action in (
        ('ScopeBoldEast','Field','Bearings.html'), ('CabinetComfort','Field','Bearings.html'),
        ('SkystepMap','Field','Skystep.html'), ('SkyRangeLaunch','Range','Skystep.html'),
        ('WardensDesk','Bosses','Wardens.html'), ('HuntSentryTell','Enemies','Contacts.html'),
        ('Slots','Field','Checkpoint.html'), ('Erase','Field','Checkpoint.html'),
        ('WildDuetCirrus','Classes','Partners.html'), ('SuitCapeLoupe','Armor','Armorer.html'),
        ('SalvageTarget','Weapons','Arsenal.html'), ('AzureBaths','Field','Atlas.html'),
    ):
        row = by_id[key]
        assert (row['group'],row['action'])==(group,action), row
    assert {s['group'] for s in old}==set(HISTORY)
    assert all(sum(s['group']==key for s in old)==n for key,n in HISTORY.items())
    assert tuple(a['film'] for a in data['actions'])==PALADIN
    assert {s['film'] for s in shots if s['film']} == set(RECORDED)
    assert [s['film'] for s in shots if s['src']=='ClassPrecision121.png']==['path23']
    assert {s['src'] for s in shots} >= {
        'Action_'+k+'121.png' for k in PALADIN
    } | {'FieldSuitLineup.png', 'GuideFreeze121.png', 'SuitComplete121.png', 'BenchExpandedInspect121.png',
         'Species_04_Split121.png', 'Captain1Tell121.png', 'Wildcoast2Peak121.png'}
    for s in shore+shots+old:
        for link in (s['src'],s['action'],s['guide'],s.get('still')):
            if not link:
                continue
            dest=(GALLERY.parent/unquote(link.split('#')[0])).resolve()
            assert dest.is_relative_to(ROOT) and dest.is_file(),link
        if s['film']:
            assert s['action']=='Classes.html#play/'+s['film']
        assert s['title'] and s['detail'] and s['group'],s
    return shore,shots,old


def launch(engine):
    apps = [Path(os.environ.get('PROGRAMFILES', ''))/'Google/Chrome/Application/chrome.exe',
            Path(os.environ.get('ProgramFiles(x86)', ''))/'Microsoft/Edge/Application/msedge.exe']
    exe = next((str(path) for path in apps if path.is_file()), None)
    return engine.chromium.launch(headless=True,executable_path=exe,args=[
        '--disable-gpu','--disable-accelerated-video-decode','--no-first-run',
        '--disable-background-networking','--renderer-process-limit=2'])


# Install the simulated API before any page script or gamepad listener runs.
# Two animation ticks let the viewer consume one packet and render the result.
PAD = r"""
(()=>{
 let slots=[],bad=false;
 Object.defineProperty(navigator,'getGamepads',{value:()=>{
  if(bad)throw new Error('Synthetic controller disabled');
  return slots;
 }});
 window.samplePad=({keys=[],axes=[],id='test',state='normal'}={})=>{
  bad=state==='error';
  const connected=state!=='unplug';
  slots=[null,connected?{id,index:1,connected,mapping:state==='raw'?'':'standard',
   axes:[0,1,2,3].map(i=>axes[i]||0),
   buttons:Array.from({length:17},(_,n)=>({pressed:keys.includes(n),value:+keys.includes(n)}))}:null];
  window.dispatchEvent(new Event(connected?'gamepadconnected':'gamepaddisconnected'));
 };
})();
"""


def pad(page, *keys, axes=(), identity='test', state='normal'):
    page.evaluate("""args=>new Promise(done=>{
        window.samplePad(args);
        requestAnimationFrame(()=>requestAnimationFrame(()=>done(true)));
    })""",dict(keys=keys,axes=axes,id=identity,state=state))


def press_pad(page, key=None, axes=()):
    # Keep the tap and release together in the browser. An image-decoding
    # backlog between two automation calls can otherwise turn a tap into a hold.
    page.evaluate("""async args=>{
        const pair=()=>new Promise(done=>requestAnimationFrame(()=>requestAnimationFrame(()=>done(true))));
        window.samplePad(args);
        await pair();
        window.samplePad();
        await pair();
    }""",dict(keys=[] if key is None else [key],axes=axes))


def check_pad(page):
    q=page.locator
    selected=lambda:q('.tile[aria-current=true]').get_attribute('data-id')
    edition=lambda:q('[data-release][aria-pressed=true]').get_attribute('data-release')
    group=lambda:q('[data-group][aria-pressed=true]').get_attribute('data-group')
    assert selected()=='Outlands04Cover' and edition()=='farshore' and group()=='All'
    pad(page,2,state='raw')
    pad(page,2,state='error')
    pad(page,2)
    pad(page,axes=(.94,0,0,0))
    assert selected()=='Outlands04Cover' and q('#device').is_hidden()
    pad(page)
    assert q('#device').is_visible()
    press_pad(page,10)
    assert page.evaluate('document.activeElement.dataset.clip')==CLIPS[0][0]
    press_pad(page,14)
    assert page.evaluate('document.activeElement.dataset.clip')==CLIPS[-1][0]
    press_pad(page,1)
    assert page.evaluate("document.activeElement.id==='expand'")
    press_pad(page,15)
    assert selected()=='Outlands20Incoming'
    press_pad(page,axes=(-.94,0))
    assert selected()=='Outlands04Cover'
    press_pad(page,13)
    assert group()=='Outlands'
    press_pad(page,13)
    assert group()=='Lifeline' and selected()=='LifelineMedic'
    press_pad(page,13)
    assert group()=='Cinder Sound' and selected()=='OutlandsYard02'
    press_pad(page,12)
    assert group()=='Lifeline' and selected()=='LifelineMedic'
    press_pad(page,0)
    page.wait_for_function("document.getElementById('zoomImage').naturalWidth===1920")
    assert q('#zoom').is_visible()
    press_pad(page,0)
    assert q('#actual').get_attribute('aria-pressed')=='true'
    left=page.evaluate("document.getElementById('viewport').scrollLeft")
    pad(page,axes=(0,0,.96,0))
    assert page.evaluate("document.getElementById('viewport').scrollLeft")>left
    pad(page)
    press_pad(page,15)
    assert selected()=='LifelineTender' and q('#actual').get_attribute('aria-pressed')=='false'
    press_pad(page,1)
    assert q('#zoom').is_hidden()
    press_pad(page,9)
    assert q('#bindings').get_attribute('open') is not None
    press_pad(page,15)
    assert selected()=='LifelineTender'
    press_pad(page,1)
    assert q('#bindings').get_attribute('open') is None
    press_pad(page,5)
    assert edition()=='highwater' and selected()=='Wildcoast2Peak'
    press_pad(page,5)
    assert edition()=='eclipse' and selected()=='Eclipse'
    press_pad(page,5)
    assert edition()=='farshore' and selected()=='Outlands04Cover'
    # Conflicting buttons, focus loss, a missing pad and a different device
    # returning with navigation held must not move, open a link or fire twice.
    pad(page,2,3)
    pad(page,2)
    pad(page)
    page.evaluate("window.dispatchEvent(new Event('blur'))")
    pad(page,15)
    pad(page,state='unplug')
    pad(page,15)
    pad(page,3,identity='second')
    pad(page,0,identity='test')
    assert selected()=='Outlands04Cover' and q('#zoom').is_hidden()
    pad(page)
    press_pad(page,14)
    assert selected()=='Erase130'
    press_pad(page,11)
    page.wait_for_selector('[data-id=Erase][aria-current=true]')
    assert edition()=='highwater'
    press_pad(page,11)
    page.wait_for_selector('[data-id=Erase130][aria-current=true]')
    assert group()=='Start'
    press_pad(page,1)
    assert group()=='All' and selected()=='Outlands04Cover'
    pad(page,state='unplug')
    assert q('#device').is_hidden()


def check_chart_destinations(page,visible):
    q=page.locator
    gallery=GALLERY.as_uri()
    chart=(GALLERY.parent/'ShoreChart.html').as_uri()
    original=page.viewport_size
    sizes={0:(1280,720),4:(390,844),8:(1600,1200),12:(320,640),16:(1024,768),19:(1680,720)}
    for index,(name,(fragment,selector,text)) in enumerate(FIELD_TRIPS.items()):
        if index in sizes:
            width,height=sizes[index]
            page.set_viewport_size({'width':width,'height':height})
        page.goto(gallery+'#still/'+name)
        page.wait_for_selector('[data-id="'+name+'"][aria-current=true]')
        visible()
        assert page.url.endswith('#farshore/All/'+name)
        assert q('#action').get_attribute('href')=='ShoreChart.html#'+fragment
        assert page.evaluate("""()=>['caption','action','detail','guide','still'].every(id=>{
            const el=document.getElementById(id),r=el.getBoundingClientRect();
            return r.width>0 && r.left>=-1 && r.right<=innerWidth+1 &&
                el.scrollWidth<=el.clientWidth+1 && el.scrollHeight<=el.clientHeight+2;
        })"""),(name,page.viewport_size)
        if index%3==0:
            pad(page)
            page.evaluate("window.samplePad({keys:[2]})")
        elif index%3==1:
            page.keyboard.press('p')
        else:
            q('#action').click()
        page.wait_for_url(chart+'#'+fragment)
        q(selector).wait_for()
        assert text in q(selector).inner_text(),(name,text,q(selector).inner_text())
        assert q('#reachName').inner_text()==('Cinder Sound' if 'reach=cinder' in fragment else 'Lantern Coast')
        if name.startswith('OutlandsYard'):
            site=int(name[-2:])
            assert q('#origin').input_value()=='12' and q('#destination').input_value()==str(site)
            assert q('#district .job h3').inner_text()==YARDS[site//5][1],name
            assert q('#tally strong').inner_text()=='0 / 50',name
        if name=='Outlands33CinderChart':
            assert q('#ferry2').get_attribute('class')=='boat chosen'
            assert 'Salt Orchard' in q('#ferry2').get_attribute('title')
        page.go_back()
        visible()
        assert q('.tile[aria-current=true]').get_attribute('data-id')==name
    page.set_viewport_size(original)
    print('PASS 22 Outlands chart links and return trips, 10 captured Cinder Sound orders and both atlases')


def check_destinations(page,visible):
    gallery=GALLERY.as_uri()
    q=page.locator
    # Exercise live links. Acceptance depends on the planner opening the
    # correct lesson, target or movie, not simply landing on a local file.
    def select(stem):
        page.goto(gallery+'#still/'+stem)
        page.wait_for_selector('[data-id="'+stem+'"][aria-current=true]')
        visible()
        assert page.url.endswith('#farshore/All/'+stem)
    def follow(key,href,selector,text=''):
        if isinstance(key,int):
            pad(page)
            page.evaluate("key=>window.samplePad({keys:[key]})",key)
        else:
            page.keyboard.press(key)
        file,fragment=href.split('#')
        page.wait_for_url((GALLERY.parent/unquote(file)).resolve().as_uri()+'#'+fragment)
        node=q(selector).first
        node.wait_for()
        if text:
            assert text.casefold() in node.inner_text().casefold(),(href,selector,node.inner_text())
    for stem,key,href,selector,text in (
        ('Outlands04Cover',2,'DeckDrill.html#aim','#heading','Fire from cover'),
        ('Outlands15Critical','p','DeckDrill.html#camera','#heading','view'),
        ('LanceOrder130','p','DeckDrill.html#radio','#heading','Sky Lances'),
        ('SequenceReply130','p','DeckDrill.html#class','#heading','three casts'),
        ('SequenceFinish130','p','Classes.html#play/path288','#powerSheet[open] #artTitle','Tacking turn'),
        ('Outlands07Arrival','p','ShoreChart.html#C3-C4','h2:has-text("Evenfall")','Evenfall'),
        ('OutlandsLine05Ferry','p','ShoreChart.html#E3-F3','h2:has-text("The Salt Road")','The Salt Road'),
        ('OutlandsLine08Complete','p','ShoreChart.html#F3-G3','h2:has-text("Aurora Lane")','Aurora Lane'),
        ('FarShoreTitle130','p','FirstSector.html#try/0/0','#role','Gunner'),
        ('GravemastCast130','p','Wardens.html#fight/54/0','#title','Gravemast'),
        ('SignalEcho130','p','Contacts.html#specter','#drills[open] #drillEcho[aria-pressed=true]','Specter'),
        ('SignalCut130',2,'Contacts.html#sapper','#drills[open] #drillLine[aria-pressed=true]','Sapper'),
        ('LifelineMedic',3,'../Start%20Here.html#read/Lifeline','#article','Sky Lances'),
        ('LanceLaunch130',8,'FarShore.html#still/LanceLaunch130','#gallery[open] #still',''),
        ('Outlands04Cover','r','FarShore.html#still/Outlands04Cover','#gallery[open] #still',''),
    ):
        select(stem)
        follow(key,href,selector,text)
        if '#still/' in href:
            # Replace this history entry so Back returns to the selected scene.
            targets=[stem]+([k for k,_ in NOTE_STILLS] if key=='r' else [])
            for frame in targets:
                page.evaluate("id=>location.replace('#still/'+id)",frame)
                page.wait_for_function("""stem=>{
                    const shot=document.getElementById('still');
                    return shot.closest('dialog').open && shot.currentSrc.endsWith('/'+stem+'.png') &&
                        shot.complete && shot.naturalWidth===1920 && shot.naturalHeight===1080;
                }""",arg=frame)
        page.go_back()
        visible()
        assert q('.tile[aria-current=true]').get_attribute('data-id')==stem
    select('FarShoreTitle130')
    for movie,*_ in CLIPS:
        assert q('[data-clip='+movie+']').get_attribute('href')=='FarShore.html#clip/'+movie
    pad(page)
    press_pad(page,10)
    for _ in range([row[0] for row in CLIPS].index('pilot48')):
        press_pad(page,15)
    assert page.evaluate("document.activeElement.dataset.clip==='pilot48'")
    page.evaluate("window.samplePad({keys:[0]})")
    page.wait_for_url((GALLERY.parent/'FarShore.html').as_uri()+'#clip/pilot48')
    for movie,*_ in CLIPS:
        page.evaluate("key=>location.replace('#clip/'+key)",movie)
        page.wait_for_function("""key=>{
            const trigger=document.activeElement,video=document.getElementById('take');
            return trigger?.dataset.take===key && video.readyState>=2 && video.videoWidth>0 &&
                   video.currentSrc===new URL(trigger.dataset.file,document.baseURI).href;
        }""",arg=movie)
    page.go_back()
    visible()
    assert q('.tile[aria-current=true]').get_attribute('data-id')=='FarShoreTitle130'


def check_shore(page,shore,fit,visible):
    q=page.locator
    key=page.keyboard.press
    js=page.evaluate
    assert q('.tile').count()==len(shore)
    assert q('#caption').inner_text()=='Under cover at Compass Dock'
    assert q('[data-release=farshore]').inner_text().replace('\n',' ')=='Far Shore 1.3.0'
    assert q('[data-release=highwater]').inner_text().replace('\n',' ')=='Highwater 1.2.1'
    assert q('#reels').is_hidden() and q('#newReels').is_visible()
    assert [a for a in q('.nav a').evaluate_all('links=>links.map(a=>a.getAttribute("href"))')]==[
        '../Start%20Here.html','Expedition.html','FarShore.html']
    fit(1280,720,'far-shore-720')
    assert js("document.querySelector('figcaption').getBoundingClientRect().bottom<=innerHeight")
    check_pad(page)
    fit(360,800,'far-shore-pad')
    check_pad(page)
    fit(1440,970,'far-shore-desktop')
    key('v')
    key('ArrowRight')
    assert js('document.activeElement.dataset.clip')==CLIPS[1][0]
    key('Escape')
    assert js("document.activeElement.id==='expand'")
    key('?')
    assert q('#bindings').get_attribute('open') is not None
    key('Escape')
    assert q('#bindings').get_attribute('open') is None
    key('PageDown')
    key('PageDown')
    assert q('#collection').inner_text().casefold()=='lifeline'
    key('PageUp')
    assert q('#collection').inner_text().casefold()=='outlands'
    key('[')
    assert q('#caption').inner_text()=='Eclipse'
    key(']')
    assert q('#caption').inner_text()=='Under cover at Compass Dock'
    key('/')
    q('#query').fill('Sky Lances')
    assert q('.tile').count()==2
    key('Enter')
    key('ArrowRight')
    assert q('#main').get_attribute('src')=='LanceLaunch130.png'
    saved=page.url
    page.reload()
    visible()
    assert saved==page.url and q('#query').input_value()=='Sky Lances'
    key('z')
    page.wait_for_function("document.getElementById('zoomImage').naturalWidth===1920")
    key('z')
    start=js("document.getElementById('viewport').scrollLeft")
    key('d')
    assert js("document.getElementById('viewport').scrollLeft")>start
    key('Escape')
    assert q('#zoom').is_hidden()
    key('Escape')
    assert q('.tile').count()==len(shore)
    # All stills must decode and keep their destinations as navigation wraps.
    for row in shore:
        page.wait_for_function("""key=>{
            const img=document.getElementById('main');
            return img.currentSrc.endsWith('/'+key+'.png') && img.complete &&
                img.naturalWidth===1920 && img.naturalHeight===1080;
        }""",arg=row['id'])
        assert page.url.endswith('#farshore/All/'+row['id'])
        assert q('#action').get_attribute('href')==row['action']
        assert q('#guide').get_attribute('href')==row['guide']
        assert (q('#still').get_attribute('href') or '')==row['still']
        key('ArrowRight')
    assert q('#caption').inner_text()==shore[0]['title']
    for group,n in SHORE.items():
        q('[data-group="'+group+'"]').click()
        visible()
        assert q('.tile').count()==n
        assert q('.tile[tabindex="0"]').count()==1
        if group=='Cinder Sound':
            assert page.url.endswith('#farshore/Cinder%20Sound/OutlandsYard02')
            page.reload()
            visible()
            assert q('.tile').count()==10 and q('#collection').inner_text().casefold()=='cinder sound'
            q('.tile').first.focus()
            key('End')
            page.wait_for_selector('[data-id=OutlandsYard47][aria-current=true]')
            key('Home')
            page.wait_for_selector('[data-id=OutlandsYard02][aria-current=true]')
    q('[data-id=Slots130]').click()
    key('c')
    page.wait_for_selector('[data-id=Slots][aria-current=true]')
    assert q('#main').get_attribute('src')=='Slots121.png'
    key('c')
    page.wait_for_selector('[data-id=Slots130][aria-current=true]')
    assert q('#main').get_attribute('src')=='Slots130.png'
    for w,h in ((1920,1080),(1440,970),(1366,768),(1140,740),(1024,768),(920,742),
                (820,740),(740,1024),(540,780),(390,844),(320,640)):
        fit(w,h,'far-shore-'+str(w))
        if w<=440:
            assert js("""()=>{
                const filters=document.getElementById('filters');
                const [all,...groups]=Array.from(filters.children,e=>e.getBoundingClientRect());
                return all.width>=filters.clientWidth-1 && groups.length===9 &&
                  new Set(groups.map(r=>r.top)).size===3 && groups.every(r=>r.top>=all.bottom);
            }"""),('collection grid',w)
        assert js("""()=>['.editions','.help','#compare','#action','#guide','#category','.keyline']
          .map(s=>document.querySelector(s)).filter(e=>e.getBoundingClientRect().height>0)
          .every(e=>{const b=e.getBoundingClientRect();return b.left>=-1&&b.right<=innerWidth+1})""")
    q('#bindings summary').click()
    assert js("document.querySelector('.help').scrollWidth<=document.querySelector('.help').clientWidth+1")
    q('#dismiss').click()
    page.set_viewport_size(dict(width=1366,height=870))
    for tail in ('#not-a-release/All/unknown','#farshore/Bad/%XX','#farshore//missing'):
        page.goto(GALLERY.as_uri()+tail)
        page.wait_for_function("location.hash==='#farshore/All/Outlands04Cover'")
        page.wait_for_selector('[data-id=Outlands04Cover][aria-current=true]')
        visible()


def check_touch(page):
    """Exercise taps plus directional and canceled drags without a controller."""
    page.goto(GALLERY.as_uri())
    q=page.locator
    selected=lambda:q('.tile[aria-current=true]').get_attribute('data-id')
    def gesture(dx,dy,cancel=False):
        page.evaluate("""({dx,dy,cancel})=>{
          const button=document.getElementById(document.getElementById('zoom').open?'zoomTarget':'expand');
          const fire=(type,x,y)=>button.dispatchEvent(new PointerEvent(type,{
              pointerType:'touch',pointerId:8,isPrimary:true,clientX:x,clientY:y,bubbles:true}));
          fire('pointerdown',150,90);
          if(cancel)fire('pointercancel',150,90);
          fire('pointerup',150+dx,90+dy);
        }""",dict(dx=dx,dy=dy,cancel=cancel))
    q('[data-group=Lifeline]').tap()
    assert selected()=='LifelineMedic'
    gesture(-65,80)
    gesture(-91,3,True)
    assert selected()=='LifelineMedic'
    gesture(-90,2)
    assert selected()=='LifelineTender'
    q('#expand').tap()
    assert q('#zoom').is_visible()
    gesture(90,2)
    assert selected()=='LifelineMedic'
    q('#actual').tap()
    gesture(-90,2)
    assert selected()=='LifelineMedic' and q('#actual').get_attribute('aria-pressed')=='true'
    q('#close').tap()
    assert q('#zoom').is_hidden()
    q('[data-release=eclipse]').tap()
    assert selected()=='Eclipse'
    q('[data-release=farshore]').tap()
    assert selected()=='Outlands04Cover'


def review(browser, preview=None):
    shore,live,old = inspect_index()
    context = browser.new_context(offline=True,reduced_motion='reduce',
                                  viewport={'width':1440,'height':970})
    context.add_init_script(PAD)
    issues=[]
    context.on('request',lambda r: None if r.url.startswith(('file:','data:','blob:')) else issues.append(r.url))
    page=context.new_page()
    page.on('pageerror',lambda e:issues.append(str(e)))
    page.on('console',lambda m:issues.append(m.text) if m.type=='error' else None)
    page.set_default_timeout(12000)
    q=page.locator
    js=page.evaluate
    key=page.keyboard.press
    gallery=GALLERY.as_uri()
    def visible():
        page.wait_for_function("()=>{let i=document.getElementById('main');return i.complete && i.naturalWidth>0}")
        assert q('.tile[aria-current=true]').count()==1
        assert q('.tile[aria-current=true] strong').inner_text()==q('#caption').inner_text()
        assert js("""()=>Array.from(document.querySelectorAll('a[href]')).every(a=>a.protocol==='file:')""")
    def fit(width,height,tag):
        page.set_viewport_size(dict(width=width,height=height))
        visible()
        assert js('document.documentElement.scrollWidth<=innerWidth'),('overflow',tag,width)
        assert js("""()=>['#caption','#detail','#filters','#query','#main','#position'].every(sel=>{
          const el=document.querySelector(sel),p=el.getBoundingClientRect();
          return p.left>=-1 && p.right<=innerWidth+1 && p.height>0 && el.scrollWidth<=el.clientWidth+1;
        })"""),('clipping',tag,width)
        if preview:preview(page,tag)
    try:
        page.goto(gallery)
        visible()
        check_shore(page,shore,fit,visible)
        check_chart_destinations(page,visible)
        check_destinations(page,visible)
        q('[data-release=highwater]').click()
        visible()
        assert q('.tile').count()==len(live)
        assert q('#caption').inner_text()=='Palm Island'
        assert {a for a in q('.nav a').evaluate_all('links=>links.map(a=>a.getAttribute("href"))')}=={
            '../Start%20Here.html','Highwater.html','Expedition.html'}
        for w,h in ((1440,970),(1280,720),(1024,768),(880,742),(740,1024),(390,844),(320,640)):
            fit(w,h,str(w))
        fit(1366,900,'desktop')
        # One active tab stop per collection keeps the tab order manageable.
        assert q('.tile[tabindex="0"]').count()==1
        key('ArrowLeft')
        assert q('#caption').inner_text()==live[-1]['title']
        key('ArrowRight')
        q('#next').click()
        visible()
        assert q('#action').get_attribute('href')=='Classes.html#play/path09'
        q('#expand').click()
        page.wait_for_function("()=>document.getElementById('zoomImage').naturalWidth>0")
        assert q('#zoom[open]').count()==1
        q('#actual').click()
        assert q('#actual').get_attribute('aria-pressed')=='true'
        key('ArrowRight')
        assert q('#zoomTitle').inner_text()=='All 24 slots'
        assert q('#actual').get_attribute('aria-pressed')=='false'
        key('Escape')
        assert not q('#zoom').is_visible() and q('#action').get_attribute('href')=='Armorer.html'
        q('#prev').click()
        key('/')
        assert js("document.activeElement.id==='query'")
        q('#query').fill('oathkeeper paladin')
        assert q('.tile').count()>=2
        remaining = q('#position').inner_text()
        key('ArrowLeft')
        assert q('#position').inner_text()==remaining
        q('#query').fill('no such scene')
        assert q('#empty').is_visible() and not q('#gallery').is_visible()
        q('#reset').click()
        assert q('.tile').count()==len(live)
        for group in {s['group'] for s in live}:
            q('[data-group="'+group+'"]').click()
            assert q('.tile').count()==sum(s['group']==group for s in live)
            assert q('.tile[tabindex="0"]').count()==1
        q('[data-group="Wildcoast"]').click()
        q('#query').fill('Lava Fields')
        assert q('#caption').inner_text()=='Lava Fields' and q('#next').is_disabled()
        saved=page.url
        page.reload()
        visible()
        assert page.url==saved and q('#query').input_value()=='Lava Fields'
        q('#clear').click()
        q('.tile').first.focus()
        key('End')
        assert q('#position').inner_text()=='6 / 6'
        key('Home')
        assert q('#position').inner_text()=='1 / 6'
        q('[data-release=eclipse]').click()
        assert q('.tile').count()==len(old) and q('#reels').is_hidden()
        for group,n in HISTORY.items():
            q('[data-group="'+group+'"]').click()
            visible()
            assert q('.tile').count()==n
        q('[data-group=Bosses]').click()
        q('#query').fill('molten titan')
        visible()
        assert q('#main').get_attribute('src')=='MOLTEN%20TITAN.png'
        key('Escape')
        q('[data-release=highwater]').click()
        q('[data-group=Classes]').click()
        q('#query').fill('shield psalm')
        fit(375,810,'follow-up')
        assert q('#action').get_attribute('href')=='Classes.html#play/echo045'
        q('#expand').click()
        q('#zoomTarget').click()
        assert js('document.getElementById("viewport").scrollWidth>innerWidth')
        q('#close').click()
        page.set_viewport_size({'width':1280,'height':820})
        q('[data-group=All]').click()
        # Exercise each actual jump to the planner and confirm the decoded clip.
        # The planner keeps its current save independent of these action links.
        targets = {s['film']:s['id'] for s in live if s['film']}
        for cue in PALADIN:
            assert q('[data-play='+cue+']').get_attribute('href')=='Classes.html#play/'+cue
        for cue,scene in targets.items():
            q('[data-id="'+scene+'"]').click()
            visible()
            assert q('#action').get_attribute('href')=='Classes.html#play/'+cue
            q('[data-play='+cue+']' if cue in PALADIN else '#action').click()
            page.wait_for_url((GALLERY.parent/'Classes.html').as_uri()+'#play/'+cue)
            q('#powerSheet[open]').wait_for()
            page.wait_for_function("""cue=>{
                const f=document.getElementById('film');
                return f && f.readyState>=2 && f.videoWidth>0 &&
                    f.currentSrc.endsWith('/ClassesMedia/'+cue+'.mp4')
            }""",arg=cue)
            assert q('#artTitle').inner_text().casefold()==RECORDED[cue].casefold(), (cue,q('#artTitle').inner_text())
            page.go_back()
            visible()
            assert q('.tile[aria-current=true]').get_attribute('data-id')==scene
        mobile=browser.new_context(offline=True,reduced_motion='reduce',has_touch=True,
                                   viewport=dict(width=360,height=780))
        mobile.add_init_script(PAD)
        try:
            touch=mobile.new_page()
            touch.on('pageerror',lambda e:issues.append(str(e)))
            touch.on('console',lambda m:issues.append(m.text) if m.type=='error' else None)
            check_touch(touch)
        finally:
            mobile.close()
        assert not issues,issues
        print(f'PASS {len(shore)} Far Shore, {len(live)} Highwater and {len(old)} Eclipse scenes, '
              f'{len(targets)} decoded legacy actions, 13 widths, archive comparison, filters, '
              'synthetic Xbox, neutral reconnect, touch, keyboard, zoom and local navigation.')
    finally:
        context.close()


if __name__=='__main__':
    if not __debug__:
        raise RuntimeError('Assertions must be enabled')
    with sync_playwright() as engine:
        browser=launch(engine)
        try:
            review(browser)
        finally:
            browser.close()

