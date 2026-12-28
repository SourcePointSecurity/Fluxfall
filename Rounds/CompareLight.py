"""Compare UE development logs. Prints structural checks and optional frame pacing."""
import argparse
from pathlib import Path
import re

NAMES = 'Snow Relay Nimbus Core Plant Wall Copper Skyline Night Overlook'.split()

def read(path):
    text = Path(path).read_text(encoding='utf-8-sig', errors='replace')
    passed = re.findall(r'FluxLight complete PASS mask=(\d) shots=10\b', text)
    if len(passed) != 1 or 'FluxLight complete FAIL' in text:
        raise SystemExit(f'{path} requires one clean, complete trial')
    mask = int(passed[0])
    def records(tag):
        rows = {}
        for match in re.finditer(r'FluxLight ' + tag + r' mask=(\d) (.+)', text):
            row = dict(re.findall(r'(\w+)=([\w.]+)', match[2]))
            if int(match[1]) != mask or row['shot'] in rows:
                raise SystemExit(f'{path} contains mixed or repeated trials')
            rows[row['shot']] = row
        return rows
    counts, timing = records('count'), records('wallMs')
    if list(counts) != NAMES or timing and list(timing) != NAMES:
        raise SystemExit(f'{path} unexpected counts or timing series')
    cameras = re.findall(r'FluxLight shot Light\d(\w+) save=\d (eye=.+? bots=\d+)', text)
    if [key for key, _ in cameras] != NAMES:
        raise SystemExit(f'{path} incomplete camera series')
    return mask, counts, timing, dict(cameras)

def compare(original, candidate):
    zero, a, ta, ca = original
    mask, b, tb, cb = read(candidate)
    if zero != 0 or not mask or bool(ta) != bool(tb):
        raise SystemExit('Use mask 0 followed by nonzero masks in the same profiling mode')
    issues = []
    same = 'wave seed biome rectangles sites layout solids instances shadowBatches procSections procFaces lights points plantVertices'.split()
    print(f'{candidate}  mask {mask}  deltas versus original')
    for name in NAMES:
        left, right = a[name], b[name]
        def change(key):
            return int(right[key]) - int(left[key])
        for key in same:
            if left[key] != right[key]:
                issues.append(f'{name} {key} {left[key]} -> {right[key]}')
        if ca[name] != cb[name]:
            issues.append(f'{name} unmatched camera or opponent count')
        if not 0 <= change('batches') <= (5 if mask & 1 else 0):
            issues.append(f'{name} batch limit')
        if not 0 <= change('uniqueISM') <= (2 if mask & 1 else 0):
            issues.append(f'{name} material limit')
        if int(left['original']) != int(right['sheet' if mask & 2 else 'original']):
            issues.append(f'{name} material coverage changed')
        if change('signal') != change('batches'):
            issues.append(f'{name} unexpected non-signal batch change')
        if name == 'Nimbus' and mask & 1 and change('uniqueISM') < 1:
            issues.append('Nimbus missing passive emitter bindings')
        times = ''
        if ta:
            times = '   wall ms ' + ' '.join(f'{k} {float(tb[name][k])-float(ta[name][k]):+.3f}' for k in ('p50','p95','p99'))
        print(f"{name:10} batches {change('batches'):+d}  ISM materials {change('uniqueISM'):+d}{times}")
    if issues:
        raise SystemExit('\n'.join(issues))
    print('PASS matched layouts, cameras, scene counts and material coverage')

if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('baseline')
    ap.add_argument('variants', nargs='+')
    args = ap.parse_args()
    original = read(args.baseline)
    for path in args.variants:
        compare(original, path)
