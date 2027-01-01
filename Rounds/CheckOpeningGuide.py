"""Validate FirstSector.html in source or in a relocated Windows Handbook.

python -B Rounds/CheckOpeningGuide.py [file] [--data Rounds/OpeningStudy.json] [--screens dir]
Use --draft only for a staged copy under Saved, with its adjacent planner and media.
Checks use an offline, temporary browser profile and never start Unreal.
"""
import argparse
import json
import os
from pathlib import Path
import re
import time
from urllib.parse import unquote, urlsplit

from bs4 import BeautifulSoup
from playwright.sync_api import sync_playwright

from CrewTours import ROOT, SRC, roster
from OpeningStudy import validate
from OperatorPortraits import roster_art, verify_portrait

MODES = ('Campaign', 'PvE Expedition', 'Endless Swarm')
KEYS = ('Y + LB / 4', 'Y + X / 5', 'Y + RB / 6')
SIGNATURE = 'LT + Y / 3'
WIDTHS = (1440, 1280, 1161, 1160, 1024, 981, 980, 811, 810, 768, 716, 715, 521, 520, 391, 390, 320)


def keys(row):
    return f"path{row['id']*3+row['branch']:02}", f"power{row['id']:02}"


def hash_for(row):
    return f"#try/{row['id']}/{row['branch']}"


def static_checks(file, source, draft):
    data = json.loads(source.read_text('utf-8-sig'))
    validate(data)
    assert data['draft'] is draft, 'Draft data requires --draft and must stay under Saved.'
    rows = data['rows']
    # Re-read the native tour schedule and actual installed planner. A
    # self-consistent but stale page must not validate against changed builds.
    raw = (file.parent/'Classes.html').read_text('utf-8-sig')
    planner = json.JSONDecoder().raw_decode(raw.split('const data=', 1)[1].lstrip())[0]
    roles = planner['roles']
    assert len(roles) == 120 and planner['studio']['original'] == 23
    cues = (file.parent/'ClassesMedia/cues.js').read_text('utf-8-sig')
    cues = json.loads(cues.split('=', 1)[1].strip().rstrip(';'))
    assert len(cues) == 989
    pilots = (SRC/'Hero.h').read_text('utf-8-sig')
    def table(name):
        chunk = pilots.split(f'* {name}(int H)', 1)[1].split('};', 1)[0]
        return re.findall(r'TEXT\("([^"]+)"\)', chunk)
    names, powers = table('Name'), table('Power')
    assert len(names) == len(set(names)) == len(powers) == 60
    prompts = ''.join((SRC/'ProofroomUI.cpp').read_text('utf-8-sig').split())
    assert all(k.replace(' ', '') in prompts for k in KEYS + (SIGNATURE,))
    schedule = {(r['id'], r['branch']): r for rot in range(3) for r in roster(rot)}
    assert len(schedule) == 360
    assets = {'Classes.html', 'ClassesMedia/cues.js'}
    for i, row in enumerate(rows):
        slot, branch = divmod(i, 3)
        spec = schedule[slot, branch]
        assert all(spec[k] == row[k] for k in ('id', 'branch', 'hero', 'role', 'district', 'mode')), spec
        assert names[spec['hero']] == row['operator'], (i, 'wrong operator')
        role = roles[slot]
        cast = role['lanes'][branch]['cast']
        assert (role['name'], role['power']) == (row['role'], row['signature']), (i, 'class')
        assert (cast['id'], cast['name'], cast['guide']) == (i, row['action'], row['detail']), (i, 'path')
        m = row['metrics']
        if m is None:
            assert draft, (i, 'missing result')
        else:
            assert m['kills'] >= 185 and m['shots'] > 20 and m['level'] >= 8, (i, 'invalid clear')
        assets.add(f"CrewMedia/pilot{spec['hero']:02}.mp4")
        for key in keys(row):
            assert (key in cues) == (slot < planner['studio']['original']), key
            if key in cues:
                assets.add('ClassesMedia/' + key + '.mp4')
    for name in assets:
        path = (file.parent/name).resolve()
        assert path.is_relative_to(file.parent) and path.is_file() and path.stat().st_size > 2000, name

    from OpeningGuide import render
    html = file.read_text('utf-8-sig')
    assert html == render(data), 'Stale guide. Rebuild FirstSector.html from the supplied manifest.'
    doc = BeautifulSoup(html, 'html.parser')
    assert len(doc.select('h1')) == 1 and json.loads(doc.select_one('script#study').string) == data
    catalog = json.loads(doc.select_one('script#catalog').string)
    assert catalog['powers'] == powers and len(catalog['classes']) == len(roles)
    for info, role in zip(catalog['classes'], roles):
        kit = role['kit']
        assert info['gear'] == [kit['guns'][0], kit['melee'][0], kit['plate'], kit['spells'][0]], role['name']
        assert all(info[k] == role[k] for k in ('color', 'style', 'summary')), role['name']
        assert info['lanes'] == [dict(name=lane['name'], first=role['nodes'][b]['name'], tone=lane['cast']['tone'],
                                      cooldown=lane['cast']['cd'], span=lane['cast']['span'], chain=lane.get('sequence', []))
                                 for b, lane in enumerate(role['lanes'])], role['name']
    portraits = json.loads(doc.select_one('script#portraits').string)
    assert len(portraits) == len(set(portraits)) == 60
    for art, image in zip(roster_art(ROOT, names).values(), portraits):
        verify_portrait(art, image)
    assert not doc.select('base, iframe, object, embed, form[action], [srcset], meta[http-equiv=refresh]')
    assert not re.search(r'(?i)(?:https?:|file:|[a-z]:[/\\]|@import\b|\b(?:fetch|import)\s*\()', html)
    ids = [el['id'] for el in doc.select('[id]')]
    assert len(ids) == len(set(ids)), 'Duplicate IDs'
    for attr in ('aria-controls', 'aria-labelledby', 'aria-describedby', 'for'):
        for el in doc.select('[' + attr + ']'):
            assert all(name in ids for name in el[attr].split()), el[attr]
    for attr in ('src', 'href', 'poster'):
        for el in doc.select('[' + attr + ']'):
            url = el[attr]
            if url.startswith(('data:image/', '#')):
                continue
            ref = urlsplit(unquote(url))
            assert not (ref.scheme or ref.netloc or ref.query) and ref.path in assets, url
    return rows, catalog, assets, cues, planner['studio']


def display(name, value):
    if name in ('seconds', 'bossSeconds'):
        mins, secs = divmod(int(value + .5), 60)
        return f'{mins}:{secs:02}'
    return str(value)


def screenshot(page, folder, name):
    if folder:
        folder.mkdir(parents=True, exist_ok=True)
        dest = folder/(name + '.png')
        assert dest.resolve().parent == folder and not dest.is_symlink()
        picture = page.screenshot(animations='disabled', full_page=True)
        with dest.open('wb') as f:
            f.write(picture)
            f.flush()
            os.fsync(f.fileno())


def wait(page, test, arg=None):
    # Poll normally rather than invoking eval inside a restricted local page.
    until = time.monotonic() + 8
    while not page.evaluate(test, arg):
        assert time.monotonic() < until, (page.url, test[:110], arg)
        page.wait_for_timeout(25)


# Read what the player actually sees rather than any of the page's cached state.
SNAPSHOT = r"""async hero => {
    const get = s => document.querySelector(s);
    const all = s => [...document.querySelectorAll(s)];
    const text = s => get(s).textContent.trim().replace(/\s+/g,' ');
    const build = get('#build'), image = get('#portrait');
    await image.decode();
    if(!window.checkedPortraits) window.checkedPortraits=JSON.parse(get('#portraits').textContent);
    const fields = ['operator','role','action','detail','signature','place','runMode','crewPower','powerKeys',
        'pathKeys','gun','melee','plate','spell','summary','style','first','tone'];
    const buttons = all('#branches button[data-branch]');
    return {
        hash:location.hash, build:[Number(build.dataset.id),Number(build.dataset.branch)],
        pressed:all('#classes [aria-pressed=true]').map(el=>Number(el.dataset.id)),
        tabStops:all('#classes button').filter(el=>el.tabIndex===0).map(el=>Number(el.dataset.id)),
        selected:all('#branches [aria-pressed=true]').map(el=>Number(el.dataset.branch)),
        fields:Object.fromEntries(fields.map(name=>[name,text('#'+name)])),
        visible:fields.every(name=>get('#'+name).getClientRects().length>0),
        prompts:buttons.map(el=>[el.dataset.branch,el.querySelector('.keys').textContent.trim(),
            el.getAttribute('aria-keyshortcuts'),el.querySelector('.name').textContent.trim(),
            el.querySelector('use').getAttribute('href')]),
        crest:get('#crest').getAttribute('href'),
        pending:!!get('#pending').getClientRects().length,
        chain:get('#chain').hidden?null:text('#chain'),
        timing:text('#timing'),
        attempt:get('#attempts').hidden?null:text('#attempts'),
        links:all('a[href]').map(el=>el.getAttribute('href')),
        targets:['Path','Power','Pilot'].map(name=>{
            const a=get('#watch'+name);
            return [a.getAttribute('href'),a.href,!!a.getClientRects().length];
        }),
        stats:get('#stats').hidden?null:Object.fromEntries(all('#stats [data-stat]')
            .filter(el=>el.getClientRects().length).map(el=>[el.dataset.stat,el.textContent.trim().replace(/,/g,'')])),
        portrait:Math.min(image.naturalWidth,image.naturalHeight)>=600 && image.currentSrc===window.checkedPortraits[hero] &&
            image.currentSrc.startsWith('data:image/') && !!image.getClientRects().length
    };
}"""


def check_build(page, file, row, catalog, assets):
    i, b, hero = row['id'], row['branch'], row['hero']
    state = page.evaluate(SNAPSHOT, hero)
    assert state['hash'] == hash_for(row) and state['build'] == [i, b], (i, b, state['hash'], state['build'])
    assert state['pressed'] == state['tabStops'] == [i] and state['selected'] == [b] and state['visible'], (i, b, 'selection')
    expected = {key: row[key] for key in ('operator', 'role', 'action', 'signature', 'detail')}
    info = catalog['classes'][i]
    expected.update(place=row['district'], runMode=MODES[row['mode']], crewPower=catalog['powers'][hero],
                    pathKeys=KEYS[b], powerKeys=SIGNATURE, summary=info['summary'], style=info['style'],
                    first=info['lanes'][b]['first'], tone=info['lanes'][b]['tone'])
    expected.update(zip(('gun', 'melee', 'plate', 'spell'), info['gear']))
    assert state['fields'] == expected, (i, b, state['fields'], expected)
    assert state['prompts'] == [[str(n), k, str(n+4), info['lanes'][n]['name'], f'#power{i*3+n}']
                                for n, k in enumerate(KEYS)], state['prompts']
    assert state['crest'] == f'#crest{i}', (i, 'wrong class art')
    assert state['pending'] == (row['metrics'] is None), (i, b, 'pending message')
    assert state['portrait'], (i, b, 'wrong operator image', hero)
    targets = ['Classes.html#play/'+k for k in keys(row)] + [f'CrewMedia/pilot{hero:02}.mp4']
    assert state['targets'] == [[href, file.parent.as_uri()+'/'+href, True] for href in targets], (i, b, state['targets'])
    for href in state['links']:
        if not href.startswith('#'):
            assert href.split('#')[0] in assets, (i, b, href)
    m = row['metrics']
    values = None if m is None else {name: display(name, m[name]) for name in
                                    ('seconds', 'bossSeconds', 'kills', 'earned', 'armor', 'parts')}
    assert state['stats'] == values, (i, b, state['stats'], values)
    lane=info['lanes'][b]
    assert (state['chain'] is not None)==(i>=96)
    assert all(step['name'] in state['chain'] for step in lane['chain'])
    assert f"{lane['cooldown']:g} s" in state['timing']
    if m:
        defeats=m['deaths']+3*m['previous']
        assert ('first attempt' if not defeats else f'attempt {defeats+1} ') in state['attempt']
    else:
        assert state['attempt'] is None
    return [target[1] for target in state['targets']]


def layout(page, rows, screens):
    for width in WIDTHS:
        height = {1440: 960, 1280: 720, 320: 568}.get(width, 844)
        page.set_viewport_size(dict(width=width, height=height))
        for idx in (0, 10, 68, 161, 287, 288, 319, 359):
            page.goto(page.url.partition('#')[0] + hash_for(rows[idx]))
            result = page.evaluate("""async () => {
                await document.fonts.ready;
                await document.querySelector('#portrait').decode();
                await new Promise(resolve=>requestAnimationFrame(resolve));
                const rail = document.querySelector('#classes'), selected = rail.querySelector('[aria-pressed=true]');
                const clip = rail.getBoundingClientRect(), active = selected.getBoundingClientRect();
                const inRail = active.left >= clip.left-1 && active.right <= clip.right+1 &&
                    active.top >= clip.top-1 && active.bottom <= clip.bottom+1;
                const boxes = [...document.querySelectorAll(
                    'button, select, input, a[href], #action, #detail, #role, #place, #signature, #operator, dd, .power')];
                const bad=boxes.filter(el=>el.getClientRects().length).filter(el=>{
                    if(rail.contains(el) && getComputedStyle(rail).overflowX==='auto' && el!==selected)return false;
                    const b=el.getBoundingClientRect();
                    return b.left<-.6 || b.right>innerWidth+.6 || el.clientWidth && el.scrollWidth>el.clientWidth+1 ||
                        (el.matches('button,select,input') && b.height<32);
                }).map(el=>[el.id||el.textContent.trim().slice(0,25),el.clientWidth,el.scrollWidth]);
                if(!inRail || clip.left<-.6 || clip.right>innerWidth+.6)bad.push(['class rail',clip,active]);
                return [document.documentElement.scrollWidth-innerWidth,bad];
            }""")
            assert result[0] <= 1 and not result[1], (width, idx, result[0], result[1][:4])
            if idx == 0 and width in (1440, 390, 320):
                page.evaluate('window.scrollTo(0,0)')
                screenshot(page, screens, 'FirstSector-' + str(width))
    page.set_viewport_size(dict(width=1440, height=960))


def planner_links(page, films, pilots, cues, studio):
    """Use the URLs read from the browser, including its escaping of Windows paths."""
    assert len(films) == 480 and len(pilots) == 60
    for url, (key, title, prompt) in films.items():
        page.goto(url)
        wait(page, """k=>player.key===k&&document.querySelector('#screen').dataset.status==='loaded'""", key)
        actual = page.evaluate("""()=>[document.querySelector('#filmHeading').textContent,
            document.querySelector('#filmCommand').textContent, document.querySelector('#powerSheet').open]""")
        assert actual[0] == title and actual[1].endswith(prompt) and actual[2], (key, title, prompt, actual)
        page.evaluate("document.querySelector('#cueClip').click()")
        if key in cues:
            wait(page, """([key,t])=>{
                const v=document.querySelector('#film');
                return !v.hidden && v.paused && v.readyState>=2 && !v.seeking && v.videoWidth>0 &&
                    Math.abs(v.currentTime-t)<.025 && v.currentSrc.endsWith('/ClassesMedia/'+key+'.mp4');
            }""", [key, cues[key]])
        else:
            wait(page, """([key,frame])=>{
                const c=document.querySelector('#rehearsal');
                return !c.hidden && rehearsal.paused && rehearsal.key===key && rehearsal.frame===frame &&
                    c.width===1280 && c.height===720;
            }""", [key, studio['cue']])
            assert page.locator('#rehearsal').evaluate("""c=>{
                const rgba=c.getContext('2d').getImageData(0,0,c.width,c.height).data;
                const colors=new Set();
                for(let i=0;i<rgba.length;i+=1508)colors.add((rgba[i]<<16)|(rgba[i+1]<<8)|rgba[i+2]);
                return colors.size>32;
            }"""), (key, 'blank 3D preview')
    for url in sorted(pilots):
        page.goto(url)
        wait(page, """()=>{const m=document.querySelector('video');
            return m && !m.error && m.readyState>=2 && m.videoWidth>0 && m.duration>0}""")


def controls(page, file, rows):
    js, loc, press = page.evaluate, page.locator, page.keyboard.press
    uri = file.as_uri()
    classes = '#classes button[data-id]'
    branches = '#branches button[data-branch]'

    def chosen():
        return js("""()=>{const data=document.querySelector('#build').dataset;
            return [Number(data.id),Number(data.branch)]}""")

    def at(slot, branch):
        assert chosen() == [slot, branch] and page.url == uri + f'#try/{slot}/{branch}', (slot, branch, page.url, chosen())

    def matches(search='', mode='', district=''):
        needle = search.strip().casefold()
        wanted = [r for r in rows if (mode == '' or mode == str(r['mode'])) and
                  (not district or district == r['district']) and
                  any(needle in r[k].casefold() for k in ('role', 'operator', 'action', 'signature'))]
        ids = loc(classes+':visible').evaluate_all('buttons=>buttons.map(b=>Number(b.dataset.id))')
        assert sorted(ids) == sorted({r['id'] for r in wanted}), (search, mode, district, ids[:8])
        assert loc('#empty').is_visible() == (not wanted)
        assert loc('#build').is_visible() == bool(wanted)
        assert loc('#shuffle').is_disabled() == (len(wanted) < 2)
        count = str(len(wanted)) + (' build' if len(wanted) == 1 else ' builds')
        assert loc('#matches').text_content() == loc('#smallCount').text_content() == count
        if wanted:
            i, b = chosen()
            active = loc(branches+':enabled').evaluate_all('buttons=>buttons.map(b=>Number(b.dataset.branch))')
            assert active == [r['branch'] for r in wanted if r['id'] == i] and b in active, (i, b, active)
            at(i, b)

    page.goto(uri+'#try/3/0')
    page.reload()
    at(3, 0)
    matches()
    assert loc('#mode option').evaluate_all('a=>a.map(o=>o.value)') == ['', '0', '1', '2']
    districts = loc('#district option').evaluate_all('a=>a.map(o=>o.value)')
    assert districts[0] == '' and sorted(districts[1:]) == sorted({r['district'] for r in rows})

    # Native buttons, keyboard shortcuts, and the history stack. A 120-class
    # roster should consume only one step in the keyboard tab order.
    loc('#district').focus()
    press('Tab')
    assert loc(classes+'[data-id="3"]:focus').count() == 1
    press('Tab')
    assert loc('#watchPilot:focus').count() == 1
    loc(branches+'[data-branch="1"]').click()
    at(3, 1)
    loc(branches+'[data-branch="2"]').click()
    at(3, 2)
    page.go_back()
    at(3, 1)
    page.go_forward()
    at(3, 2)
    loc(branches+'[data-branch="2"]').focus()
    for key, b in [('ArrowLeft', 1), ('ArrowLeft', 0), ('ArrowRight', 1)]:
        press(key)
        at(3, b)
        assert loc(branches+f'[data-branch="{b}"]:focus').count() == 1
    for key in ('6', '5', '4'):
        press(key)
        at(3, int(key)-4)
    press('Shift+5')
    at(3, 0)
    loc(classes+'[data-id="3"]').focus()
    for key, slot in [('ArrowDown', 4), ('ArrowDown', 5), ('ArrowUp', 4)]:
        press(key)
        assert chosen()[0] == slot and loc(classes+f'[data-id="{slot}"]:focus').count() == 1
    loc(classes+'[data-id="119"]').focus()
    press('Enter')
    assert chosen()[0] == 119

    # Typing into fields must not fire a shortcut or move keyboard focus.
    search = loc('#search')
    for query in ('  PaLaDiN  ', 'vega', 'moving port', "Yesterday's echo", 'Anchor rupture', 'no such class', ''):
        search.fill(query)
        matches(query)
        assert loc('#search:focus').count() == 1
    search.fill('Paladin')
    for _ in range(3):
        before = chosen()
        loc('#shuffle').click()
        matches('Paladin')
        assert chosen() != before
    page.go_back()
    at(*before)
    search.fill('missing-build')
    loc('#reset').click()
    matches()
    assert loc('#search:focus').count() == 1
    before = chosen()
    press('4')
    assert search.input_value() == '4' and loc('#search:focus').count() == 1
    matches('4')
    search.fill('')
    assert chosen() == before
    for mode in ('0', '1', '2'):
        loc('#mode').select_option(mode)
        matches(mode=mode)
        before = chosen()
        loc('#mode').focus()
        press('6' if before[1] != 2 else '4')
        assert chosen() == before
        for district in districts[1:]:
            loc('#district').select_option(district)
            matches(mode=mode, district=district)
        loc('#district').select_option('')
    loc('#clear').click()
    matches()
    search.fill(rows[-1]['action'])
    at(119, 2)
    loc(branches+'[data-branch="2"]').focus()
    press('4')
    at(119, 2)
    loc('#clear').click()
    matches()
    at(119, 2)
    search.fill('Paladin')
    page.goto(uri+'#try/119/2')
    matches()
    at(119, 2)
    for invalid in ('#try/120/0', '#try/2/3', '#try/-1/0', '#try/NaN/1', '#try/5/1/more', '#broken'):
        page.goto(uri+invalid)
        at(0, 0)


# Replace the Gamepad API only in this disposable browser. The first slot
# holds an unsupported device, exercising sparse multi-controller discovery.
PAD = """(() => {
    const pad = window.sim = {reads:0, fail:false, connected:false, index:2, mapping:'standard',
        id:'Guide QA', axes:[0,0,0,0], buttons:Array.from({length:17},()=>({pressed:false,value:0})),
        set(keys=[],axis=0){
            this.buttons.forEach((b,i)=>{b.pressed=keys.includes(i);b.value=Number(b.pressed)});
            this.axes[0]=axis;
        }};
    Object.defineProperty(navigator,'getGamepads',{value:()=>{
        pad.reads++;
        if(pad.fail)throw Error('Controller API unavailable');
        const devices=[{mapping:'',connected:true,axes:[0,0],buttons:pad.buttons}, null, null, null];
        if(pad.connected)devices[pad.index]=pad;
        return devices;
    }});
})();"""


def controller(page, file, screens):
    loc, js = page.locator, page.evaluate
    def state(name):
        wait(page, 's=>document.querySelector("#padHelp").dataset.state===s', name)
    def hold(*keys):
        js("""async keys=>{
          sim.set(keys);
          for(let n=0;n<4;n++)await new Promise(r=>requestAnimationFrame(r));
        }""", list(keys))
    def tap(*keys):
        hold(*keys)
        hold()
    def route(i, k):
        assert page.url == file.as_uri() + f'#try/{i}/{k}', (i, k, page.url)

    page.goto(file.as_uri()+'#try/3/0')
    page.reload()
    pad = loc('#pad')
    hold()
    assert not js('sim.reads') and pad.get_attribute('aria-pressed') == 'false' and loc('#padHelp').is_hidden()
    js('sim.fail=true')
    pad.click()
    state('unsupported')
    pad.click()
    js('sim.fail=false')
    pad.click()
    state('waiting')
    js('()=>{sim.connected=true;sim.set([3,5])}')
    state('neutral')
    hold(3, 5)
    route(3, 0)
    js('sim.set([],0.65)')
    state('neutral')
    hold()
    state('ready')
    screenshot(page, screens, 'FirstSector-Pad')
    page.set_viewport_size({'width': 320, 'height': 568})
    assert js("""()=>document.documentElement.scrollWidth===innerWidth &&
        document.querySelector('#padHelp').scrollWidth<=document.querySelector('#padHelp').clientWidth+1""")
    screenshot(page, screens, 'FirstSector-PhonePad')
    page.set_viewport_size({'width': 1440, 'height': 960})
    tap(15)
    route(4, 0)
    tap(14)
    route(3, 0)
    tap(3, 4, 5)
    tap(14, 15)
    route(3, 0)
    for button, branch in ((5, 2), (2, 1), (4, 0)):
        hold(3)
        tap(3, button)
        route(3, branch)
    # A held action on reconnect or a field losing focus must not navigate.
    js('sim.connected=false')
    state('waiting')
    js('()=>{sim.index=3;sim.set([0]);sim.connected=true}')
    state('neutral')
    hold(0)
    route(3, 0)
    hold()
    state('ready')
    loc('#search').fill('Paladin')
    state('paused')
    hold(3, 5)
    pad.focus()
    state('neutral')
    route(3, 0)
    hold()
    state('ready')
    loc('#mode').select_option('1')
    loc('#district').select_option('Noon Chapel')
    pad.focus()
    state('ready')
    tap(3, 5)
    route(3, 0)
    for buttons, anchor in (([0], '#watchPath'), ([6, 3], '#watchPower'), ([13], '#watchPilot')):
        target = loc(anchor).evaluate('e=>e.href')
        js('keys=>sim.set(keys)', buttons)
        page.wait_for_url(target)
        page.go_back()
        route(3, 0)
        wait(page, 's=>document.activeElement===document.querySelector(s)', anchor)
        assert pad.get_attribute('aria-pressed') == 'true'
        assert [loc(k).input_value() for k in ('#search', '#mode', '#district')] == ['Paladin', '1', 'Noon Chapel']
        js('()=>{sim.set();sim.connected=true}')
        state('ready')
    pad.click()
    state('off')
    reads = js('sim.reads')
    tap(0)
    assert js('sim.reads') == reads
    loc('#clear').click()


def touch(page, file):
    page.set_viewport_size({'width': 320, 'height': 568})
    page.goto(file.as_uri() + '#try/0/0')
    page.locator('#classes [data-id="0"]').focus()
    for key, expected in [('ArrowLeft', 119), ('ArrowRight', 0), ('End', 119), ('Home', 0)]:
        page.keyboard.press(key)
        assert page.locator(f'#classes [data-id="{expected}"][aria-pressed=true]:focus').count() == 1
    page.locator('#classes [data-id="119"]').tap()
    page.locator('#branches [data-branch="2"]').tap()
    page.locator('#watchPath').tap()
    page.wait_for_url((file.parent/'Classes.html').as_uri() + '#play/path359')
    page.go_back()
    assert page.url == file.as_uri() + '#try/119/2'
    wait(page, "document.activeElement===document.querySelector('#watchPath')")
    page.set_viewport_size({'width': 1440, 'height': 960})


def exercise(browser, file, screens, rows, catalog, assets, cues, studio):
    context = browser.new_context(viewport={'width': 1440, 'height': 960}, offline=True,
                                  device_scale_factor=1, reduced_motion='reduce', service_workers='block', has_touch=True)
    context.add_init_script(PAD)
    allowed = {file.as_uri()} | {(file.parent/name).as_uri() for name in assets}
    errors = []
    context.on('request', lambda r: errors.append(r.url[:180])
               if r.url.partition('#')[0] not in allowed and not r.url.startswith('data:image/') else None)
    context.on('requestfailed', lambda r: errors.append((r.url[:180], r.failure))
               if r.failure != 'net::ERR_ABORTED' else None)
    page = context.new_page()
    page.set_default_timeout(10000)
    page.on('pageerror', lambda e: errors.append(str(e)))
    page.on('console', lambda m: errors.append(m.text[:220]) if m.type == 'error' else None)
    page.goto(file.as_uri())
    assert not errors, errors
    assert page.locator('#draft').is_visible() == page.evaluate("JSON.parse(document.querySelector('#study').textContent).draft")
    check_build(page, file, rows[0], catalog, assets)
    films, pilots = {}, set()
    for row in rows:
        page.goto(file.as_uri()+hash_for(row))
        path, power, pilot = check_build(page, file, row, catalog, assets)
        branch, signature = keys(row)
        films[path] = (branch, row['action'], KEYS[row['branch']])
        films[power] = (signature, row['signature'], SIGNATURE)
        pilots.add(pilot)
        assert not errors, errors
    print('Mapped 360 branch links, 120 signatures, 60 operators and every displayed score.', flush=True)
    controls(page, file, rows)
    assert not errors, errors
    layout(page, rows, screens)
    assert not errors, errors
    touch(page, file)
    controller(page, file, screens)
    assert not errors, errors
    print('Checked keyboard, history, filters, touch and virtual controller. Decoding all linked previews.', flush=True)
    planner_links(page, films, pilots, cues, studio)
    assert not errors, errors
    context.close()


def main():
    if not __debug__:
        raise RuntimeError('Run the First Sector checks with assertions enabled.')
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('file', nargs='?', type=Path, default=ROOT/'Previews/FirstSector.html')
    cli.add_argument('--data', type=Path, default=ROOT/'Rounds/OpeningStudy.json')
    cli.add_argument('--draft', action='store_true', help='Allow incomplete fixtures only under Saved')
    cli.add_argument('--screens', type=Path, help='Optional desktop and phone screenshots')
    args = cli.parse_args()
    file, source = args.file.resolve(), args.data.resolve()
    screens = args.screens.resolve() if args.screens else None
    if args.draft and any(p and not p.is_relative_to((ROOT/'Saved').resolve()) for p in (file, source, screens)):
        cli.error('Draft guide, data and optional screenshots must all stay under Saved.')
    checked = static_checks(file, source, args.draft)
    completed = sum(r['metrics'] is not None for r in checked[0])
    candidates = [Path(os.environ.get('BROWSER_BIN', '')),
                  Path(os.environ.get('PROGRAMFILES', ''))/'Google/Chrome/Application/chrome.exe',
                  Path(os.environ.get('ProgramFiles(x86)', ''))/'Microsoft/Edge/Application/msedge.exe']
    with sync_playwright() as pw:
        exe = next((str(p) for p in candidates if p.is_file()), None)
        browser = pw.chromium.launch(executable_path=exe, headless=True, args=[
            '--disable-gpu', '--disable-accelerated-video-decode', '--disable-background-networking', '--no-first-run',
            '--mute-audio'])
        try:
            exercise(browser, file, screens, *checked)
        finally:
            browser.close()
    print('DRAFT' if args.draft else 'PASS', f'{file.name} | {completed}/360 verified results | '
          f'54 district/mode filters, keyboard, history, touch, pad, {len(WIDTHS)} widths, all 540 previews')


if __name__ == '__main__':
    main()
