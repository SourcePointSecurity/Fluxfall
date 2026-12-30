"""Check local release notes, including decoded clips, effect cues, gallery and offline links."""
import argparse
from collections import Counter
from filecmp import cmp
import json
import os
from pathlib import Path
import re
import shutil
from tempfile import TemporaryDirectory
from urllib.parse import unquote

from bs4 import BeautifulSoup
from playwright.sync_api import sync_playwright

from HighwaterNotes import ROOT, MARKDOWN, GALLERY, build, edition, render
from StartBook import INSTRUCTIONS, PLANNERS

TAKES = ('path09', 'path10', 'path11', 'echo045', 'power03',
         'pilot11', 'pilot14', 'pilot17', 'power09', 'power11')
KEYS = {'3':'power03', '4':'path09', '5':'path10', '6':'path11'}
PILOT_FRAMES = {'pilot11':27, 'pilot14':43, 'pilot17':39}


def references(doc):
    for attr in ('href', 'src', 'data-file'):
        for item in doc.select('['+attr+']'):
            if attr=='data-file' and item.has_attr('data-stage'):
                assert item[attr]=='rehearsal:'+item['data-reel'] and re.fullmatch(r'(?:power|path)[0-9]{2,3}',item['data-reel'])
                continue
            yield item[attr]


def static_checks(file, windows):
    page = file.read_text(encoding='utf-8')
    expected, extras = render(ROOT, windows)
    assert page == expected, 'Stale release notes. Rebuild after editing the source or publication stamp.'
    doc = BeautifulSoup(page, 'html.parser')
    md = (ROOT/MARKDOWN).read_text(encoding='utf-8-sig')
    heading = next(x.strip('*') for x in md.splitlines() if x.startswith('**') and ' changelog · ' in x)
    status, stamp = heading.split(' · ', 1)
    assert status in doc.select_one('.eyebrow').get_text() and stamp in doc.footer.get_text()
    for stage in ('Development changelog','Release changelog'):
        fixture = md.replace(heading, stage+' · December 29, 2026 · 09:45 UTC', 1)
        label, date, remaining = edition(fixture)
        assert (label, date) == (stage, 'December 29, 2026 · 09:45 UTC')
        assert remaining == md[md.index('## Watch'):]
    assert len(doc.select('h1')) == 1 and not doc.select('[data-view], #old, #switcher')
    assert '1.2.0' not in page and not re.search(r'(?i)file:|https?:|(?:releases|saved|users)[/\\]', page)
    assert not re.search(r'%%[A-Z]+%%', page)
    assert [b['data-take'] for b in doc.select('[data-take]')] == list(TAKES)
    gallery=doc.select('aside a img[alt]')
    folder='Handbook/Highlights/' if windows else ''
    assert len(gallery)==len({key for key,_ in GALLERY})==48
    assert {'ImpactBolt','ImpactShield','ImpactGuard','ImpactDefeat','ScopeFixedEast','ScopeBoldEast','CabinetComfort'} <= {key for key,_ in GALLERY}
    assert [(img['src'],img['alt']) for img in gallery] == [
        (folder+key+'121.png', caption) for key,caption in GALLERY]
    assert all(img.parent['href']==img['src'] for img in gallery)
    assert len(set(a['href'] for a in doc.select('a[data-still]'))) >= 22
    guide = ('' if windows else '../')+'Start%20Here.html'
    tools = 'Handbook/' if windows else ''
    base = file.parent if windows else file.parent.parent
    chapters = {name for _,name,_ in INSTRUCTIONS}
    targets = set()
    body = md[md.index('## Watch'):]
    linked = Counter(re.findall(r'\]\(([A-Za-z0-9_-]+)\.md\)', body))
    planners = Counter(re.findall(r'\]\(Previews/([A-Za-z0-9_-]+)\.html\)', body))
    playbook_count = planners.pop('Expedition', 0)
    jump_count = planners.pop('Skystep', 0)
    assert jump_count >= 1
    jump_url = ('Handbook/Highlights/' if windows else '')+'Skystep.html'
    jump_path = file.parent/jump_url
    jump_guide = jump_path.read_text(encoding='utf-8')
    jump_media = {'SkystepRun121.mp4','SkyRange121.mp4','SkyRangeLaunch121.png','SkystepApproach121.png'}
    for name in jump_media:
        assert name in jump_guide and (jump_path.parent/name).stat().st_size > 2000, name
    assert playbook_count and linked and set(linked) <= chapters
    helpers = {'FirstSector','Checkpoint','Bearings'}
    assert helpers <= set(planners) <= set(PLANNERS) | helpers
    links = Counter(a['href'] for a in doc.select('article a'))
    assert links[jump_url] == jump_count
    assert all(links[guide+'#read/'+k] == n for k,n in linked.items())
    assert all(links[tools+k+'.html'] == n for k,n in planners.items())
    assert links['PvE/Playbook.html' if windows else 'Expedition.html'] == playbook_count
    for url in references(doc):
        if url.startswith('#'):
            assert doc.find(id=url[1:]), url
            continue
        path = (file.parent/unquote(url.split('#')[0])).resolve()
        assert path.is_relative_to(base.resolve()) and path.is_file() and path.stat().st_size, url
        if url.startswith('Handbook/Highlights/'):
            targets.add(path.name)
    if windows:
        folder = file.parent/'Handbook/Highlights'
        assert set(extras) == targets | jump_media == {p.name for p in folder.iterdir()}
        assert {p.name for p in folder.glob('*.mp4')} == {'Reel-'+k+'-121.mp4' for k in PILOT_FRAMES} | {'SkystepRun121.mp4','SkyRange121.mp4'}
        for p in folder.iterdir():
            assert cmp(p, ROOT/'Previews'/p.name, shallow=False), p.name
    return len(linked), len(planners), len(extras)


def mock_bundle(folder):
    """Stage only referenced handbook files in a fresh location with spaces."""
    out = build(ROOT, folder/'Release Notes.html', windows=True)
    doc = BeautifulSoup(out.read_text(encoding='utf-8'), 'html.parser')
    for url in set(references(doc)):
        name = unquote(url.split('#')[0])
        if not name or name.startswith('Handbook/Highlights/'):
            continue
        target = folder/name
        assert target.resolve().is_relative_to(folder.resolve())
        if target.exists():
            continue
        if name == 'PvE/Playbook.html':
            from ExpeditionBook import build as make_playbook
            target.parent.mkdir(parents=True, exist_ok=True)
            make_playbook(ROOT, target, windows=True)
            continue
        source = ROOT/name.replace('Handbook/','Previews/')
        target.parent.mkdir(parents=True, exist_ok=True)
        try:
            os.link(source, target)
        except OSError:
            shutil.copyfile(source, target)
    return out


def browser_checks(browser, file, windows, screens):
    errors = []
    page = browser.new_page(viewport={'width':1440,'height':960}, device_scale_factor=1,
                            offline=True, reduced_motion='reduce', service_workers='block')
    page.set_default_timeout(8000)
    page.on('pageerror', lambda exc:errors.append(str(exc)))
    page.on('console', lambda msg:errors.append(msg.text[:180]) if msg.type == 'error' else None)
    page.on('request', lambda req:errors.append(req.url) if not req.url.startswith('file:') else None)
    page.goto(file.as_uri(), wait_until='load')
    take = page.locator('#take')
    cues = json.loads((ROOT/'Previews/ClassesMedia/cues.js').read_text().split('=',1)[1].strip().rstrip(';'))
    cues.update({key:(frame+.1)/18 for key,frame in PILOT_FRAMES.items()})

    def shot(name):
        if screens:
            screens.mkdir(parents=True, exist_ok=True)
            dest = screens/(('Windows-' if windows else 'Source-')+name+'.png')
            page.screenshot(path=str(dest), animations='disabled')

    def bounds(width, height):
        page.set_viewport_size({'width':width, 'height':height})
        sizes = page.evaluate('[document.body.scrollWidth,document.documentElement.scrollWidth,innerWidth]')
        assert max(sizes)-min(sizes) < 2, sizes
        assert not page.evaluate('[...document.querySelectorAll(".table")].some(t=>t.scrollWidth>t.clientWidth+1)'), sizes
        assert not errors, errors

    def at_cue(key):
        pick = page.locator('[data-take][aria-pressed=true]')
        assert pick.get_attribute('data-take') == key
        assert page.locator('#actor').text_content() == pick.get_attribute('data-label')
        assert page.locator('#detail').text_content() == pick.get_attribute('data-detail')
        assert abs(float(pick.get_attribute('data-at'))-cues[key]) < .00001
        assert take.get_attribute('src') == pick.get_attribute('data-file')
        landing=('Handbook/' if windows else '')+('Crew.html' if key.startswith('pilot') else 'Classes.html#play/'+key)
        assert page.locator('#tryClip').get_attribute('href') == landing, (key,landing)
        assert (file.parent / landing.split('#')[0]).is_file()
        page.wait_for_function("""t=>{
          const m=document.querySelector('video');
          return m.readyState>=2 && m.paused && !m.seeking && m.duration>t && m.videoWidth>0 &&
            Math.abs(m.currentTime-t)<.025 && document.querySelector('#track[data-hold]');
        }""", arg=cues[key])
        value = page.eval_on_selector('#track', "e=>parseFloat(e.style.getPropertyValue('--moment'))")
        assert abs(value-100*cues[key]/take.evaluate('e=>e.duration')) < .01, key

    at_cue('path09')  # Reduced motion must open on the first clip's marked frame.
    shot('Intro')
    for value in (.5,.25,1.):
        if value==.25: page.locator('#clipRate').click()
        else: page.keyboard.press('k')
        assert take.evaluate('v=>v.playbackRate')==value
        at_cue('path09')
    page.keyboard.press('k')
    for key in TAKES:
        page.locator('[data-take="'+key+'"]').click()
        page.keyboard.press('v')
        at_cue(key)
        assert take.evaluate('v=>v.playbackRate')==.5
    page.keyboard.press('k')
    page.keyboard.press('k')
    for button,key in KEYS.items():
        page.keyboard.press(button)
        page.locator('#focus').click()
        at_cue(key)
    # Run without waits so an abandoned clip's metadata cannot take over the new cue.
    page.evaluate("""()=>{for(const key of ['3','5','v','4','6','v'])
        document.dispatchEvent(new KeyboardEvent('keydown',{key}))}""")
    at_cue('path11')
    for control in ('r','button'):
        if control == 'button':
            page.locator('#again').click()
        else:
            page.keyboard.press(control)
        page.wait_for_function("""()=>{const m=document.querySelector('video');
            return !m.paused && m.currentTime>.04 && m.currentTime<.75}""")
        page.keyboard.press('v')
        at_cue('path11')
    page.locator('article a[href$="echo045.mp4"]').click()
    page.keyboard.press('v')
    at_cue('echo045')
    page.locator('aside a').first.click()
    pictures = page.eval_on_selector_all('a[data-still]', 'a=>[...new Set(a.map(x=>x.href))]')
    opened = set()
    for _ in pictures:
        page.wait_for_function("""()=>{const i=document.querySelector('#still');
            return i.complete && i.naturalWidth>0 && i.src===document.querySelector('#full').href}""")
        opened.add(page.locator('#still').get_attribute('src'))
        page.keyboard.press('ArrowRight')
    assert opened == set(pictures), (len(opened),len(pictures))
    page.keyboard.press('ArrowLeft')
    page.keyboard.press('3')
    assert page.locator('[data-take][aria-pressed=true]').get_attribute('data-take') == 'echo045'
    page.keyboard.press('Escape')
    assert not page.locator('dialog').is_visible()
    for width, height in [(1440,960),(1280,720),(880,760),(768,900),(390,844),(320,640)]:
        bounds(width, height)
        if width == 390:
            page.evaluate('window.scrollTo(0,0)')
            shot('Phone')
    page.locator('article a[href$="FieldSuitLineup.png"]').click()
    page.wait_for_function('()=>document.querySelector("#still").naturalWidth>0')
    page.locator('#close').click()
    assert not page.locator('dialog').is_visible()
    page.emulate_media(reduced_motion='no-preference')
    page.reload(wait_until='load')
    page.wait_for_function("()=>!document.querySelector('video').paused && document.querySelector('video').currentTime>.04")
    # Open a real local handbook link and verify the reader renders every chapter.
    chapters = page.eval_on_selector_all('article a[href*="#read/"]', 'a=>a.map(x=>x.hash)')
    titles = {'#read/'+name:title for _,name,title in INSTRUCTIONS}
    page.locator('article a[href*="#read/"]').first.click(timeout=18000)
    for chapter in chapters:
        page.evaluate('k=>{location.hash=k}',chapter)
        page.wait_for_function("t=>document.getElementById('title')?.textContent===t",arg=titles[chapter])
        assert page.locator('#article').inner_text().strip(), chapter
    assert not errors, errors
    page.close()


def main():
    if not __debug__:
        raise RuntimeError('Assertions must be enabled for the release notes check.')
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('file', type=Path, nargs='?', default=ROOT/'Previews/Highwater.html')
    cli.add_argument('--windows', action='store_true', help='Force Windows layout for a renamed file')
    cli.add_argument('--mock', action='store_true', help='Also exercise a relocated Windows bundle')
    cli.add_argument('--screens', type=Path)
    args = cli.parse_args()
    paths = [Path(os.environ.get('PROGRAMFILES',''))/'Google/Chrome/Application/chrome.exe',
             Path(os.environ.get('ProgramFiles(x86)',''))/'Microsoft/Edge/Application/msedge.exe']
    exe = next((path for path in paths if path.is_file()), None)
    with sync_playwright() as engine:
        browser = engine.chromium.launch(headless=True, executable_path=str(exe) if exe else None,
            args=['--disable-gpu','--no-first-run','--disable-background-networking'])
        def check(file, windows):
            chapters, planners, extras = static_checks(file, windows)
            browser_checks(browser, file, windows, args.screens)
            print(f'PASS {file.name} | 10 marked clips, 3/4/5/6, V, R, gallery, six widths, '
                  f'{chapters} chapters, {planners} planners, {extras} highlights')
        check(args.file.resolve(), args.windows or args.file.name.lower() == 'release notes.html')
        if args.mock:
            parent = ROOT/'Saved/Release13'
            parent.mkdir(parents=True, exist_ok=True)
            with TemporaryDirectory(prefix='Highwater validation ', dir=parent) as scratch:
                check(mock_bundle(Path(scratch)/'Extracted game'), True)
        browser.close()


if __name__ == '__main__':
    main()
