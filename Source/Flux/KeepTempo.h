#pragma once
#include "BossPactRules.h"

// A fully trained loadout starts to come together at the second Keep. Spread
// the counterplay over a wider band of the Warden's health. These are still
// optional opportunities. No damage floors or interruptions of player attacks.
namespace KeepTempo
{
 constexpr bool Ranked(bool Signed,int Wave){return Signed&&Wave>=8&&Wave%4==0;}
 constexpr float Lift(int Wave,int Family)
 {
  if(!Ranked(true,Wave)||Wave>=60)return 1.f;
  // The normal late health multiplier takes over after district 28.
  // Give the light frames the most room, and the three big rigs the least.
  const float Extra=Family==5||Family==6||(Family>=11&&Family<=14)?.79f:
    Family>=30?.32f:.56f;
  return 1.f+Extra*(Wave<=28?1.f:float(60-Wave)/32.f);
 }
 constexpr float At(int Total,int Placed,bool RankedKeep)
 {
  return RankedKeep&&Total==2?(Placed==0?.88f:.46f):BossPact::Gate(Total,Placed);
 }
 constexpr float Reset(bool RankedKeep){return RankedKeep?2.75f:3.30f;}
 constexpr BossPact::FPurse Pay(int Wave,bool Warden,bool Clean,bool RegularKeep)
 {
  auto Result=BossPact::Pay(Wave,Warden,Clean);
  if(Warden&&Clean&&Ranked(RegularKeep,Wave)){
   Result.Alloy+=28;
   Result.Mastery+=90;
   ++Result.Sparks;
  }
  return Result;
 }
}
