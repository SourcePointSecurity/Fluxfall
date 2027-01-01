"""Headless Lifeline practice and evidence review for the Fluxfall development tree.

The default dry run prints the schedule only. Run these from the project directory.

  python -B Rounds/LifelineVoyage.py --run --out Saved/Release14/VoyageA --all-veteran --workers 2 --only 1,5,45,120-121,240
  python -B Rounds/LifelineVoyage.py --check --out Saved/Release14/VoyageA --only 1,5,45,120-121,240
  python -B Rounds/LifelineVoyage.py --resume --out Saved/Release14/VoyageA --workers 2
  python -B Rounds/LifelineVoyage.py --export --out Saved/Release14/VoyageA
  python -B Rounds/LifelineVoyage.py --check --guide --out Saved/Release14/VoyageA
  python -B Rounds/LifelineVoyage.py --run --lean --out Saved/Release14/VoyageLean --only 121,125,180,239-240
  python -B Rounds/LifelineVoyage.py --check --out Saved/Release14/VoyageA --compare Saved/Release14/VoyageLean --only 121,125,180,239-240

Without --all-veteran the plan covers 120 original stages and 18 veteran
samples. A second --run with --lean in a fresh directory compares starter
progression at the same seed. Never pool the comparison with the main set.
The original plan is fixed on creation. --only restricts this invocation.
Use --resume with no subset to finish every missing row. Each command that
can launch a game must be explicit. --check and --export never start Unreal.

Every launch uses a new transient profile and a fresh process. The learner
gets normal movement, fire and stick limits, visible target reaction delays,
basic healing and simple radio orders. The pilot knows objective positions
and uses navigation data. Earlier missions are modelled by the trial's
starter career, not played into the next save. These are automated practice
durations, not human clear times, human win odds or a continuous campaign.
A verified wipe, fall or timeout is a result. It is never retried. Errors
are separate and block publication. An explicit --resume --retry-errors can
replace a failed launch only if no mission outcome was logged. Prior attempts
remain in the audit. Logs and runtime data stay in Saved/Release14. Only an
explicit --export publishes the portable, path-free Rounds/LifelineVoyage.json.
"""
from __future__ import annotations

import argparse
from bisect import bisect_left
from collections import Counter
from concurrent.futures import ThreadPoolExecutor, wait, FIRST_COMPLETED
from contextlib import contextmanager
from datetime import datetime, timezone
from functools import lru_cache
import hashlib
import json
import os
from pathlib import Path
import re
import statistics
import struct
import subprocess
import sys
import time
import uuid

sys.dont_write_bytecode = True
import LifelineCheck as depth


ROOT, SRC = depth.ROOT, depth.SOURCE
SAVED = ROOT / 'Saved' / 'Release14'
EDITOR = Path.home() / 'Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
PROJECT = ROOT / 'Flux.uproject'
DLL = ROOT / 'Binaries/Win64/UnrealEditor-Flux.dll'
MODULES = DLL.with_name('UnrealEditor.modules')
GUIDE = Path(__file__).with_suffix('.json')
FPS = 30
TIMEOUT = 660
DEFAULT_SEED = 757
VETERANS = (121, 125, 130, 137, 148, 150, 156, 164, 171, 180, 188, 193, 207, 214, 222, 230, 239, 240)
RESULTS = ('lift', 'wipe', 'timeout', 'fall')
MISSION = ('deployed', 'begin', 'split', 'control', 'lesson', 'retention', 'deck',
           'posture', 'approach', 'circuit', 'pressure', 'complete PASS')
ERROR = re.compile(
    r':\s*(?:error|fatal):|fatal error|ensure condition failed|assertion failed|out of memory allocating|'
    r'Unhandled Exception|EXCEPTION_ACCESS_VIOLATION|Result=\{Fail|failed to compile material|shaderMap is null|'
    r"doesn.t have a valid ShaderMap|mesh .* : 0 sections|LifelineDepth complete FAIL|GPU crashed|"
    r'Critical error|Abnormal shutdown|Engine exit requested \(reason: Fatal', re.I)
STAMP = r'\[(\d{4}\.\d\d\.\d\d-\d\d\.\d\d\.\d\d:\d{3})\]\[ *(\d{1,3})\]'
# The engine formats [GFrameCounter] when it drains log records. In a
# fixed-step replay a background logging thread can lag several ticks.
# Keep the prefix on the producer's clock for independent split checks.
LAUNCH = ('-game', '-Multiprocess', '-NoGamepad', '-DisablePlugins=XInputDevice', '-NoLogThread',
          '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False',
          '-NoSound', '-NoLiveCoding', '-unattended', '-NoSplash', '-NoP4', '-RenderOffscreen',
          '-UseFixedTimeStep', '-FPS=30')
JOBS = ('Beacon', 'Courier', 'Hunt', 'Listen')
COASTS = ('inland', 'beach', 'ocean', 'channels')
ROLES = ('medic', 'breacher', 'scout')


def need(ok, reason):
    if not ok:
        raise ValueError(reason)


def document(value):
    return (json.dumps(value, indent=2, ensure_ascii=True, allow_nan=False) + '\n').encode('utf-8')


def digest(data):
    return hashlib.sha256(data).hexdigest()


def file_hash(path):
    with path.open('rb') as f:
        h = hashlib.sha256()
        for block in iter(lambda: f.read(1 << 20), b''):
            h.update(block)
        return h.hexdigest()


def levels(all_veteran=False):
    return tuple(range(1, 241)) if all_veteran else (*range(1, 121), *VETERANS)


def selection(only, plan):
    if only is None:
        return tuple(plan)
    selected = []
    for part in only.split(','):
        m = re.fullmatch(r'([1-9]\d{0,2})(?:-([1-9]\d{0,2}))?', part)
        need(m, 'Use positive stage numbers or inclusive ranges, for example 1,3,10-12')
        a, b = int(m[1]), int(m[2] or m[1])
        need(a <= b, 'Reversed stage range')
        selected.extend(range(a, b + 1))
    need(len(selected) == len(set(selected)), 'Repeated stage')
    need(set(selected) <= set(plan), 'Stage outside plan. For all stages 1-240 choose --all-veteran on creation')
    return tuple(sorted(selected))


def mix(x):
    x &= 0xffffffff
    x = ((x ^ (x >> 16)) * 0x7feb352d) & 0xffffffff
    x = ((x ^ (x >> 15)) * 0x846ca68b) & 0xffffffff
    return x ^ (x >> 16)


@lru_cache(maxsize=1)
def districts():
    arena = (SRC / 'Arena.cpp').read_text('utf-8-sig').rsplit('static FString WayfindingTitle(int32 Plan)', 1)[1]
    names = re.findall(r'TEXT\("([^"]+)"\)', arena.split('static_assert(UE_ARRAY_COUNT(Names)')[0])
    for title in ('Rainfront', 'Breakshore'):
        atlas = (SRC / (title + 'Plans.h')).read_text('utf-8-sig')
        names.extend(re.findall(r'^\s*\{"([^"]+)",\{', atlas, re.M))
    need(len(names) == len(set(names)) == 450, 'Review district catalogue')
    return tuple(names)


@lru_cache(maxsize=8)
def draw(spine):
    """Reproduce the order of exposed coast cards without rerolling the inland deck."""
    key = mix(spine + 0x5a3546d3)
    stride = (1, 3, 7, 9)
    cards = [[], []]
    for i in range(450):
        group, lane = divmod(i, 9)
        cut = mix(key + 0x8b39fc6d * (group + 1))
        a, b = (3 if not group else 1 + cut % 3), 5 + ((cut >> 6) % 3)
        area, coast = -1, 0
        if lane in (a, b):
            rank = 2 * group + (lane == b)
            zone = (key % 10 + (rank % 10) * stride[(key >> 8) & 3]) % 10
            roll = mix(key + 0x216b2e0b * (zone + 1))
            path = (roll % 10 + rank // 10 * stride[(roll >> 12) & 3]) % 10
            area = 350 + zone + 10 * path
            coast = {0: 1, 4: 2, 8: 3}.get(zone, 0)
        cards[int(bool(coast))].append((i + 1, area, coast))
    need([len(c) for c in cards] == [420, 30], 'Unexpected coastal deck')
    return cards


def route(seed, wave):
    need(1 <= wave <= 240 and 1 <= seed <= 2_000_000_000, 'Invalid seed or stage')
    tour, index = divmod(wave - 1, 120)
    front, slot = divmod(index, 10)
    spine = (seed + tour * 0x8d12a02b) & 0xffffffff
    shore = slot in (2, 7) or (front % 2 == 1 and slot == 5)
    before = front * 2 + front // 2 + (slot > 2) + (front % 2 == 1 and slot > 5) + (slot > 7)
    selector, area, coast = draw(spine)[shore][before if shore else index - before]
    layout = (spine + selector * 7919) & 0xffffffff
    stage_seed = mix(layout ^ mix(wave + 0xff736))
    first = stage_seed % 4
    second = (first + 1 + stage_seed // 4 % 3) % 4
    host = (5, 6, 11, 12, 13, 14, 21, 22, 23, 24, 25, 26, 30, 31, 32)
    finals = (5, 6, 11, 12, 13, 14, 21, 23, 25, 30, 31, 32)
    boss = finals[front] if slot == 9 else host[mix(stage_seed + 91) % (4 if wave == 1 else 8 if wave < 4 else 15)]
    return dict(stageSeed=stage_seed, area=area, coast=COASTS[coast], jobs=f'{first},{second}',
                boss=boss, chapter=front + 1, rule=9 if slot == 9 else (slot + front * 5) % 9)


def argument_list(stage, seed, lean, log, profile):
    return [str(EDITOR), str(PROJECT), *LAUNCH, '-abslog=' + str(log), '-UserDir=' + profile.as_posix() + '/',
            '-FluxTest', '-FluxTrial', '-FluxLifeline', f'-FluxLifelineDepth={stage}',
            f'-FluxLifelineDepthSeed={seed}', *(['-FluxLifelineLean'] if lean else []),
            '-FluxLifelineLearner', '-FluxLifelineRescuePilot', '-NullRHI']


@lru_cache(maxsize=1)
def receipt_shapes():
    # Use the live C++ printf layout for signed sentinels, names, vectors,
    # decimal precision and exact field order. Unknown records fail closed.
    src = (SRC / 'LifelineDepth.inl').read_text('utf-8-sig')
    shapes = {}
    for name in MISSION:
        matches = re.findall(r'TEXT\("LifelineDepth ' + name + r' ([^"]+)"\)', src)
        need(len(matches) == 1, f'Expected one {name} schema')
        shapes[name] = [pair.split('=', 1) for pair in matches[0].split()]
    return shapes


def scalar(value, fmt):
    if fmt == '0':
        need(value == '0', 'Nonzero profile writes')
        return 0
    if fmt in ('%u', '%d'):
        need(re.fullmatch(r'-?(0|[1-9]\d{0,9})', value), 'Malformed integer')
        result = int(value)
        need((0 <= result <= 0xffffffff) if fmt == '%u' else -2**31 <= result < 2**31, 'Integer overflow')
        return result
    if fmt == '%s':
        need(value and value == value.strip() and '=' not in value, 'Malformed name')
        return value
    need(re.fullmatch(r'%\.[0-3]f', fmt), 'Unexpected field type')
    places = int(fmt[2])
    need(re.fullmatch(r'-?\d{1,12}' + ((r'\.\d{%d}' % places) if places else ''), value),
         'Malformed fixed precision number')
    return float(value)


def parse_receipt(name, text):
    fields = receipt_shapes()[name]
    items = text.split(' ', len(fields) - 1)
    need(len(items) == len(fields), f'Wrong {name} field count')
    row = {}
    for (key, fmt), item in zip(fields, items):
        label, _, val = item.partition('=')
        need(key == label and key not in row, f'Missing or duplicate {name}.{key}')
        if ',' in fmt:
            values, formats = val.split(','), fmt.split(',')
            need(len(values) == len(formats), f'Wrong {name}.{key} tuple length')
            row[key] = tuple(map(scalar, values, formats))
        else:
            row[key] = scalar(val, fmt)
    return row


_FLOAT = struct.Struct('<f')


def as_float(value):
    return _FLOAT.unpack(_FLOAT.pack(value))[0]


@lru_cache(maxsize=1)
def playback_clock():
    # UE's absolute float clock includes the initial deployment tick.
    dt = as_float(1 / FPS)
    times = [dt]
    for _ in range(FPS * 1176):
        times.append(as_float(times[-1] + dt))
    return times


@lru_cache(maxsize=1)
def clock_table():
    times = playback_clock()
    return [as_float(t - times[0]) for t in times]


def next_split(k):
    times = playback_clock()
    return bisect_left(times, as_float(times[k] + 20.))


def check_splits(splits, stamps, frames):
    # Reconstruct the exact tick from the in-game float clock. Two decimal
    # places at 30 Hz unambiguously identify it even over many UE wraps.
    table = clock_table()
    need(splits and len(splits) == len(stamps), 'Missing split timestamp')
    previous, last = 0, None
    for split, (_, frame) in zip(splits, stamps):
        k = bisect_left(table, split['t'] - .0051)
        need(0 < k - previous <= 603 and k <= frames and k < len(table)
             and abs(table[k] - split['t']) <= .0051, 'Missing split or wrong split timestamp')
        state = (split['phase'], split['stop'], split['committed'])
        due = next_split(previous) if previous else 1
        periodic = last == state
        need(k <= due and (not periodic or k == due), 'Split violates the game clock')
        # UE formats the wrapped frame prefix when draining the log. A
        # one-tick delay is admissible solely for a periodic sample whose
        # exact due tick was independently verified from the previous one.
        lag = (frame - k - 1) % 1000
        need(lag == 0 or (periodic and lag == 1), 'Wrong split frame')
        previous, last = k, state
    need(frames < next_split(previous), 'Missing final split')


def seconds(stamp):
    return datetime.strptime(stamp, '%Y.%m.%d-%H.%M.%S:%f').replace(tzinfo=timezone.utc).timestamp()


def decode(raw):
    return raw.decode('utf-16' if raw.startswith((b'\xff\xfe', b'\xfe\xff')) else 'utf-8-sig').replace('\r\n', '\n')


def inspect_engine(body, argv, build_id):
    hit = ERROR.search(body)
    if hit:
        raise ValueError('Unreal error ' + body[hit.start():hit.end() + 96].splitlines()[0])
    need(body.startswith('Log file open, ') and body.count('Log file open, ') == 1 and
         body.count('Log file closed, ') == 1 and
         re.search(STAMP + r'Log file closed, [^\n]+\n?\Z', body), 'Incomplete or concatenated editor log')
    need(re.findall(r'^LogInit: Display: Running engine for game: (.*)$', body, re.M) == ['Flux'] and
         re.findall(r'^LogInit: Engine Version: 5\.9\.\d+-(\d+)\+.*$', body, re.M) == [build_id],
         'Wrong project or engine version')
    # UE writes the full invocation to CSV metadata before parsing the
    # project. It then removes the project and moves -game to the end.
    raw = re.findall(r'^LogCsvProfiler: Display: Metadata set : commandline="" (.*)""$', body, re.M)
    parsed = re.findall(r'^LogInit: Command Line: (.*)$', body, re.M)
    need(raw == [' '.join(argv[1:])], 'Wrong project, isolated paths or raw launch flags')
    need(parsed == [' '.join([*argv[3:], '-game'])], 'Wrong effective editor flags')
    module = re.findall(r"LogModuleManager: InternalLoadLibrary: 'Flux' \('([^']+)'\)", body)
    need(module == [DLL.as_posix()], 'Expected the project Flux editor module')
    clauses = ['LogCsvProfiler: Display: Metadata set : commandline=', 'LogInit: Command Line: ',
               "LogModuleManager: InternalLoadLibrary: 'Flux'", "LogLoad: Game class is 'FluxMode'",
               'LifelineDepth deployed ', 'LifelineDepth complete PASS ', 'LogCore: Engine exit requested',
               'LogExit: Exiting.', 'Log file closed, ']
    places = [body.find(c) for c in clauses]
    need(min(places) >= 0 and places == sorted(places), 'Invalid map launch, game or shutdown order')


def trace(body, wave):
    messages, keys, events = {}, [], []
    for m in re.finditer('^' + STAMP + r'LogTemp: Display: LifelineDepth (.+)$', body, re.M):
        name = next((key for key in MISSION if m[3].startswith(key + ' ')), None)
        need(name, 'Unknown trial message')
        entry = parse_receipt(name, m[3][len(name) + 1:])
        need(entry['wave'] == wave, f'{name} reported a different stage')
        events.append((seconds(m[1]), int(m[2])))
        if name == 'split':
            messages.setdefault(name, []).append(entry)
        else:
            need(name not in messages, f'Duplicate {name}')
            messages[name] = entry
        keys.append(name)
    n = keys.count('split')
    need(n and len(keys) == body.count('LifelineDepth ') and
         tuple(keys) == (*MISSION[:2], *(['split'] * n), *MISSION[3:]), 'Missing, duplicated or out-of-order game records')
    need(events[0][1] == events[1][1] == 1 and events[-1][0] > events[0][0] and
         events[-1][0] - events[0][0] < 541 and
         all(a[0] <= b[0] for a, b in zip(events, events[1:])), 'Inconsistent frame timestamps')
    frames = messages['control']['frames']
    table = clock_table()
    elapsed = messages['complete PASS']['elapsed']
    need(0 < frames < len(table) - 1 and abs(elapsed - table[frames + 1]) <= .0051 and
         all(frame == (frames + 2) % 1000 for _, frame in events[2 + n:]), 'Control and simulation time differ')
    check_splits(messages['split'], events[2:2 + n], frames)
    return messages, (events[0][0], events[-1][0])


def mission(log, raw, argv, build_id, wave, seed, lean):
    """Verify engine provenance plus the existing in-depth simulation audit."""
    body = decode(raw)
    inspect_engine(body, argv, build_id)
    rows, stamps = trace(body, wave)
    # Keep the field, progression, hold, skill, assist, pressure, loss and
    # no-save invariants used by the hand-operated LifelineDepth.ps1 workflow.
    depth.check_depth(log, verbose=False)
    need(log.read_bytes() == raw, 'Trace changed during audit')
    return measure(rows, wave, seed, lean), stamps


def measure(rows, wave, seed, lean):
    d, start, splits, ctrl, lesson, cargo, deck, stance, rescue, circuit, pressure, end = (rows[k] for k in MISSION)
    predicted = route(seed, wave)
    area = districts().index(start['district'])
    need((area == predicted['area'] if predicted['area'] >= 0 else area < 350) and
         (start['seed'], start['stageSeed'], start['boss'], start['jobs']) ==
         (seed, predicted['stageSeed'], predicted['boss'], tuple(map(int, predicted['jobs'].split(',')))),
         'Unexpected deck, jobs, stage seed or Warden')
    need((d['active'], d['starter'], d['equipped'], d['clean']) == (1, 2, 0, 1) and
         (start['level'], start['xp']) == (d['level'], d['progress']) and
         0 <= d['progress'] < d['threshold'] and start['hp'] > 0 and start['dps'] > 0 and 0 <= start['nodes'] <= 225,
         'Inconsistent starter deployment')
    need((start['lean'], start['drift'], end['lean'], end['drift']) == (int(lean), 0, int(lean), 0) and
         ctrl['learner'] == rescue['rescuePilot'] == stance['eased'] == 1 and
         not any((rescue['shots'], ctrl['turnWrites'], ctrl['combos'], ctrl['lances'], lesson['coached'])),
         'Unexpected pilot, rendering mode or direct camera input')
    first = splits[0]
    need((first['phase'], first['stop'], first['t'], first['active'], first['hp'], first['kills'],
          first['committed'], first['recoveries']) == (0, 0, .03, 3, 1., 0, 0, 0) and
         abs(first['remaining'] - start['budget']) <= .11, 'Invalid first split')
    commits, times = set(), {}
    last = first
    for split in splits:
        step = split['stop']
        times.setdefault((split['phase'], step), split['t'])
        need(0 <= split['hp'] <= 1 and 0 <= split['active'] <= 3 and
             last['kills'] <= split['kills'] <= end['kills'] and
             last['recoveries'] <= split['recoveries'] <= end['recoveries'] and
             min(split['distance'], split['tether'], split['remaining']) >= 0 and
             {split['blocked'], split['depot'], split['committed']} <= {0, 1},
             'Invalid crew, route or counter in split')
        if split['committed']:
            commits.add(step)
        need((not step or step - 1 in commits) and (split['phase'] >= 2 or step == 0) and
             (split['phase'] != 3 or step == start['stops']), 'Rescue without a route choice')
        last = split
    result, elapsed = end['result'], end['elapsed']
    fight, lift, aboard = end['fight'], end['lift'], end['aboard']
    need(result in RESULTS and all(t == -1 or 0 <= t <= elapsed for t in (fight, lift, aboard)) and
         (lift < 0 or 0 <= fight <= lift) and (aboard < 0 or 0 <= lift <= aboard) and
         (fight < 0 or end['rescued'] == end['stops']) and times.get((3, end['stops']), -1.) == lift,
         'Inconsistent Warden or boarding timeline')
    need(0 <= end['hold'] <= start['hold'] and 0 <= end['contested'] <= deck['seconds'] + .05 and
         0 <= end['stall'] <= elapsed + .1 and 0 <= end['blocked'] <= elapsed + .1 and
         (aboard >= 0 or end['hold'] == end['contested'] == 0) and
         min(end[k] for k in ('kills', 'peak', 'rounds', 'support', 'squadKills', 'recoveries', 'revives')) >= 0 and
         end['rounds'] <= ctrl['frames'] and len(commits) >= end['rescued'], 'Inconsistent mission metrics')
    if result == 'wipe':
        # An exhausted reserve is only one cause. Step() can also end the
        # run when all rescuers are down or a paid recovery expires.
        need(circuit['left'] < circuit['reserve'] or 2 not in circuit['roles'],
             'Wipe before any reinforcement with rescuers still upright')
    if result == 'lift':
        need(end['remaining'] > 0 and end['hold'] <= deck['seconds'] + .1, 'Invalid lift clock')
    # Exactly the printed cargo amounts. A failed launch cannot masquerade
    # as a lost sortie, and cargo in the hold is not a payout on a loss.
    roles = [dict(role=role, state=('lost', 'down', 'up')[circuit['roles'][i]],
                  shots=pressure[key], kills=circuit['kills'][i], revives=circuit['aided'][i])
             for i, (role, key) in enumerate(zip(ROLES, ('medic', 'breach', 'scout')))]
    return dict(stage=wave, circuit=circuit['tour'], page=circuit['page'], chapter=predicted['chapter'],
                district=start['district'], districtId=area, coast=predicted['coast'], seed=seed,
                stageSeed=start['stageSeed'], jobs=[JOBS[j] for j in start['jobs']], boss=start['boss'],
                level=start['level'], gunRank=start['mk'], skillNodes=start['nodes'], health=start['hp'],
                result=result, elapsed=elapsed, budget=start['budget'], remaining=end['remaining'],
                jobOne=times.get((1, 0)), jobTwo=times.get((2, 0)), warden=circuit['warden'],
                wardenAt=None if fight < 0 else fight, liftAt=None if lift < 0 else lift,
                aboardAt=None if aboard < 0 else aboard, hold=end['hold'], requiredHold=start['hold'],
                contested=end['contested'], secondsAboard=deck['seconds'], rescued=end['rescued'],
                stops=end['stops'], depots=end['depots'], meters=end['meters'], blocked=end['blocked'],
                stall=end['stall'], recoveries=end['recoveries'], minHealthFraction=end['low'],
                wounded=end['wounded'], down=end['down'], revives=end['revives'], saved=end['saved'],
                reserve=circuit['reserve'], reserveLeft=circuit['left'], squad=roles, kills=end['kills'],
                squadKills=end['squadKills'], squadShots=pressure['shots'], rounds=end['rounds'],
                support=end['support'], load=cargo['load'], freight=end['freight'], bank=cargo['bank'],
                mastery=cargo['mastery'], alloy=cargo['alloy'], kept=cargo['kept'], owned=cargo['owned'],
                nextStage=cargo['next'], losses=cargo['losses'], endLevel=end['level'], frames=ctrl['frames'],
                thumbFrames=ctrl['thumb'], triggerFrames=ctrl['trigger'], writes=end['writes'])


def ordinary(path, directory=False):
    s = path.lstat()
    need(not path.is_symlink() and not (getattr(s, 'st_file_attributes', 0) & 0x400)
         and (path.is_dir() if directory else path.is_file() and s.st_nlink == 1),
         f'Expected an ordinary private {"directory" if directory else "file"} at {path}')
    return s


def folder_for(path):
    folder = Path(path)
    if not folder.is_absolute():
        folder = ROOT / folder
    need(folder.parent == SAVED and re.fullmatch('[a-zA-Z0-9][a-zA-Z0-9_-]{0,35}', folder.name),
         'Use a fresh direct subfolder of Saved/Release14 with a short name, for example Saved/Release14/VoyageA')
    need(not re.search(r'[\s"]', str(ROOT)), 'Use the existing space-free project path for exact command validation')
    for p in (ROOT / 'Saved', SAVED):
        ordinary(p, True)
    if folder.exists() or folder.is_symlink():
        ordinary(folder, True)
    return folder


def private(profile):
    ordinary(profile, True)
    for base, dirs, files in os.walk(profile, onerror=raise_io):
        for name in dirs:
            ordinary(Path(base) / name, True)
        for name in files:
            need(not name.lower().endswith('.sav'), f'Unexpected disk save at {profile}')
            ordinary(Path(base) / name)


def raise_io(exc):
    raise exc


def publish(path, obj, *, guide=False):
    data = document(obj)
    if guide:
        need(path == GUIDE, 'Unexpected guide target')
        if path.exists() or path.is_symlink():
            ordinary(path)
    else:
        need(SAVED in path.parents and not path.exists() and not path.is_symlink(),
             'Refusing to overwrite original proof ' + str(path))
    # A failed write can never be mistaken for an original checkpoint.
    temp = SAVED / ('.voyage-' + uuid.uuid4().hex + '.tmp')
    with temp.open('xb') as f:
        f.write(data)
        f.flush()
        os.fsync(f.fileno())
    if guide:
        temp.replace(path)
    else:
        temp.rename(path)


def read_json(path):
    ordinary(path)
    data = path.read_bytes()
    obj = json.loads(data)
    need(data == document(obj), f'Noncanonical or duplicate JSON fields in {path}')
    return obj


@contextmanager
def owner(folder):
    # The permanent file holds no state. Windows releases the byte lock on
    # process exit. A concurrent resume cannot launch into the same folder.
    import msvcrt
    path = folder / 'owner.lock'
    ordinary(path)
    with path.open('r+b') as f:
        msvcrt.locking(f.fileno(), msvcrt.LK_NBLCK, 1)
        try:
            yield
        finally:
            f.seek(0)
            msvcrt.locking(f.fileno(), msvcrt.LK_UNLCK, 1)


def build():
    modules = json.loads(MODULES.read_text('utf-8-sig'))
    project = json.loads(PROJECT.read_text('utf-8-sig'))
    need(modules['Modules']['Flux'] == DLL.name and project['EngineAssociation'] == '5.9' and
         any(m['Name'] == 'Flux' for m in project['Modules']), 'Flux editor project or module mismatch')
    parts = {}
    files = [PROJECT, DLL, MODULES, Path(depth.__file__).resolve(), Path(__file__).resolve(),
             SRC / 'Arena.cpp', SRC / 'RainfrontPlans.h', SRC / 'BreakshorePlans.h', SRC / 'BreakshoreRules.h',
             *sorted(p for p in SRC.glob('Lifeline*') if p.suffix in ('.cpp', '.inl', '.h'))]
    for p in files:
        ordinary(p)
        parts[p.relative_to(ROOT).as_posix()] = file_hash(p)
    need(EDITOR.is_file(), 'Missing UnrealEditor-Cmd.exe')
    return dict(root=str(ROOT), editor=str(EDITOR), editorSha256=file_hash(EDITOR),
                buildId=modules['BuildId'], files=parts, moduleSha256=parts[DLL.relative_to(ROOT).as_posix()],
                projectSha256=parts[PROJECT.name], moduleMtimeNs=DLL.stat().st_mtime_ns)


def settings(folder, seed, lean, all_veteran, identity):
    need(type(seed) is int and 1 <= seed <= 2_000_000_000 and type(lean) is type(all_veteran) is bool,
         'Invalid cohort settings')
    return dict(format=1, folder=str(folder), seed=seed, lean=lean, allVeteran=all_veteran,
                fps=FPS, stages=list(levels(all_veteran)), build=identity)


def attempt_path(stage_dir, seq):
    return stage_dir / (f'{seq:03d}-' + uuid.uuid4().hex[:16])


def launch_record(folder, stage, spec, started):
    log, profile = folder / 'mission.log', folder / 'profile'
    argv = argument_list(stage, spec['seed'], spec['lean'], log, profile)
    return dict(planSha256=digest(document(spec)), stage=stage, startedNs=started, argv=argv,
                directory=str(ROOT), timeoutSeconds=TIMEOUT)


def verify_build(spec):
    need(build() == spec['build'], 'One or more launcher, editor, module, project or rules files changed')


def verify_result(folder, stage, spec):
    """Reopen the original log, never a summary exported by an earlier pass."""
    ordinary(folder, True)
    launch = read_json(folder / 'launch.json')
    begin = launch['startedNs']
    need(type(begin) is int and spec['build']['moduleMtimeNs'] <= begin <= time.time_ns() and
         document(launch) == document(launch_record(folder, stage, spec, begin)), 'Wrong launch metadata or stale build')
    status = read_json(folder / 'exit.json')
    need(list(status) == ['launchSha256', 'finishedNs', 'pid', 'exitCode', 'fault'] and
         status['launchSha256'] == digest(document(launch)) and
         type(status['finishedNs']) is int and begin <= status['finishedNs'] <= time.time_ns() and
         type(status['pid']) is int and type(status['exitCode']) is int and
         status['fault'] in ('', 'timeout', 'launch-error', 'interrupted', 'build-changed'),
         'Unbound process receipt')
    end = status['finishedNs']
    console = folder / 'console.txt'
    ordinary(console)
    profile, log = folder / 'profile', folder / 'mission.log'
    private(profile)
    names = {p.name for p in folder.iterdir()}
    need(names <= {'launch.json', 'exit.json', 'profile', 'console.txt', 'mission.log', 'receipt.json'},
         'Unexpected file or competing editor log in ' + str(folder))
    raw, modified = b'', 0
    if log.exists() or log.is_symlink():
        modified = ordinary(log).st_mtime_ns
        raw = log.read_bytes()
    record = dict(exitSha256=digest(document(status)), consoleSha256=file_hash(console),
                  logSha256=digest(raw), logMtimeNs=modified, stage=stage,
                  wallSeconds=round((end - begin) / 1e9, 3))
    try:
        need(not status['fault'] and status['pid'] > 0 and status['exitCode'] == 0,
             status['fault'] or f"editor exit code {status['exitCode']}")
        need(not ERROR.search(console.read_bytes().decode('utf-8', errors='replace')), 'Console error')
        need(raw and begin - 2_000_000 <= modified <= end + 2_000_000 and
             modified >= spec['build']['moduleMtimeNs'], 'Missing, stale or replaced log')
        row, stamps = mission(log, raw, launch['argv'], spec['build']['buildId'],
                              stage, spec['seed'], spec['lean'])
        need(begin / 1e9 - .05 <= stamps[0] < stamps[1] <= end / 1e9 + .05 and
             0 < record['wallSeconds'] <= TIMEOUT + 5, 'Process and engine clocks disagree')
        return dict(**record, state='measured', outcome=row)
    except (ValueError, LookupError, ArithmeticError) as exc:
        # An engine failure is not a timeout loss. Do not relaunch a
        # rejected log containing a result and thereby select for wins.
        incomplete = not re.search(rb'LifelineDepth complete PASS', raw.replace(b'\0', b''))
        return dict(**record, state='rejected', reason=str(exc), retryable=incomplete)


def execute(folder, stage, spec):
    """Called only by the explicit --run / --resume modes."""
    verify_build(spec)
    folder.mkdir(exist_ok=False)
    (folder / 'profile').mkdir()
    launch = launch_record(folder, stage, spec, time.time_ns())
    publish(folder / 'launch.json', launch)
    fault, pid, code = '', 0, -1
    with (folder / 'console.txt').open('xb') as console:
        try:
            with subprocess.Popen(launch['argv'], cwd=ROOT, stdin=subprocess.DEVNULL, stdout=console,
                                  stderr=subprocess.STDOUT, creationflags=subprocess.CREATE_NO_WINDOW) as proc:
                pid = proc.pid
                try:
                    code = proc.wait(timeout=TIMEOUT)
                except (subprocess.TimeoutExpired, KeyboardInterrupt) as exc:
                    fault = 'timeout' if isinstance(exc, subprocess.TimeoutExpired) else 'interrupted'
                    proc.kill()
                    code = proc.wait(timeout=30)
        except OSError as exc:
            fault = 'launch-error'
            console.write(str(exc).encode('utf-8', errors='replace'))
    finished = time.time_ns()
    if build() != spec['build']:
        fault = 'build-changed'
    publish(folder / 'exit.json', dict(launchSha256=digest(document(launch)), finishedNs=finished,
                                      pid=pid, exitCode=code, fault=fault))
    proof = verify_result(folder, stage, spec)
    publish(folder / 'receipt.json', proof)
    return proof


def audit(folder, spec):
    ordinary(folder, True)
    need(document(read_json(folder / 'plan.json')) == document(spec), 'Cohort plan mismatch')
    ordinary(folder / 'owner.lock')
    entries = {p.name: p for p in folder.iterdir() if p.name not in ('owner.lock', 'plan.json')}
    need(set(entries) <= {f's{wave:03}' for wave in spec['stages']}, 'Foreign stage or file in cohort')
    logs, areas, history = set(), set(), {}
    for label, place in sorted(entries.items()):
        ordinary(place, True)
        stage = int(label[1:])
        history[stage] = runs = []
        for seq, folder2 in enumerate(sorted(place.iterdir()), 1):
            need(re.fullmatch(f'{seq:03d}-[0-9a-f]{{16}}', folder2.name), 'Unexpected attempt path ' + str(folder2))
            need(not runs or runs[-1].get('retryable') is True, f'Stage {stage} contains a replay after an outcome')
            proof = verify_result(folder2, stage, spec)
            need(document(read_json(folder2 / 'receipt.json')) == document(proof),
                 f'Changed stage {stage} result or original log')
            if proof['logMtimeNs']:
                need(proof['logSha256'] not in logs, 'Duplicate editor log')
                logs.add(proof['logSha256'])
            if proof['state'] == 'measured':
                r = proof['outcome']
                key = (r['circuit'], r['districtId'])
                need(key not in areas, 'Repeated district within one circuit')
                areas.add(key)
            runs.append(proof)
        need(runs, f'Unsealed stage {stage} directory. Keep the original evidence for review')
    return history


def totals(rows):
    need(rows, 'No measured stages')
    counter = Counter(r['result'] for r in rows)
    return dict(stages=len(rows), outcomes={k: counter[k] for k in RESULTS},
                seconds=round(sum(r['elapsed'] for r in rows), 2),
                medianSeconds=round(statistics.median(r['elapsed'] for r in rows), 2),
                wardensDown=sum(r['warden'] == 'defeated' for r in rows),
                reachedLift=sum(r['aboardAt'] is not None for r in rows),
                contestedSeconds=round(sum(r['contested'] for r in rows), 2),
                rescues=sum(r['rescued'] for r in rows), alliesHome=sum(r['saved'] for r in rows if r['result'] == 'lift'),
                squadKills=sum(r['squadKills'] for r in rows), revives=sum(r['revives'] for r in rows),
                freight=sum(r['freight'] for r in rows), lostLoad=sum(r['load'] for r in rows if r['result'] != 'lift'),
                writes=sum(r['writes'] for r in rows))


def report(spec, history):
    """Keep player-facing evidence portable. Never export absolute paths or a partial set."""
    need(not spec['lean'], 'Comparison cohorts stay private')
    need(sorted(history) == spec['stages'] and all(h[-1]['state'] == 'measured' for h in history.values()),
         'A complete verified cohort is required for the guide')
    rows, prior = [], []
    for wave in spec['stages']:
        runs = history[wave]
        last = runs[-1]
        need(all(h['state'] == 'rejected' and h['retryable'] for h in runs[:-1]), 'Invalid retry history')
        prior.extend(dict(stage=wave, attempt=i, logSha256=h['logSha256'], exitSha256=h['exitSha256'])
                     for i, h in enumerate(runs[:-1], 1))
        rows.append(dict(**last['outcome'], wallSeconds=last['wallSeconds'], logSha256=last['logSha256']))
    need(len(rows) == len({r['logSha256'] for r in rows}) and all(r['writes'] == 0 for r in rows),
         'Repeated receipt or disk write')
    sections = []
    for circuit, title in ((1, 'First crossing'), (2, 'Veteran crossing')):
        group = [r for r in rows if r['circuit'] == circuit]
        if len(group) == 120:
            need(Counter(r['coast'] for r in group) == dict(inland=90, beach=10, ocean=10, channels=10)
                 and len({r['districtId'] for r in group}) == 120, 'Missing terrain or district')
        sections.append(dict(circuit=circuit, title=title, coverage='full' if len(group) == 120 else 'sample',
                             summary=totals(group)))
    bundle = dict(format=1, title='Lifeline practice log',
                  description='One simulated pilot and three AI squadmates. Every recorded extraction and loss is included.',
                  method='A new starter profile opens each stage with estimated prior XP and skills. '
                         'The pilot uses controller input, basic actions, route data and a rescue-first approach. '
                         'Every second pickup visits a supply depot.',
                  limits='This is an automated practice record. Times are simulated, and each stage starts independently. '
                         'The results do not estimate human success rates or total campaign time.',
                  units='Times in seconds, distance in metres. A missing event has no time. '
                        'Kills include squad credit. Rounds count decreases in magazine ammunition. '
                        'Only freight is banked cargo. A loss forfeits the onboard load.',
                  build=dict(moduleSha256=spec['build']['moduleSha256'], projectSha256=spec['build']['projectSha256'],
                             editorBuild=spec['build']['buildId']),
                  pilot=dict(seed=spec['seed'], fps=FPS, learner=True, rescuePilot=True, lean=False),
                  priorLaunchErrors=prior, summary=totals(rows), circuits=sections,
                  lostStages=[r['stage'] for r in rows if r['result'] != 'lift'], stages=rows)
    need(str(ROOT).encode() not in document(bundle) and b':\\\\' not in document(bundle), 'Local path in portable guide')
    return bundle


def display(proof):
    if proof['state'] != 'measured':
        print(f"ERROR stage {proof['stage']:03}  {proof['reason']}", flush=True)
        return
    row = proof['outcome']
    print(f"{row['result'].upper():7} {row['stage']:3}  {row['district']}  "
          f"{row['elapsed']:.2f}s sim  {proof['wallSeconds']:.1f}s wall  "
          f"rescues {row['rescued']}/{row['stops']}  aboard {row['secondsAboard']:.2f}s  "
          f"contested {row['contested']:.2f}s  freight +{row['freight']}  seed {row['seed']}", flush=True)


def pending(history, selected, retry):
    return [wave for wave in selected if wave not in history or
            (retry and history[wave][-1].get('retryable') is True)]


def play(folder, spec, history, selected, workers, retry):
    todo = iter(pending(history, selected, retry))
    active = {}
    with ThreadPoolExecutor(max_workers=workers) as pool:
        try:
            while True:
                while len(active) < workers:
                    wave = next(todo, None)
                    if wave is None:
                        break
                    seq = 1 + len(history.get(wave, []))
                    stage = folder / f's{wave:03d}'
                    stage.mkdir(exist_ok=seq > 1)
                    ordinary(stage, True)
                    attempt = attempt_path(stage, seq)
                    print(f'Launching stage {wave} attempt {seq} in {attempt}', flush=True)
                    active[pool.submit(execute, attempt, wave, spec)] = wave
                if not active:
                    return
                done, _ = wait(active, return_when=FIRST_COMPLETED)
                for job in done:
                    active.pop(job)
                    proof = job.result()
                    display(proof)
                    if proof['state'] == 'rejected':
                        raise ValueError('Launch rejected. Paused after draining active editors. Check the original stage log')
        except KeyboardInterrupt:
            print('Stopping after active editors finish. Resume the same folder to fill missing stages.', flush=True)
            raise


def coverage(history, selected):
    missing = [w for w in selected if w not in history]
    failed = [w for w in selected if w in history and history[w][-1]['state'] != 'measured']
    rows = [history[w][-1]['outcome'] for w in selected if w not in missing and w not in failed]
    if rows:
        summary = totals(rows)
        counts = '  '.join(f'{n} {k}' for k, n in summary['outcomes'].items())
        print(f"Verified {len(rows)}/{len(selected)}  {counts}  "
              f"median {summary['medianSeconds']:.2f}s  freight {summary['freight']}  writes {summary['writes']}")
        for r in rows:
            if r['result'] != 'lift':
                print(f"Loss at stage {r['stage']}  {r['result']}  seed {r['seed']}  {r['load']} cargo forfeited")
    if missing:
        print('Missing stages', ','.join(map(str, missing)))
    for wave in failed:
        display(history[wave][-1])
    need(not missing and not failed, 'Missing or rejected stages in the requested set')


def compare(primary, alternate, selected):
    """Print paired rows without changing either proof or the guide."""
    counts = Counter()
    for w in selected:
        a, b = (records[w][-1]['outcome'] for records in (primary, alternate))
        need(all(a[key] == b[key] for key in ('stage', 'seed', 'stageSeed', 'district', 'jobs', 'boss')),
             f'Different routes at stage {w}')
        counts[a['result'], b['result']] += 1
        def line(r):
            return (f"{r['result']} in {r['elapsed']:.2f}s, level {r['level']}, "
                    f"hold {r['hold']:.2f}s, freight +{r['freight']}")
        print(f"Stage {w}  {a['district']}  standard {line(a)}  /  lean {line(b)}")
    for (standard, lean), n in sorted(counts.items()):
        print(f"{n} paired stages  standard {standard}  /  lean {lean}")
    return counts


def main(argv=None):
    cli = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    action = cli.add_mutually_exclusive_group()
    action.add_argument('--run', action='store_true', help='Create a fresh cohort and run the requested rows')
    action.add_argument('--resume', action='store_true', help='Recheck prior rows and play only missing stages')
    action.add_argument('--check', action='store_true', help='Read-only verification of original evidence')
    action.add_argument('--export', action='store_true', help='Reverify the complete primary set and publish the guide JSON')
    cli.add_argument('--guide', action='store_true', help='Also match the installed guide JSON during --check')
    cli.add_argument('--compare', type=Path, help='During --check, compare --only stages to a separate lean cohort')
    cli.add_argument('--out', type=Path, help='A direct child directory under Saved/Release14')
    cli.add_argument('--workers', type=int, choices=range(1, 5), default=1)
    cli.add_argument('--only', help='Stage IDs and inclusive ranges, for example 1,3,45-50')
    cli.add_argument('--all-veteran', action='store_true', default=None, help='Plan every stage 1 through 240')
    cli.add_argument('--lean', action='store_true', default=None, help='Private alternate cohort with reduced prior earnings')
    cli.add_argument('--seed', type=int, help='Campaign seed, defaults to 757 for a new plan')
    cli.add_argument('--retry-errors', action='store_true', help='Resume rejected launches only when no outcome was logged')
    args = cli.parse_args(argv)
    need(not args.retry_errors or args.resume, '--retry-errors requires --resume')
    need(not args.guide or args.check, '--guide requires --check')
    need(not args.compare or (args.check and not args.guide and args.only),
         '--compare requires --check and a matching --only subset')
    need(not (args.export or args.guide) or args.only is None, 'Verifying or exporting the guide requires all planned stages')
    need(args.seed is None or 1 <= args.seed <= 2_000_000_000, 'Choose a seed from 1 to 2000000000')
    if not (args.run or args.resume or args.check or args.export):
        selected = selection(args.only, levels(args.all_veteran))
        print(f'Plan only, {len(selected)} stages at {FPS} Hz, seed {args.seed or DEFAULT_SEED}, '
              f'learner + rescue, {"lean" if args.lean else "standard"} starter progression. No editor launched.')
        print(','.join(map(str, selected)))
        return 0
    need(args.out, 'Supply --out under Saved/Release14')
    folder = folder_for(args.out)
    identity = build()
    if args.run:
        spec = settings(folder, args.seed or DEFAULT_SEED, bool(args.lean), bool(args.all_veteran), identity)
        selected = selection(args.only, spec['stages'])
        folder.mkdir(exist_ok=False)
        with (folder / 'owner.lock').open('xb') as f:
            f.write(b'1')
        publish(folder / 'plan.json', spec)
    else:
        meta = read_json(folder / 'plan.json')
        spec = settings(folder, meta['seed'], meta['lean'], meta['allVeteran'], identity)
        need(document(meta) == document(spec), 'Changed editor, script, source, project, path or plan')
        for key, value in (('seed', args.seed), ('lean', args.lean), ('allVeteran', args.all_veteran)):
            need(value is None or value == spec[key], f'Cannot change {key} on an existing cohort')
        selected = selection(args.only, spec['stages'])
    print(f"Using {folder}  DLL {identity['moduleSha256']}  seed {spec['seed']}  "
          f"{len(selected)} of {len(spec['stages'])} stages", flush=True)
    with owner(folder):
        history = audit(folder, spec)
        if args.run or args.resume:
            play(folder, spec, history, selected, args.workers, args.retry_errors)
            history = audit(folder, spec)
        coverage(history, selected)
        if args.compare:
            other = folder_for(args.compare)
            need(other != folder and not spec['lean'], 'Specify a separate lean cohort after --compare')
            info = read_json(other / 'plan.json')
            test = settings(other, spec['seed'], True, info['allVeteran'], identity)
            with owner(other):
                alternate = audit(other, test)
                print('Lean progression')
                coverage(alternate, selected)
                compare(history, alternate, selected)
        verify_build(spec)
        if args.export or args.guide:
            portable = report(spec, history)
            if args.export:
                publish(GUIDE, portable, guide=True)
            need(document(portable) == document(read_json(GUIDE)), 'Portable guide differs from the original logs')
            print('Verified', GUIDE.name, digest(document(portable)))
    return 0


if __name__ == '__main__':
    try:
        raise SystemExit(main())
    except (ValueError, OSError, LookupError, TypeError, subprocess.SubprocessError) as error:
        print('Lifeline voyage stopped.', error, file=sys.stderr)
        raise SystemExit(1)
