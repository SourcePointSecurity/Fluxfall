#pragma once
#include "HuntProfiles.h"

// Pure policies shared by the encounter and timing tests. Units are cm / seconds.
namespace FluxTactics
{
 enum class ERole { Brawler, Lancer, Gunner, Skirmisher, Artillery, Medic, Warden };
 struct FProfile { float Reach,Speed; ERole Role; };
 inline constexpr FProfile Profiles[]={
  {140,334,ERole::Brawler}, {1900,285,ERole::Gunner}, {225,215,ERole::Brawler},
  {1620,370,ERole::Skirmisher}, {670,420,ERole::Lancer}, {1250,265,ERole::Warden},
  {2150,300,ERole::Warden}, {205,255,ERole::Brawler}, {1900,380,ERole::Artillery},
  {870,385,ERole::Skirmisher}, {1600,302,ERole::Medic}, {1680,280,ERole::Warden},
  {2200,315,ERole::Warden}, {1180,275,ERole::Warden}, {2350,320,ERole::Warden},
  {1040,221,ERole::Gunner}, {720,402,ERole::Lancer}, {1570,345,ERole::Skirmisher},
  {1800,282,ERole::Artillery}, {1220,319,ERole::Gunner}, {1850,422,ERole::Skirmisher},
  {1880,280,ERole::Warden}, {1720,275,ERole::Warden}, {2040,357,ERole::Warden}, {1430,239,ERole::Warden},
  {1570,316,ERole::Warden}, {2130,371,ERole::Warden},
  {Wildhunt::Reach(27),Wildhunt::Speed(27),ERole::Gunner},
  {Wildhunt::Reach(28),Wildhunt::Speed(28),ERole::Skirmisher},
  {Wildhunt::Reach(29),Wildhunt::Speed(29),ERole::Skirmisher},
  {2240,273,ERole::Warden}, {2320,253,ERole::Warden}, {2410,245,ERole::Warden},
  {5300,215,ERole::Warden}, {4900,182,ERole::Warden}, {5600,275,ERole::Warden}
 };
 static_assert(sizeof(Profiles)/sizeof(FProfile)==Wildhunt::Count+6);
 constexpr int AssignLane(int Balance,float Phase)
 {
  return Balance>0?-1:Balance<0?1:Phase<3?1:-1;
 }
 // Lateral bias fades into a straight approach before a brawler commits.
 constexpr float Flank(ERole Role,float Distance)
 {
  if(Distance>2250 || Distance<215)return 0;
  const float Ramp=Distance<570?(Distance-215)/355:1;
  switch(Role){
   case ERole::Skirmisher:return .74f*Ramp;
   case ERole::Lancer:return .65f*Ramp;
   case ERole::Brawler:return .38f*Ramp;
   case ERole::Medic:return .28f*Ramp;
   default:return 0;
  }
 }
 struct FMove { float Advance, Side, Pace; };
 constexpr FMove Reposition(ERole Role,float Fraction,int Lane,int Pattern)
 {
  if(Role==ERole::Brawler || Role==ERole::Lancer || Role==ERole::Warden)return {0,0,0};
  const bool Mobile=Role==ERole::Skirmisher;
  const bool Rears=Role==ERole::Artillery || Role==ERole::Medic;
  const float NearBand=Rears?.66f:Mobile?.34f:.48f;
  const float FarBand=Rears?.87f:Mobile?.68f:.78f;
  float Advance=Fraction<NearBand?-.95f:Fraction>FarBand?.72f:0;
  float Side=(Pattern%2?-Lane:Lane)*(Mobile?1.f:.53f);
  if(Rears && Advance==0)return {0,0,0};
  return {Advance,Side,Mobile?.75f:Rears?.48f:.41f};
 }
 constexpr float Spacing(float Radius,float OtherRadius,float Gap)
 {
  float Span=55*(Radius+OtherRadius);
  return Gap>=Span?0:(1-Gap/Span)*1.38f;
 }
 struct FPressure
 {
  int Close=0,Far=0;
  bool Charging=false;
  float LastShot=10;
  void Reserve(ERole Role,float Elapsed)
  {
   if(Role==ERole::Warden)return;
   if(Role==ERole::Brawler || Role==ERole::Lancer){
    ++Close;
    if(Role==ERole::Lancer)Charging=true;
   }else{
    ++Far;
    if(Elapsed<LastShot)LastShot=Elapsed;
   }
  }
  bool Available(ERole Role,int Wave) const
  {
   if(Role==ERole::Warden)return true;
   if(Role==ERole::Brawler)return Close<2;
   if(Role==ERole::Lancer)return Close<2 && !Charging;
   return Far<(Wave<6?2:Wave<15?3:4) && LastShot>=(Wave<6?.2f:Wave<15?.15f:.11f);
  }
 };
 constexpr float Warning(int Type)
 {
  if(Type==30)return 1.32f;
  if(Type==31)return 1.6f;
  if(Type==32)return 2.24f;
  if(Wildhunt::New(Type))return Wildhunt::Tell(Type);
  return Type==25?1.23f:Type==26?1.32f:Type==23?.98f:Type==24?1.16f:Profiles[Type].Role==ERole::Warden?.8f:Type==16?.68f:Type==4?.55f:
    Type==0?.32f:Type==19?.72f:Type==18?.64f:.5f;
 }
 constexpr float Lead(int Type,float Distance)
 {
  if(Type!=1&&Type!=9&&Type!=15)return 0;
  float Seconds=Distance*.00016f;
  return Seconds>.22f?.22f:Seconds;
 }
 constexpr float Smooth(float T)
 {
  return T<=0?0:T>=1?1:T*T*(3-2*T);
 }
 constexpr float StepLift(float Travel,float Stride)
 {
  return Travel>0?Travel*Travel*Stride:0;
 }
 constexpr float Bank(float Strafe,bool Flying)
 {
  return Strafe*(Flying?16.f:5.f);
 }
 constexpr float WarningPhase(float Seconds)
 {
  return Smooth(1-Seconds/.82f);
 }
 // The inset on the moving edge is also the start of the on-screen
 // countdown. Measure from the player's current position on every frame.
 inline constexpr float QuakeLife=2.6f,QuakeStart=100.f,QuakeSpeed=1000.f,QuakeWidth=66.f;
 inline constexpr float QuakeNotice=1.f,QuakeJump=.46f;
 constexpr float QuakeRadius(float Remaining)
 {
  return QuakeStart+(Remaining>=QuakeLife?0.f:QuakeLife-Remaining)*QuakeSpeed;
 }
 constexpr float QuakeLead(float Remaining,double Distance)
 {
  if(Remaining<=0||Distance<=QuakeStart-QuakeWidth||
     Distance>=QuakeRadius(0)+QuakeWidth)return -1.f;
  const double Gap=Distance-QuakeStart-QuakeWidth;
  const float Arrival=Remaining-QuakeLife+(Gap>0?float(Gap/QuakeSpeed):0.f);
  return Arrival>=0.f&&Arrival<=QuakeNotice?Arrival:-1.f;
 }
 // A waiting ring is a warning. Its first moving frame must still cover
 // the original inner edge, even if that frame advances a full 50 cm.
 constexpr bool QuakeTouches(float Remaining,float PriorLife,float Radius,double Distance)
 {
  const float Inner=PriorLife>QuakeLife?QuakeStart:Radius;
  return Remaining<=QuakeLife&&Distance>Inner-QuakeWidth&&Distance<Radius+QuakeWidth;
 }
}
