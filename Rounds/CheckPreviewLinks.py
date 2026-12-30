"""Follow the release notes and Expedition links into the offline class player.

Run without arguments for source files or supply the extracted Windows root.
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


def exercise(root):
    windows = (root/'Handbook').is_dir()
    tools = root/('Handbook' if windows else 'Previews')
    planner = (tools/'Classes.html').as_uri()
    notes = root/('Release Notes.html' if windows else 'Previews/Highwater.html')
    book = root/('PvE/Playbook.html' if windows else 'Previews/Expedition.html')
    cues = json.loads((tools/'ClassesMedia/cues.js').read_text(encoding='utf-8-sig')
                      .split('=', 1)[1].strip().removesuffix(';'))
    require(len(cues) == 989, 'Expected all 989 class effects')
    # Compare independent data from the planner with the links on both pages.
    raw = json.JSONDecoder().raw_decode((tools/'Classes.html').read_text(encoding='utf-8-sig')
                                      .split('const data=', 1)[1])[0]
    roles, studio = raw['roles'], raw['studio']
    require(len(roles)==96 and studio['original']==23, 'Expected 96 class trees and 23 filmed classes')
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

        def open_film(selector, key, scene=None, via='click'):
            live = scene is not None
            require(live == (key not in cues), ('Expected film or rehearsal',key,live))
            link = page.locator(selector)
            expected = planner+'#play/'+key
            require(link.evaluate('e=>e.href') == expected, ('Wrong destination', key))
            if live:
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
                require(original==pixels('#rehearsal'), ('Planner frame mismatch',key))
            else:
                wait("""([key,at])=>{
                    const f=document.querySelector('#film');
                    return !f.hidden && f.readyState>=2 && f.videoWidth>0 && f.paused && !f.seeking &&
                           Math.abs(f.currentTime-at)<.025 && f.currentSrc.endsWith('/ClassesMedia/'+key+'.mp4');
                }""",[key,cues[key]])
            page.keyboard.press('Escape')
            page.locator('#powerSheet[open]').wait_for(state='detached')
            require(not errors, (key, errors[:2]))

        page.goto(notes.as_uri())
        reels = page.locator('[data-reel]').evaluate_all("""buttons=>buttons.map(b=>[
                Number(b.closest('[data-slot]').dataset.slot),b.dataset.reel,b.hasAttribute('data-stage'),
                Number(b.dataset.at),b.dataset.file,b.dataset.label])""")
        require(len(reels)==384, 'Expected a signature and three branches for all 96 classes')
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
        actions = page.locator('[data-take]').evaluate_all(
            'buttons=>buttons.map(b=>b.dataset.take).filter(k=>!k.startsWith("pilot"))')
        require(len(set(actions)) == 7, 'Expected seven class examples')
        for k in actions:
            page.goto(notes.as_uri())
            page.locator('[data-take="'+k+'"]').click()
            open_film('#tryClip', k)
        # Exercise both ends of the 3D roster and each branch position.
        for slot,offset in ((22,3),(23,0),(54,1),(74,2),(95,3)):
            page.goto(notes.as_uri())
            page.locator('#watchClass').select_option(str(slot))
            _,key,live,*_ = reels[slot*4+offset]
            page.locator('[data-reel="'+key+'"]').click()
            page.locator('#focus').click()
            open_film('#tryClip',key,'#replayStage canvas' if live else None)
        print('PASS notes to class player, 384 mappings, 7 featured and 5 roster links',flush=True)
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
        browser.close()


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('root', nargs='?', type=Path, default=Path(__file__).resolve().parents[1])
    exercise(ap.parse_args().root.resolve())
