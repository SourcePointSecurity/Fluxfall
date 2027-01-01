"""Run the same verification checklist with isolated headless workers.

From the Unreal project directory, run python -B Rounds/VerifyTogether.py
(or use --workers 1 for serial operation). Each case still runs in its own
UnrealEditor-Cmd process. The main verifier remains the only owner of the
renderer, automation framework and Writer/Reader/Repair checkpoint sequence.
The result is nonzero for any failed, duplicate, missing or stale result.
Requires Windows, PowerShell and the matching Unreal editor build.

For an interruptible full run, add --checkpoint-dir Saved/Release13/ProofRuns64.
Repeat with the same directory and flags after a crash. Redirect each invocation
to a new transcript outside that directory. Keep Saved/Verification intact.
A new build or intentionally fresh run needs a new checkpoint directory.
In checkpoint mode a failed trial is reported immediately. Other cases can
still earn receipts, but any failed trial makes the run unsuccessful.
"""
import argparse
import base64, hashlib, json, os, stat, uuid
from contextlib import contextmanager
from collections import Counter
from threading import Event, Lock
import concurrent.futures as cf
import ctypes
from pathlib import Path
import re, shutil, subprocess, sys, time

def itinerary(root):
    s=(root/'Verify.ps1').read_text(encoding='utf-8-sig')
    match=re.search(r"if \(\$Flags -match '([^']+)'\)",s)
    if not match: raise RuntimeError('Cannot read renderer selector')
    render=re.compile(match.group(1),re.I)
    cases=re.findall(r'^Invoke-FluxCheck "(\w+Check)" (.*)$',s,re.M)
    ids=[name for name,flags in cases]
    if 'function Invoke-ResumeSequence ' in s:ids.append('ResumeCheck')
    if not ids or len(set(ids))!=len(ids) or ids[0]!='AutomationCheck':
        raise RuntimeError('Incomplete or duplicate entries in Verify.ps1')
    if len(cases)!=len(re.findall(r'^Invoke-FluxCheck ',s,re.M)):
        raise RuntimeError('Unexpected check declaration')
    # Only the simple quoted form qualifies. Anything else stays on main.
    possible=[]
    for name,tail in cases:
        group=re.match(r"'([^']+)' ",tail)
        if not group:continue
        args=group.group(1)
        if '-FluxTrial' in args.split() and '-FluxResume' not in args and not render.search(args):
            possible.append(name)
    return ids,possible

def machine_cap():
    class Status(ctypes.Structure):
        _fields_=[('length',ctypes.c_ulong),('load',ctypes.c_ulong)]+[(f'v{i}',ctypes.c_ulonglong) for i in range(7)]
    data=Status()
    data.length=ctypes.sizeof(data)
    if sys.platform!='win32' or not ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(data)):
        return 1
    free=data.v1/1024**3
    return 3 if free>=19 else 2 if free>=14 else 1

def partition(ids,logic,n):
    if n<2 or not logic:return [ids]
    n=min(n,len(logic)+1)
    # Group zero owns the GPU. Balance extra tests by approximate startup cost.
    main=[i for i in ids if i not in logic]
    limit=max(0,int((len(logic)-1.55*(n-1)*len(main))/n))
    main += logic[:limit]
    others=logic[limit:]
    plans=[main]+[others[j::n-1] for j in range(n-1)]
    if Counter(i for plan in plans for i in plan)!=Counter(ids):raise RuntimeError('Partition failed')
    return [p for p in plans if p]


# The optional ledger records actual successful PowerShell calls. A report on
# its own never qualifies, even if it is fresh and contains all PASS phrases.
def require(ok, message):
    if not ok:raise ValueError(message)

def reports(name):
    return [name]+(['Resume'+s+'Check' for s in ('Writer','Reader','Repair')] if name=='ResumeCheck' else [])

def encoded(obj):
    return (json.dumps(obj,sort_keys=True,separators=(',',':'),allow_nan=False)+'\n').encode()

def sha(data):
    return hashlib.sha256(data).hexdigest()

def plain(path, directory=False):
    st=path.lstat()
    require(not getattr(st,'st_file_attributes',0)&stat.FILE_ATTRIBUTE_REPARSE_POINT and
            (stat.S_ISDIR(st.st_mode) if directory else stat.S_ISREG(st.st_mode) and st.st_nlink==1),
            'Unsafe or aliased path '+str(path))
    return st

def existing(path, directory=False):
    try:return plain(path,directory)
    except FileNotFoundError:return None

def folder(root, path):
    """Create strictly below Saved, checking every ancestor before descent."""
    base=root/'Saved'
    plain(base,True)
    child=(root/path).relative_to(base)
    require(child.parts,'Choose a dedicated folder inside Saved')
    for part in child.parts:
        require(re.fullmatch(r'[A-Za-z0-9_-][A-Za-z0-9_.-]*',part) and
                not part.endswith('.') and not Path(part).is_reserved(),'Unsafe checkpoint directory')
        base/=part
        base.mkdir(exist_ok=True)
        plain(base,True)
    return base

def snapshot(path, capture=False):
    before=plain(path)
    digest=hashlib.sha256()
    with path.open('rb') as f:
        if capture:
            data=f.read()
            digest.update(data)
        else:
            for block in iter(lambda:f.read(1<<20),b''):digest.update(block)
    after=plain(path)
    def stamp(s):return s.st_size,s.st_mtime_ns,s.st_dev,s.st_ino
    require(stamp(before)==stamp(after) and (not capture or len(data)==after.st_size),
            'File changed while reading '+str(path))
    record=dict(size=after.st_size,mtime=after.st_mtime_ns,sha256=digest.hexdigest())
    if capture:return dict(record,fileId=[after.st_dev,after.st_ino]),data
    return record

def tree(path):
    # No stat-only cache. Hash every byte again after an interruption.
    plain(path,True)
    items={}
    for child in sorted(path.iterdir()):
        key=child.name.casefold()
        require(key not in items,'Case collision in '+str(path))
        items[key]=[child.name,tree(child) if child.is_dir() else snapshot(child)]
    return sha(encoded(items))

def inputs(root, ps, groups):
    adapter=os.environ.get('FLUX_TEST_ADAPTER','')
    require(re.fullmatch('[0-9]{1,2}',adapter) or not adapter,'Invalid FLUX_TEST_ADAPTER')
    engine=Path(os.environ['USERPROFILE'])/'Epic Games/UE_5.9/Engine'
    binaries=engine/'Binaries/Win64'
    project=root/'Binaries/Win64'
    for d in (root,root/'Binaries',project,root/'Rounds',engine,engine/'Build',engine/'Binaries',binaries):
        plain(d,True)
    fixed=[root/'Flux.uproject',root/'Verify.ps1',project/'FluxEditor.target',project/'UnrealEditor.modules',
           project/'UnrealEditor-Flux.dll',binaries/'UnrealEditor.modules',binaries/'UnrealEditor-Cmd.exe',
           engine/'Build/Build.version',Path(ps)]
    fixed.extend(root/'Rounds'/n for n in ('VerifyTogether.py','ReleaseChecks.py','Editions.py','Endurance.py'))
    files={str(f):snapshot(f) for f in fixed}
    require(all(info['size'] for info in files.values()),'Empty build or verification input')
    read=lambda p:json.loads(p.read_text('utf-8-sig'))
    version=read(engine/'Build/Build.version')
    module=read(project/'UnrealEditor.modules')
    build=module['BuildId']
    require(module['Modules']=={'Flux':'UnrealEditor-Flux.dll'} and build and
            build==read(binaries/'UnrealEditor.modules')['BuildId']==read(project/'FluxEditor.target')['Version']['BuildId'],
            'Mismatched game and engine build IDs')
    trees={d:tree(root/d) for d in ('Source','Config','Content','Build')}
    return dict(schema=1,groups=groups,adapter=adapter,python=sys.version,
                editorBuild=version['BranchName']+'-CL-'+str(version['Changelist']),buildId=build,
                module=files[str(project/'UnrealEditor-Flux.dll')],fixed=sha(encoded(files)),trees=trees)

def packed(value):
    return encoded(dict(record=value,sha256=sha(encoded(value))))

def publish(path, value):
    data=packed(value)
    temp=path.with_name(path.name+'.'+uuid.uuid4().hex+'.tmp')
    with temp.open('xb') as f:
        f.write(data)
        f.flush()
        os.fsync(f.fileno())
    temp.replace(path)

def read_record(path):
    require(plain(path).st_size<=1<<20,'Oversized checkpoint')
    meta,data=snapshot(path,True)
    value=json.loads(data)['record']
    require(isinstance(value,dict) and packed(value)==data,'Incomplete or damaged record '+path.name)
    return value,meta['mtime']

def contract(root):
    source=(root/'Verify.ps1').read_text(encoding='utf-8-sig')
    selector=re.search(r"if \(\$Flags -match '([^']+)'\)",source)
    rows=re.findall(r"""^Invoke-FluxCheck "(\w+Check)" '([^']+)' @\(\s*((?:'[^']+'[,\s]*)+)\)\s*$""",source,re.M)
    require([n for n,_,_ in rows]+['ResumeCheck']==itinerary(root)[0],'Unsupported case declaration')
    return re.compile(selector[1],re.I),{n:(flags,[re.compile(p,re.I) for p in re.findall("'([^']+)'",raw)])
                                       for n,flags,raw in rows}

def success(name,line):
    require(type(line) is str and '\r' not in line and '\n' not in line,'Invalid pass record')
    if name=='ResumeCheck':
        require(re.fullmatch(r'ResumeCheck passed key=[0-9A-F]{32} layout=.+:-?\d+ gun/grade=\d+/[2-9]',line),
                'Invalid resume pass record')
    else:require(line==name+' passed','Unexpected pass line for '+name)
    return line

def invocation(name, isolated, ticket):
    require(re.fullmatch('[A-Za-z0-9_]+Check',name),'Invalid ID')
    call="& .\\Verify.ps1 -Only @('"+name+"')"+(' -IsolatedLogic' if isolated else '')
    # Capture the typed warning before PowerShell wraps or localizes it. Only
    # the verifier's own single-case terminal throw can use the failure channel.
    return ("$ErrorActionPreference='Stop'; $out=[Collections.Generic.List[object]]::new(); "
            "try { "+call+" 3>&1 | ForEach-Object { $out.Add($_) } } catch { "
            "if ($_.Exception.Message -ceq 'Unreal checks failed on "+name+"' -and "
            "$out.Count -eq 1 -and $out[0] -is [System.Management.Automation.WarningRecord]) { "
            "[Console]::Out.WriteLine('"+ticket+"'+'!'+[Convert]::ToBase64String([Text.Encoding]::UTF8.GetBytes($out[0].Message))); "
            "exit 23 }; throw }; "
            "if ($out.Count -ne 1 -or $out[0] -isnot [string]) {throw 'Expected one string result'}; "
            "[Console]::Out.WriteLine('"+ticket+"'+[Convert]::ToBase64String([Text.Encoding]::UTF8.GetBytes($out[0])))")

class TrialFailure(Exception):
    """A named trial verdict. Never raised for a broken verifier or receipt."""

def original(name,ticket,proc):
    # A warning, incidental stdout, a stringified object or a failed process
    # cannot produce a reusable success. Decode the verifier's actual string.
    parts=proc.stdout.splitlines()
    if proc.returncode or proc.stderr or len(parts)!=1 or not parts[0].startswith(ticket.encode()):
        raise ValueError(name+' verifier did not return one success: '+
                         (proc.stdout+proc.stderr).decode('utf-8','replace')[-2500:])
    return success(name,base64.b64decode(parts[0][len(ticket):],validate=True).decode('utf-8'))

class Ledger:
    def __init__(self,root,directory,spec):
        self.root=root
        self.directory=directory
        self.logs=folder(root,Path('Saved/Verification'))
        self.render,self.rules=contract(root)
        self.spec=spec
        groups=spec['groups']
        self.isolated={name:i>0 for i,g in enumerate(groups) for name in g}
        names=itinerary(root)[0]
        files=[f.casefold() for n in names for f in reports(n)]
        require(Counter(n for g in groups for n in g)==Counter(names) and len(set(files))==len(files),
                'Incomplete checklist or colliding report names')
        self.index=directory/'run.json'
        known={'run.json'}|{self.path(n).name for n in names}
        for child in directory.iterdir():
            plain(child)
            original_name=re.sub(r'\.[a-f0-9]{32}\.tmp$','',child.name)
            require(original_name in known and (self.index.exists() or child.name!=original_name),
                    'Collision or orphaned marker in checkpoint directory')
        location=plain(directory,True)
        key=sha(encoded([str(directory),location.st_dev,location.st_ino]))
        resume=self.index.exists()
        if resume:
            info,stamp=read_record(self.index)
            token,started=info['id'],info['start']
            require(type(started) is int and started<=stamp and re.fullmatch('[0-9a-f]{32}',token),
                    'Malformed run identity')
        else:
            token,started=uuid.uuid4().hex,time.time_ns()
        self.run=dict(id=token,start=started,location=key,inputs=spec)
        require(spec['module']['mtime']<=started<=time.time_ns(),'Run predates editor or system clock moved back')
        if resume:
            require(encoded(info)==encoded(self.run),'Inputs or location changed. Use a new checkpoint directory.')
        else:publish(self.index,self.run)
        self.identity=sha(encoded(self.run))

    def path(self,name):
        return self.directory/(name+'.pass.json')

    def check_log(self,name,case,path,body,line):
        from ReleaseChecks import ERROR
        require(body.strip() and '\0' not in body and not ERROR.search(body),'Failure in '+case)
        if case=='ResumeCheck':
            require(body.splitlines()[-1]==line,'Resume pass line differs from report')
            return
        if name=='ResumeCheck':
            stage=case[len('Resume'):-len('Check')]
            key=line.split()[2][4:]
            flags=f'-FluxTrial -FluxResume -FluxResumeStage={stage} -FluxResumeKey={key} -RenderOffscreen'
        else:
            flags,patterns=self.rules[case]
            require(all(p.search(body) for p in patterns),'Incomplete report for '+case)
        self.check_launch(name,case,path,body,flags)

    def check_launch(self,name,case,path,body,flags):
        # A correctly hashed log from a different case, engine, adapter or
        # worker still cannot be reused. The editor normalizes quotes and -game.
        rendered=self.render.search(flags)
        mode='-windowed -ResX=1280 -ResY=720 -NoVSync -FluxPace=60' if rendered else '-NullRHI'
        sound='' if case=='SoundMixCheck' and '-DeterministicAudio' in flags else ' -NoSound'
        command=(f'-Multiprocess -NoGamepad -DisablePlugins=XInputDevice -ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False {mode}{sound} '
                 f'-NoLiveCoding -unattended -NoSplash -abslog={path} {flags}')
        if rendered and self.spec['adapter']:command+=' -graphicsadapter='+self.spec['adapter']
        normalized=lambda x:x.replace('"','').replace('\\','/')
        expected=re.escape(normalized(command))
        if self.isolated[name] or case=='ExitReplayCheck':
            kind='Logic' if self.isolated[name] else 'Preferences'
            expected+=re.escape(' -UserDir='+(self.logs/kind).as_posix()+'/')+r'[0-9a-f]{32}/ -NoP4'
        if case=='ExitReplayCheck':expected+=' -MultiprocessSaveConfig'
        commands=re.findall(r'^LogInit: Command Line: ([^\r\n]+)',body,re.M)
        versions=re.findall(r'^LogInit: Build: ([^\r\n]+)',body,re.M)
        require(versions==[self.spec['editorBuild']] and len(commands)==1 and
                re.fullmatch(expected+' -game',normalized(commands[0])),'Mismatched launch in '+case)

    def receipt(self,name,line,start,end):
        from ReleaseChecks import decode, resume_coverage
        success(name,line)
        require(type(start) is type(end) is int and self.run['start']<=start<=end<=time.time_ns(),
                'Invalid case time interval')
        files={}
        stages={}
        plain(self.logs,True)
        for case in reports(name):
            path=self.logs/(case+'.log')
            meta,data=snapshot(path,True)
            require(start<=meta['mtime']<=end,'Stale or changed report '+case)
            body=decode(data)
            self.check_log(name,case,path,body,line)
            files[case]=meta
            if name=='ResumeCheck':stages[case]=body
        if stages:resume_coverage(stages)
        return dict(run=self.identity,name=name,line=line,start=start,end=end,files=files)

    def verify(self,name):
        plain(self.directory,True)
        marker,stamp=read_record(self.path(name))
        require(marker['run']==self.identity and marker['name']==name and
                marker['end']<=stamp<=time.time_ns(),'Foreign or stale marker')
        proof=self.receipt(name,marker['line'],marker['start'],marker['end'])
        require(encoded(proof)==encoded(marker),'Modified evidence for '+name)
        return marker['line']

    def recover(self,name):
        try:return self.verify(name)
        except (OSError,ValueError,LookupError,TypeError,OverflowError,RecursionError) as error:
            if self.path(name).exists():print('Rechecking',name,'after',type(error).__name__,flush=True)
            return None

    def trial_failure(self,name,ticket,proc,before,started):
        from ReleaseChecks import decode, ERROR
        prefix=ticket.encode()+b'!'
        parts=proc.stdout.splitlines()
        if proc.stderr or len(parts)!=1 or not parts[0].startswith(prefix):
            return  # original() rejects any other nonzero exit
        warning=base64.b64decode(parts[0][len(prefix):],validate=True).decode('utf-8')
        flags,patterns=self.rules.get(name,('',[]))
        require(name not in ('AutomationCheck','ResumeCheck') and '-FluxTrial' in flags.split(),
                name+' verifier failure: '+warning)
        path=self.logs/(name+'.log')
        plain(self.logs,True)
        meta,data=snapshot(path,True)
        require(started<=meta['mtime']<=time.time_ns() and
                (not before or meta['mtime']!=before.st_mtime_ns or meta['fileId']!=[before.st_dev,before.st_ino]),
                'Stale failure report for '+name)
        body=decode(data)
        self.check_launch(name,name,path,body,flags)
        # A missing PASS pattern is a trial verdict only when the verifier
        # named that exact unmet rule. An abnormal process death, a bad
        # launch, or an unrelated PowerShell exception is never recoverable.
        missing=next((p.pattern for p in patterns if not p.search(body)),None)
        detail=[s for s in body.splitlines() if re.search(r'LogTemp:.*\bFAIL(?:ED|URE)?\b',s,re.I)]
        message=name+' failed. '
        verdict=missing is not None and warning==message+f'Missing result {missing} in {path}'
        clean_exit=detail and 'LogExit: Exiting.' in body and warning==message+f'Unreal exited with 1. See {path}'
        require((verdict or clean_exit) and '\0' not in body and not ERROR.search(body),
                name+' verifier failure: '+warning)
        raise TrialFailure('\n'.join([warning]+[s[:600] for s in detail[-5:]]))

    def execute(self,name,ps):
        plain(self.directory,True)
        plain(self.logs,True)
        existing(self.logs/'Logic',True)
        existing(self.logs/'Preferences',True)
        before={case:existing(self.logs/(case+'.log')) for case in reports(name)}
        ticket=uuid.uuid4().hex
        cmd=invocation(name,self.isolated[name],ticket)
        started=time.time_ns()
        proc=subprocess.run([ps,'-NoProfile','-NonInteractive','-Command',cmd],cwd=self.root,
                            capture_output=True,creationflags=subprocess.CREATE_NO_WINDOW)
        if proc.returncode==23:self.trial_failure(name,ticket,proc,before[name],started)
        line=original(name,ticket,proc)
        proof=self.receipt(name,line,started,time.time_ns())
        for case,old in before.items():
            current=proof['files'][case]
            require(not old or current['mtime']!=old.st_mtime_ns or current['fileId']!=[old.st_dev,old.st_ino],
                    'The verifier left an old report in place for '+case)
        publish(self.path(name),proof)
        return line

@contextmanager
def exclusive(logs):
    # All checkpoint directories share one live report location. This lock
    # is released by Windows even if the process or machine is interrupted.
    import msvcrt
    path=logs/'.VerifyTogether.lock'
    existing(path)
    with path.open('a+b') as stream:
        stream.seek(0)
        msvcrt.locking(stream.fileno(),msvcrt.LK_NBLCK,1)
        try:yield
        finally:msvcrt.locking(stream.fileno(),msvcrt.LK_UNLCK,1)

def checkpointed(root,ps,names,groups,path):
    require(Path(__file__).resolve()==root/'Rounds/VerifyTogether.py','Run from the matching project')
    parts=(root/path).relative_to(root/'Saved').parts
    require(parts and parts[0].casefold()!='verification',
            'Use a dedicated directory outside Saved/Verification')
    require(names==itinerary(root)[0],'Recovery requires the complete checklist')
    logs=folder(root,Path('Saved/Verification'))
    with exclusive(logs):
        directory=folder(root,path)
        print('Fingerprinting editor, release scripts and project files',flush=True)
        ledger=Ledger(root,directory,inputs(root,ps,groups))
        prior={n:line for n in names if (line:=ledger.recover(n))}
        print('Resumed',len(prior),'of',len(names),'checks from verified markers',flush=True)
        output=Lock()
        stop=Event()
        failures=set()
        def worker(group):
            observed=[]
            for name in group:
                if stop.is_set():break
                try:line=prior.get(name) or ledger.execute(name,ps)
                except TrialFailure as error:
                    with output:
                        failures.add(name)
                        print(error,flush=True)
                    continue
                except BaseException:
                    stop.set()
                    raise
                with output:print(line,flush=True)
                observed.append(name)
            return observed
        with cf.ThreadPoolExecutor(max_workers=min(len(groups),machine_cap())) as pool:
            observed=[n for group in pool.map(worker,groups) for n in group]
        require(ledger.spec==inputs(root,ps,groups) and read_record(ledger.index)[0]==ledger.run,
                'Build inputs or run manifest changed during verification')
        for name in observed:ledger.verify(name)
        if failures:raise SystemExit('Failed trials: '+', '.join(n for n in names if n in failures))
        require(Counter(observed)==Counter(names),'Incomplete release run')
        elapsed=round((time.time_ns()-ledger.run['start'])/1e9,2)
        print('Completed',len(names),'checks and',sum(len(reports(n)) for n in names),
              'fresh reports in',elapsed,'s',flush=True)

def run():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--workers',type=int,choices=(1,2,3),default=3)
    parser.add_argument('--plan',action='store_true')
    parser.add_argument('--only',nargs='+',metavar='ID')
    parser.add_argument('--checkpoint-dir',type=Path,metavar='DIR',help='Full run only. Dedicated directory inside Saved.')
    opt=parser.parse_args()
    if opt.checkpoint_dir and opt.only:parser.error('--checkpoint-dir requires the full checklist')
    root=Path.cwd()
    names,eligible=itinerary(root)
    if opt.only:
        if set(opt.only)-set(names) or len(opt.only)!=len(set(opt.only)):
            parser.error('Unknown or duplicate ID')
        names=[t for t in names if t in opt.only]
        eligible=[t for t in eligible if t in names]
    # Keep each case's isolation flags stable across reboots. The pool still
    # observes today's memory limit even if the initial run had more RAM.
    batches=partition(names,eligible,opt.workers if opt.checkpoint_dir else min(opt.workers,machine_cap()))
    print('Selected',len(names),'checks in groups',list(map(len,batches)),flush=True)
    if opt.plan:
        for i,group in enumerate(batches):print(i,' '.join(group))
        return
    ps=shutil.which('pwsh') or shutil.which('powershell')
    if not ps:raise RuntimeError('PowerShell required')
    if opt.checkpoint_dir:return checkpointed(root,ps,names,batches,opt.checkpoint_dir)
    start=time.time()
    folder=root/'Saved/Verification'
    def worker(index,names):
        if not names:return [],0
        # All strings in the expression are validated script-owned IDs.
        command="& .\\Verify.ps1 -Only @('"+ "','".join(names)+"')"
        if index:command+=' -IsolatedLogic'
        command="$ErrorActionPreference='Stop'; "+command
        proc=subprocess.Popen([ps,'-NoProfile','-NonInteractive','-Command',command],cwd=root,
            stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,errors='replace',
            creationflags=subprocess.CREATE_NO_WINDOW)
        found=[]
        for line in proc.stdout:
            print(line.rstrip(),flush=True)
            m=re.fullmatch(r"(\w+Check) passed(?: .*)?",line.strip())
            if m:found.append(m.group(1))
        result=proc.wait()
        if Counter(found)!=Counter(names):
            missing=sorted(set(names)-set(found))
            print('Incomplete verifier group',index,missing,flush=True)
            result=1
        return found,result
    with cf.ThreadPoolExecutor(max_workers=len(batches)) as pool:
        jobs=[pool.submit(worker,i,names) for i,names in enumerate(batches)]
        results=[job.result() for job in jobs]
    observed=[item for seen,_ in results for item in seen]
    if Counter(observed)!=Counter(names) or any(code for _,code in results):
        raise SystemExit('One or more verifier groups failed')
    reports=names+(['Resume'+stage+'Check' for stage in ('Writer','Reader','Repair')] if 'ResumeCheck' in names else [])
    for item in reports:
        path=folder/(item+'.log')
        if not path.is_file() or path.stat().st_size==0 or path.stat().st_mtime<start-1:
            raise SystemExit('Missing fresh evidence for '+item)
    print('Completed',len(names),'checks and',len(reports),'fresh reports in',round(time.time()-start,2),'s',flush=True)

if __name__=='__main__':run()
