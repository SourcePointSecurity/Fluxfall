"""Read-only validation of an integrated Fluxfall snapshot. No Unreal calls.
Art, source and geometry come from the snapshot. Staging and compiler output
use a temporary copy so this can also run from a read-only release tree.
"""
from pathlib import Path
import argparse,hashlib,json,os,shutil,subprocess,sys,tempfile
sys.dont_write_bytecode=True
base=Path(__file__).resolve().parent
cli=argparse.ArgumentParser()
cli.add_argument('snapshot',type=Path,help='Unpacked project root with Art, Content and Source')
cli.add_argument('--blender',type=Path,default=shutil.which('blender') or r'C:\Program Files\Blender Foundation\Blender 5.3\blender.exe')
cli.add_argument('--staged',action='store_true',help='Pre-integration pass using sibling Runtime + Art and snapshot Nightglass only')
arg=cli.parse_args()
snapshot=arg.snapshot.resolve(strict=True)
runtime=base/'Runtime' if arg.staged else snapshot
author=(base if arg.staged else snapshot)/'Art/Atlas'
blender=arg.blender.resolve(strict=True)
if not arg.staged:
    for f,needle in [('NightglassPanorama.cpp','Range.Advance('),('NightglassPanorama.h','AtlasVisual::FRange'),
                     ('Arena.cpp','AtlasRidge::Shade('),('NightglassPanorama.cpp','AtlasRidge::Shade('),
                     ('RailArt.cpp','AtlasArt::Supported('),('Trial.cpp','FluxAtlasTrial(*this,Previous)')]:
        assert needle in (snapshot/'Source/Flux'/f).read_text('utf8'),f
    for name in ('M_AtlasWake','M_AtlasSurface','M_AtlasRidge','T_AtlasStrata','M_Signal','M_Galleria'):
        path=snapshot/'Content/Finish'/(name+'.uasset')
        assert path.is_file() and path.stat().st_size>0,path
print('Atlas input',runtime,'art',author,flush=True)
def same(a,b):
    if a.suffix in ('.h','.cpp'):assert a.read_bytes().replace(b'\r',b'')==b.read_bytes().replace(b'\r',b''),a
    else:assert a.read_bytes()==b.read_bytes(),a
def copy(a,b):
    b.parent.mkdir(parents=True,exist_ok=True)
    shutil.copyfile(a,b)
def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def check(work):
    env=dict(os.environ,PYTHONDONTWRITEBYTECODE='1',TEMP=str(work),TMP=str(work),TMPDIR=str(work))
    def run(*args):
        subprocess.run([str(q) for q in args],cwd=work,env=env,check=True)
    def py(*args):run(sys.executable,'-B',*args)
    def blend(path,*args,reopen=False):
        book=['Art/Atlas/Atlas.blend'] if reopen else []
        run(blender,'--background','--factory-startup','-noaudio',*book,'--python-exit-code','1','--python',path,*args)
    # Match the private QA hierarchy so that all probes read only staged copies.
    for f in ['Native.py','Checks/Geometry.py','Checks/Probe.cpp','Checks/Envelope.cpp','Checks/Views.cpp',
              'Checks/AllAngles.z','Checks/Lava.py','Checks/Rivers.py','Checks/Sightlines.py','Checks/Cost.py',
              'Checks/Connect.py','Checks/Articulate.py','Checks/StudioRead.py','Checks/Surface.cpp','Checks/Ridge.cpp']:
        copy(base/f,work/f)
    for f in ['Atmosphere.py','Build.py','Frostharp.py','Hearthrift.py','Mist.py','Rainwright.py','Sculpt.py','Studio.py',
              'Atlas.blend','Catalog.json','Motion.z','Sample.cpp','README.md','Surface.py','Strata.py','Ridge.py','T_AtlasStrata.tga']:
        copy(author/f,work/'Art/Atlas'/f)
    assert digest(author/'Atmosphere.py')=='cb17d2386ca59e515a6c437c7f13fdcad9b100237699ce9fb29abf78f6e10bb4'
    for f in ['AtlasChecks.h','AtlasMotion.h','AtlasVisual.cpp','AtlasVisual.h','AtlasTrial.cpp','AtlasCatalog.h','AtlasRelief.h',
              'AtlasSlope.h','AtlasRidge.h','AtlasRidge.cpp']:
        copy(runtime/'Source/Flux'/f,work/'Runtime/Source/Flux'/f)
    jobs=json.loads((author/'Catalog.json').read_text('utf8'))
    names=sorted(item['name']+'.tri' for group in jobs.values() for item in group['parts'])
    assert len(names)==9
    assert sorted(f.name for f in (runtime/'Content/Models').glob('atlas_*.tri'))==names
    for name in names:copy(runtime/'Content/Models'/name,work/'Runtime/Content/Models'/name)
    for kind in ('halcyon','bellows','cirrus','garland'):
        name='night_'+kind+'_range.tri'
        copy(snapshot/'Content/Models'/name,work.parents[2]/'Content/Models'/name)
    py('Art/Atlas/Strata.py')
    assert digest(author/'T_AtlasStrata.tga')=='e55d08d39340dd486e15e7724fa4b00c05584f38dc12c5724179b00b98ffba9f'
    assert 'ATLAS SURFACE READY taps=2 linear=2048' in (author/'Surface.py').read_text('utf8')
    assert 'ATLAS RIDGE READY taps=2' in (author/'Ridge.py').read_text('utf8')
    py('Native.py','--bounds','--views','--surface','--ridge')
    for f in ('Lava','Rivers','Sightlines','Cost'):py('Checks/'+f+'.py')
    blend('Art/Atlas/Build.py','--','export','--out','Render')
    for name in names:same(work/'Render/Models'/name,work/'Runtime/Content/Models'/name)
    same(work/'Render/Catalog.json',work/'Art/Atlas/Catalog.json')
    same(work/'Render/AtlasCatalog.h',work/'Runtime/Source/Flux/AtlasCatalog.h')
    for f in ('Connect','Articulate','StudioRead'):blend('Checks/'+f+'.py',reopen=f=='StudioRead')
    print('PASS Atlas '+('private stage' if arg.staged else 'snapshot')+' certification. Nine meshes, catalog, routes, rig, atmospheric controls and studio verified.',flush=True)
with tempfile.TemporaryDirectory(prefix='AtlasCert-') as tmp:
    where=Path(tmp)/'QA/Set/Atlas'
    where.mkdir(parents=True)
    check(where)
