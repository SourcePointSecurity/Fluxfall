"""Check all 480 class previews and the featured player in a local Fluxfall changelog."""
import argparse
import json
import os
from pathlib import Path

from bs4 import BeautifulSoup


ROOT = Path(__file__).resolve().parents[1]
from FarShoreNotes import PILOTS, MOVIES
FIELD={m[0]:m for m in MOVIES}
FEATURED=(*FIELD,'path09','path10','path11','power03','pilot48','pilot59')
CHORDS = ('LT + Y', 'Y + LB', 'Y + X', 'Y + RB')


def action(role, index):
    return f'power{role:02}' if not index else f'path{role * 3 + index - 1:02}'


def reference(file):
    """Use the planner and cue sheet beside this copy, including relocated Windows builds."""
    doc = BeautifulSoup(file.read_text(encoding='utf-8-sig'), 'html.parser')
    combined = bool(doc.select_one('[data-view="old"]'))
    prefix = 'Previews/' if combined else 'Handbook/' if file.name.lower() == 'release notes.html' else ''
    tools = file.parent / prefix
    source = (tools/'Classes.html').read_text(encoding='utf-8-sig')
    planner = json.JSONDecoder().raw_decode(source.split('<script>const data=', 1)[1])[0]
    roles = planner['roles']
    body = (tools/'ClassesMedia/cues.js').read_text(encoding='utf-8-sig')
    cues = json.loads(body.partition('=')[2].strip().removesuffix(';'))
    assert len(cues) == 989 and len(roles) == len({r['name'] for r in roles}) == 120
    cues.update(PILOTS)
    cues.update({m[0]:(m[4]+.1)/m[5] for m in MOVIES})
    assert (tools/'Crew.html').is_file()
    assert [b['data-take'] for b in doc.select('#featured [data-take]')] == list(FEATURED)
    assert [o['value'] for o in doc.select('#watchClass option')] == [''] + list(map(str, range(120)))
    assert [o.get_text(strip=True) for o in doc.select('#watchClass option')] == [
        'Featured clips', *(r['name'] for r in roles)]
    assert len(doc.select('figure [data-slot]')) == 120 and len(doc.select('[data-reel]')) == 480
    urls = {}
    for b in doc.select('figure [data-reel], figure [data-take]'):
        k = b.get('data-reel', b.get('data-take'))
        highlights = 'Highlights/' if prefix == 'Handbook/' else ''
        url = prefix + (f'{highlights}Shore-{k}-130.mp4' if k in FIELD else f'CrewMedia/{k}.mp4' if k in PILOTS else f'ClassesMedia/{k}.mp4')
        stage=int(b.parent.get('data-slot',-1))>=planner['studio']['original']
        assert b.has_attr('data-stage')==stage,k
        if stage:
            url='rehearsal:'+k
            cues[k]=(planner['studio']['cue']+.1)/planner['studio']['hz']
            assert b['data-file']==url
        else:
            assert b['data-file'] == url and (file.parent/url).stat().st_size > 0, k
        assert abs(float(b['data-at']) - cues[k]) <= .000006 and cues[k] > 0, k
        urls[k] = url
    for i, role in enumerate(roles):
        group = doc.select_one(f'figure [data-slot="{i}"]')
        assert group['aria-label'] == role['name'] + ' actions' and group.has_attr('hidden')
        rows = [('Signature', role['power'], role['summary'], role['wait'])]
        for lane in role['lanes']:
            cast = lane['cast']
            rows.append((lane['name'], cast['name'], cast['guide'], cast['cd']))
        assert len(group.select('button')) == len(rows) == 4
        for j, (b, row) in enumerate(zip(group.select('button'), rows)):
            name, ability, summary, seconds = row
            k, digit = action(i, j), str(j + 3)
            assert (b['data-reel'], b['aria-keyshortcuts']) == (k, digit), k
            assert b.get_text(strip=True) == digit + name, k
            assert b['data-label'] == role['name'] + ' / ' + ability, k
            assert b['data-detail'] == f'{CHORDS[j]} / {digit}. {summary} Base cooldown {seconds:g}s.', k
    return prefix, urls, cues


# Poll the browser's actual input loop. LT uses an analog value without a digital press.
PAD = """
window.testPad = {id:'Notes controller',index:1,connected:false,mapping:'standard',
  axes:[0,0,0,0],buttons:Array.from({length:17},()=>({pressed:false,value:0}))};
Object.defineProperty(navigator,'getGamepads',{value:()=>testPad.connected?[null,testPad]:[]});
window.feed = async ([keys, event])=>{
  testPad.buttons.forEach((b,i)=>{
    b.pressed=i!==6&&keys.includes(i);
    b.value=keys.includes(i)?(i===6?.83:1):0;
  });
  if(event==='gamepadconnected')testPad.connected=true;
  if(event==='gamepaddisconnected')testPad.connected=false;
  if(event)window.dispatchEvent(new Event(event));
  for(let i=0;i<3;i++)await new Promise(resolve=>requestAnimationFrame(resolve));
};
"""


def chapter_landing(prefix, logical):
    name, marker, fragment = logical.partition('#')
    if prefix == 'Handbook/':
        if name == 'Expedition.html':
            return 'PvE/Playbook.html'+marker+fragment
        if name in {'DeckDrill.html', 'Skystep.html'}:
            prefix += 'Highlights/'
    return prefix + name + marker + fragment


def check(browser, file, prefix, urls, cues):
    errors = []
    page = browser.new_page(viewport={'width': 1440, 'height': 1000}, device_scale_factor=1,
                            offline=True, reduced_motion='reduce', service_workers='block')
    page.set_default_timeout(9000)
    page.on('pageerror', lambda e: errors.append(str(e)))
    page.on('console', lambda msg: errors.append(msg.text[:220]) if msg.type == 'error' else None)
    page.on('request', lambda r: errors.append(r.url) if not r.url.startswith(('file:', 'data:')) else None)
    page.add_init_script(PAD)
    page.goto(file.as_uri(), wait_until='load')
    q, js, key = page.locator, page.evaluate, page.keyboard.press
    media, chooser = q('#take'), q('#watchClass')

    def current(k, role=None):
        slot = '' if role is None else str(role)
        landing = chapter_landing(prefix, FIELD[k][6] if k in FIELD else 'Crew.html' if k in PILOTS else 'Classes.html#play/' + k)
        assert (file.parent / landing.partition('#')[0]).is_file(), landing
        state = js("""()=>{
          const get=s=>document.querySelector(s);
          const picks=[...document.querySelectorAll('figure button[aria-pressed=true]')];
          const b=picks[0];
          return [get('#watchClass').value,picks.length,b?.dataset.reel||b?.dataset.take,
            b?.parentElement.dataset.slot??'',!!b?.getClientRects().length,
            document.querySelectorAll('figure .choices:not([hidden])').length,
            b?.dataset.label===get('#actor').textContent,b?.dataset.detail===get('#detail').textContent,
            get('#take').hidden?media.currentSrc:get('#take').getAttribute('src'),get('#tryClip').getAttribute('href')];
        }""")
        assert state == [slot, 1, k, slot, True, 1, True, True, urls[k], landing], (k, role, state)
        if k in FIELD:
            assert q('#tryClip').inner_text().strip() == FIELD[k][7]+' ↗', (k, landing)
        if q('#pinTake').count():
            assert q('#pinTake').get_attribute('href') == ('#clip/' if role is None else '#action/')+k

    def at_cue(k, role=None):
        current(k, role)
        try:
            page.wait_for_function("""([url,t])=>{
              const v=media, bar=document.querySelector('#track'),c=document.querySelector('#replayStage canvas');
              if(url.startsWith('rehearsal:')){
                if(!c.getClientRects().length||!document.querySelector('#take').hidden||
                  c.dataset.action!==url.slice(10)||Number(c.dataset.frame)!==45||c.width<640||c.height<360)return false;
                const pix=c.getContext('2d').getImageData(c.width/2-200,c.height/2-80,400,160).data;
                let lo=255,hi=0;
                for(let i=0;i<pix.length;i+=40){lo=Math.min(lo,pix[i]);hi=Math.max(hi,pix[i])}
                if(hi-lo<25)return false;
              }else if(document.querySelector('#take').hidden||c.getClientRects().length||v.videoWidth<=0||v.videoHeight<=0)return false;
              return v.currentSrc===new URL(url,document.baseURI).href && !v.error &&
                v.paused && !v.seeking && v.readyState>=2 &&
                v.duration>t && Math.abs(v.currentTime-t)<.01 && (!bar||(!bar.hidden &&
                  bar.hasAttribute('data-hold') &&
                  Math.abs(parseFloat(bar.style.getPropertyValue('--moment'))-100*t/v.duration)<.01));
            }""", arg=[urls[k], cues[k]])
        except Exception as exc:
            info = media.evaluate('v=>[v.currentSrc,v.currentTime,v.duration,v.paused,v.readyState,v.error?.message]')
            raise AssertionError((k, role, 'expected cue', cues[k], info, errors)) from exc
        assert not errors, errors

    def playing():
        page.wait_for_function("""()=>{const v=media;
          return !v.paused&&!v.seeking&&v.currentTime>.025&&v.currentTime<1}""")

    if q('#pinTake').count():
        # Distinguish a featured preview from the class action for the
        # same key. A deep link must open paused on its actual cue.
        def go_mark(value):
            js('(key)=>{location.hash=key}',value)
            page.wait_for_function('k=>location.hash===k',arg=value)
        for k,r in [('power03',3),('path09',None),('path09',3),('path359',119),
                    ('power23',23),('path68',22),('pilot59',None),*( (t,None) for t in FIELD )]:
            mark=('#clip/' if r is None else '#action/')+k
            go_mark(mark)
            page.wait_for_function('m=>document.querySelector("#pinTake").hash===m',arg=mark)
            at_cue(k,r)
        go_mark('#action/path359')
        page.wait_for_function('()=>document.querySelector("#watchClass").value==="119"')
        at_cue('path359',119)
        page.reload(wait_until='load')
        at_cue('path359',119)
        # Correctly quoted, malformed and traversal-like fragments are
        # data, never markup, selectors or network destinations.
        for mark in ('#clip/%2e%2e%2f', '#action/path360','#still/Absent'):
            go_mark(mark)
            at_cue('path359',119)
            assert not q('#gallery').is_visible()
        still_names=js("""()=>stills.map(u=>u.split('/').pop().slice(0,-4))""")
        assert len(still_names)==len(set(still_names))>=60
        for name in still_names:
            mark='#still/'+name
            go_mark(mark)
            page.wait_for_function("""([name,mark])=>{
                const im=document.querySelector('#still');
                return document.querySelector('#gallery').open&&im.complete&&im.naturalWidth===1920&&
                  im.naturalHeight===1080&&im.src.endsWith('/'+name+'.png')&&
                  document.querySelector('#pinStill').hash===mark
            }""",arg=[name,mark])
        key('ArrowRight')
        page.wait_for_function('k=>location.hash==="#still/"+k',arg=still_names[0])
        key('Escape')
        page.wait_for_function('()=>!document.querySelector("#gallery").open&&location.hash==="#screens"')
        go_mark('#clip/'+FEATURED[0])
        page.wait_for_function('()=>document.querySelector("#watchClass").value===""')
        at_cue(FEATURED[0])
        # Clear the bookmark before testing the original keyboard/gamepad flow.
        go_mark('#features')
        print(f'PASS {len(still_names)} gallery links, featured and class bookmarks, reload and safe unknown fragments', flush=True)

    # Reduced motion holds the first marked frame. Visit every field clip.
    at_cue(FEATURED[0])
    key('[')
    current(FEATURED[-1])
    key(']')
    current(FEATURED[0])
    for k in FEATURED:
        q(f'[data-take="{k}"]').click()
        key('v')
        at_cue(k)
    for digit, k in enumerate(('power03', 'path09', 'path10', 'path11'), 3):
        key(str(digit))
        q('#focus').click()
        at_cue(k)
    # A pilot has no class shortcut. The next class defaults to its first path.
    q('[data-take="pilot59"]').click()
    q('#castNext').click()
    current('path00', 0)
    q('#castPrev').click()
    current('path09')
    q('#castPrev').click()
    current('path357', 119)
    q('#castNext').click()
    current('path09')
    print(f'PASS {len(FEATURED)} featured clips, Crew fallback, wraparound and four original shortcuts', flush=True)

    # Class changes keep the same button index. Always decode the intended
    # file before accepting its cue, including paths that share a timestamp.
    q('#clipRate').click()
    for i in range(120):
        chooser.select_option(str(i))
        current(action(i, 3 if i else 1), i)
        for j in range(4):
            k = action(i, j)
            if (i + j) % 2:
                q(f'[data-reel="{k}"]').click()
                q('#focus').click()
            else:
                chooser.focus()
                key(str(j + 3))
                key('v')
            at_cue(k, i)
            assert js('media.playbackRate') == .5, k
    print('PASS all 120 signatures and 360 actions rendered at their own cues, captions and class links', flush=True)

    q('#replayStage button').click()
    playing()
    q('#replayStage input').focus()
    key('End')
    assert js('media.paused && document.querySelector("#replayStage canvas").dataset.frame==="83"')
    chooser.focus()
    key('k')
    assert js('media.playbackRate') == .25
    key('v')
    at_cue('path359',119)
    chooser.select_option('22')
    key('v')
    at_cue('path68', 22)
    key('k')
    assert media.evaluate('v=>v.playbackRate') == 1
    key('r')
    playing()
    key('v')
    at_cue('path68', 22)
    # A burst of keys must not let stale metadata override the final cue.
    js("""()=>{for(const key of ['3','4','v','6','5','v'])
        document.dispatchEvent(new KeyboardEvent('keydown',{key}))}""")
    at_cue('path67', 22)
    js("""()=>{for(const extra of [{repeat:true},{ctrlKey:true},{metaKey:true},{altKey:true},{isComposing:true}])
        document.dispatchEvent(new KeyboardEvent('keydown',{key:'3',...extra}))}""")
    at_cue('path67', 22)

    def frame(*keys, event=None):
        js('a=>feed(a)', [keys, event])

    def tap(*keys):
        frame(*keys)
        frame()

    chooser.select_option('3')
    key('5')
    key('v')
    at_cue('path10', 3)
    js("document.querySelector('figure').scrollIntoView({block:'center'})")
    js("testPad.mapping=''")
    frame(15, event='gamepadconnected')
    assert q('#classPad').is_hidden()
    js("testPad.mapping='standard'")
    frame(15, event='gamepadconnected')
    assert q('#classPad').is_visible()
    frame()
    at_cue('path10', 3)
    frame(12)
    frame(12)
    current('path09', 3)
    frame()
    tap(13)
    current('path10', 3)
    frame(12,13)
    frame()
    current('path10', 3)
    frame(15)
    frame(15)
    frame()
    current('path13', 4)
    tap(14)
    current('path10', 3)
    tap(9)
    assert media.evaluate('v=>v.playbackRate') == .5
    tap(4)
    playing()
    tap(5)
    at_cue('path10', 3)
    tap(0)
    assert media.evaluate('v=>!v.paused')
    tap(2)
    assert media.evaluate('v=>v.paused')
    frame(3)
    for i, partner in enumerate((6, 4, 2, 5)):
        frame(3, partner)
        frame(3)
        current(action(3, i), 3)
    frame()
    for i, partner in enumerate((6, 4, 2, 5)):
        tap(5)
        pinned=media.evaluate("v=>[v.currentSrc,v.currentTime,v.paused]")
        frame(partner)
        assert media.evaluate("v=>[v.currentSrc,v.currentTime,v.paused]")==pinned, partner
        frame(partner, 3)
        frame(partner)
        frame()
        tap(5)
        at_cue(action(3, i), 3)
    tap(3, 2, 4)
    at_cue('path11', 3)
    frame(3, event='gamepaddisconnected')
    assert q('#classPad').is_hidden()
    frame(3, 4, event='gamepadconnected')
    frame(3)
    frame(3, 6)
    frame()
    at_cue('path11', 3)
    frame(3, 2, event='blur')
    frame()
    at_cue('path11', 3)
    tap(3, 6)
    tap(5)
    at_cue('power03', 3)
    tap(1)
    tap(5)
    at_cue('power03')
    # Hidden players must not respond to a controller or keyboard. Re-entry
    # with a held chord still requires a neutral reading.
    if prefix == 'Previews/':
        js("""document.querySelector('[data-view="old"]').click()""")
        assert media.is_hidden()
    else:
        js("document.querySelector('aside a[data-still]').click()")
        assert q('#gallery').is_visible()
    key('4')
    frame(3, 4)
    assert q('#classPad').is_hidden()
    if prefix == 'Previews/':
        js("""document.querySelector('[data-view="new"]').click()""")
    else:
        key('Escape')
        q('#gallery').wait_for(state='hidden')
    frame(3, 4)
    frame()
    at_cue('power03')
    tap(15)
    current('power00', 0)
    chooser.select_option('119')
    for i, button in enumerate((6,4,2,5)):
        tap(3,button)
        tap(5)
        at_cue(action(119,i),119)
    frame(event='gamepaddisconnected')
    print('PASS mouse and keyboard playback, standard gamepad, chord orders, reconnect, blur and modal guards', flush=True)

    for width, height in [(1440, 960), (1024, 768), (768, 900), (390, 844), (320, 640)]:
        page.set_viewport_size({'width': width, 'height': height})
        chooser.select_option('22')
        q('[data-reel="path68"]').click()
        q('#focus').click()
        at_cue('path68', 22)
        issues = js("""()=>{
          const failures=[], doc=document.documentElement;
          if(doc.scrollWidth>innerWidth+1)failures.push(['page width',doc.scrollWidth,innerWidth]);
          const controls=[...document.querySelectorAll('figure button,figure select')].filter(b=>b.getClientRects().length);
          if(controls.length!==10)failures.push(['visible controls',controls.length]);
          const boxes=[];
          for(const b of controls){
            const r=b.getBoundingClientRect(),name=b.id||b.dataset.reel;
            if(r.x<-.5||r.right>innerWidth+.5||r.height<39||r.width<39||
               (b.tagName==='BUTTON'&&(b.scrollWidth>b.clientWidth+1||b.scrollHeight>b.clientHeight+1)))
              failures.push([name,r.x,r.right,r.width,r.height,b.scrollWidth,b.clientWidth]);
            for(const [prev,p] of boxes)if(r.left<p.right-.5&&r.right>p.left+.5&&r.top<p.bottom-.5&&r.bottom>p.top+.5)
              failures.push(['overlap',prev,name]);
            boxes.push([name,r]);
          }
          return failures;
        }""")
        assert not issues, (width, issues)
    # Follow a real, non-Paladin link into the planner as a player would.
    q('#tryClip').click(timeout=18000)
    page.wait_for_function("""()=>location.hash==='#play/path68'&&document.querySelector('#powerSheet[open]')&&
      document.querySelector('#roles [aria-pressed=true]')?.dataset.id==='22'&&
      player.key==='path68'&&film.readyState>=2&&film.paused&&film.currentSrc.endsWith('/ClassesMedia/path68.mp4')""")
    assert not errors, errors
    page.close()
    print(f'PASS {file.name} | five layouts down to 320px, real planner navigation and local-only playback', flush=True)


def main():
    if not __debug__:
        raise RuntimeError('This test requires assertions.')
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('file', type=Path, nargs='?', default=ROOT/'Previews/FarShore.html')
    file = cli.parse_args().file.resolve(strict=True)
    expected = reference(file)
    from playwright.sync_api import sync_playwright
    paths = [Path(os.environ.get('BROWSER_BIN', '')),
             Path(os.environ.get('PROGRAMFILES', ''))/'Google/Chrome/Application/chrome.exe',
             Path(os.environ.get('ProgramFiles(x86)', ''))/'Microsoft/Edge/Application/msedge.exe']
    exe = next((x for x in paths if x.is_file()), None)
    with sync_playwright() as pw:
        browser = pw.chromium.launch(headless=True, executable_path=str(exe) if exe else None,
            args=['--disable-gpu', '--disable-accelerated-video-decode', '--no-first-run', '--disable-background-networking'])
        try:
            check(browser, file, *expected)
        finally:
            browser.close()


if __name__ == '__main__':
    main()
