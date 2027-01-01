"""Re-read private frame logs. Publish statistics for all five modes without local paths.

Run after FrameReview, passing the Review-*.json paths in any order.
    python -B Rounds/FrameTable.py --publish Saved/FrameReviews/Review-...json ...
Pass --check with the original paths to compare the raw traces to the portable table.
No arguments inspects only the portable table and its source scripts.
"""
from pathlib import Path
import argparse, hashlib, json, re, sys
import FrameReview as review

TABLE=Path(__file__).with_suffix('.json')
NEEDED={(1080,'Auto60'),(1440,'Auto60'),(1440,'Detail')}
GROUPS={'all':'whole trial','play':'continuous play','contact':'encounters','crowd':'three or more active'}


def require(ok,why):
    if not ok:raise ValueError(why)


def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()


def pack(value):
    return (json.dumps(value,sort_keys=True,indent=2,allow_nan=False)+'\n').encode('ascii')


def launches(text,mode,w,h,q,adapter,base):
    """Look independently at what was run. A report name is not evidence of a setting."""
    commands=re.findall(r'(?m)^LogInit: Command Line: (.+)$',text)
    require(len(commands)==1,'ambiguous profiler command')
    launch=commands[0].rstrip()
    expected=['-game','-Multiprocess','-NoGamepad','-DisablePlugins=XInputDevice','-unattended','-NoSplash',
              '-UseFixedTimeStep','-FPS=30','-windowed',f'-ResX={w}',f'-ResY={h}','-RenderOffscreen',
              '-NoVSync','-NoSound','-NoLiveCoding','-FluxTrial',*review.routes[mode][2].split(),
              f'-graphicsadapter={adapter}','-FluxPlayMetrics','-FluxAperture','-FluxGrade=2','-FluxEdges=3']
    if q!='Detail':expected.append('-FluxAutoScale='+q.removeprefix('Auto'))
    for k,v in (('abslog',str(base/'Trace.log')),('UserDir',base.as_posix()+'/')):
        checked=launch.replace(f'-{k}="{v}"',f'-{k}={v}')
        arg='-'+k+'='+v
        require(checked.count(arg)==1,'wrong profile or log')
        launch=checked.replace(arg,'')
    flags=[k for k in launch.split() if not k.startswith('-ini:EditorPerProjectUserSettings:')]
    require(sorted(flags)==sorted(expected),'mismatched preset or scenario '+mode)
    require('LogExit: Exiting.' in text and 'Log file closed,' in text and ': Error:' not in text,'bad profiler exit')
    adapters=re.findall(r'LogD3D12RHI: Chosen D3D12 Adapter Id = (\d+)',text)
    require(adapters==[str(adapter)],'incorrect graphics adapter')
    names=re.findall(r'LogRHI: RHI Adapter Info:[^\r\n]*\n[^\r\n]*?LogRHI: +Name: ([^\r\n]+)',text)
    require(len(names)==1 and re.fullmatch(r'[A-Za-z0-9 .+()_-]{3,96}',names[0]),'ambiguous GPU model')
    return names[0]


def metrics(s):
    if not s:return {'ticks':0}
    elapsed=s['intervalMs']
    return dict(ticks=s['samples'],peak=s['enemiesMax'],over33=s['over33ms'],over50=s['over50ms'],
                median=elapsed['p50'],p95=elapsed['p95'],p99=elapsed['p99'],missing=elapsed['missing'],
                gpuMedian=s['gpuMs']['p50'],missingGpu=s['gpuMs']['missing'],
                calls=s['drawCalls']['p50'],trianglesAndOtherPrimitives=s['primitives']['p50'],
                dynamic=s.get('renderScale'))


def collect(paths):
    scripts=review.provenance()
    seen=set()
    cards=set()
    rows=[]
    for file in paths:
        f=file.resolve(strict=True)
        require(f.parent==review.OUT and f.stem.startswith('Review-') and f.suffix=='.json','expected a review')
        batch=json.loads(f.read_text('utf-8'))
        w,h,q=batch['width'],batch['height'],batch['quality']
        require(q in ('Auto60','Auto90','Auto120','Detail') and w==h*16//9 and h in (720,900,1080,1440,2160),
                'expected Detail with default or automatic render scale')
        require(batch['sources']==scripts and batch['complete'] is True and
                all(batch[k] is False for k in ('classicCourt','classicMesh','classicHost')),
                'different module, script or incomplete preset')
        modeRows=[]
        require(len(batch['replays'])==len(review.MODES),'incomplete replay set')
        for row in batch['replays']:
            mode=row['mode']
            require(mode in review.MODES and re.fullmatch(r'[A-Za-z0-9-]{10,100}',row['trace']),'unsafe trace')
            base=review.OUT/row['trace']
            log=base/'Trace.log'
            require(base.name.startswith(f'{mode}-{w}x{h}-30-{q}-') and log.resolve(strict=True)==log and
                    log not in seen and log.stat().st_mtime_ns>=review.DLL.stat().st_mtime_ns,
                    'stale, wrong or repeated trace')
            seen.add(log)
            text=log.read_text('utf-8-sig',errors='replace')
            cards.add(launches(text,mode,w,h,q,batch['adapter'],base))
            r=review.inspect(log,mode,w,h,q)
            require(row==dict(trace=base.name,**r),'reported timing disagrees with trace')
            modeRows.append(dict(mode=mode,traceSha256=r['traceSHA256'],
                         **{k:metrics(r['groups'].get(v)) for k,v in GROUPS.items()}))
        rows.append(dict(width=w,height=h,preset=q,modes=sorted(modeRows,key=lambda x:review.MODES.index(x['mode']))))
    require(len(cards)==1 and review.provenance()==scripts,'changed graphics adapter or build')
    result=dict(gpu=cards.pop(),sourceSha256=scripts,measurements=sorted(rows,key=lambda row:(row['height'],row['preset'])))
    validate(result)
    return result


def validate(data):
    require(re.fullmatch(r'[A-Za-z0-9 .+()_-]{3,96}',data['gpu']),'unexpected graphics model')
    sources=data['sourceSha256']
    require(set(sources)=={'UnrealEditor-Flux.dll','FrameReview.py','ProfileCampaign.ps1','RecordTake.py','PlayMetrics.py'},
            'unexpected profiler inputs')
    for name,value in sources.items():
        require(re.fullmatch('[0-9a-f]{64}',value),'invalid profile hash')
        if not name.endswith('.dll'):require(sha(TABLE.parent/name)==value,'different profiler script '+name)
    shots=set()
    presets=set()
    for b in data['measurements']:
        key=(b['height'],b['preset'])
        require(b['width']==key[0]*16//9 and key not in presets and key[0] in (720,900,1080,1440,2160) and
                key[1] in ('Auto60','Auto90','Auto120','Detail'),'wrong preset')
        presets.add(key)
        require([m['mode'] for m in b['modes']]==list(review.MODES),'incomplete mode table')
        for m in b['modes']:
            digest=m['traceSha256']
            require(digest not in shots and re.fullmatch('[0-9a-f]{64}',digest),'stale or duplicate trace')
            shots.add(digest)
            require(m['all']['ticks']>=m['play']['ticks']>=m['contact']['ticks']>=90 and
                    m['contact']['ticks']>=m['crowd']['ticks']>=(0 if m['mode']=='Outlands' else 90),
                    'incomplete encounter sample')
            for name in GROUPS:
                a=m[name]
                if not a['ticks']:continue
                require(0<=a['over50']<=a['over33']<=a['ticks'] and
                        0<a['median']<=a['p95']<=a['p99'] and a['calls']>0 and a['peak']>=0 and
                        (name=='all' or a['missing']==0),'invalid intervals')
                d=a['dynamic']
                if d:require(0<d['samples']<=a['ticks'] and 0<d['low']<=d['median']<=d['high']<=101,'scale range')
    require(NEEDED<=presets,'include at least 1080 and 1440 Auto 60 and 1440 Detail')
    return len(shots)


def summary(data):
    """Player-facing table. Include peaks during transitions separately."""
    lines=['## Render timing','',
           f'These measurements come from Unreal Editor on one {data["gpu"]}. The replay uses a fixed '
           '30 Hz simulation, with rendering offscreen, no VSync and no sound. It measures real time '
           'between ticks. The Windows game may perform differently.','',
           'All runs use Detail lighting and TSR. Auto is a requested rendering budget. The scale column '
           'shows the lowest and highest internal resolution estimates. Each percentage applies to width '
           'and height. With Auto off, Unreal uses the default scale and the replay records no dynamic samples.','',
           'The middle and 95th percentile times exclude menus and the first 30 ticks after each '
           'state or sector change. For example, a 95th percentile of 12 ms means 95% of the sampled '
           'intervals took 12 ms or less. The last column includes transitions and menus.','',
           '| Output | Scale setting | Mode | Observed scale | Play ticks | Ticks with enemies | Median | 95th | Over 50 ms in play | Over 50 ms overall |',
           '|---|---|---|---|---:|---:|---:|---:|---:|---:|']
    for b in data['measurements']:
        caption='Auto off' if b['preset']=='Detail' else b['preset'].replace('Auto','Auto ')
        for m in b['modes']:
            a=m['play']
            d=a['dynamic']
            span='No dynamic samples' if caption=='Auto off' else 'Unavailable'
            if d:span=f'{d["low"]}–{d["high"]}%' if d['low']!=d['high'] else f'{d["low"]}%'
            lines.append(f'| {b["width"]} × {b["height"]} | {caption} | {m["mode"]} | {span} | {a["ticks"]:,} | '
                         f'{m["contact"]["ticks"]:,} | {a["median"]:.2f} ms | {a["p95"]:.2f} ms | '
                         f'{a["over50"]} | {m["all"]["over50"]} |')
    lines+=['','The five-stop Outlands route includes long walks between fights. The Lifeline replay '
            'runs through the first extraction. The other three runs cover the opening sector, '
            'including the boss. Combat, travel and loading make different demands on the renderer. '
            'These samples cannot predict a sustained frame rate on your machine.','']
    return lines


def panel(data):
    """Small offline comparison for the release notes, with no profile info."""
    from html import escape
    validate(data)
    source=TABLE.with_suffix('.html.in').read_text('utf-8')
    choices=[]
    for b in data['measurements']:
        setting='Auto off' if b['preset']=='Detail' else b['preset'].replace('Auto','Auto ')
        choices.append(f'<option>{b["width"]} × {b["height"]} · {setting}</option>')
    args={'CARD':escape(data['gpu']),'SIZES':''.join(choices),
          'MEASURES':json.dumps(data['measurements'],separators=(',',':'),allow_nan=False).replace('<',r'\u003c')}
    return re.sub(r'%%([A-Z]+)%%',lambda m:args[m[1]],source)


def published():
    raw=TABLE.read_bytes()
    result=json.loads(raw)
    require(pack(result)==raw,'changed portable profile table')
    size=validate(result)
    print('PASS',size,'complete timing traces across',len(result['measurements']),'presets')
    return result


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    mode=cli.add_mutually_exclusive_group()
    mode.add_argument('--check',action='store_true')
    mode.add_argument('--publish',action='store_true')
    cli.add_argument('files',nargs='*',type=Path)
    args=cli.parse_args()
    if args.files or args.check or args.publish:
        require(args.files,'supply original Review files')
        data=collect(args.files)
        if args.publish:
            pending=TABLE.with_suffix('.json.new')
            with pending.open('xb') as f:f.write(pack(data))
            pending.replace(TABLE)
        if args.publish or args.check:
            require(data==published(),'private and public table disagree')
    else:
        data=published()
    print('\n'.join(summary(data)))


if __name__=='__main__':
    if not __debug__:sys.exit('Run without -O to preserve validation')
    main()
