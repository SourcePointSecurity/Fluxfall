#pragma once
#include <cmath>

// Pure input policy. No UE states, key events or settings files are used.
namespace FluxPad
{
 enum ESetting:int { Mode,MoveCenter,MoveFull,LookCenter,LookFull,Curve,AimSpeed,AssistGain,InvertX,ToggleSprint,Count };
 enum EShape:int { Balanced,Linear,Precision,Quick };
 inline constexpr float Defaults[Count]={0,.13f,1,.13f,1,0,.48f,1,0,0};
 inline constexpr float Low[Count]     ={0,.01f,.55f,.01f,.55f,0,.24f,0,0,0};
 inline constexpr float High[Count]    ={1,.45f,1,.45f,1,3,1,1.5f,1,1};
 inline constexpr float Steps[Count]   ={1,.01f,.01f,.01f,.01f,1,.02f,.05f,1,1};
 inline double Bound(double V,double Min,double Max){return V<Min?Min:V>Max?Max:V;}
 inline double Signed(double V){return std::isfinite(V)?Bound(V,-1,1):0.;}
 inline bool NeedsRadial(int Row){return Row>=MoveCenter&&Row<=Curve;}
 inline bool Switch(int Row){return Row==Mode||Row==InvertX||Row==ToggleSprint;}
 struct FConfig
 {
  float V[Count]{};
  bool SlipAssist=true;
  bool Focus=false;
  FConfig(){for(int I=0;I<Count;++I)V[I]=Defaults[I];}
  bool Radial()const{return V[Mode]>.5f;}
  void Clamp(){
   for(int I=0;I<Count;++I){
    const double Input=std::isfinite(V[I])?V[I]:Defaults[I];
    const double Limited=Bound(Input,Low[I],High[I]);
    V[I]=float((Switch(I)||I==Curve)?std::floor(Limited+.5):std::round(100.*Limited)/100.);
   }
  }
  void Change(int Row,int Direction){
   if(Row<0||Row>=Count||!Direction||(!Radial()&&NeedsRadial(Row)))return;
   if(Switch(Row))V[Row]=V[Row]>.5f?0.f:1.f;
   else if(Row==Curve)V[Row]=float((int(V[Row])+(Direction>0?1:3))%4);
   else V[Row]+=(Direction>0?1.f:-1.f)*Steps[Row];
   Clamp();
  }
 };
 struct FPair
 {
  double X=0,Y=0;
  double Radius()const{return std::sqrt(X*X+Y*Y);}
 };
 inline double Shape(double M,int Profile)
 {
  if(Profile==Linear)return M;
  if(Profile==Precision)return M*M;
  if(Profile==Quick)return M*(1.6-.6*M);
  return M*(.52+.48*M);
 }
 inline double Classic(double Raw,double Dead,bool Right)
 {
  // Raw components have not been through the engine's default .25 zone.
  const double Value=Signed(Raw);
  const double Safe=std::isfinite(Dead)?Bound(Dead,.01,.35):.13;
  const double N=Bound((std::abs(Value)-Safe)/(1.-Safe),0.,1.);
  return (Value<0.?-1.:1.)*Shape(N,Right?Balanced:Linear);
 }
 inline FPair ClassicPair(FPair Raw,double Dead,bool Right)
 {
  return {Classic(Raw.X,Dead,Right),Classic(Raw.Y,Dead,Right)};
 }
 inline FPair Radial(FPair Raw,double Center,double Full,int Profile)
 {
  // Clip output length, not each diagonal component. A zero stick never
  // divides by zero. Cardinal and diagonal input spend the same travel.
  const FPair Safe{Signed(Raw.X),Signed(Raw.Y)};
  const double Len=Safe.Radius();
  if(Len<=Center+1.e-7||Full<=Center)return {};
  const double N=Bound((Len-Center)/(Full-Center),0.,1.);
  const double Scale=Shape(N,Profile)/Len;
  return {Safe.X*Scale,Safe.Y*Scale};
 }
 inline FPair Map(const FConfig& C,bool Right,FPair Raw,FPair Legacy)
 {
  FPair Result=Legacy;
  if(C.Radial())Result=Right?Radial(Raw,C.V[LookCenter],C.V[LookFull],int(C.V[Curve])):
                              Radial(Raw,C.V[MoveCenter],C.V[MoveFull],Linear);
  if(Right&&C.V[InvertX]>.5f)Result.X=-Result.X;
  return Result;
 }
 inline bool Deliberate(const FConfig& C,FPair Move,FPair Look)
 {
  if(!C.Radial())return true;
  // Test normalized input before the response curve. Aim assist must not
  // engage because a worn sensor barely crosses a calibrated center.
  return Radial(Move,C.V[MoveCenter],C.V[MoveFull],Linear).Radius()>.1||
         Radial(Look,C.V[LookCenter],C.V[LookFull],Linear).Radius()>.08;
 }
 inline double AssistAlpha(double Gain,double Dt)
 {
  return 1.-std::exp(-5.*Bound(Gain,0.,1.5)*Bound(Dt,0.,.05));
 }
 inline double SightMultiplier(const FConfig& C,double Aim)
 {
  return 1.+(C.V[AimSpeed]-1.)*Bound(Aim,0.,1.);
 }
 struct FSmoothed
 {
  FPair End,Mean;
 };
 inline FSmoothed Filter(FPair Prev,FPair Target,double Dt)
 {
  // Integrate the exponential, using its mean for this frame's turn. A
  // released stick stops immediately, even in a low frame-rate encounter.
  if(Target.X==0&&Target.Y==0)return {};
  if(Dt<=0)return {Prev,Prev};
  const double Time=Dt*44.,End=std::exp(-Time),Average=(1.-End)/Time;
  auto Mix=[&](double K){return FPair{Target.X+(Prev.X-Target.X)*K,Target.Y+(Prev.Y-Target.Y)*K};};
  return {Mix(End),Mix(Average)};
 }
 inline bool Sprint(bool& On,bool Toggle,bool Clicked,bool Held,bool Blocked,bool Aiming,bool Switching)
 {
  if(!Toggle||Blocked||Aiming||Switching)On=false;
  else if(Clicked)On=!On;
  return !Aiming&&!Blocked&&(Toggle?On:Held);
 }
}
