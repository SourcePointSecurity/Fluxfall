#pragma once
#include "ShellBeastRules.h"

// Families 1 and 2 are the two grounded shell-beasts. This schedule is
// disjoint from them, the captain appointments and the convoy stage.
namespace Glasswing
{
inline constexpr int Glass=3,Bell=4;
inline constexpr int Parts=22,Samples=24;
inline constexpr float Pause=.74f,Landing=.39f;
inline constexpr double RangeDelay=.44,RangeStep=3.31;
constexpr bool Kind(int K){return K==Glass||K==Bell;}
constexpr int Appointment(unsigned Layout,int District,int Mode,int Round)
{
 if((Mode!=0&&Mode!=1)||District<6)return 0;
 const unsigned Key=ShellBeasts::Mix(Layout^(unsigned(Mode)+1u)*0xdb4f0b91u);
 // Each district has a deterministic lead. An occasional ninth-wave
 // sibling in late districts always has the other attack.
 const bool Pair=District>=14&&(Key+unsigned(District))%3u==1u;
 if(Round!=4&&!(Pair&&Round==9))return 0;
 return ((Key^unsigned(District)^unsigned(Round==9))&1u)?Glass:Bell;
}
constexpr float Armor(int K){return K==Glass?534.f:616.f;}
constexpr float Lift(int K){return K==Glass?123.f:108.f;}
constexpr float Tell(int K){return K==Glass?1.43f:1.65f;}
constexpr float Recovery(int K){return K==Glass?2.67f:3.14f;}
constexpr float Gate(int K){return K==Glass?.186f:.21f;}
constexpr unsigned Both=3u;
constexpr int Choice(int K){return K==Glass?Bell:K==Bell?0:Glass;}
constexpr float Ease(float X){return X<=0.f?0.f:X>=1.f?1.f:X*X*(3.f-2.f*X);}
constexpr int RangeIndex(double Clock){
 if(Clock<RangeDelay||Clock>=10.)return -1;
 const int I=int((Clock-RangeDelay)/RangeStep);
 return I<3?I:-1;
}
// A lane may be lost to fresh cover after the first witness flash. No
// invalid or unannounced lane can rejoin this cast when cover disappears.
struct FCycle
{
 unsigned Lanes=0;
 int Pulses=0,Shots=0;
 bool Impact=false;
 constexpr void Lock(unsigned Clear){
  Lanes=Clear&Both;Pulses=0;Impact=false;
 }
 constexpr void Cull(unsigned Clear){Lanes&=Clear;}
 constexpr bool Can(int Index)const{return Index>=0&&Index<2&&(Lanes&(1u<<Index))!=0u;}
 constexpr int Begin(int K,float Remaining){
  if(!Kind(K)||Pulses>=3||!Lanes)return -1;
  if(Remaining>Tell(K)*(Pulses==0?.69f:Pulses==1?.39f:.135f))return -1;
  return ++Pulses;
 }
 constexpr unsigned Consume(){
  const unsigned Released=Pulses>0?Lanes:0u;
  Lanes=0;
  Shots+=int(Released&1u)+int((Released&2u)!=0u);
  return Released;
 }
};
// Damage already includes the normal crit, status and weapon modifiers.
// Never subtract from that damage to implement a telegraph or a guard.
constexpr bool Break(ShellBeasts::FShell& S,float Fraction,bool Critical,bool Mark,bool Stagger){
 if(!Kind(S.Family)||!S.Telling||(!Stagger&&!(Fraction>0.f)))return false;
 if(Fraction>0.f)S.Shock+=Fraction*(Mark?1.84f:1.f);
 if(!Critical&&!Stagger&&S.Shock<Gate(S.Family))return false;
 S.Telling=false;++S.Cracks;S.Shock=0.f;S.Open=ShellBeasts::Exposure;
 return true;
}
constexpr bool Earned(const ShellBeasts::FShell& S){return Kind(S.Family)&&S.Cracks>0;}
static_assert(Glass>ShellBeasts::Needletail&&Choice(Choice(Choice(0)))==0);
static_assert(!Appointment(7,5,0,4)&&!Appointment(5,38,2,4));
static_assert(RangeIndex(.3)<0&&RangeIndex(9.5)==2&&RangeIndex(10.)<0);
}
