"""Audit the public coastal planners against FieldTrials.verify(...)[0].

Only read the release JSON, the generated pages and their source rules. Never
call the native probes. The normal planner builds verify the full gameplay
exports. This final check pins the pages to the specific two measured cohorts.
"""
import hashlib
import json
from pathlib import Path
import re

import LifelineBriefing as briefing
import LifelineVoyage as voyage
import ShoreChart as chart


def _need(ok, reason):
    if not ok:
        raise ValueError('Coastal pages - ' + reason)


def _sha(raw):
    return hashlib.sha256(raw).hexdigest()


def _embedded(page, prefix, suffix=';'):
    _need(page.count(prefix) == 1, 'missing or repeated ' + prefix)
    value, end, _ = page.partition(prefix)[2].partition(suffix + '\n')
    _need(end, 'incomplete ' + prefix)
    return json.loads(value)


def _rules(rows, bank, seed):
    """Check both circuits, including the alternative job clock and payout."""
    _need(len(rows) == 240, 'expected 240 Lifeline plans')
    names = briefing.labels()
    hud = (briefing.SOURCE / 'LifelineHUD.cpp').read_text('utf-8-sig')
    prizes = re.findall(r'TEXT\("([^"]+)"\)', hud.split('Prizes[]={', 1)[1].split('};', 1)[0])
    _need(bank == dict(cap=1000000000, thresholds=[6, 16, 35, 62, 100], prizes=prizes)
          and len(prizes) == 5, 'squad progression differs')

    source = (briefing.SOURCE / 'LifelineCampaign.h').read_text('utf-8-sig')
    sectors = re.findall(r'\{\{([\d, ]+)\},\s*\{([\d, ]+)\},\s*(\d+)\}', source)
    ids = re.findall(r'\d+', source.split('GuestsById[]={', 1)[1].split('};', 1)[0])
    guests = dict(zip(ids, names['Roster']))
    _need(len(sectors) == 12 and len(guests) == 20, 'review Lifeline roster')
    for wave, row in enumerate(rows, 1):
        plan = voyage.route(seed, wave)
        front, slot = divmod((wave - 1) % 120, 10)
        rule = plan['rule']
        base, visitors, boss = sectors[front]
        regular = [names['Names'][int(k)] for k in base.split(',')]
        crew = [guests[k.strip()] for k in visitors.split(',')]
        pressure = briefing.depth_pressure(wave)
        stops = briefing.depth_stops(wave)
        risk = briefing.depth_risk(wave) + pressure // 2
        time = 245 - 10 * pressure + 14 * (slot == 9) + 55 + 96 * stops
        tier = sum(wave >= w for w in (3, 6, 10, 25, 60))
        rank = min(12, (wave - 1) // 10)
        expected = dict(
            wave=wave, stage=1+(wave-1)%120, front=front, rule=rule,
            coast=int(plan['coast'] != 'inland'), stops=stops, seconds=23, time=time, linked=time+18,
            ticks=28+3*pressure+2*(slot == 9), radio=(27 if rank >= 2 else 32)+9*(rule == 5),
            upgrades=rank, guards=int(wave >= 5)+int(wave >= 10), tier=tier,
            warn=(183, 183, 183, 168, 168, 154)[tier], pressure=pressure,
            jobs=2, warden=2, risk=risk, prism=3, crew=1, maximum=8+stops+risk,
            paired=int(wave >= 11), kit=1075 if wave <= 60 else 1575, trail=450, reach=1200, bleed=6,
            regular=regular, visitors=[crew[(slot+j)%4] for j in range(4)],
            boss=names['Names'][int(boss)].title() if slot == 9 else '',
            tip=names['Tactics'][rule], condition=names['Words'][rule],
            chapter=names['FrontNames'][front], reward=names['Ledger'][front])
        _need(row == expected and all(type(row[k]) is type(v) for k, v in expected.items()),
              f'changed rules for Lifeline stage {wave}')


def _lifeline(raw, report, checksum):
    page = raw.decode('utf-8')
    rows = _embedded(page, 'const rows=')
    bank = _embedded(page, 'const bank=')
    _rules(rows, bank, report['pilot']['seed'])
    practice = briefing.practice_log(rows, required=True, checksum=checksum)
    _need(list(practice['logs']) == list(range(1, 241)), 'incomplete Lifeline observations')
    # Render the verified rows again. This also detects swapped stage IDs,
    # unreported losses, stale controls, duplicate fields and changed precision.
    _need(raw == briefing.render(rows, bank, practice), 'rebuild LifelineBriefing.html')
    return len(practice['logs'])


def _outlands(raw, report):
    atlas = _embedded(raw.decode('utf-8'), '<script id="atlas" type="application/json">', '</script>')
    _need(all(atlas[k] == value for k, value in chart.labels().items()), 'Outlands labels differ')
    _need((atlas['width'], atlas['shore'], atlas['count'], atlas['home']) == (5, 25, 50, 12)
          and len(atlas['ports']) == 50 and len(atlas['paths']) == 2500, 'incomplete Outlands chart')
    stops = atlas['freight'][4]['stops']
    _need(atlas['ports'][12]['line'] == 4 and stops == [12, 17, 22, 27, 32] and
          [atlas['paths'][50*x+y] for x, y in zip(stops, stops[1:])] == ['2', '2', '6', '2'],
          'wrong Aurora Post route or ferry')
    # The native transfer table is not carried in the handbook. Recover the
    # departure docks from the encoded legs and verify the route geometry,
    # tide crossings and tie breaks with the planner's Python checks.
    transfers = []
    for i, route in enumerate(atlas['paths']):
        at, dock = i // 50, -1
        _need(re.fullmatch('[012346]{0,13}', route), 'invalid Outlands directions')
        for code in route:
            if code in '46':
                dock = at
            at = atlas['ports'][at]['neighbors'][int(code) % 4]
            _need(0 <= at < 50, 'Outlands route leaves the chart')
        _need(at == i % 50, 'Outlands route ends at the wrong port')
        transfers.append(dock)
    chart.verify(atlas, transfers)
    walk = chart.cohort_range(atlas, report)
    _need(atlas.get('auroraWalk') == walk, 'missing or incorrect Aurora Post observations')
    # An explicit atlas keeps render() on its pure Python path. It independently
    # replaces auroraWalk with the range measured from the 60 public receipts.
    _need(raw == chart.render(atlas, report=chart.TRIPS), 'rebuild ShoreChart.html')
    return walk


def check_pages(previews, coastal_routes):
    """Return path-free evidence for the two generated HTML files or raise."""
    previews = Path(previews)
    try:
        published = (briefing.PRACTICE, chart.TRIPS)
        hashes = (coastal_routes['lifelineSha256'], coastal_routes['auroraSha256'])
        inputs = [path.read_bytes() for path in published]
        _need(tuple(map(_sha, inputs)) == hashes, 'JSON differs from the verified route evidence')
        rescues, trips = map(json.loads, inputs)
        _need(rescues['build']['moduleSha256'] == trips['editorSha256'], 'mixed editor builds')
        for key, value in (('lifeline', rescues['circuits']), ('aurora', trips['totals']),
                           ('missedLifts', rescues['lostStages']), ('priorErrors', rescues['priorLaunchErrors'])):
            if key in coastal_routes:
                _need(coastal_routes[key] == value, 'inconsistent route summary for ' + key)
        lifeline = (previews / 'LifelineBriefing.html').read_bytes()
        shore = (previews / 'ShoreChart.html').read_bytes()
        stages = _lifeline(lifeline, rescues, hashes[0])
        walk = _outlands(shore, trips)
        _need(tuple(_sha(p.read_bytes()) for p in published) == hashes, 'JSON changed during review')
        return dict(lifelineStages=stages, auroraWalk=walk,
                    lifelinePageSha256=_sha(lifeline), shoreChartPageSha256=_sha(shore))
    except (OSError, KeyError, TypeError, IndexError, AssertionError, AttributeError, OverflowError) as exc:
        raise ValueError('Coastal pages - missing or malformed page, receipt or source rule') from exc
