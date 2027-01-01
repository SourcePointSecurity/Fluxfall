"""Exercise live catalog data and controller feedback rules without hardware."""
from pathlib import Path
import argparse
import math
import os
import re
import subprocess
import tempfile
from LifelineCheck import SOURCE, compile_probe

PROBE = r"""
#include "ArsenalFeelAudit.h"
#include <cstdio>
struct FGun {
    const char* Name;
    int Model;
    float Power,Interval,Spread,Reload;
    int Mag,Pellets,Unlock;
};
#define TEXT(X) X
constexpr FGun Catalog[]={
@LIVE@
};
#undef TEXT
static_assert(sizeof(Catalog)/sizeof(*Catalog)==1400);
int main(){
    ArsenalFeel::FAudit A;
    bool Models[168]={};
    for(const auto& G:Catalog){
        if(G.Model<0||G.Model>=168||!A.Gun(G.Interval,G.Pellets)){
            std::printf("FAIL receiver %s (%s)\n",G.Name,A.Why);return 1;
        }
        Models[G.Model]=true;
    }
    for(bool Seen:Models)if(!Seen)return 2;
    if(!A.Verify()){std::printf("FAIL %s\n",A.Why);return 3;}
    std::printf("Feedback PASS families=168 guns=1400 melee=%d rounds=%d contacts=%d input=%d\n",
                EdgeLaw::Count,A.Guns,A.Blades,A.Inputs);
}
"""


def ensure(condition, message):
    if not condition:
        raise ValueError(message)


def read_budget(path, kind, baseline=None):
    raw = path.read_bytes()
    text = raw.decode('utf-16' if raw.startswith((b'\xff\xfe', b'\xfe\xff')) else 'utf-8-sig')
    label = 'Armature' if kind == 'blade' else 'Atelier'
    launches = re.findall(r'LogInit: Command Line: ([^\r\n]+)', text)
    ensure(len(launches) == 1, f'{path.name} needs a single launch')
    launch = launches[0]
    for flag in ('-NoGamepad', '-FluxTrial', '-FluxGearBudget', '-RenderOffscreen',
                 '-UseFixedTimeStep', '-DisablePlugins=XInputDevice'):
        ensure(flag in launch, f'{path.name} missing {flag}')
    ensure('Log file closed' in text and
           not any(term in text for term in ('Fatal error:', 'Assertion failed:', 'Ensure condition failed:',
                                              f'{label} complete FAIL')), f'{path.name} incomplete or failed')
    matches = re.findall(label + r' complete PASS ([^\r\n]+)', text)
    ensure(len(matches) == 1, f'{path.name} missing receipt')
    result = {key: int(num) for key, num in re.findall(r'(\w+)=(\d+)', matches[0])}
    size = result['items' if kind == 'blade' else 'models']
    ensure(size > 0, 'No items')
    if kind == 'blade':
        ensure(('-ClassicBladeDraw' in launch) == baseline, 'Wrong baseline switch')
        ensure(size % 12 == 0 and result['forms'] == size // 6 and result['ordinary'] == size * 4 // 3,
               'Unexpected number of attacks')
        ensure('Armature Rasp FANG PASS pet=14 tree=0' in text, 'Missing successful FANG melee contact')
    else:
        baseline = not result['shaded']
    stats = {}
    rows = re.findall('GearBudget ' + kind + r' metric=(\w+) ([^\r\n]+)', text)
    for name, line in rows:
        values = {k: float(v) for k, v in re.findall(r'(\w+)=(\S+)', line)}
        ensure(name not in stats and values['baseline'] == baseline, 'Repeated metric or mixed runs')
        n = values['samples']
        ensure(all(map(math.isfinite, values.values())) and n.is_integer() and
               0 <= values['medianMS'] <= values['p95MS'] <= values['peakMS'] and
               0 <= values['over30'] <= values['over60'] <= n, f'Invalid metric {name}')
        stats[name] = values
    need = {'frames', 'first', 'response'}
    if kind == 'blade':
        need.update(('prepare', 'repeat'))
        summary = re.findall(r'GearBudget blade draws=(\d+) baseline=(\d+) cancellations=(\d+) prepared=(\d+)', text)
        ensure(len(summary) == 1, 'Missing draw summary')
        total, mode, cancelled, warmed = map(int, summary[0])
        ensure((total, mode) == (size, baseline), 'Incorrect draw summary')
        ensure((not cancelled and not warmed) if baseline else (cancelled >= 1 and warmed >= size),
               'Incorrect cancellation or preparation evidence')
        ensure(stats['repeat']['samples'] == size * 7 // 12 and
               (stats['prepare']['samples'] == 0 if baseline else stats['prepare']['samples'] >= size),
               'Incomplete repeat or preparation timings')
    ensure(set(stats) == need and stats['frames']['samples'] >= size and
           stats['first']['samples'] == stats['response']['samples'] == size, 'Incomplete timing sample')
    for name, values in stats.items():
        count = int(values['samples'])
        if count:
            print(f"{path.name} {name:8s} n={count} median={values['medianMS']:.3f} ms "
                  f"p95={values['p95MS']:.3f} ms peak={values['peakMS']:.3f} ms "
                  f">16.7ms={values['over60'] / count:.2%} >33.3ms={values['over30'] / count:.2%}")
    settings = tuple(sorted(flag.casefold() for flag in launch.split()
                            if flag.startswith('-') and not flag.casefold().startswith(
                                ('-abslog=', '-userdir=', '-classicbladedraw'))))
    return settings, result, stats


def compare_blades(old, new):
    left, a, current = read_budget(old, 'blade', True)
    right, b, proposed = read_budget(new, 'blade', False)
    ensure(left == right, 'Launch options differ')
    for key in ('start', 'items', 'links', 'forms', 'ordinary', 'walls', 'echoes', 'layouts', 'views', 'shaded'):
        ensure(a[key] == b[key], f'Workload differs at {key}')
    for name in ('first', 'response', 'frames', 'repeat'):
        def delta(key):
            return proposed[name][key] - current[name][key]
        def rate(m):
            return m[name]['over30'] / m[name]['samples']
        print(f"{name:8s} delta median={delta('medianMS'):+.3f} ms p95={delta('p95MS'):+.3f} ms "
              f"peak={delta('peakMS'):+.3f} ms >33.3ms={rate(proposed)-rate(current):+.2%}")


def draw_parts(path, result, baseline=None, primer_pair=False):
    raw = path.read_bytes()
    text = raw.decode('utf-16' if raw.startswith((b'\xff\xfe', b'\xfe\xff')) else 'utf-8-sig')
    launch = re.search(r'LogInit: Command Line: ([^\r\n]+)', text)[1]
    classic = '-classicgundraw' in launch.lower().split()
    if baseline is not None:
        ensure(classic == baseline, 'Incorrect -ClassicGunDraw baseline')
    elif 'GearStage gun model=' not in text:
        return  # Historical logs predate per-stage timing.
    first = result['first']
    models = tuple(range(first, first + result['models']))

    def collect(marker, fields):
        items = {}
        for line in re.findall(marker + r' gun ([^\r\n]+)', text):
            values = {k: float(v) for k, v in re.findall(r'(\w+)=(\S+)', line)}
            model = values['model']
            if model not in models:
                continue  # Initial profile and restoration.
            ensure(model not in items and fields <= values.keys() and
                   all(math.isfinite(v) and v >= 0 for v in values.values()), f'Malformed {marker} {model}')
            ensure(values.get('baseline', classic) == classic, f'Unexpected mode in {marker} {model}')
            items[int(model)] = values
        ensure(tuple(items) == models, f'Missing or unordered {marker} records')
        return items

    stage = collect('GearStage', {'readMS', 'buildMS', 'coreMS', 'rigMS', 'dressMS', 'totalMS', 'cold', 'prepared'})
    equip = collect('GearEquip', {'bindMS', 'responseMS', 'nextTickMS'})
    trigger = collect('GearTrigger', {'rule', 'boosted', 'drawMS', 'setupMS', 'fireMS', 'simMS', 'cadenceMS'})
    if primer_pair:
        ensure(all("primerReady" in row and "dieReady" in row for row in stage.values()),
               'Need both material readiness counters')
        if '-classicgunprimer' not in launch.lower().split():
            ensure(any(row["primerReady"] for row in stage.values()), 'Sight enamel never became ready')
            print(f"  First sight ready at equip = {int(stage[first]['primerReady'])}")
    ready = 0
    for m in models:
        a, b, c = stage[m], equip[m], trigger[m]
        ready += a['prepared']
        ensure(abs(a['totalMS'] - sum(a[k] for k in ('coreMS', 'rigMS', 'dressMS'))) < .001 and
               a['readMS'] + a['buildMS'] <= a['totalMS'] + .001 and
               a['totalMS'] <= b['bindMS'] + .001, f'Bad component times for receiver {m}')
        ensure(abs(b['responseMS'] - b['bindMS'] - b['nextTickMS']) < .001, f'Bad equip time for {m}')
        ensure(c['cadenceMS'] >= 10 and 379 <= c['drawMS'] <= 381 and c['boosted'] in (0, 1) and
               c['setupMS'] >= 250, f'Bad fire request for receiver {m}')
    ensure(ready == 0 if classic else ready > 0, 'No evidence of the expected draw mode')
    print(f"{path.name} prepared {int(ready)} parts, {int(sum(v['cold'] for v in stage.values()))} synchronous reads")
    for tag, name, opt in (("dieReady", "Finish texture", "-classicgundie"),
                           ("primerReady", "Sight enamel", "-classicgunprimer")):
        if not any(tag in row for row in stage.values()):
            continue  # Historical samples did not measure this material.
        ensure(all(row.get(tag) in (0, 1) for row in stage.values()), f"Invalid {tag} status")
        warm = sum(int(row[tag]) for row in stage.values())
        ensure(not (classic or opt in launch.lower().split()) or warm == 0,
               "Classic draw retained a preview handle")
        print(f"  {name} ready at equip for {warm}/{len(stage)} receivers")
    spikes = {}
    for idx, component, duration in re.findall(
            r"GearHitch gun model=(\d+) part=([^\s]+) sectionMS=([^\s]+)", text):
        model, cost = int(idx), float(duration)
        if model not in models:
            continue
        ensure(model not in spikes and math.isfinite(cost) and 4 <= cost <= stage[model]["totalMS"] + .001,
               f"Invalid component timing {idx}")
        spikes[model] = (cost, component)
    if spikes:
        slow = sorted(spikes.values(), reverse=True)[:3]
        print("  Slowest components over 4 ms", ", ".join(f"{name} {ms:.3f} ms" for ms, name in slow))
    for data, keys in ((stage, ('readMS', 'buildMS', 'coreMS', 'rigMS', 'dressMS')),
                       (equip, ('bindMS', 'nextTickMS', 'responseMS')),
                       (trigger, ('setupMS', 'fireMS', 'simMS', 'cadenceMS'))):
        for key in keys:
            samples = sorted((record[key], m) for m, record in data.items())
            median = samples[math.ceil(len(samples) * .5) - 1][0]
            high = samples[math.ceil(len(samples) * .95) - 1][0]
            peak, item = samples[-1]
            print(f"  {key:11s} median={median:7.3f} p95={high:7.3f} peak={peak:7.3f} at model={item}")
    return equip, trigger


def compare_guns(old, new, primer=False):
    left, a, current = read_budget(old, 'gun')
    right, b, proposed = read_budget(new, 'gun')
    flag = '-classicgunprimer' if primer else '-classicgundraw'
    ensure(left.count(flag) == 1 and tuple(opt for opt in left if opt != flag) == right, 'Launch options differ')
    if primer:
        ensure(not set(right) & {'-classicgundraw', '-classicgundie', '-classicatelier', '-nosurfacefinish'},
               'Both material-only measurements need geometry and house previews')
    for key in ('first', 'models', 'shots', 'special', 'reloads', 'issued', 'settled', 'sweeps',
                'bounces', 'surfaces', 'views', 'shaded'):
        ensure(a[key] == b[key], f'Workload differs at {key}')
    old_draw, old_rt = draw_parts(old, a, not primer, primer)
    new_draw, new_rt = draw_parts(new, b, False, primer)
    for m in old_rt:
        for key in ('rule', 'boosted', 'drawMS', 'setupMS', 'simMS', 'cadenceMS'):
            ensure(old_rt[m][key] == new_rt[m][key], f'Model {m} changed simulated timing {key}')
    for name in ('first', 'response', 'frames'):
        for key in ('medianMS', 'p95MS', 'peakMS'):
            print(f"{name} {key} delta={proposed[name][key] - current[name][key]:+.3f} ms")
    first = a['first']
    for key in ('bindMS', 'responseMS'):
        print(f"Model {first} {key} {old_draw[first][key]:.3f} -> {new_draw[first][key]:.3f} ms")
        better = sum(new_draw[m][key] < old_draw[m][key] for m in old_draw)
        print(f'{key} improved for {better}/{len(old_draw)} receivers')


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--compare-blades', nargs=2, type=Path, metavar=('CLASSIC', 'PREPARED'),
                     help='Compare a matched pair of offscreen blade gameplay logs')
    cli.add_argument('--compare-guns', nargs=2, type=Path, metavar=('CLASSIC', 'PREPARED'),
                     help='Compare identical rendered Atelier campaigns with and without speculative reads')
    cli.add_argument('--compare-primer', nargs=2, type=Path, metavar=('NO_PRIMER', 'PREPARED'),
                     help='Compare matched previews differing only in sight enamel preloading')
    cli.add_argument('--gun-log', type=Path, help='Inspect an offscreen Atelier gameplay log')
    args = cli.parse_args()
    if args.compare_blades:
        compare_blades(*args.compare_blades)
    if args.compare_guns:
        compare_guns(*args.compare_guns)
    if args.compare_primer:
        compare_guns(*args.compare_primer, primer=True)
    if args.gun_log:
        _, result, _ = read_budget(args.gun_log, 'gun')
        draw_parts(args.gun_log, result)
    rows = (SOURCE / 'Progress.cpp').read_text(encoding='utf-8')
    catalog = rows.split('constexpr FFluxGun Catalog[] = {', 1)[1].split('};', 1)[0]
    with tempfile.TemporaryDirectory(prefix='flux-feedback-') as temp:
        build = Path(temp)
        src = build / 'feedback.cpp'
        src.write_text(PROBE.replace('@LIVE@', catalog), encoding='utf-8')
        out = build / ('feedback.exe' if os.name == 'nt' else 'feedback')
        compile_probe(build, src, out)
        subprocess.run([str(out)], check=True, cwd=build)


if __name__ == '__main__':
    main()
