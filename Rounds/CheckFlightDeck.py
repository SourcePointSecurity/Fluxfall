"""Exercise the Operators page of a local Start Here.html in isolated, offline Chromium.

python -B Rounds/CheckFlightDeck.py "Start Here.html" [--draft] [--quick]
The full check covers every operator, all five journeys and all 480 builds.
No browser profile, controller or game is required.
"""
import argparse
from collections import defaultdict
from io import BytesIO
import json
import os
from pathlib import Path
import re
from urllib.parse import unquote, urlsplit

from PIL import Image
from playwright.sync_api import sync_playwright

import CoastalTours
import CrewTours
from PilotFilms import operator_files


MODES = ('campaign', 'expedition', 'swarm', 'lifeline', 'outlands')
SAMPLE = (0, 12, 22, 48, 59)


def names():
    source = (CrewTours.SRC / 'Hero.h').read_text('utf-8-sig')
    table = source.split('* Name(int H)', 1)[1].split('};', 1)[0]
    pilots = re.findall(r'TEXT\("([^"]+)"\)', table)
    assert len(pilots) == len(set(pilots)) == CrewTours.OPERATORS == 60
    return [name.lower() for name in pilots]


def catalogues(tools):
    """Reject a stale destination even when the handbook has a correct fragment."""
    for filename in ('Classes.html', 'FirstSector.html', 'LifelineBriefing.html', 'ShoreChart.html'):
        path = tools / filename
        assert path.is_file() and path.stat().st_size, path
    classes = (tools / 'Classes.html').read_text('utf-8-sig').split('const data=', 1)[1]
    roles = json.JSONDecoder().raw_decode(classes.lstrip())[0]['roles']
    study = (tools / 'FirstSector.html').read_text('utf-8-sig').split('id="study">', 1)[1]
    openings = json.JSONDecoder().raw_decode(study.lstrip())[0]['rows']
    assert len(roles) == 120 and len(openings) == 360, (tools, len(roles), 'classes', len(openings), 'openings')
    return roles, openings


def reference(roles, openings):
    """Derive the expected cards from the tours, independently of the handbook generator."""
    result = defaultdict(dict)
    visited = set()
    for turn in range(5):
        rows = CrewTours.roster(turn) if turn < 3 else CoastalTours.roster(turn)
        for row in rows:
            hero, mode, slot, branch = (row[k] for k in ('hero', 'mode', 'id', 'branch'))
            lane = slot * 3 + branch
            role = roles[slot]
            assert 0 <= branch < 3 and role['name'] == row['role'], row
            assert role['lanes'][branch]['cast']['id'] == lane, row
            if mode < 3:
                assert all(openings[lane][k] == row[k] for k in ('hero', 'mode', 'id', 'branch')), row
                visited.add(lane)
                trip = f'FirstSector.html#try/{slot}/{branch}'
            else:
                trip = 'LifelineBriefing.html' if mode == 3 else 'ShoreChart.html'
            group = result[hero, mode]
            assert (slot, branch) not in group, row
            group[slot, branch] = [f'Classes.html#play/path{lane:02d}',
                                   f'Classes.html#play/power{slot:02d}', trip]
    assert visited == set(range(360)) and len(result) == 300
    for hero in range(60):
        assert [len(result[hero, mode]) for mode in range(5)] == [2, 2, 2, 1, 1], hero
    return result


def verify_cards(actual, expected, label):
    # The order of the two original-mode examples is immaterial. Reject
    # duplicates before comparing so a repeated card cannot hide a missing one.
    found = {}
    for slot, branch, links in actual:
        assert slot and slot.isdecimal() and branch in ('0', '1', '2'), (label, slot, branch)
        key = int(slot), int(branch)
        assert key not in found, (label, 'duplicate card', key)
        found[key] = links
    assert found == expected, (label, 'class, path or destination', found, expected)


def cards(page, tools, plans, hero, mode):
    actual = page.locator('#pilotBuilds').evaluate("""(panel, folder) => {
        const base = new URL(folder + '/', document.baseURI).href;
        const shown = el => !!el.getClientRects().length && getComputedStyle(el).visibility !== 'hidden';
        if (!shown(panel)) throw Error('Missing build panel');
        return Array.from(panel.querySelectorAll('.pilotBuild'), card => {
            if (!card.matches('article') || !shown(card)) throw Error('Missing visible build article');
            const targets = ['pilotAction', 'pilotSignature', 'pilotTrip'].map(kind => {
                const links = card.querySelectorAll('a.' + kind + '[href]');
                const a = links[0];
                if (links.length !== 1 || !shown(a) || !a.textContent.trim())
                    throw Error('Missing or duplicate link ' + kind);
                if (!a.href.startsWith(base)) throw Error('Wrong local folder for ' + a.href);
                return a.href.slice(base.length);
            });
            return [card.dataset.class, card.dataset.branch, targets];
        });
    }""", tools.name)
    verify_cards(actual, plans[hero, mode], (hero, MODES[mode]))


def fit(page, label):
    # The portrait is intentionally a crop of a larger still. Measure its
    # container, the movie, and the actual interaction targets instead.
    issues = page.evaluate("""() => {
        const width = document.documentElement.clientWidth, bad = [];
        if (Math.max(document.body.scrollWidth, document.documentElement.scrollWidth) > width+1)
            bad.push('page overflow');
        const items = document.querySelectorAll('.operator, .portrait, #crew button, #pilotFilm, ' +
            '#pilotPlay, #pilotJump, #pilotMode, #pilotBuilds, .pilotBuild, .pilotBuild a, .pilotBuild kbd');
        for (const item of items) {
            if (!item.getClientRects().length) continue;
            const r = item.getBoundingClientRect();
            if (r.left < -1 || r.right > width+1 || !r.width || !r.height ||
                (!item.matches('.portrait') && item.clientWidth && item.scrollWidth > item.clientWidth+2))
                bad.push([item.id || item.className, item.innerText?.slice(0, 30), r.left, r.right]);
        }
        return bad;
    }""")
    assert not issues, (label, page.viewport_size, issues[:6])


def decoded(video):
    """Read the visible movie without granting file pages extra cross-origin access."""
    # A successfully loaded MP4 header is not a decoded frame. Check both
    # compositor progress and a central crop, clear of native video controls.
    state = video.evaluate("""v => [v.videoWidth, v.videoHeight, v.duration, v.muted,
        v.controls, v.paused, v.error?.message, v.getVideoPlaybackQuality().totalVideoFrames]""")
    width, height, duration, muted, controls, paused, error, frames = state
    assert (width, height) == (960, 540) and abs(duration - 84/18) < .08, state
    assert muted and controls and not paused and not error and frames > 1, state
    with Image.open(BytesIO(video.screenshot(animations='disabled'))) as image:
        w, h = image.size
        crop = image.crop((w//5, h//3, 4*w//5, 2*h//3)).convert('RGB').resize((48, 24))
        assert len(crop.getcolors(48*24)) > 32, ('blank movie frame', state)


def closed(page):
    # Chromium can retain the previous currentSrc string after load() has
    # discarded the resource. Require both empty network and decoder states.
    page.wait_for_function("""() => {
        const v = document.querySelector('video#pilotFilm');
        return v && v.hidden && v.paused && !v.hasAttribute('src') && !v.querySelector('source[src]')
            && !v.srcObject && v.readyState === v.HAVE_NOTHING && v.networkState === v.NETWORK_EMPTY
            && v.currentTime === 0 && !v.error;
    }""")
    assert page.locator('#pilotPlay').get_attribute('aria-expanded') == 'false'
    assert page.locator('#pilotFilm').is_hidden() and page.locator('#pilotError').is_hidden()


def selected(page, pilots, hero, mode=None):
    route = '#roster/' + pilots[hero] + ('' if mode is None else '/' + MODES[mode])
    page.wait_for_function("""([route, hero, name, mode]) => {
        const pic = document.querySelector('#portrait'), all = document.querySelectorAll('#crew button');
        return location.hash === route && document.querySelector('#name').textContent.toLowerCase() === name
            && all[hero].getAttribute('aria-pressed') === 'true'
            && document.querySelectorAll('#crew button[aria-pressed=true]').length === 1
            && (mode === null || document.querySelector('#pilotMode').value === String(mode))
            && pic.complete && pic.naturalWidth > 0 && !pic.hidden;
    }""", arg=[route, hero, pilots[hero], mode])
    assert page.locator('#portrait').is_visible()
    closed(page)


def open_movie(page, clip, method):
    trigger, video = page.locator('#pilotPlay'), page.locator('video#pilotFilm')
    if method == 'key':
        trigger.press('Enter')
    elif method == 'touch':
        trigger.tap()
    else:
        trigger.click()
    video.wait_for(state='visible')
    assert page.locator('#portrait').is_hidden() and trigger.get_attribute('aria-expanded') == 'true'
    assert video.evaluate('v => v.getAttribute("src")') == clip.parent.parent.name + '/CrewMedia/' + clip.name
    video.scroll_into_view_if_needed()
    page.wait_for_function("""() => {
        const v = document.querySelector('#pilotFilm'), quality = v.getVideoPlaybackQuality();
        return !v.error && v.readyState >= 2 && !v.seeking && !v.paused && v.currentTime > .12
            && quality.totalVideoFrames - quality.droppedVideoFrames >= 2;
    }""")
    assert unquote(video.evaluate('v => v.currentSrc')) == unquote(clip.as_uri()), clip
    decoded(video)


def check(page, file, tools, clips, pilots, heroes, plans, errors):
    # Unlike a simulator, this page never needs to poll a connected controller.
    page.add_init_script("""window.padReads = 0; window.audible = 0;
        Object.defineProperty(navigator,'getGamepads',{value(){padReads++;return []}});
        for (const event of ['play', 'playing', 'volumechange'])
            document.addEventListener(event, e => {
                if (e.target.id === 'pilotFilm' && !e.target.paused && !e.target.muted) audible++;
            }, true);
    """)
    allowed = None
    def observe(request):
        address = request.url
        if address.startswith(('data:', 'blob:')):
            return
        url = urlsplit(address)
        if url.scheme != 'file' or url.netloc or not unquote(address).startswith(unquote(file.parent.as_uri()) + '/'):
            errors.append('External request ' + address[:180])
        elif request.resource_type == 'media' or url.path.lower().endswith('.mp4'):
            if unquote(address) != allowed:
                errors.append('Unrequested movie ' + address[:180])
    page.context.on('request', observe)
    page.on('pageerror', lambda e: errors.append(str(e)[:300]))
    page.context.on('console', lambda m: errors.append(m.text[:300]) if m.type == 'error' else None)
    page.on('websocket', lambda ws: errors.append('Socket ' + ws.url[:180]))
    page.goto(file.as_uri() + '#roster/vega', wait_until='load', timeout=120000)
    buttons = page.locator('#crew button')
    assert not errors, errors
    assert buttons.count() == len(pilots) and [t.lower() for t in buttons.all_inner_texts()] == pilots
    assert page.locator('video#pilotFilm').count() == page.locator('#pilotPlay').count() == 1
    selected(page, pilots, 0)
    assert not page.locator('#pilotFilm').evaluate('v => v.currentSrc')
    fit(page, 'initial portrait')
    mode_box = page.locator('#pilotBuilds select#pilotMode')
    if plans:
        assert mode_box.is_visible(), 'No tested builds. Use --draft only for an unfinished handbook.'
        assert mode_box.locator('option').evaluate_all('all => all.map(o=>o.value)') == list('01234')
        cards(page, tools, plans, 0, int(mode_box.input_value()))

    def play(hero, method='click'):
        nonlocal allowed
        assert not errors, errors
        allowed = unquote(clips[hero].as_uri())
        open_movie(page, clips[hero], method)
        fit(page, ('playing', hero))
        assert not errors, errors

    def stopped():
        nonlocal allowed
        closed(page)
        allowed = None
        assert not errors, errors
        assert page.evaluate('() => padReads === 0 && audible === 0'), 'Controller poll or unmuted playback'

    # Stop an active clip by switching operators, then by leaving the page.
    play(0, 'key')
    buttons.first.press('ArrowLeft')
    selected(page, pilots, 59)
    stopped()
    buttons.last.press('ArrowRight')
    selected(page, pilots, 0)
    buttons.first.press('End')
    selected(page, pilots, 59)
    buttons.last.press('Home')
    selected(page, pilots, 0)
    play(0)
    page.locator('header .nav a[href="#manual"]').click()
    page.locator('[data-view="manual"]').wait_for(state='visible')
    stopped()
    page.go_back()
    selected(page, pilots, 0)

    count = 0
    for hero in heroes:
        try:
            buttons.nth(hero).click()
            selected(page, pilots, hero)
            play(hero)
            page.locator('#pilotPlay').press('Space')
            stopped()
            selected(page, pilots, hero)
            if plans:
                # Include the immediately visible pair after a hero switch.
                first = int(mode_box.input_value())
                cards(page, tools, plans, hero, first)
                for step in range(1, 6):
                    mode = (first + step) % 5
                    mode_box.select_option(str(mode))
                    selected(page, pilots, hero, mode)
                    cards(page, tools, plans, hero, mode)
                    count += len(plans[hero, mode])
                fit(page, ('builds', hero))
        except Exception as exc:
            raise AssertionError((pilots[hero], page.url, errors[:4], str(exc)[:700])) from exc
    assert count == (len(heroes) * 8 if plans else 0)

    # Exercise touch and the two input preferences on the actual hash router.
    for width, height, keyboard, hero in [(768, 1024, False, 0), (390, 844, True, 59), (320, 568, False, 48)]:
        page.set_viewport_size(dict(width=width, height=height))
        page.evaluate("location.hash = 'controls'")
        preference = page.locator('#kb' if keyboard else '#pad')
        preference.tap()
        assert preference.get_attribute('aria-pressed') == 'true'
        page.locator('header .nav a[href="#roster"]').tap()
        page.locator('[data-view="roster"]').wait_for(state='visible')
        buttons.nth(hero).tap()
        selected(page, pilots, hero)
        play(hero, 'touch')
        page.locator('#pilotPlay').tap()
        stopped()
        selected(page, pilots, hero)
        fit(page, ('portrait', hero))
        if not plans:
            continue
        page.locator('#pilotJump').tap()
        assert mode_box.evaluate('el => el === document.activeElement')
        for mode in (4, 0, 1, 2, 3):
            # A pasted bookmark must restore both the operator and the journey.
            page.evaluate('hash => {location.hash = hash}', f'roster/{pilots[hero]}/{MODES[mode]}')
            selected(page, pilots, hero, mode)
            assert mode_box.input_value() == str(mode)
            cards(page, tools, plans, hero, mode)
            fit(page, (hero, mode))
        mode_box.press('ArrowDown')
        selected(page, pilots, hero, 4)
        cards(page, tools, plans, hero, 4)
    stopped()
    return count


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('file', type=Path, help='path to Start Here.html')
    parser.add_argument('--draft', action='store_true', help='skip the tested-build panel and destination catalogues')
    parser.add_argument('--quick', action='store_true', help='exercise five representative operators in the browser')
    args = parser.parse_args()
    file = args.file.resolve(strict=True)
    tools = file.parent / ('Handbook' if (file.parent / 'Handbook').is_dir() else 'Previews')
    pilots = names()
    heroes = SAMPLE if args.quick else range(len(pilots))
    clips = operator_files(tools / 'CrewMedia')
    assert len(clips) == len(pilots)
    plans = None if args.draft else reference(*catalogues(tools))
    browsers = [Path(os.environ.get('PROGRAMFILES', '')) / 'Google/Chrome/Application/chrome.exe',
                Path(os.environ.get('ProgramFiles(x86)', '')) / 'Microsoft/Edge/Application/msedge.exe']
    exe = next((p for p in browsers if p.is_file()), None)
    errors = []
    with sync_playwright() as engine:
        browser = engine.chromium.launch(headless=True, args=['--disable-gpu', '--no-first-run',
            '--disable-accelerated-video-decode', '--disable-background-networking', '--mute-audio'],
            **({'executable_path': str(exe)} if exe else {}))
        try:
            page = browser.new_page(viewport=dict(width=1440, height=970), device_scale_factor=1,
                                    offline=True, has_touch=True, service_workers='block', reduced_motion='reduce')
            page.set_default_timeout(10000)
            count = check(page, file, tools, clips, pilots, heroes, plans, errors)
            page.close()
        finally:
            browser.close()
            assert not errors, errors[:8]
    summary = f'{count} tested builds and {count*3} links' if plans else 'draft, build panel skipped'
    print(f'PASS {tools.name} flight deck, {len(clips)} clip hashes, {len(heroes)} operators played, '
          f'{summary}, muted offline playback, cleanup, navigation and four viewport sizes.')


if __name__ == '__main__':
    main()
