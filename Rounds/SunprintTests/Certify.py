"""Certify Sunprint assets and isolated combat math against an unpacked Fluxfall source tree."""
from pathlib import Path
import argparse,sys,os,shutil,subprocess,tempfile,math
import numpy as np
from PIL import Image
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('project',type=Path)
parser.add_argument('--blender',type=Path,help='Path to the Blender 5.3 executable')
args=parser.parse_args()
base=args.project.resolve()
art=base/'Art'
scripts=Path(__file__).resolve().parent
exe=args.blender or shutil.which('blender')
if not exe and os.name=='nt':
    exe=Path(os.environ['ProgramFiles'])/'Blender Foundation/Blender 5.3/blender.exe'
if not exe or not Path(exe).is_file():raise SystemExit('Supply --blender /path/to/blender')
exe=Path(exe).resolve()
for name in ['SunprintMotion.inl','AfterimageMotion.inl','SunprintRules.h','SunprintTrial.cpp','CrewRules.h','PathRules.h']:
    assert (base/'Source/Flux'/name).is_file(),name
for k in range(1,11):
    assert (base/f'Content/Models/plate{k}.tri').is_file(),k
def check_view_volume(name):
    # Bound all rotations by the actual sphere swept by Pose(). Conservative
    # frustum limits include 94 degrees plus the strongest dash and rail zoom.
    vertices=np.loadtxt(base/'Content/Models'/(name.lower()+'_device.tri'))[:,3:].reshape(-1,3)
    assert np.linalg.norm(vertices,axis=1).max()<9.71
    left=1000.
    aim=1000.
    for degrees in range(10,112):
        tan=math.tan(math.radians(degrees*.5))
        lens=tan/math.tan(math.radians(47))
        for depth in (86.,89.):
            radius=.82*9.71*lens
            y=-33.*lens
            proj=640./tan
            delta=radius*math.sqrt(depth*depth+y*y-radius*radius)
            # In a wider window the safe area gets larger. In 4:3 the
            # design width remains 1280, so the same horizontal bound applies.
            left=min(left,640.+proj*(depth*y-delta)/(depth*depth-radius*radius))
            aim=min(aim,-proj*(depth*y+delta)/(depth*depth-radius*radius))
            assert depth-radius>72.
    # SunprintHUD ends at x=340. OpticZoom clamps its wide reticle to at most 152 units.
    assert left>340 and aim>152,(left,aim)
    print(name,'device sphere clearances in HUD units, card / reticle',round(left-340,1),round(aim-152,1),flush=True)
for pilot in ('Suri','Kest'):
    check_view_volume(pilot)
    with Image.open(base/'Content/Portraits'/(pilot+'.png')) as portrait:
        assert portrait.mode=='RGBA' and portrait.size==(1008,1152)
        mask=portrait.getchannel('A')
        x,y,a,b=mask.getbbox()
        assert min(x,y,portrait.width-a,portrait.height-b)>=40
        coverage=sum(mask.histogram()[128:])/(portrait.width*portrait.height)
        assert .15<coverage<.59
        print(pilot,'live alpha bounds',(x,y,a,b),'coverage',round(coverage,3),flush=True)
with tempfile.TemporaryDirectory(prefix='SunprintAudit-') as td:
    env=dict(os.environ,TMP=td,TEMP=td,PYTHONDONTWRITEBYTECODE='1',BLENDER_USER_CONFIG=td)
    def call(*cmd):
        subprocess.run(list(map(str,cmd)),cwd=td,env=env,check=True)
    call(sys.executable,'-B',scripts/'Check.py',base)
    for script in ['SunprintPacked.py','SunprintFrame.py']:
        call(sys.executable,'-B',art/script)
    for script,opts in [('SunprintRig.py',['--full','--strict']),('SunprintStudio.py',['--reuse'])]:
        call(exe,'--background','--factory-startup','--disable-autoexec','-t','2','-noaudio',
             '--python-exit-code','1','--python',art/script,'--',*opts)
print('PASS Sunprint snapshot. Operators, paths, meshes, motion, portraits, armor clearances and saved poses verified.')
