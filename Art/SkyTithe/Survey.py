"""Survey Sky Tithe using the project's real district and navigation adapter.

Run python -B Art/SkyTithe/Survey.py for eight decks each of current (192,
including Wildcoast), pinned162 (162), and furnace (150). Optional arguments
are [sectors per lineage] [seed] [all|current|pinned162|furnace].
The native survey runs one process at a time. Physical sweeps use solid
geometry proxies. This does not start Unreal.
"""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

here = Path(__file__).resolve().parent
project = here.parents[1]
source = project / 'Source' / 'Flux'


def translation_unit():
    # Reuse the same adapter prefix and world construction as VerifyFoundryMaps.
    # Do not run VerifyFrontiers' compiler, tests or fallback private stages.
    helper = project / 'Rounds' / 'VerifyFrontiers.py'
    prefix, marker, _ = helper.read_text('utf-8-sig').partition('with tempfile.TemporaryDirectory(')
    if not marker:
        raise RuntimeError("VerifyFrontiers adapter boundary changed")
    scope = {'__file__': str(helper)}
    exec(compile(prefix, str(helper), 'exec'), scope)
    if scope['root'] != source:
        raise RuntimeError("Expected this project's Source/Flux")
    main = scope['main']
    front = main[main.index('  FYard yard(nullptr', main.index('int main(')):main.index('  for(auto i:nav.Blocked)')]
    if any(token not in front for token in ('prior150', 'prior162', 'atlasCoast',
                                           'Wildcoast::Plan', 'nav.MarkCover', 'yard.Layout();yard.Perimeter();')):
        raise RuntimeError("Frontiers selector or navigation initialization changed")
    front = front.replace('yard.Layout();yard.Perimeter();',
                          'yard.Layout();auto surveys=yard.SurveyStops();auto mapRects=yard.Rects;yard.Perimeter();')

    rules = []
    for name in ('RescueRules.h', 'TitheRules.h', 'TitheRoute.h'):
        text = (source / name).read_text('utf-8-sig')
        rules.append(re.sub(r'(?m)^#(?:pragma|include).*$', '', text))
    live = (source / 'SkyTithe.cpp').read_text('utf-8-sig')
    def method(start):
        at = live.index(start)
        return live[at:live.index('\n}', at)+2]
    header = (source / 'SkyTithe.h').read_text('utf-8-sig')
    markers = [line for line in header.splitlines() if 'FVector Goal()const' in line or 'FVector Vent()const' in line]
    if len(markers) != 2:
        raise RuntimeError("Check the current Goal/Vent accessors")
    # Fail visibly if the physical proxies below need recalibration.
    for fact in ('FVector(180,180,90)', 'FVector(0,0,56)', 'MakeSphere(50.f)',
                 'Dist2D(P,Q)<248.', 'Dist2D(P,S.Pos)<148.', 'Lane.Plan(Seed,Floor,Clear,Air)'):
        if fact not in live:
            raise RuntimeError('Review native deployment proxy: ' + fact)
    adapter = scope['adapter'].replace(' FVector GetSafeNormal2D()const',
        ' double SizeSquared()const{return X*X+Y*Y+Z*Z;}\n FVector GetSafeNormal2D()const')
    adapter = (adapter.replace(' double Yaw;', ' double Yaw,Pitch,Roll;')
               .replace(':Yaw(y){}', ':Yaw(y),Pitch(p),Roll(r){}')
               .replace('return {0,Yaw+p.Yaw,0};', 'return {p.Pitch,Yaw+p.Yaw,p.Roll};'))
    adapter = adapter.replace('struct TArray:std::vector<T>{', '''struct TArray:std::vector<T>{
 bool IsEmpty()const{return this->empty();}
 void RemoveAtSwap(int n){(*this)[n]=this->back();this->pop_back();}
 template<class Pred> bool ContainsByPredicate(Pred pass)const{
  for(const auto& v:*this)if(pass(v))return true;
  return false;
 }
''')
    field = (source / 'Field.cpp').read_text('utf-8-sig')
    start = field.index(' for(int32 I=0;I<56;I++){', field.index('void AField::Scatter('))
    end = field.index('   if(GetWorld()->OverlapBlockingTestByChannel', start)
    if ('At+FVector(0,0,105)' not in field[end:end+200] or 'MakeBox(FVector(105,105,92))' not in field[end:end+200]
            or 'R.FRandRange(0.f,360.f)' not in field[end:end+600]
            or 'FRandomStream R(Dice.GetCurrentSeed()^193023);' not in field[start-400:start]):
        raise RuntimeError("Revisit scatter RNG or overlap dimensions")
    cache = field.index(' TArray<FVector> Candidates,Chosen;', field.index('void AField::IndoorLoot('))
    caches = field[cache:field.index(' for(FVector Loc:Chosen){', cache)].replace('FluxMap(GetWorld())', 'mapRects')
    start_clear = live.index('auto Clear=[&](FVector P){')
    clear = live[start_clear:live.index('};', start_clear)+2].replace('F.Supplies', 'Supplies')
    cpp = (here / 'Native.cpp').read_text('utf-8-sig')
    cpp = cpp.replace('/*Scatter*/', field[start:end]).replace('/*Caches*/', caches).replace('/*Clear*/', clear)
    if cpp.count('/*Frontiers*/') != 1:
        raise RuntimeError("Missing map insertion point")
    cpp = cpp.replace('/*AtSite*/', method('static bool AtSite('))
    cpp = cpp.replace('/*Reticle*/', method('SkyTithe::EMark FSkyTithe::Reticle('))
    cpp = cpp.replace('/*Shot*/', method('void FSkyTithe::Shot('))
    trek = (source / 'Stronghold.cpp').read_text('utf-8-sig')
    mode = trek.index('bool FStronghold::Mode(')
    cpp = cpp.replace('/*Mode*/', trek[mode:trek.index('\n}', mode)+2])
    cpp = cpp.replace('/*Eligible*/', method('static bool Eligible('))
    cpp = cpp.replace('/*Safe*/', method('static bool Safe('))
    bank = live.index('const auto Tier=', live.index('case EBeat::Bank:'))
    cpp = cpp.replace('/*Bank*/', live[bank:live.index('const FVector Prize=', bank)])
    order = live.index('Run.Reverse=')
    cpp = cpp.replace('/*Order*/', live[order:live.index(';', order)+1])
    cpp = cpp.replace('/*Markers*/', '\n'.join(markers))
    return '\n'.join([adapter, scope['api'], scope['world'],
                      'namespace Galleria{void StationThresholds(void*,const FVector&,double,bool){}}',
                      *rules, cpp.replace('/*Frontiers*/', front)])


def compile_probe(work, env):
    if os.name != 'nt':
        subprocess.run(['c++', '-std=c++20', '-O2', 'check.cpp', '-o', 'check'],
                       check=True, cwd=work, env=env)
        return work / 'check'
    if not shutil.which('cl'):
        setup = Path(os.environ['ProgramFiles(x86)']) / 'Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat'
        lines = subprocess.check_output(f'call "{setup}" >nul && set', shell=True, text=True,
                                        errors='replace', cwd=work, env=env)
        env.update((k.upper(), v) for k, v in (line.split('=', 1) for line in lines.splitlines()
                                               if '=' in line and not line.startswith('=')))
    compiler = shutil.which('cl', path=env.get('PATH'))
    if not compiler:
        raise RuntimeError("Install MSVC C++ tools or run in an x64 developer shell")
    subprocess.run([compiler, '/nologo', '/std:c++20', '/EHsc', '/utf-8', '/O2', 'check.cpp'],
                   check=True, cwd=work, env=env)
    return work / 'check.exe'


def run():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('sectors', nargs='?', type=int)
    parser.add_argument('seed', nargs='?', type=int, default=757)
    decks = {'current': 192, 'pinned162': 162, 'furnace': 150}
    parser.add_argument('lineage', nargs='?', choices=('all', *decks), default='all')
    args = parser.parse_args()
    if args.lineage != 'all':
        decks = {args.lineage: decks[args.lineage]}
    if not 0 < args.seed <= 2147483647:
        parser.error('seed must be a positive signed 32-bit integer')
    if args.sectors is not None and not 1 <= args.sectors <= 100000:
        parser.error('sectors must be between 1 and 100000')
    scratch = project / 'Saved' / 'Afterstorm' / 'SkyTest'
    scratch.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='tithe-', dir=scratch) as folder:
        target = Path(folder)
        env = {k:v for k,v in os.environ.items() if k.upper() not in ('CL','_CL_','LINK','_LINK_')}
        env.update(TEMP=folder, TMP=folder, TMPDIR=folder)
        (target / 'check.cpp').write_bytes(translation_unit().encode('utf-8'))
        exe = compile_probe(target, env)
        for name, count in decks.items():
            n = args.sectors or count * 8
            print(f'Sky Tithe {name}: seed={args.seed} sectors={n}', flush=True)
            subprocess.run([str(exe), str(n), str(args.seed), name], env=env, cwd=target, check=True)


if __name__ == '__main__':
    run()
