"""Build the first-sector field guide data without starting Unreal.

Use --draft for a development copy with null results for unfinished runs.
Use --tours R0 R1 R2 to require every verified run from the current build.
The JSON contains only native display fields and a short numeric scorecard.
"""
import argparse
import hashlib
import json
import math
import os
import re
import tempfile
from pathlib import Path

import CrewTours as tours
from ReleaseChecks import check

ROOT = tours.ROOT
DRAFT_DIRS = tuple(ROOT/'Saved'/'Release14'/f'ToursFinalR{i}' for i in range(3))
COUNTS = ('kills', 'level', 'earned', 'casts', 'signatures', 'shots', 'armor', 'parts')
LABELS = ('role', 'operator', 'action', 'detail', 'signature', 'district')


def planner(page, declaration):
    # These tables precede the inline portraits and films. Never load or
    # evaluate the planner scripts, or copy their media into the guide.
    with (ROOT/'Previews'/page).open('r', encoding='utf-8-sig') as f:
        source = f.read(512 * 1024 if page == 'Crew.html' else -1)
    _, found, data = source.partition(declaration)
    check(found, 'missing registry in '+page)
    return json.JSONDecoder().raw_decode(data.lstrip())[0]


def registry(draft=False):
    """Read the live C++ tables and check the IDs used by both planner links."""
    def source(file):
        return (ROOT/'Source'/'Flux'/file).read_text('utf-8-sig')

    header = source('Hero.h')
    def hero_table(key):
        chunk = header.split('* '+key+'(int H)', 1)[1].split('};', 1)[0]
        return re.findall(r'TEXT\("([^"]+)"\)', chunk)

    heroes, powers = hero_table('Name'), hero_table('Power')
    crew = planner('Crew.html', 'const crew=')
    size=len(crew)
    check(len(heroes) == len(set(heroes)) == len(powers) == tours.OPERATORS and
          size==tours.OPERATORS and
          heroes[:size] == [h['name'] for h in crew] and powers[:size] == [h['power'] for h in crew],
          'operator registry mismatch')
    roster = source('VocationRules.h').split('FRole Roster[]={', 1)[1].split('};', 1)[0]
    roster = roster.replace('#include "VocationSeasRoster.inl"',source('VocationSeasRoster.inl'))
    roles = re.findall(r'\{\s*"([^"]+)","([^"]+)","([^"]+)","([^"]+)",\w+,0x([\da-fA-F]+),', roster)
    # The first Body node is the single point spent through the menu in
    # HarborRun. Verify both that choice and the corresponding base cast.
    tree=source('VocationTree.inl')+'\n'+source('VocationSeasTree.inl')
    roots = re.findall(r'\{"([^"]+)","[^"]+",\{\s*Body\("([^"]+)"',tree)
    actions = re.findall(r'^Power\("([^"]+)",\s*"([^"]+)",\s*"[^"]+",\s*F::\w+,T::(\w+),',
                         source('VocationArts.inl')+'\n'+source('VocationSeasArts.inl'), re.M)
    classes = planner('Classes.html', 'const data=')['roles']
    check(len(roles) == len(classes) == tours.CLASSES and len(roots) == len(actions) == tours.PATHS, 'class table size')
    for i, role in enumerate(classes):
        check(roles[i][:4] == (role['name'], role['power'], role['style'], role['summary']) and
              '#'+roles[i][4].lower() == role['color'].lower() and len(role['lanes']) == 3,
              f'class registry mismatch at {i}')
        for branch, lane in enumerate(role['lanes']):
            key = i*3 + branch
            cast = lane['cast']
            check(type(cast['id']) is int and cast['id'] == key and
                  roots[key] == (lane['name'], role['nodes'][branch]['name']) and
                  actions[key] == (cast['name'], cast['guide'], cast['tone']),
                  f'branch registry mismatch at {key}')
    bindings = ''.join(source('ProofroomUI.cpp').split())
    keys = re.findall(r'TEXT\("Y\+(LB|X|RB)/([456])"\)', bindings)
    check(keys == [('LB', '4'), ('X', '5'), ('RB', '6')] and 'LT+Y/3' in bindings, 'class bindings changed')
    return heroes, roles, actions


def display(spec, tables):
    heroes, roles, actions = tables
    i, hero, k = spec['id'], spec['hero'], spec['branch']
    role, signature = roles[i][:2]
    check(role == spec['role'], f'class {i} ID mismatch')
    action, detail = actions[3*i+k][:2]
    return dict(id=i, role=role, hero=hero, operator=heroes[hero], branch=k,
                action=action, detail=detail, signature=signature,
                mode=spec['mode'], district=spec['district'])


def score(report):
    # HarborRun uses the simulation clock for the winning attempt. The
    # equipment counters include duplicate rolls, not just new unlocks.
    clear, loot = report['clear'], report['loot']
    return dict(seconds=clear['time'], bossSeconds=report['duel']['active'],
                kills=clear['kills'], level=clear['level'], earned=report['earned'],
                casts=report['casts'], signatures=report['signatures'], shots=clear['shots'],
                armor=loot['armor'], parts=loot['parts'], deaths=clear['deaths'], previous=len(report['earlier']))


def verified(folder, rotation, roster, editor, runner, draft):
    """A marker is a completion signal only. Read and verify the original log."""
    if draft and not (folder/'CrewRun.json').exists():
        return {}
    metadata = tours.document(dict(format=1, editorSha256=editor, runnerSha256=runner,
                                   rotation=rotation, roster=roster))
    check(tours.proof_file(folder, 'CrewRun.json').read_bytes() == metadata,
          f'pass {rotation} build, runner or roster mismatch')
    spec = hashlib.sha256(metadata).hexdigest()
    reports = {}
    for row in roster:
        name = tours.label(row)
        if draft and not (folder/(name+'.pass.json')).exists():
            continue
        log = tours.proof_file(folder, name+'.log')
        marker = tours.proof_file(folder, name+'.pass.json')
        report = tours.verify(row, folder)
        check(marker.read_bytes() == tours.checkpoint(spec, log, report),
              f'pass {rotation} {name} checkpoint mismatch')
        reports[row['id']] = report
    # The producer publishes each marker before its summary. A draft may
    # cross that boundary during a read and still represent a valid subset.
    if not draft or (len(reports) == len(roster) and (folder/'CrewTours.json').exists()):
        summary = tours.document(dict(editorSha256=editor, runs=list(reports.values())))
        check(tours.proof_file(folder, 'CrewTours.json').read_bytes() == summary,
              f'pass {rotation} summary mismatch')
    return reports


def validate(data):
    """Check the serialized public schema independently of the private logs."""
    check(type(data) is dict and set(data) == {'draft', 'rows'} and type(data['draft']) is bool, 'guide fields')
    rows = data['rows']
    check(type(rows) is list and len(rows) == tours.PATHS, 'incorrect row count')
    tables = registry(data['draft'])
    passes = [tours.roster(rotation) for rotation in range(3)]
    for index, row in enumerate(rows):
        i, k = divmod(index, 3)
        # The test scheduler picks branch (class + rotation) modulo three.
        # Recover the exact scheduled operator, mode and district by action.
        expected = display(passes[(k-i) % 3][i], tables)
        check(type(row) is dict and set(row) == {'metrics', *expected}, 'guide row fields')
        check(all(type(row[k]) is int for k in ('id', 'hero', 'branch', 'mode')) and
              (row['id'], row['branch']) == (i, k), 'class and branch order')
        check(all(row[key] == value for key, value in expected.items()), f'wrong build for action {index}')
        check(all(re.fullmatch(r"[A-Za-z0-9 +%',.\-]{1,128}", row[k]) for k in LABELS),
              'unexpected guide text')
        m = row['metrics']
        if m is None and data['draft']:
            continue
        check(type(m) is dict and set(m) == {'seconds', 'bossSeconds', 'deaths','previous', *COUNTS}, 'missing or extra metrics')
        check(type(m['deaths']) is int and 0<=m['deaths']<=2 and
              type(m['previous']) is int and m['previous']>=0,'invalid attempt count')
        check(all(type(m[k]) is int and 0 < m[k] <= 2**31-1 for k in COUNTS), 'invalid score')
        check(8 <= m['level'] <= 1200 and m['shots'] > 20 and m['kills'] >= 185, 'missing combat or progression')
        check(all(type(m[k]) in (int, float) and math.isfinite(m[k]) for k in ('seconds', 'bossSeconds'))
              and 300 <= m['seconds'] <= 900 and 20 <= m['bossSeconds'] <= m['seconds'], 'invalid clock')
    for field, total in (('role',tours.CLASSES), ('signature',tours.CLASSES), ('action',tours.PATHS),
                         ('operator',tours.OPERATORS), ('district',18)):
        check(len({r[field] for r in rows}) == total, 'incomplete '+field)
    for i in range(tours.CLASSES):
        group = rows[3*i:3*i+3]
        check({r['mode'] for r in group} == {0, 1, 2} and len({r['hero'] for r in group}) == 3,
              f'incomplete class {i}')
    for hero in range(tours.OPERATORS):
        assignments = [r for r in rows if r['hero'] == hero]
        check(len(assignments) == 6 and
              all(len({r[k] for r in assignments}) == 6 for k in ('id', 'district')),
              f'missing or repeated class or district for operator {hero}')
        for key in ('branch', 'mode'):
            check(all(sum(r[key] == slot for r in assignments) == 2 for slot in range(3)),
                  f'uneven {key} for operator {hero}')


def assemble(folders, draft=False):
    tables = registry(draft)
    folders = [Path(p).resolve() for p in folders]
    check(len(folders) == len(set(folders)) == 3, 'provide three different tour directories')
    editor = tours.digest(tours.DLL) if not draft or tours.DLL.is_file() else None
    runner = tours.digest(Path(tours.__file__))
    rows, worlds, logs = [], set(), set()
    for rotation, folder in enumerate(folders):
        roster = tours.roster(rotation)
        reports = verified(folder, rotation, roster, editor, runner, draft) if editor else {}
        for spec in roster:
            worlds.add(spec['world'])
            report = reports.get(spec['id'])
            if report:
                for record in [report,*report['earlier']]:
                    check(record['sha256'] not in logs, 'duplicate playthrough')
                    logs.add(record['sha256'])
            rows.append(dict(**display(spec, tables), metrics=score(report) if report else None))
    check(len(worlds) == tours.PATHS, 'missing independent starts')
    check(not editor or editor == tours.digest(tours.DLL), 'editor changed during verification')
    check(runner == tours.digest(Path(tours.__file__)), 'tour runner changed during verification')
    data = dict(draft=draft, rows=sorted(rows, key=lambda r:(r['id'], r['branch'])))
    validate(data)
    return data


def publish(path, data):
    payload = json.dumps(data, separators=(',', ':'), allow_nan=False).encode('utf-8') + b'\n'
    path.parent.mkdir(parents=True, exist_ok=True)
    f = tempfile.NamedTemporaryFile(dir=path.parent, prefix=path.name+'.', delete=False)
    tmp = Path(f.name)
    try:
        with f:
            f.write(payload)
            f.flush()
            os.fsync(f.fileno())
        validate(json.loads(tmp.read_bytes()))
        tmp.replace(path)
        check(path.read_bytes() == payload, 'written guide changed')
    finally:
        tmp.unlink(missing_ok=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument('--draft', action='store_true')
    mode.add_argument('--tours', type=Path, nargs=3, metavar=('R0', 'R1', 'R2'))
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    folders = [p.resolve() for p in (args.tours or DRAFT_DIRS)]
    dest = args.output.resolve()
    if dest.suffix.lower() != '.json' or args.output.is_symlink() or any(p in dest.parents for p in folders):
        parser.error('choose a JSON output outside the tour directories')
    if args.draft and (ROOT/'Saved').resolve() not in dest.parents:
        parser.error('use a separate draft file, leaving OpeningStudy.json for verified results')
    try:
        data = assemble(folders, args.draft)
        publish(dest, data)
    except (OSError, ValueError, LookupError, TypeError) as exc:
        parser.error(str(exc))
    count = sum(row['metrics'] is not None for row in data['rows'])
    print('DRAFT' if args.draft else 'PASS', f'{count}/{tours.PATHS} verified results across {tours.CLASSES} classes and {tours.OPERATORS} operators')


if __name__ == '__main__':
    main()
