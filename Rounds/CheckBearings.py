"""Validate the offline Bearings course against the native ScopeMap rules.

    python -B Rounds/CheckBearings.py [Previews/Bearings.html] [--screens Saved/Verification/BearingsTest]

Only a disposable, GPU-disabled browser is used. The Gamepad API is replaced
before the course loads. No physical controller, network or Unreal is needed.
"""
import argparse
import json
from math import atan2, cos, degrees, floor, hypot, isclose, radians, sin
import os
from pathlib import Path
import re
import time

from bs4 import BeautifulSoup
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[1]
DIRECTIONS = ('N', 'NE', 'E', 'SE', 'S', 'SW', 'W', 'NW')
LESSONS = 12
WIDTHS = (1440, 1280, 1081, 1080, 1030, 1029, 941, 940, 768, 761, 760, 600, 411, 410, 390, 360, 320)


def static_checks(file):
    from Bearings import ART, compile_page
    page = file.read_text('utf-8')
    assert page == compile_page(), 'Stale Bearings.html. Rebuild from the current scripts and captures.'
    assert ART == ('ScopeNorth130.png','ScopeEast130.png','ScopeFixedEast130.png')
    assert page.count('data:image/png;base64,') == len(ART), 'A native photo was dropped or duplicated'
    print(f'Offline page {file.stat().st_size:,} bytes | photos',
          ', '.join(f'{name} {(ROOT/"Previews"/name).stat().st_size:,}' for name in ART),flush=True)
    doc = BeautifulSoup(page, 'html.parser')
    assert len(doc.select('h1')) == len(doc.select('svg#map')) == 1
    assert not doc.select('iframe, base, object, embed, [srcset], form[action], meta[http-equiv=refresh]')
    ids = [node['id'] for node in doc.select('[id]')]
    assert len(ids) == len(set(ids)), 'Duplicate IDs'
    assert {'map','photos','lessons','course','hazard','controls'} <= set(ids)
    for attr in ('aria-controls', 'aria-describedby', 'aria-labelledby', 'for'):
        for el in doc.select('['+attr+']'):
            assert all(v in ids for v in el[attr].split()), (attr, el[attr])
    for attr in ('href', 'src', 'poster', 'xlink:href'):
        for el in doc.find_all(attrs={attr:True}):
            value = el[attr]
            assert value.startswith('data:image/') or (value.startswith('#') and value[1:] in ids), value[:90]
    # SVG namespaces identify elements, never remote resources.
    stripped = page.replace('http://www.w3.org/2000/svg', '').replace('http://www.w3.org/1999/xlink', '')
    assert not re.search(r'(?i)https?:|file:|[a-z]:[/\\]|@import\b|\b(fetch|import|WebSocket|XMLHttpRequest)\s*\(', stripped)
    for url in re.findall(r'url\(\s*["\x27]?([^"\x27)]+)', stripped, re.I):
        assert url.startswith('#') and url[1:] in ids, url[:90]


def wrap(angle):
    return (angle + 180) % 360 - 180


def same(left, right, epsilon=1e-6):
    return isclose(left, right, rel_tol=0, abs_tol=epsilon)


def point(p, expected, where, epsilon=1e-6):
    assert same(p['x'], expected[0], epsilon) and same(p['y'], expected[1], epsilon), (where, p, expected)


def heading(scene):
    if scene['target'] == 'north':
        return 0.
    target, = [m for m in scene['contacts'] + scene['goals'] if m['id'] == scene['target']]
    return degrees(atan2(target['e'], target['n'])) % 360


def check_view(scene, yaw, view, score, north_up=False):
    """Independent projection in metres. ScopeMap.cpp uses .025 units per cm."""
    where = (scene['index'], scene['seed'], yaw, north_up)
    map_yaw = 0 if north_up else yaw % 360
    player_yaw = yaw % 360 if north_up else 0
    assert same(view['mapYaw'], map_yaw) and same(view['playerYaw'], player_yaw), where
    c, s = cos(radians(map_yaw)), sin(radians(map_yaw))

    def xy(n, e):
        return (2.5 * (e*c - n*s), -2.5 * (n*c + e*s))

    def edge(x, y, pad):
        return max(abs(x)/(77-pad), abs(y)/(65-pad))

    def elevation(m):
        z = m.get('z', 0)
        return int(z > 2.1) - int(z < -2.1)

    def marker(original, actual, pad):
        x, y = xy(original['n'], original['e'])
        scale = edge(x, y, pad)
        off = scale > 1
        if off:
            x /= scale
            y /= scale
        elif hypot(x, y) < .01:
            x, y = 0, -11
        elif hypot(x, y) < 11:
            f = 11 / hypot(x, y)
            x *= f
            y *= f
        assert all(actual[k] == v for k, v in original.items()), (where, 'marker', original['id'])
        point(actual, (x,y), where)
        assert actual['off'] is off, (where, 'rim', original['id'])
        assert same(actual['dx'], x/hypot(x,y)) and same(actual['dy'], y/hypot(x,y)), (where, 'direction')
        rise = elevation(original) if not off and edge(x,y,9)<1 else 0
        assert actual['rise'] == rise, (where, 'elevation', original['id'])
        return off

    # The frozen climb fixture uses the exact staged warning centres and sizes.
    zones = view['zones']
    if scene['index'] == 11 and scene['seed'] == 0:
        blast, wave = zones
        for zone, name, n, e, radius, life in ((blast,'blast',6.8,13.2,10.5,.29),
                                              (wave,'quake',-17.6,-7.,35.75,1.27)):
            assert zone['id'] == name and zone['closing'] is (name=='blast'), (where,zone)
            assert same(zone['life'],life) and same(zone['radius'],radius), (where,zone)
            point(zone,xy(n,e),(where,name))
    else:
        assert zones == [], (where,'unexpected live hazard')
    d = floor(yaw % 360 + .5) % 360
    label = DIRECTIONS[((d+22)//45) % 8]
    assert (view['degrees'], view['direction'], view['bearing']) == (d,label,f'{label} {d:03d}'), where
    tick = edge(-s, -c, 2)
    point(view['north'], (-s/tick, -c/tick), where)
    point(view['east'], (c, -s), where)

    # Only active, visible hostiles count. A boss is painted over the crowd.
    contacts = sorted((m for m in scene['contacts'] if not (m['dead'] or m['hidden'] or m['cloaked'])),
                      key=lambda m:m['major'])
    assert len(contacts) == len(view['contacts']) == view['count'], where
    assert view['leaders'] == sum(m['major'] for m in contacts), where
    assert view['above'] == sum(elevation(m) == 1 for m in contacts), where
    assert view['below'] == sum(elevation(m) == -1 for m in contacts), where
    outside = sum(marker(m, drawn, 9 if m['major'] else 6) for m, drawn in zip(contacts, view['contacts']))
    assert view['outside'] == outside, (where, 'outside')

    # Local icons disappear at the rim. Only the first priority goal pins.
    primary = next((m for m in scene['goals'] if m['priority']), None)
    goals = [m for m in scene['goals'] if m is not primary and edge(*xy(m['n'],m['e']),6) < 1]
    if primary:
        goals.append(primary)
    distance = floor(hypot(primary['n'], primary['e'])+.5) if primary else -1
    assert view['distance'] == distance and len(goals) == len(view['goals']), (where, distance)
    assert view['primary'] == (view['goals'][-1] if primary else None), where
    for m, drawn in zip(goals, view['goals']):
        marker(m, drawn, 12 if m is primary else 6)
    assert len(scene['blocks']) == len(view['blocks']) and len(scene['route']) == len(view['route']), where
    for shape, block in zip(scene['blocks'], view['blocks']):
        assert shape['kind'] == block['kind'] and len(block['points']) == 4, where
        corners = [xy(shape['n'] + dn*max(shape['hn'], .89/2.5), shape['e'] + de*max(shape['he'], .89/2.5))
                   for dn in (-1,1) for de in (-1,1)]
        for x,y in corners:
            assert any(same(pt['x'],x) and same(pt['y'],y) for pt in block['points']), (where, 'block')
    for waypoint, drawn in zip(scene['route'], view['route']):
        point(drawn, xy(waypoint['n'],waypoint['e']), where)

    target, = [m for m in view['contacts'] + view['goals'] + [view['north']] if m['id'] == scene['target']]
    assert view['target'] == target, (where, 'wrong marker')
    azimuth = heading(scene)
    delta = wrap(azimuth - yaw)
    assert same(wrap(score['heading'] - azimuth), 0) and same(wrap(score['delta'] - delta), 0), (where, 'aim')
    assert score['tolerance'] == scene['tolerance'] and score['ok'] is (abs(delta) <= scene['tolerance']+1e-9), (where, score)


def model_checks(page):
    lessons = page.evaluate("BearingsModel.lessons")
    assert len(lessons) == len({m['title'] for m in lessons}) == LESSONS
    assert all(m[key].strip() for m in lessons for key in ('title','task','hint','success'))
    # One lesson at a time keeps the test usable while the editor runs. JSON
    # serialization also catches a non-finite measurement via a null result.
    layouts = []
    probes = [-451.5, -1, 0, 1, 22.49, 22.5, 22.51, 45, 90, 135, 180, 225, 270, 315, 359.75, 720.25]
    for seed, angles in ((0, list(range(360))), (1, probes), (0xffffffff, probes)):
        for i in range(LESSONS):
            batch = json.loads(page.evaluate("""([i,seed,angles])=>{
                const m=BearingsModel, s=m.make(i,seed), before=JSON.stringify(s);
                const checks=angles.map(y=>[m.project(s,y),m.project(s,y,true),m.judge(s,y)]);
                const start=m.judge(s,s.yaw);
                const boundary=[-1,1].map(sign=>[0,.001].map(extra=>
                    m.judge(s,start.heading+sign*(s.tolerance+extra)).ok));
                return JSON.stringify({scene:s, checks, start, boundary, frozen:Object.isFrozen(s),
                    stable:before===JSON.stringify(s)&&before===JSON.stringify(m.make(i,seed))});
            }""", [i, seed, angles]))
            scene = batch['scene']
            assert batch['frozen'] and batch['stable'], (i,seed,'mutated or unstable scene')
            assert (scene['index'], scene['seed']) == (i,seed)
            assert 0 <= scene['yaw'] < 360 and 0 < scene['tolerance'] < 45
            assert not batch['start']['ok'], (i,seed,'starts solved')
            assert batch['boundary'] == [[True,False],[True,False]], (i,seed,'edge tolerance')
            assert abs(wrap(heading(scene)-scene['yaw'])) > scene['tolerance'], (i,seed,'starts aligned')
            assert len(batch['checks']) == len(angles)
            for yaw, (view, fixed, score) in zip(angles, batch['checks']):
                check_view(scene, yaw, view, score)
                check_view(scene, yaw, fixed, score, True)
                assert fixed['bearing'] == view['bearing'], (i, seed, yaw, 'orientation changed heading')
                for item in ('blocks','contacts','goals','route','north','east','target','zones'):
                    assert fixed[item] == batch['checks'][0][1][item], (i, seed, yaw, item, 'fixed view moved')
            if seed == 0:
                layouts.append(scene)
    # Last lesson echoes the recorded north/east staging. C++ stores the
    # original locations in centimetres. Three of the ten contacts are hidden.
    native = (ROOT/'Source/Flux/ScopeMap.cpp').read_text('utf-8-sig').split('const FVector Points[]=')[1].split(';')[0]
    coordinates = [(int(n)/100,int(e)/100) for n,e in re.findall(r'\{(-?\d+),(-?\d+),-?\d+\}', native)]
    fixture = layouts[-1]
    assert len(coordinates) == 10 and fixture['yaw'] == 0
    assert sorted(coordinates) == sorted((m['n'],m['e']) for m in fixture['contacts']), 'staging positions'
    # Native Spindle Delta. The launch is 26.20 m north and 47.35 m east.
    # The visible leg on the HUD points slightly east of the direct bearing.
    assert len(fixture['route'])==3 and len(fixture['goals'])==2
    assert fixture['route'][0] == {'n':0,'e':0}
    assert fixture['route'][-1] == {'n':26.2,'e':47.35}
    turn = fixture['route'][1]
    assert turn['e']>40 and same(turn['n']/turn['e'],.493,.001)
    assert same(heading(fixture), degrees(atan2(4735,2620)))
    # It is unsafe to treat the gold leg as an uninterrupted safe path.
    assert abs(13.2*turn['n']-6.8*turn['e'])/hypot(turn['n'],turn['e']) < 4.2
    for yaw in (0,90,28):
        view = page.evaluate('y=>BearingsModel.project(BearingsModel.make(11),y)',yaw)
        assert (view['count'], view['outside'], view['leaders'], view['above']) == (7,2,1,1), yaw
        assert view['primary']['role'] == 'jump' and view['primary']['off'] and view['distance'] == 54, yaw
        assert view['goals'][0]['role']=='supply' and not view['goals'][0]['off']
        if yaw==0:
            point(view['primary'], (65.,-65*2620/4735), 'Spindle Delta climb')
            point(view['goals'][0], (4.2,-18.33), 'nearby supply', .2)
    # Independent centimetre-based Tactics.h calculation at each millisecond
    # through the first contact, including strict closing and expiry edges.
    contact = 100 + hypot(1760,700) - 100 - 66  # speed 1 cm per millisecond
    samples = page.evaluate("()=>Array.from({length:1901},(_,i)=>BearingsModel.warning(i))")
    assert len(samples)==1901
    for ms,sample in enumerate(samples):
        ahead = contact - ms
        cue = 'late' if ahead<0 else 'jump' if ahead<=460 else 'ready' if ahead<=1000 else 'watch'
        assert sample['elapsed']==ms and same(sample['lead'],ahead/1000) and sample['cue']==cue, (ms,sample)
        zones = sample['zones']
        if 720<=ms<1720:
            burst = zones.pop(0)
            assert burst['id']=='blast' and burst['closing'] is (ms>1380), (ms,burst)
            assert same(burst['radius'],4.2) and same(burst['life'],(1720-ms)/1000), (ms,burst)
        if ahead>=0:
            wave = zones.pop(0)
            assert wave['id']=='quake' and not wave['closing'] and same(wave['radius'],max(100,ms)/100), (ms,wave)
        assert not zones, (ms,zones)
    return layouts


def screenshot(page, screens, label):
    if screens:
        screens.mkdir(parents=True, exist_ok=True)
        dest = screens/('Bearings-'+label+'.png')
        assert dest.resolve().parent == screens and not dest.is_symlink()
        image = page.screenshot(animations='disabled', full_page=True)
        with dest.open('wb') as f:
            f.write(image)
            f.flush()
            os.fsync(f.fileno())


def wait(page, test, arg=None):
    end = time.monotonic() + 8
    while not page.evaluate(test, arg):
        assert time.monotonic() < end, (test[:110], arg)
        page.wait_for_timeout(30)


def state(page):
    return page.evaluate("""()=>{
        const q=s=>document.querySelector(s), m=q('#map').dataset;
        return {lesson:Number(m.lesson),yaw:Number(m.yaw),seed:Number(m.seed),zoom:m.zoom==='true',
            north:m.northUp==='true',
            complete:m.complete==='true',status:q('#status').dataset.state,score:q('#score').textContent.trim()};
    }""")


def expected(page, **wanted):
    actual = state(page)
    for k, v in wanted.items():
        if k == 'yaw':
            assert same(wrap(actual[k]-v), 0, .01), (wanted, actual)
        elif k == 'score':
            assert actual[k] == f'{v} / 12', (wanted, actual)
        else:
            assert actual[k] == v, (wanted, actual)
    return actual


# Read actual SVG coordinates, including ancestor rotations and the viewBox.
# The tip is sampled from each filled path, not from the component state.
DRAWN = """()=>{
    const q=s=>document.querySelector(s), inv=q('#map').getCTM().inverse();
    const world=(el,p)=>{const a=p.matrixTransform(inv.multiply(el.getCTM()));return [a.x,a.y]};
    const paths=s=>[...document.querySelectorAll(s)];
    const arrow=paths('#player path'), cone=q('#aimCone'), borders=q('#beam path:last-child');
    const ends=path=>[0,path.getTotalLength()].map(d=>world(path,path.getPointAtLength(d)));
    const sky=q('#box rect'), photo=q('#terrain rect');
    return {
        arrow:arrow.map(p=>world(p,p.getPointAtLength(0))),
        colors:arrow.map(p=>p.getAttribute('fill')),
        beam:ends(borders),
        clipped:cone.closest('[clip-path]')?.getAttribute('clip-path'),
        bounds:['x','y','width','height'].map(x=>Number(sky.getAttribute(x))),
        grid:world(photo,new DOMPoint(0,-25)),
        notch:ends(q('[data-marker=north] path')),
        cone:cone.getAttribute('d'),
        gradient:cone.getAttribute('fill')
    };
}"""


def check_compass(drawing, yaw, fixed, zoom):
    angle = radians(yaw if fixed else 0.)
    c, s = cos(angle), sin(angle)
    def translated(pair, actual, where):
        x,y = pair
        assert same(actual[0],x*c-y*s,.004) and same(actual[1],x*s+y*c,.004), (yaw,where,pair,actual)
    assert drawing['clipped'] == 'url(#box)' and drawing['bounds'] == [-77,-65,154,130]
    assert drawing['gradient'] == ('url(#longCone)' if fixed else 'url(#cone)')
    assert drawing['colors'] == ['#061424','#73f4dd','#f3ffff']
    for tip, length in zip(drawing['arrow'],(10,7.6,7.6)):
        translated((0,-length),tip,'player tip')
    depth = 2 if fixed else 1
    aperture = 25 if zoom else 57
    for edge,sign in zip(drawing['beam'],(-1,1)):
        translated((sign*aperture*depth,-65*depth),edge,'cone border')
    triangle = [float(v) for v in re.findall(r'-?\d+(?:\.\d+)?',drawing['cone'])]
    assert triangle == [0,0,-depth*aperture,-65*depth,depth*aperture,-65*depth], (yaw,triangle)
    grid_angle = radians(0 if fixed else -yaw)
    gx,gy = sin(grid_angle),-cos(grid_angle)
    assert same(drawing['grid'][0],25*gx,.004) and same(drawing['grid'][1],25*gy,.004)
    length = 1/max(abs(gx)/75,abs(gy)/63)
    for tip,side in zip(drawing['notch'],(-4,4)):
        assert same(tip[0],length*gx-side*gy,.004) and same(tip[1],length*gy+side*gx,.004), (yaw,tip)


def verify_map(page):
    s = state(page)
    assert 0 <= s['yaw'] < 360 and 0 <= s['lesson'] < LESSONS and 0 <= s['seed'] < 2**32
    scene, view, judge, artwork, cone = page.evaluate("""s=>{
        const m=BearingsModel, scene=m.make(s.lesson,s.seed);
        const art=[...document.querySelectorAll('#display [data-marker]')].map(el=>({
            id:el.dataset.marker,x:Number(el.dataset.x),y:Number(el.dataset.y),transform:el.getAttribute('transform'),
            painted:el.getClientRects().length>0&&Math.max(el.getBBox().width,el.getBBox().height)>0,
            turns:[...el.querySelectorAll('g[transform^=rotate]')].map(n=>n.getAttribute('transform')),
            rings:el.querySelectorAll('circle').length,
            lift:el.querySelector('path[stroke-width="1.6"]')?.getAttribute('d')||''}));
        return [scene,m.project(scene,s.yaw,s.north),m.judge(scene,s.yaw),art,document.querySelector('#aimCone').getAttribute('d')];
    }""", s)
    check_view(scene, s['yaw'], view, judge, s['north'])
    label = 'North up.' if s['north'] else 'Rotating map.'
    assert page.locator('#northUp').get_attribute('aria-pressed') == str(s['north']).lower(), s
    assert page.locator('#viewMode').text_content() == ('Arrow turns' if s['north'] else 'Map turns'), s
    assert page.locator('#map').get_attribute('aria-label').startswith(label+' '+view['bearing']), s
    assert page.locator('#heading').get_attribute('aria-valuetext') == view['bearing']+'°', s
    markers = [view['north'], *view['contacts'], *view['goals']]
    assert sorted(m['id'] for m in artwork) == sorted(m['id'] for m in markers), (s,artwork)
    for el in artwork:
        marker, = [m for m in markers if m['id'] == el['id']]
        point(el, (marker['x'],marker['y']), (s, el['id']), .06)
        matrix = re.search(r'translate\(\s*([-\d.]+)[, ]+\s*([-\d.]+)\s*\)', el['transform'])
        assert matrix, el
        point(el, tuple(map(float, matrix.groups())), (s, el['id'], 'transform'), .06)
        assert el['painted'], (s, 'empty glyph', el['id'])
        # The arrowhead itself must face the marker's radial bearing.
        if marker['off'] or marker['id'] == 'north':
            assert el['turns'], (s, 'missing arrow', el['id'])
            for rotation in el['turns']:
                angle = float(rotation.removeprefix('rotate(').removesuffix(')'))
                assert same(wrap(angle-degrees(atan2(marker['dx'],-marker['dy']))),0,.01), (el,'arrow angle')
        if marker in view['contacts']:
            assert el['rings'] == (0 if marker['off'] else 3 if marker['major'] else 2), el
            assert bool(el['lift']) == bool(marker['rise']), (s, el, marker['rise'])
            if marker['rise']:
                assert ('L0 '+str(-8*marker['rise'])+'L') in el['lift'], (el,'wrong chevron')
    transforms = page.evaluate(DRAWN)
    assert transforms['cone'] == cone
    check_compass(transforms, s['yaw'], s['north'], s['zoom'])
    return artwork


def set_heading(page, value):
    page.locator('#heading').fill(str(value))
    expected(page, yaw=value)


def frames(page, n=3):
    page.evaluate("""async n=>{while(n-->0)await new Promise(done=>requestAnimationFrame(done))}""", n)


def controls(page, layouts, screens):
    loc, key = page.locator, page.keyboard.press
    expected(page,lesson=0,yaw=0,score=0,status='ready',zoom=False)
    assert loc('#original').is_disabled()
    assert loc('#heading').evaluate("e=>[e.min,e.max,e.step]") == ['0','359','1']
    initial = verify_map(page)
    screenshot(page,screens,'Intro')
    key('z')
    expected(page,zoom=True)
    assert initial == verify_map(page), 'Aiming moved the map markers'
    loc('#zoom').click()
    expected(page,zoom=False)
    loc('#map').focus()
    for command, yaw in [('ArrowLeft',357),('d',0),('ArrowRight',3),('a',0)]:
        key(command)
        expected(page,yaw=yaw)
    loc('#left').click()
    expected(page,yaw=357)
    loc('#right').click()
    expected(page,yaw=0)
    # The range input keeps its one-degree native arrow steps.
    set_heading(page,358)
    loc('#heading').focus()
    key('ArrowRight')
    expected(page,yaw=359)
    key('Home')
    expected(page,yaw=0)
    loc('#map').focus()
    page.keyboard.down('ArrowRight')
    try:
        wait(page, "Number(document.querySelector('#map').dataset.yaw)>6")
    finally:
        page.keyboard.up('ArrowRight')
    yaw = state(page)['yaw']
    frames(page)
    expected(page,yaw=yaw,score=0,complete=False)
    key('r')
    expected(page,yaw=0)
    loc('#map').scroll_into_view_if_needed()
    box = loc('#map').bounding_box()
    x, y, width = box['x'], box['y']+box['height']/2, box['width']
    page.mouse.move(x+.25*width,y)
    page.mouse.down()
    page.mouse.move(x+.5*width,y,steps=3)
    page.mouse.up()
    assert same(state(page)['yaw'],45,1), state(page)
    verify_map(page)
    key('[')
    expected(page,lesson=11)
    key(']')
    expected(page,lesson=0,yaw=0)
    loc('#prev').click()
    expected(page,lesson=11)
    loc('#next').click()
    expected(page,lesson=0)
    loc('summary').focus()
    key('Space')
    assert loc('details[open]').count() == 1
    expected(page,status='ready')
    key('Space')


def orientation(page, layouts, screens):
    loc, key = page.locator, page.keyboard.press
    toggle = page.get_by_role("button",name="North up",exact=True)
    assert toggle.count()==1 and toggle.get_attribute('aria-keyshortcuts')=='N'
    expected(page,north=False,lesson=0,score=0)
    key('h')
    key('z')
    key('n')
    expected(page,north=True,status='hint',zoom=True,complete=False,score=0)
    assert layouts[0]['fixedHint'] in loc('#status').text_content()
    assert layouts[0]['fixedHint']!=layouts[0]['hint']
    toggle.focus()
    key('Space')
    expected(page,north=False,status='hint',zoom=True,score=0)
    assert layouts[0]['hint'] in loc('#status').text_content()
    key('Enter')
    expected(page,north=True,status='hint',zoom=True,score=0)
    loc('#next').click()
    expected(page,north=True,lesson=1,zoom=False)
    assert loc('#task').text_content()==layouts[1]['fixedTask']!=layouts[1]['task']
    set_heading(page,90)
    key('h')
    assert layouts[1]['fixedHint'] in loc('#status').text_content()
    assert 'left about 90°' in loc('#status').text_content()
    verify_map(page)
    assert loc('#focusRing').get_attribute('clip-path')=='url(#box)', 'Hint drawing must stay below header'
    screenshot(page,screens,'NorthUp-East')
    key('Space')
    expected(page,north=True,status='miss',score=0)
    assert 'arrow points at' in loc('#status').text_content()
    key('n')
    expected(page,north=False,status='miss',score=0)
    assert 'above the arrow' in loc('#status').text_content()
    assert loc('#task').text_content()==layouts[1]['task']
    toggle.click()
    expected(page,north=True,status='miss',score=0,yaw=90)
    key('Space')
    expected(page,north=True,status='miss',score=0)
    # Held keys, auto-repeat and modifiers do not produce extra switches.
    page.keyboard.down('n')
    page.keyboard.down('n')
    page.keyboard.up('n')
    expected(page,north=False,status='miss',score=0,yaw=90)
    key('Alt+n')
    expected(page,north=False,status='miss',score=0,yaw=90)
    loc('#lessons [data-lesson="11"]').click()
    set_heading(page,28)
    before = verify_map(page)
    toggle.click()
    fixed = verify_map(page)
    assert fixed != before, 'Orientation did not change'
    screenshot(page,screens,'NorthUp-Highline')
    key('z')
    set_heading(page,315)
    assert verify_map(page)==fixed, 'The fixed map moved on a diagonal'
    screenshot(page,screens,'NorthUp-Aim')
    key('n')
    loc('#next').click()
    expected(page,north=False,lesson=0,zoom=False,score=0)


def warning_shapes(page, blast_xy, wave_xy, radius=35.75, hot=True):
    """Inspect the painted polygons, including gaps, phase and the last 340 ms cross."""
    assert page.locator('#zones').get_attribute('clip-path')=='url(#box)'
    shapes = page.locator('#zones > g').evaluate_all("""nodes=>nodes.map(g=>{
        const matrix=g.transform.baseVal.consolidate().matrix;
        return {kind:g.dataset.zone,x:matrix.e,y:matrix.f,
          lines:[...g.querySelectorAll('path')].map(p=>[p.getAttribute('d'),p.getAttribute('fill'),
            p.getAttribute('stroke'),Number(p.getAttribute('stroke-width'))])}
    })""")
    assert len(shapes)==2
    for g, name, xy, r, count, step in zip(shapes, ('blast','quake'), (blast_xy,wave_xy),
                                          (10.5,radius), (28,40), (1,2)):
        assert g['kind']==name
        point(g,xy,name,.001)
        crossing = name=='blast' and hot
        (path,fill,color,width), *extra = g['lines']
        assert (fill,color,width)==('none','#ff632c' if crossing else '#ffad57',1.65)
        chords = re.findall(r'M([-.\d]+) ([-.\d]+)L([-.\d]+) ([-.\d]+)',path)
        assert len(chords)==count//step
        for chord, i in zip(chords,range(0,count,step)):
            for j in (0,1):
                angle = radians(360*(i+j)/count)
                assert same(float(chord[2*j]),r*cos(angle),.0006)
                assert same(float(chord[2*j+1]),r*sin(angle),.0006)
        assert extra==([['M-2.5 -2.5L2.5 2.5M-2.5 2.5L2.5 -2.5','none','#ff632c',1.45]] if crossing else [])


def hazard_drill(page, layouts, screens):
    loc, key = page.locator, page.keyboard.press
    phase = lambda: loc('#map').get_attribute('data-practice')
    def step(ms, cue):
        assert (phase(),loc('#map').get_attribute('data-elapsed'),loc('#clock').get_attribute('data-cue'))==('step',str(ms),cue)
    loc('#lessons [data-lesson="11"]').click()
    warning_shapes(page,(33,-17),(-17.5,44))
    set_heading(page,90)
    warning_shapes(page,(-17,-33),(44,17.5))
    key('z')
    key('h')
    before = state(page)
    key('q')
    assert phase()=='preview' and loc('#clock').is_visible() and loc('#warningKey').is_visible()
    assert loc('#hazard').get_attribute('aria-pressed')=='true' and loc('#routeControls').is_hidden()
    assert loc('#call').text_content()=='Example' and loc('#map').get_attribute('data-elapsed')=='1430'
    expected(page,north=False,yaw=0,zoom=False,score=0,status='ready')
    warning_shapes(page,(33,-17),(-17.5,44))
    set_heading(page,90)
    warning_shapes(page,(-17,-33),(44,17.5))
    key('n')
    warning_shapes(page,(33,-17),(-17.5,44))
    key(']')
    key('[')
    expected(page,north=True,yaw=90,score=0,lesson=11)
    frames(page)
    assert phase()=='preview'
    key('h')
    step(0,'watch')
    for _ in range(10):
        key('h')
    step(1000,'ready')
    warning_shapes(page,(33,-17),(-17.5,44),25,False)
    key('Space')
    assert phase()=='early'
    expected(page,status='miss',score=0)
    key('r')
    for _ in range(15):
        key('h')
    step(1400,'jump')
    assert loc('#call').text_content()=='Jump now'
    warning_shapes(page,(33,-17),(-17.5,44),35)
    screenshot(page,screens,'Hazard-Jump')
    step(1400,'jump')
    key('Space')
    assert phase()=='hit' and loc('#hint').is_disabled()
    expected(page,status='success',score=0)
    key('r')
    page.keyboard.down('Space')
    page.keyboard.down('Space')
    page.keyboard.up('Space')
    assert phase()=='playing', 'Held Start retriggered Jump'
    page.evaluate("window.dispatchEvent(new Event('blur'))")
    assert phase()=='step'
    frozen = loc('#map').get_attribute('data-elapsed')
    frames(page,5)
    assert loc('#map').get_attribute('data-elapsed')==frozen
    key('r')
    key('Space')
    wait(page,"document.querySelector('#map').dataset.practice==='late'")
    assert loc('#zones').count()==0
    expected(page,status='miss',score=0)
    # The same action starts a fresh run after missing the window.
    key('Space')
    wait(page,"document.querySelector('#clock').dataset.cue==='jump'")
    key('Space')
    assert phase()=='hit'
    expected(page,status='success',score=0)
    key('n')
    key('Escape')
    assert state(page)==before and phase()=='' and loc('#focusRing').count()==1
    assert loc('#hint').is_enabled() and loc('#clock').is_hidden() and loc('#routeControls').is_visible()
    warning_shapes(page,(-17,-33),(44,17.5))
    loc('#next').click()
    expected(page,north=False,lesson=0,zoom=False,score=0)
    assert loc('#zones').count()==0
    loc('#mix').click()
    loc('#lessons [data-lesson="7"]').click()
    key('h')
    mixed = state(page)
    assert mixed['seed']
    key('q')
    key('Space')
    loc('#compare').click()
    assert phase()=='step'
    key('Escape')
    wait(page,"!document.querySelector('#photos').open")
    assert phase()=='step'
    key('q')
    assert state(page)==mixed and loc('#focusRing').count()==1
    loc('#original').click()


def course(page, layouts, screens, north=False):
    loc, key = page.locator, page.keyboard.press
    stop = '#lessons [data-lesson]'
    assert loc(stop).evaluate_all('els=>els.map(e=>Number(e.dataset.lesson))') == list(range(LESSONS))
    for mixed in (False,True):
        seed = expected(page,north=north)['seed']
        assert bool(seed) is mixed
        scenes = page.evaluate('s=>BearingsModel.lessons.map((_,i)=>BearingsModel.make(i,s))',seed)
        assert (scenes==layouts) is not mixed
        solved = set()
        for index, scene in enumerate(scenes):
            current = f'{stop}[data-lesson="{index}"]'
            loc(current).click()
            expected(page,north=north,lesson=index,seed=seed,yaw=scene['yaw'],zoom=False,score=index,status='ready',complete=False)
            assert loc(current).get_attribute('aria-current') == 'step'
            assert loc('#topic').text_content() == scene['title'] and loc('#task').text_content() == scene['fixedTask' if north else 'task']
            verify_map(page)
            # Starting, looking at a hint, and turning to the exact answer
            # must never award a point without a deliberate confirmation.
            loc('#confirm').click()
            expected(page,status='miss',score=index,complete=False)
            if index % 2:
                key('h')
            else:
                loc('#hint').click()
            expected(page,status='hint',yaw=scene['yaw'],score=index,complete=False)
            assert scene['fixedHint' if north else 'hint'] in loc('#status').text_content()
            turn = 'right' if wrap(heading(scene)-scene['yaw'])>0 else 'left'
            assert turn in loc('#status').text_content(), (index,turn)
            if index == 11 and not mixed and not north:
                screenshot(page,screens,'Highline')
            angle = floor(heading(scene)+.5)%360
            set_heading(page,angle)
            verify_map(page)
            frames(page)
            expected(page,score=index,complete=False,status='hint')
            if index % 2:
                loc('#confirm').click()
            else:
                key('Space')
            solved.add(index)
            answer = 'done' if len(solved)==LESSONS else 'success'
            expected(page,lesson=index,score=len(solved),complete=True,status=answer)
            assert scene['success'] in loc('#status').text_content()
            if index in (0,1,11):
                before = state(page)
                response = loc('#status').text_content()
                key('n')
                expected(page,north=not north,status=answer,complete=True,score=len(solved))
                assert loc('#status').text_content()==response, 'Changing orientation erased feedback'
                key('n')
                assert state(page)==before, 'Switching changed the answer'
            assert set(loc(stop+'[data-passed=true]').evaluate_all("els=>els.map(e=>Number(e.dataset.lesson))")) == solved
            if index == 0:
                loc('#reset').click()
                expected(page,lesson=0,score=1,yaw=scene['yaw'],complete=False,status='ready')
                set_heading(page,angle)
                loc('#confirm').click()
                expected(page,lesson=0,score=1,complete=True)
            if index == 1:
                # Replaying drill one must skip the already earned second drill.
                loc('#prev').click()
                set_heading(page,floor(heading(scenes[0])+.5)%360)
                loc('#confirm').click()
                expected(page,lesson=0,score=2,complete=True)
            if index < LESSONS-1:
                loc('#confirm').click()
                expected(page,lesson=index+1,score=index+1,complete=False,status='ready')
        if not mixed:
            screenshot(page,screens,'NorthUp-Clear' if north else 'Clear')
        loc('#confirm').click()
        fresh = expected(page,lesson=0,score=0,status='ready',complete=False)
        assert fresh['seed'] and fresh['seed'] != seed and loc('#original').is_enabled()
    loc('#mix').click()
    again = expected(page,lesson=0,score=0,complete=False,status='ready')
    assert again['seed'] and again['seed'] != fresh['seed']
    loc('#original').click()
    expected(page,north=north,seed=0,lesson=0,score=0,yaw=layouts[0]['yaw'],status='ready',complete=False)


def check_detail(page):
    """The close-up must show exactly the HUD from the same full-size frame."""
    metrics = page.evaluate("""async ()=>{
        const q=s=>document.querySelector(s), shot=q('#shot'), close=q('#scopeDetail img');
        await Promise.all([shot.decode(),close.decode(),document.fonts.ready]);
        const crop=q('#scopeDetail').getBoundingClientRect(), img=close.getBoundingClientRect();
        const unit=img.width/1280, modal=q('#photos'), caption=q('#caption').getBoundingClientRect();
        const title=q('#photoTitle').getBoundingClientRect(), exit=q('#photoClose').getBoundingClientRect();
        return {same:shot.src===close.src, width:shot.naturalWidth, height:shot.naturalHeight,
            clip:getComputedStyle(q('#scopeDetail')).overflow,
            border:[(img.right-crop.right)/unit,(crop.top-img.top)/unit,crop.width/unit,crop.height/unit],
            clipped:modal.scrollWidth>modal.clientWidth+1||caption.top<crop.bottom||
                exit.left<title.right||Math.min(exit.bottom,title.bottom)<Math.max(exit.top,title.top),
            enlargement:img.width/shot.getBoundingClientRect().width};
    }""")
    assert metrics['same'] and not metrics['clipped'] and metrics['clip']=='hidden', metrics
    assert metrics['width']*9==metrics['height']*16 and metrics['enlargement']>2, metrics
    assert all(same(found,expected,.05) for found,expected in zip(metrics['border'],(30,28,158,156))), metrics


def photos(page, layouts, screens):
    loc = page.locator
    before = state(page)
    loc('#compare').click()
    assert loc('#photos[open]').is_visible()
    assert 'rotating' in loc('#photoTitle').text_content()
    assert loc('[data-view][aria-pressed=true]').get_attribute('data-view')=='2'
    captions = set()
    for i in range(3):
        loc(f'[data-view="{i}"]').click()
        size = loc('#shot').evaluate("""async img=>{
            await img.decode();
            return [img.naturalWidth,img.naturalHeight,img.alt.length,img.src.startsWith('data:image/png;base64,')];
        }""")
        assert size[0] >= 1280 and size[1] >= 720 and size[2] and size[3], (i,size)
        check_detail(page)
        assert ('54 metres','upper left','points right')[i] in loc('#caption').text_content()
        assert loc('[data-view][aria-pressed=true]').get_attribute('data-view') == str(i)
        captions.add(loc('#caption').text_content().strip())
    assert len(captions) == 3 and '' not in captions
    for key in ('h','z','d',']','n','q'):
        page.keyboard.press(key)
    assert state(page) == before, 'Dialog leaked keyboard commands'
    page.keyboard.press('Escape')
    closed = """()=>document.activeElement===document.querySelector('#compare') &&
        !document.querySelector('#photos').open && !document.querySelector('#shot').hasAttribute('src') &&
        !document.querySelector('#scopeDetail img').hasAttribute('src')"""
    wait(page, closed)
    loc('#compare').click()
    loc('#photoClose').click()
    wait(page, closed)


# No connected devices are exposed. The first slot holds an unsupported
# controller so the synthetic standard device must be found in a sparse list.
PAD = """(()=>{
    const sim=window.sim={index:2, connected:false, mapping:'standard', reads:0, fail:false,
        buttons:Array.from({length:17},()=>({pressed:false,value:0})),axes:[0,0,0,0],
        set(keys=[],x=0,lt=0){
            this.axes[2]=x;
            this.buttons.forEach((b,k)=>{b.pressed=keys.includes(k);b.value=Number(b.pressed)});
            this.buttons[6].value=lt;
        }
    };
    Object.defineProperty(navigator,'getGamepads',{value:()=>{
        sim.reads++;
        if(sim.fail)throw Error('API blocked');
        const devices=[{mapping:'',connected:true,axes:[0,0],buttons:sim.buttons},null,null,null];
        if(sim.connected)devices[sim.index]=sim;
        return devices;
    }});
})();"""


def gamepad(page, layouts, screens):
    js, loc = page.evaluate, page.locator
    pad = loc('#pad')
    def status(name):
        wait(page, 'name=>document.querySelector("#padStatus").dataset.state===name',name)
    def hold(keys=(), x=0, lt=0):
        js('args=>sim.set(...args)', [list(keys),x,lt])
        frames(page,4)
    def tap(*keys):
        hold(keys)
        hold()

    status('off')
    frames(page)
    assert js('sim.reads') == 0 and pad.get_attribute('aria-pressed') == 'false'
    js('sim.fail=true')
    pad.click()
    status('blocked')
    reads = js('sim.reads')
    hold([0])
    assert js('sim.reads') == reads
    js('sim.fail=false')
    pad.click()
    pad.click()
    status('waiting')
    js('()=>{sim.connected=true;sim.set([0],1,.8)}')
    status('neutral')
    hold([0],1,.8)
    expected(page,lesson=0,yaw=0,status='ready',zoom=False)
    hold(x=.21)
    status('neutral')
    hold(x=.15)
    status('ready')
    expected(page,yaw=0)
    assert [loc('#'+k+'Key').text_content() for k in ('confirm','hint','retry')] == ['A','X','Y']
    screenshot(page,screens,'Controller')
    assert loc('#hazardKey').text_content()=='D-pad ↓'
    phase = lambda: loc('#map').get_attribute('data-practice')
    tap(13,0)
    assert phase()==''
    hold([13])
    frames(page,5)
    assert phase()=='preview'
    assert loc('#score').is_hidden() and 'jumps' in loc('#padStatus').text_content()
    hold()
    tap(0)
    assert phase()=='playing'
    js('sim.connected=false')
    status('waiting')
    assert phase()=='step'
    paused = loc('#map').get_attribute('data-elapsed')
    js('()=>{sim.set([0]);sim.connected=true}')
    status('neutral')
    hold([0])
    hold()
    status('ready')
    assert phase()=='step' and loc('#map').get_attribute('data-elapsed')==paused
    tap(3)
    assert phase()=='preview'
    tap(2)
    for _ in range(14):
        tap(2)
    assert phase()=='step' and loc('#call').text_content()=='Jump now'
    tap(0)
    assert phase()=='hit'
    tap(13)
    assert phase()=='' and loc('#confirmText').text_content()=='Check turn'
    assert loc('#score').is_visible() and 'checks' in loc('#padStatus').text_content()
    expected(page,north=False,yaw=0,score=0,status='ready')
    assert loc('#viewKey').text_content()=='D-pad ↑'
    hold([12])
    frames(page,5)
    expected(page,north=True,yaw=0,status='ready',score=0)
    hold()
    tap(12,0)
    tap(12,2)
    tap(12,13)
    hold([12,14])
    hold([12])
    hold()
    assert state(page)['yaw']>180
    expected(page,north=True,status='ready',score=0)
    tap(3)
    expected(page,north=True,yaw=0)
    # Opt-in stays active on replacement, held view commands do not.
    js('sim.connected=false')
    status('waiting')
    js('()=>{sim.set([12]);sim.connected=true}')
    status('neutral')
    expected(page,north=True)
    hold()
    status('ready')
    hold([12],lt=.9)
    expected(page,north=False,zoom=True,yaw=0,score=0)
    hold()
    hold(lt=.49)
    expected(page,zoom=True)
    verify_map(page)
    hold(lt=.34)
    expected(page,zoom=True)
    hold(lt=.28)
    expected(page,zoom=False)
    hold(x=.95)
    hold()
    assert 0 < state(page)['yaw'] < 180, 'Right stick failed'
    tap(3)
    expected(page,yaw=0)
    tap(14)
    assert 180 < state(page)['yaw'] < 360, 'D-pad left failed'
    tap(3)
    tap(15)
    assert 0 < state(page)['yaw'] < 180, 'D-pad right failed'
    tap(3)
    tap(0,2)
    tap(4,5)
    expected(page,lesson=0,yaw=0,status='ready')
    tap(2)
    expected(page,status='hint')
    tap(3)
    expected(page,status='ready')
    tap(4)
    expected(page,lesson=11)
    tap(5)
    expected(page,lesson=0,score=0)
    # A held confirmation cannot trigger on return, reconnect or handoff.
    set_heading(page, floor(heading(layouts[0])+.5)%360)
    js("window.dispatchEvent(new Event('blur'))")
    status('paused')
    hold([0])
    js("window.dispatchEvent(new Event('focus'))")
    status('neutral')
    expected(page,score=0,complete=False)
    hold()
    status('ready')
    js('sim.connected=false')
    status('waiting')
    js('()=>{sim.connected=true;sim.set([0])}')
    status('neutral')
    hold()
    status('ready')
    js('()=>{sim.index=3;sim.set([0])}')
    status('neutral')
    expected(page,score=0,complete=False)
    hold()
    status('ready')
    hold([0],lt=.9)
    expected(page,score=1,lesson=0,status='success',complete=True,zoom=True)
    frames(page)
    expected(page,score=1,lesson=0)
    hold()
    tap(0)
    expected(page,score=1,lesson=1,status='ready',complete=False,zoom=False)
    tap(12)
    expected(page,north=True,lesson=1,score=1)
    verify_map(page)
    screenshot(page,screens,'NorthUp-Controller')
    page.set_viewport_size(dict(width=320,height=568))
    assert js("""()=>{
        const el=id=>document.getElementById(id).getBoundingClientRect();
        const mode=el('viewMode'),key=el('northUp'),degrees=el('degrees');
        return mode.left>key.right && degrees.left>mode.right && degrees.right<innerWidth &&
               mode.top>=key.top && mode.bottom<=key.bottom;
    }"""), 'Controller key, view label and bearing must share the same row'
    page.set_viewport_size(dict(width=1440,height=960))
    tap(1)
    status('off')
    assert loc('#viewKey').text_content()=='N'
    reads = js('sim.reads')
    tap(4)
    tap(12)
    expected(page,north=True)
    assert js('sim.reads') == reads and pad.get_attribute('aria-pressed') == 'false'
    expected(page,lesson=1,score=1)
    pad.click()
    status('ready')
    loc('#compare').click()
    status('off')
    loc('#photoClose').click()
    wait(page,"document.activeElement===document.querySelector('#compare')")


def responsive(page, layouts, screens):
    loc = page.locator
    expected(page,north=False)
    for width in WIDTHS:
        height = {1440:960,1280:720,320:568}.get(width,844)
        if width==1030:
            height = 790
        page.set_viewport_size(dict(width=width,height=height))
        problems = page.evaluate("""async ()=>{
            await document.fonts.ready;
            const errors=[];
            const toggle=document.querySelector('#northUp');
            function bounds(label){
                for(const e of document.querySelectorAll('header,main,button,#topic,#task,#status,#map,#heading,#score,#viewMode,#degrees,#clock,#warningKey')){
                    if(!e.getClientRects().length)continue;
                    const b=e.getBoundingClientRect();
                    if(b.left<-.65 || b.right>innerWidth+.65 || e.scrollWidth>e.clientWidth+1 ||
                        (e.matches('button') && Math.min(b.width,b.height)<30))
                        errors.push([label,e.id||e.textContent.slice(0,20),b.width,e.scrollWidth]);
                }
                if(document.documentElement.scrollWidth>innerWidth+1)errors.push([label,'body']);
            }
            for(const button of document.querySelectorAll('#lessons button'))for(const north of [true,false]){
                toggle.click();
                button.click();
                if(document.querySelector('#map').dataset.northUp!==String(north))errors.push(['toggle',north]);
                bounds(button.dataset.lesson);
            }
            const test=document.querySelector('#hazard');
            test.click();
            for(const state of ['preview','jump','hit']){
                if(state==='jump')for(let i=0;i<15;i++)document.querySelector('#hint').click();
                if(state==='hit')document.querySelector('#confirm').click();
                bounds(state);
                if(innerWidth<=760){
                    for(const e of document.querySelectorAll('#map,#clock,#confirm')){
                        const b=e.getBoundingClientRect();
                        if(b.top < -1 || b.bottom > innerHeight+1)errors.push([state,e.id,b.top,b.bottom]);
                    }
                }
            }
            test.click();
            return errors;
        }""")
        assert not problems, (width, problems[:3])
        loc('#compare').click()
        assert loc('[data-view][aria-pressed=true]').get_attribute('data-view')=='0'
        check_detail(page)
        loc('#photoClose').click()
        wait(page,"!document.querySelector('#photos').open")
        if width in (390,320):
            page.evaluate('window.scrollTo(0,0)')
            screenshot(page,screens,'Phone'+str(width))
    loc('#lessons [data-lesson="0"]').tap()
    loc('#northUp').tap()
    expected(page,north=True,score=0)
    loc('#right').tap()
    expected(page,yaw=3)
    loc('#left').tap()
    expected(page,yaw=0)
    loc('#zoom').tap()
    expected(page,zoom=True)
    verify_map(page)
    loc('#map').scroll_into_view_if_needed()
    b = loc('#map').bounding_box()
    # A horizontal swipe over one quarter of the map turns 45 degrees.
    session = page.context.new_cdp_session(page)
    try:
        for action, fraction in (('touchStart',.30),('touchMove',.43),('touchMove',.55),('touchEnd',None)):
            touches = [] if fraction is None else [{'x':b['x']+b['width']*fraction,'y':b['y']+b['height']*.5}]
            session.send('Input.dispatchTouchEvent',dict(type=action,touchPoints=touches))
    finally:
        session.detach()
    frames(page)
    assert same(state(page)['yaw'],45,1.2), state(page)
    expected(page,north=True,zoom=True,complete=False)
    verify_map(page)
    screenshot(page,screens,'NorthUp-Phone320')
    loc('#reset').tap()
    expected(page,yaw=0,zoom=False)
    set_heading(page,floor(heading(layouts[0])+.5))
    expected(page,complete=False,score=0)
    loc('#confirm').tap()
    expected(page,status='success',score=1)
    passed = state(page)
    loc('#hazard').tap()
    loc('#hint').tap()
    assert loc('#map').get_attribute('data-practice')=='step'
    loc('#confirm').tap()
    assert loc('#map').get_attribute('data-practice')=='early'
    loc('#reset').tap()
    assert loc('#map').get_attribute('data-practice')=='preview'
    assert page.evaluate('document.documentElement.scrollWidth<=innerWidth+1')
    screenshot(page,screens,'Hazard-Phone320')
    loc('#hazard').tap()
    assert state(page)==passed
    loc('#mix').tap()
    assert expected(page,score=0,lesson=0)['seed']
    loc('#original').tap()
    expected(page,seed=0,north=True)
    loc('#northUp').tap()
    expected(page,north=False)
    loc('#compare').tap()
    for i in range(3):
        loc(f'[data-view="{i}"]').tap()
        check_detail(page)
    assert loc('#photos').evaluate("d=>d.open && d.scrollWidth<=d.clientWidth+1")
    loc('#photoClose').tap()
    page.set_viewport_size(dict(width=1440,height=960))


def staging_sweep(page, scene, north=False, zoom=False):
    """Drive all compass points through the actual slider, including SVG placement."""
    page.locator('#lessons [data-lesson="11"]').click()
    if north:
        page.locator('#northUp').click()
    if zoom:
        page.locator('#zoom').click()
    expected(page,north=north,zoom=zoom)
    snapshots = json.loads(page.evaluate("""()=>{
        const read=__DRAWN__;
        const slider=document.querySelector('#heading'), art=document.querySelector('#display');
        const shots=[], terrain=document.querySelector('#terrain').innerHTML;
        for(let d=0;d<360;d++){
            slider.value=String(d);
            slider.dispatchEvent(new Event('input',{bubbles:true}));
            shots.push({
                yaw:Number(document.querySelector('#map').dataset.yaw),
                drawing:read(), staticTerrain:document.querySelector('#terrain').innerHTML===terrain,
                line:[...art.querySelector('#terrain polyline').points].map(p=>[p.x,p.y]),
                labels:[...art.querySelectorAll('text')].map(t=>t.textContent),
                positions:[...art.querySelectorAll('[data-marker]')].map(m=>[m.dataset.marker,m.getAttribute('transform')])
            });
        }
        return JSON.stringify(shots);
    }""".replace('__DRAWN__', DRAWN)))
    assert len(snapshots)==360
    for yaw, shot in enumerate(snapshots):
        assert shot['yaw'] == yaw
        check_compass(shot['drawing'],yaw,north,zoom)
        if north:
            assert shot['staticTerrain'] and shot['positions']==snapshots[0]['positions'], (yaw,'moved in north-up')
        assert shot['labels'] == [f'{DIRECTIONS[((yaw+22)//45)%8]} {yaw:03d}', '7', '54m'], (yaw, shot['labels'])
        assert len(shot['line'])==3 and shot['line'][0]==[0,0], (yaw,'climb route')
        rotation = radians(0 if north else yaw)
        for (n,e),(x,y) in zip(((36*64,73*64),(2620,4735)),shot['line'][1:]):
            assert same(x,(e*cos(rotation)-n*sin(rotation))/40,.001)
            assert same(y,-(n*cos(rotation)+e*sin(rotation))/40,.001)
        # Use the polar form of the transform to recheck each painted marker
        # independently of both the model and the Cartesian checks above.
        points = [m for m in scene['contacts'] if not any(m[k] for k in ('cloaked','hidden','dead'))]
        points += scene['goals'] + [dict(id='north',n=100,e=0)]
        positions = dict(shot['positions'])
        assert len(positions)==len(points)==len(shot['positions'])
        for p in points:
            angle = atan2(p['e'],p['n']) - radians(0 if north else yaw)
            x,y = sin(angle),-cos(angle)
            pad = 2 if p['id']=='north' else 12 if p.get('priority') else 9 if p.get('major') else 6
            r = min(2.5*hypot(p['e'],p['n']),1/max(abs(x)/(77-pad),abs(y)/(65-pad)))
            match = re.fullmatch(r'translate\(\s*([-\d.]+)[, ]+\s*([-\d.]+)\s*\)',positions[p['id']])
            assert match and same(float(match[1]),r*x,.001) and same(float(match[2]),r*y,.001), (yaw,p['id'])
    expected(page,lesson=11,score=0,complete=False,north=north,zoom=zoom)
    if north:
        page.locator('#northUp').click()
    page.locator('#next').click()


def exercise(browser, file, screens):
    context = browser.new_context(viewport={'width':1440,'height':960}, device_scale_factor=1, has_touch=True,
                                  reduced_motion='reduce', service_workers='block', offline=True)
    context.add_init_script(PAD)
    issues = []
    context.on('request',lambda r:issues.append(r.url[:100])
               if r.url != file.as_uri() and not r.url.startswith('data:image/') else None)
    context.on('requestfailed',lambda r:issues.append((r.url[:100],r.failure)))
    page = context.new_page()
    page.set_default_timeout(10000)
    page.on('pageerror',lambda err:issues.append(str(err)[:200]))
    page.on('console',lambda m:issues.append(m.text[:200]) if m.type == 'error' else None)
    page.goto(file.as_uri(),wait_until='load')
    assert not issues, issues[:3]
    layouts = model_checks(page)
    expected(page,north=False)
    for fixed in (False, True):
        for aim in (False, True):
            staging_sweep(page,layouts[-1],fixed,aim)
    print('Verified 12 x 360 projections in both views, mixed seeds and 1,440 painted headings.',flush=True)
    for check in (controls,orientation,hazard_drill,course,photos,gamepad,responsive):
        if check is responsive:
            # Reload must not inherit scores or opt-in from the controller pass.
            page.reload()
            expected(page,north=False,lesson=0,yaw=0,score=0,seed=0)
            assert page.evaluate('sim.reads') == 0
        check(page, layouts, screens)
        if check is course:
            page.keyboard.press('n')
            course(page, layouts, screens, True)
            print('Both views passed guided and mixed courses, including checks, retries and hints.',flush=True)
        if check is photos:
            expected(page,north=True)
            page.keyboard.press('n')
        assert not issues, issues[:3]
    context.close()


def main():
    if not __debug__:
        raise RuntimeError('Assertions must be enabled to check the minimap drills.')
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('file',type=Path,nargs='?',default=ROOT/'Previews/Bearings.html')
    cli.add_argument('--screens',type=Path,help='Optional screenshot folder under Saved')
    args = cli.parse_args()
    file = args.file.resolve()
    screens = args.screens.resolve() if args.screens else None
    if screens and not screens.is_relative_to((ROOT/'Saved').resolve()):
        cli.error('Write screenshots under Saved only.')
    static_checks(file)
    browsers = [Path(os.environ.get('BROWSER_BIN','')),
                Path(os.environ.get('PROGRAMFILES',''))/'Google/Chrome/Application/chrome.exe',
                Path(os.environ.get('ProgramFiles(x86)',''))/'Microsoft/Edge/Application/msedge.exe']
    exe = next((str(p) for p in browsers if p.is_file()),None)
    with sync_playwright() as pw:
        browser = pw.chromium.launch(headless=True, executable_path=exe, args=[
            '--disable-gpu','--disable-accelerated-video-decode','--disable-background-networking','--no-first-run'])
        try:
            exercise(browser,file,screens)
        finally:
            browser.close()
    print(f'PASS {file.name} | rotating and north-up, guided and mixed 12/12, keyboard, drag, swipe, aim, virtual controller, '
          f'reconnect, timed and untimed hazard drill, 3 photos, {len(WIDTHS)} widths, offline')


if __name__ == '__main__':
    main()
