"""Replay 1,620 historical and 18,000 Breakshore routes with the production solver.

Each pet follows a walk to an interior and a sprint back from a district
landmark. The study uses game layout, nav, movement and contact code with an
analytic collision proxy. It needs no Unreal process, assets loaded in-engine,
or saved profiles.
"""
import csv, re, shutil, tempfile
from hashlib import sha256
from pathlib import Path
import os, subprocess
here=Path(__file__).resolve().parent
root=here.parent/'Source/Flux'
checks=here/'Escort'
# Use the exact production layout and movement math. The asset-free adaptor
# constructs the layout survey before the normal geometry program is emitted.
source=here/'VerifyFrontiers.py'
s=source.read_text('utf8')
ns={'__file__':str(source)}
exec(compile(s[:s.index('with tempfile.TemporaryDirectory')],str(source),'exec'),ns)
def header(k):
    return re.sub(r'(?m)^#(?:pragma|include).*$', '',(root/k).read_text('utf-8-sig'))
cpp=ns['adapter'].replace('struct FMath{','struct FMath{ static double Exp(double x){return std::exp(x);}')+ns['api']+ns['world']+"\nnamespace Galleria{ void StationThresholds(void*,const FVector&,double,bool){} }\n"
cpp+=header('BreadcrumbPath.h')+'\n'+ns['main'].split('int main(')[0]
cpp+='\n#include "PetLaw.h"\n#include "ShoreKinematics.h"\n'
for h in ('EscortRig.h','EscortCourse.h','EscortTerrain.h'):cpp+='\n'+header(h)
impl=(root/'PetEscort.cpp').read_text('utf-8-sig')
awareness=impl[impl.index('    bool Crowded('):impl.index('    void Refresh(')]
# Reuse the moving hull size, tilt and lift from the live game. Only the
# terminal UE query is exchanged for an analytic oriented-box sweep.
hull=impl[impl.index('    bool Hull('):impl.index('        Count();',impl.index('    bool Hull('))]
hull+='        return BoxSweep(Start,End,Size,Heading);\n    }\n'
hull+=impl[impl.index('    bool LowHull('):impl.index('    bool FloorHit(')]
hull=hull.replace('Runtime.Motion.Yaw','Motion?Motion->Yaw:HeadingNow').replace('Spans.IsEmpty()', 'Spans.empty()')
state=header('EscortPrivate.h')
cache=state[state.index('    double FloorTimer='):state.index('    bool Live()const')]
probes=impl[impl.index('    void Refresh('):impl.index('\n};',impl.index('    void Refresh('))]
tick=impl[impl.index('    bool Draw=M.Tick('):impl.index('    if(M.Placed)',impl.index('    bool Draw=M.Tick('))]
cpp=cpp.replace(' double Size()const{return std::sqrt',' double SizeSquared()const{return X*X+Y*Y+Z*Z;}\n double Size()const{return std::sqrt')
cpp+='\n'+(checks/'Stride.inl').read_text('utf8').replace('void Footsteps(){','void Footsteps(){using namespace Escort;')
cpp+='\n'+(checks/'Contact.cpp').read_text('utf8').replace('// HULL',hull).replace('// AWARENESS',awareness).replace(
    '// FIELD TESTS','\n'.join((checks/k).read_text('utf8') for k in ('Behavior.inl','Incline.inl','Shoulders.inl'))).replace(
    '// CONTACT STATE',cache).replace('// CONTACT PROBES',probes).replace('// CONTACT TICK',tick)

def report(path, label, districts, pets):
    with path.open(encoding='utf8',newline='') as stream:
        rows=list(csv.DictReader(stream))
    visits={}
    seen=set()
    expected=districts*pets*2
    peak=0
    for row in rows:
        wave,district,pet,route=(int(row[k]) for k in ('wave','district','species','route'))
        key=(district,pet,route)
        if not (1<=wave<=districts and 1<=pet<=pets and route in (0,1) and district>=0
                and visits.setdefault(wave,district)==district and key not in seen):
            raise ValueError(f'{label} duplicate or invalid route {row}')
        seen.add(key)
        ticks=int(row['ticks'])
        peak=max(peak,int(row['peak_queries']))
        if not (ticks>0 and 0<int(row['shown'])<=ticks and int(row['recoveries'])>=0
                and 0<=int(row['jam'])<=ticks and row['settled'] in ('0','1')
                and int(row['blocked'])==0 and 0<int(row['peak_queries'])<36):
            raise ValueError(f'{label} invalid contact result {row}')
    deck=set(visits.values())
    if len(visits)!=districts or len(deck)!=districts or len(seen)!=expected:
        raise ValueError(f'{label} incomplete deck or pet coverage {len(deck)} districts {len(seen)} routes')
    if pets==20 and deck!=set(range(450)):
        raise ValueError('Breakshore must include every district from 0 through 449')
    def total(column):
        return sum(int(row[column]) for row in rows)
    settled,recovered=total('settled'),total('recoveries')
    # Compare integer ratios so the historical strict bounds stay exact.
    if settled*1620<=1540*expected or recovered*1620>=130*expected:
        raise ValueError(f'{label} {settled} settled and {recovered} recoveries across {expected} routes')
    digest=sha256(path.read_text(encoding='utf8').encode('utf8')).hexdigest()
    print(f'PASS {districts} districts / {expected} routes / {total("ticks")} frames / '
          f'{recovered} recoveries / {settled} settled / {total("blocked")} blocked crossings / '
          f'{label} {pets} pets / peak {peak} queries / route SHA256 {digest}')

with tempfile.TemporaryDirectory(prefix='flux-pet-routes-') as work:
    dest=Path(work)
    for rig in ('SkyPetMotion.h','GroundKinetics.h','ShoreKinematics.h','ShorePetShapes.inl','PetLaw.h',
                'PartnerGround.inl','PartnerWings.inl','PartnerFlight.inl'):
        shutil.copyfile(root/rig,dest/rig)
    (dest/'Contact.cpp').write_text(cpp,encoding='utf8')
    if os.name=='nt':
        vc=Path(os.environ['ProgramFiles(x86)'])/'Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat'
        (dest/'Probe.cmd').write_text('@echo off\ncall "'+str(vc)+'" >nul || exit /b 1\ncl /nologo /O2 /EHsc /std:c++20 /utf-8 /UNDEBUG /I. Contact.cpp /Fe:Contact.exe || exit /b 1\n')
        subprocess.run(['cmd','/d','/c','Probe.cmd'],cwd=dest,env=dict(os.environ,TEMP=work,TMP=work),check=True)
    else:
        subprocess.run(['c++','-std=c++20','-O2','-UNDEBUG','Contact.cpp','-I.','-o','Contact.exe'],cwd=dest,check=True)
    subprocess.run([str(dest/'Contact.exe')],check=True,cwd=dest)
    report(dest/'Routes.csv','Historical',162,5)
    report(dest/'Breakshore.csv','Breakshore',450,20)
