"""Compile portable progression and controller checks from the actual Paths sources."""
from pathlib import Path
import os, shutil, subprocess, tempfile

root=Path(__file__).resolve().parents[1]
src=root/'Source/Flux'
cases=(src/'PathTest.cpp').read_text('utf-8')
def extract(tag):
    return cases.split('// Portable '+tag+' begin\n',1)[1].split('// Portable '+tag+' end',1)[0]
source='#include <cstdio>\n#include <initializer_list>\n#define TEXT(S) S\nusing TCHAR=char;\n'
for name in ['CrewRules.h','OperatorCardRules.h','PathRules.h','PathCatalog.h','PathTree.h']:
    source+='\n'.join(s for s in (src/name).read_text('utf-8').splitlines() if not s.startswith(('#pragma once','#include')))+'\n'
source+=r'''
int main(){
 int lines=0,fails=0;
 auto TestTrue=[&](const char* Name,bool OK){
   ++lines;
   if(!OK&&++fails<=3)std::printf("FAIL %s\n",Name);
 };
'''
source+=extract('cases')+extract('tree checks')
source+=r'''
 int opens=0;
 for(int H=0;H<Heroes;++H)for(int I=1;I<=Alternate+26;++I){
   if(!Legal(I))continue;
   FWindow Z;
   Z.Begin(H,I,18,91,6.f);
   const auto Gate=Z.GoalNow();
   const auto Stamp=Z.Serial;
   TestTrue("Action label",ActionName(H,I)&&ActionName(H,I)[0]);
   TestTrue("No early use",!Z.Spend(H,6)&&!Z.Spend(H,8));
   for(int J=0;J<NeedCount(H,I);++J)Z.Signal(H,11,Gate,Stamp);
   TestTrue("Timing and one spend",Z.Spend(H,14.999f)&&!Z.Spend(H,14.999f));
   if(Pick(I,2)){
    const auto Finish=Z.GoalNow();
    TestTrue("No stale finish",Z.Signal(H,15,Finish,Stamp)==ESignal::Idle);
    TestTrue("New finish",Z.Signal(H,16,Finish,Z.Serial)==ESignal::Reward);
    TestTrue("Do not repay",Z.Signal(H,17,Finish,Z.Serial)==ESignal::Idle);
   }
   ++opens;
 }
 std::printf("%s paths=%d standard=%d suggestions=%d edits=%d checks=%d\n",fails?"FAIL":"PASS",opens,Total,Stories,Choices,lines);
 return !(fails==0&&opens==792);
}
'''
compiler=shutil.which('cl') or shutil.which('clang++') or shutil.which('g++')
if not compiler:raise SystemExit('Please run from a C++20 developer terminal')
with tempfile.TemporaryDirectory() as folder:
    test=Path(folder)/'Paths.cpp'
    test.write_text(source,'utf-8')
    exe=Path(folder)/('Actions.exe' if os.name=='nt' else 'Actions')
    flags=['/nologo','/W4','/WX','/std:c++20','/EHsc','/Fe'+str(exe)] if Path(compiler).name.lower()=='cl.exe' else ['-std=c++20','-o',str(exe)]
    subprocess.run([compiler,*flags,str(test)],cwd=folder,check=True)
    subprocess.run([str(exe)],cwd=folder,check=True)

