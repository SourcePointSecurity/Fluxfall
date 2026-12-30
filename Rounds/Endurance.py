"""Audit a completed editor-only Expedition controller run and print a portable report.

The pilot uses a transient journey. Every movement, shot and upgrade goes
through the input path. Frame intervals are wall-clock samples inside combat
with fixed simulation steps. Offscreen capture, cache and host load affect
them. They cannot establish player frame rates or hardware reliability.
"""
import argparse
import hashlib
import json
import math
import re
from pathlib import Path
from statistics import median
from Editions import WEAPONS


def require(ok, detail):
    if not ok:
        raise ValueError(detail)


def fields(text):
    row = {}
    for name, value in re.findall(r'([a-z][a-z0-9_]*)=(.+?)(?= [a-z][a-z0-9_]*=|$)', text):
        require(name not in row and value.strip(), 'duplicate or empty key ' + name)
        if name == 'area':
            row[name] = value.strip()
        elif name == 'masks':
            row[name] = int(value, 16)
        elif '.' in value:
            row[name] = float(value)
            require(math.isfinite(row[name]), name)
        else:
            row[name] = int(value)
    return row


def report(data, expected=None, paired=False, inverted=False):
    require('Traverse complete FAIL' not in data, 'pilot failed')
    require('Log file closed' in data, 'run not closed')
    events = re.findall(r'LogTemp: Display: Traverse (start|timings|clear|rest|defeat|retained|paired|warden|complete PASS) ([^\r\n]+)', data)
    groups = {k: [] for k in ('start', 'timings', 'clear', 'rest', 'defeat', 'retained', 'paired', 'warden', 'complete PASS')}
    for name, line in events:
        groups[name].append(fields(line))
    require(len(groups['complete PASS']) == 1 and events[-1][0] == 'complete PASS', 'no unique final summary')
    last = groups['complete PASS'][0]
    n = last['districts']
    require(4 <= n <= 120 and n % 4 == 0 and (expected is None or n == expected), 'district count')
    route = list(range(1, n + 1))
    require([c['wave'] for c in groups['clear']] == route, 'districts out of order')
    require([c['wave'] for c in groups['timings']] == route + [0], 'missing combat samples')
    require([c['wave'] for c in groups['warden']] == route[3::4], 'missing Warden')
    require(last['keeps'] == last['warden'] == n // 4, 'missing chapter payments')
    require(last['saves'] == 0 and 0 < last['crests'] <= 90, 'profile isolation or crest error')
    require(len(groups['start']) == n + last['deaths'] and len(groups['defeat']) == last['deaths'], 'missing retry')
    require([e['deaths'] for e in groups['defeat']] == list(range(1, last['deaths']+1)), 'retry count')
    require(last['paired'] == len(groups['paired']) <= 1 and (not paired or last['paired'] == 1), 'missing pet assist')
    require(last['invert'] in (0, 1) and (not inverted or last['invert'] == 1), 'aim preference')
    pet = last.get('partner', 1)
    operator = last.get('operator', 1)
    rest = last.get('setback', 0)
    reverse = last.get('reverse', 0)
    require(1 <= pet <= 5 and 0 <= operator < 22 and reverse in (0,1), 'crew selection')
    require(0 <= rest <= n and (not rest or rest % 4 != 0), 'bad setback')
    require([v['wave'] for v in groups['rest']] == ([rest] if rest else []), 'missing neutral input')
    if last['paired']:
        pair = groups['paired'][0]
        require(1 <= pair['wave'] <= n and 1 <= pair['medals'] <= last['medals'] and
                pair['assists'] >= 1 and last['bond'] == 12, 'inactive pair')
    require([r['wave'] for r in groups['retained']]==[r['wave'] for r in groups['defeat']], 'no inventory recovery record')
    for kept in groups['retained']:
        require(kept['rolls']==WEAPONS and kept['books']==8 and 2 <= kept['weapons'] <= kept['rolls'] and
                kept['equipped']==0 and kept['alloy']>=0 and kept['sparks']>=0, 'incomplete inventory recovery')
    active, waiting, sector = False, False, 1
    for name, line in events[:-1]:
        if name == 'paired':
            continue
        row = fields(line)
        w = row['wave']
        if name == 'timings' and not w:
            require(not active and not waiting and sector == n+1, 'incomplete run')
            continue
        require(w == sector, 'event in wrong district')
        if name == 'retained':
            require(not active and not waiting, 'misplaced inventory recovery')
            continue
        if name == 'start':
            require(not active, 'second start without defeat')
            active = True
        else:
            require(active, 'no active encounter')
            if name == 'rest':
                require(row['kills'] > (groups['clear'][w-2]['kills'] if w>1 else 0), 'no earned kill before setback')
                waiting = True
            elif name == 'defeat':
                if waiting:
                    require(w == rest, 'wrong setback')
                    waiting = False
                active = False
            elif name == 'clear':
                require(not waiting, 'no defeat during setback')
                active = False
                sector += 1
    starts = {}
    for start in groups['start']:
        w = start['wave']
        if w in starts:
            prev = starts[w]
            require(prev['seed'] == start['seed'] and prev['area'] == start['area'] and
                    prev['stance'] == start['stance'] and prev['warden'] == start['warden'] and
                    start['attempt'] == prev['attempt']+1, 'changed retry ' + str(w))
        else:
            require(w == len(starts)+1 and start['attempt'] == 1, 'skipped start')
        require(start['loadout'] == pet and start['training'] > 0, 'missing partner or training')
        intended = 2 if (((w-1)//4 % 3 == 1) != bool(reverse)) else 1
        require(start['stance'] == intended, 'unexpected contract')
        starts[w] = start
    require(n == len(set(s['seed'] for s in starts.values())) == last['layouts'], 'repeated seed')
    require(len({s['area'] for s in starts.values()}) == last['regions'], 'area count')
    prev = dict(level=1, mk=1, guns=2, kills=0, pet=0)
    for c in groups['clear']:
        start = starts[c['wave']]
        require(c['area'] == start['area'] and c['boss'] == start['warden'], 'changed arena')
        require(all(c[k] >= prev[k] for k in ('level', 'mk', 'guns', 'pet')) and c['kills'] > prev['kills'], 'progress lost')
        require(c['elapsed'] > 0 and c['memory_mb'] > 0 and c['slots'] > 0, 'incomplete district telemetry')
        prev = c
    for a, b in [('guns','weapons'),('level','level'),('mk','mk'),('kills','kills')]:
        require(prev[a] == last[b], 'summary drift ' + b)
    for t in groups['timings']:
        require(t['frames'] >= 1 and 0 <= t['over100'] <= t['over50'] <= t['frames'] and
                0 < t['p50'] <= t['p95'] <= t['p99'] <= t['peak'], 'timing sample error')
    for w in groups['warden']:
        require(0 < w['duel'] <= w['duration'] and w['hp'] > 0 and
                0 <= w['cracks'] <= w['broken']+w['dodged'] <= w['calls'] <= 2 and
                0 <= w['stamps'] <= w['calls'], 'duel counts')
    all_frames = groups['timings'][-1]
    require(sum(t['frames'] for t in groups['timings'][:-1]) == all_frames['frames'], 'timing coverage')
    require(last['buttons'] >= 30 and last['axes'] >= 600 and last['shots'] >= n*12 and
            last['spells'] >= n and last['peak'] >= 4 and last['species'] >= 1, 'insufficient combat coverage')
    for key in ('over50', 'over100'):
        require(sum(t[key] for t in groups['timings'][:-1]) == all_frames[key], 'stall count mismatch')
    require(max(t['peak'] for t in groups['timings'][:-1]) == all_frames['peak'], 'timing peak mismatch')
    require(0 < last['hunts'] <= n and 0 <= last['forms'] <= last['hunts'] and
            last['travel'] > 2000 and last['skills'] == starts[n]['training'], 'incomplete run summary')
    clashes=[current['wave'] for prior,current in zip(groups['clear'],groups['clear'][1:])
             if prior['boss']==current['boss']]
    return dict(summary=last, combatIntervalsMs=all_frames, assaults=groups['warden'], adjacentRepeats=clashes,
                perDistrictIntervalsMs=groups['timings'][:-1], neutralInputs=groups['rest'], retained=groups['retained'],
                medianWardenSeconds=median(r['duel'] for r in groups['warden']),
                sectors=groups['clear'], starts=groups['start'], paired=groups['paired'],
                failuresRecovered=groups['defeat'],
                notes='Layout count measures different seeds. Fixed-step offscreen editor with simulated gamepad. No player FPS or physical controller claim.')


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('log', type=Path)
    p.add_argument('--count', type=int)
    p.add_argument('--paired', action='store_true')
    p.add_argument('--invert', action='store_true')
    p.add_argument('--out', type=Path)
    args = p.parse_args()
    b = args.log.read_bytes()
    detail = report(b.decode('utf-16' if b.startswith(b'\xff\xfe') else 'utf-8-sig', errors='replace'),
                    args.count, args.paired, args.invert)
    detail['logSha256'] = hashlib.sha256(b).hexdigest()
    if args.out:
        require(args.out.suffix == '.json' and args.out.resolve() != args.log.resolve(), 'choose a new JSON target')
        args.out.write_text(json.dumps(detail, indent=2, sort_keys=True)+'\n', encoding='utf-8')
    print('PASS Expedition',detail['summary'])
    print('Warden median seconds',detail['medianWardenSeconds'],'Combat wall-clock intervals in ms',detail['combatIntervalsMs'])
