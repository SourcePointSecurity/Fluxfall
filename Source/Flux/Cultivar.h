#pragma once
#include "RelicRules.h"

// No combat timers in saved data. All numeric menu previews use this same table.
namespace Cultivar
{
 using namespace FluxRelic;
 constexpr bool Compatible(int Root,int Leaf,int Grade){
  return Valid(Root)&&Valid(Leaf)&&Leaf!=Root&&Grade>=2&&Grade<=Cap;
 }
 constexpr int PageSize=5;
 constexpr int Base(int Id){return 1+((Valid(Id)?Id:1)-1)/PageSize*PageSize;}
 constexpr int Pages=Count/PageSize;
 static_assert(Pages==3&&Pages*PageSize==Count);
 struct FPair
 {
  int Root=0,Leaf=0;
  float Amount=0,Lock=0;
 };
 constexpr FPair Plan(int Root,int Grade,int Leaf,int RankLeaf){
  if(Grade<1||Grade>Cap||!Compatible(Root,Leaf,RankLeaf))return {};
  const int N=RankLeaf-2;
  const float Time=.5f*(Grade-1);
  // Amount is the actual contribution, not a stack of multipliers.
  switch(Leaf){
   case Aegis:return {Root,Leaf,6.f+N,14-Time};
   case Storm:return {Root,Leaf,4.f+.5f*N,13-Time};
   case Phase:return {Root,Leaf,.8f+.1f*N,12-Time};
   case Echo:return {Root,Leaf,1.2f+.2f*N,13-Time};
   case Phoenix:return {Root,Leaf,12.f+2*N,15-Time};
   case Blood:return {Root,Leaf,5.f+N,14-Time};
   case Furnace:return {Root,Leaf,1.4f+.2f*N,13-Time};
   case Wing:return {Root,Leaf,1.6f+.3f*N,12-Time};
   case Hammer:return {Root,Leaf,8.f+2*N,14-Time};
   case Glass:return {Root,Leaf,1.f+.2f*N,13-Time};
   case Corona:return {Root,Leaf,5.f+N,13-Time};
   case Shell:return {Root,Leaf,.4f+.1f*N,14-Time};
   case Wheel:return {Root,Leaf,.15f+.03f*N,14-Time};
   case Chime:return {Root,Leaf,1.2f+.3f*N,16-Time};
   case Amber:return {Root,Leaf,10.f+2*N,14-Time};
   default:return {};
  }
 }
 constexpr float Radius=3.f,Delay=1.6f;
 constexpr bool Within(double XY,double Height,bool Clear){return XY<=Radius*100&&Height<=150.&&Clear;}
 constexpr float Reduce(float T,float By){return T<=.35f?T:T-By<.35f?.35f:T-By;}
 constexpr int PerMinute(FPair A){
  // Upper bound starting ready. The native core's cooldown or encounter can
  // constrain it further. Do not include a second activation at t=60s.
  if(A.Lock<=0)return 0;
  int N=0;while(N<8&&N*A.Lock<60)++N;
  return N;
 }
 struct FState
 {
  FPair Pending;
  float Next=0,Banked=0,HealUntil=0,Feed=0;
  float BloomAt=0,RootAmount=0;
  int Seed=0,Contacts=0;
  void Change(){
   Pending={};Seed=Contacts=0;BloomAt=RootAmount=HealUntil=Feed=0;
  }
  bool Queue(FPair A,float Now){
   if(!A.Leaf||A.Root==A.Leaf||Pending.Leaf||Now<Next)return false;
   Pending=A;Banked=Now;Next=Now+A.Lock;return true;
  }
  FPair Consume(int Root,int Leaf,float Now){
   const auto Q=Pending;Pending={};
   if(Root!=Q.Root||Leaf!=Q.Leaf||Now<Banked||Now-Banked>1)return {};
   return Q;
  }
  void Plant(int Id,float Amount,float Now){Seed=Id;RootAmount=Amount;BloomAt=Now+Delay;}
  int Bloom(float Now,bool Inside){
   if(!Seed||Now<BloomAt)return 0;
   const int Id=Seed;Seed=0;return Inside?Id:-Id;
  }
  float Drink(float Now){
   const float Value=Now<HealUntil?Feed:0;HealUntil=Feed=0;return Value;
  }
 };
}
