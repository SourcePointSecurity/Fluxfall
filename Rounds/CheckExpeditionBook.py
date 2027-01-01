"""Check Expedition data, links, navigation, MP4 and live 3D with one offline browser.

python -B Rounds/CheckExpeditionBook.py
python -B Rounds/CheckExpeditionBook.py --windows Windows/PvE/Playbook.html
"""
import argparse
import base64
import json
import os
import re
import shutil
import tempfile
import time
from pathlib import Path
from urllib.parse import unquote, urlsplit

from ExpeditionBook import ROOT, build, compose, read
from OperatorPortraits import roster_art, verify_portrait

def loadout(kit, action=0):
    suffix = '/' + kit['clips'][action]['kind'].lower() if action else ''
    return '#loadouts/' + kit['hero'].lower() + suffix

def checkpage(path, windows):
    content = read(path)
    assert content == compose(ROOT, windows), f'Rebuild {path}'
    assert '%%' not in content
    ids = re.findall(r'\bid="([\w-]+)"', content)
    assert len(set(ids)) == len(ids), 'Duplicate IDs'
    parent = path.parent
    assets = parent.parent/'Handbook' if windows else parent
    start = parent.parent/'Start Here.html'
    # Read only literal anchors and registered article names from the handbook.
    handbook = start.read_bytes()
    assert b'id="expedition"' in handbook
    pages = {v.decode() for v in re.findall(rb'\{"name":"([^"]+)","group":', handbook)}
    del handbook
    articles = {'Welcome','ThreadGate','GlassMarshal','Compass','Classes','Arcanum','RangeHouse','Wardens'}
    assert not articles-pages, articles-pages
    links = set(re.findall(r'<a\b[^>]*\bhref="([^"]+)"', content))
    for link in links:
        u = urlsplit(link)
        assert not u.scheme and not u.netloc and not u.query, link
        if not u.path:
            assert u.fragment in ('loadouts','keep','practice','practice/garden'), link
            continue
        dest = (parent/unquote(u.path)).resolve()
        assert dest.is_file() and (dest == start or dest.parent == assets), link
        if u.fragment and u.fragment != 'expedition':
            assert u.fragment.startswith('read/') and u.fragment[5:] in pages, link
    data = json.loads(content.split('<script id="catalogue" type="application/json">')[1].split('</script>')[0])
    assert len(data['scenes']) == 5
    kits = data['kits']
    assert len(kits) == 10
    for key in ('hero','role','pet','style','reaction','power'):
        assert len({k[key] for k in kits}) == 10, key
    assert len({k['finish'] for k in kits}) == 8
    assert [k['hero'] for k in kits[:5]] == ['Vega','Moss','Lux','Nyx','Rill']
    assert [k['pet'] for k in kits[5:]] == ['Rime','Brim','Fin','Mica','Lux']
    assert [k['tile'] for k in kits] == ['01','02','03','05','19','43','38','27','44','25']
    assert content.count("const payload='") == 1 and "'wasm-unsafe-eval'" in content
    planner = read(assets/'Classes.html')
    raw = json.JSONDecoder().raw_decode(planner.split('const data=',1)[1])[0]
    assert len(raw['roles']) == 120 and raw['studio'] == data['studio']
    names = read(ROOT/'Source/Flux/Hero.h').split('* Name(int H)',1)[1].split('};',1)[0]
    art = roster_art(ROOT, re.findall(r'TEXT\("([A-Z]+)"\)', names))
    partners = read(assets/'Partners.html')
    pets = json.JSONDecoder().raw_decode(partners.split('const pets=',1)[1])[0]
    schools = json.JSONDecoder().raw_decode(partners.split('const schools=',1)[1])[0]
    assert len(pets) == 20 and {p['name'] for p in pets} == {p['pet'] for k in kits for p in (k,k['shore'])}
    assert re.search(r"const payload='([^']+)'",content)[1] == re.search(r"const payload='([^']+)'",planner)[1]
    studio = raw['studio']
    media = assets/'ClassesMedia'
    text = read(media/'cues.js')
    times = json.loads(text[text.index('{'):text.rindex('}')+1])
    assert len(times) == 989
    for number,kit in enumerate(kits):
        verify_portrait(art[kit['hero'].upper()], kit['image'])
        alt = kit['shore']
        pet = next(p for p in pets[10:] if p['name'] == alt['pet'])
        assert alt['branch'] in pet['trees'] and pet['move'] in alt['assist'] and pet['art'][0] in alt['assist']
        assert alt['trigger'] in kit['spell'] and schools.index(alt['trigger']) in pet['affinity']['choices']
        assert pet['affinity']['benefit'] in alt['link'] and alt['trigger'] in alt['link']
        assert kit['first'] and kit['power'] and kit['crest'] in ids
        ident = int(kit['crest'].removeprefix('crest'))
        role, slot = raw['roles'][ident], kit['slot']
        path = role['lanes'][slot]
        assert (kit['role'],kit['lane'],kit['first']) == (role['name'],path['name'],role['nodes'][slot]['name'])
        assert kit['sheet'] == studio['sheets'][ident//24]
        assert kit['position'] == f'row {ident%24//4+1}, column {ident%4+1}'
        assert (ident >= studio['original']) == (number >= 5)
        assert [c['kind'] for c in kit['clips']] == ['Signature','Branch','Alternate','Follow-up']
        assert [c['key'] for c in kit['clips']] == [f'power{ident:02}', f'path{ident*3+slot:02}',
                f'form{ident*6+slot*2:03}', f'echo{ident*15+slot:03}']
        assert [c['title'] for c in kit['clips']] == [role['power'],path['cast']['name'],
                path['forms'][0]['name'],path['echoes'][0]['name']]
        for clip in kit['clips']:
            stem = clip['key']
            assert clip['ability'] == ('../Handbook/' if windows else '')+'Classes.html#play/'+stem,clip['ability']
            assert clip['live'] == (number >= 5)
            if clip['live']:
                assert stem not in times and clip['cue'] == (studio['cue']+.1)/studio['hz'],stem
            else:
                assert 0 < times[stem] == clip['cue'], stem
                assert (media/(stem+'.mp4')).stat().st_size > 0
    assert len({c['key'] for k in kits for c in k['clips']}) == 40
    print(f'Links OK | {len(links)} destinations | {len(kits)} loadouts | {len(times)} cues', flush=True)
    return kits, media

def browsercheck(path, kits, media, tmp, views, windows):
    from playwright.sync_api import sync_playwright
    os.environ['TEMP'] = os.environ['TMP'] = os.environ['TMPDIR'] = str(tmp)
    # Exercise the other directory layout in the same browser. Copy one clip
    # so its missing neighbor also exercises graceful fallback.
    if windows:
        package = build(ROOT, tmp/'Test source'/'Previews'/'Expedition.html')
        expect = package.parent/'ClassesMedia'
    else:
        package = build(ROOT, tmp/'Test Windows'/'PvE'/'Playbook.html', windows=True)
        expect = package.parent.parent/'Handbook'/'ClassesMedia'
    expect.mkdir(parents=True)
    shutil.copyfile(media/'power00.mp4',expect/'power00.mp4')
    with sync_playwright() as pw:
        local = next((x for x in [Path(os.environ.get('BROWSER_BIN','')),
            Path('C:/Program Files/Google/Chrome/Application/chrome.exe'),
            Path('C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'),
            Path(pw.chromium.executable_path)] if x.is_file()),None)
        if not local:
            raise SystemExit('Need Playwright Chromium or installed Chrome or Edge')
        browser = pw.chromium.launch(headless=True, executable_path=str(local), timeout=30000,
            args=['--disable-gpu','--disable-accelerated-video-decode','--disable-background-networking','--no-first-run'])
        ctx = browser.new_context(viewport={'width':1440,'height':960},offline=True)
        page = ctx.new_page()
        page.set_default_timeout(8000)
        issues, urls, requested = [], set(), set()
        page.on('pageerror',lambda e:issues.append(str(e)))
        page.on('request',lambda req:requested.add(req.url) if req.url.startswith('file:') else
                None if req.url.startswith('data:') else issues.append(req.url))
        page.add_init_script("""
            window.pad={mapping:'standard',index:2,id:'Expedition QA',connected:true,axes:[0,0,0,0],
             buttons:Array.from({length:17},()=>({pressed:false,value:0}))};
            window.attached=false;
            Object.defineProperty(navigator,'getGamepads',{value:()=>attached?[null,null,pad]:[]});
            """)
        js, loc = page.evaluate, page.locator
        def wait(expression, arg=None):
            # Playwright's string predicate runner uses eval. The offline page
            # deliberately disallows eval, so poll ordinary evaluate calls.
            until = time.monotonic()+8
            while not js(expression, arg):
                assert not issues,issues
                assert time.monotonic()<until,(expression, js("location.hash"), loc('#status').inner_text(),
                    js("Array.from(document.querySelectorAll('video'),v=>[v.currentSrc,v.currentTime,v.duration,v.paused])"))
                page.wait_for_timeout(30)
        def go(target):
            page.goto(target)
            assert not issues,issues
            wait('!!document.querySelector("#selector .choice[aria-pressed=true]")')
        def shot(name,width,height):
            page.set_viewport_size(dict(width=width,height=height))
            wait('Array.from(document.images).every(i=>!i.getAttribute("src") || (i.complete && i.naturalWidth))')
            js("()=>new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(()=>resolve(1))))")
            assert js('document.documentElement.scrollWidth<=innerWidth'),name
            clipped = js("""() => Array.from(document.querySelectorAll('button, .tag, .chain strong, .kit h2, .keyline, nav a'))
                 .filter(b=>b.clientWidth && b.scrollWidth>b.clientWidth+2).map(b=>b.textContent.slice(0,55))""")
            assert not clipped,(name,clipped)
            assert 'undefined' not in loc('body').inner_text(),name
            urls.update(js("Array.from(document.querySelectorAll('a[href]'),a=>a.getAttribute('href'))"))
            if name in views:
                picture=page.screenshot(animations='disabled',type='jpeg',quality=76)
                print('FRAME '+name+' '+base64.b64encode(picture).decode(),flush=True)
            assert not issues,issues
        def on(mark):
            if mark['live']:
                wait("""exp=>{const v=document.querySelector('video'),c=document.querySelector('#rehearsal');
                    return v.hidden && v.paused && !v.hasAttribute('src') && !c.hidden && c.dataset.action===exp.key
                        && Number(c.dataset.frame)===45 && document.querySelector('#toggle span').textContent==='Play'
                        && document.querySelector('#timer').textContent.startsWith(exp.cue.toFixed(2)+' / ')}""",arg=mark)
                assert js("""()=>{const c=document.querySelector('#rehearsal');
                    const p=c.getContext('2d').getImageData(0,0,c.width,c.height).data;
                    const colors=new Set();
                    for(let i=0;i<p.length;i+=404)colors.add((p[i]<<16)+(p[i+1]<<8)+p[i+2]);
                    return colors.size>35 && c.width=== (c.clientWidth*devicePixelRatio>670?1280:640)
                        && c.height===c.width*9/16}"""),mark['key']
            else:
                wait("""exp=>{const v=document.querySelector('video'),c=document.querySelector('#rehearsal');
                    return !v.hidden && c.hidden && !c.dataset.action && v.readyState>=2 && v.paused && !v.seeking
                        && v.currentSrc.endsWith('/'+exp.key+'.mp4') && v.duration>exp.cue && Math.abs(v.currentTime-exp.cue)<.025}""",arg=mark)
            assert loc('#clipTitle').inner_text()==mark['title']
            assert mark['mark'] in loc('#clipCue').inner_text()
            directory = expect if page.url.startswith(package.as_uri()) else media
            assert js("document.getElementById('ability').href")==directory.parent.as_uri()+'/Classes.html#play/'+mark['key']
            assert loc('#ability').get_attribute('data-key')==mark['key']
            assert mark['title'] in loc('#ability').get_attribute('aria-label')
            assert js("document.getElementById('seek').hasAttribute('data-found')")
        def ability_links(directory, packaged):
            # Check every operator and every recording type without loading the planner.
            # Reading src immediately also covers a click before the video decodes.
            results = js("""() => {
                const rows=[];
                for(const card of document.querySelectorAll('#selector button')){
                    card.click();
                    for(const button of document.querySelectorAll('#clipChoices button')){
                        button.click();
                        const link=document.getElementById('ability');
                        rows.push([document.querySelector('video').src,link.dataset.key,link.getAttribute('href'),link.href,location.hash]);
                    }
                }
                return rows;
            }""")
            base = directory.parent.as_uri()+'/'
            prefix = '../Handbook/' if packaged else ''
            expected = []
            for kit in kits:
                for number,clip in enumerate(kit['clips']):
                    key = clip['key']
                    target = 'Classes.html#play/'+key
                    expected.append(['' if clip['live'] else base+'ClassesMedia/'+key+'.mp4',
                                     key,prefix+target,base+target,loadout(kit,number)])
            assert results==expected,[(a,b) for a,b in zip(results,expected) if a!=b]
            assert len(results)==40 and not issues,issues
            on(kits[-1]['clips'][-1])
        def tap(i):
            # Browser frame cadence varies under software decoding. Keep both
            # the press and release visible for two actual input polls.
            js("""async i=>{
                const frames=()=>new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(resolve)));
                pad.buttons[i].pressed=true;await frames();pad.buttons[i].pressed=false;await frames();
            }""",i)
        def where():
            return js('location.hash')
        def choose(sel,i):
            loc('#'+sel+' button').nth(i).click()
        def press(key):
            page.keyboard.press(key)
        go(path.as_uri())
        wait("document.querySelector('video').currentTime>.10")
        loc('#seek').click()
        on(kits[0]['clips'][0])
        shot('desktop',1440,960)
        assert js('document.querySelector("video").muted')
        press('Space')
        wait("!document.querySelector('video').paused")
        press('Space')
        assert js('document.querySelector("video").paused')
        loc('#repeat').click()
        wait("!document.querySelector('video').paused && document.querySelector('video').currentTime>.08")
        loc('#toggle').click()
        assert js('document.querySelector("video").paused')
        loc('#timeline').click(position={'x':50,'y':10})
        wait("!document.querySelector('video').seeking")
        assert js('document.querySelector("video").currentTime < document.querySelector("video").duration*.2')
        assert js("document.body.dispatchEvent(new KeyboardEvent('keydown',{key:'t',ctrlKey:true,bubbles:true,cancelable:true}))")
        assert where()=='#loadouts/vega'
        for n,kit in enumerate(kits):
            if n==5:choose('groups',1)
            choose('selector',n)
            assert loc('#groups button').nth(n//5).get_attribute('aria-pressed')=='true'
            assert kit['hero'] in loc('#activeKit').text_content()
            assert kit['pet'] in loc('#activeKit').text_content()
            assert all(kit[k] in loc('.setup').inner_text() for k in ('tile','sheet','position','first'))
            assert kit['branch'] in loc('#species').text_content()
            assert kit['pet'] == loc('.kit [data-put=pet]').inner_text()
            href = where()
            assert loc('#selector .portrait img').nth(n).evaluate('img => img.complete && img.naturalHeight > img.naturalWidth')
            if n%2:press('p')
            else:choose('partners',1)
            alternate = kit['shore']
            assert where() == href and alternate['pet'] in loc('#activeKit').text_content()
            assert alternate['pet'] == loc('.setup [data-put=pet]').inner_text()
            assert alternate['branch'] in loc('#species').inner_text()
            assert alternate['assist'] == loc('#assist').inner_text() and alternate['link'] == loc('#partnerLink').inner_text()
            assert loc('#partners button').nth(1).get_attribute('aria-pressed') == 'true'
            if n==0:shot('shore',1440,960)
            choose('partners',0)
            assert kit['assist'] == loc('#assist').inner_text() and loc('#partnerLink').is_hidden()
            assert kit['power'] in loc('.chain').inner_text()
            assert kit['finish'] in loc('#combo').inner_text()
            assert kit['reaction'] in loc('#reaction').inner_text() and kit['bonus'] in loc('#reaction').inner_text()
            for i,mark in enumerate(kit['clips']):
                choose('clipChoices',i)
                # Exercise Find effect even when metadata has not loaded yet.
                if i%2:press('v')
                else:loc('#seek').click()
                on(mark)
                assert where()==loadout(kit,i)
                if mark['live']:
                    loc('#repeat').click()
                    wait("""()=>{const frame=Number(document.querySelector('#rehearsal').dataset.frame);
                         return frame>0&&frame<44&&document.querySelector('#toggle span').textContent==='Pause'}""")
                    press('v');on(mark)
                if n==4 and i==3:shot('followup',1100,920)
                if n==5 and i==0:shot('newloadout',1440,960)
        # One shared timeline. Mouse seek, pause, resize and a live preference change.
        loc('#timeline').click(position={'x':50,'y':10})
        wait("Number(document.querySelector('#rehearsal').dataset.frame)<10")
        loc('#rehearsal').click()
        wait("Number(document.querySelector('#rehearsal').dataset.frame)>11")
        page.emulate_media(reduced_motion='reduce')
        on(kits[-1]['clips'][3])
        shot('livecompact',1366,768)
        assert js("document.querySelector('#seek').getBoundingClientRect().bottom<=innerHeight")
        on(kits[-1]['clips'][3])
        shot('livewide',1440,960)
        on(kits[-1]['clips'][3])
        page.emulate_media(reduced_motion='no-preference')
        print('Playback OK | 20 MP4s and 20 live 3D actions | play, seek, pause and effect markers',flush=True)
        press('ArrowRight')
        assert where()==loadout(kits[0],3)
        assert loc('#clipTitle').inner_text()==kits[0]['clips'][3]['title']  # remembered per operator
        choose('clipChoices',0)
        press('e');press('e');press('q');press('v');on(kits[0]['clips'][1])
        press('t')
        assert where()=='#keep/1' and js('!document.querySelector("video").hasAttribute("src")')
        for n in range(4):
            choose('selector',n)
            shot('keep'+str(n+1),1440,960)
            assert where()==f'#keep/{n+1}'
        for k in [0,1]:
            choose('offers',k)
            for j in range(4):
                choose('seals',j)
                values=[loc('#'+el).inner_text() for el in ('xp','alloy','seconds')]
                assert values==[str([100,260][k]+80*j),str(25+15*j),f'{4+j}s'],values
        loc('#proceed').click()
        assert where()=='#practice/lab'
        for n in range(3):
            choose('selector',n)
            shot('practice'+str(n+1),1280,900)
        loc('#another').click()
        assert where()==loadout(kits[0],1)
        press('g');assert where()==loadout(kits[-1],3)
        press('g');assert where()==loadout(kits[0],1)
        # Connection, suppressed first event, held button, rearmed trigger and analog browsing.
        js('pad.buttons[0].pressed=true;attached=true')
        wait("document.querySelector('#pad').hasAttribute('data-on')")
        page.wait_for_timeout(100)
        assert js('!document.querySelector("video").paused')
        js('pad.buttons[0].pressed=false')
        page.wait_for_timeout(95)
        tap(0);assert js('document.querySelector("video").paused')
        tap(10)
        assert loc('#petKey').inner_text() == 'L3'
        assert kits[0]['shore']['pet'] == loc('.kit [data-put=pet]').inner_text()
        assert js('document.querySelector("video").paused')
        tap(10)
        assert kits[0]['pet'] == loc('.kit [data-put=pet]').inner_text()
        tap(15);assert where()==loadout(kits[1],3)
        assert loc('#clipTitle').inner_text()==kits[1]['clips'][3]['title']
        tap(7);tap(5);on(kits[1]['clips'][0])
        tap(2);wait('!document.querySelector("video").paused')
        js('pad.axes[0]=-.9')
        page.wait_for_timeout(440)
        assert where()==loadout(kits[0],1)
        js('pad.axes[0]=0')
        page.wait_for_timeout(95)
        tap(3);tap(5);on(kits[-1]['clips'][3])
        assert 'LT RT' in loc('#videoKeys').inner_text()
        assert loc('#plannerKey').inner_text()=='LB'
        tap(0);wait("document.querySelector('#toggle span').textContent==='Pause'")
        tap(0);wait("document.querySelector('#toggle span').textContent==='Play'")
        tap(7);tap(5);on(kits[-1]['clips'][0])
        tap(6);tap(5);on(kits[-1]['clips'][3])
        tap(2);wait("document.querySelector('#toggle span').textContent==='Pause'")
        tap(14);tap(5);on(kits[-2]['clips'][3])
        tap(3);assert where()==loadout(kits[0],1)
        tap(8);assert where()=='#keep/4'
        tap(2);assert loc('#xp').inner_text()=='100'
        tap(0);assert loc('#xp').inner_text()=='260'
        tap(7);assert loc('#xp').inner_text()=='340'
        tap(13);assert js('scrollY>0')
        tap(1);assert js('scrollY===0')
        tap(8);assert where()=='#practice/range'
        js('attached=false')
        wait("!document.querySelector('#pad').hasAttribute('data-on')")
        js('pad.buttons[8].pressed=true;attached=true')
        page.wait_for_timeout(150)
        assert where()=='#practice/range'
        js('pad.buttons[8].pressed=false')
        page.wait_for_timeout(100)
        tap(8);assert where()==loadout(kits[0],1)
        js('attached=false')
        press('v')
        assert loc('#plannerKey').inner_text()=='L'
        shot('compact',1366,768)
        assert js("document.querySelector('#seek').getBoundingClientRect().bottom<=innerHeight")
        for width in (1366,1024,900,768,540,390,320):
            shot('loadouts'+str(width),width,844)
        loc('a[href="#practice/garden"]').click()
        assert where()=='#practice/garden' and kits[0]['finish'] in loc('#drillSteps').inner_text()
        for s,key in enumerate(('loadouts','keep','practice')):
            loc('nav a').nth(s).click()
            for n in range((10,4,3)[s]):
                loc('#next').click()
                shot(key+'Mobile'+str(n),320,730)
                assert js("""()=>{const r=document.querySelector('#selector [aria-pressed=true]').getBoundingClientRect();return r.left>=0&&r.right<=innerWidth}""")
        assert not issues,issues
        print('UI OK | 8 contract quotes | 3 drills | keyboard and simulated gamepad | 320-1440 px',flush=True)
        for url in urls:
            if url.startswith('#'):continue
            assert (path.parent/unquote(urlsplit(url).path)).resolve().is_file(),url
        assert {'Welcome','ThreadGate','GlassMarshal','Compass','Classes','Arcanum','RangeHouse','Wardens'} <= {
            link.split('#read/')[-1] for link in urls}
        page.emulate_media(reduced_motion='reduce')
        loc('nav a').first.click()
        ability_links(media,windows)
        # Open a non-signature preview directly and verify it survives a page reload.
        go(path.as_uri()+loadout(kits[7],2))
        page.reload()
        on(kits[7]['clips'][2])
        assert kits[7]['hero'] in loc('#activeKit').text_content()
        loc('a[href="#practice/garden"]').click()
        assert kits[7]['spell'][0] in loc('#drillSteps').inner_text()
        assert kits[7]['pet'] in loc('#drillSteps').inner_text()
        assert js("document.querySelector('#rehearsal').hidden && !document.querySelector('#rehearsal').dataset.action")
        page.set_viewport_size(dict(width=1366,height=768))
        go(package.as_uri())
        on(kits[0]['clips'][0])
        assert js("document.querySelector('video').currentSrc")== (expect/'power00.mp4').as_uri()
        if not windows:
            assert js(r"""Array.from(document.querySelectorAll('a[href]')).every(a=>/^(#|\.\.\/(Handbook\/|Start%20Here\.html))/.test(a.getAttribute('href')))""")
        press('e')
        loc('#error').wait_for(state='visible')
        assert loc('#seek').is_disabled()
        press('q')
        on(kits[0]['clips'][0])
        # An intentionally keyboard-focused button keeps normal Space behavior.
        loc('nav a').last.focus()
        press('Tab')
        assert js("document.activeElement.tagName==='A'")
        press('Tab');press('Tab')
        assert js("document.activeElement.closest('#groups')!==null")
        press('Space');on(kits[5]['clips'][0])
        press('Shift+Tab');press('Space')
        on(kits[0]['clips'][0])
        press('Tab')
        press('Tab')
        press('Tab')
        assert js("document.activeElement.closest('#selector')!==null")
        press('Space')
        assert where()=='#loadouts/moss'
        press('ArrowLeft')
        on(kits[0]['clips'][0])
        assert loc('#error').is_hidden() and not issues,issues
        ability_links(expect,not windows)
        # No attempt to open fictitious movies for the rendered actions.
        assert not {c['key'] for k in kits[5:] for c in k['clips']}.intersection(
            Path(urlsplit(u).path).stem for u in requested if u.endswith('.mp4'))
        # Simulate a browser without WebAssembly. The text and film controls survive.
        page.add_init_script("Object.defineProperty(window,'WebAssembly',{value:undefined})")
        page.reload()
        loc('#error').wait_for(state='visible')
        assert 'WebAssembly' in loc('#remedy').inner_text() and loc('#seek').is_disabled()
        assert kits[-1]['finish'] in loc('#combo').inner_text()
        choose('groups',0)
        on(kits[0]['clips'][0])
        assert not issues,issues
        print('Class links OK | 40 source + 40 Windows links match the selected action',flush=True)
        print('Package OK | offline paths, reduced motion, MP4 and WASM fallback, no remote requests',flush=True)
        browser.close()

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('file',nargs='?',type=Path,default=ROOT/'Previews'/'Expedition.html')
    parser.add_argument('--windows',action='store_true')
    parser.add_argument('--static',action='store_true')
    parser.add_argument('--frames',default='',help='Comma-separated viewport names for in-memory review')
    args=parser.parse_args()
    path=args.file.resolve()
    data,directory=checkpage(path,args.windows)
    if not args.static:
        base=ROOT/'Saved'/'HighSeas'/'Expedition'
        base.mkdir(parents=True,exist_ok=True)
        with tempfile.TemporaryDirectory(prefix='expedition-check-',dir=base) as scratch:
            browsercheck(path,data,directory,Path(scratch).resolve(),args.frames.split(','),args.windows)
