"""Test chapter selection and failed installs in a temporary tree with synthetic bytes."""
from contextlib import ExitStack, redirect_stdout
from io import StringIO
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
from unittest.mock import patch
import sys
import unittest

import RecordTake
import ShoreFilms as films


def synthetic(scene,first=100,count=61):
    marker,hz,params=RecordTake.routes[scene]
    if hz!=30:raise ValueError(scene)
    return (
        'LogInit: Command Line: -Multiprocess -NoGamepad -DisablePlugins=XInputDevice -unattended -NoSplash '
        '-UseFixedTimeStep -FPS=30 -windowed -ResX=1920 -ResY=1080 -RenderOffscreen -NoVSync -NoSound -NoLiveCoding '
        f'-FluxTrial {params} -FluxSequence -SequenceFirst={first} -SequenceCount={count} '
        '-UserDir="C:/Game Build/Saved/MotionReviews/take-test/" -graphicsadapter=0 '
        '-FluxAperture -FluxGrade=2 -FluxEdges=3 -FluxPace=60 -game\n'
        f'LogTemp: Display: FluxSequence frame=1 of={count} time={first/hz:.4f}\n'
        f'LogTemp: Display: FluxSequence frame={count} of={count} time={(first+count-1)/hz:.4f}\n'
        f'LogTemp: Display: {marker} complete PASS\n'
        'LogExit: Exiting.\nLog file closed, 00\n')


class Publication(unittest.TestCase):
    def test_release_status_and_build(self):
        import FarShoreNotes as notes
        import FrameTable
        with TemporaryDirectory() as tmp, ExitStack() as stack:
            root=Path(tmp)
            stack.enter_context(patch.object(notes,'ROOT',root))
            stack.enter_context(patch.object(notes,'MOVIES',[]))
            benchmark=stack.enter_context(patch.object(FrameTable,'published'))
            benchmark.return_value={'sourceSha256':{'UnrealEditor-Flux.dll':'editor-A'}}
            frames=stack.enter_context(patch.object(films,'release',return_value='editor-B'))
            review=stack.enter_context(patch.object(films,'verify'))
            for state,problem in [('Development','draft'),('Release','native gameplay')]:
                (root/notes.MARKDOWN).write_text(
                    f'**{state} changelog · December 31, 2026**\n\n## Watch the new crews\n',
                    encoding='utf-8')
                with self.assertRaisesRegex(ValueError,problem):
                    notes.require_release()
            benchmark.assert_not_called()
            notes.MOVIES.append(('test',))
            with self.assertRaisesRegex(ValueError,'different builds'):
                notes.require_release()
            review.assert_not_called()
            frames.return_value='editor-A'
            notes.require_release()
            review.assert_called_once_with()


class Transcript(unittest.TestCase):
    def test_capture(self):
        for scene,(_,rate,_) in RecordTake.routes.items():
            if rate==30:
                self.assertEqual(films.transcript(synthetic(scene),scene,100,61),[3.3333,5.3333])

    def test_errors(self):
        good=synthetic('Campaign')
        for before,after in [
            ('-FluxRoute=0','-FluxRoute=2'),('-FluxRoute=0','-FluxRoute=0 -FluxRoute=1'),
            ('-FluxSiege','-FluxSiege -FluxBots'),('-FluxSiege','-FluxSiege -ClassicMotion'),
            ('-NoGamepad',''),('-DisablePlugins=XInputDevice',''),('-FPS=30','-FPS=60'),
            ('-FPS=30','-FPS=30 -fps=60'),('-ResX=1920','-ResX=1440'),('-ResY=1080','-ResY=720'),
            ('-RenderOffscreen',''),('-unattended',''),('-UseFixedTimeStep',''),('-FluxTrial',''),
            ('-SequenceFirst=100','-SequenceFirst=500'),('-SequenceCount=61','-SequenceCount=59'),
            ('-game','-game -NullRHI'),('-game','-game -UserDir=Other'),('take-test/','take-test/../../bad/'),
            ('frame=1 ','frame=3 '),('frame=61 ','frame=51 '),('of=61','of=60'),('time=5.3333','time=4.2000'),
            ('LogExit: Exiting.',''),('Log file closed,',''),('complete PASS','complete FAIL'),
            ('LogTemp: Display:','LogTemp: Error:'),('LogExit:','Ensure condition failed\nLogExit:'),
            ('LogExit:','FluxSequence blocked\nLogExit:'),('LogExit:','Failed to compile Material\nLogExit:')]:
            with self.subTest(rule=before,change=after):
                invalid=good.replace(before,after)
                self.assertNotEqual(invalid,good)
                with self.assertRaises(ValueError):films.transcript(invalid,'Campaign',100,61)
        for bad in (good+good,synthetic('Outlands'),synthetic('Lifeline'),synthetic('Swarm')):
            with self.assertRaises(ValueError):films.transcript(bad,'Campaign',100,61)


class Reel(unittest.TestCase):
    def setUp(self):
        stack=ExitStack()
        self.addCleanup(stack.close)
        root=Path(stack.enter_context(TemporaryDirectory(prefix='shore-films-'))).resolve()
        stack.enter_context(patch.multiple(films,CAPTURES=root/'takes',PREVIEWS=root/'release',
                                           DLL=root/'engine',INDEX=root/'ShoreFilms.json'))
        stack.enter_context(redirect_stdout(StringIO()))
        self.notes=SimpleNamespace(MOVIES=[])
        stack.enter_context(patch.dict(sys.modules,FarShoreNotes=self.notes))
        self.decode=stack.enter_context(patch.object(films,'examine',return_value=None))
        films.CAPTURES.mkdir()
        films.PREVIEWS.mkdir()
        films.DLL.write_bytes(b'synthetic module')
        self.editor=films.digest(films.DLL)
        (root/'FarShoreFrames.json').write_bytes(films.encode({'editorSha256':self.editor}))
        self.rows={}
        for key,(scene,first,count) in films.CHAPTERS.items():
            label=key+'Retake02'
            video=films.CAPTURES/(label+'.mp4')
            log=video.with_suffix('.log')
            video.write_bytes(('dummy '+key).encode('ascii'))
            log.write_text(synthetic(scene,first,count),encoding='ascii')
            row=dict(scene=scene,first=first,count=count,bytes=video.stat().st_size,
                     width=1920,height=1080,detail=True,fps=30,
                     editorSha256=self.editor,sha256=films.digest(video),nativeSequenceSha256=films.digest(log),
                     logSha256=films.digest(log),maxMeanError=.405,changed=count-2,contrast=77.5,
                     distinct=count,longestHold=1)
            self.rows[key]=row
            video.with_suffix('.json').write_bytes(films.encode(row))
        self.select(films.CHAPTERS)

    def select(self,keys,cue=33):
        self.notes.MOVIES=[(k,'','','',cue,30,'','') for k in keys]
        self.takes=[k+'='+k+'Retake02' for k in keys]

    def files(self):
        return {p.name:p.read_bytes() for p in films.INDEX.parent.rglob('*') if p.is_file()}

    def test_manifest(self):
        films.publish(self.takes,'fake')
        rows=films.verify()
        self.assertEqual(len(rows),8)
        for name,value in dict(scene='Swarm',file='../escape',take='../../escape',first=0,
                             count=33,cue=34,bytes=113,fps=60,width=1280,height=720,detail=False,
                             editorSha256='f'*64,sha256='a'*64,nativeSequenceSha256=rows['gates']['nativeSequenceSha256'],
                             logSha256='broken',maxMeanError=4.,changed=0,contrast=0.,distinct=42,
                             longestHold=8,clock=[0.,3.7]).items():
            with self.subTest(field=name):
                test={**rows,'warden':{**rows['warden'],name:value}}
                with self.assertRaises(ValueError):films.validate(test,self.editor)
        with self.assertRaises(ValueError):films.validate(dict(list(rows.items())[1:]),self.editor)

    def test_subset_and_cue(self):
        keys=('warden','gates','expedition','storm','tender')
        self.select(keys)
        before=self.files()
        films.preflight(self.takes,'fake')
        self.assertEqual(self.files(),before)
        self.assertEqual(self.decode.call_count,5)
        self.assertTrue(all(c.args[1].parent==films.CAPTURES for c in self.decode.call_args_list))
        films.publish(self.takes,'fake')
        self.select(keys,49)
        films.publish(self.takes,'fake')
        self.assertEqual({k:d['cue'] for k,d in films.verify().items()},dict.fromkeys(keys,49))
        for wrong,cue in [(keys,0),(keys,210),(keys,1.5),(keys+('typo',),1),
                          (keys+('gates',),2),(keys[1:]+('lift',),1)]:
            with self.subTest(keys=wrong,cue=cue):
                self.select(wrong,cue)
                with self.assertRaises(ValueError):films.catalogue()

    def test_swapped_windows(self):
        before=self.files()
        for a,b in [('warden','gates'),('lift','tender'),('storm','lantern'),('warden','lift')]:
            with self.subTest(left=a,right=b):
                pairs=[k+'='+({a:b,b:a}.get(k,k))+'Retake02' for k in films.CHAPTERS]
                with self.assertRaisesRegex(ValueError,'wrong take'):films.publish(pairs,'fake')
                self.assertEqual(self.files(),before)

    def test_late_failure(self):
        key=next(reversed(films.CHAPTERS))
        path=films.CAPTURES/(key+'Retake02.json')
        path.write_bytes(films.encode(dict(self.rows[key],longestHold=8)))
        before=self.files()
        with self.assertRaisesRegex(ValueError,'motion evidence'):films.publish(self.takes,'fake')
        self.assertEqual(self.files(),before)
        path.write_bytes(films.encode(self.rows[key]))
        before=self.files()
        self.decode.side_effect=[None]*(len(self.takes)-1)+[ValueError('bad decode')]
        with self.assertRaisesRegex(ValueError,'bad decode'):films.publish(self.takes,'fake')
        self.assertEqual(self.files(),before)

    def test_destination_conflict(self):
        name,_=films.catalogue()[next(reversed(films.CHAPTERS))]
        (films.PREVIEWS/name).write_bytes(b'different existing clip')
        before=self.files()
        with self.assertRaisesRegex(ValueError,'existing release'):films.publish(self.takes,'fake')
        self.assertEqual(self.files(),before)

    def test_orphaned_clip(self):
        self.select(('warden','gates','expedition','storm','tender'))
        (films.PREVIEWS/'Shore-lift-130.mp4').write_bytes(b'not in this selection')
        before=self.files()
        with self.assertRaisesRegex(ValueError,'unlisted release'):films.preflight(self.takes,'fake')
        self.assertEqual(self.files(),before)

    def test_rollback(self):
        # Keep a valid pre-existing clip and existing index on an I/O fault.
        (films.PREVIEWS/films.catalogue()['lift'][0]).write_bytes((films.CAPTURES/'liftRetake02.mp4').read_bytes())
        films.INDEX.write_bytes(b'previous index')
        before=self.files()
        def fail(src,dst,size):
            dst.write(src.read(3))
            raise OSError('disk full')
        with patch.object(films.shutil,'copyfileobj',fail),self.assertRaises(OSError):
            films.publish(self.takes,'fake')
        self.assertEqual(self.files(),before)


if __name__=='__main__':unittest.main()
