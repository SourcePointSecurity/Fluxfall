"""Run the same verification checklist with isolated headless workers.

From the Unreal project directory, run python -B Rounds/VerifyTogether.py
(or use --workers 1 for serial operation). Each case still runs in its own
UnrealEditor-Cmd process. The main verifier remains the only owner of the
renderer, automation framework and Writer/Reader/Repair checkpoint sequence.
The result is nonzero for any failed, duplicate, missing or stale result.
Requires Windows, PowerShell and the matching Unreal editor build.
"""
import argparse
from collections import Counter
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

def run():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--workers',type=int,choices=(1,2,3),default=3)
    parser.add_argument('--plan',action='store_true')
    parser.add_argument('--only',nargs='+',metavar='ID')
    opt=parser.parse_args()
    root=Path.cwd()
    names,eligible=itinerary(root)
    if opt.only:
        if set(opt.only)-set(names) or len(opt.only)!=len(set(opt.only)):
            parser.error('Unknown or duplicate ID')
        names=[t for t in names if t in opt.only]
        eligible=[t for t in eligible if t in names]
    batches=partition(names,eligible,min(opt.workers,machine_cap()))
    print('Selected',len(names),'checks in groups',list(map(len,batches)),flush=True)
    if opt.plan:
        for i,group in enumerate(batches):print(i,' '.join(group))
        return
    ps=shutil.which('pwsh') or shutil.which('powershell')
    if not ps:raise RuntimeError('PowerShell required')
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
