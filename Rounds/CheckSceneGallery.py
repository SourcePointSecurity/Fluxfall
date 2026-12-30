"""Exercise the local source gallery in one disposable, software-only Chromium instance."""
import json
import os
from pathlib import Path
import re
from urllib.parse import unquote

from playwright.sync_api import sync_playwright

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


def inspect_index():
    source = GALLERY.read_text(encoding='utf-8')
    assert source == render(), 'Rebuild the gallery with python -B Rounds/SceneGallery.py'
    assert not re.search(r'(?i)https?:|[A-Z]:[/\\]|%%(?:VERSION|INDEX)%%',source)
    data = json.loads(source.split('<script type="application/json" id="data">')[1].split('</script>')[0])
    shots,old = (data['scenes'][k] for k in ('highwater','eclipse'))
    assert len(shots)>=134 and len(old)==sum(HISTORY.values())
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
    for s in shots+old:
        for link in (s['src'],s['action'],s['guide']):
            if not link:
                continue
            dest=(GALLERY.parent/unquote(link.split('#')[0])).resolve()
            assert dest.is_relative_to(ROOT) and dest.is_file(),link
        if s['film']:
            assert s['action']=='Classes.html#play/'+s['film']
        assert s['title'] and s['detail'] and s['group'],s
    return shots,old


def launch(engine):
    apps = [Path(os.environ.get('PROGRAMFILES', ''))/'Google/Chrome/Application/chrome.exe',
            Path(os.environ.get('ProgramFiles(x86)', ''))/'Microsoft/Edge/Application/msedge.exe']
    exe = next((str(path) for path in apps if path.is_file()), None)
    return engine.chromium.launch(headless=True,executable_path=exe,args=[
        '--disable-gpu','--disable-accelerated-video-decode','--no-first-run',
        '--disable-background-networking','--renderer-process-limit=2'])


def review(browser, preview=None):
    live,old = inspect_index()
    context = browser.new_context(offline=True,reduced_motion='reduce',
                                  viewport={'width':1440,'height':970})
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
        assert not issues,issues
        print(f'PASS {len(live)} Highwater and {len(old)} Eclipse scenes, {len(targets)} decoded planner actions, '
              '8 widths, archive collections, filter, keyboard, zoom and local navigation.')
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

