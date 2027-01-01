"""Audit the Aurora Post title-to-terminal controller journey for 60 operators.

    python -B Rounds/AuroraTrips.py --only 0,37,59
    python -B Rounds/AuroraTrips.py --run --out Saved/Release14/Aurora --only 37
    python -B Rounds/AuroraTrips.py --run --resume --out Saved/Release14/Aurora
    python -B Rounds/AuroraTrips.py --check --out Saved/Release14/Aurora --publish

Only --run launches UnrealEditor-Cmd, serially, with a new private UserDir for
every attempt. --only always names hero IDs. --resume verifies and reuses passes
and keeps failed or interrupted attempts. It never retries a hero more than once
per invocation. Keep the private evidence directory in place for --check.

Only a reverified full roster can publish Rounds/AuroraTrips.json. Use --check
--compare to compare that portable report with the original local evidence.
"""
import argparse
from contextlib import contextmanager
import json
import os
from pathlib import Path
import re
from statistics import median
import subprocess
import sys
import time
import uuid

import CoastalTours
import CrewTours as crew
import OutlandsLines as lines
from ReleaseChecks import ERROR, check, decode
import VerifyTogether as proof


ROOT = crew.ROOT
PUBLIC = ROOT / 'Rounds' / 'AuroraTrips.json'
SITES = (12, 17, 22, 27, 32)
OBJECTIVES = ('collect', 'signal core', 'relay', 'storm light', 'quartermaster')
# EDispatch in OutlandsPrivate.h. The relay pays directly at full charge.
PHASES = ((0, 1, 2), (3, 7, 2), (4, 2), (5, 7, 2), (6, 7, 0))
FLAGS = (
    '-game', '-Multiprocess', '-NoGamepad', '-DisablePlugins=XInputDevice',
    '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False',
    '-NoSound', '-NoP4', '-NoLiveCoding', '-unattended', '-NoSplash', '-NoVSync',
    '-NullRHI', '-RenderOffscreen', '-UseFixedTimeStep', '-FPS=30', '-FluxTrial',
    '-FluxSiege', '-FluxHarborRun', '-FluxRoute=4', '-FluxLinePlay',
)
DISPLAY = 'LogTemp: Display: '
DOWN = re.compile(r'HarborRun down (\d+\.\d{2})s kills=(\d+)')
LOSS = re.compile(r'HarborRun journey FAIL retries route=4 hero=(\d+) seed=(\d+) time=(\d+\.\d{2}) '
                  r'site=(-?\d+) mask=(\d+) deaths=3 hp=-?\d+\.\d chart=[01] map=\d+')
STOP = re.compile(r'FluxLinePlay stop=(\d+) site=(\d+) stamps=(\d+) stage=([01]) legs=(\d+) '
                  r'phase=(\d+) chart=([01]) pin=-?\d+ goal=-?\d+ range=\d+\.\d hp=(\d+\.\d) '
                  r'time=(\d+\.\d{2}) metres=(\d+\.\d)')
FINISH = re.compile(r'FluxLinePlay complete PASS hero=\d+ class=\d+ seed=\d+ stamps=5 crossings=4 '
                    r'ferries=1 metres=\d+\.\d seconds=\d+\.\d{2} kills=\d+ deaths=\d+ shots=\d+ '
                    r'cover=\d+\.\d{2} writes=0')
ENGINE_ERROR = re.compile(r'\bLog\w+: (?:Error|Fatal):|Assertion failed:|Unhandled Exception:|'
                          r'LowLevelFatalError|Critical error:|Fatal error:|Ensure condition failed', re.I)


def roster():
    plans = CoastalTours.roster(4)
    check(tuple(lines.SITES) == SITES and len(plans) == 60, 'unexpected Aurora route or roster')
    declarations = (crew.SRC/'Hero.h').read_text('utf-8-sig').split('Name(int H)',1)[1].split('};',1)[0]
    names = re.findall(r'TEXT\("([A-Z]+)"\)', declarations)
    check(len(names)==len(set(names))==len(plans), 'operator registry mismatch')
    for hero, row in enumerate(plans):
        check((row['mode'], row['hero'], row['id'], row['branch'], row['world']) ==
              (4, hero, 60 + hero, hero % 3, 75000 + hero), 'unexpected natural pairing')
        row['operator'] = names[hero]
    return plans


def selection(only):
    if only is None:
        return list(range(60))
    check(re.fullmatch(r'\d{1,2}(?:,\d{1,2})*', only), 'use comma-separated hero IDs')
    ids = list(map(int, only.split(',')))
    check(len(ids) == len(set(ids)) and max(ids) < 60, 'duplicate or out-of-range hero')
    return sorted(ids)


def command(row, directory):
    return [str(crew.EDITOR), str(ROOT/'Flux.uproject'), *FLAGS,
            f"-FluxHarborClass={row['id']}", f"-FluxHarborWorld={row['world']}",
            '-UserDir='+(directory/'User').as_posix()+'/', '-abslog='+str(directory/'Aurora.log')]


def inputs():
    """Bind the same editor module, host, roster and verification code on resume."""
    engine = crew.EDITOR.parents[2]
    version = engine/'Build/Build.version'
    target = crew.DLL.parent/'FluxEditor.target'
    modules = crew.DLL.parent/'UnrealEditor.modules'
    host = crew.EDITOR.parent/'UnrealEditor.modules'
    load = lambda path: json.loads(path.read_text('utf-8-sig'))
    v, module = load(version), load(modules)
    check(module['Modules'] == {'Flux': crew.DLL.name} and module['BuildId'] and
          module['BuildId'] == load(host)['BuildId'] == load(target)['Version']['BuildId'],
          'editor and game module build IDs differ')
    files = [ROOT/'Flux.uproject', version, target, modules, host, crew.EDITOR, crew.DLL]
    files += [ROOT/'Rounds'/x for x in ('AuroraTrips.py', 'CoastalTours.py', 'CrewTours.py',
              'OutlandsLines.py', 'ReleaseChecks.py', 'VerifyTogether.py')]
    files += [ROOT/'Source/Flux'/x for x in ('Hero.h', 'HarborRun.cpp', 'OutlandsPilot.inl',
              'OutlandsLinePilot.inl', 'OutlandsDispatch.inl', 'OutlandsCamera.cpp', 'OutlandsPrivate.h')]
    stamps = {path:proof.snapshot(path) for path in files}
    check(all(s['size'] for s in stamps.values()), 'empty run dependency')
    return dict(schema=1, editorBuild=v['BranchName']+'-CL-'+str(v['Changelist']),
                editorSha256=stamps[crew.DLL]['sha256'], editorExeSha256=stamps[crew.EDITOR]['sha256'],
                editorMtime=stamps[crew.DLL]['mtime'], inputSha256=proof.sha(proof.encoded(list(stamps.values()))),
                runnerSha256=stamps[Path(__file__).resolve()]['sha256'], roster=roster())


def launch_proof(text, argv, build):
    """The editor moves -game to the end and strips the project argument."""
    normalize = lambda x: x.replace('"', '').replace('\\', '/').strip()
    def field(prefix):
        values = re.findall('^'+re.escape(prefix)+r'([^\r\n]+)', text, re.M)
        check(len(values) == 1, 'missing or duplicated '+prefix)
        return values[0]
    actual = field('LogInit: Command Line: ')
    check(normalize(actual) == normalize(' '.join([*argv[3:], '-game'])), 'wrong launch switches or profile')
    full = field('LogCsvProfiler: Display: Metadata set : commandline=')
    check(normalize(full) == normalize(' '.join(argv[1:])), 'wrong project or original invocation')
    check(field('LogInit: Build: ') == build and field('LogInit: ExecutableName: ') == crew.EDITOR.name,
          'unexpected editor build or host')
    loaded = re.findall(r"LogModuleManager: InternalLoadLibrary: 'Flux' \('([^']+)'\)", text)
    check(loaded == [crew.DLL.as_posix()] and text.count("LogLoad: Game class is 'FluxMode'") == 1,
          'wrong game module or game mode')


def timeline(text):
    """Validate the ordered native stop transitions, not only the terminal line."""
    events = [x.split(DISPLAY, 1)[1] for x in text.splitlines() if DISPLAY in x]
    stops = [s for s in events if s.startswith('FluxLinePlay stop=')]
    ends = [s for s in events if s.startswith('FluxLinePlay complete')]
    check(len(ends) == 1 and FINISH.fullmatch(ends[0]), 'malformed terminal receipt')
    check(len(stops)+1 == len(re.findall(r'(?<!-)FluxLinePlay ', text)) and stops and
          [x for x in events if x.startswith('FluxLinePlay ')] == stops+ends,
          'extra or misplaced freight receipt')
    openings = [j for j,s in enumerate(events) if
                re.match(r'HarborRun dock split 0\.0[0-4]s lamps=0 .*?paid=0 .*?kills=0 shots=0 ',s)]
    check(len(openings)==1 and openings[0]<events.index(stops[0]), 'missing fresh home-district split')
    stops_out, onset = [], {}
    last_age = last_metres = 0.
    for message in stops:
        match = STOP.fullmatch(message)
        check(match, 'malformed stop receipt')
        step, site, stamp, active, legs, phase, chart = map(int, match.groups()[:7])
        hp, age, metres = map(float, match.groups()[7:])
        check(step < 5 and site == SITES[step] and step == legs and hp > 0 and
              last_age < age <= 1184.01, 'bad district, timing or health')
        # OutlandsLinePilot caps each 30 Hz footstep at 155 cm. The two
        # published endpoints round to 0.01 s and 0.1 m respectively.
        check(0 <= metres-last_metres <= 46.5*(age-last_age)+.65, 'impossible travel between samples')
        check(not active or phase in (3,4,5,6), 'bad job state')
        if step == len(stops_out):
            if step:
                check('stampSeconds' in stops_out[-1] and metres > stops_out[-1]['stampMetres'],
                      'crossing without cargo or travel')
            else:
                check(metres == 0, 'walking total must start after the guardian')
            stops_out.append(dict(site=site, objective=OBJECTIVES[step], phases=[],
                                  arrivalSeconds=age, arrivalMetres=metres))
        check(step == len(stops_out)-1, 'skipped or reversed stop')
        station = stops_out[step]
        seq = station['phases']
        if not seq or seq[-1] != phase:
            seq.append(phase)
            onset[step,phase] = age
        check(tuple(seq) == PHASES[step][:len(seq)], 'unexpected dispatch sequence at '+str(site))
        paid = phase == PHASES[step][-1]
        check(stamp == step+int(paid), 'stamp does not match delivery phase')
        if paid and 'stampSeconds' not in station:
            station.update(stampSeconds=age, stampMetres=metres)
        if stamp == 5:
            check(not chart and message == stops[-1], 'bad terminal state')
        last_age, last_metres = age, metres
    check(len(stops_out) == 5 and all(tuple(s['phases']) == p and 'stampSeconds' in s
          for s,p in zip(stops_out,PHASES)), 'incomplete dispatch sequence')
    # Two deflections can each contribute 1.5 s to the relay's 8 s.
    # Allow two frames for sampling and rounding at each transition.
    for step, phase, following, minimum in ((0,1,2,1.2),(1,7,2,1.2),(2,4,2,5.),
                                             (3,5,7,2.4),(3,7,2,1.2),(4,7,0,1.2)):
        check(onset[step,following]-onset[step,phase] >= minimum-.08,
              'shortened hold at '+str(SITES[step]))
    return stops_out


def validate(text, row, argv, build, exit_code):
    """Parse one clean exit, distinguishing a genuine three-life loss."""
    launch_proof(text, argv, build)
    check(text.count('Log file closed') == 1 and 'Log file closed' in text.strip().splitlines()[-1]
          and 'LogExit: Exiting.' in text, 'editor log not closed')
    check('\0' not in text and not ERROR.search(text), 'native diagnostic in log')
    errors = [x for x in text.splitlines() if ENGINE_ERROR.search(x)]
    failures = [x for x in text.splitlines() if re.search(r'\b(?:Flux\w*|HarborRun)\b.*\bFAIL\b', x)]
    down = re.findall(re.escape(DISPLAY)+r'(HarborRun down [^\r\n]+)', text)
    check(len(down) == text.count('HarborRun down '), 'invalid defeat messages')
    defeats = []
    for message in down:
        m = DOWN.fullmatch(message)
        check(m and float(m[1]) > (defeats[-1]['seconds'] if defeats else 0), 'invalid defeat time')
        defeats.append(dict(seconds=float(m[1]), kills=int(m[2])))
    check('HarborRun journey PASS' not in text and 'HarborRun complete ' not in text and
          'FluxLine complete ' not in text and not re.search(r'\bwrites=(?!0\b)', text),
          'shorter route, fixture or nonzero writes')
    if failures:
        # The pilot explicitly logs its third defeat at Error level. This
        # single known event is permitted only in an archived losing attempt.
        check(len(failures)==1 and errors==failures and exit_code in (0,1) and 'FluxLinePlay complete' not in text,
              'unexpected gameplay failure or native error')
        loss = LOSS.fullmatch(failures[0].partition('LogTemp: Error: ')[2])
        check(loss and len(defeats)==3 and (int(loss[1]),int(loss[2]))==(row['hero'],row['world'])
              and float(loss[3])==defeats[-1]['seconds'], 'invalid three-life loss')
        return dict(status='loss', defeats=defeats, seconds=float(loss[3]), site=int(loss[4]))
    check(not errors and exit_code == 0, 'editor failure or native error')
    record = lines.journey(text)
    check((record['hero'],record['role'],record['seed']) == (row['hero'],row['id'],row['world']),
          'wrong hero, class or seed')
    check(len(defeats)==record['deaths'] and all(d['seconds']<record['seconds'] for d in defeats),
          'defeats disagree with the journey')
    stations = timeline(text)
    check((stations[-1]['stampSeconds'],stations[-1]['stampMetres']) == (record['seconds'],record['metres']),
          'terminal metrics disagree with last stamp')
    return dict(status='pass', defeats=defeats, stamps=5, crossings=4, ferries=1, writes=0,
                stops=stations, **{k:record[k] for k in ('metres','seconds','kills','deaths','shots','cover')})


def private_profile(path):
    """UE may build private shader caches. No profile files are allowed."""
    proof.plain(path, True)
    for child in path.iterdir():
        if child.is_dir():
            private_profile(child)
        else:
            proof.plain(child)
            check('savegames' not in (p.lower() for p in child.parts) and
                  not re.search(r'\.sav(?:$|\.)', child.name, re.I), 'save data found in private profile')


def evidence(path, start, end, optional):
    if optional and not proof.existing(path):
        return None, ''
    info, data = proof.snapshot(path, True)
    check(start <= info['mtime'] <= end, 'stale or modified '+path.name)
    return info, decode(data)


def execute(argv, directory):
    """Only called by an explicit --run. Never inherits player data."""
    with (directory/'Console.txt').open('xb') as stream:
        try:
            result = subprocess.run(argv, cwd=ROOT, stdout=stream, stderr=subprocess.STDOUT,
                                    timeout=600, creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0))
            return result.returncode
        except subprocess.TimeoutExpired:
            return 'timeout'


def attempt(row, directory, chain, build, *, launch=False, resume=False):
    """Re-read all bytes each time. Only a recorded, clean process exit earns a pass."""
    argv = command(row, directory)
    ticket, receipt = directory/'Start.json', directory/'Result.json'
    expected = dict(previous=chain, hero=row['hero'], index=int(directory.name),
                    argvSha256=proof.sha(proof.encoded(argv)))
    if launch:
        directory.mkdir()
        (directory/'User').mkdir()
        proof.publish(ticket, dict(**expected, start=time.time_ns()))
    proof.plain(directory, True)
    check(all(re.fullmatch(r'(?:User|Aurora\.log|Console\.txt|(?:Start|Result)\.json(?:\.[a-f0-9]{32}\.tmp)?)',
                           child.name) for child in directory.iterdir()), 'unexpected attempt artifact')
    start, created = proof.read_record(ticket)
    check(type(start.get('start')) is int and start['start'] <= created <= time.time_ns() and
          start == dict(**expected, start=start['start']), 'changed attempt order, identity or launch')
    if launch:
        check(not any((directory/'User').iterdir()), 'profile directory is not fresh')
        status = execute(argv, directory)
    exists = proof.existing(receipt)
    if exists:
        check(not launch, 'unexpected existing receipt')
        saved, stamp = proof.read_record(receipt)
        status, end = saved['exit'], saved['end']
        check(type(end) is int and created <= end <= stamp <= time.time_ns(), 'changed attempt timestamp')
    else:
        check(launch or resume, 'attempt lacks a receipt, use --run --resume after the worker stops')
        if not launch:
            status = 'interrupted'
        end = time.time_ns()
    private_profile(directory/'User')
    incomplete = status in ('interrupted','timeout')
    check(incomplete or type(status) is int, 'unexpected process status')
    info, text = evidence(directory/'Aurora.log', start['start'], end, incomplete)
    console, output = evidence(directory/'Console.txt', start['start'], end, incomplete)
    check(not ERROR.search(output) and not ENGINE_ERROR.search(output), 'native error in console')
    if incomplete:
        # Ctrl+C, a worker timeout, or a reboot can interrupt the interval
        # between a closed log and its receipt. Never promote text alone.
        check(not ERROR.search(text) and not ENGINE_ERROR.search(text) and
              not re.search(r'\bFAIL\b|\bwrites=(?!0\b)', text), 'interrupted attempt contains an error')
        if 'LogInit: Command Line: ' in text and 'LogLoad: Game class' in text:
            launch_proof(text, argv, build)
        downs = [dict(seconds=float(t), kills=int(k)) for t,k in DOWN.findall(text)]
        result = dict(status=status, defeats=downs)
    else:
        result = validate(text, row, argv, build, status)
    observed = dict(ticket=proof.sha(proof.encoded(start)), exit=status, end=end,
                    log=info, console=console, outcome=result)
    if exists:
        check(proof.encoded(saved) == proof.encoded(observed), 'changed editor evidence or receipt')
    else:
        proof.publish(receipt, observed)
    return dict(**result, sha256=info['sha256'] if info else None), proof.sha(proof.encoded(observed))


def history(row, folder, identity, build, *, run=False):
    """Appending never renames, copies, overwrites or drops the previous attempt."""
    base = folder/f"Hero{row['hero']:02}"
    if run and not proof.existing(base, True):
        base.mkdir()
    proof.plain(base, True)
    previous, prior, passed = identity, [], None
    def read(directory, fresh=False):
        nonlocal previous, passed
        report, previous = attempt(row, directory, previous, build, launch=fresh, resume=run)
        if report['status']=='pass':
            passed = dict(**row, **report, earlier=prior)
        else:
            prior.append(report)
    for index, directory in enumerate(sorted(base.iterdir()), 1):
        check(not passed and directory.name == f'{index:04}', 'missing attempt or replay after a clear')
        read(directory)
    if not passed and run:
        read(base/f'{len(prior)+1:04}', True)
    check(passed, 'journey unfinished, retained: '+', '.join(p['status'] for p in prior))
    return passed


def run_directory(path, create):
    path = Path(os.path.abspath(path))
    saved = ROOT/'Saved'
    check(saved in path.parents, 'use a dedicated subdirectory of Saved')
    proof.plain(saved, True)
    current = saved
    for part in path.relative_to(saved).parts:
        check(re.fullmatch(r'[A-Za-z0-9_-][A-Za-z0-9_.-]*', part) and
              not part.endswith('.') and not Path(part).is_reserved(), 'invalid output name')
        current /= part
        if create:
            current.mkdir(exist_ok=current != path)
        proof.plain(current, True)
    return current


@contextmanager
def lock(folder, create):
    """Hold a process lock. The operating system releases it after a crash."""
    marker = folder/'Worker.lock'
    if create:
        with marker.open('xb') as f:
            f.write(b'1')
    check(proof.plain(marker).st_size == 1, 'missing worker lock')
    with marker.open('rb') as f:
        if os.name == 'nt':
            import msvcrt
            msvcrt.locking(f.fileno(), msvcrt.LK_NBRLCK, 1)
        else:
            import fcntl
            fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB)
        yield


def register(folder, spec, create):
    base = proof.plain(folder, True)
    key = proof.sha(proof.encoded([str(folder),base.st_dev,base.st_ino]))
    path = folder/'AuroraRun.json'
    if create:
        proof.publish(path, dict(id=uuid.uuid4().hex, location=key, start=time.time_ns(), inputs=spec))
    record, stamp = proof.read_record(path)
    check(record['inputs']==spec and record['location']==key and re.fullmatch('[0-9a-f]{32}',record['id'])
          and spec['editorMtime']<=record['start']<=stamp<=time.time_ns(),
          'editor, runner, roster or evidence location changed')
    return proof.sha(proof.encoded(record))


def summary(spec, rows):
    check([dict((k,row[k]) for k in plan) for row,plan in zip(rows,spec['roster'])] == spec['roster']
          and len(rows)==60, 'full ordered roster required')
    earlier = [a for r in rows for a in r['earlier']]
    hashes = [a['sha256'] for a in rows+earlier if a['sha256']]
    check(len(hashes)==len(set(hashes)), 'repeated attempt log')
    times = [r['seconds'] for r in rows]
    totals = dict(operators=len(rows), earlierAttempts=len(earlier),
                  earlierLosses=sum(a['status']=='loss' for a in earlier),
                  interruptions=sum(a['status'] in ('interrupted','timeout') for a in earlier),
                  earlierDefeats=sum(len(a['defeats']) for a in earlier),
                  finalDefeats=sum(r['deaths'] for r in rows),
                  firstAttemptClears=sum(not r['earlier'] for r in rows),
                  medianSeconds=round(median(times),3), fastestSeconds=min(times), slowestSeconds=max(times),
                  usedCover=sum(r['cover']>0 for r in rows))
    for key in ('seconds','metres','kills','shots','cover','stamps','crossings','ferries','writes'):
        totals[key] = round(sum(r[key] for r in rows), 2)
    return dict(schema=1, route='Aurora Post', sites=list(SITES), **{k:spec[k] for k in
                ('editorBuild','editorSha256','editorExeSha256','runnerSha256')},
                method='Scripted Xbox buttons and movement with assisted camera turns at 30 Hz. No graphics or physical controller.',
                units='Seconds start after title selection. Metres start after the guardian. Cover is time in seconds. Totals use final runs except earlier attempts and defeats.',
                totals=totals, runs=rows)


def portable(value):
    data = (json.dumps(value, indent=2, allow_nan=False)+'\n').encode('ascii')
    check(not re.search(rb'(?i)[a-z]:[\\/]|/users/|/home/|\\\\|\.sav\b|userdir=|abslog=', data),
          'private data in portable report')
    return data


def write_report(path, data):
    if proof.existing(path):
        if path.read_bytes() == data:
            return
    temp = path.with_name(path.name+'.'+uuid.uuid4().hex+'.tmp')
    with temp.open('xb') as f:
        f.write(data)
        f.flush()
        os.fsync(f.fileno())
    temp.replace(path)


def audit(folder, ids, *, run=False, resume=False, stop=False, publish=False, compare=False):
    check(ids and ids==sorted(set(ids)) and 0<=ids[0]<=ids[-1]<60, 'invalid hero selection')
    complete = len(ids)==60
    check(not (publish or compare) or (complete and not run), 'publishing requires a full --check')
    check(not resume or run, '--resume needs --run')
    spec = inputs()
    fresh = run and not resume
    folder = run_directory(folder, fresh)
    with lock(folder, fresh):
        identity = register(folder, spec, fresh)
        rows, failed = [], []
        for hero in ids:
            row = spec['roster'][hero]
            start = time.monotonic()
            try:
                result = history(row, folder, identity, spec['editorBuild'], run=run)
                rows.append(result)
                print('PASS', hero, row['operator'], row['role'], result['seconds'], 's', result['metres'], 'm',
                      result['kills'], 'kills', result['deaths'], 'defeats', result['shots'], 'shots',
                      result['cover'], 's cover', len(result['earlier']), 'earlier',
                      round(time.monotonic()-start,2), 's wall', flush=True)
            except (ValueError, OSError, LookupError, TypeError) as error:
                failed.append(hero)
                print('FAIL', hero, row['operator'], row['role'], error, flush=True)
                if stop:
                    break
            if run:
                check(crew.digest(crew.DLL)==spec['editorSha256'], 'editor module changed during run')
        check(inputs()==spec, 'build or verifier changed during run')
        check(not failed and len(rows)==len(ids), f'{len(rows)} verified, failed heroes {failed}')
        if not complete:
            print('PASS',len(rows),'selected journeys. Full report not generated.')
            return rows
        result = summary(spec,rows)
        data = portable(result)
        local = folder/'AuroraTrips.json'
        if run and not proof.existing(local):
            write_report(local,data)
        check(crew.proof_file(folder,local.name).read_bytes()==data, 'local summary differs from logs')
        if publish:
            write_report(PUBLIC,data)
        if publish or compare:
            check(proof.plain(PUBLIC).st_size == len(data) and PUBLIC.read_bytes()==data,
                  'portable report differs from logs')
        print('PASS Aurora Post',json.dumps(result['totals'],sort_keys=True),flush=True)
        return result


def main():
    parser = argparse.ArgumentParser(description=__doc__,formatter_class=argparse.RawDescriptionHelpFormatter)
    operation = parser.add_mutually_exclusive_group()
    operation.add_argument('--run', action='store_true', help='start one Unreal editor per unverified hero')
    operation.add_argument('--check', action='store_true', help='audit without launching or modifying evidence')
    parser.add_argument('--out',type=Path,help='evidence directory below Saved')
    parser.add_argument('--only',help='comma-separated operator IDs, 0 through 59')
    parser.add_argument('--resume',action='store_true',help='verify existing evidence and continue in place')
    parser.add_argument('--stop',action='store_true',help='stop on the first failed operator')
    target = parser.add_mutually_exclusive_group()
    target.add_argument('--publish',action='store_true',help='publish the verified full report with --check')
    target.add_argument('--compare',action='store_true',help='check the portable report against the original run')
    args = parser.parse_args()
    ids = selection(args.only)
    if (args.publish or args.compare) and not args.check:
        parser.error('use --check with --publish or --compare')
    if args.resume and not args.run:
        parser.error('use --resume with --run')
    if not args.run and not args.check:
        plans = roster()
        for hero in ids:
            print(plans[hero])
        return
    if not args.out:
        parser.error('supply --out under Saved')
    audit(args.out,ids,run=args.run,resume=args.resume,stop=args.stop,
          publish=args.publish,compare=args.compare)


if __name__ == '__main__':
    try:
        main()
    except (ValueError,OSError,LookupError,TypeError) as exc:
        sys.exit('AuroraTrips FAIL '+str(exc))
