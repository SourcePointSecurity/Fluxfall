"""Profile a consistent set of five offscreen Editor runs without launching the Windows package.

python -B Rounds/FrameReview.py --verify
python -B Rounds/FrameReview.py --height 1080 --quality Auto60
python -B Rounds/FrameReview.py --height 1440 --quality Detail --modes Outlands Lifeline
"""
from pathlib import Path
from tempfile import TemporaryDirectory
import argparse,hashlib,json,re,shutil,subprocess,sys,time
from PlayMetrics import report,scales
from RecordTake import routes

ROOT=Path(__file__).resolve().parents[1]
SCRIPT=ROOT/'Rounds'/'ProfileCampaign.ps1'
OUT=ROOT/'Saved'/'FrameReviews'
MODES=('Campaign','Expedition','Swarm','Outlands','Lifeline')
COMPLETE=['HarborRun complete PASS clear route='+str(n)+' ' for n in range(3)]+[
    'FluxLinePlay complete PASS hero=37 class=97 seed=75037 ',
    'LifelineDepth complete PASS wave=1 lean=0 result=lift ']

DLL=ROOT/'Binaries/Win64/UnrealEditor-Flux.dll'


def provenance():
    """Bind a run to the instrumented module and the scripts that defined its workload."""
    return {path.name:hashlib.sha256(path.read_bytes()).hexdigest() for path in
            (DLL,SCRIPT,Path(__file__).resolve(),SCRIPT.parent/'RecordTake.py',SCRIPT.parent/'PlayMetrics.py')}


def append_batch(record,batch,summary):
    if provenance()!=batch['sources']:raise ValueError('Editor or profiler changed during replay')
    batch['replays'].append(record)
    batch['complete']=len(batch['replays'])==len(MODES)
    pending=summary.with_suffix('.json.tmp')
    with pending.open('x',encoding='utf-8',newline='\n') as fp:
        json.dump(batch,fp,indent=2,allow_nan=False)
    pending.replace(summary)


def verify():
    # Changes on the first and last frame, absence of scale estimates on
    # older renderers, and the negative cases matter to the reported minima.
    assert scales('',5)==[0]*5
    assert scales('FluxPlayScale 1 95\nFluxPlayScale 4 84\nFluxPlayScale 6 100\n',6)==[95,95,95,84,84,100]
    bad=['1 1019','1 -1','2 92','1 90\nFluxPlayScale 1 84','1 90\nFluxPlayScale 9 95',
         '1 100\nFluxPlayScale 4 99\nFluxPlayScale 2 84','1 90 2','1 nan']
    for example in bad:
        try:scales('FluxPlayScale '+example,7)
        except (ValueError,AssertionError):continue
        raise ValueError(example)
    source=SCRIPT.read_text(encoding='utf-8-sig')
    fixtures=re.findall(r"^    (\w+)=@\('([^']+)',(\d+),'([^']+)'\)$",source,re.M)
    assert len(fixtures)==len(routes) and {s:(k,int(h),a) for s,k,h,a in fixtures}==routes
    assert all(routes[k][1]==30 for k in MODES) and 'bAutoStartServer=False' in source
    # A clean source archive has no editor state or Saved directory.
    with TemporaryDirectory(prefix='flux-metrics-') as tmp:
        path=Path(tmp)/'unit.log'
        sample='FluxPlayClock width=1920 height=1080 scale=0 aa=4 effects=3 pool=1000\nFluxPlayScale 1 84\n'
        for n in range(1,132):
            if n in (20,87):sample+=f'FluxPlayScale {n} 100\n'
            sample+=f'FluxPlayFrame {n} {n/30:.3f} {1+int(n>70)} {2 if n<8 else 4} 7 {36 if n%10==1 else 16} 10 6 8 1200 430000\n'
        sample+='Trial complete PASS'
        path.write_text(sample,encoding='utf8')
        values=report(path,(1920,1080))['groups']
        assert values['continuous play']['samples']==64
        assert values['combat']['samples']==124 and values['whole trial']['over33ms']==14
        assert values['encounters']==values['continuous play']==values['three or more active']
        path.write_text(sample.replace(' 4 7 ',' 4 1 '),encoding='utf8')
        quiet=report(path,(1920,1080))['groups']
        assert quiet['encounters']['samples']==64 and 'three or more active' not in quiet
        path.write_text(sample.replace(' 4 7 ',' 4 0 '),encoding='utf8')
        empty=report(path,(1920,1080))['groups']
        assert 'encounters' not in empty and empty['no hostiles']['samples']==64
        assert values['combat']['renderScale']==dict(samples=124,low=84,median=100,high=100)
        for old,new in [('PASS','FAIL'),('1920','1916'),('0.033','nan'),(' 7 36 ',' -1 36 '),
                        ('PlayFrame 42 ','PlayFrame 48 '),(' 4 7 ',' -1 7 '),('PlayScale 1 84','PlayScale 1 108')]:
            path.write_text(sample.replace(old,new),encoding='utf8')
            try:report(path,(1920,1080))
            except (ValueError,AssertionError):continue
            raise ValueError((old,new))
    print('Profile checks PASS',len(fixtures),'matching scenarios and 15 rejected telemetry errors',flush=True)

def inspect(log,mode,width,height,quality):
    data=log.read_text(encoding='utf-8-sig',errors='replace')
    expected=COMPLETE[MODES.index(mode)]
    if data.count(expected)!=1 or any(x in data for x in ('LogTemp: Error:','Failed to compile Material',
          'Fatal error:', 'Ensure condition failed','complete FAIL','mesh unbound','LogShaderCompilers: Error:')):
        raise ValueError(f'Invalid gameplay trace for {mode} at {log}')
    if not re.search(r'FluxPlayScale 1 \d+',data):raise ValueError(f'Stale editor module at {log}')
    r=report(log,(width,height))
    assert r==json.loads((log.parent/'Measures.json').read_text(encoding='utf8'))
    combat=r['groups']['continuous play']
    active=r['groups'].get('three or more active',{'samples':0})
    # LinePlay crosses five districts. It intentionally bypasses opposition
    # without a gate requirement. Report how many frames actually had three
    # or more hostiles, including a zero, instead of counting travel as combat.
    encounters=r['groups'].get('encounters',{'samples':0})
    assert combat['samples']>=encounters['samples']>=active['samples'] and encounters['samples']>=90
    for test in (combat,encounters,active):
        if test['samples']:assert test['intervalMs']['missing']==0 and test['drawCalls']['p50']>0
    if mode!='Outlands':
        assert active['samples']>=90,(mode,'insufficient crowded frames',active['samples'])
    if mode=='Swarm':
        assert combat['enemiesMax']>=4 and active['samples']>=.05*combat['samples'], 'Check gate density'
    if quality!='Standard':assert r['viewport']['aa']==4,r['viewport']
    elapsed=combat['intervalMs']
    print(mode,combat['samples'],'continuous ticks',encounters['samples'],'with enemies,',active['samples'],'with three or more,',
        'median / p95 / p99 real ms',elapsed['p50'],elapsed['p95'],elapsed['p99'],
        'above 50ms',combat['over50ms'],'enemies',combat['enemiesMax'],
        'dynamic scale',combat.get('renderScale','unavailable'),flush=True)
    return {'mode':mode,'receipt':expected.rstrip(),'traceSHA256':hashlib.sha256(log.read_bytes()).hexdigest(),**r}

def main():
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument('--modes',nargs='+',choices=MODES,default=MODES)
    args.add_argument('--height',type=int,choices=(720,900,1080,1440,2160),default=1080)
    args.add_argument('--quality',choices=('Standard','Detail','Auto60','Auto90','Auto120'),default='Auto60')
    args.add_argument('--adapter',type=int,choices=range(16),default=0)
    args.add_argument('--verify',action='store_true',help='Check scripts and parsers only')
    queue=args.add_mutually_exclusive_group()
    queue.add_argument('--classic-court',action='store_true',help='Run without Warden surface and panel requests')
    queue.add_argument('--classic-court-host',action='store_true',help='Run with prepared surfaces and panels but synchronous host reads')
    queue.add_argument('--classic-court-mesh',action='store_true',help='Run with early surfaces but the previous Warden panel loading')
    cfg=args.parse_args()
    verify()
    if cfg.verify:return
    if len(set(cfg.modes))!=len(cfg.modes):args.error('Choose each mode once.')
    shell=shutil.which('pwsh') or shutil.which('powershell')
    if not shell:raise RuntimeError('PowerShell required')
    width=cfg.height*16//9
    name=f'{width}x{cfg.height}-30-{cfg.quality}'
    OUT.mkdir(parents=True,exist_ok=True)
    if not OUT.resolve().is_relative_to(ROOT/'Saved'):raise ValueError('Unexpected output path')
    summary=OUT/f'Review-{name}-{time.time_ns()}.json'
    batch={'sources':provenance(),'adapter':cfg.adapter,'quality':cfg.quality,'width':width,'height':cfg.height,'classicCourt':cfg.classic_court,'classicMesh':cfg.classic_court_mesh,'classicHost':cfg.classic_court_host,'replays':[]}
    print('Report',summary,flush=True)
    for mode in cfg.modes:
        print('Replaying',mode,flush=True)
        cmd=[shell,'-NoProfile','-NonInteractive','-File',str(SCRIPT),'-Scenario',mode,'-Width',str(width),
             '-Height',str(cfg.height),'-Rate','30','-Quality',cfg.quality,'-Adapter',str(cfg.adapter)]
        if cfg.classic_court:cmd.append('-ClassicCourtLookahead')
        if cfg.classic_court_mesh:cmd.append('-ClassicCourtMesh')
        if cfg.classic_court_host:cmd.append('-ClassicCourtHost')
        result=subprocess.run(cmd,cwd=ROOT,capture_output=True,text=True,errors='replace',
              creationflags=subprocess.CREATE_NO_WINDOW,stdin=subprocess.DEVNULL,timeout=1260)
        if result.returncode:
            print(result.stdout[-1800:],result.stderr[-1000:],flush=True)
            raise RuntimeError(mode+' run failed')
        logs=re.findall(r'^Trial log (.+?)\s*$',result.stdout,re.M)
        assert len(logs)==1
        log=Path(logs[0]).resolve(strict=True)
        assert log.parent.parent==OUT and log.parent.name.startswith(mode+'-'+name+'-') and log.name=='Trace.log'
        row=inspect(log,mode,width,cfg.height,cfg.quality)
        append_batch(dict(trace=log.parent.name,**row),batch,summary)
    print('Verified',len(batch['replays']),'traces. Durations include Development Editor overhead. See',summary)
if __name__=='__main__':
    if not __debug__:sys.exit('Run without -O to preserve validation')
    main()
