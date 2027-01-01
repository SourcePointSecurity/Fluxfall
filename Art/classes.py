"""Build Rounds/ClassTalentProbe.cpp and Rounds/ClassArtProbe.cpp as C++20 first.
On Windows, Rounds/ClassPlanner.cmd can compile both probes and run this script.
Run after CallingMarks.py and CallingGlyphs.py. This page never opens a save.
"""
from __future__ import annotations
import argparse
import base64
import ClassesCinema
import json
import re
from pathlib import Path
import subprocess
from functools import lru_cache
from HighSeas import BOOK
from HighSeasForge import drafts

ART = Path(__file__).resolve().parent
ROOT = ART.parent
OUT = ROOT / 'Previews' / 'Classes.html'
BINARY = ROOT / 'Saved' / 'HighSeas' / 'ClassPlanner' / 'ClassTalentProbe.exe'
MOMENTS = ROOT / 'Source' / 'Flux' / 'SignatureMoments.h'


def gear_labels():
    """Read actual order and labels, including every melee family."""
    def table(filename, anchor):
        text = (ROOT / 'Source/Flux' / filename).read_text(encoding='utf-8-sig')
        chunk = text.split(anchor, 1)[1].split('};', 1)[0]
        return re.findall(r'TEXT\("([^"]+)"\)', chunk)
    edges = table('EdgeCatalog.cpp','const TCHAR* Family(int Index)')
    spells = table('SpellProgress.cpp','const TCHAR* Names[]=')
    plates = table('Armor.cpp','const TCHAR* FFluxArmor::Name(int32 Id)')
    assert len(edges) == 30 and len(spells) == 8 and len(plates) == 10
    return edges,spells,plates


def catalog(exe: Path):
    if not exe.is_file():
        raise SystemExit('Build Rounds/ClassTalentProbe.cpp with Source/Flux on the include path. Pass --probe PATH.')
    raw = subprocess.check_output([exe.resolve(), '--catalog'], encoding='ascii')
    rows, levels, stats, roles, ranks = [], [], [None], [], []
    edges, spells, plates = gear_labels()
    version = manual = studio = None
    routes = []
    for line in raw.splitlines():
        key, *parts = line.split('\t')
        if key == 'version':
            version, = parts
        elif key == 'studio':
            original, hz, frames, cue, size, *sheets = parts
            studio = dict(original=int(original), hz=int(hz), frames=int(frames),
                          cue=int(cue), size=int(size), sheets=sheets)
        elif key == 'affinity':
            damage, armor, *crest = map(int, parts)
            assert len(crest) == 5 and crest[0] == crest[1] == 0
            ranks[-1].update(damage=damage, armor=armor, crest=crest)
        elif key == 'manual':
            steps, cap, first, second = map(int, parts)
            manual = dict(steps=steps, cap=cap, roots=[0, first, second])
        elif key == 'routes':
            budget, extra, *paths = parts
            assert divmod(len(routes), manual['cap']+1) == (int(budget)-1, int(extra))
            assert len(paths) == 3
            assert all(re.fullmatch('[0-5]{3}', v) and sum(map(int, v)) <= int(extra) for v in paths)
            routes.append(paths)
        elif key == 'row':
            cap, gate = map(int, parts)
            rows.append(dict(cap=cap, gate=gate))
        elif key == 'step':
            level, *paths = parts
            levels.append(dict(level=int(level), paths=paths))
        elif key == 'stat':
            limit, label = parts
            stats.append(dict(limit=int(limit), label=label))
        elif key == 'rank':
            n, xp, bonus, after, strength, echo, *points = map(int, parts)
            assert n == len(ranks) + 1 and len(points) == 20
            ranks.append(dict(rank=n, xp=xp, echo=echo, bonus=bonus, next=after, strength=strength, points=points))
        elif key == 'role':
            name, power, style, summary, base, color, wait, live = parts
            roles.append(dict(name=name, power=power, style=style, summary=summary,
                              base=int(base), color=f'#{int(color):06x}', wait=float(wait),
                              live=float(live), lanes=[], nodes=[]))
        elif key == 'kit':
            crest, primary, alt, plate, spell, partner, *families = parts
            assert len(set(families)) == 4
            roles[-1]['kit'] = dict(crest=crest, guns=[primary, alt], plate=plates[int(plate)],
                                    spells=[spells[int(spell)], spells[int(partner)]],
                                    melee=[edges[int(i)] for i in families])
        elif key == 'chain':
            first, second, gift, prompt, pattern, tone, beats, gap, pet, drive = parts
            assert all((first,second,gift,prompt,pattern,tone)) and 0 <= int(drive) < 23
            assert 1 <= int(beats) <= 5 and 0.1 < float(gap) < 1
            roles[-1]['chain'] = dict(first=first, then=second, gift=gift, prompt=prompt,
                pattern=pattern, tone=tone, beats=int(beats), gap=float(gap),
                pet=bool(int(pet)), drive=int(drive))
        elif key == 'lane':
            name, idea = parts
            roles[-1]['lanes'].append(dict(name=name, idea=idea))
        elif key == 'node':
            name, label, axis, a, b, low, high, first, then, delay = parts
            roles[-1]['nodes'].append(dict(name=name, label=label, axis=int(axis), values=[0, int(a), int(b)],
                                           effects=[low, high] if high else [low], first=first,
                                           then=then, delay=int(delay)/10))
        else:
            raise ValueError(f'Unknown native planner record {key}')
    assert version == '4' and len(ranks) == 30 and manual == dict(steps=5, cap=10, roots=[0,2,4])
    assert len(routes) == 220 and [r['echo'] for r in ranks] == [n//3 for n in range(1,31)]
    manual['routes'] = routes
    assert (len(rows), len(levels), len(stats), len(roles)) == (6, 20, 10, 120)
    assert studio == dict(original=23, hz=18, frames=84, cue=45, size=24,
                          sheets=['Origins','Elements','Weapons','Allies and craft','High Seas'])
    assert len(roles) == studio['size'] * len(studio['sheets'])
    assert all('kit' in r and ('chain' in r) == (i >= studio['original']) for i,r in enumerate(roles))
    assert len({r['chain']['pattern'] for r in roles if 'chain' in r}) == 14
    assert all('damage' in r and 'armor' in r and 'crest' in r for r in ranks)
    assert {k for r in roles for k in r['kit']['melee']} == set(edges)
    assert all(len(role['lanes']) == 3 and len(role['nodes']) == 18 for role in roles)
    assert len({s['name'] for r in roles for s in r['nodes']}) == 2160
    assert sum(len(s['effects']) for r in roles for s in r['nodes']) == 3600
    for i, step in enumerate(levels):
        assert len(step['paths']) == 3
        assert all(len(p) == 18 and sum(map(int,p)) == i+1 for p in step['paths'])
    return dict(rows=rows, levels=levels, stats=stats, roles=roles, ranks=ranks, manual=manual, studio=studio)


def signature_highlights(roles):
    """Read the exact native captions. A reordered or incomplete import is a build error."""
    source = MOMENTS.read_text(encoding='utf-8-sig')
    source = source.replace('#include "VocationSeasMoments.inl"',
                            MOMENTS.with_name('VocationSeasMoments.inl').read_text(encoding='ascii'))
    block = re.search(r'\bHighlights\s*\[\s*\]\s*=\s*\{(.*?)\}\s*;', source, re.S)
    if not block:
        raise ValueError(f'No Highlights array in {MOMENTS}')
    entries = re.findall(r'\{\s*FluxClasses::(\w+)\s*,\s*(\d+)\s*,\s*("(?:[^"\\]|\\.)*")\s*\}',block[1])
    if len(entries) != len(roles):
        raise ValueError(f'Expected {len(roles)} signature captions in {MOMENTS}, got {len(entries)}')
    for role, (name, frame, raw) in zip(roles,entries):
        caption = json.loads(raw)
        if name != role['name'] or not 2 <= int(frame) < 83 or not caption.strip():
            raise ValueError(f'Invalid signature highlight for {role["name"]} in {MOMENTS}')
        if 'chain' in role:
            assert caption == role['chain']['prompt'] and int(frame) == 45
        role['highlight'] = dict(frame=int(frame),caption=caption)


@lru_cache(maxsize=1)
def sea_symbols():
    """Use the actual manufacturing outlines for both atlas and offline viewer."""
    icons=[]
    for idx,name,_,layers,colors in drafts():
        pieces=[]
        for paint,points,edge in layers:
            coords=' '.join(f'{x:.2f},{y:.2f}' for x,y in points)
            tint='#%02x%02x%02x'%colors[paint]
            pieces.append(f'<polygon fill="{tint}" points="{coords}" stroke="#08101d" stroke-width="{2*edge:.2f}" stroke-linejoin="round" paint-order="stroke"/>')
        icons.append((name if idx<288 else str(idx),''.join(pieces)))
    assert len(icons)==96
    return icons


def marks(roles):
    # Keep the same vector enamel artwork as the game without re-rasterizing it.
    art = (ART/'CallingMarks.svg').read_text(encoding='utf8')
    groups = re.findall(r'<g [^>]*id="(\w+)">([\s\S]*?)</g>', art)
    groups.extend(sea_symbols()[:24])
    assert [name for name, _ in groups] == [r['name'] for r in roles]
    plates = []
    for i, (_, shapes) in enumerate(groups):
        assert re.fullmatch(r'(\s*<polygon [^>]+/>)+\s*', shapes)
        plates.append(f'<symbol id="crest{i}" viewBox="0 0 128 128">{shapes}</symbol>')
    return '\n'.join(plates)


def powers(exe: Path, roles):
    if not exe.is_file():
        raise SystemExit('Build Rounds/ClassArtProbe.cpp with Source/Flux on the include path. Pass --arts PATH.')
    raw = subprocess.check_output([exe.resolve(), '--catalog'], encoding='ascii')
    artist = (ROOT/'Rounds/CallingArts.tsv').read_text(encoding='utf8').splitlines()[1:]
    assert len(artist) == 288
    art = (ART/'CallingGlyphs.svg').read_text(encoding='utf8')
    groups = re.findall(r'<g id="power-(\d+)" transform="translate\(\d+ \d+\)">([\s\S]*?)</g>', art)
    groups.extend(sea_symbols()[24:])
    assert [int(key) for key, _ in groups] == list(range(360))
    symbols = []
    badges = (ART/'CastActions.svg').read_text(encoding='utf8')
    fragments = re.findall(r'<g id="action-(\d+)" transform="translate\(\d+ \d+\)"><title>[^<]+</title>([\s\S]*?)</g>', badges)
    assert [int(key) for key, _ in fragments] == list(range(1,25))
    for key, shapes in fragments:
        assert re.fullmatch(r'(\s*<polygon [^>]+/>)+\s*', shapes)
        symbols.append(f'<symbol id="action{int(key)}" viewBox="0 0 128 128">{shapes}</symbol>')
    count = row = 0
    for line in raw.splitlines():
        kind, *parts = line.split('\t')
        if kind == 'art':
            index, role, lane, name, form, tone, motif, guide, hits, reach, radius, span, cd, scale, after = parts
            assert count == int(index) and (count == 0 or row == 6)
            source_form = {'Counter':'Retaliate', 'Bombardment':'Bombard'}.get(form, form)
            hero, col = divmod(count, 3)
            if count<288:
                assert [index, role, lane, name, source_form, tone, motif] == artist[count].split('\t')
            else:
                cls=BOOK[hero-96]
                rt=cls.routes[col]
                assert (role,lane,name,source_form,tone)==(cls.name,rt.name,rt.art,rt.form,rt.tone)
                assert motif.startswith(cls.motif+' ')
            assert role == roles[hero]['name'] and lane == roles[hero]['lanes'][col]['name']
            roles[hero]['lanes'][col]['cast'] = dict(id=count, name=name, form=form, tone=tone,
                guide=guide, hits=int(hits), reach=float(reach)/100, radius=float(radius)/100,
                span=float(span), cd=float(cd), scale=float(scale), after=after)
            lane_data = roles[hero]['lanes'][col]
            lane_data.update(forms=[], echoes=[])
            key, shapes = groups[count]
            assert re.fullmatch(r'(\s*<polygon [^>]+/>)+\s*', shapes)
            symbols.append(f'<symbol id="power{count}" viewBox="0 0 128 128">{shapes}</symbol>')
            count += 1
            row = 0
        elif kind == 'sequence':
            reply,move,finisher,end=parts
            assert (reply,finisher)==(rt.reply,rt.end) and move and end
            lane_data['sequence']=[dict(name=reply,effect=move),dict(name=finisher,effect=end)]
        elif kind == 'focus':
            n, name, first, second, action = parts
            assert int(n) == row*3 + col
            node = roles[hero]['nodes'][int(n)]
            assert node['name'] == name and first
            node['action'] = int(action)
            node['focus'] = [first, second] if second else [first]
            assert len(node['effects']) == len(node['focus'])
            row += 1
        elif kind == 'form':
            mode, name, form, tone, guide, hits, reach, radius, span, cd, scale = parts
            assert int(mode)==1+len(lane_data['forms'])
            assert form != lane_data['cast']['form'] and float(span) < float(cd)
            lane_data['forms'].append(dict(name=name, form=form, tone=tone, guide=guide,
                hits=int(hits), reach=float(reach)/100, radius=float(radius)/100, span=float(span),
                cd=float(cd), scale=float(scale)))
        elif kind == 'manual':
            step, name, guide, first_id, first, second_id, second, *lines = parts
            assert len(lane_data['echoes']) == int(step) and 0 < int(first_id) <= 24 and 0 < int(second_id) <= 24
            marks = [list(map(int,v.split(','))) for v in lines]
            assert len(marks) == 12 and all(len(v)==9 and 150<=v[6]<=350 for v in marks)
            lane_data['echoes'].append(dict(name=name, guide=guide, actions=[int(first_id),int(second_id)],
                                            effects=[first,second], ink=marks))
        else:
            raise ValueError(f'Unknown native art record {kind}')
    assert count == 360 and row == 6 and all('focus' in n for r in roles for n in r['nodes'])
    lanes = [lane for role in roles for lane in role['lanes']]
    assert len({e['name'] for lane in lanes for e in lane['forms']}) == 720
    assert len({e['name'] for lane in lanes for e in lane['echoes']}) == 1800
    assert len({e['name'] for lane in lanes for e in lane.get('sequence',[])}) == 144
    assert all((len(l['forms']),len(l['echoes'])) == (2,5) for l in lanes)
    return '\n'.join(symbols)


def render(exe: Path, arts: Path):
    data = catalog(exe)
    signature_highlights(data['roles'])
    page = (ART/'Classes.html.in').read_text(encoding='utf8')
    for part in ('js', 'css'):
        page = page.replace('%%'+part.upper()+'%%', (ART/f'Classes.{part}').read_text(encoding='utf8'))
    media = (ART/'ClassesMedia.js').read_text(encoding='utf8')
    renderer = (ART/'ClassesRehearsal.js').read_text(encoding='utf8')
    wasm = base64.b64encode(ClassesCinema.unpack()).decode('ascii')
    assert renderer.count('%%WASM%%') == 1
    roster = (ART/'ClassesRoster.js').read_text(encoding='utf8')
    page = page.replace('/* INSERT_CLASS_MEDIA */',renderer.replace('%%WASM%%',wasm)+'\n'+media+'\n'+roster)
    page = page.replace('%%MARKS%%', marks(data['roles'])+'\n'+powers(arts, data['roles']))
    page = page.replace('%%DATA%%', json.dumps(data, separators=(',',':')).replace('<',r'\u003c'))
    assert '%%' not in page
    return page.encode('utf8')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--probe', type=Path, default=BINARY)
    parser.add_argument('--arts', type=Path)
    parser.add_argument('--out', type=Path, default=OUT)
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    binary = render(args.probe, args.arts or args.probe.with_name('ClassArtProbe.exe'))
    if args.check:
        if args.out.read_bytes() != binary:
            raise SystemExit(f'Rebuild {args.out} with classes.py')
    else:
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_bytes(binary)
    print('Fluxfall class planner OK   120 classes   120 signature highlights   1080 forms   1800 echoes   3960 skills   5160 previews  ', len(binary), 'bytes')
