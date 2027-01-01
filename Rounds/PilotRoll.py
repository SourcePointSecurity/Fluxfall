"""Record and inspect an isolated series of real operator demonstrations (Unreal Editor only).

python -B Rounds/PilotRoll.py --first 0 --last 11
Inspect the resulting Saved/.../Saved/Reels directory, then use StageReels.py
--only pilot --partial --install PATH, CrewFilms.py --build and crew_planner.py.
"""
import argparse
import hashlib
import re
import subprocess
import time
from pathlib import Path
from StageReels import check,ROOT,LAYOUT

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--editor',type=Path,default=Path.home()/'Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe')
    parser.add_argument('--first',type=int,default=0)
    parser.add_argument('--last',type=int,default=11)
    parser.add_argument('--adapter',type=int,choices=range(16),default=0)
    parser.add_argument('--standard',action='store_true',help='Do not override the project lighting and antialiasing')
    opt=parser.parse_args()
    if not (0<=opt.first<=opt.last<LAYOUT['pilot']):
        parser.error('Choose an inclusive operator interval within the crew roster.')
    if opt.editor.name.lower()!='unrealeditor-cmd.exe' or not opt.editor.is_file():
        parser.error('Specify the installed UnrealEditor-Cmd.exe using --editor.')
    folder=ROOT/'Saved'/'PilotReviews'/('Roll_%02d_%02d_%d'%(opt.first,opt.last,time.time_ns()))
    if not folder.resolve().is_relative_to(ROOT/'Saved'):raise ValueError('Review folder is outside Saved')
    folder.mkdir(parents=True)
    log=folder/'Editor.log'
    print('Roll',folder,flush=True)
    flags=[opt.editor,ROOT/'Flux.uproject','-game','-Multiprocess','-NoGamepad','-DisablePlugins=XInputDevice',
           '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False',
           '-NoSound','-NoP4','-NoLiveCoding','-unattended','-NoSplash','-NoVSync','-RenderOffscreen',
           '-windowed','-ResX=1280','-ResY=720','-UseFixedTimeStep','-FPS=60','-FluxPace=60',
           f'-graphicsadapter={opt.adapter}',f'-abslog={log}','-UserDir='+folder.as_posix()+'/',
           '-FluxTrial','-FluxPilotFootage','-FluxFootage',f'-FluxPilotFrom={opt.first}',f'-FluxPilotTo={opt.last}']
    if not opt.standard:flags.extend(['-FluxAperture','-FluxGrade=2','-FluxEdges=3'])
    subprocess.run(flags,stdin=subprocess.DEVNULL,cwd=ROOT,timeout=1700,creationflags=subprocess.CREATE_NO_WINDOW,check=True)
    s=log.read_text('utf-8-sig',errors='replace')
    if (re.search('FAIL|Fatal error:|Ensure condition failed|Failed to compile Material|mesh .* : 0 sections',s) or
        s.count('PilotFootage complete PASS all operator reels')!=1):raise RuntimeError(f'Check {log}')
    ids=list(range(opt.first,opt.last+1))
    cast=[int(id) for id in re.findall(r'PilotFootage end (\d+) ',s)]
    keys=[int(id) for id in re.findall(r'Footage PASS key=pilot(\d+) frames=84 width=1280 ',s,re.I)]
    if cast!=ids or keys!=ids:raise RuntimeError(f'Missing or repeated cast in {log}, {cast}, {keys}')
    media=folder/'Saved'/'Reels'
    files=[media/f'pilot{i:02}.ffr' for i in ids]
    if set(files)!=set(media.glob('*.ffr')):raise RuntimeError(f'Unexpected media in {folder}')
    seen=set()
    for file in files:
        size,count,hz=check(file,thorough=True)
        digest=hashlib.sha256(file.read_bytes()).hexdigest()
        if digest in seen or (count,hz)!=(84,18):raise RuntimeError(file)
        seen.add(digest)
        print(file.name,size,digest,flush=True)
    print('Pilot roll PASS',len(seen),'casts,',len(seen)*84,'frames in',media,flush=True)

if __name__=='__main__':main()
