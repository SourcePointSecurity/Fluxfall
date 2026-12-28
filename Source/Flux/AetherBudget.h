#pragma once

// A bounded budget for decorative Niagara bursts. Gameplay telegraphs, pickups
// and the physical projectile simulation are independent of these decisions.
namespace AetherFX
{
enum class ECue : unsigned char {
 Lock, Vent, Receipt, Fence, Parry, Press, Anvil, Bank, Shear, Shatter,
 Skip, Crit, Bloom, Spark, Coal, Ice, Mote, Brine, Thorn, Sun, Total
};
inline constexpr int Count=int(ECue::Total), MaxSlots=14, TotalParticles=224;
inline constexpr int Prices[]={18,29,14,9,13,10,41,10,31,27,7,15,21,23,28,25,22,27,18,17};
static_assert(sizeof(Prices)/sizeof(Prices[0])==Count);
inline constexpr int Price(ECue Cue){return int(Cue)<Count ? Prices[int(Cue)] : 0;}
inline constexpr bool Ordinary(ECue Cue){return Cue==ECue::Skip||Cue==ECue::Crit;}
inline constexpr bool Priority(ECue Cue){return int(Cue)<=int(ECue::Shatter);}
inline constexpr bool Visible(double RangeSq, double Forward)
{
 // Avoid a flash in the camera, behind the player or in the skyline.
 return RangeSq>=175.*175. && RangeSq<=6600.*6600. && Forward>0.;
}

struct FBudget
{
 float Cool[Count]{};
 int Starts=0;
 float Reserve=96.f;
 void Next(float Dt)
 {
  Starts=0;
  if(!(Dt>0))return;
  const float Step=Dt>.125f?.125f:Dt;
  const float NewStock=Reserve+Step*178.f;
  Reserve=NewStock>96.f?96.f:NewStock;
  for(float& Time:Cool) Time=Time>Step?Time-Step:0.f;
 }
 bool Allow(ECue Cue,int Busy,int Live) const
 {
  const int Cost=Price(Cue);
  if(!Cost||Busy<0||Live<0||Cool[int(Cue)]>0)return false;
  if(Busy>=MaxSlots||Live+Cost>TotalParticles||Starts>=4)return false;
  if(Priority(Cue))return true;
  // Leave slots and particles for telegraphs accompanying an ambush or the cargo event.
  if(Busy>=MaxSlots-2||Live+Cost>TotalParticles-44||Starts>=3||Reserve<Cost)return false;
  return !Ordinary(Cue)||(Busy<7&&Live<89&&Starts<2);
 }
 void Spend(ECue Cue)
 {
  if(!Price(Cue))return;
  ++Starts;
  if(!Priority(Cue))Reserve-=Price(Cue);
  Cool[int(Cue)]=Priority(Cue)?.145f:Ordinary(Cue)?.112f:.20f;
 }
};
}
