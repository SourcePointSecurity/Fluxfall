"""Compile Whitecap's actual movement, enemy, roof, thermal and traction policies.
The adapter integrates simple acceleration and braking for path tolerances.
Unreal's swept geometry and actual controller behavior are covered by FluxWhitecapTrial.
"""
from pathlib import Path
import os,re,subprocess,tempfile,shutil
home=Path(__file__).resolve().parent
src=home.parent/'Source'/'Flux'
if not (src/'WhitecapRules.h').exists():src=home/'Review'/'Source'/'Flux'
def read(name):return re.sub('(?m)^#(include|pragma).*','',(src/name).read_text('utf-8-sig'))
cpp=r"""
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <set>
#include <vector>
#include <string>
#include <functional>
#include <iostream>

using int32=int;
using uint32=uint32_t;
using TCHAR=char;
#define TEXT(s) s
#undef assert
#define assert(expr) do{if(!(expr)){std::cerr<<"FAIL "<<__LINE__<<" "<<#expr<<"\n";std::exit(99);}}while(false)
#define UE_ARRAY_COUNT(a) (sizeof(a)/sizeof(*(a)))
constexpr double UE_DOUBLE_PI=3.14159265358979323846,Rad=UE_DOUBLE_PI/180.;
template<class T>void Swap(T& a,T& b){std::swap(a,b);}
struct FRandomStream{
 uint32 Seed;FRandomStream(int32 s):Seed(s){}
 int RandRange(int a,int b){Seed=Seed*196314165u+907633515u;return a+int((Seed>>9)/8388608.f*(b-a+1));}
};
struct FString:std::string{
 using std::string::string;
 template<class...Args>static FString Printf(const char* fmt,Args...args){char out[256];std::snprintf(out,256,fmt,args...);return out;}
};
template<class T>using TFunctionRef=std::function<T>;
template<class T>using TSharedPtr=std::shared_ptr<T>;
template<class T>auto MakeShared(){return std::make_shared<T>();}
template<class T>struct TWeakObjectPtr{
 T* Ptr=nullptr;TWeakObjectPtr(T* p=nullptr):Ptr(p){}
 T* Get()const{return Ptr;} bool IsValid()const{return Ptr!=nullptr;} void Reset(){Ptr=nullptr;} T* operator->()const{return Ptr;} operator bool()const{return IsValid();}
};
struct FMath{
 template<class T>static T Abs(T x){return std::abs(x);}
 template<class T>static T RInterpTo(T a,T b,double dt,double speed){return a+(b-a).GetNormalized()*std::clamp(dt*speed,0.,1.);}
 template<class T>static T Max(T a,T b){return std::max(a,b);}
 template<class T>static T Min(T a,T b){return std::min(a,b);}
 template<class T>static T Clamp(T x,T a,T b){return std::clamp(x,a,b);}
 template<class T>static T Sin(T x){return std::sin(x);}
 template<class T>static T Cos(T x){return std::cos(x);}
 template<class T>static T Fmod(T a,T b){return std::fmod(a,b);}
 template<class T>static T Lerp(T a,T b,double u){return a+(b-a)*u;}
 static int RoundToInt(float v){return int(std::round(v));}
 template<class T>static T Square(T x){return x*x;}
 static float FInterpTo(float a,float b,float dt,float speed){return a+(b-a)*Clamp(dt*speed,0.f,1.f);}
 static double UnwindDegrees(double a){return std::remainder(a,360.);}
 static float FixedTurn(float a,float b,float span){return a+Clamp(float(UnwindDegrees(b-a)),-span,span);}
};
struct FQuat;
struct FRotator;
struct FVector{
 double X=0,Y=0,Z=0;
 FVector()=default;
 explicit FVector(double n):X(n),Y(n),Z(n){}
 FVector(double x,double y,double z):X(x),Y(y),Z(z){}
 static const FVector ZeroVector,UpVector,RightVector;
 double operator|(FVector Other)const{return Dot(Other);}
 double Size2D()const{return std::sqrt(X*X+Y*Y);}
 double SizeSquared()const{return Dot(*this);}
 double Size()const{return std::sqrt(SizeSquared());}
 bool IsNearlyZero()const{return Dot(*this)<1e-10;}
 static double DistSquared2D(FVector a,FVector b){return (a.X-b.X)*(a.X-b.X)+(a.Y-b.Y)*(a.Y-b.Y);}
 static double Dist2D(FVector a,FVector b){return std::sqrt(DistSquared2D(a,b));}
 FVector operator+(FVector b)const{return {X+b.X,Y+b.Y,Z+b.Z};}
 FVector operator-(FVector b)const{return {X-b.X,Y-b.Y,Z-b.Z};}
 FVector operator*(double b)const{return {X*b,Y*b,Z*b};}
 double Dot(FVector b)const{return X*b.X+Y*b.Y+Z*b.Z;}
 FVector GetSafeNormal()const{return Dot(*this)>1e-10?*this*(1./std::sqrt(Dot(*this))):FVector();}
 FVector GetSafeNormal2D()const{return FVector(X,Y,0).GetSafeNormal();}
 static double DistSquared(FVector a,FVector b){return (a-b).Dot(a-b);}
 static FVector CrossProduct(FVector a,FVector b){return {a.Y*b.Z-a.Z*b.Y,a.Z*b.X-a.X*b.Z,a.X*b.Y-a.Y*b.X};}
 FRotator Rotation()const;
};
const FVector FVector::ZeroVector{},FVector::UpVector(0,0,1),FVector::RightVector(0,1,0);
FVector operator*(double D,FVector V){return V*D;}
struct FQuat{
 static constexpr int Identity=0;
 FVector X{1,0,0},Y{0,1,0},Z{0,0,1};
 FVector RotateVector(FVector A)const{return X*A.X+Y*A.Y+Z*A.Z;}
 FQuat operator*(const FQuat& B)const{return {RotateVector(B.X),RotateVector(B.Y),RotateVector(B.Z)};}
 FQuat Inverse()const{return {{X.X,Y.X,Z.X},{X.Y,Y.Y,Z.Y},{X.Z,Y.Z,Z.Z}};}
 FRotator Rotator()const;
};
struct FRotator{
 double P,Y,R;
 FRotator(double p=0,double y=0,double r=0):P(p*Rad),Y(y*Rad),R(r*Rad){}
 FVector RotateVector(FVector v)const{
  const auto x=v.X,y=v.Y*cos(R)+v.Z*sin(R),z=v.Z*cos(R)-v.Y*sin(R);
  const double f=x*cos(P)-z*sin(P);
  return {f*cos(Y)-y*sin(Y),f*sin(Y)+y*cos(Y),x*sin(P)+z*cos(P)};
 }
 FVector Vector()const{return RotateVector({1,0,0});}

};
constexpr int NAME_None=0,ECC_Visibility=0;
constexpr int INDEX_NONE=-1;
struct FCollisionQueryParams{FCollisionQueryParams(int,bool,void*){}};
class UWorld{
public:bool Cover=false;
bool LineTraceTestByChannel(FVector,FVector,int,const FCollisionQueryParams&){return Cover;}
};
class AActor{};
class UCharacterMovementComponent{
public:
 bool Ground=true;
 bool IsMovingOnGround(){return Ground;}
 float MaxWalkSpeed=660,GroundFriction=7.3f,BrakingDecelerationWalking=1790;
};
class AField{
public:
 int32 Wait=0,Slide=0;
 bool Ready=true,Dead=false,Menu=false,Clear=false;
 struct{bool Active=false;}Proof;
 struct{bool Active=false;bool Traveling()const{return Active;}}Slip;
 struct{void Feedback(AField&,float,float,bool){}}LineOps;
 UWorld World;UCharacterMovementComponent M;
 FVector Here,Velocity;
 FVector GetVelocity()const{return Velocity;}
 FVector GetActorLocation()const{return Here;}
 UCharacterMovementComponent* GetCharacterMovement(){return &M;}
 UWorld* GetWorld(){return &World;}
};
struct FHostile{
 bool Elite=false,Air=false;
 float Dash=0,Wind=0;
 FVector Position;
 bool Boss()const{return Elite;}
 bool Flying()const{return Air;}
 FVector At(double Z)const{return Position+FVector(0,0,Z);}
};
bool FluxIceRoof(UWorld*,FVector P){return P.X<-1300.;}
int sounds[6]{};
void FluxSound(UWorld*,int N){assert(N>=189&&N<=194);sounds[N-189]++;}
template<class T>using Array=std::vector<T>;
template<class T>struct TArray: Array<T>{
 using Array<T>::Array;
 int Num()const{return int(Array<T>::size());}
};
#define MoveTemp std::move
"""
cpp+=read("LongreachRules.h")+read("WhitecapRules.h")
cpp+=r"""
namespace Longreach{
struct FStation{
 FPlan Plan;
 float Cool[2]={};
 int Armed=0,Flying=0;bool Online=false;
 void Begin(AActor*,FPlan&& P,const TArray<FPort>*){Plan=std::move(P);}
 void Viewer(FVector){}
 void Advance(UWorld*,float){}
 void Stop(){}
};
}
"""
cpp+=read("Whitecap.h")+read("Whitecap.cpp").split('// A compact per-station')[0]
cpp+=r"""
using namespace Whitecap;
int main(){
 int journeys=0,ticks=0;
 double maxSlip=0,shortest=300,limit=0;
 for(int rate:{20,24,30,45,60,90,120,144})for(int hand:{-1,1})for(int lag:{0,1,2}){
   const float Dt=1.f/rate;
   AField F; FWeather W;
   Longreach::FPlan Plan;Plan.Id=14;
   Plan.Consoles.push_back({{-2400,450,0},0});
   Plan.Lanes.push_back({{},FVector(0,hand,0),90.*hand});
   auto L=Plan.Lanes[0];
   W.Begin(nullptr,std::move(Plan),{});
   auto& R=W.Run;
   auto& M=F.M;
   auto Step=[&](bool Sprint,bool Aim,FVector Input){
      ++ticks;
      M.MaxWalkSpeed=Aim?345:Sprint?1060:660;
      W.Move(F,Dt,Sprint,Aim,Input);
   };
   F.Here=L.At(425,0,98);F.Velocity=L.Axis*610.;
   Step(false,false,L.Axis);assert(!R.Active()&&!W.Movement.IsValid());
   for(int mode=0;mode<3;mode++){
      M.Ground=mode!=0;F.Slip.Active=mode==1;F.Slide=mode==2;
      Step(true,false,L.Axis);assert(!R.Active());
   }
   F.Slide=0;
   Step(true,false,L.Axis);assert(R.Active()&&M.GroundFriction==Grip);
   Step(true,false,L.Axis*(-1));assert(!R.Active()&&R.Braking&&M.GroundFriction==BrakeGrip);
   F.Here=L.At(Length+4.,0,98);Step(true,false,L.Axis);
   assert(M.GroundFriction==7.3f&&M.BrakingDecelerationWalking==1790);
   F.Here=L.At(5400.,0,98);F.Velocity={};
   double peak=0.,turn=0.,returned=0.,stop=0.;
   bool aim=false,steer=false;
   std::vector<std::pair<FVector,bool>> inputs(lag);
   for(int i=0;i<8*rate;i++){
     auto pos=L.Local(F.Here);
     const auto side=FVector(-hand,0,0);
     FVector move=L.Axis*(-1);
     if(!aim&&pos.X<4500.){
        if(!steer&&pos.Y<62.)move=(move+side*.56).GetSafeNormal2D();
        else{
            steer=true;
            turn=std::max(turn,pos.Y);
            if((F.Velocity|side)>-88.&&pos.Y>16.)move=(move-side*1.24).GetSafeNormal2D();
            else if(pos.Y>10.)move=(move-side*.19).GetSafeNormal2D();
            else move=(move+side*.36).GetSafeNormal2D();
            returned=std::max(returned,turn-pos.Y);
        }
     }
     if(!aim&&pos.X<2340.){aim=true;stop=pos.X;}
     inputs.push_back({aim?FVector():move,aim});
     const auto v=inputs.front();inputs.erase(inputs.begin());
     const auto X=v.first;
     auto speed=F.Velocity.Size();
     Step(!v.second,v.second,X);
     if(!X.IsNearlyZero()){
        F.Velocity=F.Velocity+(X*speed-F.Velocity)*std::min(1.f,Dt*M.GroundFriction);
        F.Velocity=F.Velocity+X*(Dt*2048.);
        if(F.Velocity.Size()>M.MaxWalkSpeed)F.Velocity=F.Velocity.GetSafeNormal2D()*M.MaxWalkSpeed;
     }else F.Velocity=F.Velocity.GetSafeNormal2D()*std::max(0.,speed-Dt*(speed*2*M.GroundFriction+M.BrakingDecelerationWalking));
     F.Here=F.Here+F.Velocity*Dt;
     maxSlip=std::max(maxSlip,std::abs(pos.Y));
     peak=std::max(peak,speed);
     if(aim&&speed<1.){stop-=pos.X;break;}
   }
   shortest=std::min(shortest,returned);limit=std::max(limit,stop);
   assert(peak>1300&&turn>45&&returned>21&&stop<510&&maxSlip<Half);
   assert(R.Brakes==2&&!R.Active());
   F.Velocity={};
   while(R.Seconds<17.1f)Step(false,false,{});
   FHostile Enemy;
   assert(R.Fronts==1&&R.Warnings==1&&M.MaxWalkSpeed<610&&W.EnemyRate(&F.World,Enemy)<.80f);
   Enemy.Elite=true;assert(W.EnemyRate(&F.World,Enemy)==1);
   Enemy.Elite=false;Enemy.Air=true;assert(W.EnemyRate(&F.World,Enemy)==1);
   Enemy.Air=false;Enemy.Position=F.Here=FVector(-2145,450,98);
   F.World.Cover=true;
   for(int j=0;j<rate;j++)Step(false,false,{});
   assert(!R.Heats&&R.Inside&&M.MaxWalkSpeed==660&&W.EnemyRate(&F.World,Enemy)==1);
   F.World.Cover=false;
   for(int j=0;j<rate;j++)Step(false,false,{});
   assert(R.Heats==1&&R.Warm>5.&&R.Safe);
   F.Here={};
   for(int j=0;j<rate;j++)Step(false,false,{});
   assert(!R.Inside&&M.MaxWalkSpeed==660&&R.Safe&&R.Warm>4.&&R.Power>.90);
   for(int j=0;j<5*rate;j++)Step(false,false,{});
   assert(!R.Safe&&!R.Warm&&!R.Inside);
   F.Here=L.At(1740,0,98);F.Velocity=L.Axis*912.;Step(true,false,L.Axis);
   assert(W.Movement.IsValid());W.Restore();
   assert(M.GroundFriction==7.3f&&M.BrakingDecelerationWalking==1790);
   journeys++;
 }
 for(auto s:sounds)assert(s>=journeys);
 std::cout<<journeys<<" crossings, "<<ticks<<" updates, max lateral cm "<<maxSlip<<", min steer return "<<shortest<<", max stop "<<limit<<std::endl;
}
"""
with tempfile.TemporaryDirectory(dir=home,prefix="polar-qa-") as directory:
    target = Path(directory)
    (target / "check.cpp").write_text(cpp, encoding="utf-8")
    if os.name == "nt":
        env = dict(os.environ)
        if not shutil.which("cl"):
            setup = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/2022/BuildTools/VC/Auxiliary/Build/vcvars64.bat"
            lines = subprocess.check_output(f'call "{setup}" >nul && set', shell=True, text=True, errors="replace")
            env.update((k.upper(),v) for k,v in (line.split("=",1) for line in lines.splitlines() if "=" in line and not line.startswith("=")))
        env.update(TEMP=str(target),TMP=str(target))
        compiler = shutil.which("cl", path=env.get("Path", env.get("PATH")))
        subprocess.run([compiler, "/nologo", "/std:c++20", "/O2", "/EHsc", "check.cpp"], cwd=target, env=env, check=True)
        program = target / "check.exe"
    else:
        subprocess.run(["c++", "-O2", "-std=c++20", "check.cpp", "-o", "check"], cwd=target, check=True)
        program = target / "check"
    subprocess.run([str(program)],check=True,cwd=target)


