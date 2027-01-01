"""Survey both Outlands reaches, nine cycles of 50 sites and 60 tour openings.

Uses the shipping placement, path and cover selection code. Axis-aligned
collision proxies stand in for the engine sweeps. The Xbox replay checks
actual stances, camera clearance, damage and input on the built game.
Also checks seeded yard placements and the standing approach to each new
landmark. This is a geometry check. Use the rendered builds to inspect art.
"""
from pathlib import Path
import os
import re
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
SRC = ROOT / 'Source' / 'Flux'


def read(name):
    return (SRC / name).read_text('utf-8-sig')


def block(text, start, end):
    pos = text.index(start)
    return text[pos:text.index(end, pos)]


def header(name):
    return re.sub(r'(?m)^#(?:pragma|include).*$', '', read(name))


def translation_unit():
    # Same read-only layout adaptor as the campaign and pet route studies.
    script = HERE / 'VerifyFrontiers.py'
    text = script.read_text('utf8')
    ns = {'__file__': str(script)}
    exec(compile(text[:text.index('with tempfile.TemporaryDirectory')], str(script), 'exec'), ns)
    adapter = ns['adapter'].replace(' static const FVector ZeroVector;', '''
 static const FVector ZeroVector,ForwardVector,RightVector,UpVector;
 bool IsNearlyZero() const {return Size()<.0001;}
 static double Dist(FVector A,FVector B){return (A-B).Size();}
 double operator|(FVector V)const{return X*V.X+Y*V.Y+Z*V.Z;}
 FVector operator-()const{return {-X,-Y,-Z};}
 static FVector CrossProduct(FVector A,FVector B){return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};}
''').replace('const FVector FVector::ZeroVector{};', '''
const FVector FVector::ZeroVector{},FVector::ForwardVector(1,0,0),FVector::RightVector(0,1,0),FVector::UpVector(0,0,1);
''').replace(' int Num()const{return int(this->size());}', '''
 int Num()const{return int(this->size());}
 template<class P>bool ContainsByPredicate(P Test)const{for(const auto& Item:*this)if(Test(Item))return true;return false;}
 template<class P>void Sort(P Test){std::sort(this->begin(),this->end(),Test);}
 void Reserve(int N){this->reserve(N);}
 void Insert(T Item,int Index){this->insert(this->begin()+Index,Item);}
''').replace('struct FMath{', '''struct FMath{
 static double Clamp(double V,double L,double H){return std::clamp(V,L,H);}
 static float Clamp(float V,float L,float H){return std::clamp(V,L,H);}''')
    impl = read('OutlandsPressure.cpp')
    state = read('OutlandsPrivate.h')
    world = read('OutlandsWorld.cpp')
    contact = (HERE / 'Escort' / 'Contact.cpp').read_text('utf8')
    placement = block(world, '    TArray<FVector> Used;', '    if(!S.Paid(F.P->OutlandsSalvage))')
    placement = re.sub(r'(?m)^ *Harbor::(?:Arch|Dock|Objective)\(.*$|^ *DockShift\(.*$', '', placement)
    # The shared adaptor uses quarter-turn geometry for the building tools.
    # Marker headings are continuous, and need the full sine and cosine.
    placement = re.sub(r'FRotator\(0,([^,]+),0\)\.Vector\(\)',r'Heading(\1)',placement)
    yard = read('OutlandsYard.inl')
    # Read the exported peak rather than assuming all 50 roofs have one height.
    peaks=[]
    for site in range(50):
        path=ROOT/'Content'/'Models'/f'outlands_yard_{site:02d}.tri'
        with path.open(encoding='ascii') as stream:
            z=max(float(n) for line in stream for n in line.split()[5::3])
        peaks.append(str(round(z-146.,3)))
    approach = block(yard, '    const FVector Aim(Plan.QuayX,', '\n}\n#endif')
    approach = approach.replace('Mark.Actor.IsValid()', 'Mark.Pos.Size2D()>1.')
    return '\n'.join([
        adapter, ns['api'], ns['world'],
        'namespace Galleria{void StationThresholds(void*,const FVector&,double,bool){}}',
        header('BreadcrumbPath.h'), ns['main'].split('int main(')[0],
        header('OutlandsAtlas.h'), header('OutlandsCoast.h'), header('OutlandsLines.h'),
        header('OutlandsWaves.h'), header('OutlandsYard.h'),
        '#include <cassert>\n#include <cfloat>\nnamespace Outland {',
        block(state, 'constexpr int32 Depot=', 'struct FCrossing'),
        block(state, 'struct FFiringLane', 'struct FSideMove'),
        block(contact,'struct Box{','struct World{'),
        (HERE/'OutlandsLanes.inl').read_text('utf8').replace('// PLACEMENT',placement)
           .replace('// DEPTH',(HERE/'OutlandsDepth.inl').read_text('utf8'))
           .replace('// LOCATE',block(world,'static FVector Locate(', 'static UProceduralMeshComponent* Signal('))
           .replace('// GATHER',block(yard,'static FBounds Read(', 'static FPlan BuildPlan('))
           .replace('// APPROACH',approach)
           .replace('/* EXPORTED PEAKS */',','.join(peaks))
           .replace('// PRESSURE',block(impl,'FFiringLane FiringLane(', 'void Flank(')),
    ])


def main():
    base = ROOT / 'Saved' / 'Release14' / 'OutlandsYard'
    base.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='routes-', dir=base) as folder:
        dest = Path(folder)
        (dest / 'Lanes.cpp').write_text(translation_unit(), encoding='utf8')
        if os.name == 'nt':
            vc = Path(os.environ['ProgramFiles(x86)']) / 'Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat'
            (dest / 'Probe.cmd').write_text('@echo off\ncall "' + str(vc) + '" >nul || exit /b 1\n'
                                             'cl /nologo /O2 /EHsc /std:c++20 /utf-8 Lanes.cpp /Fe:Lanes.exe || exit /b 1\n')
            subprocess.run(['cmd','/d','/c','Probe.cmd'],cwd=dest,env=dict(os.environ,TEMP=folder,TMP=folder),check=True)
        else:
            subprocess.run(['c++','-std=c++20','-O2','Lanes.cpp','-o','Lanes.exe'],cwd=dest,check=True)
        subprocess.run([str(dest / 'Lanes.exe')],cwd=dest,check=True)


if __name__ == '__main__':
    main()
