"""Replay the live escort route code and all five rigs in each distinct layout."""
import csv, re, shutil, sys, tempfile
from pathlib import Path
from collections import Counter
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
for h in ('EscortRig.h','EscortCourse.h','EscortTerrain.h'):cpp+='\n'+header(h)
impl=(root/'PetEscort.cpp').read_text('utf-8-sig')
awareness=impl[impl.index('    bool Crowded('):impl.index('    void Refresh(')]
cpp=cpp.replace(' double Size()const{return std::sqrt',' double SizeSquared()const{return X*X+Y*Y+Z*Z;}\n double Size()const{return std::sqrt')
cpp+='\n'+(checks/'Stride.inl').read_text('utf8').replace('void Footsteps(){','void Footsteps(){using namespace Escort;')
cpp+='\n'+(checks/'Contact.cpp').read_text('utf8').replace('// AWARENESS',awareness).replace('// FIELD TESTS',(checks/'Behavior.inl').read_text('utf8')+'\n'+(checks/'Incline.inl').read_text('utf8'))
with tempfile.TemporaryDirectory(prefix='flux-pet-routes-') as work:
    dest=Path(work)
    for rig in ('SkyPetMotion.h','GroundKinetics.h'):shutil.copyfile(root/rig,dest/rig)
    (dest/'Contact.cpp').write_text(cpp,encoding='utf8')
    if os.name=='nt':
        vc=Path(os.environ['ProgramFiles(x86)'])/'Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat'
        (dest/'Probe.cmd').write_text('@echo off\ncall "'+str(vc)+'" >nul || exit /b 1\ncl /nologo /O2 /EHsc /std:c++20 /utf-8 /I. Contact.cpp /Fe:Contact.exe || exit /b 1\n')
        subprocess.run(['cmd','/d','/c','Probe.cmd'],cwd=dest,env=dict(os.environ,TEMP=work,TMP=work),check=True)
    else:
        subprocess.run(['c++','-std=c++20','-O2','Contact.cpp','-I.','-o','Contact.exe'],cwd=dest,check=True)
    subprocess.run([str(dest/'Contact.exe')],check=True,cwd=dest)
    table=list(csv.reader((dest/'Routes.csv').read_text('utf8').splitlines()))
    rows=[r for r in table if r and r[0].isdigit()]
    assert len(rows)==1620
    assert len(set(r[1] for r in rows))==162
    assert Counter(int(r[2]) for r in rows)=={k:324 for k in range(1,6)}
    total=lambda column:sum(int(r[column]) for r in rows)
    assert total(9)==0 and total(8)>1540 and total(6)<130
    print('PASS 162 districts / 1620 routes / %d frames / %d recoveries / %d settled / %d blocked crossings'%(total(4),total(6),total(8),total(9)))
