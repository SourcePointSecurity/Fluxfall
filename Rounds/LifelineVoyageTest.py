"""CPU-only voyage checks. No editor, builds, fake wins or connected controller.

python -B Rounds/LifelineVoyageTest.py --historical

The default suite needs the project and the existing local editor files for
fingerprinting. --historical also replays the parser against the previous G3
and G4 engine logs in place. Those old logs never enter a new campaign.
All scratch work uses a temporary child of Saved/Release14.
"""
from __future__ import annotations

import argparse
from collections import Counter
from contextlib import redirect_stdout
import io
from pathlib import Path
import re
import sys
import tempfile
import time
import unittest
from unittest.mock import patch

sys.dont_write_bytecode = True
import LifelineVoyage as v


class Voyage(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.identity = v.build()

    def test_schedule(self):
        self.assertEqual(v.levels(True), tuple(range(1, 241)))
        self.assertEqual(v.levels()[:120], tuple(range(1, 121)))
        self.assertEqual(len(v.levels()), 138)
        self.assertEqual(sorted({v.route(757, w)['chapter'] for w in v.VETERANS}), list(range(1, 13)))
        self.assertEqual(sorted({v.route(757, w)['rule'] for w in v.VETERANS}), list(range(10)))
        self.assertEqual({v.route(757, w)['coast'] for w in v.VETERANS}, set(v.COASTS))
        self.assertTrue({121, 125, 180, 239, 240} <= set(v.VETERANS))
        self.assertEqual(v.selection('1,3-5,120-121,240', v.levels()), (1, 3, 4, 5, 120, 121, 240))
        for wrong in ('0', '1,1', '3-7,5', '7-3', '-9', '', '1,', '241', '134', '001', '5,abc'):
            with self.assertRaises(ValueError):
                v.selection(wrong, v.levels())
        self.assertEqual(len(v.districts()), 450)
        for seed in (1, 757, 89842, 2_000_000_000):
            for first in (1, 121):
                rows = [v.route(seed, w) for w in range(first, first + 120)]
                self.assertEqual(Counter(r['coast'] for r in rows), dict(inland=90, beach=10, ocean=10, channels=10))
                self.assertEqual(len({r['stageSeed'] for r in rows}), 120)
                self.assertEqual(len({r['boss'] for r in rows[9::10]}), 12)
                self.assertTrue(all(len(set(r['jobs'].split(','))) == 2 for r in rows))
        self.assertEqual(v.route(757, 3)['area'], 418)
        self.assertEqual(v.districts()[418], 'Winding Yard')
        self.assertEqual(v.route(757, 121)['stageSeed'], 2671829314)
        self.assertEqual(v.route(757, 125)['jobs'], '0,2')

    def test_split_clock_and_frame_prefix(self):
        table = v.clock_table()
        ticks = [1]
        for _ in range(17):
            ticks.append(v.next_split(ticks[-1]))
        self.assertGreater(ticks[-1], 10000)
        def row(k):
            return dict(t=round(table[k], 2), phase=2, stop=1, committed=2)
        splits = [row(k) for k in ticks]
        stamps = [(0., (k + 1) % 1000) for k in ticks]
        frames = ticks[-1] + 11
        v.check_splits(splits, stamps, frames)
        late = stamps.copy()
        late[9] = (0., (ticks[9] + 2) % 1000)
        v.check_splits(splits, late, frames)
        for j, d in ((0, 1), (9, 2), (9, -1)):
            bad = stamps.copy()
            bad[j] = (0., (ticks[j] + 1 + d) % 1000)
            with self.assertRaises(ValueError):
                v.check_splits(splits, bad, frames)
        for k in (ticks[9] - 1, ticks[9] + 1):
            bad, hdr = splits.copy(), stamps.copy()
            bad[9], hdr[9] = row(k), (0., (k + 1) % 1000)
            with self.assertRaises(ValueError):
                v.check_splits(bad, hdr, frames)
        for perm in (ticks[1:], ticks[:-1], ticks[:8] + ticks[9:],
                     ticks[:8] + ticks[7:], ticks[:8] + ticks[9:7:-1] + ticks[10:]):
            with self.assertRaises(ValueError):
                v.check_splits([row(k) for k in perm], [(0., (k + 1) % 1000) for k in perm], frames)
        action = [row(1), dict(row(93), committed=1)]
        v.check_splits(action, [(0., 2), (0., 94)], 94)
        with self.assertRaises(ValueError):
            v.check_splits(action, [(0., 2), (0., 95)], 94)
        with self.assertRaises(ValueError):
            v.check_splits(splits, stamps, v.next_split(ticks[-1]))

    def test_cli_is_offline_by_default(self):
        for bad in ('Saved', 'Saved/Release14', 'Saved/Release14/../escape',
                    'Saved/Release14/a/b', 'Rounds/Invalid', 'Saved/Release14/Space Here'):
            with self.assertRaises(ValueError):
                v.folder_for(bad)
        with patch.object(v.subprocess, 'Popen', side_effect=AssertionError('unexpected subprocess')), \
                redirect_stdout(io.StringIO()):
            self.assertEqual(v.main([]), 0)
            self.assertEqual(v.main(['--all-veteran', '--lean', '--only', '121-240']), 0)
            for bad in (['--run'], ['--resume'], ['--check'], ['--retry-errors'], ['--guide'],
                        ['--seed', '0'], ['--seed', '2000000001'], ['--export', '--only', '1'],
                        ['--compare', 'other'], ['--compare', 'other', '--check']):
                with self.assertRaises(ValueError):
                    v.main(bad)

    def test_private_failed_launch(self):
        # A technical failure with no editor output must remain an error.
        with tempfile.TemporaryDirectory(dir=v.SAVED, prefix='VoyageQA_') as tmp:
            root = v.folder_for(tmp)
            plan = v.settings(root, 757, False, True, self.identity)
            v.publish(root / 'plan.json', plan)
            (root / 'owner.lock').write_bytes(b'1')
            with v.owner(root):
                with self.assertRaises(OSError), v.owner(root):
                    self.fail('Exclusive lock failed')
            self.assertEqual(v.audit(root, plan), {})
            stage = root / 's001'
            stage.mkdir()
            trial = v.attempt_path(stage, 1)
            trial.mkdir()
            (trial / 'profile').mkdir()
            (trial / 'console.txt').write_bytes(b'')
            launch = v.launch_record(trial, 1, plan, time.time_ns())
            v.publish(trial / 'launch.json', launch)
            with self.assertRaises(OSError):
                v.audit(root, plan)
            with self.assertRaises(ValueError):
                v.publish(trial / 'launch.json', launch)
            status = dict(launchSha256=v.digest(v.document(launch)), finishedNs=time.time_ns(),
                          pid=0, exitCode=-1, fault='launch-error')
            v.publish(trial / 'exit.json', status)
            rejected = v.verify_result(trial, 1, plan)
            self.assertEqual(rejected['state'], 'rejected')
            self.assertTrue(rejected['retryable'])
            self.assertNotIn('outcome', rejected)
            v.publish(trial / 'receipt.json', rejected)
            history = v.audit(root, plan)
            self.assertEqual(v.pending(history, (1, 2), False), [2])
            self.assertEqual(v.pending(history, (1, 2), True), [1, 2])
            with self.assertRaises(ValueError):
                v.report(plan, history)
            with self.assertRaises(ValueError):
                v.report(dict(plan, lean=True), history)
            with self.assertRaises(ValueError):
                v.audit(root, dict(plan, seed=758))
            with self.assertRaises(ValueError):
                v.audit(root, dict(plan, build=dict(self.identity, moduleSha256='0'*64)))
            with patch.object(v.subprocess, 'Popen', side_effect=AssertionError('unexpected subprocess')), \
                    redirect_stdout(io.StringIO()):
                with self.assertRaises(ValueError):
                    v.main(['--check', '--out', str(root), '--only', '1'])
                with self.assertRaises(ValueError):
                    v.main(['--export', '--out', str(root)])
            (trial / 'console.txt').write_bytes(b'changed')
            with self.assertRaises(ValueError):
                v.audit(root, plan)
            (trial / 'profile' / 'test.SAV').write_bytes(b'')
            with self.assertRaises(ValueError):
                v.private(trial / 'profile')

    def test_approval_scope(self):
        args = v.argument_list(120, 757, False, Path('play.log'), Path('user'))
        for flag in ('-NoGamepad', '-DisablePlugins=XInputDevice', '-NullRHI', '-RenderOffscreen',
                     '-UseFixedTimeStep', '-FPS=30', '-FluxTest', '-FluxLifelineLearner',
                     '-FluxLifelineRescuePilot', '-FluxLifelineDepth=120', '-FluxLifelineDepthSeed=757'):
            self.assertEqual(args.count(flag), 1)
        self.assertFalse(any(x in ' '.join(args) for x in ('Cheat', 'Classic', 'Drift', 'CoachLances', 'Lean')))
        self.assertEqual(set(v.argument_list(120, 757, True, Path('play.log'), Path('user'))) - set(args),
                         {'-FluxLifelineLean'})
        self.assertEqual(len(v.receipt_shapes()), len(v.MISSION))
        self.assertEqual(v.file_hash(v.DLL), self.identity['moduleSha256'])
        self.assertEqual(v.file_hash(v.PROJECT), self.identity['projectSha256'])


def prior_samples():
    for group in ('DepthG3', 'DepthG4'):
        inventory = v.decode((v.SAVED / (group + '.log')).read_bytes())
        folder = Path(re.search(r'Isolated Lifeline tests at (.+)', inventory)[1])
        v.need(folder.parent == v.ROOT / 'Saved' / 'Verification' / 'Depth'
               and re.fullmatch('[a-f0-9]{32}', folder.name), 'Unexpected historical suite')
        for wave in (121, 125, 180, 239, 240):
            log = folder / f'Stage{wave}.log'
            args = v.argument_list(wave, 757, group == 'DepthG3', log, log.with_suffix(''))
            # The G3/G4 fixtures predate synchronous frame stamping. They
            # must match the historical launch exactly, including its flags.
            v.need(args.count('-NoLogThread') == 1, 'Current voyages must stamp on the game thread')
            args.remove('-NoLogThread')
            yield wave, group == 'DepthG3', log, args


class Historical(unittest.TestCase):
    def test_original_traces(self):
        # Direct replay of old gameplay records. Never construct an
        # authorization marker or a current-build receipt for an old run.
        results, sample = [], ({}, {})
        for wave, lean, log, argv in prior_samples():
            raw = log.read_bytes()
            current = v.argument_list(wave, 757, lean, log, log.with_suffix(''))
            with self.assertRaisesRegex(ValueError, 'raw launch flags'):
                v.mission(log, raw, current, '61469031', wave, 757, lean)
            row, _ = v.mission(log, raw, argv, '61469031', wave, 757, lean)
            self.assertEqual(row['result'], 'wipe' if lean and wave in (121, 239) else 'lift')
            self.assertEqual(row['writes'], 0)
            self.assertEqual(row['freight'] == 0, row['result'] != 'lift')
            self.assertEqual(row['nextStage'], wave + int(row['result'] == 'lift'))
            self.assertEqual(row['squadKills'], sum(m['kills'] for m in row['squad']))
            self.assertEqual(row['squadShots'], sum(m['shots'] for m in row['squad']))
            self.assertEqual(v.pending({wave: [dict(state='measured', outcome=row)]}, [wave], True), [])
            sample[lean][wave] = [dict(state='measured', outcome=row)]
            results.append(row)
        stats = v.totals(results)
        self.assertEqual(stats['outcomes'], dict(lift=8, wipe=2, timeout=0, fall=0))
        self.assertEqual(stats['lostLoad'], 14)
        self.assertEqual(stats['writes'], 0)
        with redirect_stdout(io.StringIO()):
            counts = v.compare(*sample, sorted(sample[0]))
            self.assertEqual(counts, {('lift', 'lift'): 3, ('lift', 'wipe'): 2})
            sample[1][121], sample[1][125] = sample[1][125], sample[1][121]
            with self.assertRaises(ValueError):
                v.compare(*sample, [121])

    def test_recovery_expiry(self):
        # The engine can exhaust the recovery timer with reserve left.
        # Verify that this stays a loss and can never create freight.
        wave, lean, log, _ = next(prior_samples())
        rows, _ = v.trace(v.decode(log.read_bytes()), wave)
        self.assertEqual(rows['complete PASS']['result'], 'wipe')
        c = rows['circuit']
        c['left'] = c['reserve'] - 1
        check = v.measure(rows, wave, 757, lean)
        self.assertEqual((check['result'], check['freight']), ('wipe', 0))
        c['left'] = c['reserve']
        with self.assertRaises(ValueError):
            v.measure(rows, wave, 757, lean)

    def test_reject_corruption(self):
        count = 0
        with tempfile.TemporaryDirectory(prefix='VoyageQA_', dir=v.SAVED) as tmp:
            changed = Path(tmp) / 'mutant.log'
            for wave, lean, log, argv in prior_samples():
                if wave != 121:
                    continue
                original = v.decode(log.read_bytes())
                def corrupt(before, after):
                    self.assertIn(before, original)
                    text = original.replace(before, after)
                    self.assertNotEqual(text, original)
                    changed.write_bytes(text.encode('utf-8'))
                    # Parse the corrupted bytes. This tests strict rejection
                    # without creating an isolated editor receipt.
                    with self.subTest(lean=lean, mutation=before), self.assertRaises(ValueError):
                        v.mission(changed, changed.read_bytes(), argv, '61469031', wave, 757, lean)
                for before, after in (
                    ('-NoGamepad', '-FakeNoGamepad'), ('-DisablePlugins=XInputDevice', '-NoXInput'),
                    ('-NullRHI', '-NullRHI -FooCheat'), ('-FPS=30', '-FPS=60'),
                    ('-FluxLifelineDepth=121', '-FluxLifelineDepth=120'),
                    ('-FluxLifelineDepthSeed=757', '-FluxLifelineDepthSeed=758'),
                    ('-FluxLifelineRescuePilot', '-ClassicLifelineStance'),
                    ('-FluxLifelineLearner', '-FluxLifelineDrift'), ('-FluxTest', '-FluxTest -FluxTest'),
                    ('-UserDir=', '-UserDir=elsewhere'), ('-abslog=', '-abslog=other'),
                    ('Flux.uproject', 'Unknown.uproject'), ('UnrealEditor-Flux.dll', 'UnrealEditor-Flux2.dll'),
                    ('Log file closed,', 'Log not closed,'), ('LogExit: Exiting.', 'LogTemp: Error: exit'),
                    ('Object subsystem successfully closed.', 'Ensure condition failed'),
                    ('clean=1', 'clean=0'), ('starter=2', 'starter=5'), ('writes=0', 'writes=1'),
                    ('wave=121', 'wave=120'), ('seed=757', 'seed=758'),
                    ('stageSeed=2671829314', 'stageSeed=2671829313'), ('district=Brine Mill', 'district=Unknown'),
                    ('jobs=2,1', 'jobs=0,1'), ('boss=24', 'boss=25'), ('turnWrites=0', 'turnWrites=4'),
                    ('learner=1', 'learner=0'), ('combos=0', 'combos=1'), ('load=7', 'load=80'),
                    ('t=0.03 phase=0', 't=0.13 phase=0'), ('phase=0 stop=0', 'phase=1 stop=0'),
                    ('eased=1', 'eased=0'), ('rescuePilot=1', 'rescuePilot=0'), ('depot=0', 'depot=3'),
                    ('rescued=6', 'rescued=5'), ('complete PASS', 'complete FAIL'),
                    ('wardMax=295753.81', 'wardMax=nan'), ('wardMax=295753.81', 'wardMax=295753.81 wardMax=0.00'),
                    ('LifelineDepth posture', 'LifelineDepth control'),
                    ('LifelineDepth split', 'LifelineDepth notsplit')):
                    corrupt(before, after)
                    count += 1
                if lean:
                    corrupt('result=wipe', 'result=lift')
                    corrupt('losses=1', 'losses=0')
                    corrupt('freight=0 level=', 'freight=7 level=')
                else:
                    corrupt('frames=10002', 'frames=10001')
                    corrupt('elapsed=333.44', 'elapsed=333.46')
                    corrupt('hold=21.50', 'hold=20.00')
                count += 3
        self.assertGreaterEqual(count, 80)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--historical', action='store_true')
    opt = cli.parse_args()
    suite = unittest.TestSuite()
    for cls in ([Voyage, Historical] if opt.historical else [Voyage]):
        suite.addTests(unittest.defaultTestLoader.loadTestsFromTestCase(cls))
    return int(not unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful())


if __name__ == '__main__':
    raise SystemExit(main())
