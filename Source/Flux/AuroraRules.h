#pragma once
#include "AuroraBook.h"

namespace AuroraBook
{
constexpr float Zoom(int M){return M==Fanlight?32.f:M==Longspur?36.f:M==Cicada?25.f:M==Stoker?18.f:21.f;}
constexpr float Clamp(float V){return V>1.f?1.f:V<0.f?0.f:V;}
constexpr float Delay(int M,float Interval,bool Tail,bool Pair){
 return M!=Tine?Interval:Tail?Interval*1.5f:Pair?Interval*.5f:Interval;
}
constexpr bool Amber(float V){return V>=.62f&&V<=.92f;}
constexpr float Boost(int M){
 return M==Fanlight?1.18f:M==Tapper?1.32f:M==Stoker?1.75f:M==Longspur?1.28f:M==Cicada?1.36f:1.24f;
}
constexpr float Span(int M){return M==Stoker?1200.f:12000.f;}
constexpr int Need(bool Flying){return Flying?2:1;}

// The trigger has separate hysteresis and a neutral gate. An ordinary release
// can store a bonus but never fires a shot. Only a committed pair may finish.
struct FAction
{
 bool Latched=true,Held=false,Edge=false,Up=false,Pending=false,First=false,Levering=false;
 bool Ready=false,Pressure=false;
 float Charge=0,Heat=0,Signature=0,Recovery=0,Lock=0;
 int Pulses=0,Notes=0;
 void Sample(float Depth){
  Edge=Up=false;
  if(Depth<=.12f){Up=Held;Held=Latched=false;}
  else if(!Latched&&!Held&&Depth>.22f)Edge=Held=true;
 }
 void ResetAction(bool Latch=true){
  const bool Carry=!Latch&&Held;
  *this=FAction{};
  if(!Latch){Held=Carry;Latched=false;}
 }
 // Called once per playing frame, never again on automatic catch-up.
 void Prepare(int M,float Dt,float Fire,float Aim,bool Twin){
  if(Latched||Dt<=0.f)return;
  if(M==Fanlight){
   Charge=Aim>=.7f?Clamp(Charge+Dt/.32f):0.f;
   Ready=Charge>=.99999f;
   Signature=Charge;
  }else if(M==Tapper){
   // A fresh press primes the next shot. Releasing before the pump
   // recovers keeps the pressure, not an uninterruptible fire request.
   if(Edge&&Fire>0&&Recovery>0)Pressure=true;
   Charge=Recovery>0?Clamp(1.f-Fire/Recovery):0;
   Ready=Pressure;
   Signature=Pressure?1.f:0.f;
  }else if(M==Stoker){
   if(Up&&Amber(Heat)&&!Pulses){Pulses=Twin?2:1;Heat=0;}
   if(!Held)Heat=Clamp(Heat-1.2f*Dt);
   Charge=Heat;
   Signature=Pulses==2?1.f:Pulses?.5f:0.f;
   Ready=Pulses>0;
  }else if(M==Longspur){
   if(Levering&&Recovery>0.f){
    if(Aim>=.60f)Charge=Clamp(Charge+Dt/(Recovery*.60f));
    if(Charge>=.99999f)Ready=true;
    if(Fire<=0.f)Levering=false;
   }
   Signature=Charge;
  }else if(M==Cicada){
   Lock=Lock>Dt?Lock-Dt:0.f;
   if(Lock==0)Notes=0;
   Charge=Signature=float(Notes)*.25f;
   Ready=Notes>=3;
  }else if(M==Tine){
   Ready=Pending&&First;
   Charge=Signature=Ready?1.f:Pending?.5f:0.f;
  }
 }
 bool Request()const{return !Latched&&(Held||Pending);}
 bool Contact(int M,bool Same,bool Air,bool Tail)const{
  if(M==Stoker)return Pulses>0;
  if(M==Cicada)return Same&&Lock>0&&Notes+Need(Air)>=4;
  if(M==Tine)return Tail&&First;
  return Ready;
 }
 void Finish(int M,float Interval,bool Hit,bool Technique,bool Pair,bool Same,bool Air){
  if(M==Cicada){
   Notes=Hit&&!Technique?(Same?Notes:0)+Need(Air):0;
   Lock=Hit?.72f:0.f;
  }
  if(M==Stoker){
   if(Pulses>0)--Pulses;
   else Heat=Clamp(Heat+.084f);
  }
  if(M==Longspur)Levering=Hit;
  Pending=Pair;
  First=Pair&&Hit;
  Recovery=Interval;
  Pressure=Ready=false;
  Charge=0;
 }
};
}
