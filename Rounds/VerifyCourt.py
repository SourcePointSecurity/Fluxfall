"""MSVC geometry and gameplay checks. Use --poses before running the Blender authoring script."""
from pathlib import Path
import os,subprocess,sys
root=Path(__file__).resolve().parents[1]
dev='--check-stage' in sys.argv
here=root/'Rounds'
runtime=root/'Source/Flux'
base=root.parent/'Base/Source/Flux' if dev else runtime
temp=root.parent/'QA' if dev else root/'Saved/Verification/Court'
temp.mkdir(parents=True,exist_ok=True)
env=dict(os.environ,TMP=str(temp),TEMP=str(temp))
def read(name):
 return ((runtime/name) if (runtime/name).exists() else (base/name)).read_text('utf-8-sig')
def probe(name,src):
 (temp/(name+'.cpp')).write_text(src,encoding='utf8')
 (temp/(name+'.cmd')).write_text(f'''@echo off
call "C:\\Program Files (x86)\\Microsoft Visual Studio\\2022\\BuildTools\\VC\\Auxiliary\\Build\\vcvars64.bat" >nul || exit /b 1
cl /nologo /O2 /EHsc /std:c++20 /utf-8 /I"{runtime}" /I"{base}" {name}.cpp /Fe:{name}.exe || exit /b 1
''')
 subprocess.run(['cmd','/d','/c',name+'.cmd'],cwd=temp,env=env,check=True)
 subprocess.run([str(temp/(name+'.exe'))],cwd=temp,env=env,check=True)
probe('CourtRig',(here/'CourtSample.inl').read_text()+'\nint main(){Samples();}\n')
if '--poses' in sys.argv:sys.exit(0)

# Share the existing map + nav simulation without running the partner firing drill.
# Keep the source of every gameplay decision in the runtime, including launch gating,
# branch selection, interruptions, ward billing, damage, floor ribbons and timings.
# Rendering, collision broadphase, UI, active sound and health sinks are simulated.
driver=(here/'VerifyBreakaway.py').read_text('utf-8-sig')
state={'__file__':str(here/'VerifyBreakaway.py')}
exec(driver.split("src+='\\n'+source('Breakaway.cpp')")[0],state)
src=state['src'];source=state['source'];part=state['part']
def once(a,b):
 global src
 assert src.count(a)==1,(a,src.count(a))
 src=src.replace(a,b)
once('static const FVector ZeroVector;', '''static const FVector ZeroVector,ForwardVector;
 FVector GetClampedToMaxSize2D(double Cap)const{return Size2D()>Cap?(*this)*(Cap/Size2D()):*this;}''')
once('const FVector FVector::ZeroVector{};', '''const FVector FVector::ZeroVector{};
const FVector FVector::ForwardVector{1,0,0};
FVector operator*(double S,FVector A){return A*S;}''')
once('void RemoveAtSwap(int i)', 'template<class Fn> T* FindByPredicate(Fn f){for(auto& v:*this)if(f(v))return &v;return nullptr;} void RemoveAtSwap(int i)')
once('struct UProgress{int Wave','struct UProgress{int CampaignSeed=757; int Wave')
once("struct UProceduralMeshComponent{","struct UProceduralMeshComponent{bool IsVisible()const{return Visible;}")
once('struct FHostile{','''
template<class T>using TSharedPtr=std::shared_ptr<T>;
;
#include "CourtMotion.h"
#include "CourtCaption.h"
#include "CourtRules.h"
'''+source('FoldedCourt.h').replace('class AActor;','')+'''
struct FHostile{
 float PosedTell=0;
 FoldedCourt::FMember Court;int Variant=0; FVector Lock;float Max=300;
 float WindMax=1.f,Turn=180.f;''')
once(' struct {int Kind=0;bool Casting=false;} Court;','')
once('struct {Switch Orb,Panel;} Squad;', '''struct {Switch Orb;struct {TWeakObjectPtr<AActor> Ward;} Panel;} Squad;
 int Left=12;bool FailBind=false,FailMarker=false;
 FoldedCourt::FRoster CourtSeats;
 struct {float QuietUntil=0;} Convoy;
 struct {struct {float Flash=100;} Applied;}OutputCab;
 float Tune[7]={0,0,0,0,0,0,1};
 TArray<int> Zones;
 struct {void Arc(AField&,FVector,FVector,float,bool){} }Pyro;
 FVector Velocity,ShotA,ShotB;
 int Hits=0,ShotsSent=0,Strips=0;
 float Damage=0;
 void TakeHit(float D){Hits++;Damage+=D;}
 void Bolt(FVector A,FVector B,float C,float D){++ShotsSent;ShotA=A;ShotB=B;assert(C==1630&&D==10);}
 void Burst(FVector,int,bool=false){}
 void TraceLight(FVector,FVector,int,float,float){++Strips;}
 FVector GetVelocity(){return Velocity;}
 UProceduralMeshComponent Mark;
 AField* GetWorld(){return this;}
''')
src+='''
static int CueLog[10]={};
void FluxWorldSound(AField*,int I,FVector,float,double){assert(I>=906&&I<=915);++CueLog[I-906];}
namespace FluxContact{
'''+part(source('Encounter.cpp'),' bool GroundPath(', ' // A sprint')+'''
}
namespace Thunder{
struct FFront{
'''+part(source('ThunderRun.h'),'    template<class Grid,class Draw>','    // Pen tracks')+'''
};}
namespace FoldedCourt {
bool Bind(AField& F,FHostile&){return !F.FailBind;}
FVector Face(const FHostile& B){return B.At(164);}
FVector Tip(const FHostile& B,int Side){
 CourtMotion::Input In;In.Kind=B.Court.Kind;In.Tell=B.PosedTell;In.Strike=B.Court.Strike;
 CourtMotion::Rig R;CourtMotion::Solve(R,In);auto V=R.Tip[Side];
 auto D=FRotator(0,B.Turn,0).Vector();
 return B.At(V.Z)+(D*V.X+FVector(-D.Y,D.X,0)*V.Y)*B.Scale;
}
int RibbonCount=0;
bool Paint(AField& F,FHostile& B){
 auto& U=B.Court;
 '''+part(source('CourtFloor.cpp'),'    const FVector Right','    TArray<FVector> Points')+'''
 bool OK=true;int Strips=0;
 Sketch(U.Kind,[&](float X,float Y,float A,float C,float Width){
  ++Strips;
  for(int J=0;J<2&&OK;++J)OK=Thunder::FFront::Ribbon(F.Nav,World(X,Y),World(A,C),Width,J==0,[&](FVector P){
    if(std::abs(P.Z-U.Origin.Z)>274.)OK=false;
    ++RibbonCount;assert(!P.ContainsNaN());
  })&&OK;
 });
 if(!Strips||F.FailMarker||!OK)return false;
 U.Tape=&F.Mark; F.Mark.SetVisibility(true);return true;
}
}
'''+source('FoldedCourt.cpp')
pick=source('Field.cpp').split('B.Type=Override>=0?Override:')[1].split(';')[0]
layout=part(driver,'  FYard yard(nullptr,','\n\'\'\')\n(tmp/')
tests=(here/'CourtLab.inl').read_text('utf-8-sig')
src+='''\n'''+tests.replace('/*PLAYSPACE*/',layout).replace('/*HOST*/',pick)
probe('CourtPlay',src)
