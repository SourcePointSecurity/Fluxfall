"""Run the native SlipPaths operator progression and controller checks.

The path tree belongs to the operator, independent of their vocation. Only the
engine string type and literal wrapper are needed outside Unreal. Compile the
live headers with their includes intact and reuse both portable test blocks.
"""
from pathlib import Path
import os, shutil, subprocess, tempfile

root=Path(__file__).resolve().parents[1]
src=root/'Source/Flux'
cases=(src/'PathTest.cpp').read_text('utf-8-sig')


def extract(tag):
    start='// Portable '+tag+' begin\n'
    end='// Portable '+tag+' end'
    if cases.count(start)!=1 or cases.count(end)!=1 or cases.index(start)>=cases.index(end):
        raise ValueError('Missing or ambiguous native test section: '+tag)
    return cases.split(start,1)[1].split(end,1)[0]


source=r'''
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include "PathTree.h"

static_assert(SlipPaths::Heroes==Crew::Count && Crew::Count==60, "Check the complete operator roster");
int main(){
 int lines=0,fails=0;
 auto TestTrue=[&](const char* Name,bool OK){
   ++lines;
   if(!OK&&++fails<=3)std::printf("FAIL %s\n",Name);
 };
'''
source+=extract('cases')+extract('tree checks')
source+=r'''
 int opens=0,alternatives=0,finishes=0;
 int standard[Heroes]{},alternate[Heroes]{};
 for(int H=0;H<Heroes;++H)for(int I=1;I<=Alternate+26;++I){
   if(!Legal(I))continue;
   FWindow Z;
   Z.Begin(H,I,18,91,6.f);
   const auto Gate=Z.GoalNow();
   const auto Stamp=Z.Serial;
   TestTrue("Action label",ActionName(H,I)&&ActionName(H,I)[0]);
   const auto First=ActionName(H,I&~Alternate);
   const auto SecondName=ActionName(H,I|Alternate);
   TestTrue("Two distinct action labels",First&&SecondName&&std::strcmp(First,SecondName)!=0);
   if(Other(I)){++alternatives;++alternate[H];}
   else ++standard[H];
   TestTrue("No early use",!Z.Spend(H,6)&&!Z.Spend(H,8));
   FWindow Expired=Z;
   TestTrue("Opening closes at eight seconds",!Expired.Alive(H,14)&&
     Expired.Signal(H,14,Gate,Stamp)==ESignal::Idle&&!Expired.Spend(H,14));
   for(int J=0;J<NeedCount(H,I);++J)Z.Signal(H,11,Gate,Stamp);
   Expired=Z;
   TestTrue("Armed window closes at four seconds",!Expired.Spend(H,15));
   TestTrue("Timing and one spend",Z.Spend(H,14.999f)&&!Z.Spend(H,14.999f));
   if(Pick(I,2)){
    ++finishes;
    const auto Finish=Z.GoalNow();
    Expired=Z;
    TestTrue("Finish closes at five seconds",Expired.Signal(H,14.999f+5.f,Finish,Z.Serial)==ESignal::Idle);
    TestTrue("No stale finish",Z.Signal(H,15,Finish,Stamp)==ESignal::Idle);
    TestTrue("New finish",Z.Signal(H,16,Finish,Z.Serial)==ESignal::Reward);
    TestTrue("Do not repay",Z.Signal(H,17,Finish,Z.Serial)==ESignal::Idle);
   }
   ++opens;
 }
 for(int H=0;H<Heroes;++H)
   TestTrue("Each operator has both full branches",standard[H]==18&&alternate[H]==18);
 TestTrue("Every legal build",opens==Heroes*Valid&&opens==Total*2&&alternatives==Total&&finishes==Heroes*24);
 std::printf("%s paths=%d standard=%d suggestions=%d edits=%d checks=%d operators=%d alternate=%d finishes=%d\n",
   fails?"FAIL":"PASS",opens,Total,Stories,Choices,lines,Heroes,alternatives,finishes);
 return fails!=0;
}
'''


def run(folder):
    work=Path(folder)
    env=dict(os.environ,TEMP=folder,TMP=folder)
    (work/'CoreMinimal.h').write_text('#pragma once\n#define TEXT(S) S\nusing TCHAR=char;\n','utf-8')
    (work/'Paths.cpp').write_text(source,'utf-8')
    exe='Actions.exe' if os.name=='nt' else 'Actions'
    flags=['/nologo','/W4','/WX','/std:c++20','/EHsc','/utf-8','/O2','/I.']
    compiler=shutil.which('cl.exe') if os.name=='nt' else None
    setup=None
    if os.name=='nt' and not (compiler and env.get('INCLUDE') and env.get('LIB')):
        roots=[Path(os.environ[key]) for key in ('ProgramFiles(x86)','ProgramFiles') if key in os.environ]
        setup=next((p for base in roots for p in sorted(
            base.glob('Microsoft Visual Studio/*/*/VC/Auxiliary/Build/vcvars64.bat'),reverse=True)
            if p.is_file()),None)
    if setup:
        env.update(PATHS_VCVARS=str(setup),PATHS_SRC=str(src))
        (work/'Compile.cmd').write_text(
            '@echo off\ncall "%PATHS_VCVARS%" >nul || exit /b 1\n'
            'cl.exe '+' '.join(flags)+' /I"%PATHS_SRC%" Paths.cpp /Fe:Actions.exe || exit /b 1\n','ascii')
        cmd=['cmd.exe','/d','/c','Compile.cmd']
    elif compiler:
        cmd=[compiler,*flags,'/I'+str(src),'Paths.cpp','/Fe:'+exe]
    else:
        compiler=shutil.which('clang++') or shutil.which('g++')
        if not compiler:
            raise SystemExit('A C++20 compiler is required (Visual Studio Build Tools, Clang or GCC).')
        cmd=[compiler,'-std=c++20','-O2','-I.','-I'+str(src),'Paths.cpp','-o',exe]
    subprocess.run(cmd,cwd=work,env=env,check=True)
    subprocess.run([str(work/exe)],cwd=work,env=env,check=True)


if __name__=='__main__':
    scratch=root/'Saved'
    scratch.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='PathActions-',dir=scratch) as folder:
        run(folder)

