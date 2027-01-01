"""Review a short, frame-exact animation in the Development Editor, never the Windows game.

Examples after building the project
    python -B Rounds/RecordTake.py Gunplay 8 175 Kestrel --height 1080
    python -B Rounds/RecordTake.py Portraits 883 135 PortraitTurn --height 1080
    python -B Rounds/RecordTake.py Lifeline 1140 180 Rescue01 --height 1080 --detail
    python -B Rounds/RecordTake.py Roster 48 300 Showcase01 --height 1080
The scenario must be available in your version. Use a new take name each time.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
from subprocess import run, PIPE, DEVNULL, CREATE_NO_WINDOW
import argparse, re, shutil, hashlib
from PIL import Image

root=Path(__file__).resolve().parents[1]
scenarios=('Heirloom','FirstLight','MotionAudit','Gunplay','Portraits','Impact','Regalia','Horizon','FieldKit',
           'Concourse','Helio','BrassArt','Crown','Skyvault','Mentor','Cistern','Argent','Sluice','PairLens')
# Name, native completion marker, fixed playback rate and isolated input script.
# Campaign through Lifeline replay actions with the same rules as the game.
routes={
    'Campaign':('HarborRun',30,'-FluxHarborRun -FluxRoute=0 -FluxSiege'),
    'Expedition':('HarborRun',30,'-FluxHarborRun -FluxRoute=1 -FluxSiege'),
    'Swarm':('HarborRun',30,'-FluxHarborRun -FluxRoute=2 -FluxSiege'),
    'Outlands':('FluxLinePlay',30,'-FluxHarborRun -FluxSiege -FluxRoute=4 -FluxHarborClass=97 -FluxHarborWorld=75037 -FluxLinePlay'),
    'Lifeline':('LifelineDepth',30,'-FluxLifeline -FluxLifelineDepth=1 -FluxLifelineLearner'),
    'LifelineFive':('LifelineDepth',30,'-FluxLifeline -FluxLifelineDepth=5 -FluxLifelineLearner'),
    'LifelineFinal':('LifelineDepth',30,'-FluxLifeline -FluxLifelineDepth=120 -FluxLifelineLearner'),
    'Crossing':('Crossing',30,'-FluxBreakshoreTrial -FluxCrossingTrial'),
    'Keelworks':('Keelworks',30,'-FluxDeck -FluxDeckReview -FluxDeckKeels'),
    'Roster':('OperatorWall',60,'-FluxDeck -FluxDeckReview -FluxDeckWall'),
    'OutlandsLine':('FluxLine',60,'-FluxOutlands -FluxOutlandsLine'),
    'Mainsail':('Mainsail',30,'-FluxOutlands -FluxMainsail'),
    'LifelineOps':('LifelineTrial',60,'-FluxLifeline -FluxAllGuests -FluxLifelineBudget'),
}
scenarios+=tuple(routes)
def require(condition, message):
    if not condition: raise ValueError(message)

def analyze(folder, dims, count):
    frames=sorted(folder.glob("Sequence*.png"))
    require(len(frames)==count,f'Expected {count} frames, captured {len(frames)}')
    previous=None
    worst=consecutive=0
    samples=set()
    for i,file in enumerate(frames):
        require(file.name==f"Sequence{i:05}.png",'Nonconsecutive sequence at '+file.name)
        with Image.open(file) as im:
            require(im.size==dims and im.format=='PNG',file)
            im.verify()
        h=hashlib.sha256(file.read_bytes()).digest()
        consecutive=consecutive+1 if h==previous else 1
        worst=max(worst,consecutive)
        previous=h
        samples.add(h)
    require(len(samples)>=2,'All frames are identical')
    return len(samples),worst

def capture(a):
    marker,fps,script=routes.get(a.scene,('',30 if a.scene=='FirstLight' else 60,'-Flux'+a.scene))
    require(1<=a.first<=144000 and 2<=a.count<=360, 'Choose 2 to 360 frames starting at tick 1 or later')
    require(re.fullmatch(r'[A-Za-z][A-Za-z0-9_-]{1,48}',a.name),'Use a short label such as Rifle01')
    ffmpeg=shutil.which(str(a.ffmpeg))
    require(ffmpeg, 'Pass --ffmpeg with a local FFmpeg executable')
    require(a.editor.name.lower()=='unrealeditor.exe' and a.editor.is_file(), 'Set --editor to UnrealEditor.exe')
    dest=root/'Saved/MotionReviews'
    dest.mkdir(exist_ok=True,parents=True)
    require(dest.resolve().is_relative_to(root/'Saved'),'Unexpected output folder')
    output=dest/(a.name+'.mp4')
    logfile=dest/(a.name+'.log')
    require(not output.exists() and not logfile.exists() and not output.with_suffix('.json').exists(), 'Choose a new take name')
    module=None
    if a.scene in routes and fps==30 and a.height==1080 and a.detail and not a.classic:
        import ShoreFilms
        module=ShoreFilms.digest(ShoreFilms.DLL)
    width=a.height*16//9
    with TemporaryDirectory(prefix='take-',dir=dest) as work:
        folder=Path(work).resolve()
        require(folder.parent==dest.resolve(),'Unexpected take path')
        stage=folder/'take.mp4'
        flags=[a.editor,root/'Flux.uproject','-game','-Multiprocess','-NoGamepad','-DisablePlugins=XInputDevice','-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False','-unattended','-NoSplash',
               '-UseFixedTimeStep',f'-FPS={fps}','-windowed',f'-ResX={width}',f'-ResY={a.height}',
               '-RenderOffscreen','-NoVSync','-NoSound','-NoLiveCoding',f'-abslog={logfile}',
               '-FluxTrial',*script.split(),'-FluxSequence',f'-SequenceFirst={a.first}',f'-SequenceCount={a.count}',
               '-UserDir='+folder.as_posix()+'/']
        if a.adapter is not None:
            flags.append(f'-graphicsadapter={a.adapter}')
        if a.detail:
            flags.extend(['-FluxAperture','-FluxGrade=2','-FluxEdges=3'])
        if a.scene in routes:
            flags.append('-FluxPace=60')
        if a.classic:
            variant={'MotionAudit':'CombatMotion','Horizon':'HorizonKit'}.get(a.scene,a.scene)
            require(variant in ('CombatMotion','HorizonKit','Heirloom','Gunplay','Portraits','Impact','Regalia','FieldKit','Concourse','Argent'),
                    'No direct comparison for that trial')
            flags.append('-Classic'+('Chest' if variant=='Heirloom' else variant))
            if variant=='Portraits':flags.append('-ClassicLacquer')
        # The temporary directory is private to this capture. Nothing is read
        # from the main Screenshots folder. Keep only the MP4, log and optional metrics.
        print('Capturing',a.scene,'in the editor',width,a.height,'at',fps,'Hz',flush=True)
        result=run(flags,cwd=root,creationflags=CREATE_NO_WINDOW,stdin=DEVNULL,timeout=1200)
        require(result.returncode==0,'Editor failed. See '+str(logfile))
        s=logfile.read_text(encoding='utf-8-sig',errors='replace')
        require(((marker+' ' if marker else '')+'complete PASS') in s and 'FluxSequence frame='+str(a.count)+' of='+str(a.count) in s and
                not re.search(r'complete FAIL|Fatal error:|Ensure condition failed|Failed to compile Material|FluxSequence (blocked|rejected)',s),
                'Check trial length and frame range in '+str(logfile))
        frames=folder/'Saved/Screenshots'
        unique,hold=analyze(frames,(width,a.height),a.count)
        print('Examined',a.count,'images, distinct',unique,'longest identical hold',hold,'frame(s)',flush=True)
        common=[ffmpeg,'-nostdin','-hide_banner','-v','error','-xerror','-threads','2']
        run([*common,'-f','image2','-framerate',str(fps),'-start_number','0',
             '-i',str(frames/'Sequence%05d.png'),'-an','-c:v','libx264','-preset','medium',
             '-crf','15','-pix_fmt','yuv420p','-threads','2','-movflags','+faststart',
             '-metadata','title=Fluxfall | '+a.name,'-n',stage],check=True,creationflags=CREATE_NO_WINDOW)
        decoded=run([*common,'-i',stage,'-map','0:v:0','-f','null','-','-progress','pipe:1'],
                    check=True,creationflags=CREATE_NO_WINDOW,capture_output=True,text=True)
        reports=re.findall(r'^frame=(\d+)',decoded.stdout,re.M)
        require(reports and int(reports[-1])==a.count,'Encoded movie frame count mismatch')
        require(not output.exists(),'Name was taken during export')
        stage.rename(output)
        if module:
            ShoreFilms.save(ffmpeg,a.first,a.scene,output,logfile,frames,a.count,unique,hold,module)
        print(output.name,output.stat().st_size,'bytes',round(a.count/fps,3),'seconds, decoded',reports[-1],'frames')
    require(not folder.exists(),'Temporary capture folder still exists')

if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('scene',choices=scenarios)
    cli.add_argument('first',type=int)
    cli.add_argument('count',type=int)
    cli.add_argument('name')
    cli.add_argument('--height',type=int,choices=(720,1080,1440),default=1080)
    cli.add_argument('--editor',type=Path,default=Path.home()/'Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe')
    cli.add_argument('--ffmpeg',type=Path,default='ffmpeg.exe')
    cli.add_argument('--adapter',type=int,choices=range(16))
    cli.add_argument('--detail',action='store_true',help='Use Detail lighting with temporal super resolution at native output size')
    cli.add_argument('--classic',action='store_true')
    capture(cli.parse_args())

