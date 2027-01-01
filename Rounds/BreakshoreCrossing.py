"""Use the shipping arena, navigation and signature clocks in one standalone probe.

Run python -B Rounds/BreakshoreCrossing.py. All outputs stay in the project scratch
directory. This is a CPU simulation of navigation and timing, with no UE physics.

Use --log Saved/Verification/CrossingCheck.log to inspect the independent engine
replay. No executable is built or launched when reviewing an existing log.
"""
import argparse
from collections import defaultdict
from contextlib import redirect_stdout
from io import StringIO
from math import isclose, isfinite
from pathlib import Path
import os
import re
import shutil
import subprocess

HERE=Path(__file__).resolve().parent

def geometry():
    # Import the same deterministic geometry and math adapter as the Atlas.
    # Stop before VerifyFrontiers compiles or launches its own survey.
    path=HERE/'VerifyFrontiers.py'
    prefix,anchor,_=path.read_text(encoding='utf-8-sig').partition('with tempfile.TemporaryDirectory(dir=survey_scratch()')
    assert anchor, 'Check native survey hook'
    scope={'__name__':'crossing_geometry','__file__':str(path)}
    with redirect_stdout(StringIO()):
        exec(compile(prefix,str(path),'exec'),scope)
    main=scope['main']
    low=main.index('  FYard yard(')
    high=main.index('  for(auto i:nav.Blocked)memory=',low)
    # Keep assembly routines, current route selection, service passages,
    # route thresholds and solid style rules identical to the full survey.
    compile_map=main[low:high]
    assert all(s in compile_map for s in ('nav.MarkCover(t)','yard.Layout()','yard.Guideway()','yard.Perimeter()'))
    unit=scope['adapter']+scope['api']+scope['world']
    unit+='\nnamespace Galleria{void StationThresholds(void*,const FVector&,double,bool){}}\n'
    return scope,unit,compile_map

def build_source():
    scope,unit,compile_map=geometry()
    study=(HERE/'BreakshoreCrossingStudy.cpp').read_text(encoding='utf8')
    assert study.count('// ASSEMBLE MAP')==1
    # Reuse the actual candidate tests and random draw order. UE floor,
    # capsule and sight tests are left to the independent engine run.
    post=(scope['root']/'BreakshorePosts.cpp').read_text(encoding='utf-8-sig')
    first=post.index('    FBreadcrumbPath Path;')
    middle=post.index('        FHitResult Hit;',first)
    tail=post.index('        if(!Seat){',middle)
    end=post.index('    for(int Seat=0;Seat<2;++Seat){\n        const auto Foot=Site[Seat].Floor;',tail)
    search=post[first:middle]+post[tail:end]
    assert 'Path.Build(Nav' in search and 'J<144' in search
    search=search.replace('StandOff*Inward','Inward*StandOff').replace('Safe(Foot,-Radial,Seat)','Safe(Foot,Radial*(-1.),Seat)')
    study=study.replace('// SEARCH STATIONS',search)
    # Only the first 16 waves are sampled here. SummitSlot is guaranteed
    # inactive in this range and the campaign uses Encounter directly.
    campaign=scope['campaign']
    start=campaign[campaign.index(' inline int32 NextBoss'):campaign.index(' inline int32 Biome')]
    rotation=campaign[campaign.index(' inline constexpr int32 BossOrder'):campaign.index(' inline int32 Chapter')]
    unit+='\nnamespace CrossingDeck{\n'+start+rotation.replace('UE_ARRAY_COUNT(BossOrder)','int(sizeof(BossOrder)/sizeof(*BossOrder))').replace('Swap(','std::swap(')+'\n}\n'
    return scope['root'],unit+study.replace('// ASSEMBLE MAP',compile_map)

def run(stress=False):
    include,contents=build_source()
    run_study(include,contents,'BreakshoreTransfer' if stress else 'BreakshoreCrossing',
              'crossing',['--station-stress'] if stress else [])

def run_study(include,contents,scratch,name,flags):
    from VerifyMotion import environment
    root=include.parents[1].resolve()
    lab=(root/'Saved'/'Release14').resolve()
    target=(lab/scratch).resolve()
    if not lab.is_relative_to(root) or target.parent!=lab or not name.isidentifier():
        raise ValueError((target,name))
    target.mkdir(exist_ok=True,parents=True)
    env=dict(environment(),TEMP=str(target),TMP=str(target))
    source=target/(name+'.cpp')
    source.write_text(contents,encoding='utf8')
    if os.name=='nt':
        compiler=shutil.which('cl',path=env.get('Path',env.get('PATH')))
        program=target/(name+'.exe')
        args=[compiler,'/nologo','/std:c++20','/O2','/EHsc','/UNDEBUG','/I'+str(include),str(source)]
    else:
        program=target/name
        args=['c++','-std=c++20','-O2','-UNDEBUG','-I'+str(include),str(source),'-o',str(program)]
    subprocess.run(args,cwd=target,env=env,check=True)
    subprocess.run([str(program),*flags],cwd=target,env=env,check=True)

def need(test, message):
    if not test:
        raise ValueError(message)

def approx(a,b,what):
    need(isclose(a,b,rel_tol=0,abs_tol=.00035),f'{what} ({a} vs {b})')

def pairings():
    deck=(HERE.parent/'Source/Flux/BreakshoreCrossing.h').read_text(encoding='utf-8-sig')
    cards=re.findall(r'\{\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\}',deck)
    expected=[tuple(map(int,c)) for c in cards]
    need([p[0] for p in expected]==list(range(36,42)), 'unexpected rival list')
    return expected

def parse_fields(row):
    fields={}
    for key,val in re.findall(r'\b([A-Za-z][A-Za-z0-9]*)=([^\s]+)',row):
        need(key not in fields, f'duplicate {key} in {row}')
        if key in ('district','fresh'):
            fields[key]=row.split(key+'=',1)[1].strip()
            continue
        if key in ('trial','shot','counter'):
            fields[key]=val
            continue
        if key=='at':
            point=tuple(map(float,val.split(',')))
            need(len(point)==3 and all(map(isfinite,point)),f'invalid position {val}')
            fields[key]=point
            continue
        fields[key]=float(val) if '.' in val else int(val)
        need(isfinite(fields[key]),f'nonfinite {key}')
    return fields

def intervals(events,kind,arrive,down):
    """Match every attack to its release, allowing death during the last tell."""
    signature=kind=='cast'
    starts=events[kind]
    ends=events['release' if signature else 'endwind']
    gaps=[]
    need(len(ends)<=len(starts)<=len(ends)+1,f'{kind} unpaired events')
    for i,c in enumerate(starts):
        t=c['age']
        need(c['n']==i+1 and arrive<=t<=down and c['tell']>0,f'{kind} start {c}')
        gap=quiet=0
        if i:
            gap=t-starts[i-1]['age']
            quiet=t-ends[i-1]['age']
            need(gap>quiet>0,f'{kind} overlap')
            gaps.append(gap)
            if signature:
                approx(c['late'],t-ends[i-1]['ready'],'signature delay')
                need(c['late']>=-.0051,'signature before recovery')
        approx(c['gap'],gap,f'{kind} spacing')
        approx(c['quiet'],quiet,f'{kind} recovery')
        if i<len(ends):
            r=ends[i]
            need(r['n']==i+1 and t<r['age']<=down,f'{kind} release {r}')
            approx(r['span'],r['age']-t,f'{kind} duration')
            if signature:
                need(r['age']<r['ready'] and r['span']<=c['tell']+.056,'signature hold')
                need(r['counters']+r['evaded']+r['hits']==r['results']<=r['n'],'signature outcomes')
    return gaps

def read_replay(path,case):
    expected=pairings()
    if case:
        expected=[expected[case-1]]
    events=defaultdict(lambda:defaultdict(list))
    current=None
    seen=[]
    summary=[]
    for line in path.read_text(encoding='utf8',errors='replace').splitlines():
        need('Crossing FAIL' not in line and 'Crossing rejected' not in line,'trial reported failure')
        if 'FluxTiming trial=Crossing ' in line:
            row=parse_fields(line[line.index('FluxTiming trial=Crossing '):])
            need(row['mode']==current and row['shot']=='Duel','timing outside its fight')
            events[current][row['counter']].append(row)
            continue
        marker='LogTemp: Display: Crossing '
        if marker not in line:
            continue
        message=line.split(marker,1)[1]
        key=message.split()[0]
        row=parse_fields(message)
        if key in ('diagnostic','complete'):
            need(message.startswith(('diagnostic' if case else 'complete')+' PASS '),'wrong trial type')
            summary.append(row)
        else:
            if key=='start':
                current=row['id']
                seen.append(current)
            if key=='selector':
                need(all(row[k]==1 for k in ('profile','ledger','host','loadout','stamp','map','water')),
                     'failed campaign selector')
                need(row['selected']==row['expected']==row['id'] and row['plan']==row['sea'],
                     'wrong encounter identity or windlass stage')
            need(not summary and current==row['id'],'out-of-order fight')
            events[current][key].append(row)
    need(seen==[p[0] for p in expected] and len(summary)==1,'missing or duplicate run')
    final=summary[0]
    need(all(final[k]==len(expected) for k in ('duels','clears','rewards','repeats')),'incomplete coverage')
    need(final['writes']==0 and final['coasts']==sum(bool(c[4]) for c in expected),'profile or map count')
    need(0<final['elapsed']<295 and final['checks']>=1,'invalid run totals')
    totals=defaultdict(int)
    samples=0
    for rival,seed,plan,host,coast in expected:
        e=events[rival]
        def one(name):
            need(len(e[name])==1,f'{rival} missing or duplicate {name}')
            return e[name][0]
        start,tempo,field,result=map(one,('start','tempo','field','result'))
        selector=one('selector')
        need((selector['wave'],selector['next'],selector['journey'],selector['level'],selector['rain'],selector['route'])
             ==(8,8,0,16,8,8),'campaign state changed')
        need((selector['seed'],selector['deck'],selector['plan'],selector['coast'])==
             (seed,seed+8*7919,plan,coast),'wrong live deck')
        need(selector['fresh']==start['district'] and selector['magazine']==start['magazine'] and
             selector['live']==(-1 if start['siege'] else rival),'wrong live opponent, title or magazine')
        arrive,down=one('arrival')['age'],one('defeat')
        need((start['seed'],start['plan'],start['host'],start['coast'])==(seed,plan,host,coast),'pairing mismatch')
        need((start['wave'],start['level'],start['spec'],start['weapon'])==(8,16,1,0),'unexpected kit')
        need((case or start['siege']==0) and 0<=arrive<down['age']<=result['age'],'invalid stage timing')
        approx(result['fight'],down['age']-arrive,'time in combat')
        gaps=intervals(e,'cast',arrive,down['age'])
        normal=intervals(e,'wind',arrive,down['age'])
        need(gaps and down['results']>=2 and e['release'][-1]['results']==down['results'],'missing repeat')
        need(tempo['repeats']==down['repeats']==len(gaps) and tempo['signatures']==down['casts']==len(gaps)+1,'signature totals')
        need(tempo['pairs']==len(normal) and tempo['ordinary']==len(e['wind']),'wind totals')
        for intervals_seen,lo,hi in ((gaps,'minGap','maxGap'),(normal,'minWind','maxWind')):
            approx(min(intervals_seen,default=0),tempo[lo],lo)
            approx(max(intervals_seen,default=0),tempo[hi],hi)
        for k in ('counters','evaded','hits'):
            need(tempo[k]==e['release'][-1][k],f'{rival} {k}')
        need(result['coast']==coast and result['wave']==9 and result['kills']>1 and result['award']==1,'reward')
        need(result['medal']==int(tempo['counters']>0 or tempo['evaded']>=2),'medal')
        need(result['travel']>=820 and result['shots']>=16 and result['minHP']>0,'pilot movement')
        need(min(result[k] for k in ('reloads','rolls','evades'))>0,'missing pilot action')
        need(field['samples']>=30 and field['bars']<=4,'display or sample count')
        samples+=field['samples']
        counters=[]
        for key in ('GameMs','RenderMs','GpuMs','DrawCalls','Primitives'):
            info=one(key)
            need(info['samples']==field['samples'] and 0<=info['unavailable']<=info['samples'],'sensor samples')
            need(0<=info['p50']<=info['p95']<=info['p99'],f'{key} percentiles')
            counters.append('n/a' if info['unavailable'] else f"{info['p95']:.2f}")
        for key in ('shots','reloads','rolls'):
            totals[key]+=result[key]
        totals['counters']+=tempo['counters']
        totals['windPairs']+=len(normal)
        print(f"{rival} {selector['fresh']} / {result['fight']:.2f}s duel / signatures {len(gaps)+1} "
              f"({min(gaps):.2f}-{max(gaps):.2f}s), ordinary {tempo['ordinary']} / "
              f"p95 game/render/GPU ms, draws, primitives {' / '.join(counters)}")
    need(all(final[k]==v for k,v in totals.items()),'unexpected final event counts')
    if not case:
        need(totals['windPairs']>0 and totals['counters']>0,'incomplete input or ordinary attacks')
    print(f"Crossing log PASS duels={len(expected)} frames={samples} seconds={final['elapsed']:.2f}")

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    mode=parser.add_mutually_exclusive_group()
    mode.add_argument('--log',type=Path,help='read engine replay instead of compiling the portable study')
    mode.add_argument('--station-stress',action='store_true',help='run another 15 complete station rotations')
    parser.add_argument('--case',type=int,choices=range(1,7),help='single-case diagnostic log only')
    args=parser.parse_args()
    if args.log:
        read_replay(args.log,args.case)
    elif args.case:
        parser.error('--case requires --log')
    else:
        run(args.station_stress)
