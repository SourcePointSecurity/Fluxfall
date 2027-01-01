"""Check five original production creature rigs, sample maps and ballistic math.
MechCheck and FaunaCheck cover the UE component-backed rigs separately.
Uses a Visual Studio x64 toolchain. No Unreal process or save I/O.
"""
from pathlib import Path
import re, shutil, subprocess, tempfile
from VerifyMotion import environment
home=Path(__file__).resolve().parents[1]
src=home/'Source'/'Flux'
def read(name):
    return (src/name).read_text(encoding='utf-8-sig')
def between(name,first,last):
    s=read(name)
    return s[s.index(first):s.index(last,s.index(first)+len(first))]
def header(name):
    return re.sub(r'^(?:#include|#pragma).*','',read(name),flags=re.M)
program=r"""
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <cstdint>
#include "NightglassRules.h"
#include "WildsignalPose.h"
#include "IronfoldDrive.h"
#include "FieldMotion.h"
using uint8=unsigned char;
constexpr int INDEX_NONE=-1;
constexpr double Rad=3.14159265359/180.;
struct FVector {
 double X=0,Y=0,Z=0;
 FVector operator+(FVector R)const{return {X+R.X,Y+R.Y,Z+R.Z};}
 FVector operator-(FVector R)const{return {X-R.X,Y-R.Y,Z-R.Z};}
 FVector operator-()const{return {-X,-Y,-Z};}
 FVector operator*(double S)const{return {X*S,Y*S,Z*S};}
 double operator|(FVector R)const{return X*R.X+Y*R.Y+Z*R.Z;}
 double SizeSquared()const{return *this|*this;}
 double Size()const{return std::sqrt(SizeSquared());}
 FVector GetSafeNormal()const{return Size()<.00001?FVector{}:*this*(1./Size());}
};
struct FRotator {
 double P,Y,R;
 FVector RotateVector(FVector V)const{
  return {V.X*std::cos(Y*Rad)-V.Y*std::sin(Y*Rad),V.Y*std::cos(Y*Rad)+V.X*std::sin(Y*Rad),V.Z};
 }
};
namespace FMath{
inline FVector Lerp(FVector A,FVector B,double Frac){return A+(B-A)*Frac;}
}
inline bool IsValid(bool Active){return Active;}
struct AField {bool Panel=false;FVector Center,Normal;};
namespace Nightglass::Projectile {
inline bool Reach(AField& F,FVector A,FVector B){
 return !F.Panel||((A-F.Center)|F.Normal)<0.||((B-F.Center)|F.Normal)>0.;
}
}
namespace Wildhunt{struct FBodySample {FVector Center;float Radius;bool Critical;};}
"""
program+=between('FieldLife.h','namespace FluxLife\n{','class AField;')
program+=r"""
namespace Mech {struct FRig;}
namespace BreakshoreFauna {struct FRig;}
namespace FluxLife {
constexpr bool Winged(EKind K){return K==EKind::Dart||K==EKind::Kite;}
struct FUnit {
 Mech::FRig* MachineRig=nullptr;
 BreakshoreFauna::FRig* Coastal=nullptr;
 EKind Kind=EKind::Regular;
 float Fold=0;
 bool Custom()const{return Kind!=EKind::Regular;}
};
}
struct FHostile {
 float Lift=0,Scale=1,Turn=0,HP=1;
 bool Walker=false,Actor=true;
 FluxLife::FUnit Maneuver;
 FVector Pos;
 FVector At(double Height)const{return Pos+FVector{0,0,Height*Scale+Lift};}
 WildsignalPose::FSample Wildlife;
 Ironfold::Drive::FAssembly Machine;
};
// These five rigs have no component-space collision bodies. Do not invent
// results for engine-only component requests. Any accidental call is fatal.
"""
program+=between('BreakshoreFauna.h','namespace BreakshoreFauna\n{','struct FRig\n{')
program+=r"""
FVector Lens(const FHostile&){std::abort();}
FVector Port(const FHostile&,int){std::abort();}
FVector Body(const FHostile&){std::abort();}
Wildhunt::FBodySample Sample(const FHostile&,int){std::abort();}
}
namespace Mech {
FVector Lens(const FHostile&){std::abort();}
FVector Muzzle(const FHostile&){std::abort();}
FVector Body(const FHostile&){std::abort();}
int Samples(const FHostile&){std::abort();}
Wildhunt::FBodySample Sample(const FHostile&,int){std::abort();}
bool Confirm(const FHostile&,int,const FVector&,const FVector&,float){std::abort();}
}
"""
# Link component-only calls separately. This keeps the shipping trace code
# intact even under MSVC /W4 /WX (an inlined abort would warn on its return).
reject=program
if reject.count('{std::abort();}')!=10:
    raise RuntimeError('Review UE-only rig declarations')
program=program.replace('{std::abort();}',';')
program+=r"""
namespace Ironfold {
FVector Transform(const FHostile& B,Drive::FPoint P){
 return B.At(85)+FRotator(0,B.Turn,0).RotateVector(FVector(P.X,P.Y,P.Z-85.)*B.Scale);
}
FVector Chest(const FHostile& B){return Transform(B,B.Machine.Joint[0].P);}
FVector Pelvis(const FHostile& B){return Transform(B,B.Machine.Joint[3].P);}
FVector Muzzle(const FHostile& B){return Transform(B,B.Machine.Shot);}
FVector Lens(const FHostile& B){return Transform(B,B.Machine.Joint[1].Map(B.Maneuver.Kind==FluxLife::EKind::Crawler?23.:21.));}
}
namespace Wildsignal {
FVector Transform(const FHostile& B,WildsignalPose::FPoint P){
 return B.At(85)+FRotator(0,B.Turn,0).RotateVector(FVector(P.X,P.Y,P.Z)*B.Scale);
}
FVector Lens(const FHostile& B){
 const auto K=B.Maneuver.Kind;
 const auto Sight=K==FluxLife::EKind::Dart?WildsignalPose::FPoint{13,0,3}:K==FluxLife::EKind::Skitter?
       WildsignalPose::FPoint{19,0,5}:WildsignalPose::FPoint{23,0,3};
 return Transform(B,B.Wildlife.Map(1,Sight));
}
FVector Muzzle(const FHostile& B){return Transform(B,B.Wildlife.Map(B.Wildlife.Socket,B.Wildlife.Tip));}
FVector Wing(const FHostile& B,bool Right){return Transform(B,B.Wildlife.Map(Right?8:6,{}));}
}
namespace FluxLife {
namespace Stage {
"""
program+=between('FieldContacts.cpp',' static FVector Point(',' static float Clearance')+'}\n'
program+=between('FieldContacts.cpp','FVector Lens(const FHostile& B)','float RoomHeight(const FHostile& B)')+'}\n'
program+=r"""
namespace Wildhunt {
FVector Body(const FHostile& B){return FluxLife::Body(B);}
FVector Aim(const FHostile& B){return FluxLife::Lens(B);}
int SampleCount(const FHostile& B){return FluxLife::Samples(B);}
FBodySample Sample(const FHostile& B,int I){return FluxLife::Sample(B,I);}
}
"""
program+=header("FluxWeakspot.h")
program+=r"""
int main(){
 using namespace FluxWeakspot;
 AField F{};
 int Samples=0,Targets=0,Wings=0,Panels=0,RearBlocks=0,Clips=0;
 static_assert(int(FluxLife::EKind::Dart)==1&&int(FluxLife::EKind::Roller)==5);
 for(int K=int(FluxLife::EKind::Dart);K<=int(FluxLife::EKind::Roller);++K){
  int Faces=0,Frame=0,Air=0;
  FHostile B{};
  B.Walker=K>=4;B.Maneuver.Kind=static_cast<FluxLife::EKind>(K);
  for(int I=0;I<3600;++I){
   B.Scale=I<13?(K==1?1.12f:K==3?.98f:1.08f):LineMotion::Scale(I%16);
   B.Turn=24.f*(I%15);
   B.Pos={3312.,1120.,327.};
   B.Lift=I%177*1.24f;
   FluxLife::FFrame P{};
   P.Age=I*.123f;P.Speed=230.f;P.Wind=.39f;
   B.Maneuver.Fold=P.Fold=K>=4?(I<13?I/12.f:I%301/300.f):0.f;
   if(I>=13){
    P.Speed=(I%400)*1.f;P.Phase=P.Age*1.7f;
    P.Air=I%161/160.f;P.Wind=I%27/26.f;P.Lean=std::sin(P.Phase);
    P.Launch=(K==2||K==5)?P.Wind:0.f;
    P.Shot=(I%18==0?1.f:0.f);P.Hit=(I%13==0?1.f:0.f);
    P.Pitch=std::sin(P.Age)*30.f;
   }
   if(K>=4)B.Machine=K==4?Ironfold::Drive::Crawler(P,{}):Ironfold::Drive::Roller(P,{});
   else B.Wildlife=WildsignalPose::Sample(K,P);
   ++Frame;
   const auto Axis=FRotator(0,B.Turn,0).RotateVector({1,0,0}),Across=FVector{-Axis.Y,Axis.X,0.};
   const auto Lens=Wildhunt::Aim(B),Body=Wildhunt::Body(B);
   if((ChainOrigin(B,Lens)-Body).Size()>.01||(Center(B,120)-Body).Size()>.01)return 4;
   for(int J=0;J<Wildhunt::SampleCount(B);++J){
    const auto Target=Wildhunt::Sample(B,J);++Targets;
    const auto D=J==3?Axis:J==0?-Axis:J==1?FVector{0,0,1}:((Target.Center-Body)|Across)>0?Across:-Across;
    const auto At=Target.Center+D*360.;
    for(const auto Pad:{0.,5.,9.,14.}){
     const auto Hit=Trace(F,B,At,-D,360.,Pad);
     if(Hit.Slot<0||Hit.Travel<=0||Hit.Critical!=(Hit.Slot==3))return 1;
     if(Trace(F,B,At,-D,Hit.Travel-.05,Pad).Slot>=0)return 2;
     if(Trace(F,B,At,-D,Hit.Travel+.05,Pad).Slot!=Hit.Slot)return 3;
     ++Clips;
     if(J==3&&Pad==0&&Hit.Critical)++Faces;
     ++Samples;
     if(FluxLife::Winged(B.Maneuver.Kind)&&(J==4||J==5)){
      if(I<13&&Hit.Slot!=J)return 5;
      if(Hit.Critical)return 6;
      ++Wings;
     }
    }
   }
   const auto Rear=Body-Axis*330.;
   if((Guide(F,B,Rear)-Body).Size()>.01)return 7;
   ++RearBlocks;
   const double Margin=Wildhunt::Sample(B,3).Radius*.5;
   F.Panel=true;F.Normal=Axis;F.Center=Lens+Axis*Margin;
   for(double Pad:{0.,5.,9.,14.}){
    auto H=Trace(F,B,Lens+Axis*230.,-Axis,230.-Margin,Pad);
    if(H.Slot>=0){std::printf("blocked lens kind=%d pose=%d slot=%d pad=%.0f\n",K,I,H.Slot,Pad);return 8;}
    ++Panels;
   }
   F.Panel=false;
   if(Trace(F,B,Lens+Axis*850.+FVector{0,0,120},(-Axis*850.-FVector{0,0,120}).GetSafeNormal(),900.).Critical)++Air;
  }
  std::printf("kind=%d poses=%d front=%d elevated=%d\n",K,Frame,Faces,Air);
  if(Faces<Frame*.85)return 9;
 }
 std::printf("Weakspot native PASS samples=%d rays=%d wing=%d plate=%d rear=%d clips=%d\n",Targets,Samples,Wings,Panels,RearBlocks,Clips);
}
"""
env=environment()
compiler=shutil.which('cl.exe',path=env.get('Path',env.get('PATH')))
if not compiler:
    raise SystemExit('Use a Visual Studio x64 developer shell with C++ tools installed.')
with tempfile.TemporaryDirectory(prefix='flux-weakspot-') as temp:
    test=Path(temp)/'Sweep.cpp'
    test.write_text(program,encoding='utf-8')
    rig=Path(temp)/'Rig.cpp'
    rig.write_text(reject,encoding='utf-8')
    subprocess.run([compiler,'/nologo','/utf-8','/EHsc','/std:c++20','/O2','/W4','/WX','/I'+str(src),str(test),str(rig)],cwd=temp,env=dict(env,TMP=temp,TEMP=temp),check=True)
    subprocess.run([str(Path(temp)/'Sweep.exe')],cwd=temp,check=True)

