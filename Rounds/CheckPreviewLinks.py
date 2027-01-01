"""Follow release notes, First Sector and Expedition links into the offline class player.

Run without arguments for source files or supply the extracted Windows root.
Pass --highwater for the previous 96-class notes. For a staged opening guide
use --section openings --openings PATH/FirstSector.html next to its planner.
This opens local HTML in one disposable software browser. It doesn't start UE.
"""
from pathlib import Path
import argparse
import json
import os
import time
from playwright.sync_api import sync_playwright


def require(value, reason):
    if not value:
        raise ValueError(reason)


def exercise(root, highwater=False, section='all', openings=None):
    windows = (root/'Handbook').is_dir()
    tools = root/('Handbook' if windows else 'Previews')
    draft_target=openings is not None and openings.parent!=tools
    if openings is not None:
        require(section=='openings','--openings requires --section openings')
        tools=openings.parent
    openings=openings or tools/'FirstSector.html'
    planner = (tools/'Classes.html').as_uri()
    notes = root/('Release Notes.html' if windows else 'Previews/Highwater.html' if highwater else 'Previews/FarShore.html')
    book = root/('PvE/Playbook.html' if windows else 'Previews/Expedition.html')
    cues = json.loads((tools/'ClassesMedia/cues.js').read_text(encoding='utf-8-sig')
                      .split('=', 1)[1].strip().removesuffix(';'))
    require(len(cues) == 989, 'Expected all 989 class effects')
    # Compare independent data from the planner with the links on both pages.
    raw = json.JSONDecoder().raw_decode((tools/'Classes.html').read_text(encoding='utf-8-sig')
                                      .split('const data=', 1)[1])[0]
    roles, studio = raw['roles'], raw['studio']
    count=96 if highwater else 120
    require((len(roles)==count or highwater and len(roles)==120) and studio['original']==23,
            f'Expected {count} class trees and 23 filmed classes')
    roles=roles[:count]
    cue = (studio['cue']+.1)/studio['hz']
    programs = [Path(os.environ.get('BROWSER_BIN', '')),
                Path(os.environ.get('PROGRAMFILES', ''))/'Google/Chrome/Application/chrome.exe',
                Path(os.environ.get('ProgramFiles(x86)', ''))/'Microsoft/Edge/Application/msedge.exe']
    app = next((str(p) for p in programs if p.is_file()), None)
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path=app, headless=True, args=[
            '--disable-gpu', '--no-first-run', '--disable-background-networking'])
        context = browser.new_context(reduced_motion='reduce', offline=True,
                                      viewport={'width':1440,'height':960})
        errors = []
        page = context.new_page()
        page.set_default_timeout(11000)
        page.on('pageerror', lambda e: errors.append(str(e)))
        page.on('request', lambda req: None if req.url.startswith(('file:', 'data:')) else errors.append(req.url))

        def wait(test, value):
            # The playbook disallows string evaluation via its local CSP.
            until = time.monotonic()+12
            while not page.evaluate(test,value):
                require(not errors and time.monotonic()<until, (page.url, value, errors[:2], test[:150]))
                page.wait_for_timeout(40)

        def pixels(selector):
            # Both pages use the same 1280 x 720 paused surface at this width.
            # Sample the frame, including the character, crest and targets.
            return page.locator(selector).evaluate("""c=>{
                const data=c.getContext('2d').getImageData(0,0,c.width,c.height).data;
                const rgb=[];
                for(let i=0;i<data.length;i+=3028)rgb.push((data[i]<<16)|(data[i+1]<<8)|data[i+2]);
                return [c.width,c.height,...rgb];
            }""")

        def open_film(selector, key, scene=None, via='click', direct=False):
            live = key not in cues
            require(direct or live==(scene is not None), ('Expected film or rehearsal',key,live))
            link = page.locator(selector)
            expected = planner+'#play/'+key
            require(link.evaluate('e=>e.href') == expected, ('Wrong destination', key))
            if live and not direct:
                wait("""([selector,key,frame])=>{const c=document.querySelector(selector);
                    return !c.closest('[hidden]')&&c.dataset.action===key&&Number(c.dataset.frame)===frame;
                }""",[scene,key,studio['cue']])
                original = pixels(scene)
                require(original[:2]==[1280,720] and len(set(original[2:]))>20, ('Bad 3D frame',key,original[:2]))
            if via=='keyboard':
                page.keyboard.press('l')
            elif via=='controller':
                # Insert a neutral standard controller after the page has loaded.
                # It disappears on navigation, like a fresh test device.
                page.evaluate("""()=>{
                    const pad={index:0,id:'Expedition link QA',mapping:'standard',connected:true,
                        axes:[0,0],buttons:Array.from({length:17},()=>({value:0,pressed:false}))};
                    Object.defineProperty(navigator,'getGamepads',{value:()=>[pad]});
                }""")
                page.locator('#pad[data-on]').wait_for()
                require(page.locator('#plannerKey').text_content()=='LB','Expected LB planner shortcut')
                page.evaluate("navigator.getGamepads()[0].buttons[4].pressed=true")
            else:
                link.click()
            page.wait_for_url(expected)
            page.locator('#powerSheet[open]').wait_for()
            wait("""key=>player.key===key&&document.querySelector('#screen').dataset.status==='loaded'""",key)
            page.locator('#cueClip').click()
            if live:
                wait("""([key,frame,at])=>rehearsal.key===key&&rehearsal.paused&&rehearsal.frame===frame
                    && Math.abs(rehearsal.currentTime-at)<.01 && !document.querySelector('#rehearsal').hidden
                    && document.querySelector('#film').hidden""",[key,studio['cue'],cue])
                rendered=pixels('#rehearsal')
                if direct:
                    require(rendered[:2]==[1280,720] and len(set(rendered[2:]))>20, ('Blank 3D link',key))
                else:
                    require(original==rendered, ('Planner frame mismatch',key))
            else:
                wait("""([key,at])=>{
                    const f=document.querySelector('#film');
                    return !f.hidden && f.readyState>=2 && f.videoWidth>0 && f.paused && !f.seeking &&
                           Math.abs(f.currentTime-at)<.025 && f.currentSrc.endsWith('/ClassesMedia/'+key+'.mp4');
                }""",[key,cues[key]])
            page.keyboard.press('Escape')
            page.locator('#powerSheet[open]').wait_for(state='detached')
            require(not errors, (key, errors[:2]))

        if section in ('all','openings'):
            page.goto(openings.as_uri())
            study=json.loads(page.locator('#study').text_content())
            rows=study['rows']
            require(not study.get('draft') or draft_target,
                    'A public opening guide requires completed runs')
            required={(i,lane) for i in range(count) for lane in range(3)}
            require(len(rows)==count*3 and {(r['id'],r['branch']) for r in rows}==required,
                    'Missing or repeated opening routes')
            probes=[(0,0),(22,2),(23,0),(95,2)]
            if not highwater:
                probes.extend([(96,0),(107,1),(119,2)])
            for slot,lane in probes:
                url=openings.as_uri()+f'#try/{slot}/{lane}'
                for selector,key in [('#watchPower',f'power{slot:02}'),('#watchPath',f'path{slot*3+lane:02}')]:
                    page.goto(url)
                    wait("""([selector,key])=>document.querySelector(selector).href.endsWith('#play/'+key)""",
                         [selector,key])
                    if slot>=96:
                        require(page.locator('#chain').is_visible(), ('Missing active chain',slot,lane))
                    open_film(selector,key,direct=True)
            print(f'PASS First Sector to class player, {len(rows)} paths, {len(probes)*2} live link checks', flush=True)
        if section=='openings':
            browser.close()
            return
        if section in ('all','notes'):
            note_links(page, notes, roles, studio, cues, cue, open_film)
        if section=='notes':
            browser.close()
            return
        expedition_links(page,book,wait,open_film,cues)
        browser.close()


def note_links(page, notes, roles, studio, cues, cue, open_film):
    page.goto(notes.as_uri())
    reels = page.locator('[data-reel]').evaluate_all("""buttons=>buttons.map(b=>[
            Number(b.closest('[data-slot]').dataset.slot),b.dataset.reel,b.hasAttribute('data-stage'),
            Number(b.dataset.at),b.dataset.file,b.dataset.label])""")
    require(len(reels)==len(roles)*4, f'Expected a signature and three branches for all {len(roles)} classes')
    for slot, role in enumerate(roles):
        live = slot >= studio['original']
        expected = [(f'power{slot:02}',role['power'])] + [
            (f'path{slot*3+i:02}',lane['cast']['name']) for i,lane in enumerate(role['lanes'])]
        for offset, (key,title) in enumerate(expected):
            actual = reels[slot*4+offset]
            require(actual[:3] == [slot,key,live] and abs(actual[3]-(cue if live else cues[key]))<.00001,
                    ('Notes class reel mismatch',slot,key,actual))
            require((actual[4]=='rehearsal:'+key if live else actual[4].endswith('ClassesMedia/'+key+'.mp4'))
                    and actual[5]==role['name']+' / '+title, ('Notes file or label mismatch',key,actual))
    # Far Shore mixes operator films, field recordings and class clips.
    # Only the class buttons should resolve into Classes.html. Keep the
    # earlier release's seven examples fixed for the historical check.
    featured = page.locator('[data-take]').evaluate_all('buttons=>buttons.map(b=>b.dataset.take)')
    if len(roles)==96:
        expected=['path09','path10','path11','echo045','power03','power09','power11']
        others={'pilot11','pilot14','pilot17'}
    else:
        from FarShoreNotes import CLIPS, MOVIES, PILOTS
        expected=[row[0] for row in CLIPS if row[0] not in PILOTS]
        others=set(PILOTS)|{row[0] for row in MOVIES}
        require({'path09','path10','path11','power03'}<=set(expected),'Missing Far Shore class examples')
    actions=[key for key in featured if key not in others]
    require(actions==expected and len(set(actions))==len(actions),('Unexpected class examples',actions,expected))
    for k in actions:
        page.goto(notes.as_uri())
        page.locator('[data-take="'+k+'"]').click()
        if k not in cues:page.locator('#focus').click()
        open_film('#tryClip', k,'#replayStage canvas' if k not in cues else None)
    # Exercise both ends of the 3D roster and each branch position.
    samples=[(22,3),(23,0),(54,1),(74,2),(95,3)]
    if len(roles)==120:samples.extend([(96,0),(97,1),(105,2),(119,3)])
    for slot,offset in samples:
        page.goto(notes.as_uri())
        page.locator('#watchClass').select_option(str(slot))
        _,key,live,*_ = reels[slot*4+offset]
        page.locator('[data-reel="'+key+'"]').click()
        page.locator('#focus').click()
        open_film('#tryClip',key,'#replayStage canvas' if live else None)
    print(f'PASS notes to class player, {len(reels)} mappings, {len(actions)} featured and {len(samples)} roster links',flush=True)


def expedition_links(page,book,wait,open_film,cues):
    page.goto(book.as_uri())
    kits = json.loads(page.locator('#catalogue').text_content())['kits']
    require(len(kits)==10, 'Expected ten loadouts')
    found = set()
    for number,kit in enumerate(kits):
        for index,clip in enumerate(kit['clips']):
            url = book.as_uri()+'#loadouts/'+kit['hero'].lower()
            if index:url+='/'+clip['kind'].lower()
            page.goto(url)
            key = clip['key']
            wait('key=>document.querySelector("#ability").dataset.key===key',key)
            require(page.url==url and page.locator('#clipTitle').inner_text()==clip['title'], ('Playbook action',key))
            found.add(key)
            method = 'keyboard' if (number,index) in ((0,0),(6,2)) else (
                'controller' if (number,index) in ((4,1),(9,3)) else 'click')
            open_film('#ability',key,'#rehearsal' if number>=5 else None,method)
    require(len(found)==40 and len(found & set(cues))==20, ('Incomplete loadout coverage',found))
    print('PASS Expedition to class player, 40 links, 20 timed videos and 20 matching 3D frames',flush=True)


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('root', nargs='?', type=Path, default=Path(__file__).resolve().parents[1])
    ap.add_argument('--highwater',action='store_true')
    ap.add_argument('--section', choices=('all','notes','openings','expedition'), default='all')
    ap.add_argument('--openings',type=Path)
    args=ap.parse_args()
    exercise(args.root.resolve(), args.highwater, args.section, args.openings.resolve() if args.openings else None)
