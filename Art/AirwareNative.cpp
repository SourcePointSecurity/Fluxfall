// Portable test doubles for UE types. AirwareNative.py inserts the production
// drawing code, complete pen tessellator and actual pulse/budget declarations.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>
using int32=int32_t;
#define TEXT(V) V
#define VERIFY(B) do{ if(!(B)){std::fprintf(stderr,"failed at %d %s\n",__LINE__,#B);std::exit(1);} }while(false)
constexpr int32 INDEX_NONE=-1,NAME_None=0,ECC_Visibility=1;
enum class EAllowShrinking {No};
template<class T>struct TWeakObjectPtr{};
template<class T>struct TArray:std::vector<T>{
 int Num()const{return int(this->size());}
 void Add(T V){this->push_back(V);}
 void Append(std::initializer_list<T> L){this->insert(this->end(),L);}
 void Reset(){this->clear();}
 template<class Test> T* FindByPredicate(Test P){for(auto& Entry:*this)if(P(Entry))return &Entry;return nullptr;}
 template<class Test> int IndexOfByPredicate(Test P){for(int I=0;I<Num();I++)if(P((*this)[I]))return I;return -1;}
 template<class Test> void RemoveAll(Test P){this->erase(std::remove_if(this->begin(),this->end(),P),this->end());}
 void RemoveAt(int I,int N,EAllowShrinking){this->erase(this->begin()+I,this->begin()+I+N);}
};
struct FVector
{
 double X=0,Y=0,Z=0;
 FVector()=default;
 FVector(double A,double B,double C):X(A),Y(B),Z(C){}
 static const FVector ZeroVector,UpVector,ForwardVector,RightVector;
 FVector operator*(double T)const{return {X*T,Y*T,Z*T};}
 FVector operator+(FVector B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
 FVector operator-()const{return {-X,-Y,-Z};}
 FVector operator-(FVector B)const{return *this+(-B);}
 FVector& operator+=(FVector B){return *this=*this+B;}
 FVector& operator-=(FVector B){return *this=*this-B;}
 FVector& operator/=(double T){return *this=*this*(1./T);}
 FVector operator^(FVector B)const{return {Y*B.Z-Z*B.Y,Z*B.X-X*B.Z,X*B.Y-Y*B.X};}
 double operator|(FVector B)const{return X*B.X+Y*B.Y+Z*B.Z;}
 double SizeSquared()const{return *this|*this;}
 double Size()const{return std::sqrt(SizeSquared());}
 bool IsNearlyZero()const{return SizeSquared()<1.e-8;}
 bool ContainsNaN()const{return !std::isfinite(X)||!std::isfinite(Y)||!std::isfinite(Z);}
 FVector GetSafeNormal()const{return IsNearlyZero()?FVector{}:*this*(1./Size());}
 FVector GetSafeNormal2D()const{return FVector(X,Y,0).GetSafeNormal();}
 static double DistSquared(FVector A,FVector B){return (A-B).SizeSquared();}
};
const FVector FVector::ZeroVector{},FVector::UpVector{0,0,1},FVector::ForwardVector{1,0,0},FVector::RightVector{0,1,0};
static FVector operator*(double A,FVector B){return B*A;}
namespace FMath{
 using std::isfinite;
 static bool IsFinite(double X){return std::isfinite(X);}
 static double Abs(double X){return std::abs(X);}
 static double Sin(double X){return std::sin(X);}
 static double Cos(double X){return std::cos(X);}
 static double Tan(double X){return std::tan(X);}
 static double Atan2(double Y,double X){return std::atan2(Y,X);}
 static double Sqrt(double X){return std::sqrt(X);}
 static double DegreesToRadians(double X){return X*0.017453292519943295;}
 static double Clamp(double X,double L,double H){return std::clamp(X,L,H);}
 static int RoundToInt(float X){return int(std::lround(X));}
 template<class T>T Min(T A,T B){return std::min(A,B);}
 template<class T>T Max(T A,T B){return std::max(A,B);}
 static FVector ClosestPointOnSegment(FVector P,FVector A,FVector B){return A+(B-A)*Clamp(((P-A)|(B-A))/(B-A).SizeSquared(),0.,1.);}
}
struct FRotator
{
 double Pitch=0,Yaw=0;
 FVector Vector()const{auto P=FMath::DegreesToRadians(Pitch),Y=FMath::DegreesToRadians(Yaw);return {cos(P)*cos(Y),cos(P)*sin(Y),sin(P)};}
 FVector RotateVector(FVector V)const{
  VERIFY(V.Y==1&&V.X==0&&V.Z==0);
  auto Y=FMath::DegreesToRadians(Yaw);
  return {-sin(Y),cos(Y),0};
 }
};
// RIBBONS
static bool Classic=false;
struct FCommandLine{static int Get(){return 0;}};
struct FParse{static bool Param(int,const char* Name){return Classic&&std::string(Name)=="ClassicAirware";}};
struct FCollisionQueryParams{FCollisionQueryParams(int,bool,void*){}};
struct FHitResult{FVector ImpactNormal,ImpactPoint;};
struct UWorld
{
 FVector Normal{0,0,1};
 bool Gap=false,Occluded=false;
 int Rays=0;
 bool LineTraceTestByChannel(FVector,FVector,int,FCollisionQueryParams){++Rays;return Occluded;}
 bool LineTraceSingleByChannel(FHitResult& Hit,FVector A,FVector B,int,FCollisionQueryParams){
   ++Rays;Hit.ImpactPoint=A-FVector(0,0,26);Hit.ImpactNormal=Normal;VERIFY(A.Z-B.Z==69);return !Gap;
 }
};
enum EAxis{AspectRatio_MaintainYFOV,AspectRatio_MaintainXFOV,AspectRatio_MajorAxisFOV};
struct FAxis{EAxis Value=AspectRatio_MaintainYFOV;EAxis GetValue()const{return Value;}};
struct ULocalPlayer{FAxis AspectRatioAxisConstraint;};
struct APlayerController{
 int32 W=1280,H=720;ULocalPlayer Local;
 void GetViewportSize(int& X,int& Y){X=W;Y=H;}
 ULocalPlayer* GetLocalPlayer(){return &Local;}
};
template<class T>T* Cast(T* Value){return Value;}
struct FEye
{
 FVector Point{0,0,164};
 FVector GetComponentLocation()const{return Point;}
 float FieldOfView=94,AspectRatio=16/9.f;
 bool bOverrideAspectRatioAxisConstraint=false,bConstrainAspectRatio=false;
 FAxis AspectRatioAxisConstraint;
};
struct FCapsule{double GetScaledCapsuleHalfHeight()const{return 96;}};
struct FMotes{
 int Calls=0,Active=0;
 int Busy()const{return Active;}
 bool Emit(AField&,AetherFX::ECue Cue,FVector,FVector Axis){
  VERIFY(!AetherFX::Priority(Cue)&&AetherFX::Price(Cue)<=22&&fabs(Axis.Size()-1)<.001);
  ++Calls;return true;
 }
};
class AField{
public:
 APlayerController Controller;
 FCapsule Capsule;
 FEye Camera;FEye* Eye=&Camera;
 bool Ready=true,Menu=false,Dead=false,Clear=false,Chart=false;
 float Aim=0,Wait=0,Tune[7]={0,0,0,0,0,0,1};
 struct {struct {int Flash=100;} Applied;}OutputCab;
 FFluxRibbons Ribbons;
 struct {int Num()const{return 8;}}Paints;
 FMotes Motes;
 FVector Here{0,0,96},Speed{1030,0,420};
 FRotator Look;
 UWorld Local;
 UWorld* GetWorld(){return &Local;}
 FCapsule* GetCapsuleComponent(){return &Capsule;}
 APlayerController* GetController(){return &Controller;}
 FRotator GetControlRotation()const{return Look;}
 FVector GetActorLocation()const{return Here;}
 FVector GetVelocity()const{return Speed;}
};
// WIND

static int Tests=0,MaxStrokes[3]={},Visible=0,MaxCombined=0;
static double Central=1.,MinDepth=1.e6;
static int Validate(AField& F,int Mode,double ViewX=0,double ViewY=0,FILE* Stream=nullptr)
{
 auto& P=F.Ribbons.Pen;
 const auto D=F.Look.Vector(),R=F.Look.RotateVector(FVector::RightVector),U=D^R;
 int Total=0,OnScreen=0;
 for(int J=0;J<5;++J)
 {
  const auto& S=P.Ink[J];
  VERIFY(J!=2||S.V.Num()==0);
  VERIFY(S.V.Num()%6==0&&S.I.Num()==S.V.Num()*4);
  for(auto Index:S.I)VERIFY(Index>=0&&Index<S.V.Num());
  for(auto Point:S.V)
  {
   VERIFY(!Point.ContainsNaN());
   VERIFY((Point-P.Eye).Size()>38.);
   if(Mode==0)
   {
    const FVector Ray=Point-P.Eye;
    const double Z=Ray|D,X=(Ray|R)/(Z*ViewX),Y=(Ray|U)/(Z*ViewY);
    MinDepth=std::min(MinDepth,Z);
    Central=std::min(Central,std::abs(X));
    VERIFY(std::abs(X)>.65&&Z>59.);
    if(std::abs(X)<1&&std::abs(Y)<1)++OnScreen;
   }
   if(Mode==2)VERIFY((Point|F.Local.Normal)>1.9);
  }
  for(int K=0;K<S.V.Num();K+=6)
  {
   ++Total;
   if(Stream)
   {
    std::fprintf(Stream,"%d",J);
    for(int N=0;N<6;++N)
    {
     auto X=S.V[K+N];
     std::fprintf(Stream,",%.5f,%.5f,%.5f",X.X,X.Y,X.Z);
    }
    std::fprintf(Stream,"\n");
   }
  }
 }
 ++Tests;MaxStrokes[Mode]=std::max(MaxStrokes[Mode],Total);
 VERIFY(Total==P.Count&&Total<=40);
 return OnScreen;
}
static void Tick(AField& F,double Dt)
{
 for(auto& P:F.Ribbons.Pulses)P.Age+=Dt;
 F.Ribbons.Pulses.RemoveAll([](const FFluxPulse& P){return P.Age>=P.Duration;});
}
static int Draw(AField& F,int Mode,double T,double X=0,double Y=0,FILE* Out=nullptr)
{
 auto& P=F.Ribbons.Pen;
 P.Reset(F.Eye->Point);
 auto* Pulse=F.Ribbons.Pulses.FindByPredicate([&](const FFluxPulse& V){
   return Mode==0?V.Shape==Airware::Filament::Air:V.Shape==Airware::Filament::Wake;
 });
 VERIFY(Pulse!=nullptr&&!Pulse->Handle);
 Pulse->Shape(P,*Pulse,T);
 return Validate(F,Mode,X,Y,Out);
}
static void Views(int Spec)
{
 AField F;
 for(int Rate:{24,30,60,120,240})
 for(double Lens:{74.,94.,109.})
 for(double Aspect:{1.25,1.333,16./9.,2.4,3.2})
 for(int Axis=0;Axis<4;++Axis)
 for(double Pitch:{-82.,0.,79.})
 {
  F.Controller.H=1000;F.Controller.W=int(std::round(Aspect*1000.));
  F.Camera.bConstrainAspectRatio=Axis==3;
  F.Camera.bOverrideAspectRatioAxisConstraint=Axis==2;
  F.Camera.AspectRatioAxisConstraint.Value=AspectRatio_MajorAxisFOV;
  F.Controller.Local.AspectRatioAxisConstraint.Value=Axis==1?AspectRatio_MaintainXFOV:AspectRatio_MaintainYFOV;
  F.Look={Pitch,33.};
  F.Camera.FieldOfView=float(Lens);
  const double T=std::tan(Lens*3.141592653589793/360);
  const double V=(Axis==0||Axis==3)?T/(16./9.):T/Aspect,H=(Axis==0)?V*Aspect:T;
  F.Speed={Rate<40?-750.:290.,Spec==1?0.:852.,600.};
  Airware::Launch(F,Spec,F.Speed);
  VERIFY(F.Ribbons.Pulses.Num()==1);
  for(int I=1;I<.42*Rate;++I)
  {
   const double Age=double(I)/Rate;
   F.Look.Yaw+=23./Rate;
   F.Camera.Point={Age*F.Speed.X,Age*F.Speed.Y,164.+Age*(600.-490.*Age)};
   Airware::Step(F,Spec,float(Age),1.f/Rate);
   VERIFY(F.Ribbons.Pulses.Num()==2);
   const int Seen=Draw(F,0,0,H,V);
   int Count=F.Ribbons.Pen.Count;
   if(Age>=.07&&Age<=.15)
   {
    VERIFY(Seen>=25);
    ++Visible;
   }
   Draw(F,1,Age/.43);
   Count+=F.Ribbons.Pen.Count;
   MaxCombined=std::max(MaxCombined,Count);
   Tick(F,1./Rate);
   VERIFY(F.Ribbons.Pulses.Num()<=1);
  }
  F.Camera.Point={0,0,164};
  Airware::Land(F,Spec);
  VERIFY(F.Ribbons.Pulses.Num()==1&&F.Ribbons.Pulses[0].Event==1);
  Tick(F,.5);
  VERIFY(F.Ribbons.Pulses.Num()==0);
 }
}
static void Contact(int Spec)
{
 AField F;
 for(double Tilt:{0.,.25,.71,1.2})
 for(double Heading:{0.,43.,270.,345.})
 {
  F.Local.Normal=FVector(Tilt,0,1).GetSafeNormal();
  F.Speed=FRotator{0.,Heading}.Vector()*730.;
  Airware::Land(F,Spec);
  for(int T=0;T<100;++T)Draw(F,2,T*.01);
 }
 F.Local.Gap=true;Airware::Land(F,Spec);VERIFY(F.Ribbons.Pulses.Num()==0);
 F.Local.Gap=false;F.Local.Normal={1,0,0};Airware::Land(F,Spec);VERIFY(F.Ribbons.Pulses.Num()==0);
}
static void NoOp(FFluxPen&,const FFluxPulse&,double){}
static void Limits(int Spec)
{
 AField F;
 F.Look={-27.,0.};
 F.Speed={-700,0,150};
 for(int N=0;N<8;++N)
 {
  F.Menu=N==0;F.Dead=N==1;F.Ready=N!=2;F.Clear=N==3;F.Chart=N==4;
  F.Wait=N==5?1.f:0.f;F.OutputCab.Applied.Flash=N==6?25:100;
  int K=N==7?3:Spec;
  Airware::Launch(F,K,F.Speed);Airware::Step(F,K,.10f,.015f);Airware::Land(F,K);
  VERIFY(F.Ribbons.Pulses.Num()==0&&F.Motes.Calls==0&&F.Local.Rays==0);
 }
 Airware::Launch(F,Spec,{std::numeric_limits<double>::quiet_NaN(),0,0});
 VERIFY(F.Ribbons.Pulses.Num()==0);
 for(int N=0;N<2;++N)
 {
  F.Tune[6]=N?1.f:0.f;F.OutputCab.Applied.Flash=N?50:100;
  Airware::Launch(F,Spec,F.Speed);Airware::Step(F,Spec,.1f,.015f);
  VERIFY(F.Ribbons.Pulses.Num()==1&&F.Motes.Calls==0);
  Draw(F,1,.13);VERIFY(F.Ribbons.Pen.Count==4);
  Airware::Land(F,Spec);Draw(F,2,.21);VERIFY(F.Ribbons.Pen.Count==4);
 }
 F.OutputCab.Applied.Flash=100;
 F.Local.Occluded=true;Airware::Launch(F,Spec,F.Speed);VERIFY(!F.Motes.Calls);
 F.Local.Occluded=false;F.Aim=1;
 Airware::Launch(F,Spec,F.Speed);Airware::Step(F,Spec,.10f,.015f);
 VERIFY(F.Ribbons.Pulses.Num()==1&&!F.Motes.Calls);
 F.Aim=0;Airware::Launch(F,Spec,F.Speed);VERIFY(F.Motes.Calls==1);
 F.Motes.Active=6;Airware::Launch(F,Spec,F.Speed);VERIFY(F.Motes.Calls==1);
 F.Ribbons.Pulses.Reset();
 for(int I=1;I<=16;++I)F.Ribbons.Queue(NoOp,0,0,{}, {},1.,0.,I);
 Airware::Launch(F,Spec,F.Speed);Airware::Step(F,Spec,.1f,.015f);Airware::Land(F,Spec);
 VERIFY(F.Ribbons.Pulses.Num()==16);
 for(auto Pulse:F.Ribbons.Pulses)VERIFY(Pulse.Handle&&Pulse.Shape==NoOp);
 F.Ribbons.Pulses.Reset();
 Airware::Launch(F,Spec,F.Speed);
 for(int I=0;I<37;++I)Airware::Step(F,Spec,.1f,.015f);
 VERIFY(F.Ribbons.Pulses.Num()==2);
 F.Ribbons.Pen.Count=321;
 for(auto P:F.Ribbons.Pulses)P.Shape(F.Ribbons.Pen,P,.3);
 VERIFY(F.Ribbons.Pen.Count==321);
}
static void Record(int Spec,FILE* Stream)
{
 AField F;F.Speed={270.,730.,400.};
 Airware::Launch(F,Spec,F.Speed);
 const double H=std::tan(47.*3.141592653589793/180.);
 for(double T:{.07,.11,.15,.22,.30,.36})
 {
  Airware::Step(F,Spec,float(T),1.f/60);
  std::fprintf(Stream,"@%d,0,%.2f\n",Spec,T);
  Draw(F,0,0,H,H*9./16.,Stream);
  std::fprintf(Stream,"@%d,1,%.2f\n",Spec,T);
  Draw(F,1,T/.43,0,0,Stream);
 }
 Airware::Land(F,Spec);
 for(double T:{.07,.11,.15,.22,.30})
 {
  std::fprintf(Stream,"@%d,2,%.2f\n",Spec,T);
  Draw(F,2,T/(Spec==1?.42:.34),0,0,Stream);
 }
}
int main(int argc,char**)
{
 Classic=argc>1;
 if(Classic)
 {
  AField F;
  for(int S=0;S<3;++S){Airware::Launch(F,S,{});Airware::Step(F,S,.1f,.01f);Airware::Land(F,S);}
  VERIFY(!F.Local.Rays&&!F.Motes.Calls&&F.Ribbons.Pulses.Num()==0);
  std::printf("PASS ClassicAirware\n");
  return 0;
 }
 FILE* Stream=nullptr;
 VERIFY(fopen_s(&Stream,"AirwareShots.csv","w")==0);
 for(int S=0;S<3;++S)
 {
  Limits(S);Views(S);Contact(S);Record(S,Stream);
 }
 fclose(Stream);
 std::printf("PASS %d meshes, %d highlight samples | peak edge %d wake %d floor %d combined %d | min edge %.4f min camera depth %.3f cm\n",
    Tests,Visible,MaxStrokes[0],MaxStrokes[1],MaxStrokes[2],MaxCombined,Central,MinDepth);
}
