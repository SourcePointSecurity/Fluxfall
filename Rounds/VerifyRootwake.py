"""Exercise the live fight, kinematics, timing and damage rules with a tiny C++20 test world.
No Unreal, content writes, saves, audio or video playback. Run python Rounds/VerifyRootwake.py.
"""
from pathlib import Path
import os,shutil,tempfile,subprocess,re
home=Path(__file__).resolve().parent
src=home.parent/'Source'/'Flux'
if not (src/'Rootwake.h').exists():src=home/'Review'/'Source'/'Flux'
def read(name):
    return (src/name).read_text('utf-8-sig')
def strip(text):
    return re.sub('(?m)^#(include|pragma).*','',text)
def chunk(text,a,b):return text[text.index(a):text.index(b,text.index(a))]
names=['hull','ring','eye','petal','arm','whip','leg','foot']
copies=[1,1,1,6,2,2,4,4]
art=home.parent/'Content'/'Models'
if not (art/'rootwake_hull.tri').exists():art=home.parent/'Models'/'Content'/'Models'
tris=sections=0
for name,n in zip(names,copies):
    rows=(art/('rootwake_'+name+'.tri')).read_text().splitlines()
    swatches={tuple(map(int,s.split()[:3])) for s in rows}
    assert 40<len(rows)<18000 and all(len(s.split())==12 for s in rows)
    if name in ('eye','petal','whip'):assert any(c[0]==255 for c in swatches)
    tris+=n*len(rows);sections+=n*len(swatches)
assert sum(copies)==21 and 8000<=tris<=36000 and 40<=sections<=130,(tris,sections)
print("Assembly",sum(copies),"pieces",tris,"triangles",sections,"sections",flush=True)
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
 static FString Printf(const char* fmt,const char* s,const char* n){char out[256];std::snprintf(out,256,fmt,s,n);return out;}
};
template<class T>using TFunctionRef=std::function<T>;
template<class T>using TSharedPtr=std::shared_ptr<T>;
template<class T>auto MakeShared(){return std::make_shared<T>();}
template<class T>struct TWeakObjectPtr{
 T* Ptr=nullptr;TWeakObjectPtr(T* p=nullptr):Ptr(p){}
 T* Get()const{return Ptr;}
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
class AActor;
class USceneComponent{
 public:
 AActor* Body;
 FQuat Q;
 FVector C;
 bool Shown=true;
 void SetVisibility(bool v){Shown=v;}
 void SetRelativeLocationAndRotation(FVector p,FRotator r){Q=r.Quaternion();C=p;}
 void SetRelativeLocationAndRotation(FVector p,FQuat r){Q=r;C=p;}
 void SetRelativeLocation(FVector p){C=p;}
 FRotator GetRelativeRotation()const{return Q.Rotator();}
 const USceneComponent& GetComponentTransform()const{return *this;}
 FVector TransformPosition(FVector v)const;
 FVector GetComponentLocation()const{return TransformPosition({});}
 virtual ~USceneComponent()=default;
};
class AActor{
 public:
 std::vector<std::unique_ptr<USceneComponent>> Pieces;
 bool Hidden=false;
 bool IsHidden()const{return Hidden;}
 FVector Pos; FRotator Rot; double Size=1.;
 void SetActorScale3D(FVector s){Size=s.X;}
 void SetActorLocationAndRotation(FVector p,FRotator r){Pos=p;Rot=r;}
 FVector GetActorLocation(){return Pos;}
 const AActor& GetActorTransform()const{return *this;}
 FVector InverseTransformPosition(FVector V)const{return Rot.Quaternion().Inverse().RotateVector(V-Pos)*(1./Size);}
 AActor* GetRootComponent(){return this;}
};
FVector USceneComponent::TransformPosition(FVector v)const{return Body->Pos+Body->Rot.RotateVector((C+Q.RotateVector(v))*Body->Size);}
enum class ECollisionEnabled{NoCollision};
class UProceduralMeshComponent:public USceneComponent{
 public:
 UMaterialInstanceDynamic Lamp;
 struct Section{struct Indices{int Num()const{return 3;}} ProcIndexBuffer;} data;
 Section* GetProcMeshSection(int){return &data;}
 int GetNumSections()const{return 1;}
 void SetupAttachment(AActor* a){Body=a;}
 void SetCollisionEnabled(ECollisionEnabled){}
 void SetGenerateOverlapEvents(bool){}
 void SetCanEverAffectNavigation(bool){}
 void SetCastShadow(bool){}
 void RegisterComponent(){}
};
template<class T>T* NewObject(AActor* A){T* p=new T;A->Pieces.emplace_back(p);return p;}

constexpr int NAME_None=0,ECC_Visibility=1,ECC_Pawn=2;
struct FCollisionQueryParams{FCollisionQueryParams(int,bool,void*){}};
struct FCollisionShape{static FVector MakeBox(FVector p){return p;}};
struct UWorld{
 bool Wall=false;double WallX=700;
 double Clearance=10000.;
 bool LineTraceTestByChannel(FVector a,FVector b,int,FCollisionQueryParams){return Wall&&(a.X-WallX)*(b.X-WallX)<0;}
 bool OverlapBlockingTestByChannel(FVector,int,int,FVector s,FCollisionQueryParams){return s.X>Clearance;}
};
namespace Highline{template<class T>bool GroundPath(int,FVector A,FVector B,T Test){return Test(A,B);}}
namespace Wildhunt{struct FBodySample{FVector Center;float Radius;bool Critical;};}
int Sounds[11]={};
void FluxWorldSound(UWorld*,int id,FVector,float,float){assert(145<=id&&id<=155);Sounds[id-145]++;}
"""
cpp+=strip(read('RootwakeRules.h'))
# Planted meshes, collision and pickups are covered in the Unreal trial.
# This portable adapter exercises the boss itself.
core=strip(read('Rootwake.h'))
core=core[:core.index('struct FRainfall')]+"""struct FRainfall {
 template<class... Args> void Grow(Args&&...){}
 template<class... Args> bool Open(Args&&...)const{return false;}
 void Fold(float){}
};
"""+core[core.index('struct FRig'):]
cpp+=core
cpp+=r"""
namespace Carillon{UMaterialInstanceDynamic* Load(UProceduralMeshComponent* c,const char*){return &c->Lamp;}}
struct FHostile{
 int Type=32;bool Cloaked=false;
 TSharedPtr<Rootwake::FRig> Bloom;
 AActor* Actor=nullptr;
 USceneComponent* Core=nullptr;
 USceneComponent* Limb[4]{};
 float HP=1000,Max=1000,Turn=180,Stride=0,Scale=1,Wind=0,WindMax=1,Attack=0,Strike=0,Readiness=0,Exposure=0,Stun=0;
 int Pattern=0;
 FVector Pos{1500,0,0},Lock;
 FVector At(float z)const{return Pos+FVector(0,0,z*Scale);}
};
class AField{
 public:
 UWorld Arena;
 std::vector<FHostile> Bots;
 bool Menu=false,Dead=false,Ready=true;
 float Tune[6]={0,0,0,0,0,1},Aim=1;
 struct Lens{FVector Pos{0,0,166};FVector GetComponentLocation(){return Pos;}} LensData,*Eye=&LensData;
 struct Panel{bool Up=false;float PanelHit(FVector,FVector,float){return Up?173:-1;}} Squad;
 FVector Here{0,0,98};
 UWorld* GetWorld(){return &Arena;}
 FVector GetActorLocation(){return Here;}
 FVector GetPawnViewLocation(){return Here+FVector(0,0,68);}
 struct NavT{int Spans=0;bool Walkable(FVector){return true;}FVector OnFloor(FVector p){return {p.X,p.Y,0};}} Nav;
 struct Control{void Feedback(AField&,float,float,bool){}} LineOps;
 struct Shot{FVector Start,End;};
 std::vector<Shot> Bolts;
 int Flares=0;
 struct FZone{FVector Center;float Power;bool Wave=false;};
 struct FZones:std::vector<FZone>{FZone& Last(){return back();}} Zones;
 void Flare(FVector,FLinearColor,float w,float t,int,float,bool=false){assert(w>0&&t>.01);Flares++;}
 void Burst(FVector,int,bool){}
 void TraceLight(FVector,FVector,int,float,float){}
 void Particle(FVector,FVector,FVector,float,bool){}
 void Bolt(FVector a,FVector b,float speed,float){assert(speed>600&&speed<1500);Bolts.push_back({a,b});}
 void Zone(FVector p,float radius,float power,float delay){assert(radius<=880&&delay>=1.f&&p.Z<30.);Zones.push_back({p,power,false});}
};
"""
cpp+=strip(read("RootwakeRig.cpp"))+strip(read("Rootwake.cpp"))
cpp+=strip(read('SightlineRules.h'))
cpp+=r"""
bool IsValid(AActor* A){return A!=nullptr;}
namespace Wildhunt{FVector Aim(const FHostile& B){return Rootwake::Aim(B);}}
struct FSightline{
 bool Assisted=false,BlockMove=false,BlockLook=false,BlockLeft=false;
 FluxPad::FPair MoveRaw{},LookRaw{};
 FluxPad::FConfig Config;
 void Assist(AField&,FRotator&,float,bool);
};
"""
assist=read('Sightline.cpp')
cpp+=assist[assist.index('void FSightline::Assist'):]
cpp+=r"""
namespace Check {
using namespace Rootwake;
int Ray(const FHostile& B,FVector Origin,FVector Target){
 const auto Dir=(Target-Origin).GetSafeNormal();
 int Best=-1;
 double Range=100000;
 for(int L=0;L<Samples;L++){
  const auto S=Sample(B,L);
  const auto V=S.Center-Origin;
  double T=V.Dot(Dir);
  if(T>0&&T<Range&&FVector::DistSquared(V,Dir*T)<S.Radius*S.Radius){
   Range=T;Best=L;
  }
 }
 return Best;
}
int Lines=0;
void See(AField& F,const FHostile& B){
 int Count=0;
 Telegraph(F,B,[&](FVector A,FVector Z,int Tone,double W){
  assert(std::isfinite(A.Dot(A)+Z.Dot(Z))&&Tone>=0&&Tone<4&&W>0);
  Count++;
 });
 assert(Count<=56);
 Lines=std::max(Lines,Count);
 assert(!Hint(B).empty());
}
}
int main(){
 using namespace Check;
 int Run=0,Shots=0,Windows=0,Frames=0,Stopped=0,Hazards=0,Won=0,Pruned=0,Rays=0;
 for(int A=-1;A<8;++A)for(int B=-1;B<8;++B){
  FBuds G;bool OK=G.Begin(A,B);
  if(A==B||A<0||B<0||A>=Petals||B>=Petals){assert(!OK&&G.Remaining()==0);continue;}
  for(int Start:{A,B}){
    assert(G.Begin(A,B)&&!G.Break(A,false)&&!G.Break(-1,true));
    assert(G.Break(Start,true)&&!G.Break(Start,true)&&!G.Complete()&&G.Remaining()==1);
    assert(G.Break(A+B-Start,true)&&G.Complete()&&!G.Remaining());
    ++Windows;
  }
 }
 for(int Rate:{20,30,60,120,144})for(int StageIndex=0;StageIndex<3;StageIndex++)
 for(int Move=0;Move<8;Move++)for(int Mode=0;Mode<7;Mode++)
 for(int Range:{802,1370,2300}){
    ++Run;
    AField F;AActor Actor;FHostile B;B.Actor=&Actor;B.Pos={double(Range),0,0};
    Bind(F,B);
    auto &R=*B.Bloom;
    assert(R.Pieces==21&&B.Attack>=Intro&&B.Core==nullptr);
    for(auto &L:R.Light)assert(L.Get());
    float Dt=1.f/Rate;
    for(int i=0;i<Rate*2;++i){
       Pose(F,B,Dt,230);
       for(int K=0;K<4;K++){
          double Z=R.Foot[K]->GetComponentTransform().TransformPosition({20,0,-85}).Z;
          assert(Z>=-.001&&Z<=15.001);
       }
       ++Frames;
    }
    B.HP=StageIndex==0?1000:StageIndex==1?500:200;Change(F,B);
    assert(R.Phase==StageIndex);
    B.Pattern=Move;
    Wind(F,B);F.Arena.Wall=Mode==1;
    const FPattern P=R.Pattern;
    assert(B.Wind>=1.90f&&R.Buds.Remaining()==2);
    int One=-1,Two=-1;
    for(int i=0;i<6;++i)if(R.Buds.Target(i))(One<0?One:Two)=i;
    assert(One>=0&&Two>=0&&One!=Two);
    if(Mode==3)std::swap(One,Two);
    const int Start=PodFirst+One,End=PodFirst+Two;
    assert(!Cut(F,B,Start));
    float Locked=0;
    for(int I=0;I<Rate*4&&B.Wind>0;++I){
       Pose(F,B,Dt,0);Track(F,B);++Frames;
       if(R.Locked){
          Locked+=Dt;
          if(Mode==0)F.Here.Y=Move%2?-345:345;
          assert(std::abs(R.Goal.Y)<.001);
       }
       if(I%5==0)See(F,B);
       if(Active(B)){
          assert(!Cut(F,B,3));
          if(Mode!=1&&R.Buds.Remaining()==2){
            for(int S:{Start,End}){
               auto Sampled=Sample(B,S);assert(Sampled.Critical);
               const auto At=Ray(B,F.GetPawnViewLocation(),Sampled.Center);
               if(At!=S){std::cerr<<"misregistered "<<At<<" expected "<<S<<" move "<<Move<<" range "<<Range<<"\n";return 61;}
               ++Rays;
            }
          }
          if((Mode==2||Mode==3||Mode==4)&&!R.Severed&&B.Wind<.31f){
              assert(Cut(F,B,Start)&&!Cut(F,B,Start));++Shots;
              assert(B.Wind>=.979f&&R.Buds.Remaining()==1&&R.Locked);
          }
          if((Mode==2||Mode==3)&&R.Severed==1&&B.Wind<.46f){
              assert(Cut(F,B,End)&&!Cut(F,B,Start));++Shots;
              assert(B.Exposure==Open&&B.Stun>0&&R.Pairs==1&&B.Wind==0);
              ++Won;break;
          }
          if(Mode==5&&!R.Phase){B.HP=280;Change(F,B);assert(R.Phase==2&&R.Pattern.Phase==0);}
          if(Mode==6){
            B.Stun=.3f;assert(!Cut(F,B,Start));Fire(F,B);assert(!R.Fired);B.Stun=0;
          }
       }
       B.Wind-=Dt;
       if(B.Wind<=0){Fire(F,B);break;}
    }
    assert(Locked>.60f&&B.Pattern==Move+1&&R.Tells==1);
    if(Mode==2||Mode==3){
       assert(!R.Fired&&F.Zones.empty()&&F.Bolts.empty());
       for(int I=0;I<Rate*.57;++I){B.Exposure-=Dt;Pose(F,B,Dt,0);}
       assert(Sample(B,3).Critical&&Ray(B,F.GetPawnViewLocation(),Eye(B))==3);
    }else{
       assert(R.Fired==1&&!R.Pairs);
       bool Ground=P.Move==EMove::Quake,Roots=P.Move==EMove::Roots;
       int Expect=P.Count()-(Mode==4&&!Ground?1:0);
       if(Mode==1&&!Ground){
           assert(F.Bolts.empty()&&F.Zones.empty()&&R.Blocked==Expect);++Stopped;
       }else{
           assert(!R.Blocked&&int(F.Bolts.size()+F.Zones.size())==Expect);
           if(Ground)assert(F.Zones.size()==1&&F.Zones.Last().Wave);
           if(Roots)assert(int(F.Zones.size())==Expect&&R.Crunch>0);
           if(Mode==4){
              ++Pruned;
              for(const auto& H:F.Zones)assert(H.Power<=.71*P.Power());
           }
           if(P.Move==EMove::Shears){
              for(const auto& Shot:F.Bolts){
                 auto C=R.Goal-Shot.Start,D=Shot.End-Shot.Start;
                 assert(Gap(C.X,C.Y,D.X,D.Y));
              }
           }
           Hazards+=Expect;
       }
    }
    for(int I=0;I<Rate*1.3;++I)Pose(F,B,Dt,0);
    F.Arena.Clearance=132.;B.Pos.X+=32;Pose(F,B,Dt,0);
    assert(B.Scale<.36f&&B.Scale>=.19f);
    F.Arena.Clearance=1800.;B.Pos.X-=32;for(int I=0;I<Rate;++I)Pose(F,B,Dt,0);
    assert(B.Scale==1.f);
    Death(F,B);assert(!R.Alive&&!Cut(F,B,Start)&&Hint(B).empty()&&!Sample(B,3).Critical);
    Telegraph(F,B,[&](auto...){assert(false);});
    for(int i=0;i<=Rate*Collapse;++i)Fall(F,&Actor,R,i*Dt,Dt);
    assert(Actor.Size<=.34);
 }
 int Guides=0;
 for(int Rate:{20,30,60,90,144})for(int Step=0;Step<8;Step++)
 for(int Range:{802,1700,2340,3220})for(int Mode:{0,1}){
    AField F;AActor Body;F.Bots.emplace_back();auto& B=F.Bots.front();
    B.Actor=&Body;B.Pos={double(Range),0,0};B.Pattern=Step;
    Bind(F,B);Pose(F,B,1.6f,0);Wind(F,B);
    B.Wind-=.46f;Pose(F,B,.46f,0);
    F.Arena.WallX=Range*.43;
    FSightline Assist;
    Assist.Config.V[FluxPad::Mode]=float(Mode);
    Assist.MoveRaw={0.,.8};
    auto Probe=[&](FVector Point,bool Expected,bool Held=true,double Offset=.36){
        auto View=(Point-F.Eye->Pos).Rotation();View.Yaw+=Offset;
        double Before=View.Yaw;Assist.Assist(F,View,1.f/Rate,Held);++Guides;
        if(Expected!=Assist.Assisted)std::cerr<<"probe "<<Guides<<" rate "<<Rate<<" step "<<Step<<" range "<<Range<<" mode "<<Mode<<" expected "<<Expected<<"\n";
        assert(Expected==Assist.Assisted);
        if(Expected)assert(View.Yaw<Before);else assert(View.Yaw==Before);
    };
    auto& R=*B.Bloom;
    for(int I=0;I<6;++I)if(R.Buds.Target(I)){
        auto Spot=Bud(B,I);
        Probe(Spot,true);Probe(Spot,false,false);
        F.Arena.Wall=true;Probe(Spot,false);F.Arena.Wall=false;
        F.Squad.Up=true;Probe(Spot,false);F.Squad.Up=false;
        F.Tune[5]=0;Probe(Spot,false);F.Tune[5]=1;
        Assist.Config.V[FluxPad::AssistGain]=0;Probe(Spot,false);Assist.Config.V[FluxPad::AssistGain]=1;
        Assist.BlockLeft=true;Probe(Spot,false);Assist.BlockLeft=false;
        Assist.MoveRaw={};Probe(Spot,!Mode);Assist.MoveRaw={0.,.8};
        Assist.BlockMove=true;Probe(Spot,!Mode);Assist.BlockMove=false;
        F.Menu=true;Probe(Spot,false);F.Menu=false;
        Body.Hidden=true;Probe(Spot,false);Body.Hidden=false;
        B.Cloaked=true;Probe(Spot,false);B.Cloaked=false;
    }
    B.Exposure=Open;B.Wind=0;
    auto Spot=Eye(B);
    Probe(Spot,true);Probe(Spot,false,true,6.);
    R.Alive=false;Probe(Spot,false);R.Alive=true;
    B.HP=0;Probe(Spot,false);B.HP=200;
    F.Eye->Pos={-4200,0,166};Probe(Spot,false);
    F.Eye->Pos=Spot+FVector(-76,0,0);Probe(Spot,false);
    F.Eye->Pos={0,0,166};F.Aim=.2f;Probe(Spot,false);F.Aim=1.f;
    B.Bloom.reset();Probe(Spot,false);
 }
 std::cout<<Guides<<" controller assist preference, occlusion and stale-target probes\n";
 for(int I=0;I<11;++I)assert(Sounds[I]>0);
 std::cout<<Run<<" engagements / "<<Frames<<" steps / "<<Windows<<" ordered pairs / "<<Shots<<" direct hits / "<<Rays<<" physical aim tests / "<<Won<<" interrupts / "<<Stopped<<" covered / "<<Pruned<<" weakened / "<<Hazards<<" attack lanes / peak "<<Lines<<" visual segments\n";
}
"""
with tempfile.TemporaryDirectory(dir=home,prefix="garden-qa-") as directory:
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


