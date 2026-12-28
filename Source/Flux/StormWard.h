#pragma once
#include <cmath>

// Two visible, short-lived guards on ordinary signed Expedition Wardens.
// They reduce burst damage while the boss makes its first two calls. Strong
// hits can still kill through the guard. No immunity or minimum fight length.
namespace StormWard
{
 constexpr float Span=5.75f;
 constexpr float Lift=0.88f;
 struct FGuard
 {
  int Layers=0,Cracks=0;
  float End=0,FlashUntil=0,NextFlash=0;
  void Start(float Now,bool Signed,int Wave)
  {
   *this={};
   if(Signed&&Wave>=8&&Wave%4==0&&Now>=0&&std::isfinite(Now)){
    Layers=2;End=Now+Span*2;
   }
  }
  int Remaining(float Now)const
  {
   if(!Layers||!std::isfinite(Now)||Now>=End)return 0;
   return Now>=End-Span?1:Layers;
  }
  float Pulse(float Now)const{return Now>=FlashUntil?0.f:(FlashUntil-Now)*2.5f;}
  float Next(float Now)const
  {
   const int N=Remaining(Now);
   return N?End-Now-(N-1)*Span:0.f;
  }
  bool Clear(float Now,bool Clean)
  {
   const int N=Remaining(Now);
   if(!Clean||!N)return false;
   Layers=N-1;
   FlashUntil=Now+.4f;
   ++Cracks;
   return true;
  }
  float Absorb(float Now,float Health,float Max,float Incoming)
  {
   const int N=Remaining(Now);
   if(!N||!(Incoming>0)||!(Max>0)||Health<=0||!std::isfinite(Incoming))return Incoming;
   // Leave the opening unmitigated. Resolve a crossing hit in two parts,
   // so a heavy slug and a volley of pellets see the same remaining armor.
   const float Head=Health>Max*Lift?Health-Max*Lift:0.f;
   if(Incoming<=Head)return Incoming;
   if(Now>=NextFlash){FlashUntil=Now+.4f;NextFlash=Now+.25f;}
   return Head+(Incoming-Head)*(N==2?.15f:.24f);
  }
 };
}
