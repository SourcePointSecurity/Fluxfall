"""Exercise unmodified game hit-query and damage-line code on synthetic worlds.
Usage on Windows: python -B Art/AfterstormRaycast.py. No engine calls.
This substitutes deterministic host geometry and lifetime, not the ray code.
"""
from pathlib import Path
import sys,subprocess,os
home=Path(__file__).resolve().parents[1]
art=home/'Art'
target=home/'Saved/AfterstormProbe'
target.mkdir(parents=True,exist_ok=True)
base=next(p for p in home.parents if (p/'Source/Flux/Nightglass.cpp').is_file())if not (home/'Source/Flux/Nightglass.cpp').is_file() else home
def read(f):return (base/'Source/Flux'/f).read_text(encoding='utf-8-sig')
def extract(t,a,b):
    p=t.index(a)
    return t[p:t.index(b,p)]
query=read('Nightglass.cpp')
sweep=read('ShotSweep.h').split('namespace Nightglass::Projectile')[1]
sweep=sweep[sweep.index('{')+1:sweep.rindex('}')]
cons=(home/'Source/Flux/AfterstormFire.cpp').read_text(encoding='utf-8-sig')
program=r"""
#include <vector>
#include <cmath>
#include <algorithm>
#include <cassert>
#include <iostream>
using int32=int;
constexpr int INDEX_NONE=-1,ECC_Visibility=0,NAME_None=0;
struct FMath {
 static double Max(double a,double b){return std::max(a,b);}
 static double Clamp(double a,double low,double high){return std::clamp(a,low,high);}
 static double Square(double a){return a*a;}
};
struct FVector {
 double X=0,Y=0,Z=0;
 static const FVector ZeroVector;
 FVector()=default;
 FVector(double x,double y,double z):X(x),Y(y),Z(z){}
 FVector operator+(FVector p)const{return {X+p.X,Y+p.Y,Z+p.Z};}
 FVector operator-(FVector p)const{return {X-p.X,Y-p.Y,Z-p.Z};}
 FVector operator*(double s)const{return {X*s,Y*s,Z*s};}
 FVector operator/(double s)const{return *this*(1./s);}
 double operator|(FVector p)const{return X*p.X+Y*p.Y+Z*p.Z;}
 FVector& operator+=(FVector p){return *this=*this+p;}
 double SizeSquared()const{return *this|*this;}
 double Size()const{return std::sqrt(SizeSquared());}
 bool IsNearlyZero()const{return SizeSquared()<1.e-11;}
 FVector GetSafeNormal()const{return IsNearlyZero()?FVector{}:*this/Size();}
 static double DistSquared(FVector a,FVector b){return (a-b).SizeSquared();}
 static double Distance(FVector a,FVector b){return (a-b).Size();}
};
const FVector FVector::ZeroVector{};
struct AActor {int Id=0;};
bool IsValid(const AActor* p){return p!=nullptr;}
template<class T> struct TWeakObjectPtr{
 T* Value=nullptr;
 T* Get()const{return Value;}
 void operator=(T* value){Value=value;}
};
template<class T>struct Rows : std::vector<T>{
 int Num()const{return int(this->size());}
 bool IsValidIndex(int i)const{return i>=0&&i<Num();}
};
struct FBody {FVector Center;double Radius=16;bool Critical=false;};
struct FHostile{
 AActor* Actor=nullptr;
 int HP=100;double Scale=1;
 Rows<FBody> Parts;
 FVector At(int)const{return Parts[0].Center;}
};
namespace Wildhunt{
 int SampleCount(const FHostile& B){return B.Parts.Num();}
 const FBody& Sample(const FHostile& B,int i){return B.Parts[i];}
}
struct FSupply{FVector Pos; int Type=1;double Height()const{return 42;}};
struct FHitResult{double Distance=0;FVector ImpactNormal;bool bStartPenetrating=false;};
struct FCollisionQueryParams{FCollisionQueryParams(int,bool,void*){}};
struct FQuat{static constexpr int Identity=0;};
struct FCollisionShape{static int MakeSphere(float){return 0;}};
struct AField{
 Rows<FHostile> Bots;
 Rows<FSupply> Supplies;
 double Wall=1e7;
 struct {
  double X=1e7;
  float PanelHit(FVector A,FVector N,float Span,float=0)const{
   if(N.X==0)return -1;
   const double T=(X-A.X)/N.X;
   return T>=0&&T<=Span?float(T):-1.f;
  }
 } Squad;
 AField* GetWorld(){return this;}
 bool LineTraceTestByChannel(FVector A,FVector B,int,FCollisionQueryParams)const{
  return Wall<=std::max(A.X,B.X)&&Wall>=std::min(A.X,B.X);
 }
 bool LineTraceSingleByChannel(FHitResult& H,FVector A,FVector B,int K,FCollisionQueryParams P)const{
  if(!LineTraceTestByChannel(A,B,K,P))return false;
  H.Distance=std::abs((Wall-A.X)/(B.X-A.X))*(B-A).Size();
  return true;
 }
 template<class... T>bool SweepSingleByChannel(T&&...){std::abort();}
};
namespace Nightglass::Projectile {
"""+sweep+extract(read('NightglassRules.h'),'inline double Entry(','inline bool Skip(')+extract(query,'static bool Open(','int Find(')+extract(query,'FContact QueryIgnoring(','static FVector Advance(')+"}\n"+extract(cons,'struct FLine\n','\n}\n\nvoid FAfterstormFire::Equip')+r"""
using namespace Nightglass::Projectile;
int main(){
 const FVector ray(1,0,0);
 int tests=0;
 // Non-sorted actor order with four enemies, each with two overlapping samples.
 AActor agents[4];
 for(int order=0;order<2;order++)for(int disabled=-1;disabled<4;disabled++)
 for(int c=1;c<=3;c++)for(int obstacle=0;obstacle<3;obstacle++)
 for(int x=4;x<740;x++){
  AField F;
  for(int j=0;j<4;j++){
   const int k=order?3-j:j;
   agents[k].Id=k;
   FHostile B;
   B.Actor=agents+k;B.HP=k==disabled?0:100;
   const double d=120.+160*k;
   B.Parts.push_back({FVector(d,0,0),18,false});
   B.Parts.push_back({FVector(d+3,0,0),17,true});
   F.Bots.push_back(B);
  }
  if(obstacle==0)F.Wall=x;
  if(obstacle==1)F.Squad.X=x;
  if(obstacle==2)F.Supplies.push_back({FVector(x+42,0,-42)});
  FLine L;
  L.Cast(F,{},ray,750,c);
  int seen=0;
  for(int k=0;k<4&&seen<c;k++){
   if(k==disabled)continue;
   const int d=120+160*k;
   // Supply contact ties resolve in favor of the already selected actor.
   if(obstacle<2?d>=x:d-18>x)continue;
   assert(seen<L.Count);
   const auto& H=L.Hit[seen++];
   assert(H.Actor.Get()==agents+k&&H.Slot==0&&!H.Critical&&std::abs(H.Distance-(d-18))<1e-7);
  }
  if(seen!=L.Count||L.End.X>x+.00001){
   std::cerr<<"order "<<order<<" disabled "<<disabled<<" passes "<<c<<" stop "<<obstacle<<" x "<<x<<" expected "<<seen<<" actual "<<L.Count<<" ending "<<L.End.X<<"\n";
   return 1;
  }
  tests++;
 }
 AField F;
 FHostile H;
 H.Actor=agents;
 H.Parts.push_back({FVector(500,0,0),23,true});
 F.Bots.push_back(H);
 FLine L;
 L.Cast(F,{},ray,800,4);
 assert(L.Count==1&&L.Hit[0].Critical&&L.Hit[0].Distance==477.);
 F.Bots[0].Parts.push_back({FVector(590,0,0),120,false});
 H.Actor=agents+1;H.Parts[0].Center.X=519;
 F.Bots.push_back(H);
 FLine Overlap;
 Overlap.Cast(F,{},ray,800,3);
 assert(Overlap.Count==2&&Overlap.Hit[0].Actor.Get()!=Overlap.Hit[1].Actor.Get());
 std::cout<<tests<<" ordered and reverse casts, critical and nested contacts passed\n";
}
"""
src=target/'AfterstormRaycast.cpp'
src.write_bytes(program.encode())
if os.name=='nt':
    loc=Path(os.environ['ProgramFiles(x86)'])/'Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat'
    cmd='@echo off\nsetlocal\nset "TMP=%CD%"\nset "TEMP=%CD%"\ncall "'+str(loc)+'" >nul || exit /b 1\ncl /nologo /std:c++17 /O2 /EHsc /WX /W4 AfterstormRaycast.cpp || exit /b 1\nAfterstormRaycast.exe\n'
    (target/'CheckLine.cmd').write_bytes(cmd.replace('\n','\r\n').encode())
    subprocess.run(['cmd','/c','CheckLine.cmd'],cwd=target,check=True)
else:
    subprocess.run(['c++','-std=c++17','-O2',src.name,'-o','CheckLine'],cwd=target,check=True)
    subprocess.run(['./CheckLine'],cwd=target,check=True)
