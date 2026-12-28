"""Native C++20 Foundry Hold tests. Compiles actual lifecycle, charge and role code.
The fixture supplies navigation, visibility, collision, actors and reward sinks instead of Unreal.
"""
from pathlib import Path
import os,re,subprocess,tempfile,shutil
home=Path(__file__).resolve().parent
src=home.parent/'Source'/'Flux'
if not (src/'Ironwork.h').exists():src=home/'Review'/'Source'/'Flux'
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
 double Yaw=Y/Rad,Pitch=P/Rad,Roll=R/Rad;
 FRotator operator-(FRotator B)const{return {Pitch-B.Pitch,Yaw-B.Yaw,Roll-B.Roll};}
 FRotator operator+(FRotator B)const{return {Pitch+B.Pitch,Yaw+B.Yaw,Roll+B.Roll};}
 FRotator operator*(double K)const{return {Pitch*K,Yaw*K,Roll*K};}
 FRotator GetNormalized()const{return {std::remainder(Pitch,360.),std::remainder(Yaw,360.),std::remainder(Roll,360.)};}
 FQuat Quaternion()const{return {RotateVector({1,0,0}),RotateVector({0,1,0}),RotateVector({0,0,1})};}
};
FRotator FQuat::Rotator()const{return {std::asin(std::clamp(X.Z,-1.,1.))/Rad,std::atan2(X.Y,X.X)/Rad,std::atan2(-Y.Z,Z.Z)/Rad};}
FRotator FVector::Rotation()const{return {std::atan2(Z,std::sqrt(X*X+Y*Y))/Rad,std::atan2(Y,X)/Rad,0};}
struct FLinearColor{
 float r,g,b;
 FLinearColor(float x=0,float y=0,float z=0):r(x),g(y),b(z){}
 FLinearColor operator*(float k)const{return {r*k,g*k,b*k};}
};
class UMaterialInstanceDynamic{
 public:void SetVectorParameterValue(const char*,FLinearColor c){assert(c.r>=0&&c.b>=0);}
};

template<typename T>struct TArray:std::vector<T>{
 int Num() const{return int(this->size());}
 bool IsValidIndex(int i)const{return i>=0&&i<Num();}
 template<class Predicate>const T* FindByPredicate(Predicate Test)const{
  for(auto& Item:*this)if(Test(Item))return &Item; return nullptr;
 }
};
struct AActor{bool Hidden=false;bool IsHidden()const{return Hidden;}};
bool IsValid(const AActor* A){return A!=nullptr;}
constexpr int NAME_None=0,ECC_Visibility=1,ECC_Pawn=2;
struct FCollisionQueryParams{FCollisionQueryParams(int,bool,const void*){}};
struct FCollisionShape{static FVector MakeBox(FVector V){return V;}};
struct UWorld{
 bool Closed=false,Cover=false;
 bool LineTraceTestByChannel(FVector A,FVector B,int,FCollisionQueryParams){return Cover&&FVector::Dist2D(A,B)>825;}
 bool OverlapBlockingTestByChannel(FVector,int,int,FVector,FCollisionQueryParams){return Closed;}
};
TArray<FVector> FluxObjectiveSites(UWorld*){return {};}
struct FFluxNav{
 void Update(FVector){}
 FVector Direction(FVector P){return (P*-1.).GetSafeNormal2D();}
 FVector OnFloor(FVector P)const{return {P.X,P.Y,0};}
 bool Walkable(FVector)const{return true;}
};
int sounds[8]={};
void FluxSound(UWorld*,int I){if(I!=13){assert(I>=171&&I<=178);++sounds[I-171];}}
void FluxWorldSound(UWorld* W,int I,FVector,float,float){FluxSound(W,I);}
namespace FluxTactics{
 enum class ERole{Brawler,Lancer,Gunner,Skirmisher};
 struct Entry{ERole Role;};
 constexpr Entry Profiles[]={{ERole::Brawler},{ERole::Gunner},{ERole::Skirmisher}};
}
namespace Wildhunt{bool New(int T){return T>=27&&T<=29;}}
struct AField;
struct FHostile{
 struct {int Kind=0;} Patrol,Caravan,Court;
 int Type=1,Lane=1;
 bool Cloaked=false,Elite=false,Ordered=false;
 float HP=100,Max=100,Stun=0,Disrupt=0,Dash=0,Wind=0,EvadeTime=0,Blocked=0;
 AActor* Actor=nullptr;FVector Pos;
 bool Flying()const{return Type==2;}
 bool Boss()const{return Elite;}
 FVector At(double Z)const{return Pos+FVector(0,0,Z);}
};
namespace VaultTrail{enum class ESource{Hold};}
struct UFluxSave{
 int CampaignSeed=757,Wave=1,FoundryWave=0,FoundryTier=0,Equipped=0,Alloy=0,Loot=0;
 TArray<int> GunXP;
 UFluxSave(){GunXP.resize(3);}
 void GrantAlloy(int N){Alloy+=N;}
 void AwardMastery(int N){GunXP.at(Equipped)+=N;}
 int RollLoot(bool Elite,VaultTrail::ESource Source){assert(!Elite&&Source==VaultTrail::ESource::Hold);++Loot;return 81;}
};
class AField{
 public:
 UFluxSave Save; TWeakObjectPtr<UFluxSave> P=&Save;
 FFluxNav Nav;mutable UWorld World;
 FVector Here;
 UWorld* GetWorld()const{return &World;}
 FVector GetVelocity()const{return FVector();}
 FVector GetActorLocation()const{return Here;}
 bool Ready=true,Practice=false,HasBoss=false,BossPending=true,Dead=false,Clear=false,Chart=true,Menu=true,SavePending=false;
 float HP=100,Wait=0,Slide=0;
 int Left=8,LayoutSeed=867,Picked=0;
 TArray<FHostile> Bots;
 AActor Bodies[10];
 void Prize(int Id,FVector){assert(Id==81);++Picked;}
 void Flare(FVector,FLinearColor,float,float,int,float){}
 struct{bool Active=false;}Proof;
 struct{bool On=false;bool Running()const{return On;}}Courier;
 struct{bool On=false;bool Traveling()const{return On;}}Slip;
 struct{TWeakObjectPtr<AActor> Target;}TrailHunt;
 struct{int Slot(const FHostile& B){return B.Ordered?0:-1;}}Orders;
 struct{void Feedback(AField&,float,float,bool){}}LineOps;
 struct Drive{bool Ground=true; bool IsMovingOnGround(){return Ground;}}Movement;
 Drive* GetCharacterMovement(){return &Movement;}
};
"""
cpp+=read('Ironwork.h')+read('FieldOps.h')+read('FieldOps.cpp')
cpp+=r"""
void FFieldOps::Assemble(AField& F){Rig=&F.Bodies[9];}
void FFieldOps::Display(AField&){}
void FFieldOps::Remove(AField&){Rig.Reset();}

using namespace Ironwork;
int main(){
 int trials=0,rolled=0,failed=0,ticks=0,met=0,paths=0;
 for(int Rate:{20,30,60,90,120,144})for(int Risk:{0,1})for(int Play=0;Play<12;++Play)
 for(int Role=0;Role<3;++Role)for(int I=0;I<4;++I){
   ++trials;const float Dt=1.f/Rate;
   AField F;F.LayoutSeed=757+7919*I;FFieldOps O;
   assert(O.Eligible(F));
   F.Left=3;assert(!O.Eligible(F));F.Left=4;assert(O.Eligible(F));
   F.HasBoss=true;assert(!O.Eligible(F));F.HasBoss=false;
   F.Courier.On=true;assert(!O.Eligible(F));F.Courier.On=false;
   F.Proof.Active=true;assert(!O.Eligible(F));F.Proof.Active=false;
   F.Practice=true;assert(!O.Eligible(F));F.Practice=false;
   F.Left=8;
   assert(!O.Input(F,true,true,false,0));
   assert(O.Input(F,true,false,false,0)&&O.Panel&&O.Ready);
   assert(O.Input(F,false,false,false,Risk?1:-1));
   assert(O.Input(F,false,true,false,0)&&!F.Menu&&!F.Chart&&O.Heat.Busy()&&O.Starts==1);
   auto& H=O.Heat;
   assert(H.Stoke==bool(Risk));
   F.Here=O.Center+FVector(0,0,98);
   F.Bots.emplace_back();
   auto& B=F.Bots[0];B.Actor=&F.Bodies[0];B.Type=Role;B.Pos=O.Center+O.Axis*(Role==0?792.:1134.);
   O.Tick(F,Dt);
   assert(H.Work()&&H.Power&&O.Reached&&H.Reload()==(Risk?1.45f:1.f));
   assert(H.Incoming()==(Risk?1.15f:.8f));
   F.Menu=true;float Check=H.Time;O.Tick(F,1);assert(H.Time==Check);F.Menu=false;
   F.Bots.emplace_back();
   F.Bots[1].Type=2;F.Bots[1].Actor=&F.Bodies[1];F.Bots[1].Pos=O.Center+O.Axis*610;
   F.Bots[1].Ordered=true;
   int First=0;
   for(int K=0;K<75*Rate&&H.Busy();++K){
     ++ticks;
     auto& Bot=F.Bots[0];
     F.Here=O.Socket(-H.Side())+FVector(0,0,98);
     if(Play==5){Bot.Ordered=true;F.Here=F.Here+O.Axis*2500.;}
     if(Play==6)F.Here=O.Socket(H.Side())+FVector(0,0,98);
     if(H.Work()){
       FVector D;float Speed=0;
       assert(!O.Route(F,F.Bots[1],D,Speed));
       if(O.Route(F,Bot,D,Speed)){++paths;assert(Speed>.5&&Speed<1.&&D.Size()>.999);}
       if(O.Tell>0&&O.Tell<.99&&Play!=6&&Play!=5){
          ++met;
          const auto N=O.Disarms;
          if(!First&&I==3){
             First=1;F.World.Cover=true;O.Tick(F,Dt);F.World.Cover=false;
             if(Role!=0){assert(O.Tell<=0&&O.Disarms==N);continue;}
          }
          if(I==0)O.Hit(F,Bot,1.f,true);
          else if(I==1){
            O.Hit(F,Bot,4.f,false);assert(O.Disarms==N);O.Hit(F,Bot,5.f,false);
          }else if(I==2){Bot.Stun=.1f;O.Tick(F,Dt);Bot.Stun=0;}
          else O.Hit(F,Bot,11.f,false);
          assert(O.Disarms==N+1);
       }
       if(Play==8&&H.Round==2&&H.Age>.4f){F.HP=0;}
       if(Play==9&&H.Round==2&&H.Age>.4f){F.Left=0;}
       if(Play==10&&H.Round==2&&H.Age>.4f){++F.P->Wave;}
       if(Play==11&&H.Round==2&&H.Age>.4f){F.P->FoundryTier=1;F.P->FoundryWave=1;}
     }
     if(H.Phase==EPhase::Offer){
       assert(H.Reload()==1.f&&H.Incoming()==1.f);
       if(Play==7){
          F.Chart=F.Menu=true;assert(O.Input(F,true,false,false,0));
          O.Input(F,false,false,false,1);O.Input(F,false,true,false,0);break;
       }
       if(Play==4){F.Left=0;}
       F.Here=O.Center+FVector(0,0,98);
       if(H.Age>.53f&&Play!=3){
          int Pick=Play==0||(Play==1&&H.Stake==2)?-1:1;
          F.Here=O.Socket(Pick)+FVector(0,0,98);
       }
     }
     O.Tick(F,Dt);
   }
   const int Tier=Play==2?3:Play==1?2:(Play<=4||Play==9)?1:0;
   assert(!H.Busy()&&!O.Rig.IsValid());
   if(Tier>0){
      assert(O.Banks==1&&O.Paid(F)&&F.P->FoundryTier==Tier&&F.P->Alloy==Alloy(Tier,Risk));
      assert(F.P->GunXP[0]==Mastery(Tier)&&F.SavePending&&F.P->Loot==int(Tier==3)&&F.Picked==F.P->Loot);
      ++rolled;O.Reset(F);assert(!O.Eligible(F));
   }else{
      assert(O.Banks==0&&!F.SavePending&&!F.P->Alloy&&!F.P->Loot&&H.Phase==EPhase::Miss);++failed;
      if(Play==5)assert(H.Reason==EReason::Late);
      if(Play==6)assert(H.Reason==EReason::Overheat);
   }
   O.Tick(F,Dt);assert(H.Incoming()==1.f&&!O.Eligible(F));
 }
 for(int I=0;I<8;++I)assert(sounds[I]>0);
 for(int N:{0,1,2,3,4})for(int Rank:{0,1,2,3,4}){
    FHeat H;H.Start(false);H.Phase=EPhase::Pay;H.Stake=Rank;
    assert(H.Claim(7,N==0?7:6,N==1,N!=2)==(N==0&&Rank>0&&Rank<=3));
    assert(!H.Claim(7,7,false,true));
 }
 std::cout<<trials<<" runs / "<<ticks<<" frames / "<<met<<" link challenges / "<<paths<<" role movements / "<<rolled<<" payouts / "<<failed<<" clean exclusions\n";
}
"""
with tempfile.TemporaryDirectory(dir=home,prefix="ironwork-qa-") as directory:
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


