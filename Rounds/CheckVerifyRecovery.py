"""Synthetic crash-recovery tests. Run python -B Rounds/CheckVerifyRecovery.py.
Creates a tiny fake editor tree under Saved. No editor or project verifier runs.
"""
import base64
import contextlib
import io
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import stat
import sys
import tempfile
import unittest
from unittest import mock

import VerifyTogether as v

ROOT=Path(__file__).resolve().parents[1]
KEY='7E'*16
LINE='ResumeCheck passed key='+KEY+' layout=Test Square:42 gun/grade=13/2'
SCRIPT=r"""if ($Flags -match '-SyntheticGPU') { }
Invoke-FluxCheck "AutomationCheck" '-Automation' @('synthetic ready')
Invoke-FluxCheck "LiveCheck" '-FluxTrial -SyntheticGPU' @(
    'synthetic ready',
    'second PASS'
)
Invoke-FluxCheck "TinyCheck" '-FluxTrial -Tiny' @('synthetic ready')
Invoke-FluxCheck "ExitReplayCheck" '-FluxTrial -Exit' @('synthetic ready')
Invoke-FluxCheck "SoundMixCheck" '-FluxTrial -SyntheticGPU -DeterministicAudio' @('synthetic ready')
function Invoke-ResumeSequence {}
"""

class Recovery(unittest.TestCase):
    def setUp(self):
        tmp=tempfile.TemporaryDirectory(prefix='VerificationFixture-',dir=ROOT/'Saved')
        self.addCleanup(tmp.cleanup)
        self.root=Path(tmp.name)
        self.logs=self.root/'Saved/Verification'
        self.ledger=self.root/'Saved/Recovery/Full'
        self.ps=self.root/'synthetic.exe'
        module={'BuildId':'321','Modules':{'Flux':'UnrealEditor-Flux.dll'}}
        self.module=self.root/'Binaries/Win64/UnrealEditor-Flux.dll'
        engine=self.root/'Epic Games/UE_5.9/Engine'
        for path,content in [
            (self.root/'Verify.ps1',SCRIPT),(self.ps,'fake shell'),
            (self.root/'Flux.uproject','fake project'),(self.module,'fake DLL'),
            (self.module.parent/'UnrealEditor.modules',json.dumps(module)),
            (self.module.parent/'FluxEditor.target','{"Version":{"BuildId":"321"}}'),
            (engine/'Build/Build.version','{"BranchName":"QA","Changelist":321}'),
            (engine/'Binaries/Win64/UnrealEditor.modules',json.dumps(module)),
            (engine/'Binaries/Win64/UnrealEditor-Cmd.exe','fake editor'),
            *((self.root/'Rounds'/n,'stub') for n in ['VerifyTogether.py','ReleaseChecks.py','Endurance.py','Editions.py']),
            *((self.root/n/'fixture','data') for n in ['Build','Config','Source','Content'])]:
            path.parent.mkdir(exist_ok=True,parents=True)
            path.write_text(content,encoding='utf-8')
        (self.root/'Saved').mkdir()
        self.names,logic=v.itinerary(self.root)
        self.groups=v.partition(self.names,logic,2)
        self.calls=[]
        self.stop=None
        for patch in (mock.patch.dict(os.environ,USERPROFILE=str(self.root),FLUX_TEST_ADAPTER='1'),
                      mock.patch.object(v,'__file__',str(self.root/'Rounds/VerifyTogether.py')),
                      mock.patch.object(v,'machine_cap',return_value=1)):
            patch.start()
            self.addCleanup(patch.stop)

    def fake(self,args,cwd,**kw):
        self.assertEqual(Path(cwd),self.root)
        self.assertEqual(args[0],str(self.ps))
        name=re.search(r"-Only @\('(\w+)'\)",args[-1])[1]
        token=re.search(r"WriteLine\('([a-f0-9]{32})'",args[-1])[1]
        if self.stop is not None and len(self.calls)>=self.stop:
            raise RuntimeError('simulated interruption')
        self.calls.append(name)
        isolated='-IsolatedLogic' in args[-1]
        self.assertEqual(isolated,name in self.groups[1])
        rows=[]
        for case in v.reports(name):
            if case=='ResumeCheck':continue
            log=self.logs/(case+'.log')
            info='synthetic ready\nsecond PASS'
            if name=='ResumeCheck':
                stage=case[6:-5]
                pid={'Writer':101,'Reader':102,'Repair':103}[stage]
                writes={'Writer':2,'Reader':0,'Repair':1}[stage]
                flags=f'-FluxTrial -FluxResume -FluxResumeStage={stage} -FluxResumeKey={KEY} -RenderOffscreen'
                info=(f'LogTemp: Display: ResumeTrial {stage} complete PASS key={KEY} pid={pid} revision=2 writes={writes} district=Test Square layout=42\n'
                     'LogTemp: Display: ResumeTrial cache PASS gun=13 grade=2 honor=2 claims=5\n')
                if stage=='Writer':info+='LogTemp: Display: ResumeTrial death restart PASS elapsed=2.50 hp=125 kills=17 claims=5'
                rows.append(f'{stage} pid={pid} layout=Test Square:42 gun/grade=13/2 {case} passed')
            else:flags=re.search(f'"{case}" '+r"'([^']+)'",SCRIPT)[1]
            gpu='-SyntheticGPU' in flags
            mode='-windowed -ResX=1280 -ResY=720 -NoVSync -FluxPace=60' if gpu else '-NullRHI'
            if case!='SoundMixCheck':mode+=' -NoSound'
            command=f'-Multiprocess -NoGamepad -DisablePlugins=XInputDevice -ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False {mode} -NoLiveCoding -unattended -NoSplash -abslog={log} {flags}'
            if gpu:command+=' -graphicsadapter=1'
            if isolated:command+=' -UserDir='+self.logs.as_posix()+'/Logic/'+'b'*32+'/ -NoP4'
            if case=='ExitReplayCheck':command+=' -MultiprocessSaveConfig'
            log.write_text(f'LogInit: Build: QA-CL-321\nLogInit: Command Line: {command} -game\n{info}\n',encoding='utf-8')
        if rows:(self.logs/'ResumeCheck.log').write_text('\n'.join(rows+[LINE])+'\n',encoding='utf-8-sig')
        line=LINE if rows else name+' passed'
        return subprocess.CompletedProcess(args,0,token.encode()+base64.b64encode(line.encode())+b'\r\n',b'')

    def launch(self):
        self.output=output=io.StringIO()
        with mock.patch.object(v.subprocess,'run',side_effect=self.fake),contextlib.redirect_stdout(output):
            v.checkpointed(self.root,str(self.ps),self.names,self.groups,self.ledger)
        text=output.getvalue()
        self.assertCountEqual(re.findall(r'^(\w+Check) passed.*$',text,re.M),self.names)
        self.assertIn(LINE,text)
        self.assertRegex(text,r'Completed 6 checks and 9 fresh reports in [\d.]+ s')
        return text

    def fail_trial(self,proc,name,exit_one=False):
        log=self.logs/(name+'.log')
        token=proc.stdout[:32]
        body=log.read_text(encoding='utf-8').replace('synthetic ready','LogTemp: Error: synthetic FAILED aim')
        log.write_text(body+'LogExit: Exiting.\n',encoding='utf-8')
        why='Unreal exited with 1. See ' if exit_one else 'Missing result synthetic ready in '
        message=name+' failed. '+why+str(log)
        return subprocess.CompletedProcess(proc.args,23,token+b'!'+base64.b64encode(message.encode())+b'\r\n',b'')

    def test_failed_trials_continue_and_retry_only_missing(self):
        original=self.fake
        def worker(*args,**kwargs):
            proc=original(*args,**kwargs)
            name=re.search(r"-Only @\('(\w+)'\)",proc.args[-1])[1]
            if name in ('LiveCheck','TinyCheck'):return self.fail_trial(proc,name,name=='TinyCheck')
            if name in ('SoundMixCheck','ExitReplayCheck'):
                previous='LiveCheck' if name=='SoundMixCheck' else 'TinyCheck'
                self.assertIn(previous+' failed.',self.output.getvalue())
            return proc
        with mock.patch.object(self,'fake',side_effect=worker),mock.patch.object(v,'machine_cap',return_value=2):
            with self.assertRaisesRegex(SystemExit,'LiveCheck, TinyCheck'):self.launch()
        self.assertCountEqual(self.calls,self.names)
        text=self.output.getvalue()
        self.assertEqual(text.count('synthetic FAILED aim'),2)
        self.assertNotIn('Completed ',text)
        self.assertNotRegex(text,r'(LiveCheck|TinyCheck) passed')
        markers={p:p.read_bytes() for p in self.ledger.glob('*.pass.json')}
        self.assertCountEqual([p.name for p in markers],[n+'.pass.json' for n in self.names if n not in ('LiveCheck','TinyCheck')])
        self.calls.clear()
        self.assertIn('Resumed 4 of 6',self.launch())
        self.assertCountEqual(self.calls,['LiveCheck','TinyCheck'])
        for p,before in markers.items():self.assertEqual(before,p.read_bytes())

    def test_worker_faults_never_become_trial_verdicts(self):
        original=self.fake
        for fault in ('precheck','stderr','ticket','missing','stale','command','fatal','success','script','exit'):
            with self.subTest(fault=fault):
                self.calls.clear()
                def worker(*args,**kwargs):
                    proc=original(*args,**kwargs)
                    name=self.calls[-1]
                    if name=='AutomationCheck' and fault!='precheck':return proc
                    log=self.logs/(name+'.log')
                    body=log.read_bytes()
                    bad=self.fail_trial(proc,name)
                    if fault=='stderr':bad.stderr=b'unexpected'
                    if fault=='ticket':bad.stdout=b'bad'+bad.stdout
                    if fault=='missing':log.unlink()
                    if fault=='stale':os.utime(log,ns=(1_000_000_000,1_000_000_000))
                    if fault=='command':log.write_bytes(log.read_bytes().replace(b'QA-CL-321',b'QA-CL-123'))
                    if fault=='fatal':log.write_bytes(log.read_bytes()+b'Fatal error: invalid state\n')
                    if fault=='success':log.write_bytes(body)
                    if fault=='script':bad.stdout=bad.stdout[:33]+base64.b64encode(b'LiveCheck failed. Could not launch.')
                    if fault=='exit':bad.returncode=1
                    return bad
                with mock.patch.object(self,'fake',side_effect=worker):
                    with self.assertRaises((ValueError,OSError)):self.launch()
                self.assertNotIn('SoundMixCheck',self.calls)
                self.assertFalse((self.ledger/'LiveCheck.pass.json').exists())

    def test_failed_trial_does_not_bypass_final_proof(self):
        original=self.fake
        for changed in ('log','inputs'):
            with self.subTest(changed=changed):
                self.calls.clear()
                def worker(*args,**kwargs):
                    proc=original(*args,**kwargs)
                    if self.calls[-1]=='LiveCheck':
                        path=self.logs/'AutomationCheck.log' if changed=='log' else self.root/'Source/fixture'
                        path.write_bytes(path.read_bytes()+b'\n')
                        return self.fail_trial(proc,'LiveCheck')
                    return proc
                with mock.patch.object(self,'fake',side_effect=worker):
                    with self.assertRaises(ValueError):self.launch()
                self.assertIn('LiveCheck failed.',self.output.getvalue())
                self.assertNotIn('Completed ',self.output.getvalue())

    def test_restart(self):
        self.stop=2
        with self.assertRaisesRegex(RuntimeError,'simulated'):self.launch()
        self.assertEqual(len(self.calls),2)
        seen={p:(p.stat().st_mtime_ns,p.read_bytes()) for p in self.logs.glob('*.log')}
        self.stop=None
        self.assertIn('Resumed 2 of 6',self.launch())
        self.assertCountEqual(self.calls,self.names)
        self.assertTrue(all((p.stat().st_mtime_ns,p.read_bytes())==pair for p,pair in seen.items()))
        self.calls.clear()
        with mock.patch.object(v,'machine_cap',return_value=2):self.assertIn('Resumed 6 of 6',self.launch())
        self.assertFalse(self.calls)

    def test_parallel_restart_and_plan(self):
        for extra in ([],['--checkpoint-dir','Saved/Recovery/Full']):
            with mock.patch.object(sys,'argv',['runner','--plan','--workers','1']+extra), \
                 mock.patch.object(Path,'cwd',return_value=self.root),contextlib.redirect_stdout(io.StringIO()) as out:
                v.run()
                self.assertIn('0 '+' '.join(self.names),out.getvalue())
        with mock.patch.object(sys,'argv',['runner','--checkpoint-dir','Saved/Recovery/Full','--only','TinyCheck']), \
             contextlib.redirect_stderr(io.StringIO()),self.assertRaises(SystemExit) as err:
            v.run()
        self.assertEqual(err.exception.code,2)
        self.assertFalse(self.ledger.exists())
        with mock.patch.object(v,'machine_cap',return_value=2):self.launch()
        self.assertCountEqual(self.calls,self.names)
        self.calls.clear()
        self.assertIn('Resumed 6 of 6',self.launch())
        self.assertFalse(self.calls)

    def test_individual_reruns(self):
        self.launch()
        self.calls.clear()
        marker=self.ledger/'LiveCheck.pass.json'
        (self.ledger/('LiveCheck.pass.json.'+'c'*32+'.tmp')).write_bytes(marker.read_bytes())
        marker.write_bytes(b'{')
        (self.ledger/'TinyCheck.pass.json').unlink()
        (self.logs/'ResumeRepairCheck.log').unlink()
        path=self.logs/'SoundMixCheck.log'
        old=path.stat()
        path.write_bytes(path.read_bytes().replace(b'second PASS',b'mutant PASS'))
        os.utime(path,ns=(old.st_atime_ns,old.st_mtime_ns))
        path=self.logs/'ExitReplayCheck.log'
        os.utime(path,ns=(1_000_000_000,1_000_000_000))
        self.assertIn('Resumed 1 of 6',self.launch())
        self.assertCountEqual(self.calls,['LiveCheck','TinyCheck','ResumeCheck','SoundMixCheck','ExitReplayCheck'])

    def test_identity(self):
        self.launch()
        self.calls.clear()
        for p in [self.module,self.root/'Verify.ps1',self.root/'Rounds/ReleaseChecks.py',
                  self.root/'Content/fixture',self.root/'Source/fixture',self.root/'Config/fixture']:
            before=p.stat()
            original=p.read_bytes()
            p.write_bytes(original+b'\n')
            os.utime(p,ns=(before.st_atime_ns,before.st_mtime_ns))
            with self.assertRaises(ValueError):self.launch()
            p.write_bytes(original)
            os.utime(p,ns=(before.st_atime_ns,before.st_mtime_ns))
        with mock.patch.dict(os.environ,FLUX_TEST_ADAPTER='0'):
            with self.assertRaises(ValueError):self.launch()
        self.assertFalse(self.calls)

    def test_aliases_and_collisions(self):
        self.launch()
        self.calls.clear()
        copy=self.ledger.with_name('copy')
        shutil.copytree(self.ledger,copy)
        with mock.patch.object(self,'ledger',copy):
            with self.assertRaises(ValueError):self.launch()
        for path in ['Saved','Saved/../elsewhere','Saved/Verification/child','Saved/Recovery/Full./test','Other']:
            with mock.patch.object(self,'ledger',Path(path)):
                with self.assertRaises(ValueError):self.launch()
        # Exercise link rejection without requiring NTFS link privileges.
        lstat=Path.lstat
        for danger in (self.logs/'TinyCheck.log',self.ledger.parent,self.root/'Source/fixture'):
            def alias(p):
                real=lstat(p)
                if p!=danger:return real
                fake=mock.Mock(wraps=real)
                fake.st_mode=real.st_mode
                fake.st_file_attributes=stat.FILE_ATTRIBUTE_REPARSE_POINT if p!=self.logs/'TinyCheck.log' else 0
                fake.st_nlink=2
                return fake
            with mock.patch.object(Path,'lstat',alias):
                with self.assertRaises(ValueError):self.launch()
        (self.ledger/'UnknownCheck.pass.json').write_text('{}')
        with self.assertRaises(ValueError):self.launch()
        self.assertFalse(self.calls)

    def test_reject_forged_or_wrong_context(self):
        self.launch()
        self.calls.clear()
        path=self.ledger/'LiveCheck.pass.json'
        row,_=v.read_record(path)
        for bad in [dict(row,run='0'*64),dict(row,line='LiveCheck passed from another test'),
                    dict(row,files={}),dict(row,start=0),dict(row,end=2**63)]:
            v.publish(path,bad)
            self.assertIn('Resumed 5 of 6',self.launch())
            row,_=v.read_record(path)
        self.assertEqual(self.calls,['LiveCheck']*5)

    def test_wrong_launch_or_unrelated_failure(self):
        self.launch()
        self.calls.clear()
        ledger=v.Ledger(self.root,self.ledger,v.inputs(self.root,self.ps,self.groups))
        path=self.logs/'LiveCheck.log'
        body=path.read_text(encoding='utf-8')
        for bad in [body.replace('graphicsadapter=1','graphicsadapter=0'),body.replace('LiveCheck.log','TinyCheck.log'),
                    body.replace('QA-CL-321','QA-CL-111'),body.replace('second PASS','other PASS'),
                    body+'\nFatal error: broken',body+body]:
            with self.assertRaises(ValueError):
                ledger.check_log('LiveCheck','LiveCheck',path,bad,'LiveCheck passed')
        with self.assertRaises(ValueError):
            v.Ledger(self.root,self.ledger,v.inputs(self.root,self.ps,[self.names[:-1]]))
        with v.exclusive(self.logs):
            with self.assertRaises(OSError):self.launch()
        self.assertFalse(self.calls)

    def test_failed_write_or_exit(self):
        with mock.patch.object(v.os,'fsync',side_effect=OSError('interruption')):
            with self.assertRaises(OSError):self.launch()
        self.assertFalse((self.ledger/'run.json').exists())
        self.assertTrue(list(self.ledger.glob('*.tmp')))
        original=self.fake
        def failed(*args,**kwargs):
            proc=original(*args,**kwargs)
            proc.returncode=1
            return proc
        with mock.patch.object(self,'fake',side_effect=failed):
            with self.assertRaises(ValueError):self.launch()
        self.assertFalse(list(self.ledger.glob('*.pass.json')))
        self.assertIn('Resumed 0 of 6',self.launch())

    def test_no_raw_stdout(self):
        for value,code,err in [(b'LiveCheck passed\n',0,b''),(b'salt'+base64.b64encode(b'LiveCheck passed'),1,b''),
                               (b'salt'+base64.b64encode(b'LiveCheck passed'),0,b'warning'),
                               (b'salt'+base64.b64encode(b'LiveCheck passed again'),0,b''),
                               (b'salt'+base64.b64encode(b'LiveCheck passed\nTinyCheck passed'),0,b'')]:
            with self.assertRaises(ValueError):
                v.original('LiveCheck','salt',subprocess.CompletedProcess([],code,value,err))

    def test_typed_powershell(self):
        # Only constant blocks are executed. Never invoke a verifier.
        ps=shutil.which('pwsh') or shutil.which('powershell')
        for block,ok in [("'LiveCheck passed'",True),("42",False),("'LiveCheck passed';'LiveCheck passed'",False)]:
            cmd=v.invocation('LiveCheck',False,'salt').replace(r"& .\Verify.ps1 -Only @('LiveCheck')",'& { '+block+' }')
            self.assertNotIn('Verify.ps1',cmd)
            proc=subprocess.run([ps,'-NoProfile','-NonInteractive','-Command',cmd],cwd=self.root,
                                capture_output=True,creationflags=subprocess.CREATE_NO_WINDOW)
            if ok:self.assertEqual(v.original('LiveCheck','salt',proc),'LiveCheck passed')
            else:self.assertNotEqual(proc.returncode,0)

    def test_typed_failure(self):
        # Simulate the warning and terminal throw in Verify.ps1, without running that script.
        ps=shutil.which('pwsh') or shutil.which('powershell')
        for extra,case in [('', 'LiveCheck'),("'unexpected'; ", 'LiveCheck'),('', 'TinyCheck')]:
            block=extra+"Write-Warning 'LiveCheck failed. Missing result fake'; throw 'Unreal checks failed on "+case+"'"
            cmd=v.invocation('LiveCheck',False,'salt').replace(r"& .\Verify.ps1 -Only @('LiveCheck')",'& { '+block+' }')
            self.assertNotIn('Verify.ps1',cmd)
            proc=subprocess.run([ps,'-NoProfile','-NonInteractive','-Command',cmd],cwd=self.root,
                                capture_output=True,creationflags=subprocess.CREATE_NO_WINDOW)
            if extra or case!='LiveCheck':
                self.assertNotIn(proc.returncode,(0,23))
            else:
                self.assertEqual(proc.returncode,23,proc.stderr)
                self.assertFalse(proc.stderr)
                self.assertEqual(proc.stdout.strip(),b'salt!'+base64.b64encode(b'LiveCheck failed. Missing result fake'))
            with self.assertRaises(ValueError):v.original('LiveCheck','salt',proc)

if __name__=='__main__':unittest.main()
