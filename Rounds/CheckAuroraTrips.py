"""Exercise AuroraTrips entirely offline with temporary synthetic proof files.

    python -B Rounds/CheckAuroraTrips.py

No editor installation, native process, real player data or published evidence
is used. Only the roster and the source helpers come from the workspace.
"""
import contextlib
import io
import json
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import AuroraTrips as trips


BUILD = '++QA-CL-1'
HASH = '01'*32


def transcript(argv, hero=37, lost=False):
    """Small native-shaped records, independent of the parser's phase table."""
    rows = [
        'LogCsvProfiler: Display: Metadata set : commandline="" '+' '.join(argv[1:])+'""',
        'LogInit: ExecutableName: UnrealEditor-Cmd.exe',
        'LogInit: Build: '+BUILD,
        'LogInit: Command Line: '+' '.join(argv[3:])+' -game',
        f"LogModuleManager: InternalLoadLibrary: 'Flux' ('{trips.crew.DLL.as_posix()}')",
        "LogLoad: Game class is 'FluxMode'",
        'LogTemp: Display: HarborRun dock split 0.00s lamps=0 pin=0 hold=0.00 guardian=0 paid=0 '
        'hp=135.0 kills=0 shots=0 stall=0 range=1981.1',
    ]
    for i in range(3 if lost else 1):
        rows.append(f'LogTemp: Display: HarborRun down {15+15*i}.00s kills={i+1}')
    if lost:
        rows.append('LogTemp: Error: HarborRun journey FAIL retries route=4 '
                    f'hero={hero} seed={75000+hero} time=45.00 site=12 mask=3 deaths=3 hp=0.0 chart=0 map=0')
    else:
        age, distance = 50., 0.
        for step, phases in enumerate(((0,1,2,2), (3,7,2), (4,4,2), (5,7,2), (6,7,0))):
            for phase in phases:
                stamp = step + int(phase==2 or step==4 and phase==0)
                rows.append(f'LogTemp: Display: FluxLinePlay stop={step} site={12+5*step} stamps={stamp} '
                            f'stage=0 legs={step} phase={phase} chart=0 pin=3 goal=3 range=800.0 hp=135.0 '
                            f'time={age:.2f} metres={distance:.1f}')
                age += 9.
                distance += 44.
        rows.append(f'LogTemp: Display: FluxLinePlay complete PASS hero={hero} class={hero+60} '
                    f'seed={75000+hero} stamps=5 crossings=4 ferries=1 metres={distance-44:.1f} '
                    f'seconds={age-9:.2f} kills=17 deaths=1 shots=46 cover=2.13 writes=0')
    rows += ['LogExit: Exiting.', 'Log file closed, synthetic']
    return '\n'.join(rows)+'\n'


class CheckTrips(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.roster = trips.roster()
        cls.scratch = trips.ROOT/'Saved/Release14'
        cls.scratch.mkdir(parents=True, exist_ok=True)

    def setUp(self):
        stack = contextlib.ExitStack()
        self.addCleanup(stack.close)
        self.work = Path(stack.enter_context(tempfile.TemporaryDirectory(prefix='AuroraTest-',dir=self.scratch)))
        self.root = self.work/'Run'
        self.public = self.work/'Portable.json'
        self.fault = {}
        self.launches = []
        self.spec = dict(schema=1,editorBuild=BUILD,editorMtime=1,editorSha256=HASH,editorExeSha256=HASH,
                         runnerSha256=HASH,inputSha256=HASH,roster=self.roster)
        stack.enter_context(patch.object(trips,'PUBLIC',self.public))
        stack.enter_context(patch.object(trips,'inputs',return_value=self.spec))
        stack.enter_context(patch.object(trips.crew,'digest',return_value=HASH))
        stack.enter_context(patch.object(trips.subprocess,'run',side_effect=AssertionError('native launch')))
        stack.enter_context(patch.object(trips,'execute',side_effect=self.simulate))
        stack.enter_context(contextlib.redirect_stdout(io.StringIO()))

    def simulate(self, argv, directory):
        hero = int(directory.parent.name[4:])
        self.assertNotIn(directory,self.launches)
        self.launches.append(directory)
        self.assertFalse(list((directory/'User').iterdir()))
        self.assertIn('-UserDir='+(directory/'User').as_posix()+'/',argv)
        self.assertIn('-abslog='+str(directory/'Aurora.log'),argv)
        self.assertIn(f'-FluxHarborClass={hero+60}',argv)
        self.assertIn(f'-FluxHarborWorld={hero+75000}',argv)
        for flag in ('-FluxRoute=4','-NoGamepad','-NullRHI','-FluxLinePlay','-FluxHarborRun',
                     '-UseFixedTimeStep','-FPS=30','-DisablePlugins=XInputDevice'):
            self.assertEqual(argv.count(flag),1)
        fault = self.fault.pop(hero,'')
        body = transcript(argv,hero,lost=fault=='loss')
        if fault in ('interrupt','timeout'):
            body = body.partition('FluxLinePlay stop=1')[0]
        (directory/'Aurora.log').write_bytes(body.encode())
        (directory/'Console.txt').write_bytes(b'')
        if fault=='interrupt':
            raise KeyboardInterrupt
        if fault=='timeout':
            return 'timeout'
        return 0

    def test_reader(self):
        row = self.roster[37]
        argv = trips.command(row,self.root)
        sample = transcript(argv)
        read = lambda text: trips.validate(text,row,argv,BUILD,0)
        self.assertEqual(read(sample)['status'],'pass')
        self.assertEqual(read(transcript(argv,lost=True))['status'],'loss')
        for target, replacement in [
            ('-FluxHarborClass=97','-FluxHarborClass=98'), ('-FluxHarborWorld=75037','-FluxHarborWorld=712'),
            ('-FluxLinePlay',''), ('-NullRHI','-windowed'), ('-FluxTrial','-FluxTrial -FluxShots'),
            ('-NoGamepad',''), ('-FluxRoute=4','-FluxRoute=3'), ('-FPS=30','-FPS=60'),
            ('-UserDir=','-UserDir=Other'), ('-abslog=','-abslog=Other'),
            ('ExecutableName: UnrealEditor-Cmd.exe','ExecutableName: Flux.exe'),
            ('Build: '+BUILD,'Build: old'), ('LogLoad: Game class','Other: Game class'),
            ('site=17','site=12'), ('stamps=3','stamps=4'), ('legs=2','legs=1'),
            ('stage=0 legs=0','stage=1 legs=0'), ('site=12 stamps=0','site=32 stamps=0'),
            ('phase=7','phase=3'), ('hp=135.0 time=50','hp=0.0 time=50'), ('paid=0','paid=1'),
            ('seed=75037','seed=75036'), ('hero=37','hero=34'), ('class=97','class=90'),
            ('metres=0.0','metres=5.0'), ('crossings=4','crossings=3'), ('ferries=1','ferries=0'),
            ('seconds=185.00','seconds=186.00'), ('kills=17','kills=0'), ('shots=46','shots=0'),
            ('deaths=1','deaths=0'), ('writes=0','writes=1'), ('writes=0','writes=0 extra'),
            ('LogExit: Exiting.', 'LogTemp: Error: runtime fault\nLogExit: Exiting.'),
            ('LogExit: Exiting.', 'LogTemp: Display: HarborRun journey PASS\nLogExit: Exiting.'),
            ('LogExit: Exiting.', 'Ensure condition failed\nLogExit: Exiting.'),
            ('Log file closed','left open')]:
            with self.subTest(target=target):
                self.assertIn(target,sample)
                with self.assertRaises(ValueError):
                    read(sample.replace(target,replacement))
        for body in (sample+sample, sample.replace('LogExit:', 'LogTemp: Display: FluxLinePlay stop=0\nLogExit:'),
                     transcript(argv,lost=True).replace('retries','isolation')):
            with self.assertRaises(ValueError):
                read(body)
        with self.assertRaises(ValueError):
            trips.validate(sample,row,argv,BUILD,1)

    def test_ids(self):
        self.assertEqual(trips.selection('59,0,37'),[0,37,59])
        self.assertEqual(trips.selection(None),list(range(60)))
        for invalid in ('',',', '0,00','61','60','-1','2,','3,b', '1.5'):
            with self.assertRaises(ValueError):
                trips.selection(invalid)
        with self.assertRaises(ValueError):
            trips.run_directory(trips.ROOT/'Rounds',False)

    def test_dispatch_timing(self):
        row = self.roster[37]
        argv = trips.command(row,self.root)
        sample = transcript(argv)
        read = lambda text: trips.validate(text,row,argv,BUILD,0)
        # Two valid cover deflections can take three seconds off the relay.
        braced = sample.replace('time=122.00','time=115.50').replace('time=131.00','time=118.04')
        self.assertEqual(read(braced)['stops'][2]['stampSeconds'],118.04)
        with self.assertRaisesRegex(ValueError,'shortened hold at 22'):
            read(braced.replace('time=118.04','time=117.50'))
        with self.assertRaisesRegex(ValueError,'shortened hold at 27'):
            read(sample.replace('time=149.00','time=142.00'))
        with self.assertRaisesRegex(ValueError,'impossible travel'):
            read(sample.replace('time=59.00','time=50.10'))
        with self.assertRaisesRegex(ValueError,'unexpected dispatch sequence'):
            read(sample.replace('phase=7','phase=3',1))

    def test_complete_resume(self):
        self.fault={0:'loss',1:'timeout',2:'interrupt'}
        with self.assertRaises(ValueError):
            trips.audit(self.root,[0,1,37],run=True)
        with self.assertRaises(KeyboardInterrupt):
            trips.audit(self.root,[2],run=True,resume=True)
        earlier = self.root/'Hero00/0001/Aurora.log'
        original = earlier.read_bytes()
        with self.assertRaises(ValueError):
            trips.audit(self.root,[37],publish=True)
        self.assertFalse(self.public.exists())
        trips.audit(self.root,[37])
        report = trips.audit(self.root,list(range(60)),run=True,resume=True)
        self.assertFalse(self.public.exists())
        self.assertEqual(len(self.launches),63)
        self.assertEqual(earlier.read_bytes(),original)
        for key,value in [('operators',60),('earlierAttempts',3),('earlierLosses',1),('interruptions',2),
                          ('earlierDefeats',5),('finalDefeats',60),('stamps',300),('crossings',240),
                          ('ferries',60),('firstAttemptClears',57),('writes',0)]:
            self.assertEqual(report['totals'][key],value)
        self.assertEqual(trips.audit(self.root,list(range(60)),publish=True),report)
        self.assertEqual(json.loads(self.public.read_bytes()),report)
        self.assertNotIn(str(self.work),self.public.read_text('ascii'))
        self.assertEqual(trips.audit(self.root,list(range(60)),compare=True),report)
        trips.audit(self.root,[0,2],run=True,resume=True)
        self.assertEqual(len(self.launches),63)
        self.public.write_bytes(b'{}')
        with self.assertRaises(ValueError):
            trips.audit(self.root,list(range(60)),compare=True)
        # A changed original loss must still block reuse of its later win.
        stamp = earlier.stat()
        earlier.write_bytes(original.replace(b'kills=3',b'kills=4'))
        os.utime(earlier,ns=(stamp.st_atime_ns,stamp.st_mtime_ns))
        with self.assertRaises(ValueError):
            trips.audit(self.root,[0],run=True,resume=True)
        self.assertEqual(len(self.launches),63)

    def test_evidence(self):
        trips.audit(self.root,[4,5,6,7],run=True)
        pre = self.root/'Hero04/0001'
        (pre/'User/slot.sav.bak').write_bytes(b'changed')
        log = self.root/'Hero05/0001/Aurora.log'
        log.write_bytes(log.read_bytes().replace(b'kills=17',b'kills=18'))
        record = self.root/'Hero06/0001/Result.json'
        record.write_bytes(record.read_bytes().replace(b'"shots":46',b'"shots":12'))
        (self.root/'Hero07/0001/Console.txt').write_bytes(b'LogOutputDevice: Error: issue')
        for i in range(4,8):
            with self.assertRaises(ValueError):
                trips.audit(self.root,[i],run=True,resume=True)
        self.assertEqual(len(self.launches),4)
        self.spec['editorSha256']='ba'*32
        with self.assertRaises(ValueError):
            trips.audit(self.root,[12],run=True,resume=True)
        self.assertEqual(len(self.launches),4)


if __name__=='__main__':
    unittest.main()
